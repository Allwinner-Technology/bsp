/* SPDX-License-Identifier: GPL-2.0-only
 * Copyright (C) 2020-2026 Allwinner Technology Co., Ltd.
 */
/*
 * Allwinner's ALSA SoC Audio driver
 */

#ifndef __SND_SUNXI_PA_H__
#define __SND_SUNXI_PA_H__

#if IS_ENABLED(CONFIG_SND_SOC_AW87XXX)
int aw87xxx_set_profile(int dev_index, char *profile);
int aw87xxx_add_codec_controls(void *codec);
#endif

#endif
