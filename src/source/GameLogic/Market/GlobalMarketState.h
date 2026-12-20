#pragma once

#include "GameLogic/Market/GlobalMarketPackets.h"

#include <cstdint>
#include <optional>
#include <vector>

// MU Volta: what the server last told about the global market, for its window. Each answer replaces its part and
// counts up `revision`, so the window rebuilds only after a change.
namespace GameLogic::Market
{
struct MarketState
{
    // The rules of the last opening (06); whether the player is at the clerk.
    std::optional<OpenInfo> rules;
    std::optional<Page> page;
    std::optional<std::vector<Listing>> ownListings;
    std::optional<Collection> collection;
    std::optional<Result> lastResult;
    // Counts the results, so the same result twice still reads as a new answer.
    std::uint32_t resultCount = 0;
    std::uint32_t revision = 0;

    // Applies a market response; false for another packet or a malformed one. A sold notice (0B) changes nothing
    // here (see ParseSold).
    bool Apply(std::span<const std::uint8_t> packet);
    // Forgets the answers of an earlier opening (the window opens again).
    void ForgetAnswers();
};

MarketState& CurrentMarket();
} // namespace GameLogic::Market
