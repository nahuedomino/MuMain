#pragma once

#include <cwctype>
#include <optional>

// MU Volta: PvP mode (2026-12-06). While it's on, a click or skill on another player attacks as if Ctrl were held, so
// players don't have to keep Ctrl down during a fight. Switched with Ctrl+S or the /pvp chat command (/pvp on, /pvp off),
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

enum class Command
{
    Toggle,
    On,
    Off,
};

/// Reads the PvP mode chat command: /pvp switches, /pvp on and /pvp off set it; any case, extra spaces ignored.
/// Nothing for any other text (also /pvp with another argument).
inline std::optional<Command> ParseCommand(const wchar_t* text)
{
    if (text == nullptr)
        return std::nullopt;

    const auto skipSpaces = [](const wchar_t* t) {
        while (*t == L' ')
            ++t;
        return t;
    };
    // Consumes `word` (lower case) at t, case-insensitively; nullptr if it isn't there.
    const auto take = [](const wchar_t* t, const wchar_t* word) -> const wchar_t* {
        for (; *word != L'\0'; ++word, ++t)
        {
            if (std::towlower(static_cast<wint_t>(*t)) != static_cast<wint_t>(*word))
                return nullptr;
        }
        return t;
    };

    const wchar_t* t = take(skipSpaces(text), L"/pvp");
    if (t == nullptr)
        return std::nullopt;
    if (*skipSpaces(t) == L'\0')
        return Command::Toggle;
    if (*t != L' ')
        return std::nullopt; // e.g. /pvpx
    t = skipSpaces(t);
    if (const wchar_t* rest = take(t, L"on"); rest != nullptr && *skipSpaces(rest) == L'\0')
        return Command::On;
    if (const wchar_t* rest = take(t, L"off"); rest != nullptr && *skipSpaces(rest) == L'\0')
        return Command::Off;
    return std::nullopt;
}
} // namespace GameLogic::Combat::PvpMode
