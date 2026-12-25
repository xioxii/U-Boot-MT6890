#include <stdint.h>
#include <platform_def.h>
#include <chip_sw_ver.h>
#include <mmio.h>

#define CHIP_SW_VER_E1_REGVAL	0x0
#define CHIP_SW_VER_E2_REGVAL	0x1
enum chip_ver_t mt_get_chip_sw_ver(void)
{
	enum chip_ver_t sw_ver;
	uint32_t ver;

	ver = mmio_read_32(AP_SW_VER);
	switch (ver) {
	case CHIP_SW_VER_E1_REGVAL:
		sw_ver = CHIP_SW_VER_E1;
		break;
	case CHIP_SW_VER_E2_REGVAL:
		sw_ver = CHIP_SW_VER_E2;
		break;
	default:
		sw_ver = CHIP_SW_VER_UNKNOWN;
	}
	return sw_ver;
}
