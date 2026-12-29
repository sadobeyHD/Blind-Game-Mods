#pragma once
#include <windows.h>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>
#include "main.h"
#include "natives.h"

// SadoMOD v2 — Gercek Yakin Dovus & Akrobasi Hareketleri (1..5 Tuslari, GTA 6 Build 1.0.2.1)
// 1..4: VODKA / GTA 6'nin kendi gercek yakin dovus tuslarini (R=B Saldiri, F=Y Bogusma,
//       Shift+W+F=Tackle, R x3=Kombo) hedefe kilitleyerek donanim duzeyinde (SendInput) tetikler.
// 5   : Geriye dogru yavaslatilmis, abartisiz 360° Ters Takla.
namespace sado_combat
{
    enum MoveType : int
    {
        MOVE_NONE      = 0,
        MOVE_HEAVY_HIT = 1, // 1: Sert Darbe / Agir Vurus
        MOVE_GRAPPLE   = 2, // 2: Yakalama & Bogusma (bogusurken tekrar basinca iceriden vurur)
        MOVE_TACKLE    = 3, // 3: Kosarak Yere Calma (Tackle)
        MOVE_COMBO     = 4, // 4: 3'lu Dovus Kombosu
        MOVE_BACKFLIP  = 5  // 5: Geriye Ters Takla (Yavas ve dogal)
    };

    inline const char* MoveName(MoveType m)
    {
        switch (m)
        {
        case MOVE_HEAVY_HIT: return "AĞIR DARBE";
        case MOVE_GRAPPLE:   return "YAKALAMA & BOĞUŞMA";
        case MOVE_TACKLE:    return "YERE ÇALMA (TACKLE)";
        case MOVE_COMBO:     return "3'LÜ DÖVÜŞ KOMBOSU";
        case MOVE_BACKFLIP:  return "TERS TAKLA";
        default:             return "";
        }
    }

    constexpr uint64_t kNidGetGameplayCamRot = 0xA7D6A859FDAD2D4Aull; // radyan
    constexpr int32_t  kRagdollBlockMask     = 0x3FFFF & ~(1 << 12);
    constexpr float    kPi                   = 3.14159265359f;
    constexpr float    kTwoPi                = 6.28318530718f;

    inline bool SafeExists(const Entity& e)
    {
        return e.valid() && (ENTITY::DOES_ENTITY_EXIST(e) != FALSE);
    }

    // Guvenli donanim scan-code destekli tus basma/birakma (VODKA bindings.ini ile %100 uyumlu)
    inline void SendHardwareKey(WORD vk, bool down)
    {
        INPUT inp{};
        inp.type = INPUT_KEYBOARD;
        inp.ki.wVk = vk;
        inp.ki.wScan = static_cast<WORD>(MapVirtualKeyW(vk, MAPVK_VK_TO_VSC));
        inp.ki.dwFlags = KEYEVENTF_SCANCODE | (down ? 0u : KEYEVENTF_KEYUP);
        SendInput(1, &inp, sizeof(INPUT));
    }

    class Engine
    {
    public:
        bool IsActive() const { return m_move != MOVE_NONE; }
        bool IsBackflipping() const { return m_move == MOVE_BACKFLIP; }
        MoveType ActiveMove() const { return m_move; }

        template <typename IsAllyFn>
        Ped FindCloseTarget(const Ped& me, float maxRange, const std::vector<Entity>& pool, IsAllyFn&& isAlly) const
        {
            Vector3 myPos = ENTITY::GET_ENTITY_COORDS(me, FALSE);
            Ped meleeTgt = PED::GET_MELEE_TARGET_FOR_PED(me);
            if (SafeExists(meleeTgt) && !(meleeTgt == me) && !isAlly(meleeTgt) &&
                ENTITY::IS_ENTITY_DEAD(meleeTgt) == FALSE && PED::IS_PED_ON_FOOT(meleeTgt) != FALSE)
            {
                Vector3 tp = ENTITY::GET_ENTITY_COORDS(meleeTgt, FALSE);
                float d = std::hypot(tp.x - myPos.x, tp.y - myPos.y);
                if (d <= maxRange && std::fabs(tp.z - myPos.z) <= 2.4f)
                    return meleeTgt;
            }

            float yaw = ENTITY::GET_ENTITY_HEADING(me);
            if (nativeExists(kNidGetGameplayCamRot))
            {
                Vector3 camRot = vh::invoke<Vector3>(kNidGetGameplayCamRot, int32_t{ 2 });
                if (std::isfinite(camRot.z))
                    yaw = camRot.z;
            }
            float fwdX = -std::sin(yaw);
            float fwdY =  std::cos(yaw);

            Ped best{};
            float bestScore = 1e9f;
            for (const Entity& p : pool)
            {
                if (!SafeExists(p) || p == me || isAlly(p))
                    continue;
                if (ENTITY::IS_ENTITY_DEAD(p) != FALSE || PED::IS_PED_ON_FOOT(p) == FALSE)
                    continue;
                Vector3 tp = ENTITY::GET_ENTITY_COORDS(p, FALSE);
                float dx = tp.x - myPos.x;
                float dy = tp.y - myPos.y;
                float dz = std::fabs(tp.z - myPos.z);
                float dist = std::hypot(dx, dy);
                if (dist < 0.20f || dist > maxRange || dz > 2.4f)
                    continue;
                float dot = (dx * fwdX + dy * fwdY) / dist;
                if (dist > 3.5f && dot < 0.20f)
                    continue;
                float score = dist - dot * 1.6f;
                if (score < bestScore)
                {
                    bestScore = score;
                    best = p;
                }
            }
            return best;
        }

        // Donus: 1 = basladi, 0 = uygun degil, -1 = mesgul
        template <typename IsAllyFn>
        int Trigger(MoveType move, const Ped& me, double now,
                    const std::vector<Entity>& nearbyPeds, IsAllyFn&& isAlly)
        {
            if (move == MOVE_NONE || !SafeExists(me))
                return 0;
            if (m_move != MOVE_NONE || m_frozen)
                return -1;
            if ((now - m_lastEndTime) < 0.18)
                return -1;
            if (PED::IS_PED_ON_FOOT(me) == FALSE ||
                PED::IS_PED_SWIMMING(me) != FALSE ||
                PED::IS_PED_CLIMBING(me) != FALSE ||
                PED::_IS_PED_CLIMBING_LADDER(me) != FALSE ||
                ENTITY::IS_ENTITY_DEAD(me) != FALSE)
                return 0;

            ReleaseAllHeldKeys();

            // 5: Geriye Ters Takla (sadece yerdeyken baslar -> havada zincirleme yukselme olmaz!)
            if (move == MOVE_BACKFLIP)
            {
                if (ENTITY::IS_ENTITY_IN_AIR(me) != FALSE || PED::IS_PED_FALLING(me) != FALSE)
                    return 0;

                float yaw = ENTITY::GET_ENTITY_HEADING(me);
                if (nativeExists(kNidGetGameplayCamRot))
                {
                    Vector3 camRot = vh::invoke<Vector3>(kNidGetGameplayCamRot, int32_t{ 2 });
                    if (std::isfinite(camRot.z))
                        yaw = camRot.z;
                }
                Vector3 sp = ENTITY::GET_ENTITY_COORDS(me, FALSE);
                float fx = -std::sin(yaw);
                float fy =  std::cos(yaw);
                constexpr float kBackDist = 2.10f;
                float ex = sp.x - fx * kBackDist;
                float ey = sp.y - fy * kBackDist;
                float ez = sp.z;
                float startGz = 0.0f, endGz = 0.0f;
                float footOff = 0.95f;
                if (sado_jump::GroundZ(sp.x, sp.y, &startGz))
                    footOff = std::clamp(sp.z - startGz, 0.75f, 1.15f);
                if (sado_jump::GroundZ(ex, ey, &endGz))
                {
                    float candZ = endGz + footOff;
                    if (std::fabs(candZ - sp.z) <= 1.6f)
                        ez = candZ;
                }

                m_ped = me;
                m_target = {};
                m_move = MOVE_BACKFLIP;
                m_elapsed = 0.0f;
                m_startTime = now;
                m_baseYaw = yaw;
                m_fwdX = fx;
                m_fwdY = fy;
                m_startPos = sp;
                m_endZ = ez;
                m_protectTimer = 0.0f;
                ApplyBackflipProtection(me, true, false);
                ENTITY::FREEZE_ENTITY_POSITION(me, TRUE);
                m_frozen = true;
                ENTITY::SET_ENTITY_VELOCITY(me, Vector3{ 0.0f, 0.0f, 0.0f, 0.0f });
                ENTITY::SET_ENTITY_ROTATION(me, Vector3{ 0.0f, 0.0f, m_baseYaw, 0.0f }, 2, TRUE);
                return 1;
            }

            if (!gameInView())
                return 0;

            // 1..4: Atesli silah varsa silahsiza gec (yakin dovus silahi varsa kalsin)
            {
                uint64_t wepCell = 0;
                if (WEAPON::GET_CURRENT_PED_WEAPON(me, reinterpret_cast<Any>(&wepCell), 0, FALSE) != FALSE)
                {
                    Hash curWep = static_cast<Hash>(wepCell & 0xFFFFFFFFull);
                    Hash unarmed = WEAPON::_GET_DEFAULT_UNARMED_WEAPON_HASH(me);
                    if (curWep != 0u && curWep != unarmed && WEAPON::IS_WEAPON_MELEE_WEAPON(curWep) == FALSE)
                        WEAPON::SET_CURRENT_PED_WEAPON(me, unarmed, TRUE, 0, FALSE, FALSE, 0);
                }
            }

            float maxDist = (move == MOVE_TACKLE) ? 6.5f : 5.0f;
            Ped target = FindCloseTarget(me, maxDist, nearbyPeds, isAlly);
            if (SafeExists(target))
            {
                Vector3 myPos = ENTITY::GET_ENTITY_COORDS(me, FALSE);
                Vector3 tp    = ENTITY::GET_ENTITY_COORDS(target, FALSE);
                float faceYaw = std::atan2(-(tp.x - myPos.x), tp.y - myPos.y);
                ENTITY::SET_ENTITY_HEADING(me, faceYaw);
                m_baseYaw = faceYaw;
            }
            else
            {
                m_baseYaw = ENTITY::GET_ENTITY_HEADING(me);
            }

            m_ped = me;
            m_target = target;
            m_move = move;
            m_elapsed = 0.0f;
            m_impactDone = false;
            m_alreadyGrappling = (PED::GET_PED_GRAPPLE_STATE(me) != 0);
            return 1;
        }

        void Tick(const Ped& me, float dt, double now, bool godModeEnabled, bool blockedByOtherMode)
        {
            dt = std::clamp(dt, 0.001f, 0.08f);

            if (m_move == MOVE_NONE)
            {
                if (m_protectTimer > 0.0f)
                {
                    bool stillAir = SafeExists(m_ped) &&
                                    (ENTITY::IS_ENTITY_IN_AIR(m_ped) != FALSE || PED::IS_PED_FALLING(m_ped) != FALSE);
                    if (SafeExists(m_ped))
                        HoldNoRagdoll(m_ped);
                    // Havadaysa yere inene kadar korumayi surdur (basamaktan/balkondan iniste olum olmaz!)
                    if (!stillAir)
                        m_protectTimer -= dt;
                    if (m_protectTimer <= 0.0f)
                    {
                        m_protectTimer = 0.0f;
                        if (SafeExists(m_ped))
                            ApplyBackflipProtection(m_ped, false, godModeEnabled);
                    }
                }
                return;
            }

            if (!SafeExists(me) || !(me == m_ped) || blockedByOtherMode ||
                PED::IS_PED_ON_FOOT(me) == FALSE || ENTITY::IS_ENTITY_DEAD(me) != FALSE)
            {
                Finish(now, godModeEnabled, true);
                return;
            }

            m_elapsed += dt;

            // ---- 5: SIFIR KASILMA / SIFIR TITREME PARABOLIK GERIYE TERS TAKLA ----
            if (m_move == MOVE_BACKFLIP)
            {
                constexpr float kDur  = 1.05f; // Sakin, pürüzsüz, sinematik 360° ters takla
                constexpr float kPeak = 1.35f; // Dogal sicrama yuksekligi (m)
                constexpr float kDist = 2.10f; // Dogal geriye mesafe (m)
                HoldNoRagdoll(me);
                float el = static_cast<float>(now - m_startTime);
                if (el < 0.0f) el = m_elapsed;
                float t = std::clamp(el / kDur, 0.0f, 1.0f);

                float smooth = t * t * (3.0f - 2.0f * t);
                float backD  = kDist * smooth;
                float baseZ  = m_startPos.z + (m_endZ - m_startPos.z) * t;
                float z      = baseZ + kPeak * 4.0f * t * (1.0f - t);
                float x      = m_startPos.x - m_fwdX * backD;
                float y      = m_startPos.y - m_fwdY * backD;
                float flipPitch = kTwoPi * smooth;

                ENTITY::SET_ENTITY_COORDS_NO_OFFSET(me, Vector3{ x, y, z, 0.0f }, FALSE, FALSE, FALSE, -1.0f);
                ENTITY::SET_ENTITY_ROTATION(me, Vector3{ flipPitch, 0.0f, m_baseYaw, 0.0f }, 2, TRUE);

                if (t >= 1.0f)
                    Finish(now, godModeEnabled, false);
                return;
            }

            if (!gameInView())
            {
                Finish(now, godModeEnabled, true);
                return;
            }

            // ---- 1..4: GERCEK VODKA / GTA 6 TUS ENJEKSIYONU (R=Saldiri, F=Bogusma, Shift+W+F=Tackle) ----
            float dist = 1.4f;
            float nx = -std::sin(m_baseYaw);
            float ny =  std::cos(m_baseYaw);
            if (SafeExists(m_target) && ENTITY::IS_ENTITY_DEAD(m_target) == FALSE)
            {
                Vector3 myPos = ENTITY::GET_ENTITY_COORDS(me, FALSE);
                Vector3 tp    = ENTITY::GET_ENTITY_COORDS(m_target, FALSE);
                float dx = tp.x - myPos.x;
                float dy = tp.y - myPos.y;
                dist = std::hypot(dx, dy);
                if (dist > 0.20f && dist < 7.5f && m_elapsed < 0.45f)
                {
                    nx = dx / dist;
                    ny = dy / dist;
                    m_baseYaw = std::atan2(-dx, dy);
                    ENTITY::SET_ENTITY_HEADING(me, m_baseYaw);
                }
            }

            switch (m_move)
            {
            case MOVE_HEAVY_HIT: {
                // 1: Hedefe yaklasip R (B = Yakin Saldiri) basili tutarak agir darbe vurur
                bool needStep = (SafeExists(m_target) && dist > 1.75f && m_elapsed < 0.16f);
                SetKeyState(KEY_W, needStep);
                bool pressAttack = (!needStep && m_elapsed < 0.28f);
                SetKeyState(KEY_R, pressAttack);
                // Gercek darbe temasinda ek agir vurus hasari (hedef yakinindaysa)
                if (!m_impactDone && m_elapsed >= 0.24f && SafeExists(m_target) && dist <= 2.3f &&
                    ENTITY::IS_ENTITY_DEAD(m_target) == FALSE)
                {
                    m_impactDone = true;
                    PED::APPLY_DAMAGE_TO_PED(m_target, 45, 1, me, FALSE, 0u);
                    ENTITY::APPLY_FORCE_TO_ENTITY_CENTER_OF_MASS(m_target, 1, Vector3{ nx * 3.8f, ny * 3.8f, 0.9f, 0.0f }, FALSE, FALSE, TRUE, FALSE);
                }
                if (m_elapsed >= 0.34f)
                    Finish(now, godModeEnabled, false);
                break;
            }

            case MOVE_GRAPPLE: {
                // 2: F (Y = Yakalama & Bogusma); zaten bogusuyorsa R (B = Bogusma ici vurus)
                if (m_alreadyGrappling || PED::GET_PED_GRAPPLE_STATE(me) != 0)
                {
                    SetKeyState(KEY_W, false);
                    SetKeyState(KEY_F, false);
                    SetKeyState(KEY_R, m_elapsed < 0.18f);
                    if (m_elapsed >= 0.26f)
                        Finish(now, godModeEnabled, false);
                }
                else
                {
                    bool needStep = (SafeExists(m_target) && dist > 1.65f && m_elapsed < 0.20f);
                    SetKeyState(KEY_W, needStep);
                    SetKeyState(KEY_F, !needStep && m_elapsed < 0.34f);
                    if (m_elapsed >= 0.40f)
                        Finish(now, godModeEnabled, false);
                }
                break;
            }

            case MOVE_TACKLE: {
                // 3: Shift + W ile hedefe kosup yaklasinca F (Y = Tackle / Yere Calma) basar
                bool sprinting = (m_elapsed < 0.44f && PED::GET_PED_GRAPPLE_STATE(me) == 0);
                SetKeyState(KEY_W, sprinting);
                SetKeyState(KEY_SHIFT, sprinting);
                bool doTackle = (dist <= 2.35f || m_elapsed >= 0.24f) && (m_elapsed < 0.48f);
                SetKeyState(KEY_F, doTackle);
                if (m_elapsed >= 0.54f || PED::GET_PED_GRAPPLE_STATE(me) != 0)
                    Finish(now, godModeEnabled, false);
                break;
            }

            case MOVE_COMBO: {
                // 4: 3 kez zamanli R (B) vurusu ile gercek 3'lu sokak/MMA kombosu
                bool needStep = (SafeExists(m_target) && dist > 1.85f && m_elapsed < 0.12f);
                SetKeyState(KEY_W, needStep);
                bool hit1 = (!needStep && m_elapsed >= 0.02f && m_elapsed < 0.14f);
                bool hit2 = (m_elapsed >= 0.30f && m_elapsed < 0.42f);
                bool hit3 = (m_elapsed >= 0.60f && m_elapsed < 0.78f);
                SetKeyState(KEY_R, hit1 || hit2 || hit3);
                if (m_elapsed >= 0.84f)
                    Finish(now, godModeEnabled, false);
                break;
            }

            default:
                Finish(now, godModeEnabled, false);
                break;
            }
        }

        void Shutdown(bool godModeEnabled)
        {
            ReleaseAllHeldKeys();
            if (m_frozen && SafeExists(m_ped))
            {
                ENTITY::SET_ENTITY_ROTATION(m_ped, Vector3{ 0.0f, 0.0f, m_baseYaw, 0.0f }, 2, TRUE);
                ENTITY::FREEZE_ENTITY_POSITION(m_ped, FALSE);
                m_frozen = false;
            }
            if (m_move == MOVE_BACKFLIP && SafeExists(m_ped))
            {
                ApplyBackflipProtection(m_ped, false, godModeEnabled);
            }
            else if (m_protectTimer > 0.0f && SafeExists(m_ped))
            {
                ApplyBackflipProtection(m_ped, false, godModeEnabled);
            }
            m_move = MOVE_NONE;
            m_target = {};
            m_protectTimer = 0.0f;
        }

    private:
        enum KeySlot : int { KEY_W = 0, KEY_SHIFT = 1, KEY_R = 2, KEY_F = 3, KEY_COUNT = 4 };
        static constexpr WORD kSlotVks[KEY_COUNT] = { 'W', VK_LSHIFT, 'R', 'F' };

        void SetKeyState(KeySlot slot, bool down)
        {
            if (m_keyHeld[slot] == down)
                return;
            m_keyHeld[slot] = down;
            SendHardwareKey(kSlotVks[slot], down);
        }

        void ReleaseAllHeldKeys()
        {
            for (int i = 0; i < KEY_COUNT; ++i)
            {
                if (m_keyHeld[i])
                {
                    m_keyHeld[i] = false;
                    SendHardwareKey(kSlotVks[i], false);
                }
            }
        }

        static void HoldNoRagdoll(const Ped& ped)
        {
            PED::SET_PED_CAN_RAGDOLL(ped, FALSE);
            PED::SET_PED_CAN_RAGDOLL_FROM_PLAYER_IMPACT(ped, FALSE);
            PED::SET_RAGDOLL_BLOCKING_FLAGS(ped, kRagdollBlockMask);
        }

        static void ApplyBackflipProtection(const Ped& ped, bool on, bool godModeEnabled)
        {
            if (on)
            {
                ENTITY::SET_ENTITY_INVINCIBLE(ped, TRUE);
                ENTITY::SET_ENTITY_CAN_BE_DAMAGED(ped, FALSE);
                HoldNoRagdoll(ped);
                return;
            }
            if (!godModeEnabled)
            {
                ENTITY::SET_ENTITY_INVINCIBLE(ped, FALSE);
                ENTITY::SET_ENTITY_CAN_BE_DAMAGED(ped, TRUE);
                PED::CLEAR_RAGDOLL_BLOCKING_FLAGS(ped, static_cast<Hash>(kRagdollBlockMask));
                PED::SET_PED_CAN_RAGDOLL_FROM_PLAYER_IMPACT(ped, TRUE);
                PED::SET_PED_CAN_RAGDOLL(ped, TRUE);
            }
        }

        void Finish(double now, bool godModeEnabled, bool immediateRestore)
        {
            ReleaseAllHeldKeys();
            if (m_frozen && SafeExists(m_ped))
            {
                ENTITY::SET_ENTITY_ROTATION(m_ped, Vector3{ 0.0f, 0.0f, m_baseYaw, 0.0f }, 2, TRUE);
                ENTITY::SET_ENTITY_HEADING(m_ped, m_baseYaw);
                ENTITY::FREEZE_ENTITY_POSITION(m_ped, FALSE);
                ENTITY::SET_ENTITY_VELOCITY(m_ped, Vector3{ 0.0f, 0.0f, 0.0f, 0.0f });
                m_frozen = false;
            }
            if (m_move == MOVE_BACKFLIP && SafeExists(m_ped))
            {
                if (immediateRestore)
                    ApplyBackflipProtection(m_ped, false, godModeEnabled);
                else
                    m_protectTimer = 0.45f;
            }
            m_move = MOVE_NONE;
            m_target = {};
            m_lastEndTime = now;
        }

        Ped      m_ped{};
        Ped      m_target{};
        MoveType m_move = MOVE_NONE;
        float    m_elapsed = 0.0f;
        double   m_startTime = 0.0;
        float    m_baseYaw = 0.0f;
        float    m_fwdX = 0.0f;
        float    m_fwdY = 1.0f;
        Vector3  m_startPos{};
        float    m_endZ = 0.0f;
        bool     m_impactDone = false;
        bool     m_alreadyGrappling = false;
        bool     m_frozen = false;
        bool     m_keyHeld[KEY_COUNT] = {};
        double   m_lastEndTime = -10.0;
        float    m_protectTimer = 0.0f;
    };
} // namespace sado_combat
