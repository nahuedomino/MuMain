#include "stdafx.h"
#include "GameLogic/Market/GlobalMarketPackets.h"

#include <algorithm>

namespace GameLogic::Market
{
namespace
{
constexpr std::uint8_t C1 = 0xC1;
constexpr std::uint8_t C2 = 0xC2;
// C2, length (2), code, sub code.
constexpr std::size_t ResponseHeaderSize = 5;
constexpr char LastAsciiCharacter = 0x7E;

// Reads the little endian fields of a response body; every read fails once the body is too short.
class Reader
{
public:
    explicit Reader(std::span<const std::uint8_t> data) : m_data(data) {}

    bool Byte(std::uint8_t& value)
    {
        if (!Has(1))
            return false;
        value = m_data[m_offset++];
        return true;
    }

    bool UInt16(std::uint16_t& value)
    {
        std::uint64_t raw = 0;
        if (!Little(2, raw))
            return false;
        value = static_cast<std::uint16_t>(raw);
        return true;
    }

    bool UInt32(std::uint32_t& value)
    {
        std::uint64_t raw = 0;
        if (!Little(4, raw))
            return false;
        value = static_cast<std::uint32_t>(raw);
        return true;
    }

    bool Int64(std::int64_t& value)
    {
        std::uint64_t raw = 0;
        if (!Little(8, raw))
            return false;
        value = static_cast<std::int64_t>(raw);
        return true;
    }

    bool Id(ListingId& id)
    {
        if (!Has(id.size()))
            return false;
        std::copy_n(m_data.begin() + static_cast<std::ptrdiff_t>(m_offset), id.size(), id.begin());
        m_offset += id.size();
        return true;
    }

    // A zero padded ASCII name of `length` bytes.
    bool Name(std::size_t length, std::string& name)
    {
        if (!Has(length))
            return false;
        const auto* begin = reinterpret_cast<const char*>(m_data.data() + m_offset);
        name.assign(begin, std::find(begin, begin + length, '\0'));
        m_offset += length;
        return true;
    }

    // An item: its length (1), then its bytes.
    bool Item(std::vector<std::uint8_t>& item)
    {
        std::uint8_t length = 0;
        if (!Byte(length) || !Has(length))
            return false;
        const auto begin = m_data.begin() + static_cast<std::ptrdiff_t>(m_offset);
        item.assign(begin, begin + length);
        m_offset += length;
        return true;
    }

    bool Price(Market::Price& price)
    {
        return UInt32(price.amount) && Byte(price.group) && UInt16(price.number);
    }

    // An optional trailing field: false, with `price` untouched, when the body ends before it.
    bool OptionalPrice(Market::Price& price)
    {
        Market::Price read;
        if (!Price(read))
            return false;
        price = read;
        return true;
    }

private:
    bool Has(std::size_t count) const
    {
        return m_offset + count <= m_data.size();
    }

    bool Little(std::size_t count, std::uint64_t& value)
    {
        if (!Has(count))
            return false;
        value = 0;
        for (std::size_t i = 0; i < count; ++i)
            value |= static_cast<std::uint64_t>(m_data[m_offset + i]) << (8 * i);
        m_offset += count;
        return true;
    }

    std::span<const std::uint8_t> m_data;
    std::size_t m_offset = 0;
};

// The body of a market response of `type`, without its header; nothing for another packet or a cut one.
std::optional<std::span<const std::uint8_t>> Body(std::span<const std::uint8_t> packet, ResponseType type)
{
    if (GetResponseType(packet) != type)
        return std::nullopt;

    const std::size_t length = (static_cast<std::size_t>(packet[1]) << 8) | packet[2];
    if (length < ResponseHeaderSize || length > packet.size())
        return std::nullopt;

    return packet.subspan(ResponseHeaderSize, length - ResponseHeaderSize);
}

bool ReadListing(Reader& reader, Listing& listing)
{
    return reader.Id(listing.id) && reader.Price(listing.price) && reader.UInt32(listing.minutesLeft) &&
           reader.Name(SellerNameLength, listing.seller) && reader.Item(listing.item);
}

// The second parts after the rows, 7 bytes a row in their order; an older server sends none.
void ReadSecondPrices(Reader& reader, std::vector<Listing>& listings)
{
    for (Listing& listing : listings)
    {
        if (!reader.OptionalPrice(listing.price2))
            return;
    }
}

bool ReadListings(Reader& reader, std::vector<Listing>& listings)
{
    std::uint8_t count = 0;
    if (!reader.Byte(count))
        return false;

    listings.resize(count);
    return std::all_of(listings.begin(), listings.end(),
                       [&reader](Listing& listing) { return ReadListing(reader, listing); });
}

class Writer
{
public:
    explicit Writer(RequestType type) : m_packet{C1, 0, RequestCode, static_cast<std::uint8_t>(type)} {}

    Writer& Byte(std::uint8_t value)
    {
        m_packet.push_back(value);
        return *this;
    }

    Writer& UInt16(std::uint16_t value)
    {
        return Little(value, 2);
    }
    Writer& UInt32(std::uint32_t value)
    {
        return Little(value, 4);
    }

    Writer& Id(const ListingId& id)
    {
        m_packet.insert(m_packet.end(), id.begin(), id.end());
        return *this;
    }

    Writer& Text(std::string_view text)
    {
        m_packet.insert(m_packet.end(), text.begin(), text.end());
        return *this;
    }

    std::vector<std::uint8_t> Finish()
    {
        m_packet[1] = static_cast<std::uint8_t>(m_packet.size());
        return std::move(m_packet);
    }

private:
    Writer& Little(std::uint32_t value, std::size_t count)
    {
        for (std::size_t i = 0; i < count; ++i)
            m_packet.push_back(static_cast<std::uint8_t>(value >> (8 * i)));
        return *this;
    }

    std::vector<std::uint8_t> m_packet;
};
} // namespace

std::optional<ResponseType> GetResponseType(std::span<const std::uint8_t> packet)
{
    if (packet.size() < ResponseHeaderSize || packet[0] != C2 || packet[3] != ResponseCode)
        return std::nullopt;

    const auto type = static_cast<ResponseType>(packet[4]);
    if (type < ResponseType::Open || type > ResponseType::Sold)
        return std::nullopt;

    return type;
}

std::optional<OpenInfo> ParseOpen(std::span<const std::uint8_t> packet)
{
    const auto body = Body(packet, ResponseType::Open);
    if (!body)
        return std::nullopt;

    Reader reader(*body);
    OpenInfo info;
    std::uint8_t flags = 0;
    std::uint8_t count = 0;
    if (!reader.Byte(flags) || !reader.Byte(info.feePercent) || !reader.UInt32(info.minimumFee) ||
        !reader.Byte(info.taxPercent) || !reader.UInt16(info.durationHours) || !reader.Byte(info.maximumListings) ||
        !reader.Byte(count))
        return std::nullopt;

    info.atClerk = (flags & OpenAtClerk) != 0;
    info.canList = (flags & OpenCanList) != 0;
    info.priceItems.resize(count);
    for (auto& item : info.priceItems)
    {
        if (!reader.Byte(item.group) || !reader.UInt16(item.number))
            return std::nullopt;
    }

    // W Coin, after the price items; missing on an older server: not allowed.
    std::uint8_t wCoinAllowed = 0;
    if (reader.Byte(wCoinAllowed) && reader.Byte(info.wCoinTaxPercent) && reader.UInt32(info.minimumWCoinPrice) &&
        reader.UInt32(info.maximumWCoinPrice))
    {
        info.wCoinAllowed = wCoinAllowed != 0;
    }

    if (info.wCoinAllowed)
        info.priceItems.push_back(PriceItem{WCoinGroup, 0});

    return info;
}

std::optional<Page> ParsePage(std::span<const std::uint8_t> packet)
{
    const auto body = Body(packet, ResponseType::Page);
    if (!body)
        return std::nullopt;

    Reader reader(*body);
    Page page;
    if (!reader.UInt16(page.page) || !reader.UInt32(page.total) || !ReadListings(reader, page.rows))
        return std::nullopt;

    // After the rows, a byte per row in their order: 1 = the viewer's own listing. Missing on an older server: none
    // is the viewer's.
    for (Listing& row : page.rows)
    {
        std::uint8_t own = 0;
        if (!reader.Byte(own))
            return page;
        row.own = own == 1;
    }

    ReadSecondPrices(reader, page.rows);
    return page;
}

std::optional<std::vector<Listing>> ParseOwnListings(std::span<const std::uint8_t> packet)
{
    const auto body = Body(packet, ResponseType::OwnListings);
    if (!body)
        return std::nullopt;

    Reader reader(*body);
    std::vector<Listing> listings;
    if (!ReadListings(reader, listings))
        return std::nullopt;

    ReadSecondPrices(reader, listings);
    return listings;
}

std::optional<Collection> ParseCollection(std::span<const std::uint8_t> packet)
{
    const auto body = Body(packet, ResponseType::Collection);
    if (!body)
        return std::nullopt;

    Reader reader(*body);
    Collection collection;
    std::uint8_t creditCount = 0;
    if (!reader.Byte(creditCount))
        return std::nullopt;

    collection.credits.resize(creditCount);
    for (auto& credit : collection.credits)
    {
        if (!reader.Byte(credit.group) || !reader.UInt16(credit.number) || !reader.Int64(credit.amount))
            return std::nullopt;
    }

    std::uint8_t returnedCount = 0;
    if (!reader.Byte(returnedCount))
        return std::nullopt;

    collection.returned.resize(returnedCount);
    for (auto& returned : collection.returned)
    {
        std::uint8_t status = 0;
        if (!reader.Id(returned.id) || !reader.Byte(status) || !reader.Item(returned.item))
            return std::nullopt;
        returned.status = static_cast<ReturnStatus>(status);
    }

    // The sales behind the payments; missing on an older server.
    std::uint8_t saleCount = 0;
    if (!reader.Byte(saleCount))
        return collection;

    std::vector<Sale> sales(saleCount);
    for (auto& sale : sales)
    {
        std::uint8_t amountCount = 0;
        if (!reader.Item(sale.item) || !reader.Name(SellerNameLength, sale.buyer) || !reader.Byte(amountCount))
            return collection;

        sale.amounts.resize(amountCount);
        for (auto& amount : sale.amounts)
        {
            if (!reader.Byte(amount.group) || !reader.UInt16(amount.number) || !reader.Int64(amount.amount))
                return collection;
        }
    }

    collection.sales = std::move(sales);
    return collection;
}

std::optional<Result> ParseResult(std::span<const std::uint8_t> packet)
{
    const auto body = Body(packet, ResponseType::Result);
    if (!body || body->empty())
        return std::nullopt;

    return static_cast<Result>((*body)[0]);
}

std::optional<SoldNotice> ParseSold(std::span<const std::uint8_t> packet)
{
    const auto body = Body(packet, ResponseType::Sold);
    if (!body)
        return std::nullopt;

    Reader reader(*body);
    SoldNotice notice;
    if (!reader.Price(notice.price) || !reader.UInt32(notice.payout) || !reader.Item(notice.item))
        return std::nullopt;

    // The second part and its payout; an older server sends neither.
    Price price2;
    std::uint32_t payout2 = 0;
    if (reader.OptionalPrice(price2) && reader.UInt32(payout2))
    {
        notice.price2 = price2;
        notice.payout2 = payout2;
    }

    return notice;
}

std::vector<std::uint8_t> BuildRequest(RequestType type)
{
    return Writer(type).Finish();
}

std::vector<std::uint8_t> BuildSearchRequest(const SearchQuery& query)
{
    const std::string name = ToNameFilter(query.name);
    return Writer(RequestType::Search)
        .UInt16(query.page)
        .Byte(static_cast<std::uint8_t>(query.sort))
        .UInt16(query.groupMask)
        .Byte(query.classNumber)
        .UInt16(query.minimumRequiredLevel)
        .UInt16(query.maximumRequiredLevel)
        .Byte(query.minimumItemLevel)
        .Byte(query.flags)
        .Byte(static_cast<std::uint8_t>(query.currency))
        .Byte(static_cast<std::uint8_t>(name.size()))
        .Text(name)
        .Finish();
}

std::vector<std::uint8_t> BuildListRequest(std::uint8_t inventorySlot, const Price& price, bool announce,
                                           const Price& price2)
{
    return Writer(RequestType::List)
        .Byte(inventorySlot)
        .UInt32(price.amount)
        .Byte(price.group)
        .UInt16(price.number)
        .Byte(announce ? ListAnnounce : 0)
        .UInt32(price2.amount)
        .Byte(price2.group)
        .UInt16(price2.number)
        .Finish();
}

std::vector<std::uint8_t> BuildBuyRequest(const ListingId& id, std::uint32_t shownPrice, std::uint32_t shownPrice2)
{
    return Writer(RequestType::Buy).Id(id).UInt32(shownPrice).UInt32(shownPrice2).Finish();
}

std::vector<std::uint8_t> BuildLanguageRequest(std::string_view locale)
{
    const auto code = ToLanguageCode(locale);
    return Writer(RequestType::Language)
        .Byte(static_cast<std::uint8_t>(code[0]))
        .Byte(static_cast<std::uint8_t>(code[1]))
        .Finish();
}

std::array<char, 2> ToLanguageCode(std::string_view locale)
{
    const auto isLetter = [](char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z'); };
    const auto lower = [](char c) { return static_cast<char>(c >= 'A' && c <= 'Z' ? c - 'A' + 'a' : c); };
    const bool hasCode = locale.size() >= 2 && isLetter(locale[0]) && isLetter(locale[1]) &&
                         (locale.size() == 2 || locale[2] == '-' || locale[2] == '_');
    if (!hasCode)
        return {'e', 'n'};

    return {lower(locale[0]), lower(locale[1])};
}

std::vector<std::uint8_t> BuildCancelRequest(const ListingId& id)
{
    return Writer(RequestType::Cancel).Id(id).Finish();
}

std::string ToNameFilter(std::string_view name)
{
    std::string filter;
    for (const char c : name)
    {
        if (filter.size() == MaximumNameFilterLength)
            break;
        if (c >= ' ' && c <= LastAsciiCharacter)
            filter.push_back(c);
    }

    return filter;
}
} // namespace GameLogic::Market
