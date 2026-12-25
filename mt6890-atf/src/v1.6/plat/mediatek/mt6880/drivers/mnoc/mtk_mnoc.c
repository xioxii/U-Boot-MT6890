/*
 * Copyright (c) 2019, ARM Limited and Contributors. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <assert.h>
#include <debug.h>
#include <delay_timer.h>
#include <mmio.h>
#include <mtk_mnoc.h>
#include <spinlock.h>

#if MNOC_ENABLE

/*Static variable declaration*/
spinlock_t mnoc_lock;

/* After APUSYS top power on */
static void infra2apu_sram_en(void)
{
	spin_lock(&mnoc_lock);

	/* Set 0x1000_1E98[31:30] = 2’b00 */
	mnoc_write_field(AP_INFRA_TO_APU_SLP_PROT_SET, 31:30, 0);
	/* Polling 0x1021_5170[0] = 1’b1 & 0x1021_5174[0] = 1’b1 */
	while (((mnoc_read(AP_INFRA_TO_APU_SLP_PROT_STA1) & (1 << 0))
		!= (1 << 0)) ||
		((mnoc_read(AP_INFRA_TO_APU_SLP_PROT_STA2) & (1 << 0))
		!= (1 << 0)))
		;

	spin_unlock(&mnoc_lock);
}

/* Before APUSYS top power off */
static void infra2apu_sram_dis(void)
{
	spin_lock(&mnoc_lock);

	/* Set 0x1000_1E98[31:30] = 2’b11 */
	mnoc_write_field(AP_INFRA_TO_APU_SLP_PROT_SET, 31:30, 3);
	/* Polling 0x1021_5170[0] = 1’b1 & 0x1021_5174[0] = 1’b1 */
	while (((mnoc_read(AP_INFRA_TO_APU_SLP_PROT_STA1) & (1 << 0))
		!= (1 << 0)) ||
		((mnoc_read(AP_INFRA_TO_APU_SLP_PROT_STA2) & (1 << 0))
		!= (1 << 0)))
		;
	/* Polling 0x1021_5178[1:0]= 2’b0 */
	while ((mnoc_read(AP_INFRA_TO_APU_SLP_PROT_STA3) & (3 << 0))
		== (3 << 0))
		;

	spin_unlock(&mnoc_lock);
}


/* Before APUSYS reset */
static void apu2infra_bus_protect_en(void)
{
	uint32_t val, map;

	spin_lock(&mnoc_lock);

	/* TX part */
	map = BIT_TX_APU_TO_SUB_EMI_M0 | BIT_TX_APU_TO_SUB_EMI_M1
		| BIT_TX_APU_TO_EMI_M0  | BIT_TX_APU_TO_EMI_M1
		| BIT_TX_APU_TO_ACP;
	mnoc_write(TX_APU_TO_XXX_SET,
		mnoc_read(TX_APU_TO_XXX_SET) | map);
	do {
		val = mnoc_read(TX_APU_TO_XXX_STA) & map;
	} while (val != map);

	map = BIT_TX_XPU_TO_APU;
	mnoc_write(TX_XPU_TO_APU_SET,
		mnoc_read(TX_XPU_TO_APU_SET) | map);
	do {
		val = mnoc_read(TX_XPU_TO_APU_STA) & map;
	} while (val != map);

	map = BIT_TX_CAM_TO_APU;
	mnoc_write(TX_CAM_TO_APU_SET,
		mnoc_read(TX_CAM_TO_APU_SET) | map);

	do {
		val = mnoc_read(TX_CAM_TO_APU_STA) & map;
	} while (val != map);

	/* RX part */
	map = BIT_RX_XPU_TO_APU | BIT_RX_CAM_TO_APU;
	mnoc_write(RX_XXX_TO_APU_SET,
		mnoc_read(RX_XXX_TO_APU_SET) | map);
	do {
		val = mnoc_read(RX_CAM_TO_APU_STA) & map;
	} while (val != map);

	map = BIT_RX_APU_TO_EMI_M0 | BIT_RX_APU_TO_EMI_M1
		| BIT_RX_APU_TO_ACP;
	mnoc_write(RX_APU_TO_XXX_SET,
		mnoc_read(RX_APU_TO_XXX_SET) | map);
	do {
		val = mnoc_read(RX_APU_TO_XXX_STA) & map;
	} while (val != map);

	map = BIT_RX_APU_TO_SUB_EMI_M0 | BIT_RX_APU_TO_SUB_EMI_M1;
	mnoc_write(RX_APU_TO_SUB_EMI_SET,
		mnoc_read(RX_APU_TO_SUB_EMI_SET) | map);
	do {
		val = mnoc_read(RX_APU_TO_SUB_EMI_STA) & map;
	} while (val != map);

	/* apb part */
	map = BIT_RX_APUAPB_TO_INFRA
		| BIT_TX_INFRA_TO_APUAPB | BIT_TX_DEBUGAPB_TO_APU;
	mnoc_write(APB_SET, mnoc_read(APB_SET) | map);
	do {
		val = mnoc_read(TX_INFRA_TO_APUAPB_STA) & map;
	} while (val != map);

	map = BIT_RX_INFRA_TO_APUAPB;
	mnoc_write(RX_INFRA_TO_APUAPB_SET,
		mnoc_read(RX_INFRA_TO_APUAPB_SET) | map);
	do {
		val = mnoc_read(RX_INFRA_TO_APUAPB_STA) & map;
	} while (val != map);

	spin_unlock(&mnoc_lock);
}

/* After APUSYS reset */
static void apu2infra_bus_protect_dis(void)
{
	spin_lock(&mnoc_lock);

	mnoc_write(TX_APU_TO_XXX_CLR, mnoc_read(TX_APU_TO_XXX_CLR)
		| BIT_TX_APU_TO_SUB_EMI_M0 | BIT_TX_APU_TO_SUB_EMI_M1
		| BIT_TX_APU_TO_EMI_M0 | BIT_TX_APU_TO_EMI_M1
		| BIT_TX_APU_TO_ACP);

	mnoc_write(TX_XPU_TO_APU_CLR, mnoc_read(TX_XPU_TO_APU_CLR)
		| BIT_TX_XPU_TO_APU);

	mnoc_write(TX_CAM_TO_APU_CLR, mnoc_read(TX_CAM_TO_APU_CLR)
		| BIT_TX_CAM_TO_APU);

	mnoc_write(RX_XXX_TO_APU_CLR, mnoc_read(RX_XXX_TO_APU_CLR)
		| BIT_RX_XPU_TO_APU | BIT_RX_CAM_TO_APU);

	mnoc_write(RX_APU_TO_XXX_CLR, mnoc_read(RX_APU_TO_XXX_CLR)
		| BIT_RX_APU_TO_EMI_M0 | BIT_RX_APU_TO_EMI_M1
		| BIT_RX_APU_TO_ACP);

	mnoc_write(RX_APU_TO_SUB_EMI_CLR, mnoc_read(RX_APU_TO_SUB_EMI_CLR)
		| BIT_RX_APU_TO_SUB_EMI_M0 | BIT_RX_APU_TO_SUB_EMI_M1);

	mnoc_write(APB_CLR, mnoc_read(APB_CLR)
		| BIT_RX_APUAPB_TO_INFRA | BIT_TX_INFRA_TO_APUAPB
		| BIT_TX_DEBUGAPB_TO_APU);

	mnoc_write(RX_INFRA_TO_APUAPB_CLR, mnoc_read(RX_INFRA_TO_APUAPB_CLR)
		| BIT_RX_INFRA_TO_APUAPB);

	spin_unlock(&mnoc_lock);
}

void mnoc_sip_handler(uint64_t x1, uint64_t x2, uint64_t x3)
{
	uint64_t cmd = x1;

	switch (cmd) {
	case MNOC_INFRA2APU_SRAM_EN:
		infra2apu_sram_en();
		break;
	case MNOC_INFRA2APU_SRAM_DIS:
		infra2apu_sram_dis();
		break;
	case MNOC_APU2INFRA_BUS_PROTECT_EN:
		apu2infra_bus_protect_en();
		break;
	case MNOC_APU2INFRA_BUS_PROTECT_DIS:
		apu2infra_bus_protect_dis();
		break;
	default:
		break;
	}
}

#else

void mnoc_sip_handler(uint64_t x1, uint64_t x2, uint64_t x3)
{
}

#endif /* MNOC_ENABLE */
