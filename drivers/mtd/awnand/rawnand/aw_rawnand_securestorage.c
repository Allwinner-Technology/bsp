/* SPDX-License-Identifier: GPL-2.0-only
 * Copyright (C) 2020-2026 Allwinner Technology Co., Ltd.
 */
/*
 * aw_rawnand_securestorage.c
 * Allwinner Technology Co., Ltd. <www.allwinnertech.com>
 */

#include <linux/mtd/aw-rawnand.h>

struct aw_nand_sec_sto rawnand_sec_sto;

int aw_rawnand_secure_storage_read(struct aw_nand_sec_sto *sec_sto,
		int item, char *buf, unsigned int len)
{
	int ret = 0;

	return ret;
}

int aw_rawnand_secure_storage_write(struct aw_nand_sec_sto *sec_sto,
		int item, char *buf, unsigned int len)
{
	int ret = 0;

	return ret;
}
