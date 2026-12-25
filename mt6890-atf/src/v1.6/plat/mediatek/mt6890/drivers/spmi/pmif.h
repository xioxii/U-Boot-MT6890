/*
 * Copyright (c) 2020, ARM Limited and Contributors. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef __PMIF__H__
#define __PMIF__H__

#include <cassert.h>
#include <platform_def.h>
#include <stdint.h>

/* Read/write byte limitation, by platform */
#define PMIF_BYTECNT_MAX	2

/* These are offsets to registers in struct mt6880_pmif_regs */
#define SWINF_ACC		0x8C0
#define SWINF_WDATA		0x8C4
#define SWINF_RDATA		0x8D4
#define SWINF_VLD_CLR		0x8E4
#define SWINF_STA		0x8E8

struct mt6880_pmif_regs {
	uint32_t reserved0[560];
	uint32_t swinf_acc;	/* 0x8C0 */
	uint32_t swinf_wdata;	/* 0x8C4 */
	uint32_t reserved1[3];
	uint32_t swinf_rdata;	/* 0x8D4 */
	uint32_t reserved2[3];
	uint32_t swinf_vld_clr;	/* 0x8E4 */
	uint32_t swinf_sta;	/* 0x8E8 */
};

static struct mt6880_pmif_regs * const mtk_pmif = (void *)PMIF_SPMI_BASE;

CASSERT(SWINF_ACC == __builtin_offsetof(struct mt6880_pmif_regs, swinf_acc), \
	ASSERT_PMIF_SWINF_ACC_offset_mismatch);
CASSERT(SWINF_WDATA == __builtin_offsetof(struct mt6880_pmif_regs, swinf_wdata), \
	ASSERT_PMIF_SWINF_WDATA_offset_mismatch);
CASSERT(SWINF_RDATA == __builtin_offsetof(struct mt6880_pmif_regs, swinf_rdata), \
	ASSERT_PMIF_SWINF_RDATA_offset_mismatch);
CASSERT(SWINF_VLD_CLR == __builtin_offsetof(struct mt6880_pmif_regs, swinf_vld_clr), \
	ASSERT_PMIF_SWINF_VLD_CLR_offset_mismatch);
CASSERT(SWINF_STA == __builtin_offsetof(struct mt6880_pmif_regs, swinf_sta), \
	ASSERT_PMIF_SWINF_STA_offset_mismatch);
#endif
