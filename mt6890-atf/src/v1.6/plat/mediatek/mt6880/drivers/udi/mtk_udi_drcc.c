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
 * @file    mtk_udi_drcc.c
 * @brief   Driver for UDI interface
 *
 */
#define __MTK_UDI_DRCC_C__
#include "mtk_udi_drcc.h"
#include <debug.h>
#include <delay_timer.h>
#include "platform.h"

/*-----------------------------------*/
/* SW UDI function                   */
/*-----------------------------------*/

#define PRINTF_UDI 0
#define PRINTF_BIT 0
#define UDI_SCAN 0

#define udi_read(addr)				mmio_read_32(addr)
#define udi_write(addr, val)		mmio_write_32_relax(addr, val)

#define	UDI_TAG	  "[mt_udi] "
#define udi_error(fmt, args...)		INFO(UDI_TAG fmt, ##args)
#define udi_info(fmt, args...)		INFO(UDI_TAG fmt, ##args)

#if PRINTF_UDI
	#define udi_ver(fmt, args...)		INFO(UDI_TAG fmt, ##args)
#else
	#define udi_ver(fmt, args...)
#endif

#define CTOI(char_ascii)    ((char_ascii <= 0x39) ? (char_ascii - 0x30) :	\
							((char_ascii <= 0x46) ? (char_ascii - 55) : (char_ascii - 87)))


unsigned char IR_byte[UDI_FIFOSIZE], DR_byte[UDI_FIFOSIZE];
unsigned int IR_bit_count, IR_pause_count;
unsigned int DR_bit_count, DR_pause_count;
unsigned int jtag_sw_tck;
unsigned int tck_bit, tdi_bit, tms_bit, ntrst_bit, tdo_bit;
unsigned int set_check_flag;
unsigned int big_udi_flag; /* 0: Little, 1: BIG, 2: L3 */
#if UDI_SCAN
unsigned char IR_bit[UDI_FIFOSIZE * 4], DR_bit[UDI_FIFOSIZE * 4];
#endif
unsigned int CPU_NUM;

unsigned int udi_jtag_clock(unsigned int sw_tck,
		unsigned int i_trst,
		unsigned int i_tms,
		unsigned int i_tdi,
		unsigned int count)
{
	unsigned int sub_chains, i_tdo = 0;

	sub_chains = ((1 << (sw_tck & 0x03)) & 0x0f);
	i_trst = (i_trst & 0x1);
	i_tms = (i_tms & 0x1);
	i_tdi = (i_tdi & 0x1);

if (CPU_NUM == 4) {

	cpu4_rg_sw_trst_w(i_trst);
	udelay(1);
	cpu4_rg_sw_tms_w(i_tms);
	udelay(1);
	cpu4_rg_sw_tdi_w(i_tdi);
	udelay(1);

	while (count--) {
		cpu4_rg_sw_tck_w(0);
		udelay(1);
		cpu4_rg_sw_tck_w(sub_chains); /* jtag_sw_tck is 0,1,2,3 */
		udelay(1);
	}

	udelay(1);
	i_tdo = (cpu4_rg_sw_tdo_r() == 0) ? 0 : 1;

} else if (CPU_NUM == 5) {

	cpu5_rg_sw_trst_w(i_trst);
	udelay(1);
	cpu5_rg_sw_tms_w(i_tms);
	udelay(1);
	cpu5_rg_sw_tdi_w(i_tdi);
	udelay(1);

	while (count--) {
		cpu5_rg_sw_tck_w(0);
		udelay(1);
		cpu5_rg_sw_tck_w(sub_chains); /* jtag_sw_tck is 0,1,2,3 */
		udelay(1);
	}

	udelay(1);
	i_tdo = (cpu5_rg_sw_tdo_r() == 0) ? 0 : 1;

} else if (CPU_NUM == 6) {

	cpu6_rg_sw_trst_w(i_trst);
	udelay(1);
	cpu6_rg_sw_tms_w(i_tms);
	udelay(1);
	cpu6_rg_sw_tdi_w(i_tdi);
	udelay(1);

	while (count--) {
		cpu6_rg_sw_tck_w(0);
		udelay(1);
		cpu6_rg_sw_tck_w(sub_chains); /* jtag_sw_tck is 0,1,2,3 */
		udelay(1);
	}

	udelay(1);
	i_tdo = (cpu6_rg_sw_tdo_r() == 0) ? 0 : 1;

} else {

	cpu7_rg_sw_trst_w(i_trst);
	udelay(1);
	cpu7_rg_sw_tms_w(i_tms);
	udelay(1);
	cpu7_rg_sw_tdi_w(i_tdi);
	udelay(1);

	while (count--) {
		cpu7_rg_sw_tck_w(0);
		udelay(1);
		cpu7_rg_sw_tck_w(sub_chains); /* jtag_sw_tck is 0,1,2,3 */
		udelay(1);
	}

	udelay(1);
	i_tdo = (cpu7_rg_sw_tdo_r() == 0) ? 0 : 1;
}

	return i_tdo;
}

unsigned int udi_jtag_clock_read(void)
{
	int i, j;

	/* support ID or DR zero */
	if ((IR_bit_count == 0) && (DR_bit_count == 0))
		return 0;

	if (IR_bit_count) {
		/* into idel mode */
		udi_jtag_clock(jtag_sw_tck, 1, 0, 0, 1);
		/* Jog the state machine arround to shift IR */
		udi_jtag_clock(jtag_sw_tck, 1, 1, 0, 2);
		udi_jtag_clock(jtag_sw_tck, 1, 0, 0, 2);

		/* Shift the IR bits, assert TMS=1 for last bit */
		for (i = 0; i < IR_bit_count; i++) {
			j = udi_jtag_clock(jtag_sw_tck, 1, ((i == (IR_bit_count - 1)) ? 1 : 0),
				(((IR_byte[i >> 3]) >> (i & 7)) & 1), 1);
			IR_byte[i >> 3] &= ~(1 << (i & 7));
			IR_byte[i >> 3] |= (j << (i & 7));
#if UDI_SCAN
			IR_bit[i] = j;
#endif
		}

		/* Should be in UPDATE IR */
		if (IR_pause_count) {
			udi_jtag_clock(jtag_sw_tck, 1, 0, 0, IR_pause_count);
			udi_jtag_clock(jtag_sw_tck, 1, 1, 0, 1);
		}
		udi_jtag_clock(jtag_sw_tck, 1, 1, 0, 1);

		if (DR_bit_count) {
			/* Jog the state machine arround to shift DR */
			udi_jtag_clock(jtag_sw_tck, 1, 1, 0, 1);
			udi_jtag_clock(jtag_sw_tck, 1, 0, 0, 2);
			/* Shift the DR bits, assert TMS=1 for last bit */
			for (i = 0; i < DR_bit_count; i++) {
				j = udi_jtag_clock(jtag_sw_tck, 1, ((i == (DR_bit_count - 1)) ? 1 : 0),
				(((DR_byte[i >> 3]) >> (i & 7)) & 1), 1);
				DR_byte[i >> 3] &= ~(1 << (i & 7));
				DR_byte[i >> 3] |= (j << (i & 7));
#if UDI_SCAN
				DR_bit[i] = j;
				/* udi_ver("store DR_bit[%d]=%d\n", i, j); */
#endif
			}

			/* Should be in UPDATE DR */
			if (DR_pause_count) {
				udi_jtag_clock(jtag_sw_tck, 1, 0, 0, DR_pause_count);
				udi_jtag_clock(jtag_sw_tck, 1, 1, 0, 1);
			}
			udi_jtag_clock(jtag_sw_tck, 1, 1, 0, 1);
		} else
			udi_ver("WARNING: IR-Only JTAG Command\n");

		/* Return the state machine to run-test-idle */
		udi_jtag_clock(jtag_sw_tck, 1, 0, 0, 1);

	} else if (DR_bit_count) {
		udi_ver("WARNING: DR-Only JTAG Command\n");

		/* into idel mode */
		udi_jtag_clock(jtag_sw_tck, 1, 0, 0, 1);
		/* Jog the state machine arround to shift DR */
		udi_jtag_clock(jtag_sw_tck, 1, 1, 0, 1);
		udi_jtag_clock(jtag_sw_tck, 1, 0, 0, 2);

		/* Shift the DR bits, assert TMS=1 for last bit */
		for (i = 0; i < DR_bit_count; i++) {
			j = udi_jtag_clock(jtag_sw_tck, 1, ((i == (DR_bit_count - 1)) ? 1 : 0),
			(((DR_byte[i >> 3]) >> (i & 7)) & 1), 1);
			DR_byte[i >> 3] &= ~(1 << (i & 7));
			DR_byte[i >> 3] |= (j << (i & 7));
		}

		/* Should be in UPDATE DR */
		if (DR_pause_count) {
			udi_jtag_clock(jtag_sw_tck, 1, 0, 0, DR_pause_count);
			udi_jtag_clock(jtag_sw_tck, 1, 1, 0, 1);
		}
		udi_jtag_clock(jtag_sw_tck, 1, 1, 0, 1);

		/* Return the state machine to run-test-idle */
		udi_jtag_clock(jtag_sw_tck, 1, 0, 0, 1);
	} else
		udi_error("SCAN command with #IR=0 and #DR=0. Doing nothing!\n");

	return 0;
}

void sw_udi_jtag_reset(void)
{
	/* rest mode by TRST = 1 */
	/* jtag_clock(sw_tck, i_trst, i_tms, i_tdi, count) */
	udi_jtag_clock(0, 0, 0, 0, 4);

}

unsigned int sw_udi_cmd(unsigned int subchain,
						unsigned int IR01,
						char *IR02,
						unsigned int IR03,
						unsigned int DR01,
						char *DR02,
						unsigned int DR03,
						unsigned int cpu_num)
{

	unsigned int i, numdigits, length;

	CPU_NUM = cpu_num;

	/* data initial */
	jtag_sw_tck = 0;
	IR_bit_count = 0;
	DR_bit_count = 0;
	IR_pause_count = 0;
	DR_pause_count = 0;
	memset(IR_byte, 0, sizeof(IR_byte));
	memset(DR_byte, 0, sizeof(DR_byte));

	udi_ver("Input data: Channel = %u\n", subchain);
	udi_ver("Input data: 1 = %u\n", IR01);
	udi_ver("Input data: 2 = %s\n", IR02);
	udi_ver("Input data: 3 = %u\n", IR03);
	udi_ver("Input data: 4 = %u\n", DR01);
	udi_ver("Input data: 5 = %s\n", DR02);
	udi_ver("Input data: 6 = %u\n", DR03);

	IR_pause_count = IR03;
	DR_pause_count = DR03;

	/* check channel gwtap0 0~3/ gwtap1 0~3 */
	if ((subchain < 0) || (subchain > 7)) {
		udi_error("ERROR: Sub-Chains out 1~7\n");
		goto out1;
	} else {
		jtag_sw_tck = subchain;
	}

	/* chek IR/DR bit counter */
	if ((IR01 == 0) && (DR01 == 0)) {
		udi_error("ERROR: IR and DR bit all zero\n");
		goto out1;
	}

	/* Parse the IR command into a bit string, for a05 must be 9~12bits range */
	if (IR01 == 0)
		udi_ver("WARNING: DR-Only JTAG Command\n");
	else if ((IR01 > (strlen(IR02) * 4)) || (IR01 < ((strlen(IR02) * 4) - 3))) {
		udi_error("ERROR: IR string too short (%u characters not match with %u bits)\n",
					(unsigned int)strlen(IR02), (unsigned int)IR01);
		goto out1;
	} else {
		IR_bit_count = IR01;
		udi_ver("Input data: IR_bit_count = %u\n", IR_bit_count);
		/* Parse the IR command into a bit string */
		length = strlen(IR02)-1;
		numdigits = length / 2;

		if (length > UDI_FIFOSIZE)
			goto out1;

		for (i = 0; i <= numdigits; i++) {
			if (length == (i << 1)) {
				IR_byte[i] = CTOI(IR02[length - (2 * i)]);
			} else {
				IR_byte[i] = (CTOI(IR02[length - (2 * i) - 1]) << 4) +
							  CTOI(IR02[length - (2 * i)]);
			}
			mdelay(1);
			udi_ver("IR[%d] = 0x%x\n", i, IR_byte[i]);
		}
	}

	if (DR01 == 0)
		udi_ver("WARNING: IR-Only JTAG Command\n");
	else if ((DR01 > (strlen(DR02) * 4)) || (DR01 < ((strlen(DR02) * 4) - 3))) {
		udi_error("\n\n\n xxxxx DR02(%u = %s)\n\n\n", (unsigned int)strlen(DR02), DR02);
		udi_error("ERROR: DR string too short (%u hex characters not match with %u bits)\n",
					(unsigned int)strlen(DR02), (unsigned int)DR01);
		goto out1;
	} else {
		DR_bit_count = DR01;
		udi_ver("Input data: DR_bit_count = %u\n", DR_bit_count);
		/* Parse the DR command into a bit string */
		length = strlen(DR02)-1;
		numdigits = length / 2;

		if (length > UDI_FIFOSIZE)
			goto out1;

		for (i = 0; i <= numdigits; i++) {
			if (length == (i << 1))
				DR_byte[i] = CTOI(DR02[length - (2 * i)]);
			else
				DR_byte[i] = (CTOI(DR02[length - (2 * i) - 1]) << 4) +
							  CTOI(DR02[length - (2 * i)]);
			mdelay(1);
			udi_ver("DR[%d] = 0x%x\n", i, DR_byte[i]);
		}
	}

	return udi_jtag_clock_read();

out1:
	return 0;
}

#undef __MTK_UDI_DRCC_C__
