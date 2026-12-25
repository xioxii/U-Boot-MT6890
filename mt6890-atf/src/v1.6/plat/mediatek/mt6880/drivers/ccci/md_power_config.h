/*
 * Copyright (c) 2019, ARM Limited and Contributors. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef __MD_POWER_CONFIG_H__
#define __MD_POWER_CONFIG_H__

extern uint64_t lk_boot_up_md(uint64_t arg1, uint64_t arg2,
		uint64_t *ret1, uint64_t *ret2,
		uint64_t *ret3);
extern uint64_t lk_boot_up_md_for_ungate(uint64_t arg1, uint64_t arg2,
		uint64_t *ret1, uint64_t *ret2,
		uint64_t *ret3);
extern uint64_t kernel_boot_up_md(uint64_t arg1, uint64_t arg2,
		uint64_t *ret1, uint64_t *ret2,
		uint64_t *ret3);
extern uint64_t kernel_check_md_done(uint64_t arg1, uint64_t arg2,
		uint64_t *ret1, uint64_t *ret2,
		uint64_t *ret3);
extern uint64_t kernel_check_md_flag(uint64_t arg1, uint64_t arg2,
		uint64_t *ret1, uint64_t *ret2,
		uint64_t *ret3);
extern uint64_t dump_md_boot_status(uint64_t arg1, uint64_t arg2,
		uint64_t *ret1, uint64_t *ret2,
		uint64_t *ret3);
extern uint64_t lk_md_bypass_brom(uint64_t arg1, uint64_t arg2,
		uint64_t *ret1, uint64_t *ret2,
		uint64_t *ret3);
#endif
