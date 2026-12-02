#include "stdafx.h"

#include "GameLogic/Items/HealthPotionCooldown.h"

#include "Core/Globals/_enum.h"

namespace GameLogic::Items
{
std::optional<std::chrono::milliseconds> HealthPotionCooldown::CooldownOf(int itemType)
{
    switch (itemType)
    {
    case ITEM_APPLE:
        return AppleCooldown;
    case ITEM_SMALL_HEALING_POTION:
    case ITEM_MEDIUM_HEALING_POTION:
    case ITEM_LARGE_HEALING_POTION:
    case ITEM_SMALL_COMPLEX_POTION:
    case ITEM_MEDIUM_COMPLEX_POTION:
    case ITEM_LARGE_COMPLEX_POTION:
    case ITEM_ELITE_HEALING_POTION:
    case ITEM_MEDIUM_ELITE_HEALING_POTION:
        return PotionCooldown;
    default:
        return std::nullopt;
    }
}

bool HealthPotionCooldown::IsWaiting(int itemType, Clock::time_point now) const
{
    return CooldownOf(itemType) && m_readyAt && now < *m_readyAt;
}

bool HealthPotionCooldown::TryUse(int itemType, Clock::time_point now)
{
    const auto cooldown = CooldownOf(itemType);
    if (!cooldown)
        return true;
    if (m_readyAt && now < *m_readyAt)
        return false;
    m_length = *cooldown + NetworkMargin;
    m_readyAt = now + m_length;
    return true;
}

HealthPotionCooldown& HeroHealthPotionCooldown()
{
    static HealthPotionCooldown cooldown;
    return cooldown;
}
} // namespace GameLogic::Items
