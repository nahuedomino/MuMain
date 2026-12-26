#include "stdafx.h"
#include "doctest.h"

#include "Core/Globals/_enum.h"
#include "GameLogic/Skills/MuVoltaSkillOverrides.h"

#include <vector>

// MU Volta's skill changes over Skill.bmd: the costs, cooldowns and damage the server uses.
TEST_CASE("Chaotic Diseier, Dragon Roar, Sleep, Fire Slash, Ice Arrow, Penetration and Multi-Shot match the MU Volta "
          "server [skills]")
{
    std::vector<SKILL_ATTRIBUTE> skills(MAX_SKILLS);
    SKILL_ATTRIBUTE& diseier = skills[AT_SKILL_CHAOTIC_DISEIER];
    diseier.Mana = 50;
    diseier.AbilityGuage = 15;
    diseier.Delay = 300;
    SKILL_ATTRIBUTE& roar = skills[AT_SKILL_DRAGON_ROAR];
    roar.Mana = 50;
    roar.AbilityGuage = 30;
    roar.Delay = 0;
    SKILL_ATTRIBUTE& darkSide = skills[AT_SKILL_DARKSIDE];
    darkSide.Mana = 70;
    darkSide.AbilityGuage = 0;
    SKILL_ATTRIBUTE& darkSideStr = skills[AT_SKILL_DARKSIDE_STR];
    darkSideStr.Mana = 84;
    SKILL_ATTRIBUTE& sleep = skills[AT_SKILL_ALICE_SLEEP];
    sleep.Mana = 20;
    sleep.AbilityGuage = 3;
    sleep.Delay = 0;
    SKILL_ATTRIBUTE& sleepStr = skills[AT_SKILL_ALICE_SLEEP_STR];
    sleepStr.Mana = 30;
    sleepStr.AbilityGuage = 7;
    sleepStr.Delay = 0;
    SKILL_ATTRIBUTE& fireSlash = skills[AT_SKILL_FIRE_SLASH];
    fireSlash.Damage = 80;
    fireSlash.AbilityGuage = 15;
    SKILL_ATTRIBUTE& fireSlashStr = skills[AT_SKILL_FIRE_SLASH_STR];
    fireSlashStr.Damage = 80;
    SKILL_ATTRIBUTE& iceArrow = skills[AT_SKILL_ICE_ARROW];
    iceArrow.Mana = 10;
    iceArrow.AbilityGuage = 12;
    SKILL_ATTRIBUTE& iceArrowStr = skills[AT_SKILL_ICE_ARROW_STR];
    iceArrowStr.Mana = 15;
    iceArrowStr.AbilityGuage = 18;
    SKILL_ATTRIBUTE& penetration = skills[AT_SKILL_PENETRATION];
    penetration.Mana = 7;
    penetration.AbilityGuage = 9;
    SKILL_ATTRIBUTE& penetrationStr = skills[AT_SKILL_PENETRATION_STR];
    penetrationStr.Mana = 10;
    penetrationStr.AbilityGuage = 11;
    SKILL_ATTRIBUTE& multiShot = skills[AT_SKILL_MULTI_SHOT];
    multiShot.Level = 100;
    multiShot.AbilityGuage = 7;
    SKILL_ATTRIBUTE& other = skills[AT_SKILL_ALICE_WEAKNESS];
    other.Level = 80;
    other.Damage = 120;
    other.Mana = 50;
    other.AbilityGuage = 15;
    other.Delay = 4000;

    GameLogic::Skills::ApplyMuVoltaSkillOverrides(skills.data(), MAX_SKILLS);

    CHECK(diseier.Mana == 50);
    CHECK(diseier.AbilityGuage == 35);
    CHECK(diseier.Delay == 300);
    CHECK(roar.Mana == 40);
    CHECK(roar.AbilityGuage == 30);
    CHECK(roar.Delay == 0);
    CHECK(darkSide.Mana == 35);
    CHECK(darkSide.AbilityGuage == 0);
    CHECK(darkSideStr.Mana == 42);
    CHECK(sleep.Mana == 20);
    CHECK(sleep.AbilityGuage == 60);
    CHECK(sleep.Delay == 10000);
    CHECK(sleepStr.Mana == 30);
    CHECK(sleepStr.AbilityGuage == 60);
    CHECK(sleepStr.Delay == 10000);
    CHECK(fireSlash.Damage == 64);
    CHECK(fireSlash.AbilityGuage == 15);
    CHECK(fireSlashStr.Damage == 64);
    CHECK(iceArrow.Mana == 10);
    CHECK(iceArrow.AbilityGuage == 30);
    CHECK(iceArrowStr.Mana == 15);
    CHECK(iceArrowStr.AbilityGuage == 36);
    CHECK(multiShot.Level == 220);
    CHECK(multiShot.AbilityGuage == 5);
    CHECK(penetration.Mana == 7);
    CHECK(penetration.AbilityGuage == 3);
    CHECK(penetrationStr.Mana == 10);
    CHECK(penetrationStr.AbilityGuage == 5);
    CHECK(other.Level == 80);
    CHECK(other.Damage == 120);
    CHECK(other.Mana == 50);
    CHECK(other.AbilityGuage == 15);
    CHECK(other.Delay == 4000);

    // Fewer skills than an override's number, or none: nothing happens.
    GameLogic::Skills::ApplyMuVoltaSkillOverrides(skills.data(), 10);
    GameLogic::Skills::ApplyMuVoltaSkillOverrides(nullptr, MAX_SKILLS);
}

TEST_CASE("The skills of the level 220 crystals and scrolls need level 220 [skills]")
{
    std::vector<SKILL_ATTRIBUTE> skills(MAX_SKILLS);
    const int numbers[] = {AT_SKILL_STRIKE_OF_DESTRUCTION, AT_SKILL_EXPANSION_OF_WIZARDRY, AT_SKILL_RECOVER,
                           AT_SKILL_MULTI_SHOT,            AT_SKILL_FLAME_STRIKE,         AT_SKILL_GIGANTIC_STORM,
                           AT_SKILL_CHAOTIC_DISEIER};
    for (const int number : numbers)
    {
        skills[number].Level = 100;
    }
    skills[AT_SKILL_LIGHTNING_SHOCK].Level = 93;

    GameLogic::Skills::ApplyMuVoltaSkillOverrides(skills.data(), MAX_SKILLS);

    for (const int number : numbers)
    {
        CAPTURE(number);
        CHECK(skills[number].Level == 220);
    }
    CHECK(skills[AT_SKILL_LIGHTNING_SHOCK].Level == 93);
}

TEST_CASE("Flame Strike reaches 4 tiles, other skills keep their range [skills]")
{
    std::vector<SKILL_ATTRIBUTE> skills(MAX_SKILLS);
    skills[AT_SKILL_FLAME_STRIKE].Distance = 3;
    skills[AT_SKILL_FIRE_SLASH].Distance = 3;

    GameLogic::Skills::ApplyMuVoltaSkillOverrides(skills.data(), MAX_SKILLS);

    CHECK(skills[AT_SKILL_FLAME_STRIKE].Distance == 4);
    CHECK(skills[AT_SKILL_FIRE_SLASH].Distance == 3);
}

TEST_CASE("Infinity Arrow needs level 100 and costs only AG [skills]")
{
    std::vector<SKILL_ATTRIBUTE> skills(MAX_SKILLS);
    skills[AT_SKILL_INFINITY_ARROW].Level = 220;
    skills[AT_SKILL_INFINITY_ARROW].Mana = 50;
    skills[AT_SKILL_INFINITY_ARROW].AbilityGuage = 10;
    skills[AT_SKILL_INFINITY_ARROW_STR].Mana = 55;
    skills[AT_SKILL_INFINITY_ARROW_STR].AbilityGuage = 11;

    GameLogic::Skills::ApplyMuVoltaSkillOverrides(skills.data(), MAX_SKILLS);

    CHECK(skills[AT_SKILL_INFINITY_ARROW].Level == 100);
    CHECK(skills[AT_SKILL_INFINITY_ARROW].Mana == 0);
    CHECK(skills[AT_SKILL_INFINITY_ARROW].AbilityGuage == 10);
    CHECK(skills[AT_SKILL_INFINITY_ARROW_STR].Mana == 0);
    CHECK(skills[AT_SKILL_INFINITY_ARROW_STR].AbilityGuage == 11);
}

TEST_CASE("Fire Burst needs level 60 and keeps the server's 79 energy [skills]")
{
    std::vector<SKILL_ATTRIBUTE> skills(MAX_SKILLS);
    skills[AT_SKILL_FIREBURST].Level = 74;
    skills[AT_SKILL_FIREBURST].Energy = 20;

    GameLogic::Skills::ApplyMuVoltaSkillOverrides(skills.data(), MAX_SKILLS);

    CHECK(skills[AT_SKILL_FIREBURST].Level == 60);
    int energy = 0;
    CHECK(GameLogic::Skills::TryGetMuVoltaSkillEnergy(AT_SKILL_FIREBURST, &energy));
    CHECK(energy == 79);
    CHECK_FALSE(GameLogic::Skills::TryGetMuVoltaSkillEnergy(AT_SKILL_INFINITY_ARROW, &energy));
    CHECK(energy == 79);
}
