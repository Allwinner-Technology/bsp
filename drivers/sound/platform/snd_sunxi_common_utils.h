/* SPDX-License-Identifier: GPL-2.0-only
 * Copyright (C) 2020-2026 Allwinner Technology Co., Ltd.
 */
/*
 * Allwinner's ALSA SoC Audio driver
 */

#ifndef __SND_SUNXI_COMMON_UTILS_H
#define __SND_SUNXI_COMMON_UTILS_H

int snd_sunxi_pa_user_trig_init(struct snd_sunxi_pacfg *pa_cfg);
void snd_sunxi_pa_user_trig_exit(struct snd_sunxi_pacfg *pa_cfg);
int snd_sunxi_pa_user_trig_probe(struct snd_sunxi_pacfg *pa_cfg, u32 pa_pin_max,
				 struct snd_soc_component *component);
int snd_sunxi_pa_user_trig_enable(struct snd_sunxi_pacfg *pa_cfg);
void snd_sunxi_pa_user_trig_disable(struct snd_sunxi_pacfg *pa_cfg);

#endif /* __SND_SUNXI_COMMON_UTILS_H */
