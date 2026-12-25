/*
 * Copyright (c) 2016-2018, ARM Limited and Contributors. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */
#ifndef _UART_H_
#define _UART_H_
void mtk_uart_init(uintptr_t uart_port,
		unsigned int uart_clk, unsigned int baud_rate);
#endif /* _UART_H_ */
