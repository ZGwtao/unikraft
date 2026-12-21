/* SPDX-License-Identifier: BSD-3-Clause */
#include <stdatomic.h>
#include <stddef.h>
#include <uk/assert.h>
#include <uk/lcpu.h>
#include <carrels/events.h>

static _Atomic seL4_Word pending;
static _Atomic unsigned waiting;
static carrels_event_handler_t top_handlers[MICROKIT_MAX_CHANNELS];
static void *top_args[MICROKIT_MAX_CHANNELS];

unsigned long uk_pal_save_irqf(void)
{
    return microkit_irq_save();
}

void uk_pal_disable_irq(void)
{
    (void)uk_pal_save_irqf();
}

void uk_pal_restore_irqf(unsigned long flags)
{
    microkit_irq_restore(flags);
}

void uk_pal_enable_irq(void)
{
    uk_pal_restore_irqf(0);
}

int uk_pal_irqs_disabled(void)
{
    return microkit_irq_is_masked();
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

#if CONFIG_DRIVER_NET_SDDF_TX_BATCH_NOTIFY
    carrels_net_flush_tx();
#endif

    badge = atomic_exchange_explicit(&pending, 0, memory_order_acquire);
    return carrels_dispatch_events(badge);
}

void uk_pal_irqs_handle_pending(void)
{
    (void)uk_carrels_microkit_poll();
}

#if CONFIG_CARRELS_PREEMPT_ACTIVE_IDLE
static inline void carrels_idle_hint(void)
{
#if CONFIG_ARCH_X86_64
    __asm__ volatile("pause" : : : "memory");
#elif CONFIG_ARCH_ARM_64
    __asm__ volatile("yield" : : : "memory");
#endif
}
#endif

void uk_carrels_microkit_wait(void)
{

#if CONFIG_DRIVER_NET_SDDF_TX_BATCH_NOTIFY
    carrels_net_flush_tx();
#endif
#if CONFIG_CARRELS_PREEMPT_ACTIVE_IDLE
    uk_pal_enable_irq();
    while (!atomic_load_explicit(&pending, memory_order_acquire))
        carrels_idle_hint();

    (void)uk_carrels_microkit_poll();
#else
 /* Idle enters masked. Enable before checking; the private Notification
	 * retains a wakeup if the top half runs between this check and Wait. */
    atomic_store(&waiting, 1);
    uk_pal_enable_irq();
    if (!uk_carrels_microkit_poll())
        seL4_Wait(MICROKIT_BACKGROUND_WAKE_CAP, NULL);

    atomic_store(&waiting, 0);
    (void)uk_carrels_microkit_poll();
#endif
}

void uk_carrels_microkit_wait_on(seL4_Word channel_badge)
{

#if CONFIG_DRIVER_NET_SDDF_TX_BATCH_NOTIFY
    carrels_net_flush_tx();
#endif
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
