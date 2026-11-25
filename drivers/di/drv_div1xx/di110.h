/* SPDX-License-Identifier: GPL-2.0-only
 * Copyright (C) 2020-2026 Allwinner Technology Co., Ltd.
 */
#ifndef _DI_110_H_
#define _DI_110_H_

enum di_pixel_format {
	YUV420_PLANNER = 0,
	YUV420_NV12,
	YUV420_NV21,
	YUV422_PLANNER,
	YUV422_NV16,
	YUV422_NV61,
};

enum di_format_type {
	PLANNER_FORMAT = 0,
	UVCOMBINE_FORMAT = 1,
};
#endif
