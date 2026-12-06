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

TEST_CASE("pvp mode chat command: /pvp switches, /pvp on and /pvp off set it")
{
    using Pvp::Command;
    CHECK(Pvp::ParseCommand(L"/pvp") == Command::Toggle);
    CHECK(Pvp::ParseCommand(L" /PvP ") == Command::Toggle);
    CHECK(Pvp::ParseCommand(L"/pvp on") == Command::On);
    CHECK(Pvp::ParseCommand(L"/PVP  ON ") == Command::On);
    CHECK(Pvp::ParseCommand(L"/pvp off") == Command::Off);
    CHECK_FALSE(Pvp::ParseCommand(L"/pvp maybe").has_value());
    CHECK_FALSE(Pvp::ParseCommand(L"/pvp onx").has_value());
    CHECK_FALSE(Pvp::ParseCommand(L"/pvpon").has_value());
    CHECK_FALSE(Pvp::ParseCommand(L"/pkmode").has_value());
    CHECK_FALSE(Pvp::ParseCommand(L"pvp").has_value());
    CHECK_FALSE(Pvp::ParseCommand(nullptr).has_value());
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
