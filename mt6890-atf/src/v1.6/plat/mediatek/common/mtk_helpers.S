/*
 * Copyright (c) 2013-2018, ARM Limited and Contributors. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */
#include <asm_macros.S>
#include <platform_def.h>

.globl	mtk_assert
.globl	plat_panic_handler

.weak   plat_by_soc_panic_handler

.section .rodata.mtk_helpers, "aS"

#define ATF_RAM_DUMP_LOCK_PATTERN	0x5ac8
#define ATF_RAM_DUMP_START_FLAG		0xa7fd07eea7fd07ee
#define ATF_RAM_DUMP_END_FLAG 		0xe1de2de3de4de5d6
#define ATF_RAM_DUMP_BAD_FLAG		0xbadbadbadbadbadb

assert_msg:
	.asciz "ASSERT: %s <%d> : %s\n"

	.macro ram_dump
	/* See if ram dump is done by other CPUs*/
	mov	w2, #ATF_RAM_DUMP_LOCK_PATTERN
	adr	x0, atf_ram_dump_lock
	ldr	w1, [x0]
	cmp	w1, w2
	b.eq	done
	str	w2, [x0]
	/* Disable MMU, which imply cache flush & invalidate */
	bl disable_mmu_el3
	/* Sanity check ram dump base address and size */
	/* x22=ram dump base, x23=ram dump size, x24=flag, x25=ram dump end address */
	adr 	x22, atf_ram_dump_base
	ldr 	x22, [x22]
	adr 	x23, atf_ram_dump_size
	ldr 	x23, [x23]
	sub	x23, x23, #8
	add	x25, x22, x23

	ldr   x2, =DRAM_EMI_BASE
	cmp	x22, x2
	b.hi	start		/*if(atf_ram_dump_base > DRAM_EMI_BASE){jump start:}*/

	b	done
start:
	ldr	x24, =ATF_RAM_DUMP_START_FLAG
	str	x24, [x25]
	/* x20=RAM1 size, x21=RAM2 size */
	mov	x0, x23
	ldr 	x1, =BL31_TZRAM_SIZE
/*	ldr 	x2, =TZRAM2_SIZE */
	cmp x0, x1
	/* if(atf_ram_dump_size > BL31_TZRAM_SIZE) */
	/* x20=BL31_TZRAM_SIZE else x20=atf_ram_dump_size */
	b.ls	1f
	mov x20, x1
/*	sub	x0, x0, x1 */
/*	cmp	x0, x2 */
	/* if((atf_ram_dump_size-BL31_TZRAM_SIZE) > TZRAM2_SIZE) */
	/* x21=TZRAM2_SIZE else x21=atf_ram_dump_size-BL31_TZRAM_SIZE */
/*	b.ls	2f */
/*	mov	x21, x2 */
	b 3f
1:
	mov x20, x0
/*	mov x21, #0	*/
	b 3f
2:
/*	mov x21, x0 */
3:
	mov	x0, x22
	ldr 	x1, =BL31_BASE
	mov	x2, x20
	bl	memcpy16
/*	ldr 	x1,=TZRAM2_BASE */
/*	mov	x2, x21	*/
/*	bl	memcpy16	*/
	ldr	x24, =ATF_RAM_DUMP_END_FLAG
	str	x24, [x25]
done:
	.endm

/* weak function for hook per soc panic handler */
func plat_by_soc_panic_handler
	ret
endfunc plat_by_soc_panic_handler

func mtk_assert
	stp	x29, x30, [sp, #-16]!
	stp	x4, x5, [sp, #-16]!
	stp	x6, x7, [sp, #-16]!
	stp	x8, x9, [sp, #-16]!
	stp	x10, x11, [sp, #-16]!
	stp	x12, x13, [sp, #-16]!
	stp	x14, x15, [sp, #-16]!
	stp	x16, x17, [sp, #-16]!
	stp	x18, x19, [sp, #-16]!
	mov x1, x0
	adr	x0, assert_msg
	bl tf_log
	bl plat_rgu_dump_reg
	ldp	x18, x19, [sp],#16
	ldp	x16, x17, [sp],#16
	ldp	x14, x15, [sp],#16
	ldp	x12, x13, [sp],#16
	ldp	x10, x11, [sp],#16
	ldp	x8, x9, [sp],#16
	ldp	x6, x7, [sp],#16
	ldp	x4, x5, [sp],#16
	ldp	x29, x30, [sp],#16
	ldp	x2, x3, [sp],#16
	ldp	x0, x1, [sp],#16
	b el3_panic
endfunc mtk_assert

/* weak function for hook panic handler by chip*/
func plat_panic_handler
#ifdef MTK_ATF_RAM_DUMP
	/* Full ram dump */
	ram_dump
#endif

	bl plat_by_soc_panic_handler
dead_loop:
	wfi
	b	dead_loop
endfunc plat_panic_handler
