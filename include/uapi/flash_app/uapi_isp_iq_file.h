/* SPDX-License-Identifier: GPL-2.0-only WITH Linux-syscall-note
 * Copyright (C) 2020-2026 Allwinner Technology Co., Ltd.
 */

#ifndef __UAPI_ISP_IQ_FILE_H__
#define __UAPI_ISP_IQ_FILE_H__

#include <linux/types.h>

struct isp_param_iq_file_write_info {
	char *file_path;
	loff_t offset;
};

/* IOCTL command definitions */
#define ISP_PARAM_IQ_FILE_MAGICNUM 'I'
#define ISP_PARAM_WRITE_IQ_FILE _IOW(ISP_PARAM_IQ_FILE_MAGICNUM, 1, struct isp_param_iq_file_write_info)

#endif /* __UAPI_ISP_IQ_FILE_H__ */
