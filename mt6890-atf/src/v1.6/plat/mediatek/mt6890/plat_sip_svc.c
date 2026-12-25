/* Copyright Statement:
 *
 * This software/firmware and related documentation ("MediaTek Software") are
 * protected under relevant copyright laws. The information contained herein is
 * confidential and proprietary to MediaTek Inc. and/or its licensors. Without
 * the prior written permission of MediaTek inc. and/or its licensors, any
 * reproduction, modification, use or disclosure of MediaTek Software, and
 * information contained herein, in whole or in part, shall be strictly
 * prohibited.
 *
 * MediaTek Inc. (C) 2014. All rights reserved.
 *
 * BY OPENING THIS FILE, RECEIVER HEREBY UNEQUIVOCALLY ACKNOWLEDGES AND AGREES
 * THAT THE SOFTWARE/FIRMWARE AND ITS DOCUMENTATIONS ("MEDIATEK SOFTWARE")
 * RECEIVED FROM MEDIATEK AND/OR ITS REPRESENTATIVES ARE PROVIDED TO RECEIVER
 * ON AN "AS-IS" BASIS ONLY. MEDIATEK EXPRESSLY DISCLAIMS ANY AND ALL
 * WARRANTIES, EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE IMPLIED
 * WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE OR
 * NONINFRINGEMENT. NEITHER DOES MEDIATEK PROVIDE ANY WARRANTY WHATSOEVER WITH
 * RESPECT TO THE SOFTWARE OF ANY THIRD PARTY WHICH MAY BE USED BY,
 * INCORPORATED IN, OR SUPPLIED WITH THE MEDIATEK SOFTWARE, AND RECEIVER AGREES
 * TO LOOK ONLY TO SUCH THIRD PARTY FOR ANY WARRANTY CLAIM RELATING THERETO.
 * RECEIVER EXPRESSLY ACKNOWLEDGES THAT IT IS RECEIVER'S SOLE RESPONSIBILITY TO
 * OBTAIN FROM ANY THIRD PARTY ALL PROPER LICENSES CONTAINED IN MEDIATEK
 * SOFTWARE. MEDIATEK SHALL ALSO NOT BE RESPONSIBLE FOR ANY MEDIATEK SOFTWARE
 * RELEASES MADE TO RECEIVER'S SPECIFICATION OR TO CONFORM TO A PARTICULAR
 * STANDARD OR OPEN FORUM. RECEIVER'S SOLE AND EXCLUSIVE REMEDY AND MEDIATEK'S
 * ENTIRE AND CUMULATIVE LIABILITY WITH RESPECT TO THE MEDIATEK SOFTWARE
 * RELEASED HEREUNDER WILL BE, AT MEDIATEK'S OPTION, TO REVISE OR REPLACE THE
 * MEDIATEK SOFTWARE AT ISSUE, OR REFUND ANY SOFTWARE LICENSE FEES OR SERVICE
 * CHARGE PAID BY RECEIVER TO MEDIATEK FOR SUCH MEDIATEK SOFTWARE AT ISSUE.
 *
 * The following software/firmware and/or related documentation ("MediaTek
 * Software") have been modified by MediaTek Inc. All revisions are subject to
 * any receiver's applicable license agreements with MediaTek Inc.
 */
#include <arch.h>
#include <arch_helpers.h>
#include <bl_common.h>
#include <console.h>
#include <context_mgmt.h>
#include <debug.h>
#include <mt_spm.h>
#include <mtk_plat_common.h>
#include <plat_debug.h>
#include <plat_sip_svc.h>
#include <platform.h>
#include <platform_def.h>
#include <runtime_svc.h>
#include <mtk_sip_svc.h>
#include <plat_debug.h>
#include <plat_pm.h>
#include <plat_dcm.h>
#include <plat_clkbuf.h>

#include <mt_spm.h>
#include <mt_spm_vcorefs.h>
#include <rpmb_hmac.h>
#include <crypto_hw.h>
#include <rng.h>
#include <md.h>
#include <mtk_ses_atf.h>
#include <mtk_udi_api.h>
#include <crypto.h>
#include <ufs_crypto.h>
#include <msdc_crypto.h>
#include <mt_i2c.h>
#include <mt_m4u.h>
#include <mt_ildo_atf.h>
#include <devapc.h>
#include <devapc_hal.h>
#include <smpu.h>
#include <mpu_v1.h>
#include <amms.h>
#include <ccci_secure_common.h>
#if defined(MTK_DEVMPU_SUPPORT)
#include <devmpu.h>
#endif
#if defined(MTK_ENABLE_MPU_HAL_SUPPORT)
#include <mpu_ctrl/mpu_api.h>
#endif
#include <crypto_util.h>
#include <mtk_mnoc.h>
#include <mt_lpm_dispatch.h>
#include <mt_lpm_smc.h>
#include <scp_resource_req.h>
#include <mtk_credit_didt.h>
#include <mtk_brisket.h>
#include <mmsram.h>
#include <audio.h>
#include <apusys.h>
#include <qos_ca.h>
#include <crypto_ik.h>
#include <secure_control.h>

uint64_t mediatek_plat_sip_handler_secure(uint32_t smc_fid,
			  uint64_t x1,
			  uint64_t x2,
			  uint64_t x3,
			  uint64_t x4,
			  void *cookie,
			  void *handle,
			  uint64_t flags)
{
	uint64_t rc = 0;
	struct atf_arg_t *teearg;

	teearg = &gteearg;

	switch (smc_fid) {
	case MTK_SIP_TEE_HAL_APC_SET_AARCH32:
	case MTK_SIP_TEE_HAL_APC_SET_AARCH64:
		rc = sip_tee_devapc_hal_req(SIP_APC_MODULE_SET, x1, x2, x3);
		SMC_RET1(handle, rc);
		break;
	case MTK_SIP_TEE_HAL_MASTER_TRANS_AARCH32:
	case MTK_SIP_TEE_HAL_MASTER_TRANS_AARCH64:
		rc = sip_tee_devapc_hal_req(SIP_APC_MASTER_SET, x1, x2, x3);
		SMC_RET1(handle, rc);
		break;
	default:
		rc = SMC_UNK;
		console_init(teearg->atf_log_port, UART_CLOCK, UART_BAUDRATE);
		ERROR("%s: unhandled Sec SMC (0x%x)\n", __func__, smc_fid);
		console_uninit();
	}

	SMC_RET1(handle, rc);
}

uint64_t mediatek_plat_sip_handler_hypervisor(uint32_t smc_fid,
			  uint64_t x1,
			  uint64_t x2,
			  uint64_t x3,
			  uint64_t x4,
			  void *cookie,
			  void *handle,
			  uint64_t flags)
{
	uint64_t rc = 0;
	struct atf_arg_t *teearg;
	uint32_t rnd_val0 = 0;

	teearg = &gteearg;

	switch (smc_fid) {
#ifdef MTK_ENABLE_GENIEZONE
#ifdef MTK_DEVMPU_SUPPORT
	case MTK_SIP_HYP_DEVMPU_PERM_SET_AARCH32:
	case MTK_SIP_HYP_DEVMPU_PERM_SET_AARCH64:
		rc = sip_devmpu_rw_perm_set(x1, x2, x3);
		SMC_RET1(handle, rc);
		break;
#endif
#endif
	case MTK_SIP_HYP_DEVAPC_CTRL_AARCH32:
	case MTK_SIP_HYP_DEVAPC_CTRL_AARCH64:
		rc = sip_hyp_devapc_hal_req(x1, x2, x3, x4);
		SMC_RET1(handle, rc);
		break;
	case MTK_SIP_HYP_GET_RND_AARCH32:
	case MTK_SIP_HYP_GET_RND_AARCH64:
		rc = plat_get_rnd(&rnd_val0);
		SMC_RET2(handle, rc, rnd_val0);
		break;
	case MTK_SIP_HYP_APUSYS_DEVAPC_CTRL_AARCH32:
	case MTK_SIP_HYP_APUSYS_DEVAPC_CTRL_AARCH64:
		rc = apusys_devapc_hyp_ctrl(x1, x2, x3, x4);
		SMC_RET1(handle, rc);
		break;
	default:
		rc = SMC_UNK;
		console_init(teearg->atf_log_port, UART_CLOCK, UART_BAUDRATE);
		ERROR("%s: unknown hypervisor SMC(0x%x)\n", __func__, smc_fid);
		console_uninit();
	}
	SMC_RET1(handle, rc);
}

uint64_t mediatek_plat_sip_handler_bootloader(uint32_t smc_fid,
			  uint64_t x1,
			  uint64_t x2,
			  uint64_t x3,
			  uint64_t x4,
			  void *cookie,
			  void *handle,
			  uint64_t flags)
{
	uint64_t rc = 0;
	uint32_t rnd_val0 = 0;

	switch (smc_fid) {
	case MTK_SIP_LK_MD_REG_WRITE_AARCH32:
		rc = sip_write_md_regs((uint32_t)x1, (uint32_t)x2, (uint32_t)x3, (uint32_t)x4);
		break;
#ifndef ATF_BYPASS_DRAM
#ifdef __MTK_RPMB
	case MTK_SIP_LK_RPMB_INIT_AARCH32:
	/* create shared memory for rpmb atf module */
		rpmb_init();
		break;
	case MTK_SIP_LK_RPMB_UNINIT_AARCH32:
		/* mark leaving lk and release resources. */
		rpmb_uninit();
		break;
	case MTK_SIP_LK_RPMB_HMAC_AARCH32:
		/* rpmb hmac calculation module */
		rc = rpmb_hmac(x1, x2);
		SMC_RET1(handle, rc);
		break;
#endif
#ifdef MTK_UFS_SUPPORT
	case MTK_SIP_BL_UFS_CONTROL_AARCH32:
		rc = ufs_generic_ctl(x1, x2, x3);
		break;
#endif
	case MTK_SIP_LK_CRYPTO_HW_ENGINE_INIT_AARCH32:
		console_init(gteearg.atf_log_port, UART_CLOCK, UART_BAUDRATE);
		rc = lk_share_mem_check(x1, x2);
		if (rc) {
			console_uninit();
			SMC_RET1(handle, rc);
			break;
		}
		rc = crypto_hw_init((intptr_t)x1, x2);
		console_uninit();
		SMC_RET1(handle, rc);
		break;
	case MTK_SIP_LK_CRYPTO_HW_ENGINE_DISABLE_AARCH32:
		console_init(gteearg.atf_log_port, UART_CLOCK, UART_BAUDRATE);
		rc = crypto_hw_disable();
		console_uninit();
		SMC_RET1(handle, rc);
		break;
	case MTK_SIP_LK_CRYPTO_SHA256_INIT_AARCH32:
		console_init(gteearg.atf_log_port, UART_CLOCK, UART_BAUDRATE);
		rc = sha256hw_init();
		console_uninit();
		SMC_RET1(handle, rc);
		break;
	case MTK_SIP_LK_CRYPTO_SHA256_PROCESS_AARCH32:
		console_init(gteearg.atf_log_port, UART_CLOCK, UART_BAUDRATE);
		rc = sha256hw_process((const intptr_t)x1, (unsigned long)x2);
		console_uninit();
		SMC_RET1(handle, rc);
		break;
	case MTK_SIP_LK_CRYPTO_SHA256_DONE_AARCH32:
		console_init(gteearg.atf_log_port, UART_CLOCK, UART_BAUDRATE);
		rc = sha256hw_done();
		console_uninit();
		SMC_RET1(handle, rc);
		break;
	case MTK_SIP_LK_GET_RND_AARCH32:
		rc = plat_get_rnd(&rnd_val0);
		SMC_RET2(handle, rc, rnd_val0);
		break;
#if ILDO_ENABLE
	case MTK_SIP_LK_ILDO_READ_EFUSE_AARCH32:
		rc = ildo_read_efuse_from_lk(x1, x2);
		break;
#endif
	case MTK_SIP_LK_PLAT_DEBUG_AARCH32:
		console_init(gteearg.atf_log_port, UART_CLOCK, UART_BAUDRATE);
		rc = plat_debug_smc_dispatcher(x1, x2, x3);
		console_uninit();
		break;
	case MTK_SIP_LK_DAPC_INIT_AARCH32:
		if (!x1 & !x2 & !x3) {
			rc = start_devapc();
			SMC_RET1(handle, rc);
		}
		break;
	case MTK_SIP_LK_SMPU_CONTROL_AARCH32:
		if (!x1 & !x2 & !x3) {
			rc = disable_smpu();
			SMC_RET1(handle, rc);
		}
		break;
#endif /* #ifndef ATF_BYPASS_DRAM */
	case MTK_SIP_LK_AMMS_MD_BASE_ADDR_AARCH32:
		rc = sip_amms_set_md_base_address(
			(unsigned long long)x1);
		break;
	case MTK_SIP_LK_AMMS_GET_MD_BASE_ADDR_AARCH32:
		rc = sip_amms_get_md_base_address();
		SMC_RET1(handle, rc);
		break;
	case MTK_SIP_LK_AMMS_MD_POS_ADDR_AARCH32:
		rc = sip_amms_set_md_pos_addr((unsigned long long)x1);
		break;
	case MTK_SIP_LK_AMMS_MD_POS_LENGTH_AARCH32:
		rc = sip_amms_set_md_pos_length((unsigned long long)x1);
		break;
	case MTK_SIP_LK_AMMS_GET_MD_POS_ADDR_AARCH32:
		rc = sip_amms_get_md_pos_addr();
		SMC_RET1(handle, rc);
		break;
	case MTK_SIP_LK_AMMS_GET_MD_POS_LENGTH_AARCH32:
		rc = sip_amms_get_md_pos_length();
		SMC_RET1(handle, rc);
		break;
	case MTK_SIP_LK_AMMS_MD_POS_MD_VIEW_ADDR_AARCH32:
		rc = sip_amms_set_md_view_pos_addr(x1);
		break;
	case MTK_SIP_LK_AMMS_GET_MD_POS_MD_VIEW_ADDR_AARCH32:
		rc = sip_amms_get_md_view_pos_addr();
		SMC_RET1(handle, rc);
		break;
	case MTK_SIP_KERNEL_AMMS_GET_PENDING_AARCH32:
		rc  = sip_amms_get_pending();
		SMC_RET1(handle, rc);
		break;
	case MTK_SIP_KERNEL_AMMS_ACK_PENDING_AARCH32:
		sip_amms_clear_pending(x1);
		SMC_RET1(handle, rc);
		break;
	case MTK_SIP_BL_CCCI_CONTROL_AARCH32:
		{
			uint64_t ret0 = 0, ret1 = 0, ret2 = 0, ret3 = 0;

			ret0 = ccci_secure_request_dispatch_lk(x1, x2, x3, x4,
				&ret1, &ret2, &ret3);
			SMC_RET4(handle, ret0, ret1, ret2, ret3);
		}
		break;
	/* --- LK Kernel Common ---*/
	case MTK_SIP_KERNEL_MCDI_ARGS_AARCH32:
		/* covert legacy smc id to disptcher */
		invoke_mt_lpm_dispatch(
				MT_LPM_SMC_USER_CPU_PM(MT_LPM_SPMC_COMPAT_LK_MCDI_WDT_DUMP),
				(MT_LPM_SMC_ACT_COMPAT | MT_LPM_SMC_ACT_SET),
				x2, x3, cookie, handle, flags);
		break;
	case MTK_SIP_KERNEL_SPM_ARGS_AARCH32:
		/* covert legacy smc id to disptcher */
		invoke_mt_lpm_dispatch(
				MT_LPM_SMC_USER_SPM(MT_LPM_SPMC_COMPAT_LK_FW_INIT),
				(MT_LPM_SMC_ACT_COMPAT | MT_LPM_SMC_ACT_SET),
				x2, x3, cookie, handle, flags);
		break;
	case MTK_SIP_MTK_LPM_CONTROL_ARCH32:
		rc = invoke_mt_lpm_dispatch(x1, x2, x3, x4,
					    cookie, handle,
					    flags);
		break;
	/* MPU */
	case MTK_SIP_KERNEL_EMIMPU_READ_AARCH32:
		rc = sip_emi_mpu_read(x1);
		break;
	case MTK_SIP_KERNEL_EMIMPU_WRITE_AARCH32:
		rc = sip_emi_mpu_write(x1, x2);
		break;
	case MTK_SIP_KERNEL_EMIMPU_CLEAR_AARCH32:
#if defined(MTK_ENABLE_MPU_HAL_SUPPORT)
		rc = sip_mpu_request_ree_perm_check(x1);
		if (rc)
			break;
#endif
		rc = sip_emi_mpu_clear_protection(x1);
		break;
	case MTK_SIP_KERNEL_EMIMPU_SET_AARCH32:
#if defined(MTK_ENABLE_MPU_HAL_SUPPORT)
		rc = sip_mpu_request_ree_perm_check(
			(((uint32_t)x1) >> 24) & 0xFF);
		if (rc)
			break;
#endif
		rc = sip_emi_mpu_set_protection(x1, x2, x3);
		break;
#ifdef MTK_DEVMPU_SUPPORT
	case MTK_SIP_KERNEL_DEVMPU_VIO_GET_AARCH32:
		rc = sip_devmpu_vio_get(x1, &x1, &x2);
		SMC_RET3(handle, rc, x1, x2);
		break;
	case MTK_SIP_KERNEL_DEVMPU_VIO_CLR_AARCH32:
		rc = sip_devmpu_vio_clr();
		SMC_RET1(handle, rc);
		break;
#if (1 == TARGET_BUILD_VARIANT_ENG)
	case MTK_SIP_KERNEL_DEVMPU_PERM_GET_AARCH32:
		rc = sip_devmpu_rw_perm_get(x1, &x1, &x2);
		SMC_RET3(handle, rc, x1, x2);
		break;
#endif
#endif
	case MTK_SIP_BL_APUSYS_CONTROL_AARCH32:
		rc = apusys_smc_handler(x1);
		break;
	case MTK_SIP_KERNEL_DCM_AARCH32:
	case MTK_SIP_KERNEL_DCM_AARCH64:
		plat_dcm_msg_handler_lk(x1);
	/*--- End of LK Kernel Common ---*/
	default:
		rc = SMC_UNK;
		console_init(gteearg.atf_log_port, UART_CLOCK, UART_BAUDRATE);
		ERROR("%s: unknown 32b LK SMC(0x%x)\n", __func__, smc_fid);
		console_uninit();
	}
	SMC_RET1(handle, rc);
}

uint64_t mediatek_plat_sip_handler_kernel(uint32_t smc_fid,
			  uint64_t x1,
			  uint64_t x2,
			  uint64_t x3,
			  uint64_t x4,
			  void *cookie,
			  void *handle,
			  uint64_t flags)
{
	uint64_t rc = 0;
	uint32_t rnd_val0 = 0, rnd_val1 = 0, rnd_val2 = 0, rnd_val3 = 0;
	uint32_t m4u_val0 = 0, m4u_val1 = 0, m4u_val2 = 0;
	uint64_t x5, x6, x7;

	x5 = SMC_GET_GP(handle, CTX_GPREG_X5);

	/* INFO("originated from kernel 64\n"); */
	switch (smc_fid) {
	case MTK_SIP_KERNEL_SCP_DVFS_CTRL_AARCH32:
	case MTK_SIP_KERNEL_SCP_DVFS_CTRL_AARCH64:
		rc = scp_smc_handler(x1);
		SMC_RET1(handle, rc);
		break;
#ifndef ATF_BYPASS_DRAM
	case MTK_SIP_KERNEL_I2C_SEC_WRITE_AARCH32:
	case MTK_SIP_KERNEL_I2C_SEC_WRITE_AARCH64:
		rc = i2c_set_secure_reg(x1, x2, x3);
		break;
	case MTK_M4U_DEBUG_DUMP_AARCH32:
	case MTK_M4U_DEBUG_DUMP_AARCH64:
		rc = m4u_secure_handler(x1, &m4u_val0, &m4u_val1, &m4u_val2);
		SMC_RET4(handle, rc, m4u_val0, m4u_val1, m4u_val2);
		break;
	case MTK_SIP_VCORE_CONTROL_ARCH32:
	case MTK_SIP_VCORE_CONTROL_ARCH64:
		rc = spm_vcorefs_v2_args(x1, x2, x3, &x4);
		SMC_RET2(handle, rc, x4);
		break;
#ifdef MTK_UFS_SUPPORT
	case MTK_SIP_KERNEL_HW_FDE_UFS_CTL_AARCH32:
	case MTK_SIP_KERNEL_HW_FDE_UFS_CTL_AARCH64:
		rc = ufs_crypto_ctl(x1, x2, x3);
		break;
	case MTK_SIP_KERNEL_UFS_CTL_AARCH32:
	case MTK_SIP_KERNEL_UFS_CTL_AARCH64:
		rc = ufs_generic_ctl(x1, x2, x3);
		break;
#endif
	case MTK_SIP_KERNEL_DAPC_PERM_GET_AARCH32:
	case MTK_SIP_KERNEL_DAPC_PERM_GET_AARCH64:
		rc = devapc_perm_get(x1, x2, x3, x4, x5);
		break;
	case MTK_SIP_KERNEL_CLR_SRAMROM_VIO_AARCH32:
	case MTK_SIP_KERNEL_CLR_SRAMROM_VIO_AARCH64:
		rc = sramrom_vio_handler(&x1, &x2);
		SMC_RET3(handle, rc, x1, x2);
		break;
	case MTK_SIP_KERNEL_GET_RND_AARCH32:
	case MTK_SIP_KERNEL_GET_RND_AARCH64:
		plat_get_rnd_4(x1, &rnd_val0, &rnd_val1, &rnd_val2, &rnd_val3);
		SMC_RET4(handle, rnd_val0, rnd_val1, rnd_val2, rnd_val3);
		break;
#ifdef MTK_MSDC_HW_FDE
	case MTK_SIP_KERNEL_HW_FDE_MSDC_CTL_AARCH32:
	case MTK_SIP_KERNEL_HW_FDE_MSDC_CTL_AARCH64:
		rc = msdc_crypto_ctl(x1, x2, x3);
		break;
#endif
	case MTK_SIP_KERNEL_HW_FDE_KEY_AARCH32:
	case MTK_SIP_KERNEL_HW_FDE_KEY_AARCH64:
		rc = hwfde_set_key(x1, x2, x3);
		break;
	/* MPU */
	case MTK_SIP_EMIMPU_CONTROL_ARCH32:
	case MTK_SIP_EMIMPU_CONTROL_ARCH64: {
		struct emi_ret_t emi_ret;

		rc = sip_emimpu_control(x1, x2, x3, x4,
			&emi_ret);
		if (emi_ret.ret_cnt)
			SMC_RET4(handle, rc,
				emi_ret.ret1, emi_ret.ret2, emi_ret.ret3);
		break;
	}
	case MTK_SIP_KERNEL_EMIMPU_READ_AARCH32:
	case MTK_SIP_KERNEL_EMIMPU_READ_AARCH64:
		rc = sip_emi_mpu_read(x1);
		break;
	case MTK_SIP_KERNEL_EMIMPU_WRITE_AARCH32:
	case MTK_SIP_KERNEL_EMIMPU_WRITE_AARCH64:
		rc = sip_emi_mpu_write(x1, x2);
		break;
	case MTK_SIP_KERNEL_EMIMPU_CLEAR_AARCH32:
	case MTK_SIP_KERNEL_EMIMPU_CLEAR_AARCH64:
#if defined(MTK_ENABLE_MPU_HAL_SUPPORT)
		rc = sip_mpu_request_ree_perm_check(x1);
		if (rc)
			break;
#endif
		rc = sip_emi_mpu_clear_protection(x1);
		break;
	case MTK_SIP_KERNEL_EMIMPU_SET_AARCH32:
	case MTK_SIP_KERNEL_EMIMPU_SET_AARCH64:
#if defined(MTK_ENABLE_MPU_HAL_SUPPORT)
		rc = sip_mpu_request_ree_perm_check(
			(((uint32_t)x1) >> 24) & 0xFF);
		if (rc)
			break;
#endif
		rc = sip_emi_mpu_set_protection(x1, x2, x3);
		break;
#ifdef MTK_DEVMPU_SUPPORT
	case MTK_SIP_KERNEL_DEVMPU_VIO_GET_AARCH32:
	case MTK_SIP_KERNEL_DEVMPU_VIO_GET_AARCH64:
		rc = sip_devmpu_vio_get(x1, &x1, &x2);
		SMC_RET3(handle, rc, x1, x2);
		break;
	case MTK_SIP_KERNEL_DEVMPU_VIO_CLR_AARCH32:
	case MTK_SIP_KERNEL_DEVMPU_VIO_CLR_AARCH64:
		rc = sip_devmpu_vio_clr_by_emi(x1);
		SMC_RET1(handle, rc);
		break;
#if (1 == TARGET_BUILD_VARIANT_ENG)
	case MTK_SIP_KERNEL_DEVMPU_PERM_GET_AARCH32:
	case MTK_SIP_KERNEL_DEVMPU_PERM_GET_AARCH64:
		rc = sip_devmpu_rw_perm_get(x1, &x1, &x2);
		SMC_RET3(handle, rc, x1, x2);
		break;
#endif
#endif
	case MTK_SIP_KERNEL_CRYPTO_HIE_CFG_REQUEST_AARCH32:
	case MTK_SIP_KERNEL_CRYPTO_HIE_CFG_REQUEST_AARCH64:
		rc = hie_cfg_request(x1, x2, x3);
		break;
	case MTK_SIP_KERNEL_CRYPTO_HIE_INIT_AARCH32:
	case MTK_SIP_KERNEL_CRYPTO_HIE_INIT_AARCH64:
		rc = hie_init();
		break;
	/* iLDO */
#if ILDO_ENABLE
#if (1 == TARGET_BUILD_VARIANT_ENG)
	case MTK_SIP_KERNEL_ILDO_REG_WRITE_AARCH32:
	case MTK_SIP_KERNEL_ILDO_REG_WRITE_AARCH64:
		rc = ildo_reg_write(x1, x2);
		break;
	case MTK_SIP_KERNEL_ILDO_REG_READ_AARCH32:
	case MTK_SIP_KERNEL_ILDO_REG_READ_AARCH64:
		rc = ildo_reg_read(x1);
		break;
#endif
	case MTK_SIP_KERNEL_ILDO_SET_ENDIS_AARCH32:
	case MTK_SIP_KERNEL_ILDO_SET_ENDIS_AARCH64:
		rc = ildo_set_endis(x1);
		break;
	case MTK_SIP_KERNEL_ILDO_GET_ENDIS_AARCH32:
	case MTK_SIP_KERNEL_ILDO_GET_ENDIS_AARCH64:
		rc = ildo_get_endis();
		break;
	case MTK_SIP_KERNEL_ILDO_SET_RET_VOLT_AARCH32:
	case MTK_SIP_KERNEL_ILDO_SET_RET_VOLT_AARCH64:
		rc = ildo_change_retention_volt(x1, x2);
		break;
#endif
	/* UDI */
	case MTK_SIP_KERNEL_UDI_JTAG_CLOCK_AARCH32:
	case MTK_SIP_KERNEL_UDI_JTAG_CLOCK_AARCH64:
		rc = UDIRead(x1, x2, x3);
		break;
	case MTK_SIP_KERNEL_UDI_BIT_CTRL_AARCH32:
	case MTK_SIP_KERNEL_UDI_BIT_CTRL_AARCH64:
		rc = UDIBitCtrl(x1, x2);
		break;
#if (1 == TARGET_BUILD_VARIANT_ENG)
	case MTK_SIP_KERNEL_UDI_WRITE_AARCH32:
	case MTK_SIP_KERNEL_UDI_WRITE_AARCH64:
		rc = UDIRegWrite(x1, x2);
		break;
	case MTK_SIP_KERNEL_UDI_READ_AARCH32:
	case MTK_SIP_KERNEL_UDI_READ_AARCH64:
		rc = UDIRegRead(x1);
		break;
#endif
	/* ses */
	case MTK_SIP_SES_CONTROL_AARCH32:
	case MTK_SIP_SES_CONTROL_AARCH64:
		rc = ses_control_set(x1, x2, x3, x4, x5);
		break;
	case MTK_SIP_KERNEL_DFD_AARCH32:
	case MTK_SIP_KERNEL_DFD_AARCH64:
		rc = dfd_smc_dispatcher(x1, x2, x3, x4);
		break;
#if 0 /* remove for  self power off */
	case MTK_SIP_POWER_DOWN_CORE_AARCH32:
	case MTK_SIP_POWER_DOWN_CORE_AARCH64:
		mt_core_ops(x1, x2, 0);
		break;
#endif
	case MTK_SIP_KERNEL_CREDIT_DIDT_CONTROL_AARCH32:
	case MTK_SIP_KERNEL_CREDIT_DIDT_CONTROL_AARCH64:
		rc = credit_didt_control(x1, x2, x3, x4);
		break;
	case MTK_SIP_KERNEL_BRISKET_CONTROL_AARCH64:
	case MTK_SIP_KERNEL_BRISKET_CONTROL_AARCH32:
		rc = brisket_control(x1, x2, x3, x4);
		break;

#endif /* #ifndef ATF_BYPASS_DRAM */
	case MTK_SIP_POWER_FLOW_DEBUG_AARCH32:
	case MTK_SIP_POWER_FLOW_DEBUG_AARCH64:
		break;
	case MTK_SIP_KERNEL_AMMS_GET_FREE_ADDR_AARCH32:
	case MTK_SIP_KERNEL_AMMS_GET_FREE_ADDR_AARCH64:
		rc = sip_kernel_amms_get_free_addr();
		SMC_RET1(handle, rc);
		break;
	case MTK_SIP_KERNEL_AMMS_GET_FREE_LENGTH_AARCH32:
	case MTK_SIP_KERNEL_AMMS_GET_FREE_LENGTH_AARCH64:
		rc = sip_kernel_amms_get_free_length();
		SMC_RET1(handle, rc);
		break;
	case MTK_SIP_KERNEL_AMMS_GET_MD_POS_ADDR_AARCH32:
	case MTK_SIP_KERNEL_AMMS_GET_MD_POS_ADDR_AARCH64:
		rc = sip_amms_get_md_pos_addr();
		SMC_RET1(handle, rc);
		break;
	case MTK_SIP_KERNEL_AMMS_GET_MD_POS_LENGTH_AARCH32:
	case MTK_SIP_KERNEL_AMMS_GET_MD_POS_LENGTH_AARCH64:
		rc = sip_amms_get_md_pos_length();
		SMC_RET1(handle, rc);
		break;
	case MTK_SIP_KERNEL_AMMS_GET_PENDING_AARCH32:
	case MTK_SIP_KERNEL_AMMS_GET_PENDING_AARCH64:
		rc	= sip_amms_get_pending();
		SMC_RET1(handle, rc);
		break;
	case MTK_SIP_KERNEL_AMMS_ACK_PENDING_AARCH32:
	case MTK_SIP_KERNEL_AMMS_ACK_PENDING_AARCH64:
		sip_amms_clear_pending(x1);
		SMC_RET1(handle, rc);
		break;
	case MTK_SIP_APUSYS_MNOC_CONTROL_AARCH32:
	case MTK_SIP_APUSYS_MNOC_CONTROL_AARCH64:
		mnoc_sip_handler(x1, x2, x3);
		break;
	case MTK_SIP_MTK_LPM_CONTROL_ARCH32:
	case MTK_SIP_MTK_LPM_CONTROL_ARCH64:
		rc = invoke_mt_lpm_dispatch(x1, x2, x3, x4,
					    cookie, handle,
					    flags);
		break;
	case MTK_SIP_CCCI_CONTROL_ARCH32:
	case MTK_SIP_CCCI_CONTROL_ARCH64:
		{
			uint64_t ret0 = 0, ret1 = 0, ret2 = 0, ret3 = 0;

			ret0 = ccci_secure_request_dispatch_kernel(x1, x2, x3, x4,
				&ret1, &ret2, &ret3);
			SMC_RET4(handle, ret0, ret1, ret2, ret3);
		}
		break;
	case MTK_SIP_MMSRAM_CONTROL_AARCH32:
	case MTK_SIP_MMSRAM_CONTROL_AARCH64:
		rc = smc_mmsram_control(x1, x2);
		break;
	case MTK_SIP_AUDIO_CONTROL_AARCH32:
	case MTK_SIP_AUDIO_CONTROL_AARCH64:
		rc = audio_smc_handler(x1);
		break;
	case MTK_SIP_CACHE_CONTROL_AARCH32:
	case MTK_SIP_CACHE_CONTROL_AARCH64:
		rc = ca_smc_handler(x1, x2);
		break;
	case MTK_SIP_APUSYS_CONTROL_AARCH32:
	case MTK_SIP_APUSYS_CONTROL_AARCH64:
		rc = apusys_kernel_ctrl(x1, x2, x3, x4, &rnd_val0);
		SMC_RET2(handle, rc, rnd_val0);
		break;
	case MTK_SIP_KERNEL_DCM_AARCH32:
	case MTK_SIP_KERNEL_DCM_AARCH64:
		plat_dcm_msg_handler(x1);
		break;
	case MTK_SIP_CLKBUF_CONTROL_AARCH32:
	case MTK_SIP_CLKBUF_CONTROL_AARCH64:
		rc = plat_clkbuf_msg_handler(x1, x2, x3, x4);
		break;
	case MTK_SIP_PCIE_CONTROL_AARCH32:
	case MTK_SIP_PCIE_CONTROL_AARCH64:
		dvfsrc_pcie_setting(x1, x2);
		break;
	case MTK_SIP_KERNEL_HW_IK_AARCH64:
		console_init(gteearg.atf_log_port, UART_CLOCK, UART_BAUDRATE);
		x6 = SMC_GET_GP(handle, CTX_GPREG_X6);
		x7 = SMC_GET_GP(handle, CTX_GPREG_X7);
		rc = crypto_ik_proc(x1, x2, x3, &x4, &x5, &x6, &x7);
		console_uninit();
		SMC_RET4(handle, x4, x5, x6, x7);
		break;
	case MTK_SIP_CRYPTO_CONTROL_ARCH32:
	case MTK_SIP_CRYPTO_CONTROL_ARCH64:
		rc = sec_dispatch(x1, x2, x3, x4, &x6);
		SMC_RET2(handle, rc, x6);
		break;
	default:
		rc = SMC_UNK;
		/* ATF should not enable console log since there is a change that UART is clock gated. */
		ERROR("%s: unknown 64B kernel SMC(0x%x)\n", __func__, smc_fid);
	}

	SMC_RET1(handle, rc);
}

/*******************************************************************************
 * SIP top level handler for servicing SMCs.
 ******************************************************************************/
uint64_t mediatek_plat_sip_handler(uint32_t smc_fid,
			  uint64_t x1,
			  uint64_t x2,
			  uint64_t x3,
			  uint64_t x4,
			  void *cookie,
			  void *handle,
			  uint64_t flags)
{
	uint64_t rc = 0;
	uint32_t ns;
	uint32_t smc_ori;
	uint32_t smc_num;

	/* Get SMC Originator bit 14.15 */
	smc_ori = GET_SMC_ORI(smc_fid);
	/* Get SMC Number. Clean bit 14.15 */
	smc_num = GET_SMC_NUM(smc_fid);

	/* Determine which security state this SMC originated from */
	ns = is_caller_non_secure(flags);
	if (!ns) {
		/* SiP SMC service secure world's call */
		return mediatek_plat_sip_handler_secure(smc_num, x1, x2, x3, x4,
					cookie, handle, flags);
	} else {
		 if (is_from_bootloader(smc_ori)) {
			/* SiP SMC service bootloader's call */
			return mediatek_plat_sip_handler_bootloader(smc_num, x1, x2, x3, x4,
						cookie, handle, flags);
#ifdef MTK_ENABLE_GENIEZONE
		} else if (is_from_hyp(smc_ori)) {
			/* SiP SMC service hypervisor's call */
			return mediatek_plat_sip_handler_hypervisor(smc_num, x1, x2, x3, x4,
						cookie, handle, flags);
#endif
		} else if (is_from_kernel(smc_ori)) {
			/* SiP SMC service kernel's call */
			return mediatek_plat_sip_handler_kernel(smc_num, x1, x2, x3, x4,
						cookie, handle, flags);
		} else {
			rc = SMC_UNK;
			console_init(gteearg.atf_log_port, UART_CLOCK, UART_BAUDRATE);
			ERROR("%s: unknown stage SMC (0x%x)\n", __func__, smc_fid);
			console_uninit();
			SMC_RET1(handle, rc);
		}
	}
}

