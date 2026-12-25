
#ifndef __MT_LP_IRQREMAIN_H__
#define __MT_LP_IRQREMAIN_H__

struct mt_lp_cirq {
	unsigned int hswirq;
	unsigned int wakeupsrc_cat;
	unsigned int wakeupsrc;
};

int mt_lp_irqremain_add(struct mt_lp_cirq *data);
int mt_lp_irqremain_submit(void);
int mt_lp_irqremain_aquire(void);
int mt_lp_irqremain_release(void);
void mt_lp_irqremain_init(void);

#endif
