/* SPDX-License-Identifier: BSD-3-Clause */

#ifndef __UK_PLAT_LINUXU_ARCH_SYSCTX_H__
#define __UK_PLAT_LINUXU_ARCH_SYSCTX_H__

#include <uk/arch/types.h>
#include <uk/essentials.h>

#define UK_PAL_LINUXU_ARCH_SYSCTX_OFFSETOF_GSBASE 0
#define UK_PAL_LINUXU_ARCH_SYSCTX_OFFSETOF_FSBASE 8
#define UK_PAL_LINUXU_ARCH_SYSCTX_OFFSETOF_TLSP \
	UK_PAL_LINUXU_ARCH_SYSCTX_OFFSETOF_FSBASE
#define UK_PAL_LINUXU_ARCH_SYSCTX_SIZE 16

#if !__ASSEMBLY__
struct uk_pal_sysctx {
    __u64 gsbase;
    __u64 fsbase;
};

UK_CTASSERT(sizeof(struct uk_pal_sysctx) == UK_PAL_LINUXU_ARCH_SYSCTX_SIZE);
UK_CTASSERT(__offsetof(struct uk_pal_sysctx, gsbase) == UK_PAL_LINUXU_ARCH_SYSCTX_OFFSETOF_GSBASE);
UK_CTASSERT(__offsetof(struct uk_pal_sysctx, fsbase) == UK_PAL_LINUXU_ARCH_SYSCTX_OFFSETOF_FSBASE);

__uptr uk_plat_linuxu_tlsp_get(void);
void uk_plat_linuxu_tlsp_set(__uptr tlsp);

void uk_plat_linuxu_sysctx_store(struct uk_pal_sysctx *sysctx);
void uk_plat_linuxu_sysctx_load(struct uk_pal_sysctx *sysctx);
#endif

#endif /* __UK_PLAT_LINUXU_ARCH_SYSCTX_H__ */
