/*
 * Copyright (c) 2013-2018, ARM Limited and Contributors. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */
#include <asm_macros.S>
#include <footprint.h>
#include <log.h>
#include <platform_def.h>
.globl	footprint_set
.globl	footprint_clear
.globl	footprint_bit_set
.globl	footprint_clear_by_cpuid

	/*
	 * -----------------------------------------------------------------
	 * void footprint_set(enum footprint_type fp_type, uint32_t value)
	 *
	 * This function set footprint value of specific type and current CPU
	 * For low level debug
	 *
	 * In: X0 = footprint_type, X1 = value
	 * Out: N/A
	 * Clobber: X30, X0, X1, X2, X3, X13, X14, X15,
	 * -----------------------------------------------------------------
	 */
func footprint_set
	/* no sp, keep x0, x1 and x30 */
	mov x13, x0	/* footprint_type */
	mov x14, x1	/* value */
	mov x15, x30	/* LR */

	/*
	 * uint32_t my_cpuid = plat_my_core_pos();
	 * plat_my_core_pos
	 * Clobbers: x0 - x1 and x30
	 */
	bl plat_my_core_pos

	/*
	 * p_atf_log_ctrl->info.ptr_fp_pkg_start[fp_type].footprint[my_cpuid]
	 * ptr_fp_pkg_start[fp_type].footprint[my_cpuid] = value;
	 */

	/*
	 * Caculate offset from start address of footpring buffer
	 * CPU# (x1=PLATFORM_CORE_COUNT) * fp size((x2=4))
	 * (header (8) + fp_type_name (8)) (X3 =16)
	 */
	mov x1, #PLATFORM_CORE_COUNT
	mov x2, #PER_CPU_FOOTPRINT_SIZE
	mov x3, #SIZE_OF_HEADER_AND_NAME/* size of heaer(8) + name_string(8) */

	/* package size(x1) = PLATFORM_CORE_COUNT(x1) * 4(x2) + header&string (x3) */
	madd x1, x1, x2, x3
	/* footprint_type(x13) * package size (x1) */
	mul x1, x13, x1
	/* footprint start address of corresponding package (x1) = package start address + header */
	add x1, x1, x3
	/* footprint offset from start address of footprint buffer */
	/* cpuid(x0) * 4(x2) + (footprint start address of corresponding package)(x1) */
	madd x1, x0, x2, x1

	/* load & p_atf_log_ctrl->info.ptr_fp_pkg_start[0].footprint[0] */
	adr x0, p_atf_log_ctrl
	ldr x0, [x0]
	ldr x0, [x0, #FOOTPRINT_PACKAGE_OFFSET]

	/* package start address(x0) + offset(x1) */
	str w14, [x0, x1]
	mov x30, x15
	ret
endfunc footprint_set

	/*
	 * -----------------------------------------------------------------
	 * void footprint_bit_set(enum footprint_type fp_type, uint32_t bit_index)
	 *
	 * This function set footprint bit of specific type and current CPU
	 * For low level debug
	 *
	 * In: X0 = footprint_type, X1 = bit_index
	 * Out: N/A
	 * Clobber: X30, X0, X1, X2, X3, X13, X14, X15
	 * -----------------------------------------------------------------
	 */
func footprint_bit_set
	/* no sp, keep x0, x1 and x30 */
	mov x13, x0	/* footprint_type */
	mov x14, x1	/* bit_index */
	mov x15, x30	/* LR */

	/*
	 * uint32_t my_cpuid = plat_my_core_pos();
	 * plat_my_core_pos
	 * Clobbers: x0 - x1 and x30
	 */
	bl plat_my_core_pos
	/*
	 * p_atf_log_ctrl->info.ptr_fp_pkg_start[fp_type].footprint[my_cpuid]
	 * ptr_fp_pkg_start[fp_type].footprint[my_cpuid] = value;
	 * Caculate offset from start address of footpring buffer
	 * CPU# (x1=PLATFORM_CORE_COUNT) * fp size((x2=4))
	 * (header (8) + fp_type_name (8)) (X3 =16)
	 */
	mov x1, #PLATFORM_CORE_COUNT
	mov x2, #PER_CPU_FOOTPRINT_SIZE
	mov x3, #SIZE_OF_HEADER_AND_NAME	/* size of heaer(8) + name_string(8) */

	/* package size(x1) = PLATFORM_CORE_COUNT(x1) * 4(x2) + header&string (x3) */
	madd x1, x1, x2, x3
	/* footprint_type(x13) * package size (x1) */
	mul x1, x13, x1
	/* footprint start address of corresponding package (x1) = package start address + header */
	add x1, x1, x3
	/* footprint offset from start address of footprint buffer */
	/* cpuid(x0) * 4(x2) + (footprint start address of corresponding package)(x1) */
	madd x1, x0, x2, x1

	/* load & p_atf_log_ctrl->info.ptr_fp_pkg_start[0].footprint[0] */
	adr x0, p_atf_log_ctrl
	ldr x0, [x0]
	ldr x0, [x0, #FOOTPRINT_PACKAGE_OFFSET]

	/* w2 = 1 << bit_index(w14) */
	mov w2, #0x1
	lsl w2, w2, w14

	/* package start address(x0) + offset(x1) */
	ldr w14, [x0, x1]

	/* footprint(w14) = footprint(w14) | bit(w2) */
	orr w14, w14, w2

	/* package start address(x0) + offset(x1) */
	str w14, [x0, x1]

	mov x30, x15
	ret
endfunc footprint_bit_set

	/*
	 * -----------------------------------------------------------------
	 * void footprint_clear(enum footprint_type fp_type)
	 *
	 * This function clear footprint of specific type and current CPU
	 * For low level debug
	 *
	 * In: X0 = footprint_type
	 * Out: N/A
 	 * Clobber: X30, X0, X1, X2, X3, X13, X15
	 * -----------------------------------------------------------------
	 */
func footprint_clear
	/* no sp, keep x0 and x30 */
	mov x13, x0	/* footprint_type */
	mov x15, x30	/* LR */

	/*
	 * uint32_t my_cpuid = plat_my_core_pos();
	 * plat_my_core_pos
	 * Clobbers: x0 - x1 and x30
	 */
	bl plat_my_core_pos

	/*
	 * p_atf_log_ctrl->info.ptr_fp_pkg_start[fp_type].footprint[my_cpuid]
	 * ptr_fp_pkg_start[fp_type].footprint[my_cpuid] = value;
	 * Caculate offset from start address of footpring buffer
	 * CPU# (x1=PLATFORM_CORE_COUNT) * fp size((x2=4))
	 * (header (8) + fp_type_name (8)) (X3 =16)
	 */
	mov x1, #PLATFORM_CORE_COUNT
	mov x2, #PER_CPU_FOOTPRINT_SIZE
	mov x3, #SIZE_OF_HEADER_AND_NAME	/* size of heaer(8) + name_string(8) */

	/* package size(x1) = PLATFORM_CORE_COUNT(x1) * 4(x2) + header&string (x3) */
	madd x1, x1, x2, x3
	/* footprint_type(x13) * package size (x1) */
	mul x1, x13, x1
	/* footprint start address of corresponding package (x1) = package start address + header */
	add x1, x1, x3

	/*
	 * footprint offset from start address of footprint buffer
	 * cpuid(x0) * 4(x2) + (footprint start address of corresponding package)(x1)
	 */
	madd x1, x0, x2, x1

	/* load & p_atf_log_ctrl->info.ptr_fp_pkg_start[0].footprint[0] */
	adr x0, p_atf_log_ctrl
	ldr x0, [x0]
	ldr x0, [x0, #FOOTPRINT_PACKAGE_OFFSET]

	/* package start address(x0) + offset(x1) */
	str wzr, [x0, x1]
	mov x30, x15
	ret
endfunc footprint_clear

	/*
	 * -----------------------------------------------------------------
	 * void footprint_clear_by_cpuid(enum footprint_type fp_type, uint32_t cpuid)
	 *
	 * This function clear footprint of specific type and specific CPU
	 * For low level debug
	 *
	 * In: X0 = footprint_type, X1 = cpuid
	 * Out: N/A
	 * Clobber: X0, X1, X2, X3, X13, X14
	 * -----------------------------------------------------------------
	 */
func footprint_clear_by_cpuid
	/* no sp, keep x0, x1 and x30 */
	mov x13, x0	/* footprint_type */
	mov x14, x1	/* cpuid */

	/*
	 * p_atf_log_ctrl->info.ptr_fp_pkg_start[fp_type].footprint[my_cpuid]
	 * ptr_fp_pkg_start[fp_type].footprint[my_cpuid] = value;
	 * Caculate offset from start address of footpring buffer
	 * CPU# (x1=PLATFORM_CORE_COUNT) * fp size((x2=4))
	 * (header (8) + fp_type_name (8)) (X3 =16)
	 */
	mov x1, #PLATFORM_CORE_COUNT
	mov x2, #PER_CPU_FOOTPRINT_SIZE
	mov x3, #SIZE_OF_HEADER_AND_NAME	/* size of heaer(8) + name_string(8) */

	/* package size(x1) = PLATFORM_CORE_COUNT(x1) * 4(x2) + header&string (x3) */
	madd x1, x1, x2, x3
	/* footprint_type(x13) * package size (x1) */
	mul x1, x13, x1
	/* footprint start address of corresponding package (x1) = package start address + header */
	add x1, x1, x3
	/*
	 * footprint offset from start address of footprint buffer
	 * cpuid(x14) * 4 + (footprint start address of corresponding package)
	 */
	madd x1, x14, x2, x1

	/* load & p_atf_log_ctrl->info.ptr_fp_pkg_start[0].footprint[0] */
	adr x0, p_atf_log_ctrl
	ldr x0, [x0]
	ldr x0, [x0, #FOOTPRINT_PACKAGE_OFFSET]

	/* package start address(x0) + offset(x1) */
	str wzr, [x0, x1]
	ret
endfunc footprint_clear_by_cpuid
