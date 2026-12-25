#ifndef __PMIF_COMMON_H__
#define __PMIF_COMMON_H__

#include <pmif.h>
#include <stdint.h>

struct pmif {
	int (*read_cmd)(uint8_t opc, uint8_t sid, uint16_t addr, uint8_t *buf,
			uint8_t len);
	int (*write_cmd)(uint8_t opc, uint8_t sid, uint16_t addr,
			 const uint8_t *buf, uint8_t len);
};

int pmif_spmi_read_cmd(uint8_t opc, uint8_t sid, uint16_t addr, uint8_t *buf,
		       uint8_t len);
int pmif_spmi_write_cmd(uint8_t opc, uint8_t sid, uint16_t addr,
			const uint8_t *buf, uint8_t len);
void platform_pmif_spmi_init(void);

#endif
