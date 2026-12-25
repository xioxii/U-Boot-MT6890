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
	const u64 base = MT6890_DRAM_BASE;
	const u64 size = MT6890_DRAM_SIZE;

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

	/* Prefer a memory node which already contains a reg property. */
	fdt_for_each_subnode(node, fdt, root) {
		const char *name = fdt_get_name(fdt, node, NULL);

		if (!mt6890_is_memory_node(name))
			continue;

		if (fdt_getprop(fdt, node, "reg", NULL))
			return mt6890_set_memory_reg(fdt, node, reg,
						     reg_cells * sizeof(u32));
	}

	/* Otherwise add reg to /memory, or to the first memory@... node. */
	fdt_for_each_subnode(node, fdt, root) {
		const char *name = fdt_get_name(fdt, node, NULL);

		if (!name)
			continue;

		if (!strcmp(name, "memory")) {
			exact_memory = node;
			break;
		}

		if (fallback_memory < 0 && !strncmp(name, "memory@", 7))
			fallback_memory = node;
	}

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

static int do_mtkboot(struct cmd_tbl *cmdtp, int flag, int argc,
		      char *const argv[])
{
	const char *part_name = "boot_a";
	const char *slot = "a";
	const char *root_part = "/dev/mmcblk0p28";
	char default_bootargs[768];
	struct andr_image_data img;
	struct disk_partition part;
	struct blk_desc *desc;
	struct andr_boot_img_hdr_v0 *hdr;
	struct arm_smccc_res res;
	void *boot_buf, *kernel, *fdt_dst;
	const void *fdt_src;
	unsigned long compressed_len;
	u64 part_bytes;
	ulong blks;
	u32 read_size;
	int ret;

	if (argc > 2)
		return CMD_RET_USAGE;

	if (argc == 2) {
		if (!strcmp(argv[1], "boot_a")) {
			part_name = "boot_a";
		} else if (!strcmp(argv[1], "boot_b")) {
			part_name = "boot_b";
			slot = "b";
			root_part = "/dev/mmcblk0p41";
		} else {
			printf("mtkboot: invalid partition '%s' (use boot_a or boot_b)\n",
			       argv[1]);
			return CMD_RET_FAILURE;
		}
	}

	ret = snprintf(default_bootargs, sizeof(default_bootargs),
		       "console=tty0 console=ttyS0,921600n8 init=/etc/preinit root=%s mmcdev=179:14 rootwait loglevel=8 mtdpath=/dev/mmcblk0p14 androidboot.selinux=permissive androidboot.hardware=mt6890 earlycon printk.time=1 ramoops.mem_address=0x42880000 ramoops.mem_size=0xe0000 ramoops.pmsg_size=0x10000 ramoops.console_size=0x40000 mtk_printk_ctrl.disable_uart=0 bootslot=%s",
		       root_part, slot);
	if (ret < 0 || ret >= (int)sizeof(default_bootargs)) {
		printf("mtkboot: default bootargs truncated\n");
		return CMD_RET_FAILURE;
	}

	printf("mtkboot: loading %s from eMMC 0\n", part_name);

	ret = blk_get_device_by_str("mmc", "0", &desc);
	if (ret < 0) {
		printf("mtkboot: cannot open eMMC 0 (%d)\n", ret);
		return CMD_RET_FAILURE;
	}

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

U_BOOT_CMD(
	mtkboot, 2, 0, do_mtkboot,
	"Boot MT6890 Android boot image through ATF SMC",
	"[boot_a|boot_b] - load slot (default boot_a) and enter Linux"
);
