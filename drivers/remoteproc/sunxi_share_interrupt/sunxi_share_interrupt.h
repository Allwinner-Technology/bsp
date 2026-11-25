/* SPDX-License-Identifier: GPL-2.0-only
 * Copyright (C) 2022-2026 Allwinner Technology Co., Ltd.
 */
/*
 * sunxi's Remote Processor Share Interrupt Platform Head File
 */

#ifndef _SUNXI_SHARE_INTERRUPT_H
#define _SUNXI_SHARE_INTERRUPT_H

struct share_irq_res_table {
	uint32_t major;
	uint32_t hwirq;
	uint32_t arch_irq;
	uint32_t softirq;
};

int sunxi_arch_interrupt_save(const char *name);
int sunxi_arch_interrupt_restore(const char *name);
uint32_t sunxi_rproc_get_gpio_mask(int softirq);
uint32_t sunxi_rproc_get_gpio_mask_by_hwirq(int hwirq);

#endif
