/*
 * Copyright (c) 2020, ARM Limited and Contributors. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <debug.h>
#include <spmi_common.h>
#include <pmic.h>

static struct spmi_device *mt6330_sdev;

void pmic_power_off(void)
{
	mt6330_sdev = get_spmi_device(SPMI_MASTER_1, SPMI_SLAVE_4);
	if (!mt6330_sdev)
		ERROR("[PMIC] get spmi device fail!\n");

	INFO("[PMIC] pmic power off!\n");
	spmi_ext_register_writel_field(mt6330_sdev,
			PMIC_RG_PWRHOLD_ADDR, 0,
			PMIC_RG_PWRHOLD_MASK,
			PMIC_RG_PWRHOLD_SHIFT);
}

unsigned char pmic_get_chip_version(void)
{
	int ret = 0;
	unsigned char rdata = 0;

	mt6330_sdev = get_spmi_device(SPMI_MASTER_1, SPMI_SLAVE_4);
	if (!mt6330_sdev)
		ERROR("[PMIC] get spmi device fail!\n");

	ret = spmi_ext_register_readl(mt6330_sdev,
			PMIC_SWCID0_ADDR, &rdata, 1);
	if (ret < 0)
		ERROR("[PMIC] read pmic cid fail!\n");
	INFO("[PMIC] PMIC id = %x\n", rdata);

	return rdata;
}
