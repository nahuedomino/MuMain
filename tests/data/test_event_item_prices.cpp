#include "stdafx.h"
#include <doctest.h>

#include "Engine/Object/ZzzInfomation.h"
#include "GameLogic/Items/EventItemPrice.h"

TEST_CASE("MU Volta event items sell for the early-game price table [items][economy]")
{
    const int types[] = {
        ITEM_DEVILS_EYE, ITEM_DEVILS_KEY, ITEM_DEVILS_INVITATION,
        ITEM_SCROLL_OF_ARCHANGEL, ITEM_BLOOD_BONE, ITEM_INVISIBILITY_CLOAK,
        ITEM_OLD_SCROLL, ITEM_ILLUSION_SORCERER_COVENANT, ITEM_SCROLL_OF_BLOOD
    };
    // +0 sells like +1; the table is the one requested for the early game, +8 continues its 5,000 steps.
    const std::int64_t sellingPrices[] = {2500, 2500, 5000, 7500, 10000, 15000, 20000, 25000, 30000};
    for (const int type : types)
    {
        for (int level = 0; level <= 8; ++level)
        {
            const bool isZenTicket = (type == ITEM_INVISIBILITY_CLOAK && level >= 1 && level <= 4)
                || (type == ITEM_DEVILS_INVITATION && level >= 1 && level <= 3);
            if (isZenTicket)
            {
                continue;
            }

            CAPTURE(type);
            CAPTURE(level);
            ITEM item{};
            item.Type = static_cast<short>(type);
            item.Level = level;
            item.Durability = 1;
            const std::int64_t selling = sellingPrices[level];
            CHECK(ItemValue(&item, 1) == selling);
            CHECK(ItemValue(&item, 0) == selling * 3);
        }
    }
}

TEST_CASE("Lumen sells the Blood Castle and Devil Square tickets for Zen [items][economy]")
{
    // Buying prices of the server SQL "blood-castle-rework-1214"; NPCs pay a third, rounded down to 100 like the server.
    const std::int64_t cloakBuying[] = {75000, 250000, 500000, 750000};
    const std::int64_t cloakSelling[] = {25000, 83300, 166600, 250000};
    const std::int64_t invitationBuying[] = {100000, 350000, 600000};
    const std::int64_t invitationSelling[] = {33300, 116600, 200000};
    for (int level = 1; level <= 4; ++level)
    {
        CAPTURE(level);
        ITEM item{};
        item.Type = ITEM_INVISIBILITY_CLOAK;
        item.Level = level;
        item.Durability = 1;
        CHECK(ItemValue(&item, 0) == cloakBuying[level - 1]);
        CHECK(ItemValue(&item, 1) == cloakSelling[level - 1]);
        if (level <= 3)
        {
            item.Type = ITEM_DEVILS_INVITATION;
            CHECK(ItemValue(&item, 0) == invitationBuying[level - 1]);
            CHECK(ItemValue(&item, 1) == invitationSelling[level - 1]);
        }
    }
}

TEST_CASE("MU Volta event prices do not change unrelated items [items][economy]")
{
    CHECK_FALSE(GameLogic::Items::GetEventItemBuyingPrice(ITEM_JEWEL_OF_BLESS, 0).has_value());
    CHECK_FALSE(GameLogic::Items::GetEventItemBuyingPrice(ITEM_LARGE_HEALING_POTION, 0).has_value());
    CHECK_FALSE(GameLogic::Items::GetEventItemBuyingPrice(ITEM_SWORD, 7).has_value());
}
