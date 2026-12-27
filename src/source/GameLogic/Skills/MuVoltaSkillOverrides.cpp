#include "stdafx.h"

#include "GameLogic/Skills/MuVoltaSkillOverrides.h"

#include "Core/Globals/_enum.h"

namespace GameLogic::Skills
{
namespace
{
struct SkillOverride
{
    int skill;
    int mana;         // -1: unchanged
    int abilityGauge; // -1: unchanged
    int delayMs;      // -1: unchanged
    int damage;       // -1: unchanged
    int level;        // -1: unchanged (minimum character level)
    int distance = -1; // -1: unchanged (range in tiles)
};

constexpr SkillOverride Overrides[] = {
    {AT_SKILL_CHAOTIC_DISEIER, -1, 35, -1, -1, 220},
    {AT_SKILL_DRAGON_ROAR, 40, -1, -1, -1, -1},
    {AT_SKILL_DARKSIDE, 35, -1, -1, -1, -1},     // mana 70 -> 35 (2026-12-07, dark-side-mana-35.sql)
    {AT_SKILL_DARKSIDE_STR, 42, -1, -1, -1, -1}, // mana 84 -> 42
    {AT_SKILL_ALICE_SLEEP, -1, 60, 10000, -1, -1},
    {AT_SKILL_ALICE_SLEEP_STR, -1, 60, 10000, -1, -1},
    {AT_SKILL_FIRE_SLASH, -1, -1, -1, 64, -1},
    {AT_SKILL_FIRE_SLASH_STR, -1, -1, -1, 64, -1},
    {AT_SKILL_ICE_ARROW, -1, 30, -1, -1, -1},
    {AT_SKILL_ICE_ARROW_STR, -1, 36, -1, -1, -1},
    {AT_SKILL_PENETRATION, -1, 3, -1, -1, -1},     // AG 9 -> 3 (2026-12-08, elf-penetration-multishot-ag.sql)
    {AT_SKILL_PENETRATION_STR, -1, 5, -1, -1, -1}, // AG 11 -> 5
    {AT_SKILL_MULTI_SHOT, -1, 5, -1, -1, 220},     // AG 7 -> 5
    // level 220 -> 1, every elf has it (infinity-arrow-elves-1225.sql, infinity-arrow-level-1-1228.sql); mana 50 -> 0,
    // only AG (infinity-arrow-no-mana-1227.sql)
    {AT_SKILL_INFINITY_ARROW, 0, -1, -1, -1, 1},
    {AT_SKILL_INFINITY_ARROW_STR, 0, -1, -1, -1, -1}, // mana 55 -> 0
    {AT_SKILL_FIREBURST, -1, -1, -1, -1, 60}, // level 74 -> 60, energy stays 79 (2026-12-25, fireburst-scroll-level-60-1225.sql)
    // The skills of the level 220 crystals and scrolls (Skill.bmd says 100 for some), as the server requires.
    {AT_SKILL_STRIKE_OF_DESTRUCTION, -1, -1, -1, -1, 220},
    {AT_SKILL_EXPANSION_OF_WIZARDRY, -1, -1, -1, -1, 220},
    {AT_SKILL_RECOVER, -1, -1, -1, -1, 220},
    {AT_SKILL_FLAME_STRIKE, -1, -1, -1, -1, 220, 4}, // range 4 since 2026-12-07 (server: 3)
    {AT_SKILL_GIGANTIC_STORM, -1, -1, -1, -1, 220},
};

// Skills whose energy requirement stays what the server checks although their level changed above: the client derives
// it from Skill.bmd's Energy and Level (SkillManager::GetSkillInformation_Energy).
struct EnergyOverride
{
    int skill;
    int energy;
};

constexpr EnergyOverride EnergyOverrides[] = {
    {AT_SKILL_FIREBURST, 79},
};
} // namespace

bool TryGetMuVoltaSkillEnergy(int skill, int* energy)
{
    for (const EnergyOverride& change : EnergyOverrides)
    {
        if (change.skill == skill)
        {
            if (energy != nullptr)
            {
                *energy = change.energy;
            }
            return true;
        }
    }
    return false;
}

void ApplyMuVoltaSkillOverrides(SKILL_ATTRIBUTE* skills, int count)
{
    if (skills == nullptr)
    {
        return;
    }
    for (const SkillOverride& change : Overrides)
    {
        if (change.skill < 0 || change.skill >= count)
        {
            continue;
        }
        SKILL_ATTRIBUTE& skill = skills[change.skill];
        if (change.mana >= 0)
        {
            skill.Mana = static_cast<WORD>(change.mana);
        }
        if (change.abilityGauge >= 0)
        {
            skill.AbilityGuage = static_cast<WORD>(change.abilityGauge);
        }
        if (change.delayMs >= 0)
        {
            skill.Delay = change.delayMs;
        }
        if (change.damage >= 0)
        {
            skill.Damage = static_cast<WORD>(change.damage);
        }
        if (change.level >= 0)
        {
            skill.Level = static_cast<WORD>(change.level);
        }
        if (change.distance >= 0)
        {
            skill.Distance = static_cast<BYTE>(change.distance);
        }
    }
}
} // namespace GameLogic::Skills
