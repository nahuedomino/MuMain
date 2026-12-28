// Tests of the chat text for the answer to a whisper which wasn't delivered (C1 0C).

#include "I18N/Game.h"
#include "UI/Chat/WhisperResultText.h"

#include "doctest.h"

using UI::Chat::WhisperResultText;

TEST_CASE("an undelivered whisper says why [network][chat]")
{
    CHECK(WhisperResultText(0) == I18N::Game::WhisperReceiverOffline);
    CHECK(WhisperResultText(2) == I18N::Game::WhisperReceiverDoesNotExist);
}

TEST_CASE("a delivered whisper and unknown answers show nothing [network][chat]")
{
    CHECK(WhisperResultText(1) == nullptr);
    CHECK(WhisperResultText(3) == nullptr);
}
