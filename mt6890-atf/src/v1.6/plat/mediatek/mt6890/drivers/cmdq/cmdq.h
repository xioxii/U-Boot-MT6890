
/*
* Copyright (c) 2015, ARM Limited and Contributors. All rights reserved.
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#ifndef __CMDQ_H__
#define __CMDQ_H__

#define GCED_BASE		0x10228000
#define GCEM_BASE		0x10318000
#define GCE_DEBUG_CTRL		0x54

enum cmdq_smc_request {
	CMDQ_ENABLE_DEBUG,
};

void smc_cmdq_request(unsigned long request, uint32_t id);

#endif

