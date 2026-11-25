/* SPDX-License-Identifier: GPL-2.0-only WITH Linux-syscall-note
 * Copyright (C) 2020-2026 Allwinner Technology Co., Ltd.
 */
/*
 * Allwinner Technology Co., Ltd. <www.allwinnertech.com>
 * GPRCM user interface header.
 */

#ifndef _UAPI_LINUX_SUNXI_GPRCM_H
#define _UAPI_LINUX_SUNXI_GPRCM_H

#include <linux/ioctl.h>
#include <linux/types.h>

#define GPRCM_IOC_MAGIC				'c'
#define GPRCM_IOC_DISABLE_WUP_TIME_CALIB	_IOWR(PRCM_CCU_IOC_MAGIC, 0, unsigned int)

#endif /* _UAPI_LINUX_SUNXI_GPRCM_H */
