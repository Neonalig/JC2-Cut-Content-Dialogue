#pragma once

#include <Windows.h>

#include <cfloat>
#include <cmath>
#include <cstddef>
#include <iterator>
#include <string_view>

namespace dispatch {

/// <summary>When a restored line may play.</summary>
enum class Gate { Stock, Combat, CallOff, Announcement };

/// <summary>A rico_voiceover.bin event that carries restored lines.</summary>
struct VocalEvent {
    int id;
    const char* name;
    Gate gate;
};

#include "DispatchTable.inc"

/// <summary>Phases of the government heat state machine.</summary>
enum class Phase : DWORD { None, Undetected, Search, Combat };

/// <summary>Time in milliseconds after heat ends that call-off lines may still play.</summary>
constexpr DWORD kHeatGraceMs = 15000;

/// <summary>Events the plugin posts. Each names a rico_voiceover.bin event.</summary>
enum class Trigger { Security, Escalation, Lost, MilitaryPursuit, MilitaryLost, Count };

constexpr const char* kTriggerEvents[]{
    "dispatch.security", "dispatch.escalation", "dispatch.lost", "military.pursuit", "military.lost"};
static_assert(std::size(kTriggerEvents) == static_cast<size_t>(Trigger::Count));

inline const char* EventName(Trigger trigger)
{
    return kTriggerEvents[static_cast<size_t>(trigger)];
}

inline const VocalEvent* FindEvent(int id)
{
    for (const auto& event : kVocalEvents)
        if (event.id == id)
            return &event;
    return nullptr;
}

inline bool Restored(std::string_view cue)
{
    for (const auto* line : kRestoredLines)
        if (cue == line)
            return true;
    return false;
}

/// <summary>The gate for a line: new events use their own, restored lines in stock pools need heat.</summary>
inline Gate LineGate(const VocalEvent* event, std::string_view cue)
{
    if (event && event->gate != Gate::Stock)
        return event->gate;
    return Restored(cue) ? Gate::Combat : Gate::Stock;
}

/// <param name="heat">Government heat is active now.</param>
/// <param name="recent">Government heat was active within kHeatGraceMs.</param>
inline bool Allowed(Gate gate, bool heat, bool recent)
{
    switch (gate) {
    case Gate::Combat:
        return heat;
    case Gate::CallOff:
        return heat || recent;
    default:
        return true;
    }
}

inline bool HeatActive(DWORD phase, float heat)
{
    return phase != static_cast<DWORD>(Phase::None) || heat > 0.0f;
}

struct Settings {
    bool announcements{true}, escalation{true}, military{true};
};

/// <summary>Picks the event for a government heat level rise.</summary>
/// <remarks>Level 3 keeps the stock heat.level.3 lines. Levels 4 and 5 bring the military.</remarks>
inline bool LevelTrigger(int level, const Settings& settings, Trigger& trigger)
{
    if (level >= 4 && settings.military)
        trigger = Trigger::MilitaryPursuit;
    else if ((level == 2 || level >= 4) && settings.escalation)
        trigger = Trigger::Escalation;
    else
        return false;
    return true;
}

/// <summary>Picks the event for losing sight of Rico.</summary>
inline bool LostTrigger(bool military, const Settings& settings, Trigger& trigger)
{
    if (military && settings.military)
        trigger = Trigger::MilitaryLost;
    else if (settings.escalation)
        trigger = Trigger::Lost;
    else
        return false;
    return true;
}

/// <summary>Reports one-step rises of the max heat tier made during play.</summary>
/// <remarks>
/// The game recounts the tier from chaos on load, so the first reading, drops, multi-step jumps and
/// rises after kLoadMs without interactive gameplay set a new baseline instead.
/// </remarks>
class TierWatch {
public:
    static constexpr DWORD kLoadMs = 10000;

    bool Update(int tier, bool interactive, DWORD now)
    {
        if (interactive)
            idleSince_ = 0;
        else if (!idleSince_)
            idleSince_ = now | 1;
        if (tier_ < 0 || tier <= tier_) {
            tier_ = tier;
            return false;
        }
        const bool step = tier == tier_ + 1 && (!idleSince_ || now - idleSince_ < kLoadMs);
        tier_ = tier;
        return step;
    }

    void Reset() { tier_ = -1; }

    int Tier() const { return tier_; }

private:
    int tier_{-1};
    DWORD idleSince_{};
};

/// <summary>Re-posts each requested event until one of its lines plays or the request expires.</summary>
/// <remarks>The vocals drop events that arrive within 10 to 30 seconds of another line.</remarks>
class Requests {
public:
    static constexpr DWORD kRetryMs = 2500;

    void Add(Trigger trigger, DWORD now, DWORD lifetime) { slots_[Index(trigger)] = {true, now + lifetime, now}; }

    void Drop(Trigger trigger) { slots_[Index(trigger)].active = false; }

    bool Active(Trigger trigger) const { return slots_[Index(trigger)].active; }

    /// <summary>Clears the request whose event played.</summary>
    bool Played(std::string_view event)
    {
        for (size_t i = 0; i < std::size(slots_); ++i)
            if (event == kTriggerEvents[i] && slots_[i].active) {
                slots_[i].active = false;
                return true;
            }
        return false;
    }

    /// <summary>Calls post(trigger, expired) for each request that expired or is due a post.</summary>
    template<class Post>
    void Due(DWORD now, Post post)
    {
        for (size_t i = 0; i < std::size(slots_); ++i) {
            auto& slot = slots_[i];
            if (!slot.active)
                continue;
            if (static_cast<LONG>(now - slot.expires) >= 0) {
                slot.active = false;
                post(static_cast<Trigger>(i), true);
            } else if (static_cast<LONG>(now - slot.next) >= 0) {
                slot.next = now + kRetryMs;
                post(static_cast<Trigger>(i), false);
            }
        }
    }

private:
    struct Slot {
        bool active{};
        DWORD expires{}, next{};
    };

    static size_t Index(Trigger trigger) { return static_cast<size_t>(trigger); }

    Slot slots_[static_cast<size_t>(Trigger::Count)]{};
};

struct MilitaryBase {
    float x, z;
    const char* name;
};

#include "MilitaryBases.inc"

/// <summary>Finds the military base nearest a world position on the ground plane.</summary>
inline const MilitaryBase& NearestBase(float x, float z, float& distance)
{
    const MilitaryBase* nearest = militaryBases;
    float best = FLT_MAX;
    for (const auto& base : militaryBases) {
        const float dx = base.x - x, dz = base.z - z;
        const float squared = dx * dx + dz * dz;
        if (squared < best) {
            best = squared;
            nearest = &base;
        }
    }
    distance = std::sqrt(best);
    return *nearest;
}

}
