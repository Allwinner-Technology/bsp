/* SPDX-License-Identifier: GPL-2.0-only
 * Copyright (C) 2020-2026 Allwinner Technology Co., Ltd.
 */
/*
 * Allwinner Technology Co., Ltd. <www.allwinnertech.com>
 * javen, 2011-4-14, create this file
 * usb manager programme.
 */

#ifndef __USB_MANAGER_H__
#define __USB_MANAGER_H__

/* #define DMSG_DBG_MANAGER_ENABLE */
#ifdef DMSG_DBG_MANAGER_ENABLE
#define DMSG_DBG_MANAGER	DMSG_DEBUG
#else
#define DMSG_DBG_MANAGER(...)
#endif
__s32 create_node_file(struct platform_device *pdev);
__s32 remove_node_file(struct platform_device *pdev);

#endif   /* __USB_MANAGER_H__ */
