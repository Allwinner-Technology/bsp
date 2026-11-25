/* SPDX-License-Identifier: GPL-2.0-only
 * Copyright (C) 2020-2026 Allwinner Technology Co., Ltd.
 */
/*
 * Allwinner's log functions
 */

#ifndef __SUNXI_LOG_H__
#define __SUNXI_LOG_H__

#define SUNXI_LOG_VERSION	"V0.9"
/* Allow user to define their own MODNAME with `SUNXI_MODNAME` */
#ifndef SUNXI_MODNAME
#define SUNXI_MODNAME		KBUILD_MODNAME
#endif

#ifdef pr_fmt
#undef pr_fmt
#endif

#ifdef dev_fmt
#undef dev_fmt
#endif

#define pr_fmt(fmt)		"sunxi:" SUNXI_MODNAME fmt
#define dev_fmt			pr_fmt

#include <linux/kernel.h>
#include <linux/device.h>
#include <linux/sched/signal.h>
#include <linux/sched/debug.h>
#include <linux/version.h>

/*
 * Copy from dev_name(). Someone like to use "dev_name" as local variable,
 * which will case compile error.
 */
static inline const char *sunxi_log_dev_name(const struct device *dev)
{
	/* Use the init name until the kobject becomes available */
	if (dev->init_name)
		return dev->init_name;

	return kobject_name(&dev->kobj);
}

/*
 * Parameter Description:
 * 1. dev: Optional parameter. If the context cannot obtain dev, fill in NULL
 * 2. fmt: Format specifier
 * 3. err_code: Error code. Only used in sunxi_err_std()
 * 4. ...: Variable arguments
 */

/* void sunxi_info_once(struct device *dev, char *fmt, ...); */
#define sunxi_info_once(dev, fmt, ...)											\
do {															\
	static bool __print_once __read_mostly;										\
															\
	if (!__print_once) {												\
		__print_once = true;											\
		sunxi_info(dev, fmt, ##__VA_ARGS__);									\
	}														\
} while (0)

#if IS_ENABLED(CONFIG_AW_LOG_VERBOSE) || defined(DEBUG)
/* void sunxi_err(struct device *dev, char *fmt, ...); */
#define sunxi_err(dev, fmt, ...)											\
	do { if (dev)													\
		pr_err("-%s:[ERR]:%s +%d %s() PID-%d: "fmt, sunxi_log_dev_name(dev), __FILE__, __LINE__, __func__, current->pid, ## __VA_ARGS__);	\
	     else													\
		pr_err(":[ERR]:%s +%d %s() PID-%d: "fmt, __FILE__, __LINE__, __func__, current->pid, ## __VA_ARGS__);				\
	} while (0)

/* void sunxi_err_std(struct device *dev, int err_code, char *fmt, ...); */
#define sunxi_err_std(dev, err_code, fmt, ...)											\
	do { if (dev)														\
		pr_err("-%s:[ERR:%x]:%s +%d %s() PID-%d: "fmt, sunxi_log_dev_name(dev), err_code, __FILE__, __LINE__, __func__, current->pid, ## __VA_ARGS__);	\
	     else														\
		pr_err(":[ERR:%x]:%s +%d %s() PID-%d: "fmt, err_code, __FILE__, __LINE__, __func__, current->pid, ## __VA_ARGS__);			\
	} while (0)

/* void sunxi_warn(struct device *dev, char *fmt, ...); */
#define sunxi_warn(dev, fmt, ...)											\
	do { if (dev)													\
		pr_warn("-%s:[WARN]:%s +%d %s() PID-%d: "fmt, sunxi_log_dev_name(dev), __FILE__, __LINE__, __func__, current->pid, ## __VA_ARGS__);	\
	     else													\
		pr_warn(":[WARN]:%s +%d %s() PID-%d: "fmt, __FILE__, __LINE__, __func__, current->pid, ## __VA_ARGS__);			\
	} while (0)

/* void sunxi_info(struct device *dev, char *fmt, ...); */
#define sunxi_info(dev, fmt, ...)											\
	do { if (dev)													\
		pr_info("-%s:[INFO]:%s +%d %s() PID-%d: "fmt, sunxi_log_dev_name(dev), __FILE__, __LINE__, __func__, current->pid, ## __VA_ARGS__);	\
	     else													\
		pr_info(":[INFO]:%s +%d %s() PID-%d: "fmt, __FILE__, __LINE__, __func__, current->pid, ## __VA_ARGS__);			\
	} while (0)

/* void sunxi_debug(struct device *dev, char *fmt, ...); */
#define sunxi_debug(dev, fmt, ...)											\
	do { if (dev)													\
		pr_debug("-%s:[DEBUG]:%s +%d %s() PID-%d: "fmt, sunxi_log_dev_name(dev), __FILE__, __LINE__, __func__, current->pid, ## __VA_ARGS__);	\
	     else													\
		pr_debug(":[DEBUG]:%s +%d %s() PID-%d: "fmt, __FILE__, __LINE__, __func__, current->pid, ## __VA_ARGS__);			\
	} while (0)

#else  /* !CONFIG_AW_LOG_VERBOSE */

/* void sunxi_err(struct device *dev, char *fmt, ...); */
#define sunxi_err(dev, fmt, ...)							\
	do { if (dev)									\
		pr_err("-%s:[ERR]: "fmt, sunxi_log_dev_name(dev), ## __VA_ARGS__);			\
	     else									\
		pr_err(":[ERR]: "fmt, ## __VA_ARGS__);					\
	} while (0)

/* void sunxi_err_std(struct device *dev, int err_code, char *fmt, ...); */
#define sunxi_err_std(dev, err_code, fmt, ...)						\
	do { if (dev)									\
		pr_err("-%s:[ERR:%x]: "fmt, sunxi_log_dev_name(dev), err_code, ## __VA_ARGS__);	\
	     else									\
		pr_err(":[ERR:%x]: "fmt, err_code, ## __VA_ARGS__);			\
	} while (0)

/* void sunxi_warn(struct device *dev, char *fmt, ...); */
#define sunxi_warn(dev, fmt, ...)							\
	do { if (dev)									\
		pr_warn("-%s:[WARN]: "fmt, sunxi_log_dev_name(dev), ## __VA_ARGS__);		\
	     else									\
		pr_warn(":[WARN]: "fmt, ## __VA_ARGS__);					\
	} while (0)

/* void sunxi_info(struct device *dev, char *fmt, ...); */
#define sunxi_info(dev, fmt, ...)						\
	do { if (dev)								\
		pr_info("-%s:[INFO]: "fmt, sunxi_log_dev_name(dev), ## __VA_ARGS__);	\
	     else								\
		pr_info(":[INFO]: "fmt, ## __VA_ARGS__);				\
	} while (0)

/* void sunxi_debug(struct device *dev, char *fmt, ...); */
#define sunxi_debug(dev, fmt, ...)						\
	do { if (dev)								\
		pr_debug("-%s:[DEBUG]: "fmt, sunxi_log_dev_name(dev), ## __VA_ARGS__);	\
	     else								\
		pr_debug(":[DEBUG]: "fmt, ## __VA_ARGS__);			\
	} while (0)

#endif  /* CONFIG_AW_LOG_VERBOSE */

/* void sunxi_debug_verbose(struct device *dev, char *fmt, ...); */
#define sunxi_debug_verbose(dev, fmt, ...)										\
	do { if (dev)													\
		pr_debug("-%s:[DEBUG]:%s +%d %s(): "fmt, sunxi_log_dev_name(dev), __FILE__, __LINE__, __func__, ## __VA_ARGS__);	\
	     else													\
		pr_debug(":[DEBUG]:%s +%d %s(): "fmt, __FILE__, __LINE__, __func__, ## __VA_ARGS__);			\
	} while (0)

/* void sunxi_debug_line(struct device *dev); */
#define sunxi_debug_line(dev)											\
	do { if (dev)												\
		pr_debug("-%s:[DEBUG]:%s +%d %s()\n", sunxi_log_dev_name(dev), __FILE__, __LINE__, __func__);		\
	     else												\
		pr_debug(":[DEBUG]:%s +%d %s()\n", __FILE__, __LINE__, __func__);				\
	} while (0)

/*
 * TODO:
 * print_hex_dump_debug
 * print_hex_dump_bytes
 * trace_printk
 * printk_ratelimited
*/

#include "errcode/sunxi-err.h"

static inline void sunxi_dump_backtrace_and_locks(struct task_struct *task)
{
	debug_show_held_locks(task);
#if LINUX_VERSION_CODE >= KERNEL_VERSION(5, 5, 0)
	show_stack(task, NULL, KERN_ERR);
#else
	show_stack(task, NULL);
#endif
}

static inline void sunxi_dump_backtrace_and_locks_for_all_tasks(void)
{
	struct task_struct *task;

	for_each_process(task)
		sunxi_dump_backtrace_and_locks(task);
}

#endif
