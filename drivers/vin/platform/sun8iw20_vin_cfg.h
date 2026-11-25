/* SPDX-License-Identifier: GPL-2.0-only
 * Copyright (C) 2020-2026 Allwinner Technology Co., Ltd.
 */
/*
 * Hawkview ISP - sun8iw20p1_vin_cfg.h module
 */

#ifndef _SUN8IW20P1_VIN_CFG_H_
#define _SUN8IW20P1_VIN_CFG_H_

#define CSI_CCU_REGS_BASE			0x05800000
#define CSI_TOP_REGS_BASE			0x05800800

#define CSI0_REGS_BASE				0x05801000

#define ISP0_REGS_BASE				0x05809410
#define ISP1_REGS_BASE				0x05809420

#define VIPP0_REGS_BASE				0x05809430
#define VIPP1_REGS_BASE				0x05809440

#define CSI_DMA0_REG_BASE			0x05809000
#define CSI_DMA1_REG_BASE			0x05809200

#define GPIO_REGS_VBASE				0x02000000

#define VIN_MAX_DEV			2
#define VIN_MAX_CSI			1
#define VIN_MAX_TDM			0
#define VIN_MAX_CCI			1
#define VIN_MAX_MIPI			0
#define VIN_MAX_ISP			2
#define VIN_MAX_SCALER			2

#define MAX_CH_NUM			4

#endif /* _SUN8IW20P1_VIN_CFG_H_ */
