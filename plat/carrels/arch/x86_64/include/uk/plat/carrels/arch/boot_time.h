/* SPDX-License-Identifier: BSD-3-Clause */

#ifndef __UK_PLAT_CARRELS_ARCH_BOOT_TIME_H__
#define __UK_PLAT_CARRELS_ARCH_BOOT_TIME_H__

#include <stdint.h>
#include <uk/arch/util.h>

static inline uint64_t carrels_boot_time_read(void)
{
	return uk_arch_x86_64_rdtsc();
}

#endif /* __UK_PLAT_CARRELS_ARCH_BOOT_TIME_H__ */
