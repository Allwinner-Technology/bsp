/* SPDX-License-Identifier: GPL-2.0-only
 * Copyright (C) 2020-2026 Allwinner Technology Co., Ltd.
 */
/*
 * Allwinner SoCs eink200 driver.
 */

#ifndef __PANEL_H__
#define __PANEL_H__

#include "../include/eink_sys_source.h"
#include "../include/timing_ctrl.h"

extern void EINK_OPEN_FUNC(EINK_PANEL_FUNC func, u32 delay /* ms */);
extern void EINK_CLOSE_FUNC(EINK_PANEL_FUNC func, u32 delay /* ms */);

struct __eink_panel {
	char name[32];
	struct eink_panel_func func;
};

extern struct __eink_panel default_eink;
extern int eink_panel_init(void);
extern s32 panel_pin_cfg(u32 en);
extern s32 panel_gpio_set_value(u32 io_index, u32 value);
#endif
