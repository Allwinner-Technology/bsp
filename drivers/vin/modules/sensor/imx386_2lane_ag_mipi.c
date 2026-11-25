/* SPDX-License-Identifier: GPL-2.0-or-later */
/* Copyright(c) 2020 - 2023 Allwinner Technology Co.,Ltd. All rights reserved. */
/*
 * A V4L2 driver for IMX386 Raw cameras.
 * ai-glass variant: imx386_2lane (2-lane MIPI), 24M MCLK.
 *
 * Copyright (c) 2017 by Allwinnertech Co., Ltd.  http://www.allwinnertech.com
 *
 * Authors:  Zhao Wei <zhaowei@allwinnertech.com>
 *    Liang WeiJie <liangweijie@allwinnertech.com>
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 */
#include "../../utility/vin_log.h"
#include <linux/init.h>
#include <linux/module.h>
#include <linux/slab.h>
#include <linux/i2c.h>
#include <linux/delay.h>
#include <linux/videodev2.h>
#include <linux/clk.h>
#include <media/v4l2-device.h>
#include <media/v4l2-mediabus.h>
#include <linux/io.h>
#include "camera.h"
#include "sensor_helper.h"

MODULE_AUTHOR("lwj");
MODULE_DESCRIPTION("A low-level driver for IMX386 sensors (ai-glass, 2-lane, 24M MCLK)");
MODULE_LICENSE("GPL");

#define MCLK              (24*1000*1000)      /* ai-glass: PLL tables designed for 24M */
#define V4L2_IDENT_SENSOR 0x0386
#define V4L2_IDENT_SENSOR_IMX286 0x0286

/*
 * Our nominal (default) frame rate.
 */
#ifdef FPGA
#define SENSOR_FRAME_RATE 15
#else
#define SENSOR_FRAME_RATE 30
#endif

/*
 * The imx386 sits on i2c with ID 0x34 (0x20 is also valid for some boards)
 */
#define I2C_ADDR 0x34
#define SENSOR_NAME "imx386_mipi"
int imx386_sensor_vts, frame_length_save;
#define ES_GAIN(a, b, c) ((unsigned short)(a * 160) < (c * 10) && (c*10) <= (unsigned short)(b * 160))

struct cfg_array {		/* coming later */
	struct regval_list *regs;
	int size;
};

/*
 * The default register settings
 *
 */

/*
 * The default register settings
 *
 * This table is written on every power-up BEFORE the mode-specific table.
 * It releases the software reset and programs the Sony-internal analog,
 * ADC and image-control blocks.  All 0x3xxx / 0x5xxx / 0x6xxx / 0x7xxx /
 * 0x9xxx / 0xAxxx entries come from the Sony reference init file and
 * MUST be kept as-is.
 */
static struct regval_list sensor_default_regs[] = {	/* imx386 common init (2-lane) */

	/* ===== global control / reset ===== */
	{0x0100, 0x00},	/* stream off */
	{0x0103, 0x01},	/* software reset */
	{0xFFFF, 0x10},	/* wait 16ms */
	{0x0136, 0x18},	/* sensor vendor setting */
	{0x0137, 0x00},	/* sensor vendor setting */

	/* ===== module / vendor calibration registers (keep as-is) ===== */
	{0x3A7D, 0x00},
	{0x3A7E, 0x02},
	{0x3A7F, 0x05},
	{0x3100, 0x00},	/* digital processing / gain related */
	{0x3101, 0x40},
	{0x3102, 0x00},
	{0x3103, 0x10},
	{0x3104, 0x01},
	{0x3105, 0xE8},
	{0x3106, 0x01},
	{0x3107, 0xF0},
	{0x3150, 0x04},	/* output timing config */
	{0x3151, 0x03},
	{0x3152, 0x02},
	{0x3153, 0x01},
	{0x5A86, 0x00},	/* data path config */
	{0x5A87, 0x82},
	{0x5D1A, 0x00},
	{0x5D95, 0x02},
	{0x5E1B, 0x00},
	{0x5F5A, 0x00},
	{0x5F5B, 0x04},
	{0x682C, 0x31},	/* black level / calibration register */
	{0x6831, 0x31},
	{0x6835, 0x0E},
	{0x6836, 0x31},
	{0x6838, 0x30},
	{0x683A, 0x06},
	{0x683B, 0x33},
	{0x683D, 0x30},
	{0x6842, 0x31},
	{0x6844, 0x31},
	{0x6847, 0x31},
	{0x6849, 0x31},
	{0x684D, 0x0E},
	{0x684E, 0x32},
	{0x6850, 0x31},
	{0x6852, 0x06},
	{0x6853, 0x33},
	{0x6855, 0x31},
	{0x685A, 0x32},
	{0x685C, 0x33},
	{0x685F, 0x31},
	{0x6861, 0x33},
	{0x6865, 0x0D},
	{0x6866, 0x33},
	{0x6868, 0x31},
	{0x686B, 0x34},
	{0x686D, 0x31},
	{0x6872, 0x32},
	{0x6877, 0x33},
	{0x7FF0, 0x01},
	{0x7FF4, 0x08},
	{0x7FF5, 0x3C},
	{0x7FFA, 0x01},
	{0x7FFD, 0x00},
	{0x831E, 0x00},
	{0x831F, 0x00},
	{0x9301, 0xBD},
	{0x9B94, 0x03},
	{0x9B95, 0x00},
	{0x9B96, 0x08},
	{0x9B97, 0x00},
	{0x9B98, 0x0A},
	{0x9B99, 0x00},
	{0x9BA7, 0x18},
	{0x9BA8, 0x18},
	{0x9D04, 0x08},
	{0x9D50, 0x8C},
	{0x9D51, 0x64},
	{0x9D52, 0x50},
	{0x9E31, 0x04},
	{0x9E32, 0x04},
	{0x9E33, 0x04},
	{0x9E34, 0x04},
	{0xA200, 0x00},
	{0xA201, 0x0A},
	{0xA202, 0x00},
	{0xA203, 0x0A},
	{0xA204, 0x00},
	{0xA205, 0x0A},
	{0xA206, 0x01},
	{0xA207, 0xC0},
	{0xA208, 0x00},
	{0xA209, 0xC0},
	{0xA20C, 0x00},
	{0xA20D, 0x0A},
	{0xA20E, 0x00},
	{0xA20F, 0x0A},
	{0xA210, 0x00},
	{0xA211, 0x0A},
	{0xA212, 0x01},
	{0xA213, 0xC0},
	{0xA214, 0x00},
	{0xA215, 0xC0},
	{0xA300, 0x00},
	{0xA301, 0x0A},
	{0xA302, 0x00},
	{0xA303, 0x0A},
	{0xA304, 0x00},
	{0xA305, 0x0A},
	{0xA306, 0x01},
	{0xA307, 0xC0},
	{0xA308, 0x00},
	{0xA309, 0xC0},
	{0xA30C, 0x00},
	{0xA30D, 0x0A},
	{0xA30E, 0x00},
	{0xA30F, 0x0A},
	{0xA310, 0x00},
	{0xA311, 0x0A},
	{0xA312, 0x01},
	{0xA313, 0xC0},
	{0xA314, 0x00},
	{0xA315, 0xC0},
	{0xBC19, 0x01},
	{0xBC1C, 0x0A},

	/* ===== sync mode / output ===== */
	{0x0101, 0x00},	/* sync mode 0 */
	{0x0101, 0x03},	/* sync mode 0x03 */
	{0x300b, 0x01},	/* module config */
};

static struct regval_list sensor_1080p_60fps_2lane_regs[] = {
	{0x0100, 0x00},	/* stream off */
	{0xFFFF, 0x10},	/* wait 16ms */

	/* ===== data format ===== */
	{0x0112, 0x0A},	/* data format: RAW10 MSB */
	{0x0113, 0x0A},	/* data format: RAW10 LSB */

	/* ===== VT PLL: pixel clock ===== */
	{0x0301, 0x06},	/* IVT_PXCK_DIV = 6 */
	{0x0303, 0x02},	/* IVT_SYCK_DIV = 2 */
	{0x0305, 0x04},	/* IVT_PREPLLCK_DIV = 4 */
	{0x0306, 0x00},	/* IVT_PLL_MPY MSB */
	{0x0307, 0x4E}, /* IVT_PLL_MPY = 0x4E(78): VTCK=24/4*78=468M, PCLK=468*2/6=156M */

	/* ===== OP PLL: MIPI rate ===== */
	{0x0309, 0x0A},	/* IOPPXCK_DIV = 10 (RAW10) */
	{0x030B, 0x01},	/* IOP_SYCK_DIV = 1 */
	{0x030D, 0x0C},	/* IOP_PREPLLCK_DIV = 12 */
	{0x030E, 0x01}, /* IOP_PLL_MPY MSB: 0x0172 = 370, MIPI = 24/12*370 = 740Mbps/lane */
	{0x030F, 0x72}, /* IOP_PLL_MPY LSB */
	{0x0310, 0x01},	/* PLL mode */

	/* ===== frame timing ===== */
	{0x0342, 0x08},	/* HTS MSB: 0x08D0 = 2256 line length */
	{0x0343, 0xD0},	/* HTS LSB */
	{0x0340, 0x04}, /* VTS MSB: 0x0480 = 1152 frame length (4-lane 0x0876 halved) */
	{0x0341, 0x80},	/* VTS LSB */

	/* ===== analog crop: center 3840x2160 from full 4032x3016 ===== */
	{0x0344, 0x00},	/* analog crop start x MSB */
	{0x0345, 0x60},	/* analog crop start x LSB: 0x60 = 96 */
	{0x0346, 0x01},	/* analog crop start y MSB */
	{0x0347, 0xAC},	/* analog crop start y LSB: 0x1AC = 428 */
	{0x0348, 0x0F},	/* analog crop end x MSB */
	{0x0349, 0x5F},	/* analog crop end x LSB: 0xF5F = 3935 (3840 wide) */
	{0x034A, 0x0A},	/* analog crop end y MSB */
	{0x034B, 0x1B},	/* analog crop end y LSB: 0xA1B = 2587 (2160 high) */

	/* ===== subsampling ===== */
	{0x0385, 0x01},	/* read 1 column per 1 */
	{0x0387, 0x01},	/* read 1 row per 1 */

	/* ===== 2x2 binning: 3840x2160 -> 1920x1080 ===== */
	{0x0900, 0x01},	/* binning on */
	{0x0901, 0x22},	/* binning mode: 2x2 */
	{0x300D, 0x00},	/* module config */
	{0x302E, 0x00},	/* module config */

	/* ===== scaling / digital crop ===== */
	{0x0401, 0x00},	/* scaling off */
	{0x0404, 0x00},	/* scale size MSB */
	{0x0405, 0x10},	/* scale size LSB: 0x10 = 16 (no scaling) */
	{0x040C, 0x07},	/* dig width MSB: 0x780 = 1920 */
	{0x040D, 0x80},	/* dig width LSB */
	{0x040E, 0x04},	/* dig height MSB: 0x438 = 1080 */
	{0x040F, 0x38},	/* dig height LSB */

	/* ===== output size ===== */
	{0x034C, 0x07},	/* xoutsize MSB: 0x780 = 1920 */
	{0x034D, 0x80},	/* xoutsize LSB */
	{0x034E, 0x04},	/* youtsize MSB: 0x438 = 1080 */
	{0x034F, 0x38},	/* youtsize LSB */

	{0x0114, 0x01},	/* CSI-2 lane num: 0x01 = 2-lane (4-lane was 0x03) */
	{0x0408, 0x00},	/* dig crop x offset MSB: 0 */
	{0x0409, 0x00},	/* dig crop x offset LSB */
	{0x040A, 0x00},	/* dig crop y offset MSB: 0 */
	{0x040B, 0x00},	/* dig crop y offset LSB */

	{0x0902, 0x02},	/* binning data path: 2-lane (4-lane was 0x01) */

	/* ===== module registers ===== */
	{0x3030, 0x00},
	{0x3031, 0x01},
	{0x3032, 0x00},
	{0x3047, 0x01},
	{0x3049, 0x00},
	{0x30E6, 0x00},
	{0x30E7, 0x00},
	{0x4E25, 0x80},
	{0x663A, 0x01},
	{0x9311, 0x3F},
	{0xA0CD, 0x0A},
	{0xA0CE, 0x0A},
	{0xA0CF, 0x0A},

	/* ===== exposure / gain init ===== */
	{0x0202, 0x04}, /* coarse shutter MSB: 0x0436 = 1078 (~93% of 1152) */
	{0x0203, 0x36},	/* coarse shutter LSB */
	{0x020e, 0x04},	/* digital gain MSB: 0x0400 = 1.0x */
	{0x020f, 0x00},	/* digital gain LSB */

	{0x0100, 0x01},	/* stream on */
};

/*
 * Video 1920x1080@30fps 2-lane
 * Based on the 2-lane 1080p60 table above: only VTS is doubled
 * (0x0480=1152 -> 0x0900=2304), so the frame rate is halved to 30fps.
 * PCLK / MIPI rate and all crop-binning settings stay identical to
 * 1080p60, so the D-PHY / CSI timing already proven for 2 lanes is
 * unchanged.
 *   fps = PCLK / (HTS * VTS) = 156M / (2256 * 2304) = 30fps
 *   data bandwidth: 1920*1080*30*10bit = 622Mbps < 2*740Mbps = 1.48Gbps
 */
static struct regval_list sensor_1080p_30fps_2lane_regs[] = {
	{0x0100, 0x00},	/* stream off */
	{0xFFFF, 0x10},	/* wait 16ms */

	/* ===== data format ===== */
	{0x0112, 0x0A},	/* data format: RAW10 MSB */
	{0x0113, 0x0A},	/* data format: RAW10 LSB */

	/* ===== VT PLL: pixel clock ===== */
	{0x0301, 0x06},	/* IVT_PXCK_DIV = 6 */
	{0x0303, 0x02},	/* IVT_SYCK_DIV = 2 */
	{0x0305, 0x04},	/* IVT_PREPLLCK_DIV = 4 */
	{0x0306, 0x00},	/* IVT_PLL_MPY MSB */
	{0x0307, 0x4E}, /* IVT_PLL_MPY = 0x4E(78): VTCK=24/4*78=468M, PCLK=468*2/6=156M */

	/* ===== OP PLL: MIPI rate ===== */
	{0x0309, 0x0A},	/* IOPPXCK_DIV = 10 (RAW10) */
	{0x030B, 0x01},	/* IOP_SYCK_DIV = 1 */
	{0x030D, 0x0C},	/* IOP_PREPLLCK_DIV = 12 */
	{0x030E, 0x01}, /* IOP_PLL_MPY MSB: 0x0172 = 370, MIPI = 24/12*370 = 740Mbps/lane */
	{0x030F, 0x72}, /* IOP_PLL_MPY LSB */
	{0x0310, 0x01},	/* PLL mode */

	/* ===== frame timing: VTS doubled for 30fps ===== */
	{0x0342, 0x08},	/* HTS MSB: 0x08D0 = 2256 line length */
	{0x0343, 0xD0},	/* HTS LSB */
	{0x0340, 0x09},	/* VTS MSB: 0x0900 = 2304 frame length (2x of 1080p60 -> 30fps) */
	{0x0341, 0x00},	/* VTS LSB */

	/* ===== analog crop: center 3840x2160 from full 4032x3016 ===== */
	{0x0344, 0x00},	/* analog crop start x MSB */
	{0x0345, 0x60},	/* analog crop start x LSB: 0x60 = 96 */
	{0x0346, 0x01},	/* analog crop start y MSB */
	{0x0347, 0xAC},	/* analog crop start y LSB: 0x1AC = 428 */
	{0x0348, 0x0F},	/* analog crop end x MSB */
	{0x0349, 0x5F},	/* analog crop end x LSB: 0xF5F = 3935 (3840 wide) */
	{0x034A, 0x0A},	/* analog crop end y MSB */
	{0x034B, 0x1B},	/* analog crop end y LSB: 0xA1B = 2587 (2160 high) */

	/* ===== subsampling ===== */
	{0x0385, 0x01},	/* read 1 column per 1 */
	{0x0387, 0x01},	/* read 1 row per 1 */

	/* ===== 2x2 binning: 3840x2160 -> 1920x1080 ===== */
	{0x0900, 0x01},	/* binning on */
	{0x0901, 0x22},	/* binning mode: 2x2 */
	{0x300D, 0x00},	/* module config */
	{0x302E, 0x00},	/* module config */

	/* ===== scaling / digital crop ===== */
	{0x0401, 0x00},	/* scaling off */
	{0x0404, 0x00},	/* scale size MSB */
	{0x0405, 0x10},	/* scale size LSB: 0x10 = 16 (no scaling) */
	{0x040C, 0x07},	/* dig width MSB: 0x780 = 1920 */
	{0x040D, 0x80},	/* dig width LSB */
	{0x040E, 0x04},	/* dig height MSB: 0x438 = 1080 */
	{0x040F, 0x38},	/* dig height LSB */

	/* ===== output size ===== */
	{0x034C, 0x07},	/* xoutsize MSB: 0x780 = 1920 */
	{0x034D, 0x80},	/* xoutsize LSB */
	{0x034E, 0x04},	/* youtsize MSB: 0x438 = 1080 */
	{0x034F, 0x38},	/* youtsize LSB */

	{0x0114, 0x01},	/* CSI-2 lane num: 0x01 = 2-lane (4-lane was 0x03) */
	{0x0408, 0x00},	/* dig crop x offset MSB: 0 */
	{0x0409, 0x00},	/* dig crop x offset LSB */
	{0x040A, 0x00},	/* dig crop y offset MSB: 0 */
	{0x040B, 0x00},	/* dig crop y offset LSB */

	{0x0902, 0x02},	/* binning data path: 2-lane (4-lane was 0x01) */

	/* ===== module registers ===== */
	{0x3030, 0x00},
	{0x3031, 0x01},
	{0x3032, 0x00},
	{0x3047, 0x01},
	{0x3049, 0x00},
	{0x30E6, 0x00},
	{0x30E7, 0x00},
	{0x4E25, 0x80},
	{0x663A, 0x01},
	{0x9311, 0x3F},
	{0xA0CD, 0x0A},
	{0xA0CE, 0x0A},
	{0xA0CF, 0x0A},

	/* ===== exposure / gain init ===== */
	{0x0202, 0x08},	/* coarse shutter MSB: 0x086C = 2156 (~93% of 2304) */
	{0x0203, 0x6C},	/* coarse shutter LSB */
	{0x020e, 0x04},	/* digital gain MSB: 0x0400 = 1.0x */
	{0x020f, 0x00},	/* digital gain LSB */

	{0x0100, 0x01},	/* stream on */
};

/*
 * Video 1920x1440@30fps 2-lane
 * Same PLL / HTS / VTS scheme as 1080p30 above; only the crop is widened
 * to 4:3. Analog crop centered 3840x2880 (from full 4032x3016, start
 * x=96 / y=68), 2x2 binning -> 1920x1440. Horizontal FOV identical to
 * 1080p30; vertical extends from 2160 to 2880.
 *   fps = PCLK / (HTS * VTS) = 156M / (2256 * 2304) = 30fps
 *   data bandwidth: 1920*1440*30*10bit = 829Mbps < 2*740Mbps = 1.48Gbps
 */
static struct regval_list sensor_1920x1440p30_2lane_regs[] = {
	{0x0100, 0x00},	/* stream off */
	{0xFFFF, 0x10},	/* wait 16ms */

	/* ===== data format ===== */
	{0x0112, 0x0A},	/* data format: RAW10 MSB */
	{0x0113, 0x0A},	/* data format: RAW10 LSB */

	/* ===== VT PLL: pixel clock ===== */
	{0x0301, 0x06},	/* IVT_PXCK_DIV = 6 */
	{0x0303, 0x02},	/* IVT_SYCK_DIV = 2 */
	{0x0305, 0x04},	/* IVT_PREPLLCK_DIV = 4 */
	{0x0306, 0x00},	/* IVT_PLL_MPY MSB */
	{0x0307, 0x4E},	/* IVT_PLL_MPY = 0x4E(78): VTCK=24/4*78=468M, PCLK=468*2/6=156M */

	/* ===== OP PLL: MIPI rate ===== */
	{0x0309, 0x0A},	/* IOPPXCK_DIV = 10 (RAW10) */
	{0x030B, 0x01},	/* IOP_SYCK_DIV = 1 */
	{0x030D, 0x0C},	/* IOP_PREPLLCK_DIV = 12 */
	{0x030E, 0x01},	/* IOP_PLL_MPY MSB: 0x0172 = 370, MIPI = 24/12*370 = 740Mbps/lane */
	{0x030F, 0x72},	/* IOP_PLL_MPY LSB */
	{0x0310, 0x01},	/* PLL mode */

	/* ===== frame timing ===== */
	{0x0342, 0x08},	/* HTS MSB: 0x08D0 = 2256 line length */
	{0x0343, 0xD0},	/* HTS LSB */
	{0x0340, 0x09},	/* VTS MSB: 0x0900 = 2304 frame length */
	{0x0341, 0x00},	/* VTS LSB */

	/* ===== analog crop: center 3840x2880 (4:3) from full 4032x3016 ===== */
	{0x0344, 0x00},	/* analog crop start x MSB */
	{0x0345, 0x60},	/* analog crop start x LSB: 0x60 = 96 */
	{0x0346, 0x00},	/* analog crop start y MSB */
	{0x0347, 0x44},	/* analog crop start y LSB: 0x44 = 68 */
	{0x0348, 0x0F},	/* analog crop end x MSB */
	{0x0349, 0x5F},	/* analog crop end x LSB: 0xF5F = 3935 (3840 wide) */
	{0x034A, 0x0B},	/* analog crop end y MSB */
	{0x034B, 0x83},	/* analog crop end y LSB: 0xB83 = 2947 (2880 high) */

	/* ===== subsampling ===== */
	{0x0385, 0x01},	/* read 1 column per 1 */
	{0x0387, 0x01},	/* read 1 row per 1 */

	/* ===== 2x2 binning: 3840x2880 -> 1920x1440 ===== */
	{0x0900, 0x01},	/* binning on */
	{0x0901, 0x22},	/* binning mode: 2x2 */
	{0x300D, 0x00},	/* module config */
	{0x302E, 0x00},	/* module config */

	/* ===== scaling / digital crop ===== */
	{0x0401, 0x00},	/* scaling off */
	{0x0404, 0x00},	/* scale size MSB */
	{0x0405, 0x10},	/* scale size LSB: 0x10 = 16 (no scaling) */
	{0x040C, 0x07},	/* dig width MSB: 0x780 = 1920 */
	{0x040D, 0x80},	/* dig width LSB */
	{0x040E, 0x05},	/* dig height MSB: 0x5A0 = 1440 */
	{0x040F, 0xA0},	/* dig height LSB */

	/* ===== output size ===== */
	{0x034C, 0x07},	/* xoutsize MSB: 0x780 = 1920 */
	{0x034D, 0x80},	/* xoutsize LSB */
	{0x034E, 0x05},	/* youtsize MSB: 0x5A0 = 1440 */
	{0x034F, 0xA0},	/* youtsize LSB */

	{0x0114, 0x01},	/* CSI-2 lane num: 0x01 = 2-lane (4-lane was 0x03) */
	{0x0408, 0x00},	/* dig crop x offset MSB: 0 */
	{0x0409, 0x00},	/* dig crop x offset LSB */
	{0x040A, 0x00},	/* dig crop y offset MSB: 0 */
	{0x040B, 0x00},	/* dig crop y offset LSB */

	{0x0902, 0x02},	/* binning data path: 2-lane (4-lane was 0x01) */

	/* ===== module registers ===== */
	{0x3030, 0x00},
	{0x3031, 0x01},
	{0x3032, 0x00},
	{0x3047, 0x01},
	{0x3049, 0x00},
	{0x30E6, 0x00},
	{0x30E7, 0x00},
	{0x4E25, 0x80},
	{0x663A, 0x01},
	{0x9311, 0x3F},
	{0xA0CD, 0x0A},
	{0xA0CE, 0x0A},
	{0xA0CF, 0x0A},

	/* ===== exposure / gain init ===== */
	{0x0202, 0x08},	/* coarse shutter MSB: 0x086C = 2156 (~93% of 2304) */
	{0x0203, 0x6C},	/* coarse shutter LSB */
	{0x020e, 0x04},	/* digital gain MSB: 0x0400 = 1.0x */
	{0x020f, 0x00},	/* digital gain LSB */

	{0x0100, 0x01},	/* stream on */
};

/*
 * Video 2016x1504@30fps 2-lane
 * Adapted from the v861 4-lane table: 0x0114 0x03->0x01, 0x0902 0x01->0x02
 * 2x2 binning, HTS=0x0DAC(3500), VTS=0x07D0(2000)
 * PCLK = 24/4*105*2/6 = 210M, fps = 210M/(3500*2000) = 30fps
 * MIPI = 24/12*315 = 630Mbps/lane
 * data bandwidth: 2016*1504*30*10bit = 910Mbps < 2*630Mbps = 1.26Gbps
 */
static struct regval_list sensor_2016x1504p30_2lane_regs[] = {
	{0x0100, 0x00},	/* stream off */
	{0xFFFF, 0x10},	/* wait 16ms */

	/* ===== data format ===== */
	{0x0112, 0x0A},	/* data format: RAW10 MSB */
	{0x0113, 0x0A},	/* data format: RAW10 LSB */
	{0x0114, 0x01},	/* CSI-2 lane num: 0x01 = 2-lane (4-lane was 0x03) */

	/* ===== frame timing ===== */
	{0x0342, 0x0D},	/* HTS MSB: 0x0DAC = 3500 line length */
	{0x0343, 0xAC},	/* HTS LSB */
	{0x0340, 0x07},	/* VTS MSB: 0x07D0 = 2000 frame length */
	{0x0341, 0xD0},	/* VTS LSB */

	/* ===== analog crop: full-size readout 4032x3016 ===== */
	{0x0344, 0x00},	/* analog crop start x MSB */
	{0x0345, 0x00},	/* analog crop start x LSB: 0 */
	{0x0346, 0x00},	/* analog crop start y MSB */
	{0x0347, 0x00},	/* analog crop start y LSB: 0 */
	{0x0348, 0x0F},	/* analog crop end x MSB */
	{0x0349, 0xBF},	/* analog crop end x LSB: 0xFBF = 4031 */
	{0x034A, 0x0B},	/* analog crop end y MSB */
	{0x034B, 0xCB},	/* analog crop end y LSB: 0xBCB = 3019 */

	/* ===== subsampling ===== */
	{0x0385, 0x01},	/* read 1 column per 1 */
	{0x0387, 0x01},	/* read 1 row per 1 */

	/* ===== 2x2 binning ===== */
	{0x0900, 0x01},	/* binning on */
	{0x0901, 0x22},	/* binning mode: 2x2 */
	{0x0902, 0x02},	/* binning data path: 2-lane (4-lane was 0x01) */

	/* ===== scaling / digital crop ===== */
	{0x0401, 0x00},	/* scaling off */
	{0x0404, 0x00},	/* scale size MSB */
	{0x0405, 0x10},	/* scale size LSB: 0x10 = 16 (no scaling) */
	{0x0408, 0x00},	/* dig crop x offset MSB: 0 */
	{0x0409, 0x00},	/* dig crop x offset LSB */
	{0x040A, 0x00},	/* dig crop y offset MSB: 0 */
	{0x040B, 0x00},	/* dig crop y offset LSB */
	{0x040C, 0x07},	/* dig width MSB: 0x7E0 = 2016 */
	{0x040D, 0xE0},	/* dig width LSB */
	{0x040E, 0x05},	/* dig height MSB: 0x5E0 = 1504 */
	{0x040F, 0xE0},	/* dig height LSB */

	/* ===== output size ===== */
	{0x034C, 0x07},	/* xoutsize MSB: 0x7E0 = 2016 */
	{0x034D, 0xE0},	/* xoutsize LSB */
	{0x034E, 0x05},	/* youtsize MSB: 0x5E0 = 1504 */
	{0x034F, 0xE0},	/* youtsize LSB */

	/* ===== VT PLL: pixel clock ===== */
	{0x0301, 0x06},	/* IVT_PXCK_DIV = 6 */
	{0x0303, 0x02},	/* IVT_SYCK_DIV = 2 */
	{0x0305, 0x04},	/* IVT_PREPLLCK_DIV = 4 */
	{0x0306, 0x00},	/* IVT_PLL_MPY MSB */
	{0x0307, 0x69},	/* IVT_PLL_MPY = 0x69(105): VTCK=24/4*105=630M, PCLK=630*2/6=210M */

	/* ===== OP PLL: MIPI rate ===== */
	{0x0309, 0x0A},	/* IOPPXCK_DIV = 10 (RAW10) */
	{0x030B, 0x01},	/* IOP_SYCK_DIV = 1 */
	{0x030D, 0x0C},	/* IOP_PREPLLCK_DIV = 12 */
	{0x030E, 0x01},	/* IOP_PLL_MPY MSB: 0x013B = 315, MIPI = 24/12*315 = 630Mbps/lane */
	{0x030F, 0x3B},	/* IOP_PLL_MPY LSB */
	{0x0310, 0x01},	/* PLL mode */

	/* ===== exposure init ===== */
	{0x0202, 0x0D},	/* coarse shutter MSB: 0x0DAC = 3500 */
	{0x0203, 0xAC},	/* coarse shutter LSB */

	/* ===== module registers ===== */
	{0xFFFF, 0x01},	/* wait 1ms */
	{0x300D, 0x00},
	{0x302E, 0x00},
	{0x3030, 0x00},
	{0x3031, 0x01},
	{0x3032, 0x00},
	{0x3047, 0x01},
	{0x3049, 0x00},
	{0x30E6, 0x00},
	{0x30E7, 0x00},
	{0x4E25, 0x80},
	{0x663A, 0x01},
	{0x9311, 0x3F},
	{0xA0CD, 0x0A},
	{0xA0CE, 0x0A},
	{0xA0CF, 0x0A},

	{0x0100, 0x01},	/* stream on */
};

/*
 * Snapshot 3648x2736 2-lane @ 10fps timing (real 10fps)
 * Full-frame analog crop 0..4031 x 0..3015, digital crop centered
 * 3648x2736 (offset x 192, y 140); PCLK = 24/4*118*2/6 = 236M
 * HTS = 6550, VTS = 3600; fps = 236M/(6550*3600) = 10.0
 * MIPI = 24/12*430 = 860Mbps/lane (dual PLL, 0x0310=1)
 * data bandwidth: 3648*2736*10*10bit = 998Mbps < 2*860Mbps = 1.72Gbps
 */
static struct regval_list sensor_3648x2736p10_2lane_regs[] = {
	{0x0100, 0x00},	/* stream off */
	{0xFFFF, 0x10},	/* wait 16ms */

	/* ===== data format ===== */
	{0x0112, 0x0A},	/* data format: RAW10 MSB */
	{0x0113, 0x0A},	/* data format: RAW10 LSB */
	{0x0114, 0x01},	/* CSI-2 lane num: 0x01 = 2-lane (4-lane was 0x03) */

	/* ===== frame timing: HTS=6550, VTS=3600 (real 10fps) ===== */
	{0x0342, 0x19},	/* HTS MSB: 0x1996 = 6550 line length */
	{0x0343, 0x96},	/* HTS LSB */
	{0x0340, 0x0E},	/* VTS MSB: 0x0E10 = 3600 frame length */
	{0x0341, 0x10},	/* VTS LSB */

	/* ===== analog crop: full frame 0..4031 x 0..3015 (per v861 4000x3000) ===== */
	{0x0344, 0x00},	/* analog crop start x MSB: 0 */
	{0x0345, 0x00},	/* analog crop start x LSB */
	{0x0346, 0x00},	/* analog crop start y MSB: 0 */
	{0x0347, 0x00},	/* analog crop start y LSB */
	{0x0348, 0x0F},	/* analog crop end x MSB: 0xFBF = 4031 */
	{0x0349, 0xBF},	/* analog crop end x LSB */
	{0x034A, 0x0B},	/* analog crop end y MSB: 0xBC7 = 3015 */
	{0x034B, 0xC7},	/* analog crop end y LSB */

	/* ===== subsampling ===== */
	{0x0385, 0x01},	/* read 1 column per 1 */
	{0x0387, 0x01},	/* read 1 row per 1 */

	/* ===== no binning (full-resolution output) ===== */
	{0x0900, 0x00},	/* binning off */
	{0x0901, 0x11},	/* binning mode */
	{0x0902, 0x00},	/* binning data path */

	/* ===== scaling / digital crop: centered 3648x2736 of 4032x3016 ===== */
	{0x0401, 0x00},	/* scaling off */
	{0x0404, 0x00},	/* scale size MSB */
	{0x0405, 0x10},	/* scale size LSB: 0x10 = 16 (no scaling) */
	{0x0408, 0x00},	/* dig crop x offset MSB: 0xC0 = 192 */
	{0x0409, 0xC0},	/* dig crop x offset LSB */
	{0x040A, 0x00},	/* dig crop y offset MSB: 0x8C = 140 */
	{0x040B, 0x8C},	/* dig crop y offset LSB */
	{0x040C, 0x0E},	/* dig width MSB: 0xE40 = 3648 */
	{0x040D, 0x40},	/* dig width LSB */
	{0x040E, 0x0A},	/* dig height MSB: 0xAB0 = 2736 */
	{0x040F, 0xB0},	/* dig height LSB */

	/* ===== output size ===== */
	{0x034C, 0x0E},	/* xoutsize MSB: 0xE40 = 3648 */
	{0x034D, 0x40},	/* xoutsize LSB */
	{0x034E, 0x0A},	/* youtsize MSB: 0xAB0 = 2736 */
	{0x034F, 0xB0},	/* youtsize LSB */

	/* ===== VT PLL: pixel clock ===== */
	{0x0301, 0x06},	/* IVT_PXCK_DIV = 6 */
	{0x0303, 0x02},	/* IVT_SYCK_DIV = 2 */
	{0x0305, 0x04},	/* IVT_PREPLLCK_DIV = 4 */
	{0x0306, 0x00},	/* IVT_PLL_MPY MSB */
	{0x0307, 0x76},	/* IVT_PLL_MPY = 0x76(118): VTCK=24/4*118=708M, PCLK=708*2/6=236M */

	/* ===== OP PLL: MIPI rate ===== */
	{0x0309, 0x0A},	/* IOPPXCK_DIV = 10 (RAW10) */
	{0x030B, 0x01},	/* IOP_SYCK_DIV = 1 */
	{0x030D, 0x0C},	/* IOP_PREPLLCK_DIV = 12 */
	{0x030E, 0x01},	/* IOP_PLL_MPY MSB: 0x01AE = 430, MIPI = 24/12*430 = 860Mbps/lane */
	{0x030F, 0xAE},	/* IOP_PLL_MPY LSB */
	{0x0310, 0x01},	/* PLL mode: dual (VTCK via IVT, MIPI via IOP) */

	/* ===== exposure init ===== */
	{0x0202, 0x0D},	/* coarse shutter MSB: 0x0D14 = 3348 (~93% of 3600) */
	{0x0203, 0x14},	/* coarse shutter LSB */

	/* ===== module registers ===== */
	{0xFFFF, 0x01},	/* wait 1ms */
	{0x300D, 0x00},
	{0x302E, 0x00},
	{0x3030, 0x00},
	{0x3031, 0x01},
	{0x3032, 0x00},
	{0x3047, 0x01},
	{0x3049, 0x01},
	{0x30E6, 0x02},
	{0x30E7, 0x59},
	{0x4E25, 0x80},
	{0x663A, 0x02},
	{0x9311, 0x00},
	{0xA0CD, 0x19},
	{0xA0CE, 0x19},
	{0xA0CF, 0x19},

	{0x0100, 0x01},	/* stream on */
};

/*
 * Snapshot 3280x2464 2-lane (800w experiment, mirrors imx219 800w photo
 * 3280x2464@10 and the rtos imx386 3280x2464 table). Full-frame analog
 * crop 0..4031 x 0..3015, digital crop centered 3280x2464 (offset x 376,
 * y 276); PCLK = 24/4*118*2/6 = 236M, HTS = 6550, VTS = 3600;
 * fps = 236M/(6550*3600) = 10.0
 * MIPI = 24/12*430 = 860Mbps/lane (dual PLL, 0x0310=1)
 * data bandwidth: 3280*2464*10*10bit = 808Mbps < 2*860Mbps = 1.72Gbps
 */
static struct regval_list sensor_3280x2464p10_2lane_regs[] = {
	{0x0100, 0x00},	/* stream off */
	{0xFFFF, 0x10},	/* wait 16ms */

	/* ===== data format ===== */
	{0x0112, 0x0A},	/* data format: RAW10 MSB */
	{0x0113, 0x0A},	/* data format: RAW10 LSB */
	{0x0114, 0x01},	/* CSI-2 lane num: 0x01 = 2-lane (4-lane was 0x03) */

	/* ===== frame timing: HTS=6550, VTS=3600 ===== */
	{0x0342, 0x19},	/* HTS MSB: 0x1996 = 6550 line length */
	{0x0343, 0x96},	/* HTS LSB */
	{0x0340, 0x0E},	/* VTS MSB: 0x0E10 = 3600 frame length */
	{0x0341, 0x10},	/* VTS LSB */

	/* ===== analog crop: full frame 0..4031 x 0..3015 (per v861 4000x3000) ===== */
	{0x0344, 0x00},	/* analog crop start x MSB: 0 */
	{0x0345, 0x00},	/* analog crop start x LSB */
	{0x0346, 0x00},	/* analog crop start y MSB: 0 */
	{0x0347, 0x00},	/* analog crop start y LSB */
	{0x0348, 0x0F},	/* analog crop end x MSB: 0xFBF = 4031 */
	{0x0349, 0xBF},	/* analog crop end x LSB */
	{0x034A, 0x0B},	/* analog crop end y MSB: 0xBC7 = 3015 */
	{0x034B, 0xC7},	/* analog crop end y LSB */

	/* ===== subsampling ===== */
	{0x0385, 0x01},	/* read 1 column per 1 */
	{0x0387, 0x01},	/* read 1 row per 1 */

	/* ===== no binning (full-resolution output) ===== */
	{0x0900, 0x00},	/* binning off */
	{0x0901, 0x11},	/* binning mode */
	{0x0902, 0x00},	/* binning data path */

	/* ===== scaling / digital crop: centered 3280x2464 of 4032x3016 ===== */
	{0x0401, 0x00},	/* scaling off */
	{0x0404, 0x00},	/* scale size MSB */
	{0x0405, 0x10},	/* scale size LSB: 0x10 = 16 (no scaling) */
	{0x0408, 0x01},	/* dig crop x offset MSB: 0x178 = 376 */
	{0x0409, 0x78},	/* dig crop x offset LSB */
	{0x040A, 0x01},	/* dig crop y offset MSB: 0x114 = 276 */
	{0x040B, 0x14},	/* dig crop y offset LSB */
	{0x040C, 0x0C},	/* dig width MSB: 0xCD0 = 3280 */
	{0x040D, 0xD0},	/* dig width LSB */
	{0x040E, 0x09},	/* dig height MSB: 0x9A0 = 2464 */
	{0x040F, 0xA0},	/* dig height LSB */

	/* ===== output size ===== */
	{0x034C, 0x0C},	/* xoutsize MSB: 0xCD0 = 3280 */
	{0x034D, 0xD0},	/* xoutsize LSB */
	{0x034E, 0x09},	/* youtsize MSB: 0x9A0 = 2464 */
	{0x034F, 0xA0},	/* youtsize LSB */

	/* ===== VT PLL: pixel clock ===== */
	{0x0301, 0x06},	/* IVT_PXCK_DIV = 6 */
	{0x0303, 0x02},	/* IVT_SYCK_DIV = 2 */
	{0x0305, 0x04},	/* IVT_PREPLLCK_DIV = 4 */
	{0x0306, 0x00},	/* IVT_PLL_MPY MSB */
	{0x0307, 0x76},	/* IVT_PLL_MPY = 0x76(118): VTCK=24/4*118=708M, PCLK=708*2/6=236M */

	/* ===== OP PLL: MIPI rate ===== */
	{0x0309, 0x0A},	/* IOPPXCK_DIV = 10 (RAW10) */
	{0x030B, 0x01},	/* IOP_SYCK_DIV = 1 */
	{0x030D, 0x0C},	/* IOP_PREPLLCK_DIV = 12 */
	{0x030E, 0x01},	/* IOP_PLL_MPY MSB: 0x01AE = 430, MIPI = 24/12*430 = 860Mbps/lane */
	{0x030F, 0xAE},	/* IOP_PLL_MPY LSB */
	{0x0310, 0x01},	/* PLL mode: dual (VTCK via IVT, MIPI via IOP) */

	/* ===== exposure init ===== */
	{0x0202, 0x0D},	/* coarse shutter MSB: 0x0D14 = 3348 (~93% of 3600) */
	{0x0203, 0x14},	/* coarse shutter LSB */

	/* ===== module registers ===== */
	{0xFFFF, 0x01},	/* wait 1ms */
	{0x300D, 0x00},
	{0x302E, 0x00},
	{0x3030, 0x00},
	{0x3031, 0x01},
	{0x3032, 0x00},
	{0x3047, 0x01},
	{0x3049, 0x01},
	{0x30E6, 0x02},
	{0x30E7, 0x59},
	{0x4E25, 0x80},
	{0x663A, 0x02},
	{0x9311, 0x00},
	{0xA0CD, 0x19},
	{0xA0CE, 0x19},
	{0xA0CF, 0x19},

	{0x0100, 0x01},	/* stream on */
};

/*
 * Convergence: 960x720 RAW10, 2 lanes, 24 MHz INCK.
 * IMX386 SRM 1.0.5: Tables 4-4, 5-7, 5-14, 5-15, 5-17 and section 5.3.
 * Centered 3840x1440 crop -> H/V 2-bin -> 1920x720 -> H /2 scaling.
 * Array coverage: H = 3840/4032 = 95.24%, V = 1440/3016 = 47.75%.
 * Pixels are horizontally compressed: use for statistics, not square-pixel
 * preview. The SRM does not permit vertical skipping or 4x4 binning.
 *
 * VTCK = 24M / 4 * 90 = 540M; pixel_rate = VTCK / (2 * 6) * 4 = 180M.
 * HTS = 2256 (documented H/V addition timing), VTS = 997: 80.0273 fps.
 * Dual PLL: OPCK = 24M / 12 * 300 = 600M, hence 600 Mbps/lane.
 * Tline = 12.533 us; RAW10 line plus PH/PF = (1200 + 6) bytes,
 * taking 8.040 us on 2 lanes, leaving 4.493 us for D-PHY/blanking.
 * CSI clock budget: 180M * 10/8 = 225M < board csi_top 240M.
 * Output ~55.315 Mpixel/s: within the V821 documented offline 3M@20
 * budget, but sustained reception/ISP convergence still needs board testing.
 */
static struct regval_list sensor_960x720p80_2lane_regs[] = {
	{0x0100, 0x00},
	{0xFFFF, 0x10},
	{0x0112, 0x0A},
	{0x0113, 0x0A},
	{0x0114, 0x01},	/* CSI_LANE_MODE: two lanes */

	{0x0301, 0x06},
	{0x0303, 0x02},
	{0x0305, 0x04},
	{0x0306, 0x00},
	{0x0307, 0x5A},	/* VT multiplier: 90 */
	{0x0309, 0x0A},
	{0x030B, 0x01},
	{0x030D, 0x0C},
	{0x030E, 0x01},
	{0x030F, 0x2C},	/* OP multiplier: 300 */
	{0x0310, 0x01},	/* dual PLL: OP settings must take effect */
	{0x0808, 0x00},	/* D-PHY global timing derived from PLL bitrate */

	{0x0342, 0x08},
	{0x0343, 0xD0},	/* LINE_LENGTH_PCK = 2256 */
	{0x0340, 0x03},
	{0x0341, 0xE5},	/* FRM_LENGTH_LINES = 997 */
	{0x0350, 0x00},	/* fixed frame length; driver clamps exposure */

	/* Centered analog crop: x = 96..3935, y = 788..2227. */
	{0x0344, 0x00},
	{0x0345, 0x60},
	{0x0346, 0x03},
	{0x0347, 0x14},
	{0x0348, 0x0F},
	{0x0349, 0x5F},
	{0x034A, 0x08},
	{0x034B, 0xB3},
	{0x0381, 0x01},	/* X_EVN_INC: no skipping */
	{0x0383, 0x01},	/* X_ODD_INC: no skipping */
	{0x0385, 0x01},	/* Y_EVN_INC: no skipping */
	{0x0387, 0x01},	/* Y_ODD_INC: no skipping */
	{0x0900, 0x01},
	{0x0901, 0x22},	/* H/V 2-binning; PDAF must not be used */
	{0x0902, 0x00},	/* averaged binning, not a lane selector */

	/* Keep the whole binned image; the scaler acts horizontally only. */
	{0x0408, 0x00},
	{0x0409, 0x00},
	{0x040A, 0x00},
	{0x040B, 0x00},
	{0x040C, 0x07},
	{0x040D, 0x80},	/* digital crop width = 1920 */
	{0x040E, 0x02},
	{0x040F, 0xD0},	/* digital crop height = 720 */
	{0x0401, 0x01},
	{0x0404, 0x00},
	{0x0405, 0x20},	/* SCALE_M = 32: horizontal 16/32 */
	{0x034C, 0x03},
	{0x034D, 0xC0},	/* output width = 960 (ISP 8-aligned) */
	{0x034E, 0x02},
	{0x034F, 0xD0},	/* output height = 720 */

	{0x0202, 0x01},
	{0x0203, 0x8F},	/* 399 lines ~= 5 ms, below VTS - 20 */
	{0x0204, 0x00},
	{0x0205, 0x00},	/* analog gain = 1x */
	{0x020E, 0x01},
	{0x020F, 0x00},
	{0x0210, 0x01},
	{0x0211, 0x00},
	{0x0212, 0x01},
	{0x0213, 0x00},
	{0x0214, 0x01},
	{0x0215, 0x00},	/* digital gain = 1x on all four colors */

	/* Retain the existing module tuning; not specified by the public SRM. */
	{0x300D, 0x00},
	{0x302E, 0x00},
	{0x3030, 0x00},
	{0x3031, 0x01},
	{0x3032, 0x00},
	{0x3047, 0x01},
	{0x3049, 0x00},
	{0x30E6, 0x00},
	{0x30E7, 0x00},
	{0x4E25, 0x80},
	{0x663A, 0x01},
	{0x9311, 0x3F},
	{0xA0CD, 0x0A},
	{0xA0CE, 0x0A},
	{0xA0CF, 0x0A},
	{0xFFFF, 0x01},
	{0x0100, 0x01},
};

/*
 * Independent 960x720@100 convergence mode, with the same crop, binning,
 * scaling and PLL settings as the validated 80 fps mode above.
 * Only VTS changes: 180M / (2256 * 798) = 100.0085 fps.
 * RAW10, 600 Mbps/lane; line period and CSI transfer margin are unchanged.
 * Exposure is capped at 798 - 20 = 778 lines (about 9.751 ms).
 * Output ~69.126 Mpixel/s exceeds the documented V821 offline 3M@20
 * budget: validate sustained ISP throughput and frame loss on the board.
 */
static struct regval_list sensor_960x720p100_2lane_regs[] = {
	{0x0100, 0x00},
	{0xFFFF, 0x10},
	{0x0112, 0x0A},
	{0x0113, 0x0A},
	{0x0114, 0x01},	/* CSI_LANE_MODE: two lanes */

	{0x0301, 0x06},
	{0x0303, 0x02},
	{0x0305, 0x04},
	{0x0306, 0x00},
	{0x0307, 0x5A},	/* VT multiplier: 90 */
	{0x0309, 0x0A},
	{0x030B, 0x01},
	{0x030D, 0x0C},
	{0x030E, 0x01},
	{0x030F, 0x2C},	/* OP multiplier: 300 */
	{0x0310, 0x01},	/* dual PLL: OP settings must take effect */
	{0x0808, 0x00},	/* D-PHY global timing derived from PLL bitrate */

	{0x0342, 0x08},
	{0x0343, 0xD0},	/* LINE_LENGTH_PCK = 2256 */
	{0x0340, 0x03},
	{0x0341, 0x1E},	/* FRM_LENGTH_LINES = 798 */
	{0x0350, 0x00},	/* fixed frame length; driver clamps exposure */

	/* Centered analog crop: x = 96..3935, y = 788..2227. */
	{0x0344, 0x00},
	{0x0345, 0x60},
	{0x0346, 0x03},
	{0x0347, 0x14},
	{0x0348, 0x0F},
	{0x0349, 0x5F},
	{0x034A, 0x08},
	{0x034B, 0xB3},
	{0x0381, 0x01},	/* X_EVN_INC: no skipping */
	{0x0383, 0x01},	/* X_ODD_INC: no skipping */
	{0x0385, 0x01},	/* Y_EVN_INC: no skipping */
	{0x0387, 0x01},	/* Y_ODD_INC: no skipping */
	{0x0900, 0x01},
	{0x0901, 0x22},	/* H/V 2-binning; PDAF must not be used */
	{0x0902, 0x00},	/* averaged binning, not a lane selector */

	/* Keep the whole binned image; the scaler acts horizontally only. */
	{0x0408, 0x00},
	{0x0409, 0x00},
	{0x040A, 0x00},
	{0x040B, 0x00},
	{0x040C, 0x07},
	{0x040D, 0x80},	/* digital crop width = 1920 */
	{0x040E, 0x02},
	{0x040F, 0xD0},	/* digital crop height = 720 */
	{0x0401, 0x01},
	{0x0404, 0x00},
	{0x0405, 0x20},	/* SCALE_M = 32: horizontal 16/32 */
	{0x034C, 0x03},
	{0x034D, 0xC0},	/* output width = 960 (ISP 8-aligned) */
	{0x034E, 0x02},
	{0x034F, 0xD0},	/* output height = 720 */

	{0x0202, 0x01},
	{0x0203, 0x8F},	/* 399 lines ~= 5 ms, below VTS - 20 */
	{0x0204, 0x00},
	{0x0205, 0x00},	/* analog gain = 1x */
	{0x020E, 0x01},
	{0x020F, 0x00},
	{0x0210, 0x01},
	{0x0211, 0x00},
	{0x0212, 0x01},
	{0x0213, 0x00},
	{0x0214, 0x01},
	{0x0215, 0x00},	/* digital gain = 1x on all four colors */

	/* Retain the existing module tuning; not specified by the public SRM. */
	{0x300D, 0x00},
	{0x302E, 0x00},
	{0x3030, 0x00},
	{0x3031, 0x01},
	{0x3032, 0x00},
	{0x3047, 0x01},
	{0x3049, 0x00},
	{0x30E6, 0x00},
	{0x30E7, 0x00},
	{0x4E25, 0x80},
	{0x663A, 0x01},
	{0x9311, 0x3F},
	{0xA0CD, 0x0A},
	{0xA0CE, 0x0A},
	{0xA0CF, 0x0A},
	{0xFFFF, 0x01},
	{0x0100, 0x01},
};

/*
 * Here we'll try to encapsulate the changes for just the output
 * video format.
 *
 */

static struct regval_list sensor_fmt_raw[] = {

};
static int sensor_g_fps(struct v4l2_subdev *sd, struct sensor_fps *fps)
{
	struct sensor_info *info = to_state(sd);
	struct sensor_win_size *wsize = info->current_wins;
	data_type frame_length = 0, act_vts = 0;

	sensor_read(sd, 0x0340, &frame_length);
	act_vts = frame_length << 8;
	sensor_read(sd, 0x0341, &frame_length);
	act_vts |= frame_length;
	fps->fps = wsize->pclk / (wsize->hts * act_vts);
	sensor_dbg("fps = %d\n", fps->fps);

	return 0;
}

static unsigned int sensor_limit_convergence_exp(struct sensor_info *info,
						unsigned int exp_val)
{
	struct sensor_win_size *wsize = info->current_wins;

	/* SRM Table 5-20: keep a 20-line margin without extending the frame. */
	if (wsize && (wsize->regs == sensor_960x720p80_2lane_regs ||
		      wsize->regs == sensor_960x720p100_2lane_regs))
		return clamp_t(unsigned int, exp_val, wsize->intg_min,
			       wsize->intg_max);

	return exp_val;
}

static int sensor_s_exp(struct v4l2_subdev *sd, unsigned int exp_val)
{
	unsigned char explow, exphigh;
	struct sensor_info *info = to_state(sd);

	exp_val = sensor_limit_convergence_exp(info, exp_val);
	if (exp_val > 0xfffff)
		exp_val = 0xfffff;
	exp_val = (exp_val + 8) >> 4;
	exphigh = (unsigned char)((0xff00 & exp_val) >> 8);
	explow = (unsigned char)((0x00ff & exp_val));
	sensor_write(sd, 0x0203, explow);
	sensor_write(sd, 0x0202, exphigh);

	info->exp = exp_val;
	return 0;
}

static int sensor_s_gain(struct v4l2_subdev *sd, int gain_val)
{
	struct sensor_info *info = to_state(sd);
	data_type gainlow = 0;
	data_type gainhigh = 0;
	long gaindigi = 0;
	int gainana = 0;

	if (gain_val < 16) {
		gainana = 0;
		gaindigi = 256;
	} else if (gain_val <= 256) {
		gainana = 512 - 8192 / gain_val;
		gaindigi = 256;
	} else {
		gainana = 480;
		gaindigi = gain_val;
	}

	gainlow = (unsigned char)(gainana & 0xff);
	gainhigh = (unsigned char)((gainana >> 8) & 0xff);

	sensor_write(sd, 0x0205, gainlow);
	sensor_write(sd, 0x0204, gainhigh);

	sensor_write(sd, 0x020F, (unsigned char)(gaindigi & 0xff));
	sensor_write(sd, 0x020E, (unsigned char)(gaindigi >> 8));

	info->gain = gain_val;

	return 0;
}

static int sensor_s_exp_gain(struct v4l2_subdev *sd,
			     struct sensor_exp_gain *exp_gain)
{
	int exp_val, gain_val, frame_length, shutter;
	struct sensor_info *info = to_state(sd);

	exp_val = exp_gain->exp_val;
	gain_val = exp_gain->gain_val;

	if (gain_val < 1 * 16)
		gain_val = 16;
	if (exp_val > 0xfffff)
		exp_val = 0xfffff;

	exp_val = sensor_limit_convergence_exp(info, exp_val);
	shutter = exp_val >> 4;
	if (shutter > imx386_sensor_vts - 4)
		frame_length = shutter + 4;
	else
		frame_length = imx386_sensor_vts;
	if (frame_length_save != frame_length) {
		frame_length_save = frame_length;
		sensor_write(sd, 0x0341, frame_length & 0xff);
		sensor_write(sd, 0x0340, frame_length >> 8);
	}

	sensor_s_exp(sd, exp_val);
	sensor_s_gain(sd, gain_val);

	info->exp = exp_val;
	info->gain = gain_val;
	return 0;
}

static int sensor_g_exp(struct v4l2_subdev *sd, __s32 *value)
{
	struct sensor_info *info = to_state(sd);

	*value = info->exp;
	sensor_dbg("sensor_get_exposure = %d\n", info->exp);
	return 0;
}

static int sensor_g_gain(struct v4l2_subdev *sd, __s32 *value)
{
	struct sensor_info *info = to_state(sd);

	*value = info->gain;
	sensor_dbg("sensor_get_gain = %d\n", info->gain);
	return 0;
}

/*
static int sensor_s_sw_stby(struct v4l2_subdev *sd, int on_off)
{
	int ret;
	data_type rdval;

	ret = sensor_read(sd, 0x0100, &rdval);
	if (ret != 0)
		return ret;

	if (on_off == CSI_GPIO_LOW)
		ret = sensor_write(sd, 0x0100, rdval & 0xfe);
	else
		ret = sensor_write(sd, 0x0100, rdval | 0x01);
	return ret;
}
*/
/*
 * Stuff that knows about the sensor.
 */

static int sensor_power(struct v4l2_subdev *sd, int on)
{
	int ret;

	ret = 0;
	switch (on) {
	case STBY_ON:
		sensor_dbg("STBY_ON!\n");
		cci_lock(sd);
		vin_gpio_write(sd, RESET, CSI_GPIO_LOW);
		cci_unlock(sd);
		vin_set_mclk(sd, OFF);
		break;
	case STBY_OFF:
		sensor_dbg("STBY_OFF!\n");
		cci_lock(sd);
		vin_set_mclk_freq(sd, MCLK);
		vin_set_mclk(sd, ON);
		msleep(20);
		cci_unlock(sd);
		vin_gpio_write(sd, RESET, CSI_GPIO_HIGH);
		break;
	case PWR_ON:
		sensor_print("PWR_ON!\n");
		cci_lock(sd);
		vin_gpio_set_status(sd, PWDN, 1);
		vin_gpio_set_status(sd, RESET, 1);
		vin_gpio_write(sd, PWDN, CSI_GPIO_LOW);
		vin_gpio_write(sd, RESET, CSI_GPIO_LOW);
		usleep_range(1000, 1200);
		vin_set_mclk_freq(sd, MCLK);
		vin_set_mclk(sd, ON);
		usleep_range(10000, 12000);
		vin_gpio_write(sd, POWER_EN, CSI_GPIO_HIGH);
		vin_set_pmu_channel(sd, IOVDD, ON);
		vin_set_pmu_channel(sd, AVDD, ON);
		vin_set_pmu_channel(sd, DVDD, ON);
		vin_set_pmu_channel(sd, AFVDD, ON);
		usleep_range(10000, 12000);
		vin_gpio_write(sd, PWDN, CSI_GPIO_HIGH);
		vin_gpio_write(sd, RESET, CSI_GPIO_HIGH);
		usleep_range(30000, 31000);
		cci_unlock(sd);
		break;
	case PWR_OFF:
		sensor_print("PWR_OFF!\n");
		cci_lock(sd);
		vin_set_mclk(sd, OFF);
		vin_gpio_write(sd, POWER_EN, CSI_GPIO_LOW);
		vin_set_pmu_channel(sd, AFVDD, OFF);
		vin_set_pmu_channel(sd, DVDD, OFF);
		vin_set_pmu_channel(sd, AVDD, OFF);
		vin_set_pmu_channel(sd, IOVDD, OFF);
		usleep_range(10000, 12000);
		vin_gpio_write(sd, PWDN, CSI_GPIO_LOW);
		vin_gpio_write(sd, RESET, CSI_GPIO_LOW);

		vin_gpio_set_status(sd, RESET, 0);
		vin_gpio_set_status(sd, PWDN, 0);
		cci_unlock(sd);
		break;
	default:
		return -EINVAL;
	}
	return 0;
}

static int sensor_reset(struct v4l2_subdev *sd, u32 val)
{
	switch (val) {
	case 0:
		vin_gpio_write(sd, RESET, CSI_GPIO_HIGH);
		usleep_range(10000, 12000);
		break;
	case 1:
		vin_gpio_write(sd, RESET, CSI_GPIO_LOW);
		usleep_range(10000, 12000);
		break;
	default:
		return -EINVAL;
	}

	return 0;
}

static int sensor_detect(struct v4l2_subdev *sd)
{
#if !IS_ENABLED(CONFIG_VIN_INIT_MELIS)
	data_type rdval;

	sensor_read(sd, 0x0016, &rdval);
	if (rdval != V4L2_IDENT_SENSOR >> 8 ||
	    rdval != V4L2_IDENT_SENSOR_IMX286 >> 8)
		return -ENODEV;

	sensor_read(sd, 0x0017, &rdval);
	if (rdval != (V4L2_IDENT_SENSOR & 0xff) ||
	    rdval != (V4L2_IDENT_SENSOR_IMX286 & 0xff))
		return -ENODEV;
	sensor_print("find the sony IMX386/IMX286 ***********\n");
#endif
	return 0;
}

static int sensor_init(struct v4l2_subdev *sd, u32 val)
{
	int ret;
	struct sensor_info *info = to_state(sd);

	sensor_dbg("sensor_init\n");

	/* Make sure it is a target sensor */
	ret = sensor_detect(sd);
	if (ret) {
		sensor_err("chip found is not an target chip.\n");
		return ret;
	}

	info->focus_status = 0;
	info->low_speed = 0;
	info->width = 4000;
	info->height = 3000;
	info->hflip = 0;
	info->vflip = 0;
	info->gain = 0;

	info->tpf.numerator = 1;
	info->tpf.denominator = 30;	/* 30fps */

	return 0;
}

static long sensor_ioctl(struct v4l2_subdev *sd, unsigned int cmd, void *arg)
{
	int ret = 0;
	struct sensor_info *info = to_state(sd);

	switch (cmd) {
	case GET_CURRENT_WIN_CFG:
		if (info->current_wins != NULL) {
			memcpy(arg,
			       info->current_wins,
			       sizeof(*info->current_wins));
			ret = 0;
		} else {
			sensor_err("empty wins!\n");
			ret = -1;
		}
		break;
	case SET_FPS:
		break;
	case VIDIOC_VIN_SENSOR_EXP_GAIN:
		sensor_s_exp_gain(sd, (struct sensor_exp_gain *)arg);
		break;
	case VIDIOC_VIN_SENSOR_CFG_REQ:
		sensor_cfg_req(sd, (struct sensor_config *)arg);
		break;
	case VIDIOC_VIN_SENSOR_GET_FPS:
		ret = sensor_g_fps(sd, (struct sensor_fps *)arg);
		break;
	default:
		return -EINVAL;
	}
	return ret;
}

/*
 * Store information about the video data format.
 */
static struct sensor_format_struct sensor_formats[] = {
	{
		.desc = "Raw RGB Bayer",
		.mbus_code = MEDIA_BUS_FMT_SBGGR10_1X10,
		.regs = sensor_fmt_raw,
		.regs_size = ARRAY_SIZE(sensor_fmt_raw),
		.bpp = 1
	},
};
#define N_FMTS ARRAY_SIZE(sensor_formats)

/*
 * Then there is the issue of window sizes.  Try to capture the info here.
 */

static struct sensor_win_size sensor_win_sizes[] = {
	/* 1920x1080@30 (default, 2-lane) */
	{
		.width      = 1920,
		.height     = 1080,
		.hoffset    = 0,
		.voffset    = 0,
		.hts        = 2256,
		.vts        = 2304,
		.pclk       = 156 * 1000 * 1000,
		.mipi_bps   = 740 * 1000 * 1000,
		.fps_fixed  = 30,
		.bin_factor = 1,
		.intg_min   = 16,
		.intg_max   = (2304 - 4) << 4,
		.gain_min   = 16,
		.gain_max   = (128 << 4),
		.regs       = sensor_1080p_30fps_2lane_regs,
		.regs_size  = ARRAY_SIZE(sensor_1080p_30fps_2lane_regs),
		.set_size   = NULL,
	},
	/* 1920x1080@60 (2-lane) */
	{
		.width      = 1920,
		.height     = 1080,
		.hoffset    = 0,
		.voffset    = 0,
		.hts        = 2256,
		.vts        = 1152,
		.pclk       = 156 * 1000 * 1000,
		.mipi_bps   = 740 * 1000 * 1000,
		.fps_fixed  = 60,
		.bin_factor = 1,
		.intg_min   = 16,
		.intg_max   = (1152 - 4) << 4,
		.gain_min   = 16,
		.gain_max   = (128 << 4),
		.regs       = sensor_1080p_60fps_2lane_regs,
		.regs_size  = ARRAY_SIZE(sensor_1080p_60fps_2lane_regs),
		.set_size   = NULL,
	},
	/* video 2016x1504@30 (2-lane) */
	{
		.width      = 2016,
		.height     = 1504,
		.hoffset    = 0,
		.voffset    = 0,
		.hts        = 3500,
		.vts        = 2000,
		.pclk       = 210 * 1000 * 1000,
		.mipi_bps   = 630 * 1000 * 1000,
		.fps_fixed  = 30,
		.bin_factor = 1,
		.intg_min   = 16,
		.intg_max   = (2000 - 4) << 4,
		.gain_min   = 16,
		.gain_max   = (128 << 4),
		.regs       = sensor_2016x1504p30_2lane_regs,
		.regs_size  = ARRAY_SIZE(sensor_2016x1504p30_2lane_regs),
		.set_size   = NULL,
	},
	/* video 1920x1440@30 (2-lane) */
	{
		.width      = 1920,
		.height     = 1440,
		.hoffset    = 0,
		.voffset    = 0,
		.hts        = 2256,
		.vts        = 2304,
		.pclk       = 156 * 1000 * 1000,
		.mipi_bps   = 740 * 1000 * 1000,
		.fps_fixed  = 30,
		.bin_factor = 1,
		.intg_min   = 16,
		.intg_max   = (2304 - 4) << 4,
		.gain_min   = 16,
		.gain_max   = (128 << 4),
		.regs       = sensor_1920x1440p30_2lane_regs,
		.regs_size  = ARRAY_SIZE(sensor_1920x1440p30_2lane_regs),
		.set_size   = NULL,
	},
	/* snapshot 3648x2736@10 (real 10fps timing) */
	{
		.width      = 3648,
		.height     = 2736,
		.hoffset    = 0,
		.voffset    = 0,
		.hts        = 6550,
		.vts        = 3600,
		.pclk       = 236 * 1000 * 1000,
		.mipi_bps   = 860 * 1000 * 1000,
		.fps_fixed  = 10,
		.bin_factor = 1,
		.intg_min   = 16,
		.intg_max   = (3600 - 4) << 4,
		.gain_min   = 16,
		.gain_max   = (128 << 4),
		.regs       = sensor_3648x2736p10_2lane_regs,
		.regs_size  = ARRAY_SIZE(sensor_3648x2736p10_2lane_regs),
		.set_size   = NULL,
	},
	/* snapshot 3280x2464@10 (800w experiment, mirrors imx219 800w photo) */
	{
		.width      = 3280,
		.height     = 2464,
		.hoffset    = 0,
		.voffset    = 0,
		.hts        = 6550,
		.vts        = 3600,
		.pclk       = 236 * 1000 * 1000,
		.mipi_bps   = 860 * 1000 * 1000,
		.fps_fixed  = 10,
		.bin_factor = 1,
		.intg_min   = 16,
		.intg_max   = (3600 - 4) << 4,
		.gain_min   = 16,
		.gain_max   = (128 << 4),
		.regs       = sensor_3280x2464p10_2lane_regs,
		.regs_size  = ARRAY_SIZE(sensor_3280x2464p10_2lane_regs),
		.set_size   = NULL,
	},
	/* Wide horizontal FOV, fixed frame rate for ISP convergence. */
	{
		.width      = 960,
		.height     = 720,
		.hoffset    = 0,
		.voffset    = 0,
		.hts        = 2256,
		.vts        = 997,
		.pclk       = 180 * 1000 * 1000,
		.mipi_bps   = 600 * 1000 * 1000,
		.fps_fixed  = 80,
		.bin_factor = 1,
		.intg_min   = 16,
		.intg_max   = (997 - 20) << 4,
		.gain_min   = 16,
		.gain_max   = (128 << 4),
		.regs       = sensor_960x720p80_2lane_regs,
		.regs_size  = ARRAY_SIZE(sensor_960x720p80_2lane_regs),
		.set_size   = NULL,
	},
	/* 100 fps option; select with 960x720 and timeperframe = 1/100. */
	{
		.width      = 960,
		.height     = 720,
		.hoffset    = 0,
		.voffset    = 0,
		.hts        = 2256,
		.vts        = 798,
		.pclk       = 180 * 1000 * 1000,
		.mipi_bps   = 600 * 1000 * 1000,
		.fps_fixed  = 100,
		.bin_factor = 1,
		.intg_min   = 16,
		.intg_max   = (798 - 20) << 4,
		.gain_min   = 16,
		.gain_max   = (128 << 4),
		.regs       = sensor_960x720p100_2lane_regs,
		.regs_size  = ARRAY_SIZE(sensor_960x720p100_2lane_regs),
		.set_size   = NULL,
	},
};

#define N_WIN_SIZES (ARRAY_SIZE(sensor_win_sizes))

static int sensor_reg_init(struct sensor_info *info)
{

	int ret = 0;
	struct v4l2_subdev *sd = &info->sd;
	struct sensor_format_struct *sensor_fmt = info->fmt;
	struct sensor_win_size *wsize = info->current_wins;
#if IS_ENABLED(CONFIG_VIN_INIT_MELIS)
	__maybe_unused struct sensor_exp_gain exp_gain;
#endif

	/* sensor_fmt->regs configures the CSI-2 data format only (empty here).
	 * sensor_default_regs must NOT be written on the first preview when
	 * CONFIG_VIN_INIT_MELIS: the RTOS already configured and streamed the
	 * sensor, and default_regs starts with 0x0100=0 (stream off), which
	 * would leave 0x0100=0 after the big core takes over. Mirrors the
	 * v861 imx386 reference. */
	sensor_write_array(sd, sensor_fmt->regs, sensor_fmt->regs_size);

#if IS_ENABLED(CONFIG_VIN_INIT_MELIS)
	if (info->preview_first_flag) {
		info->preview_first_flag = 0;
	} else {
		ret = sensor_write_array(sd, sensor_default_regs,
				       ARRAY_SIZE(sensor_default_regs));
		if (ret < 0) {
			sensor_err("write sensor_default_regs error\n");
			return ret;
		}
		if (wsize->regs)
			sensor_write_array(sd, wsize->regs, wsize->regs_size);
		if (info->exp && info->gain) {
			exp_gain.exp_val = info->exp;
			exp_gain.gain_val = info->gain;
		} else {
			exp_gain.exp_val = 11200;
			exp_gain.gain_val = 32;
		}
		// sensor_s_exp_gain(sd, &exp_gain);
	}
#else
	ret = sensor_write_array(sd, sensor_default_regs,
			       ARRAY_SIZE(sensor_default_regs));
	if (ret < 0) {
		sensor_err("write sensor_default_regs error\n");
		return ret;
	}
	if (wsize->regs) {
		sensor_write_array(sd, wsize->regs, wsize->regs_size);
	}
#endif

	info->width = wsize->width;
	info->height = wsize->height;
	imx386_sensor_vts = wsize->vts;
	frame_length_save = 0;
	sensor_print("s_fmt set width = %d, height = %d\n", wsize->width,
		      wsize->height);

	return 0;
}

static int sensor_s_stream(struct v4l2_subdev *sd, int enable)
{
	struct sensor_info *info = to_state(sd);

	sensor_print("%s on = %d, %d*%d %x\n", __func__, enable,
		  info->current_wins->width,
		  info->current_wins->height, info->fmt->mbus_code);

	if (!enable)
		return 0;
	return sensor_reg_init(info);
}

static int sensor_g_mbus_config(struct v4l2_subdev *sd,
			struct v4l2_mbus_config *cfg)
{
	cfg->type = V4L2_MBUS_CSI2_DPHY;
#if LINUX_VERSION_CODE >= KERNEL_VERSION(6, 1, 0)
	cfg->bus.mipi_csi2.num_data_lanes = 0 | V4L2_MBUS_CSI2_2_LANE | V4L2_MBUS_CSI2_CHANNEL_0;
#else
	cfg->flags = 0 | V4L2_MBUS_CSI2_2_LANE | V4L2_MBUS_CSI2_CHANNEL_0;
#endif

	return 0;
}

static int sensor_g_ctrl(struct v4l2_ctrl *ctrl)
{
	struct sensor_info *info =
			container_of(ctrl->handler, struct sensor_info, handler);
	struct v4l2_subdev *sd = &info->sd;

	switch (ctrl->id) {
	case V4L2_CID_GAIN:
		return sensor_g_gain(sd, &ctrl->val);
	case V4L2_CID_EXPOSURE:
		return sensor_g_exp(sd, &ctrl->val);
	}
	return -EINVAL;
}

static int sensor_s_ctrl(struct v4l2_ctrl *ctrl)
{
	struct sensor_info *info =
			container_of(ctrl->handler, struct sensor_info, handler);
	struct v4l2_subdev *sd = &info->sd;

	switch (ctrl->id) {
	case V4L2_CID_GAIN:
		return sensor_s_gain(sd, ctrl->val);
	case V4L2_CID_EXPOSURE:
		return sensor_s_exp(sd, ctrl->val);
	}
	return -EINVAL;
}

/* ----------------------------------------------------------------------- */

static const struct v4l2_ctrl_ops sensor_ctrl_ops = {
	.g_volatile_ctrl = sensor_g_ctrl,
	.s_ctrl = sensor_s_ctrl,
};

static const struct v4l2_subdev_core_ops sensor_core_ops = {
	.reset = sensor_reset,
	.init = sensor_init,
	.s_power = sensor_power,
	.ioctl = sensor_ioctl,
#if IS_ENABLED(CONFIG_COMPAT)
	.compat_ioctl32 = sensor_compat_ioctl32,
#endif
};

static const struct v4l2_subdev_video_ops sensor_video_ops = {
	.s_stream = sensor_s_stream,
#if LINUX_VERSION_CODE < KERNEL_VERSION(5, 10, 0)
	.g_mbus_config = sensor_g_mbus_config,
#endif
};

static const struct v4l2_subdev_pad_ops sensor_pad_ops = {
	.enum_mbus_code = sensor_enum_mbus_code,
	.enum_frame_size = sensor_enum_frame_size,
	.enum_frame_interval = sensor_enum_frame_interval,
	.get_fmt = sensor_get_fmt,
	.set_fmt = sensor_set_fmt,
};

static const struct v4l2_subdev_ops sensor_ops = {
	.core = &sensor_core_ops,
	.video = &sensor_video_ops,
	.pad = &sensor_pad_ops,
};

/* ----------------------------------------------------------------------- */
static struct cci_driver cci_drv = {
	.name = SENSOR_NAME,
	.addr_width = CCI_BITS_16,
	.data_width = CCI_BITS_8,
};

static const struct v4l2_ctrl_config sensor_custom_ctrls[] = {
	{
		.ops = &sensor_ctrl_ops,
		.id = V4L2_CID_FRAME_RATE,
		.name = "frame rate",
		.type = V4L2_CTRL_TYPE_INTEGER,
		.min = 15,
		.max = 120,
		.step = 1,
		.def = 30,
	},
};

static int sensor_init_controls(struct v4l2_subdev *sd, const struct v4l2_ctrl_ops *ops)
{
	struct sensor_info *info = to_state(sd);
	struct v4l2_ctrl_handler *handler = &info->handler;
	struct v4l2_ctrl *ctrl;
	int i;
	int ret = 0;

	v4l2_ctrl_handler_init(handler, 2 + ARRAY_SIZE(sensor_custom_ctrls));

	ctrl = v4l2_ctrl_new_std(handler, ops, V4L2_CID_EXPOSURE, 0,
			      65536 * 16, 1, 0);
	if (ctrl != NULL)
		ctrl->flags |= V4L2_CTRL_FLAG_VOLATILE;
	ctrl = v4l2_ctrl_new_std(handler, ops, V4L2_CID_GAIN, 1 * 16,
			      2816 * 16, 1, 1 * 16);
	if (ctrl != NULL)
		ctrl->flags |= V4L2_CTRL_FLAG_VOLATILE;
	for (i = 0; i < ARRAY_SIZE(sensor_custom_ctrls); i++)
		v4l2_ctrl_new_custom(handler, &sensor_custom_ctrls[i], NULL);

	if (handler->error) {
		ret = handler->error;
		v4l2_ctrl_handler_free(handler);
	}

	sd->ctrl_handler = handler;

	return ret;
}

#if LINUX_VERSION_CODE >= KERNEL_VERSION(6, 6, 0)
static int sensor_probe(struct i2c_client *client)
#else
static int sensor_probe(struct i2c_client *client,
			const struct i2c_device_id *id)
#endif
{
	struct v4l2_subdev *sd;
	struct sensor_info *info;

	info = kzalloc(sizeof(*info), GFP_KERNEL);
	if (info == NULL)
		return -ENOMEM;
	sd = &info->sd;
	cci_dev_probe_helper(sd, client, &sensor_ops, &cci_drv);
	sensor_init_controls(sd, &sensor_ctrl_ops);
	mutex_init(&info->lock);

#if IS_ENABLED(CONFIG_SAME_I2C)
	info->sensor_i2c_addr = I2C_ADDR >> 1;
#endif
	info->fmt = &sensor_formats[0];
	info->fmt_pt = &sensor_formats[0];
	info->win_pt = &sensor_win_sizes[0];
	info->fmt_num = N_FMTS;
	info->win_size_num = N_WIN_SIZES;
	info->sensor_field = V4L2_FIELD_NONE;
#if IS_ENABLED(CONFIG_VIN_INIT_MELIS)
	info->preview_first_flag = 1;
#else
	info->preview_first_flag = 0;
#endif
	info->af_first_flag = 1;
	info->first_power_flag = 1;

	return 0;
}

#if LINUX_VERSION_CODE < KERNEL_VERSION(6, 1, 0)
static int sensor_remove(struct i2c_client *client)
#else
static void sensor_remove(struct i2c_client *client)
#endif
{
	struct v4l2_subdev *sd;

	sd = cci_dev_remove_helper(client, &cci_drv);
	kfree(to_state(sd));
#if LINUX_VERSION_CODE < KERNEL_VERSION(6, 1, 0)
	return 0;
#endif
}

static const struct i2c_device_id sensor_id[] = {
	{SENSOR_NAME, 0},
	{}
};

MODULE_DEVICE_TABLE(i2c, sensor_id);

static struct i2c_driver sensor_driver = {
	.driver = {
		   .owner = THIS_MODULE,
		   .name = SENSOR_NAME,
		   },
	.probe = sensor_probe,
	.remove = sensor_remove,
	.id_table = sensor_id,
};
static __init int init_sensor(void)
{
	return cci_dev_init_helper(&sensor_driver);
}

static __exit void exit_sensor(void)
{
	cci_dev_exit_helper(&sensor_driver);
}

VIN_INIT_DRIVERS(init_sensor);
module_exit(exit_sensor);
