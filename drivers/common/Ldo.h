// SPDX-License-Identifier: BSD-2-Clause-Patent
// This processor's vote for a PMIC 5 LDO, found by its name in the AOP's command database.
#pragma once
#include <CmdDbCopy.h>
#include <Sm8750RpmhVote.h>

struct Ldo {
  // Linux drivers/regulator/qcom-rpmh-regulator.c: PMIC5_LDO_MODE_LPM and _HPM.
  static constexpr uint32_t kLowPower = 5, kHighPower = 7;
  uint32_t address = 0;
  int result = -1;

  bool on(const char *name, uint32_t mv, uint32_t mode)
  {
    if (!address && !find(name)) return false;
    const sm8750_rpmh_cmd vote[] = {{address + 0x8, mode, 1}, {address + 0x0, mv, 1}, {address + 0x4, 1, 1}};
    result = sm8750_rpmh_write_batch(0, vote, 3);
    return !result;
  }

private:
  bool find(const char *name)
  {
    uint8_t *db = sm8750CmdDbCopy();
    Sm8750CmdDbEntry entry;
    const bool found = !sm8750_cmd_db_find(db, name, Sm8750CmdDbSlaveVrm, &entry);
    address = entry.addr;
    sm8750CmdDbFree(db);
    return found;
  }
};
