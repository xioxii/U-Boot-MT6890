/*
 * Copyright (c) 2019, ARM Limited and Contributors. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <stdint.h>
#include <mmio.h>
#include <platform_def.h>
#include <debug.h>

#define DUMMY_AP_MODE 1
#define NORMAL_AP_MODE 0

/* -- MD1 Bank 0 */
#define MD_HW_REMAP_BASE    (IO_PHYS + 0x43000)
#define MD1_BANK0_MDMCU_INFRA_MAP0 (MD_HW_REMAP_BASE + 0x000)
#define MD1_BANK0_MDMCU_INFRA_MAP1 (MD_HW_REMAP_BASE + 0x004)
#define MD1_BANK0_MDMCU_INFRA_MAP2 (MD_HW_REMAP_BASE + 0x008)
/* -- MD1 Bank 1 */
#define MD1_BANK1_MDMCU_INFRA_MAP0 (MD_HW_REMAP_BASE + 0x008)
#define MD1_BANK1_MDMCU_INFRA_MAP1 (MD_HW_REMAP_BASE + 0x00C)
#define MD1_BANK1_MDMCU_INFRA_MAP2 (MD_HW_REMAP_BASE + 0x010)
#define MD1_BANK1_MDMCU_INFRA_MAP3 (MD_HW_REMAP_BASE + 0x014)
/* -- MD1 Bank 4 */
#define MD1_BANK4_MDMCU_INFRA_MAP0 (MD_HW_REMAP_BASE + 0x014)
#define MD1_BANK4_MDMCU_INFRA_MAP1 (MD_HW_REMAP_BASE + 0x018)
#define MD1_BANK4_MDMCU_INFRA_MAP2 (MD_HW_REMAP_BASE + 0x01C)
#define MD1_BANK4_MDMCU_INFRA_MAP3 (MD_HW_REMAP_BASE + 0x020)

#define CCIF1_SRAM_D0  (IO_PHYS + 0x20B1D0)
#define CCIF1_SRAM_D4  (IO_PHYS + 0x20B1D4)
#define CCIF1_SRAM_D8  (IO_PHYS + 0x20B1D8)
#define CCIF1_SRAM_DC  (IO_PHYS + 0x20B1DC)
#define CCIF1_SRAM_E0  (IO_PHYS + 0x20B1E0)
#define CCIF1_SRAM_E4  (IO_PHYS + 0x20B1E4)
#define CCIF1_SRAM_E8  (IO_PHYS + 0x20B1E8)
#define CCIF1_SRAM_EC  (IO_PHYS + 0x20B1EC)
#define CCIF1_SRAM_F0  (IO_PHYS + 0x20B1F0)

static int md_dummy_ap_check(void)
{
	return NORMAL_AP_MODE;
}

uint64_t md_bank0_hw_remap(uint64_t lo32_addr, uint64_t hi32_addr,
    uint64_t *ret1, uint64_t *ret2, uint64_t *ret3)
{
	uint64_t md_remap_addr = ((lo32_addr&0xFFFFFFFF) | (hi32_addr << 32));
	unsigned int write_val;

	INFO("BANK0_MAP_ADDR(0x%llX, 0x%llX, 0x%llX)",
			md_remap_addr, lo32_addr, hi32_addr);
	/* For MDx_BANK0_MAP0: 10 bits each */
	write_val = (((md_remap_addr >> 25) & 0x3FF)
			+ (((md_remap_addr + 0x2000000*1) >> 15) & 0xFFC00)
			+ (((md_remap_addr + 0x2000000*2) >> 5) & 0x3FF00000));
	mmio_write_32(MD1_BANK0_MDMCU_INFRA_MAP0, write_val);
	mmio_write_32(CCIF1_SRAM_D0, write_val);
	/* For MDx_BANK0_MAP1 */
	write_val = ((((md_remap_addr + 0x2000000*3) >> 25) & 0x3FF)
			+ (((md_remap_addr + 0x2000000*4) >> 15) & 0xFFC00)
			+ (((md_remap_addr + 0x2000000*5) >> 5) & 0x3FF00000));
	mmio_write_32(MD1_BANK0_MDMCU_INFRA_MAP1, write_val);
	mmio_write_32(CCIF1_SRAM_D4, write_val);
	/* For MDx_BANK0_MAP2 */
	write_val = mmio_read_32(MD1_BANK0_MDMCU_INFRA_MAP2); /*29:20 for b1*/
	write_val = ((((md_remap_addr + 0x2000000*6) >> 25) & 0x3FF)
			+ (((md_remap_addr + 0x2000000*7) >> 15) & 0xFFC00)
			+ (write_val & 0x3FF00000));
	mmio_write_32(MD1_BANK0_MDMCU_INFRA_MAP2, write_val);
	mmio_write_32(CCIF1_SRAM_D8, write_val);

	*ret1 = mmio_read_32(MD1_BANK0_MDMCU_INFRA_MAP0);
	*ret2 = mmio_read_32(MD1_BANK0_MDMCU_INFRA_MAP1);
	*ret3 = mmio_read_32(MD1_BANK0_MDMCU_INFRA_MAP2);

	INFO("BANK0_MAP0 value:0x%llX\n", *ret1);
	INFO("BANK0_MAP1 value:0x%llX\n", *ret2);
	INFO("BANK0_MAP2 value:0x%llX\n", *ret3);

	return 0;
}

uint64_t md_bank1_hw_remap(uint64_t lo32_addr, uint64_t hi32_addr,
    uint64_t *ret1, uint64_t *ret2, uint64_t *ret3)
{
	uint64_t md_remap_addr = ((lo32_addr&0xFFFFFFFF) | (hi32_addr << 32));
	uint64_t ret0;
	unsigned int write_val;

	INFO("BANK1_MAP_ADDR(0x%llX, 0x%llX, 0x%llX)",
			md_remap_addr, lo32_addr, hi32_addr);

	// MD needs extra 3*32MB in dummy ap mode for storage
	if(md_dummy_ap_check() == DUMMY_AP_MODE) {
		write_val = mmio_read_32(MD1_BANK1_MDMCU_INFRA_MAP0); /*29:19, 19:0 for b0*/
		write_val = ((((md_remap_addr + 0x2000000*8) >> 5) & 0x3FF00000)
				+ (write_val & 0xFFFFF));
		mmio_write_32(MD1_BANK1_MDMCU_INFRA_MAP0, write_val);
		mmio_write_32(CCIF1_SRAM_D8, write_val);

		write_val = mmio_read_32(MD1_BANK1_MDMCU_INFRA_MAP1); /*29:19, 19:0 for b0*/
		write_val = ((((md_remap_addr + 0x2000000*9) >> 25) & 0x3FF)
				+ (((md_remap_addr + 0x2000000*10) >> 15) & 0xFFC00)
				+ (write_val & 0xFFFFF));
		mmio_write_32(MD1_BANK1_MDMCU_INFRA_MAP1, write_val);
		mmio_write_32(CCIF1_SRAM_DC, write_val);
	}
	// for MD DSP special request,
	// MD DSP only can access higher memory, so ask to add hw remap to BANK0
	/* 0: no need set. bank1 only map md offset A/C/E000000 to bank1 18/1A/1E */
	write_val = ((((md_remap_addr + 0x2000000*5) >> 25) & 0x3FF)
			+ (((md_remap_addr + 0x2000000*6) >> 15) & 0xFFC00)
			+ (((md_remap_addr + 0x2000000*7) >> 5) & 0x3FF00000));
	mmio_write_32(MD1_BANK1_MDMCU_INFRA_MAP2, write_val);
	mmio_write_32(CCIF1_SRAM_E0, write_val);

	mmio_write_32(MD1_BANK1_MDMCU_INFRA_MAP3, 0);
	mmio_write_32(CCIF1_SRAM_E4, 0);

	ret0 = mmio_read_32(MD1_BANK1_MDMCU_INFRA_MAP0);
	*ret1 = mmio_read_32(MD1_BANK1_MDMCU_INFRA_MAP1);
	*ret2 = mmio_read_32(MD1_BANK1_MDMCU_INFRA_MAP2);
	*ret3 = mmio_read_32(MD1_BANK1_MDMCU_INFRA_MAP3);

	INFO("BANK1_MAP0 value:0x%llX\n", ret0);
	INFO("BANK1_MAP1 value:0x%llX\n", *ret1);
	INFO("BANK1_MAP2 value:0x%llX\n", *ret2);
	INFO("BANK1_MAP3 value:0x%llX\n", *ret3);

	return ret0;
}

uint64_t md_bank4_hw_remap(uint64_t lo32_addr, uint64_t hi32_addr,
        uint64_t slot, uint64_t *ret1)
{
	int64_t md_remap_addr = ((lo32_addr&0xFFFFFFFF) | (hi32_addr << 32));
	unsigned int infra_reg_addr, ccif_sram_addr;
	// needs to shift 32MB for HW REMAP design
	// reserve BANK4_MAP0 [19:10] for FP_MD_norm_dummy_120
	unsigned int write_val;

	INFO("BANK4_MAP_ADDR(0x%llX, 0x%llX, 0x%llX)",
		md_remap_addr, lo32_addr, hi32_addr);

	switch (slot) {
	case 0:
		infra_reg_addr = MD1_BANK4_MDMCU_INFRA_MAP0;
		write_val = mmio_read_32(MD1_BANK4_MDMCU_INFRA_MAP0);
		write_val &= ~(0x3FF00000);
		write_val |= ((md_remap_addr >> 5) & 0x3FF00000);
		ccif_sram_addr = CCIF1_SRAM_E4;
		break;
	case 1:
		infra_reg_addr = MD1_BANK4_MDMCU_INFRA_MAP1;
		write_val = mmio_read_32(MD1_BANK4_MDMCU_INFRA_MAP1);
		write_val &= ~(0x3FF);
		write_val |= ((md_remap_addr >> 25) & 0x3FF);
		ccif_sram_addr = CCIF1_SRAM_E8;
		break;
	case 2:
		infra_reg_addr = MD1_BANK4_MDMCU_INFRA_MAP1;
		write_val = mmio_read_32(MD1_BANK4_MDMCU_INFRA_MAP1);
		write_val &= ~(0xFFC00);
		write_val |= ((md_remap_addr >> 15) & 0xFFC00);
		ccif_sram_addr = CCIF1_SRAM_E8;
		break;
	case 3:
		infra_reg_addr = MD1_BANK4_MDMCU_INFRA_MAP1;
		write_val = mmio_read_32(MD1_BANK4_MDMCU_INFRA_MAP1);
		write_val &= ~(0x3FF00000);
		write_val |= ((md_remap_addr >> 5) & 0x3FF00000);
		ccif_sram_addr = CCIF1_SRAM_E8;
		break;
	case 4:
		infra_reg_addr = MD1_BANK4_MDMCU_INFRA_MAP2;
		write_val = mmio_read_32(MD1_BANK4_MDMCU_INFRA_MAP2);
		write_val &= ~(0x3FF);
		write_val |= ((md_remap_addr >> 25) & 0x3FF);
		ccif_sram_addr = CCIF1_SRAM_EC;
		 break;
	case 5:
		infra_reg_addr = MD1_BANK4_MDMCU_INFRA_MAP2;
		write_val = mmio_read_32(MD1_BANK4_MDMCU_INFRA_MAP2);
		write_val &= ~(0xFFC00);
		write_val |= ((md_remap_addr >> 15) & 0xFFC00);
		ccif_sram_addr = CCIF1_SRAM_EC;
		break;
	case 6:
		infra_reg_addr = MD1_BANK4_MDMCU_INFRA_MAP2;
		write_val = mmio_read_32(MD1_BANK4_MDMCU_INFRA_MAP2);
		write_val &= ~(0x3FF00000);
		write_val |= ((md_remap_addr >> 5) & 0x3FF00000);
		ccif_sram_addr = CCIF1_SRAM_EC;
		break;
	case 7:
		infra_reg_addr = MD1_BANK4_MDMCU_INFRA_MAP3;
		write_val = mmio_read_32(MD1_BANK4_MDMCU_INFRA_MAP3);
		write_val &= ~(0x3FF);
		write_val |= ((md_remap_addr >> 25) & 0x3FF);
		ccif_sram_addr = CCIF1_SRAM_F0;
		break;
	default:
		return 0;
	}

	/* For MDx_BANK4_MAP */
	mmio_write_32(infra_reg_addr, write_val);
	mmio_write_32(ccif_sram_addr, write_val);

	*ret1 = mmio_read_32(infra_reg_addr);
	INFO("BANK4_MAP(%llu) value:0x%llX\n", slot, *ret1);

	return 0;
}

uint64_t md_sib_hw_remap(uint64_t lo32_addr, uint64_t hi32_addr,
    uint64_t *ret1, uint64_t *ret2, uint64_t *ret3)
{
#if 0
    uint64_t md_remap_addr = ((lo32_addr&0xFFFFFFFF) | (hi32_addr << 32));
    unsigned int write_val;

    INFO("SIBLOG_MAP_ADDR(0x%llX, 0x%llX, 0x%llX)",
        md_remap_addr, lo32_addr, hi32_addr);
    /* For MDx_SIBLOG_BANK_MAP0: 8 bits each */
    write_val = (((md_remap_addr >> 27) & 0xFF)
            + (((md_remap_addr + 0x8000000*1) >> 19) & 0xFF00)
            + (((md_remap_addr + 0x8000000*2) >> 11) & 0xFF0000)
            + (((md_remap_addr + 0x8000000*3) >> 3) & 0xFF000000));
    mmio_write_32(MD1_SIBLOG_MDHW_INFRA_MAP0, write_val);
    mmio_write_32(MD1_SIBLOG_MDHW_SUB_INFRA_MAP0, write_val);
    /* For MDx_SIBLOG_BANK_MAP1 */
    md_remap_addr += (0x8000000*4);
    write_val = (((md_remap_addr >> 27) & 0xFF)
            + (((md_remap_addr + 0x8000000*1) >> 19) & 0xFF00)
            + (((md_remap_addr + 0x8000000*2) >> 11) & 0xFF0000)
            + (((md_remap_addr + 0x8000000*3) >> 3) & 0xFF000000));
    mmio_write_32(MD1_SIBLOG_MDHW_INFRA_MAP1, write_val);
    mmio_write_32(MD1_SIBLOG_MDHW_SUB_INFRA_MAP1, write_val);
    /* For MDx_SIBLOG_BANK_MAP2 */
    md_remap_addr += (0x8000000*4);
    write_val = (((md_remap_addr >> 27) & 0xFF)
            + (((md_remap_addr + 0x8000000*1) >> 19) & 0xFF00)
            + (((md_remap_addr + 0x8000000*2) >> 11) & 0xFF0000)
            + (((md_remap_addr + 0x8000000*3) >> 3) & 0xFF000000));
    mmio_write_32(MD1_SIBLOG_MDHW_INFRA_MAP2, write_val);
    mmio_write_32(MD1_SIBLOG_MDHW_SUB_INFRA_MAP2, write_val);

    *ret1 = mmio_read_32(MD1_SIBLOG_MDHW_INFRA_MAP0);
    *ret2 = mmio_read_32(MD1_SIBLOG_MDHW_INFRA_MAP1);
    *ret3 = mmio_read_32(MD1_SIBLOG_MDHW_INFRA_MAP2);

    INFO("SIBLOG_BANK_MAP0 value:0x%llX\n", *ret1);
    INFO("SIBLOG_BANK_MAP1 value:0x%llX\n", *ret2);
    INFO("SIBLOG_BANK_MAP2 value:0x%llX\n", *ret3);
#endif
    return 0;
}

