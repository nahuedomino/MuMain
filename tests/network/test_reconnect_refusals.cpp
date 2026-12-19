// doctest unit tests for the automatic reconnect's "account is already connected" limit.
//
// Run: ctest --test-dir <build directory> --build-config Release -R "Reconnect refusals"

#include "doctest.h"

#include "Network/Reconnect/ReconnectRefusals.h"

TEST_SUITE("Reconnect refusals")
{
    TEST_CASE("the first refusals keep reconnecting: the server may still hold the old session")
    {
        ReconnectRefusals refusals;

        CHECK_FALSE(refusals.Record());
        CHECK_FALSE(refusals.Record());
        CHECK(refusals.Count() == 2);
    }

    TEST_CASE("the third refusal in a row gives up")
    {
        ReconnectRefusals refusals;

        refusals.Record();
        refusals.Record();

        CHECK(refusals.Record());
        CHECK(ReconnectRefusals::Limit == 3);
    }

    TEST_CASE("a login that gets through starts the count again")
    {
        ReconnectRefusals refusals;
        refusals.Record();
        refusals.Record();

        refusals.Reset();

        CHECK_FALSE(refusals.Record());
        CHECK_FALSE(refusals.Record());
        CHECK(refusals.Record());
    }
}
