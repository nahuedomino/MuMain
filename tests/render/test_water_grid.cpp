#include <doctest.h>

#include "Render/Terrain/WaterGrid.h"

#include <limits>

using Render::Terrain::MaxWaterGridVertices;
using Render::Terrain::WaterGrid;
using Render::Terrain::WaterGridCovering;

TEST_CASE("the water grid covers the whole visible area")
{
    // A wide window sees about this much around a character at (105, 84).
    const WaterGrid grid = WaterGridCovering(88.3f, 73.2f, 123.7f, 108.9f);

    CHECK(grid.firstX <= 88.3f * 2);
    CHECK(grid.firstY <= 73.2f * 2);
    CHECK(grid.firstX + grid.columns - 1 >= 123.7f * 2);
    CHECK(grid.firstY + grid.rows - 1 >= 108.9f * 2);
    CHECK(grid.VertexCount() == grid.columns * grid.rows);
}

TEST_CASE("the water grid reaches outside of the map at its border")
{
    const WaterGrid grid = WaterGridCovering(-7.6f, -3.f, 20.f, 20.f);

    CHECK(grid.firstX == -16);
    CHECK(grid.firstY == -6);
}

TEST_CASE("the water grid of a camera that sees very far is limited around the area's centre")
{
    const WaterGrid grid = WaterGridCovering(0.f, 0.f, 400.f, 10.f);

    CHECK(grid.columns == MaxWaterGridVertices);
    CHECK(grid.firstX + grid.columns / 2 == doctest::Approx(400).epsilon(0.01));
    CHECK(grid.rows == 21);
}

TEST_CASE("no visible area, no water grid")
{
    CHECK(WaterGridCovering(0.f, 0.f, 0.f, 0.f).VertexCount() == 0);
    CHECK(WaterGridCovering(5.f, 0.f, 1.f, 8.f).VertexCount() == 0);
    const float nan = std::numeric_limits<float>::quiet_NaN();
    CHECK(WaterGridCovering(nan, 0.f, nan, 8.f).VertexCount() == 0);
}
