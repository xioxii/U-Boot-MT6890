/*
 * Copyright (c) 2020, ARM Limited and Contributors. All rights reserved.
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
#include <arch_helpers.h>
#include <debug.h>
#include <mmio.h>
#include <platform_def.h>
#include <assert.h>
#include <mtk_plat_common.h>
#include <mt_sspm.h>

void memcpy_from_sspm(uint32_t trg, uint32_t src, int size)
{
	int i;
	uint32_t *t = (uint32_t*)(uintptr_t)trg;
	uint32_t s = src;

	for (i = 0; i < ((size + 3) >> 2); i++) {
		*t = mmio_read_32(s);
		t =  t+1;
		s =  s+4;
	}
}

void mtk_sspm_dump_reg(void)
{
	uint32_t sspm_loader_addr = 0;
	uint32_t sspm_data_start = 0;
	uint32_t sspm_data_end = 0;
	uint32_t sspm_randump_ofs = 0;
	uint32_t sspm_randump_size = 0;
	int ret_val = 0;

	/* read sspm register */
	sspm_loader_addr = mmio_read_32(SSPM_GPMEM0);
	//sspm_data_start = SSPM_SRAM_BASE + mmio_read_32(SSPM_GPMEM18);
	sspm_data_start = SSPM_SRAM_BASE;
	sspm_data_end = SSPM_SRAM_BASE + mmio_read_32(SSPM_GPMEM19);
	sspm_randump_ofs = mmio_read_32(SSPM_GPMEM2);
	INFO("[SSPM]loader_addr=0x%x\n", sspm_loader_addr);
	INFO("[SSPM]data_start=0x%x\n", sspm_data_start);
	INFO("[SSPM]data_end=0x%x\n", sspm_data_end);
	INFO("[SSPM]randump_ofs=0x%x\n", sspm_randump_ofs);

	ret_val = mmap_add_dynamic_region(sspm_loader_addr, /* PA */
				sspm_loader_addr, /* VA */
				SSPM_IMAGE_RANGE, /* size */
				MT_SECURE | MT_RW | MT_EXECUTE_NEVER); /* attrs */

	if (ret_val) {
		ERROR("[%s] dynammic mmap fail, ret=%d\n", __func__, ret_val);
		assert(!ret_val);
	}

	sspm_randump_size = sspm_data_end-sspm_data_start;
	if (sspm_randump_size >= SSPM_IMAGE_RANGE)
		sspm_randump_size = SSPM_IMAGE_RANGE;

	INFO("[SSPM]dump size=0x%x\n", sspm_randump_size);
	/* dump sspm data */
	memcpy_from_sspm( (sspm_loader_addr+sspm_randump_ofs), sspm_data_start, sspm_randump_size);

	mmap_remove_dynamic_region(sspm_loader_addr,
		SSPM_IMAGE_RANGE);
}
