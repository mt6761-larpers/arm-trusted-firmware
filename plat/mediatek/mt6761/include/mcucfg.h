/*
 * Copyright (c) 2026, MediaTek Inc. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef MCUCFG_H
#define MCUCFG_H

#include <platform_def.h>

#define MCUCFG_REG(ofs)			(MCUCFG_BASE + (ofs))

/* APB Module mcucfg */
#define MP0_CA7_CACHE_CONFIG		MCUCFG_REG(0x0000)
#define MP0_AXI_CONFIG			MCUCFG_REG(0x002c)
#define MP0_MISC_CONFIG0		MCUCFG_REG(0x0030)
#define MP0_MISC_CONFIG1		MCUCFG_REG(0x0034)
#define MP0_MISC_CONFIG2		MCUCFG_REG(0x0038)
#define MP0_MISC_CONFIG3		MCUCFG_REG(0x003c)
#define MP0_MISC_CONFIG9		MCUCFG_REG(0x0054)
#define MP0_CA7_MISC_CONFIG		MCUCFG_REG(0x0064)
#define MP0_RW_RSVD0			MCUCFG_REG(0x006c)

#define MPx_AXI_CONFIG_ACINACTM		BIT(4)
#define MPx_AXI_CONFIG_AINACTS		BIT(5)

/* CPUXGPT registers */
#define CPUXGPT_CTL_BASE		MCUCFG_REG(0x0670)
#define CPUXGPT_INDEX_BASE		MCUCFG_REG(0x0674)

/* SPMC & L2C control registers */
#define MP0_SPMC			MCUCFG_REG(0x0788)
#define L2C_CFG_MP0			MCUCFG_REG(0x07f0)
#define L2C_SIZE_CFG_OFF		8
#define L2C_SHARE_ENABLE		0

/* Misc / WFIFO / All-on mux */
#define MCU_ALL_PWR_ON_CTRL		MCUCFG_REG(0x0b58)
#define EMI_WFIFO			MCUCFG_REG(0x0b5c)

/* Per-CPU SPMC control */
#define CPUSYS0_CPU0_SPMC_CTL		MCUCFG_REG(0x1c30)
#define CPUSYS0_CPU1_SPMC_CTL		MCUCFG_REG(0x1c34)
#define CPUSYS0_CPU2_SPMC_CTL		MCUCFG_REG(0x1c38)
#define CPUSYS0_CPU3_SPMC_CTL		MCUCFG_REG(0x1c3c)

/* CPU boot mode bits in MP0_MISC_CONFIG3 */
#define MP0_CPUCFG_64BIT_SHIFT		12

#endif /* MCUCFG_H */
