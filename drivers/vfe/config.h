/* SPDX-License-Identifier: GPL-2.0-only
 * Copyright (C) 2020-2026 Allwinner Technology Co., Ltd.
 */
/*
 * linux-4.9/drivers/media/platform/sunxi-vfe/config.h
 * header file
 * set/get config from sysconfig and ini/bin file
 */

#ifndef __CONFIG__H__
#define __CONFIG__H__

#include "vfe.h"
#include "utility/cfg_op.h"

int fetch_config(struct vfe_dev *dev);
int read_ini_info(struct vfe_dev *dev, int isp_id, char *main_path);

#endif /* __CONFIG__H__ */
