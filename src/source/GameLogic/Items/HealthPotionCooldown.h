#pragma once

#include <algorithm>
#include <chrono>
#include <optional>

// MU Volta: the server's health potion cooldown (mu-volta-client server-sql rf-pvp.sql, OpenMU
// Player.HealthPotionCooldownUntil). Healing, elite healing and complex potions wait 2 s, the Apple 0.5 s, and each of
// them waits for the cooldown the last one started. The server doesn't tell the client, so the client keeps the same
// clock: it doesn't send a use the server would refuse, and the Q/W/E/R slots of these potions show the cooldown wipe.
namespace GameLogic::Items
{
class HealthPotionCooldown
{
public:
    using Clock = std::chrono::steady_clock;

    // The server's cooldown of healing, elite healing and complex potions.
    static constexpr auto PotionCooldown = std::chrono::milliseconds(2000);
    // The server's cooldown of the Apple (its own plug-in configuration, not changed by rf-pvp.sql).
    static constexpr auto AppleCooldown = std::chrono::milliseconds(500);
    // The server counts from when the use arrives; this margin keeps a use sent right at the end from arriving early.
    static constexpr auto NetworkMargin = std::chrono::milliseconds(50);

    // The cooldown a use of the item type starts, or none when the server doesn't give it the health potion cooldown.
    static std::optional<std::chrono::milliseconds> CooldownOf(int itemType);

    // Whether the item can be used now; when it can and has a cooldown, starts it.
    bool TryUse(int itemType, Clock::time_point now = Clock::now());

    // Whether an item of the type waits for the cooldown (false for other items).
    bool IsWaiting(int itemType, Clock::time_point now = Clock::now()) const;

    // The part of the cooldown left, 1 right after a use down to 0, for the slot's cooldown wipe.
    float Fraction(Clock::time_point now = Clock::now()) const
    {
        if (!m_readyAt || now >= *m_readyAt)
            return 0.f;
        return std::clamp(std::chrono::duration<float>(*m_readyAt - now).count()
                              / std::chrono::duration<float>(m_length).count(),
                          0.f, 1.f);
    }

    void Reset() { m_readyAt.reset(); }

private:
    std::optional<Clock::time_point> m_readyAt;
    Clock::duration m_length = PotionCooldown;
};

// The hero's health potion cooldown.
HealthPotionCooldown& HeroHealthPotionCooldown();
} // namespace GameLogic::Items
