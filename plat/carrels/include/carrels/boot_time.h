/* SPDX-License-Identifier: BSD-3-Clause */

#ifndef __CARRELS_BOOT_TIME_H__
#define __CARRELS_BOOT_TIME_H__

#include <stdint.h>
#include <uk/plat/carrels/arch/boot_time.h>

#if CONFIG_CARRELS_BOOT_TIME
extern uint64_t carrels_boot_started_at;

static inline void carrels_boot_time_start(void)
{
	carrels_boot_started_at = carrels_boot_time_read();
}

static inline uint64_t carrels_boot_time_elapsed(void)
{
	return carrels_boot_time_read() - carrels_boot_started_at;
}
#else
static inline void carrels_boot_time_start(void)
{
}

static inline uint64_t carrels_boot_time_elapsed(void)
{
	return 0;
}
#endif /* CONFIG_CARRELS_BOOT_TIME */

#endif /* __CARRELS_BOOT_TIME_H__ */
