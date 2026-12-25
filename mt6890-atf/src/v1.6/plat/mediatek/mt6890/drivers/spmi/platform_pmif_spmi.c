/*
 * Copyright (c) 2020, ARM Limited and Contributors. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <pmif_common.h>
#include <spmi_common.h>
#include <utils_def.h>

#define SPMI_GROUP_ID	0xB

static struct pmif mt6880_pmif_m_arb = {
	.read_cmd = pmif_spmi_read_cmd,
	.write_cmd = pmif_spmi_write_cmd,
};

static struct spmi_device mt6880_spmi_dev[] = {
	{
#if defined(MTK_FPGA_EARLY_PORTING)
		.slvid = SPMI_SLAVE_0,
#else
		.slvid = SPMI_SLAVE_4,
#endif
		.grpiden = 0x1 << SPMI_GROUP_ID,
		.mstid = SPMI_MASTER_1, /* SPMI_M */
		.hwcid_addr = 0x0009,
		.hwcid_val = 0x30,
		.swcid_addr = 0x000B,
		.swcid_val = 0x30,
		.wpk_key_addr = 0x3A7,
		.wpk_key_val = 0xCF,
		.wpk_key_h_val = 0x9C,
		.tma_key_addr = 0x39E,
		.tma_key_val = 0xCF,
		.tma_key_h_val = 0x9C,
		.pmif_arb = &mt6880_pmif_m_arb,
	}
};

void platform_pmif_spmi_init(void)
{
	spmi_device_register(mt6880_spmi_dev, ARRAY_SIZE(mt6880_spmi_dev));
}
