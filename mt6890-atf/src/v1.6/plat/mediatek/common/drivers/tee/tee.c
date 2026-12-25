/*
 * Copyright (c) 2019, ARM Limited and Contributors. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <console.h>
#include <debug.h>
#include <platform_def.h>
#include <mtk_gic_v3_main.h>
#include <mtk_plat_common.h>
#include <tee.h>

#define TEE_LOG_BUF_MAX	(255)

static char tee_log_buffer[TEE_LOG_BUF_MAX + 1];
static uint32_t log_buf_index;

static void tee_log_flush(const char *buf)
{
	struct atf_arg_t *teearg = &gteearg;

	console_init(teearg->atf_log_port, UART_CLOCK, UART_BAUDRATE);
	INFO("[TEE] %s", buf);
	console_uninit();
}

static void tee_log_buffer_reset(void)
{
	log_buf_index = 0;
	memset(tee_log_buffer, 0, sizeof(tee_log_buffer));
}

uint32_t sip_tee_print_char(char c)
{
	/* Queue character to log buffer */
	tee_log_buffer[log_buf_index++] = c;

	/* Flush check */
	if (c == '\n') {
		tee_log_flush(tee_log_buffer);
		tee_log_buffer_reset();

	} else if (log_buf_index >= TEE_LOG_BUF_MAX) {
		tee_log_buffer[TEE_LOG_BUF_MAX] = '\n';
		tee_log_flush(tee_log_buffer);
		tee_log_buffer_reset();
	}

	return log_buf_index;
}

void sip_tee_set_pending(void)
{
	gicd_set_ispendr(BASE_GICD_BASE, TEE_SANITY_IRQ_BIT_ID);
}

