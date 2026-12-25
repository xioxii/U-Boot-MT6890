/*
 * Copyright (c) 2019, ARM Limited and Contributors. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef __APUSYS_H__
#define __APUSYS_H__

#include <stdint.h>
#include <apusys_devapc.h>

/******************************************************************************
 *
 * FUNCTION DEFINATION

 ******************************************************************************/
int32_t apusys_smc_handler(uint64_t x1);
int32_t apusys_kernel_ctrl(uint64_t x1, uint64_t x2, uint64_t x3, uint64_t x4,
							uint32_t *ret1);

/******************************************************************************
 *
 * STRUCTURE DEFINATION

 ******************************************************************************/
enum MTK_APUSYS_SMC_CALL_OP {
	MTK_APUSYS_SMC_OP_DEVAPC_INIT = 0,
	MTK_APUSYS_SMC_OP_NUM
};

enum MTK_APUSYS_KERNEL_OP {
	MTK_APUSYS_KERNEL_OP_REVISER_SET_BOUNDARY = 0,
	MTK_APUSYS_KERNEL_OP_SET_AO_DBG_SEL,
	MTK_APUSYS_KERNEL_OP_REVISER_CHK_VALUE,
	MTK_APUSYS_KERNEL_OP_REVISER_SET_DEFAULT_IOVA,
	MTK_APUSYS_KERNEL_OP_REVISER_GET_INTERRUPT_STATUS,
	MTK_APUSYS_KERNEL_OP_REVISER_SET_CONTEXT_ID,
	MTK_APUSYS_KERNEL_OP_REVISER_SET_REMAP_TABLE,
	MTK_APUSYS_KERNEL_OP_NUM
};

#endif /* __APUSYS_H__ */
