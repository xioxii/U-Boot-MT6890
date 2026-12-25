#
# Copyright (c) 2013-2017, ARM Limited and Contributors. All rights reserved.
#
# SPDX-License-Identifier: BSD-3-Clause
#

ifeq (${MTK_ENABLE_MPU_HAL_SUPPORT},yes)
$(eval $(call add_define,MTK_ENABLE_MPU_HAL_SUPPORT))
$(info include ${MTK_PLAT}/mpu_ctrl/rules.mk)
include ${MTK_PLAT}/common/mpu_ctrl/rules.mk
endif

include ${MTK_PLAT}/common/lpm/build.mk

ifeq (${MTK_SMC_ID_MGMT},yes)
$(eval $(call add_define,MTK_SMC_ID_MGMT))
endif

COMMON_INCLUDES		:=	\
				-Iinclude/plat/arm/common/					\
				-Iinclude/common/tbbr/						\
				-Idrivers/arm/gic/v3/						\
				-I${MTK_PLAT}/common/						\
				-I${MTK_PLAT}/common/debug/					\
				-I${MTK_PLAT}/common/drivers/devapc/			\
				-I${MTK_PLAT}/common/drivers/devmpu/			\
				-I${MTK_PLAT}/common/drivers/dramc/			\
				-I${MTK_PLAT}/common/drivers/uart/			\
				-I${MTK_PLAT}/common/drivers/mcsi/			\
				-I${MTK_PLAT}/common/drivers/emi/			\
				-I${MTK_PLAT}/common/drivers/cpu/			\
				-I${MTK_PLAT}/common/drivers/dbgtop/			\
				-I${MTK_PLAT}/common/drivers/tee/

BL31_SOURCES		+=	\
				${MTK_PLAT}/common/bl31_fiq_handler.c          \
				${MTK_PLAT}/common/debug/atf_control.c		\
				${MTK_PLAT}/common/debug/footprint.S		\
				${MTK_PLAT}/common/debug/log.c                 \
				${MTK_PLAT}/common/drivers/uart/8250_console.S \
				${MTK_PLAT}/common/drivers/uart/uart.c \
				${MTK_PLAT}/common/drivers/cpu/cpu.c \
				${MTK_PLAT}/common/drivers/dbgtop/mtk_dbgtop.c \
				${MTK_PLAT}/common/fiq_smp_call.c              \
				${MTK_PLAT}/common/mtk_aee_debug.c            \
				${MTK_PLAT}/common/mtk_helpers.S \
				${MTK_PLAT}/common/mtk_plat_common.c           \
				${MTK_PLAT}/common/mtk_rot.c                   \
				${MTK_PLAT}/common/mtk_rgu.c				\
				${MTK_PLAT}/common/mtk_scdk.c				\
				${MTK_PLAT}/common/mtk_sip_svc.c

