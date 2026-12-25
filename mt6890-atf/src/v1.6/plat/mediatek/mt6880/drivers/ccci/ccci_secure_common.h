/*
 * Copyright (c) 2019, ARM Limited and Contributors. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef __CCCI_SECURE_COMMON_H__
#define __CCCI_SECURE_COMMON_H__

enum CCCI_SECURE_REQ_ID {
	MD_DBGSYS_REG_DUMP = 0,
	MD_BANK0_HW_REMAP,
	MD_BANK1_HW_REMAP,
	MD_BANK4_HW_REMAP,
	MD_SIB_HW_REMAP,
	MD_CLOCK_REQUEST,
	MD_POWER_CONFIG,
	MD_FLIGHT_MODE_SET,
};

extern uint64_t ccci_secure_request_dispatch_kernel(uint64_t arg0,
		uint64_t arg1, uint64_t arg2, uint64_t arg3,
		uint64_t *ret1, uint64_t *ret2, uint64_t *ret3);

extern uint64_t ccci_secure_request_dispatch_lk(uint64_t arg0,
		uint64_t arg1, uint64_t arg2, uint64_t arg3,
		uint64_t *ret1, uint64_t *ret2, uint64_t *ret3);

#endif
