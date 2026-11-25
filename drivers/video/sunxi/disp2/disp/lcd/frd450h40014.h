/* SPDX-License-Identifier: GPL-2.0-only
 * Copyright (C) 2020-2026 Allwinner Technology Co., Ltd.
 */
/*
 * he0801a-068 panel driver
 */

#ifndef _FRD450H40014_H
#define _FRD450H40014_H

#include "panels.h"

extern struct __lcd_panel frd450h40014_panel;

extern s32 bsp_disp_get_panel_info(u32 screen_id, struct disp_panel_para *info);

#endif /* End of file */
