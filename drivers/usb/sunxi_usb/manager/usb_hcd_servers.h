/* SPDX-License-Identifier: GPL-2.0-only
 * Copyright (C) 2020-2026 Allwinner Technology Co., Ltd.
 */
/*
 * Allwinner Technology Co., Ltd. <www.allwinnertech.com>
 * javen, 2011-4-14, create this file
 * usb host contoller driver. service function set.
 */

#ifndef __USB_HCD_SERVERS_H__
#define __USB_HCD_SERVERS_H__

extern int sunxi_usb_disable_ehci(__u32 usbc_no);
extern int sunxi_usb_enable_ehci(__u32 usbc_no);
extern int sunxi_usb_disable_ohci(__u32 usbc_no);
extern int sunxi_usb_enable_ohci(__u32 usbc_no);

int sunxi_usb_disable_hcd(__u32 usbc_no);
int sunxi_usb_enable_hcd(__u32 usbc_no);

#endif /* __USB_HCD_SERVERS_H__ */
