/*
 * Copyright (c) 2026, MediaTek Inc. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <lib/mmio.h>
#include <mcucfg.h>
#include <plat_private.h>
#include <platform_def.h>

/* CPUXGPT register indices and control bits */
#define INDEX_CTL_REG		0x000U
#define EN_CPUXGPT		BIT(0)
#define CLK_DIV2		(0x2U << 8)
#define CLK_DIV_MASK		(~(0x7U << 8))

/* SYSTIMER control register */
#define CNTCR_REG		(SYSTIMER_BASE + 0x0)
#define COMP_15_EN		BIT(10)
#define COMP_20_EN		BIT(11)
#define COMP_25_EN		BIT(12)

static uint32_t read_cpuxgpt(uint32_t reg_index)
{
	mmio_write_32(CPUXGPT_INDEX_BASE, reg_index);
	return mmio_read_32(CPUXGPT_CTL_BASE);
}

static void write_cpuxgpt(uint32_t reg_index, uint32_t value)
{
	mmio_write_32(CPUXGPT_INDEX_BASE, reg_index);
	mmio_write_32(CPUXGPT_CTL_BASE, value);
}

void mt_cpuxgpt_init(void)
{
	uint32_t tmp;

	/* Set CPUXGPT clock divider to /2 (26 MHz -> 13 MHz) */
	tmp = read_cpuxgpt(INDEX_CTL_REG);
	tmp &= CLK_DIV_MASK;
	tmp |= CLK_DIV2;
	write_cpuxgpt(INDEX_CTL_REG, tmp);

	/* Enable CPUXGPT free-running counter */
	tmp = read_cpuxgpt(INDEX_CTL_REG);
	tmp |= EN_CPUXGPT;
	write_cpuxgpt(INDEX_CTL_REG, tmp);
}

void mt_systimer_init(void)
{
	uint32_t reg;

	/* Systimer is default on, so we only enable systimer compensation */
	reg = mmio_read_32(CNTCR_REG);
	reg |= (COMP_20_EN | COMP_25_EN);
	reg &= ~COMP_15_EN;
	mmio_write_32(CNTCR_REG, reg);
}
