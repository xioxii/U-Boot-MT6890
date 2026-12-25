/*
 * Copyright (c) 2017, ARM Limited and Contributors. All rights reserved.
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
#include <mtk_macro_helper.h>

#define CLUSTERACPSID_EL1	S3_0_C15_C4_1
#define CLUSTERSTASHSID_EL1	S3_0_C15_C4_2
#define CLUSTERPARTCR_EL1	S3_0_C15_C4_3

#define read_sysreg(r) ({					\
	unsigned long long __val;				\
	asm volatile("mrs %0, " __stringify(r) : "=r" (__val));	\
	__val;							\
})

#define write_sysreg(v, r) do {				\
	unsigned long long __val = (unsigned long long)(v);	\
	asm volatile("msr " __stringify(r) ", %x0"		\
		     : : "rZ" (__val));				\
} while (0)

static inline unsigned int __dsu_l3c_read_partcr(void)
{
	return read_sysreg(CLUSTERPARTCR_EL1);
}

static inline void __dsu_l3c_write_partcr(unsigned int val)
{
	write_sysreg(val, CLUSTERPARTCR_EL1);
	isb();
}

static inline unsigned int __dsu_l3c_read_acpsid(void)
{
	return read_sysreg(CLUSTERACPSID_EL1);
}

static inline void __dsu_l3c_write_acpsid(unsigned int val)
{
	write_sysreg(val, CLUSTERACPSID_EL1);
	isb();
}

static inline unsigned int __dsu_l3c_read_stashsid(void)
{
	return read_sysreg(CLUSTERSTASHSID_EL1);
}

static inline void __dsu_l3c_write_stashsid(unsigned int val)
{
	write_sysreg(val, CLUSTERSTASHSID_EL1);
	isb();
}

static unsigned int cluster_part_cr;
static unsigned int cluster_acp_sid;
static unsigned int cluster_stash_sid;

void l3c_part_backup(void)
{
	cluster_part_cr = __dsu_l3c_read_partcr();
	cluster_acp_sid = __dsu_l3c_read_acpsid();
	cluster_stash_sid = __dsu_l3c_read_stashsid();
}

void l3c_part_restore(void)
{
	__dsu_l3c_write_partcr(cluster_part_cr);
	__dsu_l3c_write_acpsid(cluster_acp_sid);
	__dsu_l3c_write_stashsid(cluster_stash_sid);
}

