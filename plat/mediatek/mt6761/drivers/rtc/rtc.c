/*
 * Copyright (c) 2026, MediaTek Inc. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <stdbool.h>

#include <common/debug.h>
#include <drivers/delay_timer.h>
#include <rtc.h>

static void rtc_config_interface(uint32_t addr, uint16_t data,
				 uint16_t mask, uint16_t shift)
{
	uint16_t pmic_reg;

	pmic_reg = RTC_Read(addr);
	pmic_reg &= ~(mask << shift);
	pmic_reg |= (data << shift);
	RTC_Write(addr, pmic_reg);
}

static void rtc_disable_2sec_reboot(void)
{
	uint16_t reboot;

	reboot = (RTC_Read(RTC_AL_SEC) & ~RTC_BBPU_2SEC_EN) &
		 ~RTC_BBPU_AUTO_PDN_SEL;
	RTC_Write(RTC_AL_SEC, reboot);
	RTC_Write_Trigger();
}

static void rtc_xosc_write(uint16_t val, bool reload)
{
	uint16_t bbpu;

	RTC_Write(RTC_OSC32CON, RTC_OSC32CON_UNLOCK1);
	rtc_busy_wait();
	RTC_Write(RTC_OSC32CON, RTC_OSC32CON_UNLOCK2);
	rtc_busy_wait();

	RTC_Write(RTC_OSC32CON, val);
	rtc_busy_wait();

	if (reload) {
		bbpu = RTC_Read(RTC_BBPU) | RTC_BBPU_KEY | RTC_BBPU_RELOAD;
		RTC_Write(RTC_BBPU, bbpu);
		RTC_Write_Trigger();
	}
}

static void rtc_enable_k_eosc(void)
{
	uint16_t osc32;

	/* Turn on EOSC calibration mode clock */
	rtc_config_interface(PMIC_RG_TOP_CON, 1U,
			     PMIC_RG_SRCLKEN_IN0_HW_MODE_MASK,
			     PMIC_RG_SRCLKEN_IN0_HW_MODE_SHIFT);
	rtc_config_interface(PMIC_RG_TOP_CON, 1U,
			     PMIC_RG_SRCLKEN_IN1_HW_MODE_MASK,
			     PMIC_RG_SRCLKEN_IN1_HW_MODE_SHIFT);
	rtc_config_interface(PMIC_RG_SCK_TOP_CKPDN_CON0, 0U,
			     PMIC_RG_RTC_EOSC32_CK_PDN_MASK,
			     PMIC_RG_RTC_EOSC32_CK_PDN_SHIFT);

	/* Default 8s EOSC calibration period */
	rtc_config_interface(PMIC_RG_EOSC_CALI_CON0, 0x6U,
			     PMIC_RG_EOSC_CALI_TD_MASK,
			     PMIC_RG_EOSC_CALI_TD_SHIFT);

	/*
	 * Switch DCXO from 32k-less mode to RTC mode, otherwise EOSC
	 * calibration will fail.
	 */
	rtc_config_interface(PMIC_RG_DCXO_CW02, 0U,
			     PMIC_RG_XO_EN32K_MAN_MASK,
			     PMIC_RG_XO_EN32K_MAN_SHIFT);

	RTC_Write(RTC_BBPU,
		  RTC_Read(RTC_BBPU) | RTC_BBPU_KEY | RTC_BBPU_RELOAD);
	RTC_Write_Trigger();

	/* Enable K EOSC mode for normal power off */
	RTC_Write(RTC_AL_YEA, ((RTC_Read(RTC_AL_YEA) | RTC_K_EOSC_RSV_0) &
			       (~RTC_K_EOSC_RSV_1)) | RTC_K_EOSC_RSV_2);
	RTC_Write_Trigger();

	osc32 = RTC_Read(RTC_OSC32CON);
	rtc_xosc_write(osc32 | RTC_EMBCK_SRC_SEL, true);
}

static void rtc_spar_alarm_clear_wait(void)
{
	uint32_t retry = 500U;

	while ((RTC_Read(RTC_BBPU) & RTC_BBPU_CLR) != 0U) {
		if (retry == 0U) {
			ERROR("[RTC] spar/alarm clear time out (BBPU=0x%x)\n",
			      RTC_Read(RTC_BBPU));
			break;
		}
		mdelay(1);
		retry--;
	}
}

void rtc_power_off_sequence(void)
{
	uint16_t bbpu, con;

	if (!Writeif_unlock()) {
		ERROR("[RTC] Writeif_unlock() failed\n");
	}

	rtc_disable_2sec_reboot();
	rtc_enable_k_eosc();

	/* Disable 32K export if there are no RTC_GPIO users */
	if ((RTC_Read(RTC_PDN1) & RTC_GPIO_USER_MASK) == 0U) {
		con = RTC_Read(RTC_CON) | RTC_CON_F32KOB;
		RTC_Write(RTC_CON, con);
		RTC_Write_Trigger();
	}

	/* Clear LPSD / alarm / SPAR and pull PWRBB low */
	bbpu = RTC_BBPU_KEY | RTC_BBPU_CLR | RTC_BBPU_PWREN;
	if (Writeif_unlock()) {
		RTC_Write(RTC_BBPU, bbpu);
		RTC_Write(RTC_AL_MASK, RTC_AL_MASK_DOW);
		RTC_Write_Trigger();
		rtc_spar_alarm_clear_wait();

		bbpu = RTC_Read(RTC_BBPU) | RTC_BBPU_KEY | RTC_BBPU_RELOAD;
		RTC_Write(RTC_BBPU, bbpu);
		RTC_Write_Trigger();
	}
}
