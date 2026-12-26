#include "stdafx.h"
#include "UI/Market/GlobalMarketWindow.h"

#include "Audio/DSPlaySound.h"
#include "Character/CharacterManager.h"
#include "Core/Utilities/StringUtils.h"
#include "Engine/Object/ZzzInventory.h"
#include "GameLogic/Market/GlobalMarketState.h"
#include "GameLogic/Market/MarketPricing.h"
#include "I18N/All.h"
#include "Network/Server/WSclient.h"
#include "Render/RmlUi/RmlUiRuntime.h"
#include "UI/Core/WindowAccess.h"
#include "UI/Core/WindowSystem.h"
#include "UI/Dialogs/GenericConfirmDialog.h"
#include "UI/Inventory/InventoryContents.h"
#include "UI/Inventory/InventoryCtrl.h"
#include "UI/Market/GlobalMarketUpdates.h"
#include "UI/Market/MarketTexts.h"
#include "UI/RmlBridge/RmlDocumentVisibility.h"
#include "UI/RmlBridge/RmlDraggable.h"
#include "UI/RmlBridge/RmlElementBox.h"
#include "UI/RmlBridge/RmlNumericInputFilter.h"
#include "UI/RmlBridge/RmlPointer.h"

#include <RmlUi/Core/DataModelHandle.h>
#include <RmlUi/Core/ElementDocument.h>
#include <RmlUi/Core/Event.h>

#include <algorithm>
#include <limits>
#include <utility>

using namespace mu::ui::window;
using namespace GameLogic::Market;

namespace
{
constexpr int LastItemGroup = 15;
constexpr int SortCount = 3;
constexpr int CurrencyFilterCount = 4;
constexpr std::size_t TextBufferSize = 512;
// The price field's maxlength (global_market.rml).
constexpr std::size_t MaximumPriceDigits = 10;
constexpr const wchar_t* DropDownMark = L" ▼";
// An inventory cell, in the window's dp (the inventory's 20 reference pixels).
constexpr int InventoryCellDp = INVENTORY_SQUARE_WIDTH;

// The server's character class numbers (OpenMU CharacterClass.Number), as the class filter takes them.
constexpr SERVER_CLASS_TYPE ServerClasses[] = {
    DarkWizard,  SoulMaster, GrandMaster,    DarkKnight,      BladeKnight, BladeMaster,
    FairyElf,    MuseElf,    HighElf,        MagicGladiator,  DuelMaster,  DarkLord,
    LordEmperor, Summoner,   BloodySummoner, DimensionMaster, RageFighter, FistMaster,
};

std::string Text(const wchar_t* text)
{
    return StringUtils::WideToNarrow(text);
}

std::string Text(const std::wstring& text)
{
    return StringUtils::WideToNarrow(text.c_str());
}

template <typename... Args> std::wstring Format(const wchar_t* format, Args... args)
{
    wchar_t buffer[TextBufferSize] = {};
    mu_swprintf(buffer, format, args...);
    return buffer;
}

// The hero's class as the server numbers it; any class if it isn't known.
std::uint8_t HeroServerClass()
{
    for (const SERVER_CLASS_TYPE serverClass : ServerClasses)
    {
        if (gCharacterManager.ChangeServerClassTypeToClientClassType(serverClass) == Hero->Class)
            return static_cast<std::uint8_t>(serverClass);
    }

    return AnyClass;
}

const wchar_t* SortText(Sort sort)
{
    switch (sort)
    {
    case Sort::PriceAscending:
        return I18N::Game::MarketSortCheapest;
    case Sort::PriceDescending:
        return I18N::Game::MarketSortMostExpensive;
    case Sort::Newest:
        break;
    }

    return I18N::Game::MarketSortNewest;
}

const wchar_t* CurrencyFilterText(CurrencyFilter filter)
{
    switch (filter)
    {
    case CurrencyFilter::Zen:
        return I18N::Game::MarketZenOnly;
    case CurrencyFilter::Items:
        return I18N::Game::MarketJewelsOnly;
    case CurrencyFilter::WCoin:
        return I18N::Game::MarketWCoinOnly;
    case CurrencyFilter::Any:
        break;
    }

    return I18N::Game::MarketAnyCurrency;
}

Rml::String Quality(const ITEM& item)
{
    if (item.AncientDiscriminator != 0)
        return "ancient";
    if (item.ExcellentFlags != 0)
        return "excellent";
    return "";
}

GlobalMarketRowEntry RowOf(const Listing& listing)
{
    GlobalMarketRowEntry row;
    ITEM item{};
    if (UI::Market::MakeItem(listing.item, item))
    {
        row.name = Text(UI::Market::ItemLabel(item));
        row.quality = Quality(item);
    }

    row.price = Text(UI::Market::FormatListingPrice(listing.price, listing.price2));
    row.seller = listing.seller;
    row.timeLeft = Text(UI::Market::FormatTimeLeft(listing.minutesLeft));
    row.own = listing.own;
    return row;
}

std::vector<GlobalMarketRowEntry> RowsOf(const std::vector<Listing>& listings)
{
    std::vector<GlobalMarketRowEntry> rows;
    rows.reserve(listings.size());
    for (const Listing& listing : listings)
        rows.push_back(RowOf(listing));
    return rows;
}

bool IsSellableSlot(int index)
{
    return index >= MAX_EQUIPMENT_INDEX && index < MAX_MY_INVENTORY_EX_INDEX &&
           index <= std::numeric_limits<std::uint8_t>::max();
}

GenericDialogConfig ConfirmWithItem(const ITEM* item, std::wstring question)
{
    GenericDialogConfig config;
    config.showCancel = true;
    // A text Cancel in the player's language, like the Buy / List item button beside it.
    config.cancelLabel = I18N::Game::Cancel;
    config.stockCancelArt = false;
    if (item != nullptr)
        config.item3D = *item;
    config.lines = {{std::move(question), true}};
    config.isValid = [] { return g_pNewUISystem->IsVisible(INTERFACE_GLOBAL_MARKET); };
    return config;
}
} // namespace

CGlobalMarketWindow::~CGlobalMarketWindow()
{
    Release();
}

bool CGlobalMarketWindow::Create(CManager* pNewUIMng)
{
    if (pNewUIMng == nullptr)
        return false;

    m_pNewUIMng = pNewUIMng;
    m_pNewUIMng->AddUIObj(INTERFACE_GLOBAL_MARKET, this);
    m_RmlView.Ensure();
    Show(false);
    return true;
}

void CGlobalMarketWindow::Release()
{
    if (m_pNewUIMng)
    {
        m_pNewUIMng->RemoveUIObj(this);
        m_pNewUIMng = nullptr;
    }

    m_SellItemTarget.Disable();
    m_RmlView.Release();
}

void CGlobalMarketWindow::ForgetElements()
{
    m_pPanelEl = nullptr;
    m_pHoveredRowEl = nullptr;
    m_SellSlotType = -1;
    m_SellItemTarget.Disable();
}

// Dragged by any part that is not a control for the session, like the event schedule; the position is not saved.
void CGlobalMarketWindow::OnRmlBuilt()
{
    Rml::ElementDocument* document = m_RmlView.Document();
    m_pPanelEl = document->GetElementById("panel");
    UI::RmlBridge::MakeDraggable(document, document, nullptr,
                                 [document] { UI::RmlBridge::KeepInsideWindow(document); });
    UI::RmlBridge::AttachNumericInputFilter(document);
    m_LabelsBuilt = false;
    m_SeenRevision = 0;
}

bool CGlobalMarketWindow::UpdateMouseEvent()
{
    if (!m_pPanelEl && m_RmlView.Document())
        m_pPanelEl = m_RmlView.Document()->GetElementById("panel");

    // An item picked up in the inventory and dropped on the sell box is the one to sell.
    if (IsRelease(VK_LBUTTON) && UI::Inventory::HasPickedItem() && m_RmlView.GetModel().tab == TAB_SELL &&
        m_RmlView.Document())
    {
        if (UI::RmlBridge::IsPointerOver(m_RmlView.Document()->GetElementById("gm_sell_box")))
        {
            TakePickedItem();
            return false;
        }
    }

    // Over the window, a click never falls through to the world behind it; the window isn't modal.
    return !UI::RmlBridge::IsPointerOver(m_pPanelEl);
}

bool CGlobalMarketWindow::IsTypingHere() const
{
    const Rml::ElementDocument* document = m_RmlView.Document();
    return document != nullptr && RmlUiRuntime::Instance().GetKeyOwningDocument() == document;
}

bool CGlobalMarketWindow::TakesTypingFrom(const Rml::ElementDocument* document) const
{
    return document != nullptr && document == m_RmlView.Document();
}

bool CGlobalMarketWindow::UpdateKeyEvent()
{
    if (!IsVisible())
        return true;

    if (IsPress(VK_ESCAPE))
    {
        Close();
        return false;
    }

    if (IsTypingHere())
    {
        if (IsPress(VK_RETURN) && m_RmlView.GetModel().tab == TAB_SEARCH)
        {
            Search(0);
            return false;
        }

        // Typed letters stay in the field: no window's hotkey takes them.
        return true;
    }

    if (IsPress('Y'))
    {
        Close();
        return false;
    }

    return true;
}

bool CGlobalMarketWindow::Update()
{
    // Requests queued while the window is closed too (the hotkey's opening request).
    UI::Market::SendDueRequest();
    SyncRmlModel();
    return true;
}

bool CGlobalMarketWindow::Render()
{
    if (!IsVisible() || UI::Inventory::HasPickedItem())
        return true;

    // The item to sell shows its tooltip too, while the pointer is over its slot.
    if (m_SellItem && m_RmlView.GetModel().tab == TAB_SELL && m_RmlView.Document())
    {
        Rml::Element* slot = m_RmlView.Document()->GetElementById("gm_sell_slot");
        Rml::Vector2f slotOffset;
        Rml::Vector2f slotSize;
        if (slot != nullptr && UI::RmlBridge::IsPointerOver(slot) &&
            UI::RmlBridge::DrawnBox(*slot, Rml::BoxArea::Border, slotOffset, slotSize))
        {
            ::RenderItemInfoAtPx(slotOffset.x + slotSize.x / 2, slotOffset.y, &m_SellItem->item, false);
            return true;
        }
    }

    // The hovered row's item tooltip, the inventory's own (drawn natively every frame, like the quest rewards').
    if (m_pHoveredRowEl == nullptr || !m_HoveredItem)
        return true;

    if (!UI::RmlBridge::IsPointerOver(m_pHoveredRowEl))
        return true;

    Rml::Vector2f offset;
    Rml::Vector2f size;
    if (UI::RmlBridge::DrawnBox(*m_pHoveredRowEl, Rml::BoxArea::Border, offset, size))
        ::RenderItemInfoAtPx(offset.x + size.x / 2, offset.y, &*m_HoveredItem, false);

    return true;
}

float CGlobalMarketWindow::GetLayerDepth()
{
    return 8.3f;
}

float CGlobalMarketWindow::GetKeyEventOrder()
{
    return 10.f;
}

void CGlobalMarketWindow::OpenningProcess()
{
    GlobalMarketRmlModel& model = m_RmlView.GetModel();
    model.tab = TAB_SEARCH;
    model.message.clear();
    model.openDropdown = -1;
    model.announce = false;
    m_PendingAction = PendingAction::None;
    m_LabelsBuilt = false;
    m_SeenRevision = 0;
    m_SeenResultCount = CurrentMarket().resultCount;
    m_Page = 0;
    m_SellItem.reset();
    m_SellCurrency = 0;
    m_SellCurrency2 = 0;
    m_ShownSellCurrency = -1;
    m_ShownSellCurrency2 = -1;
    m_pHoveredRowEl = nullptr;
    for (const char* field : {"tab", "message", "open_dropdown", "announce"})
        m_RmlView.MarkDirty(field);

    Search(0);
}

void CGlobalMarketWindow::ClosingProcess()
{
    // At the clerk the server keeps the NPC dialog open until the window closes, as for the other NPC windows.
    auto& rules = CurrentMarket().rules;
    if (rules && rules->atClerk)
    {
        rules->atClerk = false;
        SocketClient->ToGameServer()->SendCloseNpcRequest();
    }

    if (Rml::ElementDocument* document = m_RmlView.Document())
    {
        if (Rml::Element* focused = document->GetFocusLeafNode(); focused != nullptr && focused != document)
            focused->Blur();
    }

    m_pHoveredRowEl = nullptr;
    m_HoveredItem.reset();
    m_SellItem.reset();
}

void CGlobalMarketWindow::Close()
{
    if (g_pNewUISystem->IsVisible(INTERFACE_GLOBAL_MARKET))
    {
        g_pNewUISystem->Hide(INTERFACE_GLOBAL_MARKET);
        PlayBuffer(SOUND_CLICK01);
    }
}

void CGlobalMarketWindow::SelectTab(int tab)
{
    GlobalMarketRmlModel& model = m_RmlView.GetModel();
    if (tab < TAB_SEARCH || tab > TAB_COLLECT || !IsTabAvailable(tab))
        return;

    model.tab = tab;
    m_RmlView.MarkDirty("tab");
    CloseDropdown();
    m_pHoveredRowEl = nullptr;
    PlayBuffer(SOUND_CLICK01);

    if (tab == TAB_SEARCH)
        Search(m_Page); // back from another tab: the page may have changed meanwhile
    else if (tab == TAB_MY_LISTINGS)
        UI::Market::Request(BuildRequest(RequestType::OwnListings));
    else if (tab == TAB_SELL && !UI::Windows::IsVisible(INTERFACE_INVENTORY))
        UI::Windows::Show(INTERFACE_INVENTORY); // the item to sell comes from the inventory
    else if (tab == TAB_COLLECT)
        UI::Market::Request(BuildRequest(RequestType::Collection));
}

bool CGlobalMarketWindow::IsTabAvailable(int tab) const
{
    const GlobalMarketRmlModel& model = m_RmlView.GetModel();
    if (tab == TAB_SELL)
        return model.canList;
    if (tab == TAB_COLLECT)
        return model.atClerk;
    return true;
}

SearchQuery CGlobalMarketWindow::BuildQuery(std::uint16_t page) const
{
    const GlobalMarketRmlModel& model = m_RmlView.GetModel();
    SearchQuery query;
    query.page = page;
    query.sort = m_Sort;
    query.groupMask = m_CategoryGroup >= 0 ? static_cast<std::uint16_t>(1u << m_CategoryGroup) : 0;
    query.classNumber = model.forMyClass ? HeroServerClass() : AnyClass;
    query.flags =
        static_cast<std::uint8_t>((model.onlyExcellent ? OnlyExcellent : 0) | (model.onlyAncient ? OnlyAncient : 0));
    query.currency = m_CurrencyFilter;
    query.name = model.searchName;
    return query;
}

void CGlobalMarketWindow::Search(std::uint16_t page)
{
    m_Page = page;
    m_pHoveredRowEl = nullptr;
    UI::Market::Request(BuildSearchRequest(BuildQuery(page)));
}

void CGlobalMarketWindow::ChangePage(int delta)
{
    const auto& page = CurrentMarket().page;
    if (!page)
        return;

    const int target = static_cast<int>(page->page) + delta;
    const int lastPage = page->total == 0 ? 0 : static_cast<int>((page->total - 1) / PageSize);
    if (target < 0 || target > lastPage)
        return;

    PlayBuffer(SOUND_CLICK01);
    Search(static_cast<std::uint16_t>(target));
}

void CGlobalMarketWindow::ToggleDropdown(int dropdown)
{
    if (dropdown < 0 || dropdown >= DROPDOWN_COUNT)
        return;

    GlobalMarketRmlModel& model = m_RmlView.GetModel();
    model.openDropdown = model.openDropdown == dropdown ? -1 : dropdown;
    m_RmlView.MarkDirty("open_dropdown");
    PlayBuffer(SOUND_CLICK01);
}

void CGlobalMarketWindow::CloseDropdown()
{
    GlobalMarketRmlModel& model = m_RmlView.GetModel();
    if (model.openDropdown == -1)
        return;

    model.openDropdown = -1;
    m_RmlView.MarkDirty("open_dropdown");
}

void CGlobalMarketWindow::PickOption(int dropdown, int index)
{
    CloseDropdown();
    if (index < 0)
        return;

    PlayBuffer(SOUND_CLICK01);
    if (dropdown == DROPDOWN_SELL_CURRENCY)
    {
        const auto& rules = CurrentMarket().rules;
        const int count = 1 + (rules ? static_cast<int>(rules->priceItems.size()) : 0);
        if (index < count)
            m_SellCurrency = index;
        return;
    }

    if (dropdown == DROPDOWN_SELL_CURRENCY2)
    {
        const auto& rules = CurrentMarket().rules;
        const int count = 2 + (rules ? static_cast<int>(rules->priceItems.size()) : 0);
        if (index < count)
            m_SellCurrency2 = index;
        return;
    }

    if (dropdown == DROPDOWN_CATEGORY && index <= LastItemGroup + 1)
        m_CategoryGroup = index - 1;
    else if (dropdown == DROPDOWN_SORT && index < SortCount)
        m_Sort = static_cast<Sort>(index);
    else if (dropdown == DROPDOWN_CURRENCY && index < CurrencyFilterCount)
        m_CurrencyFilter = static_cast<CurrencyFilter>(index);
    else
        return;

    m_LabelsBuilt = false;
    Search(0);
}

void CGlobalMarketWindow::ToggleOption(const Rml::String& option)
{
    GlobalMarketRmlModel& model = m_RmlView.GetModel();
    if (option == "announce")
    {
        model.announce = !model.announce;
        m_RmlView.MarkDirty("announce");
        PlayBuffer(SOUND_CLICK01);
        return;
    }

    bool* flag = option == "my_class"    ? &model.forMyClass
                 : option == "excellent" ? &model.onlyExcellent
                 : option == "ancient"   ? &model.onlyAncient
                                         : nullptr;
    if (flag == nullptr)
        return;

    *flag = !*flag;
    for (const char* field : {"for_my_class", "only_excellent", "only_ancient"})
        m_RmlView.MarkDirty(field);
    PlayBuffer(SOUND_CLICK01);
    Search(0);
}

void CGlobalMarketWindow::AskBuy(int row)
{
    const auto& page = CurrentMarket().page;
    if (!page || row < 0 || row >= static_cast<int>(page->rows.size()))
        return;

    const Listing listing = page->rows[static_cast<std::size_t>(row)];
    if (listing.own)
        return;

    ITEM item{};
    const bool hasItem = UI::Market::MakeItem(listing.item, item);
    const std::wstring name = hasItem ? UI::Market::ItemLabel(item) : std::wstring(L"?");
    const std::wstring price = UI::Market::FormatListingPrice(listing.price, listing.price2);

    GenericDialogConfig config =
        ConfirmWithItem(hasItem ? &item : nullptr, Format(I18N::Game::MarketBuyQuestion, name.c_str(), price.c_str()));
    config.primaryLabel = I18N::Game::MarketBuy;
    config.onPrimary = [this, id = listing.id, amount = listing.price.amount, amount2 = listing.price2.amount]
    {
        m_PendingAction = PendingAction::Buy;
        UI::Market::Request(BuildBuyRequest(id, amount, amount2));
    };
    g_pGenericConfirmDialog->Show(std::move(config));
}

void CGlobalMarketWindow::AskCancel(int row)
{
    const auto& own = CurrentMarket().ownListings;
    if (!own || row < 0 || row >= static_cast<int>(own->size()))
        return;

    const Listing listing = (*own)[static_cast<std::size_t>(row)];
    ITEM item{};
    const bool hasItem = UI::Market::MakeItem(listing.item, item);
    const std::wstring name = hasItem ? UI::Market::ItemLabel(item) : std::wstring(L"?");

    GenericDialogConfig config =
        ConfirmWithItem(hasItem ? &item : nullptr, Format(I18N::Game::MarketCancelQuestion, name.c_str()));
    config.onPrimary = [this, id = listing.id]
    {
        m_PendingAction = PendingAction::Cancel;
        UI::Market::Request(BuildCancelRequest(id));
    };
    g_pGenericConfirmDialog->Show(std::move(config));
}

// The held item goes back to its slot at once; the market only remembers the slot. Equipped items can't be sold.
void CGlobalMarketWindow::TakePickedItem()
{
    CPickedItem* picked = CInventoryCtrl::GetPickedItem();
    if (picked == nullptr || picked->GetItem() == nullptr)
        return;

    const int index = picked->GetSourceLinealPos();
    const bool fromInventory = picked->GetSourceStorageType() == STORAGE_TYPE::INVENTORY && IsSellableSlot(index);
    if (fromInventory)
        m_SellItem = SellItem{static_cast<std::uint8_t>(index), *picked->GetItem()};
    else
        SetMessage(I18N::Game::EquippedItemsCannotBeSoldTakeTheItemOffFirst, true);

    CInventoryCtrl::BackupPickedItem();
    PlayBuffer(SOUND_CLICK01);
}

Price CGlobalMarketWindow::CurrencyAt(int entry) const
{
    Price price;
    const auto& rules = CurrentMarket().rules;
    if (entry > 0 && rules && entry <= static_cast<int>(rules->priceItems.size()))
    {
        const PriceItem& item = rules->priceItems[static_cast<std::size_t>(entry - 1)];
        price.group = item.group;
        price.number = item.number;
    }

    return price;
}

Price CGlobalMarketWindow::SellCurrency() const
{
    return CurrencyAt(m_SellCurrency);
}

namespace
{
// The typed amount in `currency`; nothing for no digits or 0.
std::optional<Price> TypedAmount(const Rml::String& text, Price currency)
{
    Rml::String digits = UI::RmlBridge::KeepDigitsOnly(text);
    if (digits.empty())
        return std::nullopt;

    // At most as many digits as the field takes, so the value fits 64 bits; the protocol carries 32.
    digits.resize(std::min(digits.size(), MaximumPriceDigits));
    const unsigned long long value = std::stoull(digits);
    if (value == 0)
        return std::nullopt;

    currency.amount =
        static_cast<std::uint32_t>(std::min<unsigned long long>(value, std::numeric_limits<std::uint32_t>::max()));
    return currency;
}

bool SameCurrency(const Price& a, const Price& b)
{
    return a.group == b.group && (a.IsZen() || a.number == b.number);
}
} // namespace

std::optional<Price> CGlobalMarketWindow::TypedSellPrice() const
{
    return TypedAmount(m_RmlView.GetModel().sellPrice, SellCurrency());
}

std::optional<Price> CGlobalMarketWindow::TypedSellPrice2() const
{
    if (m_SellCurrency2 <= 0)
        return std::nullopt;

    return TypedAmount(m_RmlView.GetModel().sellPrice2, CurrencyAt(m_SellCurrency2 - 1));
}

void CGlobalMarketWindow::AskList()
{
    const auto& rules = CurrentMarket().rules;
    const std::optional<Price> price = TypedSellPrice();
    if (!m_SellItem || !rules || !price)
        return;

    const Price price2 = TypedSellPrice2().value_or(Price{0, ZenGroup, 0});
    if (price2.IsSet() && SameCurrency(*price, price2))
    {
        SetMessage(I18N::Game::MarketSameCurrency, true);
        return;
    }

    // The item may have moved since it was chosen.
    const ITEM* current = UI::Inventory::FindPlayerItem(m_SellItem->slot);
    if (current == nullptr || current->Type != m_SellItem->item.Type)
    {
        m_SellItem.reset();
        SetMessage(I18N::Game::MarketResultItemNotFound, true);
        return;
    }

    const std::wstring name = UI::Market::ItemLabel(m_SellItem->item);
    const std::wstring priceText = UI::Market::FormatListingPrice(*price, price2);
    const std::wstring fee = UI::Market::FormatAmount(ListingFee(*rules, *price, price2));
    GenericDialogConfig config = ConfirmWithItem(
        &m_SellItem->item, Format(I18N::Game::MarketListQuestion, name.c_str(), priceText.c_str(), fee.c_str()));
    config.primaryLabel = I18N::Game::MarketListButton;
    config.onPrimary =
        [this, slot = m_SellItem->slot, listed = *price, listed2 = price2, announce = m_RmlView.GetModel().announce]
    {
        m_PendingAction = PendingAction::List;
        UI::Market::Request(BuildListRequest(slot, listed, announce, listed2));
    };
    g_pGenericConfirmDialog->Show(std::move(config));
}

void CGlobalMarketWindow::Collect()
{
    m_PendingAction = PendingAction::Collect;
    UI::Market::Request(BuildRequest(RequestType::Collect));
}

void CGlobalMarketWindow::SetHoveredRow(Rml::Element* element, const std::vector<Listing>* listings, int row)
{
    m_pHoveredRowEl = nullptr;
    m_HoveredItem.reset();
    if (listings == nullptr || row < 0 || row >= static_cast<int>(listings->size()))
        return;

    ITEM item{};
    if (!UI::Market::MakeItem((*listings)[static_cast<std::size_t>(row)].item, item))
        return;

    m_pHoveredRowEl = element;
    m_HoveredItem = item;
}

void CGlobalMarketWindow::SetMessage(const std::wstring& text, bool error)
{
    GlobalMarketRmlModel& model = m_RmlView.GetModel();
    model.message = Text(text);
    model.messageError = error;
    m_RmlView.MarkDirty("message");
    m_RmlView.MarkDirty("message_error");
}

void CGlobalMarketWindow::BindRmlModel(Rml::DataModelConstructor& c, GlobalMarketRmlModel& model)
{
    c.Bind("positioned", &model.positioned);
    c.Bind("root_x", &model.rootX);
    c.Bind("root_y", &model.rootY);
    c.Bind("has_title", &model.hasTitle);
    c.Bind("title", &model.title);

    auto labels = c.RegisterStruct<GlobalMarketLabels>();
    labels.RegisterMember("tab_search", &GlobalMarketLabels::tabSearch);
    labels.RegisterMember("tab_my_listings", &GlobalMarketLabels::tabMyListings);
    labels.RegisterMember("tab_sell", &GlobalMarketLabels::tabSell);
    labels.RegisterMember("tab_collect", &GlobalMarketLabels::tabCollect);
    labels.RegisterMember("name", &GlobalMarketLabels::name);
    labels.RegisterMember("search", &GlobalMarketLabels::search);
    labels.RegisterMember("for_my_class", &GlobalMarketLabels::forMyClass);
    labels.RegisterMember("excellent", &GlobalMarketLabels::excellent);
    labels.RegisterMember("ancient", &GlobalMarketLabels::ancient);
    labels.RegisterMember("previous", &GlobalMarketLabels::previous);
    labels.RegisterMember("next", &GlobalMarketLabels::next);
    labels.RegisterMember("column_item", &GlobalMarketLabels::columnItem);
    labels.RegisterMember("column_price", &GlobalMarketLabels::columnPrice);
    labels.RegisterMember("column_seller", &GlobalMarketLabels::columnSeller);
    labels.RegisterMember("column_time_left", &GlobalMarketLabels::columnTimeLeft);
    labels.RegisterMember("buy", &GlobalMarketLabels::buy);
    labels.RegisterMember("own", &GlobalMarketLabels::own);
    labels.RegisterMember("cancel", &GlobalMarketLabels::cancel);
    labels.RegisterMember("sell_hint", &GlobalMarketLabels::sellHint);
    labels.RegisterMember("price", &GlobalMarketLabels::price);
    labels.RegisterMember("list_button", &GlobalMarketLabels::listButton);
    labels.RegisterMember("announce", &GlobalMarketLabels::announce);
    labels.RegisterMember("proceeds", &GlobalMarketLabels::proceeds);
    labels.RegisterMember("returned", &GlobalMarketLabels::returned);
    labels.RegisterMember("collect_all", &GlobalMarketLabels::collectAll);
    labels.RegisterMember("close", &GlobalMarketLabels::close);
    labels.RegisterMember("column_status", &GlobalMarketLabels::columnStatus);
    labels.RegisterMember("column_buyer", &GlobalMarketLabels::columnBuyer);
    labels.RegisterMember("column_to_collect", &GlobalMarketLabels::columnToCollect);
    c.Bind("labels", &model.labels);

    c.Bind("tab", &model.tab);
    c.Bind("at_clerk", &model.atClerk);
    c.Bind("can_list", &model.canList);
    c.Bind("clerk_hint", &model.clerkHint);
    c.Bind("message", &model.message);
    c.Bind("message_error", &model.messageError);

    c.Bind("search_name", &model.searchName);
    c.Bind("category_text", &model.categoryText);
    c.Bind("sort_text", &model.sortText);
    c.Bind("currency_text", &model.currencyText);
    c.Bind("open_dropdown", &model.openDropdown);
    c.RegisterArray<std::vector<Rml::String>>();
    c.Bind("category_labels", &model.categoryLabels);
    c.Bind("sort_labels", &model.sortLabels);
    c.Bind("currency_labels", &model.currencyLabels);
    c.Bind("category_index", &model.categoryIndex);
    c.Bind("sort_index", &model.sortIndex);
    c.Bind("currency_index", &model.currencyIndex);
    c.Bind("for_my_class", &model.forMyClass);
    c.Bind("only_excellent", &model.onlyExcellent);
    c.Bind("only_ancient", &model.onlyAncient);

    auto row = c.RegisterStruct<GlobalMarketRowEntry>();
    row.RegisterMember("name", &GlobalMarketRowEntry::name);
    row.RegisterMember("quality", &GlobalMarketRowEntry::quality);
    row.RegisterMember("price", &GlobalMarketRowEntry::price);
    row.RegisterMember("seller", &GlobalMarketRowEntry::seller);
    row.RegisterMember("time_left", &GlobalMarketRowEntry::timeLeft);
    row.RegisterMember("own", &GlobalMarketRowEntry::own);
    c.RegisterArray<std::vector<GlobalMarketRowEntry>>();
    c.Bind("rows", &model.rows);
    c.Bind("page_text", &model.pageText);
    c.Bind("can_previous", &model.canPrevious);
    c.Bind("can_next", &model.canNext);
    c.Bind("own_rows", &model.ownRows);
    c.Bind("own_empty_text", &model.ownEmptyText);

    c.Bind("has_sell_item", &model.hasSellItem);
    c.Bind("sell_item_name", &model.sellItemName);
    c.Bind("sell_item_quality", &model.sellItemQuality);
    c.Bind("sell_price", &model.sellPrice);
    c.Bind("sell_price2", &model.sellPrice2);
    c.Bind("sell_currency2_text", &model.sellCurrency2Text);
    c.Bind("sell_currency2_labels", &model.sellCurrency2Labels);
    c.Bind("sell_currency2_index", &model.sellCurrency2Index);
    c.Bind("sell_currency_text", &model.sellCurrencyText);
    c.Bind("announce", &model.announce);
    c.Bind("sell_currency_labels", &model.sellCurrencyLabels);
    c.Bind("sell_currency_index", &model.sellCurrencyIndex);
    c.Bind("fee_text", &model.feeText);
    c.Bind("payout_text", &model.payoutText);
    c.Bind("rules_text", &model.rulesText);

    c.Bind("credit_lines", &model.creditLines);
    auto collectRow = c.RegisterStruct<GlobalMarketCollectEntry>();
    collectRow.RegisterMember("name", &GlobalMarketCollectEntry::name);
    collectRow.RegisterMember("quality", &GlobalMarketCollectEntry::quality);
    collectRow.RegisterMember("status", &GlobalMarketCollectEntry::status);
    collectRow.RegisterMember("buyer", &GlobalMarketCollectEntry::buyer);
    collectRow.RegisterMember("amount", &GlobalMarketCollectEntry::amount);
    c.RegisterArray<std::vector<GlobalMarketCollectEntry>>();
    c.Bind("collect_rows", &model.collectRows);
    c.Bind("collection_empty_text", &model.collectionEmptyText);

    BindEvents(c);
}

void CGlobalMarketWindow::BindEvents(Rml::DataModelConstructor& c)
{
    const auto intArgument = [](const Rml::VariantList& arguments, std::size_t index)
    { return arguments.size() > index ? arguments[index].Get<int>(-1) : -1; };
    const auto stringArgument = [](const Rml::VariantList& arguments)
    { return arguments.empty() ? Rml::String() : arguments[0].Get<Rml::String>(); };

    c.BindEventCallback("market_tab", [this, intArgument](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList& a)
                        { SelectTab(intArgument(a, 0)); });
    c.BindEventCallback("market_search",
                        [this](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList&)
                        {
                            PlayBuffer(SOUND_CLICK01);
                            Search(0);
                        });
    c.BindEventCallback("market_page", [this, intArgument](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList& a)
                        { ChangePage(intArgument(a, 0)); });
    c.BindEventCallback("market_toggle_dropdown",
                        [this, intArgument](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList& a)
                        { ToggleDropdown(intArgument(a, 0)); });
    c.BindEventCallback("market_pick", [this, intArgument](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList& a)
                        { PickOption(intArgument(a, 0), intArgument(a, 1)); });
    c.BindEventCallback("market_toggle",
                        [this, stringArgument](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList& a)
                        { ToggleOption(stringArgument(a)); });
    c.BindEventCallback("market_buy", [this, intArgument](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList& a)
                        { AskBuy(intArgument(a, 0)); });
    c.BindEventCallback("market_cancel",
                        [this, intArgument](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList& a)
                        { AskCancel(intArgument(a, 0)); });
    c.BindEventCallback("market_list",
                        [this](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList&) { AskList(); });
    c.BindEventCallback("market_collect",
                        [this](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList&) { Collect(); });
    c.BindEventCallback("market_close",
                        [this](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList&) { Close(); });
    c.BindEventCallback("market_hover",
                        [this, intArgument](Rml::DataModelHandle, Rml::Event& event, const Rml::VariantList& a)
                        {
                            const auto& market = CurrentMarket();
                            const auto* listings = intArgument(a, 0) == 0
                                                       ? (market.page ? &market.page->rows : nullptr)
                                                       : (market.ownListings ? &*market.ownListings : nullptr);
                            SetHoveredRow(event.GetCurrentElement(), listings, intArgument(a, 1));
                        });
}

void CGlobalMarketWindow::SyncRmlModel()
{
    m_RmlView.Ensure();
    if (!m_RmlView.Document())
        return;

    const bool visible = IsVisible();
    UI::RmlBridge::SyncDocumentVisibilityInFront(m_RmlView.Document(), visible);
    SyncSellItemPreview(visible);
    if (!visible)
        return;

    SyncLabels();
    SyncServerAnswers();
    SyncSellBox();
}

void CGlobalMarketWindow::SyncLabels()
{
    if (m_LabelsBuilt)
        return;

    m_LabelsBuilt = true;
    GlobalMarketRmlModel& model = m_RmlView.GetModel();
    model.title = Text(I18N::Game::MarketTitle);
    GlobalMarketLabels& labels = model.labels;
    labels.tabSearch = Text(I18N::Game::MarketTabSearch);
    labels.tabMyListings = Text(I18N::Game::MarketTabMyListings);
    labels.tabSell = Text(I18N::Game::MarketTabSell);
    labels.tabCollect = Text(I18N::Game::MarketTabCollect);
    labels.name = Text(I18N::Game::MarketNameFilter);
    labels.search = Text(I18N::Game::MarketSearchButton);
    labels.forMyClass = Text(I18N::Game::MarketForMyClass);
    labels.excellent = Text(I18N::Game::MarketExcellentOnly);
    labels.ancient = Text(I18N::Game::MarketAncientOnly);
    labels.previous = Text(I18N::Game::MarketPrevious);
    labels.next = Text(I18N::Game::MarketNext);
    labels.columnItem = Text(I18N::Game::MarketColumnItem);
    labels.columnPrice = Text(I18N::Game::MarketColumnPrice);
    labels.columnSeller = Text(I18N::Game::MarketColumnSeller);
    labels.columnTimeLeft = Text(I18N::Game::MarketColumnTimeLeft);
    labels.buy = Text(I18N::Game::MarketBuy);
    labels.own = Text(I18N::Game::MarketOwnListing);
    labels.cancel = Text(I18N::Game::MarketCancelListing);
    labels.sellHint = Text(I18N::Game::MarketSellHint);
    labels.price = Text(I18N::Game::MarketPrice);
    labels.listButton = Text(I18N::Game::MarketListButton);
    labels.announce = Text(I18N::Game::MarketAnnounce);
    labels.proceeds = Text(I18N::Game::MarketProceeds);
    labels.returned = Text(I18N::Game::MarketReturnedItems);
    labels.collectAll = Text(I18N::Game::MarketCollectAll);
    labels.close = Text(I18N::Game::Close);
    labels.columnStatus = Text(I18N::Game::MarketColumnStatus);
    labels.columnBuyer = Text(I18N::Game::MarketColumnBuyer);
    labels.columnToCollect = Text(I18N::Game::MarketColumnToCollect);

    model.categoryText = Text(std::wstring(UI::Market::GroupName(m_CategoryGroup)) + DropDownMark);
    model.sortText = Text(std::wstring(SortText(m_Sort)) + DropDownMark);
    model.currencyText = Text(std::wstring(CurrencyFilterText(m_CurrencyFilter)) + DropDownMark);
    model.categoryLabels.clear();
    for (int group = -1; group <= LastItemGroup; ++group)
        model.categoryLabels.push_back(Text(UI::Market::GroupName(group)));
    model.sortLabels.clear();
    for (int sort = 0; sort < SortCount; ++sort)
        model.sortLabels.push_back(Text(SortText(static_cast<Sort>(sort))));
    model.currencyLabels.clear();
    for (int filter = 0; filter < CurrencyFilterCount; ++filter)
        model.currencyLabels.push_back(Text(CurrencyFilterText(static_cast<CurrencyFilter>(filter))));
    model.categoryIndex = m_CategoryGroup + 1;
    model.sortIndex = static_cast<int>(m_Sort);
    model.currencyIndex = static_cast<int>(m_CurrencyFilter);
    for (const char* field :
         {"title", "has_title", "labels", "category_text", "sort_text", "currency_text", "category_labels",
          "sort_labels", "currency_labels", "category_index", "sort_index", "currency_index"})
        m_RmlView.MarkDirty(field);
}

void CGlobalMarketWindow::SyncServerAnswers()
{
    const MarketState& market = CurrentMarket();
    if (market.revision == m_SeenRevision)
        return;

    m_SeenRevision = market.revision;
    SyncPlace();

    SyncResult();
    SyncSearchRows();
    SyncOwnRows();
    SyncCollection();
}

// The tabs the opening allows (at the clerk: Collect; where the server allows it: Sell) and the hint about the rest.
void CGlobalMarketWindow::SyncPlace()
{
    const auto& rules = CurrentMarket().rules;
    GlobalMarketRmlModel& model = m_RmlView.GetModel();
    const bool atClerk = rules && rules->atClerk;
    const bool canList = rules && rules->canList;
    const Rml::String hint = atClerk   ? Rml::String()
                             : canList ? Text(I18N::Game::MarketCollectAtClerk)
                                       : Text(I18N::Game::MarketClerkOnly);
    if (model.atClerk == atClerk && model.canList == canList && model.clerkHint == hint)
        return;

    model.atClerk = atClerk;
    model.canList = canList;
    model.clerkHint = hint;
    for (const char* field : {"at_clerk", "can_list", "clerk_hint"})
        m_RmlView.MarkDirty(field);

    if (!IsTabAvailable(model.tab))
    {
        model.tab = TAB_SEARCH;
        m_RmlView.MarkDirty("tab");
    }
}

void CGlobalMarketWindow::SyncResult()
{
    const MarketState& market = CurrentMarket();
    if (market.resultCount == m_SeenResultCount || !market.lastResult)
        return;

    m_SeenResultCount = market.resultCount;
    const Result result = *market.lastResult;
    const PendingAction action = std::exchange(m_PendingAction, PendingAction::None);
    // The page shown is stale (a listing was bought, listed, cancelled or collected, or a buy found it changed):
    // ask for it again with the same filters; the pacer keeps to the server's request interval.
    if (ChangesSearch(action, result))
        Search(m_Page);

    if (result != Result::Success)
    {
        SetMessage(UI::Market::ResultText(result), true);
        return;
    }

    switch (action)
    {
    case PendingAction::Buy:
        SetMessage(I18N::Game::MarketBought, false);
        break;
    case PendingAction::List:
        SetMessage(I18N::Game::MarketListed, false);
        m_SellItem.reset();
        m_RmlView.GetModel().sellPrice.clear();
        m_RmlView.GetModel().sellPrice2.clear();
        m_RmlView.MarkDirty("sell_price");
        m_RmlView.MarkDirty("sell_price2");
        break;
    case PendingAction::Cancel:
        SetMessage(I18N::Game::MarketListingCancelled, false);
        break;
    case PendingAction::Collect:
        SetMessage(I18N::Game::MarketCollected, false);
        break;
    case PendingAction::None:
        SetMessage(I18N::Game::MarketDone, false);
        break;
    }
}

void CGlobalMarketWindow::SyncSearchRows()
{
    const auto& page = CurrentMarket().page;
    // The page asked for came back empty (its last listings went): show the one before instead. Once: the request
    // moves m_Page off this page.
    if (page && page->page == m_Page)
    {
        if (const auto instead = PageInsteadOfEmpty(*page))
            Search(*instead);
    }

    GlobalMarketRmlModel& model = m_RmlView.GetModel();
    model.rows = page ? RowsOf(page->rows) : std::vector<GlobalMarketRowEntry>{};
    const int pages = page ? static_cast<int>((page->total + PageSize - 1) / PageSize) : 0;
    if (!page)
        model.pageText = Text(I18N::Game::WaitingForTheServer);
    else if (page->total == 0)
        model.pageText = Text(I18N::Game::MarketNothingFound);
    else
        model.pageText = Text(Format(I18N::Game::MarketPageOf, page->page + 1, pages, static_cast<int>(page->total)));

    model.canPrevious = page && page->page > 0;
    model.canNext = page && page->page + 1 < pages;
    m_pHoveredRowEl = nullptr;
    for (const char* field : {"rows", "page_text", "can_previous", "can_next"})
        m_RmlView.MarkDirty(field);
}

void CGlobalMarketWindow::SyncOwnRows()
{
    const auto& own = CurrentMarket().ownListings;
    GlobalMarketRmlModel& model = m_RmlView.GetModel();
    model.ownRows = own ? RowsOf(*own) : std::vector<GlobalMarketRowEntry>{};
    model.ownEmptyText = own && own->empty() ? Text(I18N::Game::MarketNoOwnListings) : Rml::String();
    m_pHoveredRowEl = nullptr;
    m_RmlView.MarkDirty("own_rows");
    m_RmlView.MarkDirty("own_empty_text");
}

void CGlobalMarketWindow::SyncCollection()
{
    const auto& collection = CurrentMarket().collection;
    GlobalMarketRmlModel& model = m_RmlView.GetModel();
    model.creditLines.clear();
    model.collectRows.clear();
    if (collection)
    {
        for (const Credit& credit : collection->credits)
            model.creditLines.push_back(Text(UI::Market::FormatPrice(credit.amount, credit.group, credit.number)));

        const auto entryOf = [](const std::vector<std::uint8_t>& data) {
            GlobalMarketCollectEntry entry;
            ITEM item{};
            if (UI::Market::MakeItem(data, item))
            {
                entry.name = Text(UI::Market::ItemLabel(item));
                entry.quality = Quality(item);
            }
            else
            {
                entry.name = "?";
            }
            return entry;
        };

        // What was sold to whom, and what of its payment is left.
        for (const Sale& sale : collection->sales)
        {
            GlobalMarketCollectEntry entry = entryOf(sale.item);
            entry.status = Text(I18N::Game::MarketStatusSold);
            entry.buyer = sale.buyer.empty() ? Rml::String("-") : Rml::String(sale.buyer);
            std::wstring amount;
            for (const Credit& part : sale.amounts)
            {
                if (!amount.empty())
                    amount += L" + ";
                amount += UI::Market::FormatPrice(part.amount, part.group, part.number);
            }
            entry.amount = Text(amount);
            model.collectRows.push_back(std::move(entry));
        }

        // The items: back from expired or cancelled listings, or bought by the player.
        for (const ReturnedItem& returned : collection->returned)
        {
            GlobalMarketCollectEntry entry = entryOf(returned.item);
            entry.status = Text(returned.status == ReturnStatus::Expired  ? I18N::Game::MarketStatusExpired
                                : returned.status == ReturnStatus::Bought ? I18N::Game::MarketStatusBought
                                                                          : I18N::Game::MarketStatusCancelled);
            entry.buyer = "-";
            entry.amount = Text(I18N::Game::MarketCollectTheItem);
            model.collectRows.push_back(std::move(entry));
        }
    }

    const bool empty = collection && collection->credits.empty() && collection->returned.empty();
    model.collectionEmptyText = empty ? Text(I18N::Game::MarketNothingToCollectYet) : Rml::String();
    for (const char* field : {"credit_lines", "collect_rows", "collection_empty_text"})
        m_RmlView.MarkDirty(field);
}

// Shown on the Sell tab while an item is chosen; the slot takes the item's inventory cells (20dp each).
void CGlobalMarketWindow::SyncSellItemPreview(bool visible)
{
    Rml::ElementDocument* document = m_RmlView.Document();
    const bool show = visible && document != nullptr && m_SellItem && m_RmlView.GetModel().tab == TAB_SELL;
    if (show && m_SellItem->item.Type != m_SellSlotType)
    {
        if (Rml::Element* slot = document->GetElementById("gm_sell_slot"))
        {
            const ITEM_ATTRIBUTE& attribute = ItemAttribute[m_SellItem->item.Type];
            const int columns = std::max(1, static_cast<int>(attribute.Width));
            const int rows = std::max(1, static_cast<int>(attribute.Height));
            slot->SetProperty("width", std::to_string(columns * InventoryCellDp) + "dp");
            slot->SetProperty("height", std::to_string(rows * InventoryCellDp) + "dp");
            m_SellSlotType = m_SellItem->item.Type;
        }
    }

    m_SellItemTarget.Sync(show ? document->GetElementById("gm_sell_item3d") : nullptr, show);
}

void CGlobalMarketWindow::RenderSellItem()
{
    Rml::ElementDocument* document = m_RmlView.Document();
    Rml::Element* slot = document != nullptr ? document->GetElementById("gm_sell_slot") : nullptr;
    Rml::Vector2f offset;
    Rml::Vector2f size;
    if (!m_SellItem || slot == nullptr || !UI::RmlBridge::DrawnContentBox(*slot, offset, size))
        return;

    const ITEM& item = m_SellItem->item;
    RenderItem3D(offset.x, offset.y, size.x, size.y, item.Type, item.Level, item.ExcellentFlags,
                 item.AncientDiscriminator, false);
}

void CGlobalMarketWindow::SyncSellBox()
{
    GlobalMarketRmlModel& model = m_RmlView.GetModel();
    const bool hasItem = m_SellItem.has_value();
    const Rml::String itemName = hasItem ? Text(UI::Market::ItemLabel(m_SellItem->item)) : Rml::String();
    if (model.hasSellItem != hasItem || model.sellItemName != itemName)
    {
        model.hasSellItem = hasItem;
        model.sellItemName = itemName;
        model.sellItemQuality = hasItem ? Quality(m_SellItem->item) : Rml::String();
        for (const char* field : {"has_sell_item", "sell_item_name", "sell_item_quality"})
            m_RmlView.MarkDirty(field);
    }

    const auto& rules = CurrentMarket().rules;
    if (!rules || (model.sellPrice == m_ShownSellPrice && m_SellCurrency == m_ShownSellCurrency &&
                   model.sellPrice2 == m_ShownSellPrice2 && m_SellCurrency2 == m_ShownSellCurrency2))
        return;

    m_ShownSellPrice = model.sellPrice;
    m_ShownSellCurrency = m_SellCurrency;
    m_ShownSellPrice2 = model.sellPrice2;
    m_ShownSellCurrency2 = m_SellCurrency2;
    const Price currency = SellCurrency();
    model.sellCurrencyText = Text(UI::Market::CurrencyName(currency.group, currency.number) + DropDownMark);
    model.sellCurrencyLabels.clear();
    model.sellCurrencyLabels.push_back(Text(UI::Market::CurrencyName(ZenGroup, 0)));
    for (const PriceItem& item : rules->priceItems)
        model.sellCurrencyLabels.push_back(Text(UI::Market::CurrencyName(item.group, item.number)));
    model.sellCurrencyIndex = m_SellCurrency;

    // The second part's dropdown: none, then the same currencies.
    model.sellCurrency2Labels.clear();
    model.sellCurrency2Labels.push_back(Text(I18N::Game::MarketNoSecondCurrency));
    for (const Rml::String& label : model.sellCurrencyLabels)
        model.sellCurrency2Labels.push_back(label);
    model.sellCurrency2Index = m_SellCurrency2;
    const Price currency2 = CurrencyAt(m_SellCurrency2 - 1);
    model.sellCurrency2Text = Text((m_SellCurrency2 > 0 ? UI::Market::CurrencyName(currency2.group, currency2.number)
                                                        : std::wstring(I18N::Game::MarketNoSecondCurrency)) +
                                   DropDownMark);

    const std::optional<Price> price = TypedSellPrice();
    const Price price2 = TypedSellPrice2().value_or(Price{0, ZenGroup, 0});
    const Price shown = price.value_or(currency);
    model.feeText =
        Text(Format(I18N::Game::MarketListingFee, UI::Market::FormatAmount(ListingFee(*rules, shown, price2)).c_str()));
    // The tax is taken from each part.
    Price payout2 = price2;
    payout2.amount = price2.IsSet() ? Payout(*rules, price2) : 0;
    Price payout = price.value_or(currency);
    payout.amount = price ? Payout(*rules, *price) : 0;
    // The tax of the first part; a W Coin part comes first and has its own tax.
    const int taxPercent = price && price->IsWCoin() ? rules->wCoinTaxPercent : rules->taxPercent;
    model.payoutText = price ? Text(Format(I18N::Game::MarketPayout, taxPercent,
                                           UI::Market::FormatListingPrice(payout, payout2).c_str()))
                             : Rml::String();
    model.rulesText = Text(Format(I18N::Game::MarketListingRules, static_cast<int>(rules->durationHours),
                                  static_cast<int>(rules->maximumListings)));
    for (const char* field :
         {"sell_currency_text", "sell_currency_labels", "sell_currency_index", "sell_currency2_text",
          "sell_currency2_labels", "sell_currency2_index", "fee_text", "payout_text", "rules_text"})
        m_RmlView.MarkDirty(field);
}
