#include "stdafx.h"
#include "doctest.h"
#include "GameLogic/Combat/ServerReposition.h"
#include "Engine/Object/ZzzCharacter.h"

using GameLogic::Combat::KeepsActionOnReposition;
using GameLogic::Combat::KeepsAttackingDuringSlide;

namespace
{
void SetUp(CHARACTER& c, int type, int action)
{
    c.Object.Type = type;
    c.Object.CurrentAction = static_cast<unsigned short>(action);
    c.Dead = 0;
}
} // namespace

TEST_CASE("A knockback keeps a player's attack swing [combat][reposition]")
{
    CHARACTER c;
    SetUp(c, MODEL_PLAYER, PLAYER_ATTACK_FIST);
    CHECK(KeepsActionOnReposition(&c, false));
}

TEST_CASE("A knockback keeps a skill cast outside the classic attack range [combat][reposition]")
{
    CHARACTER summoner;
    SetUp(summoner, MODEL_PLAYER, PLAYER_SKILL_SUMMON);
    CHECK(KeepsActionOnReposition(&summoner, false));
    CHARACTER evilSpirit;
    SetUp(evilSpirit, MODEL_PLAYER, PLAYER_SKILL_HELL);
    CHECK(KeepsActionOnReposition(&evilSpirit, false));
}

TEST_CASE("A knockback stops a walk, a stand, a sit and a dead character [combat][reposition]")
{
    CHARACTER walking;
    SetUp(walking, MODEL_PLAYER, PLAYER_ATTACK_FIST);
    CHECK_FALSE(KeepsActionOnReposition(&walking, true));

    CHARACTER standing;
    SetUp(standing, MODEL_PLAYER, PLAYER_STOP_MALE);
    CHECK_FALSE(KeepsActionOnReposition(&standing, false));

    CHARACTER sitting;
    SetUp(sitting, MODEL_PLAYER, PLAYER_SIT1);
    CHECK_FALSE(KeepsActionOnReposition(&sitting, false));

    CHARACTER dead;
    SetUp(dead, MODEL_PLAYER, PLAYER_ATTACK_FIST);
    dead.Dead = 1;
    CHECK_FALSE(KeepsActionOnReposition(&dead, false));
}

TEST_CASE("A pushed monster keeps its attack but not its idle pose [combat][reposition]")
{
    CHARACTER attacking;
    SetUp(attacking, MODEL_PLAYER + 1, MONSTER01_ATTACK1);
    CHECK(KeepsActionOnReposition(&attacking, false));
    CHARACTER idle;
    SetUp(idle, MODEL_PLAYER + 1, MONSTER01_STOP1);
    CHECK_FALSE(KeepsActionOnReposition(&idle, false));
}

TEST_CASE("The hero keeps attacking through a slide with a target or a held skill [combat][reposition]")
{
    CHECK(KeepsAttackingDuringSlide(true, false));
    CHECK(KeepsAttackingDuringSlide(false, true));
    CHECK(KeepsAttackingDuringSlide(true, true));
    CHECK_FALSE(KeepsAttackingDuringSlide(false, false));
}

using GameLogic::Combat::ChainDriveDashLanding;
using GameLogic::Combat::RepositionSlideSpeed;

namespace
{
const auto anyTile = [](int, int) { return true; };
} // namespace

TEST_CASE("Chain Drive lands in front of its target, on the fighter's side [combat][reposition]")
{
    CHECK(ChainDriveDashLanding(100, 100, 104, 100, anyTile) == std::make_pair(103, 100));
    CHECK(ChainDriveDashLanding(100, 100, 103, 103, anyTile) == std::make_pair(102, 102));
    CHECK(ChainDriveDashLanding(100, 100, 100, 96, anyTile) == std::make_pair(100, 97));
    // The recorded case: from (208,204) to a monster at (205,207) lands on (206,206).
    CHECK(ChainDriveDashLanding(208, 204, 205, 207, anyTile) == std::make_pair(206, 206));
}

TEST_CASE("Chain Drive doesn't dash next to its target [combat][reposition]")
{
    CHECK_FALSE(ChainDriveDashLanding(100, 100, 101, 101, anyTile).has_value());
    CHECK_FALSE(ChainDriveDashLanding(100, 100, 100, 100, anyTile).has_value());
}

TEST_CASE("Chain Drive takes the next nearest tile like the server when the front one is blocked [combat][reposition]")
{
    const auto notFront = [](int x, int y) { return !(x == 103 && y == 100); };
    CHECK(ChainDriveDashLanding(100, 100, 104, 100, notFront) == std::make_pair(103, 99));
    CHECK_FALSE(ChainDriveDashLanding(100, 100, 104, 100, [](int, int) { return false; }).has_value());
}

TEST_CASE("Chain Drive stays inside the map [combat][reposition]")
{
    CHECK(ChainDriveDashLanding(3, 0, 0, 0, anyTile) == std::make_pair(1, 0));
    CHECK(ChainDriveDashLanding(252, 255, 255, 255, anyTile) == std::make_pair(254, 255));
}

TEST_CASE("A Chain Drive dash slides faster than a knockback [combat][reposition]")
{
    CHECK(RepositionSlideSpeed(PLAYER_SKILL_GIANTSWING) > RepositionSlideSpeed(PLAYER_ATTACK_FIST));
    CHECK(RepositionSlideSpeed(PLAYER_ATTACK_FIST) == doctest::Approx(0.2f));
}
