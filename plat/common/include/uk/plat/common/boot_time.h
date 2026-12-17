/* Copyright 2026, UNSW
 * SPDX-License-Identifier: BSD-3-Clause */
#pragma once
#include <uk/config.h>
#include <uk/arch/types.h>

#if CONFIG_UKPLAT_BOOT_TIME
extern __u64 ukplat_boot_started_at;
static inline __u64 ukplat_boot_time_now(void)
{
    __u32 low, high;
    __asm__ volatile("lfence; rdtsc; lfence" : "=a"(low), "=d"(high)::"memory");
    return ((__u64)high << 32) | low;
}
static inline void ukplat_boot_time_start(void)
{
    ukplat_boot_started_at = ukplat_boot_time_now();
}
#else
static inline void ukplat_boot_time_start(void)
{
}
#endif
