/* Copyright 2026, UNSW
 * SPDX-License-Identifier: BSD-3-Clause */
.section .text.start,"ax"
.global _start
.type _start,@function
_start:
    xor %rbp, %rbp
    and $-16, %rsp
    call linuxu_start
    ud2
.size _start, .-_start
.global linuxu_sigreturn
.type linuxu_sigreturn,@function
linuxu_sigreturn:
    mov $15, %rax
    syscall
    ud2
.size linuxu_sigreturn, .-linuxu_sigreturn
.section .note.GNU-stack,"",@progbits
