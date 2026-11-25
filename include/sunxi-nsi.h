/* SPDX-License-Identifier: GPL-2.0-only
 * Copyright (C) 2020-2026 Allwinner Technology Co., Ltd.
 */

#ifndef __LINUX_SUNXI_NSI_H
#define __LINUX_SUNXI_NSI_H

#if IS_ENABLED(CONFIG_AW_NSI_DISTRIBUTE)
void sunxi_nsi_master_ready(struct device *dev);
#else
static inline void sunxi_nsi_master_ready(struct device *dev) { ; }
#endif

#endif