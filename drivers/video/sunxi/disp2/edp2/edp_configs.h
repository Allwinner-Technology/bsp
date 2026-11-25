/* SPDX-License-Identifier: GPL-2.0-only
 * Copyright (C) 2020-2026 Allwinner Technology Co., Ltd.
 */
/*
 * edp_configs.h
 */

#ifndef __DE_EDP_CONFIG_H__
#define __DE_EDP_CONFIG_H__

/*edp bit rate  unit:Hz*/
#define BIT_RATE_1G62 ((unsigned long long)1620 * 1000 * 1000)
#define BIT_RATE_2G7  ((unsigned long long)2700 * 1000 * 1000)
#define BIT_RATE_5G4  ((unsigned long long)5400 * 1000 * 1000)
#define BIT_RATE_8G1  ((unsigned long long)8100 * 1000 * 1000)

enum disp_edp_colordepth {
	EDP_8_BIT = 0,
	EDP_10_BIT = 1,
};

#endif /*End of file*/
