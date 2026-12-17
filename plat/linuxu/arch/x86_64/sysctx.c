/* SPDX-License-Identifier: BSD-3-Clause */

#include <uk/plat/linuxu/arch/sysctx.h>

void uk_plat_linuxu_sysctx_store(struct uk_pal_sysctx *sysctx)
{
 /* LINUXU uses FS for TLS; GS remains the zero-based single-CPU area. */
    sysctx->gsbase = 0;
    sysctx->fsbase = uk_plat_linuxu_tlsp_get();
}

void uk_plat_linuxu_sysctx_load(struct uk_pal_sysctx *sysctx)
{
    uk_plat_linuxu_tlsp_set(sysctx->fsbase);
}
