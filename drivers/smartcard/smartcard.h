/* SPDX-License-Identifier: GPL-2.0-only
 * Copyright (C) 2020-2026 Allwinner Technology Co., Ltd.
 */
/*
 * Header file ISO7816 smart card
 */

#ifndef __SMARTCARD_H__
#define __SMARTCARD_H__

#include "sunxi-scr-user.h"

void smartcard_atr_decode(struct smc_atr_para *pscatr, struct smc_pps_para *psmc_pps,
			uint8_t *pdata, uint8_t with_ts);

#endif
