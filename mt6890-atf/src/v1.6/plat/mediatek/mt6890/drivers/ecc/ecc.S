/*
 * Copyright (c) 2019, MediaTek Inc. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <cortex_deimos.h>
#include <asm_macros.S>

	.globl ft_ecc_clear_per_core
	.globl ft_ecc_check_per_core
	.globl ft_ecc_check_per_dsu
	.globl ft_ecc_clear_per_dsu
	.globl enable_core_ecc
	.globl enable_dsu_ecc
	.globl disable_core_ecc
	.globl disable_dsu_ecc

func ft_ecc_clear_per_core
	mov	x0, #0x0
	msr	s3_0_c5_c3_1, x0
	mov	x1, #0x0
	orr	x1, x1, #(0x1 << 22)
	orr	x1, x1, #(0x1 << 23)
	orr	x1, x1, #(0x1 << 25)
	orr	x1, x1, #(0x1 << 26)
	orr	x1, x1, #(0x1 << 27)
	orr	x1, x1, #(0x1 << 28)
	orr	x1, x1, #(0x1 << 29)
	orr	x1, x1, #(0x1 << 30)
	msr  	s3_0_c5_c4_2, x1
	ret
endfunc ft_ecc_clear_per_core

func ft_ecc_check_per_core
	mrs	x1, midr_el1
	ubfx	x1, x1, #MIDR_PN_SHIFT, #12

	mov	x0, #0x0
	msr	s3_0_c5_c3_1, x0
	mrs	x0, s3_0_c5_c4_2

	cmp	w1, #((CORTEX_DEIMOS_MIDR >> MIDR_PN_SHIFT) & MIDR_PN_MASK)
	bne	ca55_ecc_check_per_core

deimos_ecc_check_per_core:
	mov	x1, #0x0
	orr	x1, x1, #(0xF << 0)
	orr	x1, x1, #(0x1 << 23)
	orr	x1, x1, #(0x3 << 24)
	orr	x1, x1, #(0x1 << 29)
	and	x0, x1, x0
	b ft_ecc_check_per_core_end

ca55_ecc_check_per_core:
	mov	x1, #0x0
	orr	x1, x1, #(0xFF << 0)
	orr	x1, x1, #(0xFF << 8)
	orr	x1, x1, #(0x1 << 23)
	orr	x1, x1, #(0x3 << 24)
	orr	x1, x1, #(0x1 << 29)
	and	x0, x1, x0
	b ft_ecc_check_per_core_end

ft_ecc_check_per_core_end:
	ret
endfunc ft_ecc_check_per_core

func ft_ecc_clear_per_dsu
	mov	x0, #0x1
	msr	s3_0_c5_c3_1, x0
	mrs	x0, s3_0_c5_c4_2
	mov	x1, #0x0
	orr	x1, x1, #(0x1 << 22)
	orr	x1, x1, #(0x1 << 23)
	orr	x1, x1, #(0x1 << 25)
	orr	x1, x1, #(0x1 << 26)
	orr	x1, x1, #(0x1 << 27)
	orr	x1, x1, #(0x1 << 28)
	orr	x1, x1, #(0x1 << 29)
	orr	x1, x1, #(0x1 << 30)
	msr	s3_0_c5_c4_2, x1
	ret
endfunc ft_ecc_clear_per_dsu

func enable_core_ecc
	mov    x0, #0x0
	msr    s3_0_c5_c3_1, x0
	mrs    x0, s3_0_c5_c4_1
	orr    x0, x0, #0x01
	orr    x0, x0, #0x04
	orr    x0, x0, #0x08
	orr    x0, x0, #0x100
	msr    s3_0_c5_c4_1, x0
	ret
endfunc enable_core_ecc

func enable_dsu_ecc
	mov	x0, #0x1
	msr	s3_0_c5_c3_1, x0
	mrs	x0, s3_0_c5_c4_1
	orr	x0, x0, #0x01
	orr	x0, x0, #0x04
	orr	x0, x0, #0x08
	orr	x0, x0, #0x100
	msr	s3_0_c5_c4_1, x0
	ret
endfunc enable_dsu_ecc

func disable_core_ecc
	mov	x0, #0x0
	msr	s3_0_c5_c3_1, x0
	mrs	x0, s3_0_c5_c4_1
	mov	x1, #0x0
	msr	s3_0_c5_c4_1, x1
	ret
endfunc disable_core_ecc

func disable_dsu_ecc
	mov	x0, #0x1
	msr	s3_0_c5_c3_1, x0
	mrs	x0, s3_0_c5_c4_1
	mov	x1, #0x0
	msr	s3_0_c5_c4_1, x1
	ret
endfunc disable_dsu_ecc
