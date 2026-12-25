#include <debug.h>
#include <mmio.h>
#include <mtk_sip_svc.h>
#include <platform_def.h>
#include <rng.h>
#include <spinlock.h>

#define MTK_SEC_RNG_MAGIC	(0x74726e67)
#define MTK_HACC_RNG_SUPPORT	0

static spinlock_t rng_lock;

#if MTK_HACC_RNG_SUPPORT
static uint32_t plat_get_prng(uint32_t *seed, uint32_t *rand)
{
	if (seed == NULL || rand == NULL)
		return MTK_SIP_E_INVALID_PARAM;

	mmio_write_32(HACC_RNG_IV0, seed[0]);
	mmio_write_32(HACC_RNG_IV1, seed[1]);
	mmio_write_32(HACC_RNG_IV2, seed[2]);
	mmio_write_32(HACC_RNG_IV3, seed[3]);

	/* Check if AES is idle */
	while (0 == (mmio_read_32(HACC_ACON2) & HACC_AES_RDY))
		;

	/* seitch AES engine for RNG generation */
	mmio_write_32(HACC_RCON, HACC_RNG_MODE_EN);

	/* RNG from IV */
	mmio_write_32(HACC_RCON, HACC_RNG_SRC_IV | HACC_RNG_SRC_EN);

	/* enable PRNG generation */
	mmio_write_32(HACC_RCON2, HACC_RNG_START);

	/* check PRNG generation is complete */
	while (0 == (mmio_read_32(HACC_RCON2) & HACC_RNG_RDY))
		;

	/* Read PRNG */
	rand[0] = mmio_read_32(HACC_RNG_OUT0);
	rand[1] = mmio_read_32(HACC_RNG_OUT1);
	rand[2] = mmio_read_32(HACC_RNG_OUT2);
	rand[3] = mmio_read_32(HACC_RNG_OUT3);

	/* Switch HACC to AES encryption mode */
	while (0 == (mmio_read_32(HACC_ACON2) & HACC_AES_RDY))
		;

	mmio_write_32(HACC_RCON, HACC_RNG_MODE_DIS);

	return 0;
}
#endif

static uint32_t plat_trng_prng(uint32_t *rand)
{
	uint32_t seed[4] = {0};
	uint32_t value;

	if (rand == NULL)
		return MTK_SIP_E_INVALID_PARAM;

	/* ungate */
	mmio_write_32(TRNG_PDN_CLR, TRNG_PDN_VALUE);

	/* read random data once and drop it */
	value = mmio_read_32(TRNG_DATA);

	/* enable von-neumann extractor */
	mmio_setbits_32(TRNG_CONF, TRNG_CONF_VON_EN);

	/* start */
	value = mmio_read_32(TRNG_CTRL);
	value |= TRNG_CTRL_START;
	mmio_write_32(TRNG_CTRL, value);

	/* get seeds from trng */
	for (int i = 0; i < 4; i++) {
		while (0 == (mmio_read_32(TRNG_CTRL) & TRNG_CTRL_RDY))
			;
		seed[i] = mmio_read_32(TRNG_DATA);
	}

	/* stop */
	value = mmio_read_32(TRNG_CTRL);
	value &= ~TRNG_CTRL_START;
	mmio_write_32(TRNG_CTRL, value);

	/* gate */
	mmio_write_32(TRNG_PDN_SET, TRNG_PDN_VALUE);

#if MTK_HACC_RNG_SUPPORT
	/* get random number from prng */
	plat_get_prng(seed, rand);
#else
	for (int i = 0; i < 4; i++)
		rand[i] = seed[i];
#endif
	return 0;
}

static uint32_t plat_get_true_rnd(uint32_t *val, uint32_t num)
{
	uint32_t rand[4] = {0};
	uint32_t ret;

	if (val == NULL || num > 4)
		return MTK_SIP_E_INVALID_PARAM;

	spin_lock(&rng_lock);
	ret = plat_trng_prng(rand);
	spin_unlock(&rng_lock);

	for (int i = 0; i < num; i++)
		val[i] = rand[i];

	return ret;
}

/**
 * plat_get_rnd - get 32-bit random number data which is used from LK/TEE
 * output - val: output buffer contains 32-bit rnd
 *
 */
uint32_t plat_get_rnd(uint32_t *val)
{
	uint32_t ret;

	if (val == NULL)
		return MTK_SIP_E_INVALID_PARAM;

	ret = plat_get_true_rnd(val, 1);
	return ret;
}

/**
 * plat_get_rnd_4 - get 4 32-bit random number data which is used from linux
 * input - x1: trng magic number
 * output - val0, val1, val2, val3: output buffer contains 32-bit rnd
 *
 */
uint32_t plat_get_rnd_4(uint32_t x1, uint32_t *val0, uint32_t *val1,
		uint32_t *val2, uint32_t *val3)
{
	uint32_t value[4] = {0};
	uint32_t ret;

	if (val0 == NULL || val1 == NULL || val2 == NULL || val3 == NULL)
		return MTK_SIP_E_INVALID_PARAM;

	if (x1 == MTK_SEC_RNG_MAGIC) {
		ret = plat_get_true_rnd(value, 4);
		*val0 = value[0];
		*val1 = value[1];
		*val2 = value[2];
		*val3 = value[3];

		if (ret)
			ERROR("%s failed, ret:0x%x\n", __func__, ret);

		return ret;
	}

	ERROR("%s: Wrong magic number:0x%x\n", __func__, x1);

	return MTK_SIP_E_INVALID_PARAM;
}
