/* SPDX-License-Identifier: GPL-2.0-only
 * Copyright (C) 2020-2026 Allwinner Technology Co., Ltd.
 */
/*
 * dec_fence.h
 */

#ifndef __SUNXI_DEC_FENCE_H__
#define __SUNXI_DEC_FENCE_H__

struct dec_fence_context;

struct dec_fence_context *dec_fence_context_alloc(const char *name);
void dec_fence_context_free(struct dec_fence_context *fctx);

struct dma_fence *dec_fence_alloc(struct dec_fence_context *fctx);
void dec_fence_free(struct dma_fence *fence);
void dec_fence_signal(struct dma_fence *fence);
int dec_fence_fd_create(struct dma_fence *fence);

#endif
