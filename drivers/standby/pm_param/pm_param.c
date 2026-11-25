/* SPDX-License-Identifier: GPL-2.0-only
 * Copyright (C) 2026 Allwinner Technology Co., Ltd.
 */
/*
 * pm_param.c - Generic Allwinner standby parameter driver framework
 * This driver framework provides the infrastructure for platform-specific
 * standby parameter implementations. It manages the registration of
 * pm_param_ops and provides common debugfs/sysfs interfaces.
 * Supported platforms:
 * - sun300iw1p1 (V821/V821B): DRAM parameter Boot0 direct-read + DT fallback
 * Architecture note (RISC-V):
 * V821 uses RISC-V RV32, NOT ARM/ARM64. The parent Kconfig in
 * bsp/drivers/standby/ restricts to (ARM || ARM64), so this driver
 * has its own Kconfig independent of that restriction.
 */

#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/device.h>
#include <linux/platform_device.h>
#include <linux/of.h>
#include <linux/slab.h>
#include <linux/debugfs.h>
#include <linux/seq_file.h>
#include <linux/uaccess.h>

#include "pm_param.h"
#include <sunxi-standby-param.h>

static struct pm_param_ops *g_ops;
static struct dentry *pm_param_debugfs_dir;
/* non-static: referenced by platform driver (pm_sun300iw1p1.c) for debugfs */
uint32_t debug_dram_params[STANDBY_DRAM_PARA_SIZE];

/*
 * Platform ops registration
 */
void pm_param_register_ops(struct pm_param_ops *ops)
{
	g_ops = ops;
}
EXPORT_SYMBOL_GPL(pm_param_register_ops);

void pm_param_unregister_ops(void)
{
	g_ops = NULL;
}
EXPORT_SYMBOL_GPL(pm_param_unregister_ops);

/*
 * CRC/XOR helpers
 */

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
uint32_t pm_param_checksum(const uint32_t *params)
{
	uint32_t sum = 0;
	int i;

	for (i = 0; i < STANDBY_DRAM_PARA_MAPPED; i++)
		sum ^= params[i];

	return sum;
}
EXPORT_SYMBOL_GPL(pm_param_checksum);

/*
 * Debugfs interface
 */

#ifdef CONFIG_DEBUG_FS

static int pm_param_debugfs_show(struct seq_file *s, void *data)
{

	if (!g_ops) {
		seq_puts(s, "pm_param: no platform ops registered\n");
		return 0;
	}

	seq_printf(s, "STANDBY_PARAM_PHYS_BASE: 0x%08x\n", STANDBY_PARAM_PHYS_BASE);
	seq_printf(s, "magic:                   0x%08x (expected 0x%08x)\n",
		   debug_dram_params[0] ? STANDBY_PARAM_MAGIC : 0,
		   STANDBY_PARAM_MAGIC);

	/* If dram_params are loaded, show them */
	if (debug_dram_params[0] || debug_dram_params[1]) {
		seq_puts(s, "\n--- DRAM Parameters ---\n");
		seq_printf(s, "  [ 0] dram_clk    = %u\n", debug_dram_params[0]);
		seq_printf(s, "  [ 1] dram_type   = %u\n", debug_dram_params[1]);
		seq_printf(s, "  [ 2] dram_zq     = %u\n", debug_dram_params[2]);
		seq_printf(s, "  [ 3] dram_odt_en = %u\n", debug_dram_params[3]);
		seq_printf(s, "  [ 4] dram_para1  = 0x%08x\n", debug_dram_params[4]);
		seq_printf(s, "  [ 5] dram_para2  = 0x%08x\n", debug_dram_params[5]);
		seq_printf(s, "  [ 6] dram_mr0    = 0x%08x\n", debug_dram_params[6]);
		seq_printf(s, "  [ 7] dram_mr1    = 0x%08x\n", debug_dram_params[7]);
		seq_printf(s, "  [ 8] dram_mr2    = 0x%08x\n", debug_dram_params[8]);
		seq_printf(s, "  [ 9] dram_mr3    = 0x%08x\n", debug_dram_params[9]);
		seq_printf(s, "  [10] dram_tpr0   = 0x%08x\n", debug_dram_params[10]);
		seq_printf(s, "  [11] dram_tpr1   = 0x%08x\n", debug_dram_params[11]);
		seq_printf(s, "  [12] dram_tpr2   = 0x%08x\n", debug_dram_params[12]);
		seq_printf(s, "  [13] dram_tpr3   = 0x%08x\n", debug_dram_params[13]);
		seq_printf(s, "  [14] dram_tpr4   = 0x%08x\n", debug_dram_params[14]);
		seq_printf(s, "  [15] dram_tpr5   = 0x%08x\n", debug_dram_params[15]);
		seq_printf(s, "  [16] dram_tpr6   = 0x%08x\n", debug_dram_params[16]);
		seq_printf(s, "  [17] dram_tpr7   = 0x%08x\n", debug_dram_params[17]);
		seq_printf(s, "  [18] dram_tpr8   = 0x%08x\n", debug_dram_params[18]);
		seq_printf(s, "  [19] dram_tpr9   = 0x%08x\n", debug_dram_params[19]);
		seq_printf(s, "  [20] dram_tpr10  = 0x%08x\n", debug_dram_params[20]);
		seq_printf(s, "  [21] dram_tpr11  = 0x%08x\n", debug_dram_params[21]);
		seq_printf(s, "  [22] dram_tpr12  = 0x%08x\n", debug_dram_params[22]);
		seq_printf(s, "  [23] dram_tpr13  = 0x%08x\n", debug_dram_params[23]);
		seq_printf(s, "  [24~31] (Boot0 ext — unmapped)\n");
		seq_printf(s, "  checksum (xor[0..23]) = 0x%08x\n",
			   pm_param_checksum(debug_dram_params));
	} else {
		seq_puts(s, "\nDRAM parameters not loaded.\n");
	}

	return 0;
}

static int pm_param_debugfs_open(struct inode *inode, struct file *file)
{
	return single_open(file, pm_param_debugfs_show, inode->i_private);
}

static const struct file_operations pm_param_debugfs_fops = {
	.open		= pm_param_debugfs_open,
	.read		= seq_read,
	.llseek		= seq_lseek,
	.release	= single_release,
};

static void pm_param_debugfs_init(void)
{
	pm_param_debugfs_dir = debugfs_create_dir("pm_param", NULL);
	if (IS_ERR(pm_param_debugfs_dir)) {
		pr_err("pm_param: Failed to create debugfs dir\n");
		return;
	}

	debugfs_create_file("params", 0444, pm_param_debugfs_dir,
			    NULL, &pm_param_debugfs_fops);
}

static void pm_param_debugfs_exit(void)
{
	debugfs_remove_recursive(pm_param_debugfs_dir);
}

#else /* !CONFIG_DEBUG_FS */

static inline void pm_param_debugfs_init(void) { }
static inline void pm_param_debugfs_exit(void) { }

#endif /* CONFIG_DEBUG_FS */

/*
 * Module init/exit
 */

static int __init pm_param_init(void)
{
	pr_info("pm_param: Standby parameter driver framework loaded\n");
	pm_param_debugfs_init();
	return 0;
}

static void __exit pm_param_exit(void)
{
	pm_param_debugfs_exit();
	pr_info("pm_param: Standby parameter driver framework unloaded\n");
}

subsys_initcall(pm_param_init);
module_exit(pm_param_exit);

MODULE_DESCRIPTION("Allwinner Standby Parameter Driver Framework");
MODULE_AUTHOR("chenji@allwinnertech.com");
MODULE_LICENSE("GPL v2");
MODULE_VERSION("1.0.0");
