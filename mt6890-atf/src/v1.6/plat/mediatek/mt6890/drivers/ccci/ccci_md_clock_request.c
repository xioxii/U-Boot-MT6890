/*
 * Copyright (c) 2019, ARM Limited and Contributors. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <stdint.h>
#include <stddef.h>
#include <mt_lp_api.h>
#include "ccci_md_clock_request.h"


uint64_t ccci_md_clock_request(uint64_t reg_id, uint64_t value)
{
	unsigned int ret = 0;

	switch (reg_id) {
	case MD_REG_AP_MDSRC_REQ:
		if (value)
			mt_ccci_hwctrl(CCCI_AP_MDSRC_REQUEST);
		else
			mt_ccci_hwctrl(CCCI_AP_MDSRC_RELEASE);
		break;

	case MD_REG_AP_MDSRC_ACK:
		ret = mt_ccci_hwctrl(CCCI_AP_MDSRC_ACK);
		break;

	case MD_REG_AP_MDSRC_SETTLE:
		ret = mt_ccci_hwctrl(CCCI_AP_MDSRC_GET_SETTLE);
		break;

	default:
		break;
	}

	return ret;
}
