/*
 * Copyright (c) 2019, ARM Limited and Contributors. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef __CCCI_MD_HW_REMAP_H__
#define __CCCI_MD_HW_REMAP_H__

extern uint64_t md_bank0_hw_remap(uint64_t lo32_addr, uint64_t hi32_addr,
		uint64_t *ret1, uint64_t *ret2, uint64_t *ret3);
extern uint64_t md_bank1_hw_remap(uint64_t lo32_addr, uint64_t hi32_addr,
		uint64_t *ret1, uint64_t *ret2, uint64_t *ret3);
extern uint64_t md_bank4_hw_remap(uint64_t lo32_addr, uint64_t hi32_addr,
		uint64_t slot, uint64_t *ret1);
extern uint64_t md_sib_hw_remap(uint64_t lo32_addr, uint64_t hi32_addr,
		uint64_t *ret1, uint64_t *ret2, uint64_t *ret3);

#endif

