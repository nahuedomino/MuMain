#pragma once

#include <chrono>
#include <unordered_map>
#include <vector>

// MU Volta: the players who attacked the hero, for the MU Helper's "PvP Counterattack" (bUseSelfDefense). The
// client learns who aimed an attack or a skill at the hero (an attack action or a skill packet naming the hero) but
// not who dealt a hit, so an aim counts only when the hero takes damage soon after it: a party member's buff aimed at
// the hero never does. A confirmed attacker stays one for as long as OpenMU's self-defense lasts (1 minute, its
// SelfDefenseTimeOut), counted from his last confirmed attack.
namespace GameLogic::Combat
{
class HeroAggressors
{
public:
    using Clock = std::chrono::steady_clock;

    // How long after an aim a hit on the hero confirms it.
    static constexpr auto ConfirmWindow = std::chrono::milliseconds(1500);
    // How long a confirmed attacker stays one.
    static constexpr auto Lifetime = std::chrono::seconds(60);

    // A player (by key) aimed an attack or a skill at the hero.
    void NoteAim(int playerKey, Clock::time_point now);
    // The hero took damage: the aims of the last ConfirmWindow become attacks.
    void NoteHeroDamaged(Clock::time_point now);
    // Whether the player attacked the hero within Lifetime.
    bool IsAggressor(int playerKey, Clock::time_point now) const;
    // The players who did, in no particular order.
    std::vector<int> Aggressors(Clock::time_point now) const;
    void Forget(int playerKey);
    // The hero joins a world, dies or the session ends.
    void Clear();

    // Whether the MU Helper fights back at them now: while it does, an attack on one needs no Ctrl.
    void SetCounterattacking(bool counterattacking)
    {
        m_counterattacking = counterattacking;
    }
    bool IsCounterattacking() const
    {
        return m_counterattacking;
    }

    // IsCounterattacking() and IsAggressor(): the helper may attack this player without Ctrl.
    bool MayCounterattack(int playerKey, Clock::time_point now) const
    {
        return m_counterattacking && IsAggressor(playerKey, now);
    }

private:
    std::unordered_map<int, Clock::time_point> m_aims;
    std::unordered_map<int, Clock::time_point> m_attacks;
    bool m_counterattacking = false;
};

HeroAggressors& GetHeroAggressors();

// Whether a skill cast on the hero is a friendly one (a buff, a heal, Teleport Ally): it never makes its caster an
// attacker. Any other skill aimed at the hero is hostile.
bool IsFriendlySkill(int skill);

// Whether the hero may attack this player without Ctrl because the MU Helper is fighting back at him
// (GetHeroAggressors().MayCounterattack now).
bool MayCounterattackWithoutCtrl(int playerKey);
} // namespace GameLogic::Combat
