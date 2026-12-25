/*
 * MediaTek Inc. (C) 2019. All rights reserved.
 *
 * SPDX-License-Identifier:     BSD-3-Clause
 */


#ifndef __QOS_CA_H__
#define __QOS_CA_H__

#include <stdint.h>

#define CA_CPUECTLR     (0)

#define CACHE_DISABLE   (0x1 << 7)
#define ZERO_CHECK      (0)
#define CACHE_MASK      (~(1ULL << 7))

int32_t ca_smc_handler(uint64_t request, uint64_t value);

#endif /* __QOS_CA_H__ */
