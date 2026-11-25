/* SPDX-License-Identifier: GPL-2.0-only
 * Copyright (C) 2020-2026 Allwinner Technology Co., Ltd.
 */
#ifndef _sunxi_drm_debug_h_
#define _sunxi_drm_debug_h_

#include <linux/platform_device.h>

void sunxidrm_debug_init(struct platform_device *pdev);
void sunxidrm_debug_term(void);
void sunxidrm_debug_trace_begin(u32 crtc);
void sunxidrm_debug_trace_frame(u32 crtc, u32 plane, struct drm_framebuffer *fb);
void sunxidrm_debug_trace_framebuffer_unmap(struct drm_framebuffer *fb);
int sunxidrm_debug_show(struct seq_file *sfile, void *offset);

#endif
