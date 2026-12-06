#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <unordered_map>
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

/// The rankings of the bosses in view, by boss object id. Several bosses can be in view at once (the 5 Red Dragons),
/// so the shown one is picked: the boss the hero has the most damage on, else the nearest one.
class Board
{
public:
    void Apply(Ranking ranking, std::uint64_t nowMs)
    {
        const std::uint16_t key = ranking.bossKey;
        m_rankings[key] = Stored{ std::move(ranking), nowMs };
    }

    /// The ranking to show while one is recent; nullptr otherwise. distanceOf gives the hero's distance to a boss by
    /// its object id, negative when the boss isn't in view (such a ranking is skipped).
    template <typename DistanceOf>
    const Ranking* Pick(std::uint64_t nowMs, DistanceOf distanceOf)
    {
        std::erase_if(m_rankings, [nowMs](const auto& pair) { return nowMs - pair.second.receivedAtMs > StaleAfterMs; });

        const Ranking* best = nullptr;
        float bestDistance = 0.f;
        for (const auto& [key, stored] : m_rankings)
        {
            const Ranking& ranking = stored.ranking;
            const float distance = distanceOf(key);
            if (ranking.top.empty() || distance < 0.f)
                continue;

            const bool better = best == nullptr
                || (ranking.ownDamage != best->ownDamage ? ranking.ownDamage > best->ownDamage : distance < bestDistance);
            if (better)
            {
                best = &ranking;
                bestDistance = distance;
            }
        }
        return best;
    }

    void Clear() { m_rankings.clear(); }

    std::size_t Size() const { return m_rankings.size(); }

private:
    struct Stored
    {
        Ranking ranking;
        std::uint64_t receivedAtMs = 0;
    };

    std::unordered_map<std::uint16_t, Stored> m_rankings;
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
