#include "stdafx.h"
#include "UI/Market/MarketTexts.h"

#include "Engine/Object/ZzzInventory.h"
#include "I18N/All.h"
#include "UI/Inventory/ItemMng.h"

#include <iterator>

namespace UI::Market
{
namespace
{
using GameLogic::Market::Result;

constexpr std::uint32_t MinutesPerHour = 60;
constexpr std::uint32_t MinutesPerDay = 24 * MinutesPerHour;
constexpr std::size_t MinimumItemLength = 5;

const wchar_t* const* const ResultTexts[] = {
    &I18N::Game::MarketDone,
    &I18N::Game::MarketResultDisabled,
    &I18N::Game::MarketResultNotAtClerk,
    &I18N::Game::MarketResultBusy,
    &I18N::Game::MarketResultLevelTooLow,
    &I18N::Game::MarketResultItemNotFound,
    &I18N::Game::MarketResultItemNotSellable,
    &I18N::Game::MarketResultInvalidPrice,
    &I18N::Game::MarketResultCurrencyNotAllowed,
    &I18N::Game::MarketResultTooManyListings,
    &I18N::Game::MarketResultNotEnoughZen,
    &I18N::Game::MarketResultListingNotAvailable,
    &I18N::Game::MarketResultOwnListing,
    &I18N::Game::MarketResultPriceChanged,
    &I18N::Game::MarketResultNotEnoughItems,
    &I18N::Game::MarketResultExactAmountNotPayable,
    &I18N::Game::MarketResultInventoryFull,
    &I18N::Game::MarketResultNothingToCollect,
    &I18N::Game::MarketResultPartiallyCollected,
    &I18N::Game::MarketResultNotOwnListing,
    &I18N::Game::MarketResultFailed,
    &I18N::Game::MarketResultNotEnoughWCoin,
};

const wchar_t* const* const GroupNames[] = {
    &I18N::Game::MarketGroup0,  &I18N::Game::MarketGroup1,  &I18N::Game::MarketGroup2,  &I18N::Game::MarketGroup3,
    &I18N::Game::MarketGroup4,  &I18N::Game::MarketGroup5,  &I18N::Game::MarketGroup6,  &I18N::Game::MarketGroup7,
    &I18N::Game::MarketGroup8,  &I18N::Game::MarketGroup9,  &I18N::Game::MarketGroup10, &I18N::Game::MarketGroup11,
    &I18N::Game::MarketGroup12, &I18N::Game::MarketGroup13, &I18N::Game::MarketGroup14, &I18N::Game::MarketGroup15,
};
} // namespace

const wchar_t* ResultText(Result result)
{
    const auto index = static_cast<std::size_t>(result);
    if (index >= std::size(ResultTexts))
        return I18N::Game::MarketResultFailed;

    return *ResultTexts[index];
}

std::wstring FormatTimeLeft(std::uint32_t minutes)
{
    wchar_t text[32] = {};
    if (minutes >= MinutesPerDay)
        mu_swprintf(text, L"%ud %02uh", minutes / MinutesPerDay, (minutes % MinutesPerDay) / MinutesPerHour);
    else if (minutes >= MinutesPerHour)
        mu_swprintf(text, L"%uh %02um", minutes / MinutesPerHour, minutes % MinutesPerHour);
    else
        mu_swprintf(text, L"%um", minutes);
    return text;
}

std::wstring FormatAmount(std::int64_t amount)
{
    wchar_t text[64] = {};
    ConvertGold64(amount, text);
    return text;
}

std::wstring CurrencyName(std::uint8_t group, std::uint16_t number)
{
    if (group == GameLogic::Market::ZenGroup)
        return L"Zen";

    if (group == GameLogic::Market::WCoinGroup)
        return L"W Coin";

    return GetItemNameText(group * MAX_ITEM_INDEX + number, 0);
}

std::wstring ShortCurrencyName(std::uint8_t group, std::uint16_t number)
{
    struct ShortName
    {
        std::uint8_t group;
        std::uint16_t number;
        const wchar_t* const* text;
    };
    // The jewels a price takes (OpenMU MarketRules' price items).
    static const ShortName ShortNames[] = {
        {14, 13, &I18N::Game::MarketShortBless},    {14, 14, &I18N::Game::MarketShortSoul},
        {12, 15, &I18N::Game::MarketShortChaos},    {14, 16, &I18N::Game::MarketShortLife},
        {14, 22, &I18N::Game::MarketShortCreation},
    };
    for (const ShortName& name : ShortNames)
    {
        if (name.group == group && name.number == number)
            return *name.text;
    }

    return CurrencyName(group, number);
}

std::wstring FormatListingPrice(const GameLogic::Market::Price& price, const GameLogic::Market::Price& price2)
{
    std::wstring text = FormatAmount(price.amount) + L" " + ShortCurrencyName(price.group, price.number);
    if (price2.IsSet())
        text += L" + " + FormatAmount(price2.amount) + L" " + ShortCurrencyName(price2.group, price2.number);
    return text;
}

std::wstring FormatPrice(std::int64_t amount, std::uint8_t group, std::uint16_t number)
{
    return FormatAmount(amount) + L" " + CurrencyName(group, number);
}

std::wstring FormatPrice(const GameLogic::Market::Price& price)
{
    return FormatPrice(price.amount, price.group, price.number);
}

const wchar_t* GroupName(int group)
{
    if (group < 0 || group >= static_cast<int>(std::size(GroupNames)))
        return I18N::Game::MarketAllItems;

    return *GroupNames[group];
}

bool MakeItem(std::span<const std::uint8_t> itemData, ITEM& item)
{
    if (itemData.size() < MinimumItemLength)
        return false;

    FillItemFromParameters(item, ParseItemData(itemData));
    return true;
}

std::wstring ItemLabel(const ITEM& item)
{
    return GetItemNameText(item.Type, item.Level, &item);
}

} // namespace UI::Market
