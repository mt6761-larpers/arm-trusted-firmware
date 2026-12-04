/*
 * Copyright (c) 2026, MediaTek Inc. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <assert.h>

#include <arch_helpers.h>
#include <common/bl_common.h>
#include <common/debug.h>
#include <common/desc_image_load.h>
#include <drivers/console.h>
#include <drivers/generic_delay_timer.h>
#include <drivers/ti/uart/uart_16550.h>
#include <lib/mmio.h>
#include <mcucfg.h>
#include <mt_gic_v3.h>
#include <mtspmc.h>
#include <plat_private.h>
#include <platform_def.h>

struct mtk_bl_param_t {
	uint64_t bootarg_loc;
	uint64_t bootarg_size;
	uint64_t bl33_start_addr;
	uint64_t tee_info_addr;
};

static entry_point_info_t bl32_ep_info;
static entry_point_info_t bl33_ep_info;

static void config_l2_size(void)
{
	uint32_t cache_cfg0;

	/* Restore MP0 L2 cache to full 512KB and disable L2C-as-SRAM sharing */
	cache_cfg0 = mmio_read_32(L2C_CFG_MP0) & (0xfU << L2C_SIZE_CFG_OFF);
	cache_cfg0 = (cache_cfg0 << 1) | (0x1U << L2C_SIZE_CFG_OFF);
	cache_cfg0 &= ~(0x3U << 10);
	cache_cfg0 = (mmio_read_32(L2C_CFG_MP0) & ~(0xfU << L2C_SIZE_CFG_OFF)) |
		     cache_cfg0;
	mmio_write_32(L2C_CFG_MP0, cache_cfg0);

	mmio_clrbits_32(L2C_CFG_MP0, 1U << L2C_SHARE_ENABLE);
}

void enable_emi_wfifo(void)
{
	mmio_write_32(EMI_WFIFO, 0xfU);
}

void clear_all_on_mux(void)
{
	mmio_clrbits_32(MCU_ALL_PWR_ON_CTRL, BIT(2));
	dsb();
	mmio_clrbits_32(MCU_ALL_PWR_ON_CTRL, BIT(1));
	dsb();
}

entry_point_info_t *bl31_plat_get_next_image_ep_info(uint32_t type)
{
	entry_point_info_t *next_image_info;

	next_image_info = (type == NON_SECURE) ? &bl33_ep_info : &bl32_ep_info;
	assert(next_image_info->h.type == PARAM_EP);

	if (next_image_info->pc != 0U) {
		return next_image_info;
	}

	return NULL;
}

void bl31_early_platform_setup2(u_register_t arg0, u_register_t arg1,
				u_register_t arg2, u_register_t arg3)
{
	static console_t console;
	uintptr_t param_addr = (uintptr_t)arg0 & 0xffffffffU;

	config_l2_size();

	console_16550_register(UART0_BASE, 0U, UART_BAUDRATE, &console);
	console_set_scope(&console, CONSOLE_FLAG_BOOT | CONSOLE_FLAG_RUNTIME |
				    CONSOLE_FLAG_CRASH);

	NOTICE("MT6761 bl31_setup\n");

	SET_PARAM_HEAD(&bl32_ep_info, PARAM_EP, VERSION_1, 0);
	SET_SECURITY_STATE(bl32_ep_info.h.attr, SECURE);
	bl32_ep_info.pc = 0U;

	if (param_addr != 0U) {
		param_header_t *head = (param_header_t *)param_addr;

		if ((head->type == PARAM_BL_PARAMS) ||
		    (head->type == PARAM_BL31)) {
			bl31_params_parse_helper(param_addr, &bl32_ep_info,
						 &bl33_ep_info);
		} else {
			/* Bootloader parameter handoff */
			const struct mtk_bl_param_t *pmtk =
				(const struct mtk_bl_param_t *)param_addr;

			SET_PARAM_HEAD(&bl33_ep_info, PARAM_EP, VERSION_1, 0);
			SET_SECURITY_STATE(bl33_ep_info.h.attr, NON_SECURE);
			bl33_ep_info.pc = (pmtk->bl33_start_addr != 0U) ?
				(uintptr_t)(pmtk->bl33_start_addr & 0xffffffffU) :
				BL33_BASE;
			bl33_ep_info.spsr = SPSR_64(MODE_EL2, MODE_SP_ELX,
						    DISABLE_ALL_EXCEPTIONS);
			bl33_ep_info.args.arg0 = pmtk->bootarg_loc & 0xffffffffU;
			bl33_ep_info.args.arg1 = pmtk->bootarg_size & 0xffffffffU;
		}
	} else {
		SET_PARAM_HEAD(&bl33_ep_info, PARAM_EP, VERSION_1, 0);
		SET_SECURITY_STATE(bl33_ep_info.h.attr, NON_SECURE);
		bl33_ep_info.pc = BL33_BASE;
		bl33_ep_info.spsr = SPSR_64(MODE_EL2, MODE_SP_ELX,
					    DISABLE_ALL_EXCEPTIONS);
	}
}

void bl31_platform_setup(void)
{
	mt_cpuxgpt_init();
	mt_systimer_init();
	generic_delay_timer_init();

	mmio_write_32(MP0_RW_RSVD0, 0x00000001U);

	/* Enable mcusys EMI write FIFO */
	enable_emi_wfifo();

	/* Initialize the GIC driver, CPU and distributor interfaces */
	mt_gic_driver_init();
	mt_gic_init();

	/* spmc_init() must be executed after clear_all_on_mux() */
	clear_all_on_mux();
	spmc_init();
	spm_disable_cpu_auto_off(0, 0);
}

void bl31_plat_arch_setup(void)
{
	plat_mtk_cci_init();
	plat_mtk_cci_enable();
	enable_scu(read_mpidr());

	plat_configure_mmu_el3(BL31_START,
			       BL31_END - BL31_START,
			       BL_CODE_BASE,
			       BL_CODE_END,
			       BL_COHERENT_RAM_BASE,
			       BL_COHERENT_RAM_END);
}
