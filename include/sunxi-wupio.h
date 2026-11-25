/* SPDX-License-Identifier: GPL-2.0-only
 * Copyright (C) 2020-2026 Allwinner Technology Co., Ltd.
 */
/*
 * header file for sunxi-wupio driver
 */
#ifndef __SUNXI_WUPIO_H__
#define __SUNXI_WUPIO_H__

int sunxi_wupio_register_callback(int wupio_index, void *callback);

#endif  /* __SUNXI_WUPIO_H__ */
