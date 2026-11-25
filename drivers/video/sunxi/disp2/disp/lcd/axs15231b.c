/* SPDX-License-Identifier: GPL-2.0-only
 * Copyright (C) 2020-2026 Allwinner Technology Co., Ltd.
 */
/*
 * lcd_used            = <1>;
 * lcd_driver_name     = "axs15231b";
 * lcd_backlight       = <150>;
 * lcd_if              = <1>;
 * lcd_x               = <320>;
 * lcd_y               = <480>;
 * lcd_width           = <108>;
 * lcd_height          = <64>;
 * lcd_dclk_freq       = <18>;
 * lcd_pwm_used        = <1>;
 * lcd_pwm_ch          = <8>;
 * lcd_pwm_freq        = <50000>;
 * lcd_pwm_pol         = <1>;
 * lcd_pwm_max_limit   = <255>;
 * lcd_hbp             = <60>;
 * lcd_ht              = <298>;
 * lcd_hspw            = <30>;
 * lcd_vbp             = <340>;
 * lcd_vt              = <336>;
 * lcd_vspw            = <2>;
 * lcd_frm             = <1>;
 * lcd_io_phase        = <0x0000>;
 * lcd_hv_clk_phase    = <0>;
 * lcd_hv_sync_polarity= <0>;
 * lcd_hv_data_polarity = <1>;
 * lcd_gamma_en        = <0>;
 * lcd_bright_curve_en = <0>;
 * lcd_cmap_en         = <0>;
 * lcdgamma4iep        = <22>;
 * lcd_cpu_mode        = <1>;
 * lcd_cpu_te          = <1>;
 * lcd_cpu_if	    = <12>;
 * lcd_hv_if	    	= <0>;
 * lcd_hv_srgb_seq	    = <0>;
 * lcd_rb_swap			= <0>;
 * lcd_gpio_0 = <&pio PE 16 1 0 3 0>;
 * lcd_gpio_1 = <&pio PE 17 1 0 3 0>;
 * pinctrl-0 = <&rgb8_pins_a>;
 * pinctrl-1 = <&rgb8_pins_b>;
 */

#ifndef _AXS15231B_H
#define _AXS15231B_H

#include "axs15231b.h"

#include "panels.h"

#define CPU_TRI_MODE

#define DBG_INFO(format, args...) \
    (printk("[AXS15231B LCD INFO] LINE:%04d-->%s:" format, __LINE__, __func__, ##args))
#define DBG_ERR(format, args...) \
    (printk("[AXS15231B LCD ERR] LINE:%04d-->%s:" format, __LINE__, __func__, ##args))
#define panel_reset(val) sunxi_lcd_gpio_set_value(sel, 0, val)
#define lcd_cs(val) sunxi_lcd_gpio_set_value(sel, 1, val)
#define WR_CMD_00 0

static void lcd_panel_axs15231b_init(u32 sel, struct disp_panel_para *info);
static void LCD_power_on(u32 sel);
static void LCD_power_off(u32 sel);
static void LCD_bl_open(u32 sel);
static void LCD_bl_close(u32 sel);

static void LCD_panel_init(u32 sel);
static void LCD_panel_exit(u32 sel);

static void LCD_cfg_panel_info(struct panel_extend_para *info)
{
#if defined(__DISP_TEMP_CODE__)
    u32 i = 0, j = 0;
    u32 items;
    u8 lcd_gamma_tbl[][2] = {
        /* {input value, corrected value} */
        {0, 0},     {15, 15},   {30, 30},   {45, 45},   {60, 60},   {75, 75},
        {90, 90},   {105, 105}, {120, 120}, {135, 135}, {150, 150}, {165, 165},
        {180, 180}, {195, 195}, {210, 210}, {225, 225}, {240, 240}, {255, 255},
    };

    u32 lcd_cmap_tbl[2][3][4] = {
        {
            {LCD_CMAP_G0, LCD_CMAP_B1, LCD_CMAP_G2, LCD_CMAP_B3},
            {LCD_CMAP_B0, LCD_CMAP_R1, LCD_CMAP_B2, LCD_CMAP_R3},
            {LCD_CMAP_R0, LCD_CMAP_G1, LCD_CMAP_R2, LCD_CMAP_G3},
        },
        {
            {LCD_CMAP_B3, LCD_CMAP_G2, LCD_CMAP_B1, LCD_CMAP_G0},
            {LCD_CMAP_R3, LCD_CMAP_B2, LCD_CMAP_R1, LCD_CMAP_B0},
            {LCD_CMAP_G3, LCD_CMAP_R2, LCD_CMAP_G1, LCD_CMAP_R0},
        },
    };

    items = sizeof(lcd_gamma_tbl) / 2;
    for (i = 0; i < items - 1; i++) {
        u32 num = lcd_gamma_tbl[i + 1][0] - lcd_gamma_tbl[i][0];

        for (j = 0; j < num; j++) {
            u32 value = 0;

            value =
                lcd_gamma_tbl[i][1] + ((lcd_gamma_tbl[i + 1][1] - lcd_gamma_tbl[i][1]) * j) / num;
            info->lcd_gamma_tbl[lcd_gamma_tbl[i][0] + j] = (value << 16) + (value << 8) + value;
        }
    }
    info->lcd_gamma_tbl[255] = (lcd_gamma_tbl[items - 1][1] << 16) +
                               (lcd_gamma_tbl[items - 1][1] << 8) + lcd_gamma_tbl[items - 1][1];

    memcpy(info->lcd_cmap_tbl, lcd_cmap_tbl, sizeof(lcd_cmap_tbl));
#endif
}

static s32 LCD_open_flow(u32 sel)
{
    LCD_OPEN_FUNC(sel, LCD_power_on, 120);
    LCD_OPEN_FUNC(sel, LCD_bl_open, 0);
#ifdef CPU_TRI_MODE
    LCD_OPEN_FUNC(sel, LCD_panel_init, 100);
    LCD_OPEN_FUNC(sel, sunxi_lcd_tcon_enable, 50);
#else
    LCD_OPEN_FUNC(sel, sunxi_lcd_tcon_enable, 100);
    LCD_OPEN_FUNC(sel, LCD_panel_init, 50);
#endif
    // LCD_OPEN_FUNC(sel, LCD_bl_open, 0);

    return 0;
}

static s32 LCD_close_flow(u32 sel)
{
    LCD_CLOSE_FUNC(sel, LCD_bl_close, 20);
#ifdef CPU_TRI_MODE
    LCD_CLOSE_FUNC(sel, sunxi_lcd_tcon_disable, 10);
    LCD_CLOSE_FUNC(sel, LCD_panel_exit, 50);
#else
    LCD_CLOSE_FUNC(sel, LCD_panel_exit, 10);
    LCD_CLOSE_FUNC(sel, sunxi_lcd_tcon_disable, 10);
#endif
    LCD_CLOSE_FUNC(sel, LCD_power_off, 0);

    return 0;
}

static void LCD_power_on(u32 sel)
{
    /* config lcd_power pin to open lcd power0 */
    sunxi_lcd_power_enable(sel, 0);
    sunxi_lcd_pin_cfg(sel, 1);
}

static void LCD_power_off(u32 sel)
{
    /* lcd_cs, active low */
    lcd_cs(1);
    sunxi_lcd_delay_ms(10);
    /* lcd_rst, active hight */
    panel_reset(1);
    sunxi_lcd_delay_ms(10);

    sunxi_lcd_pin_cfg(sel, 0);
    /* config lcd_power pin to close lcd power0 */
    sunxi_lcd_power_disable(sel, 0);
}

static void LCD_bl_open(u32 sel)
{
    printk("LCD_bl_open\n");
    sunxi_lcd_pwm_enable(sel);
    /* config lcd_bl_en pin to open lcd backlight */
    sunxi_lcd_backlight_enable(sel);
}

static void LCD_bl_close(u32 sel)
{
    /* config lcd_bl_en pin to close lcd backlight */
    sunxi_lcd_backlight_disable(sel);
    sunxi_lcd_pwm_disable(sel);
}

/* static int bootup_flag = 0; */
static void LCD_panel_init(u32 sel)
{
    struct disp_panel_para *info = kmalloc(sizeof(struct disp_panel_para), GFP_KERNEL);
    printk("LCD_panel_init\n");
    DBG_INFO("\n");
    bsp_disp_get_panel_info(sel, info);
    lcd_panel_axs15231b_init(sel, info);

    kfree(info);
    return;
}

static void LCD_panel_exit(u32 sel)
{
    sunxi_lcd_delay_ms(50);
    sunxi_lcd_cpu_write_index(0, 0x28);
    sunxi_lcd_delay_ms(50);
    sunxi_lcd_cpu_write_index(0, 0x10);
}

static void lcd_panel_set_window(u32 sel, u32 x, u32 y, u32 width, u32 height)
{
    int x_end = 0;
    int y_end = 0;

    x_end = x + width - 1;
    y_end = y + height - 1;

    sunxi_lcd_cpu_write_index(sel, 0x2a);
    sunxi_lcd_cpu_write_data(sel, (x >> 8) & 0xff);
    sunxi_lcd_cpu_write_data(sel, x & 0xff);
    sunxi_lcd_cpu_write_data(sel, (x_end >> 8) & 0xff);
    sunxi_lcd_cpu_write_data(sel, x_end & 0xff);

    // set row address
    sunxi_lcd_cpu_write_index(sel, 0x2b);
    sunxi_lcd_cpu_write_data(sel, (y >> 8) & 0xff);
    sunxi_lcd_cpu_write_data(sel, y & 0xff);
    sunxi_lcd_cpu_write_data(sel, (y_end >> 8) & 0xff);
    sunxi_lcd_cpu_write_data(sel, y_end & 0xff);
}

// 填充测试函数：向屏幕写入测试图案
static void lcd_fill_test_pattern(u32 sel, u32 width, u32 height)
{
    u32 i, j;
    u16 color;
    u32 total_pixels = width * height;

    DBG_INFO("Starting LCD fill test: %dx%d\n", width, height);

    // // 设置全屏窗口
    // lcd_panel_set_window(sel, 0, 0, width, height);

    // // 发送写显存命令
    // sunxi_lcd_cpu_write_index(sel, 0x2C);

    // 填充测试图案：分为4个区域，不同颜色
    for (i = 0; i < height; i++) {
        for (j = 0; j < width; j++) {
            if (i < height / 4) {
                color = 0xF800;  // 红色 (RGB565)
            } else if (i < height / 2) {
                color = 0x07E0;  // 绿色
            } else if (i < height * 3 / 4) {
                color = 0x001F;  // 蓝色
            } else {
                color = 0xFFFF;  // 白色
            }

            // 写入像素数据 (RGB565格式，2字节)
            sunxi_lcd_cpu_write_data(sel, (color >> 8) & 0xff);
            sunxi_lcd_cpu_write_data(sel, color & 0xff);
        }
    }

    DBG_INFO("LCD fill test completed: %d pixels written\n", total_pixels);
}

// 简化版填充测试：只填充单色
static void lcd_simple_fill_test(u32 sel, u32 width, u32 height, u16 color)
{
    u32 i;
    u32 total_pixels = width * height;

    DBG_INFO("Starting simple fill test: %dx%d, color=0x%04x\n", width, height, color);

    // // 设置全屏窗口
    // lcd_panel_set_window(sel, 0, 0, width, height);

    // // 发送写显存命令
    // sunxi_lcd_cpu_write_index(sel, 0x2C);

    // 填充单色
    for (i = 0; i < total_pixels; i++) {
        sunxi_lcd_cpu_write_data(sel, (color >> 8) & 0xff);
        sunxi_lcd_cpu_write_data(sel, color & 0xff);
    }

    DBG_INFO("Simple fill test completed: %d pixels written\n", total_pixels);
}

static void lcd_panel_axs15231b_init(u32 sel, struct disp_panel_para *info)
{
    printk("lcd_panel_axs15231b_init\n");
#if 0
	DBG_INFO("\n");
	/* lcd_cs, active low */
	lcd_cs(0);
	sunxi_lcd_delay_ms(10);
	panel_reset(1);
	sunxi_lcd_delay_ms(20);
	panel_reset(0);
	sunxi_lcd_delay_ms(20);
	panel_reset(1);
	sunxi_lcd_delay_ms(130);

	sunxi_lcd_delay_ms(10);
	sunxi_lcd_cpu_write_index(0, 0x11);
	sunxi_lcd_delay_ms(50);
	sunxi_lcd_cpu_write_index(0, 0x29);
	sunxi_lcd_delay_ms(100);
	sunxi_lcd_delay_ms(100);
	sunxi_lcd_delay_ms(100);
	sunxi_lcd_delay_ms(100);
#else
    DBG_INFO("axs15231b_init\n");
    lcd_cs(0);
    sunxi_lcd_delay_ms(20);
    panel_reset(1);
    sunxi_lcd_delay_ms(5);
    panel_reset(0);
    sunxi_lcd_delay_ms(5);
    panel_reset(1);
    sunxi_lcd_delay_ms(100);

    sunxi_lcd_cpu_write_index(0, 0xBB);
#if WR_CMD_00
    sunxi_lcd_cpu_write_index(0, 0x00);
#endif
    sunxi_lcd_cpu_write_data(0, 0x00);  // 0
    sunxi_lcd_cpu_write_data(0, 0x00);  // 1
    sunxi_lcd_cpu_write_data(0, 0x00);  // 2
    sunxi_lcd_cpu_write_data(0, 0x00);  // 3
    sunxi_lcd_cpu_write_data(0, 0x00);  // 4
    sunxi_lcd_cpu_write_data(0, 0x00);  // 5
    sunxi_lcd_cpu_write_data(0, 0x5A);  // 6
    sunxi_lcd_cpu_write_data(0, 0xA5);  // 7

    sunxi_lcd_cpu_write_index(0, 0xA0);
#if WR_CMD_00
    sunxi_lcd_cpu_write_index(0, 0x00);
#endif
    sunxi_lcd_cpu_write_data(0, 0x00);  // 0
    sunxi_lcd_cpu_write_data(0, 0x10);  // 1
    sunxi_lcd_cpu_write_data(0, 0x00);  // 2
    sunxi_lcd_cpu_write_data(0, 0x02);  // 3
    sunxi_lcd_cpu_write_data(0, 0x00);  // 4
    sunxi_lcd_cpu_write_data(0, 0x00);  // 5
    sunxi_lcd_cpu_write_data(0, 0x04);  // 6
    sunxi_lcd_cpu_write_data(0, 0x3F);  // 7
    sunxi_lcd_cpu_write_data(0, 0x20);  // 8
    sunxi_lcd_cpu_write_data(0, 0x05);  // 9
    sunxi_lcd_cpu_write_data(0, 0x3F);  // 10
    sunxi_lcd_cpu_write_data(0, 0x3F);  // 11
    sunxi_lcd_cpu_write_data(0, 0x00);  // 12
    sunxi_lcd_cpu_write_data(0, 0x00);  // 13
    sunxi_lcd_cpu_write_data(0, 0x00);  // 14
    sunxi_lcd_cpu_write_data(0, 0x00);  // 15
    sunxi_lcd_cpu_write_data(0, 0x00);  // 16

    sunxi_lcd_cpu_write_index(0, 0xA2);
#if WR_CMD_00
    sunxi_lcd_cpu_write_index(0, 0x00);
#endif
    sunxi_lcd_cpu_write_data(0, 0x30);  // 0
    sunxi_lcd_cpu_write_data(0, 0x14);  // 1
    sunxi_lcd_cpu_write_data(0, 0x26);  // 2
    sunxi_lcd_cpu_write_data(0, 0x14);  // 3
    sunxi_lcd_cpu_write_data(0, 0xB0);  // 4
    sunxi_lcd_cpu_write_data(0, 0x70);  // 5
    sunxi_lcd_cpu_write_data(0, 0xC0);  // 6
    sunxi_lcd_cpu_write_data(0, 0xE0);  // 7
    sunxi_lcd_cpu_write_data(0, 0x40);  // 8
    sunxi_lcd_cpu_write_data(0, 0x19);  // 9
    sunxi_lcd_cpu_write_data(0, 0x80);  // 10
    sunxi_lcd_cpu_write_data(0, 0x80);  // 11
    sunxi_lcd_cpu_write_data(0, 0x80);  // 12
    sunxi_lcd_cpu_write_data(0, 0x20);  // 13
    sunxi_lcd_cpu_write_data(0, 0xf9);  // 14
    sunxi_lcd_cpu_write_data(0, 0x10);  // 15
    sunxi_lcd_cpu_write_data(0, 0x02);  // 16
    sunxi_lcd_cpu_write_data(0, 0xff);  // 17
    sunxi_lcd_cpu_write_data(0, 0xff);  // 18
    sunxi_lcd_cpu_write_data(0, 0xF0);  // 19
    sunxi_lcd_cpu_write_data(0, 0x90);  // 20
    sunxi_lcd_cpu_write_data(0, 0x01);  // 21
    sunxi_lcd_cpu_write_data(0, 0x32);  // 22
    sunxi_lcd_cpu_write_data(0, 0xA0);  // 23
    sunxi_lcd_cpu_write_data(0, 0x91);  // 24
    sunxi_lcd_cpu_write_data(0, 0xC0);  // 25
    sunxi_lcd_cpu_write_data(0, 0x20);  // 26
    sunxi_lcd_cpu_write_data(0, 0x7F);  // 27
    sunxi_lcd_cpu_write_data(0, 0xFF);  // 28
    sunxi_lcd_cpu_write_data(0, 0x00);  // 29
    sunxi_lcd_cpu_write_data(0, 0x58);  // 30

    sunxi_lcd_cpu_write_index(0, 0xA3);
#if WR_CMD_00
    sunxi_lcd_cpu_write_index(0, 0x00);
#endif
    sunxi_lcd_cpu_write_data(0, 0xA0);  // 0
    sunxi_lcd_cpu_write_data(0, 0x06);  // 1
    sunxi_lcd_cpu_write_data(0, 0xA9);  // 2
    sunxi_lcd_cpu_write_data(0, 0x00);  // 3
    sunxi_lcd_cpu_write_data(0, 0x08);  // 4
    sunxi_lcd_cpu_write_data(0, 0x02);  // 5
    sunxi_lcd_cpu_write_data(0, 0x0A);  // 6
    sunxi_lcd_cpu_write_data(0, 0x04);  // 7
    sunxi_lcd_cpu_write_data(0, 0x04);  // 8
    sunxi_lcd_cpu_write_data(0, 0x04);  // 9
    sunxi_lcd_cpu_write_data(0, 0x04);  // 10
    sunxi_lcd_cpu_write_data(0, 0x04);  // 11
    sunxi_lcd_cpu_write_data(0, 0x04);  // 12
    sunxi_lcd_cpu_write_data(0, 0x04);  // 13
    sunxi_lcd_cpu_write_data(0, 0x04);  // 14
    sunxi_lcd_cpu_write_data(0, 0x04);  // 15
    sunxi_lcd_cpu_write_data(0, 0x04);  // 16
    sunxi_lcd_cpu_write_data(0, 0x04);  // 17
    sunxi_lcd_cpu_write_data(0, 0x04);  // 18
    sunxi_lcd_cpu_write_data(0, 0x00);  // 19
    sunxi_lcd_cpu_write_data(0, 0x55);  // 20
    sunxi_lcd_cpu_write_data(0, 0x55);  // 21

    sunxi_lcd_cpu_write_index(0, 0xC1);
#if WR_CMD_00
    sunxi_lcd_cpu_write_index(0, 0x00);
#endif
    sunxi_lcd_cpu_write_data(0, 0x33);  // 0
    sunxi_lcd_cpu_write_data(0, 0x04);  // 1
    sunxi_lcd_cpu_write_data(0, 0x02);  // 2
    sunxi_lcd_cpu_write_data(0, 0x02);  // 3
    sunxi_lcd_cpu_write_data(0, 0x71);  // 4
    sunxi_lcd_cpu_write_data(0, 0x05);  // 5
    sunxi_lcd_cpu_write_data(0, 0x24);  // 6
    sunxi_lcd_cpu_write_data(0, 0x55);  // 7
    sunxi_lcd_cpu_write_data(0, 0x02);  // 8
    sunxi_lcd_cpu_write_data(0, 0x00);  // 9
    sunxi_lcd_cpu_write_data(0, 0x41);  // 10
    sunxi_lcd_cpu_write_data(0, 0x00);  // 11
    sunxi_lcd_cpu_write_data(0, 0x53);  // 12
    sunxi_lcd_cpu_write_data(0, 0xFF);  // 13
    sunxi_lcd_cpu_write_data(0, 0xFF);  // 14
    sunxi_lcd_cpu_write_data(0, 0xFF);  // 15
    sunxi_lcd_cpu_write_data(0, 0x4F);  // 16
    sunxi_lcd_cpu_write_data(0, 0x52);  // 17
    sunxi_lcd_cpu_write_data(0, 0x00);  // 18
    sunxi_lcd_cpu_write_data(0, 0x4F);  // 19
    sunxi_lcd_cpu_write_data(0, 0x52);  // 20
    sunxi_lcd_cpu_write_data(0, 0x00);  // 21
    sunxi_lcd_cpu_write_data(0, 0x45);  // 22
    sunxi_lcd_cpu_write_data(0, 0x3B);  // 23
    sunxi_lcd_cpu_write_data(0, 0x0B);  // 24
    sunxi_lcd_cpu_write_data(0, 0x02);  // 25
    sunxi_lcd_cpu_write_data(0, 0x0d);  // 26
    sunxi_lcd_cpu_write_data(0, 0x00);  // 27
    sunxi_lcd_cpu_write_data(0, 0xFF);  // 28
    sunxi_lcd_cpu_write_data(0, 0x40);  // 29

    sunxi_lcd_cpu_write_index(0, 0xC3);
#if WR_CMD_00
    sunxi_lcd_cpu_write_index(0, 0x00);
#endif
    sunxi_lcd_cpu_write_data(0, 0x00);  // 0
    sunxi_lcd_cpu_write_data(0, 0x00);  // 1
    sunxi_lcd_cpu_write_data(0, 0x00);  // 2
    sunxi_lcd_cpu_write_data(0, 0x50);  // 3
    sunxi_lcd_cpu_write_data(0, 0x03);  // 4
    sunxi_lcd_cpu_write_data(0, 0x00);  // 5
    sunxi_lcd_cpu_write_data(0, 0x00);  // 6
    sunxi_lcd_cpu_write_data(0, 0x00);  // 7
    sunxi_lcd_cpu_write_data(0, 0x01);  // 8
    sunxi_lcd_cpu_write_data(0, 0x80);  // 9
    sunxi_lcd_cpu_write_data(0, 0x01);  // 10

    sunxi_lcd_cpu_write_index(0, 0xC4);
#if WR_CMD_00
    sunxi_lcd_cpu_write_index(0, 0x00);
#endif
    sunxi_lcd_cpu_write_data(0, 0x00);  // 0
    sunxi_lcd_cpu_write_data(0, 0x24);  // 1
    sunxi_lcd_cpu_write_data(0, 0x33);  // 2
    sunxi_lcd_cpu_write_data(0, 0x80);  // 3
    sunxi_lcd_cpu_write_data(0, 0x00);  // 4
    sunxi_lcd_cpu_write_data(0, 0xea);  // 5
    sunxi_lcd_cpu_write_data(0, 0x64);  // 6
    sunxi_lcd_cpu_write_data(0, 0x32);  // 7
    sunxi_lcd_cpu_write_data(0, 0xC8);  // 8
    sunxi_lcd_cpu_write_data(0, 0x64);  // 9
    sunxi_lcd_cpu_write_data(0, 0xC8);  // 10
    sunxi_lcd_cpu_write_data(0, 0x32);  // 11
    sunxi_lcd_cpu_write_data(0, 0x90);  // 12
    sunxi_lcd_cpu_write_data(0, 0x90);  // 13
    sunxi_lcd_cpu_write_data(0, 0x11);  // 14
    sunxi_lcd_cpu_write_data(0, 0x06);  // 15
    sunxi_lcd_cpu_write_data(0, 0xDC);  // 16
    sunxi_lcd_cpu_write_data(0, 0xFA);  // 17
    sunxi_lcd_cpu_write_data(0, 0x00);  // 18
    sunxi_lcd_cpu_write_data(0, 0x00);  // 19
    sunxi_lcd_cpu_write_data(0, 0x80);  // 20
    sunxi_lcd_cpu_write_data(0, 0xFE);  // 21
    sunxi_lcd_cpu_write_data(0, 0x10);  // 22
    sunxi_lcd_cpu_write_data(0, 0x10);  // 23
    sunxi_lcd_cpu_write_data(0, 0x00);  // 24
    sunxi_lcd_cpu_write_data(0, 0x0A);  // 25
    sunxi_lcd_cpu_write_data(0, 0x0A);  // 26
    sunxi_lcd_cpu_write_data(0, 0x44);  // 27
    sunxi_lcd_cpu_write_data(0, 0x50);  // 28

    sunxi_lcd_cpu_write_index(0, 0xC5);
#if WR_CMD_00
    sunxi_lcd_cpu_write_index(0, 0x00);
#endif
    sunxi_lcd_cpu_write_data(0, 0x18);  // 0
    sunxi_lcd_cpu_write_data(0, 0x00);  // 1
    sunxi_lcd_cpu_write_data(0, 0x00);  // 2
    sunxi_lcd_cpu_write_data(0, 0x03);  // 3
    sunxi_lcd_cpu_write_data(0, 0xFE);  // 4
    sunxi_lcd_cpu_write_data(0, 0x0e);  // 5
    sunxi_lcd_cpu_write_data(0, 0x1f);  // 6
    sunxi_lcd_cpu_write_data(0, 0x20);  // 7
    sunxi_lcd_cpu_write_data(0, 0x00);  // 8
    sunxi_lcd_cpu_write_data(0, 0x00);  // 9
    sunxi_lcd_cpu_write_data(0, 0x88);  // 10
    sunxi_lcd_cpu_write_data(0, 0xDE);  // 11
    sunxi_lcd_cpu_write_data(0, 0x0D);  // 12
    sunxi_lcd_cpu_write_data(0, 0x08);  // 13
    sunxi_lcd_cpu_write_data(0, 0x0F);  // 14
    sunxi_lcd_cpu_write_data(0, 0x0F);  // 15
    sunxi_lcd_cpu_write_data(0, 0x01);  // 16
    sunxi_lcd_cpu_write_data(0, 0x0e);  // 17
    sunxi_lcd_cpu_write_data(0, 0x1f);  // 18
    sunxi_lcd_cpu_write_data(0, 0x20);  // 19
    sunxi_lcd_cpu_write_data(0, 0x10);  // 20
    sunxi_lcd_cpu_write_data(0, 0x10);  // 21
    sunxi_lcd_cpu_write_data(0, 0x00);  // 22

    sunxi_lcd_cpu_write_index(0, 0xC6);
#if WR_CMD_00
    sunxi_lcd_cpu_write_index(0, 0x00);
#endif
    sunxi_lcd_cpu_write_data(0, 0x05);  // 0
    sunxi_lcd_cpu_write_data(0, 0x0A);  // 1
    sunxi_lcd_cpu_write_data(0, 0x05);  // 2
    sunxi_lcd_cpu_write_data(0, 0x0A);  // 3
    sunxi_lcd_cpu_write_data(0, 0x00);  // 4
    sunxi_lcd_cpu_write_data(0, 0xE0);  // 5
    sunxi_lcd_cpu_write_data(0, 0x2E);  // 6
    sunxi_lcd_cpu_write_data(0, 0x0B);  // 7
    sunxi_lcd_cpu_write_data(0, 0x12);  // 8
    sunxi_lcd_cpu_write_data(0, 0x22);  // 9
    sunxi_lcd_cpu_write_data(0, 0x12);  // 10
    sunxi_lcd_cpu_write_data(0, 0x22);  // 11
    sunxi_lcd_cpu_write_data(0, 0x01);  // 12
    sunxi_lcd_cpu_write_data(0, 0x03);  // 13
    sunxi_lcd_cpu_write_data(0, 0x00);  // 14
    sunxi_lcd_cpu_write_data(0, 0x3F);  // 15
    sunxi_lcd_cpu_write_data(0, 0x6A);  // 16
    sunxi_lcd_cpu_write_data(0, 0x18);  // 17
    sunxi_lcd_cpu_write_data(0, 0xC8);  // 18
    sunxi_lcd_cpu_write_data(0, 0x22);  // 19

    sunxi_lcd_cpu_write_index(0, 0xC7);
#if WR_CMD_00
    sunxi_lcd_cpu_write_index(0, 0x00);
#endif
    sunxi_lcd_cpu_write_data(0, 0x50);  // 0
    sunxi_lcd_cpu_write_data(0, 0x32);  // 1
    sunxi_lcd_cpu_write_data(0, 0x28);  // 2
    sunxi_lcd_cpu_write_data(0, 0x00);  // 3
    sunxi_lcd_cpu_write_data(0, 0xa2);  // 4
    sunxi_lcd_cpu_write_data(0, 0x80);  // 5
    sunxi_lcd_cpu_write_data(0, 0x8f);  // 6
    sunxi_lcd_cpu_write_data(0, 0x00);  // 7
    sunxi_lcd_cpu_write_data(0, 0x80);  // 8
    sunxi_lcd_cpu_write_data(0, 0xff);  // 9
    sunxi_lcd_cpu_write_data(0, 0x07);  // 10
    sunxi_lcd_cpu_write_data(0, 0x11);  // 11
    sunxi_lcd_cpu_write_data(0, 0x9c);  // 12
    sunxi_lcd_cpu_write_data(0, 0x63);  // 13
    sunxi_lcd_cpu_write_data(0, 0xff);  // 14
    sunxi_lcd_cpu_write_data(0, 0x24);  // 15
    sunxi_lcd_cpu_write_data(0, 0x0c);  // 16
    sunxi_lcd_cpu_write_data(0, 0x0d);  // 17
    sunxi_lcd_cpu_write_data(0, 0x0e);  // 18
    sunxi_lcd_cpu_write_data(0, 0x0f);  // 19

    sunxi_lcd_cpu_write_index(0, 0xC9);
#if WR_CMD_00
    sunxi_lcd_cpu_write_index(0, 0x00);
#endif
    sunxi_lcd_cpu_write_data(0, 0x33);  // 0
    sunxi_lcd_cpu_write_data(0, 0x44);  // 1
    sunxi_lcd_cpu_write_data(0, 0x44);  // 2
    sunxi_lcd_cpu_write_data(0, 0x01);  // 3

    sunxi_lcd_cpu_write_index(0, 0xCF);
#if WR_CMD_00
    sunxi_lcd_cpu_write_index(0, 0x00);
#endif
    sunxi_lcd_cpu_write_data(0, 0x2C);  // 0
    sunxi_lcd_cpu_write_data(0, 0x1E);  // 1
    sunxi_lcd_cpu_write_data(0, 0x88);  // 2
    sunxi_lcd_cpu_write_data(0, 0x58);  // 3
    sunxi_lcd_cpu_write_data(0, 0x13);  // 4
    sunxi_lcd_cpu_write_data(0, 0x18);  // 5
    sunxi_lcd_cpu_write_data(0, 0x56);  // 6
    sunxi_lcd_cpu_write_data(0, 0x18);  // 7
    sunxi_lcd_cpu_write_data(0, 0x1E);  // 8
    sunxi_lcd_cpu_write_data(0, 0x68);  // 9
    sunxi_lcd_cpu_write_data(0, 0x97);  // 10
    sunxi_lcd_cpu_write_data(0, 0x00);  // 11
    sunxi_lcd_cpu_write_data(0, 0x60);  // 12
    sunxi_lcd_cpu_write_data(0, 0x02);  // 13
    sunxi_lcd_cpu_write_data(0, 0x22);  // 14
    sunxi_lcd_cpu_write_data(0, 0xC4);  // 15
    sunxi_lcd_cpu_write_data(0, 0x0C);  // 16
    sunxi_lcd_cpu_write_data(0, 0x77);  // 17
    sunxi_lcd_cpu_write_data(0, 0x22);  // 18
    sunxi_lcd_cpu_write_data(0, 0x44);  // 19
    sunxi_lcd_cpu_write_data(0, 0xAA);  // 20
    sunxi_lcd_cpu_write_data(0, 0x55);  // 21
    sunxi_lcd_cpu_write_data(0, 0x04);  // 22
    sunxi_lcd_cpu_write_data(0, 0x04);  // 23
    sunxi_lcd_cpu_write_data(0, 0x12);  // 24
    sunxi_lcd_cpu_write_data(0, 0xA0);  // 25
    sunxi_lcd_cpu_write_data(0, 0x08);  // 26

    sunxi_lcd_cpu_write_index(0, 0xD0);
#if WR_CMD_00
    sunxi_lcd_cpu_write_index(0, 0x00);
#endif
    sunxi_lcd_cpu_write_data(0, 0xE0);  // 0
    sunxi_lcd_cpu_write_data(0, 0x40);  // 1
    sunxi_lcd_cpu_write_data(0, 0x51);  // 2
    sunxi_lcd_cpu_write_data(0, 0x24);  // 3
    sunxi_lcd_cpu_write_data(0, 0x08);  // 4
    sunxi_lcd_cpu_write_data(0, 0x05);  // 5
    sunxi_lcd_cpu_write_data(0, 0x10);  // 6
    sunxi_lcd_cpu_write_data(0, 0x10);  // 7
    sunxi_lcd_cpu_write_data(0, 0x90);  // 8
    sunxi_lcd_cpu_write_data(0, 0x14);  // 9
    sunxi_lcd_cpu_write_data(0, 0xC2);  // 10
    sunxi_lcd_cpu_write_data(0, 0x42);  // 11
    sunxi_lcd_cpu_write_data(0, 0x22);  // 12
    sunxi_lcd_cpu_write_data(0, 0x22);  // 13
    sunxi_lcd_cpu_write_data(0, 0xAA);  // 14
    sunxi_lcd_cpu_write_data(0, 0x03);  // 15
    sunxi_lcd_cpu_write_data(0, 0x10);  // 16
    sunxi_lcd_cpu_write_data(0, 0x12);  // 17
    sunxi_lcd_cpu_write_data(0, 0x60);  // 18
    sunxi_lcd_cpu_write_data(0, 0x14);  // 19
    sunxi_lcd_cpu_write_data(0, 0x1E);  // 20
    sunxi_lcd_cpu_write_data(0, 0x51);  // 21
    sunxi_lcd_cpu_write_data(0, 0x15);  // 22
    sunxi_lcd_cpu_write_data(0, 0x00);  // 23
    sunxi_lcd_cpu_write_data(0, 0x80);  // 24
    sunxi_lcd_cpu_write_data(0, 0x20);  // 25
    sunxi_lcd_cpu_write_data(0, 0x00);  // 26
    sunxi_lcd_cpu_write_data(0, 0x03);  // 27
    sunxi_lcd_cpu_write_data(0, 0x0D);  // 28
    sunxi_lcd_cpu_write_data(0, 0x12);  // 29

    sunxi_lcd_cpu_write_index(0, 0xD5);
#if WR_CMD_00
    sunxi_lcd_cpu_write_index(0, 0x00);
#endif
    sunxi_lcd_cpu_write_data(0, 0x38);  // 0
    sunxi_lcd_cpu_write_data(0, 0x50);  // 1
    sunxi_lcd_cpu_write_data(0, 0x83);  // 2
    sunxi_lcd_cpu_write_data(0, 0x02);  // 3
    sunxi_lcd_cpu_write_data(0, 0x17);  // 4
    sunxi_lcd_cpu_write_data(0, 0x01);  // 5
    sunxi_lcd_cpu_write_data(0, 0x40);  // 6
    sunxi_lcd_cpu_write_data(0, 0x1a);  // 7
    sunxi_lcd_cpu_write_data(0, 0x04);  // 8
    sunxi_lcd_cpu_write_data(0, 0x40);  // 9
    sunxi_lcd_cpu_write_data(0, 0x1a);  // 10
    sunxi_lcd_cpu_write_data(0, 0x04);  // 11
    sunxi_lcd_cpu_write_data(0, 0x02);  // 12
    sunxi_lcd_cpu_write_data(0, 0x6A);  // 13
    sunxi_lcd_cpu_write_data(0, 0x10);  // 14
    sunxi_lcd_cpu_write_data(0, 0x42);  // 15
    sunxi_lcd_cpu_write_data(0, 0x00);  // 16
    sunxi_lcd_cpu_write_data(0, 0x00);  // 17
    sunxi_lcd_cpu_write_data(0, 0x00);  // 18
    sunxi_lcd_cpu_write_data(0, 0x00);  // 19
    sunxi_lcd_cpu_write_data(0, 0x80);  // 20
    sunxi_lcd_cpu_write_data(0, 0x01);  // 21
    sunxi_lcd_cpu_write_data(0, 0x03);  // 22
    sunxi_lcd_cpu_write_data(0, 0x00);  // 23
    sunxi_lcd_cpu_write_data(0, 0xE0);  // 24
    sunxi_lcd_cpu_write_data(0, 0x51);  // 25
    sunxi_lcd_cpu_write_data(0, 0x50);  // 26
    sunxi_lcd_cpu_write_data(0, 0x38);  // 27
    sunxi_lcd_cpu_write_data(0, 0x38);  // 28
    sunxi_lcd_cpu_write_data(0, 0x00);  // 29

    sunxi_lcd_cpu_write_index(0, 0xD6);
#if WR_CMD_00
    sunxi_lcd_cpu_write_index(0, 0x00);
#endif
    sunxi_lcd_cpu_write_data(0, 0x10);  // 0
    sunxi_lcd_cpu_write_data(0, 0x32);  // 1
    sunxi_lcd_cpu_write_data(0, 0x54);  // 2
    sunxi_lcd_cpu_write_data(0, 0x76);  // 3
    sunxi_lcd_cpu_write_data(0, 0x98);  // 4
    sunxi_lcd_cpu_write_data(0, 0xBA);  // 5
    sunxi_lcd_cpu_write_data(0, 0xDC);  // 6
    sunxi_lcd_cpu_write_data(0, 0xFE);  // 7
    sunxi_lcd_cpu_write_data(0, 0x13);  // 8
    sunxi_lcd_cpu_write_data(0, 0x04);  // 9
    sunxi_lcd_cpu_write_data(0, 0x01);  // 10
    sunxi_lcd_cpu_write_data(0, 0x01);  // 11
    sunxi_lcd_cpu_write_data(0, 0x4F);  // 12
    sunxi_lcd_cpu_write_data(0, 0x12);  // 13
    sunxi_lcd_cpu_write_data(0, 0x04);  // 14
    sunxi_lcd_cpu_write_data(0, 0x4F);  // 15
    sunxi_lcd_cpu_write_data(0, 0x12);  // 16
    sunxi_lcd_cpu_write_data(0, 0x04);  // 17
    sunxi_lcd_cpu_write_data(0, 0x03);  // 18
    sunxi_lcd_cpu_write_data(0, 0x03);  // 19
    sunxi_lcd_cpu_write_data(0, 0x03);  // 20
    sunxi_lcd_cpu_write_data(0, 0x03);  // 21
    sunxi_lcd_cpu_write_data(0, 0x03);  // 22
    sunxi_lcd_cpu_write_data(0, 0x03);  // 23
    sunxi_lcd_cpu_write_data(0, 0x00);  // 24
    sunxi_lcd_cpu_write_data(0, 0x81);  // 25
    sunxi_lcd_cpu_write_data(0, 0x00);  // 26
    sunxi_lcd_cpu_write_data(0, 0x23);  // 27
    sunxi_lcd_cpu_write_data(0, 0x01);  // 28
    sunxi_lcd_cpu_write_data(0, 0x00);  // 29

    sunxi_lcd_cpu_write_index(0, 0xD7);
#if WR_CMD_00
    sunxi_lcd_cpu_write_index(0, 0x00);
#endif
    sunxi_lcd_cpu_write_data(0, 0x1E);  // U2D
    sunxi_lcd_cpu_write_data(0, 0x18);  // TPSW
    sunxi_lcd_cpu_write_data(0, 0x1F);  //
    sunxi_lcd_cpu_write_data(0, 0x19);  // D2U
    sunxi_lcd_cpu_write_data(0, 0x01);  // STV_R
    sunxi_lcd_cpu_write_data(0, 0x09);  // CK2
    sunxi_lcd_cpu_write_data(0, 0x0B);  // CK4 xxx
    sunxi_lcd_cpu_write_data(0, 0x0D);  // CK6
    sunxi_lcd_cpu_write_data(0, 0x0f);  // CK8
    sunxi_lcd_cpu_write_data(0, 0x1F);  // GAS1
    sunxi_lcd_cpu_write_data(0, 0x19);  // GAS2
    sunxi_lcd_cpu_write_data(0, 0x1F);  // TPEN
    sunxi_lcd_cpu_write_data(0, 0x38);  // 12
    sunxi_lcd_cpu_write_data(0, 0x50);  // 13
    sunxi_lcd_cpu_write_data(0, 0x04);  // 14
    sunxi_lcd_cpu_write_data(0, 0x00);  // 15
    sunxi_lcd_cpu_write_data(0, 0x1F);  // 16
    sunxi_lcd_cpu_write_data(0, 0x55);  // 17
    sunxi_lcd_cpu_write_data(0, 0x1F);  // 18

    sunxi_lcd_cpu_write_index(0, 0xD8);
#if WR_CMD_00
    sunxi_lcd_cpu_write_index(0, 0x00);
#endif
    sunxi_lcd_cpu_write_data(0, 0x1E);  // U2D
    sunxi_lcd_cpu_write_data(0, 0x18);  // TPSW
    sunxi_lcd_cpu_write_data(0, 0x1F);  //
    sunxi_lcd_cpu_write_data(0, 0x19);  // D2U
    sunxi_lcd_cpu_write_data(0, 0x00);  // STV_L
    sunxi_lcd_cpu_write_data(0, 0x08);  // CK1
    sunxi_lcd_cpu_write_data(0, 0x0A);  // CK3 xxx
    sunxi_lcd_cpu_write_data(0, 0x0C);  // CK5
    sunxi_lcd_cpu_write_data(0, 0x0E);  // CK7
    sunxi_lcd_cpu_write_data(0, 0x1F);  // GAS1
    sunxi_lcd_cpu_write_data(0, 0x19);  // GAS2
    sunxi_lcd_cpu_write_data(0, 0x1F);  // TPEN

    sunxi_lcd_cpu_write_index(0, 0xD9);
#if WR_CMD_00
    sunxi_lcd_cpu_write_index(0, 0x00);
#endif
    sunxi_lcd_cpu_write_data(0, 0x1F);  // 0
    sunxi_lcd_cpu_write_data(0, 0x1F);  // 1
    sunxi_lcd_cpu_write_data(0, 0x1F);  // 2
    sunxi_lcd_cpu_write_data(0, 0x1F);  // 3
    sunxi_lcd_cpu_write_data(0, 0x1F);  // 4
    sunxi_lcd_cpu_write_data(0, 0x1F);  // 5
    sunxi_lcd_cpu_write_data(0, 0x1F);  // 6
    sunxi_lcd_cpu_write_data(0, 0x1F);  // 7
    sunxi_lcd_cpu_write_data(0, 0x1F);  // 8
    sunxi_lcd_cpu_write_data(0, 0x1F);  // 9
    sunxi_lcd_cpu_write_data(0, 0x1F);  // 10
    sunxi_lcd_cpu_write_data(0, 0x1F);  // 11

    sunxi_lcd_cpu_write_index(0, 0xDD);
#if WR_CMD_00
    sunxi_lcd_cpu_write_index(0, 0x00);
#endif
    sunxi_lcd_cpu_write_data(0, 0x1F);  // 0
    sunxi_lcd_cpu_write_data(0, 0x1F);  // 1
    sunxi_lcd_cpu_write_data(0, 0x1F);  // 2
    sunxi_lcd_cpu_write_data(0, 0x1F);  // 3
    sunxi_lcd_cpu_write_data(0, 0x1F);  // 4
    sunxi_lcd_cpu_write_data(0, 0x1F);  // 5
    sunxi_lcd_cpu_write_data(0, 0x1F);  // 6
    sunxi_lcd_cpu_write_data(0, 0x1F);  // 7
    sunxi_lcd_cpu_write_data(0, 0x1F);  // 8
    sunxi_lcd_cpu_write_data(0, 0x1F);  // 9
    sunxi_lcd_cpu_write_data(0, 0x1F);  // 10
    sunxi_lcd_cpu_write_data(0, 0x1F);  // 11

    sunxi_lcd_cpu_write_index(0, 0xDF);
#if WR_CMD_00
    sunxi_lcd_cpu_write_index(0, 0x00);
#endif
    sunxi_lcd_cpu_write_data(0, 0x44);  // 0
    sunxi_lcd_cpu_write_data(0, 0x73);  // 1
    sunxi_lcd_cpu_write_data(0, 0x4B);  // 2
    sunxi_lcd_cpu_write_data(0, 0x69);  // 3
    sunxi_lcd_cpu_write_data(0, 0x00);  // 4
    sunxi_lcd_cpu_write_data(0, 0x0A);  // 5
    sunxi_lcd_cpu_write_data(0, 0x02);  // 6
    sunxi_lcd_cpu_write_data(0, 0x90);  // 7

    sunxi_lcd_cpu_write_index(0, 0xE0);
#if WR_CMD_00
    sunxi_lcd_cpu_write_index(0, 0x00);
#endif
    sunxi_lcd_cpu_write_data(0, 0x1b);  // 0  vgmp
    sunxi_lcd_cpu_write_data(0, 0x00);  // 1  j0p V0P      255
    sunxi_lcd_cpu_write_data(0, 0x0c);  // 2  v1p          251
    sunxi_lcd_cpu_write_data(0, 0x11);  // 3  v2p          247
    sunxi_lcd_cpu_write_data(0, 0x0c);  // 4  v4p          239
    sunxi_lcd_cpu_write_data(0, 0x0a);  // 5  v6p          231
    sunxi_lcd_cpu_write_data(0, 0x13);  // 6  v13p         203
    sunxi_lcd_cpu_write_data(0, 0x28);  // 7  v20p         179
    sunxi_lcd_cpu_write_data(0, 0x43);  // 8  v27p v36p    147   111
    sunxi_lcd_cpu_write_data(0, 0x23);  // 9  v43p         83
    sunxi_lcd_cpu_write_data(0, 0x0c);  // 10 v50p         55
    sunxi_lcd_cpu_write_data(0, 0x17);  // 11 v57p         27
    sunxi_lcd_cpu_write_data(0, 0x15);  // 12 v59p         19
    sunxi_lcd_cpu_write_data(0, 0x2e);  // 13 v61p         11
    sunxi_lcd_cpu_write_data(0, 0x31);  // 14 v62p         7
    sunxi_lcd_cpu_write_data(0, 0x0f);  // 15 j1p v63p     3
    sunxi_lcd_cpu_write_data(0, 0x00);  // 16 vgsp

    sunxi_lcd_cpu_write_index(0, 0xE1);
#if WR_CMD_00
    sunxi_lcd_cpu_write_index(0, 0x00);
#endif
    sunxi_lcd_cpu_write_data(0, 0x39);  // 0  vgmn
    sunxi_lcd_cpu_write_data(0, 0x00);  // 1  j0n V0n      255
    sunxi_lcd_cpu_write_data(0, 0x0c);  // 2  v1n          251
    sunxi_lcd_cpu_write_data(0, 0x11);  // 3  v2n          247
    sunxi_lcd_cpu_write_data(0, 0x0c);  // 4  v4n          239
    sunxi_lcd_cpu_write_data(0, 0x0a);  // 5  v6n          231
    sunxi_lcd_cpu_write_data(0, 0x13);  // 6  v13n         203
    sunxi_lcd_cpu_write_data(0, 0x28);  // 7  v20n         179
    sunxi_lcd_cpu_write_data(0, 0x43);  // 8  v27n v36n    147   111
    sunxi_lcd_cpu_write_data(0, 0x23);  // 9  v43n         83
    sunxi_lcd_cpu_write_data(0, 0x0c);  // 10 v50n         55
    sunxi_lcd_cpu_write_data(0, 0x16);  // 11 v57n         27
    sunxi_lcd_cpu_write_data(0, 0x15);  // 12 v59n         19
    sunxi_lcd_cpu_write_data(0, 0x2e);  // 13 v61n         11
    sunxi_lcd_cpu_write_data(0, 0x31);  // 14 v62n         7
    sunxi_lcd_cpu_write_data(0, 0x0f);  // 15 j1n v63n     3
    sunxi_lcd_cpu_write_data(0, 0x24);  // 16 vgsn

    sunxi_lcd_cpu_write_index(0, 0xE2);
#if WR_CMD_00
    sunxi_lcd_cpu_write_index(0, 0x00);
#endif
    sunxi_lcd_cpu_write_data(0, 0x3B);  // 0
    sunxi_lcd_cpu_write_data(0, 0x07);  // 1
    sunxi_lcd_cpu_write_data(0, 0x12);  // 2
    sunxi_lcd_cpu_write_data(0, 0x18);  // 3
    sunxi_lcd_cpu_write_data(0, 0x0E);  // 4
    sunxi_lcd_cpu_write_data(0, 0x0D);  // 5
    sunxi_lcd_cpu_write_data(0, 0x17);  // 6
    sunxi_lcd_cpu_write_data(0, 0x35);  // 7
    sunxi_lcd_cpu_write_data(0, 0x44);  // 8
    sunxi_lcd_cpu_write_data(0, 0x32);  // 9
    sunxi_lcd_cpu_write_data(0, 0x0C);  // 10
    sunxi_lcd_cpu_write_data(0, 0x14);  // 11
    sunxi_lcd_cpu_write_data(0, 0x14);  // 12
    sunxi_lcd_cpu_write_data(0, 0x36);  // 13
    sunxi_lcd_cpu_write_data(0, 0x3A);  // 14
    sunxi_lcd_cpu_write_data(0, 0x2F);  // 15
    sunxi_lcd_cpu_write_data(0, 0x0D);  // 16

    sunxi_lcd_cpu_write_index(0, 0xE3);
#if WR_CMD_00
    sunxi_lcd_cpu_write_index(0, 0x00);
#endif
    sunxi_lcd_cpu_write_data(0, 0x37);  // 0
    sunxi_lcd_cpu_write_data(0, 0x07);  // 1
    sunxi_lcd_cpu_write_data(0, 0x12);  // 2
    sunxi_lcd_cpu_write_data(0, 0x18);  // 3
    sunxi_lcd_cpu_write_data(0, 0x0E);  // 4
    sunxi_lcd_cpu_write_data(0, 0x0D);  // 5
    sunxi_lcd_cpu_write_data(0, 0x17);  // 6
    sunxi_lcd_cpu_write_data(0, 0x35);  // 7
    sunxi_lcd_cpu_write_data(0, 0x44);  // 8
    sunxi_lcd_cpu_write_data(0, 0x32);  // 9
    sunxi_lcd_cpu_write_data(0, 0x0C);  // 10
    sunxi_lcd_cpu_write_data(0, 0x14);  // 11
    sunxi_lcd_cpu_write_data(0, 0x14);  // 12
    sunxi_lcd_cpu_write_data(0, 0x36);  // 13
    sunxi_lcd_cpu_write_data(0, 0x32);  // 14
    sunxi_lcd_cpu_write_data(0, 0x2F);  // 15
    sunxi_lcd_cpu_write_data(0, 0x0F);  // 16

    sunxi_lcd_cpu_write_index(0, 0xE4);
#if WR_CMD_00
    sunxi_lcd_cpu_write_index(0, 0x00);
#endif
    sunxi_lcd_cpu_write_data(0, 0x3B);  // 0
    sunxi_lcd_cpu_write_data(0, 0x07);  // 1
    sunxi_lcd_cpu_write_data(0, 0x12);  // 2
    sunxi_lcd_cpu_write_data(0, 0x18);  // 3
    sunxi_lcd_cpu_write_data(0, 0x0E);  // 4
    sunxi_lcd_cpu_write_data(0, 0x0D);  // 5
    sunxi_lcd_cpu_write_data(0, 0x17);  // 6
    sunxi_lcd_cpu_write_data(0, 0x39);  // 7
    sunxi_lcd_cpu_write_data(0, 0x44);  // 8
    sunxi_lcd_cpu_write_data(0, 0x2E);  // 9
    sunxi_lcd_cpu_write_data(0, 0x0C);  // 10
    sunxi_lcd_cpu_write_data(0, 0x14);  // 11
    sunxi_lcd_cpu_write_data(0, 0x14);  // 12
    sunxi_lcd_cpu_write_data(0, 0x36);  // 13
    sunxi_lcd_cpu_write_data(0, 0x3A);  // 14
    sunxi_lcd_cpu_write_data(0, 0x2F);  // 15
    sunxi_lcd_cpu_write_data(0, 0x0D);  // 16

    sunxi_lcd_cpu_write_index(0, 0xE5);
#if WR_CMD_00
    sunxi_lcd_cpu_write_index(0, 0x00);
#endif
    sunxi_lcd_cpu_write_data(0, 0x37);  // 0
    sunxi_lcd_cpu_write_data(0, 0x07);  // 1
    sunxi_lcd_cpu_write_data(0, 0x12);  // 2
    sunxi_lcd_cpu_write_data(0, 0x18);  // 3
    sunxi_lcd_cpu_write_data(0, 0x0E);  // 4
    sunxi_lcd_cpu_write_data(0, 0x0D);  // 5
    sunxi_lcd_cpu_write_data(0, 0x17);  // 6
    sunxi_lcd_cpu_write_data(0, 0x39);  // 7
    sunxi_lcd_cpu_write_data(0, 0x44);  // 8
    sunxi_lcd_cpu_write_data(0, 0x2E);  // 9
    sunxi_lcd_cpu_write_data(0, 0x0C);  // 10
    sunxi_lcd_cpu_write_data(0, 0x14);  // 11
    sunxi_lcd_cpu_write_data(0, 0x14);  // 12
    sunxi_lcd_cpu_write_data(0, 0x36);  // 13
    sunxi_lcd_cpu_write_data(0, 0x3A);  // 14
    sunxi_lcd_cpu_write_data(0, 0x2F);  // 15
    sunxi_lcd_cpu_write_data(0, 0x0F);  // 16

    sunxi_lcd_cpu_write_index(0, 0xBB);
#if WR_CMD_00
    sunxi_lcd_cpu_write_index(0, 0x00);
#endif
    sunxi_lcd_cpu_write_data(0, 0x00);  // 0
    sunxi_lcd_cpu_write_data(0, 0x00);  // 1
    sunxi_lcd_cpu_write_data(0, 0x00);  // 2
    sunxi_lcd_cpu_write_data(0, 0x00);  // 3
    sunxi_lcd_cpu_write_data(0, 0x00);  // 4
    sunxi_lcd_cpu_write_data(0, 0x00);  // 5
    sunxi_lcd_cpu_write_data(0, 0x00);  // 6
    sunxi_lcd_cpu_write_data(0, 0x00);  // 7

    sunxi_lcd_cpu_write_index(0, 0x11);
#if WR_CMD_00
    sunxi_lcd_cpu_write_index(0, 0x00);
#endif

    sunxi_lcd_delay_ms(200);

    sunxi_lcd_cpu_write_index(0, 0x29);

#if WR_CMD_00
    sunxi_lcd_cpu_write_index(0, 0x00);
#endif
    sunxi_lcd_delay_ms(200);

    // lcd_panel_set_window(0, 0, 0, 320, 480);
    // sunxi_lcd_cpu_write_index(0, 0x2C);
    // 初始化完成后进行填充测试
    DBG_INFO("LCD initialization completed, starting fill test\n");

    lcd_panel_set_window(sel, 0, 0, 320, 480);
    sunxi_lcd_cpu_write_index(sel, 0x2C);
    // 选择测试模式：
    // 1. 简化版红色填充测试（推荐先试这个）

    // while(1)
    // {
    // 	lcd_simple_fill_test(0, 320, 480, 0x07E0);  // 绿色
    // 	// lcd_simple_fill_test(0, 320, 480, 0xF800);  // 红色
    // 	sunxi_lcd_delay_ms(50);
    // 	lcd_simple_fill_test(0, 320, 480, 0x001F);  // 蓝色
    // 	// lcd_fill_test_pattern(0, 320, 480);
    // 	sunxi_lcd_delay_ms(50);
    // 	lcd_panel_set_window(sel, 0, 0, 320, 480);
    // 	sunxi_lcd_cpu_write_index(sel, 0x2C);
    // 	// sunxi_lcd_delay_ms(50);
    // 	lcd_fill_test_pattern(0, 320, 480);
    // }

    // 2. 如果简化版正常，可以尝试彩色条纹测试（注释掉上面的，启用下面的）
    // lcd_fill_test_pattern(0, 320, 480);

    // 3. 也可以尝试其他颜色：
    // lcd_simple_fill_test(0, 320, 480, 0x07E0);  // 绿色
    // lcd_simple_fill_test(0, 320, 480, 0x001F);  // 蓝色
    // lcd_simple_fill_test(0, 320, 480, 0xFFFF);  // 白色
#endif
}

/* panel driver name, must mach the name of lcd_drv_name in sys_config.fex */
struct __lcd_panel axs15231b_panel = {
    .name = "axs15231b",
    .func =
        {
            .cfg_panel_info = LCD_cfg_panel_info,
            .cfg_open_flow = LCD_open_flow,
            .cfg_close_flow = LCD_close_flow,
        },
};

#endif