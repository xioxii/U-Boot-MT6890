/*
 * Copyright (c) 2019, ARM Limited and Contributors. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <atf_control.h>
#include <footprint.h>
#include <log.h>
#include <mtk_sip_svc.h>
#include <platform_def.h>

int64_t atf_control(uint64_t x1, uint64_t x2, uint64_t x3, uint64_t x4,
	void *cookie, void *handle, uint64_t flags, struct smc_retval *pret_val)
{
	int64_t ret = ATF_RET_SUCCESS;

	switch (x1) {
	case ATF_OP_ID_GET_FOOTPRINT_BUF_INFO:
		get_footprint_info(pret_val);
		break;
	default:
		ret = ATF_RET_UNKNOWN;
		break;
	}
	return ret;
}
