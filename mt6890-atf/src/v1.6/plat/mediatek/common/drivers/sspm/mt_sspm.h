/*
 * Copyright (c) 2015, ARM Limited and Contributors. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 *
 * Redistributions of source code must retain the above copyright notice, this
 * list of conditions and the following disclaimer.
 *
 * Redistributions in binary form must reproduce the above copyright notice,
 * this list of conditions and the following disclaimer in the documentation
 * and/or other materials provided with the distribution.
 *
 * Neither the name of ARM nor the names of its contributors may be used
 * to endorse or promote products derived from this software without specific
 * prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
 * ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE
 * LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
 * POSSIBILITY OF SUCH DAMAGE.
 */

#ifndef __MT_SSPM_H__
#define __MT_SSPM_H__

#include <platform_def.h>

#define SSPM_GPR0            (SSPM_REG_BASE + 0x20)
#define SSPM_GPR1            (SSPM_REG_BASE + 0x24)
#define SSPM_GPR2            (SSPM_REG_BASE + 0x28)
#define SSPM_GPMEM0          (SSPM_SRAM_BASE + 0x17C00) //PLT_LOADER_INFO
#define SSPM_GPMEM1          (SSPM_SRAM_BASE + 0x17C04) //0: normal boot other: abnormal boot
#define SSPM_GPMEM2          (SSPM_SRAM_BASE + 0x17C08) //PLT_RD_OFS
#define SSPM_GPMEM18         (SSPM_SRAM_BASE + 0x17C48) //DATA_IMAGE_START
#define SSPM_GPMEM19         (SSPM_SRAM_BASE + 0x17C4C) //DM_END

#define SSPM_IMAGE_RANGE    (0x00100000) /*1MB*/

void mtk_sspm_dump_reg(void);

#endif /* __MT_SSPM_H__ */
