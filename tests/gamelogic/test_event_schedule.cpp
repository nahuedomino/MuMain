#include "stdafx.h"
#include "doctest.h"

#include "GameLogic/Events/EventSchedule.h"
#include "UI/Dialogs/EventScheduleWindow.h"

#include <array>
#include <cstring>
#include <vector>

using namespace GameLogic::Events;

namespace
{
std::vector<std::uint8_t> KanturuPacket()
{
    // The server's EventScheduleTest packet: Kanturu, 20 minutes, started 10 minutes ago and again in an hour.
    std::vector<std::uint8_t> packet = {0xC2, 0x00, 0x00, 0xFA, 0x02, 0x01, 0x07, 'K', 'a', 'n', 't', 'u', 'r', 'u', 20, 0, 2};
    for (const std::int32_t seconds : {-600, 3600})
    {
        std::array<std::uint8_t, 4> bytes{};
        std::memcpy(bytes.data(), &seconds, 4);
        packet.insert(packet.end(), bytes.begin(), bytes.end());
    }
    packet[2] = static_cast<std::uint8_t>(packet.size());
    return packet;
}
} // namespace

TEST_CASE("The event schedule packet gives the names, durations and starts [events][schedule]")
{
    const auto now = std::chrono::floor<std::chrono::minutes>(Clock::now());
    const auto packet = KanturuPacket();
    const auto schedule = ParseSchedule(packet, now);

    REQUIRE(schedule.has_value());
    REQUIRE(schedule->events.size() == 1);
    const auto& event = schedule->events[0];
    CHECK(event.name == "Kanturu");
    CHECK(event.duration == std::chrono::minutes(20));
    REQUIRE(event.starts.size() == 2);
    CHECK(event.starts[0] == now - std::chrono::seconds(600));
    CHECK(event.starts[1] == now + std::chrono::seconds(3600));

    // Running now, 10 minutes left; once over, the next start is an hour away.
    auto run = GetNextRun(event, now);
    REQUIRE(run.has_value());
    CHECK(run->running);
    run = GetNextRun(event, now + std::chrono::minutes(11));
    REQUIRE(run.has_value());
    CHECK_FALSE(run->running);
    CHECK(run->start == now + std::chrono::seconds(3600));
    CHECK_FALSE(GetNextRun(event, now + std::chrono::hours(2)).has_value());
}

TEST_CASE("A start the server rounded down to the second is shown on its minute [events][schedule]")
{
    // The packet says 3600 s, but the request reached the server 0.6 s after `now`'s whole minute.
    const auto minute = std::chrono::floor<std::chrono::minutes>(Clock::now());
    const auto received = minute - std::chrono::milliseconds(600);
    const auto packet = KanturuPacket();
    const auto schedule = ParseSchedule(packet, received);

    REQUIRE(schedule.has_value());
    CHECK(schedule->events[0].starts[1] == minute + std::chrono::hours(1));
    CHECK(FormatLocalTime(schedule->events[0].starts[1]) == FormatLocalTime(minute + std::chrono::hours(1)));
}

TEST_CASE("A truncated or foreign packet is not a schedule [events][schedule]")
{
    auto packet = KanturuPacket();
    packet.resize(packet.size() - 2);
    packet[2] = static_cast<std::uint8_t>(packet.size());
    CHECK_FALSE(ParseSchedule(packet, Clock::now()).has_value());
    packet = KanturuPacket();
    packet[4] = 0x01;
    CHECK_FALSE(ParseSchedule(packet, Clock::now()).has_value());
}

TEST_CASE("The countdown text [events][schedule]")
{
    CHECK(FormatCountdown(std::chrono::seconds(45)) == "45s");
    CHECK(FormatCountdown(std::chrono::seconds(725)) == "12m 05s");
    CHECK(FormatCountdown(std::chrono::seconds(5100)) == "1h 25m");
    CHECK(FormatCountdown(std::chrono::seconds(-3)) == "0s");
}

TEST_CASE("The event window counts down the running event first, then the next ones [events][schedule]")
{
    const auto now = std::chrono::floor<std::chrono::minutes>(Clock::now());
    const auto packet = KanturuPacket();
    auto schedule = *ParseSchedule(packet, now);
    schedule.events.push_back({"Blood Castle", std::chrono::minutes(20), {now + std::chrono::minutes(30)}});
    CurrentSchedule() = schedule;

    const auto waiting = mu::ui::window::CEventScheduleWindow::BuildLines(false, now);
    // The window's title says "Events"; while waiting, one line says so.
    REQUIRE(waiting.size() == 1);
    CHECK_FALSE(waiting[0].heading);

    const auto lines = mu::ui::window::CEventScheduleWindow::BuildLines(true, now);
    REQUIRE(lines.size() >= 5);
    CHECK(lines[0].text.find("Kanturu") == 0);
    CHECK(lines[0].text.find("10m 00s") != std::string::npos);
    CHECK(lines[1].text.find("Blood Castle") == 0);
    CHECK(lines[1].text.find("30m 00s") != std::string::npos);
    CHECK(lines[2].halfSpacer);
    CHECK(lines[3].heading);
    CHECK(lines[4].text == "Kanturu: " + FormatLocalTime(now - std::chrono::seconds(600)) + ", " +
                               FormatLocalTime(now + std::chrono::seconds(3600)));
    // The last line points to the website's full schedule.
    CHECK(lines.back().text.find("muvolta.com/events") != std::string::npos);

    CurrentSchedule() = {};
}

TEST_CASE("The event window lists two starts per event and drops the word invasion [events][schedule]")
{
    const auto now = std::chrono::floor<std::chrono::minutes>(Clock::now());
    EventSchedule schedule;
    schedule.events.push_back({"Gorgon invasion", std::chrono::minutes(5),
                               {now + std::chrono::hours(1), now + std::chrono::hours(5), now + std::chrono::hours(9)}});
    CurrentSchedule() = schedule;

    const auto lines = mu::ui::window::CEventScheduleWindow::BuildLines(true, now);
    REQUIRE(lines.size() >= 4);
    CHECK(lines[0].text.find("Gorgon: ") == 0);
    CHECK(lines[3].text == "Gorgon: " + FormatLocalTime(now + std::chrono::hours(1)) + ", " +
                               FormatLocalTime(now + std::chrono::hours(5)));

    CurrentSchedule() = {};
}

namespace
{
// The KanturuPacket with the boss status part the server sends since 2026-12-21.
std::vector<std::uint8_t> WithBossStatus(std::vector<std::uint8_t> packet, const std::vector<std::uint8_t>& status)
{
    packet.insert(packet.end(), status.begin(), status.end());
    packet[2] = static_cast<std::uint8_t>(packet.size());
    return packet;
}
} // namespace

TEST_CASE("The boss status after the events is read per event [events][schedule]")
{
    const auto now = std::chrono::floor<std::chrono::minutes>(Clock::now());

    // Older servers send none.
    auto schedule = ParseSchedule(KanturuPacket(), now);
    REQUIRE(schedule.has_value());
    CHECK_FALSE(schedule->events[0].bosses.has_value());

    schedule = ParseSchedule(WithBossStatus(KanturuPacket(), {1, 0, 1, 6, 'V', 'e', 's', 'p', 'e', 'r'}), now);
    REQUIRE(schedule.has_value());
    REQUIRE(schedule->events[0].bosses.has_value());
    CHECK(schedule->events[0].bosses->alive == 0);
    CHECK(schedule->events[0].bosses->total == 1);
    CHECK(schedule->events[0].bosses->lastKiller == "Vesper");

    schedule = ParseSchedule(WithBossStatus(KanturuPacket(), {0}), now);
    REQUIRE(schedule.has_value());
    CHECK_FALSE(schedule->events[0].bosses.has_value());

    // A cut status part is dropped; the events stay.
    schedule = ParseSchedule(WithBossStatus(KanturuPacket(), {1, 0, 1, 6, 'V', 'e'}), now);
    REQUIRE(schedule.has_value());
    REQUIRE(schedule->events.size() == 1);
    CHECK_FALSE(schedule->events[0].bosses.has_value());
}

TEST_CASE("A running invasion shows its bosses left, then who killed the last one [events][schedule]")
{
    const auto now = std::chrono::floor<std::chrono::minutes>(Clock::now());
    EventSchedule schedule;
    schedule.events.push_back({"Red Dragons invasion", std::chrono::minutes(30), {now - std::chrono::minutes(10)}, BossStatus{3, 5, "Kai"}});
    schedule.events.push_back({"Balrog invasion", std::chrono::minutes(30), {now - std::chrono::minutes(5)}, BossStatus{0, 1, "Vesper"}});
    schedule.events.push_back({"Gorgon invasion", std::chrono::minutes(30), {now - std::chrono::minutes(2)}, BossStatus{1, 1, ""}});
    // A status of a run that already ended (the next one is ahead) is not shown.
    schedule.events.push_back({"Ice Queen invasion", std::chrono::minutes(5), {now + std::chrono::hours(1)}, BossStatus{0, 1, "Old"}});
    CurrentSchedule() = schedule;

    const auto lines = mu::ui::window::CEventScheduleWindow::BuildLines(true, now);
    REQUIRE(lines.size() >= 4);
    CHECK(lines[0].text.find("Red Dragons: ") == 0);
    CHECK(lines[0].text.find("3") != std::string::npos);
    CHECK(lines[0].text.find("5") != std::string::npos);
    CHECK(lines[0].text.find("20m 00s") != std::string::npos);
    CHECK(lines[1].text.find("Balrog: ") == 0);
    CHECK(lines[1].text.find("Vesper") != std::string::npos);
    CHECK(lines[1].text.find("25m") == std::string::npos);
    // Only the invasion whose bosses are all dead is marked finished (shown in red).
    CHECK_FALSE(lines[0].finished);
    CHECK(lines[1].finished);
    CHECK_FALSE(lines[2].finished);
    CHECK_FALSE(lines[3].finished);
    // One boss alive: the usual countdown.
    CHECK(lines[2].text.find("Gorgon: ") == 0);
    CHECK(lines[2].text.find("28m 00s") != std::string::npos);
    CHECK(lines[3].text.find("Ice Queen: ") == 0);
    CHECK(lines[3].text.find("Old") == std::string::npos);

    CurrentSchedule() = {};
}
