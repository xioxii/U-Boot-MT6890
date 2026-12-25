/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Configuration for the MediaTek MT6890 Telstra 5G Modem 2 board.
 */

#ifndef __MT6890_H
#define __MT6890_H

#include <linux/sizes.h>

/* DRAM starts at 0x40000000 and has 2 GiB. */
#define CFG_SYS_SDRAM_BASE		0x40000000

/*
 * The verified system counter runs at 13 MHz and BL31 programs CNTFRQ_EL0
 * to SYS_COUNTER_FREQ_IN_TICKS (13000000). Use the same verified rate for
 * U-Boot's ARM generic timer so timer setup does not depend on CP15 state.
 */
#define CFG_SYS_HZ_CLOCK		13000000

#endif /* __MT6890_H */
