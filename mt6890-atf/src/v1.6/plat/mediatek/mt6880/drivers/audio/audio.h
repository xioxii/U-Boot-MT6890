/*
 * Copyright (c) 2019, ARM Limited and Contributors. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef __AUDIO_H__
#define __AUDIO_H__

#include <stdint.h>

/******************************************************************************
 *
 * FUNCTION DEFINATION

 ******************************************************************************/
int audio_smc_handler(uint64_t x1);

/******************************************************************************
 *
 * STRUCTURE DEFINATION

 ******************************************************************************/
enum MTK_AUDIO_SMC_CALL_OP {
	MTK_AUDIO_SMC_OP_INIT = 0,
	MTK_AUDIO_SMC_OP_DRAM_REQUEST,
	MTK_AUDIO_SMC_OP_DRAM_RELEASE,
	MTK_AUDIO_SMC_OP_FM_REQUEST,
	MTK_AUDIO_SMC_OP_FM_RELEASE,
	MTK_AUDIO_SMC_OP_ADSP_REQUEST,
	MTK_AUDIO_SMC_OP_ADSP_RELEASE,
	MTK_AUDIO_SMC_OP_NUM
};

#endif /* __AUDIO_H__ */
