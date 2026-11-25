/* SPDX-License-Identifier: GPL-2.0-only
 * Copyright (C) 2020-2026 Allwinner Technology Co., Ltd.
 */
/*
 * ls029b3sx02 panel driver
 */

#ifndef _LS029B3SX02_H
#define _LS029B3SX02_H

#include "panels.h"

extern struct __lcd_panel ls029b3sx02_panel;
extern s32 bsp_disp_get_panel_info(u32 screen_id, struct disp_panel_para *info);

#endif /* End of file */
