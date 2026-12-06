#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <vector>

// MU Volta: the top 5 damage dealers of a boss, for every player who sees it (mu-volta-plugins "boss damage
// ranking"). The player with the most damage gets the boss's drops, and a player who dies loses its damage, so the
// list shows whom to protect or go after. The server sends, every second while somebody has damage on a boss in view:
// C1, size, FA 04, boss object id (2 bytes), entry count (1), the receiver's place (1, 0 = no damage), the receiver's
// damage (4), then per entry the damage (4) and the character name (10 bytes, zero padded); little endian.
namespace GameLogic::BossDamageRanking
{
inline constexpr unsigned char SubCode = 0x04;
inline constexpr std::size_t HeaderSize = 12;
inline constexpr std::size_t EntrySize = 14;
inline constexpr std::size_t NameSize = 10;
inline constexpr std::size_t MaximumEntries = 5;

/// The list is hidden when no update came for this long (the boss died or left the view).
inline constexpr std::uint64_t StaleAfterMs = 3000;

struct Entry
{
    std::wstring name;
    std::uint32_t damage = 0;
};

struct Ranking
{
    std::uint16_t bossKey = 0;
    std::uint8_t ownPlace = 0; // 0 = no damage
    std::uint32_t ownDamage = 0;
    std::vector<Entry> top;
};

/// Reads the ranking packet; nothing for a short packet or another sub code. Entries beyond the packet's size are
/// left out.
inline std::optional<Ranking> ParsePacket(std::span<const unsigned char> packet)
{
    if (packet.size() < HeaderSize || packet[0] != 0xC1 || packet[1] < HeaderSize || packet[2] != 0xFA || packet[3] != SubCode)
        return std::nullopt;

    const auto u32 = [&packet](std::size_t at) {
        return static_cast<std::uint32_t>(packet[at]) | (static_cast<std::uint32_t>(packet[at + 1]) << 8)
               | (static_cast<std::uint32_t>(packet[at + 2]) << 16) | (static_cast<std::uint32_t>(packet[at + 3]) << 24);
    };

    Ranking ranking;
    ranking.bossKey = static_cast<std::uint16_t>(packet[4] | (packet[5] << 8));
    ranking.ownPlace = packet[7];
    ranking.ownDamage = u32(8);
    const std::size_t declared = std::min<std::size_t>(packet[6], MaximumEntries);
    const std::size_t fitting = (std::min<std::size_t>(packet.size(), packet[1]) - HeaderSize) / EntrySize;
    for (std::size_t i = 0; i < std::min(declared, fitting); ++i)
    {
        const std::size_t at = HeaderSize + i * EntrySize;
        Entry entry;
        entry.damage = u32(at);
        for (std::size_t c = 0; c < NameSize && packet[at + 4 + c] != 0; ++c)
            entry.name.push_back(static_cast<wchar_t>(packet[at + 4 + c]));
        ranking.top.push_back(std::move(entry));
    }
    return ranking;
}

/// The ranking shown: the one of the boss updated last (two bosses in view at once are rare; the newest wins).
class Board
{
public:
    void Apply(Ranking ranking, std::uint64_t nowMs)
    {
        m_ranking = std::move(ranking);
        m_receivedAtMs = nowMs;
        m_has = true;
    }

    /// The ranking while it's recent; nullptr otherwise.
    const Ranking* Find(std::uint64_t nowMs) const
    {
        return m_has && nowMs - m_receivedAtMs <= StaleAfterMs && !m_ranking.top.empty() ? &m_ranking : nullptr;
    }

    void Clear() { m_has = false; }

private:
    Ranking m_ranking;
    std::uint64_t m_receivedAtMs = 0;
    bool m_has = false;
};

/// Whether the receiver's own line goes under the top entries: it has damage but isn't among them.
inline bool ShowsOwnLine(const Ranking& ranking)
{
    return ranking.ownPlace > ranking.top.size();
}

/// The board of the running game.
inline Board& Current()
{
    static Board board;
    return board;
}
} // namespace GameLogic::BossDamageRanking
