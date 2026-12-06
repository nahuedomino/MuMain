// Tests of MU Volta PvP mode: who it lets the hero attack without Ctrl, the chat command and the switch.

#include "stdafx.h"

#include "doctest.h"

#include "GameLogic/Combat/PvpMode.h"

namespace Pvp = GameLogic::Combat::PvpMode;

TEST_CASE("pvp mode attacks other players without ctrl")
{
    CHECK(Pvp::ForcesAttack(false, true, false, false, false));
    CHECK_FALSE(Pvp::ForcesAttack(false, false, false, false, false));
}

TEST_CASE("pvp mode keeps party members, guild mates and the hero safe")
{
    CHECK_FALSE(Pvp::ForcesAttack(false, true, false, true, false));
    CHECK_FALSE(Pvp::ForcesAttack(false, true, false, false, true));
    CHECK_FALSE(Pvp::ForcesAttack(false, true, true, false, false));
    CHECK_FALSE(Pvp::ForcesAttack(true, true, true, false, false));
}

TEST_CASE("ctrl still works as before, pvp mode or not")
{
    CHECK(Pvp::ForcesAttack(true, false, false, false, false));
    CHECK(Pvp::ForcesAttack(true, false, false, true, true)); // the original's own party/guild rules decide first
}

TEST_CASE("pvp mode chat command is /pvp or /pkmode in any case")
{
    CHECK(Pvp::IsCommand(L"/pvp"));
    CHECK(Pvp::IsCommand(L"/PvP"));
    CHECK(Pvp::IsCommand(L" /pkmode "));
    CHECK(Pvp::IsCommand(L"/PKMODE"));
    CHECK_FALSE(Pvp::IsCommand(L"/pvpx"));
    CHECK_FALSE(Pvp::IsCommand(L"/pk"));
    CHECK_FALSE(Pvp::IsCommand(L"pvp"));
    CHECK_FALSE(Pvp::IsCommand(nullptr));
}

TEST_CASE("pvp mode switches and can be reset")
{
    Pvp::Set(false);
    CHECK(Pvp::Toggle());
    CHECK(Pvp::IsOn());
    CHECK_FALSE(Pvp::Toggle());
    Pvp::Set(true);
    Pvp::Set(false);
    CHECK_FALSE(Pvp::IsOn());
}
