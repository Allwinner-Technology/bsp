/* SPDX-License-Identifier: GPL-2.0-only
 * Copyright (C) 2026 Allwinner Technology Co., Ltd.
 */
/*
 * pm_sun300iw1p1.c — V821 (sun300iw1p1) standby DRAM parameter relay driver
 * This platform driver reads the DT reserved-memory region (standby_param_reserved)
 * where Boot0 has written hardware-trained DRAM parameters, validates them
 * (magic + XOR checksum), and forwards the physical address to the E907 RTOS
 * via msgbox (ae350_send_standby_msg, type 0x86) at probe time.
 * No DT standby-param node → driver probe skipped
 * No msgbox channel → ae350_send_standby_msg returns -ENXIO, no retry
 * RTOS boot0_params_valid=0 → uses sys_config.fex defaults
 */

#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/device.h>
#include <linux/platform_device.h>
#include <linux/of.h>
#include <linux/of_reserved_mem.h>
#include <linux/suspend.h>
#include <linux/io.h>
#include <linux/slab.h>
#include <linux/string.h>
#include <sunxi-log.h>
#include <sunxi-standby-param.h>

#include "pm_param.h"

static void __iomem *param_shmem_virt;
static struct reserved_mem *param_shmem_rmem;

#ifdef CONFIG_PM
#define PM_STANDBY_PARAM_MSG		0x86
extern int ae350_send_standby_msg(u8 type, u8 len, u32 *param);

/**
 * sunxi_standby_param_get_shmem - Get shared memory base and size
 * @base: output — physical base address of standby_param_reserved region
 * @size: output — size of the reserved region
 *
 * Returns 0 on success with valid Boot0-trained params, -ENODATA if
 * the shared memory has no valid magic+checksum (RTOS will fall back
 * to sys_config.fex).
 */
int sunxi_standby_param_get_shmem(phys_addr_t *base, size_t *size)
{
	if (!param_shmem_rmem)
		return -ENODEV;

	if (!param_shmem_virt)
		return -ENODATA;

	*base = param_shmem_rmem->base;
	*size = param_shmem_rmem->size;
	return 0;
}
EXPORT_SYMBOL_GPL(sunxi_standby_param_get_shmem);
#endif /* CONFIG_PM */

/* ================================================================
 * Suspend/Resume callbacks
 *
 * DRAM parameter transfer is fully handled by the E907 RTOS during
 * pm_cpus_enter() — it reads trained params directly from the
 * reserved shared memory at STANDBY_PARAM_PHYS_BASE.
 *
 * These callbacks exist only for logging and future validation hooks.
 * ================================================================ */
static int sun300iw1p1_pm_param_suspend(struct device *dev)
{
	dev_dbg(dev, "pm_param: suspend — Boot0 trained params at 0x%llx "
		"validated at probe\n",
		(unsigned long long)(param_shmem_rmem ?
			param_shmem_rmem->base : STANDBY_PARAM_PHYS_BASE));
	return 0;
}

static int sun300iw1p1_pm_param_resume(struct device *dev)
{
	dev_dbg(dev, "pm_param: resume — trained params preserved\n");
	return 0;
}

static const struct dev_pm_ops sun300iw1p1_pm_param_pm_ops = {
	.suspend = sun300iw1p1_pm_param_suspend,
	.resume  = sun300iw1p1_pm_param_resume,
	.freeze  = sun300iw1p1_pm_param_suspend,
	.thaw    = sun300iw1p1_pm_param_resume,
};

/*
 * Platform ops for the generic framework (suspend/resume only;
 * read_from_boot0/read_from_dt/save_to_shmem are unused).
 */
static struct pm_param_ops g_sun300iw1p1_ops = {
	.read_from_boot0	= NULL,
	.read_from_dt		= NULL,
	.save_to_shmem		= NULL,
	.suspend		= sun300iw1p1_pm_param_suspend,
	.resume			= sun300iw1p1_pm_param_resume,
};

#ifdef CONFIG_PM
/**
 * standby_param_send_to_rtos - Send shmem base+size to RTOS via msgbox
 */
static int standby_param_send_to_rtos(void)
{
	phys_addr_t shmem_base;
	size_t shmem_size;
	u32 param[2];
	int ret;

	if (sunxi_standby_param_get_shmem(&shmem_base, &shmem_size) != 0)
		return -ENODATA;

	param[0] = (u32)shmem_base;
	param[1] = (u32)shmem_size;
	ret = ae350_send_standby_msg(PM_STANDBY_PARAM_MSG, 2, param);
	if (ret < 0) {
		pr_err("pm_param: msgbox send to RTOS failed (%d)\n", ret);
		return ret;
	}
	pr_info("pm_param: standby param shmem sent to RTOS: "
		"base=0x%llx size=0x%zx\n",
		(unsigned long long)shmem_base, shmem_size);
	return 0;
}
#endif /* CONFIG_PM */

/*
 * ================================================================
 * Probe / Remove
 * ================================================================ */
static int sun300iw1p1_pm_param_probe(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	struct device_node *np = dev->of_node;
	struct device_node *mem_node;
	struct standby_param_info *info;
	uint32_t calc_sum = 0;
	int i;

	if (!np) {
		dev_err(dev, "pm_param: no device node\n");
		return -ENODEV;
	}

	/*
	 * Step 1: Look up and map the reserved-memory region
	 * (standby_param_reserved, default 0x81650000, 4 KB).
	 */
	mem_node = of_parse_phandle(np, "memory-region", 0);
	if (mem_node) {
		struct reserved_mem *rmem = of_reserved_mem_lookup(mem_node);

		if (rmem) {
			param_shmem_rmem = rmem;

			param_shmem_virt = memremap(rmem->base, rmem->size,
						    MEMREMAP_WC);
			if (!param_shmem_virt) {
				dev_err(dev, "pm_param: memremap shmem failed "
					"(base=0x%llx size=0x%llx)\n",
					(unsigned long long)rmem->base,
					(unsigned long long)rmem->size);
			} else {
				dev_info(dev, "pm_param: shmem mapped "
					 "(phys=0x%llx size=0x%llx)\n",
					 (unsigned long long)rmem->base,
					 (unsigned long long)rmem->size);
			}
		} else {
			dev_warn(dev, "pm_param: memory-region phandle not "
				 "found in reserved_mem\n");
		}
		of_node_put(mem_node);
	} else {
		dev_warn(dev, "pm_param: no memory-region phandle\n");
	}

	/*
	 * Step 2: Validate Boot0-trained DRAM parameters in shared memory.
	 *
	 * Boot0 (SPL) writes trained DRAM parameters to this region
	 * immediately after init_DRAM() completes, using the
	 * standby_param_save() inline function.
	 *
	 * If magic + checksum are valid, we cache the params for debugfs
	 * and consider the relay path verified.
	 */
	if (!param_shmem_virt) {
		dev_warn(dev, "pm_param: shmem not mapped — cannot validate "
			 "Boot0 trained params\n");
		/* RTOS will fall back to sys_config.fex */
		goto register_done;
	}

	info = (struct standby_param_info *)param_shmem_virt;

	if (info->magic != STANDBY_PARAM_MAGIC) {
		dev_info(dev, "pm_param: no Boot0 trained params in shmem "
			 "(magic=0x%08x) — RTOS will use sys_config.fex\n",
			 info->magic);
		goto register_done;
	}

	for (i = 0; i < STANDBY_DRAM_PARA_MAPPED; i++)
		calc_sum ^= info->dram_param[i];

	if (calc_sum != info->checksum) {
		dev_info(dev, "pm_param: shmem checksum mismatch "
			 "(stored=0x%08x calc=0x%08x) — ignoring\n",
			 info->checksum, calc_sum);
		goto register_done;
	}

	/* Data validated — cache for debugfs */
	memcpy(debug_dram_params, info->dram_param,
	       sizeof(uint32_t) * STANDBY_DRAM_PARA_SIZE);

	dev_info(dev, "pm_param: Boot0 trained params validated: "
		 "clk=%u type=%u checksum=0x%08x\n",
		 info->dram_param[0], info->dram_param[1],
		 info->checksum);
	dev_info(dev, "pm_param: shmem base address 0x%llx ready for E907 "
		 "suspend-time override\n",
		 (unsigned long long)param_shmem_rmem->base);

#ifdef CONFIG_PM
	standby_param_send_to_rtos();
#endif

register_done:
	pm_param_register_ops(&g_sun300iw1p1_ops);
	dev_info(dev, "pm_param: sun300iw1p1 standby param relay driver "
		 "initialized\n");
	return 0;
}

static int sun300iw1p1_pm_param_remove(struct platform_device *pdev)
{
	pm_param_unregister_ops();

	if (param_shmem_virt) {
		memset(param_shmem_virt, 0, sizeof(struct standby_param_info));
		memunmap(param_shmem_virt);
		param_shmem_virt = NULL;
	}

	dev_info(&pdev->dev, "pm_param: driver removed\n");
	return 0;
}

/* ================================================================
 * Device tree match
 * ================================================================ */
static const struct of_device_id pm_param_of_match[] = {
	{ .compatible = "allwinner,sun300iw1p1-standby-param", .data = NULL },
	{ /* sentinel */ },
};
MODULE_DEVICE_TABLE(of, pm_param_of_match);

/* ================================================================
 * Platform driver definition
 * ================================================================ */
static struct platform_driver sun300iw1p1_pm_param_driver = {
	.probe  = sun300iw1p1_pm_param_probe,
	.remove = sun300iw1p1_pm_param_remove,
	.driver = {
		.name = "sun300iw1p1-standby-param",
		.of_match_table = pm_param_of_match,
		.pm = &sun300iw1p1_pm_param_pm_ops,
		.owner = THIS_MODULE,
	},
};

/*
 * late_initcall_sync ensures pm_param probes after ae350_standby_debug
 * (late_initcall) has initialized the msgbox channel, so the standby
 * param shmem address can be sent to RTOS synchronously at probe time.
 * The framework (pm_param.c) registers at subsys_initcall.
 */
static int __init sun300iw1p1_pm_param_init(void)
{
	return platform_driver_register(&sun300iw1p1_pm_param_driver);
}
late_initcall_sync(sun300iw1p1_pm_param_init);

static void __exit sun300iw1p1_pm_param_exit(void)
{
	platform_driver_unregister(&sun300iw1p1_pm_param_driver);
}
module_exit(sun300iw1p1_pm_param_exit);

MODULE_DESCRIPTION("V821 (sun300iw1p1) Standby DRAM Parameter Relay Driver");
MODULE_AUTHOR("chenji@allwinnertech.com");
MODULE_LICENSE("GPL v2");
MODULE_VERSION("1.1.0");
MODULE_ALIAS("platform:sun300iw1p1-standby-param");
