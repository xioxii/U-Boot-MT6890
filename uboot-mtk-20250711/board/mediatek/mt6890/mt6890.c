// SPDX-License-Identifier: GPL-2.0
/*
 * MediaTek MT6890 Telstra 5G Modem 2 (evb6890v1_64_cpe) board support.
 *
 * The vendor boot chain starts U-Boot as an AArch32 payload at 0x44000000.
 * U-Boot loads the Android v2 boot image from the selected boot slot, unpacks
 * the arm64 Linux kernel and fixes up the device tree. The final handoff to
 * the 64-bit kernel is performed by MT6890 BL31 through the MediaTek SMC
 * interface, matching the existing LK boot contract.
 */

#include <android_image.h>
#include <asm/unaligned.h>
#include <asm/u-boot-arm.h>
#include <blk.h>
#include <command.h>
#include <common.h>
#include <cpu_func.h>
#include <dt_table.h>
#include <env.h>
#include <fdt_support.h>
#include <gzip.h>
#include <hang.h>
#include <image.h>
#include <linux/arm-smccc.h>
#include <linux/libfdt.h>
#include <linux/types.h>
#include <mapmem.h>
#include <part.h>
#include <vsprintf.h>

#define MT6890_BOOT_BUF_ADDR		0x44800000UL
#define MT6890_BOOT_PART_MAX_SIZE	(32U * 1024U * 1024U)
#define MT6890_KERNEL_ADDR		0x40080000UL
#define MT6890_KERNEL_MAX_SIZE		0x2800000U
#define MT6890_DTB_ADDR			0x42f00000UL
#define MT6890_DTB_MAX_SIZE		0x100000U
#define MT6890_ARM64_TEXT_MAGIC_OFFSET	0x38
#define MT6890_MTK_SIP_KERNEL_BOOT_AARCH32	0x82000115UL
#define MT6890_DRAM_BASE		0x40000000ULL
#define MT6890_DRAM_SIZE		0x80000000ULL

/* Boot image fields verified on the live MT6890 device. */
#define MT6890_BOOT_PAGE_SIZE_MIN	2048U
#define MT6890_BOOT_PAGE_SIZE_MAX	65536U

/* A/B boot control record in the misc partition (verified on live device). */
#define MT6890_MISC_BOOTCTRL_OFFSET	2048U
#define MT6890_BOOTCTRL_SIZE		16U
#define MT6890_BOOTCTRL_MAGIC		0x30424100U
#define MT6890_BOOTCTRL_DEFAULT_PRIO	15U
#define MT6890_BOOTCTRL_DEFAULT_TRIES	3U

struct mt6890_bootctrl {
	u8 priority_a;
	u8 tries_a;
	u8 success_a;
	u8 up_a;
	u8 priority_b;
	u8 tries_b;
	u8 success_b;
	u8 up_b;
};

/*
 * Reserved-memory nodes created by the stock LK mblock allocator and consumed
 * by the Linux kernel (including ccci_util, ramoops, ATF/AEE and tinysys).
 * Keep the exact node names/compatibles/ranges; some MTK kernel patches look
 * them up by exact name (mblock-15-ccci_tag_mem, mblock-17-md_smem_ncache,
 * mblock-18-md_smem_cache).
 */
struct mt6890_mblock {
	const char *name;
	const char *compatible;
	u64 base;
	u64 size;
	bool no_map;
};

static const struct mt6890_mblock mt6890_mblocks[] = {
	{ "mblock-1-dramc-rk0", "mediatek,dramc-rk0",
	  0xbffff000ULL, 0x1000ULL, true },
	{ "mblock-2-emi_mbist_buf", "mediatek,emi_mbist_buf",
	  0x7ffff000ULL, 0x1000ULL, true },
	{ "mblock-3-log_store", "mediatek,log_store",
	  0x7ffbf000ULL, 0x40000ULL, false },
	{ "mblock-4-atf-reserved", "mediatek,atf-reserved",
	  0x42c00000ULL, 0x200000ULL, true },
	{ "mblock-5-atf-log-reserved", "mediatek,atf-log-reserved",
	  0x43e00000ULL, 0x40000ULL, true },
	{ "mblock-6-SSPM-reserved", "mediatek,SSPM-reserved",
	  0x7feb0000ULL, 0x100000ULL, true },
	{ "mblock-7-MCUPM-reserved", "mediatek,MCUPM-reserved",
	  0x7fdb0000ULL, 0x100000ULL, true },
	{ "mblock-8-PICACHU", "mediatek,PICACHU",
	  0x5ff00000ULL, 0x80000ULL, true },
	{ "mblock-9-pstore", "mediatek,pstore",
	  0x42880000ULL, 0xe0000ULL, true },
	{ "mblock-10-minirdump", "mediatek,minirdump",
	  0x42960000ULL, 0x10000ULL, true },
	{ "mblock-11-pl-drambuf", "mediatek,pl-drambuf",
	  0x42a00000ULL, 0x100000ULL, false },
	{ "mblock-12-pl-boottag", "mediatek,pl-boottag",
	  0x42b00000ULL, 0x100000ULL, false },
	{ "mblock-13-aee-lk", "mediatek,aee-lk",
	  0x43000000ULL, 0x200000ULL, false },
	{ "mblock-14-atf-ramdump-memory", "mediatek,atf-ramdump-memory",
	  0xbff70000ULL, 0x80000ULL, true },
	{ "mblock-15-ccci_tag_mem", "mediatek,ccci_tag_mem",
	  0xbff60000ULL, 0x10000ULL, false },
	{ "mblock-16-md1rom", "mediatek,md1rom",
	  0xae000000ULL, 0x10000000ULL, false },
	{ "mblock-17-md_smem_ncache", "mediatek,md_smem_ncache",
	  0x8e000000ULL, 0x500000ULL, true },
	{ "mblock-18-md_smem_cache", "mediatek,md_smem_cache",
	  0x86000000ULL, 0x67a0000ULL, true },
	{ "mblock-19-MEDMCU-reserved", "mediatek,MEDMCU-reserved",
	  0x9ff00000ULL, 0x40000ULL, true },
};

static const u8 mt6890_arm64_magic[4] = { 'A', 'R', 'M', 0x64 };

int board_init(void)
{
	return 0;
}

static bool mt6890_is_memory_node(const char *name)
{
	if (!name)
		return false;

	return !strcmp(name, "memory") || !strncmp(name, "memory@", 7);
}

static int mt6890_validate_boot_image(const struct andr_boot_img_hdr_v0 *hdr,
				      u32 read_size,
				      struct andr_image_data *data)
{
	u64 buf_start = (u64)(ulong)hdr;
	u64 buf_end = buf_start + read_size;
	u32 page_size = hdr->page_size;

	if (memcmp(hdr->magic, ANDR_BOOT_MAGIC, ANDR_BOOT_MAGIC_SIZE)) {
		printf("mtkboot: invalid Android boot magic\n");
		return -EINVAL;
	}

	if (hdr->header_version != 2) {
		printf("mtkboot: unsupported boot header version %u\n",
		       hdr->header_version);
		return -EINVAL;
	}

	if (page_size < MT6890_BOOT_PAGE_SIZE_MIN ||
	    page_size > MT6890_BOOT_PAGE_SIZE_MAX ||
	    (page_size & (page_size - 1))) {
		printf("mtkboot: invalid page size %u\n", page_size);
		return -EINVAL;
	}

	if (hdr->header_size < sizeof(*hdr) || hdr->header_size > page_size) {
		printf("mtkboot: invalid header size %u\n", hdr->header_size);
		return -EINVAL;
	}

	if (!hdr->kernel_size || !hdr->dtb_size) {
		printf("mtkboot: missing kernel or DTB\n");
		return -EINVAL;
	}

	if (hdr->ramdisk_size || hdr->second_size ||
	    hdr->recovery_dtbo_size) {
		printf("mtkboot: unsupported ramdisk/second/recovery section\n");
		return -EINVAL;
	}

	if (hdr->kernel_addr != MT6890_KERNEL_ADDR ||
	    hdr->tags_addr != MT6890_DTB_ADDR) {
		printf("mtkboot: unexpected load addresses kernel=0x%x dtb=0x%x\n",
		       hdr->kernel_addr, hdr->tags_addr);
		return -EINVAL;
	}

	if (hdr->kernel_size > MT6890_BOOT_PART_MAX_SIZE ||
	    hdr->dtb_size > MT6890_DTB_MAX_SIZE) {
		printf("mtkboot: component size out of range\n");
		return -EINVAL;
	}

	if (!android_image_get_data(hdr, NULL, data))
		return -EINVAL;

	if (data->header_version != 2 || !data->kernel_size ||
	    !data->dtb_size) {
		printf("mtkboot: parsed boot image is incomplete\n");
		return -EINVAL;
	}

	if (!data->boot_img_total_size ||
	    data->boot_img_total_size > read_size ||
	    data->boot_img_total_size > MT6890_BOOT_PART_MAX_SIZE) {
		printf("mtkboot: boot image size %u exceeds partition data %u\n",
		       data->boot_img_total_size, read_size);
		return -EINVAL;
	}

	if (data->kernel_ptr < buf_start ||
	    (u64)data->kernel_ptr + data->kernel_size >
		    buf_start + data->boot_img_total_size ||
	    (u64)data->kernel_ptr + data->kernel_size > buf_end) {
		printf("mtkboot: kernel range outside boot image\n");
		return -EINVAL;
	}

	if (data->dtb_ptr < buf_start ||
	    (u64)data->dtb_ptr + data->dtb_size >
		    buf_start + data->boot_img_total_size ||
	    (u64)data->dtb_ptr + data->dtb_size > buf_end) {
		printf("mtkboot: DTB range outside boot image\n");
		return -EINVAL;
	}

	return 0;
}

static int mt6890_find_fdt(const void *dtb_region, u32 dtb_region_size,
			   const void **fdt_out)
{
	const u8 *region = dtb_region;
	u32 magic;
	u32 total_size, header_size, entry_size, entry_count;
	u32 entries_offset, version;
	u32 dt_size, dt_offset;
	u32 fdt_size;
	int ret;

	if (dtb_region_size < sizeof(u32)) {
		printf("mtkboot: DTB region too small\n");
		return -EINVAL;
	}

	magic = get_unaligned_be32(region);

	if (magic == DT_TABLE_MAGIC) {
		if (dtb_region_size < sizeof(struct dt_table_header)) {
			printf("mtkboot: DT table header truncated\n");
			return -EINVAL;
		}

		total_size = get_unaligned_be32(region + 4);
		header_size = get_unaligned_be32(region + 8);
		entry_size = get_unaligned_be32(region + 12);
		entry_count = get_unaligned_be32(region + 16);
		entries_offset = get_unaligned_be32(region + 20);
		version = get_unaligned_be32(region + 28);

		if (version != DT_TABLE_DEFAULT_VERSION) {
			printf("mtkboot: unsupported DT table version %u\n",
			       version);
			return -EINVAL;
		}

		if (header_size < sizeof(struct dt_table_header) ||
		    total_size < header_size || total_size > dtb_region_size) {
			printf("mtkboot: invalid DT table header size\n");
			return -EINVAL;
		}

		if (entry_size < sizeof(struct dt_table_entry) ||
		    !entry_count) {
			printf("mtkboot: invalid DT table entries\n");
			return -EINVAL;
		}

		if (entries_offset < header_size ||
		    (u64)entries_offset + (u64)entry_count * entry_size >
			    total_size) {
			printf("mtkboot: DT table entries out of range\n");
			return -EINVAL;
		}

		dt_size = get_unaligned_be32(region + entries_offset);
		dt_offset = get_unaligned_be32(region + entries_offset + 4);

		if (!dt_size || dt_size < sizeof(struct fdt_header) ||
		    dt_size > MT6890_DTB_MAX_SIZE ||
		    dt_offset < header_size ||
		    (u64)dt_offset + dt_size > total_size ||
		    (u64)dt_offset + dt_size > dtb_region_size) {
			printf("mtkboot: invalid DT table entry\n");
			return -EINVAL;
		}

		ret = fdt_check_header(region + dt_offset);
		if (ret) {
			printf("mtkboot: invalid FDT in DT table: %s\n",
			       fdt_strerror(ret));
			return ret;
		}

		fdt_size = fdt_totalsize(region + dt_offset);
		if (fdt_size > dt_size || fdt_size > MT6890_DTB_MAX_SIZE) {
			printf("mtkboot: FDT larger than DT table entry\n");
			return -EINVAL;
		}

		*fdt_out = region + dt_offset;
		return 0;
	}

	if (dtb_region_size < sizeof(struct fdt_header)) {
		printf("mtkboot: DTB region too small for FDT header\n");
		return -EINVAL;
	}

	ret = fdt_check_header(region);
	if (ret) {
		printf("mtkboot: no valid FDT or DT table: %s\n",
		       fdt_strerror(ret));
		return ret;
	}

	fdt_size = fdt_totalsize(region);
	if (fdt_size > dtb_region_size || fdt_size > MT6890_DTB_MAX_SIZE) {
		printf("mtkboot: direct FDT exceeds DTB region\n");
		return -EINVAL;
	}

	*fdt_out = region;
	return 0;
}

static int mt6890_set_memory_reg(void *fdt, int node, const u32 *reg,
				 int reg_bytes)
{
	int len;
	const char *device_type;
	int ret;

	ret = fdt_setprop(fdt, node, "reg", reg, reg_bytes);
	if (ret)
		return ret;

	device_type = fdt_getprop(fdt, node, "device_type", &len);
	if (!device_type || len != sizeof("memory") ||
	    memcmp(device_type, "memory", sizeof("memory"))) {
		ret = fdt_setprop_string(fdt, node, "device_type", "memory");
		if (ret)
			return ret;
	}

	return 0;
}

static int mt6890_fdt_fixup_memory(void *fdt)
{
	u32 reg[4];
	int root, node, addr_cells, size_cells, reg_cells = 0;
	int exact_memory = -1, fallback_memory = -1;
	bool updated_reg = false;
	const u64 base = MT6890_DRAM_BASE;
	const u64 size = MT6890_DRAM_SIZE;
	int ret;

	root = fdt_path_offset(fdt, "/");
	if (root < 0)
		return root;

	addr_cells = fdt_address_cells(fdt, root);
	size_cells = fdt_size_cells(fdt, root);
	if (addr_cells < 1 || addr_cells > 2 ||
	    size_cells < 1 || size_cells > 2) {
		printf("mtkboot: unsupported root memory cell counts %d/%d\n",
		       addr_cells, size_cells);
		return -FDT_ERR_BADNCELLS;
	}

	if (addr_cells == 1) {
		reg[reg_cells++] = cpu_to_fdt32((u32)base);
	} else {
		reg[reg_cells++] = cpu_to_fdt32((u32)(base >> 32));
		reg[reg_cells++] = cpu_to_fdt32((u32)base);
	}

	if (size_cells == 1) {
		reg[reg_cells++] = cpu_to_fdt32((u32)size);
	} else {
		reg[reg_cells++] = cpu_to_fdt32((u32)(size >> 32));
		reg[reg_cells++] = cpu_to_fdt32((u32)size);
	}

	/*
	 * Normalize every existing memory node which carries reg. Some DTBs
	 * (including the live old-LK tree) contain both /memory and
	 * /memory@40000000; Linux may use any of them.
	 */
	fdt_for_each_subnode(node, fdt, root) {
		const char *name = fdt_get_name(fdt, node, NULL);

		if (!mt6890_is_memory_node(name))
			continue;

		if (fdt_getprop(fdt, node, "reg", NULL)) {
			ret = mt6890_set_memory_reg(fdt, node, reg,
						    reg_cells * sizeof(u32));
			if (ret)
				return ret;
			updated_reg = true;
			continue;
		}

		if (!strcmp(name, "memory")) {
			if (exact_memory < 0)
				exact_memory = node;
		} else if (fallback_memory < 0) {
			fallback_memory = node;
		}
	}

	if (updated_reg)
		return 0;

	/* Otherwise add reg to /memory, or to the first memory@... node. */
	if (exact_memory < 0)
		exact_memory = fallback_memory;

	if (exact_memory >= 0)
		return mt6890_set_memory_reg(fdt, exact_memory, reg,
					     reg_cells * sizeof(u32));

	node = fdt_add_subnode(fdt, root, "memory");
	if (node < 0)
		return node;

	return mt6890_set_memory_reg(fdt, node, reg, reg_cells * sizeof(u32));
}

static int mt6890_fdt_disable_modem(void *fdt)
{
	int node = -1;

	/*
	 * Stock LK preloads md1rom/md1dsp and publishes ccci,modem_info_v2 plus
	 * matching shared-memory tags. U-Boot does not implement that handoff,
	 * so remove any stale modem metadata which could otherwise make the
	 * kernel drive uninitialised modem hardware.
	 */
	for (;;) {
		node = fdt_node_offset_by_compatible(fdt, node,
						     "mediatek,mddriver");
		if (node == -FDT_ERR_NOTFOUND)
			return 0;
		if (node < 0)
			return node;

		if (fdt_getprop(fdt, node, "ccci,modem_info_v2", NULL)) {
			int ret = fdt_delprop(fdt, node, "ccci,modem_info_v2");

			if (ret)
				return ret;
		}
		if (fdt_getprop(fdt, node, "ccci,modem_info", NULL)) {
			int ret = fdt_delprop(fdt, node, "ccci,modem_info");

			if (ret)
				return ret;
		}
		if (fdt_getprop(fdt, node, "atag,mdinfo", NULL)) {
			int ret = fdt_delprop(fdt, node, "atag,mdinfo");

			if (ret)
				return ret;
		}
	}
}

static int mt6890_fdt_add_mblocks(void *fdt)
{
	int root, resmem, node;
	int addr_cells, size_cells, i;
	int ret;

	root = fdt_path_offset(fdt, "/");
	if (root < 0)
		return root;

	resmem = fdt_path_offset(fdt, "/reserved-memory");
	if (resmem < 0) {
		resmem = fdt_add_subnode(fdt, root, "reserved-memory");
		if (resmem < 0)
			return resmem;

		ret = fdt_setprop_u32(fdt, resmem, "#address-cells", 2);
		if (ret)
			return ret;
		ret = fdt_setprop_u32(fdt, resmem, "#size-cells", 2);
		if (ret)
			return ret;
		ret = fdt_setprop(fdt, resmem, "ranges", NULL, 0);
		if (ret)
			return ret;
	}

	addr_cells = fdt_address_cells(fdt, resmem);
	if (addr_cells < 0)
		addr_cells = fdt_address_cells(fdt, root);
	size_cells = fdt_size_cells(fdt, resmem);
	if (size_cells < 0)
		size_cells = fdt_size_cells(fdt, root);

	if (addr_cells < 1 || addr_cells > 2 ||
	    size_cells < 1 || size_cells > 2) {
		printf("mtkboot: unsupported reserved-memory cell counts %d/%d\n",
		       addr_cells, size_cells);
		return -FDT_ERR_BADNCELLS;
	}

	for (i = 0; i < ARRAY_SIZE(mt6890_mblocks); i++) {
		const struct mt6890_mblock *mb = &mt6890_mblocks[i];
		u32 reg[4];
		int cells = 0;

		node = fdt_subnode_offset(fdt, resmem, mb->name);
		if (node == -FDT_ERR_NOTFOUND) {
			node = fdt_add_subnode(fdt, resmem, mb->name);
			if (node < 0)
				return node;
		} else if (node < 0) {
			return node;
		}

		if (addr_cells == 2)
			reg[cells++] = cpu_to_fdt32((u32)(mb->base >> 32));
		reg[cells++] = cpu_to_fdt32((u32)mb->base);
		if (size_cells == 2)
			reg[cells++] = cpu_to_fdt32((u32)(mb->size >> 32));
		reg[cells++] = cpu_to_fdt32((u32)mb->size);

		ret = fdt_setprop_string(fdt, node, "compatible", mb->compatible);
		if (ret)
			return ret;
		ret = fdt_setprop_string(fdt, node, "name", mb->name);
		if (ret)
			return ret;
		ret = fdt_setprop(fdt, node, "reg", reg, cells * sizeof(u32));
		if (ret)
			return ret;

		if (mb->no_map) {
			ret = fdt_setprop(fdt, node, "no-map", NULL, 0);
			if (ret)
				return ret;
		} else if (fdt_getprop(fdt, node, "no-map", NULL)) {
			ret = fdt_delprop(fdt, node, "no-map");
			if (ret)
				return ret;
		}
	}

	printf("mtkboot: reserved-memory mblocks updated (%d nodes)\n",
	       (int)ARRAY_SIZE(mt6890_mblocks));
	return 0;
}

static void mt6890_bootctrl_defaults(struct mt6890_bootctrl *ctrl)
{
	memset(ctrl, 0, sizeof(*ctrl));
	ctrl->priority_a = MT6890_BOOTCTRL_DEFAULT_PRIO;
	ctrl->tries_a = MT6890_BOOTCTRL_DEFAULT_TRIES;
	ctrl->priority_b = MT6890_BOOTCTRL_DEFAULT_PRIO;
	ctrl->tries_b = MT6890_BOOTCTRL_DEFAULT_TRIES;
}

static int mt6890_bootctrl_parse(const u8 *raw, struct mt6890_bootctrl *ctrl)
{
	mt6890_bootctrl_defaults(ctrl);

	if (get_unaligned_le32(raw) != MT6890_BOOTCTRL_MAGIC)
		return -EINVAL;

	ctrl->priority_a = raw[8];
	ctrl->tries_a = raw[9];
	ctrl->success_a = raw[10];
	ctrl->up_a = raw[11];
	ctrl->priority_b = raw[12];
	ctrl->tries_b = raw[13];
	ctrl->success_b = raw[14];
	ctrl->up_b = raw[15];

	return 0;
}

static const char *mt6890_bootctrl_select(const struct mt6890_bootctrl *ctrl)
{
	if (ctrl->priority_a >= ctrl->priority_b)
		return "boot_a";
	return "boot_b";
}

static const char *mt6890_read_misc_slot(struct blk_desc *desc)
{
	struct disk_partition part;
	struct mt6890_bootctrl ctrl;
	static u8 misc_buf[8192] __aligned(512);
	u32 offset = MT6890_MISC_BOOTCTRL_OFFSET;
	u32 blk_size, blk_off, blk_count, in_blk;
	const u8 *raw;
	ulong blks;
	int ret;

	ret = part_get_info_by_name(desc, "misc", &part);
	if (ret < 0) {
		printf("mtkboot: misc partition not found (%d); default boot_a\n",
		       ret);
		mt6890_bootctrl_defaults(&ctrl);
		return mt6890_bootctrl_select(&ctrl);
	}

	blk_size = part.blksz;
	if (!blk_size || blk_size > sizeof(misc_buf) / 2) {
		printf("mtkboot: invalid misc block size %u; default boot_a\n",
		       blk_size);
		mt6890_bootctrl_defaults(&ctrl);
		return mt6890_bootctrl_select(&ctrl);
	}

	blk_off = offset / blk_size;
	in_blk = offset % blk_size;
	blk_count = (in_blk + MT6890_BOOTCTRL_SIZE > blk_size) ? 2 : 1;

	if (blk_off + blk_count > part.size) {
		printf("mtkboot: misc bootctrl outside partition; default boot_a\n");
		mt6890_bootctrl_defaults(&ctrl);
		return mt6890_bootctrl_select(&ctrl);
	}

	blks = blk_dread(desc, part.start + blk_off, blk_count, misc_buf);
	if (blks != blk_count) {
		printf("mtkboot: misc read failed (%lu of %u); default boot_a\n",
		       blks, blk_count);
		mt6890_bootctrl_defaults(&ctrl);
		return mt6890_bootctrl_select(&ctrl);
	}

	raw = misc_buf + in_blk;
	ret = mt6890_bootctrl_parse(raw, &ctrl);
	if (ret) {
		printf("mtkboot: misc bootctrl magic invalid (0x%08x); default boot_a\n",
		       get_unaligned_le32(raw));
	} else {
		printf("mtkboot: bootctrl A(p=%u t=%u s=%u u=%u) B(p=%u t=%u s=%u u=%u)\n",
		       ctrl.priority_a, ctrl.tries_a, ctrl.success_a,
		       ctrl.up_a, ctrl.priority_b, ctrl.tries_b,
		       ctrl.success_b, ctrl.up_b);
	}

	return mt6890_bootctrl_select(&ctrl);
}

static int mt6890_fdt_set_bootargs(void *fdt, const char *default_bootargs)
{
	const char *bootargs = env_get("bootargs");
	int root, chosen;

	root = fdt_path_offset(fdt, "/");
	if (root < 0)
		return root;

	chosen = fdt_path_offset(fdt, "/chosen");
	if (chosen < 0) {
		chosen = fdt_add_subnode(fdt, root, "chosen");
		if (chosen < 0)
			return chosen;
	}

	if (!bootargs || !*bootargs)
		bootargs = default_bootargs;

	return fdt_setprop_string(fdt, chosen, "bootargs", bootargs);
}

struct mt6890_boot_slot_desc {
	const char *part_name;
	const char *slot;
	const char *root_part;
};

static const struct mt6890_boot_slot_desc mt6890_boot_slots[] = {
	{ "boot_a", "a", "/dev/mmcblk0p28" },
	{ "boot_b", "b", "/dev/mmcblk0p41" },
};

static int mt6890_boot_slot(struct blk_desc *desc,
			    const struct mt6890_boot_slot_desc *slot_desc)
{
	const char *part_name = slot_desc->part_name;
	const char *slot = slot_desc->slot;
	const char *root_part = slot_desc->root_part;
	char default_bootargs[768];
	struct andr_image_data img;
	struct disk_partition part;
	struct andr_boot_img_hdr_v0 *hdr;
	struct arm_smccc_res res;
	void *boot_buf, *kernel, *fdt_dst;
	const void *fdt_src;
	unsigned long compressed_len;
	u64 part_bytes;
	ulong blks;
	u32 read_size;
	int ret;

	ret = snprintf(default_bootargs, sizeof(default_bootargs),
		       "console=tty0 console=ttyS0,921600n8 init=/etc/preinit root=%s mmcdev=179:14 rootwait loglevel=8 mtdpath=/dev/mmcblk0p14 androidboot.selinux=permissive androidboot.hardware=mt6890 earlycon printk.time=1 ramoops.mem_address=0x42880000 ramoops.mem_size=0xe0000 ramoops.pmsg_size=0x10000 ramoops.console_size=0x40000 mtk_printk_ctrl.disable_uart=0 bootslot=%s",
		       root_part, slot);
	if (ret < 0 || ret >= (int)sizeof(default_bootargs)) {
		printf("mtkboot: default bootargs truncated\n");
		return CMD_RET_FAILURE;
	}

	printf("mtkboot: loading %s from eMMC 0\n", part_name);

	ret = part_get_info_by_name(desc, part_name, &part);
	if (ret < 0) {
		printf("mtkboot: partition %s not found\n", part_name);
		return CMD_RET_FAILURE;
	}

	if (!part.blksz || !part.size) {
		printf("mtkboot: invalid partition geometry for %s\n", part_name);
		return CMD_RET_FAILURE;
	}

	part_bytes = (u64)part.size * part.blksz;
	if (part_bytes > MT6890_BOOT_PART_MAX_SIZE) {
		printf("mtkboot: %s size 0x%llx exceeds 32 MiB limit\n",
		       part_name, (unsigned long long)part_bytes);
		return CMD_RET_FAILURE;
	}

	read_size = (u32)part_bytes;
	boot_buf = map_sysmem(MT6890_BOOT_BUF_ADDR, MT6890_BOOT_PART_MAX_SIZE);
	memset(boot_buf, 0, read_size);

	blks = blk_dread(desc, part.start, part.size, boot_buf);
	if (blks != part.size) {
		printf("mtkboot: read failed (%lu of 0x%llx blocks)\n",
		       blks, (unsigned long long)part.size);
		return CMD_RET_FAILURE;
	}

	hdr = boot_buf;
	ret = mt6890_validate_boot_image(hdr, read_size, &img);
	if (ret)
		return CMD_RET_FAILURE;

	if (img.kernel_ptr < 2 ||
	    ((const u8 *)img.kernel_ptr)[0] != 0x1f ||
	    ((const u8 *)img.kernel_ptr)[1] != 0x8b) {
		printf("mtkboot: kernel is not gzip compressed\n");
		return CMD_RET_FAILURE;
	}

	kernel = map_sysmem(MT6890_KERNEL_ADDR, MT6890_KERNEL_MAX_SIZE);
	compressed_len = img.kernel_size;
	ret = gunzip(kernel, MT6890_KERNEL_MAX_SIZE,
		     (unsigned char *)img.kernel_ptr, &compressed_len);
	if (ret) {
		printf("mtkboot: kernel decompression failed\n");
		return CMD_RET_FAILURE;
	}

	if (compressed_len < MT6890_ARM64_TEXT_MAGIC_OFFSET + 4 ||
	    memcmp((u8 *)kernel + MT6890_ARM64_TEXT_MAGIC_OFFSET,
		   mt6890_arm64_magic, sizeof(mt6890_arm64_magic))) {
		printf("mtkboot: invalid arm64 kernel image header\n");
		return CMD_RET_FAILURE;
	}

	printf("mtkboot: decompressed kernel 0x%x bytes at 0x%08lx\n",
	       (u32)compressed_len, MT6890_KERNEL_ADDR);

	ret = mt6890_find_fdt((const void *)img.dtb_ptr, img.dtb_size,
			      &fdt_src);
	if (ret)
		return CMD_RET_FAILURE;

	fdt_dst = map_sysmem(MT6890_DTB_ADDR, MT6890_DTB_MAX_SIZE);
	ret = fdt_open_into(fdt_src, fdt_dst, MT6890_DTB_MAX_SIZE);
	if (ret) {
		printf("mtkboot: fdt_open_into failed: %s\n",
		       fdt_strerror(ret));
		return CMD_RET_FAILURE;
	}

	ret = mt6890_fdt_fixup_memory(fdt_dst);
	if (ret) {
		printf("mtkboot: memory fixup failed: %s\n",
		       fdt_strerror(ret));
		return CMD_RET_FAILURE;
	}

	ret = mt6890_fdt_add_mblocks(fdt_dst);
	if (ret) {
		printf("mtkboot: reserved-memory fixup failed: %s\n",
		       fdt_strerror(ret));
		return CMD_RET_FAILURE;
	}

	ret = mt6890_fdt_disable_modem(fdt_dst);
	if (ret) {
		printf("mtkboot: modem metadata fixup failed: %s\n",
		       fdt_strerror(ret));
		return CMD_RET_FAILURE;
	}

	ret = mt6890_fdt_set_bootargs(fdt_dst, default_bootargs);
	if (ret) {
		printf("mtkboot: bootargs fixup failed: %s\n",
		       fdt_strerror(ret));
		return CMD_RET_FAILURE;
	}

	printf("mtkboot: DTB at 0x%08lx, FDT size 0x%x\n",
	       MT6890_DTB_ADDR, fdt_totalsize(fdt_dst));
	printf("mtkboot: bootargs: %s\n",
	       env_get("bootargs") && *env_get("bootargs") ?
	       env_get("bootargs") : default_bootargs);

	cleanup_before_linux();

	arm_smccc_smc(MT6890_MTK_SIP_KERNEL_BOOT_AARCH32,
		      MT6890_KERNEL_ADDR, MT6890_DTB_ADDR, 0, 1, 0, 0, 0,
		      &res);

	printf("mtkboot: ERROR: MTK SMC returned (r0=0x%lx)\n", res.a0);
	hang();

	return CMD_RET_FAILURE;
}

static int do_mtkboot(struct cmd_tbl *cmdtp, int flag, int argc,
		      char *const argv[])
{
	const struct mt6890_boot_slot_desc *preferred = NULL, *fallback = NULL;
	const char *selected_name;
	struct blk_desc *desc;
	bool explicit_slot = false;
	int ret;

	if (argc > 2)
		return CMD_RET_USAGE;

	if (argc == 2 && !strcmp(argv[1], "boot_a")) {
		preferred = &mt6890_boot_slots[0];
		explicit_slot = true;
	} else if (argc == 2 && !strcmp(argv[1], "boot_b")) {
		preferred = &mt6890_boot_slots[1];
		explicit_slot = true;
	} else if (argc == 2 && strcmp(argv[1], "auto")) {
		printf("mtkboot: invalid partition '%s' (use boot_a, boot_b or auto)\n",
		       argv[1]);
		return CMD_RET_FAILURE;
	}

	ret = blk_get_device_by_str("mmc", "0", &desc);
	if (ret < 0) {
		printf("mtkboot: cannot open eMMC 0 (%d)\n", ret);
		return CMD_RET_FAILURE;
	}

	printf("mtkboot: modem/CCCI/TEE/tinysys firmware preload is not implemented; modem metadata stays absent so Linux keeps the modem disabled\n");

	if (!explicit_slot) {
		selected_name = mt6890_read_misc_slot(desc);
		if (!strcmp(selected_name, "boot_b")) {
			preferred = &mt6890_boot_slots[1];
			fallback = &mt6890_boot_slots[0];
		} else {
			preferred = &mt6890_boot_slots[0];
			fallback = &mt6890_boot_slots[1];
		}
		printf("mtkboot: auto-selected %s\n", preferred->part_name);
	}

	ret = mt6890_boot_slot(desc, preferred);
	if (ret == CMD_RET_SUCCESS || explicit_slot)
		return ret;

	printf("mtkboot: %s failed, falling back to %s\n",
	       preferred->part_name, fallback->part_name);
	return mt6890_boot_slot(desc, fallback);
}

U_BOOT_CMD(
	mtkboot, 2, 0, do_mtkboot,
	"Boot MT6890 Android boot image through ATF SMC",
	"[boot_a|boot_b|auto] - load slot (default auto from misc bootctrl)"
);
