/* SPDX-License-Identifier: BSD-3-Clause */
#include <stdint.h>
#include <uk/plat/time.h>
#include <uk/lcpu.h>
#include <carrels/events.h>
#if CONFIG_ARCH_X86_64
#include <sel4/sel4.h>
uintptr_t carrels_tsc_info;
struct carrels_tsc_bootinfo {
    seL4_BootInfoHeader header;
    uint32_t mhz;
};
#endif

void ukplat_time_init(void)
{
}

__nsec ukplat_monotonic_clock(void)
{
    uint64_t ticks, hz;

#if CONFIG_ARCH_X86_64
    uint32_t low, high;
    struct carrels_tsc_bootinfo *info = (void *)carrels_tsc_info;
    __asm__ volatile("lfence; rdtsc; lfence" : "=a"(low), "=d"(high)::"memory");
    ticks = ((uint64_t)high << 32) | low;
    hz = (uint64_t)info->mhz * 1000000;
#else
    __asm__ volatile("isb; mrs %0, cntpct_el0" : "=r"(ticks));
    __asm__ volatile("mrs %0, cntfrq_el0" : "=r"(hz));
#endif
    return (ticks / hz) * 1000000000ULL + (ticks % hz) * 1000000000ULL / hz;
}

__nsec ukplat_wall_clock(void)
{
    return ukplat_monotonic_clock();
}

void time_block_until(__snsec until)
{
    uk_lcpu_enable_irq();
    while ((__snsec)ukplat_monotonic_clock() < until) {
        if (uk_carrels_microkit_poll())
            break;
    }
}
