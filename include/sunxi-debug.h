/* SPDX-License-Identifier: GPL-2.0-only
 * Copyright (C) 2020-2026 Allwinner Technology Co., Ltd.
 */
/*
 * Allwinner's debug functions
 */

#ifndef __SUNXI_DEBUG_H__
#define __SUNXI_DEBUG_H__

#include <linux/atomic.h>

#define sunxi_assert_non_atomic()     BUG_ON(in_atomic())

#endif
