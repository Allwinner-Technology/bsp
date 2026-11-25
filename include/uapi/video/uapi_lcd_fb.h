/* SPDX-License-Identifier: GPL-2.0-only WITH Linux-syscall-note
 * Copyright (C) 2020-2026 Allwinner Technology Co., Ltd.
 */

#ifndef __UAPI_LCD_FB_H__
#define __UAPI_LCD_FB_H__

#include <linux/types.h>

struct lcd_fb_dmabuf_export {
	int fd;
	unsigned int flags;
};

/* IOCTL command definitions */
#define LCD_FB_FILE_MAGICNUM 'L'
#define LCDFB_IO_GET_DMABUF_FD _IOW(LCD_FB_FILE_MAGICNUM, 1, struct lcd_fb_dmabuf_export)

#endif /* __UAPI_LCD_FB_H__ */
