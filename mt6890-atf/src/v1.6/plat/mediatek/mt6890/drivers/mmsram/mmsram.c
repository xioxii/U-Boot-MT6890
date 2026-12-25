/*
 * MediaTek Inc. (C) 2019. All rights reserved.
 *
 * SPDX-License-Identifier:     BSD-3-Clause
 */

#include <debug.h>
#include <mmio.h>
#include <mmsram.h>

#define MMSRAM_BASE			0x1F005000
#define MMSRAM_SECURITY_DISABLE		(MMSRAM_BASE + 0x2C)

enum smc_mmsram_request {
	MMSRAM_ENABLE_SECURE,
};

unsigned int smc_mmsram_control(unsigned int request, unsigned int value)
{
	switch (request) {
	case MMSRAM_ENABLE_SECURE:
		if (value == 1) {
			mmio_write_32(MMSRAM_SECURITY_DISABLE, 0x0);
			INFO("MMSRAM REGISTER SECURE ENABLE\n");
		} else {
			mmio_write_32(MMSRAM_SECURITY_DISABLE, 0x1);
			INFO("MMSRAM REGISTER SECURE DISABLE\n");
		}
		break;
	default:
		INFO("WRONG SMC MMSRAM REQUEST\n");
	}
	return 0;
}
