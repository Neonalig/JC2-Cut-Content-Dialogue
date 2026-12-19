#include "Dispatch.h"
#include "PlayerPosition.h"
#include "SteamBuild.h"

#include "JC2Gameplay.h"
#include "JC2Handlers.h"
#include "JC2Logging.h"
#include "JC2Settings.h"

#include <Windows.h>

#include <array>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <mutex>
#include <string_view>

namespace {

namespace fs = std::filesystem;
using dispatch::Gate;
using dispatch::Phase;
using dispatch::Trigger;

constexpr DWORD kBase = 0x400000;
// Call sites: heat spawner update (once per frame), vocals line playback, and its radio controller request.
constexpr DWORD kSpawnerUpdateCall = 0x738E3D, kVocalPlayCall = 0x6FC969, kRadioCall = 0x59470A;
constexpr DWORD kPostEvent = 0x4E88B0, kEmptyText = 0xE1FE9C, kHeatState = 0x1191710;
// Heat state: government heat float, phase, and the max heat tier the game counts from chaos.
constexpr DWORD kGovernmentHeat = 0x30, kPhase = 0x84, kMaxHeatTier = 0x18C;
// Heat spawner: government level pointer and the government level vector, 0x18 bytes per level.
constexpr DWORD kGovernmentLevel = 0xE98, kLevelsFirst = 0x108, kLevelsLast = 0x10C, kLevelSize = 0x18;
constexpr DWORD kSecurityLifetime = 90000, kEscalationLifetime = 20000, kPursuitLifetime = 30000;
constexpr DWORD kLostLifetime = 12000, kBaseEntryCooldown = 120000;

using SpawnerUpdate = void(__thiscall*)(void*, float);
using PlayEvent = void(__thiscall*)(void*, BYTE*);
using RadioRequest = void**(__thiscall*)(void*, void**, int, BYTE*, void*);
using PostEvent = void(__cdecl*)(const char*, const char*, int);

BYTE* image;
SpawnerUpdate originalUpdate;
PlayEvent originalPlay;
RadioRequest originalRadio;
jc2::logging::Live runtimeLog;
fs::path settingsFile;
jc2::LiveSettings liveSettings{"jc2.cut-content-dialogue"};
dispatch::Settings settings;
float baseRadius = 600.0f;

// Game thread only.
struct State {
    const BYTE* heat{};
    dispatch::TierWatch tiers;
    dispatch::Requests requests;
    Phase phase{};
    int level{};
    bool heated{}, nearBase{};
    DWORD heatTick{}, settingsTick{}, baseEntryTick{}, random{};
    const BYTE* playing{};
} state;

template<class T>
T Read(const BYTE* address, DWORD offset)
{
    T value;
    std::memcpy(&value, address + offset, sizeof(value));
    return value;
}

BYTE* At(DWORD address)
{
    return image + (address - kBase);
}

void Log(const char* format, auto... values)
{
    if (!runtimeLog.Enabled())
        return;
    char line[256];
    std::snprintf(line, sizeof(line), format, values...);
    runtimeLog.Write(line);
}

void ReadSettings()
{
    const auto* ini = settingsFile.c_str();
    // Escalation edits rico_voiceover.bin at startup, so its live value is read once.
    settings.announcements = GetPrivateProfileIntW(L"General", L"Announcements", 1, ini) != 0;
    settings.military = GetPrivateProfileIntW(L"General", L"Military", 1, ini) != 0;
    runtimeLog.Enable(GetPrivateProfileIntW(L"General", L"Logging", 0, ini) != 0);
}

std::string_view CueName(const BYTE* variation)
{
    // MSVC 2008 std::string: buffer or pointer at +4, size at +0x14, capacity at +0x18.
    const auto size = Read<size_t>(variation, 0x14);
    const auto capacity = Read<size_t>(variation, 0x18);
    const auto* text = capacity >= 16 ? Read<const char*>(variation, 4) : reinterpret_cast<const char*>(variation + 4);
    return {text, size < 64 ? size : 64};
}

bool Chance(unsigned percent)
{
    auto& x = state.random;
    if (!x)
        x = GetTickCount() | 1;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    return x % 100 < percent;
}

void Request(Trigger trigger, DWORD now, DWORD lifetime, const char* reason)
{
    state.requests.Add(trigger, now, lifetime);
    Log("%s Requested %s.", reason, dispatch::EventName(trigger));
}

int GovernmentLevel(const BYTE* spawner)
{
    const auto* level = Read<const BYTE*>(spawner, kGovernmentLevel);
    const auto* first = Read<const BYTE*>(spawner, kLevelsFirst);
    const auto* last = Read<const BYTE*>(spawner, kLevelsLast);
    if (!level || level < first || level >= last)
        return 0;
    return static_cast<int>((level - first) / kLevelSize);
}

void Tick(const BYTE* spawner)
{
    const DWORD now = GetTickCount();
    if (now - state.settingsTick >= 1000) {
        state.settingsTick = now;
        if (liveSettings.Changed())
            ReadSettings();
    }
    const auto* heat = Read<const BYTE*>(At(kHeatState), 0);
    if (!heat)
        return;
    if (heat != state.heat) {
        state.tiers.Reset();
        state.heat = heat;
    }
    const auto phase = static_cast<Phase>(Read<DWORD>(heat, kPhase));
    const bool heated = dispatch::HeatActive(static_cast<DWORD>(phase), Read<float>(heat, kGovernmentHeat));
    if (heated)
        state.heatTick = now | 1;

    const int tier = Read<int>(heat, kMaxHeatTier);
    const int previousTier = state.tiers.Tier();
    if (state.tiers.Update(tier, jc2::ReadGameplayState(image).Interactive(), now) && settings.announcements) {
        char reason[64];
        std::snprintf(reason, sizeof(reason), "Max heat tier rose from %d to %d.", previousTier, tier);
        Request(Trigger::Security, now, kSecurityLifetime, reason);
    }

    const int level = heated ? GovernmentLevel(spawner) : 0;
    bool nearBase = false;
    float position[3];
    if (heated && settings.military && world::PlayerPosition(image, position)) {
        float distance{};
        const auto& base = dispatch::NearestBase(position[0], position[2], distance);
        nearBase = distance <= baseRadius;
        if (nearBase && !state.heated) {
            char reason[128];
            std::snprintf(reason, sizeof(reason), "Heat started %.0f m from %s.", distance, base.name);
            Request(Trigger::MilitaryPursuit, now, kPursuitLifetime, reason);
        } else if (nearBase && !state.nearBase && now - state.baseEntryTick >= kBaseEntryCooldown) {
            state.baseEntryTick = now;
            char reason[128];
            std::snprintf(reason, sizeof(reason), "Entered %s with heat.", base.name);
            Request(Trigger::MilitaryPursuit, now, kPursuitLifetime, reason);
        }
    }
    Trigger trigger{};
    if (level > state.level && dispatch::LevelTrigger(level, settings, trigger)) {
        char reason[64];
        std::snprintf(reason, sizeof(reason), "Heat level rose from %d to %d.", state.level, level);
        Request(trigger, now, trigger == Trigger::MilitaryPursuit ? kPursuitLifetime : kEscalationLifetime, reason);
    }
    if (state.phase == Phase::Combat && phase == Phase::Search && Chance(75) &&
        dispatch::LostTrigger(level >= 4 || nearBase, settings, trigger))
        Request(trigger, now, kLostLifetime, nearBase ? "Lost Rico near a military base." :
            level >= 4 ? "Lost Rico at heat level 4 or higher." : "Lost Rico.");

    if (phase != Phase::Search) {
        state.requests.Drop(Trigger::Lost);
        state.requests.Drop(Trigger::MilitaryLost);
    }
    if (!heated) {
        state.requests.Drop(Trigger::Escalation);
        state.requests.Drop(Trigger::MilitaryPursuit);
    }
    state.requests.Due(now, [](Trigger due, bool expired) {
        if (expired) {
            Log("%s expired before a line played.", dispatch::EventName(due));
            return;
        }
        reinterpret_cast<PostEvent>(At(kPostEvent))(dispatch::EventName(due), reinterpret_cast<const char*>(At(kEmptyText)), 0);
    });
    state.phase = phase;
    state.level = level;
    state.heated = heated;
    state.nearBase = nearBase;
}

bool CheckedTick(const BYTE* spawner)
{
    __try {
        Tick(spawner);
        return true;
    } __except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH) {
        return false;
    }
}

void __fastcall Update(BYTE* spawner, void*, float elapsed)
{
    const jc2::HandlerScope handler("CutContentDialogue::Dispatch");
    originalUpdate(spawner, elapsed);
    if (!CheckedTick(spawner))
        Log("Skipped a dispatch check after an access violation.");
}

void __fastcall Play(void* vocals, void*, BYTE* event)
{
    state.playing = event;
    originalPlay(vocals, event);
    state.playing = nullptr;
}

void** __fastcall Radio(void* controllers, void*, void** result, int channel, BYTE* variation, void* context)
{
    const auto* event = state.playing ? dispatch::FindEvent(Read<int>(state.playing, 0)) : nullptr;
    const auto cue = CueName(variation);
    const auto gate = dispatch::LineGate(event, cue);
    if (gate == Gate::Stock)
        return originalRadio(controllers, result, channel, variation, context);
    const auto* heat = Read<const BYTE*>(At(kHeatState), 0);
    const bool heated = heat && dispatch::HeatActive(Read<DWORD>(heat, kPhase), Read<float>(heat, kGovernmentHeat));
    const bool recent = state.heatTick && GetTickCount() - state.heatTick < dispatch::kHeatGraceMs;
    const char* trigger = event ? event->name : "an unknown event";
    if (!dispatch::Allowed(gate, heated, recent)) {
        result[0] = result[1] = nullptr;
        Log("Muted %.*s for %s without heat.", static_cast<int>(cue.size()), cue.data(), trigger);
        return result;
    }
    originalRadio(controllers, result, channel, variation, context);
    if (result[0] && event)
        state.requests.Played(event->name);
    Log(result[0] ? "Played %.*s for %s." : "The radio channel refused %.*s for %s.",
        static_cast<int>(cue.size()), cue.data(), trigger);
    return result;
}

// Redirects a CALL rel32 and returns its previous target, so hooks from other mods stay in the chain.
void* Redirect(DWORD site, void* hook)
{
    auto* call = At(site);
    auto* field = reinterpret_cast<LONG*>(call + 1);
    const auto next = reinterpret_cast<DWORD>(call + 5);
    void* previous = reinterpret_cast<void*>(next + *field);
    DWORD protection{};
    VirtualProtect(field, sizeof(*field), PAGE_EXECUTE_READWRITE, &protection);
    InterlockedExchange(field, static_cast<LONG>(reinterpret_cast<DWORD>(hook) - next));
    FlushInstructionCache(GetCurrentProcess(), call, 5);
    VirtualProtect(field, sizeof(*field), protection, &protection);
    return previous;
}

void Load(const fs::path& game)
{
    settingsFile = jc2::SettingsFile(game, "jc2.cut-content-dialogue", L"JC2CutContentDialogue.ini");
    const auto* ini = settingsFile.c_str();
    settings.escalation = GetPrivateProfileIntW(L"General", L"Escalation", 1, ini) != 0;
    runtimeLog.Begin((game / L"JC2CutContentDialogue.log").c_str(), GetPrivateProfileIntW(L"General", L"Logging", 0, ini) != 0);
    ReadSettings();
    baseRadius = static_cast<float>(jc2::ModSetting(game, "jc2.cut-content-world", L"World", L"BaseRadius", 600,
        L"JC2CutContentWorld.ini"));
    image = world::SteamImage();
    if (!image) {
        Log("Cut Content Dialogue " JC2_DIALOGUE_VERSION " dispatch inactive: unsupported executable.");
        return;
    }
    HMODULE self{};
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN,
        reinterpret_cast<LPCWSTR>(&Update), &self);
    originalPlay = reinterpret_cast<PlayEvent>(Redirect(kVocalPlayCall, reinterpret_cast<void*>(&Play)));
    originalRadio = reinterpret_cast<RadioRequest>(Redirect(kRadioCall, reinterpret_cast<void*>(&Radio)));
    originalUpdate = reinterpret_cast<SpawnerUpdate>(Redirect(kSpawnerUpdateCall, reinterpret_cast<void*>(&Update)));
    Log("Cut Content Dialogue " JC2_DIALOGUE_VERSION " dispatch active. Announcements=%d, Escalation=%d, Military=%d, base radius %.0f m.",
        settings.announcements, settings.escalation, settings.military, baseRadius);
}

}

extern "C" __declspec(dllexport) void __cdecl InitializeASI()
{
    static std::once_flag once;
    std::call_once(once, [] {
        std::array<wchar_t, 32768> path{};
        const auto length = GetModuleFileNameW(nullptr, path.data(), static_cast<DWORD>(path.size()));
        if (length && length < path.size() && _wcsicmp(fs::path(path.data()).filename().c_str(), L"JustCause2.exe") == 0)
            Load(fs::path(path.data()).parent_path());
    });
}
