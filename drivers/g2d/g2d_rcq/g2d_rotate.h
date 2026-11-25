/* SPDX-License-Identifier: GPL-2.0-only
 * Copyright (C) 2020-2026 Allwinner Technology Co., Ltd.
 */

#ifndef _G2D_ROTATE_H
#define _G2D_ROTATE_H
#include <linux/types.h>
#include <uapi/linux/sunxi-g2d.h>

__s32 g2d_rotate_set_para(g2d_image_enh *src, g2d_image_enh *dst, __u32 flag);
__s32 g2d_lbc_rot_set_para(g2d_lbc_rot *para);
void g2d_rot_set_base(unsigned long base);
__s32 g2d_rot_irq_query(void);

#endif /* End of file */
