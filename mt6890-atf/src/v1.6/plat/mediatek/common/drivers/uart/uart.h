/*
 * Copyright (c) 2019, ARM Limited and Contributors. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef __UART_H__
#define __UART_H__

#include <stdint.h>

/* UART HW information */
#define DRV_SUPPORT_UART_PORTS	(6)	/*the UART PORTs driver can support */

/*used in Task or normal function*/
#define UART_RBR(_baseaddr)			(_baseaddr+0x0)      /* Read only */
#define UART_THR(_baseaddr)			(_baseaddr+0x0)      /* Write only */
#define UART_IER(_baseaddr)			(_baseaddr+0x4)      /* Read Write */
#define UART_IIR(_baseaddr)			(_baseaddr+0x8)      /* Read only */
#define UART_FCR(_baseaddr)			(_baseaddr+0x8)      /* Write only */
#define UART_LCR(_baseaddr)			(_baseaddr+0xc)
#define UART_MCR(_baseaddr)			(_baseaddr+0x10)
#define UART_LSR(_baseaddr)			(_baseaddr+0x14)
#define UART_MSR(_baseaddr)			(_baseaddr+0x18)
#define UART_SCR(_baseaddr)			(_baseaddr+0x1c)
#define UART_DLL(_baseaddr)			(_baseaddr+0x0)
#define UART_DLH(_baseaddr)			(_baseaddr+0x4)
#define UART_AUTOBAUD(_baseaddr)		(_baseaddr+0x20)
#define UART_HIGHSPEED(_baseaddr)		(_baseaddr+0x24)
#define UART_SAMPLE_COUNT(_baseaddr)		(_baseaddr+0x28)
#define UART_SAMPLE_POINT(_baseaddr)		(_baseaddr+0x2c)
#define UART_AUTOBAUD_REG(_baseaddr)		(_baseaddr+0x30)
#define UART_RATE_FIX_REG(_baseaddr)		(_baseaddr+0x34)
#define UART_AUTO_BAUDSAMPLE(_baseaddr)		(_baseaddr+0x38)
#define UART_GUARD(_baseaddr)			(_baseaddr+0x3c)
#define UART_ESCAPE_DAT(_baseaddr)		(_baseaddr+0x40)
#define UART_ESCAPE_EN(_baseaddr)		(_baseaddr+0x44)
#define UART_SLEEP_EN(_baseaddr)		(_baseaddr+0x48)
#define UART_DMA_EN(_baseaddr)			(_baseaddr+0x4c)
#define UART_RXTRI_AD(_baseaddr)		(_baseaddr+0x50)
#define UART_FRACDIV_L(_baseaddr)		(_baseaddr+0x54)
#define UART_FRACDIV_M(_baseaddr)		(_baseaddr+0x58)
#define UART_FCR_RD(_baseaddr)			(_baseaddr+0x5C)
#define UART_USB_RX_SEL(_baseaddr)		(_baseaddr+0xB0)
#define UART_SLEEP_REQ(_baseaddr)		(_baseaddr+0xB4)
#define UART_SLEEP_ACK(_baseaddr)		(_baseaddr+0xB8)
#define UART_SPM_SEL(_baseaddr)			(_baseaddr+0xBC)
#define UART_LCR_DLAB				(0x0080)
#define UART_EFR(_baseaddr)			(_baseaddr+0x8)      /* Only when LCR = 0xbf */
#define UART_XON1(_baseaddr)			(_baseaddr+0x10)     /* Only when LCR = 0xbf */
#define UART_XON2(_baseaddr)			(_baseaddr+0x14)     /* Only when LCR = 0xbf */
#define UART_XOFF1(_baseaddr)			(_baseaddr+0x18)     /* Only when LCR = 0xbf */
#define UART_XOFF2(_baseaddr)			(_baseaddr+0x1c)     /* Only when LCR = 0xbf */
#define UART_DLL_MAP(_baseaddr)			(_baseaddr+0x90)	 /* Only when FEATURE_SEL = 0x1 */
#define UART_DLH_MAP(_baseaddr)			(_baseaddr+0x94)	 /* Only when FEATURE_SEL = 0x1 */
#define UART_FEATURE_SEL(_baseaddr)     (_baseaddr+0x9C)

enum uart_port_ID {
	UART_PORT0 = 0,
	UART_PORT1,
	UART_PORT2,
	UART_PORT3,
	UART_PORT4,
	UART_PORT5,
};

struct mtk_uart_register {
	uint32_t dll;
	uint32_t dlh;
	uint32_t ier;
	uint32_t lcr;
	uint32_t mcr;
	uint32_t scr;
	uint32_t fcr;
	uint32_t lsr;
	uint32_t efr;
	uint32_t highspeed;
	uint32_t sample_count;
	uint32_t sample_point;
	uint32_t fracdiv_l;
	uint32_t fracdiv_m;
	uint32_t escape_en;
	uint32_t guard;
	uint32_t rx_sel;
};

struct mtk_uart {
	uint32_t base;
	struct mtk_uart_register registers;
};

extern void mtk_uart_restore(void);
extern void mtk_uart_save(void);
extern uint32_t mtk_uart_wakeup(void);
extern uint32_t mtk_uart_sleep(void);

#endif /* __UART_H__ */
