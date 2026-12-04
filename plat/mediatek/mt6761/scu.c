/*
 * Copyright (c) 2026, MediaTek Inc. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <arch.h>
#include <common/debug.h>
#include <lib/mmio.h>
#include <mcucfg.h>
#include <plat_private.h>

void disable_scu(u_register_t mpidr)
{
	if ((mpidr & MPIDR_CLUSTER_MASK) != 0U) {
		ERROR("%s: invalid cluster mpidr 0x%lx\n", __func__, mpidr);
		panic();
	}

	mmio_setbits_32(MP0_AXI_CONFIG, MPx_AXI_CONFIG_ACINACTM);
}

void enable_scu(u_register_t mpidr)
{
	if ((mpidr & MPIDR_CLUSTER_MASK) != 0U) {
		ERROR("%s: invalid cluster mpidr 0x%lx\n", __func__, mpidr);
		panic();
	}

	mmio_clrbits_32(MP0_AXI_CONFIG, MPx_AXI_CONFIG_ACINACTM);
}
