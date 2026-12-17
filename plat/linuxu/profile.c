/* Copyright 2026, UNSW
 * SPDX-License-Identifier: BSD-3-Clause */
#include <linuxu/profile.h>
#include <linuxu/syscall.h>
#include <uk/plat/common/boot_time.h>
#include <string.h>

/* Linux x86_64 rusage: two timevals followed by14 signed-long counters. */
struct linuxu_rusage {
    long user_sec, user_usec, system_sec, system_usec;
    long maxrss, ixrss, idrss, isrss, minflt, majflt;
    long nswap, inblock, oublock, msgsnd, msgrcv, nsignals, nvcsw, nivcsw;
};
_Static_assert(sizeof(struct linuxu_rusage) == 144, "Linux x86_64 rusage ABI");

static struct linuxu_boot_profile profile;
static struct linuxu_rusage usage;
static unsigned active;

__u64 linuxu_profile_syscall_begin(void)
{
    return active ? ukplat_boot_time_now() : 0;
}
void linuxu_profile_syscall_end(long number, __u64 before)
{
    if (!before) {
        return;
    }
    if (number < 0 || number >= LINUXU_PROFILE_SYSCALLS) {
        return;
    }
    __u64 after = ukplat_boot_time_now();
    profile.syscalls[number].count++;
    profile.syscalls[number].ticks += after - before;
}

void linuxu_profile_prepare(void)
{
    /* Touch only profiler storage and warm getrusage before the measured
     * interval. Other runtime image/heap pages retain their normal backing. */
    memset(&profile, 0, sizeof(profile));
    memset(&usage, 0, sizeof(usage));
    profile.magic = LINUXU_PROFILE_MAGIC;
    profile.version = 1;
    profile.marker_min_ticks = ~0ULL;
    for (unsigned i = 0; i < 16; i++) {
        __u64 before = ukplat_boot_time_now();
        linuxu_check(linuxu_syscall(98, 1, (long)&usage, 0, 0, 0, 0));
        __u64 delta = ukplat_boot_time_now() - before;
        if (delta < profile.marker_min_ticks) {
            profile.marker_min_ticks = delta;
        }
    }
}

void linuxu_profile_mark(unsigned phase)
{
    if (profile.marks >= LINUXU_PROFILE_MARKS) {
        linuxu_check(-1);
    }
    active = 1;
    struct linuxu_boot_snapshot *snapshot = &profile.snapshots[profile.marks++];
    snapshot->phase = phase;
    snapshot->before = ukplat_boot_time_now();
    linuxu_check(linuxu_syscall(98, 1, (long)&usage, 0, 0, 0, 0));
    snapshot->after = ukplat_boot_time_now();
    snapshot->minor_faults = usage.minflt;
    snapshot->major_faults = usage.majflt;
    snapshot->user_us = usage.user_sec * 1000000ULL + usage.user_usec;
    snapshot->system_us = usage.system_sec * 1000000ULL + usage.system_usec;
    snapshot->voluntary_switches = usage.nvcsw;
    snapshot->involuntary_switches = usage.nivcsw;
    if (phase == UK_BOOT_PHASE_MAIN) {
        active = 0;
    }
}

void linuxu_profile_dump(void)
{
#if CONFIG_LINUXU_BOOT_PREFAULT
    profile.prepare_ticks = linuxu_prepared_ticks;
#endif
    const char *data = (const char *)&profile;
    unsigned remaining = sizeof(profile);
    while (remaining) {
        long written = linuxu_syscall(1, 3, (long)data, remaining, 0, 0, 0);
        linuxu_check(written);
        if (!written) {
            linuxu_check(-1);
        }
        data += written;
        remaining -= written;
    }
}
