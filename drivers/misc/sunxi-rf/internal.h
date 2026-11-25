/* SPDX-License-Identifier: GPL-2.0-only
 * Copyright (C) 2020-2026 Allwinner Technology Co., Ltd.
 */
/*
 * drivers/misc/sunxi-rf/internal.h
 */

#ifndef __INTERNEL_H
#define __INTERNEL_H

#include <linux/platform_device.h>
#include <linux/miscdevice.h>

void rfkill_poweren_set(int dev, int on_off);
void rfkill_chipen_set(int dev, int on_off);

int sunxi_wlan_init(struct platform_device *);
int sunxi_wlan_deinit(struct platform_device *);

int sunxi_bt_init(struct platform_device *);
int sunxi_bt_deinit(struct platform_device *);

int sunxi_modem_init(struct platform_device *);
int sunxi_modem_deinit(struct platform_device *);

int sunxi_gnss_init(struct platform_device *);
int sunxi_gnss_deinit(struct platform_device *);

extern struct miscdevice sunxi_rfkill_miscdev;

#endif
