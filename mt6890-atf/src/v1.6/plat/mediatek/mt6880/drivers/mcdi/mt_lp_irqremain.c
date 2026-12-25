#include <stdint.h>
#include <stdio.h>
#include <plat_pm.h>
#include <plat_mtk_lpm.h>
#include <arch_helpers.h>
#include <platform_def.h>

#include <mt_lp_rm.h>
#include <mt_lp_irqremain.h>
#include <mtk_cirq.h>

static struct mt_irqremain remain_irqs;
static struct mt_irqremain *pIrqs;

int mt_lp_irqremain_add(struct mt_lp_cirq *data)
{
	unsigned int idx;

	if (!data || pIrqs ||
		(remain_irqs.count >= MT_IRQ_REMAIN_MAX))
		return -1;

	idx = remain_irqs.count;
	remain_irqs.irqs[idx] = data->hswirq;
	remain_irqs.wakeupsrc_cat[idx] = data->wakeupsrc_cat;
	remain_irqs.wakeupsrc[idx] = data->wakeupsrc;
	remain_irqs.count++;
	return 0;
}

int mt_lp_irqremain_submit(void)
{
	set_wakeup_sources(remain_irqs.irqs, remain_irqs.count);
	mt_lp_rm_do_update(-1, PLAT_RC_UPDATE_REMAIN_IRQS,
			   &remain_irqs);
	pIrqs = &remain_irqs;
	return 0;
}

int mt_lp_irqremain_aquire(void)
{
	if (!pIrqs)
		return -1;

	mt_cirq_sw_reset();
	mt_cirq_clone_gic();
	mt_cirq_enable();

	return 0;
}
int mt_lp_irqremain_release(void)
{
	if (!pIrqs)
		return -1;

	mt_cirq_flush();
	mt_cirq_disable();
	return 0;
}

void mt_lp_irqremain_init(void)
{
	pIrqs = NULL;
}

