/* SPDX-License-Identifier: GPL-2.0-only
 * Copyright (C) 2020-2026 Allwinner Technology Co., Ltd.
 */
/*
 * de_snr_type.h
 */

#ifndef _DE_SNR_TYPE_H
#define _DE_SNR_TYPE_H

union snr_ctrl_reg {
	unsigned int dwval;
	struct {
		unsigned int en:1;
		unsigned int res0:30;
		unsigned int demo_en:1;
	} bits;
};

union snr_size_reg {
	unsigned int dwval;
	struct {
		unsigned int width:13;
		unsigned int res0:3;
		unsigned int height:13;
		unsigned int res1:3;
	} bits;
};

union snr_strengths_reg {
	unsigned int dwval;
	struct {
		unsigned int strength_v:5;
		unsigned int res0:3;
		unsigned int strength_u:5;
		unsigned int res1:3;
		unsigned int strength_y:5;
		unsigned int res2:11;
	} bits;
};

union snr_line_det_reg {
	unsigned int dwval;
	struct {
		unsigned int th_hor_line:8;
		unsigned int res0:8;
		unsigned int th_ver_line:8;
		unsigned int res1:8;
	} bits;
};

union snr_demo_win_hor_reg {
	unsigned int dwval;
	struct {
		unsigned int demo_horz_start:13;
		unsigned int res0:3;
		unsigned int demo_horz_end:13;
		unsigned int res1:3;
	} bits;
};

union snr_demo_win_ver_reg {
	unsigned int dwval;
	struct {
		unsigned int demo_vert_start:13;
		unsigned int res0:3;
		unsigned int demo_vert_end:13;
		unsigned int res1:3;
	} bits;
};

struct snr_reg {
	union snr_ctrl_reg snr_ctrl;
	union snr_size_reg snr_size;
	union snr_strengths_reg snr_strength;
	union snr_line_det_reg snr_line_det;
	union snr_demo_win_hor_reg demo_win_hor;
	union snr_demo_win_ver_reg demo_win_ver;
};

#endif /* End of file */
