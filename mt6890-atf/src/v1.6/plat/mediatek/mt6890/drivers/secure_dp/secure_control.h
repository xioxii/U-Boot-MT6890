/*
 * Copyright (c) 2019, ARM Limited and Contributors. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef __SECURE_CONTROL_H__
#define __SECURE_CONTROL_H__

#include <platform_def.h>
#include <mtk_gic_v3_main.h>
#include <xlat_tables_v2.h>

#define ERR_OK                              0x0
#define ERR_SECDP_BUF_ADDR_INVALID          0x0010A000
#define ERR_SECDP_BUF_OVERFLOW              0x0010A001
#define ERR_SECDP_BUF_ALLOC_MEM_FAIL        0x0010A002
#define ERR_SECDP_INVALID_STATUS            0x0010A003
#define ERR_SECDP_INVALID_LABEL             0x0010A010
#define ERR_SECDP_INVALID_CIPHER_TYPE       0x0010A011
#define ERR_SECDP_INVALID_CIPHER_MODE       0x0010A012
#define ERR_SECDP_INVALID_PADDING           0x0010A013
#define ERR_SECDP_INVALID_IN_DATA           0x0010A014
#define ERR_SECDP_INVALID_OUT_BUFFER        0x0010A015
#define ERR_SECDP_INVALID_OUT_BUFFER_SIZE   0x0010A016
#define ERR_SECDP_VERIFY_PADDING_ERROR      0x0010A017
#define ERR_SECDP_VERIFY_HEADER_ERROR       0x0010A018
#define ERR_SECDP_INVALID_ACTION            0x0010A030

/*
 * SiP wrapper to dispatch events
 */
uint32_t sec_dispatch(uint64_t x1, uint64_t x2,
                    uint64_t x3, uint64_t x4,
                    uint64_t *x6);


#endif /* __SECURE_CONTROL_H__ */

