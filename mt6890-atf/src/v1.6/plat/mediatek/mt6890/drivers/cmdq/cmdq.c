/*
* Copyright (c) 2015, ARM Limited and Contributors. All rights reserved.
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#include <mmio.h>
#include <debug.h>
#include "cmdq.h"

void smc_cmdq_request(unsigned long request, uint32_t id)
{
	unsigned long base = id == 1 ? GCEM_BASE : GCED_BASE;

	switch (request) {
	case CMDQ_ENABLE_DEBUG:
		mmio_write_32(base + GCE_DEBUG_CTRL, 0x10000);
		WARN("[cmdq] enable ctrl done id:%u\n", id);
		break;
	default:
		WARN("[cmdq] unknown req:%lu done id:%u\n", request, id);
		break;

	}
}

