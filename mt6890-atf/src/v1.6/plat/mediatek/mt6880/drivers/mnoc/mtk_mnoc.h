/*
 * Copyright (c) 2019, ARM Limited and Contributors. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef __MTK_MNOC_H__
#define __MTK_MNOC_H__

#define MNOC_ENABLE (1)

/* for APUSYS bus protect function */
enum APUSYS_MNOC_SMC_ID {
	MNOC_INFRA2APU_SRAM_EN,
	MNOC_INFRA2APU_SRAM_DIS,
	MNOC_APU2INFRA_BUS_PROTECT_EN,
	MNOC_APU2INFRA_BUS_PROTECT_DIS,

	NR_APUSYS_MNOC_SMC_ID
};

/* LOG */
#define MNOC_DEBUG_LOG_ON	(0)
#define MNOC_TAG	"[MNoC]"
#define mnoc_err(fmt, ...)	ERROR(MNOC_TAG""fmt, __VA_ARGS__)
#define mnoc_warn(fmt, ...)	WARN(MNOC_TAG""fmt, __VA_ARGS__)
#define mnoc_info(fmt, ...)	INFO(MNOC_TAG""fmt, __VA_ARGS__)

#if MNOC_DEBUG_LOG_ON
#define mnoc_dbg(...)		mnoc_info(__VA_ARGS__)
#else
#define mnoc_dbg(...)
#endif /* MNOC_DEBUG_LOG_ON */


/*
 * BIT Operation
 */
#undef  BIT
#define BIT(_bit_)                    (unsigned int)(1 << (_bit_))
#define BITS(_bits_, _val_)           ((((unsigned int) -1 >> (31 - ((1) ? _bits_))) \
& ~((1U << ((0) ? _bits_)) - 1)) & ((_val_)<<((0) ? _bits_)))
#define BITMASK(_bits_)               (((unsigned int) -1 >> (31 - ((1) ? _bits_))) & ~((1U << ((0) ? _bits_)) - 1))
#define GET_BITS_VAL(_bits_, _val_)   (((_val_) & (BITMASK(_bits_))) >> ((0) ? _bits_))

/**
 * Read/Write a field of a register.
 * @addr:       Address of the register
 * @range:      The field bit range in the form of MSB:LSB
 * @val:        The value to be written to the field
 */
#define mnoc_read(addr)		mmio_read_32((uintptr_t)addr)
#define mnoc_write(addr,  val)	mmio_write_32((uintptr_t)addr,  val)
#define mnoc_read_field(addr, range)		GET_BITS_VAL(range, mnoc_read(addr))
#define mnoc_write_field(addr, range, val)	mnoc_write(addr, (mnoc_read(addr) \
& ~(BITMASK(range))) | BITS(range, val))
#define mnoc_set_bit(addr, set) mnoc_write(addr, (mnoc_read(addr) | (set)))
#define mnoc_clr_bit(addr, clr) mnoc_write(addr, (mnoc_read(addr) & ~(clr)))



#define MNOC_SLP_PROT_BASEADDR1 (0x10001000)
#define MNOC_SLP_PROT_BASEADDR2 (0x10215000)

/* Sleep protect related register */
#define AP_INFRA_TO_APU_SLP_PROT_SET		(MNOC_SLP_PROT_BASEADDR1 + 0xE98)
#define AP_INFRA_TO_APU_SLP_PROT_STA1		(MNOC_SLP_PROT_BASEADDR2 + 0x170)
#define AP_INFRA_TO_APU_SLP_PROT_STA2		(MNOC_SLP_PROT_BASEADDR2 + 0x174)
#define AP_INFRA_TO_APU_SLP_PROT_STA3		(MNOC_SLP_PROT_BASEADDR2 + 0x178)

#define TX_APU_TO_XXX_SET					(MNOC_SLP_PROT_BASEADDR1 + 0x2C4)
#define TX_APU_TO_XXX_CLR					(MNOC_SLP_PROT_BASEADDR1 + 0x2C8)
#define TX_APU_TO_XXX_STA					(MNOC_SLP_PROT_BASEADDR1 + 0x2E4)
/* bit 0 */
#define BIT_TX_APU_TO_SUB_EMI_M0			(1 << 0)
#define TX_APU_TO_SUB_EMI_M0_SET			(MNOC_SLP_PROT_BASEADDR1 + 0x2C4)
#define TX_APU_TO_SUB_EMI_M0_CLR			(MNOC_SLP_PROT_BASEADDR1 + 0x2C8)
#define TX_APU_TO_SUB_EMI_M0_STA			(MNOC_SLP_PROT_BASEADDR1 + 0x2E4)
/* bit 1 */
#define BIT_TX_APU_TO_SUB_EMI_M1			(1 << 1)
#define TX_APU_TO_SUB_EMI_M1_SET			(MNOC_SLP_PROT_BASEADDR1 + 0x2C4)
#define TX_APU_TO_SUB_EMI_M1_CLR			(MNOC_SLP_PROT_BASEADDR1 + 0x2C8)
#define TX_APU_TO_SUB_EMI_M1_STA			(MNOC_SLP_PROT_BASEADDR1 + 0x2E4)
/* bit 2 */
#define BIT_TX_APU_TO_EMI_M0				(1 << 2)
#define TX_APU_TO_EMI_M0_SET				(MNOC_SLP_PROT_BASEADDR1 + 0x2C4)
#define TX_APU_TO_EMI_M0_CLR				(MNOC_SLP_PROT_BASEADDR1 + 0x2C8)
#define TX_APU_TO_EMI_M0_STA				(MNOC_SLP_PROT_BASEADDR1 + 0x2E4)
/* bit 3 */
#define BIT_TX_APU_TO_EMI_M1				(1 << 3)
#define TX_APU_TO_EMI_M1_SET				(MNOC_SLP_PROT_BASEADDR1 + 0x2C4)
#define TX_APU_TO_EMI_M1_CLR				(MNOC_SLP_PROT_BASEADDR1 + 0x2C8)
#define TX_APU_TO_EMI_M1_STA				(MNOC_SLP_PROT_BASEADDR1 + 0x2E4)
/* bit 4 */
#define BIT_TX_APU_TO_ACP					(1 << 4)
#define TX_APU_TO_ACP_SET					(MNOC_SLP_PROT_BASEADDR1 + 0x2C4)
#define TX_APU_TO_ACP_CLR					(MNOC_SLP_PROT_BASEADDR1 + 0x2C8)
#define TX_APU_TO_ACP_STA					(MNOC_SLP_PROT_BASEADDR1 + 0x2E4)

/* bit 31 */
#define BIT_TX_XPU_TO_APU					(1 << 31)
#define TX_XPU_TO_APU_SET					(MNOC_SLP_PROT_BASEADDR1 + 0xBA4)
#define TX_XPU_TO_APU_CLR					(MNOC_SLP_PROT_BASEADDR1 + 0xBA8)
#define TX_XPU_TO_APU_STA					(MNOC_SLP_PROT_BASEADDR1 + 0xBB0)

#define APB_SET								(MNOC_SLP_PROT_BASEADDR1 + 0x2A0)
#define APB_CLR								(MNOC_SLP_PROT_BASEADDR1 + 0x2A4)
#define APB_STA								(MNOC_SLP_PROT_BASEADDR1 + 0x228)
/* bit 4 */
#define BIT_TX_INFRA_TO_APUAPB				(1 << 4)
#define TX_INFRA_TO_APUAPB_SET				(MNOC_SLP_PROT_BASEADDR1 + 0x2A0)
#define TX_INFRA_TO_APUAPB_CLR				(MNOC_SLP_PROT_BASEADDR1 + 0x2A4)
#define TX_INFRA_TO_APUAPB_STA				(MNOC_SLP_PROT_BASEADDR1 + 0x228)
/* bit 24 */
#define BIT_TX_DEBUGAPB_TO_APU				(1 << 24)
#define TX_DEBUGAPB_TO_APU_SET				(MNOC_SLP_PROT_BASEADDR1 + 0x2A0)
#define TX_DEBUGAPB_TO_APU_CLR				(MNOC_SLP_PROT_BASEADDR1 + 0x2A4)
#define TX_DEBUGAPB_TO_APU_STA				(MNOC_SLP_PROT_BASEADDR1 + 0x228)

/* bit 1 */
#define BIT_TX_CAM_TO_APU					(1 << 1)
#define TX_CAM_TO_APU_SET					(MNOC_SLP_PROT_BASEADDR1 + 0x714)
#define TX_CAM_TO_APU_CLR					(MNOC_SLP_PROT_BASEADDR1 + 0x718)
#define TX_CAM_TO_APU_STA					(MNOC_SLP_PROT_BASEADDR1 + 0x724)

#define RX_APU_TO_XXX_SET					(MNOC_SLP_PROT_BASEADDR1 + 0xBA4)
#define RX_APU_TO_XXX_CLR					(MNOC_SLP_PROT_BASEADDR1 + 0xBA8)
#define RX_APU_TO_XXX_STA					(MNOC_SLP_PROT_BASEADDR1 + 0xBB0)
/* bit 28 */
#define BIT_RX_APU_TO_EMI_M0				(1 << 28)
#define RX_APU_TO_EMI_M0_SET				(MNOC_SLP_PROT_BASEADDR1 + 0xBA4)
#define RX_APU_TO_EMI_M0_CLR				(MNOC_SLP_PROT_BASEADDR1 + 0xBA8)
#define RX_APU_TO_EMI_M0_STA				(MNOC_SLP_PROT_BASEADDR1 + 0xBB0)
/* bit 29 */
#define BIT_RX_APU_TO_EMI_M1				(1 << 29)
#define RX_APU_TO_EMI_M1_SET				(MNOC_SLP_PROT_BASEADDR1 + 0xBA4)
#define RX_APU_TO_EMI_M1_CLR				(MNOC_SLP_PROT_BASEADDR1 + 0xBA8)
#define RX_APU_TO_EMI_M1_STA				(MNOC_SLP_PROT_BASEADDR1 + 0xBB0)
/* bit 30 */
#define BIT_RX_APU_TO_ACP					(1 << 30)
#define RX_APU_TO_ACP_SET					(MNOC_SLP_PROT_BASEADDR1 + 0xBA4)
#define RX_APU_TO_ACP_CLR					(MNOC_SLP_PROT_BASEADDR1 + 0xBA8)
#define RX_APU_TO_ACP_STA					(MNOC_SLP_PROT_BASEADDR1 + 0xBB0)


#define RX_XXX_TO_APU_SET					(MNOC_SLP_PROT_BASEADDR1 + 0x2C4)
#define RX_XXX_TO_APU_CLR					(MNOC_SLP_PROT_BASEADDR1 + 0x2C8)
#define RX_XXX_TO_APU_STA					(MNOC_SLP_PROT_BASEADDR1 + 0x2E4)
/* bit 5 */
#define BIT_RX_XPU_TO_APU					(1 << 5)
#define RX_XPU_TO_APU_SET					(MNOC_SLP_PROT_BASEADDR1 + 0x2C4)
#define RX_XPU_TO_APU_CLR					(MNOC_SLP_PROT_BASEADDR1 + 0x2C8)
#define RX_XPU_TO_APU_STA					(MNOC_SLP_PROT_BASEADDR1 + 0x2E4)
/* bit 6 */
#define BIT_RX_INFRA_TO_APUAPB				(1 << 6)
#define RX_INFRA_TO_APUAPB_SET				(MNOC_SLP_PROT_BASEADDR1 + 0x2C4)
#define RX_INFRA_TO_APUAPB_CLR				(MNOC_SLP_PROT_BASEADDR1 + 0x2C8)
#define RX_INFRA_TO_APUAPB_STA				(MNOC_SLP_PROT_BASEADDR1 + 0x2E4)
/* bit 7 */
#define BIT_RX_CAM_TO_APU					(1 << 7)
#define RX_CAM_TO_APU_SET					(MNOC_SLP_PROT_BASEADDR1 + 0x2C4)
#define RX_CAM_TO_APU_CLR					(MNOC_SLP_PROT_BASEADDR1 + 0x2C8)
#define RX_CAM_TO_APU_STA					(MNOC_SLP_PROT_BASEADDR1 + 0x2E4)

#define RX_APU_TO_SUB_EMI_SET				(MNOC_SLP_PROT_BASEADDR1 + 0xBB8)
#define RX_APU_TO_SUB_EMI_CLR				(MNOC_SLP_PROT_BASEADDR1 + 0xBBC)
#define RX_APU_TO_SUB_EMI_STA				(MNOC_SLP_PROT_BASEADDR1 + 0xBC4)
/* bit 16 */
#define BIT_RX_APU_TO_SUB_EMI_M0			(1 << 16)
#define RX_APU_TO_SUB_EMI_M0_SET			(MNOC_SLP_PROT_BASEADDR1 + 0xBB8)
#define RX_APU_TO_SUB_EMI_M0_CLR			(MNOC_SLP_PROT_BASEADDR1 + 0xBBC)
#define RX_APU_TO_SUB_EMI_M0_STA			(MNOC_SLP_PROT_BASEADDR1 + 0xBC4)
/* bit 18 */
#define BIT_RX_APU_TO_SUB_EMI_M1			(1 << 18)
#define RX_APU_TO_SUB_EMI_M1_SET			(MNOC_SLP_PROT_BASEADDR1 + 0xBB8)
#define RX_APU_TO_SUB_EMI_M1_CLR			(MNOC_SLP_PROT_BASEADDR1 + 0xBBC)
#define RX_APU_TO_SUB_EMI_M1_STA			(MNOC_SLP_PROT_BASEADDR1 + 0xBC4)

/* bit 3 */
#define BIT_RX_APUAPB_TO_INFRA				(1 << 3)
#define RX_APUAPB_TO_INFRA_SET				(MNOC_SLP_PROT_BASEADDR1 + 0x2A0)
#define RX_APUAPB_TO_INFRA_CLR				(MNOC_SLP_PROT_BASEADDR1 + 0x2A4)
#define RX_APUAPB_TO_INFRA_STA				(MNOC_SLP_PROT_BASEADDR1 + 0x228)


void mnoc_sip_handler(uint64_t x1, uint64_t x2, uint64_t x3);


#endif /* __MTK_MNOC_H__ */
