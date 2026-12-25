/*
 * Copyright (c) 2019, Mediatek Inc. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */
#ifndef __CHIP_SW_VER_H__
#define __CHIP_SW_VER_H__

enum chip_ver_t {
	CHIP_SW_VER_E1 = 0x0000,
	CHIP_SW_VER_E2 = 0x0001,
	CHIP_SW_VER_UNKNOWN = 0xffff
};

enum chip_ver_t mt_get_chip_sw_ver(void);
#endif /* __CHIP_SW_VER_H__ */
