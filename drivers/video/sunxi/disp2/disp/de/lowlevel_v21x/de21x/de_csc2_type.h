/* SPDX-License-Identifier: GPL-2.0-only
 * Copyright (C) 2017-2026 Allwinner Technology Co., Ltd.
 */
/*
 * Allwinner SoCs display driver.
 */

#ifndef _DE_CSC2_TYPE_H_
#define _DE_CSC2_TYPE_H_

#include <linux/types.h>

union csc2_ctl_reg {
	u32 dwval;
	struct {
		u32 en:1;
		u32 res0:31;
	} bits;
};

union csc2_const_reg {
	u32 dwval;
	struct {
		u32 d:10;
		u32 res0:22;
	} bits;
};

union csc2_coeff_reg {
	u32 dwval;
	struct {
		u32 c:17;
		u32 res0:15;
	} bits;
};

struct csc2_reg {
	union csc2_ctl_reg ctl;

	union csc2_const_reg d0;
	union csc2_const_reg d1;
	union csc2_const_reg d2;

	union csc2_coeff_reg c00;
	union csc2_coeff_reg c01;
	union csc2_coeff_reg c02;
	union csc2_const_reg c03;

	union csc2_coeff_reg c10;
	union csc2_coeff_reg c11;
	union csc2_coeff_reg c12;
	union csc2_const_reg c13;

	union csc2_coeff_reg c20;
	union csc2_coeff_reg c21;
	union csc2_coeff_reg c22;
	union csc2_const_reg c23;
};

#endif /* #ifndef _DE_CSC2_TYPE_H_ */
