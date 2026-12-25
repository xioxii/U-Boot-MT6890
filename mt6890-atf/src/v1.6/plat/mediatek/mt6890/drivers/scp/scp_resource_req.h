/*
 * Copyright (c) since 2019, ARM Limited and Contributors. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef __SCP_RESOURCE_REQ_H__
#define __SCP_RESOURCE_REQ_H__

enum SCP_REQ_R {
	SCP_REQ_26M = 0,
	SCP_REQ_IFR,
	SCP_REQ_SYSPLL,
	SCP_REQ_MAX,
};

int scp_smc_handler(uint64_t x1);

#endif /* __SCP_RESOURCE_REQ_H__ */
