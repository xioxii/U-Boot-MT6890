/*
 * Copyright (c) 2019, ARM Limited and Contributors. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef __CCCI_MD_CLOCK_REQUEST_H__
#define __CCCI_MD_CLOCK_REQUEST_H__

enum CCCI_MD_CLOCK_REQ_ID {
	MD_REG_AP_MDSRC_REQ = 0,
	MD_REG_AP_MDSRC_ACK,
	MD_REG_AP_MDSRC_SETTLE,
};

extern uint64_t ccci_md_clock_request(uint64_t reg_id, uint64_t value);
#endif  /* __CCCI_MD_CLOCK_REQUEST_H__ */
