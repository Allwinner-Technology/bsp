/* SPDX-License-Identifier: GPL-2.0-only
 * Copyright (C) 2020-2026 Allwinner Technology Co., Ltd.
 */
#ifndef _SUNXI_POWER_TEMP_CTRL_H_
#define _SUNXI_POWER_TEMP_CTRL_H_

enum sunxi_power_ts_temp_status {
	AW_TEMP_STATUS_GOOD = 0,
	/* power supply init done */
	AW_TEMP_STATUS_COLD,
	AW_TEMP_STATUS_COOL,
	AW_TEMP_STATUS_WARM,
	AW_TEMP_STATUS_HOT,
	AW_TEMP_STATUS_SHUTDOWN,
};

#endif