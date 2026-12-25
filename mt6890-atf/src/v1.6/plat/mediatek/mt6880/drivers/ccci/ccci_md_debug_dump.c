/*
 * Copyright (c) 2019, ARM Limited and Contributors. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <platform_def.h>
#include <stdint.h>
#include "ccci_md_debug_dump.h"

/*
 * This file is generated.
 * From 20190903_Colgin_MDReg_remap.xlsx
 * With ap_md_reg_dump_code_gentool.py v0.1
 * Date 2020-07-20 13:01:05.287719
 */
uint64_t ccci_md_dbgsys_config(uint64_t reg_id, uint64_t value)
{
	switch (reg_id) {
	case MD_REG_PC_MONITOR_ADDR:
		mdsecure_write32(DBGSYS_PC_MONITOR_BASE + 0xC00, value); /* 0x0D11DC00 */
		break;
	case MD_REG_BUSMON_ADDR_0:
		mdsecure_write32(DBGSYS_BUSMON_1_BASE + 0x408, value); /* 0x0D138408 */
		break;
	case MD_REG_BUSMON_ADDR_1:
		mdsecure_write32(DBGSYS_BUSMON_0_BASE + 0x408, value); /* 0x0D108408 */
		break;
	case MD_REG_USIP_ADDR_0:
		mdsecure_write32(DBGSYS_USIP_0_BASE + 0xC, value); /* 0x0D13A00C */
		break;
	case MD_REG_USIP_ADDR_1:
		mdsecure_write32(DBGSYS_USIP_2_BASE + 0x68, value); /* 0x0D153068 */
		break;
	case MD_REG_USIP_ADDR_2:
		mdsecure_write32(DBGSYS_USIP_1_BASE + 0x408, value); /* 0x0D147408 */
		break;
	default:
		break;
	}

	return 0;
}
