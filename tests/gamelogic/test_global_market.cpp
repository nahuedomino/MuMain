#include "stdafx.h"
#include "doctest.h"

#include "GameLogic/Market/GlobalMarketPackets.h"
#include "GameLogic/Market/GlobalMarketState.h"
#include "GameLogic/Market/MarketPricing.h"
#include "GameLogic/Market/RequestPacer.h"
#include "I18N/All.h"
#include "UI/Market/MarketTexts.h"

#include <array>
#include <cstring>
#include <initializer_list>
#include <utility>
#include <set>
#include <string>
#include <vector>

using namespace GameLogic::Market;

namespace
{
using Bytes = std::vector<std::uint8_t>;

// Writes a server answer as OpenMU's GlobalMarketPackets.Finish() does: C2, big endian length, FA, sub code, body.
class ServerPacket
{
public:
    explicit ServerPacket(std::uint8_t subCode) : m_bytes{0xC2, 0, 0, 0xFA, subCode} {}

    ServerPacket& Byte(std::uint8_t value)
    {
        m_bytes.push_back(value);
        return *this;
    }

    ServerPacket& Little(std::uint64_t value, int count)
    {
        for (int i = 0; i < count; ++i)
            m_bytes.push_back(static_cast<std::uint8_t>(value >> (8 * i)));
        return *this;
    }

    ServerPacket& Id(std::uint8_t first)
    {
        for (std::uint8_t i = 0; i < ListingIdLength; ++i)
            m_bytes.push_back(static_cast<std::uint8_t>(first + i));
        return *this;
    }

    ServerPacket& Name(const std::string& name)
    {
        for (std::size_t i = 0; i < SellerNameLength; ++i)
            m_bytes.push_back(i < name.size() ? static_cast<std::uint8_t>(name[i]) : 0);
        return *this;
    }

    ServerPacket& Item(const Bytes& item)
    {
        m_bytes.push_back(static_cast<std::uint8_t>(item.size()));
        m_bytes.insert(m_bytes.end(), item.begin(), item.end());
        return *this;
    }

    ServerPacket& Row(std::uint8_t idStart, std::uint32_t price, std::uint8_t group, std::uint16_t number,
                      std::uint32_t minutes, const std::string& seller, const Bytes& item)
    {
        return Id(idStart).Little(price, 4).Byte(group).Little(number, 2).Little(minutes, 4).Name(seller).Item(item);
    }

    Bytes Finish() const
    {
        Bytes packet = m_bytes;
        packet[1] = static_cast<std::uint8_t>(packet.size() >> 8);
        packet[2] = static_cast<std::uint8_t>(packet.size());
        return packet;
    }

private:
    Bytes m_bytes;
};

// A Kris +7 with luck (group 0, number 1), as the inventory packets carry it.
const Bytes Kris = {0x00, 0x01, 7 << 3, 0x20, 0x04};
// An excellent item with an option byte (the 5 byte header, the option and the excellent flags).
const Bytes ExcellentSword = {0x00, 0x05, 0x00, 0x30, 0x03, 0x12, 0x3F};

// At the clerk by default: collecting and listing.
Bytes OpenPacket(std::uint8_t flags = OpenAtClerk | OpenCanList, int wCoinAllowed = -1)
{
    ServerPacket packet(0x06);
    packet.Byte(flags).Byte(1).Little(10000, 4).Byte(5).Little(72, 2).Byte(10).Byte(5);
    const std::initializer_list<std::pair<int, int>> priceItems = {{14, 13}, {14, 14}, {12, 15}, {14, 16}, {14, 22}};
    for (const auto& [group, number] : priceItems)
        packet.Byte(static_cast<std::uint8_t>(group)).Little(static_cast<std::uint16_t>(number), 2);
    // -1: an older server without the W Coin fields.
    if (wCoinAllowed >= 0)
        packet.Byte(static_cast<std::uint8_t>(wCoinAllowed)).Byte(10).Little(10, 4).Little(100000, 4);
    return packet.Finish();
}

OpenInfo Rules()
{
    return *ParseOpen(OpenPacket());
}
} // namespace

TEST_CASE("The market opening gives the rules and the price items [market][packets]")
{
    const auto info = ParseOpen(OpenPacket());
    REQUIRE(info.has_value());
    CHECK(info->atClerk);
    CHECK(info->canList);
    CHECK(info->feePercent == 1);
    CHECK(info->minimumFee == 10000);
    CHECK(info->taxPercent == 5);
    CHECK(info->durationHours == 72);
    CHECK(info->maximumListings == 10);
    REQUIRE(info->priceItems.size() == 5);
    CHECK(info->priceItems[0].group == 14);
    CHECK(info->priceItems[0].number == 13);
    CHECK(info->priceItems[2].group == 12);
    CHECK(info->priceItems[2].number == 15);
    CHECK(info->priceItems[4].number == 22);
}

TEST_CASE("W Coin is the last price item when the server allows it [market][packets][wcoin]")
{
    const auto allowed = ParseOpen(OpenPacket(OpenAtClerk | OpenCanList, 1));
    REQUIRE(allowed.has_value());
    CHECK(allowed->wCoinAllowed);
    CHECK(allowed->wCoinTaxPercent == 10);
    CHECK(allowed->minimumWCoinPrice == 10);
    CHECK(allowed->maximumWCoinPrice == 100000);
    REQUIRE(allowed->priceItems.size() == 6);
    CHECK(allowed->priceItems[5].group == WCoinGroup);

    const auto off = ParseOpen(OpenPacket(OpenAtClerk | OpenCanList, 0));
    REQUIRE(off.has_value());
    CHECK_FALSE(off->wCoinAllowed);
    CHECK(off->priceItems.size() == 5);

    const auto older = ParseOpen(OpenPacket());
    REQUIRE(older.has_value());
    CHECK_FALSE(older->wCoinAllowed);
    CHECK(older->priceItems.size() == 5);

    // 10 % of W Coin prices, rounded down; zen keeps 5 %; the minimum fee in Zen.
    const OpenInfo rules = *allowed;
    CHECK(Payout(rules, Price{1009, WCoinGroup, 0}) == 909);
    CHECK(Payout(rules, Price{1009, ZenGroup, 0}) == 959);
    CHECK(ListingFee(rules, Price{500, WCoinGroup, 0}) == 10000);
    CHECK(UI::Market::FormatPrice(Price{450, WCoinGroup, 0}) == L"450 W Coin");
    CHECK(UI::Market::FormatListingPrice(Price{500, WCoinGroup, 0}, Price{1000000, ZenGroup, 0}) ==
          L"500 W Coin + 1,000,000 Zen");
}

TEST_CASE("The market opening tells apart the clerk and listing from anywhere [market][packets]")
{
    // The Y key away from the clerk on a server that lets players list from anywhere.
    const auto anywhere = ParseOpen(OpenPacket(OpenCanList));
    REQUIRE(anywhere.has_value());
    CHECK_FALSE(anywhere->atClerk);
    CHECK(anywhere->canList);

    // Away from the clerk on a server that lists only at the clerk.
    const auto searchOnly = ParseOpen(OpenPacket(0));
    REQUIRE(searchOnly.has_value());
    CHECK_FALSE(searchOnly->atClerk);
    CHECK_FALSE(searchOnly->canList);

    // At the clerk on a server that lists only there: the clerk's flag alone, other bits ignored.
    const auto clerkOnly = ParseOpen(OpenPacket(OpenAtClerk | 0x80));
    REQUIRE(clerkOnly.has_value());
    CHECK(clerkOnly->atClerk);
    CHECK_FALSE(clerkOnly->canList);
}

TEST_CASE("A search page gives its rows with prices, sellers, times and items [market][packets]")
{
    const Bytes packet = ServerPacket(0x07)
                             .Little(2, 2)
                             .Little(45, 4)
                             .Byte(2)
                             .Row(1, 1500000, ZenGroup, 0, 4300, "Seller", Kris)
                             .Row(100, 12, 14, 13, 5, "TenLetters", ExcellentSword)
                             .Finish();

    const auto page = ParsePage(packet);
    REQUIRE(page.has_value());
    CHECK(page->page == 2);
    CHECK(page->total == 45);
    REQUIRE(page->rows.size() == 2);

    const Listing& zen = page->rows[0];
    CHECK(zen.id[0] == 1);
    CHECK(zen.id[15] == 16);
    CHECK(zen.price.amount == 1500000);
    CHECK(zen.price.IsZen());
    CHECK(zen.minutesLeft == 4300);
    CHECK(zen.seller == "Seller");
    CHECK(zen.item == Kris);

    const Listing& jewels = page->rows[1];
    CHECK(jewels.id[0] == 100);
    CHECK(jewels.price.amount == 12);
    CHECK_FALSE(jewels.price.IsZen());
    CHECK(jewels.price.group == 14);
    CHECK(jewels.price.number == 13);
    CHECK(jewels.seller == "TenLetters");
    CHECK(jewels.item == ExcellentSword);
}

TEST_CASE("A search page marks the viewer's own listings after its rows [market][packets]")
{
    const auto page = [](std::initializer_list<std::uint8_t> ownBytes)
    {
        ServerPacket packet(0x07);
        packet.Little(0, 2).Little(3, 4).Byte(3);
        for (std::uint8_t id = 1; id <= 3; ++id)
            packet.Row(id, 10, ZenGroup, 0, 60, "A", Kris);
        for (const std::uint8_t own : ownBytes)
            packet.Byte(own);
        return ParsePage(packet.Finish());
    };

    const auto marked = page({0, 1, 0});
    REQUIRE(marked.has_value());
    REQUIRE(marked->rows.size() == 3);
    CHECK_FALSE(marked->rows[0].own);
    CHECK(marked->rows[1].own);
    CHECK_FALSE(marked->rows[2].own);

    // An older server sends no marks: the page still parses and no row is the viewer's.
    const auto older = page({});
    REQUIRE(older.has_value());
    REQUIRE(older->rows.size() == 3);
    CHECK_FALSE(older->rows[0].own);
    CHECK_FALSE(older->rows[1].own);
    CHECK_FALSE(older->rows[2].own);

    // Cut marks: the rows that have one keep it.
    const auto cut = page({1});
    REQUIRE(cut.has_value());
    CHECK(cut->rows[0].own);
    CHECK_FALSE(cut->rows[1].own);

    // Only 1 means own.
    const auto other = page({2, 1, 0});
    REQUIRE(other.has_value());
    CHECK_FALSE(other->rows[0].own);
    CHECK(other->rows[1].own);
}

TEST_CASE("A page and the own listings give each row's second price part after the rows [market][packets]")
{
    // A page: the rows, the own marks, then 7 bytes a row (price, group, number; 0 = no second part).
    const auto page = ParsePage(ServerPacket(0x07)
                                    .Little(0, 2)
                                    .Little(2, 4)
                                    .Byte(2)
                                    .Row(1, 1, 12, 15, 60, "A", Kris)
                                    .Row(2, 3, 14, 13, 60, "B", Kris)
                                    .Byte(0)
                                    .Byte(1)
                                    .Little(5000000, 4)
                                    .Byte(ZenGroup)
                                    .Little(0, 2)
                                    .Little(0, 4)
                                    .Byte(ZenGroup)
                                    .Little(0, 2)
                                    .Finish());
    REQUIRE(page.has_value());
    REQUIRE(page->rows.size() == 2);
    CHECK(page->rows[0].price2.IsSet());
    CHECK(page->rows[0].price2.amount == 5000000);
    CHECK(page->rows[0].price2.IsZen());
    CHECK(page->rows[1].own);
    CHECK_FALSE(page->rows[1].price2.IsSet());

    // The own listings: the rows, then the same 7 bytes a row.
    const auto own = ParseOwnListings(
        ServerPacket(0x08).Byte(1).Row(7, 1, 14, 13, 60, "Me", Kris).Little(2, 4).Byte(14).Little(14, 2).Finish());
    REQUIRE(own.has_value());
    REQUIRE(own->size() == 1);
    CHECK((*own)[0].price2.amount == 2);
    CHECK((*own)[0].price2.group == 14);
    CHECK((*own)[0].price2.number == 14);

    // An older server sends no second parts: none.
    const auto older = ParseOwnListings(ServerPacket(0x08).Byte(1).Row(7, 1, 14, 13, 60, "Me", Kris).Finish());
    REQUIRE(older.has_value());
    CHECK_FALSE((*older)[0].price2.IsSet());
}

TEST_CASE("The own listings are rows without a page [market][packets]")
{
    const auto none = ParseOwnListings(ServerPacket(0x08).Byte(0).Finish());
    REQUIRE(none.has_value());
    CHECK(none->empty());

    const auto one = ParseOwnListings(ServerPacket(0x08).Byte(1).Row(7, 250000, ZenGroup, 0, 60, "Me", Kris).Finish());
    REQUIRE(one.has_value());
    REQUIRE(one->size() == 1);
    CHECK((*one)[0].price.amount == 250000);
    CHECK((*one)[0].seller == "Me");
}

TEST_CASE("The collection box gives the credits per currency and the returned items [market][packets]")
{
    const std::int64_t bigZen = 5'000'000'000LL;
    const Bytes packet = ServerPacket(0x09)
                             .Byte(2)
                             .Byte(ZenGroup)
                             .Little(0, 2)
                             .Little(static_cast<std::uint64_t>(bigZen), 8)
                             .Byte(14)
                             .Little(13, 2)
                             .Little(19, 8)
                             .Byte(2)
                             .Id(1)
                             .Byte(2)
                             .Item(Kris)
                             .Id(50)
                             .Byte(3)
                             .Item(ExcellentSword)
                             .Finish();

    const auto collection = ParseCollection(packet);
    REQUIRE(collection.has_value());
    REQUIRE(collection->credits.size() == 2);
    CHECK(collection->credits[0].group == ZenGroup);
    CHECK(collection->credits[0].amount == bigZen);
    CHECK(collection->credits[1].group == 14);
    CHECK(collection->credits[1].number == 13);
    CHECK(collection->credits[1].amount == 19);
    REQUIRE(collection->returned.size() == 2);
    CHECK(collection->returned[0].status == ReturnStatus::Cancelled);
    CHECK(collection->returned[0].item == Kris);
    CHECK(collection->returned[1].id[0] == 50);
    CHECK(collection->returned[1].status == ReturnStatus::Expired);
    CHECK(collection->returned[1].item == ExcellentSword);

    // An item this account bought waits here too (status 5).
    const auto bought = ParseCollection(ServerPacket(0x09).Byte(0).Byte(1).Id(60).Byte(5).Item(Kris).Finish());
    REQUIRE(bought.has_value());
    CHECK(bought->credits.empty());
    REQUIRE(bought->returned.size() == 1);
    CHECK(bought->returned[0].status == ReturnStatus::Bought);
    CHECK(bought->returned[0].item == Kris);
    CHECK(bought->sales.empty());

    // MU Volta: after the returned items, the sales behind the payments (item, buyer, amounts per currency).
    const auto withSales = ParseCollection(ServerPacket(0x09)
                                               .Byte(1)
                                               .Byte(ZenGroup)
                                               .Little(0, 2)
                                               .Little(4'750'000, 8)
                                               .Byte(0)
                                               .Byte(1)
                                               .Item(Kris)
                                               .Name("Guru")
                                               .Byte(2)
                                               .Byte(ZenGroup)
                                               .Little(0, 2)
                                               .Little(4'750'000, 8)
                                               .Byte(14)
                                               .Little(13, 2)
                                               .Little(3, 8)
                                               .Finish());
    REQUIRE(withSales.has_value());
    REQUIRE(withSales->sales.size() == 1);
    CHECK(withSales->sales[0].item == Kris);
    CHECK(withSales->sales[0].buyer == "Guru");
    REQUIRE(withSales->sales[0].amounts.size() == 2);
    CHECK(withSales->sales[0].amounts[0].group == ZenGroup);
    CHECK(withSales->sales[0].amounts[0].amount == 4'750'000);
    CHECK(withSales->sales[0].amounts[1].group == 14);
    CHECK(withSales->sales[0].amounts[1].number == 13);
    CHECK(withSales->sales[0].amounts[1].amount == 3);
}

TEST_CASE("The result and the sold notice [market][packets]")
{
    for (std::uint8_t code = 0; code <= static_cast<std::uint8_t>(Result::Failed); ++code)
    {
        const auto result = ParseResult(ServerPacket(0x0A).Byte(code).Finish());
        REQUIRE(result.has_value());
        CHECK(static_cast<std::uint8_t>(*result) == code);
    }

    const auto sold = ParseSold(
        ServerPacket(0x0B).Little(1000000, 4).Byte(ZenGroup).Little(0, 2).Little(950000, 4).Item(Kris).Finish());
    REQUIRE(sold.has_value());
    CHECK(sold->price.amount == 1000000);
    CHECK(sold->price.IsZen());
    CHECK(sold->payout == 950000);
    CHECK(sold->item == Kris);
    CHECK_FALSE(sold->price2.IsSet()); // an older server: no second part

    // After the item: the second part and its payout.
    const auto two = ParseSold(ServerPacket(0x0B)
                                   .Little(1, 4)
                                   .Byte(12)
                                   .Little(15, 2)
                                   .Little(1, 4)
                                   .Item(Kris)
                                   .Little(5000000, 4)
                                   .Byte(ZenGroup)
                                   .Little(0, 2)
                                   .Little(4750000, 4)
                                   .Finish());
    REQUIRE(two.has_value());
    CHECK(two->price.group == 12);
    CHECK(two->price2.amount == 5000000);
    CHECK(two->price2.IsZen());
    CHECK(two->payout2 == 4750000);
}

TEST_CASE("Cut, foreign and overlong packets are refused [market][packets]")
{
    Bytes page = ServerPacket(0x07).Little(0, 2).Little(1, 4).Byte(1).Row(1, 10, ZenGroup, 0, 1, "A", Kris).Finish();
    Bytes cut(page.begin(), page.end() - 1);
    cut[2] = static_cast<std::uint8_t>(cut.size());
    CHECK_FALSE(ParsePage(cut).has_value());

    // The header promises more bytes than arrived.
    Bytes overlong = page;
    overlong[2] = static_cast<std::uint8_t>(overlong[2] + 1);
    CHECK_FALSE(ParsePage(overlong).has_value());

    // Another answer, or another code.
    CHECK_FALSE(ParseOwnListings(page).has_value());
    Bytes otherCode = page;
    otherCode[3] = 0xF3;
    CHECK_FALSE(ParsePage(otherCode).has_value());
    CHECK_FALSE(GetResponseType(otherCode).has_value());
    CHECK_FALSE(GetResponseType(ServerPacket(0x05).Finish()).has_value());

    CHECK_FALSE(ParseResult(ServerPacket(0x0A).Finish()).has_value());
    CHECK_FALSE(ParseOpen(ServerPacket(0x06).Byte(1).Finish()).has_value());
    CHECK(GetResponseType(page) == ResponseType::Page);
}

TEST_CASE("The requests are C1 FB packets with little endian payloads [market][packets]")
{
    CHECK(BuildRequest(RequestType::Open) == Bytes{0xC1, 0x04, 0xFB, 0x01});
    CHECK(BuildRequest(RequestType::OwnListings) == Bytes{0xC1, 0x04, 0xFB, 0x05});
    CHECK(BuildRequest(RequestType::Collection) == Bytes{0xC1, 0x04, 0xFB, 0x07});
    CHECK(BuildRequest(RequestType::Collect) == Bytes{0xC1, 0x04, 0xFB, 0x08});

    SearchQuery query;
    query.page = 0x0102;
    query.sort = Sort::PriceDescending;
    query.groupMask = 1 << 14;
    query.classNumber = 4;
    query.minimumRequiredLevel = 0x0150;
    query.maximumRequiredLevel = 400;
    query.minimumItemLevel = 9;
    query.flags = OnlyExcellent | OnlyLuck;
    query.currency = CurrencyFilter::Items;
    query.name = "Bless";
    const Bytes expected = {0xC1, 23,   0xFB, 0x02, 0x02, 0x01, 2,   0x00, 0x40, 4,   0x50, 0x01,
                            0x90, 0x01, 9,    9,    2,    5,    'B', 'l',  'e',  's', 's'};
    CHECK(BuildSearchRequest(query) == expected);

    const Bytes anything = BuildSearchRequest(SearchQuery{});
    CHECK(anything == Bytes{0xC1, 18, 0xFB, 0x02, 0, 0, 0, 0, 0, AnyClass, 0, 0, 0, 0, 0, 0, 0, 0});

    // slot, price, group, number, the flags (1 = announce with /post), then the second part, always (0 = none).
    CHECK(BuildListRequest(14, Price{2000000000u, ZenGroup, 0}) ==
          Bytes{0xC1, 20, 0xFB, 0x03, 14, 0x00, 0x94, 0x35, 0x77, 0xFF, 0, 0, 0, 0, 0, 0, 0, 0xFF, 0, 0});
    CHECK(BuildListRequest(20, Price{30, 14, 22}) ==
          Bytes{0xC1, 20, 0xFB, 0x03, 20, 30, 0, 0, 0, 14, 22, 0, 0, 0, 0, 0, 0, 0xFF, 0, 0});
    CHECK(BuildListRequest(20, Price{30, 14, 22}, true) ==
          Bytes{0xC1, 20, 0xFB, 0x03, 20, 30, 0, 0, 0, 14, 22, 0, 1, 0, 0, 0, 0, 0xFF, 0, 0});
    // 1 Chaos + 5,000,000 zen.
    CHECK(BuildListRequest(20, Price{1, 12, 15}, false, Price{5000000, ZenGroup, 0}) ==
          Bytes{0xC1, 20, 0xFB, 0x03, 20, 1, 0, 0, 0, 12, 15, 0, 0, 0x40, 0x4B, 0x4C, 0x00, 0xFF, 0, 0});

    ListingId id{};
    for (std::uint8_t i = 0; i < ListingIdLength; ++i)
        id[i] = static_cast<std::uint8_t>(0xA0 + i);
    // The id, the shown price and the shown second part (0 for none).
    const Bytes buy = BuildBuyRequest(id, 1500000);
    REQUIRE(buy.size() == 28);
    CHECK(buy[1] == 28);
    CHECK(buy[3] == 0x04);
    CHECK(std::memcmp(buy.data() + 4, id.data(), id.size()) == 0);
    CHECK(Bytes(buy.begin() + 20, buy.end()) == Bytes{0x60, 0xE3, 0x16, 0x00, 0, 0, 0, 0});
    const Bytes buyTwo = BuildBuyRequest(id, 1, 5000000);
    CHECK(Bytes(buyTwo.begin() + 20, buyTwo.end()) == Bytes{1, 0, 0, 0, 0x40, 0x4B, 0x4C, 0x00});

    const Bytes cancel = BuildCancelRequest(id);
    REQUIRE(cancel.size() == 20);
    CHECK(cancel[3] == 0x06);
    CHECK(cancel[19] == 0xAF);
}

TEST_CASE("The UI language goes out as C1 06 FB 10 and its two letter code [market][packets][language]")
{
    CHECK(BuildLanguageRequest("en") == Bytes{0xC1, 0x06, 0xFB, 0x10, 'e', 'n'});
    CHECK(BuildLanguageRequest("es") == Bytes{0xC1, 0x06, 0xFB, 0x10, 'e', 's'});
    CHECK(BuildLanguageRequest("zh-TW") == Bytes{0xC1, 0x06, 0xFB, 0x10, 'z', 'h'});
    CHECK(BuildLanguageRequest("") == Bytes{0xC1, 0x06, 0xFB, 0x10, 'e', 'n'});
}

TEST_CASE("Every UI locale maps to its ISO 639-1 code, anything else to English [market][language]")
{
    using Code = std::array<char, 2>;
    CHECK(ToLanguageCode("en") == Code{'e', 'n'});
    CHECK(ToLanguageCode("es") == Code{'e', 's'});
    CHECK(ToLanguageCode("pt") == Code{'p', 't'});
    CHECK(ToLanguageCode("zh-CN") == Code{'z', 'h'});
    CHECK(ToLanguageCode("PT_br") == Code{'p', 't'});
    CHECK(ToLanguageCode("") == Code{'e', 'n'});
    CHECK(ToLanguageCode("e") == Code{'e', 'n'});
    CHECK(ToLanguageCode("fil") == Code{'e', 'n'});
    CHECK(ToLanguageCode("1x") == Code{'e', 'n'});

    // Every locale this build has gives two lower case letters.
    for (const char* locale : I18N::GetAvailableLocales())
    {
        const std::string_view name(locale);
        const Code code = ToLanguageCode(name);
        CAPTURE(name);
        CHECK(code[0] == name[0]);
        CHECK(code[1] == name[1]);
    }
}

TEST_CASE("The name filter sends ASCII only, at most 20 characters [market][packets]")
{
    CHECK(ToNameFilter("Joya de la Creación") == "Joya de la Creacin");
    CHECK(ToNameFilter("Excellent Dragon Armor of the Night") == "Excellent Dragon Arm");
    CHECK(ToNameFilter("tab\there") == "tabhere");
    CHECK(ToNameFilter("").empty());
}

TEST_CASE("The listing fee, tax and payout follow the server's rules [market][pricing]")
{
    const OpenInfo rules = Rules();

    // 1 %, rounded up, at least 10,000 Zen.
    CHECK(ListingFee(rules, Price{100000, ZenGroup, 0}) == 10000);
    CHECK(ListingFee(rules, Price{2000000, ZenGroup, 0}) == 20000);
    CHECK(ListingFee(rules, Price{2000001, ZenGroup, 0}) == 20001);
    CHECK(ListingFee(rules, Price{2000000000u, ZenGroup, 0}) == 20000000);
    // A price in jewels pays the minimum fee.
    CHECK(ListingFee(rules, Price{500, 14, 13}) == 10000);
    // Two parts: 1% of the zen part, at least the minimum; the minimum alone without a zen part.
    CHECK(ListingFee(rules, Price{1, 12, 15}, Price{5000000, ZenGroup, 0}) == 50000);
    CHECK(ListingFee(rules, Price{1, 12, 15}, Price{100000, ZenGroup, 0}) == 10000);
    CHECK(ListingFee(rules, Price{1, 14, 13}, Price{1, 14, 14}) == 10000);
    CHECK(ListingFee(rules, Price{3000000, ZenGroup, 0}, Price{0, ZenGroup, 0}) == 30000);

    // 5 %, rounded down; under 20 jewels no tax.
    CHECK(SalesTax(rules, Price{1000000, ZenGroup, 0}) == 50000);
    CHECK(Payout(rules, Price{1000000, ZenGroup, 0}) == 950000);
    CHECK(SalesTax(rules, Price{19, 14, 13}) == 0);
    CHECK(Payout(rules, Price{19, 14, 13}) == 19);
    CHECK(Payout(rules, Price{40, 14, 13}) == 38);
}

TEST_CASE("Market requests go out one at a time, the newer of the same kind replacing the queued one [market][pacer]")
{
    using namespace std::chrono_literals;
    RequestPacer pacer(350ms);
    const auto start = RequestPacer::Clock::time_point{} + 10s;

    CHECK_FALSE(pacer.Next(start).has_value());

    SearchQuery first;
    first.page = 1;
    SearchQuery second;
    second.page = 2;
    pacer.Enqueue(BuildRequest(RequestType::Open));
    pacer.Enqueue(BuildSearchRequest(first));
    pacer.Enqueue(BuildSearchRequest(second));

    const auto open = pacer.Next(start);
    REQUIRE(open.has_value());
    CHECK((*open)[3] == 0x01);

    // The server drops requests closer than 300 ms.
    CHECK_FALSE(pacer.Next(start + 300ms).has_value());

    const auto search = pacer.Next(start + 350ms);
    REQUIRE(search.has_value());
    CHECK(*search == BuildSearchRequest(second));
    CHECK(pacer.IsEmpty());
    CHECK_FALSE(pacer.Next(start + 2s).has_value());

    // After a pause the next request goes out at once.
    pacer.Enqueue(BuildRequest(RequestType::Collection));
    CHECK(pacer.Next(start + 3s).has_value());
}

TEST_CASE("The market state keeps the latest answer of each kind [market][state]")
{
    MarketState state;
    CHECK(state.Apply(OpenPacket()));
    CHECK(state.rules->atClerk);
    CHECK(state.revision == 1);

    CHECK(state.Apply(ServerPacket(0x0A).Byte(static_cast<std::uint8_t>(Result::PriceChanged)).Finish()));
    CHECK(state.Apply(ServerPacket(0x0A).Byte(static_cast<std::uint8_t>(Result::PriceChanged)).Finish()));
    CHECK(state.lastResult == Result::PriceChanged);
    CHECK(state.resultCount == 2);

    CHECK(state.Apply(ServerPacket(0x08).Byte(0).Finish()));
    CHECK(state.ownListings->empty());

    // A sale changes nothing here; a broken packet neither.
    const std::uint32_t revision = state.revision;
    CHECK_FALSE(
        state.Apply(ServerPacket(0x0B).Little(1, 4).Byte(ZenGroup).Little(0, 2).Little(1, 4).Item(Kris).Finish()));
    CHECK_FALSE(state.Apply(ServerPacket(0x07).Byte(1).Finish()));
    CHECK(state.revision == revision);

    state.ForgetAnswers();
    CHECK_FALSE(state.ownListings.has_value());
    CHECK_FALSE(state.lastResult.has_value());
    CHECK(state.rules.has_value());
    CHECK(state.revision == revision + 1);
}

TEST_CASE("The market texts: time left, amounts and one message per result [market][texts]")
{
    CHECK(UI::Market::FormatTimeLeft(0) == L"0m");
    CHECK(UI::Market::FormatTimeLeft(45) == L"45m");
    CHECK(UI::Market::FormatTimeLeft(200) == L"3h 20m");
    CHECK(UI::Market::FormatTimeLeft(72 * 60) == L"3d 00h");
    CHECK(UI::Market::FormatTimeLeft(4300) == L"2d 23h");

    CHECK(UI::Market::FormatAmount(950) == L"950");
    CHECK(UI::Market::FormatAmount(1500000) == L"1,500,000");
    CHECK(UI::Market::FormatAmount(5'000'000'000LL) == L"5,000,000,000");
    CHECK(UI::Market::FormatPrice(1500000, ZenGroup, 0) == L"1,500,000 Zen");

    std::set<std::wstring> messages;
    for (std::uint8_t code = 0; code <= static_cast<std::uint8_t>(Result::NotEnoughWCoin); ++code)
    {
        const wchar_t* text = UI::Market::ResultText(static_cast<Result>(code));
        REQUIRE(text != nullptr);
        CHECK(std::wstring(text).size() > 0);
        messages.insert(text);
    }
    CHECK(messages.size() == static_cast<std::size_t>(Result::NotEnoughWCoin) + 1);
    CHECK(std::wstring(UI::Market::ResultText(static_cast<Result>(200))) == I18N::Game::MarketResultFailed);

    CHECK(std::wstring(UI::Market::GroupName(-1)) == I18N::Game::MarketAllItems);
    CHECK(std::wstring(UI::Market::GroupName(14)) == I18N::Game::MarketGroup14);
}

TEST_CASE("The search page is asked again after the market changed [market][state]")
{
    for (const Action action : {Action::Buy, Action::List, Action::Cancel, Action::Collect})
    {
        CHECK(ChangesSearch(action, Result::Success));
        CHECK_FALSE(ChangesSearch(action, Result::NotEnoughZen));
    }

    // A buy that found the row gone or changed: the page as it is now.
    CHECK(ChangesSearch(Action::Buy, Result::ListingNotAvailable));
    CHECK(ChangesSearch(Action::Buy, Result::PriceChanged));
    CHECK_FALSE(ChangesSearch(Action::Cancel, Result::ListingNotAvailable));

    // A result nobody in the window asked for.
    CHECK_FALSE(ChangesSearch(Action::None, Result::Success));
}

TEST_CASE("An empty page past the first gives way to the one before [market][state]")
{
    Page page;
    page.page = 2;
    page.total = 40; // pages 0 and 1
    CHECK(PageInsteadOfEmpty(page) == std::optional<std::uint16_t>(1));

    // Far past the end: the last page with rows.
    page.page = 5;
    CHECK(PageInsteadOfEmpty(page) == std::optional<std::uint16_t>(1));

    // Nothing left at all: the first page.
    page.total = 0;
    CHECK(PageInsteadOfEmpty(page) == std::optional<std::uint16_t>(0));

    // The first page stays, even empty; a page with rows stays.
    page.page = 0;
    CHECK_FALSE(PageInsteadOfEmpty(page).has_value());
    page.page = 1;
    page.total = 21;
    page.rows.resize(1);
    CHECK_FALSE(PageInsteadOfEmpty(page).has_value());
}

TEST_CASE("A sale refreshes an open window and prints nothing itself [market][state]")
{
    // The server sends the seller its own system message about the sale; the client only refreshes.
    CHECK(RequestsAfterSale(false, false).empty());
    CHECK(RequestsAfterSale(false, true).empty());
    CHECK(RequestsAfterSale(true, false) == std::vector<RequestType>{RequestType::OwnListings});
    CHECK(RequestsAfterSale(true, true) == std::vector<RequestType>{RequestType::OwnListings, RequestType::Collection});
}

TEST_CASE("A listing's price reads as its parts with the short currency names [market][texts]")
{
    const std::wstring bless = I18N::Game::MarketShortBless;
    const std::wstring soul = I18N::Game::MarketShortSoul;
    const std::wstring chaos = I18N::Game::MarketShortChaos;
    CHECK(UI::Market::ShortCurrencyName(14, 13) == bless);
    CHECK(UI::Market::ShortCurrencyName(12, 15) == chaos);
    CHECK(UI::Market::ShortCurrencyName(ZenGroup, 0) == L"Zen");

    CHECK(UI::Market::FormatListingPrice(Price{1, 14, 13}, Price{1, 14, 14}) == L"1 " + bless + L" + 1 " + soul);
    CHECK(UI::Market::FormatListingPrice(Price{1, 12, 15}, Price{5000000, ZenGroup, 0}) ==
          L"1 " + chaos + L" + 5,000,000 Zen");
    // No second part.
    CHECK(UI::Market::FormatListingPrice(Price{1500000, ZenGroup, 0}, Price{}) == L"1,500,000 Zen");
}
