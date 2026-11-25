/* SPDX-License-Identifier: GPL-2.0-only
 * Copyright (C) 2020-2026 Allwinner Technology Co., Ltd.
 */

#ifndef _CCU_SUN300IW1_PRCM_H_
#define _CCU_SUN300IW1_PRCM_H_

#include <dt-bindings/reset/sun300iw1-prcm-ccu.h>

#define CLK_NUMBER	(0)

#define GPRCM_LPCLK_CTRL_REG		0x0
#define GPRCM_RCCAL_32K_SEL		BIT(24)
#define GPRCM_XO32K_CLK_SEL		BIT(20)
#define GPRCM_XO32K_CLTRIM		GENMASK(9, 4)
#define GPRCM_XO32K_EN			BIT(2)
#define GPRCM_XO32K_CLTRIM_DEFAULT_VAL	0x180

#define GPRCM_LPCLK_STATUS_REG		0x4
#define GPRCM_XO32K_RDY			BIT(0)

#define GPRCM_RCOSC_CALIB_REG0		0xc
#define GPRCM_RCO_CALIB			BIT(29)
#define GPRCM_RSTN			BIT(28)
#define GPRCM_RCO_CALIB_SW_REQ		BIT(20)
#define GPRCM_WKUP_EN			BIT(16)
#define GPRCM_WKUP_TIME			(1600 & 0x1FFF)

#define GPRCM_RCOSC_CALIB_REG1		(0x10)
#define GPRCM_PHASE_TARGET		(0x11531)

#define GPRCM_RCOSC_CALIB_REG2		0x14
#define GPRCM_CNT_TARGET		1024

#define GPRCM_RCOSC_CALIB_REG3		0x18

#define GPRCM_REST_CONTROL		0x1c
#define GPRCM_RCCAL_RSTN		BIT(0)

#define SYSRTC_CTRL_RTC_FREQ_SEL	BIT(9)
#define SYSRTC_CTRL_HOSC_SEL		GENMASK(7, 5)
#define SYSRTC_CTRL_HOSC_24M		BIT(6)
#define SYSRTC_CTRL_HOSC_40M		BIT(5)
#define SYSRTC_CTRL_32K_SEL		GENMASK(4, 3)
#define SYSRTC_CTRL_32K_SEL_RCCAL	BIT(3)
#define SYSRTC_CTRL_LFCLK_SEL		BIT(2)

#define XO32K_READY_TIMES		4
#define XO32K_FRE_32000			32000
#define XO32K_FRE_32768			32768
#define HOSC_FRE_24M			24000000
#define HOSC_FRE_40M			40000000
#define SYS32K_EXTERN			0
#define SYS32K_INTERNAL			1

#define GPRCM_IOC_MAGIC				'c'
#define GPRCM_IOC_DISABLE_WUP_TIME_CALIB	_IOWR(GPRCM_IOC_MAGIC, 0, unsigned int)

struct sunxi_prcm_dev {
	struct ccu_reset	*reset;
	struct task_struct	*sys32k_task;
	void __iomem		*base;
	spinlock_t		lock;
	struct device		*dev_np;
	dev_t			dev_num;
	struct class		*class;
	struct cdev		cdev;
	struct device		*device;
};

#endif /* _CCU_SUN300IW1_PRCM_H_ */
