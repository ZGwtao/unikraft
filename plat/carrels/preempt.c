/* SPDX-License-Identifier: BSD-3-Clause */
#include <stdatomic.h>
#include <stddef.h>
#include <uk/assert.h>
#include <uk/lcpu.h>
#include <carrels/events.h>

static _Atomic unsigned long irq_masked = 1;
static _Atomic seL4_Word pending;
static _Atomic unsigned waiting;
static carrels_event_handler_t top_handlers[MICROKIT_MAX_CHANNELS];
static void *top_args[MICROKIT_MAX_CHANNELS];

unsigned long uk_pal_save_irqf(void)
{
    unsigned long flags = microkit_irq_save();

    atomic_store(&irq_masked, 1);
    return flags;
}

void uk_pal_disable_irq(void)
{
    (void)uk_pal_save_irqf();
}

void uk_pal_restore_irqf(unsigned long flags)
{
    atomic_store(&irq_masked, flags != 0);
    microkit_irq_restore(flags);
}

void uk_pal_enable_irq(void)
{
    uk_pal_restore_irqf(0);
}

int uk_pal_irqs_disabled(void)
{
    return atomic_load(&irq_masked);
}

int carrels_event_register_top(microkit_channel ch, carrels_event_handler_t handler, void *arg)
{
    unsigned long flags;

    if (ch > MICROKIT_MAX_CHANNEL_ID || !handler)
        return CARRELS_EVENT_EINVAL;

    flags = uk_pal_save_irqf();
    if (top_handlers[ch]) {
        uk_pal_restore_irqf(flags);
        return CARRELS_EVENT_EBUSY;
    }

    top_args[ch] = arg;
    top_handlers[ch] = handler;
    uk_pal_restore_irqf(flags);
    return 0;
}

void notified(microkit_channel ch)
{
 /* This TCB has its own stack, but no Unikraft thread-local context. */
    if (top_handlers[ch])
        top_handlers[ch](ch, top_args[ch]);

    atomic_fetch_or_explicit(&pending, (seL4_Word)1 << ch, memory_order_release);
    if (atomic_load(&waiting))
        seL4_Signal(MICROKIT_BACKGROUND_WAKE_CAP);
}

bool uk_carrels_microkit_poll(void)
{
    seL4_Word badge;

    badge = atomic_exchange_explicit(&pending, 0, memory_order_acquire);
    return carrels_dispatch_events(badge);
}

void uk_pal_irqs_handle_pending(void)
{
    (void)uk_carrels_microkit_poll();
}

void uk_carrels_microkit_wait(void)
{
 /* Idle enters masked. Enable before checking; the private Notification
	 * retains a wakeup if the top half runs between this check and Wait. */
    atomic_store(&waiting, 1);
    uk_pal_enable_irq();
    if (!uk_carrels_microkit_poll())
        seL4_Wait(MICROKIT_BACKGROUND_WAKE_CAP, NULL);

    atomic_store(&waiting, 0);
    (void)uk_carrels_microkit_poll();
}

void uk_carrels_microkit_wait_on(seL4_Word channel_badge)
{
 /* The sDDF timer user owns one outstanding timeout on this channel. */
    atomic_store(&waiting, 1);
    uk_pal_enable_irq();
    for (;;) {
        seL4_Word badge;

        badge = atomic_exchange_explicit(&pending, 0, memory_order_acquire);
        (void)carrels_dispatch_events(badge & ~channel_badge);
        if (badge & channel_badge) {
            atomic_store(&waiting, 0);
            return;
        }

        seL4_Wait(MICROKIT_BACKGROUND_WAKE_CAP, NULL);
    }
}
