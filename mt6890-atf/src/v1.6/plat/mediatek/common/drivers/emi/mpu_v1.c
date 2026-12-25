#include <arch_helpers.h>
#include <bl_common.h>
#include <mmio.h>
#include <mtk_sip_svc.h>
#include <platform_def.h>
#include <mpu_ctrl/mpu_api.h>

#include "mpu_v1.h"

static unsigned char region_lock_state[EMI_MPU_REGION_NUM];
uint64_t sip_emi_mpu_read_by_type(
	unsigned int reg_type, unsigned int region, unsigned int dgroup)
{
	if (region >= EMI_MPU_REGION_NUM)
		return MTK_SIP_E_INVALID_RANGE;
	if (reg_type == EMIMPU_READ_APC && dgroup >= EMI_MPU_DGROUP_NUM)
		return MTK_SIP_E_INVALID_RANGE;

	switch (reg_type) {
	case EMIMPU_READ_SA:
		return sip_emi_mpu_read(EMIMPU_SA(region));
	case EMIMPU_READ_EA:
		return sip_emi_mpu_read(EMIMPU_EA(region));
	case EMIMPU_READ_APC:
		return sip_emi_mpu_read(EMIMPU_APC(region, dgroup));
	default:
		return 0;
	}
}

uint64_t sip_emimpu_control(
	unsigned int op_id, unsigned int x2, unsigned int x3, unsigned int x4,
	struct emi_ret_t *emi_ret)
{
	uint64_t rc;

	emi_ret->ret_cnt = 0;

	switch (op_id) {
#if ENABLE_EMIDBG
	case EMIDBG_DUMP:
		rc = sip_emi_dbg_dump();
		break;
	case EMIDBG_MSG:
		rc = sip_emi_dbg_msg(emi_ret);
		break;
#endif
	case EMIMPU_SET:
		rc = sip_mpu_request_ree_perm_check((x2 >> 24) & 0xFF);
		if (rc)
			return rc;
		rc = sip_emi_mpu_set_protection(x2, x3, x4);
		break;
	case EMIMPU_CLEAR:
		rc = sip_mpu_request_ree_perm_check(x2);
		if (rc)
			return rc;
		rc = sip_emi_mpu_clear_protection(x2);
		break;
	case EMIMPU_READ:
		rc = sip_emi_mpu_read_by_type(x2, x3, x4);
		break;
	case EMIMPU_SLVERR:
	default:
		return op_id;
	}

	return rc;
}

uint64_t sip_emi_mpu_set_protection(unsigned int start, unsigned int end, unsigned int apc)
{
#ifdef DISABLE_EMI_MPU
	return MTK_SIP_E_SUCCESS;
#else
	unsigned int dgroup;
	unsigned int region;

	region = (start >> 24) & 0xFF;
	start &= 0x00FFFFFF;
	dgroup = (end >> 24) & 0xFF;
	end &= 0x00FFFFFF;

	if (region >= EMI_MPU_REGION_NUM || dgroup >= EMI_MPU_DGROUP_NUM)
		return MTK_SIP_E_INVALID_RANGE;

	/* Reject invalid ranges before changing software lock state. */
	if (start < DRAM_OFFSET || end < start)
		return MTK_SIP_E_INVALID_RANGE;

#if ENABLE_EMI_MPU_SW_LOCK
	if (region_lock_state[region] == 1)
		return MTK_SIP_E_PERMISSION_DENY;

	if ((dgroup == 0) && ((apc >> 31) & 0x1))
		region_lock_state[region] = 1;

	apc &= 0x00FFFFFF;
#else
	apc &= 0x80FFFFFF;
#endif

	start -= DRAM_OFFSET;
	end -= DRAM_OFFSET;

	mmio_write_32(EMI_MPU_SA(region), start);
	mmio_write_32(EMI_MPU_EA(region), end);
	mmio_write_32(EMI_MPU_APC(region, dgroup), apc);

#if defined(SUB_EMI_MPU_BASE)
	mmio_write_32(SUB_EMI_MPU_SA(region), start);
	mmio_write_32(SUB_EMI_MPU_EA(region), end);
	mmio_write_32(SUB_EMI_MPU_APC(region, dgroup), apc);
#endif
	return MTK_SIP_E_SUCCESS;
#endif
}

uint64_t sip_emi_mpu_clear_protection(unsigned int region)
{
	unsigned int dgroup;

	if  (region >= EMI_MPU_REGION_NUM)
		return MTK_SIP_E_INVALID_RANGE;

#if ENABLE_EMI_MPU_SW_LOCK
	if (region_lock_state[region] == 1)
		return MTK_SIP_E_PERMISSION_DENY;
#endif
	if (mmio_read_32(EMI_MPU_APC(region, 0)) & 0x80000000)
		return MTK_SIP_E_PERMISSION_DENY;

	for (dgroup = 0; dgroup < EMI_MPU_DGROUP_NUM; dgroup++)
		mmio_write_32(EMI_MPU_APC(region, dgroup), 0x0);
#if defined(SUB_EMI_MPU_BASE)
	for (dgroup = 0; dgroup < EMI_MPU_DGROUP_NUM; dgroup++)
		mmio_write_32(SUB_EMI_MPU_APC(region, dgroup), 0x0);
#endif

	mmio_write_32(EMI_MPU_SA(region), 0x0);
	mmio_write_32(EMI_MPU_EA(region), 0x0);
#if defined(SUB_EMI_MPU_BASE)
	mmio_write_32(SUB_EMI_MPU_SA(region), 0x0);
	mmio_write_32(SUB_EMI_MPU_EA(region), 0x0);
#endif
	return MTK_SIP_E_SUCCESS;
}

static int emi_mpu_access_forbidden(unsigned int offset)
{
	if ((offset >= EMI_MPU_START) && (offset <= EMI_MPU_END))
		return 0;
	else
		return 1;
}


uint64_t sip_emi_mpu_write(unsigned int offset, unsigned int reg_value)
{
	if (emi_mpu_access_forbidden(offset))
		return MTK_SIP_E_INVALID_RANGE;

	mmio_write_32(EMI_MPU_BASE + offset, reg_value);
	dsb();
#if defined(SUB_EMI_MPU_BASE)
	mmio_write_32(SUB_EMI_MPU_BASE + offset, reg_value);
	dsb();
#endif
	return MTK_SIP_E_SUCCESS;
}

uint64_t sip_emi_mpu_read(unsigned int offset)
{
	if (emi_mpu_access_forbidden(offset))
		return MTK_SIP_E_INVALID_RANGE;

	return (uint64_t) mmio_read_32(EMI_MPU_BASE + offset);
}

uint64_t emi_mpu_set_protection(struct emi_region_info_t *region_info)
{
	unsigned int start, end;
	int i;
	uint64_t rc;

	/* Validate the complete range before packing region and domain fields. */
	if (region_info == NULL || region_info->region >= EMI_MPU_REGION_NUM)
		return -1;
	if (region_info->end < region_info->start ||
	    (region_info->start >> EMI_MPU_ALIGN_BITS) < DRAM_OFFSET ||
	    (region_info->end >> EMI_MPU_ALIGN_BITS) > 0x00FFFFFFULL)
		return -1;

	start = (unsigned int)(region_info->start >> EMI_MPU_ALIGN_BITS) |
		(region_info->region << 24);

	for (i = EMI_MPU_DGROUP_NUM - 1; i >= 0; i--) {
		end = (unsigned int)(region_info->end >> EMI_MPU_ALIGN_BITS) |
			(i << 24);
		rc = sip_emi_mpu_set_protection(start, end, region_info->apc[i]);
		if (rc)
			return rc;
	}

	return 0;
}

