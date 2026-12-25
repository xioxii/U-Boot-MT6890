/**
 * @file    mtk_koro.c
 * @brief   Driver for embedded transient control
 *
 */
#include <delay_timer.h> /* for udelay */
#include <cpu.h>
#include <debug.h>
#include <spinlock.h>

/************************************************
 * bit operation
************************************************/
#undef  BIT
#define BIT(bit)	(1U << (bit))

#define MSB(range)	(1 ? range)
#define LSB(range)	(0 ? range)
/**
 * Genearte a mask wher MSB to LSB are all 0b1
 * @r:	Range in the form of MSB:LSB
 */
#define BITMASK(r)	\
	(((unsigned int) -1 >> (31 - MSB(r))) & ~((1U << LSB(r)) - 1))

/**
 * Set value at MSB:LSB. For example, BITS(7:3, 0x5A)
 * will return a value where bit 3 to bit 7 is 0x5A
 * @r:	Range in the form of MSB:LSB
 */
/* BITS(MSB:LSB, value) => Set value at MSB:LSB  */
#define BITS(r, val)	((val << LSB(r)) & BITMASK(r))

#define GET_BITS_VAL(_bits_, _val_)   (((_val_) & (BITMASK(_bits_))) >> ((0) ? _bits_))

/************************************************
 * REG ACCESS
************************************************/
#define koro_read(addr) mmio_read_32(addr)
#define koro_read_field(addr, range)	\
	((koro_read(addr) & BITMASK(range)) >> LSB(range))
#define koro_write(addr, val) mmio_write_32(addr, val)

static void koro_disable(void)
{
	unsigned int status = 0;

	status = koro_read(KORO_CPC_FLOW_CTRL_CFG);
	INFO("ATF read KORO_CPC_FLOW_CTRL_RG 1 = %08x\n", status);
	koro_write(KORO_CPC_FLOW_CTRL_CFG, status & ~(1 << 17));
	INFO("ATF read KORO_CPC_FLOW_CTRL_RG 2 = %08x\n", koro_read(KORO_CPC_FLOW_CTRL_CFG));
}

unsigned int mcusys_cpu(unsigned int x1, unsigned int x2, unsigned int x3, unsigned int x4)
{
	unsigned int status = 0;

	switch (x1) {
	case KORO_DISABLE:
		koro_disable();
		status = KORO_DISABLE;
		break;
	default:
		INFO("case index 0x%x is not support!(0x%08x, 0x%08x, 0x%08x)\n",
			x1, x2, x3, x4);
	}

	return status;
}

