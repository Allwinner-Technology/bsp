/* SPDX-License-Identifier: GPL-2.0-only
 * Copyright (C) 2020-2026 Allwinner Technology Co., Ltd.
 */

#ifndef _dec_video_buffer_h_
#define _dec_video_buffer_h_

#include <linux/dma-buf.h>

void video_buffer_init(struct device *pdev);
int video_buffer_map(uint32_t phy, size_t len, dma_addr_t *device_addr);
void video_buffer_unmap(dma_addr_t device_addr);

int video_framebuffer_allocate(size_t len, dma_addr_t *device_addr);
int video_framebuffer_free(dma_addr_t device_addr);

int dec_vbi_buffer_query(uint32_t *offset, uint64_t *ioaddr, uint32_t *size);

#endif
