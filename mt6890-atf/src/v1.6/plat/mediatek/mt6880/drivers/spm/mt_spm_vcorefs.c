#include <arch_helpers.h>
#include <debug.h>
#include <delay_timer.h>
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
#include <mtk_rgu.h>
#include <mtk_sip_svc.h>
#include <dramc_v1.h>
#include <mtk_dbgtop.h>

#define VCORE_DRM_ENABLE (1U << 31)
#define V_VMODE_SHIFT 0
#define VCORE_MAX_OPP 4
#define DRAM_MAX_OPP 7

static int spm_dvfs_init_done;
static int dvfs_enable_done;
static int vcore_opp_0_uv = 750000;
static int vcore_opp_1_uv = 650000;
static int vcore_opp_2_uv = 600000;
static int vcore_opp_3_uv = 550000;

#define VCORE_CT_ENABLE (1U << 5)

#define dvfsrc_rmw(addr, val, mask, shift) \
	mmio_write_32(addr, (mmio_read_32(addr) & ~(mask << shift)) \
			| (val << shift))

static struct pwr_ctrl vcorefs_ctrl = {
	.wake_src		= R12_CPU_WAKEUP,

	/* default VCORE DVFS is disabled */
	.pcm_flags = SPM_FLAG_RUN_COMMON_SCENARIO,
	/* Auto-gen Start */

	/* SPM_AP_STANDBY_CON */
	.reg_wfi_op = 0,
	.reg_wfi_type = 0,
	.reg_mp0_cputop_idle_mask = 0,
	.reg_mp1_cputop_idle_mask = 0,
	.reg_mcusys_idle_mask = 0,
	.reg_md_apsrc_1_sel = 0,
	.reg_md_apsrc_0_sel = 0,
	.reg_conn_apsrc_sel = 0,

	/* SPM_SRC6_MASK */
	.reg_dpmaif_srcclkena_mask_b = 1,
	.reg_dpmaif_infra_req_mask_b = 1,
	.reg_dpmaif_apsrc_req_mask_b = 1,
	.reg_dpmaif_vrf18_req_mask_b = 1,
	.reg_dpmaif_ddr_en_mask_b = 1,
	.reg_pcie1_active_srcclkena_mask_b = 1,
	.reg_pcie1_active_infra_req_mask_b = 1,
	.reg_pcie1_active_apsrc_req_mask_b = 1,
	.reg_pcie1_active_vrf18_req_mask_b = 1,
	.reg_pcie1_active_ddr_en_mask_b = 1,
	.reg_pcie2_active_srcclkena_mask_b = 1,
	.reg_pcie2_active_infra_req_mask_b = 1,
	.reg_pcie2_active_apsrc_req_mask_b = 1,
	.reg_pcie2_active_vrf18_req_mask_b = 1,
	.reg_pcie2_active_ddr_en_mask_b = 1,
	.reg_pcie3_active_srcclkena_mask_b = 1,
	.reg_pcie3_active_infra_req_mask_b = 1,
	.reg_pcie3_active_apsrc_req_mask_b = 1,
	.reg_pcie3_active_vrf18_req_mask_b = 1,
	.reg_pcie3_active_ddr_en_mask_b = 1,
	.reg_pcie1_srcclkena_mask_b = 1,
	.reg_pcie1_infra_req_mask_b = 1,
	.reg_pcie1_apsrc_req_mask_b = 1,
	.reg_pcie1_vrf18_req_mask_b = 1,
	.reg_pcie1_ddr_en_mask_b = 0,
	.reg_pcie2_srcclkena_mask_b = 1,
	.reg_pcie2_infra_req_mask_b = 1,
	.reg_pcie2_apsrc_req_mask_b = 1,
	.reg_pcie2_vrf18_req_mask_b = 1,
	.reg_pcie2_ddr_en_mask_b = 0,
	.reg_pcie3_srcclkena_mask_b = 1,
	.reg_pcie3_infra_req_mask_b = 1,

	/* SPM_SRC_REQ */
	.reg_spm_apsrc_req = 0,
	.reg_spm_f26m_req = 0,
	.reg_spm_infra_req = 0,
	.reg_spm_vrf18_req = 0,
	.reg_spm_ddr_en_req = 0,
	.reg_spm_dvfs_req = 0,
	.reg_spm_sw_mailbox_req = 0,
	.reg_spm_sspm_mailbox_req = 0,
	.reg_spm_adsp_mailbox_req = 0,
	.reg_spm_scp_mailbox_req = 0,

	/* SPM_SRC_MASK */
	.reg_md_srcclkena_0_mask_b = 1,
	.reg_md_srcclkena2infra_req_0_mask_b = 0,
	.reg_md_apsrc2infra_req_0_mask_b = 1,
	.reg_md_apsrc_req_0_mask_b = 1,
	.reg_md_vrf18_req_0_mask_b = 1,
	.reg_md_ddr_en_0_mask_b = 1,
	.reg_md_srcclkena_1_mask_b = 0,
	.reg_md_srcclkena2infra_req_1_mask_b = 0,
	.reg_md_apsrc2infra_req_1_mask_b = 0,
	.reg_md_apsrc_req_1_mask_b = 0,
	.reg_md_vrf18_req_1_mask_b = 0,
	.reg_md_ddr_en_1_mask_b = 0,
	.reg_conn_srcclkena_mask_b = 1,
	.reg_conn_srcclkenb_mask_b = 0,
	.reg_conn_infra_req_mask_b = 1,
	.reg_conn_apsrc_req_mask_b = 1,
	.reg_conn_vrf18_req_mask_b = 1,
	.reg_conn_ddr_en_mask_b = 1,
	.reg_conn_vfe28_mask_b = 0,
	.reg_srcclkeni0_srcclkena_mask_b = 1,
	.reg_srcclkeni0_infra_req_mask_b = 1,
	.reg_srcclkeni1_srcclkena_mask_b = 0,
	.reg_srcclkeni1_infra_req_mask_b = 0,
	.reg_srcclkeni2_srcclkena_mask_b = 0,
	.reg_srcclkeni2_infra_req_mask_b = 0,
	.reg_infrasys_apsrc_req_mask_b = 0,
	.reg_infrasys_ddr_en_mask_b = 1,
	.reg_md32_srcclkena_mask_b = 0,
	.reg_md32_infra_req_mask_b = 0,
	.reg_md32_apsrc_req_mask_b = 1,
	.reg_md32_vrf18_req_mask_b = 0,
	.reg_md32_ddr_en_mask_b = 1,

	/* SPM_SRC2_MASK */
	.reg_scp_srcclkena_mask_b = 1,
	.reg_scp_infra_req_mask_b = 1,
	.reg_scp_apsrc_req_mask_b = 1,
	.reg_scp_vrf18_req_mask_b = 1,
	.reg_scp_ddr_en_mask_b = 1,
	.reg_netsys_srcclkena_mask_b = 1,
	.reg_netsys_infra_req_mask_b = 1,
	.reg_netsys_apsrc_req_mask_b = 1,
	.reg_netsys_vrf18_req_mask_b = 1,
	.reg_netsys_ddr_en_mask_b = 1,
	.reg_ufs_srcclkena_mask_b = 1,
	.reg_ufs_infra_req_mask_b = 1,
	.reg_ufs_apsrc_req_mask_b = 1,
	.reg_ufs_vrf18_req_mask_b = 1,
	.reg_ufs_ddr_en_mask_b = 1,
	.reg_disp0_apsrc_req_mask_b = 1,
	.reg_disp0_ddr_en_mask_b = 1,
	.reg_disp1_apsrc_req_mask_b = 1,
	.reg_disp1_ddr_en_mask_b = 1,
	.reg_gce_infra_req_mask_b = 1,
	.reg_gce_apsrc_req_mask_b = 1,
	.reg_gce_vrf18_req_mask_b = 1,
	.reg_gce_ddr_en_mask_b = 1,
	.reg_usb_srcclkena_mask_b = 1,
	.reg_usb_infra_req_mask_b = 1,
	.reg_usb_apsrc_req_mask_b = 1,
	.reg_usb_vrf18_req_mask_b = 1,
	.reg_usb_ddr_en_mask_b = 1,
	.reg_cg_check_srcclkena_mask_b = 0,
	.reg_cg_check_apsrc_req_mask_b = 0,
	.reg_cg_check_vrf18_req_mask_b = 0,
	.reg_cg_check_ddr_en_mask_b = 0,

	/* SPM_SRC3_MASK */
	.reg_dvfsrc_event_trigger_mask_b = 1,
	.reg_sw2spm_int0_mask_b = 0,
	.reg_sw2spm_int1_mask_b = 0,
	.reg_sw2spm_int2_mask_b = 0,
	.reg_sw2spm_int3_mask_b = 0,
	.reg_sc_adsp2spm_wakeup_mask_b = 0,
	.reg_sc_sspm2spm_wakeup_mask_b = 0,
	.reg_sc_scp2spm_wakeup_mask_b = 0,
	.reg_csyspwrreq_mask = 1,
	.reg_spm_srcclkena_reserved_mask_b = 0,
	.reg_spm_infra_req_reserved_mask_b = 0,
	.reg_spm_apsrc_req_reserved_mask_b = 0,
	.reg_spm_vrf18_req_reserved_mask_b = 0,
	.reg_spm_ddr_en_reserved_mask_b = 0,
	.reg_mcupm_srcclkena_mask_b = 1,
	.reg_mcupm_infra_req_mask_b = 1,
	.reg_mcupm_apsrc_req_mask_b = 1,
	.reg_mcupm_vrf18_req_mask_b = 1,
	.reg_mcupm_ddr_en_mask_b = 1,
	.reg_msdc0_srcclkena_mask_b = 1,
	.reg_msdc0_infra_req_mask_b = 1,
	.reg_msdc0_apsrc_req_mask_b = 1,
	.reg_msdc0_vrf18_req_mask_b = 1,
	.reg_msdc0_ddr_en_mask_b = 1,
	.reg_msdc1_srcclkena_mask_b = 1,
	.reg_msdc1_infra_req_mask_b = 1,
	.reg_msdc1_apsrc_req_mask_b = 1,
	.reg_msdc1_vrf18_req_mask_b = 1,
	.reg_msdc1_ddr_en_mask_b = 1,

	/* SPM_SRC4_MASK */
	.ccif_event_mask_b = 0x0CF,
	.reg_audio_srcclkena_mask_b = 1,
	.reg_audio_infra_req_mask_b = 1,
	.reg_audio_apsrc_req_mask_b = 1,
	.reg_audio_vrf18_req_mask_b = 1,
	.reg_audio_ddr_en_mask_b = 1,
	.reg_dramc0_md32_infra_req_mask_b = 1,
	.reg_dramc0_md32_vrf18_req_mask_b = 0,
	.reg_dramc1_md32_infra_req_mask_b = 0,
	.reg_dramc1_md32_vrf18_req_mask_b = 0,
	.reg_conn_srcclkenb2pwrap_mask_b = 0,
	.reg_dramc0_md32_wakeup_mask = 1,
	.reg_dramc1_md32_wakeup_mask = 1,
	.reg_cldma_srcclkena_mask_b = 1,
	.reg_cldma_infra_req_mask_b = 1,
	.reg_cldma_apsrc_req_mask_b = 1,
	.reg_cldma_vrf18_req_mask_b = 1,

	/* SPM_SRC5_MASK */
	.reg_mcusys_merge_apsrc_req_mask_b = 0x3,
	.reg_mcusys_merge_ddr_en_mask_b = 0x3,
	.reg_pcie_active_srcclkena_mask_b = 1,
	.reg_pcie_active_infra_req_mask_b = 1,
	.reg_pcie_active_apsrc_req_mask_b = 1,
	.reg_pcie_active_vrf18_req_mask_b = 1,
	.reg_pcie_active_ddr_en_mask_b = 1,
	.reg_pcie_srcclkena_mask_b = 1,
	.reg_pcie_infra_req_mask_b = 1,
	.reg_pcie_apsrc_req_mask_b = 1,
	.reg_pcie_vrf18_req_mask_b = 1,
	.reg_pcie_ddr_en_mask_b = 0,
	.reg_pcie3_ddr_en_mask_b = 0,
	.reg_pcie3_apsrc_req_mask_b = 1,
	.reg_pcie3_vrf18_req_mask_b = 1,

	/* SPM_WAKEUP_EVENT_MASK */
	.reg_wakeup_event_mask = 0xEFFFFFFF,

	/* SPM_WAKEUP_EVENT_EXT_MASK */
	.reg_ext_wakeup_event_mask = 0xFFFFFFFF,

	/* Auto-gen End */

};

struct spm_lp_scen __spm_vcorefs = {
	.pwrctrl	= &vcorefs_ctrl,
};

static void spm_vcorefs_pwarp_cmd(uint64_t cmd, uint64_t val)
{
	if (cmd < NR_IDX_ALL)
		mt_spm_pmic_wrap_set_cmd(PMIC_WRAP_PHASE_ALLINONE, cmd, val);
	else
		INFO("cmd out of range!\n");
}

void spm_dvfsfw_init(uint64_t boot_up_opp, uint64_t dram_issue)
{
	if (spm_dvfs_init_done)
		return;

	mmio_write_32(SPM_DVFS_MISC, (mmio_read_32(SPM_DVFS_MISC) &
		~(SPM_DVFS_FORCE_ENABLE_LSB)) | (SPM_DVFSRC_ENABLE_LSB));

	mmio_write_32(SPM_DVFS_LEVEL, 0x00000001);
	mmio_write_32(SPM_DVS_DFS_LEVEL, 0x00010001);

	spm_dvfs_init_done = 1;
}

void __spm_sync_vcore_dvfs_power_control(struct pwr_ctrl *dest_pwr_ctrl, const struct pwr_ctrl *src_pwr_ctrl)
{
	uint32_t dvfs_mask = SPM_FLAG_DISABLE_VCORE_DVS | SPM_FLAG_DISABLE_VCORE_DFS;

	dest_pwr_ctrl->pcm_flags = (dest_pwr_ctrl->pcm_flags & (~dvfs_mask)) |
					(src_pwr_ctrl->pcm_flags & dvfs_mask);

	if (dest_pwr_ctrl->pcm_flags_cust)
		dest_pwr_ctrl->pcm_flags_cust = (dest_pwr_ctrl->pcm_flags_cust & (~dvfs_mask)) |
						(src_pwr_ctrl->pcm_flags & dvfs_mask);
}

void dvfsrc_md_ddr_turbo(int is_turbo)
{
	if (!mmio_read_32(DVFSRC_RSRV_5))
		return;

	if (is_turbo)
		mmio_write_32(DVFSRC_MD_TURBO, 0x00000000);
	else
		mmio_write_32(DVFSRC_MD_TURBO, 0x1FFF0000);
}

void dvfsrc_pcie_setting(int pcie_num, int gear)
{
	switch (pcie_num) {
	case 0:
		dvfsrc_rmw(DVFSRC_PCIE_VCORE_REQ, gear, 0x7, 0);
		break;
	case 1:
		dvfsrc_rmw(DVFSRC_PCIE_VCORE_REQ_2, gear, 0x7, 0);
		break;
	case 2:
		dvfsrc_rmw(DVFSRC_PCIE_VCORE_REQ_2, gear, 0x7, 4);
		break;
	case 3:
		dvfsrc_rmw(DVFSRC_PCIE_VCORE_REQ_2, gear, 0x7, 8);
		break;
	}
}

void spm_go_to_vcorefs(uint64_t spm_flags)
{
	set_pwrctrl_pcm_flags(__spm_vcorefs.pwrctrl, spm_flags);
	spm_firmware_restart(spm_firmware_force_resume,
				__spm_vcorefs.pwrctrl);
}

static void dvfsrc_init(void)
{
	if (dvfs_enable_done)
		return;

        mtk_dbgtop_cfg_dvfsrc(1);

	dvfs_enable_done = 1;
}

static void spm_vcorefs_vcore_setting(uint64_t flag)
{
	int dvfs_v_mode = 0;
	int dvfsrc_rsrv;

	dvfsrc_rsrv = mmio_read_32(DVFSRC_RSRV_4);

	dvfs_v_mode = (dvfsrc_rsrv >> V_VMODE_SHIFT) & 0x3;

	if (dvfs_v_mode == 3) {
		/* LV */
		vcore_opp_0_uv = 712500;
		vcore_opp_1_uv = 612500;
		vcore_opp_2_uv = 568750;
		vcore_opp_3_uv = 518750;
	} else if (dvfs_v_mode == 1) {
		vcore_opp_0_uv = 787500;
		vcore_opp_1_uv = 687500;
		vcore_opp_2_uv = 631250;
		vcore_opp_3_uv = 581250;
	}

	spm_vcorefs_pwarp_cmd(3, __vcore_uv_to_pmic(vcore_opp_3_uv));
	spm_vcorefs_pwarp_cmd(2, __vcore_uv_to_pmic(vcore_opp_2_uv));
	spm_vcorefs_pwarp_cmd(1, __vcore_uv_to_pmic(vcore_opp_1_uv));
	spm_vcorefs_pwarp_cmd(0, __vcore_uv_to_pmic(vcore_opp_0_uv));

}

static int spm_vcorefs_get_vcore(int gear)
{
	switch (gear) {
	case 3:
		return vcore_opp_0_uv;
	case 2:
		return vcore_opp_1_uv;
	case 1:
		return vcore_opp_2_uv;
	case 0:
	default:
		return vcore_opp_3_uv;
	}
}

static int spm_vcorefs_get_dram_freq(int gear)
{
	int freq = -1;

	if (gear < DRAM_MAX_OPP) {
		freq = get_dram_step_freq(DRAM_MAX_OPP - gear - 1);
		if (freq != -1)
			return freq * 1000;
	}
	return freq;
}

uint64_t spm_vcorefs_v2_args(uint64_t x1, uint64_t x2, uint64_t x3, uint64_t *x4)
{
	uint64_t ret = 0;
	uint64_t cmd = x1;
	uint64_t spm_flags;

	switch (cmd) {
	case VCOREFS_SMC_CMD_INIT:  /* vcore_dvfs init + kick */
		if (!spm_load_firmware_status())
			return MTK_SIP_E_NOT_SUPPORTED;
		/* fix highest opp */
		mmio_write_32(DVFSRC_SW_REQ5, 0x00006000);
		spm_dvfsfw_init(0, 0);
		spm_vcorefs_vcore_setting(x3 & 0xF);
		spm_flags = SPM_FLAG_RUN_COMMON_SCENARIO;
		if (x2 & 0x1)
			spm_flags |= SPM_FLAG_DISABLE_VCORE_DVS;

		if (x2 & 0x2)
			spm_flags |= SPM_FLAG_DISABLE_VCORE_DFS;

		if (mmio_read_32(DVFSRC_RSRV_4) & VCORE_DRM_ENABLE)
			x2 |= SPM_FLAG_DISABLE_VCORE_DVS | SPM_FLAG_DISABLE_VCORE_DFS;

		spm_go_to_vcorefs(spm_flags);
		dvfsrc_init();
		*x4 = 0;
		break;
	case VCOREFS_SMC_CMD_KICK:
		if (!spm_load_firmware_status())
			return MTK_SIP_E_NOT_SUPPORTED;
		/* release highest opp */
		mmio_write_32(DVFSRC_SW_REQ5, 0x00000000);
		break;
	case VCOREFS_SMC_CMD_OPP_TYPE:  /* get dram type */
		*x4 = 0;
		break;
	case VCOREFS_SMC_CMD_FW_TYPE:
		*x4 = 0;
		break;
	case VCOREFS_SMC_CMD_GET_UV:
		*x4 = spm_vcorefs_get_vcore(x2);
		break;
	case VCOREFS_SMC_CMD_GET_FREQ:
		*x4 = spm_vcorefs_get_dram_freq(x2);
		break;
	case VCOREFS_SMC_CMD_GET_NUM_V:
		*x4 = VCORE_MAX_OPP;
		break;
	case VCOREFS_SMC_CMD_GET_NUM_F:
		*x4 = DRAM_MAX_OPP;
		break;
	default:
		break;
	}

	return ret;
}
