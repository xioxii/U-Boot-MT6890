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

#include <arch.h>
#include <debug.h>
#include <mmio.h>
#include <mtk_sip_svc.h>
#include <platform_def.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <mt_m4u.h>
#include <mt_m4u_platform.h>
#include <xlat_tables_v2.h>
#include <mtk_plat_common.h>
#include <platform.h>
#include <console.h>
#include <spinlock.h>


static int __m4u_print_active_port_sec(int port)
{
	uint64_t larb_base_pa = 0;
#ifdef MTK_M4U_DYNAMIC_MAPPING
	uintptr_t larb_base_va = 0;
	int ret = 0;
#endif

	int mmu_en, sec, domain;
	int larb, larb_port;
	int reg = 0;

	if (port >= M4U_PORT_NR) {
		INFO("%s invalid port:%d\n", __func__, port);
		return -2;
	}

	larb = iommu_port[port].larb_id;
	larb_port = iommu_port[port].larb_port;

	if (!smi_larb_base_addr[larb]) {
		INFO("%s fake larb:%d\n", __func__, larb);
		return 0;
	}
	larb_base_pa = smi_larb_base_addr[larb] + (uint64_t)SMI_LARB_SEC_CONx(larb_port);

	/*INFO("port:%d(%d-%d), pa:0x%llx====>\n", port, larb, larb_port, larb_base_pa);*/
#ifdef MTK_M4U_DYNAMIC_MAPPING
	/*
	 * check bl31_plat_setup.c of plat_mmap
	 * if plat_mmap has covered the smi larb base addr,
	 * then dynamic mmap will be failed of overlap
	 */

	larb_base_va = (uintptr_t)larb_base_pa;

	ret = mmap_add_dynamic_region((larb_base_pa & ~(PAGE_SIZE_MASK)),
		larb_base_va & ~(PAGE_SIZE_MASK),
		SMI_LARB_SZ, MT_DEVICE | MT_RW | MT_NS);
	if (ret) {
		INFO("%s dynamic mmap fail, ret = %d\n", __func__, ret);
		return -1;
	}

	INFO("m4u secure larb = %d pa = 0x%llx, va = 0x%lx\n", larb, smi_larb_base_addr[larb], larb_base_va);
#endif

	reg = mmio_read_32((unsigned int)larb_base_pa);
	mmu_en = reg &  F_SMI_SEC_MMU_EN(1);
	sec = reg & F_SMI_SEC_EN(1);
	domain = F_SMI_DOMN(reg);

	INFO("port:%s(%d-%d), regaddr:0x%llx, regval:0x%x, -- mmu:%s, status:%s, domain:%d)\n",
		iommu_port[port].name, larb, larb_port,
		larb_base_pa, reg,
		(mmu_en) ? "enable" : "disable",
		(sec) ? "sec" : "non-sec", domain);

#if MTK_M4U_DYNAMIC_MAPPING
	ret = mmap_remove_dynamic_region(larb_base_pa, SMI_LARB_SZ);
	if (ret)
		INFO("%s dynamic unmap fail, ret = %d\n", __func__, ret);
#endif
	return 0;

}

static int m4u_dump_secure_port_status(void)
{
	int i, ret = 0;

	for (i = 0; i < M4U_PORT_NR; i++) {
		ret = __m4u_print_active_port_sec(i);
		if (ret)
			break;
	}
	return ret;
}

static inline void m4u_clear_intr_sec(unsigned int m4u_base)
{
	unsigned int temp = mmio_read_32(m4u_base) | F_INT_CTL0_INT_CLR;

	mmio_write_32((m4u_base + REG_MMU_INT_CONTROL0), temp);
	INFO("m4u secure clear irq, ,m4u_base=0x%x\n", m4u_base);
}

static unsigned int m4u_get_secure_base_addr(unsigned int m4u_id)
{
	unsigned int m4u_base = 0;

	switch (m4u_id) {
	case 0:
		m4u_base = REG_IOMMU_SECURE_BANK_DISP;
		break;
	case 1:
		m4u_base = REG_IOMMU_SECURE_BANK_MDP;
		break;
	case 2:
		m4u_base = REG_IOMMU_SECURE_BANK_APU0;
		break;
	case 3:
		m4u_base = REG_IOMMU_SECURE_BANK_APU1;
		break;
	default:
		m4u_base = 0;
		INFO("err get secure base addr, invalid m4u index:%u\n", m4u_id);
		break;
	}

	return m4u_base;
}

static int __m4u_dump_bank_info(unsigned int m4u_id, unsigned int m4u_bank)
{
	unsigned int base;
	uint64_t tf_pa, fault_va0, fault_va1;
	unsigned int int_en, int_sta, regval, pgtable;
	unsigned int fault_id0, fault_id1;

	if (m4u_id >= M4U_IOMMU_NR)
		return -1;

	if (m4u_bank >= M4U_BANK_NR)
		return -2;

	INFO("======== iommu%d bank%d info dump ========\n", m4u_id, m4u_bank);

	base = iommu_bank_base_addr[m4u_id][m4u_bank];
	if (!base)
		return 0;

	pgtable = mmio_read_32(base + REG_MMU_PT_BASE_ADDR);
	int_en = mmio_read_32(base +
				REG_MMU_INT_MAIN_CONTROL);
	int_sta = mmio_read_32(base +
				REG_MMU_FAULT_ST1);
	regval = mmio_read_32(base +
				REG_MMU_TFRP_PADDR);
	tf_pa = (uint64_t)(regval & F_RP_PA_REG_BIT31_7) |
				(uint64_t)(regval & F_RP_PA_REG_BIT34_32) << 32;
	fault_id0 = mmio_read_32(base +
				REG_MMU_INT_ID(0));
	fault_id1 = mmio_read_32(base +
				REG_MMU_INT_ID(1));
	regval = mmio_read_32(base +
				REG_MMU_FAULT_STATUS(0));
	fault_va0 = (uint64_t)(regval & F_MMU_FAULT_VA_BIT31_12) |
				(uint64_t)(regval & F_MMU_FAULT_VA_BIT34_32) << 32;
	regval = mmio_read_32(base +
				REG_MMU_FAULT_STATUS(1));
	fault_va1 = (uint64_t)(regval & F_MMU_FAULT_VA_BIT31_12) |
				(uint64_t)(regval & F_MMU_FAULT_VA_BIT34_32) << 32;
	INFO("	base:0x%x,	int_en:0x%x,	int_sta:0x%x,	tf_pa:0x%llx, pgtable:0x%x\n",
		base, int_en, int_sta, tf_pa, pgtable);
	INFO("	[mmu0] id:0x%x,	va:0x%llx\n",
		fault_id0, fault_va0);
	INFO("	[mmu1] id:0x%x,	va:0x%llx\n",
		fault_id1, fault_va1);
	INFO("======== iommu:%d bank:%d more register dump =======\n", m4u_id, m4u_bank);
	INFO("	0x114=0x%x, 0x120=0x%x\n",
		mmio_read_32(base + 0x114), mmio_read_32(base + 0x120));
	INFO("	0x124=0x%x, 0x130=0x%x\n",
		mmio_read_32(base + 0x124), mmio_read_32(base + 0x130));
	INFO("	0x134=0x%x, 0x138=0x%x\n",
		mmio_read_32(base + 0x134), mmio_read_32(base + 0x138));
	INFO("	0x13c=0x%x, 0x140=0x%x\n",
		mmio_read_32(base + 0x13c), mmio_read_32(base + 0x140));
	INFO("	0x144=0x%x, 0x148=0x%x\n",
		mmio_read_32(base + 0x144), mmio_read_32(base + 0x148));
	INFO("	0x150=0x%x, 0x154=0x%x\n",
		mmio_read_32(base + 0x150), mmio_read_32(base + 0x154));
	INFO("====================================================\n");
	return 0;
}

/* val0: port id
 * val1: fault iova
 * val2: interrupt value
 */
static int32_t m4u_do_dump_secure_reg(unsigned int m4u_id, uint32_t *val0,
	uint32_t *val1, uint32_t *val2)
{
	int32_t ret = 0;
	int m4u_slave_id = 0;
	unsigned int regval, IntrSrc;
	int layer, write, m4u_port;
	uint64_t fault_mva, fault_pa;
	unsigned int m4u_base = 0;

	m4u_base = m4u_get_secure_base_addr(m4u_id);
	if (!m4u_base)
		return MTK_SIP_E_INVALID_PARAM;

	/* secure L2 interrupt */
	regval = mmio_read_32(m4u_base + REG_MMU_L2_FAULT_ST);

	INFO("m4u secure L2 interrupt m4u_base=0x%x, m4u_id=%u, sta=0x%x\n", m4u_base, m4u_id, regval);

	if (regval & F_MMU_L2_FAULT_TBW) {
		unsigned int temp, layer;
		uint64_t fault_va;

		temp = mmio_read_32(m4u_base + REG_MMU_TBWALK_FAULT_VA);
		layer = temp & F_MMU_TBWALK_FAULT_LAYER;
		fault_va = (uint64_t)(temp & F_MMU_TBWALK_FAULT_BIT31_12) |
			(uint64_t)(temp & F_MMU_TBWALK_FAULT_BIT33_32) << 32;
		INFO("m4u secure L2 table walk fault: mva=0x%llx, layer=%d, m4u_id=%u\n", fault_va, layer, m4u_id);
	}

	if (regval & F_MMU_L2_FAULT_INVLDT_DONE)
		INFO("m4u secure iommu%u_%d L2_INVALD_DONE int happens!!\n", m4u_id, 0);

	/* secure main interrupt */
	IntrSrc = mmio_read_32(m4u_base + REG_MMU_FAULT_ST1);
	INFO("m4u secure main interrupt happened: sta=0x%x, m4u_id=%u\n", IntrSrc, m4u_id);

	if (IntrSrc & F_INT_MMU_MAIN_MSK(0))
		m4u_slave_id = 0;
	else if (IntrSrc & F_INT_MMU_MAIN_MSK(1))
		m4u_slave_id = 1;
	else {
		INFO("m4u secure interrupt error: status = 0x%x\n", IntrSrc);
		m4u_clear_intr_sec(m4u_base);
		return -1;
	}

	/* read error info from registers */
	regval = mmio_read_32(m4u_base + REG_MMU_FAULT_STATUS(m4u_slave_id));
	layer = !!(regval & F_MMU_FAULT_VA_LAYER_BIT);
	write = !!(regval & F_MMU_FAULT_VA_WRITE_BIT);
	fault_mva = ((uint64_t)regval & F_MMU_FAULT_VA_BIT31_12) |
		((uint64_t)regval & F_MMU_FAULT_VA_BIT34_32) << 23;
	*val1 = regval;
	fault_pa = mmio_read_32(m4u_base + REG_MMU_INVLD_PA(m4u_slave_id));
	fault_pa |= ((uint64_t)regval & F_MMU_FAULT_PA_BIT34_32) << 26;
	regval = mmio_read_32(m4u_base + REG_MMU_INT_ID(m4u_slave_id));
	*val2 = regval; /* get fault ID */
	m4u_port = m4u_get_port_id(m4u_id, regval);
	INFO("m4u secure fault: fault_id=0x%x, port=%d\n", regval, m4u_port);

	if (IntrSrc & F_INT_MAIN_TF_ERR(m4u_slave_id)) {
		INFO(
			"m4u secure fault: m4u_id=%u, slave_id = %d, mva=0x%llx, pa=0x%llx, layer=%d, wr=%d, fault_id=0x%x\n",
				m4u_id,
				m4u_slave_id,
				fault_mva, fault_pa,
				layer, write, regval);

#if 0
		__m4u_print_active_port_sec(
				m4u_get_port_index(m4u_id, m4u_port));
#endif
		if (m4u_id < IOMMU_VPU_INDEX)
			INFO("m4u mm secure CRDISPATCH_KEY:M4U_%s translation fault: port=%s, mva=0x%llx, pa=0x%llx\n",
			 m4u_get_port_name(m4u_id, regval),
			m4u_get_port_name(m4u_id, regval),
			fault_mva, fault_pa);
		else if (m4u_id >= IOMMU_VPU_INDEX)
			INFO("m4u vpu secure CRDISPATCH_KEY:M4U_%s translation fault: port=%s, mva=0x%llx, pa=0x%llx\n",
			 m4u_get_vpu_port_name(regval),
			m4u_get_vpu_port_name(regval),
			fault_mva, fault_pa);

		*val0 = m4u_port;
	} else {
		*val0 = M4U_PORT_UNKNOWN;
	}
	if (IntrSrc & F_INT_MAIN_INVLD_PA(m4u_slave_id)) {
		if (!(IntrSrc & F_INT_MAIN_TF_ERR(m4u_slave_id)))
			INFO("m4u secure iommu%u_%d INVALID_PA_FAULT int happens!!\n", m4u_id, m4u_slave_id);
	}
	__m4u_dump_bank_info(m4u_id, 4);
	m4u_clear_intr_sec(m4u_base);

	INFO("m4u leave secure world, return tf_port:%d, iova=0x%x, int=0x%x, ret=%d\n",
	     *val0, *val1, *val2, ret);

	return ret;
}

static int m4u_security_debug_switch(unsigned int m4u_id, bool enable)
{
	uint32_t regval, result;
	unsigned int base;

	if (m4u_id >= M4U_IOMMU_NR)
		return -1;

	base = m4u_secure_debug_base[m4u_id];
	if (!base)
		return -2;

	/* enabel MM and VPU security debug */
	regval = mmio_read_32(base);
	if (enable)
		regval |= F_IOMMU_SECURITY_DEBUG;
	else
		regval &= ~F_IOMMU_SECURITY_DEBUG;
	mmio_write_32(base, regval);
	result = mmio_read_32(base);
	INFO("m4u switch on:%d security debug of 0x%x\n",
		enable, result);

	if (result != regval)
		return -3;

	return 0;
}

static int __m4u_config_bank_int(unsigned int m4u_id, unsigned int m4u_bank, bool enable)
{
	unsigned int base;
	unsigned int temp = 0, result, mask;

	if (m4u_id >= M4U_IOMMU_NR ||
	    m4u_bank >= M4U_BANK_NR)
		return -1;

	/*enable tf for project and secure world */
	base = iommu_bank_base_addr[m4u_id][m4u_bank];
	if (!base)
		return -2;

	mask = F_INT_MAIN_INVLD_PA(0) | F_INT_MAIN_INVLD_PA(1) |
		F_INT_MAIN_TF_ERR(0) | F_INT_MAIN_TF_ERR(1);
	temp = enable ?  mask : 0;

	mmio_write_32(base + REG_MMU_INT_MAIN_CONTROL, temp);
	result = mmio_read_32(base + REG_MMU_INT_MAIN_CONTROL) & mask;
	INFO("%s bank TF: iommu%d, bank%d, expect:0x%x, readback:0x%x\n",
		enable ? "enable" : "disable",
		m4u_id, m4u_bank, temp, result);

	if (temp != result)
		return -4;

	return 0;
}

static int m4u_config_bank_int(unsigned int m4u_id, unsigned int m4u_bank, bool enable)
{
	int i, ret = 0;

	if (m4u_id >= M4U_IOMMU_NR ||
	    m4u_bank > M4U_BANK_NR)
		return -1;

	if (m4u_bank == M4U_BANK_NR) {
		for (i = 1; i < M4U_BANK_NR; i++) {
			ret = __m4u_config_bank_int(m4u_id, i, enable);
			if (ret)
				break;
		}
	} else {
		ret = __m4u_config_bank_int(m4u_id, m4u_bank, enable);
	}
	return ret;
}

static int m4u_dump_bank_info(unsigned int m4u_id, unsigned int m4u_bank)
{
	int i;
	unsigned int base_secdbg, base_domain;

	if (m4u_id >= M4U_IOMMU_NR)
		return -1;

	base_secdbg = m4u_secure_debug_base[m4u_id];
	base_domain = m4u_secure_domain_base[m4u_id];
	if (!base_secdbg || !base_domain)
		return -2;

	INFO("m4u dump secure debug status:0x%x, bank domain config:0x%x\n",
		mmio_read_32(base_secdbg),
		mmio_read_32(base_domain));

	if (m4u_bank == M4U_BANK_NR) {
		for (i = 1; i < M4U_BANK_NR; i++)
			__m4u_dump_bank_info(m4u_id, i);
	} else {
		__m4u_dump_bank_info(m4u_id, m4u_bank);
	}

	return 0;
}

static int __m4u_config_bank_domain(unsigned int m4u_id, unsigned int m4u_bank)
{
	unsigned int regval;
	unsigned int base;

	if (m4u_id >= M4U_IOMMU_NR)
		return -1;

	base = m4u_secure_domain_base[m4u_id];
	if (!base)
		return -2;

	regval = mmio_read_32(base);
	regval &= ~F_IOMMU_SECURITY_DOMAIN(m4u_bank);
	regval |= IOMMU_SECURITY_DOMAIN_VALUE &
		   F_IOMMU_SECURITY_DOMAIN(m4u_bank);
	mmio_write_32((base), regval);

	INFO("m4u config iommu%d bank%d domain 0x%x\n",
		m4u_id, m4u_bank,
		mmio_read_32(base));
	return 0;
}

static int m4u_config_bank_domain(unsigned int m4u_id, unsigned int m4u_bank)
{
	unsigned int i;
	int ret = 0;

	if (m4u_bank == M4U_BANK_NR) {
		for (i = 1; i < M4U_BANK_NR - 1; i++) {
			ret = __m4u_config_bank_domain(m4u_id, i);
			if (ret)
				break;
		}
	} else {
		ret = __m4u_config_bank_domain(m4u_id, m4u_bank);
	}

	return ret;
}

static int backup_status[M4U_IOMMU_NR][M4U_BANK_NR] = {
	{0, 0, 0, 0, 0},
	{0, 0, 0, 0, 0},
};

static int __m4u_security_backup(unsigned int m4u_id, unsigned int m4u_bank)
{
	unsigned int base;

	if (m4u_id >= M4U_IOMMU_NR)
		return -1;

	if (m4u_bank >= M4U_BANK_NR)
		return -2;

	base = iommu_bank_base_addr[m4u_id][m4u_bank];
	if (!base)
		return 0;

	m4u_bank_backup[m4u_id][m4u_bank].int_control0 =
		mmio_read_32(base + REG_MMU_INT_CONTROL0);
	m4u_bank_backup[m4u_id][m4u_bank].int_main_control =
		mmio_read_32(base + REG_MMU_INT_MAIN_CONTROL);
	m4u_bank_backup[m4u_id][m4u_bank].pt_base =
		mmio_read_32(base + REG_MMU_PT_BASE_ADDR);
	m4u_bank_backup[m4u_id][m4u_bank].trap_paddr =
		mmio_read_32(base + REG_MMU_TFRP_PADDR);
	backup_status[m4u_id][m4u_bank] = 1;

	return 0;
}

static int m4u_security_backup(unsigned int m4u_id, unsigned int m4u_bank)
{
	unsigned int i;
	int ret = 0;

	if (m4u_bank == M4U_BANK_NR) {
		for (i = 1; i < M4U_BANK_NR; i++) {
			ret = __m4u_security_backup(m4u_id, i);
			if (ret)
				break;
		}
	} else {
		ret = __m4u_security_backup(m4u_id, m4u_bank);
	}

	return ret;
}

static int __m4u_security_restore(unsigned int m4u_id, unsigned int m4u_bank)
{
	unsigned int base;

	if (m4u_id >= M4U_IOMMU_NR)
		return -1;

	if (m4u_bank >= M4U_BANK_NR)
		return -2;

	base = iommu_bank_base_addr[m4u_id][m4u_bank];
	if (!base)
		return 0;

	if (!backup_status[m4u_id][m4u_bank])
		return -3;

	mmio_write_32(base + REG_MMU_INT_CONTROL0,
		m4u_bank_backup[m4u_id][m4u_bank].int_control0);
	mmio_write_32(base + REG_MMU_INT_MAIN_CONTROL,
		m4u_bank_backup[m4u_id][m4u_bank].int_main_control);
	mmio_write_32(base + REG_MMU_PT_BASE_ADDR,
		m4u_bank_backup[m4u_id][m4u_bank].pt_base);
	mmio_write_32(base + REG_MMU_TFRP_PADDR,
		m4u_bank_backup[m4u_id][m4u_bank].trap_paddr);

	return 0;
}

static int m4u_security_restore(unsigned int m4u_id, unsigned int m4u_bank)
{
	unsigned int i;
	int ret = 0;

	if (m4u_bank == M4U_BANK_NR) {
		for (i = 1; i < M4U_BANK_NR; i++) {
			ret = __m4u_security_restore(m4u_id, i);
			if (ret)
				break;
		}
	} else {
		ret = __m4u_security_restore(m4u_id, m4u_bank);
	}
	return ret;
}

int32_t m4u_secure_handler(uint64_t cmd, uint32_t *val0,
	uint32_t *val1, uint32_t *val2)
{
	int32_t ret = 0;
	unsigned int m4u_id, m4u_cmd, m4u_bank;

	if (val0 == NULL ||
	    val1 == NULL ||
	    val2 == NULL)
		return MTK_SIP_E_INVALID_PARAM;

	m4u_id = (unsigned int)(cmd & IOMMU_ATF_INDEX_MASK);
	m4u_bank = (unsigned int)(cmd & IOMMU_ATF_BANK_MASK) >> 4;
	m4u_cmd = (unsigned int)(cmd & IOMMU_ATF_CMD_MASK) >> 8;
	if (m4u_id >= M4U_IOMMU_NR ||
	    m4u_bank > M4U_BANK_NR ||
	    m4u_cmd >= IOMMU_ATF_CMD_COUNT) {
		INFO("m4u_secure_handler, invalid  cmd=%d, m4u=%d, bank=%d\n",
			m4u_cmd, m4u_id, m4u_bank);
		return MTK_SIP_E_INVALID_PARAM;
	}

	switch (m4u_cmd) {
	case IOMMU_ATF_DUMP_SECURE_REG:
		INFO("======== (%u) iommu:%d dump secure registers ========\n",
		     m4u_cmd, m4u_id);
		ret = m4u_do_dump_secure_reg(m4u_id, val0, val1, val2);
		break;
	case IOMMU_ATF_SECURITY_DEBUG_ENABLE:
		INFO("======== (%u) iommu:%d enable security_debug ========\n",
		     m4u_cmd, m4u_id);
		ret = m4u_security_debug_switch(m4u_id, 1);
		break;
	case IOMMU_ATF_SECURITY_DEBUG_DISABLE:
		INFO("======== (%u) iommu:%d disable security_debug ========\n",
		     m4u_cmd, m4u_id);
		ret = m4u_security_debug_switch(m4u_id, 0);
		break;
	case IOMMU_ATF_BANK_ENABLE_TF:
		INFO("======== (%u) iommu:%d enable bank TF ========\n",
		     m4u_cmd, m4u_id);
		ret = m4u_config_bank_int(m4u_id, m4u_bank, 1);
		break;
	case IOMMU_ATF_BANK_DISABLE_TF:
		INFO("======== (%u) iommu:%d disable bank TF ========\n",
		     m4u_cmd, m4u_id);
		ret = m4u_config_bank_int(m4u_id, m4u_bank, 0);
		break;
	case IOMMU_ATF_BANK_DUMP_INFO:
		INFO("======== (%u) iommu:%d dump bank info =======\n",
		     m4u_cmd, m4u_id);
		ret = m4u_dump_bank_info(m4u_id, m4u_bank);
		break;
	case IOMMU_ATF_SECURITY_BACKUP:
#if 0
		INFO("======== (%u) iommu:%d security register backup ========\n",
		     m4u_cmd, m4u_id);
#endif
		ret = m4u_security_backup(m4u_id, m4u_bank);
		break;
	case IOMMU_ATF_SECURITY_RESTORE:
#if 0
		INFO("======== (%u) iommu:%d security register restore ========\n",
		     m4u_cmd, m4u_id);
#endif
		ret = m4u_security_restore(m4u_id, m4u_bank);
		break;
	case IOMMU_ATF_BANK_DOMAIN_CONFIG:
		INFO("======== (%u) iommu:%d config secure domain of bank ========\n",
		     m4u_cmd, m4u_id);
		ret = m4u_config_bank_domain(m4u_id, m4u_bank);
		break;
	case IOMMU_ATF_DUMP_SECURE_PORT_CONFIG:
		INFO("======== (%u) iommu:%d dump the secure port config ========\n",
		     m4u_cmd, m4u_id);
		ret = m4u_dump_secure_port_status();
		break;
	default:
		INFO("err m4u handling, invalid m4u cmd:%lld\n", cmd);
		ret = MTK_SIP_E_INVALID_PARAM;
		break;
	}

	if (ret)
		INFO("err m4u handling of command:%lld\n", cmd);
	return ret;
}

