/* SPDX-License-Identifier: GPL-2.0-only
 * Copyright (C) 2021-2026 Allwinner Technology Co., Ltd.
 */
/*
 * sound\soc\sunxi\snd_sunxi_pcm_loopback.h - sunxi audio pcm loopback interface
 */

#ifndef __SND_SUNXI_PCM_LOOPBACK_H
#define __SND_SUNXI_PCM_LOOPBACK_H

#define SUNXI_AUDIO_CMA_BLOCK_BYTES	1024
#define SUNXI_AUDIO_CMA_MAX_KBYTES	1024
#define SUNXI_AUDIO_CMA_MIN_KBYTES	64
#define SUNXI_AUDIO_CMA_MAX_BYTES	(SUNXI_AUDIO_CMA_BLOCK_BYTES * SUNXI_AUDIO_CMA_MAX_KBYTES)
#define SUNXI_AUDIO_CMA_MIN_BYTES	(SUNXI_AUDIO_CMA_BLOCK_BYTES * SUNXI_AUDIO_CMA_MIN_KBYTES)

#define SUNXI_AUDIO_FIFO_SIZE		128

struct sunxi_dma_params {
	char *name;
	dma_addr_t dma_addr;
	u8 src_maxburst;
	u8 dst_maxburst;
	u8 dma_drq_type_num;

	/* max buffer set (value must be (2^n)Kbyte) */
	size_t cma_kbytes;
	size_t fifo_size;
};

extern int snd_sunxi_dma_platform_loopback_register(struct device *dev);
extern void snd_sunxi_dma_platform_loopback_unregister(struct device *dev);

#endif /* __SND_SUNXI_PCM_LOOPBACK_H */
