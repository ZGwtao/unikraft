/* SPDX-License-Identifier: BSD-3-Clause */

int _ukplat_mem_mappings_init(void)
{
    return 0;
}

/*
 * Linux constructs the process address space. Unikraft has no boot page
 * table to trim or replace.
 */
int ukplat_mem_init(void)
{
    return 0;
}