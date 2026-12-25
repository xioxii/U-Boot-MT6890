#include <arch_helpers.h>
#include <debug.h>
#include <mmio.h>
#include <mt_spm.h>
#include <mt_spm_internal.h>
#include <mt_spm_reg.h>
#include <mt_spm_vcorefs.h>
#include <mt_spm_pmic_wrap.h>
#include <plat_pm.h>
#include <platform.h>
#include <platform_def.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#define DEFAULT_VOLT_VSRAM      (100000)
#define DEFAULT_VOLT_VCORE      (100000)
#define NR_PMIC_WRAP_CMD (NR_IDX_ALL)
#define MAX_RETRY_COUNT (100)
#define SPM_DATA_SHIFT (16)

#define BUCK_VCORE		(0x01AC)
#define SRCCLKENI2		(0x0411)
#define RESERVED_CMD		(0x0000)
#define BUCK_VMDDR_VOLT		(0x1F2F)
#define BUCK_VMDDR_MODE		(0x1D07)
#define BUCK_VMDDQ		(0x1D17)

struct pmic_wrap_cmd {
	unsigned long cmd_addr;
	unsigned long cmd_wdata;
};

struct pmic_wrap_setting {
	enum pmic_wrap_phase_id phase;
	struct pmic_wrap_cmd addr[NR_PMIC_WRAP_CMD];
	struct {
		struct {
			unsigned long cmd_addr;
			unsigned long cmd_wdata;
		} _[NR_PMIC_WRAP_CMD];
		const int nr_idx;
	} set[NR_PMIC_WRAP_PHASE];
};

static struct pmic_wrap_setting pw = {
	.phase = NR_PMIC_WRAP_PHASE,    /* invalid setting for init */
	.addr = {{0, 0} },
	.set[PMIC_WRAP_PHASE_ALLINONE] = {
		._[CMD_0]	= {BUCK_VCORE, 0x0038,},/* 0.750 V */
		._[CMD_1]	= {BUCK_VCORE, 0x0028,},/* 0.650 V */
		._[CMD_2]	= {BUCK_VCORE, 0x0020,},/* 0.600 V */
		._[CMD_3]	= {BUCK_VCORE, 0x0018,},/* 0.575 V */
		._[CMD_4]	= {BUCK_VMDDR_MODE, 0x3,},
		._[CMD_5]	= {SRCCLKENI2, 0x1,},
		._[CMD_6]	= {SRCCLKENI2, 0x0,},
		._[CMD_7]	= {BUCK_VMDDR_VOLT, 0x4,}, /* 0.750 V */
		._[CMD_8]	= {BUCK_VMDDR_VOLT, 0x1,}, /* 0.600 V */
		._[CMD_9]	= {BUCK_VMDDQ, 0x0,},
		._[CMD_10]	= {BUCK_VMDDQ, 0x1,},
		._[CMD_11]	= {BUCK_VMDDR_MODE, 0x1,},
		.nr_idx = NR_IDX_ALL,
	},
};

void _mt_spm_pmic_table_init(void)
{
	struct pmic_wrap_cmd pwrap_cmd_default[NR_PMIC_WRAP_CMD] = {
		{(uint32_t)SPM_DVFS_CMD0, (uint32_t)SPM_DVFS_CMD0,},
		{(uint32_t)SPM_DVFS_CMD1, (uint32_t)SPM_DVFS_CMD1,},
		{(uint32_t)SPM_DVFS_CMD2, (uint32_t)SPM_DVFS_CMD2,},
		{(uint32_t)SPM_DVFS_CMD3, (uint32_t)SPM_DVFS_CMD3,},
		{(uint32_t)SPM_DVFS_CMD4, (uint32_t)SPM_DVFS_CMD4,},
		{(uint32_t)SPM_DVFS_CMD5, (uint32_t)SPM_DVFS_CMD5,},
		{(uint32_t)SPM_DVFS_CMD6, (uint32_t)SPM_DVFS_CMD6,},
		{(uint32_t)SPM_DVFS_CMD7, (uint32_t)SPM_DVFS_CMD7,},
		{(uint32_t)SPM_DVFS_CMD8, (uint32_t)SPM_DVFS_CMD8,},
		{(uint32_t)SPM_DVFS_CMD9, (uint32_t)SPM_DVFS_CMD9,},
		{(uint32_t)SPM_DVFS_CMD10, (uint32_t)SPM_DVFS_CMD10,},
		{(uint32_t)SPM_DVFS_CMD11, (uint32_t)SPM_DVFS_CMD11,},
	};

	memcpy(pw.addr, pwrap_cmd_default, sizeof(pwrap_cmd_default));
}

void mt_spm_pmic_wrap_set_phase(enum pmic_wrap_phase_id phase)
{
	int idx;

	if (phase >= NR_PMIC_WRAP_PHASE)
		return;

	if (pw.phase == phase)
		return;

	if (pw.addr[0].cmd_addr == 0)
		_mt_spm_pmic_table_init();

	pw.phase = phase;

	mmio_write_32(POWERON_CONFIG_EN, SPM_REGWR_CFG_KEY | BCLK_CG_EN_LSB);
	for (idx = 0; idx < pw.set[phase].nr_idx; idx++)
		mmio_write_32(pw.addr[idx].cmd_addr,
				(pw.set[phase]._[idx].cmd_addr << SPM_DATA_SHIFT) | (pw.set[phase]._[idx].cmd_wdata));
}

void mt_spm_pmic_wrap_set_cmd(enum pmic_wrap_phase_id phase, uint32_t idx, uint32_t cmd_wdata)
{                /* just set wdata value */
	if (phase >= NR_PMIC_WRAP_PHASE)
		return;

	if (idx >= pw.set[phase].nr_idx)
		return;

	pw.set[phase]._[idx].cmd_wdata = cmd_wdata;

	mmio_write_32(POWERON_CONFIG_EN, SPM_REGWR_CFG_KEY | BCLK_CG_EN_LSB);
	if (pw.phase == phase)
		mmio_write_32(pw.addr[idx].cmd_addr,
				(pw.set[phase]._[idx].cmd_addr << SPM_DATA_SHIFT) | cmd_wdata);

}

uint64_t mt_spm_pmic_wrap_get_cmd(enum pmic_wrap_phase_id phase, uint32_t idx)
{                /* just get wdata value */
	if (phase >= NR_PMIC_WRAP_PHASE)
		return 0;

	if (idx >= pw.set[phase].nr_idx)
		return 0;

	return pw.set[phase]._[idx].cmd_wdata;
}

void mt_spm_dump_pmic_warp_reg(void)
{
	uint32_t temp;
	uint32_t i;

	for (i = 0; i <= 0x3E8; i += 0x4) {
		temp = mmio_read_32(PMIC_WRAP_BASE + i);
		ERROR("#@# pmic_wrap_reg(0x%x) = 0x%x\n", i, temp);
	}

	for (i = 0xC00; i <= 0xC28; i += 0x4) {
		temp = mmio_read_32(PMIC_WRAP_BASE + i);
		ERROR("#@# pmic_wrap_reg(0x%x) = 0x%x\n", i, temp);
	}

	for (i = 0xF00; i <= 0xF54; i += 0x4) {
		temp = mmio_read_32(PMIC_WRAP_BASE + i);
		ERROR("#@# pmic_wrap_reg(0x%x) = 0x%x\n", i, temp);
	}
}
