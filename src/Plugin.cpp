#include "Dispatch.h"
#include "PlayerPosition.h"

#include "JC2Handlers.h"
#include "JC2Callbacks.h"
#include "JC2GameplayPatches.h"
#include "JC2Logging.h"
#include "JC2Settings.h"

#include <Windows.h>

#include <array>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <mutex>

namespace {

namespace fs = std::filesystem;
using Report = dispatch::BaseWatch::Report;

constexpr DWORD kBase = 0x400000;
// Heat spawner update call, made once per frame.
constexpr DWORD kSpawnerUpdateCall = 0x738E3D;
constexpr DWORD kPostEvent = 0x4E88B0, kEmptyText = 0xE1FE9C, kHeatState = 0x1191710;
// Heat state: per-faction heat floats from government at 0x30, 8 bytes apart, and the government phase.
constexpr DWORD kGovernmentHeat = 0x30, kPhase = 0x84;

using SpawnerUpdate = void(__thiscall*)(void*, float);
using PostEvent = void(__cdecl*)(const char*, const char*, int);

BYTE* image;
SpawnerUpdate originalUpdate;
jc2::logging::Live runtimeLog;
fs::path settingsFile;
jc2::LiveSettings liveSettings{"jc2.cut-content-dialogue"};
bool military = true, factions = true;
bool trafficReactions = true;
float baseRadius = 600.0f;

// Game thread only.
dispatch::BaseWatch bases;
dispatch::FactionWatch factionWatch[dispatch::kFirstFaction + dispatch::kFactionCount];
DWORD settingsTick;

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

struct CharacterRef
{
    const BYTE* object{};
    const BYTE* control{};
};

struct StrongRef : CharacterRef
{
    explicit StrongRef(const BYTE* weak)
    {
        if (weak)
            reinterpret_cast<CharacterRef*(__thiscall*)(const BYTE*, CharacterRef*)>(At(0x6D4A10))(weak, this);
    }

    ~StrongRef()
    {
        if (control)
            reinterpret_cast<void(__thiscall*)(CharacterRef*)>(At(0x555BB0))(this);
    }
};

const BYTE* HonkingCar()
{
    const auto* manager = Read<const BYTE*>(At(0x118FB24), 0);
    const auto* player = manager ? Read<const BYTE*>(manager, 0x3570) : nullptr;
    const auto* local = player ? Read<const BYTE*>(player, 0x48) : nullptr;
    if (!local || Read<const BYTE*>(local, 0) != At(0xEB881C))
        return nullptr;
    const auto* vehicle = reinterpret_cast<const BYTE*(__thiscall*)(const BYTE*)>(At(0x6962E0))(local);
    if (!vehicle || Read<const BYTE*>(vehicle, 0) != At(0xEBFF64) || !Read<BYTE>(vehicle, 0xD9E) ||
        Read<BYTE>(vehicle, 0xD9F))
        return nullptr;
    const auto* heat = Read<const BYTE*>(At(kHeatState), 0);
    const auto* mission = Read<const BYTE*>(At(0x11919FC), 0);
    if (!heat || !mission || Read<const BYTE*>(mission, 0xD8))
        return nullptr;
    const auto phase = Read<DWORD>(heat, kPhase);
    if (phase == 3 || (phase == 2 && Read<float>(heat, kGovernmentHeat) > 0.0f))
        return nullptr;
    const StrongRef seat(vehicle + 0x180);
    const StrongRef driver(seat.object ? seat.object + 0xC0 : nullptr);
    return driver.object && driver.object - 0xF0 == local ? vehicle : nullptr;
}

void SpeakEvade(BYTE* command)
{
    const auto* vehicle = HonkingCar();
    const auto* actorInterface = Read<const BYTE*>(command, 0x14);
    const auto* actor = actorInterface ? actorInterface - 0xF0 : nullptr;
    if (!vehicle || !actor || Read<const BYTE*>(actor, 0) != At(0xEB881C))
        return;
    const float dx = Read<float>(actor, 0x18C) - Read<float>(vehicle, 0x318);
    const float dy = Read<float>(actor, 0x190) - Read<float>(vehicle, 0x31C);
    const float dz = Read<float>(actor, 0x194) - Read<float>(vehicle, 0x320);
    if (!(dx * dx + dz * dz <= 45.0f * 45.0f && std::abs(dy) <= 4.0f))
        return;

    auto* manager = Read<BYTE*>(At(0x119031C), 0);
    const auto event = Read<DWORD>(At(0x11FDE8C), 0); // CIVILIAN_EVADE
    auto* controller = Read<BYTE*>(command, 0x10);
    if (!manager || !controller)
        return;
    CharacterRef subject{};
    using Subject = CharacterRef*(__thiscall*)(BYTE*, CharacterRef*);
    Read<Subject>(Read<const BYTE*>(controller, 0), 0x34)(controller, &subject);
    if (subject.object != actorInterface)
    {
        reinterpret_cast<void(__thiscall*)(CharacterRef*)>(At(0x555BB0))(&subject);
        return;
    }

    // Use the side-jump vocal path. The vocal manager consumes the subject reference and releases the event lock.
    reinterpret_cast<void(__thiscall*)(const DWORD*)>(At(0x5A2EF0))(&event);
    reinterpret_cast<void(__thiscall*)(BYTE*, DWORD, CharacterRef, DWORD)>(At(0x900A20))
        (manager, event, subject, Read<DWORD>(actor, 0x480));
    Log("Flee near honking car: requested CIVILIAN_EVADE.");
}

int __fastcall UpdateFlee(BYTE* command, void*, float elapsed)
{
    const bool starting = trafficReactions && Read<unsigned>(command, 0x58) == 1;
    const int result = reinterpret_cast<int(__thiscall*)(BYTE*, float)>(At(0x834AC0))(command, elapsed);
    if (starting && Read<unsigned>(command, 0x58) == 2)
        SpeakEvade(command);
    return result;
}

void __fastcall SideJumpVoice(BYTE* command, void*)
{
    reinterpret_cast<void(__thiscall*)(BYTE*)>(At(0x8243B0))(command);
    Log("Side jump: native CIVILIAN_EVADE request.");
}

void InstallEvadeVoices()
{
    if (trafficReactions)
    {
        const bool installed = jc2::ReplaceCallback(reinterpret_cast<void**>(At(0xEC5760)), At(0x834AC0),
            reinterpret_cast<void*>(&UpdateFlee));
        Log(installed ? "Installed horn flee voice." : "Horn flee voice unavailable: native callback changed.");
    }
    jc2::Patch site[]{
        {0x6D8CA3, reinterpret_cast<void*>(&SideJumpVoice), 0xE8, {0xE8, 0x08, 0xB7, 0x14, 0x00}, 5},
    };
    jc2::HookTiming timing;
    if (!std::memcmp(At(site[0].va), site[0].expected.data(), site[0].size) &&
        jc2::WriteGameplayPatches(image, site, true, timing))
        Log("Installed side-jump voice diagnostics.");
    else
        Log("Could not install side-jump voice diagnostics.");
}

void ReadSettings()
{
    const auto* ini = settingsFile.c_str();
    military = GetPrivateProfileIntW(L"General", L"Military", 1, ini) != 0;
    factions = GetPrivateProfileIntW(L"General", L"Factions", 1, ini) != 0;
    runtimeLog.Enable(GetPrivateProfileIntW(L"General", L"Logging", 0, ini) != 0);
}

void Post(const char* event)
{
    reinterpret_cast<PostEvent>(At(kPostEvent))(event, reinterpret_cast<const char*>(At(kEmptyText)), 0);
}

void TickFactions(const BYTE* heat, DWORD now)
{
    for (int faction = dispatch::kFirstFaction; faction < dispatch::kFirstFaction + dispatch::kFactionCount; ++faction) {
        const float level = Read<float>(heat, kGovernmentHeat + faction * dispatch::kFactionStride);
        const auto report = factionWatch[faction].Update(level, now);
        if (report == dispatch::FactionWatch::Report::None || !factions)
            continue;
        char event[48];
        std::snprintf(event, sizeof(event), "faction.%s.%s", dispatch::kFactions[faction],
            dispatch::FactionWatch::kReports[static_cast<int>(report)]);
        Log("Faction %d heat %.2f. Posted %s.", faction, level, event);
        Post(event);
    }
}

void Tick()
{
    const DWORD now = GetTickCount();
    if (now - settingsTick >= 1000) {
        settingsTick = now;
        if (liveSettings.Changed())
            ReadSettings();
    }
    const auto* heat = Read<const BYTE*>(At(kHeatState), 0);
    if (!heat)
        return;
    TickFactions(heat, now);
    const bool heated = dispatch::HeatActive(Read<DWORD>(heat, kPhase), Read<float>(heat, kGovernmentHeat));
    bool nearBase = false;
    float distance{};
    const dispatch::MilitaryBase* base{};
    float position[3];
    if (heated && military && world::PlayerPosition(image, position)) {
        base = &dispatch::NearestBase(position[0], position[2], distance);
        nearBase = distance <= baseRadius;
    }
    const auto report = bases.Update(heated, nearBase, now);
    if (report == Report::None)
        return;
    Log(report == Report::HeatStarted ? "Heat started %.0f m from %s. Posted %s." : "Entered %.0f m from %s with heat. Posted %s.",
        distance, base->name, JC2_BASE_EVENT);
    Post(JC2_BASE_EVENT);
}

bool CheckedTick()
{
    __try {
        Tick();
        return true;
    } __except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH) {
        return false;
    }
}

void __fastcall Update(BYTE* spawner, void*, float elapsed)
{
    const jc2::HandlerScope handler("CutContentDialogue::Dispatch");
    originalUpdate(spawner, elapsed);
    if (!CheckedTick())
        Log("Skipped a dispatch check after an access violation.");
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
    runtimeLog.Begin((game / L"CutContentDialogue.log").c_str(),
        GetPrivateProfileIntW(L"General", L"Logging", 0, settingsFile.c_str()) != 0);
    ReadSettings();
    trafficReactions = GetPrivateProfileIntW(L"General", L"Traffic", 1, settingsFile.c_str()) != 0;
    baseRadius = static_cast<float>(jc2::ModSetting(game, "jc2.cut-content-world", L"World", L"BaseRadius", 600,
        L"JC2CutContentWorld.ini"));
    image = reinterpret_cast<BYTE*>(GetModuleHandleW(nullptr));
    HMODULE self{};
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN,
        reinterpret_cast<LPCWSTR>(&Update), &self);
    originalUpdate = reinterpret_cast<SpawnerUpdate>(Redirect(kSpawnerUpdateCall, reinterpret_cast<void*>(&Update)));
    InstallEvadeVoices();
    HMODULE owner{};
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
            reinterpret_cast<LPCWSTR>(originalUpdate), &owner) || owner != reinterpret_cast<HMODULE>(image))
        Log("The spawner update call already led to %p. Chained to it.", reinterpret_cast<void*>(originalUpdate));
    Log("Cut Content Dialogue " JC2_DIALOGUE_VERSION " active. Military=%d, Factions=%d, base radius %.0f m.", military, factions,
        baseRadius);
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
