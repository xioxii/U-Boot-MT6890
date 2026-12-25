#include <string.h>
#include <debug.h>
#include "dramc_v1.h"
#include <mmio.h>
#include <mtk_plat_common.h>
#include <platform_def.h>

static int dram_type;
static unsigned int freq_cnt;
static int freq_list[DRAMC_FREQ_CNT];

void init_dramc_info(struct emi_info *g_emi_info)
{
	unsigned int i;

	dram_type = (int)(g_emi_info->dram_type);
	freq_cnt = (unsigned int)(g_emi_info->freq_cnt);
	memcpy((void *)freq_list, (const void *)g_emi_info->freq_step,
		sizeof(freq_list));

	INFO("DRAM type %d\n", get_dram_type());

	for (i = 0; i < freq_cnt; i++)
		INFO("DRAM freq step %d, %d\n", i, get_dram_step_freq(i));
}

int get_dram_step_freq(unsigned int step)
{
	/* step here means ddr shuffle */
	int freq = -1;

	if (step < freq_cnt)
		freq = freq_list[step];

	return freq;
}

int get_dram_type(void)
{
	return dram_type;
}

void plat_dramc_dump_reg(void)
{
	console_init(gteearg.atf_log_port, UART_CLOCK, UART_BAUDRATE);

	INFO("[DRAMC-ATF] DRM_DEBUG_CTL(0x1000D030):0x%x\n", mmio_read_32(0x1000D030));
	INFO("[DRAMC-ATF] MTK_DRM_DEBUG_0_REG(0x1000D500):0x%x\n", mmio_read_32(0x1000D500));

	/* dump DRAMC registers */
	INFO("[DRAMC-ATF] DRAMC_AO_CHA + 0xD00(0x10230D00):0x%x\n", mmio_read_32(0x10230D00));
	INFO("[DRAMC-ATF] DDRPHY_AO_CHA + 0x1520(0x10231520):0x%x\n", mmio_read_32(0x10231520));

	INFO("[DRAMC-ATF] DRAMC_NAO_CHA + 0x80(0x102340080):0x%x\n", mmio_read_32(0x10234080));
	INFO("[DRAMC-ATF] DRAMC_NAO_CHA + 0x84(0x102340080):0x%x\n", mmio_read_32(0x10234084));
	INFO("[DRAMC-ATF] DRAMC_NAO_CHA + 0x88(0x102340080):0x%x\n", mmio_read_32(0x10234088));

	INFO("[DRAMC-ATF] DRAMC_AO_CHB + 0xD00(0x10240D00):0x%x\n", mmio_read_32(0x10240D00));
	INFO("[DRAMC-ATF] DDRPHY_AO_CHB + 0x1520(0x10241520):0x%x\n", mmio_read_32(0x10241520));

	INFO("[DRAMC-ATF] DRAMC_NAO_CHB + 0x80(0x102440080):0x%x\n", mmio_read_32(0x10244080));
	INFO("[DRAMC-ATF] DRAMC_NAO_CHB + 0x84(0x102440084):0x%x\n", mmio_read_32(0x10244084));
	INFO("[DRAMC-ATF] DRAMC_NAO_CHB + 0x88(0x102440088):0x%x\n", mmio_read_32(0x10244088));

	console_uninit();
}

