#include "stdafx.h"
#include "GameLogic/Market/GlobalMarketState.h"

namespace GameLogic::Market
{
namespace
{
template <typename T> bool Store(std::optional<T>& target, std::optional<T> value)
{
    if (!value)
        return false;

    target = std::move(value);
    return true;
}
} // namespace

bool MarketState::Apply(std::span<const std::uint8_t> packet)
{
    const auto type = GetResponseType(packet);
    if (!type)
        return false;

    bool applied = false;
    switch (*type)
    {
    case ResponseType::Open:
        applied = Store(rules, ParseOpen(packet));
        break;
    case ResponseType::Page:
        applied = Store(page, ParsePage(packet));
        break;
    case ResponseType::OwnListings:
        applied = Store(ownListings, ParseOwnListings(packet));
        break;
    case ResponseType::Collection:
        applied = Store(collection, ParseCollection(packet));
        break;
    case ResponseType::Result:
        applied = Store(lastResult, ParseResult(packet));
        resultCount += applied ? 1 : 0;
        break;
    case ResponseType::Sold:
        break;
    }

    if (applied)
        ++revision;

    return applied;
}

void MarketState::ForgetAnswers()
{
    page.reset();
    ownListings.reset();
    collection.reset();
    lastResult.reset();
    ++revision;
}

MarketState& CurrentMarket()
{
    static MarketState state;
    return state;
}
} // namespace GameLogic::Market
