/* SPDX-License-Identifier: GPL-2.0-only
 * Copyright (C) 2020-2026 Allwinner Technology Co., Ltd.
 */
/*
 * A V4L2 driver for Raw cameras.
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

MODULE_AUTHOR("hzh");
MODULE_DESCRIPTION("A low-level driver for GC20C3 sensors");
MODULE_LICENSE("GPL");

#define MCLK              (24*1000*1000)
#define V4L2_IDENT_SENSOR  0x20C3  //0x2003

//define the registers
#define EXP_HIGH		0x0202
#define EXP_LOW			0x0203
#define GAIN_HIGH		0x0404
#define GAIN_LOW		0x0405
/*
 * Our nominal (default) frame rate.
 */
#define ID_REG_HIGH		0x03f0
#define ID_REG_LOW		0x03f1
#define ID_VAL_HIGH		((V4L2_IDENT_SENSOR) >> 8)
#define ID_VAL_LOW		((V4L2_IDENT_SENSOR) & 0xff)
#define SENSOR_FRAME_RATE 30

/*
 * The GC20C3 i2c address
 * 0x62
 * 0x20
 */
#define I2C_ADDR        0x62

#define SENSOR_NUM 0x2
#define SENSOR_NAME "gc20c3_mipi"
#define SENSOR_NAME_2 "gc20c3_mipi_2"

/*
 * The default register settings
 */

static struct regval_list sensor_default_regs[] = {

};


/*
 * window_size=1920*1080 mipi@1lane
 * mclk=24mhz, mipi_clk=756Mbps
 * pixel_line_total=2640, line_frame_total=1125
 * bayertype =GRBG
 * frame_rate=30fps
 */
static struct regval_list sensor_1080p30_regs[] = {

	{0x03fe, 0xff},
	{0x03fe, 0x00},
	{0x03fe, 0x10},
	{0x0190, 0x03},
	{0x0b4d, 0x02},
	{0x0d40, 0x01},
	{0x0087, 0x50},
	{0x0209, 0x00},
	{0x03b5, 0x11},
	{0x031c, 0x18},
	{0x03b2, 0x03},
	{0x03bb, 0x7f},
	{0x03be, 0xff},
	{0x0d11, 0x0b},
	{0x0d15, 0x04},
	{0x0d12, 0x05},
	{0x0d16, 0x00},
	{0x0d17, 0x7e},
	{0x0d10, 0x06},
	{0x0d10, 0x07},
	{0x0d1a, 0x02},
	{0x0d18, 0x22},
	{0x0d19, 0x04},
	{0x010a, 0x00},
	{0x0145, 0x10},
	{0x0144, 0x02},
	{0x0142, 0x03},
	{0x0143, 0x0d},
	{0x0146, 0x03},
	{0x0141, 0x04},
	{0x0149, 0x05},
	{0x014a, 0x05},
	{0x014b, 0x04},
	{0x0b4e, 0x88},
	{0x0e0c, 0x00},
	{0x0e0f, 0x00},
	{0x0e3a, 0x98},
	{0x0b45, 0x06},
	{0x0b47, 0xf0},
	{0x0d30, 0x06},
	{0x0d2f, 0x05},
	{0x0b40, 0x57},
	{0x0b43, 0x00},
	{0x0b41, 0x0c},
	{0x0d31, 0x03},
	{0x0c23, 0x40},
	{0x0e23, 0x1a},
	{0x0e2a, 0x09},
	{0x0e2b, 0xc9},
	{0x0e41, 0x87},
	{0x0e3b, 0xb5},
	{0x0e3a, 0x15},
	{0x0e37, 0x1f},
	{0x0e0f, 0x00},
	{0x0e13, 0x00},
	{0x03bd, 0x40},
	{0x0d41, 0x00},
	{0x0217, 0x02},
	{0x0213, 0x04},
	{0x0219, 0xc2},
	{0x0259, 0x04},
	{0x025a, 0x5e},
	{0x0211, 0x01},
	{0x0340, 0x04},
	{0x0341, 0xb0},//vts=1200
	{0x0342, 0x03},
	{0x0343, 0x6b},//row_time=875,mipidate*line/bit=pclk    pclk*row time=hts=2100
	{0x0212, 0x14},
	{0x0350, 0x06},
	{0x0348, 0x07},
	{0x0349, 0x88},
	{0x034a, 0x04},
	{0x034b, 0x40},
	{0x0347, 0x00},
	{0x0b0c, 0x00},
	{0x0b0d, 0x02},
	{0x0b0e, 0x07},
	{0x0b0f, 0x8a},
	{0x034e, 0x07},
	{0x034f, 0xa8},
	{0x0004, 0x0f},
	{0x0444, 0x00},
	{0x0038, 0x20},
	{0x0039, 0x20},
	{0x003a, 0x20},
	{0x003b, 0x20},
	{0x0492, 0x00},
	{0x0493, 0x00},
	{0x0070, 0x00},
	{0x0094, 0x07},
	{0x0095, 0x80},
	{0x0096, 0x04},
	{0x0097, 0x38},
	{0x0099, 0x04},
	{0x009b, 0x04},
	{0x0438, 0x0f},
	{0x0439, 0xf0},
	{0x021a, 0x10},
	{0x0476, 0x01},
	{0x0430, 0x23},
	{0x0443, 0x02},
	{0x0038, 0x00},
	{0x0039, 0x00},
	{0x003a, 0x00},
	{0x003b, 0x00},
	{0x0070, 0x80},
	{0x0448, 0x0d},
	{0x0449, 0x0d},
	{0x044a, 0x0d},
	{0x044b, 0x0d},
	{0x044c, 0x74},
	{0x044d, 0x74},
	{0x044e, 0x74},
	{0x044f, 0x74},
	{0x0485, 0x68},
	{0x0d38, 0x07},
	{0x0d39, 0x57},
	{0x0e4e, 0xa9},
	{0x0072, 0x09},
	{0x0073, 0x05},
	{0x0c20, 0x09},
	{0x0c1d, 0x02},
	{0x0c1e, 0x2c},
	{0x0c1f, 0xe6},
	{0x0c19, 0x00},
	{0x0c1a, 0x11},
	{0x0c1b, 0x00},
	{0x0c1c, 0x80},
	{0x0261, 0x13},
	{0x0004, 0x0f},
	{0x0040, 0x2c},
	{0x004c, 0x10},
	{0x004d, 0x40},
	{0x004e, 0xc0},
	{0x0043, 0x03},
	{0x0044, 0x11},
	{0x0045, 0x58},
	{0x0046, 0x57},
	{0x0052, 0x84},
	{0x0053, 0xa0},
	{0x0055, 0x20},
	{0x0152, 0x14},
	{0x0100, 0x03},
	{0x031c, 0x1f},
	{0x0336, 0x01},
	{0x0336, 0x00},
	{0x03fe, 0x00},
};

static struct regval_list sensor_1080p25_regs[] = {

	{0x03fe, 0xff},
	{0x03fe, 0x00},
	{0x03fe, 0x10},
	{0x0190, 0x03},
	{0x0b4d, 0x02},
	{0x0d40, 0x01},
	{0x0087, 0x50},
	{0x0209, 0x00},
	{0x03b5, 0x11},
	{0x031c, 0x18},
	{0x03b2, 0x03},
	{0x03bb, 0x7f},
	{0x03be, 0xff},
	{0x0d11, 0x0b},
	{0x0d15, 0x04},
	{0x0d12, 0x05},
	{0x0d16, 0x00},
	{0x0d17, 0x7e},
	{0x0d10, 0x06},
	{0x0d10, 0x07},
	{0x0d1a, 0x02},
	{0x0d18, 0x22},
	{0x0d19, 0x04},
	{0x010a, 0x00},
	{0x0145, 0x10},
	{0x0144, 0x02},
	{0x0142, 0x03},
	{0x0143, 0x0d},
	{0x0146, 0x03},
	{0x0141, 0x04},
	{0x0149, 0x05},
	{0x014a, 0x05},
	{0x014b, 0x04},
	{0x0b4e, 0x88},
	{0x0e0c, 0x00},
	{0x0e0f, 0x00},
	{0x0e3a, 0x98},
	{0x0b45, 0x06},
	{0x0b47, 0xf0},
	{0x0d30, 0x06},
	{0x0d2f, 0x05},
	{0x0b40, 0x57},
	{0x0b43, 0x00},
	{0x0b41, 0x0c},
	{0x0d31, 0x03},
	{0x0c23, 0x40},
	{0x0e23, 0x1a},
	{0x0e2a, 0x09},
	{0x0e2b, 0xc9},
	{0x0e41, 0x87},
	{0x0e3b, 0xb5},
	{0x0e3a, 0x15},
	{0x0e37, 0x1f},
	{0x0e0f, 0x00},
	{0x0e13, 0x00},
	{0x03bd, 0x40},
	{0x0d41, 0x00},
	{0x0217, 0x02},
	{0x0213, 0x04},
	{0x0219, 0xc2},
	{0x0259, 0x04},
	{0x025a, 0x5e},
	{0x0211, 0x01},
	{0x0340, 0x05},
	{0x0341, 0xa0},//vts=1200
	{0x0342, 0x03},
	{0x0343, 0x6b},//row_time=875,mipidate*line/bit=pclk    pclk*row time=hts=2100
	{0x0212, 0x14},
	{0x0350, 0x06},
	{0x0348, 0x07},
	{0x0349, 0x88},
	{0x034a, 0x04},
	{0x034b, 0x40},
	{0x0347, 0x00},
	{0x0b0c, 0x00},
	{0x0b0d, 0x02},
	{0x0b0e, 0x07},
	{0x0b0f, 0x8a},
	{0x034e, 0x07},
	{0x034f, 0xa8},
	{0x0004, 0x0f},
	{0x0444, 0x00},
	{0x0038, 0x20},
	{0x0039, 0x20},
	{0x003a, 0x20},
	{0x003b, 0x20},
	{0x0492, 0x00},
	{0x0493, 0x00},
	{0x0070, 0x00},
	{0x0094, 0x07},
	{0x0095, 0x80},
	{0x0096, 0x04},
	{0x0097, 0x38},
	{0x0099, 0x04},
	{0x009b, 0x04},
	{0x0438, 0x0f},
	{0x0439, 0xf0},
	{0x021a, 0x10},
	{0x0476, 0x01},
	{0x0430, 0x23},
	{0x0443, 0x02},
	{0x0038, 0x00},
	{0x0039, 0x00},
	{0x003a, 0x00},
	{0x003b, 0x00},
	{0x0070, 0x80},
	{0x0448, 0x0d},
	{0x0449, 0x0d},
	{0x044a, 0x0d},
	{0x044b, 0x0d},
	{0x044c, 0x74},
	{0x044d, 0x74},
	{0x044e, 0x74},
	{0x044f, 0x74},
	{0x0485, 0x68},
	{0x0d38, 0x07},
	{0x0d39, 0x57},
	{0x0e4e, 0xa9},
	{0x0072, 0x09},
	{0x0073, 0x05},
	{0x0c20, 0x09},
	{0x0c1d, 0x02},
	{0x0c1e, 0x2c},
	{0x0c1f, 0xe6},
	{0x0c19, 0x00},
	{0x0c1a, 0x11},
	{0x0c1b, 0x00},
	{0x0c1c, 0x80},
	{0x0261, 0x13},
	{0x0004, 0x0f},
	{0x0040, 0x2c},
	{0x004c, 0x10},
	{0x004d, 0x40},
	{0x004e, 0xc0},
	{0x0043, 0x03},
	{0x0044, 0x11},
	{0x0045, 0x58},
	{0x0046, 0x57},
	{0x0052, 0x84},
	{0x0053, 0xa0},
	{0x0055, 0x20},
	{0x0152, 0x14},
	{0x0100, 0x03},
	{0x031c, 0x1f},
	{0x0336, 0x01},
	{0x0336, 0x00},
	{0x03fe, 0x00},
};

static struct regval_list sensor_1080p20_regs[] = {

	{0x03fe, 0xff},
	{0x03fe, 0x00},
	{0x03fe, 0x10},
	{0x0190, 0x03},
	{0x0b4d, 0x02},
	{0x0d40, 0x01},
	{0x0087, 0x50},
	{0x0209, 0x00},
	{0x03b5, 0x11},
	{0x031c, 0x18},
	{0x03b2, 0x03},
	{0x03bb, 0x7f},
	{0x03be, 0xff},
	{0x0d11, 0x0b},
	{0x0d15, 0x04},
	{0x0d12, 0x05},
	{0x0d16, 0x00},
	{0x0d17, 0x7e},
	{0x0d10, 0x06},
	{0x0d10, 0x07},
	{0x0d1a, 0x02},
	{0x0d18, 0x22},
	{0x0d19, 0x04},
	{0x010a, 0x00},
	{0x0145, 0x10},
	{0x0144, 0x02},
	{0x0142, 0x03},
	{0x0143, 0x0d},
	{0x0146, 0x03},
	{0x0141, 0x04},
	{0x0149, 0x05},
	{0x014a, 0x05},
	{0x014b, 0x04},
	{0x0b4e, 0x88},
	{0x0e0c, 0x00},
	{0x0e0f, 0x00},
	{0x0e3a, 0x98},
	{0x0b45, 0x06},
	{0x0b47, 0xf0},
	{0x0d30, 0x06},
	{0x0d2f, 0x05},
	{0x0b40, 0x57},
	{0x0b43, 0x00},
	{0x0b41, 0x0c},
	{0x0d31, 0x03},
	{0x0c23, 0x40},
	{0x0e23, 0x1a},
	{0x0e2a, 0x09},
	{0x0e2b, 0xc9},
	{0x0e41, 0x87},
	{0x0e3b, 0xb5},
	{0x0e3a, 0x15},
	{0x0e37, 0x1f},
	{0x0e0f, 0x00},
	{0x0e13, 0x00},
	{0x03bd, 0x40},
	{0x0d41, 0x00},
	{0x0217, 0x02},
	{0x0213, 0x04},
	{0x0219, 0xc2},
	{0x0259, 0x04},
	{0x025a, 0x5e},
	{0x0211, 0x01},
	{0x0340, 0x07},
	{0x0341, 0x08},//vts=1200
	{0x0342, 0x03},
	{0x0343, 0x6b},//row_time=875,mipidate*line/bit=pclk    pclk*row time=hts=2100
	{0x0212, 0x14},
	{0x0350, 0x06},
	{0x0348, 0x07},
	{0x0349, 0x88},
	{0x034a, 0x04},
	{0x034b, 0x40},
	{0x0347, 0x00},
	{0x0b0c, 0x00},
	{0x0b0d, 0x02},
	{0x0b0e, 0x07},
	{0x0b0f, 0x8a},
	{0x034e, 0x07},
	{0x034f, 0xa8},
	{0x0004, 0x0f},
	{0x0444, 0x00},
	{0x0038, 0x20},
	{0x0039, 0x20},
	{0x003a, 0x20},
	{0x003b, 0x20},
	{0x0492, 0x00},
	{0x0493, 0x00},
	{0x0070, 0x00},
	{0x0094, 0x07},
	{0x0095, 0x80},
	{0x0096, 0x04},
	{0x0097, 0x38},
	{0x0099, 0x04},
	{0x009b, 0x04},
	{0x0438, 0x0f},
	{0x0439, 0xf0},
	{0x021a, 0x10},
	{0x0476, 0x01},
	{0x0430, 0x23},
	{0x0443, 0x02},
	{0x0038, 0x00},
	{0x0039, 0x00},
	{0x003a, 0x00},
	{0x003b, 0x00},
	{0x0070, 0x80},
	{0x0448, 0x0d},
	{0x0449, 0x0d},
	{0x044a, 0x0d},
	{0x044b, 0x0d},
	{0x044c, 0x74},
	{0x044d, 0x74},
	{0x044e, 0x74},
	{0x044f, 0x74},
	{0x0485, 0x68},
	{0x0d38, 0x07},
	{0x0d39, 0x57},
	{0x0e4e, 0xa9},
	{0x0072, 0x09},
	{0x0073, 0x05},
	{0x0c20, 0x09},
	{0x0c1d, 0x02},
	{0x0c1e, 0x2c},
	{0x0c1f, 0xe6},
	{0x0c19, 0x00},
	{0x0c1a, 0x11},
	{0x0c1b, 0x00},
	{0x0c1c, 0x80},
	{0x0261, 0x13},
	{0x0004, 0x0f},
	{0x0040, 0x2c},
	{0x004c, 0x10},
	{0x004d, 0x40},
	{0x004e, 0xc0},
	{0x0043, 0x03},
	{0x0044, 0x11},
	{0x0045, 0x58},
	{0x0046, 0x57},
	{0x0052, 0x84},
	{0x0053, 0xa0},
	{0x0055, 0x20},
	{0x0152, 0x14},
	{0x0100, 0x03},
	{0x031c, 0x1f},
	{0x0336, 0x01},
	{0x0336, 0x00},
	{0x03fe, 0x00},
};

static struct regval_list sensor_1080p15_regs[] = {

	{0x03fe, 0xff},
	{0x03fe, 0x00},
	{0x03fe, 0x10},
	{0x0190, 0x03},
	{0x0b4d, 0x02},
	{0x0d40, 0x01},
	{0x0087, 0x50},
	{0x0209, 0x00},
	{0x03b5, 0x11},
	{0x031c, 0x18},
	{0x03b2, 0x03},
	{0x03bb, 0x7f},
	{0x03be, 0xff},
	{0x0d11, 0x0b},
	{0x0d15, 0x04},
	{0x0d12, 0x05},
	{0x0d16, 0x00},
	{0x0d17, 0x7e},
	{0x0d10, 0x06},
	{0x0d10, 0x07},
	{0x0d1a, 0x02},
	{0x0d18, 0x22},
	{0x0d19, 0x04},
	{0x010a, 0x00},
	{0x0145, 0x10},
	{0x0144, 0x02},
	{0x0142, 0x03},
	{0x0143, 0x0d},
	{0x0146, 0x03},
	{0x0141, 0x04},
	{0x0149, 0x05},
	{0x014a, 0x05},
	{0x014b, 0x04},
	{0x0b4e, 0x88},
	{0x0e0c, 0x00},
	{0x0e0f, 0x00},
	{0x0e3a, 0x98},
	{0x0b45, 0x06},
	{0x0b47, 0xf0},
	{0x0d30, 0x06},
	{0x0d2f, 0x05},
	{0x0b40, 0x57},
	{0x0b43, 0x00},
	{0x0b41, 0x0c},
	{0x0d31, 0x03},
	{0x0c23, 0x40},
	{0x0e23, 0x1a},
	{0x0e2a, 0x09},
	{0x0e2b, 0xc9},
	{0x0e41, 0x87},
	{0x0e3b, 0xb5},
	{0x0e3a, 0x15},
	{0x0e37, 0x1f},
	{0x0e0f, 0x00},
	{0x0e13, 0x00},
	{0x03bd, 0x40},
	{0x0d41, 0x00},
	{0x0217, 0x02},
	{0x0213, 0x04},
	{0x0219, 0xc2},
	{0x0259, 0x04},
	{0x025a, 0x5e},
	{0x0211, 0x01},
	{0x0340, 0x09},
	{0x0341, 0x60},//vts=1200
	{0x0342, 0x03},
	{0x0343, 0x6b},//row_time=875,mipidate*line/bit=pclk    pclk*row time=hts=2100
	{0x0212, 0x14},
	{0x0350, 0x06},
	{0x0348, 0x07},
	{0x0349, 0x88},
	{0x034a, 0x04},
	{0x034b, 0x40},
	{0x0347, 0x00},
	{0x0b0c, 0x00},
	{0x0b0d, 0x02},
	{0x0b0e, 0x07},
	{0x0b0f, 0x8a},
	{0x034e, 0x07},
	{0x034f, 0xa8},
	{0x0004, 0x0f},
	{0x0444, 0x00},
	{0x0038, 0x20},
	{0x0039, 0x20},
	{0x003a, 0x20},
	{0x003b, 0x20},
	{0x0492, 0x00},
	{0x0493, 0x00},
	{0x0070, 0x00},
	{0x0094, 0x07},
	{0x0095, 0x80},
	{0x0096, 0x04},
	{0x0097, 0x38},
	{0x0099, 0x04},
	{0x009b, 0x04},
	{0x0438, 0x0f},
	{0x0439, 0xf0},
	{0x021a, 0x10},
	{0x0476, 0x01},
	{0x0430, 0x23},
	{0x0443, 0x02},
	{0x0038, 0x00},
	{0x0039, 0x00},
	{0x003a, 0x00},
	{0x003b, 0x00},
	{0x0070, 0x80},
	{0x0448, 0x0d},
	{0x0449, 0x0d},
	{0x044a, 0x0d},
	{0x044b, 0x0d},
	{0x044c, 0x74},
	{0x044d, 0x74},
	{0x044e, 0x74},
	{0x044f, 0x74},
	{0x0485, 0x68},
	{0x0d38, 0x07},
	{0x0d39, 0x57},
	{0x0e4e, 0xa9},
	{0x0072, 0x09},
	{0x0073, 0x05},
	{0x0c20, 0x09},
	{0x0c1d, 0x02},
	{0x0c1e, 0x2c},
	{0x0c1f, 0xe6},
	{0x0c19, 0x00},
	{0x0c1a, 0x11},
	{0x0c1b, 0x00},
	{0x0c1c, 0x80},
	{0x0261, 0x13},
	{0x0004, 0x0f},
	{0x0040, 0x2c},
	{0x004c, 0x10},
	{0x004d, 0x40},
	{0x004e, 0xc0},
	{0x0043, 0x03},
	{0x0044, 0x11},
	{0x0045, 0x58},
	{0x0046, 0x57},
	{0x0052, 0x84},
	{0x0053, 0xa0},
	{0x0055, 0x20},
	{0x0152, 0x14},
	{0x0100, 0x03},
	{0x031c, 0x1f},
	{0x0336, 0x01},
	{0x0336, 0x00},
	{0x03fe, 0x00},
};

static struct regval_list sensor_1080p10_regs[] = {

	{0x03fe, 0xff},
	{0x03fe, 0x00},
	{0x03fe, 0x10},
	{0x0190, 0x03},
	{0x0b4d, 0x02},
	{0x0d40, 0x01},
	{0x0087, 0x50},
	{0x0209, 0x00},
	{0x03b5, 0x11},
	{0x031c, 0x18},
	{0x03b2, 0x03},
	{0x03bb, 0x7f},
	{0x03be, 0xff},
	{0x0d11, 0x0b},
	{0x0d15, 0x04},
	{0x0d12, 0x05},
	{0x0d16, 0x00},
	{0x0d17, 0x7e},
	{0x0d10, 0x06},
	{0x0d10, 0x07},
	{0x0d1a, 0x02},
	{0x0d18, 0x22},
	{0x0d19, 0x04},
	{0x010a, 0x00},
	{0x0145, 0x10},
	{0x0144, 0x02},
	{0x0142, 0x03},
	{0x0143, 0x0d},
	{0x0146, 0x03},
	{0x0141, 0x04},
	{0x0149, 0x05},
	{0x014a, 0x05},
	{0x014b, 0x04},
	{0x0b4e, 0x88},
	{0x0e0c, 0x00},
	{0x0e0f, 0x00},
	{0x0e3a, 0x98},
	{0x0b45, 0x06},
	{0x0b47, 0xf0},
	{0x0d30, 0x06},
	{0x0d2f, 0x05},
	{0x0b40, 0x57},
	{0x0b43, 0x00},
	{0x0b41, 0x0c},
	{0x0d31, 0x03},
	{0x0c23, 0x40},
	{0x0e23, 0x1a},
	{0x0e2a, 0x09},
	{0x0e2b, 0xc9},
	{0x0e41, 0x87},
	{0x0e3b, 0xb5},
	{0x0e3a, 0x15},
	{0x0e37, 0x1f},
	{0x0e0f, 0x00},
	{0x0e13, 0x00},
	{0x03bd, 0x40},
	{0x0d41, 0x00},
	{0x0217, 0x02},
	{0x0213, 0x04},
	{0x0219, 0xc2},
	{0x0259, 0x04},
	{0x025a, 0x5e},
	{0x0211, 0x01},
	{0x0340, 0x0e},
	{0x0341, 0x10},//vts=1200
	{0x0342, 0x03},
	{0x0343, 0x6b},//row_time=875,mipidate*line/bit=pclk    pclk*row time=hts=2100
	{0x0212, 0x14},
	{0x0350, 0x06},
	{0x0348, 0x07},
	{0x0349, 0x88},
	{0x034a, 0x04},
	{0x034b, 0x40},
	{0x0347, 0x00},
	{0x0b0c, 0x00},
	{0x0b0d, 0x02},
	{0x0b0e, 0x07},
	{0x0b0f, 0x8a},
	{0x034e, 0x07},
	{0x034f, 0xa8},
	{0x0004, 0x0f},
	{0x0444, 0x00},
	{0x0038, 0x20},
	{0x0039, 0x20},
	{0x003a, 0x20},
	{0x003b, 0x20},
	{0x0492, 0x00},
	{0x0493, 0x00},
	{0x0070, 0x00},
	{0x0094, 0x07},
	{0x0095, 0x80},
	{0x0096, 0x04},
	{0x0097, 0x38},
	{0x0099, 0x04},
	{0x009b, 0x04},
	{0x0438, 0x0f},
	{0x0439, 0xf0},
	{0x021a, 0x10},
	{0x0476, 0x01},
	{0x0430, 0x23},
	{0x0443, 0x02},
	{0x0038, 0x00},
	{0x0039, 0x00},
	{0x003a, 0x00},
	{0x003b, 0x00},
	{0x0070, 0x80},
	{0x0448, 0x0d},
	{0x0449, 0x0d},
	{0x044a, 0x0d},
	{0x044b, 0x0d},
	{0x044c, 0x74},
	{0x044d, 0x74},
	{0x044e, 0x74},
	{0x044f, 0x74},
	{0x0485, 0x68},
	{0x0d38, 0x07},
	{0x0d39, 0x57},
	{0x0e4e, 0xa9},
	{0x0072, 0x09},
	{0x0073, 0x05},
	{0x0c20, 0x09},
	{0x0c1d, 0x02},
	{0x0c1e, 0x2c},
	{0x0c1f, 0xe6},
	{0x0c19, 0x00},
	{0x0c1a, 0x11},
	{0x0c1b, 0x00},
	{0x0c1c, 0x80},
	{0x0261, 0x13},
	{0x0004, 0x0f},
	{0x0040, 0x2c},
	{0x004c, 0x10},
	{0x004d, 0x40},
	{0x004e, 0xc0},
	{0x0043, 0x03},
	{0x0044, 0x11},
	{0x0045, 0x58},
	{0x0046, 0x57},
	{0x0052, 0x84},
	{0x0053, 0xa0},
	{0x0055, 0x20},
	{0x0152, 0x14},
	{0x0100, 0x03},
	{0x031c, 0x1f},
	{0x0336, 0x01},
	{0x0336, 0x00},
	{0x03fe, 0x00},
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
	struct v4l2_subdev *sd_temp = sd;

	sensor_read(sd_temp, 0x0340, &frame_length);
	act_vts = frame_length << 8;
	sensor_read(sd_temp, 0x0341, &frame_length);
	act_vts |= frame_length;
	fps->fps = wsize->pclk / (wsize->hts * act_vts);
	sensor_dbg("fps = %d\n", fps->fps);

	return 0;
}

/*
 * Code for dealing with controls.
 * fill with different sensor module
 * different sensor module has different settings here
 * if not support the follow function , retrun -EINVAL
 */

static int sensor_g_exp(struct v4l2_subdev *sd, __s32 *value)
{
	struct sensor_info *info = to_state(sd);
	*value = info->exp;
	sensor_dbg("sensor_get_exposure = %d\n", info->exp);
	return 0;
}

static int sensor_s_exp(struct v4l2_subdev *sd, unsigned int exp_val)
{
	struct sensor_info *info = to_state(sd);
	int tmp_exp_val = exp_val / 16;

	sensor_dbg("exp_val:%d\n", exp_val);
	sensor_write(sd, 0x0202, (tmp_exp_val >> 8) & 0xFF);
	sensor_write(sd, 0x0203, (tmp_exp_val & 0xFF));
	info->exp = exp_val;

	return 0;
}

static int sensor_g_gain(struct v4l2_subdev *sd, __s32 *value)
{
	struct sensor_info *info = to_state(sd);
	*value = info->gain;
	sensor_dbg("sensor_get_gain = %d\n", info->gain);

	return 0;
}
unsigned char regValTable[13][7] = {
     { 0x00, 0x01, 0x15, 0x15,  0x01,  0x00,  0x64},    //|  X1        | 0.00    |
     { 0x00, 0x02, 0x15, 0x15,  0x01,  0x1b,  0x64},    //|  X1.43     | 3.09    |
     { 0x00, 0x03, 0x16, 0x16,  0x02,  0x00,  0x64},    //|  X2.01     | 6.05    |
     { 0x00, 0x04, 0x17, 0x17,  0x02,  0x37,  0x64},    //|  X2.87     | 9.17    |
     { 0x00, 0x05, 0x17, 0x17,  0x04,  0x02,  0x84},    //|  X4.03     | 12.11   |
     { 0x00, 0x06, 0x18, 0x18,  0x05,  0x32,  0x84},    //|  X5.79     | 15.25   |
     { 0x00, 0x07, 0x19, 0x19,  0x08,  0x05,  0x84},    //|  X8.09     | 18.16   |
     { 0x04, 0x97, 0x1a, 0x1a,  0x0b,  0x10,  0x84},    //|  X11.25    | 21.03   |
     { 0x08, 0x07, 0x1b, 0x1b,  0x10,  0x04,  0x84},    //|  X16.07    | 24.12   |
     { 0x0a, 0x4f, 0x1c, 0x1c,  0x16,  0x22,  0x88},    //|  X22.54    | 27.06   |
     { 0x0c, 0x07, 0x1d, 0x1d,  0x20,  0x06,  0x88},    //|  X32.10    | 30.13   |
     { 0x0d, 0x2f, 0x1e, 0x1e,  0x2d,  0x10,  0x88},    //|  X45.26    | 33.11   |
     { 0x0e, 0x07, 0x20, 0x20,  0x3f,  0x23,  0x72},	//|  X63.56    | 36.06   |
};

unsigned int gainLevelTable[14] = {
		64,
		91,
		128,
		183,
		257,
		370,
		517,
		720,
		1028,
		1442,
		2054,
		2896,
		4067,
		0xffffffff,
};

static int setSensorGain(struct v4l2_subdev *sd, int gain)
{
	int i;
	int total;
	unsigned int tol_dig_gain = 0;

	total = sizeof(gainLevelTable) / sizeof(unsigned int);
	for (i = 0; (total > 1) && (i < (total - 2)); i++) {
		if ((gainLevelTable[i] <= gain) && (gain < gainLevelTable[i+1]))
			break;
	}


    tol_dig_gain = gain * 1024 / gainLevelTable[i];


    sensor_write(sd, 0x0d04, regValTable[i][0]);
    sensor_write(sd, 0x0d05, regValTable[i][1]);
    sensor_write(sd, 0x0e36, regValTable[i][2]);
    sensor_write(sd, 0x0e39, regValTable[i][3]);
    sensor_write(sd, 0x04a8, regValTable[i][4]);
    sensor_write(sd, 0x04a9, regValTable[i][5]);
    sensor_write(sd, 0x0052, regValTable[i][6]);


    sensor_write(sd, 0x0474, (tol_dig_gain >> 8) & 0xff);
    sensor_write(sd, 0x0475, tol_dig_gain & 0xff);

	return 0;
}
static int sensor_s_gain(struct v4l2_subdev *sd, int gain_val)
{
	struct sensor_info *info = to_state(sd);

	if (gain_val == info->gain) {
		return 0;
	}

	sensor_dbg("gain_val:%d\n", gain_val);
	int actual_gain = (gain_val * 4);
	if (actual_gain > 4067) {
		actual_gain = 4067;
	}

	setSensorGain(sd, actual_gain);

	info->gain = gain_val;

	return 0;
}


static int sensor_s_exp_gain(struct v4l2_subdev *sd,
				 struct sensor_exp_gain *exp_gain)
{
	int exp_val, gain_val;
	struct sensor_info *info = to_state(sd);

	exp_val = exp_gain->exp_val;
	gain_val = exp_gain->gain_val;

	if (gain_val < (1 * 16)) {
		gain_val = 16;
	}

	if (exp_val > 0x3fff)
		exp_val = 0x3fff;

	sensor_s_exp(sd, exp_val);
	sensor_s_gain(sd, gain_val);

	info->exp = exp_val;
	info->gain = gain_val;
	return 0;
}

/*
 * Stuff that knows about the sensor.
 */
static int sensor_power(struct v4l2_subdev *sd, int on)
{
	switch (on) {
	case STBY_ON:
		sensor_dbg("STBY_ON!\n");
		cci_lock(sd);
		/* 硬件待机模式：PWDN低电平，XSHUTDOWN高电平 */
		vin_gpio_write(sd, PWDN, CSI_GPIO_LOW);
		vin_gpio_write(sd, RESET, CSI_GPIO_HIGH); // XSHUTDOWN高电平
		cci_unlock(sd);
		break;

	case STBY_OFF:
		sensor_dbg("STBY_OFF!\n");
		cci_lock(sd);
		vin_set_mclk_freq(sd, MCLK);
		vin_set_mclk(sd, ON);
		usleep_range(10000, 12000);
		/* 退出待机：PWDN高电平 */
		vin_gpio_write(sd, PWDN, CSI_GPIO_HIGH);
		usleep_range(10000, 12000);
		cci_unlock(sd);
		usleep_range(10000, 12000);
		break;

	case PWR_ON:
		sensor_dbg("PWR_ON!\n");
		cci_lock(sd);
		vin_gpio_set_status(sd, PWDN, 1);
		vin_gpio_set_status(sd, RESET, 1);
		vin_gpio_set_status(sd, POWER_EN, 1);

		/* 初始状态：PWDN低电平，XSHUTDOWN低电平 */
		vin_gpio_write(sd, PWDN, CSI_GPIO_LOW);
		vin_gpio_write(sd, RESET, CSI_GPIO_LOW); // XSHUTDOWN低电平
		usleep_range(1000, 1200);

		/* 先IOVDD，后AVDD */
		vin_set_pmu_channel(sd, IOVDD, ON);      // 1.8V先上电
		usleep_range(1000, 1200);

		vin_set_pmu_channel(sd, AVDD, ON);       // 2.8V后上电
		usleep_range(1000, 1200);

		/* 提供时钟 */
		vin_set_mclk(sd, ON);
		usleep_range(1000, 1200);
		vin_set_mclk_freq(sd, MCLK);
		usleep_range(1000, 1200);

		vin_gpio_write(sd, RESET, CSI_GPIO_HIGH); // XSHUTDOWN高电平
		usleep_range(1000, 1200);  // 等待XSHUTDOWN稳定

		/* 拉高PWDN进入正常工作模式 */
		vin_gpio_write(sd, PWDN, CSI_GPIO_HIGH);
		usleep_range(30000, 32000);

		cci_unlock(sd);
		break;

	case PWR_OFF:
		sensor_dbg("PWR_OFF!\n");
		cci_lock(sd);
		/* 先关闭PWDN进入待机 */
		vin_gpio_write(sd, PWDN, CSI_GPIO_LOW);
		usleep_range(1000, 1200);

		/* 然后拉低XSHUTDOWN */
		vin_gpio_write(sd, RESET, CSI_GPIO_LOW); // XSHUTDOWN低电平
		usleep_range(1000, 1200);

		/* 关闭时钟 */
		vin_set_mclk(sd, OFF);

		vin_set_pmu_channel(sd, AVDD, OFF);      // 2.8V先断电
		vin_set_pmu_channel(sd, IOVDD, OFF);     // 1.8V后断电

		usleep_range(10000, 12000);
		vin_gpio_write(sd, POWER_EN, CSI_GPIO_LOW);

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

	sensor_dbg("%s: val=%d\n", __func__);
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
	data_type rdval;
	int eRet;
	int times_out = 3;

	do {
		eRet = sensor_read(sd, ID_REG_HIGH, &rdval);
		sensor_print("eRet:%d, ID_VAL_HIGH:0x%x, times_out:%d\n", eRet, rdval, times_out);
		usleep_range(200000, 220000);
		times_out--;
	} while (eRet < 0  &&  times_out > 0);

	sensor_read(sd, ID_REG_HIGH, &rdval);
	sensor_print("ID_VAL_HIGH = %2x, Done!\n", rdval);

	if (rdval != ID_VAL_HIGH)
		return -ENODEV;

	sensor_read(sd, ID_REG_LOW, &rdval);
	sensor_print("ID_VAL_LOW = %2x, Done!\n", rdval);
	if (rdval != ID_VAL_LOW)
		return -ENODEV;

	sensor_print("Done!\n");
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
	info->low_speed    = 0;
	info->width        = 1920;
	info->height       = 1080;
	info->hflip        = 0;
	info->vflip        = 0;
	info->gain         = 0;
	info->exp          = 0;

	info->tpf.numerator      = 1;
	info->tpf.denominator    = 20;	/* 30fps */
	info->preview_first_flag = 1;
	return 0;
}

static long sensor_ioctl(struct v4l2_subdev *sd, unsigned int cmd, void *arg)
{
	int ret = 0;
	struct sensor_info *info = to_state(sd);

	switch (cmd) {
	case GET_CURRENT_WIN_CFG:
		if (info->current_wins != NULL) {
			memcpy(arg, info->current_wins,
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
	case VIDIOC_VIN_SENSOR_GET_FPS:
		ret = sensor_g_fps(sd, (struct sensor_fps *)arg);
		break;
	/* case VIDIOC_VIN_SENSOR_SET_FPS:
		ret = sensor_s_fps(sd, (struct sensor_fps *)arg);
		break; */
	case VIDIOC_VIN_SENSOR_CFG_REQ:
		sensor_cfg_req(sd, (struct sensor_config *)arg);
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
		.desc      = "Raw RGB Bayer",
		.mbus_code = MEDIA_BUS_FMT_SGRBG10_1X10, /* .mbus_code = MEDIA_BUS_FMT_SBGGR10_1X10, */
		.regs      = sensor_fmt_raw,
		.regs_size = ARRAY_SIZE(sensor_fmt_raw),
		.bpp       = 1
	},
};
#define N_FMTS ARRAY_SIZE(sensor_formats)

/*
 * Then there is the issue of window sizes.  Try to capture the info here.
 */

static struct sensor_win_size sensor_win_sizes[] = {

	{
		.width      = 1920,
		.height     = 1080,
		.hoffset    = 0,
		.voffset    = 0,
		.hts        = 2100,  //
		.vts        = 1200,
		.pclk       = 75600000,
		.mipi_bps   = 756 * 1000 * 1000,
		.fps_fixed  = 30,
		.bin_factor = 1,
		.intg_min   = 1 << 4,
		.intg_max   = 1200 << 4,
		.gain_min   = 1 << 4,
		.gain_max   = 110 << 4,
		.regs       = sensor_1080p30_regs,
		.regs_size  = ARRAY_SIZE(sensor_1080p30_regs),
		.set_size   = NULL,
		// .vipp_w     = 1920,
		// .vipp_h     = 1080,
		// .vipp_hoff  = 4,
		// .vipp_voff  = 4,
	},

	{
		.width      = 1920,
		.height     = 1080,
		.hoffset    = 0,
		.voffset    = 0,
		.hts        = 2100,  //
		.vts        = 1440,
		.pclk       = 75600000,
		.mipi_bps   = 756 * 1000 * 1000,
		.fps_fixed  = 25,
		.bin_factor = 1,
		.intg_min   = 1 << 4,
		.intg_max   = 1440 << 4,
		.gain_min   = 1 << 4,
		.gain_max   = 110 << 4,
		.regs       = sensor_1080p25_regs,
		.regs_size  = ARRAY_SIZE(sensor_1080p25_regs),
		.set_size   = NULL,
		// .vipp_w     = 1920,
		// .vipp_h     = 1080,
		// .vipp_hoff  = 4,
		// .vipp_voff  = 4,
	},

	{
		.width      = 1920,
		.height     = 1080,
		.hoffset    = 0,
		.voffset    = 0,
		.hts        = 2100,  //
		.vts        = 1800,
		.pclk       = 75600000,
		.mipi_bps   = 756 * 1000 * 1000,
		.fps_fixed  = 20,
		.bin_factor = 1,
		.intg_min   = 1 << 4,
		.intg_max   = 1800 << 4,
		.gain_min   = 1 << 4,
		.gain_max   = 110 << 4,
		.regs       = sensor_1080p20_regs,
		.regs_size  = ARRAY_SIZE(sensor_1080p20_regs),
		.set_size   = NULL,
		// .vipp_w     = 1920,
		// .vipp_h     = 1080,
		// .vipp_hoff  = 4,
		// .vipp_voff  = 4,
	},

	{
		.width      = 1920,
		.height     = 1080,
		.hoffset    = 0,
		.voffset    = 0,
		.hts        = 2100,  //
		.vts        = 2400,
		.pclk       = 75600000,
		.mipi_bps   = 756 * 1000 * 1000,
		.fps_fixed  = 15,
		.bin_factor = 1,
		.intg_min   = 1 << 4,
		.intg_max   = 1200 << 4,
		.gain_min   = 1 << 4,
		.gain_max   = 110 << 4,
		.regs       = sensor_1080p15_regs,
		.regs_size  = ARRAY_SIZE(sensor_1080p15_regs),
		.set_size   = NULL,
		// .vipp_w     = 1920,
		// .vipp_h     = 1080,
		// .vipp_hoff  = 4,
		// .vipp_voff  = 4,
	},

	{
		.width      = 1920,
		.height     = 1080,
		.hoffset    = 0,
		.voffset    = 0,
		.hts        = 2100,  //
		.vts        = 3600,
		.pclk       = 75600000,
		.mipi_bps   = 756 * 1000 * 1000,
		.fps_fixed  = 10,
		.bin_factor = 1,
		.intg_min   = 1 << 4,
		.intg_max   = 1200 << 4,
		.gain_min   = 1 << 4,
		.gain_max   = 110 << 4,
		.regs       = sensor_1080p10_regs,
		.regs_size  = ARRAY_SIZE(sensor_1080p10_regs),
		.set_size   = NULL,
		// .vipp_w     = 1920,
		// .vipp_h     = 1080,
		// .vipp_hoff  = 4,
		// .vipp_voff  = 4,
	},

};

#define N_WIN_SIZES (ARRAY_SIZE(sensor_win_sizes))

static int sensor_g_mbus_config(struct v4l2_subdev *sd,
				struct v4l2_mbus_config *cfg)
{
	/* struct sensor_info *info = to_state(sd); */

	cfg->type  = V4L2_MBUS_CSI2_DPHY;
#if LINUX_VERSION_CODE >= KERNEL_VERSION(6, 1, 0)
	cfg->bus.mipi_csi2.num_data_lanes = 0 | V4L2_MBUS_CSI2_1_LANE | V4L2_MBUS_CSI2_CHANNEL_0;
#else
	cfg->flags = 0 | V4L2_MBUS_CSI2_1_LANE | V4L2_MBUS_CSI2_CHANNEL_0;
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

static int sensor_queryctrl(struct v4l2_subdev *sd, struct v4l2_queryctrl *qc)
{
	/* Fill in min, max, step and default value for these controls. */
	/* see include/linux/videodev2.h for details */
	switch (qc->id) {
	case V4L2_CID_GAIN:
		return v4l2_ctrl_query_fill(qc, 1 * 16, 128 * 16 - 1, 1, 16);
	case V4L2_CID_EXPOSURE:
		return v4l2_ctrl_query_fill(qc, 1, 65536 * 16, 1, 1);
	}
	return -EINVAL;
}

static int sensor_s_ctrl(struct v4l2_ctrl *ctrl)
{
	struct v4l2_queryctrl qc;
	int ret;

	struct sensor_info *info =
			container_of(ctrl->handler, struct sensor_info, handler);
	struct v4l2_subdev *sd = &info->sd;

	qc.id = ctrl->id;
	ret = sensor_queryctrl(sd, &qc);
	if (ret < 0)
		return ret;

	if (ctrl->val < qc.minimum || ctrl->val > qc.maximum)
		return -ERANGE;

	switch (ctrl->id) {
	case V4L2_CID_GAIN:
		return sensor_s_gain(sd, ctrl->val);
	case V4L2_CID_EXPOSURE:
		return sensor_s_exp(sd, ctrl->val);
	}
	return -EINVAL;
}

static int sensor_reg_init(struct sensor_info *info)
{
	int ret;
	struct v4l2_subdev *sd = &info->sd;
	struct sensor_format_struct *sensor_fmt = info->fmt;
	struct sensor_win_size *wsize = info->current_wins;

	ret = sensor_write_array(sd, sensor_default_regs,
				 ARRAY_SIZE(sensor_default_regs));
	if (ret < 0) {
		sensor_err("write sensor_default_regs error\n");
		return ret;
	}

	sensor_write_array(sd, sensor_fmt->regs, sensor_fmt->regs_size);

	if (wsize->regs)
		sensor_write_array(sd, wsize->regs, wsize->regs_size);

	if (wsize->set_size)
		wsize->set_size(sd);

	info->width = wsize->width;
	info->height = wsize->height;

	sensor_dbg("s_fmt set width = %d, height = %d\n", wsize->width,
			 wsize->height);

	return 0;
}

static int sensor_s_stream(struct v4l2_subdev *sd, int enable)
{
	struct sensor_info *info = to_state(sd);

	sensor_dbg("%s on = %d, %d*%d fps: %d code: %x\n", __func__, enable,
			 info->current_wins->width, info->current_wins->height,
			 info->current_wins->fps_fixed, info->fmt->mbus_code);

	if (!enable)
		return 0;

	return sensor_reg_init(info);
}

/* ----------------------------------------------------------------------- */
static const struct v4l2_ctrl_ops sensor_ctrl_ops = {
	.g_volatile_ctrl = sensor_g_ctrl,
	.s_ctrl = sensor_s_ctrl,
	/* .queryctrl = sensor_queryctrl, */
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
static struct cci_driver cci_drv[] = {
	{
		.name = SENSOR_NAME,
		.addr_width = CCI_BITS_16,
		.data_width = CCI_BITS_8,
	}, {
		.name = SENSOR_NAME_2,
		.addr_width = CCI_BITS_16,
		.data_width = CCI_BITS_8,
	}
};

static int sensor_init_controls(struct v4l2_subdev *sd, const struct v4l2_ctrl_ops *ops)
{
	struct sensor_info *info = to_state(sd);
	struct v4l2_ctrl_handler *handler = &info->handler;
	struct v4l2_ctrl *ctrl;
	int ret = 0;

	v4l2_ctrl_handler_init(handler, 2);

	ctrl = v4l2_ctrl_new_std(handler, ops, V4L2_CID_GAIN, 1 * 1600,
				  256 * 1600, 1, 1 * 1600);

	if (ctrl != NULL)
		ctrl->flags |= V4L2_CTRL_FLAG_VOLATILE;

	ctrl = v4l2_ctrl_new_std(handler, ops, V4L2_CID_EXPOSURE, 1,
				  65536 * 16, 1, 1);
	if (ctrl != NULL)
		ctrl->flags |= V4L2_CTRL_FLAG_VOLATILE;

	if (handler->error) {
		ret = handler->error;
		v4l2_ctrl_handler_free(handler);
	}

	sd->ctrl_handler = handler;

	return ret;
}
static int sensor_dev_id;

#if LINUX_VERSION_CODE >= KERNEL_VERSION(6, 6, 0)
static int sensor_probe(struct i2c_client *client)
#else
static int sensor_probe(struct i2c_client *client,
			const struct i2c_device_id *id)
#endif
{
	struct v4l2_subdev *sd;
	struct sensor_info *info;
	int i;

	info = kzalloc(sizeof(*info), GFP_KERNEL);
	if (info == NULL)
		return -ENOMEM;
	sd = &info->sd;

	if (client) {
		for (i = 0; i < SENSOR_NUM; i++) {
			if (!strcmp(cci_drv[i].name, client->name))
				break;
		}
		cci_dev_probe_helper(sd, client, &sensor_ops, &cci_drv[i]);
	} else {
		cci_dev_probe_helper(sd, client, &sensor_ops, &cci_drv[sensor_dev_id++]);
	}

	sensor_init_controls(sd, &sensor_ctrl_ops);

	mutex_init(&info->lock);

	info->fmt = &sensor_formats[0];
	info->fmt_pt = &sensor_formats[0];
	info->win_pt = &sensor_win_sizes[0];
	info->fmt_num = N_FMTS;
	info->win_size_num = N_WIN_SIZES;
	info->sensor_field = V4L2_FIELD_NONE;
	/* use CMB_PHYA_OFFSET2  also ok */
	info->combo_mode = CMB_TERMINAL_RES | CMB_PHYA_OFFSET3 | MIPI_NORMAL_MODE;
	/* info->combo_mode = CMB_PHYA_OFFSET2 | MIPI_NORMAL_MODE; */
	info->stream_seq = MIPI_BEFORE_SENSOR;
	info->af_first_flag = 1;
	info->exp = 0;
	info->gain = 0;

	return 0;
}

#if LINUX_VERSION_CODE < KERNEL_VERSION(6, 1, 0)
static int sensor_remove(struct i2c_client *client)
#else
static void sensor_remove(struct i2c_client *client)
#endif
{
	struct v4l2_subdev *sd;
	int i;

	if (client) {
		for (i = 0; i < SENSOR_NUM; i++) {
			if (!strcmp(cci_drv[i].name, client->name))
				break;
		}
		sd = cci_dev_remove_helper(client, &cci_drv[i]);
	} else {
		sd = cci_dev_remove_helper(client, &cci_drv[sensor_dev_id++]);
	}

	kfree(to_state(sd));
#if LINUX_VERSION_CODE < KERNEL_VERSION(6, 1, 0)
	return 0;
#endif
}

static const struct i2c_device_id sensor_id[] = {
	{SENSOR_NAME, 0},
	{}
};

static const struct i2c_device_id sensor_id_2[] = {
	{SENSOR_NAME_2, 0},
	{}
};

MODULE_DEVICE_TABLE(i2c, sensor_id);
MODULE_DEVICE_TABLE(i2c, sensor_id_2);

static struct i2c_driver sensor_driver[] = {
	{
		.driver = {
			   .owner = THIS_MODULE,
			   .name = SENSOR_NAME,
			   },
		.probe = sensor_probe,
		.remove = sensor_remove,
		.id_table = sensor_id,
	}, {
		.driver = {
			   .owner = THIS_MODULE,
			   .name = SENSOR_NAME_2,
			   },
		.probe = sensor_probe,
		.remove = sensor_remove,
		.id_table = sensor_id_2,
	},
};
static __init int init_sensor(void)
{
	int i, ret = 0;

	sensor_dev_id = 0;

	for (i = 0; i < SENSOR_NUM; i++)
		ret = cci_dev_init_helper(&sensor_driver[i]);

	return ret;
}

static __exit void exit_sensor(void)
{
	int i;

	sensor_dev_id = 0;

	for (i = 0; i < SENSOR_NUM; i++)
		cci_dev_exit_helper(&sensor_driver[i]);
}

VIN_INIT_DRIVERS(init_sensor);
module_exit(exit_sensor);
