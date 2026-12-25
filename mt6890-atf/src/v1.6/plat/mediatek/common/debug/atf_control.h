/*
 * Copyright (c) 2019, ARM Limited and Contributors. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef __ATF_CONTROL_H__
#define __ATF_CONTROL_H__

#include <mtk_sip_svc.h>

#define ATF_OP_ID_GET_FOOTPRINT_BUF_INFO	(0x0)


#define ATF_RET_SUCCESS 0
#define ATF_RET_UNKNOWN -1
/*
 * ATF CO wrapper to set tee_sanity intr pending.
 *
 * For op_id: TEE_OP_ID_SET_PENDING used
 */
int64_t atf_control(uint64_t x1, uint64_t x2, uint64_t x3,
	uint64_t x4, void *cookie, void *handle, uint64_t flags,
	struct smc_retval *ret_val);
#endif /* __ATF_CONTROL_H__ */
