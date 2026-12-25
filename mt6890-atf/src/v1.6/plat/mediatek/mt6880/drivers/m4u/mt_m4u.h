/*
* Copyright Statement:
* This software/firmware and related documentation ("MediaTek Software") are
* protected under relevant copyright laws. The information contained herein
* is confidential and proprietary to MediaTek Inc. and/or its licensors.
* Without the prior written permission of MediaTek inc. and/or its licensors,
* any reproduction, modification, use or disclosure of MediaTek Software,
* and information contained herein, in whole or in part, shall be strictly prohibited.
*
* Copyright  (C) [2019]  MediaTek Inc. All rights reserved.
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
* THAT IT IS RECEIVER'S SOLE RESPONSIBILITY TO OBTAIN FROM ANY THIRD PARTY ALL PROPER LICENSESss
* CONTAINED IN MEDIATEK SOFTWARE. MEDIATEK SHALL ALSO NOT BE RESPONSIBLE FOR ANY MEDIATEK
* SOFTWARE RELEASES MADE TO RECEIVER'S SPECIFICATION OR TO CONFORM TO A PARTICULAR
* STANDARD OR OPEN FORUM. RECEIVER'S SOLE AND EXCLUSIVE REMEDY AND MEDIATEK'S ENTIRE AND
* CUMULATIVE LIABILITY WITH RESPECT TO THE MEDIATEK SOFTWARE RELEASED HEREUNDER WILL BE,
* AT MEDIATEK'S OPTION, TO REVISE OR REPLACE THE MEDIATEK SOFTWARE AT ISSUE,
* OR REFUND ANY SOFTWARE LICENSE FEES OR SERVICE CHARGE PAID BY RECEIVER TO
* MEDIATEK FOR SUCH MEDIATEK SOFTWARE AT ISSUE.
* The following software/firmware and/or related documentation ("MediaTek Software")
* have been modified by MediaTek Inc. All revisions are subject to any receiver's
* applicable license agreements with MediaTek Inc.
*/

#ifndef _MT_M4U_H_
#define _MT_M4U_H_

/* common macro definitions */
#define F_VAL(val, msb, lsb) (((val)&((1<<(msb-lsb+1))-1))<<lsb)
#define F_VAL_L(val, msb, lsb) (((val)&((1L<<(msb-lsb+1))-1))<<lsb)
#define F_MSK(msb, lsb)     F_VAL(0xffffffff, msb, lsb)
#define F_MSK_L(msb, lsb)     F_VAL_L(0xffffffffffffffffL, msb, lsb)
#define F_BIT_SET(bit)	  (1<<(bit))
#define F_BIT_VAL(val, bit)  ((!!(val))<<(bit))
#define F_MSK_SHIFT(regval, msb, lsb) (((regval)&F_MSK(msb, lsb))>>lsb)

/* m4u atf debug parameter */
#define IOMMU_ATF_INDEX_MASK     F_MSK(3, 0)
#define IOMMU_ATF_BANK_MASK      F_MSK(7, 4)
#define IOMMU_ATF_CMD_MASK       F_MSK(16, 8)

enum IOMMU_ATF_CMD {
	IOMMU_ATF_DUMP_SECURE_REG,
	IOMMU_ATF_SECURITY_DEBUG_ENABLE,
	IOMMU_ATF_SECURITY_DEBUG_DISABLE,
	IOMMU_ATF_BANK_ENABLE_TF,
	IOMMU_ATF_BANK_DISABLE_TF,
	IOMMU_ATF_BANK_DUMP_INFO,
	IOMMU_ATF_BANK_DOMAIN_CONFIG,
	IOMMU_ATF_SECURITY_BACKUP,
	IOMMU_ATF_SECURITY_RESTORE,
	IOMMU_ATF_DUMP_SECURE_PORT_CONFIG,
	IOMMU_ATF_CMD_COUNT
};

/* BANK CONTROL OFFSET */
#define F_APU_AXI_PORT                 F_MSK(10, 7)
#define F_IOMMU_SECURITY_DEBUG         F_BIT_SET(0)
#define F_IOMMU_SECURITY_DOMAIN(BANK)  F_MSK(4+BANK*5, BANK*5)
#define IOMMU_SECURITY_DOMAIN_VALUE    (0x41041)

/* BANK REG OFFSET */
#define REG_MMU_PT_BASE_ADDR	(0x0)
#define F_MMU_PT_BASE_ADDR_MSK		F_MSK(31, 7)
#define F_MMU_PT_BASE_ADDR_BIT34_32	F_MSK(2, 0)
#define REG_MMU_PROG_EN	(0x10)
#define F_MMU_PROG_EN_TLB1	F_BIT_SET(1)
#define F_MMU_PROG_EN_TLB0	F_BIT_SET(0)

#define REG_MMU_PROG_VA	(0x14)
#define F_MMU_PROG_VA_TBL_ID	F_MSK(1, 0)
#define F_MMU_PROG_VA_BIT33_32	F_MSK(6, 5)
#define F_MMU_PROG_VA_SECURE	F_BIT_SET(7)
#define F_MMU_PROG_VA_SIZE16X	F_BIT_SET(8)
#define F_MMU_PROG_VA_LAYER	F_BIT_SET(9)
#define F_MMU_PROG_VA_LOCK	F_BIT_SET(11)
#define F_MMU_PROG_VA_BIT31_12	F_MSK(31, 12)

#define REG_MMU_PROG_DSC	(0x18)

#define REG_MMU_INVLDT	(0x20)
#define F_MMU_INVLDT_RNG	F_BIT_SET(0)
#define F_MMU_INVLDT_ALL	F_BIT_SET(1)
#define F_MMU_INVLDT_VICT_ALL	F_BIT_SET(2)

#define REG_MMU_INVLD_START_A	(0x24)
#define REG_MMU_INVLD_END_A	(0x28)
#define F_MMU_INVLD_BIT33_32	F_MSK(1, 0)
#define F_MMU_INVLD_BIT31_12	F_MSK(31, 12)

#define REG_MMU_INV_SEL	(0x2c)
#define F_INVLD_EN0	F_BIT_SET(0)
#define F_INVLD_EN1	F_BIT_SET(1)

#define REG_MMU_DUMMY	0x44
#define F_REG_MMU_IDLE_ENABLE	F_BIT_SET(0)

#define REG_MMU_TFRP_PADDR	  (0x114)
#define F_RP_PA_REG_BIT31_7     F_MSK(31, 7)
#define F_RP_PA_REG_BIT34_32    F_MSK(2, 0)
#define F_MMU_TFRP_PA_SET(PA, EXT) (\
	(((unsigned long long)PA) & F_RP_PA_REG_BIT31_7) | \
	 ((((unsigned long long)PA) >> 32) & F_RP_PA_REG_BIT34_32))

#define REG_MMU_INT_CONTROL0	  (0x120)
#define F_INT_CTL0_L2_MHIT_ERR	  BIT(0)
#define F_INT_CTL0_TBW_FAULT	  BIT(1)
#define F_INT_CTL0_PFQ_OVF	  BIT(2)
#define F_INT_CTL0_MQ_OVF	  BIT(3)
#define F_INT_CTL0_CLR_DONE	  BIT(4)
#define F_INT_CTL0_PFQ_ERR	  BIT(5)
#define F_INT_CTL0_MQ_ERR	  BIT(6)
#define F_INT_CTL0_L2_CDB_SLICE_ERR	  BIT(7)
#define F_INT_CTL0_INT_CLR	  BIT(12)

#define REG_MMU_INT_MAIN_CONTROL	  (0x124)
#define F_INT_MAIN_TF_ERR(MMU)	  BIT(0+(MMU)*7)
#define F_INT_MAIN_INVLD_PA(MMU)	  BIT(2+(MMU)*7)
#define F_INT_MMU_MAIN_MSK(MMU) (F_INT_MAIN_TF_ERR(MMU) | \
	F_INT_MAIN_INVLD_PA(MMU))

#define REG_MMU_CPE_DONE	  (0x12C)
#define F_MMU_CPE_DONE_RNG_INVLADT	BIT(0)

#define REG_MMU_L2_FAULT_ST	  (0x130)
#define F_MMU_L2_FAULT_MHIT	BIT(0)
#define F_MMU_L2_FAULT_TBW	BIT(1)
#define F_MMU_L2_FAULT_PFQ_FIFO_FULL	BIT(2)
#define F_MMU_L2_FAULT_MQ_FIFO_FULL	BIT(3)
#define F_MMU_L2_FAULT_INVLDT_DONE	BIT(4)
#define F_MMU_L2_FAULT_PFQ_OUT_FIFO_ERR	BIT(5)
#define F_MMU_L2_FAULT_PFQ_IN_FIFO_ERR	BIT(6)
#define F_MMU_L2_FAULT_MQ_OUT_FIFO_ERR	BIT(7)
#define F_MMU_L2_FAULT_MQ_IN_FIFO_ERR	BIT(8)
#define F_MMU_L2_FAULT_L2_CDB_SLICE_ERR	BIT(9)

#define REG_MMU_FAULT_ST1	  (0x134)
/* same to REG_MMU_INT_MAIN_CONTROL */

#define REG_MMU_TBWALK_FAULT_VA	(0x138)
#define F_MMU_TBWALK_FAULT_LAYER	BIT(0)
#define F_MMU_TBWALK_FAULT_BIT33_32	F_MSK(10, 9)
#define F_MMU_TBWALK_FAULT_BIT31_12	F_MSK(31, 12)

#define REG_MMU_FAULT_STATUS(MMU)	  (0x13c+((MMU)<<3))
#define F_MMU_FAULT_VA_BIT31_12	F_MSK(31, 12)
#define F_MMU_FAULT_VA_BIT34_32   F_MSK(11, 9)
#define F_MMU_FAULT_PA_BIT34_32   F_MSK(8, 6)
#define F_MMU_FAULT_INVPA	F_BIT_SET(5)
#define F_MMU_FAULT_TF		F_BIT_SET(4)
#define F_MMU_FAULT_VA_WRITE_BIT	  F_BIT_SET(1)
#define F_MMU_FAULT_VA_LAYER_BIT	  F_BIT_SET(0)

#define REG_MMU_INVLD_PA(MMU)	  (0x140+((MMU)<<3))
#define REG_MMU_INT_ID(MMU)	  (0x150+((MMU)<<2))
#define F_MMU_INT_L2_SRC	  F_MSK(30, 28)
#define F_MMU_INT_L1_SRC	  F_MSK(26, 24)
#define F_MMU_INT_TF_VAL(regval)	  (regval & F_MSK(11, 2))


/* ================================================================ */
/* SMI larb */
/* ================================================================ */

#define SMI_LARB_NON_SEC_CONx(larb_port)	(0x380 + ((larb_port)<<2))
#define F_SMI_NON_SEC_MMU_EN(en)			F_BIT_VAL(en, 0)
#define F_SMI_MMU_EN						F_BIT_SET(0)

#define SMI_LARB_SEC_CONx(larb_port)	(0xf80 + ((larb_port)<<2))
#define F_SMI_SEC_MMU_EN(en)			F_BIT_VAL(en, 0)
#define F_SMI_SEC_EN(sec)				F_BIT_VAL(sec, 1)
#define F_SMI_DOMN(regval)				F_MSK_SHIFT(regval, 8, 4)

int32_t m4u_secure_handler(uint64_t cmd, uint32_t *val0,
	uint32_t *val1, uint32_t *val2);

#endif

