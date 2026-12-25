#include <stdint.h>
#include <plat_pm.h>
#include <plat_mtk_lpm.h>
#include <psci.h>
#include <arch_helpers.h>
#include <spinlock.h>

#include <mt_cpu_pm.h>
#include <mt_cpu_pm_cpc.h>
#include <sleep_def.h>
#include <assert.h>
#include <mt_lp_irqremain.h>
#include <mt_lp_rm.h>
#include <mt_lpm_dispatch.h>
#include <mt_lpm_smc.h>
#include <mt_cpu_pm_cpc.h>
#include <mtk_cm_mgr.h>

/* ARM v8.2, the cache will turn off automatically when cpu
 * power down. So, there is no doubt to use the spin_lock here
 */
#if !HW_ASSISTED_COHERENCY
#define MT_CPU_PM_USING_BAKERY_LOCK
#endif

/* The locker must use the bakery locker when cache turn off.
 * Using spin_lock will has better performance.
 */
#ifdef MT_CPU_PM_USING_BAKERY_LOCK
DEFINE_BAKERY_LOCK(mt_cpu_pm_lock);

#define plat_cpu_pm_lock_init()\
	bakery_lock_init(&mt_cpu_pm_lock)

#define plat_cpu_pm_lock()\
	bakery_lock_get(&mt_cpu_pm_lock)

#define plat_cpu_pm_unlock()\
	bakery_lock_release(&mt_cpu_pm_lock)
#else
spinlock_t mt_cpu_pm_lock;

#define plat_cpu_pm_lock_init()
#define plat_cpu_pm_lock()\
	spin_lock(&mt_cpu_pm_lock)

#define plat_cpu_pm_unlock()\
	spin_unlock(&mt_cpu_pm_lock)
#endif

enum mt_pwr_node {
	mt_pwr_nonmcusys = 0,
	mt_pwr_mcusys_pdn,
	mt_pwr_max
};

#define MT_AFFLV1_CLUSTER_FAIL		(1<<0UL)
#define MT_AFFLV1_MCUSYS_FAIL		(1<<1UL)

static int mt_pwr_nodes[mt_pwr_max];
static int mt_afflv_status;

#define IS_DO_SUSPEND(state)	IS_PLAT_SUSPEND_ID(state)

#define IS_MCUSYOFF_NEED(state)\
		((mt_pwr_nodes[mt_pwr_mcusys_pdn])\
		&& !mt_afflv_status)


static int plat_mt_lp_cpu_rc;

int mt6880_pwr_state_prompt(int cpu, int state, unsigned int afflvl)
{
	if (afflvl > PLAT_MAX_PWR_LVL)
		assert(0);

	/*
	 * If all core afflv is higher than PLAT_MAX_RET_STATE
	 * and state's id is MT_PLAT_PWR_STATE_MCUSYS
	 */
	if ((state != MT_PLAT_PWR_STATE_MCUSYS) &&
		!IS_PLAT_SYSTEM_SUSPEND(afflvl)) {
		/*
		 * If the pwr state's afflvl == 0 then we need
		 * do lock for protection
		 */
		plat_cpu_pm_lock();
		mt_pwr_nodes[mt_pwr_nonmcusys] += 1;
		flush_dcache_range(
			(uintptr_t)&mt_pwr_nodes[mt_pwr_nonmcusys],
			sizeof(mt_pwr_nodes[mt_pwr_nonmcusys]));
		plat_cpu_pm_unlock();
	} else if ((mt_pwr_nodes[mt_pwr_nonmcusys] == 0)
		&& (afflvl >= PLAT_MT_CPU_SUSPEND_CLUSTER)) {
		mt_pwr_nodes[mt_pwr_mcusys_pdn] += 1;
		flush_dcache_range(
			(uintptr_t)&mt_pwr_nodes[mt_pwr_mcusys_pdn],
			sizeof(mt_pwr_nodes[mt_pwr_mcusys_pdn]));
	}

	return 0;
}

int mt6880_pwr_state_reflect(int cpu, int state, unsigned int afflvl)
{
	mtk_cpc_core_on_hint_clr(cpu);

	if (afflvl > PLAT_MAX_PWR_LVL)
		assert(0);

	if	(mt_pwr_nodes[mt_pwr_mcusys_pdn]) {
		mt_pwr_nodes[mt_pwr_mcusys_pdn] = 0;
		flush_dcache_range(
			(uintptr_t)&mt_pwr_nodes[mt_pwr_mcusys_pdn],
			sizeof(mt_pwr_nodes[mt_pwr_mcusys_pdn]));
	}

	if ((state != MT_PLAT_PWR_STATE_MCUSYS) &&
		!IS_PLAT_SYSTEM_SUSPEND(afflvl)) {
		plat_cpu_pm_lock();
		mt_pwr_nodes[mt_pwr_nonmcusys] -= 1;
		flush_dcache_range(
			(uintptr_t)&mt_pwr_nodes[mt_pwr_nonmcusys],
			sizeof(mt_pwr_nodes[mt_pwr_nonmcusys]));
		plat_cpu_pm_unlock();
	}

	if (IS_PLAT_SYSTEM_SUSPEND(afflvl))
		mtk_cpc_time_sync();

	if (mt_pwr_nodes[mt_pwr_nonmcusys] < 0)
		assert(0);

	return 0;
}

int mt6880_pwr_cluster_pwrdwn(int cpu, int state, unsigned int afflvl)
{
	return 0;
}

int mt6880_pwr_cluster_pwron(int cpu, int state, unsigned int afflvl)
{
	return 0;
}

int mt6880_pwr_mcusys_pwron(int cpu, int state, unsigned int afflvl)
{
	if (!IS_MCUSYOFF_NEED())
		goto mt_pwr_mcusyson_break;

	if (plat_mt_lp_cpu_rc < 0)
		goto mt_pwr_mcusyson_break;

	mt_lp_rm_reset_constraint(plat_mt_lp_cpu_rc, cpu, state);

	mtk_cpc_mcusys_off_reflect();

	mt_lp_irqremain_release();

	return 0;

mt_pwr_mcusyson_break:
	return -1;

}

int mt6880_pwr_mcusys_pwrdwn(int cpu, int state, unsigned int afflvl)
{
	if (!IS_MCUSYOFF_NEED())
		goto mt_pwr_mcusysoff_break;

	if (mtk_cpc_mcusys_off_prepare() != CPC_SUCCESS)
		goto mt_pwr_mcusysoff_break;

	plat_mt_lp_cpu_rc =
		mt_lp_rm_find_and_run_constraint(1, 0, cpu, state, NULL);

	if (plat_mt_lp_cpu_rc < 0)
		goto mt_pwr_mcusysoff_reflect;

	mt_lp_irqremain_aquire();
	return 0;

mt_pwr_mcusysoff_reflect:
	mtk_cpc_mcusys_off_reflect();
mt_pwr_mcusysoff_break:
	plat_mt_lp_cpu_rc = -1;
	return -1;
}

static uint64_t mt_cpu_pm_compatible_smc_id(uint64_t lp_id)
{
	switch (lp_id) {
	case MT_LPM_SPMC_COMPAT_LK_MCDI_WDT_DUMP:
		lp_id = CPC_COMMAND;
		break;
	default:
		break;
	}
	return lp_id;
}
static uint64_t mt_cpu_pm_compatible_smc_act(uint64_t lp_id, uint64_t act)
{
	switch (lp_id) {
	case MT_LPM_SPMC_COMPAT_LK_MCDI_WDT_DUMP:
		act = (act & MT_LPM_SMC_ACT_SET) ?
		      CPC_SMC_EVENT_DUMP_TRACE_DATA : act;
		break;
	default:
		break;
	}
	return act;
}

uint64_t mt_cpu_pm_dispatcher(uint64_t lp_id, uint64_t act,
				     uint64_t arg1, uint64_t arg2,
				     void *cookie,
				     void *handle,
				     uint64_t flags)
{
	uint64_t res = 0;

	if (act & MT_LPM_SMC_ACT_COMPAT) {
		lp_id = mt_cpu_pm_compatible_smc_id(lp_id);
		act &= ~(MT_LPM_SMC_ACT_COMPAT);
		act = mt_cpu_pm_compatible_smc_act(lp_id, act);
	}

	switch (lp_id) {
	case CPC_COMMAND:
		res = mtk_cpc_handler(act, arg1, arg2);
		break;
	case IRQ_REMAIN_LIST_ALLOC:
		break;
	case IRQ_REMAIN_IRQ_ADD:
		do {
			struct mt_lp_cirq info;

			info.hswirq = act;
			info.wakeupsrc_cat = arg1;
			info.wakeupsrc = arg2;
			plat_cpu_pm_lock();
			mt_lp_irqremain_add(&info);
			plat_cpu_pm_unlock();
		} while (0);
		break;
	case IRQ_REMAIN_IRQ_SUBMIT:
		plat_cpu_pm_lock();
		mt_lp_irqremain_submit();
		plat_cpu_pm_unlock();
		break;
	default:
		break;
	}

	return res;
}


static struct mt_lpm_tz plat_mt6880_pm = {
	.pwr_prompt = mt6880_pwr_state_prompt,
	.pwr_reflect = mt6880_pwr_state_reflect,
	.pwr_cluster_on = mt6880_pwr_cluster_pwron,
	.pwr_cluster_dwn = mt6880_pwr_cluster_pwrdwn,
	.pwr_mcusys_dwn = mt6880_pwr_mcusys_pwrdwn,
	.pwr_mcusys_on = mt6880_pwr_mcusys_pwron,
};

void mt_plat_cpu_pm_init(void)
{
	plat_cpu_pm_lock_init();
	plat_mt_pm_register(&plat_mt6880_pm);
	mtk_cpc_init();

	mt_lp_irqremain_init();

	mt_lpm_dispatcher_registry(mt_lpm_smc_user_cpu_pm,
				   mt_cpu_pm_dispatcher);

#if defined(MTK_CM_MGR) && !defined(MTK_FPGA_EARLY_PORTING)
	/* init cpu stall counter */
	init_cpu_stall_counter_all();
#endif
}

