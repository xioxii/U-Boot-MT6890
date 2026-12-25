/*
 * Copyright (c) 2019, ARM Limited and Contributors. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <stdint.h>
#include "ccci_secure_common.h"
#include "ccci_md_debug_dump.h"
#include "ccci_md_hw_remap.h"
#include "ccci_md_clock_request.h"
#include "ccci_md_power_dispatch.h"

#define CCCI_SECURE_RET_VALUE_KERNEL 0xfffffffffffffff0
#define CCCI_SECURE_RET_VALUE_LK 0xfffffffffffffff1

uint64_t ccci_secure_request_dispatch_kernel(uint64_t arg0,
		uint64_t arg1, uint64_t arg2, uint64_t arg3,
		uint64_t *ret1, uint64_t *ret2, uint64_t *ret3)
{
	uint64_t ret0 = CCCI_SECURE_RET_VALUE_KERNEL;
	uint64_t request_id = arg0;

	switch (request_id) {
	case MD_DBGSYS_REG_DUMP:
		ret0 = ccci_md_dbgsys_config(arg1, arg2);
		break;
	case MD_CLOCK_REQUEST:
		ret0 = ccci_md_clock_request(arg1, arg2);
		break;
	case MD_POWER_CONFIG:
		ret0 = md_power_config_kernel(arg1, arg2, arg3, ret1, ret2, ret3);
		break;
	case MD_FLIGHT_MODE_SET:
		ret0 = md_flight_mode_set(arg1, arg2, arg3, ret1, ret2, ret3);
	default:
		break;
	}
	return ret0;
}

uint64_t ccci_secure_request_dispatch_lk(uint64_t arg0,
		uint64_t arg1, uint64_t arg2, uint64_t arg3,
		uint64_t *ret1, uint64_t *ret2, uint64_t *ret3)
{
	uint64_t ret0 = CCCI_SECURE_RET_VALUE_LK;
	uint64_t request_id = arg0;

	switch (request_id) {
	case MD_BANK0_HW_REMAP:
		md_bank0_hw_remap(arg1, arg2, ret1, ret2, ret3);
		break;

	case MD_BANK1_HW_REMAP:
		ret0 = md_bank1_hw_remap(arg1, arg2, ret1, ret2, ret3);
		break;

	case MD_BANK4_HW_REMAP:
		md_bank4_hw_remap(arg1, arg2, arg3, ret1);
		break;

	case MD_SIB_HW_REMAP:
		md_sib_hw_remap(arg1, arg2, ret1, ret2, ret3);
		break;
	case MD_POWER_CONFIG:
		ret0 = md_power_config_lk(arg1, arg2, arg3, ret1, ret2, ret3);
		break;
	default:
		break;
	}
	return ret0;
}
