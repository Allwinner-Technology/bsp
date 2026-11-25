/* SPDX-License-Identifier: GPL-2.0-only
 * Copyright (C) 2020-2026 Allwinner Technology Co., Ltd.
 */
/*
 * A V4L2 driver for sc2337p Raw cameras.
 */

#include "../../utility/vin_log.h"
#include "../../utility/config.h"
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
MODULE_DESCRIPTION("A low-level driver for sc2337p sensors");
MODULE_LICENSE("GPL");
MODULE_VERSION("1.0.0");

#if IS_ENABLED(CONFIG_SENSOR_SC2337P_24M_MCLK)
#define MCLK              (24 * 1000 * 1000)
#else
#define CONFIG_SENSOR_SC2337P_27M_MCLK
#define MCLK              (27 * 1000 * 1000)
#endif


#define V4L2_IDENT_SENSOR 0xcb3a
#define V4L2_IDENT_SENSOR_2 0x9b3a

/*
 * Our nominal (default) frame rate.
 */

#define SENSOR_FRAME_RATE 20

/*
 * The sc2337p i2c address
 */
#define I2C_ADDR 0x60

#define SENSOR_NUM 0x2
#define SENSOR_NAME "sc2337p_mipi"
#define SENSOR_NAME_2 "sc2337p_mipi_2"

// #define PWDN_RESET_IOHOLD

static int one_frame_flag;

#if IS_ENABLED(CONFIG_SENSOR_SC2337P_STREAMON_TOGETHER)
struct v4l2_subdev *sd_master;
struct v4l2_subdev *sd_slave;
#endif

#if IS_ENABLED(CONFIG_SENSOR_SC2337P_SYNCHR_OUTPUT)
static int sc2337p_synchr_max_exp_line;

typedef enum sensor_output_mode {
	MASTER = 0,
	SLAVE = 1
} sensor_output_mode;
struct sc2337p_master_salve_register {
	sensor_output_mode sensor_mode;
	char sensor_name[16];
};
struct sc2337p_master_salve_vts_group {
	sensor_output_mode sensor_mode;
	unsigned int fps_15;
	unsigned int fps_14;
};

struct sc2337p_master_salve_register sc2337p_output_register[2] = {
	{MASTER, SENSOR_NAME},
	{SLAVE, SENSOR_NAME_2},
};
#endif

static struct regval_list sensor_default_regs[] = {
};

static struct regval_list sensor_1080p_15fps_regs[] = {
	{0x0103, 0x01},
	{0x0100, 0x00},
	{0x36e9, 0x80},
	{0x37f9, 0x80},
	{0x3018, 0x12},
	{0x3019, 0x0e},
	{0x301f, 0x10},

	{0x3028, 0x07},

	{0x3106, 0x05},

	{0x320e, 0x08},//2250
	{0x320f, 0xCA},
	{0x3248, 0x04},
	{0x3249, 0x0b},
	{0x3253, 0x08},
	{0x3301, 0x09},
	{0x3302, 0xff},
	{0x3303, 0x10},
	{0x3306, 0x80},
	{0x3307, 0x02},
	{0x3309, 0xc8},
	{0x330a, 0x01},
	{0x330b, 0x30},
	{0x330c, 0x16},
	{0x330d, 0xff},
	{0x3318, 0x02},
	{0x331f, 0xb9},
	{0x3321, 0x0a},
	{0x3327, 0x0e},
	{0x332b, 0x12},
	{0x3333, 0x10},
	{0x3334, 0x40},
	{0x335e, 0x06},
	{0x335f, 0x0a},
	{0x3364, 0x1f},
	{0x337c, 0x02},
	{0x337d, 0x0e},
	{0x3390, 0x09},
	{0x3391, 0x0f},
	{0x3392, 0x1f},
	{0x3393, 0x20},
	{0x3394, 0x20},
	{0x3395, 0xe0},
	{0x33a2, 0x04},
	{0x33b1, 0x80},
	{0x33b2, 0x68},
	{0x33b3, 0x42},
	{0x33f9, 0x90},
	{0x33fb, 0xd0},
	{0x33fc, 0x0f},
	{0x33fd, 0x1f},
	{0x349f, 0x03},
	{0x34a6, 0x0f},
	{0x34a7, 0x1f},
	{0x34a8, 0x42},
	{0x34a9, 0x18},
	{0x34aa, 0x01},
	{0x34ab, 0x43},
	{0x34ac, 0x01},
	{0x34ad, 0x80},
	{0x3630, 0xf4},
	{0x3632, 0x44},
	{0x3633, 0x22},
	{0x3639, 0xf4},
	{0x363c, 0x47},

	{0x4800, 0x64},

	{0x3250, 0xff}, //first frame adjust

	{0x3650, 0x33},
	{0x3651, 0x7f},

	{0x3670, 0x09},
	{0x3674, 0xf4},
	{0x3675, 0xfb},
	{0x3676, 0xed},
	{0x367c, 0x09},
	{0x367d, 0x0f},
	{0x3690, 0x22},
	{0x3691, 0x22},
	{0x3692, 0x22},
	{0x3698, 0x89},
	{0x3699, 0x96},
	{0x369a, 0xd0},
	{0x369b, 0xd0},
	{0x369c, 0x09},
	{0x369d, 0x0f},
	{0x36a2, 0x09},
	{0x36a3, 0x0f},
	{0x36a4, 0x1f},
	{0x36d0, 0x01},
	{0x36ec, 0x0c},
	{0x3722, 0xc1},
	{0x3724, 0x41},
	{0x3725, 0xc1},
	{0x3728, 0x20},
	{0x3900, 0x0d},
	{0x3905, 0x98},
	{0x3919, 0x04},
	{0x391b, 0x81},
	{0x391c, 0x10},
	{0x3933, 0x81},
	{0x3934, 0xd0},
	{0x3940, 0x75},
	{0x3941, 0x00},
	{0x3942, 0x01},
	{0x3943, 0xd1},
	{0x3952, 0x02},
	{0x3953, 0x0f},

	//{0x3e01, 0x45},
	//{0x3e02, 0xf0},
	{0x3e01, 0x32},
	{0x3e02, 0x50},

	{0x3e08, 0x1f},
	{0x3e1b, 0x14},
	{0x4509, 0x38},

	{0x4819, 0x09},
	{0x481b, 0x05},
	{0x481d, 0x14},
	{0x481f, 0x04},
	{0x4821, 0x0a},
	{0x4823, 0x05},
	{0x4825, 0x04},
	{0x4827, 0x05},
	{0x4829, 0x08},

	{0x5799, 0x06},
	{0x5ae0, 0xfe},
	{0x5ae1, 0x40},
	{0x5ae2, 0x30},
	{0x5ae3, 0x28},
	{0x5ae4, 0x20},
	{0x5ae5, 0x30},
	{0x5ae6, 0x28},
	{0x5ae7, 0x20},
	{0x5ae8, 0x3c},
	{0x5ae9, 0x30},
	{0x5aea, 0x28},
	{0x5aeb, 0x3c},
	{0x5aec, 0x30},
	{0x5aed, 0x28},
	{0x5aee, 0xfe},
	{0x5aef, 0x40},
	{0x5af4, 0x30},
	{0x5af5, 0x28},
	{0x5af6, 0x20},
	{0x5af7, 0x30},
	{0x5af8, 0x28},
	{0x5af9, 0x20},
	{0x5afa, 0x3c},
	{0x5afb, 0x30},
	{0x5afc, 0x28},
	{0x5afd, 0x3c},
	{0x5afe, 0x30},
	{0x5aff, 0x28},
	{0x36e9, 0x20},
	{0x37f9, 0x27},
	{0x3021, 0x86},
#ifndef CONFIG_SENSOR_SC2337P_SYNCHR_OUTPUT
	{0x0100, 0x01},
#endif
};

static struct regval_list sensor_1080p_20fps_regs[] = {
	{0x0103, 0x01},
	{0x0100, 0x00},
	{0x36e9, 0x80},
	{0x37f9, 0x80},
	{0x3018, 0x12},
	{0x3019, 0x0e},
	{0x301f, 0x10},

	{0x3028, 0x07},

	{0x3106, 0x05},

	{0x320e, 0x06},//2250
	{0x320f, 0x98},
	{0x3248, 0x04},
	{0x3249, 0x0b},
	{0x3253, 0x08},
	{0x3301, 0x09},
	{0x3302, 0xff},
	{0x3303, 0x10},
	{0x3306, 0x80},
	{0x3307, 0x02},
	{0x3309, 0xc8},
	{0x330a, 0x01},
	{0x330b, 0x30},
	{0x330c, 0x16},
	{0x330d, 0xff},
	{0x3318, 0x02},
	{0x331f, 0xb9},
	{0x3321, 0x0a},
	{0x3327, 0x0e},
	{0x332b, 0x12},
	{0x3333, 0x10},
	{0x3334, 0x40},
	{0x335e, 0x06},
	{0x335f, 0x0a},
	{0x3364, 0x1f},
	{0x337c, 0x02},
	{0x337d, 0x0e},
	{0x3390, 0x09},
	{0x3391, 0x0f},
	{0x3392, 0x1f},
	{0x3393, 0x20},
	{0x3394, 0x20},
	{0x3395, 0xe0},
	{0x33a2, 0x04},
	{0x33b1, 0x80},
	{0x33b2, 0x68},
	{0x33b3, 0x42},
	{0x33f9, 0x90},
	{0x33fb, 0xd0},
	{0x33fc, 0x0f},
	{0x33fd, 0x1f},
	{0x349f, 0x03},
	{0x34a6, 0x0f},
	{0x34a7, 0x1f},
	{0x34a8, 0x42},
	{0x34a9, 0x18},
	{0x34aa, 0x01},
	{0x34ab, 0x43},
	{0x34ac, 0x01},
	{0x34ad, 0x80},
	{0x3630, 0xf4},
	{0x3632, 0x44},
	{0x3633, 0x22},
	{0x3639, 0xf4},
	{0x363c, 0x47},

	{0x4800, 0x64},

	{0x3250, 0xff}, //first frame adjust

	{0x3650, 0x33},
	{0x3651, 0x7f},

	{0x3670, 0x09},
	{0x3674, 0xf4},
	{0x3675, 0xfb},
	{0x3676, 0xed},
	{0x367c, 0x09},
	{0x367d, 0x0f},
	{0x3690, 0x22},
	{0x3691, 0x22},
	{0x3692, 0x22},
	{0x3698, 0x89},
	{0x3699, 0x96},
	{0x369a, 0xd0},
	{0x369b, 0xd0},
	{0x369c, 0x09},
	{0x369d, 0x0f},
	{0x36a2, 0x09},
	{0x36a3, 0x0f},
	{0x36a4, 0x1f},
	{0x36d0, 0x01},
	{0x36ec, 0x0c},
	{0x3722, 0xc1},
	{0x3724, 0x41},
	{0x3725, 0xc1},
	{0x3728, 0x20},
	{0x3900, 0x0d},
	{0x3905, 0x98},
	{0x3919, 0x04},
	{0x391b, 0x81},
	{0x391c, 0x10},
	{0x3933, 0x81},
	{0x3934, 0xd0},
	{0x3940, 0x75},
	{0x3941, 0x00},
	{0x3942, 0x01},
	{0x3943, 0xd1},
	{0x3952, 0x02},
	{0x3953, 0x0f},

	//{0x3e01, 0x45},
	//{0x3e02, 0xf0},
	{0x3e01, 0x32},
	{0x3e02, 0x50},

	{0x3e08, 0x1f},
	{0x3e1b, 0x14},
	{0x4509, 0x38},

	{0x4819, 0x09},
	{0x481b, 0x05},
	{0x481d, 0x14},
	{0x481f, 0x04},
	{0x4821, 0x0a},
	{0x4823, 0x05},
	{0x4825, 0x04},
	{0x4827, 0x05},
	{0x4829, 0x08},

	{0x5799, 0x06},
	{0x5ae0, 0xfe},
	{0x5ae1, 0x40},
	{0x5ae2, 0x30},
	{0x5ae3, 0x28},
	{0x5ae4, 0x20},
	{0x5ae5, 0x30},
	{0x5ae6, 0x28},
	{0x5ae7, 0x20},
	{0x5ae8, 0x3c},
	{0x5ae9, 0x30},
	{0x5aea, 0x28},
	{0x5aeb, 0x3c},
	{0x5aec, 0x30},
	{0x5aed, 0x28},
	{0x5aee, 0xfe},
	{0x5aef, 0x40},
	{0x5af4, 0x30},
	{0x5af5, 0x28},
	{0x5af6, 0x20},
	{0x5af7, 0x30},
	{0x5af8, 0x28},
	{0x5af9, 0x20},
	{0x5afa, 0x3c},
	{0x5afb, 0x30},
	{0x5afc, 0x28},
	{0x5afd, 0x3c},
	{0x5afe, 0x30},
	{0x5aff, 0x28},
	{0x36e9, 0x20},
	{0x37f9, 0x27},
	{0x3021, 0x86},
#ifndef CONFIG_SENSOR_SC2337P_SYNCHR_OUTPUT
	{0x0100, 0x01},
#endif
};

static struct regval_list sensor_1080p_25fps_regs[] = {
	{0x0103, 0x01},
	{0x0100, 0x00},
	{0x36e9, 0x80},
	{0x37f9, 0x80},
	{0x3018, 0x12},
	{0x3019, 0x0e},
	{0x301f, 0x10},

	{0x3028, 0x07},

	{0x3106, 0x05},

	{0x320e, 0x05},//2250
	{0x320f, 0x46},
	{0x3248, 0x04},
	{0x3249, 0x0b},
	{0x3253, 0x08},
	{0x3301, 0x09},
	{0x3302, 0xff},
	{0x3303, 0x10},
	{0x3306, 0x80},
	{0x3307, 0x02},
	{0x3309, 0xc8},
	{0x330a, 0x01},
	{0x330b, 0x30},
	{0x330c, 0x16},
	{0x330d, 0xff},
	{0x3318, 0x02},
	{0x331f, 0xb9},
	{0x3321, 0x0a},
	{0x3327, 0x0e},
	{0x332b, 0x12},
	{0x3333, 0x10},
	{0x3334, 0x40},
	{0x335e, 0x06},
	{0x335f, 0x0a},
	{0x3364, 0x1f},
	{0x337c, 0x02},
	{0x337d, 0x0e},
	{0x3390, 0x09},
	{0x3391, 0x0f},
	{0x3392, 0x1f},
	{0x3393, 0x20},
	{0x3394, 0x20},
	{0x3395, 0xe0},
	{0x33a2, 0x04},
	{0x33b1, 0x80},
	{0x33b2, 0x68},
	{0x33b3, 0x42},
	{0x33f9, 0x90},
	{0x33fb, 0xd0},
	{0x33fc, 0x0f},
	{0x33fd, 0x1f},
	{0x349f, 0x03},
	{0x34a6, 0x0f},
	{0x34a7, 0x1f},
	{0x34a8, 0x42},
	{0x34a9, 0x18},
	{0x34aa, 0x01},
	{0x34ab, 0x43},
	{0x34ac, 0x01},
	{0x34ad, 0x80},
	{0x3630, 0xf4},
	{0x3632, 0x44},
	{0x3633, 0x22},
	{0x3639, 0xf4},
	{0x363c, 0x47},

	{0x4800, 0x64},

	{0x3250, 0xff}, //first frame adjust

	{0x3650, 0x33},
	{0x3651, 0x7f},

	{0x3670, 0x09},
	{0x3674, 0xf4},
	{0x3675, 0xfb},
	{0x3676, 0xed},
	{0x367c, 0x09},
	{0x367d, 0x0f},
	{0x3690, 0x22},
	{0x3691, 0x22},
	{0x3692, 0x22},
	{0x3698, 0x89},
	{0x3699, 0x96},
	{0x369a, 0xd0},
	{0x369b, 0xd0},
	{0x369c, 0x09},
	{0x369d, 0x0f},
	{0x36a2, 0x09},
	{0x36a3, 0x0f},
	{0x36a4, 0x1f},
	{0x36d0, 0x01},
	{0x36ec, 0x0c},
	{0x3722, 0xc1},
	{0x3724, 0x41},
	{0x3725, 0xc1},
	{0x3728, 0x20},
	{0x3900, 0x0d},
	{0x3905, 0x98},
	{0x3919, 0x04},
	{0x391b, 0x81},
	{0x391c, 0x10},
	{0x3933, 0x81},
	{0x3934, 0xd0},
	{0x3940, 0x75},
	{0x3941, 0x00},
	{0x3942, 0x01},
	{0x3943, 0xd1},
	{0x3952, 0x02},
	{0x3953, 0x0f},

	//{0x3e01, 0x45},
	//{0x3e02, 0xf0},
	{0x3e01, 0x32},
	{0x3e02, 0x50},

	{0x3e08, 0x1f},
	{0x3e1b, 0x14},
	{0x4509, 0x38},

	{0x4819, 0x09},
	{0x481b, 0x05},
	{0x481d, 0x14},
	{0x481f, 0x04},
	{0x4821, 0x0a},
	{0x4823, 0x05},
	{0x4825, 0x04},
	{0x4827, 0x05},
	{0x4829, 0x08},

	{0x5799, 0x06},
	{0x5ae0, 0xfe},
	{0x5ae1, 0x40},
	{0x5ae2, 0x30},
	{0x5ae3, 0x28},
	{0x5ae4, 0x20},
	{0x5ae5, 0x30},
	{0x5ae6, 0x28},
	{0x5ae7, 0x20},
	{0x5ae8, 0x3c},
	{0x5ae9, 0x30},
	{0x5aea, 0x28},
	{0x5aeb, 0x3c},
	{0x5aec, 0x30},
	{0x5aed, 0x28},
	{0x5aee, 0xfe},
	{0x5aef, 0x40},
	{0x5af4, 0x30},
	{0x5af5, 0x28},
	{0x5af6, 0x20},
	{0x5af7, 0x30},
	{0x5af8, 0x28},
	{0x5af9, 0x20},
	{0x5afa, 0x3c},
	{0x5afb, 0x30},
	{0x5afc, 0x28},
	{0x5afd, 0x3c},
	{0x5afe, 0x30},
	{0x5aff, 0x28},
	{0x36e9, 0x20},
	{0x37f9, 0x27},
	{0x3021, 0x86},
#ifndef CONFIG_SENSOR_SC2337P_SYNCHR_OUTPUT
	{0x0100, 0x01},
#endif
};

static struct regval_list sensor_1080p_30fps_24M_regs[] = {
	{0x0103, 0x01},
	{0x0100, 0x00},
	{0x36e9, 0x80},
	{0x37f9, 0x80},
	{0x3018, 0x12},
	{0x3019, 0x0e},
	{0x301f, 0x35},

	{0x3106, 0x05},

	{0x320e, 0x04},//1125
	{0x320f, 0x65},

	{0x3248, 0x04},
	{0x3249, 0x0b},
	{0x3253, 0x08},
	{0x3301, 0x09},
	{0x3302, 0xff},
	{0x3303, 0x10},
	{0x3306, 0x80},
	{0x3307, 0x02},
	{0x3309, 0xc8},
	{0x330a, 0x01},
	{0x330b, 0x30},
	{0x330c, 0x16},
	{0x330d, 0xff},
	{0x3318, 0x02},
	{0x331f, 0xb9},
	{0x3321, 0x0a},
	{0x3327, 0x0e},
	{0x332b, 0x12},
	{0x3333, 0x10},
	{0x3334, 0x40},
	{0x335e, 0x06},
	{0x335f, 0x0a},
	{0x3364, 0x1f},
	{0x337c, 0x02},
	{0x337d, 0x0e},
	{0x3390, 0x09},
	{0x3391, 0x0f},
	{0x3392, 0x1f},
	{0x3393, 0x20},
	{0x3394, 0x20},
	{0x3395, 0xe0},
	{0x33a2, 0x04},
	{0x33b1, 0x80},
	{0x33b2, 0x68},
	{0x33b3, 0x42},
	{0x33f9, 0x90},
	{0x33fb, 0xd0},
	{0x33fc, 0x0f},
	{0x33fd, 0x1f},
	{0x349f, 0x03},
	{0x34a6, 0x0f},
	{0x34a7, 0x1f},
	{0x34a8, 0x42},
	{0x34a9, 0x18},
	{0x34aa, 0x01},
	{0x34ab, 0x43},
	{0x34ac, 0x01},
	{0x34ad, 0x80},
	{0x3630, 0xf4},
	{0x3632, 0x44},
	{0x3633, 0x22},
	{0x3639, 0xf4},
	{0x363c, 0x47},
	{0x3670, 0x09},
	{0x3674, 0xf4},
	{0x3675, 0xfb},
	{0x3676, 0xed},
	{0x367c, 0x09},
	{0x367d, 0x0f},
	{0x3690, 0x22},
	{0x3691, 0x22},
	{0x3692, 0x22},
	{0x3698, 0x89},
	{0x3699, 0x96},
	{0x369a, 0xd0},
	{0x369b, 0xd0},
	{0x369c, 0x09},
	{0x369d, 0x0f},
	{0x36a2, 0x09},
	{0x36a3, 0x0f},
	{0x36a4, 0x1f},
	{0x36d0, 0x01},
	{0x36ea, 0x4b},
	{0x36eb, 0x0c},
	{0x36ec, 0x0c},
	{0x36ed, 0x28},
	{0x3722, 0xc1},
	{0x3724, 0x41},
	{0x3725, 0xc1},
	{0x3728, 0x20},
	{0x37fa, 0xe1},
	{0x37fb, 0x32},
	{0x37fc, 0x11},
	{0x37fd, 0x07},
	{0x3900, 0x0d},
	{0x3905, 0x98},
	{0x3919, 0x04},
	{0x391b, 0x81},
	{0x391c, 0x10},
	{0x3933, 0x81},
	{0x3934, 0xd0},
	{0x3940, 0x75},
	{0x3941, 0x00},
	{0x3942, 0x01},
	{0x3943, 0xd1},
	{0x3952, 0x02},
	{0x3953, 0x0f},
	{0x3e01, 0x45},
	{0x3e02, 0xf0},
	{0x3e08, 0x1f},
	{0x3e1b, 0x14},
	{0x4509, 0x38},
	{0x4819, 0x09},
	{0x481b, 0x05},
	{0x481d, 0x14},
	{0x481f, 0x04},
	{0x4821, 0x0a},
	{0x4823, 0x05},
	{0x4825, 0x04},
	{0x4827, 0x05},
	{0x4829, 0x08},
	{0x5799, 0x06},
	{0x5ae0, 0xfe},
	{0x5ae1, 0x40},
	{0x5ae2, 0x30},
	{0x5ae3, 0x28},
	{0x5ae4, 0x20},
	{0x5ae5, 0x30},
	{0x5ae6, 0x28},
	{0x5ae7, 0x20},
	{0x5ae8, 0x3c},
	{0x5ae9, 0x30},
	{0x5aea, 0x28},
	{0x5aeb, 0x3c},
	{0x5aec, 0x30},
	{0x5aed, 0x28},
	{0x5aee, 0xfe},
	{0x5aef, 0x40},
	{0x5af4, 0x30},
	{0x5af5, 0x28},
	{0x5af6, 0x20},
	{0x5af7, 0x30},
	{0x5af8, 0x28},
	{0x5af9, 0x20},
	{0x5afa, 0x3c},
	{0x5afb, 0x30},
	{0x5afc, 0x28},
	{0x5afd, 0x3c},
	{0x5afe, 0x30},
	{0x5aff, 0x28},
	{0x36e9, 0x51},
	{0x37f9, 0x51},
#ifndef CONFIG_SENSOR_SC2337P_SYNCHR_OUTPUT
	{0x0100, 0x01},
#endif
};

static struct regval_list sensor_1080p_25fps_24M_regs[] = {
	{0x0103, 0x01},
	{0x0100, 0x00},
	{0x36e9, 0x80},
	{0x37f9, 0x80},
	{0x3018, 0x12},
	{0x3019, 0x0e},
	{0x301f, 0x35},

	{0x3106, 0x05},

	{0x320e, 0x05},//1125
	{0x320f, 0x46},

	{0x3248, 0x04},
	{0x3249, 0x0b},
	{0x3253, 0x08},
	{0x3301, 0x09},
	{0x3302, 0xff},
	{0x3303, 0x10},
	{0x3306, 0x80},
	{0x3307, 0x02},
	{0x3309, 0xc8},
	{0x330a, 0x01},
	{0x330b, 0x30},
	{0x330c, 0x16},
	{0x330d, 0xff},
	{0x3318, 0x02},
	{0x331f, 0xb9},
	{0x3321, 0x0a},
	{0x3327, 0x0e},
	{0x332b, 0x12},
	{0x3333, 0x10},
	{0x3334, 0x40},
	{0x335e, 0x06},
	{0x335f, 0x0a},
	{0x3364, 0x1f},
	{0x337c, 0x02},
	{0x337d, 0x0e},
	{0x3390, 0x09},
	{0x3391, 0x0f},
	{0x3392, 0x1f},
	{0x3393, 0x20},
	{0x3394, 0x20},
	{0x3395, 0xe0},
	{0x33a2, 0x04},
	{0x33b1, 0x80},
	{0x33b2, 0x68},
	{0x33b3, 0x42},
	{0x33f9, 0x90},
	{0x33fb, 0xd0},
	{0x33fc, 0x0f},
	{0x33fd, 0x1f},
	{0x349f, 0x03},
	{0x34a6, 0x0f},
	{0x34a7, 0x1f},
	{0x34a8, 0x42},
	{0x34a9, 0x18},
	{0x34aa, 0x01},
	{0x34ab, 0x43},
	{0x34ac, 0x01},
	{0x34ad, 0x80},
	{0x3630, 0xf4},
	{0x3632, 0x44},
	{0x3633, 0x22},
	{0x3639, 0xf4},
	{0x363c, 0x47},
	{0x3670, 0x09},
	{0x3674, 0xf4},
	{0x3675, 0xfb},
	{0x3676, 0xed},
	{0x367c, 0x09},
	{0x367d, 0x0f},
	{0x3690, 0x22},
	{0x3691, 0x22},
	{0x3692, 0x22},
	{0x3698, 0x89},
	{0x3699, 0x96},
	{0x369a, 0xd0},
	{0x369b, 0xd0},
	{0x369c, 0x09},
	{0x369d, 0x0f},
	{0x36a2, 0x09},
	{0x36a3, 0x0f},
	{0x36a4, 0x1f},
	{0x36d0, 0x01},
	{0x36ea, 0x4b},
	{0x36eb, 0x0c},
	{0x36ec, 0x0c},
	{0x36ed, 0x28},
	{0x3722, 0xc1},
	{0x3724, 0x41},
	{0x3725, 0xc1},
	{0x3728, 0x20},
	{0x37fa, 0xe1},
	{0x37fb, 0x32},
	{0x37fc, 0x11},
	{0x37fd, 0x07},
	{0x3900, 0x0d},
	{0x3905, 0x98},
	{0x3919, 0x04},
	{0x391b, 0x81},
	{0x391c, 0x10},
	{0x3933, 0x81},
	{0x3934, 0xd0},
	{0x3940, 0x75},
	{0x3941, 0x00},
	{0x3942, 0x01},
	{0x3943, 0xd1},
	{0x3952, 0x02},
	{0x3953, 0x0f},
	{0x3e01, 0x45},
	{0x3e02, 0xf0},
	{0x3e08, 0x1f},
	{0x3e1b, 0x14},
	{0x4509, 0x38},
	{0x4819, 0x09},
	{0x481b, 0x05},
	{0x481d, 0x14},
	{0x481f, 0x04},
	{0x4821, 0x0a},
	{0x4823, 0x05},
	{0x4825, 0x04},
	{0x4827, 0x05},
	{0x4829, 0x08},
	{0x5799, 0x06},
	{0x5ae0, 0xfe},
	{0x5ae1, 0x40},
	{0x5ae2, 0x30},
	{0x5ae3, 0x28},
	{0x5ae4, 0x20},
	{0x5ae5, 0x30},
	{0x5ae6, 0x28},
	{0x5ae7, 0x20},
	{0x5ae8, 0x3c},
	{0x5ae9, 0x30},
	{0x5aea, 0x28},
	{0x5aeb, 0x3c},
	{0x5aec, 0x30},
	{0x5aed, 0x28},
	{0x5aee, 0xfe},
	{0x5aef, 0x40},
	{0x5af4, 0x30},
	{0x5af5, 0x28},
	{0x5af6, 0x20},
	{0x5af7, 0x30},
	{0x5af8, 0x28},
	{0x5af9, 0x20},
	{0x5afa, 0x3c},
	{0x5afb, 0x30},
	{0x5afc, 0x28},
	{0x5afd, 0x3c},
	{0x5afe, 0x30},
	{0x5aff, 0x28},
	{0x36e9, 0x51},
	{0x37f9, 0x51},
#ifndef CONFIG_SENSOR_SC2337P_SYNCHR_OUTPUT
	{0x0100, 0x01},
#endif
};

static struct regval_list sensor_1080p_20fps_24M_regs[] = {
	{0x0103, 0x01},
	{0x0100, 0x00},
	{0x36e9, 0x80},
	{0x37f9, 0x80},
	{0x3018, 0x12},
	{0x3019, 0x0e},
	{0x301f, 0x35},

	{0x3106, 0x05},

	{0x320e, 0x06},//1125
	{0x320f, 0x97},

	{0x3248, 0x04},
	{0x3249, 0x0b},
	{0x3253, 0x08},
	{0x3301, 0x09},
	{0x3302, 0xff},
	{0x3303, 0x10},
	{0x3306, 0x80},
	{0x3307, 0x02},
	{0x3309, 0xc8},
	{0x330a, 0x01},
	{0x330b, 0x30},
	{0x330c, 0x16},
	{0x330d, 0xff},
	{0x3318, 0x02},
	{0x331f, 0xb9},
	{0x3321, 0x0a},
	{0x3327, 0x0e},
	{0x332b, 0x12},
	{0x3333, 0x10},
	{0x3334, 0x40},
	{0x335e, 0x06},
	{0x335f, 0x0a},
	{0x3364, 0x1f},
	{0x337c, 0x02},
	{0x337d, 0x0e},
	{0x3390, 0x09},
	{0x3391, 0x0f},
	{0x3392, 0x1f},
	{0x3393, 0x20},
	{0x3394, 0x20},
	{0x3395, 0xe0},
	{0x33a2, 0x04},
	{0x33b1, 0x80},
	{0x33b2, 0x68},
	{0x33b3, 0x42},
	{0x33f9, 0x90},
	{0x33fb, 0xd0},
	{0x33fc, 0x0f},
	{0x33fd, 0x1f},
	{0x349f, 0x03},
	{0x34a6, 0x0f},
	{0x34a7, 0x1f},
	{0x34a8, 0x42},
	{0x34a9, 0x18},
	{0x34aa, 0x01},
	{0x34ab, 0x43},
	{0x34ac, 0x01},
	{0x34ad, 0x80},
	{0x3630, 0xf4},
	{0x3632, 0x44},
	{0x3633, 0x22},
	{0x3639, 0xf4},
	{0x363c, 0x47},
	{0x3670, 0x09},
	{0x3674, 0xf4},
	{0x3675, 0xfb},
	{0x3676, 0xed},
	{0x367c, 0x09},
	{0x367d, 0x0f},
	{0x3690, 0x22},
	{0x3691, 0x22},
	{0x3692, 0x22},
	{0x3698, 0x89},
	{0x3699, 0x96},
	{0x369a, 0xd0},
	{0x369b, 0xd0},
	{0x369c, 0x09},
	{0x369d, 0x0f},
	{0x36a2, 0x09},
	{0x36a3, 0x0f},
	{0x36a4, 0x1f},
	{0x36d0, 0x01},
	{0x36ea, 0x4b},
	{0x36eb, 0x0c},
	{0x36ec, 0x0c},
	{0x36ed, 0x28},
	{0x3722, 0xc1},
	{0x3724, 0x41},
	{0x3725, 0xc1},
	{0x3728, 0x20},
	{0x37fa, 0xe1},
	{0x37fb, 0x32},
	{0x37fc, 0x11},
	{0x37fd, 0x07},
	{0x3900, 0x0d},
	{0x3905, 0x98},
	{0x3919, 0x04},
	{0x391b, 0x81},
	{0x391c, 0x10},
	{0x3933, 0x81},
	{0x3934, 0xd0},
	{0x3940, 0x75},
	{0x3941, 0x00},
	{0x3942, 0x01},
	{0x3943, 0xd1},
	{0x3952, 0x02},
	{0x3953, 0x0f},
	{0x3e01, 0x45},
	{0x3e02, 0xf0},
	{0x3e08, 0x1f},
	{0x3e1b, 0x14},
	{0x4509, 0x38},
	{0x4819, 0x09},
	{0x481b, 0x05},
	{0x481d, 0x14},
	{0x481f, 0x04},
	{0x4821, 0x0a},
	{0x4823, 0x05},
	{0x4825, 0x04},
	{0x4827, 0x05},
	{0x4829, 0x08},
	{0x5799, 0x06},
	{0x5ae0, 0xfe},
	{0x5ae1, 0x40},
	{0x5ae2, 0x30},
	{0x5ae3, 0x28},
	{0x5ae4, 0x20},
	{0x5ae5, 0x30},
	{0x5ae6, 0x28},
	{0x5ae7, 0x20},
	{0x5ae8, 0x3c},
	{0x5ae9, 0x30},
	{0x5aea, 0x28},
	{0x5aeb, 0x3c},
	{0x5aec, 0x30},
	{0x5aed, 0x28},
	{0x5aee, 0xfe},
	{0x5aef, 0x40},
	{0x5af4, 0x30},
	{0x5af5, 0x28},
	{0x5af6, 0x20},
	{0x5af7, 0x30},
	{0x5af8, 0x28},
	{0x5af9, 0x20},
	{0x5afa, 0x3c},
	{0x5afb, 0x30},
	{0x5afc, 0x28},
	{0x5afd, 0x3c},
	{0x5afe, 0x30},
	{0x5aff, 0x28},
	{0x36e9, 0x51},
	{0x37f9, 0x51},
#ifndef CONFIG_SENSOR_SC2337P_SYNCHR_OUTPUT
	{0x0100, 0x01},
#endif
};

static struct regval_list sensor_1080p_15fps_24M_regs[] = {
	{0x0103, 0x01},
	{0x0100, 0x00},
	{0x36e9, 0x80},
	{0x37f9, 0x80},
	{0x3018, 0x12},
	{0x3019, 0x0e},
	{0x301f, 0x35},

	{0x3106, 0x05},

	{0x320e, 0x08},//1125
	{0x320f, 0xca},

	{0x3248, 0x04},
	{0x3249, 0x0b},
	{0x3253, 0x08},
	{0x3301, 0x09},
	{0x3302, 0xff},
	{0x3303, 0x10},
	{0x3306, 0x80},
	{0x3307, 0x02},
	{0x3309, 0xc8},
	{0x330a, 0x01},
	{0x330b, 0x30},
	{0x330c, 0x16},
	{0x330d, 0xff},
	{0x3318, 0x02},
	{0x331f, 0xb9},
	{0x3321, 0x0a},
	{0x3327, 0x0e},
	{0x332b, 0x12},
	{0x3333, 0x10},
	{0x3334, 0x40},
	{0x335e, 0x06},
	{0x335f, 0x0a},
	{0x3364, 0x1f},
	{0x337c, 0x02},
	{0x337d, 0x0e},
	{0x3390, 0x09},
	{0x3391, 0x0f},
	{0x3392, 0x1f},
	{0x3393, 0x20},
	{0x3394, 0x20},
	{0x3395, 0xe0},
	{0x33a2, 0x04},
	{0x33b1, 0x80},
	{0x33b2, 0x68},
	{0x33b3, 0x42},
	{0x33f9, 0x90},
	{0x33fb, 0xd0},
	{0x33fc, 0x0f},
	{0x33fd, 0x1f},
	{0x349f, 0x03},
	{0x34a6, 0x0f},
	{0x34a7, 0x1f},
	{0x34a8, 0x42},
	{0x34a9, 0x18},
	{0x34aa, 0x01},
	{0x34ab, 0x43},
	{0x34ac, 0x01},
	{0x34ad, 0x80},
	{0x3630, 0xf4},
	{0x3632, 0x44},
	{0x3633, 0x22},
	{0x3639, 0xf4},
	{0x363c, 0x47},
	{0x3670, 0x09},
	{0x3674, 0xf4},
	{0x3675, 0xfb},
	{0x3676, 0xed},
	{0x367c, 0x09},
	{0x367d, 0x0f},
	{0x3690, 0x22},
	{0x3691, 0x22},
	{0x3692, 0x22},
	{0x3698, 0x89},
	{0x3699, 0x96},
	{0x369a, 0xd0},
	{0x369b, 0xd0},
	{0x369c, 0x09},
	{0x369d, 0x0f},
	{0x36a2, 0x09},
	{0x36a3, 0x0f},
	{0x36a4, 0x1f},
	{0x36d0, 0x01},
	{0x36ea, 0x4b},
	{0x36eb, 0x0c},
	{0x36ec, 0x0c},
	{0x36ed, 0x28},
	{0x3722, 0xc1},
	{0x3724, 0x41},
	{0x3725, 0xc1},
	{0x3728, 0x20},
	{0x37fa, 0xe1},
	{0x37fb, 0x32},
	{0x37fc, 0x11},
	{0x37fd, 0x07},
	{0x3900, 0x0d},
	{0x3905, 0x98},
	{0x3919, 0x04},
	{0x391b, 0x81},
	{0x391c, 0x10},
	{0x3933, 0x81},
	{0x3934, 0xd0},
	{0x3940, 0x75},
	{0x3941, 0x00},
	{0x3942, 0x01},
	{0x3943, 0xd1},
	{0x3952, 0x02},
	{0x3953, 0x0f},
	{0x3e01, 0x45},
	{0x3e02, 0xf0},
	{0x3e08, 0x1f},
	{0x3e1b, 0x14},
	{0x4509, 0x38},
	{0x4819, 0x09},
	{0x481b, 0x05},
	{0x481d, 0x14},
	{0x481f, 0x04},
	{0x4821, 0x0a},
	{0x4823, 0x05},
	{0x4825, 0x04},
	{0x4827, 0x05},
	{0x4829, 0x08},
	{0x5799, 0x06},
	{0x5ae0, 0xfe},
	{0x5ae1, 0x40},
	{0x5ae2, 0x30},
	{0x5ae3, 0x28},
	{0x5ae4, 0x20},
	{0x5ae5, 0x30},
	{0x5ae6, 0x28},
	{0x5ae7, 0x20},
	{0x5ae8, 0x3c},
	{0x5ae9, 0x30},
	{0x5aea, 0x28},
	{0x5aeb, 0x3c},
	{0x5aec, 0x30},
	{0x5aed, 0x28},
	{0x5aee, 0xfe},
	{0x5aef, 0x40},
	{0x5af4, 0x30},
	{0x5af5, 0x28},
	{0x5af6, 0x20},
	{0x5af7, 0x30},
	{0x5af8, 0x28},
	{0x5af9, 0x20},
	{0x5afa, 0x3c},
	{0x5afb, 0x30},
	{0x5afc, 0x28},
	{0x5afd, 0x3c},
	{0x5afe, 0x30},
	{0x5aff, 0x28},
	{0x36e9, 0x51},
	{0x37f9, 0x51},
#ifndef CONFIG_SENSOR_SC2337P_SYNCHR_OUTPUT
	{0x0100, 0x01},
#endif
};


static struct regval_list sensor_1080p_10fps_regs[] = {
	{0x0103, 0x01},
	{0x0100, 0x00},
	{0x36e9, 0x80},
	{0x37f9, 0x80},
	{0x3018, 0x12},
	{0x3019, 0x0e},
	{0x301f, 0x10},
	{0x3106, 0x05},

	{0x320e, 0x0d},//2250
	{0x320f, 0x2f},
	{0x3248, 0x04},
	{0x3249, 0x0b},
	{0x3253, 0x08},
	{0x3301, 0x09},
	{0x3302, 0xff},
	{0x3303, 0x10},
	{0x3306, 0x80},
	{0x3307, 0x02},
	{0x3309, 0xc8},
	{0x330a, 0x01},
	{0x330b, 0x30},
	{0x330c, 0x16},
	{0x330d, 0xff},
	{0x3318, 0x02},
	{0x331f, 0xb9},
	{0x3321, 0x0a},
	{0x3327, 0x0e},
	{0x332b, 0x12},
	{0x3333, 0x10},
	{0x3334, 0x40},
	{0x335e, 0x06},
	{0x335f, 0x0a},
	{0x3364, 0x1f},
	{0x337c, 0x02},
	{0x337d, 0x0e},
	{0x3390, 0x09},
	{0x3391, 0x0f},
	{0x3392, 0x1f},
	{0x3393, 0x20},
	{0x3394, 0x20},
	{0x3395, 0xe0},
	{0x33a2, 0x04},
	{0x33b1, 0x80},
	{0x33b2, 0x68},
	{0x33b3, 0x42},
	{0x33f9, 0x90},
	{0x33fb, 0xd0},
	{0x33fc, 0x0f},
	{0x33fd, 0x1f},
	{0x349f, 0x03},
	{0x34a6, 0x0f},
	{0x34a7, 0x1f},
	{0x34a8, 0x42},
	{0x34a9, 0x18},
	{0x34aa, 0x01},
	{0x34ab, 0x43},
	{0x34ac, 0x01},
	{0x34ad, 0x80},
	{0x3630, 0xf4},
	{0x3632, 0x44},
	{0x3633, 0x22},
	{0x3639, 0xf4},
	{0x363c, 0x47},

	{0x3650, 0x33},
	{0x3651, 0x7f},

	{0x3670, 0x09},
	{0x3674, 0xf4},
	{0x3675, 0xfb},
	{0x3676, 0xed},
	{0x367c, 0x09},
	{0x367d, 0x0f},
	{0x3690, 0x22},
	{0x3691, 0x22},
	{0x3692, 0x22},
	{0x3698, 0x89},
	{0x3699, 0x96},
	{0x369a, 0xd0},
	{0x369b, 0xd0},
	{0x369c, 0x09},
	{0x369d, 0x0f},
	{0x36a2, 0x09},
	{0x36a3, 0x0f},
	{0x36a4, 0x1f},
	{0x36d0, 0x01},
	{0x36ec, 0x0c},
	{0x3722, 0xc1},
	{0x3724, 0x41},
	{0x3725, 0xc1},
	{0x3728, 0x20},
	{0x3900, 0x0d},
	{0x3905, 0x98},
	{0x3919, 0x04},
	{0x391b, 0x81},
	{0x391c, 0x10},
	{0x3933, 0x81},
	{0x3934, 0xd0},
	{0x3940, 0x75},
	{0x3941, 0x00},
	{0x3942, 0x01},
	{0x3943, 0xd1},
	{0x3952, 0x02},
	{0x3953, 0x0f},
	{0x3e01, 0x45},
	{0x3e02, 0xf0},
	{0x3e08, 0x1f},
	{0x3e1b, 0x14},
	{0x4509, 0x38},

	{0x4819, 0x09},
	{0x481b, 0x05},
	{0x481d, 0x14},
	{0x481f, 0x04},
	{0x4821, 0x0a},
	{0x4823, 0x05},
	{0x4825, 0x04},
	{0x4827, 0x05},
	{0x4829, 0x08},

	{0x5799, 0x06},
	{0x5ae0, 0xfe},
	{0x5ae1, 0x40},
	{0x5ae2, 0x30},
	{0x5ae3, 0x28},
	{0x5ae4, 0x20},
	{0x5ae5, 0x30},
	{0x5ae6, 0x28},
	{0x5ae7, 0x20},
	{0x5ae8, 0x3c},
	{0x5ae9, 0x30},
	{0x5aea, 0x28},
	{0x5aeb, 0x3c},
	{0x5aec, 0x30},
	{0x5aed, 0x28},
	{0x5aee, 0xfe},
	{0x5aef, 0x40},
	{0x5af4, 0x30},
	{0x5af5, 0x28},
	{0x5af6, 0x20},
	{0x5af7, 0x30},
	{0x5af8, 0x28},
	{0x5af9, 0x20},
	{0x5afa, 0x3c},
	{0x5afb, 0x30},
	{0x5afc, 0x28},
	{0x5afd, 0x3c},
	{0x5afe, 0x30},
	{0x5aff, 0x28},
	{0x36e9, 0x20},
	{0x37f9, 0x27},
	{0x3021, 0x86},
#ifndef CONFIG_SENSOR_SC2337P_SYNCHR_OUTPUT
	{0x0100, 0x01},
#endif
};

static struct regval_list sensor_480x270p120_regs[] = {
	{0x0103, 0x01},
	{0x0100, 0x00},
	{0x36e9, 0x80},
	{0x37f9, 0x80},
	{0x3018, 0x12},
	{0x3019, 0x0e},
	{0x301f, 0x26},
	{0x3106, 0x05},
	{0x3200, 0x01},
	{0x3201, 0xd4},
	{0x3202, 0x01},
	{0x3203, 0x0e},
	{0x3204, 0x05},
	{0x3205, 0xb3},
	{0x3206, 0x03},
	{0x3207, 0x31},
	{0x3208, 0x01},
	{0x3209, 0xe0},
	{0x320a, 0x01},
	{0x320b, 0x0e},
	{0x320c, 0x07},
	{0x320d, 0xfa},
	{0x320e, 0x01},
	{0x320f, 0x2f},
	{0x3210, 0x00},
	{0x3211, 0x08},
	{0x3212, 0x00},
	{0x3213, 0x02},
	{0x3215, 0x31},
	{0x3220, 0x17},
	{0x3248, 0x04},
	{0x3249, 0x0b},
	{0x3253, 0x08},
	{0x3301, 0x09},
	{0x3302, 0xff},
	{0x3303, 0x10},
	{0x3306, 0x80},
	{0x3307, 0x02},
	{0x3309, 0xc8},
	{0x330a, 0x01},
	{0x330b, 0x30},
	{0x330c, 0x16},
	{0x330d, 0xff},
	{0x3318, 0x02},
	{0x331f, 0xb9},
	{0x3321, 0x0a},
	{0x3327, 0x0e},
	{0x332b, 0x12},
	{0x3333, 0x10},
	{0x3334, 0x40},
	{0x335e, 0x06},
	{0x335f, 0x0a},
	{0x3364, 0x1f},
	{0x337c, 0x02},
	{0x337d, 0x0e},
	{0x3390, 0x09},
	{0x3391, 0x0f},
	{0x3392, 0x1f},
	{0x3393, 0x20},
	{0x3394, 0x20},
	{0x3395, 0xe0},
	{0x33a2, 0x04},
	{0x33b1, 0x80},
	{0x33b2, 0x68},
	{0x33b3, 0x42},
	{0x33f9, 0x90},
	{0x33fb, 0xc8},
	{0x33fc, 0x0f},
	{0x33fd, 0x1f},
	{0x349f, 0x03},
	{0x34a6, 0x0f},
	{0x34a7, 0x1f},
	{0x34a8, 0x42},
	{0x34a9, 0x18},
	{0x34aa, 0x01},
	{0x34ab, 0x43},
	{0x34ac, 0x01},
	{0x34ad, 0x78},
	{0x3630, 0xf4},
	{0x3632, 0x44},
	{0x3633, 0x22},
	{0x3639, 0xf4},
	{0x363c, 0x47},
	{0x3670, 0x09},
	{0x3674, 0xf4},
	{0x3675, 0xfb},
	{0x3676, 0xed},
	{0x367c, 0x09},
	{0x367d, 0x0f},
	{0x3690, 0x22},
	{0x3691, 0x22},
	{0x3692, 0x22},
	{0x3698, 0x89},
	{0x3699, 0x96},
	{0x369a, 0xd0},
	{0x369b, 0xd0},
	{0x369c, 0x09},
	{0x369d, 0x0f},
	{0x36a2, 0x09},
	{0x36a3, 0x0f},
	{0x36a4, 0x1f},
	{0x36d0, 0x01},
	{0x36ec, 0x1c},
	{0x3722, 0xc1},
	{0x3724, 0x41},
	{0x3725, 0xc1},
	{0x3728, 0x20},
	{0x3900, 0x0d},
	{0x3905, 0x98},
	{0x3919, 0x04},
	{0x391b, 0x81},
	{0x391c, 0x10},
	{0x3933, 0x81},
	{0x3934, 0xd0},
	{0x3940, 0x75},
	{0x3941, 0x00},
	{0x3942, 0x01},
	{0x3943, 0xd1},
	{0x3952, 0x02},
	{0x3953, 0x0f},
	{0x3e01, 0x12},
	{0x3e02, 0x90},
	{0x3e08, 0x1f},
	{0x3e1b, 0x14},
	{0x4509, 0x38},
	{0x4819, 0x05},
	{0x481b, 0x03},
	{0x481d, 0x0a},
	{0x481f, 0x02},
	{0x4821, 0x08},
	{0x4823, 0x03},
	{0x4825, 0x02},
	{0x4827, 0x03},
	{0x4829, 0x04},
	{0x5000, 0x46},
	{0x5011, 0x40},
	{0x5799, 0x06},
	{0x5900, 0xf1},
	{0x5901, 0x04},
	{0x5988, 0x70},
	{0x5ae0, 0xfe},
	{0x5ae1, 0x40},
	{0x5ae2, 0x30},
	{0x5ae3, 0x28},
	{0x5ae4, 0x20},
	{0x5ae5, 0x30},
	{0x5ae6, 0x28},
	{0x5ae7, 0x20},
	{0x5ae8, 0x3c},
	{0x5ae9, 0x30},
	{0x5aea, 0x28},
	{0x5aeb, 0x3c},
	{0x5aec, 0x30},
	{0x5aed, 0x28},
	{0x5aee, 0xfe},
	{0x5aef, 0x40},
	{0x5af4, 0x30},
	{0x5af5, 0x28},
	{0x5af6, 0x20},
	{0x5af7, 0x30},
	{0x5af8, 0x28},
	{0x5af9, 0x20},
	{0x5afa, 0x3c},
	{0x5afb, 0x30},
	{0x5afc, 0x28},
	{0x5afd, 0x3c},
	{0x5afe, 0x30},
	{0x5aff, 0x28},
	{0x36e9, 0x20},
	{0x37f9, 0x27},
	{0x3021, 0x86},
	{0x0100, 0x01},
};

#if IS_ENABLED(CONFIG_SENSOR_SC2337P_SYNCHR_OUTPUT)

#define SLAVE_DLY_MASTER_10MS
#ifdef SLAVE_DLY_MASTER_10MS
/* slave dly master 10ms to output */
static struct regval_list sensor_slave_mode_smvs_regs[] = {
	{0x3230, 0x01},
	{0x3231, 0x52},//rbrow
	{0x3222, 0x02},//Bit[1]:Slave mode en
	{0x322e, 0x07},//vts-rbrow
	{0x322f, 0x78},
	{0x3224, 0x82},//efsync
	{0x300a, 0x24},
};
#else
static struct regval_list sensor_slave_mode_smvs_regs[] = {
	{0x3222, 0x02},//Bit[1]:Slave mode en
	{0x322e, 0x08},//vts-rbrow, rbrow = 0x04
	{0x322f, 0xc6},
	{0x3224, 0x82},//efsync
	{0x300a, 0x24},
};
#endif

static struct regval_list sensor_master_mode_smvs_regs[] = {
	{0x300a, 0x24}, //bit[2]=1 fsync_oen
	{0x3032, 0xa0}, //bit[7]=1 vsync_tc_en
};
#endif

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

	sensor_read(sd_temp, 0x320e, &frame_length);
	act_vts = frame_length << 8;
	sensor_read(sd_temp, 0x320f, &frame_length);
	act_vts |= frame_length;
	fps->fps = wsize->pclk / (wsize->hts * act_vts);
	sensor_dbg("fps = %d\n", fps->fps);

	return 0;
}

/*
 * Code for dealing with controls.
 * fill with different sensor module
 * different sensor module has different settings here
 * if not support the follow function ,retrun -EINVAL
 */

static int sensor_g_exp(struct v4l2_subdev *sd, __s32 *value)
{
	struct sensor_info *info = to_state(sd);
	*value = info->exp;
	sensor_dbg("sensor_get_exposure = %d\n", info->exp);
	return 0;
}

static int sc2337p_sensor_vts;
static int sc2337p_fps_change_flag;
static int sensor_s_exp(struct v4l2_subdev *sd, unsigned int exp_val)
{
	data_type explow, expmid, exphigh;
	struct sensor_info *info = to_state(sd);

	exphigh = (unsigned char) (0x0f & (exp_val >> 16));
	expmid = (unsigned char) (0xff & (exp_val >> 8));
	explow = (unsigned char) (0xf0 & (exp_val << 0));
	sensor_dbg("%s exp_val = %d\n", sd->name, exp_val);
	sensor_write(sd, 0x3e02, explow);
	sensor_write(sd, 0x3e01, expmid);
	sensor_write(sd, 0x3e00, exphigh);
#if VIN_FALSE
	sensor_read(sd, 0x3e00, &exphigh);
	sensor_read(sd, 0x3e01, &expmid);
	sensor_read(sd, 0x3e02, &explow);
	sensor_print("exphigh = 0x%x, expmid = 0x%x, explow = 0x%x\n", exphigh, expmid, explow);
#endif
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

static int sensor_s_gain(struct v4l2_subdev *sd, int gain_val)
{
	struct sensor_info *info = to_state(sd);
	data_type anagain = 0x00;
	data_type gaindiglow = 0x80;
	data_type gaindighigh = 0x00;
	int gain_tmp;

	gain_tmp = gain_val << 3;
	if (gain_val < 32) {// 16 * 2
		anagain = 0x00;
		gaindighigh = 0x00;
		gaindiglow = gain_tmp;
	} else if (gain_val < 64) {//16 * 4
		anagain = 0x08;
		gaindighigh = 0x00;
		gaindiglow = gain_tmp * 100 / 200 / 1;
	} else if (gain_val < 128) {//16 * 8
		anagain = 0x09;
		gaindighigh = 0x00;
		gaindiglow = gain_tmp * 100 / 200 / 2;
	} else if (gain_val < 256) {//16 * 16
		anagain = 0x0b;
		gaindighigh = 0x00;
		gaindiglow = gain_tmp * 100 / 200 / 4;
	} else if (gain_val < 512) {//16 * 32
		anagain = 0x0f;
		gaindighigh = 0x00;
		gaindiglow = gain_tmp * 100 / 200 / 8;
	} else if (gain_val < 1024) {//16 * 32 * 2
		anagain = 0x1f;
		gaindighigh = 0x00;
		gaindiglow = gain_tmp * 100 / 200 / 16;
	} else if (gain_val < 2048) {//16 * 32 * 4
		anagain = 0x1f;
		gaindighigh = 0x01;
		gaindiglow = gain_tmp * 100 / 200 / 32;
	} else {
		anagain = 0x1f;
		gaindighigh = 0x01;
		gaindiglow = 0xfc;
	}

	sensor_write(sd, 0x3e09, (unsigned char)anagain);
	sensor_write(sd, 0x3e07, (unsigned char)gaindiglow);
	sensor_write(sd, 0x3e06, (unsigned char)gaindighigh);

	sensor_dbg("%s sensor_set_anagain = %d, 0x%x, 0x%x, 0x%x Done!\n", sd->name, gain_val, anagain, gaindighigh, gaindiglow);
	//sensor_dbg("digital_gain = 0x%x, 0x%x Done!\n", gaindighigh, gaindiglow);
	info->gain = gain_val;

	return 0;
}

static int sensor_s_exp_gain(struct v4l2_subdev *sd,
			     struct sensor_exp_gain *exp_gain)
{
	struct sensor_info *info = to_state(sd);
	int shutter, frame_length;
	int exp_val, gain_val;
//	data_type read_high = 0, read_low = 0;

	exp_val = exp_gain->exp_val;
	gain_val = exp_gain->gain_val;
	if (gain_val < 1 * 16)
		gain_val = 16;

	if (one_frame_flag && !strcmp(sd->name, SENSOR_NAME_2)) {
		if ((exp_val >> 4) >= 0x0325) {
			exp_val = 0x0325;
			sensor_print("sensor %s limit exp_val to 0x%x =====\n", sd->name, exp_val);
		}
	}

#if IS_ENABLED(CONFIG_SENSOR_SC2337P_SYNCHR_OUTPUT)
	if (exp_val > sc2337p_synchr_max_exp_line)
		exp_val = sc2337p_synchr_max_exp_line;
#else
	if (exp_val > 0xfffff)
		exp_val = 0xfffff;
#endif

#ifndef CONFIG_SENSOR_SC2337P_SYNCHR_OUTPUT
	if (!sc2337p_fps_change_flag) {
		shutter = exp_val >> 4;
		if (shutter > sc2337p_sensor_vts - 8) {
			frame_length = shutter + 8;
		} else {
			frame_length = sc2337p_sensor_vts;
		}
		sensor_write(sd, 0x320f, (frame_length & 0xff));
		sensor_write(sd, 0x320e, (frame_length >> 8));

//		sensor_read(sd, 0x320e, &read_high);
//		sensor_read(sd, 0x320f, &read_low);
//		sensor_print("0x41 = 0x%x, 0x42 = 0x%x\n", read_high, read_low);
	}
#endif
	sensor_s_exp(sd, exp_val);
	sensor_s_gain(sd, gain_val);
	sensor_dbg("sensor_set_gain exp = %d, %d Done!\n", gain_val, exp_val);
	info->exp = exp_val;
	info->gain = gain_val;

	return 0;
}

#ifdef CONFIG_SENSOR_SC2337P_SYNCHR_OUTPUT
enum fps_type {
	FPS_14,
	FPS_15,
};
enum sensor_regs_type {
	VTS,
	ACTIVE_ROWS,	// slave active rows = vts - 4
};
static unsigned int fps_table[][2] = {
	// master, slave active rows
	{2363, 2359},	// FPS_14
	{2250, 2246},	// FPS_15
};
#endif

static int sensor_s_fps(struct v4l2_subdev *sd, struct sensor_fps *fps)
{
	struct sensor_info *info = to_state(sd);
	struct sensor_win_size *wsize = info->current_wins;
	int sc2337p_sensor_target_vts = 0;

	sc2337p_fps_change_flag = 1;
#ifdef CONFIG_SENSOR_SC2337P_SYNCHR_OUTPUT
#if IS_ENABLED(CONFIG_SENSOR_SC2337P_STREAMON_TOGETHER)
	if (fps->fps != 14 && fps->fps != 15) {
		sensor_err("sensor_s_fps error! fps = %d\n", fps->fps);
		return -1;
	}
	enum fps_type target_fps;
	target_fps = fps->fps % 14;
	sensor_print("target_fps = %d, sd: %s, VTS: %d, ACTIVE_ROWS: %d\n", (target_fps + 14),
		sd->name, fps_table[target_fps][VTS], fps_table[target_fps][ACTIVE_ROWS]);
	if (!strcmp(sd->name, SENSOR_NAME_2) && sd_master) {
			// update master vts
			sensor_write(sd_master, 0x320f, (fps_table[target_fps][VTS] & 0xff));
			sensor_write(sd_master, 0x320e, (fps_table[target_fps][VTS] >> 8));
			// update slave vts
			sensor_write(sd, 0x320f, (fps_table[target_fps][VTS] & 0xff));
			sensor_write(sd, 0x320e, (fps_table[target_fps][VTS] >> 8));
			// update slave active rows
			sensor_write(sd, 0x322e, (fps_table[target_fps][ACTIVE_ROWS] & 0xff));
			sensor_write(sd, 0x322f, (fps_table[target_fps][ACTIVE_ROWS] >> 8));
	} else if (!strcmp(sd->name, SENSOR_NAME) && sd_slave) {
			// update master vts
			sensor_write(sd, 0x320f, (fps_table[target_fps][VTS] & 0xff));
			sensor_write(sd, 0x320e, (fps_table[target_fps][VTS] >> 8));
			// update slave vts
			sensor_write(sd_slave, 0x320f, (fps_table[target_fps][VTS] & 0xff));
			sensor_write(sd_slave, 0x320e, (fps_table[target_fps][VTS] >> 8));
			// update slave active rows
			sensor_write(sd_slave, 0x322e, (fps_table[target_fps][ACTIVE_ROWS] & 0xff));
			sensor_write(sd_slave, 0x322f, (fps_table[target_fps][ACTIVE_ROWS] >> 8));
	} else if (sd_master && !sd_slave && !strcmp(sd->name, SENSOR_NAME)) {
			sensor_write(sd_master, 0x320f, (fps_table[target_fps][VTS] & 0xff));
			sensor_write(sd_master, 0x320e, (fps_table[target_fps][VTS] >> 8));
	} else {
		sensor_err("sensor_s_fps error! sd->name = %s, sd_master = %s, sd_slave = %s\n", sd->name, sd_master->name, sd_slave->name);
		return -1;

	}
#endif
#else
	sensor_print("none\n");
#endif
	sc2337p_fps_change_flag = 0;

	return 0;
}

static int sensor_s_hflip(struct v4l2_subdev *sd, int enable)
{
	data_type get_value;
	data_type set_value;
	int times_out = 5;
	int ret;

	sensor_print("into set sensor hfilp the value:%d \n", enable);
	if (!(enable == 0 || enable == 1))
		return -1;

	ret = sensor_read(sd, 0x3221, &get_value);
	if (ret != 0) {
		sensor_err("read 0x3221 failed!\n");
		return ret;
	}

	if (enable)
		set_value = get_value | 0x06;
	else
		set_value = get_value & 0xf9;

	do {
		sensor_write(sd, 0x3221, set_value);
		ret = sensor_read(sd, 0x3221, &get_value);
		sensor_print("[H] ret:%d, get_value = 0x%x, times_out:%d\n",
			   ret, get_value, times_out);
		usleep_range(5000, 10000);
		times_out--;
	} while ((get_value != set_value) && (times_out >= 0));

	if ((times_out < 0) && (get_value != set_value)) {
		sensor_err("set hflip failed, please set more times!!!\n");
		return -EIO;
	}

	return 0;
}

static int sensor_s_vflip(struct v4l2_subdev *sd, int enable)
{
	data_type get_value;
	data_type set_value;
	int times_out = 5;
	int ret;

	sensor_print("into set sensor vfilp the value:%d \n", enable);
	if (!(enable == 0 || enable == 1))
		return -1;

	ret = sensor_read(sd, 0x3221, &get_value);
	if (ret != 0) {
		sensor_err("read 0x3221 failed!\n");
		return ret;
	}

	if (enable)
		set_value = get_value | 0x60;
	else
		set_value = get_value & 0x9f;

	do {
		sensor_write(sd, 0x3221, set_value);
		ret = sensor_read(sd, 0x3221, &get_value);
		sensor_print("[V] ret:%d, get_value = 0x%x, times_out:%d\n",
			   ret, get_value, times_out);
		usleep_range(5000, 10000);
		times_out--;
	} while ((get_value != set_value) && (times_out >= 0));

	if ((times_out < 0) && (get_value != set_value)) {
		sensor_err("set vflip failed, please set more times!!!\n");
		return -EIO;
	}

	return 0;
}

/*
 *set && get sensor flip
 */
 static int sensor_get_fmt_mbus_core(struct v4l2_subdev *sd, int *code)
{
	int ret;
	struct sensor_info *info = to_state(sd);
	data_type get_value;

	ret = sensor_read(sd, 0x3221, &get_value);
	if (ret < 0)
		pr_err("===== %s:%d =====\n", __FUNCTION__, __LINE__);
	sensor_dbg("-- read value:0x%X --\n", get_value);
	switch (get_value & 0x66) {
	case 0x00:
		*code = MEDIA_BUS_FMT_SBGGR10_1X10;
//		printk("--BGGR hfilp set read value:0x%X --\n", get_value &  0x66);
		break;
	case 0x06:
		*code = MEDIA_BUS_FMT_SBGGR10_1X10;
//		printk("--GBRG hfilp set read value:0x%X --\n", get_value & 0x66);
		break;
	case 0x60:
		*code = MEDIA_BUS_FMT_SBGGR10_1X10;
//		printk("--GRBG hfilp set read value:0x%X --\n", get_value & 0x66);
		break;
	case 0x66:
		*code = MEDIA_BUS_FMT_SBGGR10_1X10;
//		printk("--RGGB hfilp set read value:0x%X --\n", get_value & 0x66);
		break;
	default:
		*code = info->fmt->mbus_code;
	}
	return 0;
}

static int sensor_standby_flag;
static int sensor_s_standby(struct v4l2_subdev *sd, enum power_seq_cmd cmd)
{
	int ret;
	data_type value_0x3223;
	void __iomem *rtc_hold_reg = ioremap(0x4a00005c, 4);
	void __iomem *pl_cfg = ioremap(0x42000540, 4);
	void __iomem *pl_dat = ioremap(0x42000550, 4);

	if (cmd == STBY_ON) {
		if (++sensor_standby_flag > 1) {
			cci_lock(sd);
			writel(readl(rtc_hold_reg) & ~(0x1 << 2), rtc_hold_reg);
			udelay(125);
			vin_gpio_set_status(sd, PWDN, 0);
			vin_gpio_write(sd, PWDN, CSI_GPIO_LOW);
			writel(readl(rtc_hold_reg) | (0x1 << 2), rtc_hold_reg);
			udelay(125);
			vin_set_mclk(sd, OFF);
			cci_unlock(sd);
		}
	} else {
		one_frame_flag = 1;
		if (--sensor_standby_flag >= 1) {
			cci_lock(sd);
			vin_set_mclk(sd, ON);
			usleep_range(1000, 2000);
			vin_set_mclk_freq(sd, MCLK);
			writel(readl(rtc_hold_reg) & ~(0x1 << 2), rtc_hold_reg);
			udelay(125);
			vin_gpio_set_status(sd, PWDN, 1);
			vin_gpio_write(sd, PWDN, CSI_GPIO_HIGH);
			writel(readl(rtc_hold_reg) | (0x1 << 2), rtc_hold_reg);
			udelay(125);
			cci_unlock(sd);
		}
	}

	iounmap(rtc_hold_reg);
	iounmap(pl_cfg);
	iounmap(pl_dat);
	return 0;
}

static int sensor_get_temp(struct v4l2_subdev *sd,
				struct sensor_temp *temp)
{
	data_type rdval_high = 0, rdval_low = 0;
	int rdval_total = 0;

	sensor_read(sd, 0x3911, &rdval_high);
	sensor_read(sd, 0x3912, &rdval_low);
	rdval_total |= rdval_high << 8;
	rdval_total |= rdval_low;
	sensor_dbg("rdval_total = 0x%x\n", rdval_total);
	temp->temp = ((rdval_total - 3500) / 20) + 50;

	return 0;
}

/*
 * Stuff that knows about the sensor.
 */
#if IS_ENABLED(CONFIG_SENSOR_TWO_SC2337P_USE_SAME_RESET)
static int sensor_power_flag;
#endif
static int sensor_standby_flag;

static int sensor_power(struct v4l2_subdev *sd, int on)
{
	int ret = 0;
	struct sensor_info *info = to_state(sd);
#ifdef PWDN_RESET_IOHOLD
	void __iomem *rtc_hold_reg;
#endif

	if (info->frame_mode == SENSOR_ONE_FRAME)
		on = on ^ 3;

	switch (on) {
	case STBY_ON:
		sensor_print("%s STBY_ON!\n", sd->name);
		mutex_lock(&info->lock);
		if (info->stby_flags == STBY_ISON) {
			sensor_print("already STBY_ON!\n");
			mutex_unlock(&info->lock);
			return 0;
		}
		info->stby_flags = STBY_ISON;
		ret = sensor_s_standby(sd, STBY_ON);
		if (ret < 0) {
			sensor_err("sensor_s_standby on error\n");
			mutex_unlock(&info->lock);
			return ret;
		}
		mutex_unlock(&info->lock);
		sensor_print("%s STBY_ON! done\n", sd->name);
		break;
	case STBY_OFF:
#if IS_ENABLED(CONFIG_RESUME_SENSOR_IN_SRAM)
		sensor_print("sensor %s was resumed in sram, do nothing\n", sd->name);
		mutex_lock(&info->lock);
		if (info->stby_flags == STBY_ISOFF || info->stby_flags == STBY_NONE) {
			mutex_unlock(&info->lock);
			return 0;
		}
		--sensor_standby_flag;
		info->stby_flags = STBY_ISOFF;
		mutex_unlock(&info->lock);
		break;
#endif
		sensor_print("%s STBY_OFF!\n", sd->name);
		mutex_lock(&info->lock);
		if (info->stby_flags == STBY_ISOFF || info->stby_flags == STBY_NONE) {
			sensor_print("already STBY_OFF!\n");
			mutex_unlock(&info->lock);
			return 0;
		}
		info->stby_flags = STBY_ISOFF;
		ret = sensor_s_standby(sd, STBY_OFF);
		if (ret < 0) {
			sensor_err("sensor_s_standby off error\n");
			mutex_unlock(&info->lock);
			return ret;
		}
		mutex_unlock(&info->lock);
		sensor_print("%s STBY_OFF done!\n", sd->name);
		break;
	case PWR_ON:
		sensor_print("PWR_ON!\n");
#if IS_ENABLED(CONFIG_SENSOR_TWO_SC2337P_USE_SAME_RESET)
		if (++sensor_power_flag > 1) {
			sensor_print("sensor_power_flag = %d\n", sensor_power_flag);
			sensor_print("SC2337P multiplexes RESET, it needs to be operated once when power on\n");
			break;
		}
#endif

		cci_lock(sd);

#ifdef PWDN_RESET_IOHOLD
		rtc_hold_reg = ioremap(0x4a00005c, 4);
		writel(readl(rtc_hold_reg) & ~(0x3 << 2), rtc_hold_reg);
		vin_gpio_set_status(sd, PWDN, 1);
		vin_gpio_set_status(sd, RESET, 1);
		vin_gpio_write(sd, RESET, CSI_GPIO_LOW);
		vin_gpio_write(sd, PWDN, CSI_GPIO_LOW);
		writel(readl(rtc_hold_reg) & ~(0x3 << 2), rtc_hold_reg);
		writel(readl(rtc_hold_reg) | (0x3 << 2), rtc_hold_reg);
		usleep_range(100, 120);
		writel(readl(rtc_hold_reg) & ~(0x3 << 2), rtc_hold_reg);
		vin_set_pmu_channel(sd, IOVDD, ON);
		vin_set_pmu_channel(sd, DVDD, ON);
		vin_set_pmu_channel(sd, AVDD, ON);
		vin_gpio_write(sd, RESET, CSI_GPIO_HIGH);
		vin_gpio_write(sd, PWDN, CSI_GPIO_HIGH);
		writel(readl(rtc_hold_reg) & ~(0x3 << 2), rtc_hold_reg);
		writel(readl(rtc_hold_reg) | (0x3 << 2), rtc_hold_reg);
		usleep_range(5000, 7000);
		vin_set_mclk(sd, ON);
		usleep_range(5000, 7000);
		vin_set_mclk_freq(sd, MCLK);
		usleep_range(5000, 7000);
		iounmap(rtc_hold_reg);
#else
		vin_gpio_set_status(sd, PWDN, 1);
		vin_gpio_set_status(sd, RESET, 1);
		vin_gpio_write(sd, RESET, CSI_GPIO_LOW);
		vin_gpio_write(sd, PWDN, CSI_GPIO_LOW);
		usleep_range(100, 120);
		vin_set_pmu_channel(sd, IOVDD, ON);
		vin_set_pmu_channel(sd, DVDD, ON);
		vin_set_pmu_channel(sd, AVDD, ON);
		vin_gpio_write(sd, RESET, CSI_GPIO_HIGH);
		vin_gpio_write(sd, PWDN, CSI_GPIO_HIGH);
		usleep_range(5000, 7000);
		vin_set_mclk(sd, ON);
		usleep_range(5000, 7000);
		vin_set_mclk_freq(sd, MCLK);
		usleep_range(5000, 7000);
#endif
		cci_unlock(sd);
		break;
	case PWR_OFF:
		sensor_print("PWR_OFF!\n");
#if IS_ENABLED(CONFIG_SENSOR_TWO_SC2337P_USE_SAME_RESET)
		if (--sensor_power_flag >= 1) {
			sensor_print("sensor_power_flag = %d\n", sensor_power_flag);
			sensor_print("SC2337P multiplexes RESET, it needs to be operated once when power off\n");
			break;
		}
#endif

		cci_lock(sd);

#ifdef PWDN_RESET_IOHOLD
		rtc_hold_reg = ioremap(0x4a00005c, 4);
		writel(readl(rtc_hold_reg) & ~(0x3 << 2), rtc_hold_reg);
		vin_gpio_set_status(sd, PWDN, 1);
		vin_gpio_set_status(sd, RESET, 1);
		vin_gpio_write(sd, RESET, CSI_GPIO_LOW);
		vin_gpio_write(sd, PWDN, CSI_GPIO_LOW);
		writel(readl(rtc_hold_reg) & ~(0x3 << 2), rtc_hold_reg);
		writel(readl(rtc_hold_reg) | (0x3 << 2), rtc_hold_reg);
		vin_set_mclk(sd, OFF);
		vin_set_pmu_channel(sd, AVDD, OFF);
		vin_set_pmu_channel(sd, IOVDD, OFF);
		vin_set_pmu_channel(sd, DVDD, OFF);
		writel(readl(rtc_hold_reg) & ~(0x3 << 2), rtc_hold_reg);
		vin_gpio_set_status(sd, RESET, 0);
		vin_gpio_set_status(sd, PWDN, 0);
		writel(readl(rtc_hold_reg) & ~(0x3 << 2), rtc_hold_reg);
		writel(readl(rtc_hold_reg) | (0x3 << 2), rtc_hold_reg);
		iounmap(rtc_hold_reg);
#else
		vin_gpio_set_status(sd, PWDN, 1);
		vin_gpio_set_status(sd, RESET, 1);
		vin_gpio_write(sd, RESET, CSI_GPIO_LOW);
		vin_gpio_write(sd, PWDN, CSI_GPIO_LOW);
		vin_set_mclk(sd, OFF);
		vin_set_pmu_channel(sd, AVDD, OFF);
		vin_set_pmu_channel(sd, IOVDD, OFF);
		vin_set_pmu_channel(sd, DVDD, OFF);
		vin_gpio_set_status(sd, RESET, 0);
		vin_gpio_set_status(sd, PWDN, 0);
#endif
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
		usleep_range(1000, 1200);
		break;
	case 1:
		vin_gpio_write(sd, RESET, CSI_GPIO_LOW);
		usleep_range(1000, 1200);
		break;
	default:
		return -EINVAL;
	}
	return 0;
}

static int sensor_detect(struct v4l2_subdev *sd)
{
#if !IS_ENABLED(CONFIG_VIN_INIT_MELIS)
	unsigned int SENSOR_ID = 0;
	data_type rdval;
	int cnt = 0;
	__maybe_unused int ret;

	sensor_read(sd, 0x3107, &rdval);
	SENSOR_ID |= (rdval << 8);
	sensor_read(sd, 0x3108, &rdval);
	SENSOR_ID |= (rdval);
	sensor_print("sc2337p V4L2_IDENT_SENSOR = 0x%x\n", SENSOR_ID);

	while ((SENSOR_ID != V4L2_IDENT_SENSOR && SENSOR_ID != V4L2_IDENT_SENSOR_2) && (cnt < 5)) {
		sensor_read(sd, 0x3107, &rdval);
		SENSOR_ID |= (rdval << 8);
		sensor_read(sd, 0x3108, &rdval);
		SENSOR_ID |= (rdval);
		sensor_print("retry = %d, V4L2_IDENT_SENSOR = %x\n",
			cnt, SENSOR_ID);
		cnt++;
	}
	sensor_read(sd, 0x801e, &rdval);
	sensor_print("0x801e = %x\n", rdval);
	if (SENSOR_ID != V4L2_IDENT_SENSOR && SENSOR_ID != V4L2_IDENT_SENSOR_2)
		return -ENODEV;
#endif
	return 0;
}

static int sensor_init(struct v4l2_subdev *sd, u32 val)
{
	int ret;
	struct sensor_info *info = to_state(sd);

	sensor_dbg("sensor_init\n");

	/*Make sure it is a target sensor */
	ret = sensor_detect(sd);
	if (ret) {
		sensor_err("chip found is not an target chip.\n");
		return ret;
	}

	info->focus_status = 0;
	info->low_speed = 0;
	info->width = 1920;
	info->height = 1080;
	info->hflip = 0;
	info->vflip = 0;
	info->tpf.numerator = 1;
	info->tpf.denominator = 20;/* 20fps */
	info->deskew = 0x05;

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
				sizeof(struct sensor_win_size));
			ret = 0;
		} else {
			sensor_err("empty wins!\n");
			ret = -1;
		}
		break;
	case SET_FPS:
		ret = 0;
		break;
	case VIDIOC_VIN_SENSOR_EXP_GAIN:
		ret = sensor_s_exp_gain(sd, (struct sensor_exp_gain *)arg);
		break;
	case VIDIOC_VIN_SENSOR_SET_FPS:
		ret = sensor_s_fps(sd, (struct sensor_fps *)arg);
		break;
	case VIDIOC_VIN_SENSOR_GET_FPS:
		ret = sensor_g_fps(sd, (struct sensor_fps *)arg);
		break;
	case VIDIOC_VIN_SENSOR_CFG_REQ:
		sensor_cfg_req(sd, (struct sensor_config *)arg);
		break;
	case VIDIOC_VIN_GET_SENSOR_CODE:
		sensor_get_fmt_mbus_core(sd, (int *)arg);
		break;
	case VIDIOC_VIN_SENSOR_GET_TEMP:
		ret = sensor_get_temp(sd, (struct sensor_temp *)arg);
		break;
	case SET_SENSOR_ONE_FRAME:
		sensor_print("%s SET_SENSOR_ONE_FRAME\n", sd->name);
		mutex_lock(&info->lock);
		if (info->frame_mode == SENSOR_MULTI_FRAME) {
			mutex_unlock(&info->lock);
			return 0;
		}
		if (info->stby_flags == STBY_ISON) {
			mutex_unlock(&info->lock);
			return 0;
		}
		info->stby_flags = STBY_ISON;
		ret = sensor_s_standby(sd, STBY_ON);
		if (ret < 0) {
			sensor_err("sensor_s_standby on error\n");
			mutex_unlock(&info->lock);
			return ret;
		}
		mutex_unlock(&info->lock);
		sensor_print("%s SET_SENSOR_ONE_FRAME complete\n", sd->name);
		break;
	case SET_SENSOR_MULTI_FRAME:
		sensor_print("SET_SENSOR_MULTI_FRAME\n");
		mutex_lock(&info->lock);
		if (info->frame_mode == SENSOR_ONE_FRAME) {
			mutex_unlock(&info->lock);
			return 0;
		}
		if (info->stby_flags == STBY_ISOFF) {
			mutex_unlock(&info->lock);
			return 0;
		}
		info->stby_flags = STBY_ISOFF;
		ret = sensor_s_standby(sd, STBY_OFF);
		if (ret < 0) {
			sensor_err("sensor_s_standby off error\n");
			mutex_unlock(&info->lock);
			return ret;
		}
		mutex_unlock(&info->lock);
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
#ifdef CONFIG_SENSOR_SC2337P_24M_MCLK
	{
		.width = 1920,
		.height = 1080,
		.hoffset = 0,
		.voffset = 0,
		.hts = 2200,
		.vts = 1125,
		.pclk = 74250000,
		.mipi_bps = 742500000,
		.fps_fixed = 30,
		.bin_factor = 1,
		.intg_min = 1 << 4,
		.intg_max = (1125 - 6) << 4,
		.gain_min = 1 << 4,
		.gain_max = 128 << 4,
		.regs = sensor_1080p_30fps_24M_regs,
		.regs_size = ARRAY_SIZE(sensor_1080p_30fps_24M_regs),
		.set_size = NULL,
	},
	{
		.width = 1920,
		.height = 1080,
		.hoffset = 0,
		.voffset = 0,
		.hts = 2200,
		.vts = 1350,
		.pclk = 74250000,
		.mipi_bps = 742500000,
		.fps_fixed = 25,
		.bin_factor = 1,
		.intg_min = 1 << 4,
		.intg_max = (1350 - 6) << 4,
		.gain_min = 1 << 4,
		.gain_max = 128 << 4,
		.regs = sensor_1080p_25fps_24M_regs,
		.regs_size = ARRAY_SIZE(sensor_1080p_25fps_24M_regs),
		.set_size = NULL,
	},
	{
		.width = 1920,
		.height = 1080,
		.hoffset = 0,
		.voffset = 0,
		.hts = 2200,
		.vts = 1687,
		.pclk = 74250000,
		.mipi_bps = 742500000,
		.fps_fixed = 20,
		.bin_factor = 1,
		.intg_min = 1 << 4,
		.intg_max = (1687 - 6) << 4,
		.gain_min = 1 << 4,
		.gain_max = 128 << 4,
		.regs = sensor_1080p_20fps_24M_regs,
		.regs_size = ARRAY_SIZE(sensor_1080p_20fps_24M_regs),
		.set_size = NULL,
	},
	{
		.width = 1920,
		.height = 1080,
		.hoffset = 0,
		.voffset = 0,
		.hts = 2200,
		.vts = 2250,
		.pclk = 74250000,
		.mipi_bps = 742500000,
		.fps_fixed = 15,
		.bin_factor = 1,
		.intg_min = 1 << 4,
		.intg_max = (2250 - 6) << 4,
		.gain_min = 1 << 4,
		.gain_max = 128 << 4,
		.regs = sensor_1080p_15fps_24M_regs,
		.regs_size = ARRAY_SIZE(sensor_1080p_15fps_24M_regs),
		.set_size = NULL,
	},
#endif
#ifdef CONFIG_SENSOR_SC2337P_27M_MCLK
	{
		.width = 1920,
		.height = 1080,
		.hoffset = 0,
		.voffset = 0,
		.hts = 2200,
		.vts = 1350,
		.pclk = 74250000,
		.mipi_bps = 742500000,
		.fps_fixed = 25,
		.bin_factor = 1,
		.intg_min = 1 << 4,
#if IS_ENABLED(CONFIG_SENSOR_SC2337P_SYNCHR_OUTPUT)
		// slave vts is master's vts - 4
		.intg_max = (1350 - 4 - 6) << 4,
#else
		.intg_max = (1350 - 6) << 4,
#endif
		.gain_min = 1 << 4,
		.gain_max = 128 << 4,
		.regs = sensor_1080p_25fps_regs,
		.regs_size = ARRAY_SIZE(sensor_1080p_25fps_regs),
		.set_size = NULL,
	},

	{
		.width = 1920,
		.height = 1080,
		.hoffset = 0,
		.voffset = 0,
		.hts = 2200,
		.vts = 1688,
		.pclk = 74250000,
		.mipi_bps = 742500000,
		.fps_fixed = 20,
		.bin_factor = 1,
		.intg_min = 1 << 4,
#if IS_ENABLED(CONFIG_SENSOR_SC2337P_SYNCHR_OUTPUT)
		// slave vts is master's vts - 4
		.intg_max = (1688 - 4 - 6) << 4,
#else
		.intg_max = (1688 - 6) << 4,
#endif
		.gain_min = 1 << 4,
		.gain_max = 128 << 4,
		.regs = sensor_1080p_20fps_regs,
		.regs_size = ARRAY_SIZE(sensor_1080p_20fps_regs),
		.set_size = NULL,
	},

	{
		.width = 1920,
		.height = 1080,
		.hoffset = 0,
		.voffset = 0,
		.hts = 2200,
		.vts = 3375,
		.pclk = 74250000,
		.mipi_bps = 742500000,
		.fps_fixed = 10,
		.bin_factor = 1,
		.intg_min = 1 << 4,
		.intg_max = (3375 - 6) << 4,
		.gain_min = 1 << 4,
		.gain_max = 128 << 4,
		.regs = sensor_1080p_10fps_regs,
		.regs_size = ARRAY_SIZE(sensor_1080p_10fps_regs),
		.set_size = NULL,
	},

	{
		.width = 1920,
		.height = 1080,
		.hoffset = 0,
		.voffset = 0,
		.hts = 2200,
		.vts = 2250,
		.pclk = 74250000,
		.mipi_bps = 742500000,
		.fps_fixed = 15,
		.bin_factor = 1,
		.intg_min = 1 << 4,
#if IS_ENABLED(CONFIG_SENSOR_SC2337P_SYNCHR_OUTPUT)
		// slave vts is master's vts - 4
		.intg_max = (2250 - 4 - 6) << 4,
#else
		.intg_max = (2250 - 6) << 4,
#endif
		.gain_min = 1 << 4,
		.gain_max = 128 << 4,
		.regs = sensor_1080p_15fps_regs,
		.regs_size = ARRAY_SIZE(sensor_1080p_15fps_regs),
		.set_size = NULL,
	},

	{
		.width = 480,
		.height = 270,
		.hoffset = 0,
		.voffset = 0,
		.hts = 1021,
		.vts = 303,
		.pclk = 37125000,
		.mipi_bps = 371250000,
		.fps_fixed = 120,
		.bin_factor = 1,
		.intg_min = 1 << 4,
		.intg_max = (303 - 6) << 4,
		.gain_min = 1 << 4,
		.gain_max = 128 << 4,
		.regs = sensor_480x270p120_regs,
		.regs_size = ARRAY_SIZE(sensor_480x270p120_regs),
		.set_size = NULL,
	},
#endif
};

#define N_WIN_SIZES (ARRAY_SIZE(sensor_win_sizes))

__maybe_unused static int sensor_g_mbus_config(struct v4l2_subdev *sd,
				struct v4l2_mbus_config *cfg)
{
	struct sensor_info *info = to_state(sd);

	cfg->type = V4L2_MBUS_CSI2_DPHY;
#if LINUX_VERSION_CODE >= KERNEL_VERSION(6, 1, 0)
	if (info->isp_wdr_mode == ISP_DOL_WDR_MODE)
		cfg->bus.mipi_csi2.num_data_lanes = 0 | V4L2_MBUS_CSI2_2_LANE | V4L2_MBUS_CSI2_CHANNEL_0 | V4L2_MBUS_CSI2_CHANNEL_1;
	else
		cfg->bus.mipi_csi2.num_data_lanes = 0 | V4L2_MBUS_CSI2_1_LANE | V4L2_MBUS_CSI2_CHANNEL_0;
#else
	if (info->isp_wdr_mode == ISP_DOL_WDR_MODE)
		cfg->flags = 0 | V4L2_MBUS_CSI2_2_LANE | V4L2_MBUS_CSI2_CHANNEL_0 | V4L2_MBUS_CSI2_CHANNEL_1;
	else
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
	case V4L2_CID_HFLIP:
		return sensor_s_hflip(sd, ctrl->val);
	case V4L2_CID_VFLIP:
		return sensor_s_vflip(sd, ctrl->val);
	}
	return -EINVAL;
}

static int sensor_reg_init(struct sensor_info *info)
{
	int ret;
	struct v4l2_subdev *sd = &info->sd;
	struct sensor_format_struct *sensor_fmt = info->fmt;
	struct sensor_win_size *wsize = info->current_wins;
	__maybe_unused struct sensor_exp_gain exp_gain;
	__maybe_unused data_type value_0x3223;

	ret = sensor_write_array(sd, sensor_default_regs,
				 ARRAY_SIZE(sensor_default_regs));
	if (ret < 0) {
		sensor_err("write sensor_default_regs error\n");
		return ret;
	}

	sensor_dbg("sensor_reg_init\n");

	sensor_write_array(sd, sensor_fmt->regs, sensor_fmt->regs_size);
#if IS_ENABLED(CONFIG_VIN_INIT_MELIS)
	if (info->preview_first_flag) {
		info->preview_first_flag = 0;
#if IS_ENABLED(CONFIG_SENSOR_SC2337P_STREAMON_IN_KERNEL)
#if IS_ENABLED(CONFIG_SENSOR_SC2337P_STREAMON_TOGETHER)

#ifdef SUPPORT_EXCHANGE_CAMERA
		if (!strcmp(sd->name, sc2337p_output_register[MASTER].sensor_name)) {
			sd_master = sd;
			sensor_print("%s ---> sd_master\n", sd->name);
		}

		if (!strcmp(sd->name, sc2337p_output_register[SLAVE].sensor_name)) {
			sensor_write(sd, 0x0100, 0x01);
			sensor_write(sd_master, 0x0100, 0x01);
			sensor_print("%s ---> sd_slave\n", sd->name);
			sensor_print("do_streamon_together\n");
		}
#endif

#else
		/* stream on */
		sensor_write(sd, 0x0100, 0x01);
#endif
#endif
	} else {
		if (wsize->regs)
			sensor_write_array(sd, wsize->regs, wsize->regs_size);

#if IS_ENABLED(CONFIG_SENSOR_SC2337P_SYNCHR_OUTPUT)
		if (!strcmp(sd->name, SENSOR_NAME)) {
			sensor_print("%s  sync  master  mode reg init. \n", sd->name);
			sensor_write_array(sd, sensor_master_mode_smvs_regs,  ARRAY_SIZE(sensor_master_mode_smvs_regs));
		}

		if (!strcmp(sd->name, SENSOR_NAME_2)) {
			sensor_print("%s  sync  slave  mode reg init. \n", sd->name);
			sensor_write_array(sd, sensor_slave_mode_smvs_regs,  ARRAY_SIZE(sensor_slave_mode_smvs_regs));
		}

		/* stream on */
		sensor_write(sd, 0x0100, 0x01);
#endif

		if (info->exp && info->gain) {
			exp_gain.exp_val = info->exp;
			exp_gain.gain_val = info->gain;
		} else {
			exp_gain.exp_val = 11200;
			exp_gain.gain_val = 32;
		}
		sensor_s_exp_gain(sd, &exp_gain);
		//sensor_write(sd, 0x0100, 0x09); /* stream_on */
	}
#else
	if (wsize->regs)
		sensor_write_array(sd, wsize->regs, wsize->regs_size);

#if IS_ENABLED(CONFIG_SENSOR_SC2337P_SYNCHR_OUTPUT)
	if (!strcmp(sd->name, SENSOR_NAME)) {
		sensor_print("%s  sync  master  mode reg init. \n", sd->name);
		sensor_write_array(sd, sensor_master_mode_smvs_regs,  ARRAY_SIZE(sensor_master_mode_smvs_regs));
	}

	if (!strcmp(sd->name, SENSOR_NAME_2)) {
		sensor_print("%s  sync  slave  mode reg init. \n", sd->name);
		sensor_write_array(sd, sensor_slave_mode_smvs_regs,  ARRAY_SIZE(sensor_slave_mode_smvs_regs));
	}

	sensor_write(sd, 0x3223, 0xd0);
	/* stream on */
	sensor_write(sd, 0x0100, 0x01);
	sensor_read(sd, 0x3223, &value_0x3223);
#endif

#endif
	if (wsize->set_size)
		wsize->set_size(sd);

	info->width = wsize->width;
	info->height = wsize->height;
	sc2337p_sensor_vts = wsize->vts;
	sc2337p_fps_change_flag = 0;
#if IS_ENABLED(CONFIG_SENSOR_SC2337P_SYNCHR_OUTPUT)
	sc2337p_synchr_max_exp_line = wsize->intg_max;
	sensor_print("%s  sc2337p_synchr_max_exp_line = %d\n", sd->name, sc2337p_synchr_max_exp_line);
#endif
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

	if (info->frame_mode == SENSOR_ONE_FRAME)
		return 0;

	return sensor_reg_init(info);
}

/* ----------------------------------------------------------------------- */

static const struct v4l2_ctrl_ops sensor_ctrl_ops = {
	.g_volatile_ctrl = sensor_g_ctrl,
	.s_ctrl = sensor_s_ctrl,
	.try_ctrl = sensor_try_ctrl,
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

	v4l2_ctrl_handler_init(handler, 4);

	ctrl = v4l2_ctrl_new_std(handler, ops, V4L2_CID_GAIN, 1 * 1600,
			      256 * 1600, 1, 1 * 1600);

	if (ctrl != NULL)
		ctrl->flags |= V4L2_CTRL_FLAG_VOLATILE;

	ctrl = v4l2_ctrl_new_std(handler, ops, V4L2_CID_EXPOSURE, 1,
			      65536 * 16, 1, 1);
	v4l2_ctrl_new_std(handler, ops, V4L2_CID_HFLIP, 0, 1, 1, 0);
	v4l2_ctrl_new_std(handler, ops, V4L2_CID_VFLIP, 0, 1, 1, 0);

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

	info = kzalloc(sizeof(struct sensor_info), GFP_KERNEL);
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
	info->combo_mode = CMB_TERMINAL_RES | CMB_PHYA_OFFSET1 | MIPI_NORMAL_MODE;
	info->stream_seq = MIPI_BEFORE_SENSOR;
	info->af_first_flag = 1;
	info->time_hs = 0x28; /* 0x09 */
	info->exp = 0;
	info->gain = 0;
	info->first_power_flag = 1;
	info->preview_first_flag = 1;

#if IS_ENABLED(CONFIG_SENSOR_SC2337P_SYNCHR_OUTPUT)

#ifdef SUPPORT_EXCHANGE_CAMERA
		if (get_exchange_status()) {
			strcpy(sc2337p_output_register[MASTER].sensor_name, SENSOR_NAME_2);
			strcpy(sc2337p_output_register[SLAVE].sensor_name, SENSOR_NAME);
			sensor_print("SENSOR_ADAPT_MASTER\n");
		}
#endif

	if (!strcmp(sd->name, sc2337p_output_register[MASTER].sensor_name)) {
		sensor_print("%s -----> MASTER\n", sd->name);
	} else if (!strcmp(sd->name, sc2337p_output_register[SLAVE].sensor_name)) {
		sensor_print("%s -----> SLAVE\n", sd->name);
	}
#endif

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
