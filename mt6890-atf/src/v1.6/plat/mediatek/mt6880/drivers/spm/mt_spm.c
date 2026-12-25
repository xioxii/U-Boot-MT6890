/*
 * Copyright (c) since 2019, ARM Limited and Contributors. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <arch_helpers.h>
#include <arch.h>
#include <bakery_lock.h>
#include <console.h>
#include <debug.h>
#include <mmio.h>
#include <mt_spm.h>
#include <plat_pm.h>
#include <platform_def.h>
#include <plat_private.h>
#include <scu.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <mtk_plat_common.h>
#include <mtk_gic_v3_main.h>
#include <assert.h>
#include <plat_mtk_lpm.h>
#include <mt_lp_rm.h>
#include <mt_lp_rqm.h>
#include <mt_spm_rc_internal.h>
#include <mt_spm_resource_req.h>

#include <sleep_def.h>
#include <mt_spm_conservation.h>
#include <mt_spm_internal.h>
#include <mt_spm_reg.h>
#include <mt_spm_pmic_wrap.h>
#include <mt_spm_cond.h>

#include <mt_spm_suspend.h>
#include <mt_spm_idle.h>
#include <mt_spm_dispatcher.h>
#include <mt_spm_dbg_dispatcher.h>

#include <mt_spm_constraint.h>
#include <mt_lpm_smc.h>
#include <mt_spm_trace.h>


/*
 * System Power Manager (SPM) is a hardware module, which controls cpu or
 * system power for different power scenarios using different firmware, i.e.,
 * - spm_hotplug.c for cpu power control in cpu hotplug flow.
 * - spm_mcdi.c for cpu power control in cpu idle power saving state.
 * - spm_suspend.c for system power control in system suspend scenario.
 *
 * This file provide utility functions common to hotplug, mcdi(idle), suspend
 * power scenarios. A bakery lock (software lock) is incoporated to protect
 * certain critical sections to avoid kicking different SPM firmware
 * concurrently.
 */


#ifdef MT_SPM_USING_BAKERY_LOCK
DEFINE_BAKERY_LOCK(spm_lock);
#define plat_spm_lock_init()\
	bakery_lock_init(&spm_lock)
#else
spinlock_t spm_lock;
#define plat_spm_lock_init()
#endif

#define MT_SPM_FW_LOAD2RAM	(1<<0UL)
#define MT_SPM_FW_TYPE_SET	(1<<1UL)
#define MT_SPM_FW_KICKED	(1<<2UL)
#define MT_SPM_FW_RUNNING	(1<<3UL)

#define IS_SPMFW_READY()\
	((spm_status & (MT_SPM_FW_LOAD2RAM | MT_SPM_FW_TYPE_SET))\
		== (MT_SPM_FW_LOAD2RAM | MT_SPM_FW_TYPE_SET))


#define IS_SPMFW_RUNNING()\
	(mmio_read_32(MD32PCM_PC) != 0)


#define IS_SPM_STATUS(st)\
	(spm_status & st)


#define SPM_STATUS_SET(st) ({ spm_status |= st; })
#define SPM_STATUS_CLR(st) ({ spm_status &= ~st; })

#define SPM_STATUS_SET_LOCK(st) ({\
		spm_lock_get();\
		spm_status |= st;\
		spm_lock_release(); })
#define SPM_STATUS_CLR_LOCK(st) ({\
		spm_lock_get();\
		spm_status &= ~st;\
		spm_lock_release(); })


#define MT_SPM_UPDATE_FW_IDX(x) ({ __spmfw_idx = x; })

#define SPM_FW_MAGIC    0x53504D33

static unsigned int spm_status;

/* Definitaon - spm firmmware  */
enum dyna_load_pcm_index {
	DYNA_LOAD_PCM_SUSPEND_START = 0,
	DYNA_LOAD_PCM_MAX,
};
#define DYNA_LOAD_PCM_PATH_SIZE 128
#define PCM_FIRMWARE_VERSION_SIZE 128

struct dyna_load_pcm_t {
	char path[DYNA_LOAD_PCM_PATH_SIZE];
	char version[PCM_FIRMWARE_VERSION_SIZE];
	char *buf;
	struct pcm_desc desc;
	int ready;
};

uint32_t __spmfw_idx = DYNA_LOAD_PCM_MAX;
uint32_t is_ext_buck;
static uint64_t spm_base_addr;
static uint64_t spm_base_size;
static char *dyna_load_pcm_path[] = {
	[DYNA_LOAD_PCM_SUSPEND_START] = "spm_firmware.bin",
	[DYNA_LOAD_PCM_MAX] = "pcm_path_max",
};

struct dyna_load_pcm_t dyna_load_pcm[DYNA_LOAD_PCM_MAX];

#pragma pack(push)
#pragma pack(2)
struct spm_fw_header {
	unsigned int magic;
	unsigned int size;
	char name[56];
};
#pragma pack(pop)

static struct pwr_ctrl spm_init_ctrl = {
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

void spm_set_sysclk_settle(void)
{
	uint32_t settle;

	mmio_write_32(SPM_CLK_SETTLE, SPM_SYSCLK_SETTLE);
	settle = mmio_read_32(SPM_CLK_SETTLE);

	INFO("md_settle = %u, settle = %u\n", SPM_SYSCLK_SETTLE, settle);
}

char *spm_load_firmware(char *name)
{
	struct spm_fw_header *header;
	char *addr;

	addr = 0;
	header = (struct spm_fw_header *) spm_base_addr;

	while (header->magic == SPM_FW_MAGIC) {
		if (!strcmp(header->name, name))
			break;

		header = (struct spm_fw_header *) (((char *) header) + sizeof(*header) + header->size);
	}

	if (header->magic == SPM_FW_MAGIC) {
		addr = (((char *) header) + sizeof(*header));
		return addr;
	}

	return NULL;
}

int spm_load_pcm_firmware(void)
{
	int err = 0;
	int i;
	int offset = 0;
	int spm_fw_count = 0;

	if (IS_SPM_STATUS(MT_SPM_FW_LOAD2RAM))
		return err;

	for (i = DYNA_LOAD_PCM_SUSPEND_START; i < DYNA_LOAD_PCM_MAX; i++) {
		uint16_t firmware_size = 0;
		int copy_size = 0;
		struct pcm_desc *pdesc = &(dyna_load_pcm[i].desc);
		char *ptr;

		ptr = spm_load_firmware(dyna_load_pcm_path[i]);
		if (ptr == NULL) {
			ERROR("Failed to load %s, err = %d.\n", dyna_load_pcm_path[i], err);
			err = -1;
			dyna_load_pcm[i].ready = 0;
			continue;
		}

		/* Do whatever it takes to load firmware into device. */
		/* start of binary size */
		offset = 0;
		copy_size = 2;
		memcpy(&firmware_size, ptr + offset, copy_size);

		/* start of binary */
		offset += 16;
		copy_size = firmware_size * 4;
		dyna_load_pcm[i].buf = ptr + offset;

		/* start of pcm_desc without pointer */
		offset += copy_size;
		copy_size = sizeof(struct pcm_desc) - offsetof(struct pcm_desc, pmem_words);
		memcpy((void *)&(dyna_load_pcm[i].desc.pmem_words), ptr + offset, copy_size);

		/* start of pcm_desc version */
		offset += copy_size;
		snprintf(dyna_load_pcm[i].version, PCM_FIRMWARE_VERSION_SIZE - 1,
				"%s", ptr + offset);
		pdesc->version = dyna_load_pcm[i].version;
		pdesc->base = (uint32_t *) dyna_load_pcm[i].buf;
		pdesc->base_dma = (uint64_t)dyna_load_pcm[i].buf;

		INFO("#@# %s(%d) use spmfw partition for %s - %s\n", __func__, __LINE__,
				dyna_load_pcm_path[i], pdesc->version);

		dyna_load_pcm[i].ready = 1;
		spm_fw_count++;
	}

	SPM_STATUS_SET_LOCK(MT_SPM_FW_LOAD2RAM);

	return err;
}

uint64_t spm_load_firmware_status(void)
{
	uint64_t bRet = 0;

	if (IS_SPMFW_READY()) {
		bRet = SPM_FIRMWARE_STATUS_LOADED;
		if (IS_SPMFW_RUNNING())
			bRet = SPM_FIRMWARE_STATUS_LOADED_KICKED;
	}
	return bRet;
}

static int spm_firmware_reset(int fw_idx)
{
	int ret = 0;
	struct pcm_desc *pcmdesc = NULL;

	spm_lock_get();
	do {
		SPM_STATUS_CLR(MT_SPM_FW_TYPE_SET);

		if (!IS_SPM_STATUS(MT_SPM_FW_LOAD2RAM)) {
			ret = MT_SPM_ERR_NO_FW_LOAD;
			break;
		}

		if ((fw_idx < DYNA_LOAD_PCM_MAX) &&
			dyna_load_pcm[fw_idx].ready)
			pcmdesc = &(dyna_load_pcm[fw_idx].desc);
		else {
			ret = MT_SPM_ERR_FW_NOT_FOUND;
			break;
		}

		spm_dvfsfw_init(0, 0);

		/* spm initail flow before kick to run */
		spm_conservation_fw_init(pcmdesc);
		SPM_STATUS_SET(MT_SPM_FW_TYPE_SET);
	} while (0);
	spm_lock_release();

	return ret;
}

int spm_firmware_restart(int force, struct pwr_ctrl *pwrctrl)
{
	int ret = 0;
	unsigned int IsFw_running = !!IS_SPMFW_RUNNING();
	struct rc_common_state notify;
	struct constraint_status d_con;

	/* If spm won't be kicked to run when feature not ready */
#ifdef ATF_PLAT_SPM_UNSUPPORT
	return MT_SPM_ERR_FW_NOT_FOUND;
#endif

	if (!force && IsFw_running)
		return MT_SPM_ERR_RUNNING;

	SPM_STATUS_CLR_LOCK(MT_SPM_FW_KICKED);

	if (!IsFw_running ||
		(force & spm_firmware_force_reset)) {
		ret = spm_firmware_reset(__spmfw_idx);
		if (ret)
			return ret;
	}

	spm_lock_get();
	__spm_set_power_control(pwrctrl);
	__spm_set_wakeup_event(pwrctrl);

	if (!IsFw_running ||
		(force & spm_firmware_force_reset))
		__spm_kick_pcm_to_run(pwrctrl);
	else {
		__spm_set_pcm_flags(pwrctrl);
		__spm_send_cpu_wakeup_event();
	}
	IsFw_running = !!IS_SPMFW_RUNNING();
	spm_lock_release();

	if (IsFw_running)
		notify.act = MT_LPM_SMC_ACT_SET;
	else
		notify.act = MT_LPM_SMC_ACT_CLR;

	notify.id = MT_RM_CONSTRAINT_ID_ALL;
	notify.type = CONSTRAINT_UPDATE_VALID;
	d_con.is_valid = MT_SPM_RC_VALID_FW;
	notify.value = (void *)&d_con;

	mt_lp_rm_do_update(-1, PLAT_RC_STATUS, &notify);

	SPM_STATUS_SET_LOCK(MT_SPM_FW_KICKED);

	return 0;
}

static inline void spm_firmware_startup(void)
{
	set_pwrctrl_pcm_flags(&spm_init_ctrl, (SPM_FLAG_DISABLE_VCORE_DVS
					| SPM_FLAG_DISABLE_VCORE_DFS
					| SPM_FLAG_RUN_COMMON_SCENARIO));

	spm_firmware_restart(0, &spm_init_ctrl);
}

/*
 * Convert from type information to spmfw index
 * This function depend on spm fw setting
 * Type could be dram type or else information
 */
void spm_firmware_type_probe(unsigned int type)
{
	int fw_index = -1;

	fw_index = 0;
	spm_lock_get();
	MT_SPM_UPDATE_FW_IDX(fw_index);
	spm_lock_release();
	spm_firmware_startup();
}

/*
 * Convert from spmfw index to type information
 * This function depend on spm fw setting
 * Type could be dram type or else information
 */
int spm_firmware_type_get(void)
{
	int ret = 0;

	return ret;
}

void spm_irq0_handler(uint64_t x1, uint64_t x2)
{
	if (x2 == 0) {
		mmio_write_32(SPM_IRQ_MASK, mmio_read_32(SPM_IRQ_MASK) | ISRM_ALL_EXC_TWAM);
		mmio_write_32(SPM_IRQ_STA, x1);
		mmio_write_32(SPM_SWINT_CLR, PCM_SW_INT0);
	}
}

static int spm_ap_mdsrc_ack(void)
{
	int ack, md_state;

	/* Check ap_mdsrc_ack = 1'b1, for md internal resource on ack */
	ack = !!(mmio_read_32(AP_MDSRC_REQ) & AP_MDSMSRC_ACK_LSB);

	if (!ack) {
		/* Check md_apsrc_req = 1'b0, for md state 0:sleep, 1:wakeup */
		md_state = !!(mmio_read_32(PCM_REG13_DATA)
			      & R13_MD_APSRC_REQ_0);

		ERROR("[SPM] error: md_sleep = %d\n", md_state);
		ERROR("%s can not get AP_MDSRC_ACK\n", __func__);
		return -1;
	}
	return 0;
}

static void spm_ap_mdsrc_req(int set)
{
	spm_lock_get();

	if (set)
		mmio_write_32(AP_MDSRC_REQ,
			      (mmio_read_32(AP_MDSRC_REQ)
			       | AP_MDSMSRC_REQ_LSB));
	else
		mmio_write_32(AP_MDSRC_REQ,
			      mmio_read_32(AP_MDSRC_REQ)
			      & ~AP_MDSMSRC_REQ_LSB);

	spm_lock_release();
}

void spm_firmware_probe(void)
{
	spm_firmware_type_probe(0);
}

void spm_firmware_init(uint64_t addr, uint64_t size)
{
	console_init(gteearg.atf_log_port, UART_CLOCK, UART_BAUDRATE);

	spm_base_addr = addr;
	spm_base_size = size;

	INFO("11#@# %s(%d) spm_base_addr 0x%llx, spm_base_size 0x%llx\n",
			__func__, __LINE__,
			spm_base_addr, spm_base_size);

	mmap_add_dynamic_region((addr & ~(PAGE_SIZE_MASK)),
			(addr & ~(PAGE_SIZE_MASK)),
			ALIGN(size, (PAGE_SIZE_MASK)),
			MT_MEMORY | MT_RW | MT_SECURE);

	spm_load_pcm_firmware();
	spm_firmware_probe();
	console_uninit();
}

void spm_register_init(void)
{
	/* enable register control */
	mmio_write_32(POWERON_CONFIG_EN, SPM_REGWR_CFG_KEY | BCLK_CG_EN_LSB);

	/* init power control register */
	/* dram will set this register */
	/* mmio_write_32(SPM_POWER_ON_VAL0, POWER_ON_VAL0_DEF); */
	mmio_write_32(SPM_POWER_ON_VAL1, POWER_ON_VAL1_DEF);
	mmio_write_32(PCM_PWR_IO_EN, 0);

	/* reset PCM */
	mmio_write_32(PCM_CON0, SPM_REGWR_CFG_KEY | PCM_CK_EN_LSB | PCM_SW_RESET_LSB);
	mmio_write_32(PCM_CON0, SPM_REGWR_CFG_KEY | PCM_CK_EN_LSB);
	mmio_write_32(PCM_CON1, SPM_REGWR_CFG_KEY | REG_EVENT_LOCK_EN_LSB |
			RG_AHBMIF_APBEN_LSB | REG_MD32_APB_INTERNAL_EN_LSB);
	/* initial SPM CLK control register */
	mmio_write_32(SPM_CLK_CON, mmio_read_32(SPM_CLK_CON) | (0x10 << 24));

	/* clean wakeup event raw status */
	mmio_write_32(SPM_WAKEUP_EVENT_MASK, SPM_WAKEUP_EVENT_MASK_DEF);

	/* clean ISR status */
	mmio_write_32(SPM_IRQ_MASK, ISRM_ALL);
	mmio_write_32(SPM_IRQ_STA, ISRC_ALL);
	mmio_write_32(SPM_SWINT_CLR, PCM_SW_INT_ALL);

	/* init r7 with POWER_ON_VAL1 */
	mmio_write_32(PCM_REG_DATA_INI, mmio_read_32(SPM_POWER_ON_VAL1));
	mmio_write_32(PCM_PWR_IO_EN, PCM_RF_SYNC_R7);
	/* Enable o1 HW mode */
	mmio_write_32(PCM_PWR_IO_EN, (0x1 << 7));

	/* DDR EN de-bounce length to 5us */
	mmio_write_32(DDR_EN_DBC_CON0, 0x154);
	mmio_write_32(DDR_EN_DBC_CON1, REG_ALL_DDR_EN_DBC_EN_LSB);

	/* Configure ARMPLL Control Mode for MCDI */
	mmio_write_32(ARMPLL_CLK_SEL, 0x3FF);

	/* Init for SPM Resource ACK */
	mmio_write_32(SPM_RESOURCE_ACK_CON0, 0x00000000);
	mmio_write_32(SPM_RESOURCE_ACK_CON1, 0x00000000);
	mmio_write_32(SPM_RESOURCE_ACK_CON2, 0xCCCC4E4E);
	mmio_write_32(SPM_RESOURCE_ACK_CON3, 0x0003E000);

	/* Init VCORE DVFS Status */
	mmio_write_32(SPM_DVFS_MISC, (mmio_read_32(SPM_DVFS_MISC) &
		~(SPM_DVFS_FORCE_ENABLE_LSB)) | (SPM_DVFSRC_ENABLE_LSB));

	mmio_write_32(SPM_DVFS_LEVEL, 0x00000001);
	mmio_write_32(SPM_DVS_DFS_LEVEL, 0x00010001);

	mmio_write_32(SPM_ACK_CHK_SEL_3, SPM_ACK_CHK_3_SEL_HW_S1);
	mmio_write_32(SPM_ACK_CHK_TIMER_3, SPM_ACK_CHK_3_HW_S1_CNT);

	/*init for SYSROM */
	mmio_write_32(SYSROM_CON, 0xFFF);

	/* init for SPMI CMD*/
	mmio_write_32(SPM_PMIC_SPMI_CON, 0x13);

	/* Init for PST COMMAND */
	mmio_write_32(SPM_DRAM_MCU_SW_SEL_0, 0xA51);

	spm_hw_s1_state_monitor_pause(NULL);

	__spm_set_power_control(&spm_init_ctrl);
}

#ifndef ATF_PLAT_SPM_UNSUPPORT
struct mt_lp_res_req rq_xo_fpm = {
	.res_id = MT_LP_RQ_XO_FPM,
	.res_rq = MT_SPM_XO_FPM,
	.res_usage = 0,
};

struct mt_lp_res_req rq_26m = {
	.res_id = MT_LP_RQ_26M,
	.res_rq = MT_SPM_26M,
	.res_usage = 0,
};

struct mt_lp_res_req rq_infra = {
	.res_id = MT_LP_RQ_INFRA,
	.res_rq = MT_SPM_INFRA,
	.res_usage = 0,
};

struct mt_lp_res_req rq_syspll = {
	.res_id = MT_LP_RQ_SYSPLL,
	.res_rq = MT_SPM_SYSPLL,
	.res_usage = 0,
};

struct mt_lp_res_req rq_dram_s0 = {
	.res_id = MT_LP_RQ_DRAM,
	.res_rq = MT_SPM_DRAM_S0,
	.res_usage = 0,
};

struct mt_lp_res_req rq_dram_s1 = {
	.res_id = MT_LP_RQ_DRAM,
	.res_rq = MT_SPM_DRAM_S1,
	.res_usage = 0,
};

struct mt_lp_res_req *spm_resources[] = {
	&rq_xo_fpm,
	&rq_26m,
	&rq_infra,
	&rq_syspll,
	&rq_dram_s0,
	&rq_dram_s1,
	NULL,
};

struct mt_resource_req_manager plat_mtk_rq = {
	.res = spm_resources,
};

struct mt_resource_constraint plat_constraint_bus26m = {
	.is_valid = spm_is_valid_rc_bus26m,
	.update = spm_update_rc_bus26m,
	.allow = spm_allow_rc_bus26m,
	.run = spm_run_rc_bus26m,
	.reset = spm_reset_rc_bus26m,
	.get_status = spm_get_status_rc_bus26m,
};

struct mt_resource_constraint plat_constraint_syspll = {
	.is_valid = spm_is_valid_rc_syspll,
	.update = spm_update_rc_syspll,
	.allow = spm_allow_rc_syspll,
	.run = spm_run_rc_syspll,
	.reset = spm_reset_rc_syspll,
	.get_status = spm_get_status_rc_syspll,
};

struct mt_resource_constraint plat_constraint_dram = {
	.is_valid = spm_is_valid_rc_dram,
	.update = spm_update_rc_dram,
	.allow = spm_allow_rc_dram,
	.run = spm_run_rc_dram,
	.reset = spm_reset_rc_dram,
	.get_status = spm_get_status_rc_dram,
};

/* Maybe remove when the spm won't cpu power control aymore */
struct mt_resource_constraint plat_constraint_cpu = {
	.is_valid = spm_is_valid_rc_cpu_buck_ldo,
	.update = spm_update_rc_cpu_buck_ldo,
	.allow = spm_allow_rc_cpu_buck_ldo,
	.run = spm_run_rc_cpu_buck_ldo,
	.reset = spm_reset_rc_cpu_buck_ldo,
	.get_status = spm_get_status_rc_cpu_buck_ldo,
};
struct mt_resource_constraint *plat_constraints[] = {
	&plat_constraint_bus26m,
	&plat_constraint_syspll,
	&plat_constraint_dram,
	&plat_constraint_cpu,
	NULL,
};
#endif

int mt_spm_hwctrl(int type, int set, void *priv)
{
	int ret = 0;

	if (type == PLAT_AP_MDSRC_REQ)
		spm_ap_mdsrc_req(set);
	else if (type == PLAT_AP_MDSRC_ACK)
		ret = spm_ap_mdsrc_ack();
	else if (type == PLAT_AP_MDSRC_SETTLE)
		*(int *)priv = AP_MDSRC_REQ_MD_26M_SETTLE;

	return ret;
}

#ifndef ATF_PLAT_SPM_UNSUPPORT
struct mt_resource_manager plat_mtk_rm = {
	.update = mt_spm_cond_update,
	.hwctrl = mt_spm_hwctrl,
	.consts = plat_constraints,
};
#else
struct mt_resource_manager plat_mtk_rm = {
	.hwctrl = mt_spm_hwctrl,
};
#endif

void spm_boot_init(void)
{
	plat_spm_lock_init();

	spm_register_init();
	spm_set_sysclk_settle();
	mt_spm_pmic_wrap_set_phase(PMIC_WRAP_PHASE_ALLINONE);

	mt_lp_resource_manager_register(&plat_mtk_rm);

/* If spm service won't run when spm not ready */
#ifndef ATF_PLAT_SPM_UNSUPPORT
	mt_lp_resource_request_manager_register(&plat_mtk_rq);
	mt_lp_resource_user_register("SPM", &spm_res_user);
	mt_spm_idle_generic_init();
	mt_spm_suspend_init();
	mt_spm_dispatcher_init();
	mt_spm_dbg_dispatcher_init();
#endif

	if (!is_abnormal_boot())
		MT_SPM_TRACE_INIT();
}
void spm_set_bootaddr(unsigned long bootaddr)
{
	/* initialize core4~7 boot entry address */
	mmio_write_32(SW2SPM_MAILBOX_3, bootaddr);
}
