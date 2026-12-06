#pragma once

#include <cwctype>

// MU Volta: PvP mode (2026-12-06). While it's on, a click or skill on another player attacks as if Ctrl were held, so
// players don't have to keep Ctrl down during a fight. Switched with the /pvp (or /pkmode) chat command or Ctrl+S,
// shown by a "PvP Mode" badge under the map name, off at every login. Party members and the hero's guild stay
// protected (Ctrl still reaches them where the original allowed it). Client only: the server's own rules (safe
// zones, PvP areas) are unchanged.
namespace GameLogic::Combat::PvpMode
{
inline bool& State()
{
    static bool on = false;
    return on;
}

inline bool IsOn()
{
    return State();
}

inline void Set(bool on)
{
    State() = on;
}

/// Switches PvP mode and gives the new state.
inline bool Toggle()
{
    State() = !State();
    return State();
}

/// Whether an attack on another character goes ahead as with Ctrl held: Ctrl itself, or PvP mode for someone who is
/// neither in the hero's party nor in its guild. Never the hero itself.
inline bool ForcesAttack(bool ctrlHeld, bool pvpOn, bool isHero, bool partyMember, bool sameGuild)
{
    if (isHero)
        return false;
    if (ctrlHeld)
        return true;
    return pvpOn && !partyMember && !sameGuild;
}

/// Whether the chat text is the PvP mode command: /pvp or /pkmode, any case, surrounding spaces ignored.
inline bool IsCommand(const wchar_t* text)
{
    if (text == nullptr)
        return false;

    while (*text == L' ')
        ++text;
    const auto matches = [text](const wchar_t* command) {
        const wchar_t* t = text;
        for (; *command != L'\0'; ++command, ++t)
        {
            if (std::towlower(static_cast<wint_t>(*t)) != static_cast<wint_t>(*command))
                return false;
        }
        while (*t == L' ')
            ++t;
        return *t == L'\0';
    };
    return matches(L"/pvp") || matches(L"/pkmode");
}
} // namespace GameLogic::Combat::PvpMode
