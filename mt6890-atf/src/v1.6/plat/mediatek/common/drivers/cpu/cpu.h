/**
* @file    mtk_koro.h
* @brief   Driver header for embedded transient control
*/

#ifndef _MTK_KORO_
#define _MTK_KORO_

#ifndef __ASSEMBLY__
#include <debug.h>
#include <mmio.h>
#endif
#include <platform_def.h>

/* cpu case index */
#define KORO_DISABLE 0x1

/* #define ARRAY_SIZE(arr)    (sizeof(arr) / sizeof((arr)[0])) */
#define KORO_CPC_FLOW_CTRL_CFG       0x0C53A814

extern unsigned int mcusys_cpu(unsigned int x1, unsigned int x2, unsigned int x3, unsigned int x4);

#endif
