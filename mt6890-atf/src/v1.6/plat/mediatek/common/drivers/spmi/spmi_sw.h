#ifndef __SPMI_SW_H__
#define __SPMI_SW_H__

#include <debug.h>

/* DEBUG MARCO */
#define SPMITAG			"[SPMI] "
#define SPMI_ERR(fmt, arg...)	ERROR(SPMITAG fmt, ##arg)
#define SPMI_ERRL(fmt, arg...)	ERROR(fmt, ##arg)
#define SPMI_INFO(fmt, arg...)	INFO(SPMITAG fmt, ##arg)

#define wait_us(cond, timeout)			\
({						\
	uint64_t __now, __end, __ret;		\
						\
	__end = sched_clock() + timeout * 1000;	\
	for (;;) {				\
		if (cond) {			\
			__ret = timeout;	\
			break;			\
		}				\
		__now = sched_clock();		\
		if (__end <= __now) {		\
			__ret = 0;		\
			break;			\
		}				\
	}					\
	__ret;					\
})

#endif
