#include "stdafx.h"
#include "doctest.h"

#include "GameLogic/Buffs/BuffCountdown.h"

using GameLogic::Buffs::BuffCountdown;

TEST_CASE("A buff counts down from the duration the server sent [buffs][countdown]")
{
    BuffCountdown countdown;
    const auto start = BuffCountdown::Clock::now();
    countdown.Start(8, 120, start);

    CHECK(countdown.RemainingSeconds(8, start) == 120);
    CHECK(countdown.RemainingSeconds(8, start + std::chrono::milliseconds(500)) == 120);
    CHECK(countdown.RemainingSeconds(8, start + std::chrono::seconds(119)) == 1);
    // Until the server removes the buff, it shows 0 rather than disappearing early.
    CHECK(countdown.RemainingSeconds(8, start + std::chrono::seconds(200)) == 0);
    CHECK_FALSE(countdown.RemainingSeconds(9, start).has_value());
}

TEST_CASE("A recast restarts the countdown, and a removed or endless buff has none [buffs][countdown]")
{
    BuffCountdown countdown;
    const auto start = BuffCountdown::Clock::now();
    countdown.Start(8, 60, start);
    countdown.Start(8, 60, start + std::chrono::seconds(50));
    CHECK(countdown.RemainingSeconds(8, start + std::chrono::seconds(50)) == 60);

    countdown.Stop(8);
    CHECK_FALSE(countdown.RemainingSeconds(8, start).has_value());

    countdown.Start(8, 60, start);
    countdown.Start(8, BuffCountdown::UnknownSeconds, start);
    CHECK_FALSE(countdown.RemainingSeconds(8, start).has_value());
}

TEST_CASE("The icon and tooltip texts of a countdown [buffs][countdown]")
{
    CHECK(BuffCountdown::ShortText(45) == "45");
    CHECK(BuffCountdown::ShortText(60) == "1m");
    CHECK(BuffCountdown::ShortText(61) == "2m");
    CHECK(BuffCountdown::ShortText(3600) == "1h");
    CHECK(BuffCountdown::ShortText(3601) == "2h");
    CHECK(BuffCountdown::LongText(45) == L"0:45");
    CHECK(BuffCountdown::LongText(725) == L"12:05");
    CHECK(BuffCountdown::LongText(3723) == L"1:02:03");
    CHECK(BuffCountdown::ShortText(86399) == "24h");
    CHECK(BuffCountdown::ShortText(86400) == "1d");
    CHECK(BuffCountdown::ShortText(86401) == "2d");
    CHECK(BuffCountdown::LongText(86400) == L"1d 0:00:00");
    CHECK(BuffCountdown::LongText(12 * 86400 + 4 * 3600 + 30 * 60) == L"12d 4:30:00");
}

TEST_CASE("A long buff counts down days, and 0 means no countdown [buffs][countdown]")
{
    BuffCountdown countdown;
    const auto start = BuffCountdown::Clock::now();
    const std::uint32_t thirtyDays = 30u * 86400u;
    countdown.StartLong(103, thirtyDays, start);
    CHECK(countdown.RemainingSeconds(103, start) == static_cast<int>(thirtyDays));
    CHECK(countdown.RemainingSeconds(103, start + std::chrono::hours(24)) == static_cast<int>(thirtyDays - 86400u));

    countdown.StartLong(103, 0, start);
    CHECK_FALSE(countdown.RemainingSeconds(103, start).has_value());
}
