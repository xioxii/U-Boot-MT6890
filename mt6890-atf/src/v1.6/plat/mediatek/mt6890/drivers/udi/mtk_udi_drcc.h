/* Copyright Statement:
 *
 * This software/firmware and related documentation ("MediaTek Software") are
 * protected under relevant copyright laws. The information contained herein is
 * confidential and proprietary to MediaTek Inc. and/or its licensors. Without
 * the prior written permission of MediaTek inc. and/or its licensors, any
 * reproduction, modification, use or disclosure of MediaTek Software, and
 * information contained herein, in whole or in part, shall be strictly
 * prohibited.
 *
 * MediaTek Inc. (C) 2016. All rights reserved.
 *
 * BY OPENING THIS FILE, RECEIVER HEREBY UNEQUIVOCALLY ACKNOWLEDGES AND AGREES
 * THAT THE SOFTWARE/FIRMWARE AND ITS DOCUMENTATIONS ("MEDIATEK SOFTWARE")
 * RECEIVED FROM MEDIATEK AND/OR ITS REPRESENTATIVES ARE PROVIDED TO RECEIVER
 * ON AN "AS-IS" BASIS ONLY. MEDIATEK EXPRESSLY DISCLAIMS ANY AND ALL
 * WARRANTIES, EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE IMPLIED
 * WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE OR
 * NONINFRINGEMENT. NEITHER DOES MEDIATEK PROVIDE ANY WARRANTY WHATSOEVER WITH
 * RESPECT TO THE SOFTWARE OF ANY THIRD PARTY WHICH MAY BE USED BY,
 * INCORPORATED IN, OR SUPPLIED WITH THE MEDIATEK SOFTWARE, AND RECEIVER AGREES
 * TO LOOK ONLY TO SUCH THIRD PARTY FOR ANY WARRANTY CLAIM RELATING THERETO.
 * RECEIVER EXPRESSLY ACKNOWLEDGES THAT IT IS RECEIVER'S SOLE RESPONSIBILITY TO
 * OBTAIN FROM ANY THIRD PARTY ALL PROPER LICENSES CONTAINED IN MEDIATEK
 * SOFTWARE. MEDIATEK SHALL ALSO NOT BE RESPONSIBLE FOR ANY MEDIATEK SOFTWARE
 * RELEASES MADE TO RECEIVER'S SPECIFICATION OR TO CONFORM TO A PARTICULAR
 * STANDARD OR OPEN FORUM. RECEIVER'S SOLE AND EXCLUSIVE REMEDY AND MEDIATEK'S
 * ENTIRE AND CUMULATIVE LIABILITY WITH RESPECT TO THE MEDIATEK SOFTWARE
 * RELEASED HEREUNDER WILL BE, AT MEDIATEK'S OPTION, TO REVISE OR REPLACE THE
 * MEDIATEK SOFTWARE AT ISSUE, OR REFUND ANY SOFTWARE LICENSE FEES OR SERVICE
 * CHARGE PAID BY RECEIVER TO MEDIATEK FOR SUCH MEDIATEK SOFTWARE AT ISSUE.
 *
 * The following software/firmware and/or related documentation ("MediaTek
 * Software") have been modified by MediaTek Inc. All revisions are subject to
 * any receiver's applicable license agreements with MediaTek Inc.
 */
/*
 * @file    mt_udi.h
 * @brief   Driver for UDI interface define
 *
 */
#ifndef _MTK_UDI_DRCC_H
#define _MTK_UDI_DRCC_H

#include <mtk_udi_api.h>
/*
 * bit operation
 */

/* #define udi_reg_read(addr)			ptp3_reg_read(addr)
 * #define udi_reg_write(addr, val)		ptp3_reg_write(addr, val)
 *
 * #define ptp3_reg_read(addr)			mmio_read_32(addr)
 * #define ptp3_reg_write(addr, val)	mmio_write_32(addr, val)
 *
 * #define ptp3_shift(val, bits, shift) \
 * ((val & (((unsigned int)0x1 << bits) - 1)) << shift)
 * #define ptp3_reg_write_bits(addr, val, bits, shift) \
 * ptp3_reg_write(addr, ((ptp3_reg_read(addr) & ~(ptp3_shift((unsigned int)0xffffffff, \
 * bits, shift))) | ptp3_shift(val, bits, shift)))
 * #define ptp3_reg_read_bits(addr, bits, shift) \
 * ((ptp3_reg_read(addr) >> shift) & (((unsigned int)0x1 << bits) - 1))
 */
/* ptp3 Register Definition */
/* #define UDI_PTP3_UDI_REG                    (0x0C53a220) */

/* BIG CPU UDI REG definition*/
#define BIG_CPU4_UDI_REG                       (0x0c532300)
#define BIG_CPU5_UDI_REG                       (0x0c532B00)
#define BIG_CPU6_UDI_REG                       (0x0c533300)
#define BIG_CPU7_UDI_REG                       (0x0c533B00)

#define cpu4_rg_sw_tck_w(val)  ptp3_reg_write_bits(BIG_CPU4_UDI_REG, val, 4, 0)
#define cpu4_rg_sw_tck_r()     ptp3_reg_read_bits(BIG_CPU4_UDI_REG, 4, 0)
#define cpu4_rg_sw_tdi_w(val)  ptp3_reg_write_bits(BIG_CPU4_UDI_REG, val, 1, 4)
#define cpu4_rg_sw_tdi_r()     ptp3_reg_read_bits(BIG_CPU4_UDI_REG, 1, 4)
#define cpu4_rg_sw_tms_w(val)  ptp3_reg_write_bits(BIG_CPU4_UDI_REG, val, 1, 5)
#define cpu4_rg_sw_tms_r()     ptp3_reg_read_bits(BIG_CPU4_UDI_REG, 1, 5)
#define cpu4_rg_sw_trst_w(val) ptp3_reg_write_bits(BIG_CPU4_UDI_REG, val, 1, 6)
#define cpu4_rg_sw_trst_r()    ptp3_reg_read_bits(BIG_CPU4_UDI_REG, 1, 6)
#define cpu4_rg_sw_tdo_w(val)  ptp3_reg_write_bits(BIG_CPU4_UDI_REG, val, 4, 7)
#define cpu4_rg_sw_tdo_r()     ptp3_reg_read_bits(BIG_CPU4_UDI_REG, 4, 7)

#define cpu5_rg_sw_tck_w(val)  ptp3_reg_write_bits(BIG_CPU5_UDI_REG, val, 4, 0)
#define cpu5_rg_sw_tck_r()     ptp3_reg_read_bits(BIG_CPU5_UDI_REG, 4, 0)
#define cpu5_rg_sw_tdi_w(val)  ptp3_reg_write_bits(BIG_CPU5_UDI_REG, val, 1, 4)
#define cpu5_rg_sw_tdi_r()     ptp3_reg_read_bits(BIG_CPU5_UDI_REG, 1, 4)
#define cpu5_rg_sw_tms_w(val)  ptp3_reg_write_bits(BIG_CPU5_UDI_REG, val, 1, 5)
#define cpu5_rg_sw_tms_r()     ptp3_reg_read_bits(BIG_CPU5_UDI_REG, 1, 5)
#define cpu5_rg_sw_trst_w(val) ptp3_reg_write_bits(BIG_CPU5_UDI_REG, val, 1, 6)
#define cpu5_rg_sw_trst_r()    ptp3_reg_read_bits(BIG_CPU5_UDI_REG, 1, 6)
#define cpu5_rg_sw_tdo_w(val)  ptp3_reg_write_bits(BIG_CPU5_UDI_REG, val, 4, 7)
#define cpu5_rg_sw_tdo_r()     ptp3_reg_read_bits(BIG_CPU5_UDI_REG, 4, 7)

#define cpu6_rg_sw_tck_w(val)  ptp3_reg_write_bits(BIG_CPU6_UDI_REG, val, 4, 0)
#define cpu6_rg_sw_tck_r()     ptp3_reg_read_bits(BIG_CPU6_UDI_REG, 4, 0)
#define cpu6_rg_sw_tdi_w(val)  ptp3_reg_write_bits(BIG_CPU6_UDI_REG, val, 1, 4)
#define cpu6_rg_sw_tdi_r()     ptp3_reg_read_bits(BIG_CPU6_UDI_REG, 1, 4)
#define cpu6_rg_sw_tms_w(val)  ptp3_reg_write_bits(BIG_CPU6_UDI_REG, val, 1, 5)
#define cpu6_rg_sw_tms_r()     ptp3_reg_read_bits(BIG_CPU6_UDI_REG, 1, 5)
#define cpu6_rg_sw_trst_w(val) ptp3_reg_write_bits(BIG_CPU6_UDI_REG, val, 1, 6)
#define cpu6_rg_sw_trst_r()    ptp3_reg_read_bits(BIG_CPU6_UDI_REG, 1, 6)
#define cpu6_rg_sw_tdo_w(val)  ptp3_reg_write_bits(BIG_CPU6_UDI_REG, val, 4, 7)
#define cpu6_rg_sw_tdo_r()     ptp3_reg_read_bits(BIG_CPU6_UDI_REG, 4, 7)

#define cpu7_rg_sw_tck_w(val)  ptp3_reg_write_bits(BIG_CPU7_UDI_REG, val, 4, 0)
#define cpu7_rg_sw_tck_r()     ptp3_reg_read_bits(BIG_CPU7_UDI_REG, 4, 0)
#define cpu7_rg_sw_tdi_w(val)  ptp3_reg_write_bits(BIG_CPU7_UDI_REG, val, 1, 4)
#define cpu7_rg_sw_tdi_r()     ptp3_reg_read_bits(BIG_CPU7_UDI_REG, 1, 4)
#define cpu7_rg_sw_tms_w(val)  ptp3_reg_write_bits(BIG_CPU7_UDI_REG, val, 1, 5)
#define cpu7_rg_sw_tms_r()     ptp3_reg_read_bits(BIG_CPU7_UDI_REG, 1, 5)
#define cpu7_rg_sw_trst_w(val) ptp3_reg_write_bits(BIG_CPU7_UDI_REG, val, 1, 6)
#define cpu7_rg_sw_trst_r()    ptp3_reg_read_bits(BIG_CPU7_UDI_REG, 1, 6)
#define cpu7_rg_sw_tdo_w(val)  ptp3_reg_write_bits(BIG_CPU7_UDI_REG, val, 4, 7)
#define cpu7_rg_sw_tdo_r()     ptp3_reg_read_bits(BIG_CPU7_UDI_REG, 4, 7)


/* #define UDI_FIFOSIZE 16384  */
/* recv string for temp  */
#define UDI_FIFOSIZE 256

extern void sw_udi_jtag_reset(void);
extern unsigned int sw_udi_cmd(unsigned int subchain,
						unsigned int IR01,
						char *IR02,
						unsigned int IR03,
						unsigned int DR01,
						char *DR02,
						unsigned int DR03,
						unsigned int cpu_num);

#endif /* _MTK_UDI_DRCC_H */
