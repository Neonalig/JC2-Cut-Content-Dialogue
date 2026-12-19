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
