/* SPDX-License-Identifier: GPL-2.0-only
 * Copyright (C) 2020-2026 Allwinner Technology Co., Ltd.
 */
/*
 * Allwinner's Common Helper Functions
 */

#ifndef __SUNXI_COMMON_H__
#define __SUNXI_COMMON_H__

#include <sunxi-log.h>
#include <sunxi-debug.h>
#include <sunxi-bitops.h>
#include <linux/timekeeping.h>

static inline s64 get_elapsed_time_ns(void)
{
	static struct timespec64 old;  /* the initial value is 0 */
	struct timespec64 now;
	struct timespec64 diff;

	ktime_get_real_ts64(&now);
	if (timespec64_to_ns(&old) == 0)  /* first run? */
		old = now;
	diff = timespec64_sub(now, old);
	old = now;

	return timespec64_to_ns(&diff);
}

#define get_elapsed_time_us()	(get_elapsed_time_ns() / 1000)
#define get_elapsed_time_ms()	(get_elapsed_time_us() / 1000)

#endif  /* __SUNXI_COMMON_H__ */
