/*
 * Copyright (c) 2026, MediaTek Inc. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef PMIC_H
#define PMIC_H

#include <stdint.h>

/* MT6357 PMIC registers */
#define PMIC_RG_HWCID_ADDR		0x0008U
#define PMIC_TMA_KEY			0x03aeU
#define PMIC_TMA_KEY_VAL		0x9ca8U
#define PMIC_PWRHOLD			0x0a08U
#define PMIC_STRUP_CON12		0x0a2cU
#define PMIC_PSEQ_ELR8			0x0a3cU

#define PMIC_RG_SDN_DLY_ENB		(1U << 9)
#define PMIC_RG_SMART_RST_SDN_EN	(1U << 12)
#define PMIC_RG_SMART_RST_MODE		(1U << 13)

uint32_t pmic_get_hwcid(void);
void wk_pmic_enable_sdn_delay(void);
void pmic_power_off(void);

#endif /* PMIC_H */
