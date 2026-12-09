#include "stdafx.h"
#include "doctest.h"

#include "Engine/Object/ZzzCharacter.h"
#include "Render/Effects/ZzzEffect.h"
#include "Render/Models/ZzzBMD.h"
#include "World/MapInfra/w_MapProcess.h"

#include "EffectTestData.h"

#include <memory>

// Expansion of Wizardry's aura (MODEL_SWELL_OF_MAGICPOWER_BUFF_EFF) follows its owner. Other clients delete a
// character that teleports (the server takes it out of their view for 1.5 s) and the aura stayed, glowing at the
// deleted character's old position (MU Volta, 2026-12-09).
namespace
{
constexpr int OwnerIndex = 1;

struct AuraScope
{
    std::unique_ptr<BMD[]> models{new BMD[MAX_MODELS]};
    std::unique_ptr<CHARACTER[]> characters{new CHARACTER[MAX_CHARACTERS_CLIENT]{}};
    BMD* previousModels = Models;
    CHARACTER* previousCharacters = CharactersClient;
    CHARACTER* previousHero = Hero;
    MapProcessPtr previousMapProcess = g_MapProcess;

    AuraScope()
    {
        EffectTestData::BuildShippedRegistry();
        Models = models.get();
        CharactersClient = characters.get();
        Hero = nullptr;
        g_MapProcess = MapProcess::Make();
        ClearPools();

        OBJECT& owner = Owner();
        owner.Live = true;
        owner.Visible = true;
        owner.Type = MODEL_PLAYER;
        owner.Scale = 1.f;
        Vector(12800.f, 12800.f, 100.f, owner.Position);
    }

    ~AuraScope()
    {
        ClearPools();
        g_MapProcess = previousMapProcess;
        Hero = previousHero;
        CharactersClient = previousCharacters;
        Models = previousModels;
    }

    static void ClearPools()
    {
        for (int i = 0; i < MAX_EFFECTS; ++i)
            Effects[i].Live = false;
    }

    OBJECT& Owner()
    {
        return characters[OwnerIndex].Object;
    }

    // As ZzzCharacter creates it for a character with the buff.
    void Create()
    {
        vec3_t light{0.7f, 0.2f, 0.9f};
        CreateEffect(MODEL_SWELL_OF_MAGICPOWER_BUFF_EFF, Owner().Position, Owner().Angle, light, 0, &Owner());
    }
};

const OBJECT* Aura()
{
    for (int i = 0; i < MAX_EFFECTS; ++i)
        if (Effects[i].Live && Effects[i].Type == MODEL_SWELL_OF_MAGICPOWER_BUFF_EFF)
            return &Effects[i];
    return nullptr;
}
} // namespace

TEST_CASE("Expansion of Wizardry's aura follows its owner and ends when the owner is deleted [effects]")
{
    AuraScope scope;
    scope.Create();
    REQUIRE(Aura() != nullptr);

    scope.Owner().Position[0] += 300.f;
    MoveEffects();
    REQUIRE(Aura() != nullptr);
    CHECK(Aura()->Position[0] == doctest::Approx(scope.Owner().Position[0]));

    // DeleteCharacter, when the owner leaves the view (a teleport seen by others).
    scope.Owner().Live = false;
    MoveEffects();
    CHECK(Aura() == nullptr);
}
