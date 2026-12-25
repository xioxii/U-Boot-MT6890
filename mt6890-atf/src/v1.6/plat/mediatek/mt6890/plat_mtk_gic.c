/*
 * Copyright (c) 2016, ARM Limited and Contributors. All rights reserved.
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
#include <bl_common.h>
#include <bl31_fiq_handler.h>
#include <fiq_smp_call.h>
#include <debug.h>
#include <gicv3.h>
#include <mtk_aee_debug.h>
#include <mtk_rgu.h>
#include <platform.h>
#include <platform_def.h>
#include <mtk_gic_v3_main.h>
#include <pccif.h>

static void enable_irq_latency_reduction(void)
{
	mmio_write_32(GIC_ACAO_CTL0, mmio_read_32(GIC_ACAO_CTL0) | (1 << 6));
}

void gic_setup(void)
{
	unsigned int gicd_base = 0;
	int	i;

	/* Init cpu logic map to avoid unnecessary SGI interrupt
	 * to cpu0 if WDT happens before cpu1~cpu7 on
	 */
	for (i = 0 ; i < sizeof(cpu_logical_map)/sizeof(uint64_t); i++)
		cpu_logical_map[i] = CPU_LOGIC_MAP_RESET_VAL;

	gicd_base = MT_GIC_BASE; /* get_plat_config()->gicd_base; */
	gic_distif_init(gicd_base);
	gic600_rdistif_init();
	gic_cpuif_init();
	/* Register WDT handler */
	/*
	 * The RGU interrupt polarity would be transformed to the way that GIC can recognize
	 * (INT_LEVEL_HIGH/INT_EDGE_RISING) after MT6885
	 */
	if (plat_rgu_irq_lvl())
		request_fiq(WDT_IRQ_BIT_ID, aee_wdt_dump_all_core, INT_LEVEL_HIGH, INTR_GROUP0, NULL);
	else
		request_fiq(WDT_IRQ_BIT_ID, aee_wdt_dump_all_core, INT_EDGE_RISING, INTR_GROUP0, NULL);
	request_fiq(PCCIF1_IRQ0_BIT_ID, ccif_irq0_handler, INT_LEVEL_LOW, INTR_GROUP0, NULL);
	request_fiq(PCCIF1_IRQ1_BIT_ID, ccif_irq1_handler, INT_LEVEL_LOW, INTR_GROUP0, NULL);

	enable_irq_latency_reduction();
}
