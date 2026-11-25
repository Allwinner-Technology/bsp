/* SPDX-License-Identifier: GPL-2.0-only
 * Copyright (C) 2020-2026 Allwinner Technology Co., Ltd.
 */
/*
 * disp_edp.h
 * register edp
 */

#ifndef _DISP_EDP_H
#define _DISP_EDP_H

#include "disp_private.h"
#include "disp_display.h"

s32 disp_init_edp(struct disp_bsp_init_para *para);

/**
 * @name       :disp_edp_get_cur_line
 * @brief      :get current line
 * @param[IN]  :p_edp
 * @return     :current line.negtive if fail
 */
int disp_edp_get_cur_line(struct disp_device *p_edp);

#endif /* End of file */
