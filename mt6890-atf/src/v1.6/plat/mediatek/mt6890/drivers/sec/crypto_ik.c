/* Copyright Statement:
 *
 * This software/firmware and related documentation ("MediaTek Software") are
 * protected under relevant copyright laws. The information contained herein
 * is confidential and proprietary to MediaTek Inc. and/or its licensors.
 * Without the prior written permission of MediaTek inc. and/or its licensors,
 * any reproduction, modification, use or disclosure of MediaTek Software,
 * and information contained herein, in whole or in part, shall be strictly prohibited.
 */
/* MediaTek Inc. (C) 2020. All rights reserved.
 *
 * BY OPENING THIS FILE, RECEIVER HEREBY UNEQUIVOCALLY ACKNOWLEDGES AND AGREES
 * THAT THE SOFTWARE/FIRMWARE AND ITS DOCUMENTATIONS ("MEDIATEK SOFTWARE")
 * RECEIVED FROM MEDIATEK AND/OR ITS REPRESENTATIVES ARE PROVIDED TO RECEIVER ON
 * AN "AS-IS" BASIS ONLY. MEDIATEK EXPRESSLY DISCLAIMS ANY AND ALL WARRANTIES,
 * EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE IMPLIED WARRANTIES OF
 * MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE OR NONINFRINGEMENT.
 * NEITHER DOES MEDIATEK PROVIDE ANY WARRANTY WHATSOEVER WITH RESPECT TO THE
 * SOFTWARE OF ANY THIRD PARTY WHICH MAY BE USED BY, INCORPORATED IN, OR
 * SUPPLIED WITH THE MEDIATEK SOFTWARE, AND RECEIVER AGREES TO LOOK ONLY TO SUCH
 * THIRD PARTY FOR ANY WARRANTY CLAIM RELATING THERETO. RECEIVER EXPRESSLY ACKNOWLEDGES
 * THAT IT IS RECEIVER'S SOLE RESPONSIBILITY TO OBTAIN FROM ANY THIRD PARTY ALL PROPER LICENSES
 * CONTAINED IN MEDIATEK SOFTWARE. MEDIATEK SHALL ALSO NOT BE RESPONSIBLE FOR ANY MEDIATEK
 * SOFTWARE RELEASES MADE TO RECEIVER'S SPECIFICATION OR TO CONFORM TO A PARTICULAR
 * STANDARD OR OPEN FORUM. RECEIVER'S SOLE AND EXCLUSIVE REMEDY AND MEDIATEK'S ENTIRE AND
 * CUMULATIVE LIABILITY WITH RESPECT TO THE MEDIATEK SOFTWARE RELEASED HEREUNDER WILL BE,
 * AT MEDIATEK'S OPTION, TO REVISE OR REPLACE THE MEDIATEK SOFTWARE AT ISSUE,
 * OR REFUND ANY SOFTWARE LICENSE FEES OR SERVICE CHARGE PAID BY RECEIVER TO
 * MEDIATEK FOR SUCH MEDIATEK SOFTWARE AT ISSUE.
 */

#include <stdio.h>
#include <mtk_plat_common.h>
#include <console.h>
#include <debug.h>
#include <string.h>
#include <plat_private.h>
#include <platform_def.h>
#include <crypto_ik.h>
#include <aes_export.h>
#include <key_derive.h>

uint32_t crypto_ik_proc(uint64_t x1, uint64_t x2, uint64_t x3, uint64_t *x4,
	uint64_t *x5, uint64_t *x6, uint64_t *x7)
{

	uint8_t src[CRYPTO_IK_MAX_SIZE] = {0};
	uint8_t dst[CRYPTO_IK_MAX_SIZE] = {0};
	uint8_t key[CRYPTO_IK_KEY_SIZE] = {0};
	uint8_t iv[CRYPTO_IK_IV_SIZE] = {CRYPTO_IK_IV};
	int32_t cnt;
	uint32_t data_size, ret;

	switch (x1 & 0xFFFFFFFF) {
	case CRYPTO_IK_ENCRYPT:
	case CRYPTO_IK_DECRYPT:
		break;
	default:
		CRYPTO_IK_ERR("Wrong command!!\n");
		break;
	}

	if (x2 > CRYPTO_IK_MAX_SIZE) {
		CRYPTO_IK_ERR("Wrong key size!!\n");
		return CRYPTO_IK_ERR_SIZE;
	}

	data_size = (uint32_t)x2;

	if (x3 != 0) {
		CRYPTO_IK_ERR("Wrong command!! Should be NULL\n");
		return CRYPTO_IK_ERR_CMD;
	}

	/* Copy value before operating */
	memcpy((uint64_t*)src + 0, x4, sizeof(uint64_t));
	memcpy((uint64_t*)src + 1, x5, sizeof(uint64_t));
	memcpy((uint64_t*)src + 2, x6, sizeof(uint64_t));
	memcpy((uint64_t*)src + 3, x7, sizeof(uint64_t));

	ret = seclib_key_derive(KEY_TYPE_MTK, key, KEY_SIZE_128);
	if (ret) {
		CRYPTO_IK_ERR("Derive fail, 0x%x\n", ret);
		return CRYPTO_IK_ERR_DERIVE;
	}

	ret = aes128ctr((uint64_t)key, (uint64_t)iv, src, data_size, dst);
	if (ret) {
		CRYPTO_IK_ERR("Aes fail, 0x%x\n", ret);
		return CRYPTO_IK_ERR_AES;
	}

	memcpy(x4, (uint64_t*)dst + 0, sizeof(uint64_t));
	memcpy(x5, (uint64_t*)dst + 1, sizeof(uint64_t));
	memcpy(x6, (uint64_t*)dst + 2, sizeof(uint64_t));
	memcpy(x7, (uint64_t*)dst + 3, sizeof(uint64_t));

	for (cnt = 0; cnt < CRYPTO_IK_MAX_SIZE; cnt++)
		CRYPTO_IK_DBG("dst[%d] 0x%x\n", cnt, *(dst + cnt));

	return ret;
}


