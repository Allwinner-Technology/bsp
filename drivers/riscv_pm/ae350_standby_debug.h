/* SPDX-License-Identifier: GPL-2.0-only
 * Copyright (C) 2020-2026 Allwinner Technology Co., Ltd.
 */
/*
 * Some macro and struct of Allwinner UART controller.
 * Adapt to support sun8i/sun9i of Allwinner.
 */

#ifndef _AE350_STANDBY_DEBUG_H_
#define _AE350_STANDBY_DEBUG_H_

int send_stored_info(void);
int send_remote_pm_suspend_prepare(void);

 #endif /* end of _AE350_STANDBY_DEBUG_H_ */

