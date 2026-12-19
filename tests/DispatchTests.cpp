#include "Dispatch.h"

#include <string_view>

using namespace dispatch;
using Report = BaseWatch::Report;

namespace {

int Heat()
{
    if (HeatActive(0, 0.0f) || !HeatActive(2, 0.0f) || !HeatActive(0, 0.1f))
        return 1;
    return 0;
}

int Bases()
{
    BaseWatch watch;
    if (watch.Update(false, true, 1000) != Report::None)
        return 10;
    if (watch.Update(true, true, 2000) != Report::HeatStarted)
        return 11;
    if (watch.Update(true, true, 3000) != Report::None)
        return 12;
    if (watch.Update(true, false, 4000) != Report::None || watch.Update(true, true, 5000) != Report::Entered)
        return 13;
    // Entries within the cooldown stay silent.
    if (watch.Update(true, false, 6000) != Report::None || watch.Update(true, true, 7000) != Report::None)
        return 14;
    watch.Update(true, false, 8000);
    if (watch.Update(true, true, 5001 + BaseWatch::kEntryCooldownMs) != Report::Entered)
        return 15;
    // Heat starting away from a base, then reaching one, counts as an entry.
    BaseWatch away;
    away.Update(true, false, 1000);
    if (away.Update(true, true, 2000) != Report::Entered)
        return 16;
    float distance{};
    const auto& base = NearestBase(militaryBases[0].x + 3.0f, militaryBases[0].z + 4.0f, distance);
    if (&base != &militaryBases[0] || distance < 4.99f || distance > 5.01f)
        return 17;
    return 0;
}

int Factions()
{
    using Faction = FactionWatch::Report;
    FactionWatch watch;
    if (watch.Update(0.0f, 0) != Faction::None || watch.Update(0.2f, 100) != Faction::Combat)
        return 20;
    if (watch.Update(0.4f, 200) != Faction::None || watch.Update(0.4f, 300) != Faction::None)
        return 21;
    // Falling heat turns into a search only after kSearchMs.
    if (watch.Update(0.39f, 1000) != Faction::None || watch.Update(0.38f, 1000 + FactionWatch::kSearchMs - 1) != Faction::None)
        return 22;
    if (watch.Update(0.37f, 1001 + FactionWatch::kSearchMs) != Faction::Search || watch.Update(0.36f, 9000) != Faction::None)
        return 23;
    if (watch.Update(0.5f, 9100) != Faction::Combat || watch.Update(0.6f, 9200) != Faction::None)
        return 24;
    if (watch.Update(0.0f, 9300) != Faction::Lost || watch.Update(0.0f, 9400) != Faction::None)
        return 25;
    // A rise interrupts the falling timer.
    watch.Update(0.5f, 10000);
    watch.Update(0.4f, 10100);
    watch.Update(0.45f, 12000);
    if (watch.Update(0.44f, 10100 + FactionWatch::kSearchMs) != Faction::None)
        return 26;
    if (std::string_view(kFactions[1]) != "roaches" || std::string_view(kFactions[3]) != "reapers")
        return 27;
    return 0;
}

}

int main()
{
    if (const int result = Heat())
        return result;
    if (const int result = Bases())
        return result;
    return Factions();
}
