// When the Command window's Follow sends the hero a new walk.
#pragma once

namespace GameLogic::Automation
{
// How far, in tiles, the followed character may get from the tile the hero's walk was planned for before a new walk
// is sent.
inline constexpr int FollowRetargetTiles = 2;

// Whether following needs a new walk this frame: the last one ended, follows someone else, or the followed character
// moved more than FollowRetargetTiles from where it stood when that walk was planned. Every new walk restarts the
// server's walk before its first step, so one sent on every frame kept the server's hero still while the client
// walked on, until the server pulled it back; and each one re-ran the path finder.
[[nodiscard]] bool FollowNeedsNewWalk(bool walkInProgress, int plannedCharacter, int plannedX, int plannedY,
                                      int character, int targetX, int targetY);
} // namespace GameLogic::Automation
