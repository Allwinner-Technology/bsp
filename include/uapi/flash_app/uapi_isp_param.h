/* SPDX-License-Identifier: GPL-2.0-only WITH Linux-syscall-note
 * Copyright (C) 2020-2026 Allwinner Technology Co., Ltd.
 */

#ifndef __UAPI_ISP_PARAM_H__
#define __UAPI_ISP_PARAM_H__

#include <linux/types.h>

struct isp_param_write_info {
	int sensor_id;
	loff_t offset;
	size_t len;
	unsigned char *isp_config;
};

struct isp_param_read_info {
	int sensor_id;
	loff_t offset;
	size_t len;
	unsigned char *isp_config;
};

/* IOCTL command definitions */
#define ISP_PARAM_MAGICNUM 'I'
#define SENSOR_INFO_PARAM_WRITE                                                \
	_IOW(ISP_PARAM_MAGICNUM, 1, struct isp_param_write_info)
#define SENSOR_INFO_PARAM_READ                                                 \
	_IOR(ISP_PARAM_MAGICNUM, 2, struct isp_param_read_info)
#endif /* __UAPI_ISP_PARAM_H__ */
