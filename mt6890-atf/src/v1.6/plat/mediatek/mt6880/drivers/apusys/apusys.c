/*
 * Copyright (c) 2019, ARM Limited and Contributors. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <debug.h>
#include <errno.h>
#include <apusys.h>
#include <apusys_devapc.h>

int32_t apusys_smc_handler(uint64_t x1)
{
	uint32_t request_ops;
	int32_t ret = -1;

	request_ops = (uint32_t)x1;

	switch (request_ops) {
	case MTK_APUSYS_SMC_OP_DEVAPC_INIT:
		ret = start_apusys_devapc();
		break;
	default:
		ERROR("%s, unknown request_ops = %x\n", __func__, request_ops);
		ret = -EIO;
		break;
	}

	INFO("%s, request_ops = %x, ret = %d\n", __func__, request_ops, ret);
	return ret;
}

int32_t apusys_kernel_ctrl(uint64_t x1, uint64_t x2, uint64_t x3, uint64_t x4,
							uint32_t *ret1)
{
	uint32_t request_ops;
	int32_t ret = -1;

	request_ops = (uint32_t)x1;

	switch (request_ops) {
	case MTK_APUSYS_KERNEL_OP_REVISER_SET_BOUNDARY:
		ret = apusys_kernel_reviser_set_boundary((uint32_t)x2,
											(uint32_t)x3, (uint32_t)x4);
		break;
	case MTK_APUSYS_KERNEL_OP_SET_AO_DBG_SEL:
		ret = apusys_kernel_set_ao_dbg_sel((uint32_t)x2);
	case MTK_APUSYS_KERNEL_OP_REVISER_SET_DEFAULT_IOVA:
		ret = apusys_kernel_reviser_set_default_iova((uint32_t)x2);
		break;
	case MTK_APUSYS_KERNEL_OP_REVISER_GET_INTERRUPT_STATUS:
		ret = apusys_kernel_reviser_get_interrupt_status((uint32_t)x2, ret1);
		break;
	case MTK_APUSYS_KERNEL_OP_REVISER_SET_CONTEXT_ID:
		ret = apusys_kernel_reviser_set_context_id((uint32_t)x2, (uint32_t)x3);
		break;
	case MTK_APUSYS_KERNEL_OP_REVISER_SET_REMAP_TABLE:
		ret = apusys_kernel_reviser_set_remap_table((uint32_t)x2,
											(uint32_t)x3, (uint32_t)x4);
		break;
	case MTK_APUSYS_KERNEL_OP_REVISER_CHK_VALUE:
		ret = apusys_kernel_reviser_chk_value((uint32_t)x2, ret1);
		break;
	default:
		ERROR("%s, unknown request_ops = %x\n", __func__, request_ops);
		ret = -EIO;
		break;
	}

	return ret;
}
