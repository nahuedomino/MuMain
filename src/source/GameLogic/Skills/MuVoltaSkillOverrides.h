#pragma once

#include "Data/GameData/SkillData/SkillStructs.h"

// MU Volta: the skill costs, cooldowns and damage our server changed (mu-volta-client server-sql), over the values of
// Data/Local/Skill.bmd, so the skill tooltip shows what the server charges and the client waits what the server waits.
// Skill.bmd is encrypted; changing it in code keeps it the upstream file.
//   - Chaotic Diseier (238): 25 AG instead of 15 (chaotic-diseier-pvp.sql); it waits what Skill.bmd says again.
//   - Dragon Roar (264): 40 mana instead of 50 (rf-balance.sql); its 30 AG is Skill.bmd's again (dragon-roar-ag-30.sql).
//   - Sleep (219) and Sleep Strengthener (454): 60 AG, 10 s between casts (sleep-ag-cooldown.sql, OpenMU SkillCooldowns).
//   - Fire Slash (55) and its master skill (490): 64 damage instead of 80 (skill-balance-1201.sql).
//   - Infinity Arrow (77): level 100 instead of 220 (infinity-arrow-elves-1225.sql).
//   - Fire Burst (61): level 60 instead of 74, energy stays 79 (fireburst-scroll-level-60-1225.sql).
namespace GameLogic::Skills
{
// Applies the overrides to the loaded skill data (`count` skills, by number).
void ApplyMuVoltaSkillOverrides(SKILL_ATTRIBUTE* skills, int count);

// The fixed energy requirement of a skill whose level changed, if it has one.
bool TryGetMuVoltaSkillEnergy(int skill, int* energy);
} // namespace GameLogic::Skills
