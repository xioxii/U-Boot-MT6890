/*
 * Copyright (c) 2020, ARM Limited and Contributors. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef __PMIC_H__
#define __PMIC_H__

#include <platform_def.h>
#include <stdint.h>

/* external API */
extern void pmic_power_off(void);
extern unsigned char pmic_get_chip_version(void);

#define PMIC_REG_BASE				((uint32_t)(0x0))
#define PMIC_RG_PWRHOLD_ADDR			(PMIC_REG_BASE+0xa08)
#define PMIC_RG_PWRHOLD_MASK			((uint32_t)(0x1))
#define PMIC_RG_PWRHOLD_SHIFT			((uint32_t)(0))
#define PMIC_SWCID0_ADDR			(PMIC_REG_BASE+0xa)

#endif /* __PMIC_H__ */
