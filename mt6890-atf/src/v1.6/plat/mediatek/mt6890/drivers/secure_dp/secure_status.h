/*
 * Copyright (c) 2019, ARM Limited and Contributors. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef __SECURE_STATUS_H__
#define __SECURE_STATUS_H__

#include <secure_control.h>

uint32_t sec_query_status(uint64_t flag, uint64_t *status);

#endif /* __SECURE_STATUS_H__ */

