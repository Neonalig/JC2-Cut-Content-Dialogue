#pragma once

#include <Windows.h>

#include <cfloat>
#include <cmath>

namespace dispatch {

/// <summary>Phases of the government heat state machine.</summary>
enum class Phase : DWORD { None, Undetected, Search, Combat };

inline bool HeatActive(DWORD phase, float heat)
{
    return phase != static_cast<DWORD>(Phase::None) || heat > 0.0f;
}

/// <summary>Reports when government heat starts near a military base or Rico enters one with heat.</summary>
class BaseWatch {
public:
    /// <summary>Minimum time in milliseconds between base entry reports.</summary>
    static constexpr DWORD kEntryCooldownMs = 120000;

    enum class Report { None, HeatStarted, Entered };

    Report Update(bool heated, bool nearBase, DWORD now)
    {
        auto report = Report::None;
        if (heated && nearBase && !heated_)
            report = Report::HeatStarted;
        else if (heated && nearBase && !nearBase_ && (!entered_ || now - entered_ >= kEntryCooldownMs))
            report = Report::Entered;
        if (report == Report::Entered)
            entered_ = now | 1;
        heated_ = heated;
        nearBase_ = heated && nearBase;
        return report;
    }

private:
    bool heated_{}, nearBase_{};
    DWORD entered_{};
};

/// <summary>Guerrilla factions by heat index. Heat index N speaks the fN elite voice.</summary>
constexpr const char* kFactions[]{nullptr, "roaches", "ularboys", "reapers"};
constexpr int kFirstFaction = 1, kFactionCount = 3;
/// <summary>Stride in bytes of the per-faction heat entries; government heat is entry 0.</summary>
constexpr DWORD kFactionStride = 8;

/// <summary>Follows one faction's heat on Rico.</summary>
/// <remarks>
/// Faction heat only measures hostility to Rico, so fights between factions leave it at zero. Heat that keeps
/// falling for kSearchMs means the faction lost sight of Rico; a rise after that means it found him again.
/// </remarks>
class FactionWatch {
public:
    static constexpr DWORD kSearchMs = 4000;

    enum class Report { None, Combat, Search, Lost };

    static constexpr const char* kReports[]{nullptr, "combat", "search", "lost"};

    Report Update(float heat, DWORD now)
    {
        auto report = Report::None;
        if (heat <= 0.0f) {
            if (state_ != State::Idle)
                report = Report::Lost;
            state_ = State::Idle;
            fallingSince_ = 0;
        } else if (state_ == State::Idle) {
            state_ = State::Hostile;
            report = Report::Combat;
        } else if (heat > heat_) {
            fallingSince_ = 0;
            if (state_ == State::Searching)
                report = Report::Combat;
            state_ = State::Hostile;
        } else if (heat < heat_ && state_ == State::Hostile) {
            if (!fallingSince_)
                fallingSince_ = now | 1;
            else if (now - fallingSince_ >= kSearchMs) {
                state_ = State::Searching;
                report = Report::Search;
            }
        }
        heat_ = heat > 0.0f ? heat : 0.0f;
        return report;
    }

private:
    enum class State { Idle, Hostile, Searching };

    State state_{};
    float heat_{};
    DWORD fallingSince_{};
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
