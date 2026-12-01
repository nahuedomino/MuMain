#include "stdafx.h"
#include "doctest.h"

#include "GameLogic/Combat/HeroAggressors.h"

#include <algorithm>
#include <chrono>

using GameLogic::Combat::HeroAggressors;
using namespace std::chrono_literals;

TEST_CASE("An aim at the hero counts as an attack only when the hero is hit soon after [combat][counterattack]")
{
    HeroAggressors aggressors;
    const auto start = HeroAggressors::Clock::time_point{} + 1h;

    // A buff or a missed aim: no hit, no attacker.
    aggressors.NoteAim(10, start);
    CHECK_FALSE(aggressors.IsAggressor(10, start + 1s));

    // A hit within 1.5 s confirms it; a later hit doesn't confirm an old aim.
    aggressors.NoteAim(11, start + 10s);
    aggressors.NoteHeroDamaged(start + 10s + 1500ms);
    CHECK(aggressors.IsAggressor(11, start + 11s + 500ms));
    CHECK_FALSE(aggressors.IsAggressor(10, start + 11s + 500ms));

    // Attackers last a minute after their last confirmed attack, then are forgotten.
    CHECK(aggressors.IsAggressor(11, start + 10s + 1500ms + 60s));
    CHECK_FALSE(aggressors.IsAggressor(11, start + 10s + 1501ms + 60s));
    const auto keys = aggressors.Aggressors(start + 20s);
    CHECK(std::find(keys.begin(), keys.end(), 11) != keys.end());
    CHECK(keys.size() == 1);
}

TEST_CASE("Only an active MU Helper with PvP Counterattack lifts the Ctrl rule, and death or a new world forgets "
          "[combat][counterattack]")
{
    HeroAggressors aggressors;
    const auto now = HeroAggressors::Clock::time_point{} + 1h;
    aggressors.NoteAim(20, now);
    aggressors.NoteHeroDamaged(now);

    CHECK_FALSE(aggressors.MayCounterattack(20, now));
    aggressors.SetCounterattacking(true);
    CHECK(aggressors.MayCounterattack(20, now));
    CHECK_FALSE(aggressors.MayCounterattack(21, now));

    aggressors.Forget(20);
    CHECK_FALSE(aggressors.MayCounterattack(20, now));

    aggressors.NoteAim(22, now);
    aggressors.NoteHeroDamaged(now);
    aggressors.Clear();
    CHECK_FALSE(aggressors.IsAggressor(22, now));
}
