#
# Copyright (c) 2013-2017, ARM Limited and Contributors. All rights reserved.
#
# SPDX-License-Identifier: BSD-3-Clause
#

MTK_PLAT		:=	plat/mediatek
MTK_PLAT_SOC		:=	${MTK_PLAT}/${PLAT}
include ${MTK_PLAT}/common/mtk_common.mk

# Add OEM customized codes
OEMS				:= true

# Add MTK GICv3 common driver
MTK_GICV3_COMMON	:= true
MTK_SIP_KERNEL_BOOT_ENABLE := 1

# Enable dynamic memory mapping
PLAT_XLAT_TABLES_DYNAMIC :=    1

# MT6890 persistent console registration and legacy caller adapter.
MULTI_CONSOLE_API := 1

include lib/xlat_tables_v2/xlat_tables.mk

# Include mcdi/build.mk when mcdi driver is ready
include ${MTK_PLAT_SOC}/drivers/mcdi/build.mk

# Build spm driver
include ${MTK_PLAT_SOC}/drivers/spm/build.mk

ifneq (${OEMS},none)
  OEMS_INCLUDES		:= -I${MTK_PLAT}/common/custom/
  OEMS_SOURCES		:=	${MTK_PLAT}/common/custom/oem_svc.c
endif

PLAT_INCLUDES		:=	\
				${COMMON_INCLUDES}			\
				-I${MTK_PLAT_SOC}/drivers/emi/				\
				-I${MTK_PLAT_SOC}/drivers/dramc/			\
				-I${MTK_PLAT_SOC}/drivers/devapc/			\
				-I${MTK_PLAT_SOC}/drivers/smpu/			\
				-I${MTK_PLAT_SOC}/drivers/devmpu/			\
				-I${MTK_PLAT_SOC}/drivers/dbgtool/			\
				-I${MTK_PLAT_SOC}/drivers/gpio/				\
				-I${MTK_PLAT_SOC}/drivers/l2c/				\
				-I${MTK_PLAT_SOC}/drivers/i2c/				\
				-I${MTK_PLAT_SOC}/drivers/m4u/                          \
				-I${MTK_PLAT_SOC}/drivers/sec/				\
				-I${MTK_PLAT_SOC}/drivers/ses/				\
				-I${MTK_PLAT_SOC}/drivers/secure_dp/    		\
				-I${MTK_PLAT_SOC}/drivers/crypto/			\
				-I${MTK_PLAT}/common/drivers/spmi/			\
				-I${MTK_PLAT_SOC}/drivers/spmi/				\
				-I${MTK_PLAT_SOC}/drivers/pmic/				\
				-I${MTK_PLAT_SOC}/drivers/sec/				\
				-I${MTK_PLAT_SOC}/drivers/spmc/				\
				-I${MTK_PLAT_SOC}/drivers/ildo/				\
				-I${MTK_PLAT_SOC}/drivers/mnoc/				\
				-I${MTK_PLAT}/common/drivers/timer/			\
				-I${MTK_PLAT}/common/drivers/sspm/			\
				-I${MTK_PLAT_SOC}/drivers/cm_mgr/			\
				-I${MTK_PLAT_SOC}/drivers/md/    			\
				-I${MTK_PLAT_SOC}/drivers/pccif/            \
				-I${MTK_PLAT_SOC}/drivers/ccci/            \
				-I${MTK_PLAT_SOC}/drivers/amms/             \
				-I${MTK_PLAT_SOC}/drivers/udi/              \
				-I${MTK_PLAT_SOC}/drivers/uart/              \
				-I${MTK_PLAT_SOC}/drivers/cmdq/				\
				-I${MTK_PLAT_SOC}/drivers/scp/				\
				-I${MTK_PLAT_SOC}/drivers/credit_didt/      \
				-I${MTK_PLAT_SOC}/drivers/brisket/      	\
				-I${MTK_PLAT_SOC}/drivers/audio/            \
				-I${MTK_PLAT_SOC}/drivers/mmsram/			\
				-I${MTK_PLAT_SOC}/drivers/apusys/			\
				-I${MTK_PLAT_SOC}/drivers/qos_ca/			\
				-I${MTK_PLAT_SOC}/include/				\
				${OEMS_INCLUDES}

PLAT_BL_COMMON_SOURCES	:= ${XLAT_TABLES_LIB_SRCS}			\

PLAT_BL_COMMON_SOURCES	+=	\
				drivers/arm/gic/gic_v2.c					\
				drivers/arm/gic/gic_v3.c					\
				drivers/arm/gic/v3/gicv3_helpers.c				\
				drivers/console/console.S					\
				drivers/delay_timer/delay_timer.c				\
				lib/cpus/aarch64/aem_generic.S					\
				lib/cpus/aarch64/cortex_a55.S					\


ifeq ($(ATF_BYPASS_DRAM), yes)
PLAT_BL_COMMON_SOURCES	+=	${MTK_PLAT}/common/drivers/timer/mt_cpuxgpt.c	\
					${MTK_PLAT}/common/drivers/timer/mt_systimer.c		\
					${MTK_PLAT_SOC}/plat_pm.c
else
PLAT_BL_COMMON_SOURCES += ${MTK_PLAT}/common/drivers/mcsi/mcsi.c				\
				${MTK_PLAT_SOC}/aarch64/plat_helpers.S				\
				${MTK_PLAT_SOC}/bl31_plat_setup.c				\
				${MTK_PLAT_SOC}/plat_delay_timer.c				\
				${MTK_PLAT_SOC}/plat_debug.c					\
				${MTK_PLAT_SOC}/plat_topology.c					\
				${MTK_PLAT_SOC}/power_tracer.c					\
				${MTK_PLAT_SOC}/scu.c						\
				${MTK_PLAT_SOC}/l3c_part.c					\
				${MTK_PLAT}/common/mtk_cirq.c					\
				${MTK_PLAT}/common/drivers/emi/mpu_v1.c				\
				${MTK_PLAT}/common/drivers/tee/tee.c				\
				${MTK_PLAT}/common/drivers/dramc/dramc_v1.c			\
				${MTK_PLAT}/common/drivers/devapc/devapc_hal.c			\
				${MTK_PLAT}/common/drivers/spmi/pmif_common.c			\
				${MTK_PLAT}/common/drivers/spmi/spmi_common.c			\
				${MTK_PLAT}/common/drivers/pmic/pmic.c				\
				${MTK_PLAT}/common/drivers/timer/mt_cpuxgpt.c			\
				${MTK_PLAT}/common/drivers/timer/mt_systimer.c			\
				${MTK_PLAT}/common/drivers/sspm/mt_sspm.c			\
				${MTK_PLAT_SOC}/plat_sip_svc.c					\
				${MTK_PLAT_SOC}/plat_dcm.c					\
				${MTK_PLAT_SOC}/plat_clkbuf.c					\
				${MTK_PLAT_SOC}/plat_dfd.c					\
				${MTK_PLAT_SOC}/plat_pm.c					\
				${MTK_PLAT_SOC}/drivers/dbgtool/latch.c				\
				${MTK_PLAT_SOC}/drivers/emi/emidbg.c				\
				${MTK_PLAT_SOC}/drivers/gpio/gpio.c				\
				${MTK_PLAT_SOC}/drivers/l2c/l2c.c				\
				${MTK_PLAT_SOC}/drivers/i2c/mt_i2c.c				\
				${MTK_PLAT_SOC}/drivers/m4u/mt_m4u.c				\
				${MTK_PLAT_SOC}/drivers/spmi/platform_pmif_spmi.c		\
				${MTK_PLAT_SOC}/drivers/pmic/pmic_wrap_init.c			\
				${MTK_PLAT_SOC}/drivers/crypto/crypto.c				\
				${MTK_PLAT_SOC}/drivers/crypto/ufs_crypto.c			\
				${MTK_PLAT_SOC}/drivers/crypto/msdc_crypto.c			\
				${MTK_PLAT_SOC}/drivers/spmc/mtspmc.c				\
				${MTK_PLAT_SOC}/drivers/secure_dp/secure_dp.c			\
				${MTK_PLAT_SOC}/drivers/secure_dp/secure_status.c		\
				${MTK_PLAT_SOC}/drivers/secure_dp/secure_control.c		\
				${MTK_PLAT_SOC}/drivers/ildo/mt_ildo.c				\
				${MTK_PLAT_SOC}/drivers/mnoc/mtk_mnoc.c				\
				${MTK_PLAT_SOC}/drivers/cm_mgr/mtk_cm_mgr.c			\
				${MTK_PLAT_SOC}/drivers/devapc/devapc.c				\
				${MTK_PLAT_SOC}/drivers/smpu/smpu.c				\
				${MTK_PLAT_SOC}/drivers/md/md.c					\
				${MTK_PLAT_SOC}/drivers/sec/rpmb_hmac.c				\
				${MTK_PLAT_SOC}/drivers/sec/rng.c				\
				${MTK_PLAT_SOC}/drivers/amms/amms.c				\
				${MTK_PLAT_SOC}/drivers/ecc/ecc.S				\
				${MTK_PLAT_SOC}/drivers/pccif/pccif.c				\
				${MTK_PLAT_SOC}/drivers/ccci/ccci_secure_common.c		\
				${MTK_PLAT_SOC}/drivers/ccci/ccci_md_debug_dump.c		\
				${MTK_PLAT_SOC}/drivers/ccci/ccci_md_hw_remap.c			\
				${MTK_PLAT_SOC}/drivers/ccci/md_power_config.c			\
				${MTK_PLAT_SOC}/drivers/ccci/ccci_md_power_dispatch.c		\
				${MTK_PLAT_SOC}/drivers/ccci/ccci_md_clock_request.c		\
				${MTK_PLAT_SOC}/drivers/udi/mtk_udi_api.c			\
				${MTK_PLAT_SOC}/plat_mtk_gic.c					\
				${MTK_PLAT_SOC}/drivers/sec/crypto_util.c			\
				${MTK_PLAT_SOC}/drivers/ses/mtk_ses_atf.c			\
				${MTK_PLAT_SOC}/drivers/cmdq/cmdq.c				\
				${MTK_PLAT_SOC}/drivers/scp/scp_resource_req.c			\
				${MTK_PLAT_SOC}/drivers/credit_didt/mtk_credit_didt.c   \
				${MTK_PLAT_SOC}/drivers/brisket/mtk_brisket.c   \
				${MTK_PLAT_SOC}/drivers/audio/audio.c           \
				${MTK_PLAT_SOC}/drivers/mmsram/mmsram.c			\
				${MTK_PLAT_SOC}/drivers/apusys/apusys.c			\
				${MTK_PLAT_SOC}/drivers/apusys/apusys_devapc.c		\
				${MTK_PLAT_SOC}/drivers/qos_ca/qos_ca.c                 \
				${MTK_PLAT_SOC}/chip_sw_ver.c			\
				${MTK_PLAT_SOC}/drivers/sec/crypto_ik.c				\
				${OEMS_SOURCES}
endif

ifneq (${MTK_GICV3_COMMON},none)
# for using mtk gicv3 common driver
PLAT_BL_COMMON_SOURCES +=	${MTK_PLAT}/common/mtk_gic_v3_main.c
endif

STATIC_LIBS += ${MTK_PLAT_SOC}/drivers/sec/lib/sha2.a
CFLAGS      += -D__MTK_RPMB

ifeq (${SPD}, tbase)
-include ${MTK_PLAT_SOC}/plat_tbase.mk
TBASE_AARCH ?= kinibi_aarch32
PLAT_INCLUDES += -I${MTK_PLAT_SOC}/include/${TBASE_AARCH}
PLAT_BL_COMMON_SOURCES += ${MTK_PLAT_SOC}/${TBASE_AARCH}/plat_tbase.c
ifeq (${TBASE_AARCH}, kinibi_aarch64)
PLAT_BL_COMMON_SOURCES += ${MTK_PLAT_SOC}/${TBASE_AARCH}/plat_tbase_pm.c
endif
endif

ifeq (${SPD}, teeid)
MICROTRUST_TEE_VERSION ?= 300
$(info "platform.mk:MICROTRUST_TEE_VERSION=$(MICROTRUST_TEE_VERSION)")
ATF_GLOBAL_MAKE_OPTION += MICROTRUST_TEE_VERSION=$(MICROTRUST_TEE_VERSION)
PLAT_BL_COMMON_SOURCES += ${MTK_PLAT_SOC}/spd/teeid/plat_teei.c
PLAT_INCLUDES          += -I${MTK_PLAT_SOC}/spd/teeid/
CFLAGS += -DMICROTRUST_TEE_VERSION=$(MICROTRUST_TEE_VERSION)
CFLAGS += -DCFG_MICROTRUST_TEE_SUPPORT=1
CFLAGS += -DMICROTRUST_ATF_VERSION=$(VERSION_MAJOR)$(VERSION_MINOR)
ASFLAGS += -DMICROTRUST_ATF_VERSION=$(VERSION_MAJOR)$(VERSION_MINOR)
NS_TIMER_SWITCH := 1
endif

# Flag used by the MTK_platform port to determine the version of ARM GIC
# architecture to use for interrupt management in EL3.
ARM_GIC_ARCH		:=	2
$(eval $(call add_define,ARM_GIC_ARCH))

# Enable workarounds for selected Cortex-A53 erratas.
ERRATA_A53_826319	:=	0
ERRATA_A53_836870	:=	0

# indicate the reset vector address can be programmed
PROGRAMMABLE_RESET_ADDRESS	:=	1

# Disable the PSCI platform compatibility layer
ENABLE_PLAT_COMPAT	:=	0

# Enable SRAM_FLAG support for DFD/LASTPC
CFG_PLAT_SRAM_FLAG	:=	1

ifeq (${ATF_BYPASS_DRAM},yes)
$(eval $(call add_define,ATF_BYPASS_DRAM))
endif

#Full ATF ram dump
ifeq (${MTK_ATF_RAM_DUMP},yes)
MTK_ATF_RAM_DUMP := 1
$(eval $(call add_define,MTK_ATF_RAM_DUMP))
endif

# Enable ACAO support
ifeq (${MTK_ACAO_SUPPORT},yes)
$(eval $(call add_define,MTK_ACAO_SUPPORT))
endif

ifeq (${MTK_UFS_SUPPORT},yes)
$(eval $(call add_define,MTK_UFS_SUPPORT))
endif

ifeq (${MTK_EMMC_SUPPORT},yes)
$(eval $(call add_define,MTK_MSDC_HW_FDE))
endif

# Enable CM_MGR support
ifeq (${MTK_CM_MGR},yes)
$(eval $(call add_define,MTK_CM_MGR))
endif

ifeq (${CFG_PLAT_SRAM_FLAG},1)
$(eval $(call add_define,CFG_PLAT_SRAM_FLAG))
endif

CIRQ_WITH_POLARITY	:=	0
ifeq ($(CIRQ_WITH_POLARITY),1)
$(eval $(call add_define, CIRQ_WITH_POLARITY))
endif

# After MT6785, CIRQ SW reset must be done before access it to avoid abnormal CIRQ status
CIRQ_NEED_SW_RESET	:=	1
ifeq ($(CIRQ_NEED_SW_RESET),1)
$(eval $(call add_define, CIRQ_NEED_SW_RESET))
endif

ifeq (${MTK_FPGA_LDVT},yes)
$(eval $(call add_define,MTK_FPGA_LDVT))
endif

ifeq (${MTK_FPGA_EARLY_PORTING},yes)
$(eval $(call add_define,MTK_FPGA_EARLY_PORTING))
endif

$(eval $(call add_define,MTK_SIP_KERNEL_BOOT_ENABLE))

# Enable dynamic memory mapping
$(eval $(call add_define,PLAT_XLAT_TABLES_DYNAMIC))

ifeq ($(MTK_ENABLE_GENIEZONE),yes)
$(eval $(call add_define,MTK_ENABLE_GENIEZONE))
endif

ifeq ($(MTK_MT7915_GPIO_PWR_RST),yes)
$(eval $(call add_define,MTK_MT7915_GPIO_PWR_RST))
endif

ifeq (${MTK_ENABLE_MPU_HAL_SUPPORT},yes)
PLAT_BL_COMMON_SOURCES += ${BL31_MPU_SOURCE}
endif

ifeq ($(MTK_DEVMPU_SUPPORT),yes)
$(eval $(call add_define,MTK_DEVMPU_SUPPORT))
PLAT_INCLUDES += \
		-I${MTK_PLAT}/common/drivers/devmpu/ \
		-I${MTK_PLAT_SOC}/drivers/devmpu/
PLAT_BL_COMMON_SOURCES += \
		${MTK_PLAT}/common/drivers/devmpu/devmpu.c
endif

ifeq (${MTK_FPGA_LDVT},yes)
PLAT_BL_COMMON_SOURCES           +=      ${MTK_PLAT_SOC}/drivers/uart/uart.c
$(eval $(call add_define,MTK_FPGA_LDVT))
endif

ifeq (${MTK_DEBUGSYS_LOCK},yes)
$(eval $(call add_define,MTK_DEBUGSYS_LOCK))
endif

# Build flag to include AArch32 registers in cpu context save and restore during
# world switch. This flag must be set to 0 for AArch64-only platforms.
CTX_INCLUDE_AARCH32_REGS :=	0

# Build mtk lpm source files such as spm, mcdi, lpm
PLAT_BL_COMMON_SOURCES += ${BL31_MT_LPM_COMMON_SOURCE} \
							${BL31_MT_LPM_PLAT_SOURCE}
PLAT_INCLUDES += ${BL31_MT_LPM_COMMON_CFLAGS} \
							${BL31_MT_LPM_PLAT_CFLAGS}
