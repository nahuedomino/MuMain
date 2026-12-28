#pragma once

#include <algorithm>
#include <cmath>

// The part of the underwater maps' (Kalima) water surface that one frame computes and draws, in water cells.
// A terrain tile is WaterCellsPerTile cells wide.
namespace Render::Terrain
{
    constexpr int WaterCellsPerTile = 2;

    // Bounds the work of a camera that sees very far (the editor's); the players' cameras stay well below it.
    constexpr int MaxWaterGridVertices = 256;

    struct WaterGrid
    {
        int firstX = 0;
        int firstY = 0;
        int columns = 0; // Vertices, one more than the cells between them.
        int rows = 0;

        int VertexCount() const { return columns * rows; }
    };

    // The grid that covers the given area of the ground, in terrain tiles. It may reach outside of the map.
    inline WaterGrid WaterGridCovering(float minTileX, float minTileY, float maxTileX, float maxTileY)
    {
        if (!(minTileX < maxTileX) || !(minTileY < maxTileY))
            return {};

        const auto coverAxis = [](float minTile, float maxTile, int& first, int& count)
        {
            const int begin = static_cast<int>(std::floor(minTile * WaterCellsPerTile));
            const int end = static_cast<int>(std::ceil(maxTile * WaterCellsPerTile));
            count = std::min(end - begin + 1, MaxWaterGridVertices);
            first = begin + (end - begin + 1 - count) / 2;
        };

        WaterGrid grid;
        coverAxis(minTileX, maxTileX, grid.firstX, grid.columns);
        coverAxis(minTileY, maxTileY, grid.firstY, grid.rows);
        return grid;
    }
}
