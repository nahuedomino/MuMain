#include "stdafx.h"

#include "GameLogic/Combat/HeroAggressors.h"

#include "Core/Globals/_enum.h"
#include "Data/GameData/BuffData/BuffDatabase.h"
#include "GameLogic/Buffs/SkillBuffValues.h"

namespace GameLogic::Combat
{
void HeroAggressors::NoteAim(int playerKey, Clock::time_point now)
{
    m_aims[playerKey] = now;
}

void HeroAggressors::NoteHeroDamaged(Clock::time_point now)
{
    for (auto aim = m_aims.begin(); aim != m_aims.end();)
    {
        if (now - aim->second <= ConfirmWindow)
        {
            m_attacks[aim->first] = now;
            ++aim;
        }
        else
        {
            aim = m_aims.erase(aim);
        }
    }
}

bool HeroAggressors::IsAggressor(int playerKey, Clock::time_point now) const
{
    const auto attack = m_attacks.find(playerKey);
    return attack != m_attacks.end() && now - attack->second <= Lifetime;
}

std::vector<int> HeroAggressors::Aggressors(Clock::time_point now) const
{
    std::vector<int> keys;
    for (const auto& [key, at] : m_attacks)
    {
        if (now - at <= Lifetime)
        {
            keys.push_back(key);
        }
    }
    return keys;
}

void HeroAggressors::Forget(int playerKey)
{
    m_aims.erase(playerKey);
    m_attacks.erase(playerKey);
}

void HeroAggressors::Clear()
{
    m_aims.clear();
    m_attacks.clear();
}

bool IsFriendlySkill(int skill)
{
    switch (skill)
    {
    case AT_SKILL_HEALING:
    case AT_SKILL_HEALING_STR:
    case AT_SKILL_RECOVER:
    case AT_SKILL_TELEPORT:
    case AT_SKILL_TELEPORT_ALLY:
        return true;
    default:
        break;
    }
    const Data::Buffs::BuffDefinition* buff = g_BuffDatabase.Find(GameLogic::Buffs::FindSkillBuff(skill));
    return buff != nullptr && buff->kind == Data::Buffs::BuffKind::Buff;
}

bool MayCounterattackWithoutCtrl(int playerKey)
{
    return GetHeroAggressors().MayCounterattack(playerKey, HeroAggressors::Clock::now());
}

HeroAggressors& GetHeroAggressors()
{
    static HeroAggressors aggressors;
    return aggressors;
}
} // namespace GameLogic::Combat
