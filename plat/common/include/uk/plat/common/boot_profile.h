/* Copyright 2026, UNSW
 * SPDX-License-Identifier: BSD-3-Clause */
#pragma once
#include <uk/config.h>
#include <uk/plat/common/boot_phases.h>
#if CONFIG_LINUXU_BOOT_PROFILE
#include <linuxu/profile.h>
#define uk_boot_profile_mark(phase) linuxu_profile_mark(phase)
#elif CONFIG_KVM_BOOT_PROFILE
void uk_kvm_boot_profile_mark(unsigned phase);
#define uk_boot_profile_mark(phase) uk_kvm_boot_profile_mark(phase)
#else
#define uk_boot_profile_mark(phase) do {} while (0)
#endif
