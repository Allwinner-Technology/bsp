/* SPDX-License-Identifier: GPL-2.0-only
 * Copyright (C) 2026 Allwinner Technology Co., Ltd.
 */
/*
 * pm_param.h - Generic standby parameter driver ops interface
 * This file defines the platform-independent interface for standby
 * parameter drivers. Each platform provides a pm_param_ops instance
 * that handles reading DRAM parameters from Boot0/DT and writing
 * them to shared memory.
 */

#ifndef __PM_PARAM_H__
#define __PM_PARAM_H__

#include <linux/types.h>
#include <linux/device.h>

/**
 * struct pm_param_ops - Platform-specific standby parameter operations
 * @read_from_boot0: Read DRAM parameters from Boot0 memory region.
 *                   @out: output buffer (must hold at least 32 uint32_t)
 *                   @max: max number of entries to read
 *                   Returns 0 on success, -errno on failure.
 * @read_from_dt:    Read DRAM parameters from device tree as fallback.
 *                   @np: device node pointer
 *                   @out: output buffer (must hold at least 32 uint32_t)
 *                   Returns 0 on success, -errno on failure.
 * @save_to_shmem:   Write DRAM parameters to shared memory with magic + XOR.
 *                   @dram_params: input buffer of 32 uint32_t entries
 *                   Returns 0 on success, -errno on failure.
 * @suspend:         Suspend callback (called during system suspend).
 * @resume:          Resume callback (called during system resume).
 */
struct pm_param_ops {
	int (*read_from_boot0)(uint32_t *out, int max);
	int (*read_from_dt)(struct device_node *np, uint32_t *out);
	int (*save_to_shmem)(uint32_t *dram_params);
	int (*suspend)(struct device *dev);
	int (*resume)(struct device *dev);
};

/**
 * pm_param_register_ops - Register platform-specific pm_param operations
 * @ops: operation table to register
 *
 * Called by platform driver (e.g. pm_sun300iw1p1.c) during probe.
 */
void pm_param_register_ops(struct pm_param_ops *ops);

/**
 * pm_param_unregister_ops - Unregister platform-specific pm_param operations
 */
void pm_param_unregister_ops(void);

/**
 * pm_param_checksum - Compute XOR checksum over dram_param[0~23]
 * @params: input array of 32 DRAM parameter values
 *
 * XOR checksum covers only the first 24 entries (which map to the
 * 24 fields of __dram_para_t). Entries 24~31 (DQ calibration, etc.)
 * are not checksummed.
 *
 * Return: 32-bit XOR checksum
 */
uint32_t pm_param_checksum(const uint32_t *params);

/*
 * Debugfs DRAM parameter cache - populated by platform driver
 * for inspection via debugfs. Defined in pm_param.c.
 */
extern uint32_t debug_dram_params[];

#endif /* __PM_PARAM_H__ */
