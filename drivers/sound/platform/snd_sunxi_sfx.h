/* SPDX-License-Identifier: GPL-2.0-only
 * Copyright (C) 2020-2026 Allwinner Technology Co., Ltd.
 */
/*
 * Allwinner's ALSA SoC Audio driver
 */

#ifndef __SND_SUNXI_SFX_H
#define __SND_SUNXI_SFX_H

#if IS_ENABLED(CONFIG_ARCH_SUN50IW10)
#define SUNXI_AUDIO_SFX_REG		(0x05096000)
#define SUNXI_AUDIO_SFX_REG_SIZE	(0x32c)
#elif IS_ENABLED(CONFIG_ARCH_SUN55IW3)
#define SUNXI_AUDIO_SFX_REG		(0x07110000)
#define SUNXI_AUDIO_SFX_REG_SIZE	(0x348)
#elif IS_ENABLED(CONFIG_ARCH_SUN300IW1)
#define SUNXI_AUDIO_SFX_REG		(0x42030000)
#define SUNXI_AUDIO_SFX_REG_SIZE	(0x348)
#endif

#endif /* __SND_SUNXI_SFX_H */
