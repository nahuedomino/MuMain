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

// "[Market] You sold Kris +7 for 1,000,000 Zen. Collect 950,000 Zen at the market clerk."
[[nodiscard]] std::wstring SoldNoticeText(const GameLogic::Market::SoldNotice& notice);
} // namespace UI::Market
