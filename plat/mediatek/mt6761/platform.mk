#
# Copyright (c) 2026, MediaTek Inc. All rights reserved.
#
# SPDX-License-Identifier: BSD-3-Clause
#

MTK_PLAT		:= plat/mediatek
MTK_PLAT_SOC		:= ${MTK_PLAT}/${PLAT}

PLAT_INCLUDES		:= -I${MTK_PLAT_SOC}/include/			\
			   -I${MTK_PLAT}/common/			\
			   -I${MTK_PLAT}/common/include/		\
			   -I${MTK_PLAT}/drivers/pmic_wrap/		\
			   -I${MTK_PLAT}/include/			\
			   -I${MTK_PLAT_SOC}/drivers/pmic/		\
			   -I${MTK_PLAT_SOC}/drivers/rtc/		\
			   -I${MTK_PLAT_SOC}/drivers/spmc/

# Errata for Cortex-A53
ERRATA_A53_826319	:= 0
ERRATA_A53_836870	:= 1
ERRATA_A53_843419	:= 1
ERRATA_A53_855873	:= 1
ERRATA_A53_1530924	:= 1

PROGRAMMABLE_RESET_ADDRESS	:= 1
COLD_BOOT_SINGLE_CPU	:= 1
RESET_TO_BL31		:= 1

ENABLE_SVE_FOR_NS	:= 0

MACH_MT6761		:= 1
$(eval $(call add_define,MACH_MT6761))

PRELOADED_BL33_BASE	?= 0x48000000
$(eval $(call add_define,PRELOADED_BL33_BASE))

TZRAM_BASE		?= 0x47d80000
$(eval $(call add_define,TZRAM_BASE))

include drivers/arm/gic/v3/gicv3.mk
include lib/xlat_tables_v2/xlat_tables.mk

PLAT_BL_COMMON_SOURCES	:= ${GICV3_SOURCES}				\
			   ${XLAT_TABLES_LIB_SRCS}			\
			   plat/common/aarch64/crash_console_helpers.S	\
			   plat/common/plat_psci_common.c

BL31_SOURCES		+= common/desc_image_load.c			\
			   drivers/delay_timer/delay_timer.c		\
			   drivers/delay_timer/generic_delay_timer.c	\
			   drivers/ti/uart/aarch64/16550_console.S	\
			   lib/cpus/aarch64/cortex_a53.S		\
			   plat/common/plat_gicv3.c			\
			   ${MTK_PLAT}/common/mtk_plat_common.c		\
			   ${MTK_PLAT}/common/mtk_sip_svc.c		\
			   ${MTK_PLAT}/drivers/pmic_wrap/pmic_wrap_init.c \
			   ${MTK_PLAT}/drivers/rtc/rtc_common.c		\
			   ${MTK_PLAT_SOC}/aarch64/plat_helpers.S	\
			   ${MTK_PLAT_SOC}/aarch64/platform_common.c	\
			   ${MTK_PLAT_SOC}/bl31_plat_setup.c		\
			   ${MTK_PLAT_SOC}/drivers/pmic/pmic.c		\
			   ${MTK_PLAT_SOC}/drivers/rtc/rtc.c		\
			   ${MTK_PLAT_SOC}/drivers/spmc/mtspmc.c	\
			   ${MTK_PLAT_SOC}/drivers/timer/mt_timer.c	\
			   ${MTK_PLAT_SOC}/plat_mt_gic.c		\
			   ${MTK_PLAT_SOC}/plat_pm.c			\
			   ${MTK_PLAT_SOC}/plat_sip_calls.c		\
			   ${MTK_PLAT_SOC}/plat_topology.c		\
			   ${MTK_PLAT_SOC}/scu.c
