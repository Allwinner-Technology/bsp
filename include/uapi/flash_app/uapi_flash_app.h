/* SPDX-License-Identifier: GPL-2.0-only WITH Linux-syscall-note
 * Copyright (C) 2020-2026 Allwinner Technology Co., Ltd.
 */
/*
 * SUNXI Flash App Driver
 */

#ifndef __UAPI_FLASH_APP_H__
#define __UAPI_FLASH_APP_H__

#include <linux/types.h>

typedef enum {
	STORAGE_NAND = 0,
	STORAGE_SD,
	STORAGE_EMMC,
	STORAGE_NOR,
	STORAGE_EMMC3,
	STORAGE_SPI_NAND,
	STORAGE_SD1,
	STORAGE_EMMC0,
	STORAGE_UFS,
} SUNXI_BOOT_STORAGE;

struct rawpart_op_param {
	char name[16];
	loff_t offset;
	size_t len;
	__u64 user_data;
};

struct secstorage_op_param {
	int item;
	unsigned int *buf;
	unsigned int len;
};

#define RAWPART_READ		_IOR('M', 1, struct rawpart_op_param)
#define RAWPART_WRITE		_IOW('M', 2, struct rawpart_op_param)
#define SECURE_STORAGE_READ	_IO('M', 3)
#define SECURE_STORAGE_WRITE	_IO('M', 4)

#endif /* __UAPI_FLASH_APP_H__ */
