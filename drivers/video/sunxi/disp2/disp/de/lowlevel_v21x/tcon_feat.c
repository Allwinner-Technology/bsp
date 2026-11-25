/* SPDX-License-Identifier: GPL-2.0-only
 * Copyright (C) 2007-2026 Allwinner Technology Co., Ltd.
 */

#include "tcon_feat.h"

struct tcon_feat {

	/* indicate timing controller number */
	const int num_devices;

	/* indicate dsi module number */
	const int num_dsi_devices;

	const int *supported_output_types;

	const int *tcon_output_types;
};

#if defined(CONFIG_ARCH_SUN55IW6)
static const int sun55iw6_de_supported_output_types[] = {
	DE_OUTPUT_TYPE_LCD,	/* TCON0 */
};

static const int sun55iw6_tcon_lcd_output_types[] = {
	/* TCON0 */
	TCON_TO_RGB | TCON_TO_LVDS | TCON_TO_SINGLE_DSI,
};

static const struct tcon_feat sun55iw6_de_features = {
	.num_devices = DEVICE_NUM,
	.num_dsi_devices = DEVICE_DSI_NUM,
	.supported_output_types = sun55iw6_de_supported_output_types,
	.tcon_output_types = sun55iw6_tcon_lcd_output_types,
};

static const struct tcon_feat *tcon_cur_features = &sun55iw6_de_features;
#endif

#if IS_ENABLED(CONFIG_ARCH_SUN251IW1)
static const int sun251iw1_de_supported_output_types[] = {
	DE_OUTPUT_TYPE_LCD,	/* TCON0 */
};

static const int sun251iw1_tcon_lcd_output_types[] = {
	/* TCON0 */
	TCON_TO_RGB | TCON_TO_LVDS | TCON_TO_SINGLE_DSI,
};

static const struct tcon_feat sun251iw1_de_features = {
	.num_devices = DEVICE_NUM,
	.num_dsi_devices = DEVICE_DSI_NUM,
	.supported_output_types = sun251iw1_de_supported_output_types,
	.tcon_output_types = sun251iw1_tcon_lcd_output_types,
};

static const struct tcon_feat *tcon_cur_features = &sun251iw1_de_features;
#endif

int de_feat_get_num_devices(void)
{
	return tcon_cur_features->num_devices;

}

int de_feat_get_num_dsi(void)
{
	return tcon_cur_features->num_dsi_devices;
}

int de_feat_is_supported_output_types(unsigned int tcon_id,
	unsigned int output_type)
{
	return tcon_cur_features->supported_output_types[tcon_id] & output_type;
}

int is_tcon_support_output_types(unsigned int tcon_id, unsigned int output_type)
{
	return tcon_cur_features->tcon_output_types[tcon_id] & output_type;
}
