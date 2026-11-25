/* SPDX-License-Identifier: GPL-2.0-only
 * Copyright (C) 2020-2026 Allwinner Technology Co., Ltd.
 */
/*
 * Allwinner DWMAC driver sysfs haeder.
 */

#ifndef _DWMAC_SUNXI_SYSFS_H_
#define _DWMAC_SUNXI_SYSFS_H_

#include "dwmac-sunxi.h"

void sunxi_dwmac_sysfs_init(struct device *dev);
void sunxi_dwmac_sysfs_exit(struct device *dev);

#endif /* _DWMAC_SUNXI_SYSFS_H_ */

