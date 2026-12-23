#include "stdafx.h"
#include "doctest.h"

#include "GameLogic/Automation/Follow.h"

using GameLogic::Automation::FollowNeedsNewWalk;
using GameLogic::Automation::FollowRetargetTiles;

namespace
{
constexpr int Followed = 7;
constexpr int PlannedX = 120;
constexpr int PlannedY = 80;
} // namespace

TEST_CASE("Following keeps its walk while the followed character stays near where it was planned for [follow]")
{
    CHECK_FALSE(FollowNeedsNewWalk(true, Followed, PlannedX, PlannedY, Followed, PlannedX, PlannedY));
    CHECK_FALSE(FollowNeedsNewWalk(true, Followed, PlannedX, PlannedY, Followed, PlannedX + FollowRetargetTiles,
                                   PlannedY - FollowRetargetTiles));
}

TEST_CASE("Following sends a new walk once the followed character moved away [follow]")
{
    CHECK(FollowNeedsNewWalk(true, Followed, PlannedX, PlannedY, Followed, PlannedX + FollowRetargetTiles + 1,
                             PlannedY));
    CHECK(FollowNeedsNewWalk(true, Followed, PlannedX, PlannedY, Followed, PlannedX,
                             PlannedY - FollowRetargetTiles - 1));
}

TEST_CASE("Following sends a new walk when the last one ended or followed someone else [follow]")
{
    CHECK(FollowNeedsNewWalk(false, Followed, PlannedX, PlannedY, Followed, PlannedX, PlannedY));
    CHECK(FollowNeedsNewWalk(true, Followed + 1, PlannedX, PlannedY, Followed, PlannedX, PlannedY));
    CHECK(FollowNeedsNewWalk(true, -1, 0, 0, Followed, PlannedX, PlannedY));
}
