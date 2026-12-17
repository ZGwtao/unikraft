/* Copyright 2026, UNSW
 * SPDX-License-Identifier: BSD-3-Clause */
#include <linuxu/syscall.h>
#include <uk/plat/pal/except.h>
#include <stdatomic.h>

#define EVENT_SIGNAL 10
#define EVENT_MASK (1UL << (EVENT_SIGNAL - 1))
static unsigned char signal_stack[65536] __attribute__((aligned(16)));
static _Atomic unsigned irq_disabled = 1;
static int (*event_handler)(void *);
static void *event_argument;
extern void linuxu_sigreturn(void);

static void signal_entry(int signal __unused)
{
    unsigned old = atomic_exchange_explicit(&irq_disabled, 1, memory_order_relaxed);
    if (event_handler) {
        event_handler(event_argument);
    }
    atomic_store_explicit(&irq_disabled, old, memory_order_relaxed);
}

int linuxu_event_register(int (*handler)(void *), void *argument)
{
    unsigned long flags = uk_pal_save_irqf();
    event_argument = argument;
    event_handler = handler;
    uk_pal_restore_irqf(flags);
    return 0;
}

void uk_pal_disable_irq(void)
{
    unsigned long mask = EVENT_MASK;
    if (!atomic_exchange_explicit(&irq_disabled, 1, memory_order_relaxed)) {
        linuxu_check(linuxu_syscall(14, 0, (long)&mask, 0, 8, 0, 0));
    }
}

void uk_pal_enable_irq(void)
{
    unsigned long mask = EVENT_MASK;
    if (atomic_exchange_explicit(&irq_disabled, 0, memory_order_relaxed)) {
        linuxu_check(linuxu_syscall(14, 1, (long)&mask, 0, 8, 0, 0));
    }
}

unsigned long uk_pal_save_irqf(void)
{
    unsigned long previous = atomic_load_explicit(&irq_disabled, memory_order_relaxed);
    uk_pal_disable_irq();
    return previous;
}

void uk_pal_restore_irqf(unsigned long flags)
{
    if (flags) {
        uk_pal_disable_irq();
    } else {
        uk_pal_enable_irq();
    }
}

int uk_pal_irqs_disabled(void)
{
    return atomic_load_explicit(&irq_disabled, memory_order_relaxed);
}

void uk_pal_irqs_handle_pending(void)
{
}

void linuxu_halt_irq(void)
{
    /* Atomically unblock and sleep: an event queued during the scheduler's
     * disabled-IRQ check must wake this thread instead of being lost. */
    unsigned long mask = 0;
    atomic_store_explicit(&irq_disabled, 0, memory_order_relaxed);
    long result = linuxu_syscall(130, (long)&mask, 8, 0, 0, 0, 0);
    if (result != -4) {
        linuxu_check(result);
    }
    atomic_store_explicit(&irq_disabled, 1, memory_order_relaxed);
    uk_pal_enable_irq();
}

void linuxu_signal_init(void)
{
    unsigned long mask = EVENT_MASK;
    struct {
        void *pointer;
        int flags;
        unsigned long size;
    } stack = { signal_stack, 0, sizeof(signal_stack) };
    struct {
        void (*handler)(int);
        unsigned long flags;
        void (*restorer)(void);
        unsigned long mask;
    } action = { signal_entry, 0x08000000UL | 0x04000000UL, linuxu_sigreturn, EVENT_MASK };
    linuxu_check(linuxu_syscall(14, 0, (long)&mask, 0, 8, 0, 0));
    linuxu_check(linuxu_syscall(131, (long)&stack, 0, 0, 0, 0, 0));
    linuxu_check(linuxu_syscall(13, EVENT_SIGNAL, (long)&action, 0, 8, 0, 0));
}
