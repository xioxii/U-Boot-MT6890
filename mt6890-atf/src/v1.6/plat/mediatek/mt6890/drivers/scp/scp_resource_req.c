/*
 * Copyright (c) since 2019, ARM Limited and Contributors. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */
#include <stdint.h>
#include <mt_lp_rq.h>
#include <scp_resource_req.h>

int init_status = 1;
struct  mt_lp_resource_user scp_res_user;

void scp_init(void)
{
	/* user register initialize once */
	/* first parameter, for setting user identify name */
	/* second parameter, for getting user instance */
	/* return value, 0: success, -1: fail */
	init_status = mt_lp_resource_user_register("SCP", &scp_res_user);
}

int scp_smc_handler(uint64_t x1)
{
	uint32_t req_r = (uint32_t) x1;
	uint32_t req_list = 0;
	int ret = 0;
	int i;

	if (init_status)
		scp_init();

	if (!init_status) {
		for (i = 0; i < SCP_REQ_MAX; i++) {
			req_r = x1 >> i;
			if (req_r & 0x1) {
				switch (i) {
				case SCP_REQ_26M:
					req_list |= MT_LP_RQ_26M;
					break;
				case SCP_REQ_IFR:
					req_list |= MT_LP_RQ_INFRA;
					break;
				case SCP_REQ_SYSPLL:
					req_list |= MT_LP_RQ_SYSPLL;
					break;
				default:
					break;
				}
			}
		}

		if (req_list)
			ret = scp_res_user.request(&scp_res_user, req_list);
		else
			ret = scp_res_user.release(&scp_res_user);
	}

	return ret;
}

