#pragma once

#include <algorithm>

// The Elf Soldier's buff (eBuff_HelpNpc) as MU Volta's server gives it (mu-volta-client
// server-sql/elf-soldier-buff-1204.sql): the same bonus to damage and to defense, 25 + level / 18, with the level
// counted up to 180. The client gets no value for it from the server, so the character window computes it here.
namespace GameLogic::Buffs
{
inline constexpr int ElfSoldierBuffLevelCap = 180;

constexpr int ElfSoldierBuffBonus(int level)
{
    return 25 + std::clamp(level, 0, ElfSoldierBuffLevelCap) / 18;
}
} // namespace GameLogic::Buffs
