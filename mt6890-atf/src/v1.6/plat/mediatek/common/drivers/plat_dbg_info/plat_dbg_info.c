#include <plat_dbg_info.h>
#include <debug.h>

static struct plat_dbg_info dbg_info;

void init_plat_dbg_info(struct plat_dbg_info *g_plat_dbg_info)
{
	unsigned int i;

	dbg_info.info_max = g_plat_dbg_info->info_max;
	for (i = 0; i < INFO_TYPE_MAX; i++) {
		if (i < dbg_info.info_max) {
			dbg_info.info[i].key = g_plat_dbg_info->info[i].key;
			dbg_info.info[i].base = g_plat_dbg_info->info[i].base;
			dbg_info.info[i].size = g_plat_dbg_info->info[i].size;
		} else {
			dbg_info.info[i].key = 0;
			dbg_info.info[i].base = 0;
			dbg_info.info[i].size = 0;
		}
		INFO("[PLAT DBG INFO] 0x%x: 0x%x, %d\n",
			dbg_info.info[i].key, dbg_info.info[i].base, dbg_info.info[i].size);
	}
}

unsigned long long get_dbg_info_base(unsigned int key)
{
	unsigned int i;

	for (i = 0; i < INFO_TYPE_MAX; i++) {
		if (dbg_info.info[i].key == key)
			return (unsigned long long) dbg_info.info[i].base;
	}

	return 0;
}

unsigned int get_dbg_info_size(unsigned int key)
{
	unsigned int i;

	for (i = 0; i < INFO_TYPE_MAX; i++) {
		if (dbg_info.info[i].key == key)
			return dbg_info.info[i].size;
	}

	return 0;
}

