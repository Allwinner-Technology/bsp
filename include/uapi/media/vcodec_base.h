/* SPDX-License-Identifier: GPL-2.0-only WITH Linux-syscall-note
 * Copyright (C) 2019-2026 Allwinner Technology Co., Ltd.
 */
/**
  This file contains common structs for vdecoder and vencoder.

  @author eric_wang
  @date 20241011
*/
#ifndef _VCODEC_BASE_H_
#define _VCODEC_BASE_H_

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

typedef enum eVeLbcMode {
	LBC_MODE_DISABLE  = 0,
	LBC_MODE_1_5X     = 1,
	LBC_MODE_2_0X     = 2,
	LBC_MODE_2_5X     = 3,
	LBC_MODE_NO_LOSSY = 4,
	LBC_MODE_1_0X     = 5,
	LBC_MODE_1_1X     = 6,
	LBC_MODE_1_2X     = 7,
	LBC_MODE_1_3X     = 8,
	LBC_MODE_1_4X     = 9,
	LBC_MODE_1_6X     = 10,
	LBC_MODE_1_7X     = 11,
	LBC_MODE_1_8X     = 12,
	LBC_MODE_1_9X     = 13
} eVeLbcMode;

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif  /* _VCODEC_BASE_H_ */

