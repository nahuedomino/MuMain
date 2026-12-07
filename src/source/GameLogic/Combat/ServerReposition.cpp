#include "stdafx.h"
#include "GameLogic/Combat/ServerReposition.h"
#include "GameLogic/Combat/SkillExecution.h"
#include "Engine/Object/PlayerActionState.h"
#include "Engine/Object/ZzzCharacter.h"

namespace GameLogic::Combat
{
bool KeepsActionOnReposition(const CHARACTER* c, bool wasWalking)
{
    if (wasWalking || c->Dead > 0)
    {
        return false;
    }

    if (Engine::Object::IsSitOrPoseAction(c->Object.CurrentAction))
    {
        return false;
    }

    return !IsSkillActionReady(c);
}

bool KeepsAttackingDuringSlide(bool hasAutoAttackTarget, bool isRightButtonHeld)
{
    return hasAutoAttackTarget || isRightButtonHeld;
}

std::optional<std::pair<int, int>> ChainDriveDashLanding(int fromX, int fromY, int targetX, int targetY,
                                                         const std::function<bool(int, int)>& canLandOn)
{
    if (std::abs(fromX - targetX) <= 1 && std::abs(fromY - targetY) <= 1)
    {
        return std::nullopt;
    }

    std::optional<std::pair<int, int>> best;
    int bestDistance = 0;
    for (int dx = -1; dx <= 1; dx++)
    {
        for (int dy = -1; dy <= 1; dy++)
        {
            const int x = targetX + dx;
            const int y = targetY + dy;
            if ((dx == 0 && dy == 0) || x < 0 || x > 255 || y < 0 || y > 255)
            {
                continue;
            }

            const int distance = (x - fromX) * (x - fromX) + (y - fromY) * (y - fromY);
            // Ascending dx, then dy: the first of equally near tiles has the lower x, then the lower y.
            if ((!best || distance < bestDistance) && canLandOn(x, y))
            {
                best = std::make_pair(x, y);
                bestDistance = distance;
            }
        }
    }

    return best;
}

float RepositionSlideSpeed(int currentAction)
{
    return currentAction == PLAYER_SKILL_GIANTSWING ? 0.45f : 0.2f;
}
} // namespace GameLogic::Combat
