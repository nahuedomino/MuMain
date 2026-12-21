#include "stdafx.h"
#include "doctest.h"

#include "Engine/Object/ZzzCharacter.h"
#include "GameLogic/Automation/Skill.h"
#include "GameLogic/Combat/SkillExecution.h"
#include "GameLogic/Skills/SkillManager.h"
#include "Scenes/SceneCore.h"

#include <array>
#include <memory>
#include <optional>

extern int SelectedCharacter;

namespace
{
constexpr int HeroIndex = 5;
constexpr int MonsterIndex = 7;
constexpr int NoSelection = -1;
constexpr short HeroKey = 512;
constexpr short MonsterKey = 123;
constexpr int SkillTileRange = 6;

// The selection ExecuteSkill aims through (CheckTarget), as it was when the helper called it.
std::optional<int> selectionAtExecution;

struct SelfAimFixture
{
    std::unique_ptr<CHARACTER[]> characters = std::make_unique<CHARACTER[]>(MAX_CHARACTERS_CLIENT);
    CHARACTER_MACHINE machine{};
    std::array<SKILL_ATTRIBUTE, MAX_SKILLS> attributes{};
    CHARACTER_MACHINE* previousMachine = CharacterMachine;
    CHARACTER_ATTRIBUTE* previousCharacter = CharacterAttribute;
    SKILL_ATTRIBUTE* previousAttributes = SkillAttribute;
    CHARACTER* previousHero = Hero;
    CHARACTER* previousCharacters = CharactersClient;
    EGameScene previousScene = SceneFlag;
    int previousSelection = SelectedCharacter;

    SelfAimFixture()
    {
        selectionAtExecution.reset();
        CharactersClient = characters.get();
        CharacterMachine = &machine;
        CharacterAttribute = &machine.Character;
        SkillAttribute = attributes.data();
        gSkillManager.InvalidateSkillAttributeRequirementsCache();
        Hero = &characters[HeroIndex];
        SceneFlag = MAIN_SCENE;
        Hero->Key = HeroKey;
        Hero->Class = CLASS_KNIGHT;
        Hero->Object.Live = true;
        Hero->Object.Type = MODEL_PLAYER;
        Hero->Object.CurrentAction = PLAYER_STOP_MALE;
        Hero->Movement = false;
        auto& monster = characters[MonsterIndex];
        monster.Key = MonsterKey;
        monster.Object.Live = true;
        monster.Object.Kind = KIND_MONSTER;
    }

    ~SelfAimFixture()
    {
        Hero = previousHero;
        CharactersClient = previousCharacters;
        CharacterMachine = previousMachine;
        CharacterAttribute = previousCharacter;
        SkillAttribute = previousAttributes;
        gSkillManager.InvalidateSkillAttributeRequirementsCache();
        SceneFlag = previousScene;
        SelectedCharacter = previousSelection;
    }
};
} // namespace

// Link-time spies: the helper's aim is checked without the game UI that the real execution reads.
namespace GameLogic::Combat
{
bool IsSkillActionReady(const CHARACTER*)
{
    return true;
}

bool CanExecuteSkill(CHARACTER*, ActionSkillType, float)
{
    return true;
}

bool CheckMana(CHARACTER*, int)
{
    return true;
}

int ExecuteSkill(CHARACTER*, ActionSkillType, float)
{
    selectionAtExecution = SelectedCharacter;
    return 1;
}

bool ExecuteSkillComplete(CHARACTER*)
{
    return true;
}
} // namespace GameLogic::Combat

TEST_CASE("A buff is aimed at the hero, not at the selection or the cursor [helper_self_aim]")
{
    for (const int playerSelection : {NoSelection, MonsterIndex})
    {
        CAPTURE(playerSelection);
        SelfAimFixture fixture;
        // The monster under the cursor, or nothing (the ground under the cursor, which ExecuteSkill walked to when
        // a wall stood in between).
        SelectedCharacter = playerSelection;

        const auto result =
            GameLogic::Automation::CastSkill(AT_SKILL_SWELL_LIFE, false, HeroKey, true, SkillTileRange);

        CHECK(result == GameLogic::Automation::SkillResult::Cast);
        REQUIRE(selectionAtExecution.has_value());
        CHECK(*selectionAtExecution == HeroIndex);
        CHECK(SelectedCharacter == playerSelection);
    }
}

TEST_CASE("A skill cast on the caster's own tile is aimed at the hero [helper_self_aim]")
{
    SelfAimFixture fixture;
    SelectedCharacter = NoSelection;

    const auto result =
        GameLogic::Automation::CastSkill(AT_SKILL_INFERNO_STR_MG, true, MonsterKey, true, SkillTileRange);

    CHECK(result == GameLogic::Automation::SkillResult::Cast);
    REQUIRE(selectionAtExecution.has_value());
    CHECK(*selectionAtExecution == HeroIndex);
    CHECK(SelectedCharacter == NoSelection);
}
