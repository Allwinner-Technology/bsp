/* SPDX-License-Identifier: GPL-2.0-only
 * Copyright (C) 2020-2026 Allwinner Technology Co., Ltd.
 */
#ifndef _BOOTEVENT_H_
#define _BOOTEVENT_H_
#ifdef CONFIG_SCHEDSTATS
extern void log_boot(char *str);
#else
#define log_boot(str)
#endif

#include <linux/sched.h>
#ifndef TIME_LOG_START
#define TIME_LOG_START() \
	({ts = sched_clock(); })
#endif

#ifndef TIME_LOG_END
#define TIME_LOG_END() \
	({ts = sched_clock() - ts; })
#endif

#include <linux/platform_device.h>
#include <linux/sched/clock.h>
void bootevent_initcall(initcall_t fn, unsigned long long ts);
void bootevent_probe(unsigned long long ts, struct device *dev,
		    struct device_driver *drv, unsigned long probe);
void bootevent_pdev_register(unsigned long long ts,
			    struct platform_device *pdev);
#endif
