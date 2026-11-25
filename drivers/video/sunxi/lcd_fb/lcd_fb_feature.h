/* SPDX-License-Identifier: GPL-2.0-only
 * Copyright (C) 2020-2026 Allwinner Technology Co., Ltd.
 */

#ifndef _LCD_FB_FEATURE_H
#define _LCD_FB_FEATURE_H

#ifdef __cplusplus
extern "C" {
#endif

#if IS_ENABLED(CONFIG_ARCH_SUN50IW11) || IS_ENABLED(CONFIG_ARCH_SUN8IW20) ||                       \
	IS_ENABLED(CONFIG_ARCH_SUN55IW3) || IS_ENABLED(CONFIG_ARCH_SUN8IW21) ||                    \
	IS_ENABLED(CONFIG_ARCH_SUN300IW1)
#define SUPPORT_DBI_IF
#endif

#if (IS_ENABLED(CONFIG_DMABUF_HEAPS) && IS_ENABLED(CONFIG_AW_KERNEL_AOSP)) || IS_ENABLED(CONFIG_ION)
#if IS_ENABLED(CONFIG_AW_LCD_FB_USE_ION) || IS_ENABLED(CONFIG_AW_LCD_FB_USE_DMABUF)
#define USE_LCDFB_MEM_FOR_FB
#endif
#endif

#ifdef __cplusplus
}
#endif

#endif /* End of file */
