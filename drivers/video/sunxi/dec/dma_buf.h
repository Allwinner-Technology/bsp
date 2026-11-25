/* SPDX-License-Identifier: GPL-2.0-only
 * Copyright (C) 2020-2026 Allwinner Technology Co., Ltd.
 */
/*
 * dma_buf.h
 */

#ifndef _DMA_BUF_H
#define _DMA_BUF_H

#include <linux/dma-buf.h>
#include <linux/dma-mapping.h>
#include <linux/types.h>
#include <linux/clk.h>
#include <linux/reset.h>
#include <linux/of_irq.h>
#include <linux/of_address.h>
#include <linux/of_iommu.h>
#include <linux/of_device.h>
#include <linux/of_platform.h>
#include <linux/of_gpio.h>
#include <linux/stddef.h>
#include <linux/kfifo.h>
#include <linux/reset.h>
#include <linux/clk.h>
#include <linux/list.h>
#include <linux/interrupt.h>

#ifdef __cplusplus
extern "C" {
#endif

struct dec_dmabuf_t {
	struct dma_buf *dmabuf;
	struct dma_buf_attachment *attachment;
	struct sg_table *sgt;
	dma_addr_t dma_addr;
	struct device *p_device;
};

struct dec_dmabuf_t *dec_dma_map(int fd, struct device *p_device);
struct dec_dmabuf_t *dec_dma_map_dmabuf(struct dma_buf *dmabuf, struct device *p_device);
void dec_dma_unmap(struct dec_dmabuf_t *item);
unsigned int dec_dma_buf_size(struct dec_dmabuf_t *item);

#ifdef __cplusplus
}
#endif

#endif /*End of file*/
