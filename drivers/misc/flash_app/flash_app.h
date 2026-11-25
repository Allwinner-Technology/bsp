/* SPDX-License-Identifier: GPL-2.0-only
 * Copyright (C) 2020-2026 Allwinner Technology Co., Ltd.
 */
/*
 * SUNXI Flash App Driver
 */

#ifndef __FLASH_APP_H__
#define __FLASH_APP_H__

#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/version.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/uaccess.h>
#include <linux/mtd/mtd.h>
#include <linux/slab.h>
#include <linux/mtd/aw-spinand.h>
#include <linux/delay.h>
#include <linux/init.h>
#include <linux/genhd.h>
#include <linux/buffer_head.h>
#include <linux/mmc/card.h>
#include <linux/device.h>

#include <uapi/flash_app/uapi_flash_app.h>

#define SUNXI_FLASH_APP_NAME		"sunxi_flash_app"
#define SECURE_STORAGE_ITEMNUM		(8)
#define GPT_SIZE			(16 * 1024)
#define SECTOR_SIZE			(512)

struct mtd_info *__mtd_next_device(int i);

int sunxi_rawpart_write(const void *part_name, loff_t to,
		size_t len, const u_char *buf);

int sunxi_rawpart_read(const void *part_name, loff_t from,
		size_t len, u_char *buf);

#endif /* __FLASH_APP_H__ */