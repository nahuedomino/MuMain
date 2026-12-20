#pragma once

#include "GameLogic/Market/GlobalMarketPackets.h"

#include <cstdint>
#include <span>
#include <string>

typedef struct tagITEM ITEM;

// MU Volta: the texts of the global market window and its chat notices.
namespace UI::Market
{
// The message of a server result (0A); Success reads "Done.".
[[nodiscard]] const wchar_t* ResultText(GameLogic::Market::Result result);

// "2d 05h", "3h 20m", "45m".
[[nodiscard]] std::wstring FormatTimeLeft(std::uint32_t minutes);

// "1,500,000".
[[nodiscard]] std::wstring FormatAmount(std::int64_t amount);

// "Zen", or the price item's name ("Jewel of Bless").
[[nodiscard]] std::wstring CurrencyName(std::uint8_t group, std::uint16_t number);

// "Zen", or the price item's short name ("Bless", "Chaos"; the full item name for a jewel without one).
[[nodiscard]] std::wstring ShortCurrencyName(std::uint8_t group, std::uint16_t number);

// A listing's price with the short currency names, both parts in the server's order: "1 Bless + 1 Soul",
// "1 Chaos + 5,000,000 Zen", "1,500,000 Zen". price2 with amount 0 is no second part.
[[nodiscard]] std::wstring FormatListingPrice(const GameLogic::Market::Price& price,
                                              const GameLogic::Market::Price& price2);

// "1,500,000 Zen", "5 Jewel of Bless".
[[nodiscard]] std::wstring FormatPrice(std::int64_t amount, std::uint8_t group, std::uint16_t number);
[[nodiscard]] std::wstring FormatPrice(const GameLogic::Market::Price& price);

// The category name of an item group (0-15), as the search's category filter names it.
[[nodiscard]] const wchar_t* GroupName(int group);

// The item of the market's item bytes (as the inventory packets carry it), with its stats; false if the bytes are
// too short for an item.
bool MakeItem(std::span<const std::uint8_t> itemData, ITEM& item);

// The item's name as the windows write it ("Kris +7").
[[nodiscard]] std::wstring ItemLabel(const ITEM& item);
} // namespace UI::Market
