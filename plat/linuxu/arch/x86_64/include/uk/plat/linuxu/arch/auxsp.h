/* SPDX-License-Identifier: BSD-3-Clause */

#ifndef __UK_PLAT_LINUXU_ARCH_AUXSP_H__
#define __UK_PLAT_LINUXU_ARCH_AUXSP_H__

#include <uk/arch/types.h>
#include <uk/pcpuvar.h>

#define UK_PLAT_LINUXU_AUXSP_SYM uk_linuxu_auxsp

#if !__ASSEMBLY__
extern __uk_pcpuvar __uptr uk_linuxu_auxsp;

static inline void uk_plat_linuxu_set_auxsp(__uptr auxsp)
{
    uk_linuxu_auxsp = auxsp;
}
#endif

#endif /* __UK_PLAT_LINUXU_ARCH_AUXSP_H__ */
