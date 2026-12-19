#include "Dispatch.h"

#include <cstring>

using namespace dispatch;

namespace {

int Events()
{
    const auto* security = FindEvent(32);
    if (!security || std::strcmp(security->name, "dispatch.security") != 0 || security->gate != Gate::Announcement)
        return 1;
    const auto* stock = FindEvent(1);
    if (!stock || stock->gate != Gate::Stock || FindEvent(2) || FindEvent(0))
        return 2;
    for (int trigger = 0; trigger < static_cast<int>(Trigger::Count); ++trigger) {
        bool found = false;
        for (const auto& event : kVocalEvents)
            found = found || std::strcmp(event.name, EventName(static_cast<Trigger>(trigger))) == 0;
        if (!found)
            return 3;
    }
    return 0;
}

int Gates()
{
    // Restored lines in stock pools need heat; stock lines stay untouched.
    if (LineGate(FindEvent(1), "combat_govdispatch_m_xx_32") != Gate::Combat ||
        LineGate(FindEvent(1), "combat_govdispatch_m_xx_26") != Gate::Stock ||
        LineGate(FindEvent(3), "combat_govdispatch_f_xx_16") != Gate::Combat ||
        LineGate(FindEvent(3), "combat_govpilot_m_xx_01") != Gate::Stock ||
        LineGate(nullptr, "combat_rico_m_26") != Gate::Stock)
        return 10;
    // New events use their own gate, including stock lines they reuse.
    if (LineGate(FindEvent(28), "combat_govdispatch_f_xx_02") != Gate::Combat ||
        LineGate(FindEvent(30), "combat_govdispatch_f_xx_11") != Gate::CallOff ||
        LineGate(FindEvent(32), "combat_govdispatch_f_xx_20") != Gate::Announcement)
        return 11;
    if (Allowed(Gate::Combat, false, true) || !Allowed(Gate::Combat, true, false) ||
        Allowed(Gate::CallOff, false, false) || !Allowed(Gate::CallOff, false, true) ||
        !Allowed(Gate::Announcement, false, false) || !Allowed(Gate::Stock, false, false))
        return 12;
    if (HeatActive(0, 0.0f) || !HeatActive(2, 0.0f) || !HeatActive(0, 0.1f))
        return 13;
    return 0;
}

int Triggers()
{
    Trigger trigger{};
    const Settings all, none{false, false, false}, police{true, true, false};
    if (LevelTrigger(1, all, trigger) || LevelTrigger(3, all, trigger))
        return 20;
    if (!LevelTrigger(2, all, trigger) || trigger != Trigger::Escalation)
        return 21;
    if (!LevelTrigger(4, all, trigger) || trigger != Trigger::MilitaryPursuit)
        return 22;
    if (!LevelTrigger(5, police, trigger) || trigger != Trigger::Escalation || LevelTrigger(5, none, trigger))
        return 23;
    if (!LostTrigger(true, all, trigger) || trigger != Trigger::MilitaryLost)
        return 24;
    if (!LostTrigger(true, police, trigger) || trigger != Trigger::Lost || LostTrigger(false, none, trigger))
        return 25;
    return 0;
}

int Tiers()
{
    TierWatch watch;
    if (watch.Update(2, true, 1000) || watch.Update(2, true, 2000))
        return 30;
    if (!watch.Update(3, true, 3000))
        return 31;
    // A load recounts the tier behind a long loading screen.
    if (watch.Update(3, false, 4000) || watch.Update(4, false, 4000 + TierWatch::kLoadMs + 1))
        return 32;
    // A short pause or cutscene still counts.
    if (watch.Update(4, true, 20000) || watch.Update(4, false, 21000) || !watch.Update(5, false, 22000))
        return 33;
    if (watch.Update(3, true, 23000) || watch.Update(5, true, 24000))
        return 34;
    watch.Reset();
    if (watch.Update(4, true, 25000))
        return 35;
    return 0;
}

int Retries()
{
    Requests requests;
    int posts = 0, expiries = 0;
    const auto count = [&](Trigger, bool expired) { ++(expired ? expiries : posts); };
    requests.Add(Trigger::Security, 1000, 6000);
    requests.Due(1000, count);
    requests.Due(2000, count);
    requests.Due(1000 + Requests::kRetryMs, count);
    if (posts != 2 || expiries || !requests.Active(Trigger::Security))
        return 40;
    requests.Due(7000, count);
    if (expiries != 1 || requests.Active(Trigger::Security))
        return 41;
    requests.Add(Trigger::Lost, 0xFFFFF000, 0x2000);
    requests.Due(0x100, count);
    if (posts != 3 || !requests.Played("dispatch.lost") || requests.Played("dispatch.lost") || requests.Active(Trigger::Lost))
        return 42;
    return 0;
}

int Bases()
{
    float distance{};
    const auto& base = NearestBase(-9278.0f, 9640.0f, distance);
    if (std::strcmp(base.name, "Kem Pekan Selamat") != 0 || distance > 2.0f)
        return 50;
    return 0;
}

}

int main()
{
    for (const auto test : {Events, Gates, Triggers, Tiers, Retries, Bases})
        if (const int result = test())
            return result;
    return 0;
}
