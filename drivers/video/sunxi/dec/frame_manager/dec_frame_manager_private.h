/* SPDX-License-Identifier: GPL-2.0-only
 * Copyright (C) 2020-2026 Allwinner Technology Co., Ltd.
 */
/*
 * dec_frame_manager_private.h
 */

#ifndef _dec_frame_manager_private_
#define _dec_frame_manager_private_

typedef struct video_frame_setting {
	void *frame;
	int hardware_repeat_enable;
	/*
	 * field mode need to sync to hardware on next vsync.
	 */
	int field_mode;
	int ready_to_exit_pause;
} video_frame_setting_t;

#endif
