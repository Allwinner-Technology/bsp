/* SPDX-License-Identifier: GPL-2.0-only
 * Copyright (C) 2026 Allwinner Technology Co., Ltd.
 */
/*
 * sunxi-standby-param.h - Shared data structures for standby DRAM parameter
 * passing between Boot0 / Linux (A27) / E907 RTOS
 * Memory is accessed by both:
 * - Linux A27 core (via memremap + dma_sync_single_for_device)
 * - E907 RTOS core (via physical address + cache invalidate)
 * IMPORTANT: A copy of the struct and constants in this file is maintained
 * in the RTOS tree at:
 * rtos/.../plat_sun300iw1p1/firmware/include/standby_param_override.h
 * Keep both files in sync.
 */

#ifndef __SUNXI_STANDBY_PARAM_H__
#define __SUNXI_STANDBY_PARAM_H__

#include <linux/types.h>

/*
 * Magic numbers:
 *   STANDBY_PARAM_MAGIC      (0x5a5a0721) — written by Linux, read by E907
 *   STANDBY_PARAM_INFO_MAGIC (0x07215a5a) — reserved for Boot0→Linux use
 *
 * The pair (0x5a5a0721, 0x07215a5a) are byte-order reversals of each other
 * and can be used for endianness detection if needed.
 */
#define STANDBY_PARAM_MAGIC		0x5a5a0721
#define STANDBY_PARAM_INFO_MAGIC	0x07215a5a

/* Number of DRAM parameter entries in the shared array (dram_para[32]) */
#define STANDBY_DRAM_PARA_SIZE		32

/**
 * struct standby_param_info - Shared memory layout for DRAM parameters
 * @magic:     Magic number (STANDBY_PARAM_MAGIC) indicating valid data
 * @dram_param: Array of 32 DRAM parameter values from Boot0
 *              (indices 0~23 map to __dram_para_t fields,
 *               indices 24~31 are Boot0 extension params, not mapped)
 * @checksum:  XOR checksum covering dram_param[0]~dram_param[23]
 *             (24 entries matching __dram_para_t field count)
 *
 * This structure is written by the Linux pm_param driver at probe time
 * and read synchronously by the E907 RTOS in pm_cpus_enter().
 *
 * Physical base address is defined by the device tree reserved-memory
 * node "standby_param_reserved" (recommended: 0x81650000, 4KB).
 */
struct standby_param_info {
	uint32_t magic;
	uint32_t dram_param[STANDBY_DRAM_PARA_SIZE];
	uint32_t checksum;
};

/*
 * sunxi_standby_param_get_shmem - Get shared memory base and size
 * @base: output — physical base address of standby_param_reserved region
 * @size: output — size of the reserved region
 *
 * Returns 0 on success, -ENODEV if no reserved-memory region was found,
 * -ENODATA if the region was not mapped during probe.
 *
 * Declared here so that ae350_standby_debug and other drivers can query
 * the standby_param_reserved address at runtime and forward it to the
 * E907 RTOS via msgbox, eliminating the need for a compile-time constant.
 */
#ifdef CONFIG_PM
int sunxi_standby_param_get_shmem(phys_addr_t *base, size_t *size);
#endif

/*
 * Recommended reserved-memory physical base address for the shared memory.
 * MUST match the value in:
 *   1. Device tree: reserved-memory/standby_param_reserved reg = <...>
 *   2. RTOS side:   STANDBY_PARAM_PHYS_BASE in standby_param_override.h
 *
 * DO NOT use 0x83000000 — it is already occupied by CFG_KERNEL_LOAD_ADDR
 * or ION size_pool on most V821 board variants.
 */
#define STANDBY_PARAM_PHYS_BASE		0x81650000
#define STANDBY_PARAM_SIZE		0x1000		/* 4 KB */

/*
 * Number of __dram_para_t fields that are actually mapped from dram_para[].
 * dram_para[0]~dram_para[23] map to dram_clk~dram_tpr13 (24 fields).
 * dram_para[24]~dram_para[31] have no counterpart in __dram_para_t.
 */
#define STANDBY_DRAM_PARA_MAPPED	24

#endif /* __SUNXI_STANDBY_PARAM_H__ */
