#pragma once

#include <array>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

// MU Volta: the packets of the global market (OpenMU feat/global-market, GlobalMarketPackets.cs). All numbers are
// little endian. The client asks with C1 <length> FB <sub code> and a payload; the server answers with
// C2 <length, big endian> FA <sub code> and a body. Listing ids are 16 bytes the client only echoes.
namespace GameLogic::Market
{
inline constexpr std::uint8_t RequestCode = 0xFB;
inline constexpr std::uint8_t ResponseCode = 0xFA;

// The group byte of a price or credit in zen (any other value is the group of a price item).
inline constexpr std::uint8_t ZenGroup = 0xFF;
// The price "item" group of W Coin, the account's WCoin C (OpenMU MarketRules.WCoinGroup).
inline constexpr std::uint8_t WCoinGroup = 0xFE;
// The class byte of a search for any class.
inline constexpr std::uint8_t AnyClass = 0xFF;
inline constexpr std::size_t ListingIdLength = 16;
inline constexpr std::size_t SellerNameLength = 10;
inline constexpr std::size_t MaximumNameFilterLength = 20;
// Rows per page of a search.
inline constexpr int PageSize = 20;

enum class RequestType : std::uint8_t
{
    Open = 0x01,
    Search = 0x02,
    List = 0x03,
    Buy = 0x04,
    OwnListings = 0x05,
    Cancel = 0x06,
    Collection = 0x07,
    Collect = 0x08,
    // Not a market request: the UI language of the client, for the server's texts (sent directly, not paced).
    Language = 0x10,
};

enum class ResponseType : std::uint8_t
{
    Open = 0x06,
    Page = 0x07,
    OwnListings = 0x08,
    Collection = 0x09,
    Result = 0x0A,
    Sold = 0x0B,
};

// The server's MarketResult.
enum class Result : std::uint8_t
{
    Success = 0,
    Disabled = 1,
    NotAtClerk = 2,
    Busy = 3,
    CharacterLevelTooLow = 4,
    ItemNotFound = 5,
    ItemNotSellable = 6,
    InvalidPrice = 7,
    CurrencyNotAllowed = 8,
    TooManyListings = 9,
    NotEnoughZen = 10,
    ListingNotAvailable = 11,
    OwnListing = 12,
    PriceChanged = 13,
    NotEnoughItems = 14,
    ExactAmountNotPayable = 15,
    InventoryFull = 16,
    NothingToCollect = 17,
    PartiallyCollected = 18,
    NotOwnListing = 19,
    Failed = 20,
    NotEnoughWCoin = 21,
};

enum class Sort : std::uint8_t
{
    Newest = 0,
    PriceAscending = 1,
    PriceDescending = 2,
};

enum class CurrencyFilter : std::uint8_t
{
    Any = 0,
    Zen = 1,
    Items = 2,
    WCoin = 3,
};

// The flags of a search: only items with all of them.
enum SearchFlag : std::uint8_t
{
    OnlyExcellent = 1,
    OnlyAncient = 2,
    OnlySockets = 4,
    OnlyLuck = 8,
    OnlySkill = 16,
};

// Why a listing came back to the collection box.
enum class ReturnStatus : std::uint8_t
{
    Cancelled = 2,
    Expired = 3,
    // An item this account bought, waiting at the clerk.
    Bought = 5,
};

using ListingId = std::array<std::uint8_t, ListingIdLength>;

// An amount of zen, or of pieces of a price item (a jewel).
struct Price
{
    std::uint32_t amount = 0;
    std::uint8_t group = ZenGroup;
    std::uint16_t number = 0;

    [[nodiscard]] bool IsZen() const
    {
        return group == ZenGroup;
    }

    [[nodiscard]] bool IsWCoin() const
    {
        return group == WCoinGroup;
    }

    // A price's second part: none while its amount is 0.
    [[nodiscard]] bool IsSet() const
    {
        return amount != 0;
    }
};

struct PriceItem
{
    std::uint8_t group = 0;
    std::uint16_t number = 0;
};

// The flags of a listing request (03), its last byte.
enum ListFlag : std::uint8_t
{
    // The server runs the player's /post announcing the item.
    ListAnnounce = 1,
};

// The flags of an opening (06): where the player is and what they may do there.
enum OpenFlag : std::uint8_t
{
    // At the market clerk: collecting works (and the server keeps the NPC dialog open).
    OpenAtClerk = 1,
    // Items can be listed from here (the server may allow it away from the clerk).
    OpenCanList = 2,
};

// The window opens (06): the rules the server applies.
struct OpenInfo
{
    bool atClerk = false;
    bool canList = false;
    std::uint8_t feePercent = 0;
    std::uint32_t minimumFee = 0;
    std::uint8_t taxPercent = 0;
    std::uint16_t durationHours = 0;
    std::uint8_t maximumListings = 0;
    // When W Coin is allowed, ParseOpen adds it as the last price item.
    std::vector<PriceItem> priceItems;
    bool wCoinAllowed = false;
    std::uint8_t wCoinTaxPercent = 0;
    std::uint32_t minimumWCoinPrice = 0;
    std::uint32_t maximumWCoinPrice = 0;
};

// A row of a page (07) or of the own listings (08). `item` holds the item as the inventory packets carry it.
struct Listing
{
    ListingId id{};
    Price price;
    std::uint32_t minutesLeft = 0;
    std::string seller;
    std::vector<std::uint8_t> item;
    // The price's second part, in another currency (the server sends a jewel part first and zen second); amount 0 for
    // none. Sent after the rows (and a page's own marks), 7 bytes a row; missing on an older server.
    Price price2;
    // A listing of the viewer's own account (a page's trailing byte per row; an older server sends none).
    bool own = false;
};

struct Page
{
    std::uint16_t page = 0;
    std::uint32_t total = 0;
    std::vector<Listing> rows;
};

// Proceeds of sales waiting in the collection box, per currency.
struct Credit
{
    std::uint8_t group = ZenGroup;
    std::uint16_t number = 0;
    std::int64_t amount = 0;
};

// An unsold item waiting in the collection box.
struct ReturnedItem
{
    ListingId id{};
    ReturnStatus status = ReturnStatus::Cancelled;
    std::vector<std::uint8_t> item;
};

// A sold item whose payment waits in the collection box: what was sold, to whom, and what is left to collect.
struct Sale
{
    std::vector<std::uint8_t> item;
    std::string buyer;
    // Per currency; two for a price in two currencies.
    std::vector<Credit> amounts;
};

struct Collection
{
    std::vector<Credit> credits;
    std::vector<ReturnedItem> returned;
    // After the returned items; none from an older server.
    std::vector<Sale> sales;
};

// A listing of the player was sold (0B); the payout waits in the collection box.
struct SoldNotice
{
    Price price;
    std::uint32_t payout = 0;
    std::vector<std::uint8_t> item;
    // The second part and its payout; amount 0 for none (also from an older server).
    Price price2;
    std::uint32_t payout2 = 0;
};

struct SearchQuery
{
    std::uint16_t page = 0;
    Sort sort = Sort::Newest;
    // Bit g = item group g; 0 = every group.
    std::uint16_t groupMask = 0;
    // OpenMU's character class number, AnyClass for any.
    std::uint8_t classNumber = AnyClass;
    std::uint16_t minimumRequiredLevel = 0;
    // 0 = no maximum.
    std::uint16_t maximumRequiredLevel = 0;
    std::uint8_t minimumItemLevel = 0;
    std::uint8_t flags = 0;
    CurrencyFilter currency = CurrencyFilter::Any;
    // Part of the item name; only its ASCII characters are sent, at most MaximumNameFilterLength.
    std::string name;
};

// The sub code of a market response (C2 ... FA <sub>), or nothing for another packet.
[[nodiscard]] std::optional<ResponseType> GetResponseType(std::span<const std::uint8_t> packet);

// The responses, from the whole packet (header included); nothing if it is malformed.
[[nodiscard]] std::optional<OpenInfo> ParseOpen(std::span<const std::uint8_t> packet);
[[nodiscard]] std::optional<Page> ParsePage(std::span<const std::uint8_t> packet);
[[nodiscard]] std::optional<std::vector<Listing>> ParseOwnListings(std::span<const std::uint8_t> packet);
[[nodiscard]] std::optional<Collection> ParseCollection(std::span<const std::uint8_t> packet);
[[nodiscard]] std::optional<Result> ParseResult(std::span<const std::uint8_t> packet);
[[nodiscard]] std::optional<SoldNotice> ParseSold(std::span<const std::uint8_t> packet);

// The requests, as whole C1 packets.
[[nodiscard]] std::vector<std::uint8_t> BuildRequest(RequestType type);
[[nodiscard]] std::vector<std::uint8_t> BuildSearchRequest(const SearchQuery& query);
// The flags byte (ListFlag) is always sent: 0 or ListAnnounce.
// The second part (price2) is always sent, amount 0 for none.
[[nodiscard]] std::vector<std::uint8_t> BuildListRequest(std::uint8_t inventorySlot, const Price& price,
                                                         bool announce = false, const Price& price2 = {0, ZenGroup, 0});
// The amounts of both parts the player saw (shownPrice2 0 for none); the server refuses a changed price.
[[nodiscard]] std::vector<std::uint8_t> BuildBuyRequest(const ListingId& id, std::uint32_t shownPrice,
                                                        std::uint32_t shownPrice2 = 0);
[[nodiscard]] std::vector<std::uint8_t> BuildCancelRequest(const ListingId& id);
// C1 06 FB 10 <a> <b>: the ISO 639-1 code of the UI language (ToLanguageCode).
[[nodiscard]] std::vector<std::uint8_t> BuildLanguageRequest(std::string_view locale);

// The ISO 639-1 code of a UI locale (I18N::GetAvailableLocales): its first two letters, lower case ("es" for "es",
// "zh" for "zh-CN"); "en" for anything else.
[[nodiscard]] std::array<char, 2> ToLanguageCode(std::string_view locale);

// The name filter as sent: ASCII characters only (accents and other letters are dropped), at most
// MaximumNameFilterLength.
[[nodiscard]] std::string ToNameFilter(std::string_view name);
} // namespace GameLogic::Market
