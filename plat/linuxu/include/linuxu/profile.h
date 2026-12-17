/* Copyright 2026, UNSW
 * SPDX-License-Identifier: BSD-3-Clause */
#pragma once
#include <uk/config.h>
#include <uk/plat/common/boot_phases.h>
#include <uk/arch/types.h>
#define LINUXU_PROFILE_MAGIC 0x554b50524f46494cULL
#define LINUXU_PROFILE_MARKS 16
#define LINUXU_PROFILE_SYSCALLS 512

struct linuxu_boot_snapshot {
    __u64 phase, before, after, minor_faults, major_faults;
    __u64 user_us, system_us, voluntary_switches, involuntary_switches;
};
struct linuxu_boot_profile {
    __u64 magic, version, marks, marker_min_ticks, prepare_ticks;
    struct linuxu_boot_snapshot snapshots[LINUXU_PROFILE_MARKS];
    struct {
        __u64 count, ticks;
    } syscalls[LINUXU_PROFILE_SYSCALLS];
};

#if CONFIG_LINUXU_BOOT_PREFAULT
extern __u64 linuxu_prepared_ticks;
#endif
#if CONFIG_LINUXU_BOOT_PROFILE
void linuxu_profile_prepare(void);
void linuxu_profile_mark(unsigned phase);
void linuxu_profile_dump(void);
__u64 linuxu_profile_syscall_begin(void);
void linuxu_profile_syscall_end(long number, __u64 before);
#else
static inline void linuxu_profile_prepare(void)
{
}
static inline void linuxu_profile_mark(unsigned phase __attribute__((unused)))
{
}
static inline void linuxu_profile_dump(void)
{
}
#endif
