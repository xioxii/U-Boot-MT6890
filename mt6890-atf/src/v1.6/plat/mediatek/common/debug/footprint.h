#ifndef FOOTPRINT_H
#define FOOTPRINT_H

#ifndef __ASSEMBLY__
#include <cassert.h>
#include <mtk_sip_svc.h>
#include <platform_def.h>
#endif

#define ATF_FOOTPRINT_BUF_SIZE 2048
#define MAX_FOOTPRINT_TYPE_STRING_SIZE 8	  /* 4 byte alignment */
#define MAX_SUPPORTED_FOOTPRINT_TYPE 16
#define ADDR_32_BITS_MASK 0xFFFFFFFF
#define WORD_SHIFT_BITS 32
#define FOOTPRINT_MAGIC_NUM 0xCA7FF007

#define PER_CPU_FOOTPRINT_SIZE 4
#define SIZE_OF_HEADER_AND_NAME (8 + MAX_FOOTPRINT_TYPE_STRING_SIZE)

#ifndef __ASSEMBLY__

#ifdef FOOTPRINT_DEF
#undef FOOTPRINT_DEF
#endif
/* X macro, expend the defination */
#define FOOTPRINT_DEF(a) a,

enum footprint_type {
#include <footprint_def.h>
	FOOTPRINT_TYPE_MAX
	};
#undef FOOTPRINT_DEF

/*
 * each footprint package would look like
  _________________________________
 |        |      |                 |
 | header   name   footprint arrah |
 |________|______|_________________|

*/

struct footprint_header {
	uint32_t size;
	uint32_t magic;
};

struct footprint_package {
	struct footprint_header header;
	/* 4 bytes alignment */
	uint8_t name_string[MAX_FOOTPRINT_TYPE_STRING_SIZE];	/* 8 */
	uint32_t footprint[PLATFORM_CORE_COUNT];				/* 16*/
};

CASSERT(FOOTPRINT_TYPE_MAX < MAX_SUPPORTED_FOOTPRINT_TYPE,
	footprint_type_are_more_than_16);

CASSERT(MAX_SUPPORTED_FOOTPRINT_TYPE <=
	(ATF_FOOTPRINT_BUF_SIZE/sizeof(struct footprint_package)),
	ATF_FOOTPRINT_BUF_SIZE_is_too_small);


void get_footprint_info(struct smc_retval *ret_val);
void footprint_set(enum footprint_type fp_type, uint32_t value);
void footprint_bit_set(enum footprint_type fp_type, uint32_t bit_index);
void footprint_clear(enum footprint_type fp_type);
void footprint_clear_by_cpuid(enum footprint_type fp_type, uint32_t cpuid);
#endif

#endif /* ifndef FOOTPRINT_H */
