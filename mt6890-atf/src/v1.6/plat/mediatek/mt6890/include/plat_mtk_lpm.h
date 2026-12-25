/*
 * Copyright (c) since 2019, ARM Limited and Contributors. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */


#ifndef __PLAT_MTK_LPM_H__
#define __PLAT_MTK_LPM_H__


#define MT_IRQ_REMAIN_MAX	8
#define MT_IRQ_REMAIN_CAT_LOG	(1<<31u)

struct mt_irqremain {
	unsigned int count;
	unsigned int irqs[MT_IRQ_REMAIN_MAX];
	unsigned int wakeupsrc_cat[MT_IRQ_REMAIN_MAX];
	unsigned int wakeupsrc[MT_IRQ_REMAIN_MAX];
};


#define PLAT_RC_STATUS_READY		(1<<0UL)
#define PLAT_RC_STATUS_FEATURE_EN	(1<<1UL)
#define PLAT_RC_STATUS_UART_NONSLEEP	(1<<31UL)

struct mt_lpm_tz {
	int (*pwr_prompt)(int cpu, int state, unsigned int afflvl);
	int (*pwr_reflect)(int cpu, int state, unsigned int afflvl);

	int (*pwr_cpu_on)(int cpu, int state, unsigned int afflvl);
	int (*pwr_cpu_dwn)(int cpu, int state, unsigned int afflvl);

	int (*pwr_cluster_on)(int cpu, int state, unsigned int afflvl);
	int (*pwr_cluster_dwn)(int cpu, int state, unsigned int afflvl);

	int (*pwr_mcusys_on)(int cpu, int state, unsigned int afflvl);
	int (*pwr_mcusys_dwn)(int cpu, int state, unsigned int afflvl);
};

int plat_mt_pm_register(struct mt_lpm_tz *mt_pm);
extern void mt_plat_cpu_pm_init(void);

#endif
