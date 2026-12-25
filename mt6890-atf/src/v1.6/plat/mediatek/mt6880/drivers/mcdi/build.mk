#
# Copyright (c) from 2019, ARM Limited and Contributors. All rights reserved.
#
# SPDX-License-Identifier: BSD-3-Clause
#


CUR_MCDI_FOLDER = ${MTK_PLAT_SOC}/drivers/mcdi

BL31_MT_LPM_PLAT_CFLAGS += -I${CUR_MCDI_FOLDER}/

BL31_MT_LPM_PLAT_SOURCE += \
	${CUR_MCDI_FOLDER}/mt_cpu_pm.c	\
	${CUR_MCDI_FOLDER}/mt_cpu_pm_cpc.c \
	${CUR_MCDI_FOLDER}/mt_cpu_pm_mbox.c \
	${CUR_MCDI_FOLDER}/mt_lp_irqremain.c
