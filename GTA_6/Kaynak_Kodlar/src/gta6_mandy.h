#pragma once
// ============================================================================
// GTA 6 Build 1.0.2.1 — Mandy (cs_mandy) Yanina Cagirma & Karaktere Donusum Motoru
// - cs_mandy 64-bit model key: 0x95460BFDB3907738 (Joaat32: 0xD7C0CDFF)
// - Oyuncu sekmesi: Mandy'yi yanina cagir / getir / gonder (arkadas/takipci NPC)
// - Gorunum sekmesi: CHANGE_PLAYER_PED (0x0AB768C90340657C) ile Mandy'ye donus (Acik/Kapali)
//   + Orijinal hikaye karakterine (Onceki / Lucia / Jason) aninda guvenli geri donus
// - Dovus stili, attribute ranklari, silahlar, arac koltugu, saglik & grup korumali
// ============================================================================
#include <cstdint>
#include <cmath>
#include <algorithm>
#include <vector>

#include "main.h"
#include "natives.h"
#include "gta6_style.h"

namespace sado_mandy
{
    static constexpr uint64_t kModelKeyLucia          = 0x6B13B6B43F959856ull; // player_story000_00
    static constexpr uint64_t kModelKeyJason          = 0xFBF1DAE41545B75Dull; // player_story000_01
    static constexpr uint64_t kModelKeyMandy          = 0x95460BFDB3907738ull; // cs_mandy (Joaat32 0xD7C0CDFF)
    static constexpr uint32_t kPersCharLucia          = 0xD058819Fu;           // joaat("player_lucia")
    static constexpr uint32_t kPersCharJason          = 0x072B3FF4u;           // joaat("player_jason")
    static constexpr uint32_t kPlayerHealthConfig     = 0xBACA8EF9u;           // joaat("health_sp_player")
    static constexpr uint64_t kNativeChangePlayerPed  = 0x0AB768C90340657Cull; // (int player, Ped, BOOL fresh, BOOL, BOOL)
    static constexpr uint64_t kNativeGetEntityModel64 = 0x6DEF2C9A2589560Cull;
    static constexpr uint64_t kNativeReadyForSwitch   = 0xF0B27CA72A24F4D1ull; // istege bagli kontrol

    static constexpr int kFightBlockFlags[4] = { 25, 131, 197, 724 }; // DisableMelee, DisableGrapple, BlockWepSwitch, DisableLockon
    static constexpr int kAttrRanks[16] = { 0, 1, 2, 3, 19, 20, 24, 25, 26, 27, 29, 30, 31, 32, 33, 35 };

    inline bool PedExists(const Ped& p)
    {
        return p.valid() && ENTITY::DOES_ENTITY_EXIST(p) != FALSE;
    }

    inline bool PedDead(const Ped& p)
    {
        return !PedExists(p) || ENTITY::IS_ENTITY_DEAD(p) != FALSE;
    }

    inline uint64_t GetModel64(const Ped& p)
    {
        if (!PedExists(p)) return 0ull;
        return vh::invoke<uint64_t>(kNativeGetEntityModel64, p);
    }

    inline bool IsMandyModel(const Ped& p)
    {
        return GetModel64(p) == kModelKeyMandy;
    }

    inline int GetSeatOfPed(const Ped& p, const Vehicle& veh)
    {
        if (!veh.valid() || ENTITY::DOES_ENTITY_EXIST(veh) == FALSE) return -2;
        int maxPass = VEHICLE::GET_VEHICLE_MAX_NUMBER_OF_PASSENGERS(veh);
        if (maxPass < 0) maxPass = 0;
        if (maxPass > 12) maxPass = 12;
        for (int s = -1; s < maxPass; ++s)
        {
            Ped occ = VEHICLE::GET_PED_IN_VEHICLE_SEAT(veh, s);
            if (occ == p) return s;
        }
        return -2;
    }

    inline int FindFreePassengerSeat(const Vehicle& veh, uint32_t reservedMask = 0u)
    {
        if (!veh.valid() || ENTITY::DOES_ENTITY_EXIST(veh) == FALSE) return -2;
        int maxPass = VEHICLE::GET_VEHICLE_MAX_NUMBER_OF_PASSENGERS(veh);
        if (maxPass <= 0) return -2;
        if (maxPass > 12) maxPass = 12;
        for (int s = 0; s < maxPass; ++s)
        {
            if ((reservedMask & (1u << s)) != 0u) continue;
            if (VEHICLE::IS_VEHICLE_SEAT_FREE(veh, s) != FALSE)
                return s;
        }
        return -2;
    }

    inline void SetHiddenPed(const Ped& p, bool hideIt)
    {
        if (!PedExists(p)) return;
        ENTITY::SET_ENTITY_VISIBLE(p, hideIt ? FALSE : TRUE);
        ENTITY::SET_ENTITY_COLLISION(p, hideIt ? FALSE : TRUE, hideIt ? FALSE : TRUE, FALSE);
        ENTITY::FREEZE_ENTITY_POSITION(p, hideIt ? TRUE : FALSE);
        ENTITY::SET_ENTITY_INVINCIBLE(p, hideIt ? TRUE : FALSE);
    }

    inline void DeletePedSafe(Ped p)
    {
        if (!PedExists(p)) return;
        ENTITY::SET_ENTITY_AS_MISSION_ENTITY(p, TRUE, TRUE);
        Entity ref = p;
        ENTITY::DELETE_ENTITY(reinterpret_cast<Any>(&ref));
    }

    inline uint32_t DetectStoryCharHash(const Ped& p)
    {
        if (!PedExists(p)) return 0u;
        uint64_t m64 = GetModel64(p);
        if (m64 == kModelKeyLucia) return kPersCharLucia;
        if (m64 == kModelKeyJason) return kPersCharJason;

        for (uint32_t h : { kPersCharLucia, kPersCharJason })
        {
            Entity pc = PERSCHAR::_CREATE_PERSISTENT_CHARACTER(h);
            if (pc.valid() && PERSCHAR::_IS_PERSISTENT_CHARACTER_VALID(pc) != FALSE)
            {
                Ped pp = PERSCHAR::_GET_PERSCHAR_PED_INDEX(pc);
                if (pp == p) return h;
            }
        }
        uint32_t activeCh = static_cast<uint32_t>(PLAYER::VI_GET_PLAYER_CHARACTER_HASH(0));
        if (activeCh == kPersCharLucia || activeCh == kPersCharJason)
            return activeCh;
        return 0u;
    }

    inline Ped ResolveStoryPedFiber(uint32_t persHash)
    {
        if (persHash == 0u) return Ped{};
        Entity pc = PERSCHAR::_CREATE_PERSISTENT_CHARACTER(persHash);
        if (!pc.valid() || PERSCHAR::_IS_PERSISTENT_CHARACTER_VALID(pc) == FALSE)
            return Ped{};
        Ped ped = PERSCHAR::_GET_PERSCHAR_PED_INDEX(pc);
        if (PedExists(ped)) return ped;
        PERSCHAR::_FORCE_SPAWN_PERSCHAR(pc);
        for (int i = 0; i < 60; ++i)
        {
            ped = PERSCHAR::_GET_PERSCHAR_PED_INDEX(pc);
            if (PedExists(ped)) return ped;
            WAIT(50);
        }
        return Ped{};
    }

    struct FighterSnapshot
    {
        bool valid = false;
        uint32_t group = 0u;
        uint32_t homeGroup = 0u;
        uint32_t personality = 0u;
        uint32_t brawlStyle = 0u;
        int maxHealth = 0;
        int health = 0;
        int ranks[16] = {};
        uint32_t curWeapon = 0u;
        std::vector<uint32_t> carriedWeapons;
    };

    inline FighterSnapshot CaptureFighterSnapshot(const Ped& p, const uint32_t* knownWeapons, size_t knownWeaponCount)
    {
        FighterSnapshot s{};
        if (!PedExists(p)) return s;
        s.valid = true;
        s.group = PED::GET_PED_RELATIONSHIP_GROUP_HASH(p);
        s.homeGroup = PED::GET_PED_RELATIONSHIP_GROUP_DEFAULT_HASH(p);
        s.personality = PED::_GET_PED_INTERACTION_PERSONALITY(p);
        s.brawlStyle = PED::_GET_PED_BRAWLING_STYLE(p);
        s.maxHealth = ENTITY::GET_ENTITY_MAX_HEALTH(p, FALSE);
        s.health = ENTITY::GET_ENTITY_HEALTH(p);
        for (int i = 0; i < 16; ++i)
            s.ranks[i] = ATTRIBUTE::GET_ATTRIBUTE_RANK(p, kAttrRanks[i]);

        uint64_t curWCell = 0ull;
        if (WEAPON::GET_CURRENT_PED_WEAPON(p, reinterpret_cast<Any>(&curWCell), 0, FALSE) != FALSE)
        {
            uint32_t curW = static_cast<uint32_t>(curWCell & 0xFFFFFFFFull);
            if (curW != 0u) s.curWeapon = curW;
        }

        if (knownWeapons && knownWeaponCount > 0)
        {
            for (size_t i = 0; i < knownWeaponCount; ++i)
            {
                uint32_t wh = knownWeapons[i];
                if (wh != 0u && WEAPON::HAS_PED_GOT_WEAPON(p, wh, 0, FALSE) != FALSE)
                    s.carriedWeapons.push_back(wh);
            }
        }
        if (s.curWeapon != 0u &&
            std::find(s.carriedWeapons.begin(), s.carriedWeapons.end(), s.curWeapon) == s.carriedWeapons.end())
        {
            uint32_t unarmed = WEAPON::_GET_DEFAULT_UNARMED_WEAPON_HASH(p);
            if (s.curWeapon != unarmed)
                s.carriedWeapons.push_back(s.curWeapon);
        }
        return s;
    }

    inline uint32_t FindNearbyNpcInteractionPersonality(const Ped& ignoreA, const Ped& ignoreB)
    {
        Entity pool[64] = {};
        int n = worldGetAll(VH_WORLD_PEDS, pool, 64);
        for (int i = 0; i < n; ++i)
        {
            const Entity& e = pool[i];
            if (!PedExists(e) || e == ignoreA || e == ignoreB) continue;
            if (PED::IS_PED_A_PLAYER(e) != FALSE || PED::IS_PED_HUMAN(e) == FALSE) continue;
            uint32_t pers = PED::_GET_PED_INTERACTION_PERSONALITY(e);
            if (pers != 0u) return pers;
        }
        return 0u;
    }

    inline void EnableSocialInteraction(const Ped& p, bool isCompanion, const Ped& me)
    {
        if (!PedExists(p)) return;
        PED::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(p, FALSE);
        PED::SET_PED_CAN_PLAY_AMBIENT_ANIMS(p, TRUE);
        AUDIO::STOP_PED_SPEAKING(p, FALSE);
        AUDIO::SET_IS_SCRIPTED_SPEECH_DISABLED(p, FALSE);
        PED::_SET_PED_VOICE_VOLUME(p, 1.0f);
        if (isCompanion)
        {
            PED::_SET_PLAYER_GREET_DISABLED_FOR_PED(p, 0, 0);
            if (PED::_GET_PED_INTERACTION_PERSONALITY(p) == 0u)
            {
                uint32_t pers = FindNearbyNpcInteractionPersonality(me, p);
                if (pers != 0u)
                    PED::_SET_PED_INTERACTION_PERSONALITY(p, pers);
            }
        }
    }

    inline void ApplyFighterSnapshotFiber(const Ped& np, const FighterSnapshot& s)
    {
        if (!s.valid || !PedExists(np)) return;
        if (s.group != 0u) PED::SET_PED_RELATIONSHIP_GROUP_HASH(np, s.group);
        if (s.homeGroup != 0u) PED::SET_PED_RELATIONSHIP_GROUP_DEFAULT_HASH(np, s.homeGroup);
        if (s.personality != 0u) PED::_SET_PED_INTERACTION_PERSONALITY(np, s.personality);
        if (s.brawlStyle != 0u) PED::_SET_PED_BRAWLING_STYLE(np, s.brawlStyle);
        PED::_SET_PED_HEALTH_CONFIG(np, kPlayerHealthConfig);
        EnableSocialInteraction(np, false, np);

        for (int i = 0; i < 16; ++i)
        {
            if (s.ranks[i] > 0)
                ATTRIBUTE::SET_ATTRIBUTE_BASE_RANK(np, kAttrRanks[i], s.ranks[i]);
        }
        for (int i = 0; i < 4; ++i)
        {
            if (PED::GET_PED_CONFIG_FLAG(np, kFightBlockFlags[i]) != FALSE)
                PED::SET_PED_CONFIG_FLAG(np, kFightBlockFlags[i], FALSE);
        }

        int curMax = ENTITY::GET_ENTITY_MAX_HEALTH(np, FALSE);
        int targetMax = (s.maxHealth > curMax) ? s.maxHealth : (curMax > 200 ? curMax : 200);
        ENTITY::SET_ENTITY_MAX_HEALTH(np, targetMax);
        int targetHp = (s.health > 0) ? std::min(std::max(s.health, ENTITY::GET_ENTITY_HEALTH(np)), targetMax) : targetMax;
        ENTITY::SET_ENTITY_HEALTH(np, targetHp, Entity{}, FALSE, FALSE);

        for (uint32_t wh : s.carriedWeapons)
        {
            if (wh != 0u)
                giveWeapon(np, wh);
        }
        uint32_t unarmed = WEAPON::_GET_DEFAULT_UNARMED_WEAPON_HASH(np);
        if (s.curWeapon != 0u && s.curWeapon != unarmed && WEAPON::HAS_PED_GOT_WEAPON(np, s.curWeapon, 0, FALSE) != FALSE)
            WEAPON::SET_CURRENT_PED_WEAPON(np, s.curWeapon, TRUE, 0, FALSE, FALSE, 0);
        else if (unarmed != 0u)
            WEAPON::SET_CURRENT_PED_WEAPON(np, unarmed, TRUE, 0, FALSE, FALSE, 0);
    }

    class Engine
    {
    public:
        Ped companionPed{};
        bool companionInCombat = false;
        double lastCompanionFollow = 0.0;
        double lastCompanionVehOrder = 0.0;
        double companionVehWaitStart = 0.0;
        Vehicle lastTargetVeh{};

        Ped hiddenOriginalPed{};
        uint32_t hiddenOriginalChar = 0u; // kPersCharLucia veya kPersCharJason
        double keepVisibleUntil = 0.0;
        double lastHiddenSync = 0.0;

        bool IsCompanionAlive() const
        {
            return PedExists(companionPed) && !PedDead(companionPed);
        }

        bool IsCompanionPed(const Entity& e) const
        {
            return e.valid() && companionPed.valid() && e == companionPed;
        }

        bool IsHiddenOriginalPed(const Entity& e) const
        {
            return e.valid() && hiddenOriginalPed.valid() && e == hiddenOriginalPed;
        }

        bool IsPlayingAsMandy(const Ped& me) const
        {
            return PedExists(me) && IsMandyModel(me);
        }

        // ---- OYUNCU SEKMESI: MANDY'YI YANINA CAGIR / GETIR / GONDER ----
        // Donus: 1 = yeni cagrildi, 2 = zaten vardi yanina getirildi, 0 = hata
        int SpawnOrSummonCompanionFiber(const Ped& me, uint64_t gameBase, size_t gameSize)
        {
            if (!PedExists(me) || PedDead(me)) return 0;

            Vector3 myPos = ENTITY::GET_ENTITY_COORDS(me, TRUE);
            float heading = ENTITY::GET_ENTITY_HEADING(me);
            float rad = heading * 0.01745329252f;
            float fwdX = -std::sin(rad), fwdY = std::cos(rad);
            float rightX = std::cos(rad), rightY = std::sin(rad);

            // Oyuncunun 2.0m onune / hafif sagina, oyuncuya donuk yerlestir
            Vector3 sp{
                myPos.x + fwdX * 2.0f + rightX * 0.6f,
                myPos.y + fwdY * 2.0f + rightY * 0.6f,
                myPos.z + 0.10f,
                0.0f
            };
            float faceHeading = std::fmod(heading + 180.0f, 360.0f);

            if (IsCompanionAlive())
            {
                TASK::CLEAR_PED_TASKS_IMMEDIATELY(companionPed, FALSE, FALSE);
                Vehicle myVeh = PED::GET_VEHICLE_PED_IS_USING(me, FALSE);
                int freeSeat = (myVeh.valid() && ENTITY::DOES_ENTITY_EXIST(myVeh) != FALSE) ? FindFreePassengerSeat(myVeh) : -2;
                if (freeSeat >= 0)
                {
                    PED::SET_PED_INTO_VEHICLE(companionPed, myVeh, freeSeat);
                }
                else
                {
                    ENTITY::SET_ENTITY_COORDS_NO_OFFSET(companionPed, sp, FALSE, FALSE, FALSE, -1.0f);
                    ENTITY::SET_ENTITY_HEADING(companionPed, faceHeading);
                }
                ENTITY::SET_ENTITY_VISIBLE(companionPed, TRUE);
                lastCompanionFollow = 0.0;
                lastCompanionVehOrder = 0.0;
                companionVehWaitStart = 0.0;
                return 2;
            }

            if (PedExists(companionPed))
                DeletePedSafe(companionPed);
            companionPed = Ped{};

            Ped spawned{};
            BOOL ok = spawnPed(kModelKeyMandy, sp, faceHeading, &spawned);
            if (!ok || !PedExists(spawned))
                return 0;

            if (gameBase && gameSize)
                sado_style::EnsureSpawnedPedOutfitSeh(gameBase, gameSize, spawned);
            WAIT(120);
            if (!PedExists(spawned))
                return 0;

            ENTITY::SET_ENTITY_VISIBLE(spawned, TRUE);
            ENTITY::SET_ENTITY_AS_MISSION_ENTITY(spawned, TRUE, TRUE);
            ENTITY::SET_ENTITY_HEADING(spawned, faceHeading);

            // Dogal NPC iliski grubunu koru ki GREET / TAUNT / LOCAL iletisimi calissin;
            // sadece takip icin gruba al ve kacmasini engelle.
            Entity grp = PED::GET_PED_GROUP_INDEX(me);
            if (grp.valid())
            {
                PED::SET_PED_AS_GROUP_MEMBER(spawned, grp);
                PED::SET_PED_CAN_TELEPORT_TO_GROUP_LEADER(spawned, grp, TRUE);
            }

            PED::SET_PED_MAX_HEALTH(spawned, 500);
            ENTITY::SET_ENTITY_HEALTH(spawned, 500, Entity{}, FALSE, FALSE);
            PED::SET_PED_FLEE_ATTRIBUTES(spawned, 0, FALSE);
            PED::SET_PED_KEEP_TASK(spawned, FALSE);
            for (int fi = 0; fi < 4; ++fi)
            {
                if (PED::GET_PED_CONFIG_FLAG(spawned, kFightBlockFlags[fi]) != FALSE)
                    PED::SET_PED_CONFIG_FLAG(spawned, kFightBlockFlags[fi], FALSE);
            }
            EnableSocialInteraction(spawned, true, me);

            // Eger oyuncu cagirirken zaten aractaysa dogrudan yan koltuga oturt
            Vehicle myVeh = PED::GET_VEHICLE_PED_IS_USING(me, FALSE);
            int freeSeat = (myVeh.valid() && ENTITY::DOES_ENTITY_EXIST(myVeh) != FALSE) ? FindFreePassengerSeat(myVeh) : -2;
            if (freeSeat >= 0)
                PED::SET_PED_INTO_VEHICLE(spawned, myVeh, freeSeat);

            companionPed = spawned;
            lastCompanionFollow = 0.0;
            lastCompanionVehOrder = 0.0;
            companionVehWaitStart = 0.0;
            lastTargetVeh = Vehicle{};
            return 1;
        }

        bool DismissCompanion()
        {
            bool had = PedExists(companionPed);
            if (had)
            {
                if (PED::IS_PED_IN_GROUP(companionPed, TRUE) != FALSE)
                    PED::REMOVE_PED_FROM_GROUP(companionPed);
                DeletePedSafe(companionPed);
            }
            companionPed = Ped{};
            return had;
        }

        // ---- GORUNUM SEKMESI: KARAKTERI MANDY'YE DONUSTUR (ACIK) ----
        bool TransformToMandyFiber(int playerIdx, uint64_t gameBase, size_t gameSize,
                                   const uint32_t* knownWeapons, size_t knownWeaponCount,
                                   double now)
        {
            Ped cur = PLAYER::PLAYER_PED_ID();
            if (!PedExists(cur) || PedDead(cur)) return false;
            if (IsMandyModel(cur)) return true;

            Vector3 pos = ENTITY::GET_ENTITY_COORDS(cur, TRUE);
            float hdg = ENTITY::GET_ENTITY_HEADING(cur);
            Vehicle veh = PED::GET_VEHICLE_PED_IS_USING(cur, FALSE);
            int seat = GetSeatOfPed(cur, veh);
            FighterSnapshot snap = CaptureFighterSnapshot(cur, knownWeapons, knownWeaponCount);

            Ped np{};
            Vector3 above{ pos.x, pos.y, pos.z + 0.5f, 0.0f };
            if (!spawnPed(kModelKeyMandy, above, hdg, &np) || !PedExists(np))
                return false;

            if (gameBase && gameSize)
                sado_style::EnsureSpawnedPedOutfitSeh(gameBase, gameSize, np);
            WAIT(120);
            if (!PedExists(np))
                return false;

            ENTITY::SET_ENTITY_VISIBLE(np, TRUE);
            ENTITY::SET_ENTITY_AS_MISSION_ENTITY(np, TRUE, TRUE);

            // Orijinal hikaye karakterini hatirla (silmeden gizlenecek)
            uint32_t curStoryCh = DetectStoryCharHash(cur);
            if (!PedExists(hiddenOriginalPed))
            {
                hiddenOriginalPed = cur;
                hiddenOriginalChar = (curStoryCh != 0u) ? curStoryCh : kPersCharLucia;
            }

            vh::invoke<uint64_t>(kNativeChangePlayerPed, playerIdx, np, TRUE, FALSE, FALSE);
            bool moved = false;
            for (int i = 0; i < 40; ++i)
            {
                if (PLAYER::PLAYER_PED_ID() == np) { moved = true; break; }
                WAIT(25);
            }
            if (!moved)
            {
                DeletePedSafe(np);
                if (hiddenOriginalPed == cur)
                {
                    hiddenOriginalPed = Ped{};
                    hiddenOriginalChar = 0u;
                }
                return false;
            }

            // Eski hikaye karakterini guvenle gizle (silme!)
            if (cur == hiddenOriginalPed)
                SetHiddenPed(cur, true);
            else
                DeletePedSafe(cur);

            // Mandy'yi tam eski konuma / koltuga yerlestir
            ENTITY::SET_ENTITY_VISIBLE(np, TRUE);
            ENTITY::SET_ENTITY_COLLISION(np, TRUE, TRUE, FALSE);
            ENTITY::FREEZE_ENTITY_POSITION(np, FALSE);
            if (veh.valid() && ENTITY::DOES_ENTITY_EXIST(veh) != FALSE && seat >= -1)
            {
                PED::SET_PED_INTO_VEHICLE(np, veh, seat);
            }
            else
            {
                ENTITY::SET_ENTITY_COORDS_NO_OFFSET(np, pos, FALSE, FALSE, FALSE, -1.0f);
                ENTITY::SET_ENTITY_HEADING(np, hdg);
            }

            ApplyFighterSnapshotFiber(np, snap);
            ENTITY::SET_ENTITY_VISIBLE(np, TRUE);
            keepVisibleUntil = now + 2.5;
            lastHiddenSync = now;
            return true;
        }

        // ---- GORUNUM SEKMESI: LUCIA / JASON / ONCEKI KARAKTERE DONUS ----
        // targetCharMode: 0 = Onceki (hatirlanan), 1 = Lucia, 2 = Jason
        bool RestoreOrSwitchStoryCharFiber(int playerIdx, int targetCharMode, double now)
        {
            Ped cur = PLAYER::PLAYER_PED_ID();
            if (!PedExists(cur)) return false;

            uint32_t wantChar = 0u;
            if (targetCharMode == 1)      wantChar = kPersCharLucia;
            else if (targetCharMode == 2) wantChar = kPersCharJason;
            else                          wantChar = (hiddenOriginalChar != 0u) ? hiddenOriginalChar : kPersCharLucia;

            // Zaten istenen hikaye karakterindeysek islem tamam
            if (!IsMandyModel(cur) && DetectStoryCharHash(cur) == wantChar)
                return true;

            Vector3 pos = ENTITY::GET_ENTITY_COORDS(cur, TRUE);
            float hdg = ENTITY::GET_ENTITY_HEADING(cur);
            Vehicle veh = PED::GET_VEHICLE_PED_IS_USING(cur, FALSE);
            int seat = GetSeatOfPed(cur, veh);
            bool curIsMandy = IsMandyModel(cur);

            // 1. Eger gizledigimiz orijinal ped zaten hedef karakterse direkt ona don!
            Ped target{};
            bool usedHidden = false;
            if (PedExists(hiddenOriginalPed) &&
                (hiddenOriginalChar == wantChar || targetCharMode == 0))
            {
                target = hiddenOriginalPed;
                usedHidden = true;
            }
            else
            {
                // Hedef hikaye karakterini PERSCHAR kaydindan bul veya spawn et
                target = ResolveStoryPedFiber(wantChar);
            }

            if (!PedExists(target))
            {
                // Son care: eger elimizde gizli orijinal ped varsa en azindan ona don
                if (PedExists(hiddenOriginalPed))
                {
                    target = hiddenOriginalPed;
                    usedHidden = true;
                }
                else
                {
                    return false;
                }
            }

            if (target == cur)
            {
                hiddenOriginalPed = Ped{};
                hiddenOriginalChar = 0u;
                return true;
            }

            // Hedef pedi hazirla ve yakina yerlestir
            SetHiddenPed(target, false);
            TASK::CLEAR_PED_TASKS_IMMEDIATELY(target, FALSE, FALSE);
            if (!usedHidden)
            {
                float rad = hdg * 0.01745329252f;
                Vector3 beside{
                    pos.x + std::cos(rad) * 1.4f,
                    pos.y + std::sin(rad) * 1.4f,
                    pos.z + 0.1f,
                    0.0f
                };
                ENTITY::SET_ENTITY_COORDS_NO_OFFSET(target, beside, FALSE, FALSE, FALSE, -1.0f);
                ENTITY::SET_ENTITY_HEADING(target, hdg);
                WAIT(250);
                for (int i = 0; i < 30 && PED::IS_PED_READY_TO_RENDER(target) == FALSE; ++i)
                    WAIT(50);
            }
            else
            {
                ENTITY::SET_ENTITY_COORDS_NO_OFFSET(target, pos, FALSE, FALSE, FALSE, -1.0f);
                ENTITY::SET_ENTITY_HEADING(target, hdg);
            }

            BOOL freshFlag = usedHidden ? TRUE : FALSE;
            vh::invoke<uint64_t>(kNativeChangePlayerPed, playerIdx, target, freshFlag, FALSE, FALSE);
            bool moved = false;
            for (int i = 0; i < 40; ++i)
            {
                if (PLAYER::PLAYER_PED_ID() == target) { moved = true; break; }
                WAIT(25);
            }
            if (!moved && !freshFlag)
            {
                vh::invoke<uint64_t>(kNativeChangePlayerPed, playerIdx, target, TRUE, FALSE, FALSE);
                for (int i = 0; i < 40; ++i)
                {
                    if (PLAYER::PLAYER_PED_ID() == target) { moved = true; break; }
                    WAIT(25);
                }
            }
            if (!moved)
            {
                if (usedHidden) SetHiddenPed(target, true);
                return false;
            }

            // Eski Mandy oyuncu pedini sil; eski hikaye karakteri degildiyse birak
            if (curIsMandy)
            {
                DeletePedSafe(cur);
            }
            // Eger baska bir hikaye karakterine gectiysek ve eski gizli hikaye pedi kaldiysa onu da normal hale getir
            if (PedExists(hiddenOriginalPed) && hiddenOriginalPed != target)
            {
                SetHiddenPed(hiddenOriginalPed, false);
            }
            hiddenOriginalPed = Ped{};
            hiddenOriginalChar = 0u;

            // Hedef hikaye karakterini tam konum/koltuga oturt
            ENTITY::SET_ENTITY_VISIBLE(target, TRUE);
            ENTITY::SET_ENTITY_COLLISION(target, TRUE, TRUE, FALSE);
            ENTITY::FREEZE_ENTITY_POSITION(target, FALSE);
            ENTITY::SET_ENTITY_INVINCIBLE(target, FALSE);
            if (veh.valid() && ENTITY::DOES_ENTITY_EXIST(veh) != FALSE && seat >= -1)
            {
                PED::SET_PED_INTO_VEHICLE(target, veh, seat);
            }
            else
            {
                ENTITY::SET_ENTITY_COORDS_NO_OFFSET(target, pos, FALSE, FALSE, FALSE, -1.0f);
                ENTITY::SET_ENTITY_HEADING(target, hdg);
            }
            keepVisibleUntil = now + 2.0;
            return true;
        }

        // Her karede hafif bakim (gizli hikaye karakterini yakinda tut + Mandy takipci bakimi)
        void Tick(const Ped& me, double now)
        {
            if (!PedExists(me)) return;

            if (keepVisibleUntil > now)
            {
                if (ENTITY::IS_ENTITY_VISIBLE(me) == FALSE)
                    ENTITY::SET_ENTITY_VISIBLE(me, TRUE);
            }

            // Mandy'ye donusmusken orijinal hikaye karakterini sessizce yakinda tut ki oyun silmesin
            if (PedExists(hiddenOriginalPed) && hiddenOriginalPed != me && (now - lastHiddenSync) >= 1.2)
            {
                lastHiddenSync = now;
                if (IsMandyModel(me))
                {
                    SetHiddenPed(hiddenOriginalPed, true);
                    Vector3 mp = ENTITY::GET_ENTITY_COORDS(me, TRUE);
                    Vector3 hp = ENTITY::GET_ENTITY_COORDS(hiddenOriginalPed, TRUE);
                    float dx = mp.x - hp.x, dy = mp.y - hp.y, dz = mp.z - hp.z;
                    if (dx * dx + dy * dy + dz * dz > 225.0f) // >15m
                    {
                        Vector3 followPos{ mp.x, mp.y, mp.z - 6.0f, 0.0f };
                        ENTITY::SET_ENTITY_COORDS_NO_OFFSET(hiddenOriginalPed, followPos, FALSE, FALSE, FALSE, -1.0f);
                    }
                }
                else
                {
                    // Oyun kendisi hikaye karakterine donduyse temizle
                    SetHiddenPed(hiddenOriginalPed, false);
                    hiddenOriginalPed = Ped{};
                    hiddenOriginalChar = 0u;
                }
            }

            // Yanina cagirilan Mandy arkadasinin takip & araca binme/inme bakimi
            if (companionPed.valid())
            {
                if (!PedExists(companionPed) || PedDead(companionPed))
                {
                    companionPed = Ped{};
                    lastTargetVeh = Vehicle{};
                    companionVehWaitStart = 0.0;
                }
                else if ((now - lastCompanionFollow) >= 0.8)
                {
                    // Iletisimi (GREET / TAUNT) sadece catisma disinda acik tut;
                    // catisma sirasinda FALSE yapmak Mandy'nin polis sireni/atesinde kacmasina yol acar!
                    if (!companionInCombat)
                        PED::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(companionPed, FALSE);

                    Vehicle myVeh = PED::GET_VEHICLE_PED_IS_USING(me, FALSE);
                    bool meInVeh = (myVeh.valid() && ENTITY::DOES_ENTITY_EXIST(myVeh) != FALSE &&
                                    PED::IS_PED_IN_ANY_VEHICLE(me, FALSE, FALSE, FALSE) != FALSE);
                    Vehicle herVeh = PED::GET_VEHICLE_PED_IS_USING(companionPed, FALSE);
                    bool herInVeh = (herVeh.valid() && ENTITY::DOES_ENTITY_EXIST(herVeh) != FALSE &&
                                     PED::IS_PED_IN_ANY_VEHICLE(companionPed, FALSE, FALSE, FALSE) != FALSE);

                    if (meInVeh)
                    {
                        bool inSameVeh = (PED::IS_PED_IN_VEHICLE(companionPed, myVeh, FALSE, FALSE, FALSE) != FALSE);
                        if (inSameVeh)
                        {
                            companionVehWaitStart = 0.0;
                            lastTargetVeh = myVeh;
                            lastCompanionFollow = now;
                        }
                        else
                        {
                            int freeSeat = FindFreePassengerSeat(myVeh);
                            if (freeSeat >= 0)
                            {
                                if (lastTargetVeh != myVeh)
                                {
                                    lastTargetVeh = myVeh;
                                    companionVehWaitStart = now;
                                    lastCompanionVehOrder = 0.0;
                                }
                                else if (companionVehWaitStart <= 0.0)
                                {
                                    companionVehWaitStart = now;
                                }

                                Vector3 vp = ENTITY::GET_ENTITY_COORDS(myVeh, TRUE);
                                Vector3 cp = ENTITY::GET_ENTITY_COORDS(companionPed, TRUE);
                                float dx = vp.x - cp.x, dy = vp.y - cp.y, dz = vp.z - cp.z;
                                float distSq = dx * dx + dy * dy + dz * dz;
                                float vehSpeed = ENTITY::GET_ENTITY_SPEED(myVeh);

                                // Uzaklastiysa, arac hizlandiysa veya 9 sn icinde binemediyse direkt yan koltuga oturt
                                bool shouldWarp = (distSq > 784.0f) ||
                                                  (vehSpeed > 6.5f && distSq > 49.0f) ||
                                                  ((now - companionVehWaitStart) >= 9.0);
                                if (shouldWarp)
                                {
                                    TASK::CLEAR_PED_TASKS_IMMEDIATELY(companionPed, FALSE, FALSE);
                                    PED::SET_PED_INTO_VEHICLE(companionPed, myVeh, freeSeat);
                                    companionVehWaitStart = 0.0;
                                    lastCompanionVehOrder = now;
                                }
                                else if ((now - lastCompanionVehOrder) >= 3.2)
                                {
                                    // Yakin mesafede normal kosup on yolcu koltuguna binsin
                                    if (herInVeh && herVeh != myVeh)
                                        TASK::TASK_LEAVE_VEHICLE(companionPed, herVeh, 0, Entity{}, 0, 0);
                                    else
                                        TASK::TASK_ENTER_VEHICLE(companionPed, myVeh, 10000, freeSeat, 2.0f, 1);
                                    lastCompanionVehOrder = now;
                                }
                            }
                            lastCompanionFollow = now;
                        }
                    }
                    else
                    {
                        lastTargetVeh = Vehicle{};
                        companionVehWaitStart = 0.0;

                        if (herInVeh)
                        {
                            // Oyuncu aractan indi -> Mandy de aractan insin
                            if ((now - lastCompanionVehOrder) >= 2.2)
                            {
                                TASK::TASK_LEAVE_VEHICLE(companionPed, herVeh, 0, Entity{}, 0, 0);
                                lastCompanionVehOrder = now;
                            }
                            lastCompanionFollow = now;
                        }
                        else if (!companionInCombat)
                        {
                            Entity interactTarget{};
                            bool interactingWithHer = (PLAYER::GET_PLAYER_INTERACTION_TARGET_ENTITY(0, reinterpret_cast<Any>(&interactTarget), FALSE, FALSE) != FALSE && interactTarget == companionPed);
                            if (!interactingWithHer)
                            {
                                Vector3 mp = ENTITY::GET_ENTITY_COORDS(me, TRUE);
                                Vector3 cp = ENTITY::GET_ENTITY_COORDS(companionPed, TRUE);
                                float dx = mp.x - cp.x, dy = mp.y - cp.y, dz = mp.z - cp.z;
                                float distSq = dx * dx + dy * dy + dz * dz;
                                if (distSq > 2304.0f) // >48m -> yanina isinla
                                {
                                    float hdg = ENTITY::GET_ENTITY_HEADING(me);
                                    float rad = hdg * 0.01745329252f;
                                    Vector3 tp{
                                        mp.x + std::sin(rad) * 2.2f + std::cos(rad) * 1.2f,
                                        mp.y - std::cos(rad) * 2.2f + std::sin(rad) * 1.2f,
                                        mp.z + 0.10f,
                                        0.0f
                                    };
                                    ENTITY::SET_ENTITY_COORDS_NO_OFFSET(companionPed, tp, FALSE, FALSE, FALSE, -1.0f);
                                    lastCompanionFollow = now;
                                }
                                else if (distSq > 49.0f && (now - lastCompanionFollow) >= 1.5) // >7m -> takip et
                                {
                                    TASK::TASK_FOLLOW_TO_OFFSET_OF_ENTITY(
                                        companionPed, me, Vector3{ 1.4f, -1.5f, 0.0f, 0.0f },
                                        2.4f, -1, 2.0f, TRUE, TRUE, FALSE, FALSE, FALSE);
                                    lastCompanionFollow = now;
                                }
                            }
                        }
                    }
                }
            }
        }

        void Shutdown(int playerIdx)
        {
            DismissCompanion();
            Ped cur = PLAYER::PLAYER_PED_ID();
            if (PedExists(cur) && IsMandyModel(cur) && PedExists(hiddenOriginalPed))
            {
                Vector3 pos = ENTITY::GET_ENTITY_COORDS(cur, TRUE);
                float hdg = ENTITY::GET_ENTITY_HEADING(cur);
                SetHiddenPed(hiddenOriginalPed, false);
                ENTITY::SET_ENTITY_COORDS_NO_OFFSET(hiddenOriginalPed, pos, FALSE, FALSE, FALSE, -1.0f);
                ENTITY::SET_ENTITY_HEADING(hiddenOriginalPed, hdg);
                vh::invoke<uint64_t>(kNativeChangePlayerPed, playerIdx, hiddenOriginalPed, TRUE, FALSE, FALSE);
                DeletePedSafe(cur);
            }
            hiddenOriginalPed = Ped{};
            hiddenOriginalChar = 0u;
        }
    };
} // namespace sado_mandy
