/* Copyright 2026, UNSW
 * SPDX-License-Identifier: BSD-3-Clause */
#include <uk/plat/time.h>
#include <uk/lcpu.h>
#include <linuxu/syscall.h>

void ukplat_time_init(void)
{
}

__nsec ukplat_monotonic_clock(void)
{
    struct {
        long seconds, nanoseconds;
    } time;
    linuxu_check(linuxu_syscall(228, 1, (long)&time, 0, 0, 0, 0));
    return (__nsec)time.seconds * 1000000000ULL + time.nanoseconds;
}

__nsec ukplat_wall_clock(void)
{
    return ukplat_monotonic_clock();
}

void time_block_until(__snsec until)
{
    uk_lcpu_enable_irq();
    while ((__snsec)ukplat_monotonic_clock() < until) {
        __asm__ volatile("pause");
    }
}
