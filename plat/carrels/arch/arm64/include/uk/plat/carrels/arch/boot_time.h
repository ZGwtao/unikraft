/* SPDX-License-Identifier: BSD-3-Clause */

#ifndef __UK_PLAT_CARRELS_ARCH_BOOT_TIME_H__
#define __UK_PLAT_CARRELS_ARCH_BOOT_TIME_H__

#include <stdint.h>

static inline uint64_t carrels_boot_time_read(void)
{
	uint64_t timestamp;

	__asm__ volatile("isb; mrs %0, pmccntr_el0"
			 : "=r"(timestamp)
			 :
			 : "memory");
	return timestamp;
}

#endif /* __UK_PLAT_CARRELS_ARCH_BOOT_TIME_H__ */
