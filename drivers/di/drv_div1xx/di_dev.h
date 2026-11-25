/* SPDX-License-Identifier: GPL-2.0-only
 * Copyright (C) 2020-2026 Allwinner Technology Co., Ltd.
 */
#ifndef _DI_DEV_H_
#define _DI_DEV_H_
u32 di_dev_get_ip_version(void);
void di_dev_set_reg_base(void __iomem *reg_base);
void di_dev_exit(void);
u32 di_dev_query_state_with_clear(void);
s32 di_dev_apply(void *client);
#endif
