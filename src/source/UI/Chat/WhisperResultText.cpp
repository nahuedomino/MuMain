#include "stdafx.h"

#include "UI/Chat/WhisperResultText.h"

#include "I18N/Game.h"

namespace UI::Chat
{
namespace
{
constexpr std::uint8_t ReceiverOffline = 0;

// Sent by MU Volta's server, an addition to the original values.
constexpr std::uint8_t ReceiverDoesNotExist = 2;
} // namespace

const wchar_t* WhisperResultText(std::uint8_t result)
{
    switch (result)
    {
    case ReceiverOffline:
        return I18N::Game::WhisperReceiverOffline;
    case ReceiverDoesNotExist:
        return I18N::Game::WhisperReceiverDoesNotExist;
    default:
        return nullptr;
    }
}
} // namespace UI::Chat
