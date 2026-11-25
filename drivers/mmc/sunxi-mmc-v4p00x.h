/* SPDX-License-Identifier: GPL-2.0-only
 * Copyright (C) 2020-2026 Allwinner Technology Co., Ltd.
 */
/*
 * SUNXI EMMC/SD driver
 */

#ifndef __SUNXI_MMC_V4P00X_H__
#define __SUNXI_MMC_V4P00X_H__

void sunxi_mmc_init_priv_v4p00x(struct sunxi_mmc_host *host,
			       struct platform_device *pdev, int phy_index);
#endif
