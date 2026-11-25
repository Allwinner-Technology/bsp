/* SPDX-License-Identifier: GPL-2.0-only
 * Copyright (C) 2020-2026 Allwinner Technology Co., Ltd.
 */
/*
 * Allwinner SoCs display driver.
 */

#if IS_ENABLED(CONFIG_AW_DISP2_DEBUG)
#include "de/bsp_display.h"
#include "de/disp_tv.h"
#include "dev_disp.h"
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/slab.h>
#include <linux/debugfs.h>
#include <linux/uaccess.h>

int dispdbg_init(void);
int dispdbg_exit(void);

extern struct disp_layer *disp_get_layer(u32 disp, u32 chn, u32 layer_id);
extern struct disp_layer *disp_get_layer_1(u32 disp, u32 layer_id);
extern struct disp_smbl *disp_get_smbl(u32 disp);
extern struct disp_enhance *disp_get_enhance(u32 disp);
extern struct disp_capture *disp_get_capture(u32 disp);
extern struct disp_device *disp_get_lcd(u32 dev_index);
extern struct disp_manager *disp_get_layer_manager(u32 disp);
extern unsigned int composer_dump(char *buf);
extern int disp_suspend(struct device *dev);
extern int disp_resume(struct device *dev);
#if IS_ENABLED(CONFIG_SUNXI_MPP)
extern struct dentry *debugfs_mpp_root;
#endif /* endif CONFIG_SUNXI_MPP */

#endif /* endif CONFIG_AW_DISP2_DEBUG */
