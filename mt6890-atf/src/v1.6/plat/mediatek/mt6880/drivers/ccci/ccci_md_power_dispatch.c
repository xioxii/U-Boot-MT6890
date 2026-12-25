#include <debug.h>
#include <mmio.h>
#include <mtk_plat_common.h>
#include <platform.h>
#include <platform_def.h>
#include <console.h>
#include <stdint.h>
//#include <mt_lp_rm.h>
#include "ccci_md_power_dispatch.h"
#include "md_power_config.h"

#define MD_POWER_RET_VALUE_KERNEL (0xfffffff2)
#define MD_POWER_RET_VALUE_LK (0xfffffff3)

unsigned int md_power_config_kernel(uint64_t reg_id, uint64_t arg1,
		uint64_t arg2, uint64_t *ret1,
		uint64_t *ret2, uint64_t *ret3)
{
	unsigned int ret0 = MD_POWER_RET_VALUE_KERNEL;

	switch (reg_id) {
	case MD_KERNEL_BOOT_UP:
		ret0 = kernel_boot_up_md(arg1, arg2, ret1, ret2, ret3);
		break;
	case MD_CHECK_DONE:
		ret0 = kernel_check_md_done(arg1, arg2, ret1, ret2, ret3);
		break;
	case MD_CHECK_FLAG:
		ret0 = kernel_check_md_flag(arg1, arg2, ret1, ret2, ret3);
		break;
	case MD_BOOT_STATUS:
		ret0 = dump_md_boot_status(arg1, arg2, ret1, ret2, ret3);
		break;
	default:
		break;
	}
	return ret0;
}

unsigned int md_flight_mode_set(uint64_t mode, uint64_t arg1,
		uint64_t arg2, uint64_t *ret1,
		uint64_t *ret2, uint64_t *ret3)
{
	//unsigned int flight_mode = (unsigned int)mode;
	//int ret = 0;
	//ret = mt_lp_rm_do_update(0, PLAT_RC_CLKBUF_STATUS, &flight_mode);
	return 0;
}

unsigned int md_power_config_lk(uint64_t reg_id, uint64_t arg1, uint64_t arg2,
		uint64_t *ret1, uint64_t *ret2,
		uint64_t *ret3)
{
    unsigned int ret0 = MD_POWER_RET_VALUE_LK;

	switch (reg_id) {
	case MD_LK_BOOT_UP:
		ret0 = lk_boot_up_md(arg1, arg2, ret1, ret2, ret3);
		break;
	case MD_LK_BOOT_UP_FOR_UNGATE:
		ret0 = lk_boot_up_md_for_ungate(arg1, arg2, ret1, ret2, ret3);
		break;
	case MD_LK_BYPASS_BROM:
		ret0 = lk_md_bypass_brom(arg1, arg2, ret1, ret2, ret3);
		break;
	default:
		break;
	}
	return ret0;
}
