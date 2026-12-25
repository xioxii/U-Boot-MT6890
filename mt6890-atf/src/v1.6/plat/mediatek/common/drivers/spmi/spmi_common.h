#ifndef __SPMI_COMMON_H__
#define __SPMI_COMMON_H__

#include <pmif_common.h>
#include <stdint.h>

/* enum marco for cmd/channel */
enum spmi_master {
	SPMI_MASTER_0 = 0,
	SPMI_MASTER_1,
	SPMI_MASTER_P_1,
	SPMI_MASTER_MAX
};

enum spmi_slave {
	SPMI_SLAVE_0 = 0,
	SPMI_SLAVE_1,
	SPMI_SLAVE_2,
	SPMI_SLAVE_3,
	SPMI_SLAVE_4,
	SPMI_SLAVE_5,
	SPMI_SLAVE_6,
	SPMI_SLAVE_7,
	SPMI_SLAVE_8,
	SPMI_SLAVE_9,
	SPMI_SLAVE_10,
	SPMI_SLAVE_11,
	SPMI_SLAVE_12,
	SPMI_SLAVE_13,
	SPMI_SLAVE_14,
	SPMI_SLAVE_15,
	SPMI_MAX_SLAVE_ID
};

struct spmi_device {
	int slvid;
	int grpiden;
	int mstid;
	uint16_t hwcid_addr;
	uint8_t hwcid_val;
	uint16_t swcid_addr;
	uint8_t swcid_val;
	uint16_t wpk_key_addr;
	uint8_t wpk_key_val;
	uint8_t wpk_key_h_val;
	uint16_t tma_key_addr;
	uint8_t tma_key_val;
	uint8_t tma_key_h_val;
	struct pmif *pmif_arb;
};

/* external API */
int spmi_register_zero_write(struct spmi_device *dev, uint8_t data);
int spmi_register_read(struct spmi_device *dev, uint8_t addr, uint8_t *buf);
int spmi_register_write(struct spmi_device *dev, uint8_t addr, uint8_t data);
int spmi_ext_register_read(struct spmi_device *dev, uint8_t addr, uint8_t *buf,
			   uint8_t len);
int spmi_ext_register_write(struct spmi_device *dev, uint8_t addr,
			    const uint8_t *buf, uint8_t len);
int spmi_ext_register_readl(struct spmi_device *dev, uint16_t addr,
			    uint8_t *buf, uint8_t len);
int spmi_ext_register_writel(struct spmi_device *dev, uint16_t addr,
			     const uint8_t *buf, uint8_t len);
int spmi_ext_register_readl_field(struct spmi_device *dev, uint16_t addr,
				  uint8_t *buf, uint16_t mask, uint16_t shift);
int spmi_ext_register_writel_field(struct spmi_device *dev, uint16_t addr,
				   uint8_t data, uint16_t mask, uint16_t shift);
struct spmi_device *get_spmi_device(int mstid, int slvid);
int spmi_device_register(struct spmi_device *platform_spmi_dev, int num_devs);

#endif
