/* SPDX-License-Identifier: GPL-2.0-only
 * Copyright (C) 2020-2026 Allwinner Technology Co., Ltd.
 */
/*
 * config.h for device tree and sensor list parser.
 */

#ifndef __CONFIG__H__
#define __CONFIG__H__

#include "../vin-video/vin_core.h"
#include "../vin.h"
#include "cfg_op.h"

int parse_modules_from_device_tree(struct vin_md *vind);

#if IS_ENABLED(CONFIG_VIN_INIT_MELIS)
#define SUPPORT_EXCHANGE_CAMERA
#endif

#ifdef SUPPORT_EXCHANGE_CAMERA
bool get_exchange_status(void);
#endif

#endif /* __CONFIG__H__ */
