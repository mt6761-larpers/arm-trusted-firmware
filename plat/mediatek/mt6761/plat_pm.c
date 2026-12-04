/*
 * Copyright (c) 2026, MediaTek Inc. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <arch_helpers.h>
#include <assert.h>
#include <common/debug.h>
#include <drivers/delay_timer.h>
#include <lib/mmio.h>
#include <lib/psci/psci.h>
#include <mcucfg.h>
#include <mt_gic_v3.h>
#include <mtspmc.h>
#include <plat_private.h>
#include <platform_def.h>
#include <pmic.h>
#include <rtc.h>

#define MTK_LOCAL_STATE_RUN		0
#define MTK_LOCAL_STATE_RET		1
#define MTK_LOCAL_STATE_OFF		2

static uintptr_t secure_entrypoint;

static void plat_cpu_standby(plat_local_state_t cpu_state)
{
	u_register_t scr;

	scr = read_scr_el3();
	write_scr_el3(scr | SCR_IRQ_BIT | SCR_FIQ_BIT);

	isb();
	dsb();
	wfi();

	write_scr_el3(scr);
}

static int plat_mtk_power_domain_on(u_register_t mpidr)
{
	unsigned int cpu = MPIDR_AFFLVL0_VAL(mpidr);
	unsigned int cluster = MPIDR_AFFLVL1_VAL(mpidr);

	if ((cluster >= PLATFORM_CLUSTER_COUNT) ||
	    (cpu >= PLATFORM_CLUSTER0_CORE_COUNT)) {
		return PSCI_E_INVALID_PARAMS;
	}

	if (!spm_get_cluster_powerstate((int)cluster)) {
		spm_poweron_cluster((int)cluster);
	}

	mcucfg_init_archstate((int)cluster, (int)cpu, 1);
	mcucfg_set_bootaddr((int)cluster, (int)cpu, secure_entrypoint);
	spm_poweron_cpu((int)cluster, (int)cpu);

	return PSCI_E_SUCCESS;
}

static void plat_mtk_power_domain_on_finish(const psci_power_state_t *state)
{
	u_register_t mpidr = read_mpidr();
	int cpu = (int)MPIDR_AFFLVL0_VAL(mpidr);
	int cluster = (int)MPIDR_AFFLVL1_VAL(mpidr);

	if (state->pwr_domain_state[MPIDR_AFFLVL1] == MTK_LOCAL_STATE_OFF) {
		enable_scu(mpidr);
		plat_mtk_cci_enable();
		enable_emi_wfifo();
	}

	spm_disable_cpu_auto_off(cluster, cpu);

	mt_gic_cpuif_enable();
	mt_gic_rdistif_init();
	mt_gic_rdistif_restore();
}

static void plat_mtk_power_domain_off(const psci_power_state_t *state)
{
	u_register_t mpidr = read_mpidr();
	int cpu = (int)MPIDR_AFFLVL0_VAL(mpidr);
	int cluster = (int)MPIDR_AFFLVL1_VAL(mpidr);

	/* Prevent interrupts from spuriously waking up this CPU */
	mt_gic_rdistif_save();
	mt_gic_cpuif_disable();

	if (state->pwr_domain_state[MPIDR_AFFLVL1] == MTK_LOCAL_STATE_OFF) {
		plat_mtk_cci_disable();
		disable_scu(mpidr);
	}

	/*
	 * Enable SPMC Q-channel auto power-off and clear PWR_ON so SPMC powers
	 * down this core cleanly once PSCI finishes cache flush and executes WFI.
	 */
	spm_enable_cpu_auto_off(cluster, cpu);
	spm_set_cpu_power_off(cluster, cpu);
}

static int plat_mtk_validate_power_state(unsigned int power_state,
					 psci_power_state_t *req_state)
{
	unsigned int pstate = psci_get_pstate_type(power_state);
	unsigned int pwr_lvl = psci_get_pstate_pwrlvl(power_state);

	assert(req_state != NULL);

	/* Only CPU WFI standby is supported without SPM firmware */
	if ((pstate == PSTATE_TYPE_STANDBY) && (pwr_lvl == MPIDR_AFFLVL0)) {
		req_state->pwr_domain_state[MPIDR_AFFLVL0] =
			MTK_LOCAL_STATE_RET;
		return PSCI_E_SUCCESS;
	}

	return PSCI_E_INVALID_PARAMS;
}

static void __dead2 plat_mtk_system_off(void)
{
	INFO("MTK System Off\n");

	rtc_power_off_sequence();
	wk_pmic_enable_sdn_delay();
	pmic_power_off();

	wfi();
	ERROR("MTK System Off: operation not handled.\n");
	panic();
}

static void __dead2 plat_mtk_system_reset(void)
{
	uint32_t tmp;

	INFO("MTK System Reset\n");

	mmio_write_32(MTK_WDT_RESTART, MTK_WDT_RESTART_KEY);

	tmp = mmio_read_32(MTK_WDT_MODE);
	tmp &= ~(MTK_WDT_MODE_DUAL_MODE | MTK_WDT_MODE_IRQ);
	tmp |= MTK_WDT_MODE_KEY | MTK_WDT_MODE_EXTEN;
	mmio_write_32(MTK_WDT_MODE, tmp);

	mmio_write_32(MTK_WDT_SWRST, MTK_WDT_SWRST_KEY);
	mdelay(100);

	wfi();
	ERROR("MTK System Reset: operation not handled.\n");
	panic();
}

static const plat_psci_ops_t plat_plat_pm_ops = {
	.cpu_standby		= plat_cpu_standby,
	.pwr_domain_on		= plat_mtk_power_domain_on,
	.pwr_domain_on_finish	= plat_mtk_power_domain_on_finish,
	.pwr_domain_off		= plat_mtk_power_domain_off,
	.validate_power_state	= plat_mtk_validate_power_state,
	.system_off		= plat_mtk_system_off,
	.system_reset		= plat_mtk_system_reset,
};

int plat_setup_psci_ops(uintptr_t sec_entrypoint,
			const plat_psci_ops_t **psci_ops)
{
	unsigned int i;

	*psci_ops = &plat_plat_pm_ops;
	secure_entrypoint = sec_entrypoint;

	for (i = 0U; i < PLATFORM_CLUSTER0_CORE_COUNT; i++) {
		mcucfg_init_archstate(0, (int)i, 1);
		mcucfg_set_bootaddr(0, (int)i, secure_entrypoint);
	}

	return 0;
}
