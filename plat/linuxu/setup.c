/* Copyright 2026, UNSW
 * SPDX-License-Identifier: BSD-3-Clause */
#include <uk/plat/common/boot_time.h>
#include <uk/boot.h>
#include <uk/plat/common/bootinfo.h>
#include <uk/plat/memory.h>
#include <uk/lcpu/pm.h>
#include <uk/init.h>
#include <uk/pcpuvar.h>
#include <linuxu/syscall.h>

__uk_pcpuvar __uptr uk_linuxu_auxsp;
__uk_pcpuvar __uptr uk_linuxu_sentry;
__uk_pcpuvar __uptr uk_linuxu_sstackp;
__uk_pcpuvar __uptr uk_linuxu_sarg;
static const char command_line[] = "ukdelivery";

void linuxu_check(long result)
{
    if (result < 0 && result >= -4095) {
        const char message[] = "LINUXU|FAIL: host syscall\n";
        linuxu_syscall(1, 2, (long)message, sizeof(message) - 1, 0, 0, 0);
        linuxu_syscall(231, 111, 0, 0, 0, 0, 0);
        __builtin_unreachable();
    }
}

__uptr uk_plat_linuxu_tlsp_get(void)
{
    __uptr base = 0;
    linuxu_check(linuxu_syscall(158, 0x1003, (long)&base, 0, 0, 0, 0));
    return base;
}

void uk_plat_linuxu_tlsp_set(__uptr base)
{
    linuxu_check(linuxu_syscall(158, 0x1002, base, 0, 0, 0, 0));
}

static const struct uk_lcpu_pm_ops linuxu_pm_ops = { .halt_irq = linuxu_halt_irq };
static int linuxu_pm_init(struct uk_init_ctx *ctx __unused)
{
    return uk_lcpu_pm_ops_register(&linuxu_pm_ops);
}
uk_plat_initcall_prio(linuxu_pm_init, 0, UK_PRIO_LATEST);

#if CONFIG_LINUXU_BOOT_PREFAULT
__u64 linuxu_prepared_ticks;
extern char _text[], _data[], _end[];
static void linuxu_prefault_pages(unsigned long begin, unsigned long end, int writable)
{
    for (unsigned long page = begin & ~4095UL; page < end; page += 4096) {
        volatile unsigned char *pointer = (void *)page;
        unsigned char value = *pointer;
        if (writable) {
            *pointer = value;
        }
    }
}
#endif

void linuxu_start(void)
{
    unsigned long size = (unsigned long)CONFIG_LINUXU_HEAP_MB * 1024 * 1024;
    long heap;
    linuxu_profile_prepare();
#if CONFIG_LINUXU_BOOT_PREFAULT
    __u64 prepare_started = ukplat_boot_time_now();
    heap = linuxu_syscall(9, 0, size, 3, 0x22, -1, 0);
    linuxu_check(heap);
    linuxu_prefault_pages((unsigned long)_text, (unsigned long)_data, 0);
    linuxu_prefault_pages((unsigned long)_data, (unsigned long)_end, 1);
    for (unsigned long page = heap; page < heap + size; page += 4096) {
        *(volatile unsigned char *)page = 0;
    }
    linuxu_prepared_ticks = ukplat_boot_time_now() - prepare_started;
#endif
    ukplat_boot_time_start();
    linuxu_profile_mark(UK_BOOT_PHASE_START);
    struct ukplat_bootinfo *info = ukplat_bootinfo_get();
#if !CONFIG_LINUXU_BOOT_PREFAULT
    heap = linuxu_syscall(9, 0, size, 3, 0x22, -1, 0);
    linuxu_check(heap);
#endif
#if CONFIG_LINUXU_BOOT_NOHUGEPAGE
    linuxu_check(linuxu_syscall(28, heap, size, 15, 0, 0, 0));
#endif
    linuxu_profile_mark(UK_BOOT_PHASE_HEAP_MAP);
    /* Linux owns page tables; this region is managed by Unikraft's allocator. */
    struct ukplat_memregion_desc region = {
        .pbase = heap,
        .vbase = heap,
        .len = size,
        .pg_count = size / 4096,
        .type = UKPLAT_MEMRT_FREE,
        .flags = UKPLAT_MEMRF_READ | UKPLAT_MEMRF_WRITE,
    };
    linuxu_check(ukplat_memregion_list_insert(&info->mrds, &region));
    linuxu_check(linuxu_syscall(158, 0x1001, 0, 0, 0, 0, 0));
    linuxu_profile_mark(UK_BOOT_PHASE_HEAP_REGISTER);
    linuxu_signal_init();
    linuxu_profile_mark(UK_BOOT_PHASE_SIGNAL_READY);
    info->cmdline = (__u64)command_line;
    info->cmdline_len = sizeof(command_line) - 1;
    uk_boot_early_init(info);
    linuxu_profile_mark(UK_BOOT_PHASE_EARLY_INIT);
    uk_boot_entry();
    __builtin_unreachable();
}
