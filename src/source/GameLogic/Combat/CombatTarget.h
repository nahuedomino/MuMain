#pragma once

class CHARACTER;

// Resolves the current attack target tile from the selection (or the ground
// cursor) and records it on the character. `skill` and `distance` are the skill
// being cast and its range, used to keep a direction skill's aim within range.
// Extracted from ZzzInterface.cpp.
namespace GameLogic::Combat
{
bool CheckTarget(CHARACTER* c, int skill, float distance);

// CheckTarget's ground branch: aims `c` at the ground point `ground` (x, y, z in world units), pulled into range for a
// direction skill, and sets TargetX/TargetY to its tile.
void AimAtGround(CHARACTER* c, int skill, float distance, const float ground[3]);
int GetAimedAttackTargetKey(CHARACTER* c);
int ValidateAreaAttackTargetKey(int targetKey);

// MU Volta: a player killer from the second kill on (red name, PVP_MURDERER1) can be attacked without holding Ctrl;
// the original client waited for the third (PVP_MURDERER2). One kill (orange, PVP_CAUTION) still needs Ctrl.
constexpr int AttackableWithoutCtrlFromPk = 5; // PVP_MURDERER1
inline bool IsAttackableWithoutCtrl(int pkLevel)
{
    return pkLevel >= AttackableWithoutCtrlFromPk;
}

// MU Volta: whether an attack on `c` goes ahead as with Ctrl held: Ctrl itself, or PvP mode for someone outside the
// hero's party and guild (GameLogic/Combat/PvpMode.h).
bool ForcesAttackOn(const CHARACTER* c);
}
