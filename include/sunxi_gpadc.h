/* SPDX-License-Identifier: GPL-2.0-only
 * Copyright (C) 2020-2026 Allwinner Technology Co., Ltd.
 */
/*
 * SUNXI GPADC Controller Driver Header
 */
#ifndef SUNXI_GPADC_H
#define SUNXI_GPADC_H

u32 sunxi_gpadc_read_channel_data(u32 controller_num, u8 channel);

#endif  /* SUNXI_GPADC_H */
