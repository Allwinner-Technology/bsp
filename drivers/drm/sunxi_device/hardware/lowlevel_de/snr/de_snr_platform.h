/* SPDX-License-Identifier: GPL-2.0-only
 * Copyright (C) 2020-2026 Allwinner Technology Co., Ltd.
 */
/*
 * Allwinner SoCs display driver.
 */

#ifndef _DE_SNR_PLATFORM_H_
#define _DE_SNR_PLATFORM_H_

#include "de_base.h"

struct de_version_snr {
	unsigned int version;
	unsigned int snr_cnt;
	struct de_snr_desc **snr;
};

struct de_snr_desc {
	char name[32];
	unsigned int id;
	unsigned int reg_offset;
};

/* input info from channel */
const struct de_snr_desc *get_snr_desc(struct module_create_info *info);

#endif
