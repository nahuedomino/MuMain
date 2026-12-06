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

TEST_CASE("boss damage board hides a ranking that stopped updating")
{
    Ranking::Board board;
    CHECK(board.Find(1000) == nullptr);
    board.Apply(*Ranking::ParsePacket(Packet), 1000);
    REQUIRE(board.Find(1000 + Ranking::StaleAfterMs) != nullptr);
    CHECK(board.Find(1001 + Ranking::StaleAfterMs) == nullptr);
    board.Clear();
    CHECK(board.Find(1000) == nullptr);
}
