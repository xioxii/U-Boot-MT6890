/*
 * Copyright (c) 2019, ARM Limited and Contributors. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <debug.h>
#include <secure_control.h>
#include <secure_dp.h>
#include <secure_status.h>

/* Mask of data */
#define MASK_ACTION                     0xFF000000

/* Commands of SMC Call */
#define ACTION_PROCESS_INIT             0x01000000
#define ACTION_PROCESS_ENCRYPT          0x02000000
#define ACTION_PROCESS_DECRYPT          0x03000000
#define ACTION_PROCESS_FINAL            0x04000000
#define ACTION_PROCESS_QUERY_STATUS     0x10000000

/* Get action from command */
#define ACTION_OF(cmd)  ((cmd) & MASK_ACTION)

uint32_t sec_dispatch(uint64_t x1, uint64_t x2,
                    uint64_t x3, uint64_t x4,
                    uint64_t *x6)
{
    uint32_t rc = 0;

    switch(ACTION_OF(x1)) {
        case ACTION_PROCESS_INIT:
            rc = sec_data_protect_init(x1);
            break;
        case ACTION_PROCESS_FINAL:
            rc = sec_data_protect_final();
            break;
        case ACTION_PROCESS_ENCRYPT:
            rc = sec_data_encrypt(x2, x3, x4, x6);
            break;
        case ACTION_PROCESS_DECRYPT:
            rc = sec_data_decrypt(x2, x3, x4, x6);
            break;
        case ACTION_PROCESS_QUERY_STATUS:
            rc = sec_query_status(x2, x6);
            break;
        default:
            rc = ERR_SECDP_INVALID_ACTION;
    }

    return rc;
}
