/* SPDX-License-Identifier: GPL-2.0-only
 * Copyright (C) 2020-2026 Allwinner Technology Co., Ltd.
 */
/*
 * secure storage driver for sunxi platform
 */

#ifndef _SST_STORAGE_H_
#define _SST_STORAGE_H_

struct sst_storage_data{
	int32_t id;
	unsigned char *buf;
	uint32_t len;
	uint32_t offset;
};

struct fcrypt {
	struct sst_storage_data key_store;
	struct work_struct work;
	struct completion work_end;
	struct mutex mutex;
	unsigned char *temp_data;
	unsigned int cmd;
	unsigned int ret;
};

typedef struct fcrypt fcry_st;
typedef struct fcrypt *fcry_pt;

#define SECBLK_READ							_IO('V', 20)
#define SECBLK_WRITE						_IO('V', 21)
#define SECBLK_IOCTL						_IO('V', 22)

struct secblc_op_t{
	int item;
	unsigned char *buf;
	unsigned int len;
};

#endif
