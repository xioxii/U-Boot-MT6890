#ifndef __EMI_INFO_H__
#define __EMI_INFO_H__

#include <stdint.h>
#include <mt_dramc.h>

struct mr_info_t {
	unsigned short mr_index;
	unsigned short mr_value;
};

struct isu_info_t {
	uint32_t buf_size;
	uint64_t buf_addr;
	uint64_t ver_addr;
	uint64_t con_addr;
};

struct emi_info {
	unsigned char dram_type;
	unsigned char support_ch_cnt;
	unsigned char ch_cnt;
	unsigned char rk_cnt;
	unsigned short mr_cnt;
	unsigned short freq_cnt;
	unsigned long long rk_size[DRAMC_MAX_RK];
	unsigned int freq_step[DRAMC_FREQ_CNT];
	struct mr_info_t mr_info[DRAMC_MR_CNT];
	struct isu_info_t isu_info;
};

#endif /* __EMI_INFO_H__ */
