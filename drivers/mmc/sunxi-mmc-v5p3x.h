/* SPDX-License-Identifier: GPL-2.0-only
 * Copyright (C) 2020-2026 Allwinner Technology Co., Ltd.
 */
/*
 * Sunxi SD/MMC host driver
 */

#ifndef __SUNXI_MMC_V5P3X_H__
#define __SUNXI_MMC_V5P3X_H__

void sunxi_mmc_init_priv_v5p3x(struct sunxi_mmc_host *host,
			       struct platform_device *pdev, int phy_index);
void sunxi_mmc_exit_priv_v5p3x(struct sunxi_mmc_host *host,
			       struct platform_device *pdev);

#endif
