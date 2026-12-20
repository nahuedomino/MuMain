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

// A request of the window that changes the market, so its result reads as what happened.
enum class Action
{
    None,
    Buy,
    List,
    Cancel,
    Collect,
};

// Whether the shown search page is stale after `result` of `action`: a buy, listing, cancel or collection went
// through, or a buy found the listing gone or its price changed. The window then asks for the same page again.
[[nodiscard]] bool ChangesSearch(Action action, Result result);

// The page to ask for instead of a page that came back empty past the first (its last listings were bought or
// cancelled): the one before, or the last page that still has rows. Nothing to keep the page.
[[nodiscard]] std::optional<std::uint16_t> PageInsteadOfEmpty(const Page& page);

// What to ask for when a listing of the player sold (0B): the own listings and, at the clerk, the collection box,
// while the window is open; nothing while it is closed. The server tells the sale itself in a system message.
[[nodiscard]] std::vector<RequestType> RequestsAfterSale(bool windowOpen, bool atClerk);
} // namespace GameLogic::Market
