/* SPDX-License-Identifier: GPL-2.0-only
 * Copyright (C) 2020-2026 Allwinner Technology Co., Ltd.
 */
#ifndef _AW_HDMIRX_LOG_H_
#define _AW_HDMIRX_LOG_H_

#if IS_ENABLED(CONFIG_AW_VIDEO_SUNXI_HDMIRX_LOG_BUFFER)
#include <linux/of.h>

char *aw_hdmirx_log_get_address(void);
void aw_hdmirx_log_put_address(void);
unsigned int aw_hdmirx_log_get_start_index(void);
unsigned int aw_hdmirx_log_get_used_size(void);
unsigned int aw_hdmirx_log_get_max_size(void);
void aw_hdmirx_log_set_enable(bool enable);
bool aw_hdmirx_log_get_enable(void);

void hdmirx_log(const char *fmt, ...);
int aw_hdmirx_log_init(struct device_node *of_node);
void aw_hdmirx_log_exit(void);
#else
static inline void hdmirx_log(const char *fmt, ...)
{
}
#endif

#endif /* _AW_HDMI_LOG_H_ */
