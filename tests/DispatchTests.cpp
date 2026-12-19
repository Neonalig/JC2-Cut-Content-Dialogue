#include "Dispatch.h"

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

}

int main()
{
    if (const int result = Heat())
        return result;
    return Bases();
}
