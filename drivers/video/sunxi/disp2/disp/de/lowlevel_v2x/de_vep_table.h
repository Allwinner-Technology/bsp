/* SPDX-License-Identifier: GPL-2.0-only
 * Copyright (C) 2020-2026 Allwinner Technology Co., Ltd.
 */
/*
 * Allwinner SoCs display driver.
 */

#ifndef __DE_VEP_TAB__
#define __DE_VEP_TAB__

extern int y2r[320];
extern int r2y[128];
extern int y2y[64];
extern int r2r[32];
extern int bypass_csc[12];
extern unsigned int sin_cos[128];
extern int fcc_range_gain[6];
extern unsigned char ce_bypass_lut[256];
extern unsigned char ce_constant_lut[256];
extern int user_matrix[32];

#endif
