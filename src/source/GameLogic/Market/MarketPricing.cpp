#include "stdafx.h"
#include "GameLogic/Market/MarketPricing.h"

#include <algorithm>

namespace GameLogic::Market
{
namespace
{
constexpr std::uint64_t Hundred = 100;
}

std::uint32_t ListingFee(const OpenInfo& rules, const Price& price, const Price& price2)
{
    const Price* zen = price.IsZen() ? &price : (price2.IsSet() && price2.IsZen() ? &price2 : nullptr);
    if (zen == nullptr)
        return rules.minimumFee;

    const std::uint64_t fee = (static_cast<std::uint64_t>(zen->amount) * rules.feePercent + Hundred - 1) / Hundred;
    return static_cast<std::uint32_t>(std::max<std::uint64_t>(rules.minimumFee, fee));
}

std::uint32_t SalesTax(const OpenInfo& rules, const Price& price)
{
    const std::uint64_t percent = std::min<std::uint64_t>(price.IsWCoin() ? rules.wCoinTaxPercent : rules.taxPercent, Hundred);
    return static_cast<std::uint32_t>(static_cast<std::uint64_t>(price.amount) * percent / Hundred);
}

std::uint32_t Payout(const OpenInfo& rules, const Price& price)
{
    return price.amount - SalesTax(rules, price);
}
} // namespace GameLogic::Market
