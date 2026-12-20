#include "stdafx.h"
#include "UI/Market/GlobalMarketUpdates.h"

#include "GameLogic/Market/GlobalMarketPackets.h"
#include "GameLogic/Market/GlobalMarketState.h"
#include "GameLogic/Market/RequestPacer.h"
#include "I18N/All.h"
#include "Network/Server/WSclient.h"
#include "Scenes/SceneCore.h"
#include "UI/Chat/ChatMessages.h"
#include "UI/Core/WindowAccess.h"
#include "UI/Market/MarketTexts.h"

namespace UI::Market
{
namespace
{
using namespace GameLogic::Market;

// The server tells the seller of the sale itself (a system message, and a reminder at login): the client only
// brings an open window up to date.
void ReceiveSold(std::span<const std::uint8_t> packet)
{
    if (!ParseSold(packet))
        return;

    const auto& rules = CurrentMarket().rules;
    const bool windowOpen = UI::Windows::IsVisible(mu::ui::window::INTERFACE_GLOBAL_MARKET);
    for (const RequestType type : RequestsAfterSale(windowOpen, rules && rules->atClerk))
        Request(BuildRequest(type));
}

void ShowOpenedWindow()
{
    const auto& rules = CurrentMarket().rules;
    if (!UI::Windows::IsVisible(mu::ui::window::INTERFACE_GLOBAL_MARKET))
        UI::Windows::Show(mu::ui::window::INTERFACE_GLOBAL_MARKET);

    // At the clerk the player sells from the inventory.
    if (rules && rules->atClerk && !UI::Windows::IsVisible(mu::ui::window::INTERFACE_INVENTORY))
        UI::Windows::Show(mu::ui::window::INTERFACE_INVENTORY);
}

// The window shows the results itself; while it is closed (the market is disabled on the hotkey), the chat does.
void TellResultIfClosed()
{
    const auto& result = CurrentMarket().lastResult;
    if (!result || UI::Windows::IsVisible(mu::ui::window::INTERFACE_GLOBAL_MARKET))
        return;

    const bool success = *result == Result::Success;
    UI::Chat::PostSystem(ResultText(*result),
                         success ? mu::ui::window::TYPE_SYSTEM_MESSAGE : mu::ui::window::TYPE_ERROR_MESSAGE);
}
void SendUiLanguage()
{
    if (SocketClient == nullptr)
        return;

    const auto packet = BuildLanguageRequest(I18N::GetCurrentLocale());
    SocketClient->Send(packet.data(), static_cast<int32_t>(packet.size()));
}

// The player changed the UI language (options window); out of the game the next entry tells it.
void OnUiLanguageChanged(void* /*context*/) noexcept
{
    if (SceneFlag != MAIN_SCENE)
        return;

    try
    {
        SendUiLanguage();
    }
    catch (...)
    {
        // Out of memory: the server keeps the language it had until the next entry.
    }
}
} // namespace

void TellUiLanguage()
{
    // Registering twice is ignored (I18N::RegisterLocaleObserver).
    I18N::RegisterLocaleObserver(&OnUiLanguageChanged, nullptr);
    SendUiLanguage();
}

void Request(std::vector<std::uint8_t> packet)
{
    MarketRequests().Enqueue(std::move(packet));
}

void SendDueRequest()
{
    if (SocketClient == nullptr)
        return;

    if (auto packet = MarketRequests().Next(RequestPacer::Clock::now()))
        SocketClient->Send(packet->data(), static_cast<int32_t>(packet->size()));
}

void ToggleWindow()
{
    if (UI::Windows::IsVisible(mu::ui::window::INTERFACE_GLOBAL_MARKET))
    {
        UI::Windows::Hide(mu::ui::window::INTERFACE_GLOBAL_MARKET);
        return;
    }

    Request(BuildRequest(RequestType::Open));
}

void ReceiveResponse(std::span<const std::uint8_t> packet)
{
    const auto type = GetResponseType(packet);
    if (!type)
        return;

    if (*type == ResponseType::Sold)
    {
        ReceiveSold(packet);
        return;
    }

    auto& market = CurrentMarket();
    // A new opening starts without the old answers; an open window (the player talks to the clerk) keeps its page.
    if (*type == ResponseType::Open && !UI::Windows::IsVisible(mu::ui::window::INTERFACE_GLOBAL_MARKET))
        market.ForgetAnswers();

    if (!market.Apply(packet))
        return;

    if (*type == ResponseType::Open)
        ShowOpenedWindow();
    else if (*type == ResponseType::Result)
        TellResultIfClosed();
}
} // namespace UI::Market
