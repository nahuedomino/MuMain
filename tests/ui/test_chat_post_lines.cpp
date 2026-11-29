#include <doctest.h>

#include "stdafx.h"

#include "UI/HUD/ChatLogWindow.h"

using mu::ui::window::CMessageText;
using mu::ui::window::IsPostMessage;

TEST_CASE("A chat line from the server's [POST] sender is a /post [ui][chat]")
{
    CHECK(IsPostMessage(L"[POST]", mu::ui::window::TYPE_CHAT_MESSAGE));
    CHECK_FALSE(IsPostMessage(L"Hero", mu::ui::window::TYPE_CHAT_MESSAGE));
    CHECK_FALSE(IsPostMessage(L"", mu::ui::window::TYPE_CHAT_MESSAGE));
    CHECK_FALSE(IsPostMessage(L"[post]", mu::ui::window::TYPE_CHAT_MESSAGE));
    // Only public chat: a whisper or a guild line from a character of that name is not a /post.
    CHECK_FALSE(IsPostMessage(L"[POST]", mu::ui::window::TYPE_WHISPER_MESSAGE));
    CHECK_FALSE(IsPostMessage(L"[POST]", mu::ui::window::TYPE_GUILD_MESSAGE));
}

TEST_CASE("A chat line keeps whether it belongs to a /post until it is released [ui][chat]")
{
    CMessageText line;
    REQUIRE(line.Create(L"", L"second line of a long post", mu::ui::window::TYPE_CHAT_MESSAGE, true));
    CHECK(line.IsPost());
    line.Release();
    CHECK_FALSE(line.IsPost());

    CMessageText normal;
    REQUIRE(normal.Create(L"Hero", L"hello", mu::ui::window::TYPE_CHAT_MESSAGE));
    CHECK_FALSE(normal.IsPost());
}
