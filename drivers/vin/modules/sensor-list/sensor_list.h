/* SPDX-License-Identifier: GPL-2.0-only
 * Copyright (C) 2020-2026 Allwinner Technology Co., Ltd.
 */
/*
 * configs for sensor list.
 */

#ifndef __SENSOR_LIST_H__
#define __SENSOR_LIST_H__

#include "../../platform/platform_cfg.h"
#include "../../vin-video/vin_core.h"
#include "../../vin.h"

struct fetch_sl{
	char *sub;
	int flag;
	void (*fun)(struct sensor_list *, const char *, struct device_node *, int);
};

int sensor_list_get_parms(struct sensor_list *sensors, struct device_node *node, int sel);

#endif
