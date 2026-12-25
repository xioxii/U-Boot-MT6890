#ifndef __DRAMC_H__
#define __DRAMC_H__

#include <emi_info_v1.h>

int get_dram_step_freq(unsigned int step);
int get_dram_type(void);
void init_dramc_info(struct emi_info *);
void plat_dramc_dump_reg(void);

enum DRAM_TYPE {
	TYPE_DDR1 = 1,
	TYPE_LPDDR2,
	TYPE_LPDDR3,
	TYPE_PCDDR3,
	TYPE_LPDDR4,
	TYPE_LPDDR4X,
	TYPE_LPDDR4P
};

#endif /* __DRAMC_H__ */

