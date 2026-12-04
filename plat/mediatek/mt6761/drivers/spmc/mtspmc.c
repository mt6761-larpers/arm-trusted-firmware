/*
 * Copyright (c) 2026, MediaTek Inc. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <assert.h>

#include <common/debug.h>
#include <lib/mmio.h>
#include <mcucfg.h>
#include <mtspmc.h>
#include <platform_def.h>

#include "mtspmc_private.h"

void spm_enable_cpu_auto_off(int cluster, int cpu)
{
	uintptr_t reg;

	assert((cluster == 0) && (cpu >= 0) &&
	       (cpu < (int)PLATFORM_CLUSTER0_CORE_COUNT));

	reg = per_cpu(cluster, cpu, MCUCFG_SPARK);
	mmio_clrbits_32(reg, SW_NO_WAIT_Q);
}

void spm_disable_cpu_auto_off(int cluster, int cpu)
{
	uintptr_t reg;

	assert((cluster == 0) && (cpu >= 0) &&
	       (cpu < (int)PLATFORM_CLUSTER0_CORE_COUNT));

	reg = per_cpu(cluster, cpu, MCUCFG_SPARK);
	mmio_setbits_32(reg, SW_NO_WAIT_Q);
}

void spm_set_cpu_power_off(int cluster, int cpu)
{
	assert((cluster == 0) && (cpu >= 0) &&
	       (cpu < (int)PLATFORM_CLUSTER0_CORE_COUNT));

	mmio_clrbits_32(per_cpu(cluster, cpu, SPM_CPU_PWR),
			PWRCTRL_PWR_ON | PWRCTRL_PWR_ON_2ND);
}

void mcucfg_set_bootaddr(int cluster, int cpu, uintptr_t bootaddr)
{
	assert((cluster == 0) && (cpu >= 0) &&
	       (cpu < (int)PLATFORM_CLUSTER0_CORE_COUNT));

	mmio_write_32(per_cpu(cluster, cpu, MCUCFG_BOOTADDR),
		      (uint32_t)bootaddr);
}

uintptr_t mcucfg_get_bootaddr(int cluster, int cpu)
{
	assert((cluster == 0) && (cpu >= 0) &&
	       (cpu < (int)PLATFORM_CLUSTER0_CORE_COUNT));

	return mmio_read_32(per_cpu(cluster, cpu, MCUCFG_BOOTADDR));
}

void mcucfg_init_archstate(int cluster, int cpu, int arm64)
{
	uintptr_t reg;

	assert((cluster == 0) && (cpu >= 0) &&
	       (cpu < (int)PLATFORM_CLUSTER0_CORE_COUNT));

	reg = per_cluster(cluster, MCUCFG_INITARCH);

	if (arm64 != 0) {
		mmio_setbits_32(reg, 1U << (MP0_CPUCFG_64BIT_SHIFT + cpu));
	} else {
		mmio_clrbits_32(reg, 1U << (MP0_CPUCFG_64BIT_SHIFT + cpu));
	}
}

int spm_get_powerstate(uint32_t mask)
{
	return (mmio_read_32(SPM_PWR_STATUS) & mask) != 0U;
}

int spm_get_cluster_powerstate(int cluster)
{
	assert(cluster == 0);

	return spm_get_powerstate(PWR_STATUS_MP0_CPUTOP);
}

int spm_get_cpu_powerstate(int cluster, int cpu)
{
	assert((cluster == 0) && (cpu >= 0) &&
	       (cpu < (int)PLATFORM_CLUSTER0_CORE_COUNT));

	return spm_get_powerstate(1U << (9U + (unsigned int)cpu));
}

int spmc_init(void)
{
	unsigned int cpu;

	INFO("SPM: enable SPMC mode\n");

	/* Enable SPM register control */
	mmio_write_32(SPM_POWERON_CONFIG_EN,
		      PROJECT_CODE | MD_BCLK_CG_EN | BCLK_CG_EN);

	/* 0: SPMC HW mode, 1: Legacy mode */
	mmio_write_32(SPM_BYPASS_SPMC, 0U);

	mmio_clrbits_32(per_cluster(0, SPM_CLUSTER_PWR), PWRCTRL_PWR_ON_2ND);

	for (cpu = 0U; cpu < PLATFORM_CLUSTER0_CORE_COUNT; cpu++) {
		mmio_clrbits_32(per_cpu(0, cpu, SPM_CPU_PWR),
				PWRCTRL_PWR_ON_2ND);
		if (cpu > 0U) {
			mmio_setbits_32(per_cpu(0, cpu, SPM_CPU_PWR),
					PWRCTRL_PWR_RST_B);
		}
	}

	return 0;
}

void spm_poweron_cpu(int cluster, int cpu)
{
	assert((cluster == 0) && (cpu >= 0) &&
	       (cpu < (int)PLATFORM_CLUSTER0_CORE_COUNT));

	INFO("spmc: power on core %d.%d\n", cluster, cpu);

	/* Set PWR_RST_B = 1 */
	mmio_setbits_32(per_cpu(cluster, cpu, SPM_CPU_PWR), PWRCTRL_PWR_RST_B);

	/* Set PWR_ON = 1 */
	mmio_setbits_32(per_cpu(cluster, cpu, SPM_CPU_PWR), PWRCTRL_PWR_ON);

	/* Wait until CPU power status ack becomes 1 */
	while (!spm_get_cpu_powerstate(cluster, cpu)) {
		;
	}

	INFO("spmc: power on core %d.%d successfully\n", cluster, cpu);
}

void spm_poweroff_cpu(int cluster, int cpu)
{
	assert((cluster == 0) && (cpu >= 0) &&
	       (cpu < (int)PLATFORM_CLUSTER0_CORE_COUNT));

	INFO("spmc: power off core %d.%d\n", cluster, cpu);

	/* Disable auto shutdown */
	mmio_setbits_32(per_cpu(cluster, cpu, MCUCFG_SPARK), SW_NO_WAIT_Q);

	/* Set PWR_ON_2ND = 0 and PWR_ON = 0 */
	mmio_clrbits_32(per_cpu(cluster, cpu, SPM_CPU_PWR), PWRCTRL_PWR_ON_2ND);
	mmio_clrbits_32(per_cpu(cluster, cpu, SPM_CPU_PWR), PWRCTRL_PWR_ON);

	/* Wait until CPU power status ack becomes 0 */
	while (spm_get_cpu_powerstate(cluster, cpu)) {
		;
	}

	/* Set PWR_RST_B = 0 */
	mmio_clrbits_32(per_cpu(cluster, cpu, SPM_CPU_PWR), PWRCTRL_PWR_RST_B);

	INFO("spmc: power off core %d.%d successfully\n", cluster, cpu);
}

void spm_poweroff_cluster(int cluster)
{
	assert(cluster == 0);

	INFO("spmc: power off cluster %d\n", cluster);

	mmio_setbits_32(per_cluster(cluster, MCUCFG_CLUSTER_SPMC),
			SW_COQ_DIS | SW_NO_WAIT_Q);

	/* Set bus protect */
	mmio_write_32(INFRA_TOPAXI_PROTECTEN_1_SET, MP0_CPUTOP_PROT_BIT_MASK);
	while ((mmio_read_32(INFRA_TOPAXI_PROTECTEN_STA1_1) &
		MP0_CPUTOP_PROT_BIT_MASK) != MP0_CPUTOP_PROT_BIT_MASK) {
		;
	}

	mmio_clrbits_32(per_cluster(cluster, SPM_CLUSTER_PWR), PWRCTRL_PWR_ON);
	while (spm_get_cluster_powerstate(cluster)) {
		;
	}

	INFO("spmc: power off cluster %d successfully\n", cluster);
}

void spm_poweron_cluster(int cluster)
{
	assert(cluster == 0);

	INFO("spmc: power on cluster %d\n", cluster);

	mmio_setbits_32(per_cluster(cluster, SPM_CLUSTER_PWR), PWRCTRL_PWR_ON);
	while (!spm_get_cluster_powerstate(cluster)) {
		;
	}

	/* Release bus protect */
	mmio_write_32(INFRA_TOPAXI_PROTECTEN_1_CLR, MP0_CPUTOP_PROT_BIT_MASK);

	INFO("spmc: power on cluster %d successfully\n", cluster);
}
