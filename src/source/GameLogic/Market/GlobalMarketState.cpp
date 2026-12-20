#include "stdafx.h"
#include "GameLogic/Market/GlobalMarketState.h"

#include <algorithm>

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
bool ChangesSearch(Action action, Result result)
{
    if (action == Action::None)
        return false;
    if (result == Result::Success)
        return true;

    return action == Action::Buy && (result == Result::PriceChanged || result == Result::ListingNotAvailable);
}

std::optional<std::uint16_t> PageInsteadOfEmpty(const Page& page)
{
    if (!page.rows.empty() || page.page == 0)
        return std::nullopt;

    const auto lastPage = page.total == 0 ? 0u : static_cast<unsigned>((page.total - 1) / PageSize);
    return static_cast<std::uint16_t>(std::min<unsigned>(page.page - 1u, lastPage));
}

std::vector<RequestType> RequestsAfterSale(bool windowOpen, bool atClerk)
{
    if (!windowOpen)
        return {};
    if (!atClerk)
        return {RequestType::OwnListings};

    return {RequestType::OwnListings, RequestType::Collection};
}
} // namespace GameLogic::Market
