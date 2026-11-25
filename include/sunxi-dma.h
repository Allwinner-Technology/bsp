/* SPDX-License-Identifier: GPL-2.0-only
 * Copyright (C) 2020-2026 Allwinner Technology Co., Ltd.
 */
/*
 * SUNXI DMA support
 */

#ifndef __SUNXI_DMA_H
#define __SUNXI_DMA_H

typedef void (*sunxi_dma_timeout_callback)(void *param);

struct sunxi_dma_desc {
	bool is_bmode;
	bool is_timeout;
	bool byte_per_pkg;
	unsigned timeout_steps; /* the steps is the time for channel timer,the max is 511,1 step = 20.48us */
	unsigned timeout_fun; /* the fun is used to set the timout interrupt peding fun,0x01 is pause,0x10 is end,0x11 is next descrp */
	sunxi_dma_timeout_callback callback;
	void *callback_param;
};

#endif
