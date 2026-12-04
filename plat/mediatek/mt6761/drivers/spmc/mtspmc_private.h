/*
 * Copyright (c) 2026, MediaTek Inc. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef MTSPMC_PRIVATE_H
#define MTSPMC_PRIVATE_H

#include <mcucfg.h>
#include <platform_def.h>

struct per_cpu_reg {
	uintptr_t cluster_addr;
	unsigned int cpu_stride;
};

#define per_cpu(cluster, cpu, reg) \
	((reg)[cluster].cluster_addr + ((uintptr_t)(cpu) << (reg)[cluster].cpu_stride))
#define per_cluster(cluster, reg)	((reg)[cluster].cluster_addr)

/* SPMC related registers */
#define SPM_POWERON_CONFIG_EN		(SPM_BASE + 0x000)
#define BCLK_CG_EN			BIT(0)
#define MD_BCLK_CG_EN			BIT(1)
#define PROJECT_CODE			(0xb16U << 16)

#define SPM_PWR_STATUS			(SPM_BASE + 0x180)
#define SPM_PWR_STATUS_2ND		(SPM_BASE + 0x184)

/* Bit-fields of SPM_PWR_STATUS */
#define PWR_STATUS_MP0_CPUTOP		BIT(8)
#define PWR_STATUS_MP0_CPU0		BIT(9)
#define PWR_STATUS_MP0_CPU1		BIT(10)
#define PWR_STATUS_MP0_CPU2		BIT(11)
#define PWR_STATUS_MP0_CPU3		BIT(12)

#define SPM_MP0_CPUTOP_PWR_CON		(SPM_BASE + 0x204)
#define SPM_MP0_CPU0_PWR_CON		(SPM_BASE + 0x208)
#define SPM_MP0_CPU1_PWR_CON		(SPM_BASE + 0x20c)
#define SPM_MP0_CPU2_PWR_CON		(SPM_BASE + 0x210)
#define SPM_MP0_CPU3_PWR_CON		(SPM_BASE + 0x214)

#define SPM_BYPASS_SPMC			(SPM_BASE + 0x2b4)
#define SPM_SPMC_DORMANT_ENABLE		(SPM_BASE + 0x2b8)

/* Bit-fields of SPM_*_PWR_CON */
#define PWRCTRL_PWR_RST_B		BIT(0)
#define PWRCTRL_PWR_ISO			BIT(1)
#define PWRCTRL_PWR_ON			BIT(2)
#define PWRCTRL_PWR_ON_2ND		BIT(3)
#define PWRCTRL_PWR_CLK_DIS		BIT(4)

static const struct per_cpu_reg SPM_CPU_PWR[] = {
	[0] = { .cluster_addr = SPM_MP0_CPU0_PWR_CON, .cpu_stride = 2 },
};

static const struct per_cpu_reg SPM_CLUSTER_PWR[] = {
	[0] = { .cluster_addr = SPM_MP0_CPUTOP_PWR_CON },
};

/* APB Module infracfg_ao */
#define INFRA_TOPAXI_PROTECTEN_1	(INFRACFG_AO_BASE + 0x250)
#define INFRA_TOPAXI_PROTECTEN_STA1_1	(INFRACFG_AO_BASE + 0x258)
#define INFRA_TOPAXI_PROTECTEN_1_SET	(INFRACFG_AO_BASE + 0x2a8)
#define INFRA_TOPAXI_PROTECTEN_1_CLR	(INFRACFG_AO_BASE + 0x2ac)

#define MP0_CPUTOP_PROT_BIT_MASK	(BIT(10) | BIT(12) | BIT(13) | BIT(26))

/* Bit-fields of CPUSYS0_CPU?_SPMC_CTL and MP0_SPMC */
#define SW_SPARK_EN			BIT(0)
#define SW_NO_WAIT_Q			BIT(1)
#define SW_COQ_DIS			BIT(25)

static const struct per_cpu_reg MCUCFG_BOOTADDR[] = {
	[0] = { .cluster_addr = MP0_MISC_CONFIG2, .cpu_stride = 3 },
};

static const struct per_cpu_reg MCUCFG_INITARCH[] = {
	[0] = { .cluster_addr = MP0_MISC_CONFIG3 },
};

static const struct per_cpu_reg MCUCFG_SPARK[] = {
	[0] = { .cluster_addr = CPUSYS0_CPU0_SPMC_CTL, .cpu_stride = 2 },
};

static const struct per_cpu_reg MCUCFG_CLUSTER_SPMC[] = {
	[0] = { .cluster_addr = MP0_SPMC },
};

#endif /* MTSPMC_PRIVATE_H */
