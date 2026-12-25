/*
 * MediaTek Inc. (C) 2019. All rights reserved.
 *
 * SPDX-License-Identifier:     BSD-3-Clause
 */

#include <qos_ca.h>
#include <debug.h>
#include <arch_helpers.h>
#include <mtk_sip_svc.h>

int32_t ca_cpuectlr_ctl(uint64_t value)
{
	uint64_t v = 0;
	int32_t ret = MTK_SIP_E_INVALID_PARAM;

	switch (value) {
	case ZERO_CHECK:
		break;
	case CACHE_DISABLE:
		break;
	default:
		ERROR("WRONG value for CACHE CONTROL 0x%x\n", (uint32_t)value);
		return ret;
	}

	/* CPUECTLR_EL1: s3_0_c15_c1_4 */
	asm volatile("mrs %0, s3_0_c15_c1_4\n" : "=r" (v));
	v &= CACHE_MASK;
	v |= value;
	asm volatile("msr s3_0_c15_c1_4, %0" : : "r" (v));
	isb();

	ret = MTK_SIP_E_SUCCESS;

	return ret;
}


int32_t ca_smc_handler(uint64_t request, uint64_t value)
{

	int32_t ret = MTK_SIP_E_INVALID_PARAM;

	switch (request) {
	case CA_CPUECTLR:
		ret = ca_cpuectlr_ctl(value);
		break;
	default:
		ERROR("WRONG OP_ID for CACHE CONTROL 0x%x\n", (uint32_t)request);
		return ret;
	}

	return ret;
}
