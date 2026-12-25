/*
 * Copyright (c) since 2019, ARM Limited and Contributors. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */


/* common headers */
#include <arch_helpers.h>
#include <assert.h>
#include <debug.h>
#include <mmio.h>
#include <psci.h>
#include <errno.h>
#include <platform.h>
#include <bl31.h>

/* mediatek platform specific headers */
#include <platform_def.h>
#include <scu.h>
#include <mtk_plat_common.h>
#include <mt_spm.h>
#include <mtspmc.h>
#include <power_tracer.h>
#include <plat_debug.h>
#include <plat_pm.h>
#include <plat_private.h>
#include <plat_dcm.h>
#include <pmic.h>
#include <log.h>
#include <mtk_plat_gpio.h>
#include <mtk_gic_v3_main.h>
#include <mt_ildo_atf.h>
#include <mtk_cm_mgr.h>
#include <mtk_rgu.h>
#include <mtk_brisket.h>
#include <mtk_credit_didt.h>
#include <plat_mtk_lpm.h>
#include <l3c_part.h>

#if USE_COHERENT_MEM
#define __coherent  __section("tzfw_coherent_mem")
#else
#define __coherent
#endif


/*
 * The cpu require to cluster power stattus
 * [0] : The cpu require cluster power down
 * [1] : The cpu require cluster power on
 */
#define coordinate_cluster(onoff)\
	write_clusterpwrdn_el1(onoff)
#define coordinate_cluster_pwron()\
	coordinate_cluster(1)
#define coordinate_cluster_pwroff()\
	coordinate_cluster(0)


#define STA_POWER_DOWN		0
#define STA_POWER_ON		1

/* platform secure entry point */
static uintptr_t secure_entrypoint;
/* per-cpu power state */
unsigned int plat_power_state[PLATFORM_CORE_COUNT];

/* platform cpu power domain - ops */
static struct mt_lpm_tz plat_mt_pm;

#if !defined(MTK_FPGA_EARLY_PORTING)
/* platform suspend - footprint per cpu enable status */
static int is_mtk_suspend[PLATFORM_CORE_COUNT] __coherent;
/* platform suspend - footprint addr */
uintptr_t mtk_suspend_footprint_addr __coherent;
/* platform suspend - timestamp addr */
uintptr_t mtk_suspend_timestamp_addr __coherent;
#endif

void mtk_suspend_footprint_log(int idx)
{
#if !defined(MTK_FPGA_EARLY_PORTING)
	unsigned long mpidr = read_mpidr_el1();
	int cpu = ((mpidr >> 8) & 0xff);

	if (cpu >= PLATFORM_CORE_COUNT)
		assert(0);

	if (idx == MTK_SUSPEND_FOOTPRINT_ENTER_ATF)
		is_mtk_suspend[cpu] = 1;

	if (is_mtk_suspend[cpu] != 1 || mtk_suspend_footprint_addr == 0)
		return;

	mmio_write_32(footprint_addr(cpu),
		      mmio_read_32(footprint_addr(cpu)) | (1 << idx));

	isb();
	dsb();

	if (idx == MTK_SUSPEND_FOOTPRINT_LEAVE_ATF)
		is_mtk_suspend[cpu] = 0;
#endif
}

void mtk_suspend_timestamp_log(int idx)
{
#if !defined(MTK_FPGA_EARLY_PORTING)
	unsigned long mpidr = read_mpidr_el1();
	int cpu = ((mpidr >> 8) & 0xff);

	if (cpu >= PLATFORM_CORE_COUNT)
		assert(0);

	if (is_mtk_suspend[cpu] != 1 || mtk_suspend_timestamp_addr == 0)
		return;

	mmio_write_64(timestamp_addr(cpu, idx), read_cntpct_el0());

	isb();
	dsb();
#endif
}

#ifndef ENABLE_CPU_SELF_POWERDOWN
int mt_cluster_ops(int cputop_mpx, int mode, int state)
{
	if (cputop_mpx >= PLATFORM_CLUSTER_COUNT) {
		ERROR("[ATF]: %s() Cluster%d not exists\n",
						__func__, (int)cputop_mpx);
		assert(0);
	}

	INFO("%s: cluster=%d, mode=%d\n", __func__, cputop_mpx, mode);

	if (state == STA_POWER_DOWN)
		spm_poweroff_cluster(cputop_mpx);
	else
		spm_poweron_cluster(cputop_mpx);

	return 0;
}
int mt_core_ops(int cpux, int mode, int state)
{
	int cluster, cpu;

	if (cpux >= PLATFORM_CORE_COUNT) {
		ERROR("[ATF]: %s() CPU%d not exists\n", __func__, (int)cpux);
		assert(0);
	}

	INFO("%s: cpu=%d, mode=%d\n", __func__, cpux, mode);

	cluster = 0;
	cpu = cpux;

	if (state == STA_POWER_DOWN)
		spm_poweroff_cpu(cluster, cpu);
	else
		spm_poweron_cpu(cluster, cpu);
	return 0;
}
#else  /* ENABLE_CPU_SELF_POWERDOWN */
int mt_cluster_ops(int cputop_mpx, int mode, int state)
{
	panic();

	return -1;
}

int mt_core_ops(int cpux, int mode, int state)
{
	panic();
	return -1;
}
#endif /* !ENABLE_CPU_SELF_POWERDOWN */


#define plat_mt_pm_invoke(_name, _cpu, _state, _afflvl) ({\
	int ret = -1;\
	if (plat_mt_pm._name)\
		ret = plat_mt_pm._name(_cpu, _state, _afflvl);\
	ret; })


#define PLAT_MT_PM_FUNC_SET(_func, _src_pm) ({\
	plat_mt_pm._func = _src_pm->_func; })


int plat_mt_pm_register(struct mt_lpm_tz *mt_lpm)
{
	if (!mt_lpm)
		return -1;

	memcpy(&plat_mt_pm, mt_lpm, sizeof(struct mt_lpm_tz));
	return 0;
}


#define plat_get_current_pwr_stateid(cpu)\
		psci_get_pstate_id(plat_power_state[cpu])


static inline unsigned int plat_get_current_pwr_afflv(
					const psci_power_state_t *state)
{
	int i;

	for (i = (int) PLAT_MAX_PWR_LVL;
			i >= (int) PSCI_CPU_PWR_LVL; i--) {
		if (is_local_state_run(state->pwr_domain_state[i]) == 0)
			return (unsigned int) i;
	}

	return PSCI_INVALID_PWR_LVL;
}

/* Power domain control implementation */
/*
 * Function which implements the common
 * MTK_platform specific operations to power down a
 * cpu in response to a CPU_OFF or CPU_SUSPEND request.
 */
static void plat_cpu_pwrdwn_common(unsigned int cpu, int state_id,
					     unsigned int afflvl)
{
	int cluster = 0;

	plat_mt_pm_invoke(pwr_cpu_dwn, cpu, state_id, afflvl);

	gic_cpuif_deactivate(0);
	/* Prevent interrupts from spuriously waking up this cpu */
	gic_rdist_save();

	spark_disable(cluster, cpu);

	/* Brisket config */
	brisket_init(0);
}

static void plat_cpu_pwron_common(unsigned int cpu, int state_id,
					   unsigned int afflvl)
{
	int cluster = 0;

	plat_mt_pm_invoke(pwr_cpu_on, cpu, state_id, afflvl);

	/* Enable Big CPU Last PC */
	big_lastpc_enable(cpu);

	/* Brisket config */
	brisket_init(1);

	/* Enable the gic cpu interface */
	gic600_rdistif_init();
	gic_cpuif_init();

	/*
	 * If mcusys do power down before then restore
	 * all cpus gic rdistributor
	 */
	if (IS_PLAT_SYSTEM_RETENTION(afflvl))
		gic_rdist_restore_all();
	else
		gic_rdist_restore();

	spark_enable(cluster, cpu);

}

/*
 * Function which implements the common
 * MTK_platform specific operations to power down a
 * cluster in response to a CPU_OFF or CPU_SUSPEND request.
 */
static void plat_cluster_pwrdwn_common(unsigned int cpu,
						int state_id,
						unsigned int afflvl)
{
	int bRet = 0;

	/* backup l3c partition */
	l3c_part_backup();

	bRet = plat_mt_pm_invoke(pwr_cluster_dwn, cpu, state_id, afflvl);

	if (bRet) {
		coordinate_cluster_pwron();
		return;
	}
}

/*
 * Function which implements the common
 * MTK_platform specific operations to power on a
 * cluster in response to a CPU_ON or CPU_SUSPEND request.
 */
static void plat_cluster_pwron_common(unsigned int cpu,
						int state_id,
						unsigned int afflvl)
{
	plat_mt_pm_invoke(pwr_cluster_on, cpu, state_id, afflvl);

	mtk_suspend_timestamp_log(MTK_SUSPEND_TIMESTAMP_RESERVE_P1);
	mtk_suspend_timestamp_log(MTK_SUSPEND_TIMESTAMP_RESERVE_P2);

	/* setup circular buffer */
	circular_buffer_setup();

	/* setup sram delsel */
	sram_delsel_setup();

	/* Enable big core stall dcm when cluster power on */
	plat_dcm_big_core_enable();

#if defined(MTK_CM_MGR) && !defined(MTK_FPGA_EARLY_PORTING)
	/* init cpu stall counter */
	init_cpu_stall_counter_all();
#endif

	/* restore l3c partition */
	l3c_part_restore();
}

/*
 * Function which implements the common
 * MTK_platform specific operations to power down
 * mcusys in response to a CPU_OFF or CPU_SUSPEND request.
 */
static void plat_mcusys_pwrdwn_common(unsigned int cpu,
						 int state_id,
						 unsigned int afflvl)
{
	int bRet = 0;

	bRet = plat_mt_pm_invoke(pwr_mcusys_dwn, cpu, state_id, afflvl);

	if (bRet)
		return;

	gic_dist_save();
}

/*
 * Function which implements the common
 * MTK_platform specific operations to power on
 * mcusys in response to a CPU_ON or CPU_SUSPEND request.
 */
static void plat_mcusys_pwron_common(unsigned int cpu,
						int state_id,
						unsigned int afflvl)
{
	int bRet = 0;

	bRet = plat_mt_pm_invoke(pwr_mcusys_on, cpu, state_id, afflvl);

	if (bRet)
		return;

	mtk_suspend_timestamp_log(MTK_SUSPEND_TIMESTAMP_GIC_P3);
	gic_sgi_restore_all();
	gic_setup();
	gic_dist_restore();
	mtk_suspend_timestamp_log(MTK_SUSPEND_TIMESTAMP_GIC_P4);

	dfd_resume();
}


/* psci platform operation implementation */
static void plat_cpu_standby(plat_local_state_t cpu_state)
{
	/*
	 * It's possible to enter standby only on affinity level 0 i.e. a cpu
	 * on the MTK_platform. Ignore any other affinity level.
	 */
	if (cpu_state == PLAT_MAX_RET_STATE) {

		unsigned long mpidr;

		/* Enable the gic cpu interface */
		gic_cpuif_init();

		/* Get the mpidr for this cpu */
		mpidr = read_mpidr_el1();

		/*
		 * Enter standby state. dsb is good practice before using wfi
		 * to enter low power states.
		 */
		isb();
		dsb();

		/* Disable coherency if this cluster is to be turned off */

		plat_cci_disable();
		disable_scu(mpidr);

		wfi();

		/* Enable coherency if this cluster was off */
		enable_scu(mpidr);
		plat_cci_enable();

	}
}
static int plat_power_domain_on(u_register_t mpidr)
{
	int cpu = plat_core_pos_by_mpidr(mpidr);
	int cluster = 0;

	INFO(" mpidr=0x%lx (cpu_%u), sec_entrypoint=0x%lx\n",
	     mpidr, cpu, secure_entrypoint);

	if (!spm_get_cluster_powerstate(cluster))
		spm_poweron_cluster(cluster);

	/* init cpu reset arch as AARCH64 */
	mcucfg_init_archstate(cluster, cpu, 1);
	mcucfg_set_bootaddr(cluster, cpu, secure_entrypoint);
	spm_poweron_cpu(cluster, cpu);

	return PSCI_E_SUCCESS;
}

static void plat_power_domain_on_finish(const psci_power_state_t *state)
{
	unsigned long mpidr = read_mpidr_el1();
	int cpu = plat_core_pos_by_mpidr(mpidr);
	unsigned int afflvl = plat_get_current_pwr_afflv(state);

	INFO(" (cpu_%d), afflv=%u, domain_on_finish\n", cpu, afflvl);

#if ILDO_ENABLE
	/* for init(only on system boot up) */
	ildo_init(cpu, 0);
#endif

	/* Allow IRQs to wakeup this core in IDLE flow */
	mcucfg_enable_gic_wakeup(0, cpu);

	coordinate_cluster_pwron();

	if (afflvl >= PLAT_MT_CPU_SUSPEND_CLUSTER) {
		plat_cluster_pwron_common(cpu, -1, afflvl);
		trace_power_flow(mpidr, CLUSTER_UP);
	}

	plat_cpu_pwron_common(cpu, -1, afflvl);
	trace_power_flow(mpidr, CPU_UP);
}

static void plat_power_domain_off(const psci_power_state_t *state)
{
	unsigned long mpidr = read_mpidr_el1();
	int cpu = plat_core_pos_by_mpidr(mpidr);
	unsigned int afflvl = plat_get_current_pwr_afflv(state);

	if (afflvl == PSCI_INVALID_PWR_LVL)
		return;

	INFO(" mpidr=0x%lx (cpu_%u), afflvl=%u\n",
			 mpidr, cpu, afflvl);

	plat_cpu_pwrdwn_common(cpu, -1, afflvl);
	coordinate_cluster_pwroff();
	spm_poweroff_cpu(0, cpu); /* cluster 0 */
	trace_power_flow(mpidr, CPU_DOWN);

	/* prevent unintended IRQs from waking up the hot-unplugged core */
	mcucfg_disable_gic_wakeup(0, cpu);

	if (afflvl >= PLAT_MT_CPU_SUSPEND_CLUSTER) {
		plat_cluster_pwrdwn_common(cpu, -1, afflvl);
		trace_power_flow(mpidr, CLUSTER_DOWN);

		/* XXX must be done before the PPI block is 'fully' powered off by GICR_PWRR */
		gic_sgi_save_all();
	}

	/* XXX
	 * The SGI which is generated by CPU interface instead of GICR_ISPENDR would be masked
	 * when each core permits the Redistributor to be powered down.
	 */
	gic600_rdistif_deactivate();

}

static void plat_power_domain_suspend(const psci_power_state_t *state)
{
	int state_id;
	unsigned int afflvl;
	int cpu = plat_my_core_pos();

	afflvl = plat_get_current_pwr_afflv(state);
	state_id = plat_get_current_pwr_stateid(cpu);

	plat_mt_pm_invoke(pwr_prompt, cpu, state_id, afflvl);

	/* Perform the common cpu specific operations */
	plat_cpu_pwrdwn_common(cpu, state_id, afflvl);

	if (psci_get_pstate_pwrlvl(plat_power_state[cpu]))
		coordinate_cluster_pwroff();

	mtk_suspend_footprint_log(MTK_SUSPEND_FOOTPRINT_ENTER_SPM_SUSPEND);
	mtk_suspend_timestamp_log(MTK_SUSPEND_TIMESTAMP_ENTER_SPM_SUSPEND);

	if (afflvl >= PLAT_MT_CPU_SUSPEND_CLUSTER) {
		/* Perform the common cluster specific operations */
		plat_cluster_pwrdwn_common(cpu, state_id, afflvl);

		/* XXX must be done before the PPI block is 'fully' powered off by GICR_PWRR */
		gic_sgi_save_all();

		mtk_suspend_timestamp_log(MTK_SUSPEND_TIMESTAMP_GIC_P1);
		/* Perform the common mcusys specific operations */
		plat_mcusys_pwrdwn_common(cpu, state_id, afflvl);
		mtk_suspend_timestamp_log(MTK_SUSPEND_TIMESTAMP_GIC_P2);
	}

	/* XXX
	 * The SGI which is generated by CPU interface instead of GICR_ISPENDR would be masked
	 * when each core permits the Redistributor to be powered down.
	 */
	gic600_rdistif_deactivate();

	mtk_suspend_footprint_log(MTK_SUSPEND_FOOTPRINT_LEAVE_SPM_SUSPEND);
	mtk_suspend_timestamp_log(MTK_SUSPEND_TIMESTAMP_LEAVE_SPM_SUSPEND);

	if (IS_PLAT_SYSTEM_RETENTION(afflvl))
		MT_LOG_KTIME_CLEAR();

	plat_dcm_mcsi_a_backup();
	set_cpu_suspend_state(cpu);
}

static void plat_power_domain_suspend_finish(const psci_power_state_t *state)
{
	int state_id;
	unsigned int afflvl;
	int cpu = plat_my_core_pos();

	afflvl = plat_get_current_pwr_afflv(state);
	state_id = plat_get_current_pwr_stateid(cpu);

	coordinate_cluster_pwron();

	mtk_suspend_footprint_log(
		MTK_SUSPEND_FOOTPRINT_ENTER_SPM_SUSPEND_FINISH);
	mtk_suspend_timestamp_log(
		MTK_SUSPEND_TIMESTAMP_ENTER_SPM_SUSPEND_FINISH);

	if (afflvl >= PLAT_MT_CPU_SUSPEND_CLUSTER) {
		mtk_suspend_timestamp_log(MTK_SUSPEND_TIMESTAMP_GIC_P3);
		/* Perform the common mcusys specific operations */
		plat_mcusys_pwron_common(cpu, state_id, afflvl);
		mtk_suspend_timestamp_log(MTK_SUSPEND_TIMESTAMP_GIC_P4);
		/* Perform the common cluster specific operations */
		plat_cluster_pwron_common(cpu, state_id, afflvl);
	}

	mtk_suspend_footprint_log(
		MTK_SUSPEND_FOOTPRINT_LEAVE_SPM_SUSPEND_FINISH);
	mtk_suspend_timestamp_log(
		MTK_SUSPEND_TIMESTAMP_LEAVE_SPM_SUSPEND_FINISH);

	/* Perform the common cpu specific operations */
	plat_cpu_pwron_common(cpu, state_id, afflvl);

#if ILDO_ENABLE
	ildo_init(cpu, 1);
#endif
	plat_dcm_mcsi_a_restore();
	clear_cpu_suspend_state(cpu);
	plat_mt_pm_invoke(pwr_reflect, cpu, state_id, afflvl);

}

static void __dead2 plat_system_off(void)
{
	INFO("MTK System Off\n");

	plat_rgu_request_dis(MTK_WDT_REQ_MODE_SYSRST);

	pmic_power_off();

	wfi();
	ERROR("MTK System Off: operation not handled.\n");
	panic();
}

static void __dead2 plat_system_reset(void)
{
	/* Write the System Configuration Control Register */
	INFO("MTK System Reset\n");

	plat_rgu_sw_reset(0);

	wfi();
	ERROR("MTK System Reset: operation not handled.\n");
	panic();
}

static int __dead2 plat_system_reset2(int is_vendor, int reset_type,
				       u_register_t cookie)
{
	if (is_vendor == 1U) {
		/* Write the System Configuration Control Register */
		INFO("MTK Vendor Reset %d\n", PSCI_RST2_VEN_OPT(reset_type));

		plat_rgu_sw_reset(1);

		wfi();
		ERROR("MTK Vendor Reset: operation not handled.\n");
		panic();
	} else {
		wfi();
		INFO("MTK Vendor Reset PSCI_E_INVALID_PARAMS\n");
		panic();
	}
}


static int plat_validate_power_state(unsigned int power_state,
					psci_power_state_t *req_state)
{
	int i;
	unsigned int pstate = psci_get_pstate_type(power_state);
	int aff_lvl = psci_get_pstate_pwrlvl(power_state);
	unsigned int my_core_pos = plat_my_core_pos();

	if (aff_lvl > PLAT_MT_CPU_SUSPEND_CLUSTER)
		return PSCI_E_INVALID_PARAMS;

	if (pstate == PSTATE_TYPE_STANDBY)
		req_state->pwr_domain_state[0] =
					PLAT_MAX_RET_STATE;
	else {
		for (i = PSCI_CPU_PWR_LVL; i <= aff_lvl; i++)
			req_state->pwr_domain_state[i] =
					PLAT_MAX_OFF_STATE;
	}

	plat_power_state[my_core_pos] = power_state;
	return PSCI_E_SUCCESS;
}

CASSERT(PLAT_MT_SYSTEM_SUSPEND <= PLAT_MAX_PWR_LVL,
			PLAT_MT_SYSTEM_SUSPEND_unexpected);
static void plat_get_sys_suspend_power_state(
						psci_power_state_t *req_state)
{
	int lv = 0;
	unsigned int my_core_pos = plat_my_core_pos();

	for (lv = PSCI_CPU_PWR_LVL;
			lv <= PLAT_MAX_PWR_LVL; lv++)
		req_state->pwr_domain_state[lv]
					= PLAT_MT_SYSTEM_SUSPEND;

	plat_power_state[my_core_pos] =
				psci_make_powerstate(
					MT_PLAT_PWR_STATE_SYSTEM_SUSPEND,
					0, 1);

	flush_dcache_range((uintptr_t)
			&plat_power_state[my_core_pos],
			sizeof(plat_power_state[my_core_pos]));
}

static const plat_psci_ops_t plat_plat_pm_ops = {
	.cpu_standby			= plat_cpu_standby,
	.pwr_domain_on			= plat_power_domain_on,
	.pwr_domain_on_finish		= plat_power_domain_on_finish,
	.pwr_domain_off			= plat_power_domain_off,
	.pwr_domain_suspend		= plat_power_domain_suspend,
	.pwr_domain_suspend_finish	= plat_power_domain_suspend_finish,
	.system_off			= plat_system_off,
	.system_reset			= plat_system_reset,
	.system_reset2			= plat_system_reset2,
	.validate_power_state		= plat_validate_power_state,
	.get_sys_suspend_power_state	= plat_get_sys_suspend_power_state,
};

int plat_setup_psci_ops(uintptr_t sec_entrypoint,
			     const plat_psci_ops_t **psci_ops)
{
	*psci_ops = &plat_plat_pm_ops;
	secure_entrypoint = sec_entrypoint;

	/*
	 * init the warm reset config for boot CPU
	 * reset arch as AARCH64
	 * reset addr as function bl31_warm_entrypoint()
	 */
	mcucfg_init_archstate(0, 0, 1);
	mcucfg_set_bootaddr(0, 0, secure_entrypoint);

	/* don't do cluster common setup when bring up or fpga
	 * Please FIX here when platform bring up ready.
	 */
#if 0
	/* Do first cluster power on setup when boot cpu on */
	plat_cluster_pwron_common(0, -1, 1);
#endif
	mt_plat_cpu_pm_init();
	return 0;
}

/*
 * The PSCI generic code uses this API to let the platform participate in state
 * coordination during a power management operation. It compares the platform
 * specific local power states requested by each cpu for a given power domain
 * and returns the coordinated target power state that the domain should
 * enter. A platform assigns a number to a local power state. This default
 * implementation assumes that the platform assigns these numbers in order of
 * increasing depth of the power state i.e. for two power states X & Y, if X < Y
 * then X represents a shallower power state than Y. As a result, the
 * coordinated target local power state for a power domain will be the minimum
 * of the requested local power states.
 */
plat_local_state_t plat_get_target_pwr_state(unsigned int lvl,
					     const plat_local_state_t *states,
					     unsigned int ncpu)
{
	plat_local_state_t target = PLAT_MAX_OFF_STATE, temp;

	assert(ncpu);

	do {
		temp = *states++;
		if (temp < target)
			target = temp;
	} while (--ncpu);

	return target;
}

