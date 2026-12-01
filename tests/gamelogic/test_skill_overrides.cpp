#include "stdafx.h"
#include "doctest.h"

#include "Core/Globals/_enum.h"
#include "GameLogic/Skills/MuVoltaSkillOverrides.h"

#include <vector>

// MU Volta's skill changes over Skill.bmd: the costs and the cooldown the server uses.
TEST_CASE("Chaotic Diseier, Dragon Roar and Sleep cost what the MU Volta server charges [skills]")
{
    std::vector<SKILL_ATTRIBUTE> skills(MAX_SKILLS);
    SKILL_ATTRIBUTE& diseier = skills[AT_SKILL_CHAOTIC_DISEIER];
    diseier.Mana = 50;
    diseier.AbilityGuage = 15;
    diseier.Delay = 0;
    SKILL_ATTRIBUTE& roar = skills[AT_SKILL_DRAGON_ROAR];
    roar.Mana = 50;
    roar.AbilityGuage = 30;
    roar.Delay = 0;
    SKILL_ATTRIBUTE& sleep = skills[AT_SKILL_ALICE_SLEEP];
    sleep.Mana = 20;
    sleep.AbilityGuage = 3;
    sleep.Delay = 0;
    SKILL_ATTRIBUTE& sleepStr = skills[AT_SKILL_ALICE_SLEEP_STR];
    sleepStr.Mana = 30;
    sleepStr.AbilityGuage = 7;
    sleepStr.Delay = 0;
    SKILL_ATTRIBUTE& other = skills[AT_SKILL_ALICE_WEAKNESS];
    other.Mana = 50;
    other.AbilityGuage = 15;
    other.Delay = 4000;

    GameLogic::Skills::ApplyMuVoltaSkillOverrides(skills.data(), MAX_SKILLS);

    CHECK(diseier.Mana == 50);
    CHECK(diseier.AbilityGuage == 25);
    CHECK(diseier.Delay == 500);
    CHECK(roar.Mana == 40);
    CHECK(roar.AbilityGuage == 15);
    CHECK(roar.Delay == 0);
    CHECK(sleep.Mana == 20);
    CHECK(sleep.AbilityGuage == 60);
    CHECK(sleep.Delay == 10000);
    CHECK(sleepStr.Mana == 30);
    CHECK(sleepStr.AbilityGuage == 60);
    CHECK(sleepStr.Delay == 10000);
    CHECK(other.Mana == 50);
    CHECK(other.AbilityGuage == 15);
    CHECK(other.Delay == 4000);

    // Fewer skills than an override's number, or none: nothing happens.
    GameLogic::Skills::ApplyMuVoltaSkillOverrides(skills.data(), 10);
    GameLogic::Skills::ApplyMuVoltaSkillOverrides(nullptr, MAX_SKILLS);
}
