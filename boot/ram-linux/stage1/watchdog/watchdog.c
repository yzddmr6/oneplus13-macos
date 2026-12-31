// SPDX-License-Identifier: GPL-2.0-only
/*
 * Start the hypervisor's watchdog and leave it running, so that a hang in either kernel ends in a reset. The second kernel's
 * driver (drivers/watchdog/gunyah_wdt.c, where these calls come from) stops it when it probes.
 *
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 */
#include <linux/arm-smccc.h>
#include <linux/module.h>
#include <linux/uuid.h>

#define WDT_CALL(id)	ARM_SMCCC_CALL_VAL(ARM_SMCCC_FAST_CALL, ARM_SMCCC_SMC_32, ARM_SMCCC_OWNER_VENDOR_HYP, id)
#define WDT_CONTROL	WDT_CALL(0x0005)
#define WDT_SET_TIME	WDT_CALL(0x0008)
#define WDT_LONGEST	32000	/* ms */

static int __init watchdog_start(void)
{
	static const uuid_t gunyah = UUID_INIT(0xc1d58fcd, 0xa453, 0x5fdb, 0x92, 0x65, 0xce, 0x36, 0x67, 0x3d, 0x5f, 0x14);
	struct arm_smccc_res res;

	if (!arm_smccc_hypervisor_has_uuid(&gunyah))
		return -ENODEV;
	arm_smccc_1_1_smc(WDT_SET_TIME, WDT_LONGEST, WDT_LONGEST, &res);
	if (!res.a0)
		arm_smccc_1_1_smc(WDT_CONTROL, BIT(1) | BIT(0), 0, &res);
	pr_info("watchdog: %ld\n", (long)res.a0);
	return 0;
}
module_init(watchdog_start);

MODULE_DESCRIPTION("Gunyah watchdog, started once");
MODULE_LICENSE("GPL");
