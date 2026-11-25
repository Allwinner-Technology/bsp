/* SPDX-License-Identifier: GPL-2.0-only
 * Copyright (C) 2020-2026 Allwinner Technology Co., Ltd.
 */
/*
 * Sunxi SD/MMC host driver
 */

#ifdef CONFIG_ARCH_SUN8IW10P1

#ifndef __SUNXI_MMC_SUN8IW10P1_2_H__
#define __SUNXI_MMC_SUN8IW10P1_2_H__

void sunxi_mmc_init_priv_v5px(struct sunxi_mmc_host *host,
			      struct platform_device *pdev, int phy_index);
int sunxi_mmc_oclk_onoff(struct sunxi_mmc_host *host, u32 oclk_en);

int mmc_card_sleep(struct mmc_host *host);
int mmc_deselect_cards(struct mmc_host *host);
void mmc_power_off(struct mmc_host *host);
int mmc_card_sleepawake(struct mmc_host *host, int sleep);

#endif

#endif
