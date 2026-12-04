/*
 * Copyright (c) 2026, MediaTek Inc. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef PLAT_PRIVATE_H
#define PLAT_PRIVATE_H

#include <stdint.h>

void plat_configure_mmu_el3(uintptr_t total_base,
			    uintptr_t total_size,
			    uintptr_t ro_start,
			    uintptr_t ro_limit,
			    uintptr_t coh_start,
			    uintptr_t coh_limit);

void plat_mtk_cci_init(void);
void plat_mtk_cci_enable(void);
void plat_mtk_cci_disable(void);

void enable_scu(u_register_t mpidr);
void disable_scu(u_register_t mpidr);

void enable_emi_wfifo(void);
void clear_all_on_mux(void);

void mt_cpuxgpt_init(void);
void mt_systimer_init(void);

#endif /* PLAT_PRIVATE_H */
