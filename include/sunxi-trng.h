/* SPDX-License-Identifier: GPL-2.0-only
 * Copyright (C) 2020-2026 Allwinner Technology Co., Ltd.
 */
/*
 * http://www.allwinnertech.com
 * allwinner sunxi soc chip version and chip id manager.
 */

#ifndef _SUNXI_TRNG_H_
#define _SUNXI_TRNG_H_

#include <linux/hw_random.h>

struct sunxi_trng {
	struct platform_device	*pdev;
	struct device		*dev;
	struct resource		*res;
	struct clk		*clk;
	struct reset_control	*reset;
	struct hwrng		*hwrng;
};

int sunxi_trng_exstract_random(u8 *trng_buf, u32 trng_len);

#endif /* end of _SUNXI_TRNG_H_ */
