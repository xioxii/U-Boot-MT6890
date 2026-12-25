/*
 * Copyright (c) 2019, ARM Limited and Contributors. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <debug.h>
#include <errno.h>
#include <mt_lp_rq.h>
#include <mt_lp_api.h>
#include <audio.h>
#include <stdbool.h>

bool init_done;
struct  mt_lp_resource_user audio_res_user;

int audio_smc_handler(uint64_t x1)
{
	uint32_t request_ops;
	int ret = -1;

	request_ops = (uint32_t)x1;

	if (request_ops == MTK_AUDIO_SMC_OP_INIT) {
		/* user register initialize once */
		/* first parameter, for setting user identify name */
		/* second parameter, for getting user instance */
		/* return value, 0: success, -1: fail */
		ret = mt_lp_resource_user_register("AUDIO", &audio_res_user);
		if (!ret)
			init_done = true;
		else
			init_done = false;
	} else if (init_done) {
		switch (request_ops) {
		case MTK_AUDIO_SMC_OP_DRAM_REQUEST:
			ret = audio_res_user.request(&audio_res_user, MT_LP_RQ_DRAM);
			break;
		case MTK_AUDIO_SMC_OP_DRAM_RELEASE:
			ret = audio_res_user.release(&audio_res_user);
			break;
		case MTK_AUDIO_SMC_OP_FM_REQUEST:
			ret = mt_audio_update(FM_AUDIO_ENTER);
			break;
		case MTK_AUDIO_SMC_OP_FM_RELEASE:
			ret = mt_audio_update(FM_AUDIO_LEAVE);
			break;
		case MTK_AUDIO_SMC_OP_ADSP_REQUEST:
			ret = mt_audio_update(AUDIO_DSP_ENTER);
			break;
		case MTK_AUDIO_SMC_OP_ADSP_RELEASE:
			ret = mt_audio_update(AUDIO_DSP_LEAVE);
			break;
		default:
			ERROR("%s, unknown request_ops = %x\n", __func__, request_ops);
			break;
		}
	} else {
		ERROR("%s, Wrong request_ops, request_ops = %x, init_done = %d\n",
		      __func__, request_ops, init_done);
		ret = -EIO;
	}

	INFO("%s, request_ops = %x, init_done = %d, ret = %d\n",
	     __func__, request_ops, init_done, ret);
	return ret;
}
