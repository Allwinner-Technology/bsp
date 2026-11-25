/* SPDX-License-Identifier: GPL-2.0-only
 * Copyright (C) 2020-2026 Allwinner Technology Co., Ltd.
 */
/*
 * A V4L2 driver for nvp6324 cameras and AHD Coax protocol.
 */

u32 nvp6324_i2c_write(u8 da, u8 reg, u8 val);
u32 nvp6324_i2c_read(u8 da, u8 reg);
int check_id(unsigned int dec);
int check_rev(unsigned int dec);
void read_bank_value(void);
int nvp6324_init(int mode);
