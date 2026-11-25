/* SPDX-License-Identifier: GPL-2.0-only
 * Copyright (C) 2020-2026 Allwinner Technology Co., Ltd.
 */
/*
 * A header of V4L2 driver for nvp6158c cameras.
 */

#include <uapi/media/sunxi_camera_v2.h>

u32 gpio_i2c_write(u8 da, u8 reg, u8 val);
u32 gpio_i2c_read(u8 da, u8 reg);
int check_nvp6158_id(unsigned int dec);
int check_nvp6158_rev(unsigned int dec);
int nvp6158_init_hardware(int video_mode);
int check_nvp6158_novid(unsigned int dec);
void nvp6158_dump_bank(int bank);
int nvp6158_init_ch_hardware(struct tvin_init_info *info);
