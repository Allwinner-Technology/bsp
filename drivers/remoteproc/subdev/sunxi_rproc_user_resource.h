/* SPDX-License-Identifier: GPL-2.0-only
 * Copyright (C) 2023-2026 Allwinner Technology Co., Ltd.
 */
/*
 * sunxi's rproc user resource handle
 * operation interface of user resource handle for rproc.
 */

#ifndef __SUNXI_RPROC_USER_RESOURE_H__
#define __SUNXI_RPROC_USER_RESOURE_H__

struct fw_rsc_user_resource {
	//u32 type; // useless for helper
	u32 da;
	u32 len;
	u32 reserved;
	u32 src_type;
	u8 src_name[32];
} __packed;

extern const struct rsc_ops user_resource_ops;

#endif /* __SUNXI_RPROC_USER_RESOURE_H__ */
