#include "stdafx.h"
#include "GameLogic/Automation/Follow.h"

#include <cstdlib>

namespace GameLogic::Automation
{
bool FollowNeedsNewWalk(bool walkInProgress, int plannedCharacter, int plannedX, int plannedY, int character,
                        int targetX, int targetY)
{
    if (!walkInProgress || plannedCharacter != character)
    {
        return true;
    }

    const bool targetMovedAway =
        std::abs(targetX - plannedX) > FollowRetargetTiles || std::abs(targetY - plannedY) > FollowRetargetTiles;
    return targetMovedAway;
}
} // namespace GameLogic::Automation
