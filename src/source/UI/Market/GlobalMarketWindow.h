#pragma once

#include "GameLogic/Market/GlobalMarketPackets.h"
#include "GameLogic/Market/GlobalMarketState.h"
#include "UI/Core/WindowManager.h"
#include "UI/Inventory/ItemCameraTarget.h"
#include "UI/RmlBridge/RmlThemedView.h"

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace Rml
{
class Element;
}

namespace mu::ui::window
{
// A listing row of the search or of the own listings.
struct GlobalMarketRowEntry
{
    Rml::String name;
    // "excellent", "ancient" or "" -- the theme colours the name.
    Rml::String quality;
    Rml::String price;
    Rml::String seller;
    Rml::String timeLeft;
    // The viewer's own listing: no Buy.
    bool own = false;
};

// A row of the Collect tab: a sale whose payment waits, or an item that waits (expired, cancelled or bought).
struct GlobalMarketCollectEntry
{
    Rml::String name;
    // "excellent", "ancient" or "" -- the theme colours the name.
    Rml::String quality;
    Rml::String status;
    Rml::String buyer;
    Rml::String amount;
};

// The fixed texts, built once per opening in the player's language.
struct GlobalMarketLabels
{
    Rml::String tabSearch, tabMyListings, tabSell, tabCollect;
    Rml::String name, search, forMyClass, excellent, ancient, previous, next;
    Rml::String columnItem, columnPrice, columnSeller, columnTimeLeft, buy, own, cancel;
    Rml::String sellHint, price, listButton, announce, proceeds, returned, collectAll, close;
    Rml::String columnStatus, columnBuyer, columnToCollect;
};

// The market window's model: the shared window frame's fields (window_shell.rml), the tabs and their contents.
struct GlobalMarketRmlModel
{
    bool positioned = false;
    float rootX = 0.f;
    float rootY = 0.f;
    bool hasTitle = true;
    Rml::String title;
    GlobalMarketLabels labels;

    int tab = 0;
    // At the market clerk: the Collect tab. canList: the Sell tab (the server may allow it away from the clerk).
    bool atClerk = false;
    bool canList = false;
    // What only the clerk does, while away from the clerk; nothing at the clerk.
    Rml::String clerkHint;
    Rml::String message;
    bool messageError = false;

    // The open dropdown (CGlobalMarketWindow::Dropdown), -1 for none: one field, so opening one closes the other.
    int openDropdown = -1;

    // Search. A dropdown shows its value's text closed and its entries' texts open, the chosen one marked.
    Rml::String searchName;
    Rml::String categoryText, sortText, currencyText;
    std::vector<Rml::String> categoryLabels, sortLabels, currencyLabels;
    int categoryIndex = 0, sortIndex = 0, currencyIndex = 0;
    bool forMyClass = false, onlyExcellent = false, onlyAncient = false;
    std::vector<GlobalMarketRowEntry> rows;
    Rml::String pageText;
    bool canPrevious = false, canNext = false;

    // My listings.
    std::vector<GlobalMarketRowEntry> ownRows;
    Rml::String ownEmptyText;

    // Sell.
    bool hasSellItem = false;
    Rml::String sellItemName, sellItemQuality;
    Rml::String sellPrice;
    // The optional second part: its amount and currency (entry 0 = none).
    Rml::String sellPrice2;
    Rml::String sellCurrency2Text;
    std::vector<Rml::String> sellCurrency2Labels;
    int sellCurrency2Index = 0;
    Rml::String sellCurrencyText, feeText, payoutText, rulesText;
    // The listing is announced with the player's /post (off by default).
    bool announce = false;
    std::vector<Rml::String> sellCurrencyLabels;
    int sellCurrencyIndex = 0;

    // Collect: the totals per currency, then a row per sale and per waiting item.
    std::vector<Rml::String> creditLines;
    std::vector<GlobalMarketCollectEntry> collectRows;
    Rml::String collectionEmptyText;
};

// MU Volta: the global market. The Y key opens it anywhere to search and buy; at the market clerk (NPC 547) the server
// opens it with collecting too. Selling shows wherever the server allows it (the opening's flags). Requests go to the
// server through UI::Market (GlobalMarketUpdates.h); its answers arrive in GameLogic::Market::CurrentMarket(). A window
// in the shared frame (window_shell.rml), dragged by any part that is not a control. An item to sell is picked up in
// the inventory and dropped on the sell box.
class CGlobalMarketWindow : public CObject
{
public:
    enum Tab
    {
        TAB_SEARCH = 0,
        TAB_MY_LISTINGS,
        TAB_SELL,
        TAB_COLLECT,
    };

    CGlobalMarketWindow() = default;
    virtual ~CGlobalMarketWindow();

    bool Create(CManager* pNewUIMng);
    void Release();

    bool UpdateMouseEvent() override;
    bool UpdateKeyEvent() override;
    bool Update() override;
    bool Render() override;
    // Enter searches and Esc closes while the name or price is typed.
    bool TakesTypingFrom(const Rml::ElementDocument* document) const override;

    float GetLayerDepth() override;
    float GetKeyEventOrder() override;

    void OpenningProcess();
    void ClosingProcess();

private:
    // The dropdowns, as the markup numbers them (global_market.rml).
    enum Dropdown
    {
        DROPDOWN_CATEGORY = 0,
        DROPDOWN_SORT,
        DROPDOWN_CURRENCY,
        DROPDOWN_SELL_CURRENCY,
        DROPDOWN_SELL_CURRENCY2,
        DROPDOWN_COUNT,
    };

    // What the last request was, so a success reads as what happened and the lists refresh.
    using PendingAction = GameLogic::Market::Action;

    // The item chosen to sell: its inventory slot and a copy for its name.
    struct SellItem
    {
        std::uint8_t slot = 0;
        ITEM item{};
    };

    void Close();
    void SelectTab(int tab);
    [[nodiscard]] bool IsTabAvailable(int tab) const;
    void Search(std::uint16_t page);
    void ChangePage(int delta);
    // The options window's custom dropdown (option_window.rml), not RmlUi's <select>: a click on the value opens or
    // closes the list, a click on an entry picks it. A search filter picked runs the search from page 1.
    void ToggleDropdown(int dropdown);
    void PickOption(int dropdown, int index);
    void CloseDropdown();
    void ToggleOption(const Rml::String& option);
    void AskBuy(int row);
    void AskCancel(int row);
    void TakePickedItem();
    void AskList();
    void Collect();
    void SetHoveredRow(Rml::Element* element, const std::vector<GameLogic::Market::Listing>* listings, int row);

    [[nodiscard]] GameLogic::Market::SearchQuery BuildQuery(std::uint16_t page) const;
    [[nodiscard]] std::optional<GameLogic::Market::Price> TypedSellPrice() const;
    // The second part as typed; nothing while its currency is none or its amount is empty or 0.
    [[nodiscard]] std::optional<GameLogic::Market::Price> TypedSellPrice2() const;
    [[nodiscard]] GameLogic::Market::Price SellCurrency() const;
    // A price currency by its sell dropdown entry: 0 = Zen, n = the server's price item n - 1.
    [[nodiscard]] GameLogic::Market::Price CurrencyAt(int entry) const;
    [[nodiscard]] bool IsTypingHere() const;

    void SyncRmlModel();
    void SyncLabels();
    void SyncServerAnswers();
    void SyncPlace();
    void SyncResult();
    void SyncSearchRows();
    void SyncOwnRows();
    void SyncCollection();
    void SyncSellBox();
    void SetMessage(const std::wstring& text, bool error);

    void OnRmlBuilt();
    void BindRmlModel(Rml::DataModelConstructor& c, GlobalMarketRmlModel& model);
    void BindEvents(Rml::DataModelConstructor& c);
    UI::RmlBridge::ThemedView<GlobalMarketRmlModel> m_RmlView{
        "global_market",
        [this](Rml::DataModelConstructor& c, GlobalMarketRmlModel& model) { BindRmlModel(c, model); },
        {{"Data/Interface/RmlUi/global_market.rml"}},
        {.afterBuild = [this] { OnRmlBuilt(); }, .beforeUnload = [this] { ForgetElements(); }}};
    void ForgetElements();

    CManager* m_pNewUIMng = nullptr;
    bool m_LabelsBuilt = false;
    std::uint32_t m_SeenRevision = 0;
    std::uint32_t m_SeenResultCount = 0;
    PendingAction m_PendingAction = PendingAction::None;

    // Search filters (the model shows their texts).
    int m_CategoryGroup = -1;
    GameLogic::Market::Sort m_Sort = GameLogic::Market::Sort::Newest;
    GameLogic::Market::CurrencyFilter m_CurrencyFilter = GameLogic::Market::CurrencyFilter::Any;
    std::uint16_t m_Page = 0;

    std::optional<SellItem> m_SellItem;
    // 0 = Zen, n = the server's price item n - 1.
    int m_SellCurrency = 0;
    // 0 = no second part, n = CurrencyAt(n - 1).
    int m_SellCurrency2 = 0;
    Rml::String m_ShownSellPrice;
    Rml::String m_ShownSellPrice2;
    int m_ShownSellCurrency = -1;
    int m_ShownSellCurrency2 = -1;

    // The row under the pointer, for the item tooltip.
    Rml::Element* m_pHoveredRowEl = nullptr;
    std::optional<ITEM> m_HoveredItem;

    Rml::Element* m_pPanelEl = nullptr;

    // The item to sell, drawn in its slot on the Sell tab as the inventory draws it. Last, so it is destroyed first.
    void RenderSellItem();
    void SyncSellItemPreview(bool visible);
    // The item type the slot is sized for, -1 for none yet.
    int m_SellSlotType = -1;
    UI::Items::ItemCameraTarget m_SellItemTarget{[this](const Rml::Vector2f&, const Rml::Vector2f&)
                                                 { RenderSellItem(); }};
};
} // namespace mu::ui::window
