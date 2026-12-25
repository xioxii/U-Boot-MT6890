/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Copyright (C) 2026 MediaTek MT6890 U-Boot port
 *
 * MT6890 early CPU setup. The preloader/ATF has already initialized DRAM,
 * clocks, pinmux and the UART, so only the ARMv7 SMP bit needs to be set
 * before the generic start-up code runs.
 */

#include <linux/linkage.h>

ENTRY(lowlevel_init)
	/* enable SMP bit in CP15 ACTLR */
	mrc	p15, 0, r0, c1, c0, 1
	orr	r0, r0, #0x40
	mcr	p15, 0, r0, c1, c0, 1
	mov	pc, lr
ENDPROC(lowlevel_init)
