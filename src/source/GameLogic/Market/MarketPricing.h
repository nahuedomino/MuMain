#pragma once

#include "GameLogic/Market/GlobalMarketPackets.h"

#include <cstdint>

// MU Volta: what listing an item on the global market costs and what a sale pays, as the server computes it
// (OpenMU MarketRules): the fee is paid in zen when listing and isn't refunded; the tax is taken from the price.
namespace GameLogic::Market
{
// A zen price pays its fee percent, rounded up, at least the minimum fee; a price in items pays the minimum fee.
[[nodiscard]] std::uint32_t ListingFee(const OpenInfo& rules, const Price& price);

// The tax percent of the price, rounded down (in the price's currency).
[[nodiscard]] std::uint32_t SalesTax(const OpenInfo& rules, const Price& price);

// What the seller collects: the price without the tax.
[[nodiscard]] std::uint32_t Payout(const OpenInfo& rules, const Price& price);
} // namespace GameLogic::Market
