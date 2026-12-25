#pragma once
#include <windows.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include "natives.h"

// SadoVI Mod / Kerosene birebir Serbest Ucus (Noclip) motoru (GTA 6 Build 1.0.2.1)
// Ozellikler:
// - Yaya veya aracla her seyin icinden ucus (araca binince/inince veya karakter degisince otomatik aktarim)
// - WASD / Sol Analog: kameranin baktigi 3B yone ucus (yaw + pitch), yatay strafe
// - Space / E (RT): yukari, Ctrl / Q (LT): asagi, Shift (Pad A): 4x hizli, Alt: 0.25x yavas
// - Ucus hizi (0.1x .. 10.0x, temel 10 m/s) & Ucus saydamligi (%0 .. %100: karakter + arac + 6 silah sloti)
// - Kapatinca yer altindaysa otomatik zemine oturtma + yere inene kadar (max 60 sn) dusme hasari korumasi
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
    constexpr uint64_t kGetGameplayCamRot   = 0xA7D6A859FDAD2D4Aull; // radyan
    constexpr uint64_t kGetGroundZAndNormal = 0x9CE61954D5D63565ull;

    constexpr std::array<int32_t, 6> kWeaponPoints = { 0, 1, 2, 3, 9, 10 };
    constexpr float kBaseSpeed = 10.0f;          // m/s (1.0x = 10 m/s, 10.0x = 100 m/s)
    constexpr ULONGLONG kKeepUpMs = 500;
    constexpr ULONGLONG kLandingMs = 60000;
    constexpr ULONGLONG kFallStartsMs = 500;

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

    inline bool KeyDownNow(int vk)
    {
        return (GetAsyncKeyState(vk) & 0x8000) != 0;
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

        void Tick(const Ped& me, float dt, bool menuOpen, bool teleportBusy, bool godModeEnabled)
        {
            const ULONGLONG ticks = GetTickCount64();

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

            // Normal yurume / surme / ziplama tuslarini gizle, fare kamerasi dogal kalsin
            if (!menuOpen && !teleportBusy)
            {
                static constexpr int kFlyBlockKeys[] = {
                    'W', 'A', 'S', 'D', 'E', 'Q',
                    VK_SPACE, VK_LCONTROL, VK_RCONTROL, VK_SHIFT, VK_LSHIFT, VK_RSHIFT, VK_LMENU, VK_RMENU
                };
                for (int vk : kFlyBlockKeys)
                    blockGameKey(vk);
            }

            Fly(dt, menuOpen, teleportBusy);
        }

        void Shutdown(bool godModeEnabled)
        {
            m_enabled = false;
            Stop(true, godModeEnabled);
            EndLanding(godModeEnabled);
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
            bool keepEntity = godModeEnabled;
            if (!keepEntity && !Flying(m_landing.entity) && Exists(m_landing.entity))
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
        }

        Input ReadInput(bool menuOpen, bool teleportBusy) const
        {
            Input input;
            DWORD proc = 0;
            GetWindowThreadProcessId(GetForegroundWindow(), &proc);
            if (proc != GetCurrentProcessId() || menuOpen || teleportBusy)
                return input;

            auto key = [](int vk) -> float { return KeyDownNow(vk) ? 1.0f : 0.0f; };
            input.forward = key('W') - key('S');
            input.side = key('D') - key('A');
            input.up = std::max(key(VK_SPACE), key('E')) - std::max(key(VK_CONTROL), key('Q'));
            bool fast = KeyDownNow(VK_SHIFT);

            VhPad pad = {};
            if (getPadState(&pad))
            {
                auto stick = [](SHORT v) -> float {
                    float a = static_cast<float>(v) / 32767.0f;
                    return (std::fabs(a) < 0.18f) ? 0.0f : a;
                };
                input.forward += stick(pad.thumbLY);
                input.side += stick(pad.thumbLX);
                if (!KeyDownNow(VK_LBUTTON) && !KeyDownNow(VK_RBUTTON))
                    input.up += (static_cast<float>(pad.rightTrigger) - static_cast<float>(pad.leftTrigger)) / 255.0f;
                fast = fast || (((pad.buttons & 0x1000) != 0) && !KeyDownNow(VK_SPACE)); // XINPUT_GAMEPAD_A
            }

            input.forward = std::clamp(input.forward, -1.0f, 1.0f);
            input.side = std::clamp(input.side, -1.0f, 1.0f);
            input.up = std::clamp(input.up, -1.0f, 1.0f);
            input.factor = (fast ? 4.0f : 1.0f) * (KeyDownNow(VK_MENU) ? 0.25f : 1.0f);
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

            Vec rot = vh::invoke<Vec>(kGetGameplayCamRot, static_cast<int32_t>(2));
            if (!Finite(rot)) return;
            float yaw = rot.z;
            float pitch = rot.x;

            Input in = ReadInput(menuOpen, teleportBusy);
            float step = kBaseSpeed * SpeedFactor() * in.factor * std::clamp(dt, 0.0f, 0.1f);

            // Ileri/geri kameranin baktigi 3B yone (pitch dahil), sag/sol yatay eksende gider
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
