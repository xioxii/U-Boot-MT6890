#include <debug.h>
#include <smpu.h>

uint32_t disable_smpu(void)
{
	uint32_t smpu_con, smpu_con_old;
	//disable SMPU +++
	smpu_con = smpu_readl(PERIAXI_AXI_LMT_CON1);
	smpu_con_old = smpu_con;
	smpu_con |= SMPU_ENABLE_BIT;
	smpu_writel(PERIAXI_AXI_LMT_CON1, smpu_con);
	smpu_con = smpu_readl(PERIAXI_AXI_LMT_CON1);
	INFO("[SMPU] Disable SMPU, REG = 0x%x -> 0x%x\n", smpu_con_old, smpu_con);
	//disable SMPU ---

	return 0;
}

