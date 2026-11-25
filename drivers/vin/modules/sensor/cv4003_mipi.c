/* SPDX-License-Identifier: GPL-2.0-or-later */
/* Copyright(c) 2020 - 2023 Allwinner Technology Co.,Ltd. All rights reserved. */
/*
 * A V4L2 driver for CV4003 Raw cameras.
 *
 * Copyright (c) 2021 by Allwinnertech Co., Ltd.  http://www.allwinnertech.com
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
#include <linux/limits.h>
#include <linux/ktime.h>
#include <linux/math64.h>

#include "camera.h"
#include "sensor_helper.h"

MODULE_AUTHOR("xw");
MODULE_DESCRIPTION("A low-level driver for CV4003 sensors");
MODULE_LICENSE("GPL");

#define MCLK				(24 * 1000 * 1000)
#define V4L2_IDENT_SENSOR	0x5a02
#define SENSOR_HOR_VER_CFG0_REG1 0

#define ID_REG_HIGH		0x3003
#define ID_REG_LOW		0x3002
#define ID_VAL_HIGH		((V4L2_IDENT_SENSOR) >> 8)
#define ID_VAL_LOW		((V4L2_IDENT_SENSOR) & 0xff)

/*
 * The CV4003 i2c address
 */
#define I2C_ADDR			0x6A

#define SENSOR_NUM			0x1
#define SENSOR_NAME			"cv4003_mipi"

/* Each resolution/fps/mipi-rate config has its own independent macro,
 * named as WIDTH_HEIGHT_FPS_MBPS. Set the one you want to build to 1. */
#define CFG_640_360_120FPS_RAW8     0
#define CFG_1280_720_80FPS_RAW8     0
#define PSRAM_QPI
static int cv4003_sensor_vts;

/*
 * The default register settings
 */

#ifdef CONFIG_VIN_SENSOR_PSRAM_SIZE
#define CV4003_PSRAM_SIZE_MB CONFIG_VIN_SENSOR_PSRAM_SIZE
#else
#define CV4003_PSRAM_SIZE_MB 8 /* Default 8MB  */
#endif

/* Calculate PSRAM size in bytes */
#define CV4003_PSRAM_SIZE_BYTES (CV4003_PSRAM_SIZE_MB * 1024 * 1024)
#define PREROLL_RAW8	1
#define USE_KERNEL_TIME 0
#define CONV_MULT 0x00010000  /* 1 in Q16 format */

#define CV4003_PREROLL_READBACK_PRE_FRAMES_FIRST 1

#if CV4003_PREROLL_READBACK_PRE_FRAMES_FIRST
static unsigned int cv4003_preroll_readback_pre_frames = 3;
#else
static unsigned int cv4003_preroll_readback_pre_frames;
#endif

module_param_named(preroll_readback_pre_frames,
			   cv4003_preroll_readback_pre_frames, uint, 0644);
MODULE_PARM_DESC(preroll_readback_pre_frames,
	"Logical first PSRAM frames to read before restarting full readback");

// PSRAM Prerecord related registers
#define cv4003_PSRAM_WR_ADDR_MAX_L		0x32D8
#define cv4003_PSRAM_WR_ADDR_MAX_M		0x32D9
#define cv4003_PSRAM_WR_ADDR_MAX_H		0x32DA
#define cv4003_PSRAM_WR_ADDR_MAX_EH		0x32DB
#define CV4003_REG_PSRAM_MAX_FRAMES		0x3372
#define cv4003_REG_PSRAM_STATUS		0x3067

#define cv4003_PSRAM_RD_ADDR_STA_L  0x32E8
#define cv4003_PSRAM_RD_ADDR_STA_M  0x32E9
#define cv4003_PSRAM_RD_ADDR_STA_H  0x32EA
#define cv4003_PSRAM_RD_ADDR_STA_EH 0x32EB

#define cv4003_PSRAM_RD_ADDR_END_L  0x32EC
#define cv4003_PSRAM_RD_ADDR_END_M  0x32ED
#define cv4003_PSRAM_RD_ADDR_END_H  0x32EE
#define cv4003_PSRAM_RD_ADDR_END_EH 0x32EF

#define cv4003_PSRAM_FINAL_ADDR_L   0x32DC
#define cv4003_PSRAM_FINAL_ADDR_M   0x32DD
#define cv4003_PSRAM_FINAL_ADDR_H   0x32DE
#define cv4003_PSRAM_FINAL_ADDR_EH  0x32DF

//full exp&gain reg
#define EXP_HIGH_FULL		0x304A
#define EXP_MID_FULL		0x3049
#define EXP_LOW_FULL		0x3048
#define AGAIN_FULL			0x3118
#define DGAIN_HIGH_FULL		0x311D
#define DGAIN_LOW_FULL		0x311C

//prerecord exp&gain reg
#define EXP_HIGH_PRERECORD		0x3042
#define EXP_MID_PRERECORD		0x3041
#define EXP_LOW_PRERECORD		0x3040
#define AGAIN_PRERECORD		0x3342
#define DGAIN_HIGH_PRERECORD		0x3341
#define DGAIN_LOW_PRERECORD		0x3340

#define EXP_EN_WR_PRERECORD		0x32AC
#define EXP_HIGH_WR_PRERECORD		0x32AF
#define EXP_MID_WR_PRERECORD		0x32AE
#define EXP_LOW_WR_PRERECORD		0x32AD
// AE calculation related defines
#define CV4003_AGAIN_MAX_REG 0xFC
#define CV4003_DGAIN_BASE_1X 0x40
#define CV4003_AE_GAIN_MAX_THRESHOLD 1000

#ifndef UINT32_MAX
#define UINT32_MAX (0xFFFFFFFFU)
#endif

// Define a struct to encapsulate PSRAM readback related state
struct psram_readback_state {
	ktime_t preroll_start_time;
	ktime_t preroll_end_time;
	uint32_t preroll_final_addr;
	bool is_preroll_active;
	bool is_get_finaladdr;
	bool is_overwritten;
	bool pre_readback_pending;
	uint32_t cached_frame_cnt;
};

// For PSRAM readback timer logic
static struct psram_readback_state psram_state = {
	.preroll_start_time = {0},
	.preroll_end_time = {0},
	.preroll_final_addr = 0,
	.is_preroll_active = false,
	.is_get_finaladdr = false,
	.is_overwritten = false,
	.pre_readback_pending = false,
	.cached_frame_cnt = 0
};

/*
 * Preroll infrastructure structures
 * Encapsulates register sequences and operations for preroll mode management,
 * making the driver more modular and easier to adapt for other sensors.
 */

/* Preroll sequence list - encapsulates all register sequences for preroll operations */
struct preroll_seq_list {
	const struct regval_list *psram_write_seq;            /* PSRAM写入(预录)模式的寄存器序列 */
	unsigned int psram_write_seq_size;                    /* PSRAM写入序列长度 */
	const struct regval_list *psram_readback_seq;         /* PSRAM回读(播放)模式的寄存器序列 */
	unsigned int psram_readback_seq_size;                 /* PSRAM回读序列长度 */
	struct regval_list *stream_on_seq;                    /* 开流序列 */
	unsigned int stream_on_seq_size;                      /* 开流序列长度 */
	struct regval_list *stream_off_seq;                   /* 关流序列 */
	unsigned int stream_off_seq_size;                     /* 关流序列长度 */
	struct regval_list *interrupt_seq;                    /* 中断配置序列 */
	unsigned int interrupt_seq_size;                      /* 中断配置序列长度 */
	struct regval_list *motion_detection_seq;             /* 移动检测配置序列 */
	unsigned int motion_detection_seq_size;               /* 移动检测配置序列长度 */
	struct regval_list *psram_set_final_addr_seq;         /* PSRAM最终地址设置序列 */
	unsigned int psram_set_final_addr_seq_size;           /* PSRAM最终地址设置序列长度 */
	struct regval_list *psram_rd_start_addr_seq;          /* PSRAM读起始地址序列 */
	unsigned int psram_rd_start_addr_seq_size;            /* PSRAM读起始地址序列长度 */
	struct regval_list *psram_rd_end_addr_seq;            /* PSRAM读结束地址序列 */
	unsigned int psram_rd_end_addr_seq_size;              /* PSRAM读结束地址序列长度 */
	struct regval_list *psram_full_flag_seq;              /* PSRAM满帧标志序列 */
	unsigned int psram_full_flag_seq_size;                /* PSRAM满帧标志序列长度 */
	struct regval_list *normal_mode_seq;                  /* 普通模式(全分辨率)序列 */
	unsigned int normal_mode_seq_size;                    /* 普通模式序列长度 */
};

/* Sensor read/write operations - abstracts I2C access */
struct sensor_rw_ops {
	int (*write_array)(struct v4l2_subdev *sd, const struct regval_list *regs, int size);
	int (*reset)(struct v4l2_subdev *sd);
};

/* Forward declaration */
struct ae_calculation_result;

/* AE readback sequences for different modes */
struct sensor_ae {
	struct regval_list *expo_seq;    /* 曝光寄存器读取序列 */
	struct regval_list *gain_seq;    /* 增益寄存器读取序列 */
	struct ae_calculation_result *info;  /* AE计算结果 */
};

/* AE ligature - bridges full and preroll AE information */
struct ae_ligature {
	struct sensor_ae *full;          /* 全分辨率模式的AE信息 */
	struct sensor_ae *preroll;       /* 预录模式的AE信息 */
};

/* Preroll operations - callbacks for preroll state machine */
struct preroll_ops {
	int (*psram_write)(struct v4l2_subdev *sd, struct sensor_preroll_cfg *cfg);
	int (*psram_readback)(struct v4l2_subdev *sd, struct sensor_preroll_cfg *cfg);
	int (*normal_mode)(struct v4l2_subdev *sd, struct sensor_preroll_cfg *cfg);
};

/* Preroll device - top-level preroll state container */
struct preroll_dev {
	const struct preroll_seq_list *seq_list;
	const struct sensor_rw_ops *rw_ops;
	const struct preroll_ops *ops;
	struct ae_ligature *ae;
	struct psram_readback_state *psram_state;
};

/* Forward declaration of global preroll device */
static struct preroll_dev g_cv4003_preroll;

#ifndef fix_point_div_32
static uint32_t fix_point_div_32(uint8_t q, uint32_t a, uint32_t b)
{
	if (b == 0)
		return 0;
	return (uint32_t)div_u64((uint64_t)a << q, b);
}
#endif

#ifndef fix_point_mult2_32
static uint32_t fix_point_mult2_32(uint8_t q, uint32_t a, uint32_t b)
{
	return ((uint64_t)a * b) >> q;
}
#endif

// Q16 fixed-point arithmetic macros
#define Q16_ONE              (1u << 16)
#define Q16_FROM_INT(x)      ((int32_t)((x) << 16))
#define Q16_TO_INT_RN(x_q16) ((int32_t)((((int64_t)(x_q16)) + (1<<15)) >> 16))  /* Round to integer */
/* For gain calculation, use this macro to ensure proper rounding */
#define Q16_TO_GAIN_INT(x_q16) ((uint32_t)((((uint64_t)(x_q16)) + (1<<15)) >> 16))
#define Q16_INT_PART(x)   ((uint32_t)(x) >> 16)
#define Q16_FRAC_PART(x)  (((uint64_t)((uint32_t)(x) & 0xFFFF) * 1000000) >> 16)  /* 6 decimal places */

#define Q16_DIV(a, b)  ((int32_t)fix_point_div_32(16, (uint32_t)(a), (uint32_t)(b)))
#define Q16_MULT(a, b)  ((int32_t)fix_point_mult2_32(16, (uint32_t)(a), (uint32_t)(b)))

#if PREROLL_RAW8
#ifdef PSRAM_OPI
static struct regval_list cv4003iot_preroll_1280x720_5fps_write_opi_psram[] = {
	{0x3010, 0x01},
	{0x3011, 0x01},
	{0x3017, 0x32},
	{0x301C, 0x40},  // [19:0]  FRAME_LENGTH        = 09C40(dec:40000)
	{0x301D, 0x9C},
	{0x301E, 0x00},
	{0x3020, 0x06},  // [15:0]  LINE_LENGTH         = 0106(dec:262)
	{0x3021, 0x01},
	{0x3029, 0x01},
	{0x302A, 0x01},
	{0x302C, 0x01},
	{0x3034, 0x04},
	{0x3035, 0x00},
	{0x3036, 0xD0},
	{0x3037, 0x02},
	{0x3038, 0x50},
	{0x3039, 0x00},
	{0x303A, 0x00},
	{0x303B, 0x05},
	{0x305C, 0x01},
	{0x30D0, 0x01},
	{0x30D1, 0xa0},
	{0x30D2, 0xa0},
	{0x30D3, 0x50},
	{0x30D4, 0x02},
	{0x30D5, 0x08},
	{0x3139, 0x01},
	{0x3151, 0x01},
	{0x3206, 0x01},
	{0x3218, 0x01},
	{0x32D2, 0x00},  // [10:0]  PS_WR_ADDR_OFST     = 000(dec:0)
	{0x32D3, 0x00},
	{0x330C, 0x90},
	{0x330D, 0x00},
	{0x330E, 0x80},
	{0x330F, 0x04},
	{0x3310, 0x49},
	{0x3311, 0x00},
	{0x3312, 0x46},
	{0x3313, 0x02},
	{0x335C, 0x03},
	{0x335D, 0x03},
	{0x337C, 0x08},  // [10:0]  BLK_STAX            = 008(dec:8)
	{0x337D, 0x00},
	{0x337E, 0x16},  // [5:0]   UNIT_SIZEX          = 16(dec:22)
	{0x3380, 0x08},  // [11:0]  BLK_STAY            = 008(dec:8)
	{0x3381, 0x00},
	{0x3382, 0x50},  // [7:0]   UNIT_SIZEY          = 50(dec:80)
	{0x3514, 0x05},
	{0x3515, 0x11},
	{0x3517, 0x10},
	{0x3518, 0x1C},
	{0x351E, 0x0B},
	{0x362E, 0xAA},
	{0x366E, 0x01},
	{0x36B6, 0xAA},
	{0x3703, 0x01},
	{0x3808, 0x8c},  // [7:0]   PLL_MUL_NUM_POST    = 8C(dec:140)
	{0x380A, 0x01},  // [3:0]   PLL_DIV_NUM_POST    = 1(dec:1)
	{0x3814, 0x02},
	{0x3815, 0x00},
	{0x3827, 0x00},
	{0x3829, 0x00},
	{0x394A, 0x06},
	{0x394B, 0x00},
	{0x3953, 0x10},
	{0x3953, 0x30},
	{0x32D8, 0xFF},  // [27:0]  PS_WR_ADDR_MAX
	{0x32D9, 0x1F},
	{0x32DA, 0xFD},
	{0x32DB, 0x00},
	{0x3308, 0xB0},//AE_TARGET
	{0x3309, 0x00},
	{0x385A, 0x03},
	{0x3204, 0x10},
	{0x3673, 0x00},
	//{0x3000, 0x00},
};

static struct regval_list cv4003iot_init_regs_1280X720_30fps_read_opi_psram_to_mipi[] = {
	{0x3010, 0x01},
	{0x3011, 0x01},
	{0x3017, 0x32},
	{0x301C, 0x08},  // [19:0]  FRAME_LENGTH        = 00640(dec:1600)
	{0x301D, 0x07},
	{0x301E, 0x00},
	{0x3020, 0xCC},  // [15:0]  LINE_LENGTH         = 00B6(dec:182)
	{0x3021, 0x01},
	{0x3029, 0x01},
	{0x302A, 0x01},
	{0x302C, 0x01},
	{0x3034, 0x04},
	{0x3035, 0x00},
	{0x3036, 0xD0},
	{0x3037, 0x02},
	{0x3038, 0x50},
	{0x3039, 0x00},
	{0x303A, 0x00},
	{0x303B, 0x05},
	{0x305C, 0x01},
	{0x3218, 0x01},
	{0x32D2, 0x00},  // [10:0]  PS_WR_ADDR_OFST     = 000(dec:0)
	{0x32D3, 0x00},
	{0x32E5, 0x03},
	{0x32F0, 0xD0},
	{0x32F1, 0x02},
	{0x32F2, 0x00},
	{0x32F3, 0x05},
	{0x3418, 0x77},
	{0x3419, 0x00},
	{0x341A, 0x37},
	{0x341B, 0x00},
	{0x341C, 0x37},
	{0x341D, 0x00},
	{0x341E, 0xE7},
	{0x341F, 0x00},
	{0x3420, 0x37},
	{0x3421, 0x00},
	{0x3422, 0x67},
	{0x3423, 0x00},
	{0x3424, 0x37},
	{0x3425, 0x00},
	{0x3426, 0x57},
	{0x3427, 0x00},
	{0x3428, 0x2F},
	{0x3429, 0x00},
	{0x3808, 0x43},  // [7:0]   PLL_MUL_NUM_POST    = 8C(dec:140)
	{0x380A, 0x01},  // [3:0]   PLL_DIV_NUM_POST    = 1(dec:1)
	{0x3814, 0x02},
	{0x3815, 0x00},
	{0x3827, 0x00},
	{0x3829, 0x00},
	{0x394A, 0x06},
	{0x394B, 0x00},
	{0x3953, 0x10},
	{0x3953, 0x30},
	{0x32D8, 0xFF},  // [27:0]  PS_WR_ADDR_MAX
	{0x32D9, 0x3F},
	{0x32DA, 0x38},
	{0x32DB, 0x00},
	{0x32E8, 0x00},  // [27:0]  PS_RD_ADDR_STA
	{0x32E9, 0x00},
	{0x32EA, 0x00},
	{0x32EB, 0x00},
	{0x32EC, 0x00},  // [27:0]  PS_RD_ADDR_END
	{0x32ED, 0x40},
	{0x32EE, 0x38},
	{0x32EF, 0x00},
	{0x3478, 0x00},
	//{0x3000, 0x00},
};
#elif defined(PSRAM_QPI)
static struct regval_list cv4003iot_preroll_1280x720_5fps_write_opi_psram[] = {
	{0x3000, 0x01},
	{0x3010, 0x01},
	{0x3011, 0x01},
	{0x3017, 0x02},
	{0x301C, 0xF2},  // [19:0]  FRAME_LENGTH        = 031F2(dec:12786)
	{0x301D, 0x31},
	{0x301E, 0x00},
	{0x3020, 0x91},  // [15:0]  LINE_LENGTH         = 0291(dec:657)
	{0x3021, 0x02},
	{0x3029, 0x01},
	{0x302A, 0x01},
	{0x302C, 0x01},
	{0x3034, 0x04},
	{0x3035, 0x00},
	{0x3036, 0xD0},
	{0x3037, 0x02},
	{0x3038, 0x50},
	{0x3039, 0x00},
	{0x303A, 0x00},
	{0x303B, 0x05},
	{0x305C, 0x01},
	{0x30A1, 0x00},
	{0x30D0, 0x01},
	{0x3139, 0x01},
	{0x3151, 0x01},
	{0x3206, 0x01},
	{0x3218, 0x01},
	{0x330C, 0x90},
	{0x330D, 0x00},
	{0x330E, 0x80},
	{0x330F, 0x04},
	{0x3310, 0x49},
	{0x3311, 0x00},
	{0x3312, 0x46},
	{0x3313, 0x02},
	{0x335C, 0x03},
	{0x335D, 0x03},
	{0x337C, 0x08},  // [10:0]  BLK_STAX            = 008(dec:8)
	{0x337D, 0x00},
	{0x337E, 0x16},  // [5:0]   UNIT_SIZEX          = 16(dec:22)
	{0x3380, 0x08},  // [11:0]  BLK_STAY            = 008(dec:8)
	{0x3381, 0x00},
	{0x3382, 0x50},  // [7:0]   UNIT_SIZEY          = 50(dec:80)
	{0x3538, 0x01},
	{0x35BC, 0x01},
	{0x362E, 0xAA},
	{0x366E, 0x01},
	{0x36B6, 0xAA},
	{0x3703, 0x01},
	{0x3808, 0x38},  // [7:0]   PLL_MUL_NUM_POST    = 38(dec:56)
	{0x32D8, 0xFF},  // [27:0]  PS_WR_ADDR_MAX  //64Mbit容量，存9frame
	{0x32D9, 0x8F},
	{0x32DA, 0x7E},
	{0x32DB, 0x00},
	{0x3308, 0xB0},//AE_TARGET
	{0x3309, 0x00},
	{0x385A, 0x03},
	{0x3204, 0x10},
	{0x3673, 0x00},
	{0x360C, 0x01},
	{0x360E, 0x01},
	{0x351E, 0x21},
	{0x3515, 0x05},
	{0x38AD, 0x11},
	//{0x3000, 0x00}, //stream on
};
//QPI
static struct regval_list cv4003iot_init_regs_1280X720_30fps_read_opi_psram_to_mipi[] = {
	{0x3000, 0x01},
	{0x3010, 0x01},
	{0x3011, 0x01},
	{0x3017, 0x02},
	{0x32E7, 0x22},
	{0x32F4, 0x45},
	{0x32F5, 0x00},
	{0x3029, 0x01},
	{0x302A, 0x01},
	{0x302C, 0x01},
	{0x3034, 0x04},
	{0x3035, 0x00},
	{0x3036, 0xD0},
	{0x3037, 0x02},
	{0x3038, 0x50},
	{0x3039, 0x00},
	{0x303A, 0x00},
	{0x303B, 0x05},
	{0x305C, 0x01},
	{0x30A1, 0x00},
	{0x30D0, 0x01},
	{0x3139, 0x01},
	{0x3151, 0x01},
	{0x3206, 0x01},
	{0x3218, 0x01},
	{0x32E5, 0x03},
	{0x32F0, 0xD0},
	{0x32F1, 0x02},
	{0x32F2, 0x00},
	{0x32F3, 0x05},
	{0x3418, 0x47},
	{0x3419, 0x00},
	{0x341A, 0x0F},
	{0x341B, 0x00},
	{0x341C, 0x0F},
	{0x341D, 0x00},
	{0x341E, 0x37},
	{0x341F, 0x00},
	{0x3420, 0x0F},
	{0x3421, 0x00},
	{0x3422, 0x1F},
	{0x3423, 0x00},
	{0x3424, 0x0F},
	{0x3425, 0x00},
	{0x3426, 0x17},
	{0x3427, 0x00},
	{0x3428, 0x0F},
	{0x3429, 0x00},
	{0x3442, 0x02},
	{0x3808, 0x38},  // [7:0]   PLL_MUL_NUM_POST    = 38(dec:56)
	{0x32D8, 0xFF},  // [27:0]  PS_WR_ADDR_MAX  //64Mbit容量，存9frame
	{0x32D9, 0xFF},
	{0x32DA, 0x7F},
	{0x32DB, 0x00},
	{0x32E8, 0x00},  // [27:0]  PS_RD_ADDR_STA
	{0x32E9, 0x00},
	{0x32EA, 0x00},
	{0x32EB, 0x00},
	{0x32EC, 0xFF},  // [27:0]  PS_RD_ADDR_END
	{0x32ED, 0x8F},
	{0x32EE, 0x7F},
	{0x32EF, 0x00},
	{0x3478, 0x00},
	//{0x3000, 0x00},
};
#endif
#endif

static struct regval_list sensor_2560x1440p15_raw10_regs[] = {
/*CV4003_2560x1440_AA_30F_2L_MIPI_852M*/
	{0x300D, 0x01},
	{0x300E, 0x00},
	{0x30A8, 0x05},
	{0x3204, 0x40},
	{0x3478, 0x00},
	{0x310C, 0x64},
	{0x3134, 0x01},
	{0x326c, 0xdc},
	{0x326e, 0x24},
	{0x3154, 0x11},
	{0x31BC, 0x40},
	{0x31D5, 0x03},
	{0x31D6, 0x04},
	{0x3164, 0x09},
	{0x385A, 0x03},
	{0x38AD, 0x11},
	{0x3638, 0x02},
	{0x3639, 0x00},
	{0x351F, 0x32},
	{0x3527, 0x05},

	//MIPI 996Mbps 30fps
	{0x3808, 0x53},
	{0x380A, 0x02},
	{0x301C, 0x7A},
	{0x301D, 0x10},
	{0x301E, 0x00},

	//MIPI GT
	{0x3418, 0x7F},
	{0x341A, 0x3F},
	{0x341C, 0x3F},
	{0x341E, 0x07},
	{0x3420, 0x3F},
	{0x3422, 0x77},
	{0x3424, 0x3F},
	{0x3426, 0x67},
	{0x3428, 0x37},
	{0x341F, 0x01},

	{0x3020, 0x89},
	{0x3021, 0x01},

	{0x301C, 0x20},
	{0x301D, 0x1c},
	{0x301E, 0x00},

	{0x3808, 0x47},

	//{0x3000, 0x00}, //stream on
};

static struct regval_list sensor_2560x1440p30_raw10_regs[] = {
/*CV4003_2560x1440_AA_30F_2L_MIPI_852M*/
	{0x300D, 0x01},
	{0x300E, 0x00},
	{0x30A8, 0x05},
	{0x3204, 0x40},
	{0x3478, 0x00},
	{0x310C, 0x64},
	{0x3134, 0x01},
	{0x326c, 0xdc},
	{0x326e, 0x24},
	{0x3154, 0x11},
	{0x31BC, 0x40},
	{0x31D5, 0x03},
	{0x31D6, 0x04},
	{0x3164, 0x09},
	{0x385A, 0x03},
	{0x38AD, 0x11},
	{0x3638, 0x02},
	{0x3639, 0x00},
	{0x351F, 0x32},
	{0x3527, 0x05},

	//MIPI 996Mbps 30fps
	{0x3808, 0x53},
	{0x380A, 0x02},
	{0x301C, 0x7A},
	{0x301D, 0x10},
	{0x301E, 0x00},

	//MIPI GT
	{0x3418, 0x7F},
	{0x341A, 0x3F},
	{0x341C, 0x3F},
	{0x341E, 0x07},
	{0x3420, 0x3F},
	{0x3422, 0x77},
	{0x3424, 0x3F},
	{0x3426, 0x67},
	{0x3428, 0x37},
	{0x341F, 0x01},

	{0x3020, 0x89},
	{0x3021, 0x01},

	{0x301C, 0x10},
	{0x301D, 0x0E},
	{0x301E, 0x00},

	{0x3808, 0x47},

	//{0x3000, 0x00}, //stream on
};

#if CFG_640_360_120FPS_RAW8
/*CV4003_640x360 2L MIPI, raw8 based on vendor 180F ini, vts adjusted to 1296 for 120fps (PLL 720Mbps)*/
static struct regval_list sensor_640x360p120_raw8_regs[] = {
	{0x300D, 0x01},
	{0x300E, 0x00},
	{0x3010, 0x01},
	{0x3011, 0x01},
	{0x301C, 0x10},  /* FRAME_LENGTH = 0x510 = 1296 (vts) for 120fps */
	{0x301D, 0x05},
	{0x301E, 0x00},
	{0x3020, 0x21},
	{0x3021, 0x01},
	{0x3029, 0x01},
	{0x302A, 0x01},
	{0x302C, 0x02},
	{0x3034, 0x02},
	{0x3035, 0x00},
	{0x3036, 0x68},
	{0x3037, 0x01},
	{0x3038, 0x28},
	{0x3039, 0x00},
	{0x303A, 0x80},
	{0x303B, 0x02},
	{0x305C, 0x01},
	{0x3068, 0x61},
	{0x3083, 0x04},
	{0x3139, 0x01},
	{0x3151, 0x01},
	{0x330C, 0x48},
	{0x330D, 0x00},
	{0x330E, 0x40},
	{0x330F, 0x02},
	{0x3310, 0x24},
	{0x3311, 0x00},
	{0x3312, 0x23},
	{0x3313, 0x01},
	{0x337C, 0x14},
	{0x337D, 0x00},
	{0x337E, 0x0A},
	{0x3380, 0x04},
	{0x3381, 0x00},
	{0x3382, 0x28},
	{0x3418, 0x6F},
	{0x3419, 0x00},
	{0x341A, 0x2F},
	{0x341B, 0x00},
	{0x341C, 0x2F},
	{0x341D, 0x00},
	{0x341E, 0xBF},
	{0x341F, 0x00},
	{0x3420, 0x2F},
	{0x3421, 0x00},
	{0x3422, 0x57},
	{0x3423, 0x00},
	{0x3424, 0x2F},
	{0x3425, 0x00},
	{0x3426, 0x4F},
	{0x3427, 0x00},
	{0x3428, 0x27},
	{0x3429, 0x00},
	{0x3440, 0x03},
	{0x356F, 0x44},
	{0x3574, 0x44},
	{0x3575, 0x44},
	{0x3576, 0x44},
	{0x3577, 0x44},
	{0x3589, 0x07},
	{0x3594, 0x07},
	{0x3595, 0x07},
	{0x3596, 0x07},
	{0x3597, 0x07},
	{0x3598, 0x07},
	{0x3599, 0x07},
	{0x359A, 0x07},
	{0x359B, 0x07},
	{0x362E, 0xAE},
	{0x366E, 0x01},
	{0x36B6, 0xAE},
	{0x3703, 0x01},
	{0x3808, 0x3c},
	{0x3478, 0x00},
	{0x3000, 0x00}, //stream on
};
#endif

#if CFG_1280_720_80FPS_RAW8
static struct regval_list sensor_1280x720p80_raw8_regs[] = {
	{0x300D, 0x01},
	{0x300E, 0x00},
	{0x301C, 0x08},  // [19:0]  FRAME_LENGTH
	{0x301D, 0x07},
	{0x301E, 0x00},
	{0x3020, 0x23},  // [15:0]  LINE_LENGTH         = 0121(dec:289)
	{0x3021, 0x01},
	{0x3029, 0x01},
	{0x302A, 0x01},
	{0x302C, 0x01},
	{0x3034, 0x04},
	{0x3035, 0x00},
	{0x3036, 0xD0},
	{0x3037, 0x02},
	{0x3038, 0x50},
	{0x3039, 0x00},
	{0x303A, 0x00},
	{0x303B, 0x05},
	{0x305C, 0x01},
	{0x3068, 0x61},
	{0x3139, 0x01},
	{0x3151, 0x01},
	{0x330C, 0x90},
	{0x330D, 0x00},
	{0x330E, 0x80},
	{0x330F, 0x04},
	{0x3310, 0x49},
	{0x3311, 0x00},
	{0x3312, 0x46},
	{0x3313, 0x02},
	{0x337C, 0x08},
	{0x337D, 0x00},
	{0x337E, 0x16},
	{0x3380, 0x08},
	{0x3381, 0x00},
	{0x3382, 0x50},
	{0x3440, 0x03},
	{0x356F, 0x44},
	{0x3574, 0x44},
	{0x3575, 0x44},
	{0x3576, 0x44},
	{0x3577, 0x44},
	{0x3589, 0x07},
	{0x3594, 0x07},
	{0x3595, 0x07},
	{0x3596, 0x07},
	{0x3597, 0x07},
	{0x3598, 0x07},
	{0x3599, 0x07},
	{0x359A, 0x07},
	{0x359B, 0x07},
	{0x362E, 0xAA},
	{0x366E, 0x01},
	{0x36B6, 0xAA},
	{0x3703, 0x01},
	{0x3808, 0x38},  // [7:0]   PLL_MUL_NUM_POST
	{0x3478, 0x00},
	{0x3000, 0x00}, //stream on
};
#endif

static struct regval_list cv4003iot_config_psram_set_final_addr[] = {
	// PSRAM addr max.1280 x 720 9frames
	{cv4003_PSRAM_WR_ADDR_MAX_L, 0xFF},  // [27:0]  PS_WR_ADDR_MAX  //8MB容量)
	{cv4003_PSRAM_WR_ADDR_MAX_M, 0xFF},  // size = 1280 x 720 x 72 - 1
	{cv4003_PSRAM_WR_ADDR_MAX_H, 0x7F},
	{cv4003_PSRAM_WR_ADDR_MAX_EH, 0x00},
};

static struct regval_list cv4003iot_config_psram_rd_start_addr[] = {
	{cv4003_PSRAM_RD_ADDR_STA_L, 0x00},
	{cv4003_PSRAM_RD_ADDR_STA_M, 0x00},
	{cv4003_PSRAM_RD_ADDR_STA_H, 0x00},
	{cv4003_PSRAM_RD_ADDR_STA_EH, 0x00},
};

static struct regval_list cv4003iot_config_psram_rd_end_addr[] = {
	{cv4003_PSRAM_RD_ADDR_END_L, 0x00},
	{cv4003_PSRAM_RD_ADDR_END_M, 0x00},
	{cv4003_PSRAM_RD_ADDR_END_H, 0x00},
	{cv4003_PSRAM_RD_ADDR_END_EH, 0x00},
};

static struct regval_list cv4003iot_config_regs_motion_detection[] =  {
	{0x335F, 0x01},
	{0x336D, 0x02},
};

static struct regval_list cv4003iot_psram_full_flag_seq[] = {
	{0x335B, 0x01}, //MD 功能 ON
	{0x3390, 0x00}, //SAD OFF
	{0x3369, 0x02}, //常时 Motion
	{0x33C4, 0xFF}, //帧间灰度差灵敏度设为最低 ↓
	{0x33C5, 0xFF},
	{0x33C6, 0xFF},
	{0x33C7, 0xFF},
	{0x33C8, 0xFF},
	{0x33C9, 0xFF},
	{0x33CA, 0xFF},
	{0x33CB, 0xFF},
	{0x33CC, 0xFF},
	{0x33CD, 0xFF},
	{0x33CE, 0xFF},
	{0x33CF, 0xFF},
	{0x33d0, 0xFF},
	{0x33d1, 0xFF},
	{0x33d2, 0xFF},
	{0x33d3, 0xFF},
	{0x33d4, 0xFF},
	{0x33d5, 0xFF},
	{0x33d6, 0xFF},
	{0x33d7, 0xFF},
	{0x33d8, 0xFF},
	{0x33d9, 0xFF},
	{0x33da, 0xFF},
	{0x33db, 0xFF},
	{0x33dc, 0xFF},
	{0x33dd, 0xFF},
	{0x33de, 0xFF},
	{0x33df, 0xFF},
	{0x33e0, 0xFF},
	{0x33e1, 0xFF},
	{0x33e2, 0xFF},
	{0x33e3, 0xFF},
	{0x33e4, 0xFF},
	{0x33e5, 0xFF},
	{0x33e6, 0xFF},
	{0x33e7, 0xFF}, //帧间灰度差灵敏度设为最低 ↑
	{CV4003_REG_PSRAM_MAX_FRAMES, 0x08}, //预录存多少帧，这里就设多少，现在设的 9 帧
};

static struct sensor_win_size sensor_full_formats[] = {
	{
		.width = 2560,
		.height = 1440,
		.hts = 393,
		.vts = 7200,
		.fps_fixed = 30,
		.pclk = 42444000,
		.intg_min = 1 << 4,
		.intg_max = (7200 - 0) << 4,
		.gain_min = 1 << 4,
		.gain_max = 512 << 4,
		.regs	  = sensor_2560x1440p30_raw10_regs,
		.regs_size = ARRAY_SIZE(sensor_2560x1440p30_raw10_regs),
	},
};

static struct sensor_win_size sensor_preroll_formats[] = {
#ifdef PSRAM_OPI
	{
		.width = 1280,
		.height = 720,
		.hts = 262,
		.vts = 40000,
		.fps_fixed = 5,
		.pclk = 52400000,
		.intg_min = 5 << 4,
		.intg_max = (40000 - 1) << 4,
		.gain_min = 1 << 4,
		.gain_max = 64 << 4,
		.regs	  = cv4003iot_preroll_1280x720_5fps_write_opi_psram,
		.regs_size = ARRAY_SIZE(cv4003iot_preroll_1280x720_5fps_write_opi_psram),
	},
#elif defined(PSRAM_QPI)
	{
		.width = 1280,
		.height = 720,
		.hts = 657,
		.vts = 12786,
		.fps_fixed = 5,
		.pclk = 42002010,
		.intg_min = 5 << 4,
		.intg_max = (12786 - 1) << 4,
		.gain_min = 1 << 4,
		.gain_max = 64 << 4,
		.regs	  = cv4003iot_preroll_1280x720_5fps_write_opi_psram,
		.regs_size = ARRAY_SIZE(cv4003iot_preroll_1280x720_5fps_write_opi_psram),
	},
#endif
};

/*
 * Window sizes for various resolutions
 */
static struct sensor_win_size sensor_win_sizes[] = {
	{
		.width = 2560,
		.height = 1440,
		.hoffset = 0,
		.voffset = 0,
		.hts = 393,
		.vts = 7200,
		.pclk = 42444000,
		.mipi_bps = 852*1000*1000,
		.fps_fixed = 15,
		.bin_factor = 1,
		.intg_min = 2 << 4,
		.intg_max = (7200 - 8) << 4,
		.gain_min = 1 << 4,
		.gain_max = 512 << 4,
		.regs = sensor_2560x1440p15_raw10_regs,
		.regs_size = ARRAY_SIZE(sensor_2560x1440p15_raw10_regs),
		.set_size = NULL,
	},

	{
		.width = 2560,
		.height = 1440,
		.hoffset = 0,
		.voffset = 0,
		.hts = 393,
		.vts = 3600,
		.pclk = 42444000,
		.mipi_bps = 852*1000*1000,
		.fps_fixed = 30,
		.bin_factor = 1,
		.intg_min = 2 << 4,
		.intg_max = (3600 - 8) << 4,
		.gain_min = 1 << 4,
		.gain_max = 512 << 4,
		.regs = sensor_2560x1440p30_raw10_regs,
		.regs_size = ARRAY_SIZE(sensor_2560x1440p30_raw10_regs),
		.set_size = NULL,
	},

#ifdef PSRAM_OPI
	{
		.width = 1280,
		.height = 720,
		.hoffset = 0,
		.voffset = 0,
		.hts = 460,
		.vts = 1800,
		.pclk = 24840000,
		.mipi_bps = 402*1000*1000,
		.fps_fixed = 30,
		.bin_factor = 1,
		.intg_min = 1 << 4,
		.intg_max = (1800 - 1) << 4,
		.gain_min = 1 << 4,
		.gain_max = 64 << 4,
		.regs = cv4003iot_init_regs_1280X720_30fps_read_opi_psram_to_mipi,
		.regs_size = ARRAY_SIZE(cv4003iot_init_regs_1280X720_30fps_read_opi_psram_to_mipi),
		.set_size = NULL,
	},
#elif defined(PSRAM_QPI)
	{
		.width = 1280,
		.height = 720,
		.hoffset = 0,
		.voffset = 0,
		.hts = 393,
		.vts = 5600,
		.pclk = 66024000,
		.mipi_bps = 672*1000*1000,
		.fps_fixed = 30,
		.bin_factor = 1,
		.intg_min = 1 << 4,
		.intg_max = (1800 - 1) << 4,
		.gain_min = 1 << 4,
		.gain_max = 64 << 4,
		.regs = cv4003iot_init_regs_1280X720_30fps_read_opi_psram_to_mipi,
		.regs_size = ARRAY_SIZE(cv4003iot_init_regs_1280X720_30fps_read_opi_psram_to_mipi),
		.set_size = NULL,
	},
#endif

#if CFG_640_360_120FPS_RAW8
	{
		.width = 640,
		.height = 360,
		.hoffset = 0,
		.voffset = 0,
		.hts = 289,
		.vts = 1296,
		.pclk = 44945280,
		.mipi_bps = 720*1000*1000,
		.fps_fixed = 120,
		.bin_factor = 1,
		.intg_min = 2 << 4,
		.intg_max = (1296 - 8) << 4,
		.gain_min = 1 << 4,
		.gain_max = 512 << 4,
		.regs = sensor_640x360p120_raw8_regs,
		.regs_size = ARRAY_SIZE(sensor_640x360p120_raw8_regs),
		.set_size = NULL,
	},
#endif

#if CFG_1280_720_80FPS_RAW8
	{
		.width = 1280,
		.height = 720,
		.hoffset = 0,
		.voffset = 0,
		.hts = 291,
		.vts = 1800,
		.pclk = 41904000,
		.mipi_bps = 672*1000*1000,
		.fps_fixed = 80,
		.bin_factor = 1,
		.intg_min = 2 << 4,
		.intg_max = (1800 - 8) << 4,
		.gain_min = 1 << 4,
		.gain_max = 512 << 4,
		.regs = sensor_1280x720p80_raw8_regs,
		.regs_size = ARRAY_SIZE(sensor_1280x720p80_raw8_regs),
		.set_size = NULL,
	},
#endif
};

#define N_WIN_SIZES (ARRAY_SIZE(sensor_win_sizes))

/*
 * Named sequences encapsulated for preroll infrastructure
 * Extracted from scattered direct register writes for better maintainability
 */

/* Stream on/off sequences */
static struct regval_list cv4003_stream_on_seq[] = {
	{0x3000, 0x00},  // stream on
};

static struct regval_list cv4003_stream_off_seq[] = {
	{0x3000, 0x01},  // stream off
};

/* Interrupt configuration sequence */
static struct regval_list cv4003_interrupt_seq[] = {
	{0x3068, 0x45},  // PSRAM full from VSYNC interrupt
};

/* AE readback sequences for full mode */
static struct regval_list cv4003_full_expo_read_seq[] = {
	{EXP_HIGH_FULL, 0x00},
	{EXP_MID_FULL, 0x00},
	{EXP_LOW_FULL, 0x00},
};

static struct regval_list cv4003_full_gain_read_seq[] = {
	{DGAIN_LOW_FULL, 0x00},
	{DGAIN_HIGH_FULL, 0x00},
	{AGAIN_FULL, 0x00},
};

/* AE readback sequences for preroll mode */
static struct regval_list cv4003_preroll_expo_read_seq[] = {
	{EXP_HIGH_PRERECORD, 0x00},
	{EXP_MID_PRERECORD, 0x00},
	{EXP_LOW_PRERECORD, 0x00},
};

static struct regval_list cv4003_preroll_gain_read_seq[] = {
	{DGAIN_LOW_PRERECORD, 0x00},
	{DGAIN_HIGH_PRERECORD, 0x00},
	{AGAIN_PRERECORD, 0x00},
};

static struct regval_list sensor_default_regs[] = {
};

/*
 * Here we'll try to encapsulate the changes for just the output
 * video format.
 *
 */

static struct regval_list sensor_fmt_raw[] = {

};

static int cv4003_sensor_write_array(struct v4l2_subdev *sd, const struct regval_list *regs, int array_size)
{
	struct cci_driver *cci_drv = v4l2_get_subdev_hostdata(sd);
	int ret = 0, i = 0, len = 1;
	unsigned char data[32] = {0};

	if (!regs)
		return -EINVAL;

	while (i < array_size) {
		len = 1;
		if (regs->addr == REG_DLY) {
			usleep_range(regs->data * 1000, regs->data * 1000 + 100);
		} else {
			ret = sensor_write(sd, regs->addr, regs->data);
			if (ret < 0) {
				sensor_err("sensor write array error, array_size %d!\n", array_size);
				return -1;
			}
		}
		i += len;
		regs += len;
	}
	return 0;
}

static int sensor_g_exp(struct v4l2_subdev *sd, __s32 *value)
{
	struct sensor_info *info = to_state(sd);
	*value = info->exp;
	sensor_dbg("sensor_get_exposure = %d\n", info->exp);
	return 0;
}

static int cv4003_sensor_vts;
static int CV4003_fps_change_flag;
static int sensor_s_exp(struct v4l2_subdev *sd, unsigned int exp_val)
{
	struct sensor_info *info = to_state(sd);
	unsigned int frame_length = 0;
	data_type frame_length_tmp = 0;

	unsigned int shutter0 = 0;
	unsigned int shutter0_high = 0, shutter0_mid = 0, shutter0_low = 0;

	sensor_read(sd, 0x301E, &frame_length_tmp);
	frame_length = frame_length_tmp << 16;
	sensor_read(sd, 0x301D, &frame_length_tmp);
	frame_length |= frame_length_tmp << 8;
	sensor_read(sd, 0x301C, &frame_length_tmp);
	frame_length |= frame_length_tmp;

	shutter0 = frame_length - (exp_val >> 4);

	if (shutter0 <= 5)
		shutter0 = 5;

	shutter0_low =  (unsigned char)((0x0000ff & shutter0));
	shutter0_mid =  (unsigned char)((0x00ff00 & shutter0) >> 8);
	shutter0_high = (unsigned char)((0x0f0000 & shutter0) >> 16);

	sensor_write(sd, EXP_LOW_FULL, shutter0_low);
	sensor_write(sd, EXP_MID_FULL, shutter0_mid);
	sensor_write(sd, EXP_HIGH_FULL, shutter0_high);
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

static unsigned int Tab_SensorRegToGain[250] = {
	64, 64, 64, 64, 65,
	65, 65, 65, 66, 66,
	66, 66, 67, 67, 67,
	67, 68, 68, 68, 69,
	69, 69, 70, 70, 70,
	70, 71, 71, 71, 72,
	72, 72, 73, 73, 73,
	74, 74, 74, 75, 75,
	75, 76, 76, 76, 77,
	77, 78, 78, 78, 79,
	79, 79, 80, 80, 81,
	81, 81, 82, 82, 83,
	83, 84, 84, 84, 85,
	85, 86, 86, 87, 87,
	88, 88, 89, 89, 90,
	90, 91, 91, 92, 92,
	93, 93, 94, 94, 95,
	95, 96, 96, 97, 98,
	98, 99, 99, 100, 101,
	101, 102, 103, 103, 104,
	105, 105, 106, 107, 107,
	108, 109, 109, 110, 111,
	112, 113, 113, 114, 115,
	116, 117, 117, 118, 119,
	120, 121, 122, 123, 124,
	125, 126, 126, 128, 129,
	130, 131, 132, 133, 134,
	135, 136, 137, 138, 140,
	141, 142, 143, 144, 146,
	147, 148, 150, 151, 153,
	154, 156, 157, 159, 160,
	162, 163, 165, 167, 168,
	170, 172, 174, 176, 178,
	180, 182, 184, 186, 188,
	190, 192, 195, 197, 199,
	202, 204, 207, 210, 212,
	215, 218, 221, 224, 227,
	230, 234, 237, 240, 244,
	248, 252, 256, 260, 264,
	268, 273, 277, 282, 287,
	292, 297, 303, 309, 315,
	321, 327, 334, 341, 348,
	356, 364, 372, 380, 390,
	399, 409, 420, 431, 442,
	455, 468, 481, 496, 512,
	528, 546, 564, 585, 606,
	630, 655, 682, 712, 744,
	780, 819, 862, 910, 963,
	1024, 1092, 1170, 1260, 1365,
	1489, 1638, 1820, 2048, 0XFFFF
};

static int clip_xyd(int gain)
{
	int ret_gain = 0;

	if (gain < 64) {
		ret_gain = 64;
	} else if (gain > 64 * 16) {
		ret_gain = 64 * 16;
	} else {
		ret_gain = gain;
	}
	return ret_gain;
}

static int setSensorGain(struct v4l2_subdev *sd, int gain)
{
	// 1x gain = 64
	//
	//struct sensor_info *info = to_state(sd);
	int i;
	int again;
	int dgain = 64;

	// m_gain =gain;
	for (i = 0; i < 248; i++) {
		if ((Tab_SensorRegToGain[i] <= gain) && (Tab_SensorRegToGain[i + 1] >= gain))
			break;
	}
	again = i;

	// Dgain
	dgain = clip_xyd(gain >> 5);

	//(Linear mode): Gain
	sensor_write(sd, 0x3118, again);			//set again
	sensor_write(sd, 0x311c, dgain & 0xff);		//set Dgain
	sensor_write(sd, 0x311d, dgain >> 8);		//set Dgain

	return 0;
}

static int sensor_s_gain(struct v4l2_subdev *sd, int gain_val)
{
	struct sensor_info *info = to_state(sd);

	if (gain_val == info->gain) {
		return 0;
	}

	sensor_dbg("gain_val:%d\n", gain_val);
	setSensorGain(sd, gain_val * 4);

	info->gain = gain_val;

	return 0;
}

static int sensor_s_exp_gain(struct v4l2_subdev *sd,
			     struct sensor_exp_gain *exp_gain)
{
	int exp_val, gain_val;
	//int shutter = 0, frame_length = 0;
	struct sensor_info *info = to_state(sd);

	if (psram_state.is_preroll_active) {
		return 0;
	}

	exp_val = exp_gain->exp_val;
	gain_val = exp_gain->gain_val;

	if (gain_val < (1 * 16)) {
		gain_val = 16;
	}

	if (exp_val < 16) {
		exp_val = 16;
	}

	if (exp_val > 0xfffff)
		exp_val = 0xfffff;

	// shutter = exp_val >> 4;
	// if (shutter > cv4003_sensor_vts - 10)
	//	frame_length = shutter + 10;
	// else
	//	frame_length = cv4003_sensor_vts;

	// sensor_dbg("frame_length = %d\n", frame_length);
	// sensor_write(sd, 0x301C, frame_length & 0xff);
	// sensor_write(sd, 0x301D, frame_length >> 8);

	sensor_dbg("exp_val = %d, gain_val = %d\n", exp_val, gain_val);
	sensor_s_exp(sd, exp_val);
	sensor_s_gain(sd, gain_val);

	info->exp = exp_val;
	info->gain = gain_val;

	return 0;
}

static int sensor_s_fps(struct v4l2_subdev *sd, struct sensor_fps *fps)
{
	struct sensor_info *info = to_state(sd);
	struct sensor_win_size *wsize = info->current_wins;
	int CV4003_sensor_target_vts = 0;

	CV4003_fps_change_flag = 1;
	CV4003_sensor_target_vts = wsize->pclk/fps->fps/wsize->hts;

	if (CV4003_sensor_target_vts <= wsize->vts) {
		CV4003_sensor_target_vts = wsize->vts;
	} else if (CV4003_sensor_target_vts >= (wsize->pclk/wsize->hts)) {// the min fps = 1fps
		CV4003_sensor_target_vts = (wsize->pclk/wsize->hts) - 8;
	}

	cv4003_sensor_vts = CV4003_sensor_target_vts;
	sensor_dbg("target_fps = %d, CV4003_sensor_target_vts = %d, 0x320e = 0x%x, 0x320f = 0x%x\n", fps->fps,
		CV4003_sensor_target_vts, CV4003_sensor_target_vts >> 8, CV4003_sensor_target_vts & 0xff);
	sensor_write(sd, 0x301C, (CV4003_sensor_target_vts & 0xff));
	sensor_write(sd, 0x301D, (CV4003_sensor_target_vts >> 8));
	CV4003_fps_change_flag = 0;

	return 0;
}

static int sensor_g_fps(struct v4l2_subdev *sd, struct sensor_fps *fps)
{
	struct sensor_info *info = to_state(sd);
	struct sensor_win_size *wsize = info->current_wins;
	data_type frame_length = 0, act_vts = 0;

	sensor_read(sd, 0x301D, &frame_length);
	act_vts = frame_length << 8;
	sensor_read(sd, 0x301C, &frame_length);
	act_vts |= frame_length;
	fps->fps = wsize->pclk / (wsize->hts * act_vts);
	sensor_dbg("fps = %d\n", fps->fps);

	return 0;
}

static int sensor_s_hflip(struct v4l2_subdev *sd, int enable)
{
	data_type get_value;
	data_type set_value;

	printk("into set sensor hfilp the value:%d\n", enable);
	if (!(enable == 0 || enable == 1))
		return -1;

	sensor_read(sd, 0x3028, &get_value);
	sensor_dbg("sensor_s_hflip -- 0x3028 = 0x%x\n", get_value);

#if (SENSOR_HOR_VER_CFG0_REG1 == 1)
	sensor_dbg("###### SENSOR_HOR_VER_CFG0_REG1 #####\n");
	if (enable)
		set_value = get_value & 0xfe;
	else
		set_value = get_value | 0x01;
#else
	if (enable)
		set_value = get_value | 0x01;
	else
		set_value = get_value & 0xfe;
#endif

	sensor_write(sd, 0x3028, set_value);
	return 0;
}

static int sensor_s_vflip(struct v4l2_subdev *sd, int enable)
{
	data_type get_value;
	data_type set_value;

	printk("into set sensor vfilp the value:%d\n", enable);
	if (!(enable == 0 || enable == 1))
		return -1;

	sensor_read(sd, 0x3028, &get_value);
	sensor_dbg("sensor_s_vflip -- 0x3028 = 0x%x\n", get_value);

#if (SENSOR_HOR_VER_CFG0_REG1 == 1)
	sensor_dbg("###### SENSOR_HOR_VER_CFG0_REG1 #####\n");
	if (enable)
		set_value = get_value & 0xfd;
	else
		set_value = get_value | 0x02;
#else
	if (enable)
		set_value = get_value | 0x02;
	else
		set_value = get_value & 0xfd;
#endif

	sensor_write(sd, 0x3028, set_value);
	return 0;

}

/*
 *set && get sensor flip
 */
 static int sensor_get_fmt_mbus_core(struct v4l2_subdev *sd, int *code)
{
	struct sensor_info *info = to_state(sd);
	data_type get_value;

	sensor_read(sd, 0x3221, &get_value);
	sensor_dbg("-- read value:0x%X --\n", get_value);
	switch (get_value & 0x03) {
	case 0x00:
		*code = MEDIA_BUS_FMT_SRGGB10_1X10;
//		printk("--BGGR hfilp set read value:0x%X --\n", get_value &  0x66);
		break;
	case 0x01:
		*code = MEDIA_BUS_FMT_SGRBG10_1X10;
//		printk("--GBRG hfilp set read value:0x%X --\n", get_value & 0x66);
		break;
	case 0x02:
		*code = MEDIA_BUS_FMT_SGBRG10_1X10;
//		printk("--GRBG hfilp set read value:0x%X --\n", get_value & 0x66);
		break;
	case 0x03:
		*code = MEDIA_BUS_FMT_SBGGR10_1X10;
//		printk("--RGGB hfilp set read value:0x%X --\n", get_value & 0x66);
		break;
	default:
		*code = info->fmt->mbus_code;
	}
	return 0;
}

static int sensor_get_temp(struct v4l2_subdev *sd,
				struct sensor_temp *temp)
{
	return 0;
}

/*
 * Stuff that knows about the sensor.
 */
static int sensor_power(struct v4l2_subdev *sd, int on)
{
	struct sensor_info *info = to_state(sd);
	int ret = 0;

	switch (on) {
	case STBY_ON:
		sensor_dbg("STBY_ON!\n");
		cci_lock(sd);
		cci_unlock(sd);
		break;
	case STBY_OFF:
		sensor_dbg("STBY_OFF!\n");
		cci_lock(sd);
		cci_unlock(sd);
		break;
	case PWR_ON:
		if (info->prerecord_mode == SENSOR_NORMAL || info->prerecord_mode == SENSOR_PRERECORD) {
			sensor_print("preroll, prerecord_mode=%d!\n", info->prerecord_mode);
			break;
		}
		sensor_print("PWR_ON!\n");
		cci_lock(sd);
		vin_gpio_set_status(sd, PWDN, 1);
		vin_gpio_set_status(sd, RESET, 1);
		vin_gpio_write(sd, PWDN, CSI_GPIO_LOW);
		vin_gpio_write(sd, RESET, CSI_GPIO_HIGH);
		usleep_range(100, 120);
		vin_set_pmu_channel(sd, IOVDD, ON);
		usleep_range(100, 120);
		vin_set_pmu_channel(sd, DVDD, ON);
		usleep_range(100, 120);
		vin_set_pmu_channel(sd, AVDD, ON);
		vin_set_mclk(sd, ON);
		usleep_range(1000, 1200);
		vin_set_mclk_freq(sd, MCLK);
		usleep_range(1000, 1200);
		vin_gpio_write(sd, PWDN, CSI_GPIO_HIGH);
		usleep_range(100, 120);
		vin_gpio_write(sd, RESET, CSI_GPIO_LOW);
		usleep_range(3000, 3100);
		cci_unlock(sd);
		break;
	case PWR_OFF:
#ifdef CONFIG_SENSOR_PREROLL
		sensor_print("PWR_OFF! preroll support, skip sensor reset!\n");
		break;
#else
		sensor_print("PWR_OFF!\n");
		cci_lock(sd);
		vin_set_mclk(sd, OFF);

		vin_gpio_set_status(sd, RESET, 1);
		vin_gpio_write(sd, RESET, CSI_GPIO_HIGH);
		vin_set_pmu_channel(sd, AVDD, OFF);
		vin_set_pmu_channel(sd, IOVDD, OFF);
		vin_set_pmu_channel(sd, DVDD, OFF);
		vin_gpio_set_status(sd, RESET, 0);
		cci_unlock(sd);
#endif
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
#if !defined CONFIG_VIN_INIT_MELIS
	unsigned int SENSOR_ID = 0;
	data_type rdval;
	int cnt = 0;
	__maybe_unused int ret;

	sensor_read(sd, ID_REG_HIGH, &rdval);
	SENSOR_ID |= (rdval << 8);
	sensor_read(sd, ID_REG_LOW, &rdval);
	SENSOR_ID |= (rdval);
	sensor_print("cv4003 V4L2_IDENT_SENSOR = 0x%x\n", SENSOR_ID);

	while ((SENSOR_ID != V4L2_IDENT_SENSOR) && (cnt < 5)) {
		sensor_read(sd, ID_REG_HIGH, &rdval);
		SENSOR_ID |= (rdval << 8);
		sensor_read(sd, ID_REG_LOW, &rdval);
		SENSOR_ID |= (rdval);
		sensor_print("retry = %d, V4L2_IDENT_SENSOR = %x\n",
			cnt, SENSOR_ID);
		cnt++;
	}
	if (SENSOR_ID != V4L2_IDENT_SENSOR)
		return -ENODEV;
	sensor_print("Done!\n");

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
	if (info->prerecord_mode == SENSOR_PRERECORD || info->prerecord_mode == SENSOR_NORMAL) {
		info->width = 1280;
		info->height = 720;
	} else {
		info->width = 2560;
		info->height = 1440;
	}
	info->tpf.denominator = 30;
	info->hflip = 0;
	info->vflip = 0;
	info->gain = 0;
	info->exp = 0;

	info->tpf.numerator = 1;
	CV4003_fps_change_flag = 0;

	return 0;
}

 static int cv4003_soft_reset(struct v4l2_subdev *sd)
{
	int ret = 0;

	 ret = sensor_write(sd, 0x3004, 0x01); // reset
	 ret = sensor_write(sd, 0x3004, 0x00); // reset
	 ret = sensor_write(sd, 0x3005, 0x01); // reset
	 ret = sensor_write(sd, 0x3005, 0x00); // reset
	 ret = sensor_write(sd, 0x3006, 0x01); // MIPI_RST
	 ret = sensor_write(sd, 0x3006, 0x00);
	return ret;
}

static int cv4003_reset(struct v4l2_subdev *sd)
{
	int ret = 0;

	sensor_print("reset cv4003\n");

	vin_gpio_set_status(sd, RESET, 1);
	vin_gpio_write(sd, RESET, CSI_GPIO_HIGH);
	usleep_range(1000, 1200);
	vin_gpio_write(sd, RESET, CSI_GPIO_LOW);
	usleep_range(1000, 1200);

	ret = cv4003_soft_reset(sd);
	usleep_range(1000, 1200);

	return ret;
 }
#define SET_SENSOR_ARRAY_VALUE_U32(array, array_size, val) do { \
	int __i;\
	uint32_t __val = (uint32_t)(val); \
	for (__i = 0; __i < (array_size); __i++) { \
		((struct regval_list *)(array))[__i].data = (__val >> (__i * 8)) & 0xFF; \
	} \
} while (0)

static int cv4003_set_psram_final_addr(struct v4l2_subdev *sd, uint32_t final_addr)
{
	const struct preroll_seq_list *seq = g_cv4003_preroll.seq_list;
	int ret = 0;

	SET_SENSOR_ARRAY_VALUE_U32(seq->psram_set_final_addr_seq,
				 seq->psram_set_final_addr_seq_size, final_addr);
	ret = cv4003_sensor_write_array(sd, seq->psram_set_final_addr_seq,
				 seq->psram_set_final_addr_seq_size);

	return ret;
}

static int cv4003_set_preroll_max_frame(struct regval_list *seq, uint32_t frames, uint32_t array_size)
{
	int i = 0;

	for (;  i < array_size; i++) {
		if (seq->addr == CV4003_REG_PSRAM_MAX_FRAMES) {
			seq->data = (uint8_t)frames;
			return 0;
		}
		++seq;
	}
	sensor_err("[WRITE_PSRAM] (lin:%d) max_frame set err\n", __LINE__);
	return -1;
}

static int __attribute__((unused)) cv4003_read_psram_final_addr(struct v4l2_subdev *sd, uint32_t *final_addr)
{
	int ret = 0;
	data_type tmp[4];

	// get final write addr
	ret |= sensor_read(sd, cv4003_PSRAM_FINAL_ADDR_L, &tmp[0]);
	ret |= sensor_read(sd, cv4003_PSRAM_FINAL_ADDR_M, &tmp[1]);
	ret |= sensor_read(sd, cv4003_PSRAM_FINAL_ADDR_H, &tmp[2]);
	ret |= sensor_read(sd, cv4003_PSRAM_FINAL_ADDR_EH, &tmp[3]);
	if (ret < 0) {
		sensor_err("read psram final addr failed !\n");
		return ret;
	}

	*final_addr = (tmp[3] << 24) | (tmp[2] << 16) | (tmp[1] << 8) | tmp[0];

	sensor_print("last final_addr value: 0x%08x\n", *final_addr);
	return ret;
}
// ae calculation result structure
struct ae_calculation_result {
	uint32_t save_expo_ns;
	uint32_t save_total_gain_q16;

	uint32_t target_exposure_lines;
	uint32_t target_gain_q16;
};

struct ae_calculation_result ae_result = {0};
static int ae_transition_handler(enum sensor_prerecord_mode_t from_mode,
									enum sensor_prerecord_mode_t to_mode,
									uint32_t target_fps,
									uint32_t target_vts,
									struct ae_calculation_result *ae_result)
{
	uint32_t target_one_line_ns, expo_ratio_q16, expo_ns, total_gain_q16, target_max_ns, target_ns, expo_compensation_q16;
	uint32_t target_interation_max;
	uint32_t pre_conv_exposure_q16, pre_conv_gain_q16;
	uint64_t target_ns_q16, target_max_ns_q16;
	uint32_t max_exposure_q16, threshold_q16;

	if (from_mode == to_mode) {
		sensor_print("[AE_TRANS] from_mode = to_mode, do non things");
		return 0;
	}
	/* Calculate target one line time in nanoseconds */
	target_one_line_ns = 1000000000 / (target_fps * target_vts);
	target_interation_max = target_vts - 5;/*here limit max */
	expo_ns = ae_result->save_expo_ns;
	total_gain_q16 = ae_result->save_total_gain_q16;
	target_max_ns = target_one_line_ns * target_interation_max;

	sensor_print("[AE_TRANS] transition: %d -> %d, fps=%d, vts=%d\n", from_mode, to_mode, target_fps, target_vts);
	sensor_print("[AE_TRANS] expo_ns:%d, total_gain_q16:0x%08x\n", expo_ns, total_gain_q16);
	sensor_print("[AE_TRANS] target_one_line_ns:%d, target_max_ns:%d\n", target_one_line_ns, target_max_ns);

	/* Calculate target_ns with Q16 precision to preserve decimal part */
	target_ns_q16 = (uint64_t)expo_ns * total_gain_q16;
	target_max_ns_q16 = (uint64_t)target_max_ns * Q16_ONE;

	if (target_ns_q16 > target_max_ns_q16) {
		target_ns = target_max_ns;
		expo_ratio_q16 = Q16_DIV(expo_ns, target_max_ns);
		expo_compensation_q16 = Q16_MULT(total_gain_q16, expo_ratio_q16);
		if (expo_compensation_q16 < 0x00010000)
			expo_compensation_q16 = 0x00010000;
		sensor_print("[AE_TRANS] expo_ns %u exceeds max %d, clamping\n", expo_ns, target_max_ns);
	} else {
		/* Convert Q16 to integer with rounding, preserving decimal precision */
		target_ns = Q16_TO_INT_RN(target_ns_q16);
		expo_ratio_q16 = 0x00010000;
		expo_compensation_q16 = 0x00010000;
	}

	sensor_print("[AE_TRANS] target_ns:%d, expo_ratio = 0x%08x(%u.%06llu)\n", target_ns, expo_ratio_q16,
		Q16_INT_PART(expo_ratio_q16), Q16_FRAC_PART(expo_ratio_q16));

	/* Calculate pre-conversion values */
	pre_conv_exposure_q16 = Q16_DIV(target_ns, target_one_line_ns);
	pre_conv_gain_q16 = expo_compensation_q16;

	sensor_print("[AE_TRANS] pre-conv: exposure_q16=0x%08x, gain_q16=0x%08x\n",
		pre_conv_exposure_q16, pre_conv_gain_q16);
	sensor_print("[AE_TRANS] target_interation_max=%d, CONV_MULT=0x%08x\n", target_interation_max, CONV_MULT);

	max_exposure_q16 = Q16_FROM_INT(target_interation_max);
	threshold_q16 = Q16_DIV(max_exposure_q16, CONV_MULT);
	/* Handle mode transitions */
	if (to_mode == SENSOR_NORMAL) {
	/* PLAYBACK_PRERECORD -> NORMAL (similar to PRERECORD -> NORMAL) */
		sensor_print("[AE_TRANS] PLAYBACK->NORMAL thresholds: max_exposure=0x%08x, threshold=0x%08x\n", max_exposure_q16, threshold_q16);

		if (pre_conv_exposure_q16 >= max_exposure_q16) {
			ae_result->target_exposure_lines = target_interation_max;
			ae_result->target_gain_q16 = Q16_MULT(expo_compensation_q16, CONV_MULT);
			sensor_print("[AE_TRANS] PLAYBACK->NORMAL case 1 result: exposure=%d, gain=0x%08x\n",
				ae_result->target_exposure_lines, ae_result->target_gain_q16);
		} else if (pre_conv_exposure_q16 < threshold_q16) {
			ae_result->target_exposure_lines = Q16_TO_INT_RN(Q16_MULT(pre_conv_exposure_q16, CONV_MULT));
			ae_result->target_gain_q16 = expo_compensation_q16;
			sensor_print("[AE_TRANS] PLAYBACK->NORMAL case 2 result: exposure=%d, gain=0x%08x\n",
				ae_result->target_exposure_lines, ae_result->target_gain_q16);
		} else {
			ae_result->target_exposure_lines = target_interation_max;
			ae_result->target_gain_q16 = Q16_MULT(Q16_MULT(expo_compensation_q16, CONV_MULT), Q16_MULT(pre_conv_exposure_q16, target_interation_max));
			sensor_print("[AE_TRANS] PLAYBACK->NORMAL case 3 result: exposure=%d, gain=0x%08x\n",
				ae_result->target_exposure_lines, ae_result->target_gain_q16);
		}
	} else if (to_mode == SENSOR_PRERECORD) {
		/* PLAYBACK_PRERECORD -> PRERECORD (similar to NORMAL -> PRERECORD) */
		sensor_print("[AE_TRANS] PLAYBACK->PRERECORD pre_conv_gain_q16=0x%08x, CONV_MULT=0x%08x\n", pre_conv_gain_q16, CONV_MULT);

		if (pre_conv_gain_q16 > CONV_MULT) {
			ae_result->target_exposure_lines = target_interation_max;
			ae_result->target_gain_q16 = Q16_MULT(expo_compensation_q16, CONV_MULT);
			sensor_print("[AE_TRANS] PLAYBACK->PRERECORD case 1 result: exposure=%d, gain=0x%08x\n",
				ae_result->target_exposure_lines, ae_result->target_gain_q16);
		} else if (pre_conv_gain_q16 <= 0x00010000) {
			ae_result->target_exposure_lines = Q16_TO_INT_RN(Q16_DIV(pre_conv_exposure_q16, CONV_MULT));
			if (ae_result->target_exposure_lines <= 0) {
				sensor_err("invalid target_exposure_lines 0, force set to 1\n");
				ae_result->target_exposure_lines = 1;
			}
			ae_result->target_gain_q16 = 0x00010000;
			sensor_print("[AE_TRANS] PLAYBACK->PRERECORD case 2 result: exposure=%d, gain=0x%08x\n",
				ae_result->target_exposure_lines, ae_result->target_gain_q16);
		} else {
			ae_result->target_exposure_lines = Q16_MULT(Q16_DIV(pre_conv_exposure_q16, CONV_MULT), pre_conv_gain_q16);
			ae_result->target_gain_q16 = 0x00010000;
			sensor_print("[AE_TRANS] PLAYBACK->PRERECORD case 3 result: exposure=%d, gain=0x%08x\n",
				ae_result->target_exposure_lines, ae_result->target_gain_q16);
		}
	}

	/* Final validation and overflow check */
	if (ae_result->target_exposure_lines > target_interation_max) {
		sensor_print("[AE_TRANS] target exposure %u exceeds max %d, clamping\n",
			ae_result->target_exposure_lines, target_interation_max);
		ae_result->target_exposure_lines = target_interation_max;
	}

	if (ae_result->target_gain_q16 > Q16_FROM_INT(CV4003_AE_GAIN_MAX_THRESHOLD)) {
		sensor_print("[AE_TRANS] final gain %u.%06llu exceeds threshold %d, clamping\n",
			Q16_INT_PART(ae_result->target_gain_q16),
			Q16_FRAC_PART(ae_result->target_gain_q16),
			CV4003_AE_GAIN_MAX_THRESHOLD);
		ae_result->target_gain_q16 = Q16_FROM_INT(CV4003_AE_GAIN_MAX_THRESHOLD);
	}

	sensor_print("[AE_TRANS] final target_exposure_lines=%u, target_gain_q16=0x%08x(%u.%06llu)\n",
		ae_result->target_exposure_lines,
		ae_result->target_gain_q16,
		Q16_INT_PART(ae_result->target_gain_q16),
		Q16_FRAC_PART(ae_result->target_gain_q16));

	return 0;
}

static int calculate_ae_info(struct v4l2_subdev *sd, struct sensor_win_size *tmp_wsize_full,
			struct sensor_win_size *tmp_wsize_preroll, struct ae_calculation_result *ae_result)
{
	struct sensor_info *info = to_state(sd);
	uint32_t again_q16, dgain_q16, total_gain_q16 = 0, expo_ns = 0;
	uint32_t raw_expo_reg, raw_dgain_reg;
	uint8_t raw_again_reg;
	uint32_t again_denominator;
	uint32_t target_fps, target_vts, target_one_line_ns, target_interation_max;
	uint32_t current_fps, current_vts, current_one_line_ns, current_integration_max, current_expo_lines;
	uint16_t exp_reg_h, exp_reg_m, exp_reg_l;
	uint16_t gain_reg_l, gain_reg_h, again_reg;
	uint16_t exp_high_reg, exp_mid_reg, exp_low_reg;
	uint16_t again_reg_addr, dgain_high_reg, dgain_low_reg;

	/* Get current state transition information */
	enum sensor_prerecord_mode_t from_mode = info->prerecord_mode_last;
	enum sensor_prerecord_mode_t to_mode = info->prerecord_mode;

	sensor_print("[CAL_EXPGAIN] State transition: %d -> %d\n", from_mode, to_mode);

	/* Select corresponding exposure registers based on different state transitions */
	switch (from_mode) {
	case SENSOR_NORMAL:
		/* Transition from full state, read fullexposure registers */
		exp_high_reg = EXP_HIGH_FULL;
		exp_mid_reg = EXP_MID_FULL;
		exp_low_reg = EXP_LOW_FULL;
		again_reg_addr = AGAIN_FULL;
		dgain_high_reg = DGAIN_HIGH_FULL;
		dgain_low_reg = DGAIN_LOW_FULL;
		current_integration_max = tmp_wsize_full->intg_max >> 4;
		current_fps = tmp_wsize_full->fps_fixed;
		current_vts = tmp_wsize_full->vts;
		sensor_print("[CAL_EXPGAIN] Transition from full state, read full exposure registers time_max:%d, fps:%d\n", current_integration_max, current_fps);
		break;
	case SENSOR_PRERECORD:
		/* Transition from prerecord state, read prerecord exposure registers */
		exp_high_reg = EXP_HIGH_PRERECORD;
		exp_mid_reg = EXP_MID_PRERECORD;
		exp_low_reg = EXP_LOW_PRERECORD;
		again_reg_addr = AGAIN_PRERECORD;
		dgain_high_reg = DGAIN_HIGH_PRERECORD;
		dgain_low_reg = DGAIN_LOW_PRERECORD;
		current_integration_max = tmp_wsize_preroll->intg_max >> 4;
		current_fps = tmp_wsize_preroll->fps_fixed;
		current_vts = tmp_wsize_preroll->vts;
		sensor_print("[CAL_EXPGAIN] Transition from prerecord state, read prerecord exposure registers time_max:%d, fps:%d\n", current_integration_max, current_fps);
		break;
	case SENSOR_PLAYBACK_PRERECORD:
		/* Transition from readback state, read prerecord exposure registers */
		sensor_print("[CAL_EXPGAIN] Transition from readback state, do non thing!\n");
		return 0;
		break;
	default:
		/* Default: read big picture exposure registers */
		exp_high_reg = EXP_HIGH_FULL;
		exp_mid_reg = EXP_MID_FULL;
		exp_low_reg = EXP_LOW_FULL;
		again_reg_addr = AGAIN_FULL;
		dgain_high_reg = DGAIN_HIGH_FULL;
		dgain_low_reg = DGAIN_LOW_FULL;
		current_integration_max = tmp_wsize_full->intg_max >> 4;
		current_fps = tmp_wsize_full->fps_fixed;
		current_vts = tmp_wsize_full->vts;
		sensor_print("[CAL_EXPGAIN] Transition from default state, default read full exposure registers\n");
		break;
	}
	switch (to_mode) {
	case SENSOR_NORMAL:
		target_fps = tmp_wsize_full->fps_fixed;
		target_vts = tmp_wsize_full->vts;
		target_one_line_ns = 1000000000 / (tmp_wsize_full->fps_fixed * tmp_wsize_full->vts);
		target_interation_max = tmp_wsize_full->vts - 5;/*here limit max */
		break;
	case SENSOR_PRERECORD:
		target_fps = tmp_wsize_preroll->fps_fixed;
		target_vts = tmp_wsize_preroll->vts;
		target_one_line_ns = 1000000000 / (tmp_wsize_preroll->fps_fixed * tmp_wsize_preroll->vts);
		target_interation_max = tmp_wsize_preroll->vts - 5;/*here limit max */
		break;
	case SENSOR_PLAYBACK_PRERECORD:
		target_one_line_ns = 0;
		target_interation_max = 0;
		break;
	default:
		sensor_err("[CAL_EXPGAIN] Invalid to_mode %d, default to full exposure time\n", to_mode);
		target_fps = tmp_wsize_full->fps_fixed;
		target_vts = tmp_wsize_full->vts;
		target_one_line_ns = 1000000000 / (tmp_wsize_full->fps_fixed * tmp_wsize_full->vts);
		target_interation_max = tmp_wsize_full->vts - 5;/*here limit max */
		break;
	}

	current_one_line_ns = 1000000000 / (current_fps * current_vts);
	sensor_print("[CAL_EXPGAIN] current one line time = %u ns, target one line time = %u ns\n", current_one_line_ns, target_one_line_ns);

	/* Read exposure registers corresponding to the state */
	sensor_read(sd, exp_high_reg, &exp_reg_h);
	sensor_read(sd, exp_mid_reg, &exp_reg_m);
	sensor_read(sd, exp_low_reg, &exp_reg_l);

	/* Calculate current exposure value */
	raw_expo_reg = ((uint32_t)exp_reg_h << 16) |
					((uint32_t)exp_reg_m << 8) |
					((uint32_t)exp_reg_l);

	sensor_print("[CAL_EXPGAIN] expo_reg = 0x%06x (H:0x%02x M:0x%02x L:0x%02x)\n",
		raw_expo_reg, (uint8_t)exp_reg_h, (uint8_t)exp_reg_m, (uint8_t)exp_reg_l);

	sensor_read(sd, again_reg_addr, &again_reg);
	sensor_read(sd, dgain_low_reg, &gain_reg_l);
	sensor_read(sd, dgain_high_reg, &gain_reg_h);

	sensor_write(sd, 0x3952, 0x01);

	raw_dgain_reg = ((uint32_t)gain_reg_h << 8) | ((uint32_t)gain_reg_l);
	raw_again_reg = (uint8_t)again_reg;

	sensor_print("[CAL_EXPGAIN] gain_regs - dgain:0x%04x again:0x%02x\n", raw_dgain_reg, raw_again_reg);

	if (raw_again_reg > CV4003_AGAIN_MAX_REG) {
		sensor_print("[CAL_EXPGAIN] again reg 0x%02x > max, clamping to 0x%02x\n", raw_again_reg, CV4003_AGAIN_MAX_REG);
		raw_again_reg = CV4003_AGAIN_MAX_REG;
	}

	if (raw_dgain_reg < CV4003_DGAIN_BASE_1X) {
		sensor_print("[CAL_EXPGAIN] dgain reg 0x%04x < min, clamping to 0x%04x\n", raw_dgain_reg, CV4003_DGAIN_BASE_1X);
		raw_dgain_reg = CV4003_DGAIN_BASE_1X;
	}

	/* Convert exposure register to actual lines */
	if (raw_expo_reg > current_integration_max) {
		sensor_err("[CAL_EXPGAIN] invalid expo_reg %u > current_integration_max %u\n", raw_expo_reg, current_integration_max);
		raw_expo_reg = current_integration_max;
		//return -EINVAL;
	}

	if (from_mode == SENSOR_PRERECORD) {
		current_expo_lines = raw_expo_reg;
		sensor_print("[CAL_EXPGAIN] expo_lines = %u lines\n", current_expo_lines);
	} else {
		current_expo_lines = current_integration_max - raw_expo_reg;
		sensor_print("[CAL_EXPGAIN] expo_lines = %u - %u = %u lines\n", current_integration_max, raw_expo_reg, current_expo_lines);
	}

	if (current_expo_lines > UINT32_MAX / current_one_line_ns) {
		sensor_err("[CAL_EXPGAIN] overflow risk in expo_ns calculation\n");
		return -EINVAL;
	}

	expo_ns = current_expo_lines * current_one_line_ns;
	sensor_print("[CAL_EXPGAIN] expo_ns = %u lines * %u ns/line = %u ns\n", current_expo_lines, current_one_line_ns, expo_ns);

	/* Formula: again = 256 / (256 - again_reg) */
	if (raw_again_reg >= 256) {
		sensor_err("[CAL_EXPGAIN] invalid again_reg %u >= 256\n", raw_again_reg);
		return -EINVAL;
	}

	again_denominator = 256 - raw_again_reg;
	if (again_denominator == 0) {
		sensor_print("[CAL_EXPGAIN] again denominator is 0, using max gain\n");
		again_q16 = Q16_FROM_INT(256);
	} else {
		again_q16 = Q16_DIV(256, again_denominator);
	}

	sensor_print("[CAL_EXPGAIN] again_q16 = 0x%08x\n", again_q16);

	/* Formula: dgain = dgain_reg / 0x40 */
	if (raw_dgain_reg == 0) {
		sensor_err("invalid dgain_reg is 0\n");
		return -EINVAL;
	}

	dgain_q16 = Q16_DIV(raw_dgain_reg, 0x40);
	sensor_print("[CAL_EXPGAIN] dgain_q16 = 0x%08x\n", dgain_q16);

	total_gain_q16 = Q16_MULT(again_q16, dgain_q16);
	sensor_print("[CAL_EXPGAIN] total_gain_q16 = 0x%08x\n", total_gain_q16);

	//save result
	ae_result->save_expo_ns = expo_ns;
	ae_result->save_total_gain_q16 = total_gain_q16;

	if (target_one_line_ns == 0) {
		sensor_print("[CAL_EXPGAIN] save_expo_ns: %u, save_total_gain_q16: 0x%08x\n",
			ae_result->save_expo_ns, ae_result->save_total_gain_q16);
		return 0;
	}

	/* Check for overflow in multiplication */
	if (target_interation_max > UINT32_MAX / target_one_line_ns) {
		sensor_err("[CAL_EXPGAIN] overflow risk in target_max_ns calculation\n");
		return -EINVAL;
	}

	ae_transition_handler(from_mode, to_mode, target_fps, target_vts, ae_result);

	return 0;
}

static int cv4003_write_exposure_gain(struct v4l2_subdev *sd, struct sensor_win_size *tmp_wsize_full,
			struct sensor_win_size *tmp_wsize_preroll, struct ae_calculation_result *ae_result)
{
	struct sensor_info *info = to_state(sd);
	uint16_t exp_en_wr_reg;
	uint16_t exp_high_reg, exp_mid_reg, exp_low_reg;
	uint16_t again_reg_addr, dgain_high_reg, dgain_low_reg;
	uint16_t target_vts, target_fps;
	uint16_t wr_en = 0;
	uint32_t exposure_lines, expo_reg, gain_tmp;
	uint8_t again_reg;
	uint16_t dgain_reg;

	enum sensor_prerecord_mode_t from_mode = info->prerecord_mode_last;
	enum sensor_prerecord_mode_t to_mode = info->prerecord_mode;

	sensor_print("[SET_EXPGAIN] State transition %d -> %d\n", from_mode, to_mode);
	switch (to_mode) {
	case SENSOR_NORMAL:
		/* Write to full mode gain registers */
		wr_en = 0x1;
		exp_high_reg = EXP_HIGH_FULL;
		exp_mid_reg = EXP_MID_FULL;
		exp_low_reg = EXP_LOW_FULL;
		again_reg_addr = AGAIN_FULL;
		dgain_high_reg = DGAIN_HIGH_FULL;
		dgain_low_reg = DGAIN_LOW_FULL;
		target_vts = tmp_wsize_full->vts;
		target_fps = tmp_wsize_full->fps_fixed;
		if (from_mode == SENSOR_PLAYBACK_PRERECORD) {
			/* Use the extracted function to handle playback transition */
			ae_transition_handler(from_mode, to_mode, target_fps, target_vts, ae_result);
			sensor_print("[SET_EXPGAIN] Playback transition to NORMAL handled by extracted function\n");
		}
		sensor_print("[SET_EXPGAIN] Write to full mode exp&gain val, (%d,%d.%llu)\n",
				 ae_result->target_exposure_lines, Q16_INT_PART(ae_result->target_gain_q16), Q16_FRAC_PART(ae_result->target_gain_q16));
		break;
	case SENSOR_PRERECORD:
		/* Write to prerecord mode gain registers */
		wr_en = 0x1;
		exp_en_wr_reg = EXP_EN_WR_PRERECORD;
		exp_high_reg = EXP_HIGH_WR_PRERECORD;
		exp_mid_reg = EXP_MID_WR_PRERECORD;
		exp_low_reg = EXP_LOW_WR_PRERECORD;
		again_reg_addr = AGAIN_PRERECORD;
		dgain_high_reg = DGAIN_HIGH_PRERECORD;
		dgain_low_reg = DGAIN_LOW_PRERECORD;
		target_vts = tmp_wsize_preroll->vts;
		target_fps = tmp_wsize_preroll->fps_fixed;
		if (from_mode == SENSOR_PLAYBACK_PRERECORD) {
			ae_transition_handler(from_mode, to_mode, target_fps, target_vts, ae_result);
		}
		sensor_print("[SET_EXPGAIN] Write to prerecord mode exp&gain val, (%d,%d.%llu)\n",
				ae_result->target_exposure_lines, Q16_INT_PART(ae_result->target_gain_q16), Q16_FRAC_PART(ae_result->target_gain_q16));
		break;
	case SENSOR_PLAYBACK_PRERECORD:
		/* Readback mode, write to playback mode gain registers */
		sensor_print("[SET_EXPGAIN] SENSOR_PLAYBACK_PRERECORD do not set ae\n");
		return 0;
		break;
	default:
		/* Default: write to full mode gain registers */
		wr_en = 0x1;
		exp_high_reg = EXP_HIGH_FULL;
		exp_mid_reg = EXP_MID_FULL;
		exp_low_reg = EXP_LOW_FULL;
		again_reg_addr = AGAIN_FULL;
		dgain_high_reg = DGAIN_HIGH_FULL;
		dgain_low_reg = DGAIN_LOW_FULL;
		target_vts = tmp_wsize_full->vts;
		sensor_print("[SET_EXPGAIN] Write to default mode gain registers\n");
		break;
	}

	exposure_lines = ae_result->target_exposure_lines;
	expo_reg = target_vts - exposure_lines;
	sensor_print("[SET_EXPGAIN] Exposure calc: exposure_lines=%u, expo_reg=%u, vts=%u\n",
		exposure_lines, expo_reg, target_vts);

	if (wr_en)
		sensor_write(sd, exp_en_wr_reg, (uint16_t)wr_en);

	sensor_write(sd, exp_low_reg, (uint16_t)(expo_reg & 0xff));
	sensor_write(sd, exp_mid_reg, (uint16_t)((expo_reg >> 8) & 0xff));
	sensor_write(sd, exp_high_reg, (uint16_t)((expo_reg >> 16) & 0xff));

	sensor_print("[SET_EXPGAIN] Exposure registers written: H=0x%02x M=0x%02x L=0x%02x\n",
		(uint8_t)((expo_reg >> 16) & 0xff), (uint8_t)((expo_reg >> 8) & 0xff), (uint8_t)(expo_reg & 0xff));

	// Calculate gain register values
	gain_tmp = Q16_TO_GAIN_INT(ae_result->target_gain_q16);
	sensor_print("[SET_EXPGAIN] Gain calc: gain_q16=0x%08x -> gain_tmp=%u\n",
		ae_result->target_gain_q16, gain_tmp);

	if (gain_tmp <= 64) {
		// Pure analog gain
		if (gain_tmp <= 1)
			gain_tmp = 1;
		again_reg = 256 - (256 / gain_tmp);
		dgain_reg = 64;
		sensor_print("[SET_EXPGAIN] Using analog gain: gain_tmp=%u, again_reg=%u, dgain_reg=%u\n",
			gain_tmp, again_reg, dgain_reg);
	} else {
		again_reg = 252;
		dgain_reg = gain_tmp;
		sensor_print("[SET_EXPGAIN] Using digital gain: again_reg=%u (max), dgain_reg=%u\n",
			again_reg, dgain_reg);
	}

	sensor_write(sd, again_reg_addr, again_reg);
	sensor_write(sd, dgain_low_reg, dgain_reg & 0xff);
	sensor_write(sd, dgain_high_reg, (dgain_reg >> 8) & 0xff);

	sensor_print("[SET_EXPGAIN] Gain registers written: AGAIN=0x%02x DGAIN_H=0x%02x DGAIN_L=0x%02x\n",
		again_reg, (uint8_t)((dgain_reg >> 8) & 0xff), (uint8_t)(dgain_reg & 0xff));

	return 0;
}

static int detect_is_preroll_active(struct v4l2_subdev *sd)
{
	int ret = 0;
	uint16_t reg_30d0, reg_32e5;

	ret = sensor_read(sd, 0x30D0, &reg_30d0);
	if (ret < 0) {
		sensor_err("Failed to read register 0x30D0, ret=%d\n", ret);
		return ret;
	}

	ret = sensor_read(sd, 0x32E5, &reg_32e5);
	if (ret < 0) {
		sensor_err("Failed to read register 0x34C5, ret=%d\n", ret);
		return ret;
	}

	if (reg_30d0 == 0x01 && reg_32e5 == 0x02) {
		sensor_print("Sensor is in preroll state: 0x30D0=0x%02x, 0x32E5=0x%02x\n", reg_30d0, reg_32e5);
		return 1;
	} else {
		sensor_print("Sensor is not in preroll state: 0x30D0=0x%02x, 0x32E5=0x%02x\n", reg_30d0, reg_32e5);
		return 0;
	}
}

static int preroll_normal_full(struct v4l2_subdev *sd, struct sensor_preroll_cfg *preroll_cfg)
{
	int ret = 0;
	struct sensor_info *info = to_state(sd);
	struct preroll_dev *dev = &g_cv4003_preroll;
	const struct preroll_seq_list *seq = dev->seq_list;
	const struct sensor_rw_ops *ops = dev->rw_ops;
	struct psram_readback_state *prs = dev->psram_state;
	struct sensor_win_size *tmp_wsize_preroll, *tmp_wsize_full;
	uint32_t preroll_boot_index;
	struct sensor_preroll_cfg *user_cfg = preroll_cfg;

	sensor_print("[PREROLL_DBG] preroll_normal_full entry: prerecord_mode_last=%d, resolution_idx=%d, ops=%p\n",
		info->prerecord_mode_last, user_cfg->resolution_idx, ops);

	if (info->prerecord_mode_last == 0) {
		sensor_print("[PREROLL_DBG] preroll_normal_full: prerecord_mode_last==0, skip, return 0\n");
		return 0;
	}
	prs->pre_readback_pending = false;

	preroll_boot_index = user_cfg->resolution_idx;
	if (preroll_boot_index >= ARRAY_SIZE(sensor_preroll_formats) || preroll_boot_index >= ARRAY_SIZE(sensor_full_formats)) {
		preroll_boot_index = 0;
		sensor_err("[NORMAL] Invalid resolution_idx: %d, using default 0\n", user_cfg->resolution_idx);
	}
	tmp_wsize_preroll = &sensor_preroll_formats[preroll_boot_index];
	tmp_wsize_full = info->current_wins;
	if (!tmp_wsize_full || !tmp_wsize_full->regs) {
		sensor_print("[NORMAL] no negotiated normal window, falling back to %dx%d\n",
			sensor_full_formats[preroll_boot_index].width,
			sensor_full_formats[preroll_boot_index].height);
		tmp_wsize_full = &sensor_full_formats[preroll_boot_index];
	}

	/* ============== AE INFO CALCULATION ============== */
	ret = calculate_ae_info(sd, tmp_wsize_full, tmp_wsize_preroll, &ae_result);
	if (ret < 0) {
		sensor_err("[NORMAL] AE calculation failed, ret=%d\n", ret);
		return ret;
	}

	// read PSRAM final address if needed
	if (!prs->is_get_finaladdr && (prs->cached_frame_cnt <= 0 || prs->is_preroll_active)) {
		cv4003_read_psram_final_addr(sd, &prs->preroll_final_addr);
		prs->is_get_finaladdr = true;
	} else {
		sensor_print("[NORMAL] not get final_addr: is_get_finaladdr:%d, cached_frame_cnt:%d, is_preroll_active:%d\n",
					  prs->is_get_finaladdr, prs->cached_frame_cnt, prs->is_preroll_active);
	}

#if USE_KERNEL_TIME
	if (prs->is_preroll_active) {
		prs->is_preroll_active = false;
		prs->preroll_end_time = ktime_get();
	}
#endif

	if (seq->stream_off_seq && ops->write_array) {
		ret = ops->write_array(sd, seq->stream_off_seq,
			seq->stream_off_seq_size);
		usleep_range(30000, 31000);
	}

	if (ops->reset)
		ret = ops->reset(sd);

	if (ops->write_array) {
		if (info->current_wins && info->current_wins->regs) {
			sensor_print("[NORMAL] use negotiated window %dx%d@%dfps\n",
				info->current_wins->width, info->current_wins->height,
				info->current_wins->fps_fixed);
			ret = ops->write_array(sd, info->current_wins->regs,
				info->current_wins->regs_size);
		} else {
			ret = ops->write_array(sd, seq->normal_mode_seq,
				seq->normal_mode_seq_size);
		}
	}

	if (ret < 0) {
		sensor_err("write normal_regs error\n");
		return ret;
	} else {
		sensor_print("normal_regs success\n");
	}

	/* ============== SET EXPOSURE GAIN ============== */
	ret = cv4003_write_exposure_gain(sd, tmp_wsize_full, tmp_wsize_preroll, &ae_result);
	if (ret < 0) {
		sensor_err("[NORMAL] Failed to write exposure and gain registers, ret=%d\n", ret);
		return ret;
	}

	if (seq->stream_on_seq && ops->write_array)
		ops->write_array(sd, seq->stream_on_seq,
			seq->stream_on_seq_size);
	return ret;
}

static int cv4003_set_fps_psram_write(struct v4l2_subdev *sd, int set_fps, struct sensor_win_size *tmp_wsize_preroll)
{
	int ret = 0;
	unsigned char  rdval_h, rdval_m, rdval_l;
	uint32_t cv4003_frame_length;

	cv4003_frame_length = tmp_wsize_preroll->pclk/set_fps/tmp_wsize_preroll->hts;

	rdval_h = (unsigned char)((0x0f0000 & cv4003_frame_length) >> 16);
	rdval_m = (unsigned char)((0x00ff00 & cv4003_frame_length) >> 8);
	rdval_l = (unsigned char)((0x0000ff & cv4003_frame_length));

	ret |= sensor_write(sd, 0x301E, rdval_h);
	ret |= sensor_write(sd, 0x301D, rdval_m);
	ret |= sensor_write(sd, 0x301C, rdval_l);

	sensor_print("[WRITE_PSRAM] cv4003_frame_length: %d(h:0x%02x,m:0x%02x,l:0x%02x), set psram_write fps: %d", cv4003_frame_length, rdval_h, rdval_m, rdval_l, set_fps);
	return ret;
}

static int cv4003_calculate_fps_psram_readback(struct v4l2_subdev *sd, int set_fps, struct sensor_win_size *tmp_wsize_preroll, uint32_t *frame_length)
{
	int final_fps = set_fps;
	struct sensor_win_size *target_wsize = NULL;
	int i;

	for (i = 0; i < ARRAY_SIZE(sensor_win_sizes); i++) {
		if (sensor_win_sizes[i].width == tmp_wsize_preroll->width &&
			sensor_win_sizes[i].height == tmp_wsize_preroll->height) {
			target_wsize = &sensor_win_sizes[i];
			sensor_print("[READBACK_PSRAM] found matching sensor_win_size: pclk=%d, hts=%d\n", target_wsize->pclk, target_wsize->hts);
			break;
		}
	}

	if (!target_wsize) {
		sensor_err("[READBACK_PSRAM] failed to find matching sensor_win_size by resolution (w=%d, h=%d), skip fps setting\n",
			tmp_wsize_preroll->width, tmp_wsize_preroll->height);
		return -EINVAL;
	}

	if (final_fps <= 0) {
		final_fps = target_wsize->fps_fixed;
		sensor_print("[READBACK_PSRAM] Invalid set_fps: %d, using default fps_fixed: %d\n", set_fps, final_fps);
	}

	*frame_length = target_wsize->pclk/final_fps/target_wsize->hts;

	return 0;
}

static int cv4003_set_fps_psram_readback(struct v4l2_subdev *sd, uint32_t frame_length, int final_fps)
{
	int ret = 0;
	unsigned char rdval_h, rdval_m, rdval_l;

	rdval_h = (unsigned char)((0x0f0000 & frame_length) >> 16);
	rdval_m = (unsigned char)((0x00ff00 & frame_length) >> 8);
	rdval_l = (unsigned char)((0x0000ff & frame_length));

	ret |= sensor_write(sd, 0x301E, rdval_h);
	ret |= sensor_write(sd, 0x301D, rdval_m);
	ret |= sensor_write(sd, 0x301C, rdval_l);

	sensor_print("[READBACK_PSRAM] cv4003_frame_length:%d(h:0x%02x,m:0x%02x,l:0x%02x), set psram fps: %d\n", frame_length, rdval_h, rdval_m, rdval_l, final_fps);
	return ret;
}

static int preroll_psram_write(struct v4l2_subdev *sd, struct sensor_preroll_cfg *preroll_cfg)
{
	int ret = 0;
	struct sensor_info *info = to_state(sd);
	struct preroll_dev *dev = &g_cv4003_preroll;
	const struct preroll_seq_list *seq = dev->seq_list;
	const struct sensor_rw_ops *ops = dev->rw_ops;
	struct psram_readback_state *prs = dev->psram_state;
	uint32_t psram_final_addr = 0;
	struct sensor_win_size *tmp_wsize_preroll, *tmp_wsize_full;
	uint32_t preroll_boot_index;
	struct sensor_preroll_cfg *user_cfg = preroll_cfg;

	sensor_print("[PREROLL_DBG] preroll_psram_write entry: resolution_idx=%d, frame_cnt=%d, fps=%d\n",
		user_cfg->resolution_idx, user_cfg->frame_cnt, user_cfg->preroll_fps);

	preroll_boot_index = user_cfg->resolution_idx;
	if (preroll_boot_index >= ARRAY_SIZE(sensor_preroll_formats) || preroll_boot_index >= ARRAY_SIZE(sensor_full_formats)) {
		preroll_boot_index = 0;
		sensor_err("[WRITE_PSRAM] Invalid resolution_idx: %d, using default 0\n", user_cfg->resolution_idx);
	}
	tmp_wsize_preroll = &sensor_preroll_formats[preroll_boot_index];
	tmp_wsize_full = &sensor_full_formats[preroll_boot_index];
	sensor_print("[WRITE_PSRAM] preroll_boot_index: %d\n", preroll_boot_index);

	if (user_cfg->frame_cnt <= 1) {
		user_cfg->frame_cnt = 1;
		sensor_err("[WRITE_PSRAM] user set invalid frame_cnt 0, modify it to 1!!!\n");
	}
	if (user_cfg->preroll_fps == 0) {
		user_cfg->preroll_fps = 5;
		sensor_err("[WRITE_PSRAM] preroll_fps is 0, default to 5 fps!!!\n");
	}

	prs->cached_frame_cnt = user_cfg->frame_cnt;
	prs->pre_readback_pending = false;
	tmp_wsize_preroll->fps_fixed = user_cfg->preroll_fps;
	tmp_wsize_preroll->vts = tmp_wsize_preroll->pclk/user_cfg->preroll_fps/tmp_wsize_preroll->hts;
	tmp_wsize_preroll->intg_max = (tmp_wsize_preroll->vts - 5) << 4;

	psram_final_addr = CV4003_PSRAM_SIZE_BYTES;

	// check if calculated address exceeds PSRAM capacity
	if (psram_final_addr > CV4003_PSRAM_SIZE_BYTES) {
		uint32_t max_frames;
#if PREROLL_RAW8
		max_frames = CV4003_PSRAM_SIZE_BYTES / (tmp_wsize_preroll->width * tmp_wsize_preroll->height * 1);
#else
		max_frames = CV4003_PSRAM_SIZE_BYTES / (tmp_wsize_preroll->width * tmp_wsize_preroll->height * 10 / 8);
#endif

		if (max_frames == 0) {
			max_frames = 1;
		}

		user_cfg->frame_cnt = max_frames;
		prs->cached_frame_cnt = max_frames;

		sensor_err("[WRITE_PSRAM] requested frames exceed PSRAM capacity. adjusted to %d frames (PSRAM size: %d MB)\n",
					max_frames, CV4003_PSRAM_SIZE_MB);
	}

	psram_final_addr -= 1;
	sensor_print("[WRITE_PSRAM] psram_final_addr:%d, fnt:%d, w:%d, h:%d, PSRAM_SIZE:%dMB\n",
		psram_final_addr, user_cfg->frame_cnt, tmp_wsize_preroll->width, tmp_wsize_preroll->height, CV4003_PSRAM_SIZE_MB);

	/* ============== AE INFO CALCULATION ============== */
	ret = calculate_ae_info(sd, tmp_wsize_full, tmp_wsize_preroll, &ae_result);
	if (ret < 0) {
		sensor_err("[WRITE_PSRAM] AE calculation failed, ret=%d\n", ret);
		return ret;
	}

	if (seq->stream_off_seq && ops->write_array) {
		ret = ops->write_array(sd, seq->stream_off_seq,
			seq->stream_off_seq_size);
		usleep_range(30000, 31000);
	}

	/* ====================== PSRAM WRITE ====================== */
	if (ops->reset)
		ret = ops->reset(sd);

	if (ops->write_array)
		ret = ops->write_array(sd, seq->psram_write_seq,
				 seq->psram_write_seq_size);
	if (ret < 0) {
		sensor_err("[WRITE_PSRAM] write prerecord_regs error\n");
		return ret;
	} else {
		sensor_print("[WRITE_PSRAM] write prerecord_regs success\n");
	}

	cv4003_set_fps_psram_write(sd, user_cfg->preroll_fps, tmp_wsize_preroll);

	cv4003_set_psram_final_addr(sd, psram_final_addr);

	cv4003_set_preroll_max_frame(seq->psram_full_flag_seq, user_cfg->frame_cnt, seq->psram_full_flag_seq_size);

	if (ops->write_array)
		ret = ops->write_array(sd, seq->psram_full_flag_seq,
				 seq->psram_full_flag_seq_size);

	/* ============== MOTION DETECTION ============== */
	if (!user_cfg || user_cfg->md_enable) {
		if (ops->write_array)
			ret = ops->write_array(sd, seq->motion_detection_seq,
				 seq->motion_detection_seq_size);
		sensor_print("[WRITE_PSRAM] Motion detection sequence completed\n");
	}

	/* ============== SET EXPOSURE GAIN ============== */
	if (seq->stream_on_seq && ops->write_array)
		ops->write_array(sd, seq->stream_on_seq,
			seq->stream_on_seq_size);

	// set preroll active flag and record start time
	prs->is_preroll_active = true;
	prs->is_get_finaladdr = false;
#if USE_KERNEL_TIME
	prs->preroll_start_time = ktime_get();
	prs->preroll_end_time = prs->preroll_start_time;
#endif

	if (seq->interrupt_seq && ops->write_array)
		ops->write_array(sd, seq->interrupt_seq,
			seq->interrupt_seq_size);

	return ret;
}

static bool is_psram_overwritten_by_time(struct sensor_win_size *tmp_wsize_preroll, uint16_t usr_frame_cnt, s64 preroll_cost_time)
{
	bool result = false;
	uint16_t max_frame_time = usr_frame_cnt * 1000 / tmp_wsize_preroll->fps_fixed;

	if (preroll_cost_time > max_frame_time)
		result = true;

	return result;
}

static bool is_psram_overwritten_by_size(struct sensor_win_size *tmp_wsize_preroll, uint32_t final_addr)
{
	bool result = true;
	uint32_t frame_size;

#if PREROLL_RAW8
	frame_size = tmp_wsize_preroll->width * tmp_wsize_preroll->height * 1; // RAW8 8bit
#else
	frame_size = tmp_wsize_preroll->width * tmp_wsize_preroll->height * 10 / 8; // RAW10 10bit
#endif

	sensor_print("[READBACK_PSRAM] checking if psram overwritten: preroll_final_addr=0x%08x, frame_size=0x%08x\n", final_addr, frame_size);
	if ((final_addr + 1) % frame_size == 0 || final_addr == 0)
		result = false;

	return result;
}

static void cv4003_calculate_psram_readback_region(bool is_overwritten,
		uint32_t usr_frame_addr, uint32_t final_addr, uint32_t last_addr,
		uint32_t *start_addr, uint32_t *end_addr, uint32_t *write_max_addr)
{
	if (is_overwritten) {
		if (usr_frame_addr > last_addr)
			*start_addr = final_addr - usr_frame_addr + last_addr + 1;
		else
			*start_addr = last_addr - usr_frame_addr;
		*end_addr = last_addr;
	} else {
		*start_addr = 0;
		if (usr_frame_addr >= last_addr)
			*end_addr = last_addr;
		else
			*end_addr = usr_frame_addr;
		final_addr = last_addr;
	}
	*write_max_addr = final_addr;
}

static int cv4003_set_psram_readback_region(struct v4l2_subdev *sd,
		uint32_t start_addr, uint32_t end_addr, uint32_t write_max_addr)
{
	const struct preroll_seq_list *seq = g_cv4003_preroll.seq_list;
	int ret = 0;

	SET_SENSOR_ARRAY_VALUE_U32(seq->psram_rd_start_addr_seq,
				 seq->psram_rd_start_addr_seq_size, start_addr);
	SET_SENSOR_ARRAY_VALUE_U32(seq->psram_rd_end_addr_seq,
				 seq->psram_rd_end_addr_seq_size, end_addr);

	ret = cv4003_set_psram_final_addr(sd, write_max_addr);
	if (ret < 0)
		return ret;

	ret = cv4003_sensor_write_array(sd, seq->psram_rd_start_addr_seq,
				 seq->psram_rd_start_addr_seq_size);
	if (ret < 0)
		return ret;

	ret = cv4003_sensor_write_array(sd, seq->psram_rd_end_addr_seq,
				 seq->psram_rd_end_addr_seq_size);

	return ret;
}

static int preroll_psram_readback(struct v4l2_subdev *sd, struct sensor_preroll_cfg *preroll_cfg)
{

	int ret = 0;
	struct sensor_info *info = to_state(sd);
	struct preroll_dev *dev = &g_cv4003_preroll;
	const struct preroll_seq_list *seq = dev->seq_list;
	const struct sensor_rw_ops *ops = dev->rw_ops;
	struct psram_readback_state *prs = dev->psram_state;
	struct sensor_win_size *tmp_wsize_preroll, *tmp_wsize_full;
	uint32_t usr_frame_addr = 0, final_addr = 0;
	uint32_t frame_size = 0;
	uint32_t start_addr, end_addr, write_max_addr;
	uint32_t pre_frames;
	uint32_t pre_end_addr;
	bool pre_readback;
	uint32_t preroll_boot_index;
	int final_fps;
	uint32_t cv4003_frame_length;
	struct sensor_preroll_cfg *user_cfg = preroll_cfg;

	sensor_print("[PREROLL_DBG] preroll_psram_readback entry: readback_fps=%d, resolution_idx=%d, prerecord_mode_last=%d, is_get_finaladdr=%d, ops=%p\n",
		user_cfg->readback_fps, user_cfg->resolution_idx,
		info->prerecord_mode_last, prs->is_get_finaladdr, ops);

	if (info->prerecord_mode_last == 0 && prs->is_get_finaladdr == false) {
		if (detect_is_preroll_active(sd)) {
			prs->is_preroll_active = true;
		} else {
			sensor_err("preroll not active!!!, maybe first power-on, never entered preroll, readback fail!\n");
			return -1;
		}
	}

	preroll_boot_index = user_cfg->resolution_idx;
	if (preroll_boot_index >= ARRAY_SIZE(sensor_preroll_formats) || preroll_boot_index >= ARRAY_SIZE(sensor_full_formats)) {
		preroll_boot_index = 0;
		sensor_err("[READBACK_PSRAM] invalid resolution_idx: %d, using default 0\n", user_cfg->resolution_idx);
	}

	tmp_wsize_preroll = &sensor_preroll_formats[preroll_boot_index];
	tmp_wsize_full = &sensor_full_formats[preroll_boot_index];
	final_addr = CV4003_PSRAM_SIZE_BYTES;

	/* ============== FPS CALCULATION ============== */
	final_fps = user_cfg->readback_fps;
	cv4003_frame_length = 0;
	ret = cv4003_calculate_fps_psram_readback(sd, user_cfg->readback_fps, tmp_wsize_preroll, &cv4003_frame_length);
	if (ret < 0) {
		sensor_err("[READBACK_PSRAM] fps calculation failed, ret=%d\n", ret);
		return ret;
	}

	/* ============== AE INFO CALCULATION ============== */
	ret = calculate_ae_info(sd, tmp_wsize_full, tmp_wsize_preroll, &ae_result);
	if (ret < 0) {
		sensor_err("[WRITE_PSRAM] ae calculation failed, ret=%d\n", ret);
		return ret;
	}

	if (prs->cached_frame_cnt > 0) {
		if (user_cfg->frame_cnt > prs->cached_frame_cnt) {
			sensor_err("[READBACK_PSRAM] requested frame count %d exceeds cached frame count %d, adjusting to %d\n",
				user_cfg->frame_cnt, prs->cached_frame_cnt, prs->cached_frame_cnt);
			user_cfg->frame_cnt = prs->cached_frame_cnt;
		}
		if (!prs->is_get_finaladdr && prs->is_preroll_active) {
				cv4003_read_psram_final_addr(sd, &prs->preroll_final_addr);
				prs->is_get_finaladdr = true;
		}
	} else {
		if (prs->is_get_finaladdr) {
			prs->is_overwritten = is_psram_overwritten_by_size(tmp_wsize_preroll, prs->preroll_final_addr);
			if (!prs->is_overwritten) {
#if PREROLL_RAW8
				prs->cached_frame_cnt = (uint32_t)((prs->preroll_final_addr + 1) / (tmp_wsize_preroll->width * tmp_wsize_preroll->height * 1));
#else
				prs->cached_frame_cnt = (uint32_t)(prs->preroll_final_addr + 1) / (tmp_wsize_preroll->width * tmp_wsize_preroll->height * 10 / 8);
#endif
				sensor_print("[READBACK_PSRAM] cal cached_frame_cnt %d\n", prs->cached_frame_cnt);
			} else {
				prs->cached_frame_cnt = user_cfg->frame_cnt;
				sensor_print("[READBACK_PSRAM] setting cached frame count to %d (user_cfg->frame_cnt: %d) - possible power-off reboot scenario\n", prs->cached_frame_cnt, user_cfg->frame_cnt);
			}
		} else {
				prs->cached_frame_cnt = user_cfg->frame_cnt;
				sensor_print("[READBACK_PSRAM] setting cached frame count to %d (user_cfg->frame_cnt: %d) - possible power-off reboot scenario\n", prs->cached_frame_cnt, user_cfg->frame_cnt);
		}
		if (!prs->is_get_finaladdr && prs->is_preroll_active) {
				cv4003_read_psram_final_addr(sd, &prs->preroll_final_addr);
				prs->is_get_finaladdr = true;
		}
	}

#if PREROLL_RAW8
	frame_size = tmp_wsize_preroll->width * tmp_wsize_preroll->height;
#else
	frame_size = tmp_wsize_preroll->width * tmp_wsize_preroll->height * 10 / 8;
#endif
	usr_frame_addr = user_cfg->frame_cnt * frame_size;

	if (frame_size == 0 || usr_frame_addr == 0 || final_addr == 0) {
		sensor_err("[READBACK_PSRAM] addr error, usr_frame_addr:0x%08x, final_addr:0x%08x\n", usr_frame_addr, final_addr);
		return -1;
	}
	usr_frame_addr -= 1;
	final_addr -= 1;

	sensor_print("[READBACK_PSRAM] usr_frame_addr:0x%08x, max_addr:0x%08x, cached_fnt:%d, usr_fnt:%d, w:%d, h:%d", usr_frame_addr, final_addr, prs->cached_frame_cnt, user_cfg->frame_cnt, tmp_wsize_preroll->width, tmp_wsize_preroll->height);

#if USE_KERNEL_TIME
	if (prs->is_preroll_active) {
		prs->is_preroll_active = false;
		prs->preroll_end_time = ktime_get();
	}
#endif

	/* ============== PSRAM READBACK ============== */
	if (seq->stream_off_seq && ops->write_array) {
		ret = ops->write_array(sd, seq->stream_off_seq,
			seq->stream_off_seq_size);
		usleep_range(30000, 31000);
	}
	if (ops->reset)
		ret = ops->reset(sd);

#if USE_KERNEL_TIME
	if (prs->preroll_end_time.tv64 <= prs->preroll_start_time.tv64) {
		sensor_err("[READBACK_PSRAM] invalid preroll time range: end_time (%lld ns) <= start_time (%lld ns)\n",
				ktime_to_ns(prs->preroll_end_time), ktime_to_ns(prs->preroll_start_time));
		prs->preroll_end_time = ktime_add_ns(prs->preroll_start_time, 1);
	}

	prs->is_overwritten = is_psram_overwritten_by_time(tmp_wsize_preroll, user_cfg->frame_cnt,
		ktime_ms_delta(prs->preroll_end_time, prs->preroll_start_time));
	sensor_print("[READBACK_PSRAM] is_overwritten = %d, judge by time\n", prs->is_overwritten);
#else
	prs->is_overwritten = is_psram_overwritten_by_size(tmp_wsize_preroll, prs->preroll_final_addr);
	sensor_print("[READBACK_PSRAM] is_overwritten = %d, judge by size\n", prs->is_overwritten);
#endif

	if (ops->write_array)
		ret = ops->write_array(sd, seq->psram_readback_seq, seq->psram_readback_seq_size);
	if (ret < 0) {
		sensor_err("[READBACK_PSRAM] write playback prerecord_regs error\n");
		return ret;
	} else {
		sensor_print("[READBACK_PSRAM] write playback prerecord_regs sucess\n");
	}

	if (cv4003_frame_length != 0)
		cv4003_set_fps_psram_readback(sd, cv4003_frame_length, final_fps);

	/* Preserve the original ring-buffer calculation for the full replay. */
	cv4003_calculate_psram_readback_region(prs->is_overwritten,
		usr_frame_addr, final_addr, prs->preroll_final_addr,
		&start_addr, &end_addr, &write_max_addr);

	pre_readback = CV4003_PREROLL_READBACK_PRE_FRAMES_FIRST &&
		cv4003_preroll_readback_pre_frames > 0 &&
		!prs->pre_readback_pending;

	if (pre_readback) {
		pre_frames = min(cv4003_preroll_readback_pre_frames, (uint32_t)user_cfg->frame_cnt);
		pre_end_addr = (uint32_t)(((uint64_t)start_addr + (uint64_t)pre_frames * frame_size - 1) % ((uint64_t)write_max_addr + 1));
		sensor_print("[READBACK_PSRAM] pre-read first %u frames: start_addr:0x%08x, end_addr:0x%08x, full_end_addr:0x%08x, last_addr:0x%08x\n",
			pre_frames, start_addr, pre_end_addr, end_addr,
			prs->preroll_final_addr);

		ret = cv4003_set_psram_readback_region(sd, start_addr, pre_end_addr, write_max_addr);
		if (ret == 0)
			prs->pre_readback_pending = true;
	} else {
		sensor_print("[READBACK_PSRAM] full replay: start_addr:0x%08x, end_addr:0x%08x, last_addr:0x%08x\n",
			start_addr, end_addr, prs->preroll_final_addr);
		ret = cv4003_set_psram_readback_region(sd, start_addr, end_addr,
			write_max_addr);
		prs->pre_readback_pending = false;
	}

	if (seq->stream_on_seq && ops->write_array)
		ops->write_array(sd, seq->stream_on_seq,
			seq->stream_on_seq_size);

	return ret;
}

static struct sensor_ae cv4003_ae_full = {
	.expo_seq = cv4003_full_expo_read_seq,
	.gain_seq = cv4003_full_gain_read_seq,
	.info = NULL,
};

static struct sensor_ae cv4003_ae_preroll = {
	.expo_seq = cv4003_preroll_expo_read_seq,
	.gain_seq = cv4003_preroll_gain_read_seq,
	.info = NULL,
};

static struct ae_ligature cv4003_ae_ligature = {
	.full = &cv4003_ae_full,
	.preroll = &cv4003_ae_preroll,
};

/* Preroll sequence list - maps all register sequences */
static const struct preroll_seq_list cv4003_preroll_seq = {
	.psram_write_seq = cv4003iot_preroll_1280x720_5fps_write_opi_psram,
	.psram_write_seq_size = ARRAY_SIZE(cv4003iot_preroll_1280x720_5fps_write_opi_psram),
	.psram_readback_seq = cv4003iot_init_regs_1280X720_30fps_read_opi_psram_to_mipi,
	.psram_readback_seq_size = ARRAY_SIZE(cv4003iot_init_regs_1280X720_30fps_read_opi_psram_to_mipi),
	.stream_on_seq = cv4003_stream_on_seq,
	.stream_on_seq_size = ARRAY_SIZE(cv4003_stream_on_seq),
	.stream_off_seq = cv4003_stream_off_seq,
	.stream_off_seq_size = ARRAY_SIZE(cv4003_stream_off_seq),
	.interrupt_seq = cv4003_interrupt_seq,
	.interrupt_seq_size = ARRAY_SIZE(cv4003_interrupt_seq),
	.motion_detection_seq = cv4003iot_config_regs_motion_detection,
	.motion_detection_seq_size = ARRAY_SIZE(cv4003iot_config_regs_motion_detection),
	.psram_set_final_addr_seq = cv4003iot_config_psram_set_final_addr,
	.psram_set_final_addr_seq_size = ARRAY_SIZE(cv4003iot_config_psram_set_final_addr),
	.psram_rd_start_addr_seq = cv4003iot_config_psram_rd_start_addr,
	.psram_rd_start_addr_seq_size = ARRAY_SIZE(cv4003iot_config_psram_rd_start_addr),
	.psram_rd_end_addr_seq = cv4003iot_config_psram_rd_end_addr,
	.psram_rd_end_addr_seq_size = ARRAY_SIZE(cv4003iot_config_psram_rd_end_addr),
	.psram_full_flag_seq = cv4003iot_psram_full_flag_seq,
	.psram_full_flag_seq_size = ARRAY_SIZE(cv4003iot_psram_full_flag_seq),
	.normal_mode_seq = sensor_2560x1440p30_raw10_regs,
	.normal_mode_seq_size = ARRAY_SIZE(sensor_2560x1440p30_raw10_regs),
};

/* Sensor read/write operations */
static const struct sensor_rw_ops cv4003_rw_ops = {
	.write_array = cv4003_sensor_write_array,
	.reset = cv4003_reset,
};

/* Preroll operations - function pointers to existing implementation */
static const struct preroll_ops cv4003_preroll_ops = {
	.psram_write = preroll_psram_write,
	.psram_readback = preroll_psram_readback,
	.normal_mode = preroll_normal_full,
};

/* Global preroll device instance */
static struct preroll_dev g_cv4003_preroll = {
	.seq_list = &cv4003_preroll_seq,
	.rw_ops = &cv4003_rw_ops,
	.ops = &cv4003_preroll_ops,
	.ae = &cv4003_ae_ligature,
	.psram_state = &psram_state,
};

static int sensor_s_prerecord(struct v4l2_subdev *sd, struct sensor_preroll_cfg *preroll_cfg)
{
	int ret = 0;
	struct sensor_info *info = to_state(sd);
	const struct preroll_ops *ops = g_cv4003_preroll.ops;

	sensor_print("[PREROLL_DBG] sensor_s_prerecord entry: mode=%d, frame_cnt=%d, readback_fps=%d, resolution_idx=%d\n",
		preroll_cfg->preroll_mode, preroll_cfg->frame_cnt,
		preroll_cfg->readback_fps, preroll_cfg->resolution_idx);

	if (!ops) {
		sensor_err("[PREROLL_DBG] ERROR: preroll_ops is NULL!\n");
		return -EINVAL;
	}

	switch (preroll_cfg->preroll_mode) {
	case SENSOR_NORMAL:
		info->prerecord_mode = SENSOR_NORMAL;
		ret = ops->normal_mode(sd, preroll_cfg);
		if (ret < 0) {
			sensor_err("preroll_normal_full failed, ret=%d\n", ret);
		}
		info->prerecord_mode_last = SENSOR_NORMAL;
		break;
	case SENSOR_PRERECORD:
		info->prerecord_mode = SENSOR_PRERECORD;
		ret = ops->psram_write(sd, preroll_cfg);
		if (ret < 0) {
			sensor_err("preroll_psram_write failed, ret=%d\n", ret);
		}
		info->prerecord_mode_last = SENSOR_PRERECORD;
		break;
	case SENSOR_PLAYBACK_PRERECORD:
		info->prerecord_mode = SENSOR_PLAYBACK_PRERECORD;
		ret = ops->psram_readback(sd, preroll_cfg);
		if (ret < 0) {
			sensor_err("preroll_psram_readback failed, ret=%d\n", ret);
		}
		info->prerecord_mode_last = SENSOR_PLAYBACK_PRERECORD;
		break;
	default:
		ret = -EINVAL;
		break;
	}

	return ret;
};

static int sensor_g_is_preroll_active(struct v4l2_subdev *sd, bool *is_preroll_active)
{
	if (psram_state.is_preroll_active || detect_is_preroll_active(sd)) {
		*is_preroll_active = true;
	} else {
		*is_preroll_active = false;
	}
	sensor_print("[GET_ACTIVE] get is_preroll_active is %d\n", *is_preroll_active);

	return 0;
}

static int sensor_s_preroll_final_addr(struct v4l2_subdev *sd, unsigned int *preroll_final_addr)
{
	struct sensor_win_size *tmp_wsize_preroll;

	if (*preroll_final_addr == 0 || *preroll_final_addr >= CV4003_PSRAM_SIZE_BYTES) {
		sensor_err("[SET_FINAL_ADDR] bad final_adder : 0x%08x\n", *preroll_final_addr);
		return -1;
	}

	psram_state.preroll_final_addr = *preroll_final_addr;
	psram_state.is_preroll_active = true;
	psram_state.is_get_finaladdr = true;
	tmp_wsize_preroll = &sensor_preroll_formats[0];

	psram_state.is_overwritten = is_psram_overwritten_by_size(tmp_wsize_preroll, psram_state.preroll_final_addr);
	sensor_print("[SET_FINAL_ADDR] set preroll final addr sucess\n");
	sensor_print("[SET_FINAL_ADDR] is_overwritten = %d, judge by size\n", psram_state.is_overwritten);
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
	case VIDIOC_VIN_SENSOR_SET_PREROLL:
		ret = sensor_s_prerecord(sd, (struct sensor_preroll_cfg *)arg);
		break;
	case VIDIOC_VIN_SENSOR_SET_PREROLL_FINAL_ADDR:
		ret = sensor_s_preroll_final_addr(sd, (unsigned int *)arg);
		break;
	case VIDIOC_VIN_SENSOR_GET_IS_PREROLL_ACTIVE:
		ret = sensor_g_is_preroll_active(sd, (bool *)arg);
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
		.mbus_code = MEDIA_BUS_FMT_SRGGB10_1X10,
		.regs = sensor_fmt_raw,
		.regs_size = ARRAY_SIZE(sensor_fmt_raw),
		.bpp = 1
	},
	{
		.desc = "Raw RGB Bayer",
		.mbus_code = MEDIA_BUS_FMT_SRGGB8_1X8,
		.regs = sensor_fmt_raw,
		.regs_size = ARRAY_SIZE(sensor_fmt_raw),
		.bpp = 1
	},
};
#define N_FMTS ARRAY_SIZE(sensor_formats)

#define N_WIN_SIZES (ARRAY_SIZE(sensor_win_sizes))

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
	data_type get_value = 0;

	ret = cv4003_sensor_write_array(sd, sensor_default_regs,
				 ARRAY_SIZE(sensor_default_regs));
	if (ret < 0) {
		sensor_err("write sensor_default_regs error\n");
		return ret;
	}

	sensor_dbg("sensor_reg_init\n");

	if (info->prerecord_mode == SENSOR_PRERECORD || info->prerecord_mode == SENSOR_NORMAL || info->prerecord_mode == SENSOR_PLAYBACK_PRERECORD) {
		if (info->prerecord_mode == SENSOR_PLAYBACK_PRERECORD)
			info->fmt = &sensor_formats[1];
		else if (info->prerecord_mode == SENSOR_NORMAL)
			info->fmt = &sensor_formats[0];

		sensor_fmt = info->fmt;
		if (info->prerecord_mode == SENSOR_PLAYBACK_PRERECORD
			|| info->prerecord_mode == SENSOR_NORMAL) {
			ret = cv4003_sensor_write_array(sd, sensor_fmt->regs,
						       sensor_fmt->regs_size);
			if (ret < 0) {
				sensor_err("write sensor_fmt regs error\n");
				return ret;
			}

			if (info->prerecord_mode == SENSOR_PLAYBACK_PRERECORD) {
				sensor_print("in playback mode; stream on\n");
				sensor_write(sd, 0x3000, 0x00);
			}
			sensor_print("[PREROLL_DBG] mode %d: force format = %s, mbus_code = 0x%x\n",
				     info->prerecord_mode, sensor_fmt->desc,
				     sensor_fmt->mbus_code);
		}
	} else {
		 cv4003_sensor_write_array(sd, sensor_fmt->regs, sensor_fmt->regs_size);
		 sensor_print("write regs w:%d h:%d fps:%d\n", wsize->width, wsize->height, wsize->fps_fixed);
	}
#if defined CONFIG_VIN_INIT_MELIS
	if (info->preview_first_flag) {
		sensor_print("conf vin already init melis, not conf again!\n");
		info->preview_first_flag = 0;
	} else {
		if (wsize->regs) {
			sensor_print("write regs w:%d h:%d fps:%d\n", wsize->width, wsize->height, wsize->fps_fixed);
			cv4003_sensor_write_array(sd, wsize->regs, wsize->regs_size);
			sensor_write(sd, 0x3000, 0x00);  // stream on
		}
		if (info->exp && info->gain) {
			exp_gain.exp_val = info->exp;
			exp_gain.gain_val = info->gain;
		} else {
			exp_gain.exp_val = 15408;
			exp_gain.gain_val = 32;
		}
		sensor_s_exp_gain(sd, &exp_gain);
	}
#else
	// if (wsize->regs) {
	//	sensor_print("write regs w:%d h:%d fps:%d\n", wsize->width, wsize->height, wsize->fps_fixed);
	//	cv4003_sensor_write_array(sd, wsize->regs, wsize->regs_size);
	// }
#endif
	if (wsize->set_size)
		wsize->set_size(sd);

	info->width = wsize->width;
	info->height = wsize->height;
	cv4003_sensor_vts = wsize->vts;

	sensor_read(sd, 0x3221, &get_value);

	sensor_print("s_fmt set width = %d, height = %d, 0x3221 = 0x%x\n", wsize->width,
		     wsize->height, get_value);

	return 0;
}

static int sensor_s_stream(struct v4l2_subdev *sd, int enable)
{
	struct sensor_info *info = to_state(sd);

	sensor_print("%s on = %d, %d*%d fps: %d code: %x\n", __func__, enable,
		     info->current_wins->width, info->current_wins->height,
		     info->current_wins->fps_fixed, info->fmt->mbus_code);

	if (!enable) {
		return 0;
	}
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
	info->combo_mode = CMB_TERMINAL_RES | CMB_PHYA_OFFSET3 | MIPI_NORMAL_MODE;
	//info->combo_mode = CMB_PHYA_OFFSET2 | MIPI_NORMAL_MODE;
	info->stream_seq = MIPI_BEFORE_SENSOR;
	info->af_first_flag = 1;
	//info->time_hs = 0x21;
#if IS_ENABLED(CONFIG_VIN_INIT_MELIS)
	info->preview_first_flag = 1;
#else
	info->preview_first_flag = 0;
#endif
	info->exp = 0;
	info->gain = 0;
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

MODULE_DEVICE_TABLE(i2c, sensor_id);

static struct i2c_driver sensor_driver[] = {
	{
		.driver = {
			   .owner = THIS_MODULE,
			   .name = SENSOR_NAME,
			   },
		.probe = sensor_probe,
		.remove = sensor_remove,
		.id_table = sensor_id,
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
