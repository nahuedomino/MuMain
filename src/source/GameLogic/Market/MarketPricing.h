#pragma once

#include "GameLogic/Market/GlobalMarketPackets.h"

#include <cstdint>

// MU Volta: what listing an item on the global market costs and what a sale pays, as the server computes it
// (OpenMU MarketRules): the fee is paid in zen when listing and isn't refunded; the tax is taken from the price.
namespace GameLogic::Market
{
// The fee percent of the price's zen part (either part), rounded up, at least the minimum fee; the minimum fee
// alone when no part is zen. `price2` is the optional second part (amount 0 for none).
[[nodiscard]] std::uint32_t ListingFee(const OpenInfo& rules, const Price& price,
                                       const Price& price2 = {0, ZenGroup, 0});

// The tax percent of a price part, rounded down (in the part's currency); each part is taxed on its own.
// W Coin prices have their own tax.
[[nodiscard]] std::uint32_t SalesTax(const OpenInfo& rules, const Price& price);

// What the seller collects of a price part: the part without its tax.
[[nodiscard]] std::uint32_t Payout(const OpenInfo& rules, const Price& price);
} // namespace GameLogic::Market
