/*
 * Copyright (c) 2013-2015, ARM Limited and Contributors. All rights reserved.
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

#include <mmio.h>
#include <bakery_lock.h>
#include <plat_dcm.h>
#include <platform.h>
#include <platform_def.h>
#include <console.h>
#include <debug.h>
#include <crypto_hw.h>
#include <mtk_plat_common.h>

/*#define DCM_DEBUG*/

uint64_t plat_dcm_mcsi_a_addr;
uint32_t plat_dcm_mcsi_a_val;
int plat_dcm_init_type;
int plat_dcm_initiated;

DEFINE_BAKERY_LOCK(dcm_lock);

void dcm_lock_init(void)
{
	/*bakery_lock_init(&dcm_lock);*/
}

void dcm_lock_get(void)
{
	/*bakery_lock_get(&dcm_lock);*/
}

void dcm_lock_release(void)
{
	/*bakery_lock_release(&dcm_lock);*/
}


void plat_dcm_mcsi_a_backup(void)
{
}

void plat_dcm_mcsi_a_restore(void)
{
}

void plat_dcm_rgu_enable(void)
{
}

void plat_dcm_dump_big_core(void)
{
#ifdef DCM_DEBUG
	console_init(gteearg.atf_log_port, UART_CLOCK, UART_BAUDRATE);
	ERROR("%s: CPU4_STALL_DCM_CONF=0x%x\n", __func__, mmio_read_32(CPU4_STALL_DCM_CONF));
	ERROR("%s: CPU5_STALL_DCM_CONF=0x%x\n", __func__, mmio_read_32(CPU5_STALL_DCM_CONF));
	ERROR("%s: CPU6_STALL_DCM_CONF=0x%x\n", __func__, mmio_read_32(CPU6_STALL_DCM_CONF));
	ERROR("%s: CPU7_STALL_DCM_CONF=0x%x\n", __func__, mmio_read_32(CPU7_STALL_DCM_CONF));
	console_uninit();
#endif
}

void plat_dcm_big_core_disable(void)
{
	if (!(plat_dcm_init_type & BIG_CORE_DCM_TYPE)) {
		plat_dcm_dump_big_core();
		dcm_lock_get();
		mmio_write_32(CPU4_STALL_DCM_CONF,
	      mmio_read_32(CPU4_STALL_DCM_CONF) & ~STALL_DCM_EN_MASK);
		mmio_write_32(CPU5_STALL_DCM_CONF,
	      mmio_read_32(CPU5_STALL_DCM_CONF) & ~STALL_DCM_EN_MASK);
		mmio_write_32(CPU6_STALL_DCM_CONF,
	      mmio_read_32(CPU6_STALL_DCM_CONF) & ~STALL_DCM_EN_MASK);
		mmio_write_32(CPU7_STALL_DCM_CONF,
	      mmio_read_32(CPU7_STALL_DCM_CONF) & ~STALL_DCM_EN_MASK);
		dcm_lock_release();
		plat_dcm_dump_big_core();
	}
}

void plat_dcm_big_core_enable(void)
{

	if (plat_dcm_init_type & BIG_CORE_DCM_TYPE) {
		plat_dcm_dump_big_core();
		dcm_lock_get();
		mmio_write_32(CPU4_STALL_DCM_CONF,
	      (mmio_read_32(CPU4_STALL_DCM_CONF) & ~STALL_DCM_EN_MASK)
	      | STALL_DCM_EN_ON);
		mmio_write_32(CPU5_STALL_DCM_CONF,
	      (mmio_read_32(CPU5_STALL_DCM_CONF) & ~STALL_DCM_EN_MASK)
	      | STALL_DCM_EN_ON);
		mmio_write_32(CPU6_STALL_DCM_CONF,
	      (mmio_read_32(CPU6_STALL_DCM_CONF) & ~STALL_DCM_EN_MASK)
	      | STALL_DCM_EN_ON);
		mmio_write_32(CPU7_STALL_DCM_CONF,
	      (mmio_read_32(CPU7_STALL_DCM_CONF) & ~STALL_DCM_EN_MASK)
	      | STALL_DCM_EN_ON);
		dcm_lock_release();
		plat_dcm_dump_big_core();
	}
}

void plat_dcm_msg_handler_lk(uint64_t x1)
{
	plat_dcm_init_type = x1 & ALL_DCM_TYPE;
#ifdef DCM_DEBUG
	console_init(gteearg.atf_log_port, UART_CLOCK, UART_BAUDRATE);
	ERROR("%s: lk plat_dcm_init_type=0x%x\n", __func__, plat_dcm_init_type);
	console_uninit();
#endif
	if (plat_dcm_init_type & BIG_CORE_DCM_TYPE)
		plat_dcm_big_core_enable();
}

void plat_dcm_msg_handler(uint64_t x1)
{
	plat_dcm_init_type = x1 & ALL_DCM_TYPE;
#ifdef DCM_DEBUG
	console_init(gteearg.atf_log_port, UART_CLOCK, UART_BAUDRATE);
	ERROR("%s: plat_dcm_init_type=0x%x\n", __func__, plat_dcm_init_type);
	console_uninit();
#endif
	if (!(plat_dcm_init_type & BIG_CORE_DCM_TYPE))
		plat_dcm_big_core_disable();
}

void plat_dcm_init(void)
{
#ifdef DCM_DEBUG
	console_init(gteearg.atf_log_port, UART_CLOCK, UART_BAUDRATE);
	ERROR("%s\n", __func__);
	console_uninit();
#endif
	dcm_lock_init();
}

