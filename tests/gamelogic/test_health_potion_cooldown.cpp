#include "stdafx.h"
#include "doctest.h"

#include "Core/Globals/_enum.h"
#include "GameLogic/Items/HealthPotionCooldown.h"

using GameLogic::Items::HealthPotionCooldown;
using namespace std::chrono_literals;

TEST_CASE("A healing potion waits the server's 2 s before the next one [items][potions]")
{
    HealthPotionCooldown cooldown;
    const auto start = HealthPotionCooldown::Clock::time_point{};

    CHECK(cooldown.TryUse(ITEM_LARGE_HEALING_POTION, start));
    CHECK(cooldown.Fraction(start) == doctest::Approx(1.f));
    CHECK(cooldown.Fraction(start + 1025ms) == doctest::Approx(0.5f));
    CHECK(cooldown.IsWaiting(ITEM_SMALL_HEALING_POTION, start + 1s));
    CHECK_FALSE(cooldown.TryUse(ITEM_SMALL_HEALING_POTION, start + 1s));
    // The refused use doesn't restart it.
    CHECK_FALSE(cooldown.TryUse(ITEM_LARGE_COMPLEX_POTION, start + 2s));
    CHECK(cooldown.TryUse(ITEM_LARGE_HEALING_POTION, start + 2050ms));
    CHECK(cooldown.Fraction(start + 4100ms) == 0.f);
}

TEST_CASE("Mana, shield and other items don't wait for or start the health potion cooldown [items][potions]")
{
    HealthPotionCooldown cooldown;
    const auto start = HealthPotionCooldown::Clock::time_point{};

    CHECK(cooldown.TryUse(ITEM_LARGE_MANA_POTION, start));
    CHECK(cooldown.Fraction(start) == 0.f);
    CHECK(cooldown.TryUse(ITEM_ELITE_HEALING_POTION, start));
    CHECK(cooldown.TryUse(ITEM_LARGE_MANA_POTION, start + 10ms));
    CHECK(cooldown.TryUse(ITEM_LARGE_SHIELD_POTION, start + 10ms));
    CHECK_FALSE(cooldown.IsWaiting(ITEM_LARGE_MANA_POTION, start + 10ms));
    CHECK(cooldown.IsWaiting(ITEM_MEDIUM_ELITE_HEALING_POTION, start + 10ms));
}

TEST_CASE("An apple waits 0.5 s and then lets a healing potion go [items][potions]")
{
    HealthPotionCooldown cooldown;
    const auto start = HealthPotionCooldown::Clock::time_point{};

    CHECK(cooldown.TryUse(ITEM_APPLE, start));
    CHECK_FALSE(cooldown.TryUse(ITEM_MEDIUM_HEALING_POTION, start + 400ms));
    CHECK(cooldown.TryUse(ITEM_MEDIUM_HEALING_POTION, start + 550ms));
    CHECK_FALSE(cooldown.TryUse(ITEM_APPLE, start + 1500ms));
}
