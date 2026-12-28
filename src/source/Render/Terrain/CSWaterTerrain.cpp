//////////////////////////////////////////////////////////////////////////
//  CSWaterTerrain.cpp
//////////////////////////////////////////////////////////////////////////

#include "stdafx.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <vector>

#include "Core/Utilities/Random.h"
#include "Render/Textures/ZzzOpenglUtil.h"
#include "Engine/Object/ZzzInfomation.h"
#include "Render/Models/ZzzBMD.h"
#include "Engine/Object/ZzzObject.h"
#include "Render/Textures/ZzzTexture.h"
#include "Engine/Object/ZzzCharacter.h"
#include "Scenes/SceneCore.h"
#include "Engine/Object/ZzzInterface.h"
#include "Engine/Object/ZzzInventory.h"
#include "Render/Terrain/ZzzLodTerrain.h"
#include "CSWaterTerrain.h"
#include "World/MapInfra/MapManager.h"
#include "Render/Renderer/MuRenderer.h"
#include "Render/Renderer/RenderUtils.h"

extern  double   WorldTime;
extern  float   TerrainMappingAlpha[TERRAIN_SIZE * TERRAIN_SIZE];

namespace
{
    constexpr double kAutoWaveIntervalMs = (40.0 / 25.0) * 1000.0; // 1600 ms
    constexpr float kDefaultWaterHeight = 350.0f;
    constexpr float kTileHeightOffset = 400.0f;

    // The water surface under everything the camera sees, whatever the window's shape and the zoom are.
    Render::Terrain::WaterGrid VisibleWaterGrid()
    {
        float minX, minY, maxX, maxY;
        GetFrustrumHullBox(minX, minY, maxX, maxY);
        return Render::Terrain::WaterGridCovering(minX, minY, maxX, maxY);
    }

    bool IsWaterCellVisible(int x, int y)
    {
        constexpr float cellsPerTile = Render::Terrain::WaterCellsPerTile;
        return TestFrustrum2D((x + 0.5f) / cellsPerTile, (y + 0.5f) / cellsPerTile, 0.f);
    }
}

void CSWaterTerrain::Init(void)
{
    Vector(1.f, -1.f, 1.f, m_vLightVector);
}

void CSWaterTerrain::Update(void)
{
    if (!gMapManager.InHellas(m_iMapIndex))
    {
        // We're not in Kalima, so we don't need to update.
        return;
    }

    SpawnAmbientWave(WorldTime);

    m_iWaterPage ^= 1;
    calcWave();
    calcBaseWave();
}

void CSWaterTerrain::Render(void)
{
    if (!gMapManager.InHellas(m_iMapIndex)) return;

    CreateTerrain(VisibleWaterGrid());
    if (m_iTriangleList.empty()) return;

    static thread_local std::vector<mu::Vertex3D> vertices;
    vertices.resize(m_iTriangleList.size());
    const std::uint32_t waterColor = mu::PackABGR(0.2f, 0.5f, 0.65f, 1.f);
    for (std::size_t i = 0; i < vertices.size(); ++i)
    {
        const auto& position = m_Vertices[m_iTriangleList[i]];
        const auto& normal = m_Normals[m_iTriangleList[i]];
        // The texture follows the waves: its coordinates come from the normal.
        vertices[i] = {
            position[0], position[1], position[2], 0.f, 0.f, 1.f,
            normal[1] * 0.5f + 0.5f, normal[2] * 0.5f + 0.1f, waterColor,
        };
    }
    EnableAlphaTest();
    BindTexture(BITMAP_MAPTILE);
    mu::GetRenderer().RenderTriangles(vertices, 0u);

    for (std::size_t i = 0; i < vertices.size(); ++i)
    {
        const auto& normal = m_Normals[m_iTriangleList[i]];
        const float alpha = 1.f - VectorDotProduct(normal, m_vLightVector);
        vertices[i].color = mu::PackABGR(alpha, alpha * 2.5f, alpha * 3.f, 1.f);
    }
    EnableAlphaBlend();
    BindTexture(BITMAP_MAPTILE + 1);
    mu::GetRenderer().RenderTriangles(vertices, 0u);
}

void CSWaterTerrain::SpawnAmbientWave(double currentTimeMs)
{
    if ((currentTimeMs - m_lastAutoWaveTime) < kAutoWaveIntervalMs)
    {
        return;
    }

    const int heroWaveX = static_cast<int>(Hero->PositionX * 2.0f);
    const int waveX = heroWaveX + Random::RangeInt(-15, 14);
    const int waveY = static_cast<int>((Hero->PositionY) * 2) + 25;
    addSineWave(waveX, waveY, 20, 2, 2000);
    m_lastAutoWaveTime = currentTimeMs;
}

float CSWaterTerrain::SurfaceHeight(int x, int y) const
{
    if (x < 0 || y < 0 || x >= WATER_TERRAIN_SIZE || y >= WATER_TERRAIN_SIZE)
        return kDefaultWaterHeight;

    const int offset = x + (y * WATER_TERRAIN_SIZE);
    const float baseWaves = (m_iWaveHeight[2][offset] + m_iWaveHeight[3][offset]) / 2.f;
    return kDefaultWaterHeight + (m_iWaveHeight[m_iWaterPage][offset] + baseWaves) * 0.5f;
}

void CSWaterTerrain::CreateTerrain(const Render::Terrain::WaterGrid& grid)
{
    m_iTriangleList.clear();
    m_Vertices.resize(static_cast<std::size_t>(grid.VertexCount()));
    m_Normals.assign(static_cast<std::size_t>(grid.VertexCount()), {});

    for (int row = 0; row < grid.rows; ++row)
    {
        for (int column = 0; column < grid.columns; ++column)
        {
            const int x = grid.firstX + column;
            const int y = grid.firstY + row;
            const int offset = column + (row * grid.columns);
            m_Vertices[offset] = { x * WAVE_SCALE, y * WAVE_SCALE, SurfaceHeight(x, y) };

            if (column + 1 >= grid.columns || row + 1 >= grid.rows || !IsWaterCellVisible(x, y))
                continue;

            const int right = offset + 1;
            const int below = offset + grid.columns;
            const int belowRight = below + 1;
            // The diagonals alternate by map cell, so that they stay in place while the grid moves with the camera.
            if (((x + y) & 1) == 0)
                m_iTriangleList.insert(m_iTriangleList.end(),
                                       { offset, right, belowRight, offset, belowRight, below });
            else
                m_iTriangleList.insert(m_iTriangleList.end(), { offset, right, below, right, belowRight, below });
        }
    }

    for (std::size_t i = 0; i < m_iTriangleList.size(); i += 3)
    {
        const int* corners = &m_iTriangleList[i];
        vec3_t faceNormal;
        FaceNormalize(m_Vertices[corners[0]].data(), m_Vertices[corners[1]].data(), m_Vertices[corners[2]].data(),
                      faceNormal);
        for (int corner = 0; corner < 3; ++corner)
        {
            auto& normal = m_Normals[corners[corner]];
            VectorAdd(faceNormal, normal, normal);
        }
    }

    for (auto& normal : m_Normals)
    {
        if (normal[0] != 0.f || normal[1] != 0.f || normal[2] != 0.f)
            VectorNormalize(normal.data());
    }
}

void CSWaterTerrain::addSineWave(int x, int y, int radiusX, int radiusY, int height)
{
    if (radiusX <= 0 || radiusY <= 0 || height == 0)
    {
        return;
    }

    int* waveBuffer = m_iWaveHeight[m_iWaterPage].data();

    const float length = (1024.f / static_cast<float>(radiusX)) * (1024.f / static_cast<float>(radiusX));

    if (x < 0)
    {
        const int minX = 1 + radiusX;
        const int maxX = WATER_TERRAIN_SIZE - radiusX - 1;
        x = Random::RangeInt(minX, std::max<int>(minX, maxX));
    }
    if (y < 0)
    {
        const int minY = 1 + radiusY;
        const int maxY = WATER_TERRAIN_SIZE - radiusY - 1;
        y = Random::RangeInt(minY, std::max<int>(minY, maxY));
    }

    const int radsquare = (radiusX * radiusY);

    int left = -radiusX;
    int right = radiusX;
    int top = -radiusY;
    int bottom = radiusY;

    // Perform edge clipping...
    if ((x - radiusX) < 1) left -= (x - radiusX - 1);
    if ((y - radiusY) < 1) top -= (y - radiusY - 1);
    if ((x + radiusX) > WATER_TERRAIN_SIZE - 1) right -= (x + radiusX - WATER_TERRAIN_SIZE + 1);
    if ((y + radiusY) > WATER_TERRAIN_SIZE - 1) bottom -= (y + radiusY - WATER_TERRAIN_SIZE + 1);

    for (int cy = top; cy < bottom; ++cy)
    {
        for (int cx = left; cx < right; ++cx)
        {
            const int square = cy * cy + cx * cx;
            if (square < radsquare)
            {
                const float dist = std::sqrt(static_cast<float>(square) * length);
                int   sine = static_cast<int>((std::cos(dist) + 0xffff) * height) >> 19;
                sine *= FPS_ANIMATION_FACTOR;
                waveBuffer[WATER_TERRAIN_SIZE * (cy + y) + cx + x] += sine;
            }
        }
    }
}

void    CSWaterTerrain::calcBaseWave(void)
{
    /*
        if ( rand_fps_check(10) )
        {
            m_iSelectWaveX = Random::Rand()%WATER_TERRAIN_SIZE;
            m_iSelectWaveY = Random::Rand()%WATER_TERRAIN_SIZE;
            m_iAddHeight   = Random::Rand()%20+10;
        }
    */
    int MaxHeight;
    int offset;
    const Render::Terrain::WaterGrid grid = VisibleWaterGrid();
    const int StartX = std::max<int>(0, grid.firstX);
    const int StartY = std::max<int>(0, grid.firstY);
    const int EndX = std::min<int>(WATER_TERRAIN_SIZE, grid.firstX + grid.columns);
    const int EndY = std::min<int>(WATER_TERRAIN_SIZE, grid.firstY + grid.rows);
    for (int i = StartY; i < EndY; i++)        //  y
    {
        for (int j = StartX; j < EndX; j++)    //  x
        {
            offset = j + (i * WATER_TERRAIN_SIZE);

            //  ū ���ΰ
            float alpha = 0.f;//TerrainMappingAlpha[(j/2)+(i/2)*WATER_TERRAIN_SIZE];

            MaxHeight = (int)(sin((WorldTime * 0.005f) + (i * 0.1f) + (j * 0.1f)) * 50 * (1 + alpha));
            m_iWaveHeight[2][offset] = (int)(MaxHeight - sin((WorldTime * 0.003f) + (j * 0.1f) + (i * 0.5f)) * 50 * (1 + alpha));

            //  ���� ���ΰ
            MaxHeight = (int)(sin((WorldTime * 0.001f) + (i * 0.5f) + (j * 0.5f)) * 25 * (1 + alpha));
            m_iWaveHeight[3][offset] = (int)(MaxHeight - sin((WorldTime * 0.002f) + (j * 1.f) + (i * 0.3f)) * 25 * (1 + alpha));
        }
    }
}

void CSWaterTerrain::calcWave(void)
{
    int newh;

    int* newptr = m_iWaveHeight[m_iWaterPage].data();
    int* oldptr = m_iWaveHeight[m_iWaterPage ^ 1].data();

    int x;
    int y = (WATER_TERRAIN_SIZE - 1) * WATER_TERRAIN_SIZE;
    for (int count = WATER_TERRAIN_SIZE + 1; count < y; count += 2)
    {
        for (x = count + WATER_TERRAIN_SIZE - 2; count < x; count++)
        {
            newh = ((oldptr[count + WATER_TERRAIN_SIZE]
                + oldptr[count - WATER_TERRAIN_SIZE]
                + oldptr[count + 1]
                + oldptr[count - 1]
                ) >> 1)
                - newptr[count];
            newh *= FPS_ANIMATION_FACTOR;
            newptr[count] = newh - (newh >> 4);
        }
    }
}

float CSWaterTerrain::GetWaterTerrain(float xf, float yf)
{
    int x = static_cast<int>(xf / TERRAIN_SCALE * 2);
    int y = static_cast<int>(yf / TERRAIN_SCALE * 2);

    x = std::clamp(x, 0, WATER_TERRAIN_SIZE - 1);
    y = std::clamp(y, 0, WATER_TERRAIN_SIZE - 1);

    float fHeight;
    if (m_iWaterPage)
    {
        fHeight = m_iWaveHeight[1][x + (y * WATER_TERRAIN_SIZE)] + kDefaultWaterHeight;
    }
    else
    {
        fHeight = m_iWaveHeight[0][x + (y * WATER_TERRAIN_SIZE)] + kDefaultWaterHeight;
    }

    float fHeight1 = m_iWaveHeight[2][x + (y * WATER_TERRAIN_SIZE)] + kDefaultWaterHeight;
    fHeight1 += m_iWaveHeight[3][x + (y * WATER_TERRAIN_SIZE)] + kDefaultWaterHeight;
    fHeight = (fHeight + fHeight1 / 2.f) * 0.25f;

    return fHeight;
}

void CSWaterTerrain::RenderWaterAlphaBitmap(int Texture, float xf, float yf, float SizeX, float SizeY, vec3_t Light, float Rotation, float Alpha, float Height)
{
    const std::uint32_t waterBitmapColor = mu::PackABGR(Light[0], Light[1], Light[2], Alpha);

    vec3_t Angle;
    Vector(0.f, 0.f, Rotation, Angle);
    float Matrix[3][4];
    AngleMatrix(Angle, Matrix);

    BindTexture(Texture);
    float mxf = (xf / TERRAIN_SCALE * 2);
    float myf = (yf / TERRAIN_SCALE * 2);
    int   mxi = (int)(mxf);
    int   myi = (int)(myf);

    float sizeMax = std::max<float>(SizeX, SizeY);
    float TexU = (((float)mxi - mxf) + 0.5f * sizeMax);
    float TexV = (((float)myi - myf) + 0.5f * sizeMax);
    float TexScaleU = 1.f / sizeMax;
    float TexScaleV = 1.f / sizeMax;
    sizeMax = static_cast<float>(static_cast<int>(sizeMax) + 1);
    float Aspect = SizeX / SizeY;
    for (float y = -sizeMax; y <= sizeMax; y += 1.f)
    {
        for (float x = -sizeMax; x <= sizeMax; x += 1.f)
        {
            vec3_t p1[4], p2[4];
            Vector((TexU + x) * TexScaleU, (TexV + y) * TexScaleV, 0.f, p1[0]);
            Vector((TexU + x + 1.f) * TexScaleU, (TexV + y) * TexScaleV, 0.f, p1[1]);
            Vector((TexU + x + 1.f) * TexScaleU, (TexV + y + 1.f) * TexScaleV, 0.f, p1[2]);
            Vector((TexU + x) * TexScaleU, (TexV + y + 1.f) * TexScaleV, 0.f, p1[3]);
            //bool Clip = false;
            for (int i = 0; i < 4; i++)
            {
                p1[i][0] -= 0.5f;
                p1[i][1] -= 0.5f;
                VectorRotate(p1[i], Matrix, p2[i]);
                p2[i][0] *= Aspect;
                p2[i][0] += 0.5f;
                p2[i][1] += 0.5f;
                //if((p2[i][0]>=0.f && p2[i][0]<=1.f) || (p2[i][1]>=0.f && p2[i][1]<=1.f)) Clip = true;
            }
            //if(Clip==true)
            RenderWaterBitmapTile((float)mxi + x, (float)myi + y, 1.f, 1, p2, false, Alpha, Height,
                                  waterBitmapColor);
        }
    }
}

void CSWaterTerrain::RenderWaterBitmapTile(float xf, float yf, float lodf, int lodi, vec3_t c[4], bool LightEnable,
                                           float Alpha, float Height, std::uint32_t fallbackColor)
{
    vec3_t TerrainVertex[4];
    int xi = (int)xf;
    int yi = (int)yf;
    if (xi < 0 || yi < 0 || xi >= TERRAIN_SIZE_MASK || yi >= TERRAIN_SIZE_MASK) return;
    float TileScale = WAVE_SCALE;
    float sx = xf * WAVE_SCALE;
    float sy = yf * WAVE_SCALE;
    int TerrainIndex1 = xi + (yi * WATER_TERRAIN_SIZE);
    int TerrainIndex2 = xi + lodi + (yi * WATER_TERRAIN_SIZE);
    int TerrainIndex3 = xi + lodi + ((yi + lodi) * WATER_TERRAIN_SIZE);
    int TerrainIndex4 = xi + ((yi + lodi) * WATER_TERRAIN_SIZE);
    Vector(sx, sy, m_iWaveHeight[0][TerrainIndex1] + kTileHeightOffset + Height, TerrainVertex[0]);
    Vector(sx + TileScale, sy, m_iWaveHeight[0][TerrainIndex2] + kTileHeightOffset + Height, TerrainVertex[1]);
    Vector(sx + TileScale, sy + TileScale, m_iWaveHeight[0][TerrainIndex3] + kTileHeightOffset + Height, TerrainVertex[2]);
    Vector(sx, sy + TileScale, m_iWaveHeight[0][TerrainIndex4] + kTileHeightOffset + Height, TerrainVertex[3]);

    vec3_t Light[4];
    if (LightEnable)
    {
        VectorCopy(PrimaryTerrainLight[TerrainIndex1], Light[0]);
        VectorCopy(PrimaryTerrainLight[TerrainIndex2], Light[1]);
        VectorCopy(PrimaryTerrainLight[TerrainIndex3], Light[2]);
        VectorCopy(PrimaryTerrainLight[TerrainIndex4], Light[3]);
    }

    mu::Vertex3D vertices[4];
    for (int i = 0; i < 4; i++)
    {
        std::uint32_t color = fallbackColor;
        if (LightEnable)
            color = mu::PackABGR(Light[i][0], Light[i][1], Light[i][2], Alpha);
        vertices[i] = {
            TerrainVertex[i][0], TerrainVertex[i][1], TerrainVertex[i][2], 0.f, 0.f, 1.f,
            c[i][0], c[i][1], color,
        };
    }
    mu::GetRenderer().RenderQuad3D(vertices, 0u);
}
