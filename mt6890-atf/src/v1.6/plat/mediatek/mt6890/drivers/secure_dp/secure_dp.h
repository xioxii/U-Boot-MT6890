/*
 * Copyright (c) 2019, ARM Limited and Contributors. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef __SECURE_DATA_PROTECTION_H__
#define __SECURE_DATA_PROTECTION_H__

#include <secure_control.h>

uint32_t sec_data_protect_init(uint64_t flag);

uint32_t sec_data_protect_final(void);

uint32_t sec_data_encrypt(uint64_t buffer_pa, uint64_t buffer_size,
            uint64_t data_size, uint64_t *out_size);

uint32_t sec_data_decrypt(uint64_t buffer_pa, uint64_t buffer_size,
            uint64_t data_size, uint64_t *out_size);

#endif /* __SECURE_DATA_PROTECTION_H__ */

