#pragma once

#include <cstdint>

namespace UI::Chat
{
// The chat text for the server's answer to a whisper (C1 0C), or null when there is nothing to tell.
const wchar_t* WhisperResultText(std::uint8_t result);
} // namespace UI::Chat
