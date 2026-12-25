/*
 * Copyright (c) 2019, ARM Limited and Contributors. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <debug.h>
#include <sec_reg.h>
#include <secure_status.h>
#include <sej.h>

/* Flag of query status */
#define SECDP_STATUS_SBC_EN             0x00001000
#define SECDP_STATUS_JTAG_EN            0x00002000

/* ERROR Status Value */
#define ERROR_STATUS_VALUE              -1

uint32_t query_sbc_internal(uint32_t *status) {

    *status = secreg_sbc_enabled();
    return ERR_OK;
}

uint32_t query_jtag_internal(uint32_t *status) {
    *status = sej_query_jtag();
    return ERR_OK;
}

uint32_t sec_query_status(uint64_t flag, uint64_t *status)
{
    uint32_t rc = ERR_OK;
    uint32_t stat = ERROR_STATUS_VALUE;
    uint32_t cmd = (uint32_t)flag;

    switch(cmd) {
    case SECDP_STATUS_SBC_EN:
        rc = query_sbc_internal(&stat);
        break;
    case SECDP_STATUS_JTAG_EN:
        rc = query_jtag_internal(&stat);
        break;
    default:
        return ERR_SECDP_INVALID_STATUS;
    }

    if(rc)
        return rc;

    /* Limit value in 32 bits */
    *status = stat & 0xFFFFFFFF;
    return ERR_OK;
}