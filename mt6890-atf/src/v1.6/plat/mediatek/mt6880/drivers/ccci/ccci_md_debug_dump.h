/*
 * Copyright (c) 2019, ARM Limited and Contributors. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

/*
 * This file is generated.
 * From 20190903_Colgin_MDReg_remap.xlsx
 * With ap_md_reg_dump_code_gentool.py v0.1
 * Date 2020-07-20 13:01:05.286734
 */
#ifndef __CCCI_MD_DEBUG_DUMP_H__
#define __CCCI_MD_DEBUG_DUMP_H__

#include <mmio.h>

enum MD_REG_ID {
	MD_REG_PC_MONITOR_ADDR = 0,
	MD_REG_BUSMON_ADDR_0,
	MD_REG_BUSMON_ADDR_1,
	MD_REG_USIP_ADDR_0,
	MD_REG_USIP_ADDR_1,
	MD_REG_USIP_ADDR_2,
};

#define mdsecure_write32(addr, value) \
	mmio_write_32(addr, value)

uint64_t ccci_md_dbgsys_config(uint64_t reg_id, uint64_t value);

#endif
