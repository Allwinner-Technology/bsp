/* SPDX-License-Identifier: GPL-2.0-only
 * Copyright (C) 2020-2026 Allwinner Technology Co., Ltd.
 */
/*
 * Allwinner SoCs HRC Driver.
 */

#ifndef _SUNXI_HRC_H_
#define _SUNXI_HRC_H_

#include "sunxi_hrc_log.h"
#include "hardware/sunxi_hrc_hardware.h"

int sunxi_hrc_call_notifiers(unsigned long val, void *data);

#endif  /* _SUNXI_HRC_H_ */
