/*
 * Copyright (c) 2026, MediaTek Inc. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <arch_helpers.h>
#include <common/bl_common.h>
#include <common/debug.h>
#include <drivers/arm/cci.h>
#include <lib/mmio.h>
#include <lib/utils_def.h>
#include <lib/xlat_tables/xlat_tables_v2.h>
#include <plat_private.h>
#include <platform_def.h>

/* Table of device regions to map using the MMU */
const mmap_region_t plat_mmap[] = {
	MAP_REGION_FLAT(MTK_DEV_RNG0_BASE, MTK_DEV_RNG0_SIZE,
			MT_DEVICE | MT_RW | MT_SECURE),
	MAP_REGION_FLAT(MTK_DEV_RNG1_BASE, MTK_DEV_RNG1_SIZE,
			MT_DEVICE | MT_RW | MT_SECURE),
	MAP_REGION_FLAT(MTK_DEV_RNG2_BASE, MTK_DEV_RNG2_SIZE,
			MT_DEVICE | MT_RW | MT_SECURE),
	{ 0 }
};

void plat_configure_mmu_el3(uintptr_t total_base,
			    uintptr_t total_size,
			    uintptr_t ro_start,
			    uintptr_t ro_limit,
			    uintptr_t coh_start,
			    uintptr_t coh_limit)
{
	mmap_add_region(total_base, total_base, total_size,
			MT_RW_DATA | MT_SECURE);
	mmap_add_region(ro_start, ro_start, ro_limit - ro_start,
			MT_CODE | MT_SECURE);
#if USE_COHERENT_MEM
	mmap_add_region(coh_start, coh_start, coh_limit - coh_start,
			MT_DEVICE | MT_RW | MT_SECURE);
#endif
	mmap_add(plat_mmap);
	init_xlat_tables();
	enable_mmu_el3(0);
}

unsigned int plat_get_syscnt_freq2(void)
{
	return SYS_COUNTER_FREQ_IN_TICKS;
}

void plat_mtk_cci_init(void)
{
	/*
	 * MT6761 uses CCI-400, but doesn't expose an ARM PrimeCell
	 * CCI-400/500/550 peripheral ID expected by generic
	 * drivers/arm/cci/cci.c assertions.
	 */
}

void plat_mtk_cci_enable(void)
{
	uintptr_t snoop_ctrl = PLAT_MT_CCI_BASE +
		SLAVE_IFACE_OFFSET(PLAT_MT_CCI_CLUSTER0_SL_IFACE_IX) +
		SNOOP_CTRL_REG;

	dsb();
	mmio_write_32(snoop_ctrl, DVM_EN_BIT | SNOOP_EN_BIT);
	dsb();

	while ((mmio_read_32(PLAT_MT_CCI_BASE + STATUS_REG) &
		CHANGE_PENDING_BIT) != 0U) {
		;
	}
}

void plat_mtk_cci_disable(void)
{
	uintptr_t snoop_ctrl = PLAT_MT_CCI_BASE +
		SLAVE_IFACE_OFFSET(PLAT_MT_CCI_CLUSTER0_SL_IFACE_IX) +
		SNOOP_CTRL_REG;

	dsb();
	mmio_write_32(snoop_ctrl, 0U);
	dsb();

	while ((mmio_read_32(PLAT_MT_CCI_BASE + STATUS_REG) &
		CHANGE_PENDING_BIT) != 0U) {
		;
	}
}
