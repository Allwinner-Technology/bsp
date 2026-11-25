/* SPDX-License-Identifier: GPL-2.0-only
 * Copyright (C) 2020-2026 Allwinner Technology Co., Ltd.
 */
/*
 * Sunxi Remote processor framework
 * Base on remoteproc_internal.h
 */

#ifndef SUNXI_RPROC_FIRMWARE_H
#define SUNXI_RPROC_FIRMWARE_H

#include <linux/firmware.h>
#include <linux/version.h>

#if IS_ENABLED(CONFIG_RISCV) && (LINUX_VERSION_CODE < KERNEL_VERSION(5, 10, 0))
#define AW_RPROC_SUPPORT_ZERO_COPY_MEM_FW
#endif

#if IS_ENABLED(CONFIG_AW_REMOTEPROC_DECOMPRESS_FW)
struct lzma_header {
	char signature[4];
	u32 file_size;
	u32 original_file_size;
};

#define COMPRESSED_DATA_SECTION ".piggydata"
#endif

int sunxi_request_firmware_from_memory(const struct firmware **fw, const char *name,
				       struct device *dev);
int sunxi_register_memory_fw(const char *name, phys_addr_t addr, uint32_t len);
int sunxi_register_memory_bin_fw(const char *name, phys_addr_t addr, uint32_t len);
void sunxi_unregister_memory_fw(const char *name);

int sunxi_request_firmware_from_partition(const struct firmware **fw, const char *name,
					  size_t fw_size, struct device *dev);

#endif /* SUNXI_RPROC_FIRMWARE_H */
