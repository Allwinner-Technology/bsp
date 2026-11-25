/* SPDX-License-Identifier: GPL-2.0-only
 * Copyright (C) 2020-2026 Allwinner Technology Co., Ltd.
 */

#ifndef __BSP__ISP__LDCI_VIDEO_H
#define __BSP__ISP__LDCI_VIDEO_H

#include <linux/videodev2.h>

/* ldci video api */
int enable_ldci_video(int ldci_video_in_chn);
void disable_ldci_video(int ldci_video_in_chn);
void isp_ldci_send_handle(struct work_struct *work);
int check_ldci_video_relate(int video_id, int ldci_video_id);

#endif
