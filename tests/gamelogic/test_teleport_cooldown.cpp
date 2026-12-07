#include "stdafx.h"
#include "doctest.h"
#include "GameLogic/Skills/SkillManager.h"
#include "GameLogic/Combat/ClassAttack.h"
#include "Engine/Object/ZzzCharacter.h"
#include "Engine/AI/ZzzAI.h"
#include "UI/HUD/SkillList.h"
#include <array>

using GameLogic::Skills::TeleportCooldown;
using namespace std::chrono_literals;

namespace
{
struct RemoteTeleportFixture
{
    CHARACTER remote;

    void Takeoff()
    {
        remote.Object.Live = true;
        remote.Object.Kind = KIND_PLAYER;
        remote.Object.AlphaEnable = true;
        remote.Object.Alpha = 1.f;
        remote.Object.AlphaTarget = 0.f;
        remote.Object.Teleport = TELEPORT_BEGIN;
    }
};
}

TEST_CASE("A stranded observer teleport fades back in after five seconds [skills][teleport]")
{
    RemoteTeleportFixture fixture;
    auto& c = fixture.remote;
    fixture.Takeoff();
    const auto now = std::chrono::steady_clock::time_point{};
    CHECK_FALSE(RecoverRemoteTeleportVisibility(&c, now));
    for (int frame = 1; frame < 500; ++frame)
    {
        Alpha(&c.Object);
        CHECK_FALSE(RecoverRemoteTeleportVisibility(&c, now + frame * 10ms));
    }
    CHECK(c.Object.Alpha == 0.f);
    CHECK(RecoverRemoteTeleportVisibility(&c, now + 5s));
    CHECK(c.Object.Teleport == TELEPORT_NONE);
    CHECK(c.Object.AlphaTarget == 1.f);
    for (int frame = 0; frame < 20; ++frame)
        Alpha(&c.Object);
    CHECK(c.Object.Alpha == 1.f);
    CHECK_FALSE(RecoverRemoteTeleportVisibility(&c, now + 10s));
}

TEST_CASE("Repeated observer teleports reset only on landing and cannot accumulate invisibility [skills][teleport]")
{
    RemoteTeleportFixture fixture;
    auto& c = fixture.remote;
    const auto now = std::chrono::steady_clock::time_point{};
    for (int cast = 0; cast < 1000; ++cast)
    {
        const auto start = now + cast * 4s;
        fixture.Takeoff();
        CHECK_FALSE(RecoverRemoteTeleportVisibility(&c, start));
        CHECK_FALSE(RecoverRemoteTeleportVisibility(&c, start + 1799ms));
        c.Object.Teleport = TELEPORT_END;
        c.Object.AlphaTarget = 1.f;
        CHECK_FALSE(RecoverRemoteTeleportVisibility(&c, start + 1800ms));
        CHECK_FALSE(RemoteTeleportFade::StartedAt(&c).has_value());
    }
    fixture.Takeoff();
    CHECK_FALSE(RecoverRemoteTeleportVisibility(&c, now + 4000s));
    // Replayed takeoff packets must not extend an already stranded fade.
    for (int second = 1; second < 5; ++second)
    {
        c.Object.Teleport = TELEPORT_BEGIN;
        CHECK_FALSE(RecoverRemoteTeleportVisibility(&c, now + 4000s + second * 1s));
    }
    CHECK(RecoverRemoteTeleportVisibility(&c, now + 4005s));
}

TEST_CASE("Teleport visibility recovery preserves cloaking and does not resurrect removed characters [skills][teleport]")
{
    RemoteTeleportFixture fixture;
    auto& c = fixture.remote;
    const auto now = std::chrono::steady_clock::time_point{};
    fixture.Takeoff();
    CHECK_FALSE(RecoverRemoteTeleportVisibility(&c, now));
    g_CharacterRegisterBuff((&c.Object), eBuff_Cloaking);
    CHECK_FALSE(RecoverRemoteTeleportVisibility(&c, now + 10s));
    CHECK(c.Object.AlphaTarget == 0.f);
    g_CharacterUnRegisterBuff((&c.Object), eBuff_Cloaking);
    CHECK(RecoverRemoteTeleportVisibility(&c, now + 11s));

    fixture.Takeoff();
    CHECK_FALSE(RecoverRemoteTeleportVisibility(&c, now + 12s));
    c.Object.Live = false;
    CHECK_FALSE(RecoverRemoteTeleportVisibility(&c, now + 20s));
    CHECK_FALSE(c.Object.Live);
    CHECK(c.Object.AlphaTarget == 0.f);
    CHECK_FALSE(RemoteTeleportFade::StartedAt(&c).has_value());
}

TEST_CASE("Observer scope recreation clears the old teleport fade deadline [skills][teleport]")
{
    RemoteTeleportFixture fixture;
    auto& c = fixture.remote;
    const auto now = std::chrono::steady_clock::time_point{};
    fixture.Takeoff();
    CHECK_FALSE(RecoverRemoteTeleportVisibility(&c, now));
    CreateCharacterPointer(&c, MODEL_PLAYER, 100, 100, 0.f);
    CHECK(c.Object.Live);
    CHECK(c.Object.Alpha == 1.f);
    CHECK(c.Object.AlphaTarget == 1.f);
    CHECK(c.Object.Teleport == TELEPORT_NONE);
    CHECK_FALSE(RemoteTeleportFade::StartedAt(&c).has_value());
    fixture.Takeoff();
    CHECK_FALSE(RecoverRemoteTeleportVisibility(&c, now + 4s));
    CHECK_FALSE(RecoverRemoteTeleportVisibility(&c, now + 5s));
    CHECK(RecoverRemoteTeleportVisibility(&c, now + 9s));
}

TEST_CASE("Teleport visibility recovery ignores ordinary transparency death and the local hero [skills][teleport]")
{
    RemoteTeleportFixture fixture;
    auto& c = fixture.remote;
    const auto now = std::chrono::steady_clock::time_point{};
    fixture.Takeoff();
    c.Object.Teleport = TELEPORT_NONE;
    CHECK_FALSE(RecoverRemoteTeleportVisibility(&c, now));
    CHECK_FALSE(RecoverRemoteTeleportVisibility(&c, now + 10s));
    CHECK(c.Object.AlphaTarget == 0.f);
    fixture.Takeoff();
    c.Dead = 1;
    CHECK_FALSE(RecoverRemoteTeleportVisibility(&c, now + 20s));
    CHECK(c.Object.AlphaTarget == 0.f);
    c.Dead = 0;
    auto* previousHero = Hero;
    Hero = &c;
    CHECK_FALSE(RecoverRemoteTeleportVisibility(&c, now));
    CHECK_FALSE(RecoverRemoteTeleportVisibility(&c, now + 30s));
    CHECK(c.Object.AlphaTarget == 0.f);
    Hero = previousHero;
    RemoteTeleportFade::Set(&c, now);
    c.Initialize();
    CHECK_FALSE(RemoteTeleportFade::StartedAt(&c).has_value());
}

TEST_CASE("Held teleport input sends one request until the server responds [skills][teleport]")
{
    TeleportCooldown cooldown;
    const auto now = TeleportCooldown::Clock::time_point{};
    CHECK(cooldown.Request(now));
    for (int frame = 1; frame < 60; ++frame)
        CHECK_FALSE(cooldown.Request(now + frame * 10ms));
    CHECK(cooldown.Begin(now + 600ms));
    CHECK_FALSE(cooldown.Begin(now + 610ms));
    CHECK_FALSE(cooldown.Request(now + 1800ms));
    CHECK(cooldown.Land(now + 1800ms));
    CHECK_FALSE(cooldown.Begin(now + 1900ms));
    CHECK_FALSE(cooldown.Request(now + 2799ms));
    CHECK(cooldown.Request(now + 2800ms));
}

TEST_CASE("Rejected teleport corrections never animate or start recovery [skills][teleport]")
{
    TeleportCooldown cooldown;
    const auto now = TeleportCooldown::Clock::time_point{};
    CHECK(cooldown.Request(now));
    CHECK_FALSE(cooldown.Land(now + 20ms));
    CHECK(cooldown.IsReady(now + 20ms));
    CHECK(cooldown.Fraction(now + 20ms) == 0.f);
    CHECK(cooldown.Begin());
    CHECK(cooldown.Land(now + 1800ms));
    CHECK_FALSE(cooldown.Land(now + 1900ms));
    CHECK(cooldown.IsReady(now + 3800ms));
}

TEST_CASE("Unanswered teleport requests expire and reset without an animation [skills][teleport]")
{
    TeleportCooldown cooldown;
    const auto now = TeleportCooldown::Clock::time_point{};
    CHECK(cooldown.Request(now));
    CHECK_FALSE(cooldown.IsReady(now + 1999ms));
    CHECK_FALSE(cooldown.RequestTimedOut(now + 1999ms));
    CHECK(cooldown.IsReady(now + 2000ms));
    CHECK(cooldown.RequestTimedOut(now + 2000ms));
    cooldown.Reset();
    CHECK(cooldown.IsReady(now));
    CHECK_FALSE(cooldown.Land(now));
}

TEST_CASE("Teleport recovery begins on confirmed landing and lasts exactly one second [skills][teleport]")
{
    TeleportCooldown cooldown;
    const auto now = TeleportCooldown::Clock::time_point{};
    CHECK(cooldown.IsReady(now));
    CHECK(cooldown.Fraction(now) == 0.f);
    cooldown.Begin();
    CHECK_FALSE(cooldown.IsReady(now + 10s));
    CHECK(cooldown.Fraction(now + 10s) == 1.f);
    cooldown.Land(now + 1800ms);
    CHECK_FALSE(cooldown.IsReady(now + 2799ms));
    CHECK(cooldown.IsReady(now + 2800ms));
    CHECK(cooldown.Fraction(now + 2300ms) == doctest::Approx(.5f));
    CHECK(cooldown.Fraction(now + 2800ms) == 0.f);
}

TEST_CASE("Teleport state resets on session changes and ignores unrelated warps [skills][teleport]")
{
    TeleportCooldown cooldown;
    const auto now = TeleportCooldown::Clock::time_point{};
    cooldown.Land(now);
    CHECK(cooldown.IsReady(now));
    cooldown.Begin();
    cooldown.Reset();
    CHECK(cooldown.IsReady(now));
    CHECK(cooldown.Fraction(now) == 0.f);
    cooldown.Begin();
    cooldown.Land(now);
    cooldown.Reset();
    CHECK(cooldown.IsReady(now));
}

TEST_CASE("Teleport cast gate and skill bar use the same cooldown without blocking other spells [skills][teleport]")
{
    CHARACTER hero;
    CHARACTER_MACHINE machine{};
    std::array<SKILL_ATTRIBUTE, MAX_SKILLS> attributes{};
    const auto previousHero = Hero;
    const auto previousCharacter = CharacterAttribute;
    const auto previousAttributes = SkillAttribute;
    Hero = &hero;
    CharacterAttribute = &machine.Character;
    SkillAttribute = attributes.data();
    CharacterAttribute->Skill[0] = AT_SKILL_TELEPORT;
    Hero->CurrentSkill = 0;
    CSkillManager manager;
    CHECK(manager.CheckSkillDelay(0));
    manager.BeginHeroTeleport();
    CHECK_FALSE(manager.CheckSkillDelay(0));
    CHECK(manager.GetTeleportCooldownFraction() == 1.f);
    manager.CompleteHeroTeleport();
    CHECK_FALSE(manager.CheckSkillDelay(0));
    CHECK(manager.GetTeleportCooldownFraction() > .99f);
    manager.ResetHeroTeleport();
    CHECK(manager.CheckSkillDelay(0));

    gSkillManager.ResetHeroTeleport();
    gSkillManager.BeginHeroTeleport();
    mu::ui::window::CSkillList skills;
    CHECK(skills.GetCurrentSkillCooldownFraction() == 1.f);
    hero.Class = CLASS_WIZARD;
    hero.Object.CurrentAction = 0;
    GameLogic::Combat::AttackWizard(&hero, AT_SKILL_TELEPORT, 5.f);
    CHECK(hero.Object.CurrentAction == 0);
    gSkillManager.CompleteHeroTeleport();
    GameLogic::Combat::AttackWizard(&hero, AT_SKILL_TELEPORT, 5.f);
    CHECK(hero.Object.CurrentAction == 0);
    CHECK(skills.GetCurrentSkillCooldownFraction() > .99f);
    CharacterAttribute->Skill[0] = AT_SKILL_FIREBALL;
    SkillAttribute[AT_SKILL_FIREBALL].Delay = 0;
    CHECK(gSkillManager.CheckSkillDelay(0));
    gSkillManager.ResetHeroTeleport();
    Hero = previousHero;
    CharacterAttribute = previousCharacter;
    SkillAttribute = previousAttributes;
}

TEST_CASE("The dark horse adds one tile to a skill's range [skills][pets]")
{
    std::array<SKILL_ATTRIBUTE, MAX_SKILLS> attributes{};
    const auto previousAttributes = SkillAttribute;
    SkillAttribute = attributes.data();
    SkillAttribute[AT_SKILL_EARTHSHAKE].Distance = 6;
    CHARACTER rider;
    rider.Helper.Type = -1;
    CSkillManager manager;
    CHECK(manager.GetSkillDistance(AT_SKILL_EARTHSHAKE, &rider) == doctest::Approx(6.0f));
    rider.Helper.Type = MODEL_DARK_HORSE_ITEM;
    CHECK(manager.GetSkillDistance(AT_SKILL_EARTHSHAKE, &rider) == doctest::Approx(7.0f));
    SkillAttribute = previousAttributes;
}
