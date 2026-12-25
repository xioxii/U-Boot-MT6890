#include <mmio.h>
#include <platform_def.h>
#include <sspm_reg.h>
#include <mt_cpu_pm_mbox.h>

#define MCUPM_MBOX_3_BASE	(MTK_MCUPM_SRAM_BASE + 0xFEC0)

#define _sspm_mbox_write(id, val)\
		mmio_write_32(SSPM_MBOX_3_BASE + 4 * (id), val)
#define _sspm_mbox_read(id)\
		mmio_read_32(SSPM_MBOX_3_BASE + 4 * (id))

#define _mcupm_mbox_write(id, val)\
		mmio_write_32(MCUPM_MBOX_3_BASE + 4 * (id), val)
#define _mcupm_mbox_read(id)\
		mmio_read_32(MCUPM_MBOX_3_BASE + 4 * (id))

void mtk_set_sspm_lp_cmd(void *buf, unsigned int size)
{
	unsigned int *p = (unsigned int *)buf;
	int i;

	for (i = 0; i < size; i++)
		_sspm_mbox_write(SSPM_MBOX_SPM_CMD + i, p[i]);
}

void mtk_clr_sspm_lp_cmd(unsigned int size)
{
	int i;

	for (i = 0; i < size; i++)
		_sspm_mbox_write(SSPM_MBOX_SPM_CMD + i, 0);
}

void mtk_set_mcupm_pll_mode(unsigned int mode)
{
	if (mode < NF_MCUPM_ARMPLL_MODE)
		_mcupm_mbox_write(MCUPM_MBOX_ARMPLL_MODE, mode);
}

int mtk_get_mcupm_pll_mode(void)
{
	return _mcupm_mbox_read(MCUPM_MBOX_ARMPLL_MODE);
}

void mtk_set_mcupm_buck_mode(unsigned int mode)
{
	if (mode < NF_MCUPM_BUCK_MODE)
		_mcupm_mbox_write(MCUPM_MBOX_BUCK_MODE, mode);
}

int mtk_get_mcupm_buck_mode(void)
{
	return _mcupm_mbox_read(MCUPM_MBOX_BUCK_MODE);
}

