#pragma once

#include "Data/GameData/SkillData/SkillStructs.h"

// MU Volta: the skill costs and cooldowns our server changed (mu-volta-client server-sql), over the values of
// Data/Local/Skill.bmd, so the skill tooltip shows what the server charges and the client waits what the server waits.
// Skill.bmd is encrypted; changing it in code keeps it the upstream file.
//   - Chaotic Diseier (238): 25 AG instead of 15, 0.5 s between casts (chaotic-diseier-pvp.sql, OpenMU SkillCooldowns).
//   - Dragon Roar (264): 15 AG instead of 30, 40 mana instead of 50 (rf-balance.sql).
namespace GameLogic::Skills
{
// Applies the overrides to the loaded skill data (`count` skills, by number).
void ApplyMuVoltaSkillOverrides(SKILL_ATTRIBUTE* skills, int count);
} // namespace GameLogic::Skills
