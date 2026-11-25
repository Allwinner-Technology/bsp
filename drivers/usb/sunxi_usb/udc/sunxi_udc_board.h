/* SPDX-License-Identifier: GPL-2.0-only
 * Copyright (C) 2020-2026 Allwinner Technology Co., Ltd.
 */
/*
 * Allwinner Technology Co., Ltd. <www.allwinnertech.com>
 * javen, 2010-12-20, create this file
 * usb board config.
 */

#ifndef __SUNXI_UDC_BOARD_H__
#define __SUNXI_UDC_BOARD_H__

u32 open_usb_clock(sunxi_udc_io_t *sunxi_udc_io);
u32 close_usb_clock(sunxi_udc_io_t *sunxi_udc_io);

__s32 sunxi_udc_io_init(__u32 usbc_no, sunxi_udc_io_t *sunxi_udc_io);
__s32 sunxi_udc_io_exit(sunxi_udc_io_t *sunxi_udc_io);
__s32 sunxi_udc_bsp_init(sunxi_udc_io_t *sunxi_udc_io);
__s32 sunxi_udc_bsp_exit(sunxi_udc_io_t *sunxi_udc_io);

#endif /* __SUNXI_UDC_BOARD_H__ */
