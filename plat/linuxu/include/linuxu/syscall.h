/* Copyright 2026, UNSW
 * SPDX-License-Identifier: BSD-3-Clause */
#pragma once
#include <uk/arch/types.h>
#include <linuxu/profile.h>

static inline long linuxu_syscall(long number, long a, long b, long c, long d, long e, long f)
{
#if CONFIG_LINUXU_BOOT_PROFILE
    __u64 before = linuxu_profile_syscall_begin();
#endif
    register long r10 __asm__("r10") = d;
    register long r8 __asm__("r8") = e;
    register long r9 __asm__("r9") = f;
    long result;
    __asm__ volatile("syscall"
                     : "=a"(result)
                     : "a"(number), "D"(a), "S"(b), "d"(c), "r"(r10), "r"(r8), "r"(r9)
                     : "rcx", "r11", "memory");
#if CONFIG_LINUXU_BOOT_PROFILE
    linuxu_profile_syscall_end(number, before);
#endif
    return result;
}

void linuxu_check(long result);
void linuxu_signal_init(void);
int linuxu_event_register(int (*handler)(void *), void *argument);
void linuxu_halt_irq(void);
