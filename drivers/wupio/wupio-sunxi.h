/* SPDX-License-Identifier: GPL-2.0-only
 * Copyright (C) 2020-2026 Allwinner Technology Co., Ltd.
 */
/*
 * Private header file for sunxi-wupio driver
 */

#ifndef _WUPIO_SUNXI_H_
#define _WUPIO_SUNXI_H_

enum {
	WUPIO_NEGATIVE_EDGE = 0,
	WUPIO_POSITIVE_EDGE = 1
} wupio_edge_mode;

enum {
	WUPIO_HOLD_DISABLE = 0,
	WUPIO_HOLD_ENABLE  = 1
} wupio_hold_status;

enum {
	WUPIO_DETECTION_DISABLE = 0,
	WUPIO_DETECTION_ENABLE  = 1
} wupio_detection_status;

enum {
	WUPIO_INTERRUPT_DISABLE = 0,
	WUPIO_INTERRUPT_ENABLE  = 1
} wupio_interrupt_status;

enum {
	WAKEIO_DEB_CLK_0 =  0,
	WAKEIO_DEB_CLK_1 =  1
} wupio_dbc_clksrc;

enum {
	WAKEIO_PROCESS_INIT =  0,
	WAKEIO_PROCESS_RESUME =  1
} wupio_process;

#if IS_ENABLED(CONFIG_AW_WUPIO_SAVE_PININFO)
struct share_io_save_info {
	unsigned int share_io_save_mux;
	unsigned int share_io_save_pul;
};
#endif

struct wakeup_pin {
	int ionum;
	char name[32];
	struct gpio_desc *gpio;
	const char *edge_mode;
	unsigned char share_io;
	unsigned int clk_src;
	unsigned int debounce_us;
	unsigned int wupio_index;
#if IS_ENABLED(CONFIG_AW_WUPIO_SAVE_PININFO)
	struct share_io_save_info share_io_info;
#endif
};

struct sunxi_wupio_dev {
	struct device *dev;
	void __iomem *gprcm_base;
	int irq;
	struct wakeup_pin *pins;
	int num_pins;
};

#endif /* end of _WUPIO_SUNXI_H_ */
