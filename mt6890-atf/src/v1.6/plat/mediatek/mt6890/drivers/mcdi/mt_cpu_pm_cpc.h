#ifndef __MT_CPU_PM_CPC_H__
#define __MT_CPU_PM_CPC_H__

#include <mmio.h>
#include <mcucfg.h>
#include <platform_def.h>

#define NEED_CPUSYS_PROT_WORKAROUND	1

/* system sram registers */
#define CPUIDLE_SRAM_REG(r)	(0x11B000 + (r))

/* db dump */
#define CPC_TRACE_SIZE		(0x20)
#define CPC_TRACE_ID_NUM	(10)
#define CPC_TRACE_SRAM(id)	(CPUIDLE_SRAM_REG(0x10) + (id) * CPC_TRACE_SIZE)

/* buckup off count */
#define CPC_CLUSTER_CNT_BACKUP	CPUIDLE_SRAM_REG(0x1F0)
#define CPC_MCUSYS_CNT		CPUIDLE_SRAM_REG(0x1F4)

/* CPC_MCUSYS_CPC_FLOW_CTRL_CFG(0xA814): debug setting */
#define CPC_PWR_ON_SEQ_DIS	(1 << 1)
#define CPC_PWR_ON_PRIORITY	(1 << 2)
#define CPC_AUTO_OFF_EN		(1 << 5)
#define CPC_DORMANT_WAIT_EN	(1 << 14)
#define CPC_CTRL_EN		(1 << 16)
#define CPC_OFF_PRE_EN		(1 << 29)

/* CPC_MCUSYS_LAST_CORE_REQ(0xA818) : last core protection */
#define CPUSYS_PROT_SET		(1 << 0)
#define MCUSYS_PROT_SET		(1 << 8)
#define CPUSYS_PROT_CLR		(1 << 8)
#define MCUSYS_PROT_CLR		(1 << 9)

#define CPC_PROT_RESP_MASK	(0x3)
#define CPUSYS_RESP_OFS		(16)
#define MCUSYS_RESP_OFS		(30)

#define cpusys_resp(r)		(((r) >> CPUSYS_RESP_OFS) & CPC_PROT_RESP_MASK)
#define mcusys_resp(r)		(((r) >> MCUSYS_RESP_OFS) & CPC_PROT_RESP_MASK)

#define RETRY_CNT_MAX		(1000)

#define PROT_RETRY		(0)
#define PROT_SUCCESS		(1)
#define PROT_GIVEUP		(2)

/* CPC_MCUSYS_CPC_DBG_SETTING(0xAB00): debug setting */
#define CPC_PROF_EN		(1 << 0)
#define CPC_DBG_EN		(1 << 1)
#define CPC_FREEZE		(1 << 2)
#define CPC_CALC_EN		(1 << 3)

enum {
	CPC_SUCCESS = 0,

	CPC_ERR_FAIL,
	CPC_ERR_TIMEOUT,

	NF_CPC_ERR
};

enum {
	CPC_SMC_EVENT_DUMP_TRACE_DATA,
	CPC_SMC_EVENT_GIC_DPG_SET,
	CPC_SMC_EVENT_CPC_CONFIG,
	CPC_SMC_EVENT_READ_CONFIG,

	NF_CPC_SMC_EVENT
};

enum {
	CPC_SMC_CONFIG_PROF,
	CPC_SMC_CONFIG_AUTO_OFF,
	CPC_SMC_CONFIG_AUTO_OFF_THRES,
	CPC_SMC_CONFIG_CNT_CLR,
	CPC_SMC_CONFIG_TIME_SYNC,

	NF_CPC_SMC_CONFIG,
};

#define us_to_ticks(us)		((us) * 13)
#define ticks_to_us(tick)	((tick) / 13)

int mtk_cpu_pm_cluster_prot_aquire(int cluster);
void mtk_cpu_pm_cluster_prot_release(int cluster);

void mtk_cpc_mcusys_off_reflect(void);
int mtk_cpc_mcusys_off_prepare(void);

void mtk_cpc_core_on_hint_set(int cpu);
void mtk_cpc_core_on_hint_clr(int cpu);
void mtk_cpc_time_sync(void);

uint64_t mtk_cpc_handler(uint64_t act, uint64_t arg1, uint64_t arg2);
void mtk_cpc_init(void);
#endif
