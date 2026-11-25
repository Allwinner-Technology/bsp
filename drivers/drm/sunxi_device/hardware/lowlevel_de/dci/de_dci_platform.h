/* SPDX-License-Identifier: GPL-2.0-only
 * Copyright (C) 2020-2026 Allwinner Technology Co., Ltd.
 */
/*
 * Allwinner SoCs display driver.
 */

#ifndef _DE_DCI_PLATFORM_H_
#define _DE_DCI_PLATFORM_H_

#include "de_base.h"

struct de_version_dci {
	unsigned int version;
	unsigned int dci_cnt;
	struct de_dci_desc **dci;
};

struct de_dci_desc {
	char name[32];
	unsigned int id;
	unsigned int reg_offset;
};

/* input info from channel */
const struct de_dci_desc *get_dci_desc(struct module_create_info *info);

#endif
