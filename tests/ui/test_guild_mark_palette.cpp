#include <doctest.h>

#include "Guild/GuildMarkPalette.h"

TEST_CASE("guild mark cells use CreateGuildMark's palette, index 0 transparent [ui][guild]")
{
    using Guild::MarkPalette::CellColor;
    CHECK(CellColor(0) == "#00000000");
    CHECK(CellColor(1) == "#000000ff");
    CHECK(CellColor(3) == "#ffffffff");
    CHECK(CellColor(4) == "#ff0000ff");
    CHECK(CellColor(11) == "#0080ffff");
    CHECK(CellColor(15) == "#ff0080ff");
    CHECK(CellColor(16) == "#00000000");
    CHECK(CellColor(-1) == "#00000000");
}

TEST_CASE("guild mark palette: the editor's swatches are the finished mark's colours [ui][guild]")
{
    // The TESTGM case of 2026-12-16: cells picked as cyan, purple and light green came out
    // yellow, pink and another green, because the editor showed red and blue swapped.
    using Guild::MarkPalette::CellColor;
    CHECK(CellColor(6) == "#ffff00ff");  // yellow
    CHECK(CellColor(9) == "#00ff80ff");  // light green
    CHECK(CellColor(10) == "#00ffffff"); // cyan
    CHECK(CellColor(13) == "#8000ffff"); // purple
}
