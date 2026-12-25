#ifndef __CCCI_MD_POWER_DISPATCH_H__
#define __CCCI_MD_POWER_DISPATCH_H__

enum MD_POWER_CONFIG_ID {
	MD_KERNEL_BOOT_UP,
	MD_LK_BOOT_UP,
	MD_CHECK_FLAG,
	MD_CHECK_DONE,
	MD_BOOT_STATUS,
	MD_LK_BOOT_UP_FOR_UNGATE,
	MD_LK_BYPASS_BROM,
};

extern unsigned int md_power_config_kernel(uint64_t reg_id, uint64_t arg1,
		uint64_t arg2, uint64_t *ret1,
		uint64_t *ret2, uint64_t *ret3);
extern unsigned int md_flight_mode_set(uint64_t reg_id, uint64_t arg1,
		uint64_t arg2, uint64_t *ret1,
		uint64_t *ret2, uint64_t *ret3);
extern unsigned int md_power_config_lk(uint64_t reg_id, uint64_t arg1,
		uint64_t arg2, uint64_t *ret1,
		uint64_t *ret2, uint64_t *ret3);
#endif
