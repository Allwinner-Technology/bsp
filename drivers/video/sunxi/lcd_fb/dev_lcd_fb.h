/* SPDX-License-Identifier: GPL-2.0-only
 * Copyright (C) 2020-2026 Allwinner Technology Co., Ltd.
 */

#ifndef _DEV_LCD_FB_H
#define _DEV_LCD_FB_H

#include "include.h"
#include "lcd_fb_ion_mem.h"

struct sunxi_lcd_sysfs_config {
	u32 screen_id;
};

struct sunxi_lcd_fb_dev_lcd_fb_t {
	struct device *device;
	struct work_struct start_work;
	struct sunxi_lcd_sysfs_config sysfs_config;
	u32 lcd_fb_num;
	u32 lcd_panel_count;
#if defined(USE_LCDFB_MEM_FOR_FB)
	struct lcdfb_ion_mgr ion_mgr;
#endif /* USE_LCDFB_MEM_FOR_FB */
};

extern struct sunxi_lcd_fb_dev_lcd_fb_t g_drv_info;

#endif /* End of file */
