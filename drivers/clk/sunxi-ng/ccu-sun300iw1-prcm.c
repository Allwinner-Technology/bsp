/* SPDX-License-Identifier: GPL-2.0-only
 * Copyright (C) 2020-2026 Allwinner Technology Co., Ltd.
 */

#include <linux/clk-provider.h>
#include <linux/io.h>
#include <linux/module.h>
#include <linux/of_address.h>
#include <linux/platform_device.h>
#include <linux/clk.h>
#include <linux/clk-provider.h>
#include <linux/iopoll.h>
#include <linux/slab.h>
#include <linux/syscore_ops.h>
#include <linux/module.h>
#include <linux/clkdev.h>
#include <linux/delay.h>
#include <linux/kthread.h>
#include <linux/of_platform.h>
#include <linux/fs.h>
#include <linux/cdev.h>

#include "ccu_common.h"
#include "ccu_reset.h"

#include "ccu_div.h"
#include "ccu_gate.h"
#include "ccu_mp.h"
#include "ccu_mult.h"
#include "ccu_nk.h"
#include "ccu_nkm.h"
#include "ccu_nkmp.h"
#include "ccu_nm.h"

#include "ccu-sun300iw1-prcm.h"

#define SUNXI_CCU_VERSION		"0.0.6"

static int sun300iw1_prcm_ccu_open(struct inode *inode, struct file *file)
{
	struct sunxi_prcm_dev *prcm_data = container_of(inode->i_cdev, struct sunxi_prcm_dev, cdev);
	file->private_data = prcm_data;
	return 0;
}

static int sun300iw1_prcm_ccu_release(struct inode *inode, struct file *file)
{
	return 0;
}

static long sun300iw1_prcm_ccu_ioctl(struct file *file, unsigned int cmd, unsigned long arg)
{
	unsigned int val;
	unsigned long flags;
	struct sunxi_prcm_dev *prcm_data = (struct sunxi_prcm_dev *)file->private_data;

	if (!prcm_data || !prcm_data->base)
		return -ENODEV;

	spin_lock_irqsave(&prcm_data->lock, flags);

	switch (cmd) {
	case GPRCM_IOC_DISABLE_WUP_TIME_CALIB:
		val = readl(prcm_data->base + GPRCM_RCOSC_CALIB_REG0);
		val &= ~GPRCM_WKUP_EN;
		writel(val, prcm_data->base + GPRCM_RCOSC_CALIB_REG0);
		break;
	default:
		spin_unlock_irqrestore(&prcm_data->lock, flags);
		return -EINVAL;
	}

	spin_unlock_irqrestore(&prcm_data->lock, flags);

	return 0;
}

static const struct file_operations sun300iw1_prcm_ccu_fops = {
	.owner = THIS_MODULE,
	.open = sun300iw1_prcm_ccu_open,
	.release = sun300iw1_prcm_ccu_release,
	.unlocked_ioctl = sun300iw1_prcm_ccu_ioctl,
};

static int sun300iw1_prcm_ccu_create_device_node(struct device *dev)
{
	struct sunxi_prcm_dev *prcm_data = dev_get_drvdata(dev);
	int ret;

	ret = alloc_chrdev_region(&prcm_data->dev_num, 0, 1, "sun300iw1-prcm-ccu");
	if (ret) {
		sunxi_err(dev, "Failed to alloc chrdev region\n");
		return ret;
	}

	prcm_data->class = class_create(THIS_MODULE, "sun300iw1-prcm-ccu");
	if (IS_ERR(prcm_data->class)) {
		ret = PTR_ERR(prcm_data->class);
		sunxi_err(dev, "Failed to create class\n");
		goto err_unreg_region;
	}

	cdev_init(&prcm_data->cdev, &sun300iw1_prcm_ccu_fops);
	prcm_data->cdev.owner = THIS_MODULE;
	ret = cdev_add(&prcm_data->cdev, prcm_data->dev_num, 1);
	if (ret) {
		sunxi_err(dev, "Failed to add cdev\n");
		goto err_class_destroy;
	}

	prcm_data->device = device_create(prcm_data->class, NULL, prcm_data->dev_num, NULL, "sun300iw1-prcm-ccu");
	if (IS_ERR(prcm_data->device)) {
		ret = PTR_ERR(prcm_data->device);
		sunxi_err(dev, "Failed to create device\n");
		goto err_cdev_del;
	}

	sunxi_debug(dev, "Successfully created device node /dev/sun300iw1-prcm-ccu\n");
	return ret;

err_cdev_del:
	cdev_del(&prcm_data->cdev);
err_class_destroy:
	class_destroy(prcm_data->class);
err_unreg_region:
	unregister_chrdev_region(prcm_data->dev_num, 1);

	return ret;
}

static void sun300iw1_prcm_ccu_destroy_device_node(struct sunxi_prcm_dev *prcm_data)
{
	if (!prcm_data || !prcm_data->device)
		return;

	device_destroy(prcm_data->class, prcm_data->dev_num);
	cdev_del(&prcm_data->cdev);
	class_destroy(prcm_data->class);
	unregister_chrdev_region(prcm_data->dev_num, 1);
}

/* rst_def_start */
static struct ccu_reset_map sun300iw1_prcm_ccu_resets[] = {
	[RST_RTC_WDG]		= { 0x001C, BIT(3) },
};
/* rst_def_end */

static u32 sys32k_extern_osc_fre;
static u32 sys32k_from_extern_osc;

u32 ccu_sun300iw1_get_extern32k_freq(void)
{
	if (sys32k_from_extern_osc)
		return sys32k_extern_osc_fre;

	return 0;
}

static void __iomem *map_sysrtc_base(struct device *dev)
{
	struct device_node *np = dev->of_node;
	const __be32 *gprcm_reg;
	u32 count;
	u32 base, size;

	gprcm_reg = of_get_property(np, "sysrtc_reg", &count);
	if ((!gprcm_reg) || (count != sizeof(u32) * 4))
		return NULL;

	base = be32_to_cpu(gprcm_reg[1]);
	size = be32_to_cpu(gprcm_reg[3]);

	return ioremap(base, size);
}

static int enable_rccal_32k(struct device *dev)
{
	u32 val;
	u32 div;
	u32 hosc_fre;
	int ret_val = 0;
	struct clk *hosc_clock;
	struct ccu_reset *reset;
	struct sunxi_prcm_dev *prcm_data;

	prcm_data = dev_get_drvdata(dev);
	reset = prcm_data->reset;

	hosc_clock = devm_clk_get(dev, "hosc");
	if (!IS_ERR(hosc_clock)) {
		hosc_fre = clk_get_rate(hosc_clock);

		if (hosc_fre) {
			writel(GPRCM_PHASE_TARGET, reset->base + GPRCM_RCOSC_CALIB_REG1);
			writel(GPRCM_CNT_TARGET, reset->base + GPRCM_RCOSC_CALIB_REG2);

			/* 125:  32000 / 256 = 125 (32000 represents a clock rate of 32K)
			 * 32:   8192  / 256 = 125 (8192 represents the fixed count value of RCOSC clock)
			 * 64 bit division operation is not supported, so the following steps should be taken
			 */
			div = hosc_fre / 32000 * GPRCM_CNT_TARGET;
			writel(div, reset->base + GPRCM_RCOSC_CALIB_REG3);

			val = readl(reset->base + GPRCM_RCOSC_CALIB_REG0);
			writel(GPRCM_WKUP_TIME | val, reset->base + GPRCM_RCOSC_CALIB_REG0);

			val = readl(reset->base + GPRCM_RCOSC_CALIB_REG0);
			writel(GPRCM_RCO_CALIB | val, reset->base + GPRCM_RCOSC_CALIB_REG0);

			val = readl(reset->base + GPRCM_RCOSC_CALIB_REG0);
			writel(GPRCM_RCO_CALIB_SW_REQ | val, reset->base + GPRCM_RCOSC_CALIB_REG0);

			udelay(100);

			val = readl(reset->base + GPRCM_RCOSC_CALIB_REG0);
			writel(GPRCM_WKUP_EN | val, reset->base + GPRCM_RCOSC_CALIB_REG0);

			val = readl(reset->base + GPRCM_RCOSC_CALIB_REG0);
			writel(GPRCM_RSTN | val, reset->base + GPRCM_RCOSC_CALIB_REG0);

			val = readl(reset->base + GPRCM_REST_CONTROL);
			writel(GPRCM_RCCAL_RSTN | val, reset->base + GPRCM_REST_CONTROL);
		} else {
			sunxi_err(NULL, "hosc clk fre is 0\n");
			ret_val = -EINVAL;
		}
	} else {
		sunxi_err(NULL, "get hosc clk fre err\n");
		ret_val = -EINVAL;
	}

	return ret_val;

}

static void sun300iw1_change_sysrct(struct device *dev, void __iomem *sysrtc_base, int mode)
{
	u32 extern_clk_fre = XO32K_FRE_32000, val;
	struct device_node *node = dev->of_node;
	u32 hosc_fre;
	struct clk *hosc_clock;
	hosc_clock = devm_clk_get(dev, "hosc");

	if (!IS_ERR(hosc_clock)) {
		/* change rtc clk src is xo32k */
		val = readl(sysrtc_base);

		hosc_fre = clk_get_rate(hosc_clock);

		val &= ~SYSRTC_CTRL_HOSC_SEL;

		if (HOSC_FRE_24M == hosc_fre) {
			val |= SYSRTC_CTRL_HOSC_24M;
		} else if (HOSC_FRE_40M == hosc_fre) {
			val |= SYSRTC_CTRL_HOSC_40M;
		} else {
			sunxi_err(dev, "prcm hosc fre get error\n");
		}

		if (mode == SYS32K_EXTERN) {
			if (of_property_read_u32(node, "extern_fre", &extern_clk_fre) != 0) {
				sunxi_err(dev, "Failed to read 'extern_fre' property\n");
				return;
			}

			if (XO32K_FRE_32768 == extern_clk_fre) {
				val |= SYSRTC_CTRL_RTC_FREQ_SEL;
			} else if (XO32K_FRE_32000 == extern_clk_fre) {
				val &= SYSRTC_CTRL_RTC_FREQ_SEL;
			} else {
				sunxi_err(dev, "prcm extern_clk_fre get error\n");
			}
			sys32k_extern_osc_fre = extern_clk_fre;
			sys32k_from_extern_osc = 1;

			val &= ~SYSRTC_CTRL_32K_SEL;
			val |= SYSRTC_CTRL_LFCLK_SEL;
		} else if (mode == SYS32K_INTERNAL) {
			sys32k_from_extern_osc = 0;
			sys32k_extern_osc_fre = 0;
			val &= ~SYSRTC_CTRL_RTC_FREQ_SEL;
			val &= ~SYSRTC_CTRL_32K_SEL;
			val |= SYSRTC_CTRL_32K_SEL_RCCAL;
		} else {
			sunxi_err(dev, "prcm sysrtc clk mode error\n");
		}
		writel(val, sysrtc_base);
	}

}

static int sun300iw1_extern_32k_enable(struct device *dev)
{
	u32 val, old_val, i, times = 0;
	struct ccu_reset *reset;
	struct sunxi_prcm_dev *prcm_data;

	prcm_data = dev_get_drvdata(dev);
	reset = prcm_data->reset;

	/* enable extern 32k */
	val = readl(reset->base + GPRCM_LPCLK_CTRL_REG);
	old_val = val;
	val &= (~GPRCM_XO32K_CLTRIM);
	val |= GPRCM_XO32K_EN;
	writel(val, reset->base + GPRCM_LPCLK_CTRL_REG);

	for (i = 0; i < 130; i++) {
		msleep(8);
		val = readl(reset->base + GPRCM_LPCLK_STATUS_REG);
		if (val & GPRCM_XO32K_RDY) {
			times++;
			if (XO32K_READY_TIMES == times)
				return 0;
		} else {
			times = 0;
		}
	}

	old_val &= ~GPRCM_XO32K_EN;
	writel(old_val, reset->base + GPRCM_LPCLK_CTRL_REG);
	sunxi_err(dev, "enable extern 32k error\n");
	return -1;
}

static void sun300iw1_change_rccal(struct device *dev, void __iomem *sysrtc_base)
{
	int ret_val;
	u32 val;
	struct ccu_reset *reset;
	struct sunxi_prcm_dev *prcm_data;

	prcm_data = dev_get_drvdata(dev);
	reset = prcm_data->reset;

	/* change sys32k src is rccal */
	val = readl(reset->base + GPRCM_LPCLK_CTRL_REG);
	val |= GPRCM_RCCAL_32K_SEL;
	writel(val, reset->base + GPRCM_LPCLK_CTRL_REG);

	/* enable rccal */
	ret_val = enable_rccal_32k(dev);
	if (ret_val)
		sunxi_err(dev, "enable rccal32k error\n");

	sun300iw1_change_sysrct(dev, sysrtc_base, SYS32K_INTERNAL);

	return;
}

static int sun300iw1_sys32k_change(void *args)
{
	u32 val;
	int ret_val;
	struct device *dev = args;
	struct ccu_reset *reset;
	const char *extern_32k_status;
	struct device_node *node = dev->of_node;
	void __iomem *sysrtc_base = map_sysrtc_base(dev);
	struct sunxi_prcm_dev *prcm_data;

	prcm_data = dev_get_drvdata(dev);
	reset = prcm_data->reset;

	/* determine if the 32K configuration is complete? */
	val = readl(reset->base + GPRCM_LPCLK_CTRL_REG);
	if (!(val & (GPRCM_RCCAL_32K_SEL | GPRCM_XO32K_CLK_SEL))) {

		/* start configure 32k */
	    if (of_property_read_string(node, "extern_32k", &extern_32k_status) != 0) {
			sunxi_err(dev, "Failed to read 'extern_32k' property\n");
			return -EINVAL;
		}

		/* determine whether to use external 32k */
		if (strcmp(extern_32k_status, "disabled")) {
			/* enable extern 32k */
			ret_val = sun300iw1_extern_32k_enable(dev);
			if (!ret_val) {
				/* change sys32k src is rccal */
				val = readl(reset->base + GPRCM_LPCLK_CTRL_REG);
				val |= GPRCM_RCCAL_32K_SEL;
				writel(val, reset->base + GPRCM_LPCLK_CTRL_REG);

				/* change lpclk src is xo32k */
				val = readl(reset->base + GPRCM_LPCLK_CTRL_REG);
				val |= GPRCM_XO32K_CLK_SEL;
				writel(val, reset->base + GPRCM_LPCLK_CTRL_REG);

				udelay(40);

				/* change sys32k src is xo32k */
				val = readl(reset->base + GPRCM_LPCLK_CTRL_REG);
				val &= (~GPRCM_RCCAL_32K_SEL);
				writel(val, reset->base + GPRCM_LPCLK_CTRL_REG);

				sun300iw1_change_sysrct(dev, sysrtc_base, SYS32K_EXTERN);
			} else {
				sunxi_warn(dev, "enable extern 32k error, change rccal\n");
				sun300iw1_change_rccal(dev, sysrtc_base);
			}
		} else {
			sun300iw1_change_rccal(dev, sysrtc_base);
		}
	}

	prcm_data->sys32k_task = NULL;

	return 0;
}

static int sun300iw1_prcm_ccu_really_probe(struct device *dev)
{
	int ret;
	struct sunxi_prcm_dev *prcm_data;

	prcm_data = devm_kzalloc(dev, sizeof(*prcm_data), GFP_KERNEL);
	if (!prcm_data) {
		sunxi_err(dev, "Failed to allocate driver data\n");
		return -ENOMEM;
	}

	prcm_data->base = of_iomap(dev->of_node, 0);
	if (IS_ERR(prcm_data->base)) {
		ret = PTR_ERR(prcm_data->base);
		goto err_free_drvdata;
	}

	spin_lock_init(&prcm_data->lock);

	prcm_data->reset = devm_kzalloc(dev, sizeof(*prcm_data->reset), GFP_KERNEL);
	if (!prcm_data->reset) {
		sunxi_err(dev, "sunxi prcm ccu probe error\n");
		ret = -ENOMEM;
		goto err_iounmap;
	}

	prcm_data->reset->rcdev.of_node = dev->of_node;
	prcm_data->reset->rcdev.ops = &ccu_reset_ops;
	prcm_data->reset->rcdev.owner = THIS_MODULE;
	prcm_data->reset->rcdev.nr_resets = ARRAY_SIZE(sun300iw1_prcm_ccu_resets);
	prcm_data->reset->base = prcm_data->base;
	prcm_data->reset->lock = &prcm_data->lock;
	prcm_data->reset->reset_map = sun300iw1_prcm_ccu_resets;

	ret = reset_controller_register(&prcm_data->reset->rcdev);
	if (ret) {
		sunxi_err(dev, "sunxi prcm ccu probe error\n");
		goto err_free_reset;
	}

	dev_set_drvdata(dev, prcm_data);

	prcm_data->dev_np = dev;

	ret = sun300iw1_prcm_ccu_create_device_node(dev);
	if (ret) {
		sunxi_err(dev, "Failed to create device node, continuing without ioctl interface\n");
		goto err_unregister_reset;
	}

	prcm_data->sys32k_task = kthread_run(sun300iw1_sys32k_change, dev, "change_sys32k");
	if (IS_ERR(prcm_data->sys32k_task)) {
		ret = PTR_ERR(prcm_data->sys32k_task);
		sunxi_err(dev, "sun300iw1_prcm_ccu change 32k thread creat failed\n");
		goto err_destroy_device_node;
	}

	sunxi_info(dev, "sunxi prcm ccu driver version: %s\n", SUNXI_CCU_VERSION);

	return ret;

err_destroy_device_node:
	sun300iw1_prcm_ccu_destroy_device_node(prcm_data);
err_unregister_reset:
	reset_controller_unregister(&prcm_data->reset->rcdev);
err_free_reset:
	devm_kfree(dev, prcm_data->reset);
err_iounmap:
	iounmap(prcm_data->base);
err_free_drvdata:
	devm_kfree(dev, prcm_data);

	return ret;
}

static int sun300iw1_prcm_ccu_probe(struct platform_device *pdev)
{
	int ret;
	struct device *dev = &pdev->dev;

	ret = sun300iw1_prcm_ccu_really_probe(dev);
	if (ret)
		sunxi_err(NULL, "sun300iw1_prcm_ccu probe failed\n");

	return ret;
}

static int sun300iw1_prcm_ccu_remove(struct platform_device *pdev)
{
	struct sunxi_prcm_dev *prcm_data = dev_get_drvdata(&pdev->dev);

	if (!prcm_data)
		return 0;

	if (prcm_data->sys32k_task)
		kthread_stop(prcm_data->sys32k_task);

	sun300iw1_prcm_ccu_destroy_device_node(prcm_data);

	if (prcm_data->reset)
		reset_controller_unregister(&prcm_data->reset->rcdev);

	if (prcm_data->base)
		iounmap(prcm_data->base);

	return 0;
}

static const struct of_device_id sun300iw1_prcm_ccu_ids[] = {
	{ .compatible = "allwinner,sun300iw1-prcm-ccu" },
	{ }
};

static struct platform_driver sun300iw1_prcm_ccu_driver = {
	.probe	= sun300iw1_prcm_ccu_probe,
	.remove	= sun300iw1_prcm_ccu_remove,
	.driver	= {
		.name	= "sun300iw1-prcm-ccu",
		.of_match_table	= sun300iw1_prcm_ccu_ids,
	},
};

static int __init sun300iw1_prcm_ccu_init(void)
{
	int err;

	err = platform_driver_register(&sun300iw1_prcm_ccu_driver);
	if (err)
		sunxi_err(NULL, "register ccu sun300iw1_prcm failed\n");

	return err;
}

core_initcall(sun300iw1_prcm_ccu_init);

static void __exit sun300iw1_prcm_ccu_exit(void)
{
	platform_driver_unregister(&sun300iw1_prcm_ccu_driver);
}
module_exit(sun300iw1_prcm_ccu_exit);

MODULE_DESCRIPTION("Allwinner sun300iw1_prcm clk driver");
MODULE_AUTHOR("rengaomin<rengaomin@allwinnertech.com>");
MODULE_LICENSE("GPL");
MODULE_VERSION(SUNXI_CCU_VERSION);
