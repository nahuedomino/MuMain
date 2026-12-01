#pragma once

#include "Data/GameData/BuffData/BuffDefinition.h"
#include "GameLogic/Buffs/BuffServerValues.h"
#include "GameLogic/Buffs/BuffValues.h"
#include "GameLogic/Buffs/SkillBuffValues.h"

#include <string>
#include <vector>

// The value lines of a buff icon's tooltip (buffs design B7, B8, B24, B26), between its name and its time.
namespace GameLogic::Buffs
{
struct BuffTooltipLine
{
    std::wstring text;
    bool note = false; // a gray note under the values ("The value depends on its caster")
};

// What the hero's own cast of a buff gives (ComputeSkillBuff with the hero as the caster): the server sends no values
// (OpenMU before MUnique/OpenMU#1476), so a buff the hero can cast shows those. `maybeOthers` when someone else could
// have cast it on the hero (Damage Reflection, not Berserker): the lines then get the note that they are the hero's own
// cast.
struct OwnCast
{
    const SkillBuffValues* values = nullptr;
    bool maybeOthers = false;
};

// The lines of `buff` on the hero:
//   - a buff whose values come from its caster: one line per value the server sent (`sent`), chained as the buff's
//     power-ups are (Berserker's multipliedBy and valueOf), in the order of its power-ups; without sent values, the
//     hero's own cast's (`own`, with the note "If you cast it" when `own.maybeOthers`); without either, its lines with
//     "?" and the note that the value depends on its caster (B8);
//   - any other buff with a description: none, the description shows instead (B26);
//   - any other buff: one line per power-up, its value from Buffs.json with `owner`'s attributes (B24).
// A line needs its attribute's text in Data/Buffs/BuffTexts.json; a value without one, or one that cuts to 0, has none.
std::vector<BuffTooltipLine> BuildBuffValueLines(const Data::Buffs::BuffDefinition& buff, const ServerBuffValues& sent,
                                                 const BuffCasterStats& owner, const OwnCast& own = {});
} // namespace GameLogic::Buffs
