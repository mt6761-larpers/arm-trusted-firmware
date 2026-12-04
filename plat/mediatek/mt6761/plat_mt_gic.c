/*
 * Copyright (c) 2026, MediaTek Inc. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <arch_helpers.h>
#include <common/bl_common.h>
#include <common/debug.h>
#include <drivers/arm/gicv3.h>
#include <lib/mmio.h>
#include <mt_gic_v3.h>
#include <plat/common/platform.h>
#include <platform_def.h>

#include "../drivers/arm/gic/v3/gicv3_private.h"

static uintptr_t rdistif_base_addrs[PLATFORM_CORE_COUNT];
static uint32_t rdist_has_saved[PLATFORM_CORE_COUNT];

static gicv3_dist_ctx_t dist_ctx;
static gicv3_redist_ctx_t rdist_ctx[PLATFORM_CORE_COUNT];

static unsigned int mt_mpidr_to_core_pos(u_register_t mpidr)
{
	return (unsigned int)plat_core_pos_by_mpidr(mpidr);
}

static const gicv3_driver_data_t mt_gicv3_data = {
	.gicd_base = MT_GIC_BASE,
	.gicr_base = MT_GIC_RDIST_BASE,
	.rdistif_num = PLATFORM_CORE_COUNT,
	.rdistif_base_addrs = rdistif_base_addrs,
	.mpidr_to_core_pos = mt_mpidr_to_core_pos,
};

void clear_sec_pol_ctl_en(void)
{
	unsigned int i;

	/*
	 * Clear security polarity control enable to allow Non-Secure world
	 * (Linux) to configure interrupt polarity in SYSIRQ.
	 */
	for (i = 0U; i < NR_INT_POL_CTL; i++) {
		mmio_write_32(SEC_POL_CTL_EN0 + (i * 4U), 0U);
	}
	dsb();
}

void mt_gic_driver_init(void)
{
	gicv3_driver_init(&mt_gicv3_data);
}

void mt_gic_cpuif_enable(void)
{
	gicv3_cpuif_enable(plat_my_core_pos());
}

void mt_gic_cpuif_disable(void)
{
	gicv3_cpuif_disable(plat_my_core_pos());
}

void mt_gic_rdistif_init(void)
{
	unsigned int proc_num;
	unsigned int index;
	uintptr_t gicr_base;

	proc_num = plat_my_core_pos();
	gicr_base = gicv3_driver_data->rdistif_base_addrs[proc_num];

	/* Set all SGI/PPI as non-secure GROUP1 by default */
	mmio_write_32(gicr_base + GICR_IGROUPR0, ~0U);
	mmio_write_32(gicr_base + GICR_IGRPMODR0, 0x0U);

	/* Setup default PPI/SGI priorities */
	for (index = 0U; index < TOTAL_PCPU_INTR_NUM; index += 4U) {
		gicr_write_ipriorityr(gicr_base, index,
				      GICD_IPRIORITYR_DEF_VAL);
	}
}

void mt_gic_distif_save(void)
{
	gicv3_distif_save(&dist_ctx);
}

void mt_gic_distif_restore(void)
{
	gicv3_distif_init_restore(&dist_ctx);
}

void mt_gic_rdistif_save(void)
{
	unsigned int i, proc_num;
	uintptr_t gicr_base;
	gicv3_redist_ctx_t *ctx;

	proc_num = plat_my_core_pos();
	gicr_base = gicv3_driver_data->rdistif_base_addrs[proc_num];
	ctx = &rdist_ctx[proc_num];

	gicr_wait_for_pending_write(gicr_base);

	ctx->gicr_ctlr = mmio_read_32(gicr_base + GICR_CTLR);
	ctx->gicr_igroupr[0] = mmio_read_32(gicr_base + GICR_IGROUPR0);
	ctx->gicr_isenabler[0] = mmio_read_32(gicr_base + GICR_ISENABLER0);
	ctx->gicr_icfgr[0] = mmio_read_32(gicr_base + GICR_ICFGR0);
	ctx->gicr_icfgr[1] = mmio_read_32(gicr_base + GICR_ICFGR1);
	ctx->gicr_igrpmodr[0] = mmio_read_32(gicr_base + GICR_IGRPMODR0);
	ctx->gicr_ispendr[0] = mmio_read_32(gicr_base + GICR_ISPENDR0);
	ctx->gicr_isactiver[0] = mmio_read_32(gicr_base + GICR_ISACTIVER0);
	ctx->gicr_nsacr = mmio_read_32(gicr_base + GICR_NSACR);

	for (i = 0U; i < GICR_NUM_REGS(IPRIORITYR); ++i) {
		ctx->gicr_ipriorityr[i] = gicr_ipriorityr_read(gicr_base, i);
	}

	rdist_has_saved[proc_num] = 1U;
}

void mt_gic_rdistif_restore(void)
{
	unsigned int i, proc_num;
	uintptr_t gicr_base;
	const gicv3_redist_ctx_t *ctx;

	proc_num = plat_my_core_pos();
	if (rdist_has_saved[proc_num] == 1U) {
		gicr_base = gicv3_driver_data->rdistif_base_addrs[proc_num];
		ctx = &rdist_ctx[proc_num];

		mmio_write_32(gicr_base + GICR_IGROUPR0, ctx->gicr_igroupr[0]);
		mmio_write_32(gicr_base + GICR_IGRPMODR0,
			      ctx->gicr_igrpmodr[0]);
		mmio_write_32(gicr_base + GICR_NSACR, ctx->gicr_nsacr);
		mmio_write_32(gicr_base + GICR_ICFGR0, ctx->gicr_icfgr[0]);
		mmio_write_32(gicr_base + GICR_ICFGR1, ctx->gicr_icfgr[1]);

		for (i = 0U; i < GICR_NUM_REGS(IPRIORITYR); ++i) {
			gicr_ipriorityr_write(gicr_base, i,
					      ctx->gicr_ipriorityr[i]);
		}

		mmio_write_32(gicr_base + GICR_ISPENDR0, ctx->gicr_ispendr[0]);
		mmio_write_32(gicr_base + GICR_ISACTIVER0,
			      ctx->gicr_isactiver[0]);
		mmio_write_32(gicr_base + GICR_ISENABLER0,
			      ctx->gicr_isenabler[0]);
		mmio_write_32(gicr_base + GICR_CTLR, ctx->gicr_ctlr);

		gicr_wait_for_pending_write(gicr_base);
	}
}

void mt_gic_init(void)
{
	gicv3_distif_init();
	gicv3_cpuif_enable(plat_my_core_pos());
	mt_gic_rdistif_init();

	clear_sec_pol_ctl_en();
}
