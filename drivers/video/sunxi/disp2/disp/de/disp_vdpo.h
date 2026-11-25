/* SPDX-License-Identifier: GPL-2.0-only
 * Copyright (C) 2020-2026 Allwinner Technology Co., Ltd.
 */
/*
 * Allwinner SoCs display driver.
 */

#ifndef _DISP_VDPO_H
#define _DISP_VDPO_H

#include "disp_private.h"

#if defined(SUPPORT_VDPO)
s32 disp_init_vdpo(struct disp_bsp_init_para *para);

s32 disp_vdpo_set_config(struct disp_device *p_vdpo,
			 struct disp_vdpo_config *p_cfg);
#endif /* endif SUPPORT_VDPO */

#endif /* End of file */
