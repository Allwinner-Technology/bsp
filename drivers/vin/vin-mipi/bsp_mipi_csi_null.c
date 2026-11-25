/* SPDX-License-Identifier: GPL-2.0-only
 * Copyright (C) 2020-2026 Allwinner Technology Co., Ltd.
 */
/*
 * sunxi mipi bsp interface
 */

#include "bsp_mipi_csi.h"
#include "../utility/vin_io.h"

void bsp_mipi_csi_set_version(unsigned int sel, unsigned int ver)
{

}

int bsp_mipi_csi_set_base_addr(unsigned int sel, vin_dma_addr_t addr_base)
{
	return 0;
}

int bsp_mipi_dphy_set_base_addr(unsigned int sel, vin_dma_addr_t addr_base)
{
	return 0;
}

void bsp_mipi_csi_dphy_init(unsigned int sel)
{

}

void bsp_mipi_csi_dphy_exit(unsigned int sel)
{

}

void mipi_dphy_cfg_1data(unsigned int sel,
				 unsigned int code, unsigned int data)
{

}
void bsp_mipi_csi_dphy_enable(unsigned int sel, unsigned int flags)
{

}

void bsp_mipi_csi_dphy_disable(unsigned int sel, unsigned int flags)
{

}

void bsp_mipi_csi_protocol_enable(unsigned int sel)
{

}

void bsp_mipi_csi_protocol_disable(unsigned int sel)
{

}

void bsp_mipi_csi_set_para(unsigned int sel, struct mipi_para *para)
{

}

void bsp_mipi_csi_set_fmt(unsigned int sel, unsigned int total_rx_ch,
			  struct mipi_fmt_cfg *fmt)
{

}
void bsp_mipi_csi_set_dol(unsigned int sel, unsigned int mode, unsigned int ch)
{

}
