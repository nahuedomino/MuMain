#pragma once

#include <cstdint>
#include <span>
#include <vector>

// MU Volta: the global market's traffic: the requests the window and the hotkey queue (sent at the server's pace,
// GameLogic::Market::RequestPacer) and the server's answers (C2 FA 06-0B).
namespace UI::Market
{
// Queues a market request packet (GameLogic::Market::Build...).
void Request(std::vector<std::uint8_t> packet);

// Sends the queued request that is due; called every frame.
void SendDueRequest();

// Tells the server the UI language (C1 FB 10) now, and again whenever the player changes it while in game; called
// every time a character enters the game. Sent directly: the server answers it before its request throttle.
void TellUiLanguage();

// The hotkey: closes the open window, else asks the server to open it (it opens on the server's answer).
void ToggleWindow();

// A market answer of the server. The opening (06) shows the window (and the inventory at the clerk), a sale (0B) is
// told in the system messages, a result while the window is closed too; the rest goes to the window.
void ReceiveResponse(std::span<const std::uint8_t> packet);
} // namespace UI::Market
