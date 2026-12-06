// Tests of the MU Volta boss damage ranking: the packet (the plugin test's bytes) and the board shown.

#include "stdafx.h"

#include "doctest.h"

#include "GameLogic/Monsters/BossDamageRanking.h"

#include <array>
#include <vector>

namespace Ranking = GameLogic::BossDamageRanking;

namespace
{
// C1 28 FA 04, boss 0x1234, 2 entries, own place 2 with 300; Kael 34,200 and Nyx 300 (BossDamageRankingTests).
const std::vector<unsigned char> Packet{
    0xC1, 40,   0xFA, 0x04, 0x34, 0x12, 2,    2,    0x2C, 0x01, 0x00, 0x00, 0x98, 0x85,
    0x00, 0x00, 'K',  'a',  'e',  'l',  0,    0,    0,    0,    0,    0,    0x2C, 0x01,
    0x00, 0x00, 'N',  'y',  'x',  0,    0,    0,    0,    0,    0,    0,
};
} // namespace

TEST_CASE("boss damage ranking packet gives the boss, the own place and the top entries")
{
    const auto ranking = Ranking::ParsePacket(Packet);
    REQUIRE(ranking.has_value());
    CHECK(ranking->bossKey == 0x1234);
    CHECK(ranking->ownPlace == 2);
    CHECK(ranking->ownDamage == 300u);
    REQUIRE(ranking->top.size() == 2);
    CHECK(ranking->top[0].name == L"Kael");
    CHECK(ranking->top[0].damage == 34200u);
    CHECK(ranking->top[1].name == L"Nyx");
    CHECK(ranking->top[1].damage == 300u);
    CHECK_FALSE(Ranking::ShowsOwnLine(*ranking));
}

TEST_CASE("boss damage ranking packet is ignored when short or of another sub code")
{
    CHECK_FALSE(Ranking::ParsePacket(std::span(Packet).first(11)).has_value());
    auto other = Packet;
    other[3] = 0x03;
    CHECK_FALSE(Ranking::ParsePacket(other).has_value());
    other = Packet;
    other[1] = 5; // a size below the header
    CHECK_FALSE(Ranking::ParsePacket(other).has_value());
}

TEST_CASE("boss damage ranking keeps only the entries the packet holds")
{
    auto cut = Packet;
    cut.resize(12 + 14); // says 2 entries, holds 1
    cut[1] = static_cast<unsigned char>(cut.size());
    const auto ranking = Ranking::ParsePacket(cut);
    REQUIRE(ranking.has_value());
    CHECK(ranking->top.size() == 1);
}

TEST_CASE("boss damage ranking shows the own line only below the top entries")
{
    auto ranking = *Ranking::ParsePacket(Packet);
    ranking.ownPlace = 7;
    CHECK(Ranking::ShowsOwnLine(ranking));
    ranking.ownPlace = 0;
    CHECK_FALSE(Ranking::ShowsOwnLine(ranking));
}

namespace
{
Ranking::Ranking RankingOf(std::uint16_t boss, std::uint32_t ownDamage)
{
    auto ranking = *Ranking::ParsePacket(Packet);
    ranking.bossKey = boss;
    ranking.ownDamage = ownDamage;
    ranking.ownPlace = ownDamage > 0 ? 9 : 0;
    return ranking;
}
} // namespace

TEST_CASE("boss damage board hides a ranking that stopped updating")
{
    Ranking::Board board;
    const auto inView = [](std::uint16_t) { return 100.f; };
    CHECK(board.Pick(1000, inView) == nullptr);
    board.Apply(RankingOf(1, 0), 1000);
    REQUIRE(board.Pick(1000 + Ranking::StaleAfterMs, inView) != nullptr);
    CHECK(board.Pick(1001 + Ranking::StaleAfterMs, inView) == nullptr);
    CHECK(board.Size() == 0);
}

TEST_CASE("boss damage board shows the boss with the hero's most damage, else the nearest, whatever came last")
{
    // Five Red Dragons in view: the list must not jump to whichever dragon's update came last.
    Ranking::Board board;
    const auto distanceOf = [](std::uint16_t key) { return key == 3 ? -1.f : 1000.f - key * 100.f; };
    board.Apply(RankingOf(1, 0), 1000);
    board.Apply(RankingOf(2, 0), 1000);
    CHECK(board.Pick(1000, distanceOf)->bossKey == 2); // nearer
    board.Apply(RankingOf(1, 0), 1500);
    CHECK(board.Pick(1500, distanceOf)->bossKey == 2); // still, after 1's newer update

    board.Apply(RankingOf(1, 500), 1600);
    CHECK(board.Pick(1600, distanceOf)->bossKey == 1); // the hero hit it
    board.Apply(RankingOf(3, 9000), 1600);
    CHECK(board.Pick(1600, distanceOf)->bossKey == 1); // 3 is out of view

    board.Clear();
    CHECK(board.Pick(1600, distanceOf) == nullptr);
}
