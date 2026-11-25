/* SPDX-License-Identifier: GPL-2.0-only
 * Copyright (C) 2020-2026 Allwinner Technology Co., Ltd.
 */
/*
 * Sunxi SD/MMC host driver
 */

#ifndef __SUNXI_MMC_PANIC_H__
#define __SUNXI_MMC_PANIC_H__
ssize_t
sunxi_mmc_panic_rtest(struct device *dev, struct device_attribute *attr, char *buf);
ssize_t
sunxi_mmc_pancic_wrtest(struct device *dev, struct device_attribute *attr,
		const char *buf, size_t count);
int sunxi_mmc_panic_init_ps(void *data);
#endif
