/* SPDX-License-Identifier: GPL-2.0-only
 * Copyright (C) 2020-2026 Allwinner Technology Co., Ltd.
 */
/*
 * Private header file for sunxi-rtc driver
 */
#ifndef __SUNXI_RTC_H__
#define __SUNXI_RTC_H__

int sunxi_rtc_get_gpr_val(u8 index, u32 *val);
int sunxi_rtc_set_gpr_val(u8 index, u32 val);

#endif  /* __SUNXI_RTC_H__ */
