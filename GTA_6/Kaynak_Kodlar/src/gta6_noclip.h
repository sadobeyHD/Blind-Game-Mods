#pragma once
#include <windows.h>
#include <xinput.h>
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <utility>
#include "natives.h"

// SadoMOD v2 — SadoVI Mod (Kerosene) 1:1 Birebir Serbest Ucus (Noclip) Motoru
// Build 1.0.2.1 (Scarlett 1794606036)
// - Oyunun kendi dogal 3. sahis fare kamerasini (kGetGameplayCamRot) kullanir — fareyi saga/sola/yukari/asagi cevirince normal oyundaki gibi etrafini gorursun!
// - pad_filter (IGameInputReading::GetGamepadState) yalnizca yurume/arac tuslarini (sol analog, tetikler, aksiyonlar) susturur; fare kamerasina (right_x / right_y) HIC DOKUNMAZ!
// - WASD / Sol Analog: baktigin 3B yone ucus (yukari bakip W -> gokyuzune ucar, asagi bakip W -> dalar)
// - Space / E: yukari, Ctrl / Q / C: asagi, Shift: 4x hizli, Alt: 0.25x yavas
// - Yaya veya aracla duvarlardan/zeminden gecme + saydamlik (%0..%100, 6 silah noktasi dahil)
// - Kapatinca zemine guvenli inis + 60 sn dusme hasari korumasi
namespace sado_noclip
{
    constexpr uint64_t kGetVehiclePedIsIn   = 0xE5D157829F6B52FEull;
    constexpr uint64_t kDoesEntityExist     = 0xD1F0E9882BD42914ull;
    constexpr uint64_t kIsPedDeadOrDying    = 0x7736AFC7CCE82124ull;
    constexpr uint64_t kIsEntityInAir       = 0xB68DFF497791C813ull;
    constexpr uint64_t kGetEntityCoords     = 0x6C660BB25792A0F9ull;
    constexpr uint64_t kSetEntityCoords     = 0xF9F5FD94F97BC258ull;
    constexpr uint64_t kSetEntityHeading    = 0xBA3B9AE430D463F9ull; // radyan
    constexpr uint64_t kSetEntityVelocity   = 0x91692E90E3664484ull;
    constexpr uint64_t kFreezeEntityPos     = 0x294E68AB82610485ull;
    constexpr uint64_t kSetEntityCollision  = 0xF6BAC47309907DF6ull;
    constexpr uint64_t kSetEntityInvincible = 0x3BD903475A3C78C9ull;
    constexpr uint64_t kSetEntityAlpha      = 0xE2618458F20896D4ull;
    constexpr uint64_t kResetEntityAlpha    = 0xB88626548BB4610Bull;
    constexpr uint64_t kGetPedWeaponEntity  = 0x650F4A03C4C6F56Cull;
    constexpr uint64_t kGetGameplayCamRot   = 0xA7D6A859FDAD2D4Aull; // radyan (Build 1.0.2.1)
    constexpr uint64_t kGetGroundZAndNormal = 0x9CE61954D5D63565ull;

    constexpr std::array<int32_t, 6> kWeaponPoints = { 0, 1, 2, 3, 9, 10 };
    constexpr float kBaseSpeed = 10.0f;          // m/s (1.0x = 10 m/s, 10.0x = 100 m/s)
    constexpr ULONGLONG kKeepUpMs = 500;
    constexpr ULONGLONG kLandingMs = 60000;
    constexpr ULONGLONG kFallStartsMs = 500;

    // win32u!NtUserGetAsyncKeyState — ViceHook GetAsyncKeyState kancasinin altindan donanim tusunu okur
    inline bool RawKeyDown(int vk) noexcept
    {
        using GetAsyncKeyStateFn = SHORT(WINAPI*)(int);
        static const GetAsyncKeyStateFn s_Get = []() -> GetAsyncKeyStateFn {
            if (HMODULE win32u = GetModuleHandleW(L"win32u.dll"))
            {
                if (FARPROC addr = GetProcAddress(win32u, "NtUserGetAsyncKeyState"))
                    return reinterpret_cast<GetAsyncKeyStateFn>(reinterpret_cast<void*>(addr));
            }
            return &GetAsyncKeyState;
        }();
        return (s_Get(vk) & 0x8000) != 0;
    }

    // ---- SadoVI Mod (Kerosene) GameInput Pad Filtresi (1:1) ----
    namespace pad_filter
    {
        constexpr uintptr_t kGetGameInput    = 0x59258A0;
        constexpr uintptr_t kGameInputGlobal = 0x9AB15E8;
        constexpr std::array<uint8_t, 12> kGetGameInputCode = {
            0x56, 0x48, 0x83, 0xEC, 0x30, 0x48, 0x8B, 0x05, 0x3C, 0xBD, 0x18, 0x04
        };
        constexpr uint32_t kGameInputKindGamepad = 0x40000;
        constexpr size_t kReleaseSlot            = 2;
        constexpr size_t kGetCurrentReadingSlot  = 4;
        constexpr size_t kGetGamepadStateSlot    = 22;

        struct GamepadState
        {
            uint32_t buttons;
            float left_trigger;
            float right_trigger;
            float left_x;
            float left_y;
            float right_x;
            float right_y;
        };
        static_assert(sizeof(GamepadState) == 28, "GamepadState size mismatch");

        using GetGamepadStateFn   = bool (*)(void*, GamepadState*);
        using GetCurrentReadingFn = long (*)(void*, uint32_t, void*, void**);
        using ReleaseFn           = unsigned long (*)(void*);

        struct alignas(16) Stub
        {
            uint8_t code[8];
            void* volatile target;
        };
        static_assert(offsetof(Stub, target) == 8, "Stub target offset mismatch");

        struct Sample
        {
            ULONGLONG tick;
            XINPUT_GAMEPAD pad;
        };

        constexpr size_t kSampleCount = 64;
        constexpr ULONGLONG kSampleWindowMs = 50;
        constexpr ULONGLONG kPresentWindowMs = 1000;
        constexpr uint32_t kHoldKeepsButtons = 0x0001u | 0x0002u | 0x0040u | 0x0080u | 0x0100u | 0x0200u;

        inline void** g_Slot = nullptr;
        inline Stub* g_Stub = nullptr;
        inline std::atomic<GetGamepadStateFn> g_Original{ nullptr };
        inline std::atomic<ULONGLONG> g_HoldUntil{ 0 };
        inline std::atomic<long> g_InFlight{ 0 };
        inline ULONGLONG g_NextProbe = 0;
        inline bool g_GaveUp = false;
        inline SRWLOCK g_SamplesLock = SRWLOCK_INIT;
        inline Sample g_Samples[kSampleCount] = {};
        inline size_t g_NextSample = 0;

        template <typename T>
        inline bool ReadMem(uintptr_t addr, T& out) noexcept
        {
            SIZE_T len = 0;
            return addr != 0 &&
                   ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<const void*>(addr),
                                     &out, sizeof(out), &len) != FALSE &&
                   len == sizeof(out);
        }

        inline bool IsExecutable(const void* addr) noexcept
        {
            MEMORY_BASIC_INFORMATION info{};
            if (!addr || !VirtualQuery(addr, &info, sizeof(info)) || info.State != MEM_COMMIT)
                return false;
            return (info.Protect & (PAGE_EXECUTE | PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY)) != 0;
        }

        inline bool WriteSlot(void** slot, void* value) noexcept
        {
            DWORD old = 0;
            if (!VirtualProtect(slot, sizeof(void*), PAGE_READWRITE, &old))
                return false;
            InterlockedExchangePointer(slot, value);
            DWORD ignored = 0;
            VirtualProtect(slot, sizeof(void*), old, &ignored);
            return true;
        }

        inline SHORT ToAxis(float v) noexcept
        {
            if (!(v == v)) return 0;
            return static_cast<SHORT>(std::lround(std::clamp(v, -1.0f, 1.0f) * 32767.0f));
        }

        inline BYTE ToTrigger(float v) noexcept
        {
            if (!(v == v)) return 0;
            return static_cast<BYTE>(std::lround(std::clamp(v, 0.0f, 1.0f) * 255.0f));
        }

        inline XINPUT_GAMEPAD ToXInput(const GamepadState& s) noexcept
        {
            static constexpr std::pair<uint32_t, WORD> kMap[] = {
                { 0x0001u, XINPUT_GAMEPAD_START },          { 0x0002u, XINPUT_GAMEPAD_BACK },
                { 0x0004u, XINPUT_GAMEPAD_A },              { 0x0008u, XINPUT_GAMEPAD_B },
                { 0x0010u, XINPUT_GAMEPAD_X },              { 0x0020u, XINPUT_GAMEPAD_Y },
                { 0x0040u, XINPUT_GAMEPAD_DPAD_UP },        { 0x0080u, XINPUT_GAMEPAD_DPAD_DOWN },
                { 0x0100u, XINPUT_GAMEPAD_DPAD_LEFT },      { 0x0200u, XINPUT_GAMEPAD_DPAD_RIGHT },
                { 0x0400u, XINPUT_GAMEPAD_LEFT_SHOULDER },  { 0x0800u, XINPUT_GAMEPAD_RIGHT_SHOULDER },
                { 0x1000u, XINPUT_GAMEPAD_LEFT_THUMB },     { 0x2000u, XINPUT_GAMEPAD_RIGHT_THUMB }
            };
            XINPUT_GAMEPAD p{};
            for (const auto& kv : kMap)
                if (s.buttons & kv.first) p.wButtons |= kv.second;
            p.bLeftTrigger  = ToTrigger(s.left_trigger);
            p.bRightTrigger = ToTrigger(s.right_trigger);
            p.sThumbLX = ToAxis(s.left_x);
            p.sThumbLY = ToAxis(s.left_y);
            p.sThumbRX = ToAxis(s.right_x);
            p.sThumbRY = ToAxis(s.right_y);
            return p;
        }

        inline void RecordSample(const GamepadState& s) noexcept
        {
            Sample smp{ GetTickCount64(), ToXInput(s) };
            AcquireSRWLockExclusive(&g_SamplesLock);
            g_Samples[g_NextSample] = smp;
            g_NextSample = (g_NextSample + 1) % kSampleCount;
            ReleaseSRWLockExclusive(&g_SamplesLock);
        }

        inline bool GetGamepadStateHook(void* reading, GamepadState* state)
        {
            g_InFlight.fetch_add(1, std::memory_order_acq_rel);
            GetGamepadStateFn orig = g_Original.load(std::memory_order_acquire);
            bool res = orig && orig(reading, state);
            if (res && state)
                RecordSample(*state);
            if (res && state && GetTickCount64() < g_HoldUntil.load(std::memory_order_acquire))
            {
                GamepadState kept{};
                kept.buttons = state->buttons & kHoldKeepsButtons;
                kept.right_x = state->right_x; // Fare / sag analog kamerasi AYNEN OYUNA GIDER!
                kept.right_y = state->right_y;
                *state = kept;
            }
            g_InFlight.fetch_sub(1, std::memory_order_acq_rel);
            return res;
        }

        inline bool CallGetCurrentReadingSeh(GetCurrentReadingFn fn, void* gameInput, void** outReading, long* outHr)
        {
            __try
            {
                *outHr = fn(gameInput, kGameInputKindGamepad, nullptr, outReading);
                return true;
            }
            __except (EXCEPTION_EXECUTE_HANDLER)
            {
                return false;
            }
        }

        inline void CallReleaseSeh(ReleaseFn fn, void* reading)
        {
            __try { fn(reading); }
            __except (EXCEPTION_EXECUTE_HANDLER) {}
        }

        inline bool Installed() noexcept { return g_Slot != nullptr; }

        inline bool Install(uintptr_t imageBase) noexcept
        {
            if (g_Slot) return true;
            if (g_GaveUp || !imageBase) return false;

            ULONGLONG now = GetTickCount64();
            if (now < g_NextProbe) return false;
            g_NextProbe = now + 500;

            std::array<uint8_t, 12> code{};
            if (!ReadMem(imageBase + kGetGameInput, code) || code != kGetGameInputCode)
            {
                g_GaveUp = true;
                return false;
            }

            uintptr_t gameInput = 0;
            if (!ReadMem(imageBase + kGameInputGlobal, gameInput) || !gameInput)
                return false;

            uintptr_t inputTable = 0;
            GetCurrentReadingFn getReading = nullptr;
            if (!ReadMem(gameInput, inputTable) ||
                !ReadMem(inputTable + kGetCurrentReadingSlot * sizeof(void*), getReading) ||
                !IsExecutable(reinterpret_cast<const void*>(getReading)))
            {
                g_GaveUp = true;
                return false;
            }

            void* reading = nullptr;
            long hr = -1;
            if (!CallGetCurrentReadingSeh(getReading, reinterpret_cast<void*>(gameInput), &reading, &hr))
            {
                g_GaveUp = true;
                return false;
            }
            if (hr < 0 || !reading)
                return false;

            uintptr_t readingTable = 0;
            GetGamepadStateFn orig = nullptr;
            ReleaseFn rel = nullptr;
            bool readable = ReadMem(reinterpret_cast<uintptr_t>(reading), readingTable) &&
                            ReadMem(readingTable + kGetGamepadStateSlot * sizeof(void*), orig) &&
                            ReadMem(readingTable + kReleaseSlot * sizeof(void*), rel) &&
                            IsExecutable(reinterpret_cast<const void*>(orig)) &&
                            IsExecutable(reinterpret_cast<const void*>(rel));
            if (rel && IsExecutable(reinterpret_cast<const void*>(rel)))
                CallReleaseSeh(rel, reading);
            if (!readable)
            {
                g_GaveUp = true;
                return false;
            }

            void** slot = reinterpret_cast<void**>(readingTable + kGetGamepadStateSlot * sizeof(void*));
            g_Original.store(orig, std::memory_order_release);
            if (!g_Stub)
            {
                g_Stub = static_cast<Stub*>(VirtualAlloc(nullptr, sizeof(Stub), MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
                if (!g_Stub)
                {
                    g_GaveUp = true;
                    return false;
                }
                constexpr uint8_t jmpCode[8] = { 0xFF, 0x25, 0x02, 0x00, 0x00, 0x00, 0xCC, 0xCC };
                std::memcpy(g_Stub->code, jmpCode, sizeof(jmpCode));
            }
            g_Stub->target = reinterpret_cast<void*>(&GetGamepadStateHook);
            FlushInstructionCache(GetCurrentProcess(), g_Stub, sizeof(Stub));
            if (!WriteSlot(slot, g_Stub))
            {
                g_GaveUp = true;
                return false;
            }
            g_Slot = slot;
            return true;
        }

        inline bool Latest(XINPUT_GAMEPAD& pad) noexcept
        {
            pad = XINPUT_GAMEPAD{};
            if (!g_Slot) return false;
            ULONGLONG now = GetTickCount64();
            bool present = false;
            auto keepLarger = [](SHORT& dst, SHORT src) {
                if (std::abs(static_cast<int>(src)) > std::abs(static_cast<int>(dst)))
                    dst = src;
            };
            AcquireSRWLockShared(&g_SamplesLock);
            for (const auto& s : g_Samples)
            {
                if (!s.tick || (now - s.tick) > kPresentWindowMs) continue;
                present = true;
                if ((now - s.tick) > kSampleWindowMs) continue;
                pad.wButtons |= s.pad.wButtons;
                pad.bLeftTrigger  = std::max(pad.bLeftTrigger, s.pad.bLeftTrigger);
                pad.bRightTrigger = std::max(pad.bRightTrigger, s.pad.bRightTrigger);
                keepLarger(pad.sThumbLX, s.pad.sThumbLX);
                keepLarger(pad.sThumbLY, s.pad.sThumbLY);
                keepLarger(pad.sThumbRX, s.pad.sThumbRX);
                keepLarger(pad.sThumbRY, s.pad.sThumbRY);
            }
            ReleaseSRWLockShared(&g_SamplesLock);
            return present;
        }

        inline void HoldMovement(bool hold) noexcept
        {
            g_HoldUntil.store(hold ? (GetTickCount64() + 500) : 0, std::memory_order_release);
        }

        inline void Uninstall() noexcept
        {
            g_HoldUntil.store(0, std::memory_order_release);
            if (!g_Slot) return;
            void* orig = reinterpret_cast<void*>(g_Original.load(std::memory_order_acquire));
            if (g_Stub)
                InterlockedExchangePointer(const_cast<void**>(&g_Stub->target), orig);
            if (*g_Slot == g_Stub)
                WriteSlot(g_Slot, orig);
            g_Slot = nullptr;
            for (int i = 0; i < 60 && g_InFlight.load(std::memory_order_acquire) != 0; ++i)
                Sleep(5);
        }
    } // namespace pad_filter

    struct alignas(16) Vec
    {
        float x = 0.0f, y = 0.0f, z = 0.0f, w = 0.0f;
    };
    static_assert(sizeof(Vec) == 16, "Vec size mismatch");

    inline bool Finite(const Vec& v)
    {
        return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z);
    }

    inline bool Exists(const Entity& e)
    {
        return e.valid() && nativeExists(kDoesEntityExist) && vh::invoke<bool>(kDoesEntityExist, e);
    }

    inline Vec Coords(const Entity& e)
    {
        return vh::invoke<Vec>(kGetEntityCoords, e, false);
    }

    inline void Place(const Entity& e, const Vec& at)
    {
        vh::invoke<void>(kSetEntityCoords, e, at, false, false, false, false, -1.0f);
    }

    inline bool SurfaceBelow(const Vec& from, float* outZ)
    {
        if (!nativeExists(kGetGroundZAndNormal)) return false;
        alignas(16) float found[4] = {};
        alignas(16) float normal[4] = {};
        if (!vh::invoke<bool>(kGetGroundZAndNormal, from,
                reinterpret_cast<uint64_t>(found), reinterpret_cast<uint64_t>(normal)))
            return false;
        *outZ = found[0];
        return std::isfinite(*outZ);
    }

    class Engine
    {
    public:
        bool Enabled() const { return m_enabled; }
        bool Active() const { return m_flight.on || m_landing.until != 0; }
        int SpeedTenths() const { return m_speedTenths; }       // 1..100 (0.1x..10.0x)
        float SpeedFactor() const { return static_cast<float>(m_speedTenths) / 10.0f; }
        int Transparency() const { return m_transparency; }     // 0..100 (%)

        void SetSpeedTenths(int tenths)
        {
            m_speedTenths = std::clamp(tenths, 1, 100);
        }

        void StepSpeed(int dir)
        {
            if (dir > 0)
            {
                if (m_speedTenths < 10) m_speedTenths = std::min(10, m_speedTenths + 1);
                else m_speedTenths = std::min(100, ((m_speedTenths / 5) * 5) + 5);
            }
            else if (dir < 0)
            {
                if (m_speedTenths <= 10) m_speedTenths = std::max(1, m_speedTenths - 1);
                else m_speedTenths = std::max(10, (((m_speedTenths - 1) / 5) * 5));
            }
        }

        void SetTransparency(int percent)
        {
            m_transparency = std::clamp(percent, 0, 100);
            m_refreshAlpha = true;
        }

        void StepTransparency(int dir)
        {
            SetTransparency(m_transparency + dir * 10);
        }

        bool Available() const
        {
            return nativeExists(kGetVehiclePedIsIn) && nativeExists(kDoesEntityExist) &&
                   nativeExists(kIsPedDeadOrDying) && nativeExists(kIsEntityInAir) &&
                   nativeExists(kGetEntityCoords) && nativeExists(kSetEntityCoords) &&
                   nativeExists(kSetEntityHeading) && nativeExists(kSetEntityVelocity) &&
                   nativeExists(kFreezeEntityPos) && nativeExists(kSetEntityCollision) &&
                   nativeExists(kSetEntityInvincible) && nativeExists(kSetEntityAlpha) &&
                   nativeExists(kResetEntityAlpha) && nativeExists(kGetGameplayCamRot) &&
                   nativeExists(kGetGroundZAndNormal);
        }

        bool SetEnabled(bool on)
        {
            if (on && !Available()) return false;
            m_enabled = on;
            return true;
        }

        void Tick(const Ped& me, float dt, bool menuOpen, bool teleportBusy, bool godModeEnabled,
                  uint64_t gameImageBase = 0)
        {
            const ULONGLONG ticks = GetTickCount64();

            // pad_filter'i oyun baslar baslamaz hazir tut (Noclip acildigi anda gecikmesiz calissin)
            if (gameImageBase != 0 && !pad_filter::Installed())
                pad_filter::Install(static_cast<uintptr_t>(gameImageBase));

            // Yere inis korumasi takibi (kapatinca yere inene kadar max 60 sn hasar yok)
            if (m_landing.until != 0 &&
                (ticks >= m_landing.until || !Exists(m_landing.entity) ||
                 (ticks >= m_landing.from && !vh::invoke<bool>(kIsEntityInAir, m_landing.entity))))
            {
                EndLanding(godModeEnabled);
            }

            if (!m_enabled)
            {
                Stop(false, godModeEnabled);
                return;
            }

            if (!Exists(me)) return;
            if (vh::invoke<bool>(kIsPedDeadOrDying, me, true))
            {
                m_enabled = false;
                Stop(false, godModeEnabled);
                return;
            }

            // Araca binince veya inince / karakter degisince ucusu kesintisiz aktar
            Entity vehicle = vh::invoke<Entity>(kGetVehiclePedIsIn, me, false);
            bool driving = Exists(vehicle);
            Entity want = driving ? vehicle : static_cast<Entity>(me);

            if (m_flight.on && (!(want == m_flight.entity) || !Exists(m_flight.entity)))
                LetGo(godModeEnabled);
            if (!m_flight.on)
                Grab(want, driving ? me : Ped{});

            // SadoVI Mod 1:1: pad_filter hareket tuslarini susturur, FARE KAMERASINA (right_x/right_y) HIC DOKUNMAZ!
            // NOT: Asla blockGameInput(VH_BLOCK_KEYBOARD / VH_BLOCK_MOUSE_POINTER) cagirma — dogal fare kamerasi 100% acik kalsin!
            if (pad_filter::Installed())
            {
                pad_filter::HoldMovement(true);
            }
            else if (!menuOpen && !teleportBusy)
            {
                // Yedek (pad_filter kurulamazsa): sadece tekil hareket tuslarini gizle, fareye dokunma
                static constexpr int kMoveKeys[] = { 'W', 'A', 'S', 'D', VK_SPACE, VK_CONTROL, 'E', 'Q' };
                for (int vk : kMoveKeys)
                    blockGameKey(vk);
            }

            Fly(dt, menuOpen, teleportBusy);
        }

        void Shutdown(bool godModeEnabled)
        {
            m_enabled = false;
            Stop(true, godModeEnabled);
            EndLanding(godModeEnabled);
            pad_filter::Uninstall();
        }

    private:
        struct Flight
        {
            bool on = false;
            Entity entity = {};
            Ped ped = {};
            Vec wanted = {};
            Vec last = {};
            std::array<Entity, kWeaponPoints.size()> weapons = {};
            ULONGLONG nextKeepUp = 0;
        };

        struct Landing
        {
            Entity entity = {};
            Ped ped = {};
            ULONGLONG from = 0;
            ULONGLONG until = 0;
        };

        struct Input
        {
            float forward = 0.0f;
            float side = 0.0f;
            float up = 0.0f;
            float factor = 1.0f;
        };

        void SeeThrough(const Entity& e) const
        {
            if (!Exists(e)) return;
            int alpha = (m_transparency <= 0) ? 255 :
                std::clamp(static_cast<int>(255.0f * (1.0f - static_cast<float>(m_transparency) / 100.0f) + 0.5f), 0, 255);
            if (alpha >= 255) vh::invoke<void>(kResetEntityAlpha, e);
            else vh::invoke<void>(kSetEntityAlpha, e, alpha, false);
        }

        void Solid(const Entity& e) const
        {
            if (!Exists(e)) return;
            vh::invoke<void>(kResetEntityAlpha, e);
        }

        void SeeThroughWeapons(const Entity& character, bool all)
        {
            if (!nativeExists(kGetPedWeaponEntity)) return;
            std::array<Entity, kWeaponPoints.size()> now = {};
            for (size_t i = 0; i < now.size(); ++i)
                now[i] = vh::invoke<Entity>(kGetPedWeaponEntity, character, kWeaponPoints[i]);

            auto has = [](const std::array<Entity, kWeaponPoints.size()>& list, const Entity& w) {
                for (const auto& o : list)
                    if (o == w) return true;
                return false;
            };
            for (const auto& w : m_flight.weapons)
                if (w.valid() && !has(now, w) && Exists(w)) Solid(w);
            for (const auto& w : now)
                if (w.valid() && (all || !has(m_flight.weapons, w))) SeeThrough(w);
            m_flight.weapons = now;
        }

        void FindFooting(const Entity& e, bool putDown) const
        {
            Vec at = Coords(e);
            if (!Finite(at)) return;
            float z = 0.0f;
            if (SurfaceBelow(Vec{ at.x, at.y, at.z + 1.0f, 0.0f }, &z))
            {
                if (putDown && (at.z - z) > 3.0f)
                    Place(e, Vec{ at.x, at.y, z + 0.2f, 0.0f });
                return;
            }
            if (!SurfaceBelow(Vec{ at.x, at.y, 1000.0f, 0.0f }, &z) || z <= at.z)
                return;
            Place(e, Vec{ at.x, at.y, z + 0.2f, 0.0f });
        }

        void Release(const Entity& e) const
        {
            if (!Exists(e)) return;
            Solid(e);
            vh::invoke<void>(kSetEntityCollision, e, true, true, false);
            vh::invoke<void>(kFreezeEntityPos, e, false);
            vh::invoke<void>(kSetEntityVelocity, e, Vec{});
        }

        void Grab(const Entity& e, const Ped& pedInside)
        {
            m_flight = {};
            m_flight.on = true;
            m_flight.entity = e;
            m_flight.ped = pedInside;
            m_flight.wanted = m_flight.last = Coords(e);
            vh::invoke<void>(kSetEntityCollision, e, false, false, false);
            vh::invoke<void>(kFreezeEntityPos, e, true);
            vh::invoke<void>(kSetEntityInvincible, e, true);
            SeeThrough(e);
            if (pedInside.valid())
            {
                vh::invoke<void>(kSetEntityInvincible, pedInside, true);
                SeeThrough(pedInside);
            }
            SeeThroughWeapons(pedInside.valid() ? static_cast<Entity>(pedInside) : e, true);
            m_flight.nextKeepUp = GetTickCount64() + kKeepUpMs;
        }

        bool Flying(const Entity& e) const
        {
            return m_flight.on && (e == m_flight.entity || e == m_flight.ped);
        }

        void EndLanding(bool godModeEnabled)
        {
            if (m_landing.until == 0) return;
            bool isVeh = m_landing.ped.valid();
            if (!godModeEnabled && !Flying(m_landing.entity) && Exists(m_landing.entity))
                vh::invoke<void>(kSetEntityInvincible, m_landing.entity, false);
            if (isVeh && !godModeEnabled && !Flying(m_landing.ped) && Exists(m_landing.ped))
                vh::invoke<void>(kSetEntityInvincible, m_landing.ped, false);
            m_landing = {};
        }

        void LetGo(bool godModeEnabled)
        {
            Entity e = m_flight.entity;
            Ped p = m_flight.ped;
            Release(e);
            if (p.valid() && Exists(p)) Solid(p);
            for (const auto& w : m_flight.weapons)
                if (Exists(w)) Solid(w);
            m_flight = {};
            EndLanding(godModeEnabled);
            ULONGLONG now = GetTickCount64();
            m_landing = { e, p, now + kFallStartsMs, now + kLandingMs };
        }

        void Stop(bool putDown, bool godModeEnabled)
        {
            if (!m_flight.on) return;
            if (Exists(m_flight.entity))
                FindFooting(m_flight.entity, putDown);
            LetGo(godModeEnabled);
            pad_filter::HoldMovement(false);
        }

        Input ReadInput(bool menuOpen, bool teleportBusy) const
        {
            Input input;
            if (!gameInView() || menuOpen || teleportBusy)
                return input;

            auto key = [](int vk) -> float { return RawKeyDown(vk) ? 1.0f : 0.0f; };
            input.forward = key('W') - key('S');
            input.side = key('D') - key('A');
            input.up = std::max(key(VK_SPACE), key('E')) - std::max(key(VK_CONTROL), std::max(key('Q'), key('C')));
            bool fast = RawKeyDown(VK_SHIFT);
            bool slow = RawKeyDown(VK_MENU);

            XINPUT_GAMEPAD pad{};
            bool hasPad = pad_filter::Latest(pad);
            if (!hasPad)
            {
                VhPad vp{};
                if (getPadState(&vp))
                {
                    pad.wButtons      = vp.buttons;
                    pad.bLeftTrigger  = vp.leftTrigger;
                    pad.bRightTrigger = vp.rightTrigger;
                    pad.sThumbLX      = vp.thumbLX;
                    pad.sThumbLY      = vp.thumbLY;
                    hasPad = true;
                }
            }
            if (hasPad)
            {
                auto stick = [](SHORT v) -> float {
                    float a = static_cast<float>(v) / 32767.0f;
                    return (std::fabs(a) < 0.18f) ? 0.0f : a;
                };
                input.forward += stick(pad.sThumbLY);
                input.side += stick(pad.sThumbLX);
                if (!RawKeyDown(VK_LBUTTON) && !RawKeyDown(VK_RBUTTON))
                    input.up += (static_cast<float>(pad.bRightTrigger) - static_cast<float>(pad.bLeftTrigger)) / 255.0f;
                fast = fast || (((pad.wButtons & XINPUT_GAMEPAD_A) != 0) && !RawKeyDown(VK_SPACE));
            }

            input.forward = std::clamp(input.forward, -1.0f, 1.0f);
            input.side = std::clamp(input.side, -1.0f, 1.0f);
            input.up = std::clamp(input.up, -1.0f, 1.0f);
            input.factor = (fast ? 4.0f : 1.0f) * (slow ? 0.25f : 1.0f);
            return input;
        }

        void Fly(float dt, bool menuOpen, bool teleportBusy)
        {
            auto& f = m_flight;
            Vec at = Coords(f.entity);
            if (!Finite(at)) return;
            // Baska bir isinlanma/script konumu degistirdiyse oradan devam et
            if (std::hypot(at.x - f.last.x, at.y - f.last.y, at.z - f.last.z) > 3.0f)
                f.wanted = at;

            // SadoVI Mod 1:1 — Oyunun kendi dogal kamera acisi (radyan)
            Vec rotation = vh::invoke<Vec>(kGetGameplayCamRot, int32_t{ 2 });
            if (!Finite(rotation)) return;
            float yaw = rotation.z;
            float pitch = rotation.x;

            Input in = ReadInput(menuOpen, teleportBusy);
            float step = kBaseSpeed * SpeedFactor() * in.factor * std::clamp(dt, 0.0f, 0.1f);

            // Baktigin 3B yone ucus (yukari/asagi egim dahil), A/D yatay kayma
            f.wanted.x += (-std::sin(yaw) * std::cos(pitch) * in.forward + std::cos(yaw) * in.side) * step;
            f.wanted.y += ( std::cos(yaw) * std::cos(pitch) * in.forward + std::sin(yaw) * in.side) * step;
            f.wanted.z += ( std::sin(pitch) * in.forward + in.up) * step;

            vh::invoke<void>(kFreezeEntityPos, f.entity, true);
            vh::invoke<void>(kSetEntityCollision, f.entity, false, false, false);
            Place(f.entity, f.wanted);
            vh::invoke<void>(kSetEntityHeading, f.entity, yaw);

            Vec nowAt = Coords(f.entity);
            f.last = Finite(nowAt) ? nowAt : f.wanted;

            ULONGLONG now = GetTickCount64();
            bool keepUp = (now >= f.nextKeepUp) || m_refreshAlpha;
            m_refreshAlpha = false;
            SeeThroughWeapons(f.ped.valid() ? static_cast<Entity>(f.ped) : f.entity, keepUp);
            if (keepUp)
            {
                f.nextKeepUp = now + kKeepUpMs;
                SeeThrough(f.entity);
                vh::invoke<void>(kSetEntityInvincible, f.entity, true);
                if (f.ped.valid())
                {
                    SeeThrough(f.ped);
                    vh::invoke<void>(kSetEntityInvincible, f.ped, true);
                }
            }
        }

        bool m_enabled = false;
        int m_speedTenths = 100;     // 10.0x (SadoVI Mod varsayilani)
        int m_transparency = 60;     // %60 (SadoVI Mod varsayilani)
        bool m_refreshAlpha = false;
        Flight m_flight = {};
        Landing m_landing = {};
    };
} // namespace sado_noclip
