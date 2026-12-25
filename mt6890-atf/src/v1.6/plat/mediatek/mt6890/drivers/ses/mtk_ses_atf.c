/**
 * @file    mtk_ses_atf.c
 * @brief   Driver for embedded transient control
 *
 */
#include <delay_timer.h> /* for udelay */
#include <mtk_ses_atf.h>
#include <debug.h>
#include <spinlock.h>


/************************************************
 * Static Variable
 ************************************************
 */

int ses_control_set(unsigned int x1,
					unsigned int x2,
					unsigned int x3,
					unsigned int x4,
					unsigned int x5)
{
	int rc = 0;

	ses_dbg("CPU_SES set id(%u),x2(%u),x3(%u), x4(%u), x5(%u)\n",
			x1, x2, x3, x4, x5);

	switch (x1) {
	case MTK_SES_INIT:
		rc = ses_init();
		break;
	case MTK_SES_ENABLE:
		rc = ses_enable(x2, x3);
		break;
	case MTK_SES_COUNT:
		rc = ses_event_count(x2, x3);
		break;
	case MTK_SES_HWGATEPCT:
		rc = ses_hwgatepct(x2, x3, x4);
		break;
	case MTK_SES_STEPSTART:
		rc = ses_stepstart(x2, x3);
		break;
	case MTK_SES_STEPTIME:
		rc = ses_steptime(x2, x3);
		break;
	case MTK_SES_DLYFILT:
		rc = ses_dly_filt(x2, x3);
		break;
	case MTK_SES_STATUS:
		rc = ses_status_read(x2);
		break;
	case MTK_SES_VOLT_RATIO:
		rc = ses_volt_ratio(x2, x3, x4, x5);
		break;
	case MTK_SES_TRIM:
		rc = ses_trim(x2, x3);
		break;
	}
	return rc;
}

int ses_init(void)
{
	unsigned int RG_SESBG, SESTrim;
	int i;

	for (i = 0; i < 8; i++) {
		ses_write_bits(CPU0_SESV6_AO_REG2 + (i*2 << 8), 1, 0, 0);
		ses_write_bits(CPU0_SESV6_AO_REG0 + (i*2 << 8), 3, 0, 0);
	}
	/* DrpEn=0 */
	ses_write_bits(DSU_SESV6_AO_REG2, 1, 0, 0);
	/* TestMode=0 */
	ses_write_bits(DSU_SESV6_AO_REG0, 3, 0, 0);

	/* E-FUSE */
	RG_SESBG = ses_read(SESBG_EFUSE);
	ses_write(SESV6_BG_CTRL, RG_SESBG);
	if (RG_SESBG)
		ses_write_bits(SESV6_BG_CTRL, 1, 2, 1);

	for (i = 0; i < 4; i++) {
		SESTrim = ses_read_bits(CPU0_EFUSE + (i*4), 10, 0);
		SESTrim = SESTrim + (ses_read_bits(CPU0_EFUSE + (i*4), 5, 15) << 10);
		SESTrim = SESTrim + (ses_read_bits(CPU0_EFUSE + (i*4), 5, 10) << 15);
		ses_write((CPU0_SESV6_AO_REG1 + (i*2 << 8)), SESTrim);
	}

	for (i = 4; i < 8; i++) {
		SESTrim = ses_read(CPU0_EFUSE + (i*4));
		ses_write((CPU0_SESV6_AO_REG1 + (i*2 << 8)), SESTrim);
	}

	SESTrim = ses_read_bits(DSU_EFUSE + (i*4), 10, 0);
	SESTrim = SESTrim + (ses_read_bits(DSU_EFUSE + (i*4), 5, 15) << 10);
	SESTrim = SESTrim + (ses_read_bits(DSU_EFUSE + (i*4), 5, 10) << 15);
	ses_write((DSU_SESV6_AO_REG1 + (i*2 << 8)), SESTrim);

	for (i = 0; i < 8; i++) {
		ses_write_bits(CPU0_SESV6_AO_REG0 + (i*2 << 8), 2, 3, 0);
		ses_write(CPU0_SESV6_AO_REG2 + (i*2 << 8), ((8 << 12) | (8 << 7) | (15 << 2) | (0 << 1) | 0));
		ses_write(CPU0_SESV6_AO_REG3 + (i*2 << 8),
					((5 << 18) | (5 << 15) | (5 << 12) | (5 << 9) | (3 << 7) | 0));
		ses_write(CPU0_SESV6_AO_REG4 + (i*2 << 8), ((1 << 18) | (1 << 17) | (0 << 16) | (0 << 8) | 0));
		ses_write_bits(CPU0_SESV6_AO_REG2 + (i*2 << 8), 1, 0, DRP_EN);
	}
	/* VSENSEMUX0 =0 */
	ses_write_bits(DSU_SESV6_AO_REG0, 2, 3, 0);
	ses_write(DSU_SESV6_AO_REG2, ((8 << 12) | (8 << 7) | (15 << 2) | (0 << 1) | 0));
	ses_write(DSU_SESV6_AO_REG3, ((5 << 18) | (5 << 15) | (5 << 12) | (5 << 9) | (3 << 7) | 0));
	ses_write(DSU_SESV6_AO_REG4, ((1 << 18) | (1 << 17) | (0 << 16) | (0 << 8) | 0));

	/* DrpEn=1; */
	ses_write_bits(DSU_SESV6_AO_REG2, 1, 0, DRP_EN);

	return 1;
}


int ses_trim(unsigned int value, unsigned int ses_node)
{
	if (ses_node > SES_NUM)
		return -1;

	if (ses_node < 8)
		ses_write(CPU0_SESV6_AO_REG1 + (0x200 * ses_node), value);
	else if (ses_node == 8)
		ses_write(DSU_SESV6_AO_REG1 + (0x200 * ses_node), value);
	else if (ses_node == 9) {
		ses_write_bits(SESV6_BG_CTRL, 1, 2, 0);
		ses_write(SESV6_BG_CTRL, value);
		ses_write_bits(SESV6_BG_CTRL, 1, 2, 1);
	}

	return 1;
}

int ses_enable(unsigned int onOff, unsigned int ses_node)
{
	onOff = (onOff) ? 1 : 0;

	if (ses_node >= SES_NUM)
		return -1;

	if (ses_node != 8)
		ses_write_bits(CPU0_SESV6_AO_REG2 + (0x200 * ses_node), 1, 0, onOff);
	else
		ses_write_bits(DSU_SESV6_AO_REG2, 1, 0, onOff);

	return 1;
}

unsigned int ses_event_count(unsigned int ByteSel, unsigned int ses_node)
{
	unsigned int count = 0, i;

	if (ses_node >= SES_NUM)
		return 0;

	if (ByteSel > 4)
		return 0;

	if (ses_node != 8) {
		if (ByteSel != 4) {
			ses_write_bits(CPU0_SESV6_AO_REG4 + (0x200 * ses_node), 2, 18, (ByteSel & 0x03));
			ses_write_bits(CPU0_SESV6_AO_REG4 + (0x200 * ses_node), 1, 16, 1);
			count = ses_read_bits(CPU0_SESV6_AO_REG4 + (0x200 * ses_node), 8, 20);
			ses_write_bits(CPU0_SESV6_AO_REG4 + (0x200 * ses_node), 1, 16, 0);
		} else {
			ses_write_bits(CPU0_SESV6_AO_REG4 + (0x200 * ses_node), 1, 16, 1);
			for (i = 0; i < 4; i++) {
				ses_write_bits(CPU0_SESV6_AO_REG4 + (0x200 * ses_node), 2, 18, i);
				count += (ses_read_bits(CPU0_SESV6_AO_REG4 + (0x200 * ses_node), 8, 20) << (i*8));
			}
			ses_write_bits(CPU0_SESV6_AO_REG4 + (0x200 * ses_node), 1, 16, 0);
		}
	} else {
		if (ByteSel != 4) {
			ses_write_bits(DSU_SESV6_AO_REG4 + (0x200 * ses_node), 2, 18, (ByteSel & 0x03));
			ses_write_bits(DSU_SESV6_AO_REG4 + (0x200 * ses_node), 1, 16, 1);
			count = ses_read_bits(DSU_SESV6_AO_REG4 + (0x200 * ses_node), 8, 20);
			ses_write_bits(DSU_SESV6_AO_REG4 + (0x200 * ses_node), 1, 16, 0);
		} else {
			ses_write_bits(DSU_SESV6_AO_REG4 + (0x200 * ses_node), 1, 16, 1);
			for (i = 0; i < 4; i++) {
				ses_write_bits(DSU_SESV6_AO_REG4 + (0x200 * ses_node), 2, 18, i);
				count += (ses_read_bits(DSU_SESV6_AO_REG4 + (0x200 * ses_node), 8, 20) << (i*8));
			}
			ses_write_bits(DSU_SESV6_AO_REG4 + (0x200 * ses_node), 1, 16, 0);
		}
	}
	return count;

}

int ses_hwgatepct(unsigned int HwGateSel, unsigned int value, unsigned int ses_node)
{
	if (ses_node >= SES_NUM)
		return -1;

	if (ses_node != 8)
		ses_write_bits(CPU0_SESV6_AO_REG3 + (0x200 * ses_node), 3, (HwGateSel*3+9), value);
	else
		ses_write_bits(DSU_SESV6_AO_REG3 + (0x200 * ses_node), 3, (HwGateSel*3+9), value);

	return 1;
}

int ses_stepstart(unsigned int HwGateSel, unsigned int ses_node)
{
	if (ses_node >= SES_NUM)
		return -1;

	if (ses_node != 8)
		ses_write_bits(CPU0_SESV6_AO_REG3 + (0x200 * ses_node), 2, 7, HwGateSel);
	else
		ses_write_bits(DSU_SESV6_AO_REG3 + (0x200 * ses_node), 2, 7, HwGateSel);

	return 1;
}

int ses_steptime(unsigned int value, unsigned int ses_node)
{
	if (ses_node >= SES_NUM)
		return -1;

	if (ses_node != 8)
		ses_write_bits(CPU0_SESV6_AO_REG3 + (0x200 * ses_node), 7, 0, value);
	else
		ses_write_bits(DSU_SESV6_AO_REG3 + (0x200 * ses_node), 7, 0, value);

	return 1;
}

int ses_dly_filt(unsigned int value, unsigned int ses_node)
{
	if (ses_node >= SES_NUM)
		return -1;

	value = value & 0xFFFFFFFE;

	if (ses_node != 8)
		ses_write(CPU0_SESV6_AO_REG2 + (0x200 * ses_node), value);
	else
		ses_write(DSU_SESV6_AO_REG2 + (0x200 * ses_node), value);

	return 1;
}

int ses_status_read(unsigned int addr)
{
	if ((addr <= CPU7_SESV6_AO_REG4) && (addr >= SESV6_BG_CTRL))
		return ses_read(addr);
	else
		return 0;
}

int SES_DrpFreezeEvent(unsigned int ses_node, unsigned int Freeze)
{
	if (ses_node >= SES_NUM)
		return -1;

	if (ses_node != 8)
		ses_write_bits(CPU0_SESV6_AO_REG4 + (0x200 * ses_node), 1, 16, Freeze);
	else
		ses_write_bits(DSU_SESV6_AO_REG4, 1, 16, Freeze);

	return 0;
}

int SES_DrpHiLoCode(unsigned int ses_node,
					unsigned int Vset,
					unsigned int HiRatio,
					unsigned int LoRatio)
{

	unsigned int HiCode, LoCode;

	if (ses_node >= SES_NUM)
		return -1;

	if (HiRatio > 99)
		HiCode = ses_read_bits(CPU0_SESV6_AO_REG4 + (0x200 * ses_node), 8, 0);
	else
		HiCode = ((((Vset * (100 - HiRatio))/100) - 400) * 256)/800;

	if (LoRatio > 99)
		LoCode = ses_read_bits(CPU0_SESV6_AO_REG4 + (0x200 * ses_node), 8, 8);
	else
		LoCode = ((((Vset * (100 - LoRatio))/100) - 400) * 256)/800;

	if (ses_node != 8)
		ses_write_bits(CPU0_SESV6_AO_REG4 + (0x200 * ses_node),
					16, 0, ((LoCode << 8) | HiCode));
	else
		ses_write_bits(DSU_SESV6_AO_REG4, 16, 0, ((LoCode << 8) | HiCode));

	ses_dbg("SES%u, Vset= %u mV, HiRatio= %d%%, HiCode= %d, LoRatio = %d%%, LoCode= %d\n",
			ses_node, Vset, HiRatio, HiCode, LoRatio, LoCode);

	return 0;

}

int ses_volt_ratio(unsigned int Vset,
					unsigned int HiRatio,
					unsigned int LoRatio,
					unsigned int ses_node)
{
	SES_DrpFreezeEvent(ses_node, 1);
	SES_DrpHiLoCode(ses_node, Vset, HiRatio, LoRatio);
	SES_DrpFreezeEvent(ses_node, 0);

	return 0;
}
