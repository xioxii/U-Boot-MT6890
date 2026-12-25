#ifndef __MT_CPU_PM_H__
#define __MT_CPU_PM_H__

#define MCUSYS_STATUS_PDN				(1 << 0UL)
#define MCUSYS_STATUS_CPUSYS_PROTECT	(1 << 8UL)
#define MCUSYS_STATUS_MCUSYS_PROTECT	(1 << 9UL)

/* cpu_pm function ID*/
enum mt_cpu_pm_user_id {
	MCUSYS_STATUS,
	CPC_COMMAND,
	IRQ_REMAIN_LIST_ALLOC,
	IRQ_REMAIN_IRQ_ADD,
	IRQ_REMAIN_IRQ_SUBMIT,
};

uint64_t mt_cpu_pm_lp_dispatcher(
					uint64_t x1, uint64_t x2,
					uint64_t x3, uint64_t x4);
void mt_plat_cpu_pm_init(void);

extern void dvfsrc_ddr_request(int en);
#endif
