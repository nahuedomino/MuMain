//////////////////////////////////////////////////////////////////////////
//  CSWaterTerrain.h
//////////////////////////////////////////////////////////////////////////
#ifndef __CSWATER_TERRAIN_H__
#define __CSWATER_TERRAIN_H__

#include <array>
#include <cstdint>
#include <vector>

#include "Render/Terrain/WaterGrid.h"

class CSWaterTerrain
{
private:
    using WaveHeightGrid = std::array<int, WATER_TERRAIN_SIZE * WATER_TERRAIN_SIZE>;

    int     m_iMapIndex;
    std::array<WaveHeightGrid, 4> m_iWaveHeight{};
    int     m_iWaterPage;

    vec3_t  m_vLightVector;
    std::vector<std::array<float, 3>> m_Vertices;
    std::vector<std::array<float, 3>> m_Normals;
    std::vector<int> m_iTriangleList;

    double  m_lastAutoWaveTime;

    void    calcBaseWave(void);
    void    calcWave(void);

    void    CreateTerrain(const Render::Terrain::WaterGrid& grid);
    float   SurfaceHeight(int x, int y) const;
    void    RenderWaterBitmapTile(float xf, float yf, float lodf, int lodi, vec3_t c[4], bool LightEnable,
                                  float Alpha, float Height, std::uint32_t fallbackColor);

    void    SpawnAmbientWave(double currentTimeMs);

public:
    CSWaterTerrain(int map)
        : m_iMapIndex(map)
        , m_iWaterPage(0)
        , m_lastAutoWaveTime(0.0)
    {
        Init();
    };
    ~CSWaterTerrain(void) {};

    void    Init(void);
    void    Update(void);
    void    Render(void);

    void    addSineWave(int x, int y, int radiusX, int radiusY, int height);
    float   GetWaterTerrain(float xf, float yf);
    void    RenderWaterAlphaBitmap(int Texture, float xf, float yf, float SizeX, float SizeY, vec3_t Light, float Rotation, float Alpha, float Height);
};

#endif// __CSWATER_TERRAIN_H__
