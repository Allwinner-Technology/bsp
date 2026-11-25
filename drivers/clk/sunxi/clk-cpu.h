/* SPDX-License-Identifier: GPL-2.0-only
 * Copyright (C) 2020-2026 Allwinner Technology Co., Ltd.
 */
/*
 * base on clk/samsung/clk-cpu.c
 * Adjustable factor-based clock implementation
 */

#ifndef __MACH_SUNXI_CLK_CPU_H
#define __MACH_SUNXI_CLK_CPU_H
#include "clk-sunxi.h"
#include "clk-periph.h"

struct sunxi_cpuclk {
	struct sunxi_clk_periph *periph;
	struct clk				*alt_parent;
	struct clk				*parent;
	struct clk				*clk;
	struct notifier_block          clk_nb;
};

struct clk *sunxi_clk_register_cpu(struct periph_init_data *pd,
	void __iomem  *base, const char *alt_parent, const char *parent);

#endif /*__SUNXI_CLK_CPU_H*/

