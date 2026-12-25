// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (C) 2026 MediaTek MT6890 U-Boot port
 */

#include <cpu_func.h>
#include <fdtdec.h>
#include <init.h>
#include <asm/global_data.h>
#include <linux/arm-smccc.h>
#include <linux/types.h>

DECLARE_GLOBAL_DATA_PTR;

/* Highest address available to relocated U-Boot below the reserved regions. */
#define MT6890_USABLE_RAM_TOP		0x4f000000ULL

int dram_init(void)
{
	int ret;

	ret = fdtdec_setup_mem_size_base();
	if (ret)
		return ret;

	return 0;
}

int dram_init_banksize(void)
{
	gd->bd->bi_dram[0].start = gd->ram_base;
	gd->bd->bi_dram[0].size = gd->ram_size;

	return 0;
}

phys_addr_t board_get_usable_ram_top(phys_size_t total_size)
{
	if (gd->ram_top > MT6890_USABLE_RAM_TOP)
		return MT6890_USABLE_RAM_TOP;

	return gd->ram_top;
}

void reset_cpu(void)
{
	struct arm_smccc_res res;

	/* PSCI 0.2 SYSTEM_RESET through BL31. */
	arm_smccc_smc(0x84000009, 0, 0, 0, 0, 0, 0, 0, &res);

	while (1)
		;
}

int print_cpuinfo(void)
{
	printf("CPU:   MediaTek MT6890\n");

	return 0;
}
