/*
 * Copyright (c) 2019, ARM Limited and Contributors. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <stdint.h>
#include <mmio.h>
#include <platform_def.h>
#include <debug.h>
#include "chip_sw_ver.h"
#include "md_power_config.h"

#define MD_BROM_FLOW_A 1

// disable BROM in full load
#define MD_BROM_FLOW_B 0

static int md_brom_flow_check(void)
{
	return MD_BROM_FLOW_A;
}

uint64_t lk_boot_up_md(uint64_t arg1, uint64_t arg2,
               uint64_t *ret1, uint64_t *ret2, uint64_t *ret3)
{
	int md_brom_flow;

	md_brom_flow = md_brom_flow_check();
	if (md_brom_flow == MD_BROM_FLOW_A) {
		mmio_write_32(MD_BOOT_VECTOR_EN, 1);
		*ret1 = mmio_read_32(MD_BOOT_EN_BASE+0x4);
		*ret2 = mmio_read_32(MD_BOOT_EN_BASE+0x8);
		return 0;
	} else if (md_brom_flow == MD_BROM_FLOW_B) {
		*ret1 = mmio_read_32(MD_BOOT_EN_BASE+0x4);
		*ret2 = mmio_read_32(MD_BOOT_EN_BASE+0x8);
		return 0;
	} else
		return 1;
}

uint64_t lk_boot_up_md_for_ungate(uint64_t arg1, uint64_t arg2,
		uint64_t *ret1, uint64_t *ret2, uint64_t *ret3)
{
	if ((arg1 == 1) || (arg1 == 0))
		mmio_write_32(MD_BOOT_VECTOR_EN, arg1);
	return 0;
}

uint64_t lk_md_bypass_brom(uint64_t arg1, uint64_t arg2,
		uint64_t *ret1, uint64_t *ret2, uint64_t *ret3)
{
	if (arg1 == 1) {
		mmio_write_32(MDPERIMISC_BASE + 0x010C, 0x5500);
		mmio_write_32(MDPERIMISC_BASE + 0x0104, 0x0);
		mmio_write_32(MDPERIMISC_BASE + 0x0108, 0x1);
		return 1;
	} else if (arg1 == 0) {
		return 0;
	} else
		return 0xffff;
}

uint64_t kernel_boot_up_md(uint64_t arg1, uint64_t arg2,
		uint64_t *ret1, uint64_t *ret2, uint64_t *ret3)
{
	int md_brom_flow;

	md_brom_flow = md_brom_flow_check();
	if (md_brom_flow == MD_BROM_FLOW_A) {
		mmio_write_32(MD_BOOT_VECTOR_EN, 1);
		*ret1 = mmio_read_32(MD_BOOT_EN_BASE+0x70);
		*ret2 = mmio_read_32(MD_BOOT_EN_BASE+0x74);
		return 0;
	} else if (md_brom_flow == MD_BROM_FLOW_B) {
		mmio_write_32(MDPERIMISC_BASE + 0x010C, 0x5500);
		mmio_write_32(MDPERIMISC_BASE + 0x0104, 0x0);
		 mmio_write_32(MDPERIMISC_BASE + 0x0108, 0x1);
		mmio_write_32(MD_BOOT_VECTOR_EN, 1);
		*ret1 = mmio_read_32(MD_BOOT_EN_BASE+0x70);
		*ret2 = mmio_read_32(MD_BOOT_EN_BASE+0x74);
		return 0;
	} else
		return 1;
}

uint64_t kernel_check_md_done(uint64_t arg1, uint64_t arg2,
                  uint64_t *ret1, uint64_t *ret2, uint64_t *ret3)
{
	int md_brom_flow;

	md_brom_flow = md_brom_flow_check();
	if (md_brom_flow == MD_BROM_FLOW_A) {
		arg2 = mmio_read_32(SECURE_AO_BASE + 0x824);
		*ret1 = mmio_read_32(SECURE_AO_BASE + 0x828);
		*ret2 = mmio_read_32(SECURE_AO_BASE + 0x82c);
		*ret3 = mmio_read_32(SECURE_AO_BASE + 0x830);
		if ((arg2 == 0x01) && (*ret1 == 0x01) && (*ret2 == 0x01)
			&& (*ret3 == 0x01)) {
			return 0;
		} else
			return 1;
	} else if (md_brom_flow == MD_BROM_FLOW_B) {
		return 0;
	} else
		return 1;
}

uint64_t kernel_check_md_flag(uint64_t arg1, uint64_t arg2,
				  uint64_t *ret1, uint64_t *ret2, uint64_t *ret3)
{
	unsigned int ret0 = 0;

	ret0 = mmio_read_32(SECURE_AO_BASE + 0x824);
	*ret1 = mmio_read_32(SECURE_AO_BASE + 0x828);
	*ret2 = mmio_read_32(SECURE_AO_BASE + 0x82c);
	*ret3 = mmio_read_32(SECURE_AO_BASE + 0x830);
	return ret0;
}

uint64_t dump_md_boot_status(uint64_t arg1, uint64_t arg2,
				  uint64_t *ret1, uint64_t *ret2, uint64_t *ret3)
{
	mmio_write_32(MD_BOOT_STATUS_BASE + 0x700, 2);
	*ret1 = mmio_read_32(MD_BOOT_STATUS_BASE + 0x300);
	mmio_write_32(MD_BOOT_STATUS_BASE + 0x700, 3);
	*ret2 = mmio_read_32(MD_BOOT_STATUS_BASE + 0x300);

	return 0;
}

