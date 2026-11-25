/* SPDX-License-Identifier: GPL-2.0-only
 * Copyright (C) 2024-2026 Allwinner Technology Co., Ltd.
 */
/*
 * Driver for sunxi SD/MMC host controllers
 */

#ifndef _UFSHCD_DWC_H
#define _UFSHCD_DWC_H

struct ufshcd_dme_attr_val {
	u32 attr_sel;
	u32 mib_val;
	u8 peer;
};

struct pair_addr {
	u16 addr;
	u16 value;
};

int ufshcd_sunxi_link_startup_notify(struct ufs_hba *hba,
				   enum ufs_notify_change_status status);
int ufshcd_sunxi_dme_set_attrs(struct ufs_hba *hba,
			     const struct ufshcd_dme_attr_val *v, int n);
int ufshcd_sunxi_dme_get_attrs(struct ufs_hba *hba,
			     const struct ufshcd_dme_attr_val *v, int n);

#endif /* End of Header */
