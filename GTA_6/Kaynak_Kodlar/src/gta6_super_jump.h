#pragma once
#include <windows.h>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include "natives.h"

// SadoVI Mod / Kerosene birebir Yuksek Ziplama (Super Jump) motoru (GTA 6 Build 1.0.2.1)
// Ozellikler:
// - Ayarlanabilir ziplama yuksekligi (3m / 5m / 8m / 12m / 20m / 30m)
// - Havada P+I itis kontrolu + duvar carpma algilama + guvenli inis hizi
// - Dusme hasari ve ragdoll korumasi (yere inince 1 sn sonra normale doner)
// - Istege bagli Patlayici Inis (Explosive Landing)
namespace sado_jump
{
    constexpr uint64_t kDoesEntityExist               = 0xD1F0E9882BD42914ull;
    constexpr uint64_t kGetEntityCoords               = 0x6C660BB25792A0F9ull;
    constexpr uint64_t kGetEntitySpeedVector          = 0x95BE623A0D24F67Eull;
    constexpr uint64_t kSetEntityVelocity             = 0x91692E90E3664484ull;
    constexpr uint64_t kApplyForceToEntity            = 0xCCC0F63B0EA170A2ull;
    constexpr uint64_t kIsPedJumping                  = 0xFF5F4068312543A6ull;
    constexpr uint64_t kIsPedOnFoot                   = 0x4C80A64DFE011982ull;
    constexpr uint64_t kIsPedSwimming                 = 0xED6A4B3D621CD89Cull;
    constexpr uint64_t kIsPedClimbing                 = 0xB74019DCAC1734B0ull;
    constexpr uint64_t kIsPedRagdoll                  = 0xA7E3A4AAB81B1688ull;
    constexpr uint64_t kIsEntityInAir                 = 0xB68DFF497791C813ull;
    constexpr uint64_t kIsPedFalling                  = 0x0E3B205C046D5EFDull;
    constexpr uint64_t kIsPedDeadOrDying              = 0x7736AFC7CCE82124ull;
    constexpr uint64_t kClearPedTasksImmediately      = 0x834CDF67555CB075ull;
    constexpr uint64_t kSetEntityInvincible           = 0x3BD903475A3C78C9ull;
    constexpr uint64_t kSetEntityCanBeDamaged         = 0x46F179E0F2F92ADDull;
    constexpr uint64_t kSetPedCanRagdoll              = 0xA95AB1D54ED7C88Full;
    constexpr uint64_t kSetPedCanRagdollFromImpact    = 0x16F545DA2066C11Aull;
    constexpr uint64_t kSetRagdollBlockingFlags       = 0x988D727BD996A138ull;
    constexpr uint64_t kClearRagdollBlockingFlags     = 0x302FF5B42792EFE0ull;
    constexpr uint64_t kAddExplosion                  = 0x6256DACF8290A709ull;
    constexpr uint64_t kGetGroundZAndNormal           = 0x9CE61954D5D63565ull;

    constexpr float kGravity = 9.81f;
    constexpr float kLiftTime = 0.12f;
    constexpr float kSafeFall = 15.0f;
    constexpr float kLandSpeed = 12.0f;
    constexpr float kPushP = 0.8f;
    constexpr float kPushI = 2.0f;
    constexpr float kPushMax = 20.0f;
    constexpr float kPushIGround = 4.0f;
    constexpr float kFeet = 1.0f;
    constexpr int32_t kRagdollBlock = 0x3FFFF & ~(1 << 12);

    struct alignas(16) Vec
    {
        float x = 0.0f, y = 0.0f, z = 0.0f, w = 0.0f;
    };

    inline bool Exists(const Entity& e)
    {
        return e.valid() && nativeExists(kDoesEntityExist) && vh::invoke<bool>(kDoesEntityExist, e);
    }

    inline Vec Coords(const Ped& p) { return vh::invoke<Vec>(kGetEntityCoords, p, false); }
    inline Vec Speed(const Ped& p) { return vh::invoke<Vec>(kGetEntitySpeedVector, p, false); }
    inline void SetVel(const Ped& p, float x, float y, float z) { vh::invoke<void>(kSetEntityVelocity, p, Vec{ x, y, z, 0.0f }); }

    inline bool GroundZ(float x, float y, float* outZ)
    {
        if (!nativeExists(kGetGroundZAndNormal)) return false;
        alignas(16) float found[4] = {};
        alignas(16) float normal[4] = {};
        if (!vh::invoke<bool>(kGetGroundZAndNormal, Vec{ x, y, 1000.0f, 0.0f },
                reinterpret_cast<uint64_t>(found), reinterpret_cast<uint64_t>(normal)))
            return false;
        *outZ = found[0];
        return std::isfinite(*outZ);
    }

    class Engine
    {
    public:
        void Tick(const Ped& ped, float dt, float heightMeters, bool explosiveLanding, bool blockedByOtherMode, bool godModeEnabled)
        {
            dt = std::clamp(dt, 0.0f, 0.1f);
            bool on = (heightMeters >= 1.5f);
            if (!on)
            {
                if (m_active) End(godModeEnabled);
                return;
            }
            if (!Exists(ped))
            {
                if (m_active) End(godModeEnabled);
                return;
            }
            if (!(ped == m_ped))
            {
                End(godModeEnabled);
                m_ped = ped;
            }

            if (!m_active)
            {
                if (blockedByOtherMode ||
                    !vh::invoke<bool>(kIsPedJumping, ped) ||
                    !vh::invoke<bool>(kIsPedOnFoot, ped) ||
                    vh::invoke<bool>(kIsPedSwimming, ped) ||
                    vh::invoke<bool>(kIsPedClimbing, ped) ||
                    vh::invoke<bool>(kIsPedRagdoll, ped))
                    return;
                Start(ped);
            }

            if (blockedByOtherMode ||
                !vh::invoke<bool>(kIsPedOnFoot, ped) ||
                vh::invoke<bool>(kIsPedDeadOrDying, ped, true))
            {
                End(godModeEnabled);
                return;
            }

            bool air = vh::invoke<bool>(kIsEntityInAir, ped) || vh::invoke<bool>(kIsPedFalling, ped);
            HoldUp(ped);

            if (!m_lifted)
            {
                if (!air)
                {
                    if (!vh::invoke<bool>(kIsPedJumping, ped)) End(godModeEnabled);
                    return;
                }
                m_inAir += dt;
                Vec v = Speed(ped);
                float up = std::sqrt(2.0f * kGravity * std::max(1.0f, heightMeters));
                if (v.z < up) SetVel(ped, v.x, v.y, up);
                if (std::hypot(v.x, v.y) > std::hypot(m_hx, m_hy))
                {
                    m_hx = v.x;
                    m_hy = v.y;
                }
                if (m_inAir >= kLiftTime)
                {
                    m_lifted = true;
                    m_carry = std::hypot(m_hx, m_hy) > 0.5f;
                    m_up = up;
                    m_flight = 0.0f;
                    m_ix = m_iy = m_iz = 0.0f;
                    m_havePrev = false;
                }
                return;
            }

            Vec at = Coords(ped);
            if (air && !m_touched)
            {
                m_landed = 0.0f;
                m_topZ = std::max(m_topZ, at.z);
                Vec v = Speed(ped);
                m_flight += dt;
                if (m_carry)
                {
                    float want = std::hypot(m_hx, m_hy) * dt;
                    float moved = std::hypot(at.x - m_last.x, at.y - m_last.y);
                    m_blocked = (want > 0.02f && moved < want / 3.0f) ? (m_blocked + 1) : 0;
                    if (m_blocked >= 6) m_carry = false;
                }
                Vec m = v;
                if (m_havePrev)
                {
                    m.x = 0.5f * (v.x + m_prevV.x);
                    m.y = 0.5f * (v.y + m_prevV.y);
                    m.z = 0.5f * (v.z + m_prevV.z);
                }
                m_prevV = v;
                m_havePrev = true;

                float ex = m_carry ? (m_hx - m.x) : 0.0f;
                float ey = m_carry ? (m_hy - m.y) : 0.0f;
                float ez = (v.z < -kSafeFall) ? 0.0f : ((m_up - kGravity * m_flight) - m.z);
                auto clampPush = [](float x) { return std::clamp(x, -kPushMax, kPushMax); };
                m_ix = m_carry ? clampPush(m_ix + ex * dt) : 0.0f;
                m_iy = m_carry ? clampPush(m_iy + ey * dt) : 0.0f;
                m_iz = clampPush(m_iz + ez * dt);
                float fx = clampPush(kPushP * ex + kPushIGround * m_ix);
                float fy = clampPush(kPushP * ey + kPushIGround * m_iy);
                float fz = clampPush(kPushP * ez + kPushI * m_iz);
                vh::invoke<void>(kApplyForceToEntity, ped, static_cast<int32_t>(1), Vec{ fx, fy, fz, 0.0f }, Vec{},
                    static_cast<int32_t>(0), false, true, true, false, true);

                if (v.z < -kSafeFall)
                {
                    float gz = 0.0f;
                    if (GroundZ(at.x, at.y, &gz) && (at.z - gz) < std::max(4.0f, -v.z * 0.25f) && at.z > gz - 1.0f)
                        SetVel(ped, v.x, v.y, -kLandSpeed);
                }
                m_last = at;
                return;
            }

            m_last = at;
            if (air) return;
            m_touched = true;

            if (!vh::invoke<bool>(kIsPedJumping, ped))
                m_readyAgain = true;
            else if (m_readyAgain)
            {
                Start(ped);
                return;
            }

            if (!m_blasted && m_landed == 0.0f && explosiveLanding && (m_topZ - at.z) >= 1.5f)
            {
                m_blasted = true;
                LandingBlast(at, heightMeters);
            }
            if (m_landed == 0.0f && (m_topZ - at.z) >= 3.5f)
            {
                vh::invoke<void>(kClearPedTasksImmediately, ped, false, false);
                SetVel(ped, 0.0f, 0.0f, 0.0f);
                m_topZ = at.z;
            }
            m_landed += dt;
            if (m_landed >= 1.0f)
                End(godModeEnabled);
        }

        void Shutdown(bool godModeEnabled)
        {
            if (m_active) End(godModeEnabled);
        }

    private:
        static void HoldUp(const Ped& ped)
        {
            vh::invoke<void>(kSetPedCanRagdoll, ped, false);
            vh::invoke<void>(kSetPedCanRagdollFromImpact, ped, false);
            vh::invoke<void>(kSetRagdollBlockingFlags, ped, kRagdollBlock);
        }

        static void Protect(const Ped& ped, bool on, bool godModeEnabled)
        {
            if (on)
            {
                vh::invoke<void>(kSetEntityInvincible, ped, true);
                vh::invoke<void>(kSetEntityCanBeDamaged, ped, false);
                HoldUp(ped);
                return;
            }
            if (!godModeEnabled)
            {
                vh::invoke<void>(kSetEntityInvincible, ped, false);
                vh::invoke<void>(kSetEntityCanBeDamaged, ped, true);
                vh::invoke<void>(kClearRagdollBlockingFlags, ped, static_cast<uint32_t>(kRagdollBlock));
                vh::invoke<void>(kSetPedCanRagdollFromImpact, ped, true);
                vh::invoke<void>(kSetPedCanRagdoll, ped, true);
            }
        }

        static void LandingBlast(const Vec& at, float height)
        {
            if (!nativeExists(kAddExplosion)) return;
            float h = std::clamp(height, 2.0f, 50.0f);
            float feet = at.z - kFeet;
            float scale = 0.5f + h / 10.0f;
            float shake = std::min(3.0f, 0.5f + h / 20.0f);
            vh::invoke<void>(kAddExplosion, Vec{ at.x, at.y, feet, 0.0f }, static_cast<int32_t>(0), scale, true, false, shake);
            int ring = (h >= 8.0f) ? std::min(8, 3 + static_cast<int>(h / 10.0f)) : 0;
            float r = 1.5f + h * 0.12f;
            for (int i = 0; i < ring; ++i)
            {
                float a = 6.2831853f * static_cast<float>(i) / static_cast<float>(ring);
                float x = at.x + r * std::cos(a);
                float y = at.y + r * std::sin(a);
                float gz = 0.0f;
                float z = (GroundZ(x, y, &gz) && gz > feet - 3.0f && gz < feet + 1.5f) ? gz : feet;
                vh::invoke<void>(kAddExplosion, Vec{ x, y, z, 0.0f }, static_cast<int32_t>(0), scale * 0.6f, false, false, 0.0f);
            }
        }

        void Start(const Ped& ped)
        {
            m_active = true;
            m_lifted = false;
            m_inAir = m_landed = 0.0f;
            m_hx = m_hy = 0.0f;
            m_carry = false;
            m_blocked = 0;
            m_touched = m_readyAgain = m_blasted = false;
            m_last = Coords(ped);
            m_topZ = m_last.z;
            Protect(ped, true, false);
        }

        void End(bool godModeEnabled)
        {
            if (m_active && Exists(m_ped))
                Protect(m_ped, false, godModeEnabled);
            m_active = false;
            m_lifted = false;
        }

        Ped m_ped = {};
        bool m_active = false;
        bool m_lifted = false;
        float m_inAir = 0.0f;
        float m_landed = 0.0f;
        float m_hx = 0.0f;
        float m_hy = 0.0f;
        bool m_carry = false;
        int m_blocked = 0;
        Vec m_last = {};
        float m_topZ = 0.0f;
        float m_up = 0.0f;
        float m_flight = 0.0f;
        float m_ix = 0.0f, m_iy = 0.0f, m_iz = 0.0f;
        Vec m_prevV = {};
        bool m_havePrev = false;
        bool m_touched = false;
        bool m_readyAgain = false;
        bool m_blasted = false;
    };
} // namespace sado_jump
