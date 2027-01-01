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
#include <cstdio>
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

    inline void EnableSocialInteraction(const Ped& p, bool isCompanion, const Ped& /*me*/, uint32_t preferredPersonality = 0u)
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
            if (preferredPersonality != 0u)
                PED::_SET_PED_INTERACTION_PERSONALITY(p, preferredPersonality);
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

    inline uint32_t JoaatMandy(const char* s)
    {
        uint32_t h = 0u;
        for (; s && *s; ++s)
        {
            char c = *s;
            if (c >= 'A' && c <= 'Z') c = static_cast<char>(c + ('a' - 'A'));
            h += static_cast<uint8_t>(c);
            h += (h << 10);
            h ^= (h >> 6);
        }
        h += (h << 3);
        h ^= (h >> 11);
        h += (h << 15);
        return h;
    }

    class Engine
    {
    public:
        enum AutoMood { MOOD_NONE = 0, MOOD_FOLLOW, MOOD_SWIM, MOOD_SIT_BENCH, MOOD_IDLE_FACE, MOOD_IDLE_PHONE, MOOD_IDLE_HANGOUT, MOOD_INTERACT };

        Ped companionPed{};
        bool companionInCombat = false;
        bool companionConvoyMode = false;
        bool companionCalmBlock = false; // Oyuncuya kazara saldiri/tepki olmasin diye gecici olay bloklama
        AutoMood autoMood = MOOD_NONE;
        double playerStillSince = 0.0;
        double lastIdleCycle = 0.0;
        int    idleSubPhase = 0;
        double stuckZSince = 0.0;
        float  lastFollowSpeed = 0.0f;
        Vector3 idleAnchor{};
        uint32_t learnedPhoneScenarioHash = 0u;
        uint32_t learnedIdleHashes[8] = {};
        int      learnedIdleCount = 0;
        uint32_t learnedPersonalities[8] = {};
        int      learnedPersCount = 0;
        int      activePersIdx = 0;
        double   lastPersRotate = 0.0;
        bool     wasInteractingWithPlayer = false;
        uint32_t learnedSitScenarioHash = 0u;
        int    phoneProbeIdx = 0;
        uint32_t activePhoneTryHash = 0u;
        double phoneTryTime = 0.0;
        double benchSitStartTime = 0.0;
        int    benchSitStage = 0;
        Entity lastPlayerSeatPt{};
        Entity foundAdjSeatPt{};
        bool   foundObjSeat = false;
        uint64_t lastChairModel64 = 0ull;
        Vector3 foundAdjSeatPos{};
        float  foundAdjSeatHdg = 0.0f;
        double lastCompanionFollow = 0.0;
        bool   learnedHashesDirty = false;

        void RememberIdleScenarioHash(uint32_t h)
        {
            if (h == 0u || h == 0x6C8555B7u) return;
            for (int i = 0; i < learnedIdleCount; ++i)
                if (learnedIdleHashes[i] == h) return;
            if (learnedIdleCount < 8)
            {
                learnedIdleHashes[learnedIdleCount++] = h;
                learnedHashesDirty = true;
            }
        }

        void RememberInteractionPersonality(uint32_t pers)
        {
            if (pers == 0u) return;
            for (int i = 0; i < learnedPersCount; ++i)
                if (learnedPersonalities[i] == pers) return;
            if (learnedPersCount < 8)
            {
                learnedPersonalities[learnedPersCount++] = pers;
                learnedHashesDirty = true;
                // Eger Mandy zaten canliysa ve henuz kisiligi bossa aninda uygula!
                if (IsCompanionAlive() && PED::_GET_PED_INTERACTION_PERSONALITY(companionPed) == 0u)
                {
                    PED::_SET_PED_INTERACTION_PERSONALITY(companionPed, pers);
                    PED::_SET_PLAYER_GREET_DISABLED_FOR_PED(companionPed, 0, 0);
                }
            }
        }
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
                uint32_t myRel = PED::GET_PED_RELATIONSHIP_GROUP_HASH(me);
                if (myRel != 0u)
                    ENTITY::SET_ENTITY_CAN_BE_DAMAGED_BY_RELATIONSHIP_GROUP(companionPed, FALSE, myRel);
                Entity grp = PED::GET_PED_GROUP_INDEX(me);
                if (grp.valid())
                {
                    if (PED::IS_PED_GROUP_MEMBER(companionPed, grp, FALSE) == FALSE)
                        PED::SET_PED_AS_GROUP_MEMBER(companionPed, grp);
                    PED::SET_PED_CAN_TELEPORT_TO_GROUP_LEADER(companionPed, grp, TRUE);
                }
                PED::SET_PED_FLEE_ATTRIBUTES(companionPed, 0, FALSE);
                PED::SET_PED_COMBAT_ATTRIBUTES(companionPed, 0, TRUE);
                PED::SET_PED_COMBAT_ATTRIBUTES(companionPed, 46, TRUE);
                PED::SET_PED_COMBAT_ATTRIBUTES(companionPed, 17, FALSE);
                PED::SET_PED_COMBAT_ATTRIBUTES(companionPed, 58, TRUE);
                for (int fi = 0; fi < 4; ++fi)
                {
                    if (PED::GET_PED_CONFIG_FLAG(companionPed, kFightBlockFlags[fi]) != FALSE)
                        PED::SET_PED_CONFIG_FLAG(companionPed, kFightBlockFlags[fi], FALSE);
                }
                companionInCombat = false;
                autoMood = MOOD_NONE;
                playerStillSince = 0.0;
                lastIdleCycle = 0.0;
                idleSubPhase = 0;
                stuckZSince = 0.0;
                lastFollowSpeed = 0.0f;
                benchSitStartTime = 0.0;
                benchSitStage = 0;
                lastPlayerSeatPt = Entity{};
                foundAdjSeatPt = Entity{};
                foundObjSeat = false;
                activePhoneTryHash = 0u;
                phoneTryTime = 0.0;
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
            uint32_t myRel = PED::GET_PED_RELATIONSHIP_GROUP_HASH(me);
            if (myRel != 0u)
                ENTITY::SET_ENTITY_CAN_BE_DAMAGED_BY_RELATIONSHIP_GROUP(spawned, FALSE, myRel);

            PED::SET_PED_MAX_HEALTH(spawned, 500);
            ENTITY::SET_ENTITY_HEALTH(spawned, 500, Entity{}, FALSE, FALSE);
            PED::SET_PED_FLEE_ATTRIBUTES(spawned, 0, FALSE);
            PED::SET_PED_COMBAT_ATTRIBUTES(spawned, 0, TRUE);
            PED::SET_PED_COMBAT_ATTRIBUTES(spawned, 46, TRUE);
            PED::SET_PED_COMBAT_ATTRIBUTES(spawned, 17, FALSE);
            PED::SET_PED_COMBAT_ATTRIBUTES(spawned, 58, TRUE);
            PED::SET_PED_KEEP_TASK(spawned, FALSE);
            for (int fi = 0; fi < 4; ++fi)
            {
                if (PED::GET_PED_CONFIG_FLAG(spawned, kFightBlockFlags[fi]) != FALSE)
                    PED::SET_PED_CONFIG_FLAG(spawned, kFightBlockFlags[fi], FALSE);
            }
            uint32_t initPers = (learnedPersCount > 0) ? learnedPersonalities[activePersIdx % learnedPersCount] : 0u;
            EnableSocialInteraction(spawned, true, me, initPers);

            // Eger oyuncu cagirirken zaten aractaysa dogrudan yan koltuga oturt
            Vehicle myVeh = PED::GET_VEHICLE_PED_IS_USING(me, FALSE);
            int freeSeat = (myVeh.valid() && ENTITY::DOES_ENTITY_EXIST(myVeh) != FALSE) ? FindFreePassengerSeat(myVeh) : -2;
            if (freeSeat >= 0)
                PED::SET_PED_INTO_VEHICLE(spawned, myVeh, freeSeat);

            companionPed = spawned;
            autoMood = MOOD_NONE;
            playerStillSince = 0.0;
            lastIdleCycle = 0.0;
            idleSubPhase = 0;
            stuckZSince = 0.0;
            lastFollowSpeed = 0.0f;
            benchSitStartTime = 0.0;
            benchSitStage = 0;
            lastPlayerSeatPt = Entity{};
            foundAdjSeatPt = Entity{};
            foundObjSeat = false;
            activePhoneTryHash = 0u;
            phoneTryTime = 0.0;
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

            // Yanina cagirilan Mandy'in otonom yasam, takip, yuzme, arac ve sohbet yapay zekasi
            if (companionPed.valid())
            {
                if (!PedExists(companionPed) || PedDead(companionPed))
                {
                    companionPed = Ped{};
                    lastTargetVeh = Vehicle{};
                    companionVehWaitStart = 0.0;
                    autoMood = MOOD_NONE;
                    playerStillSince = 0.0;
                    stuckZSince = 0.0;
                }
                else if ((now - lastCompanionFollow) >= 0.45)
                {
                    // Bariscil durumlarda dogal cevre/jest animasyonlari ve GREET/TAUNT iletisimi hep acik kalsin
                    // Oyuncu sag tikla Mandy'e odaklandiysa (oturuyor veya telefonda olsa bile!) iletisimi aninda ac!
                    bool focusedByPlayer = !companionInCombat &&
                        ((PLAYER::IS_PLAYER_TARGETTING_ENTITY(0, companionPed, FALSE) != FALSE) ||
                         (PED::GET_IS_PED_RESPONDING_TO_POSITIVE_INTERACTION(companionPed, me) != FALSE));

                    if (!companionInCombat && !companionCalmBlock &&
                        (focusedByPlayer || (autoMood != MOOD_SIT_BENCH && autoMood != MOOD_IDLE_PHONE)))
                    {
                        PED::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(companionPed, FALSE);
                        PED::SET_PED_CAN_PLAY_AMBIENT_ANIMS(companionPed, TRUE);
                        PED::SET_PED_CAN_PLAY_AMBIENT_BASE_ANIMS(companionPed, TRUE);
                        PED::SET_PED_CAN_PLAY_GESTURE_ANIMS(companionPed, TRUE, 0);
                    }

                    // Sohbet cesitliligi: her etkilesim bitiminde (veya 35 sn'de bir konusmuyorken) farkli kadin NPC sohbet kisiligine gec!
                    if (!companionInCombat && learnedPersCount > 0)
                    {
                        bool speakingNow = (AUDIO::IS_AMBIENT_SPEECH_PLAYING(companionPed) != FALSE) ||
                                           (AUDIO::IS_SCRIPTED_SPEECH_PLAYING(companionPed) != FALSE);
                        if (PED::_GET_PED_INTERACTION_PERSONALITY(companionPed) == 0u)
                        {
                            PED::_SET_PED_INTERACTION_PERSONALITY(companionPed, learnedPersonalities[activePersIdx % learnedPersCount]);
                            PED::_SET_PLAYER_GREET_DISABLED_FOR_PED(companionPed, 0, 0);
                            lastPersRotate = now;
                        }
                        else if (learnedPersCount > 1 && !speakingNow &&
                                 ((wasInteractingWithPlayer && !focusedByPlayer) || (now - lastPersRotate) >= 35.0))
                        {
                            activePersIdx = (activePersIdx + 1) % learnedPersCount;
                            PED::_SET_PED_INTERACTION_PERSONALITY(companionPed, learnedPersonalities[activePersIdx]);
                            PED::_SET_PLAYER_GREET_DISABLED_FOR_PED(companionPed, 0, 0);
                            lastPersRotate = now;
                        }
                    }
                    wasInteractingWithPlayer = focusedByPlayer;

                    Vehicle myVeh = PED::GET_VEHICLE_PED_IS_USING(me, FALSE);
                    bool meInVeh = (myVeh.valid() && ENTITY::DOES_ENTITY_EXIST(myVeh) != FALSE &&
                                    PED::IS_PED_IN_ANY_VEHICLE(me, FALSE, FALSE, FALSE) != FALSE);
                    Vehicle herVeh = PED::GET_VEHICLE_PED_IS_USING(companionPed, FALSE);
                    bool herInVeh = (herVeh.valid() && ENTITY::DOES_ENTITY_EXIST(herVeh) != FALSE &&
                                     PED::IS_PED_IN_ANY_VEHICLE(companionPed, FALSE, FALSE, FALSE) != FALSE);

                    if (meInVeh)
                    {
                        autoMood = MOOD_NONE;
                        playerStillSince = 0.0;
                        stuckZSince = 0.0;

                        // Konvoy Modu acikken VE oyuncu kara aracindaysa kendi Coquette D10'uyla takip eder;
                        // tekne / helikopter / ucak gibi kara disi araclarda otomatik senin yolcu koltuguna biner!
                        bool isGroundVeh = (ENTITY::IS_ENTITY_IN_WATER(myVeh) == FALSE) &&
                                           (ENTITY::GET_ENTITY_HEIGHT_ABOVE_GROUND(myVeh, FALSE) <= 5.0f);
                        if (companionConvoyMode && isGroundVeh)
                        {
                            lastCompanionFollow = now;
                            return;
                        }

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

                                bool shouldWarp = (distSq > 784.0f) ||
                                                  (vehSpeed > 6.5f && distSq > 49.0f) ||
                                                  !isGroundVeh ||
                                                  ((now - companionVehWaitStart) >= 8.5);
                                if (shouldWarp)
                                {
                                    TASK::CLEAR_PED_TASKS_IMMEDIATELY(companionPed, FALSE, FALSE);
                                    PED::SET_PED_INTO_VEHICLE(companionPed, myVeh, freeSeat);
                                    companionVehWaitStart = 0.0;
                                    lastCompanionVehOrder = now;
                                }
                                else if ((now - lastCompanionVehOrder) >= 3.0)
                                {
                                    if (herInVeh && herVeh != myVeh)
                                        TASK::TASK_LEAVE_VEHICLE(companionPed, herVeh, 0, Entity{}, 0, 0);
                                    else
                                        TASK::TASK_ENTER_VEHICLE(companionPed, myVeh, 10000, freeSeat, 2.2f, 1);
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
                            autoMood = MOOD_NONE;
                            playerStillSince = 0.0;
                            if ((now - lastCompanionVehOrder) >= 2.0)
                            {
                                TASK::TASK_LEAVE_VEHICLE(companionPed, herVeh, 0, Entity{}, 0, 0);
                                lastCompanionVehOrder = now;
                            }
                            lastCompanionFollow = now;
                        }
                        else if (companionInCombat)
                        {
                            autoMood = MOOD_NONE;
                            playerStillSince = 0.0;
                            stuckZSince = 0.0;
                            lastCompanionFollow = now;
                        }
                        else
                        {
                            // ---- OTONOM YASAM & DURUMA UYUMLU TAKIP YAPAY ZEKASI ----
                            // NOT: GET_PLAYER_INTERACTION_TARGET_ENTITY sadece yuzunu ona donunce bile TRUE doner ve tum AI'yi dondurur!
                            // Sadece gercekten sag-tikla odaklandiginda (IS_PLAYER_TARGETTING_ENTITY) veya GREET'e cevap verirken bekle!
                            bool activelyInteracting =
                                (PLAYER::IS_PLAYER_TARGETTING_ENTITY(0, companionPed, FALSE) != FALSE) ||
                                (PED::GET_IS_PED_RESPONDING_TO_POSITIVE_INTERACTION(companionPed, me) != FALSE);

                            Vector3 mp = ENTITY::GET_ENTITY_COORDS(me, TRUE);
                            Vector3 cp = ENTITY::GET_ENTITY_COORDS(companionPed, TRUE);
                            float dx = mp.x - cp.x, dy = mp.y - cp.y, dz = mp.z - cp.z;
                            float distSq = dx * dx + dy * dy + dz * dz;
                            float dist = std::sqrt(distSq);
                            float mySpeed = ENTITY::GET_ENTITY_SPEED(me);
                            bool meInAir = (ENTITY::IS_ENTITY_IN_AIR(me) != FALSE);
                            bool meSwimming = (PED::IS_PED_SWIMMING(me) != FALSE) ||
                                              (ENTITY::IS_ENTITY_IN_WATER(me) != FALSE && ENTITY::GET_ENTITY_SUBMERGED_LEVEL(me) > 0.35f);
                            bool herInWater = (PED::IS_PED_SWIMMING(companionPed) != FALSE) ||
                                              (ENTITY::IS_ENTITY_IN_WATER(companionPed) != FALSE);

                            // 1) Yuksekten atlama / duvar arkasinda sikisma / cok uzaklasma kurtarmasi
                            if (!meInAir && std::fabs(dz) > 4.2f && dist > 6.0f)
                            {
                                if (stuckZSince <= 0.0) stuckZSince = now;
                            }
                            else
                            {
                                stuckZSince = 0.0;
                            }

                            bool needWarp = (!meInAir && dist > 40.0f) ||
                                            (!meInAir && stuckZSince > 0.0 && (now - stuckZSince) >= 3.2) ||
                                            (meSwimming && !herInWater && dist > 16.0f);
                            if (needWarp)
                            {
                                float hdg = ENTITY::GET_ENTITY_HEADING(me);
                                float rad = hdg * 0.01745329252f;
                                Vector3 tp{
                                    mp.x + std::sin(rad) * 2.3f + std::cos(rad) * 1.1f,
                                    mp.y - std::cos(rad) * 2.3f + std::sin(rad) * 1.1f,
                                    mp.z + (meSwimming ? 0.0f : 0.12f),
                                    0.0f
                                };
                                TASK::CLEAR_PED_TASKS_IMMEDIATELY(companionPed, FALSE, FALSE);
                                ENTITY::SET_ENTITY_COORDS_NO_OFFSET(companionPed, tp, FALSE, FALSE, FALSE, -1.0f);
                                ENTITY::SET_ENTITY_HEADING(companionPed, hdg);
                                stuckZSince = 0.0;
                                autoMood = MOOD_NONE;
                                lastCompanionFollow = now;
                                return;
                            }

                            // 2) Bank / Tekli Koltuk / Sezlong / Sandalye Oturma Uyumu (her zaman oncelikli!)
                            // NOT: _GET_SCENARIO_POINT_TYPE_PED_IS_USING bosken 0x6C8555B7 doner!
                            // O yuzden myScenType != 0 ile DEGIL, gercek senaryo bayraklari (meUse0/meAct/meHas/myScenPt) ile tespit et!
                            bool mePhone = (PED::IS_PED_RUNNING_MOBILE_PHONE_TASK(me, FALSE) != FALSE);
                            Entity myScenPt = TASK::_GET_SCENARIO_POINT_PED_IS_USING(me, FALSE);
                            uint32_t myScenType = static_cast<uint32_t>(TASK::_GET_SCENARIO_POINT_TYPE_PED_IS_USING(me));
                            bool meUseAny0 = (PED::IS_PED_USING_ANY_SCENARIO(me, FALSE) != FALSE);
                            bool meUseAny1 = (PED::IS_PED_USING_ANY_SCENARIO(me, TRUE) != FALSE);
                            bool meActScen = (TASK::IS_PED_ACTIVE_IN_SCENARIO(me, FALSE) != FALSE);
                            bool meHasScen = (TASK::PED_HAS_USE_SCENARIO_TASK(me) != FALSE);
                            bool meInBase  = (TASK::_PED_IS_IN_SCENARIO_BASE(me) != FALSE);
                            bool meUsingScenario = !meSwimming && (mySpeed < 0.40f) &&
                                (myScenPt.valid() ||
                                 (!mePhone && (meUseAny0 || meUseAny1 || meActScen || meHasScen || meInBase)));
                            bool herInScenario = (PED::IS_PED_USING_ANY_SCENARIO(companionPed, FALSE) != FALSE) ||
                                                 (TASK::IS_PED_ACTIVE_IN_SCENARIO(companionPed, FALSE) != FALSE) ||
                                                 (TASK::PED_HAS_USE_SCENARIO_TASK(companionPed) != FALSE) ||
                                                 (TASK::_PED_IS_IN_SCENARIO_BASE(companionPed) != FALSE);

                            if (!meUsingScenario && activelyInteracting && dist < 7.0f)
                            {
                                if (autoMood != MOOD_INTERACT)
                                {
                                    PED::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(companionPed, FALSE);
                                    PED::SET_PED_KEEP_TASK(companionPed, FALSE);
                                    TASK::TASK_TURN_PED_TO_FACE_ENTITY(companionPed, me, 2400, 0, 0, 0);
                                    autoMood = MOOD_INTERACT;
                                }
                                stuckZSince = 0.0;
                                lastCompanionFollow = now;
                                return;
                            }

                            if (meUsingScenario)
                            {
                                if (myScenType != 0u && myScenType != 0x6C8555B7u)
                                    learnedSitScenarioHash = myScenType;

                                Vector3 seatPos = mp;
                                float seatHdg = ENTITY::GET_ENTITY_HEADING(me);
                                if (myScenPt.valid())
                                {
                                    Vector3 spPos = TASK::_GET_SCENARIO_POINT_COORDS(myScenPt, FALSE);
                                    if (spPos.x != 0.0f || spPos.y != 0.0f)
                                    {
                                        seatPos = spPos;
                                        seatHdg = TASK::_GET_SCENARIO_POINT_HEADING(myScenPt, FALSE);
                                    }
                                }

                                float rad = seatHdg * 0.01745329252f;
                                float fwdX = -std::sin(rad), fwdY = std::cos(rad);
                                float rightX = std::cos(rad), rightY = std::sin(rad);
                                float side = ((cp.x - seatPos.x) * rightX + (cp.y - seatPos.y) * rightY >= 0.0f) ? 1.0f : -1.0f;

                                // 360 derece cift halkali tarama: ic halka (2.5m, arama=1.75m) ve dis halka (4.3m, arama=2.0m)
                                // Oyuncunun kendi koltugu/sezlongu her arama kuresinin DISINDA kaldigi icin yan koltugu ASLA golgeleyemez!
                                Vector3 ringProbes[24] = {};
                                float   ringRadii[24]  = {};
                                for (int k = 0; k < 12; ++k)
                                {
                                    float ang = static_cast<float>(k) * (6.2831853f / 12.0f);
                                    float cs = std::cos(ang), sn = std::sin(ang);
                                    ringProbes[k]      = Vector3{ seatPos.x + cs * 2.5f, seatPos.y + sn * 2.5f, seatPos.z, 0.0f };
                                    ringRadii[k]       = 1.75f;
                                    ringProbes[k + 12] = Vector3{ seatPos.x + cs * 4.3f, seatPos.y + sn * 4.3f, seatPos.z, 0.0f };
                                    ringRadii[k + 12]  = 2.0f;
                                }

                                // A) 360 derece senaryo noktasi taramasi (4 bayrak kombinasyonuyla prop senaryolari dahil!)
                                auto findBestAdjacentSeat = [&](uint32_t scenHash, Vector3* outPos, float* outHdg) -> Entity {
                                    Entity bestPt{};
                                    float bestDistSq = 1e9f;
                                    if (scenHash == 0u || scenHash == 0x6C8555B7u)
                                        return bestPt;

                                    for (int pi = 0; pi < 24; ++pi)
                                    {
                                        for (int f = 0; f < 4; ++f)
                                        {
                                            Entity cand = TASK::FIND_SCENARIO_OF_TYPE_HASH(
                                                ringProbes[pi], scenHash, ringRadii[pi],
                                                (f & 1) ? TRUE : FALSE,
                                                (f & 2) ? TRUE : FALSE);
                                            if (!cand.valid() || cand == myScenPt)
                                                continue;
                                            Vector3 cPos = TASK::_GET_SCENARIO_POINT_COORDS(cand, FALSE);
                                            float ddx = cPos.x - seatPos.x, ddy = cPos.y - seatPos.y, ddz = cPos.z - seatPos.z;
                                            float dSq = ddx * ddx + ddy * ddy + ddz * ddz;
                                            if (dSq < 0.35f || dSq > 49.0f)
                                                continue;
                                            if (dSq < bestDistSq)
                                            {
                                                bestDistSq = dSq;
                                                bestPt = cand;
                                                if (outPos) *outPos = cPos;
                                                if (outHdg) *outHdg = TASK::_GET_SCENARIO_POINT_HEADING(cand, FALSE);
                                            }
                                        }
                                    }
                                    return bestPt;
                                };

                                // B) 64-bit Model Prop Eslestirme (Sezlong & Tekli Koltuk KESIN COZUM):
                                // GTA 6'da GET_ENTITY_MODEL 64-bit model anahtari doner!
                                // Ayni modeldeki en yakin BOS yan sezlongu/tekli koltugu 360 derecede bulur ve tam ustune oturtur!
                                auto findNeighborChairObject = [&](Vector3* outPos, float* outHdg, Entity* outScenPt) -> bool {
                                    if (!myScenPt.valid()) return false;
                                    Entity myChairObj = TASK::_GET_SCENARIO_POINT_ENTITY(myScenPt);
                                    if (!myChairObj.valid() || ENTITY::DOES_ENTITY_EXIST(myChairObj) == FALSE)
                                        return false;
                                    uint64_t chairModel64 = GetModel64(myChairObj);
                                    uint32_t chairModel32 = static_cast<uint32_t>(chairModel64 & 0xFFFFFFFFull);
                                    lastChairModel64 = chairModel64;
                                    if (chairModel64 == 0ull) return false;

                                    Vector3 myObjPos = ENTITY::GET_ENTITY_COORDS(myChairObj, FALSE);
                                    float myObjHdg = ENTITY::GET_ENTITY_HEADING(myChairObj);
                                    float cRad = myObjHdg * 0.01745329252f;
                                    float cCos = std::cos(cRad), cSin = std::sin(cRad);
                                    float relX = seatPos.x - myObjPos.x;
                                    float relY = seatPos.y - myObjPos.y;
                                    float relZ = seatPos.z - myObjPos.z;
                                    float locRight = relX * cCos + relY * cSin;
                                    float locFwd   = -relX * cSin + relY * cCos;
                                    float hdgDiff  = seatHdg - myObjHdg;

                                    Entity bestObj{};
                                    float bestDistSq = 1e9f;
                                    for (int pi = 0; pi < 24; ++pi)
                                    {
                                        float ang = static_cast<float>(pi % 12) * (6.2831853f / 12.0f);
                                        float distRing = (pi < 12) ? 2.4f : 4.2f;
                                        float searchR  = (pi < 12) ? 1.75f : 2.0f;
                                        Vector3 pCoord{ myObjPos.x + std::cos(ang) * distRing, myObjPos.y + std::sin(ang) * distRing, myObjPos.z, 0.0f };

                                        for (int pass = 0; pass < 4; ++pass)
                                        {
                                            Entity obj{};
                                            if (pass == 0)
                                                obj = vh::invoke<Entity>(0xB6C9BC961EBC05DDull, pCoord, searchR, chairModel64, FALSE, FALSE, FALSE);
                                            else if (pass == 1)
                                                obj = vh::invoke<Entity>(0xB6C9BC961EBC05DDull, pCoord, searchR, chairModel64, FALSE, TRUE, FALSE);
                                            else if (pass == 2)
                                                obj = vh::invoke<Entity>(0xB6C9BC961EBC05DDull, pCoord, searchR, chairModel32, FALSE, FALSE, FALSE);
                                            else
                                                obj = vh::invoke<Entity>(0xB6C9BC961EBC05DDull, pCoord, searchR, chairModel32, FALSE, TRUE, FALSE);

                                            if (!obj.valid() || obj == myChairObj || ENTITY::DOES_ENTITY_EXIST(obj) == FALSE)
                                                continue;
                                            Vector3 oPos = ENTITY::GET_ENTITY_COORDS(obj, FALSE);
                                            float ddx = oPos.x - myObjPos.x, ddy = oPos.y - myObjPos.y, ddz = oPos.z - myObjPos.z;
                                            float dSq = ddx * ddx + ddy * ddy + ddz * ddz;
                                            if (dSq < 0.45f || dSq > 49.0f)
                                                continue;
                                            if (dSq < bestDistSq)
                                            {
                                                bestDistSq = dSq;
                                                bestObj = obj;
                                            }
                                            break;
                                        }
                                    }
                                    if (!bestObj.valid())
                                        return false;

                                    Vector3 oPos = ENTITY::GET_ENTITY_COORDS(bestObj, FALSE);
                                    float oHdg = ENTITY::GET_ENTITY_HEADING(bestObj);
                                    float oRad = oHdg * 0.01745329252f;
                                    float oCos = std::cos(oRad), oSin = std::sin(oRad);
                                    Vector3 calcPos{
                                        oPos.x + locRight * oCos - locFwd * oSin,
                                        oPos.y + locRight * oSin + locFwd * oCos,
                                        oPos.z + relZ,
                                        0.0f
                                    };
                                    float calcHdg = std::fmod(oHdg + hdgDiff + 720.0f, 360.0f);

                                    // Bu bulunan yan sezlongun/koltugun kendi senaryo noktasi varsa onu da cek!
                                    if (outScenPt && myScenType != 0u && myScenType != 0x6C8555B7u)
                                    {
                                        for (int f = 0; f < 4; ++f)
                                        {
                                            Entity sp = TASK::FIND_SCENARIO_OF_TYPE_HASH(
                                                calcPos, myScenType, 1.4f, (f & 1) ? TRUE : FALSE, (f & 2) ? TRUE : FALSE);
                                            if (sp.valid() && sp != myScenPt)
                                            {
                                                *outScenPt = sp;
                                                Vector3 spP = TASK::_GET_SCENARIO_POINT_COORDS(sp, FALSE);
                                                if (spP.x != 0.0f || spP.y != 0.0f)
                                                {
                                                    calcPos = spP;
                                                    calcHdg = TASK::_GET_SCENARIO_POINT_HEADING(sp, FALSE);
                                                }
                                                break;
                                            }
                                        }
                                    }
                                    if (outPos) *outPos = calcPos;
                                    if (outHdg) *outHdg = calcHdg;
                                    return true;
                                };

                                Vector3 nearChairA{ seatPos.x + rightX * (2.0f * side), seatPos.y + rightY * (2.0f * side), seatPos.z, 0.0f };
                                Vector3 nearChairB{ seatPos.x - rightX * (2.0f * side), seatPos.y - rightY * (2.0f * side), seatPos.z, 0.0f };
                                Vector3 nearChairC{ seatPos.x + fwdX * 2.0f, seatPos.y + fwdY * 2.0f, seatPos.z, 0.0f };
                                Vector3 benchBeside{ seatPos.x + rightX * (0.90f * side), seatPos.y + rightY * (0.90f * side), seatPos.z, 0.0f };

                                uint32_t sitHash = (myScenType != 0u && myScenType != 0x6C8555B7u) ? myScenType
                                    : (learnedSitScenarioHash != 0u ? learnedSitScenarioHash : JoaatMandy("PROP_HUMAN_SEAT_BENCH"));

                                bool seatChanged = myScenPt.valid() && (myScenPt != lastPlayerSeatPt);
                                if (autoMood != MOOD_SIT_BENCH || seatChanged)
                                {
                                    autoMood = MOOD_SIT_BENCH;
                                    lastPlayerSeatPt = myScenPt;
                                    benchSitStartTime = now;
                                    benchSitStage = 0;
                                    playerStillSince = now;
                                    foundAdjSeatPt = Entity{};
                                    foundObjSeat = false;
                                    lastChairModel64 = 0ull;

                                    if (!herInScenario || seatChanged)
                                    {
                                        if (PED::IS_PED_IN_GROUP(companionPed, TRUE) != FALSE)
                                            PED::REMOVE_PED_FROM_GROUP(companionPed);
                                        PED::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(companionPed, TRUE);
                                        PED::SET_PED_KEEP_TASK(companionPed, TRUE);
                                        TASK::CLEAR_PED_TASKS(companionPed, TRUE, FALSE);

                                        Vector3 aPos{};
                                        float aHdg = seatHdg;
                                        Entity objScenPt{};
                                        Entity adjPt = findBestAdjacentSeat(myScenType, &aPos, &aHdg);
                                        if (!adjPt.valid() && learnedSitScenarioHash != 0u && learnedSitScenarioHash != myScenType)
                                            adjPt = findBestAdjacentSeat(learnedSitScenarioHash, &aPos, &aHdg);

                                        if (adjPt.valid())
                                        {
                                            foundAdjSeatPt = adjPt;
                                            foundAdjSeatPos = aPos;
                                            foundAdjSeatHdg = aHdg;
                                            TASK::TASK_USE_SCENARIO_POINT(companionPed, adjPt, 0, -1, TRUE, FALSE, 0u, FALSE, -1.0f, FALSE, FALSE);
                                            benchSitStage = 1;
                                        }
                                        else if (findNeighborChairObject(&aPos, &aHdg, &objScenPt))
                                        {
                                            // Yan sezlong / tekli koltuk prop objesi bulundu -> yuruyerek tam ustune otur/uzan!
                                            foundObjSeat = true;
                                            foundAdjSeatPt = objScenPt;
                                            foundAdjSeatPos = aPos;
                                            foundAdjSeatHdg = aHdg;
                                            if (objScenPt.valid())
                                                TASK::TASK_USE_SCENARIO_POINT(companionPed, objScenPt, 0, -1, TRUE, FALSE, 0u, FALSE, -1.0f, FALSE, FALSE);
                                            else
                                                TASK::TASK_START_SCENARIO_AT_POSITION(
                                                    companionPed, sitHash, foundAdjSeatPos, foundAdjSeatHdg, -1, TRUE, FALSE, 0, -1.0f, FALSE);
                                            benchSitStage = 1;
                                        }
                                        else
                                        {
                                            // Isinlama YOK! Mandy'in kendi konumundan (bos yan koltuk/sezlong hemen yaninda!) yuruyerek oturmasini iste
                                            TASK::TASK_USE_NEAREST_SCENARIO_TO_COORD(companionPed, cp, 7.5f, -1, FALSE, FALSE, FALSE, FALSE);
                                            benchSitStage = 1;
                                        }
                                    }
                                    lastCompanionFollow = now;
                                    return;
                                }

                                // Eger Mandy zaten koltuga yuruyorsa veya oturduysa asla bolme! (SIFIR isinlanma, tamamen dogal yuruyus!)
                                if (!herInScenario)
                                {
                                    double elapsed = now - benchSitStartTime;
                                    if (benchSitStage <= 1 && elapsed >= 2.2)
                                    {
                                        PED::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(companionPed, TRUE);
                                        PED::SET_PED_KEEP_TASK(companionPed, TRUE);
                                        if (foundAdjSeatPt.valid() || foundObjSeat)
                                        {
                                            TASK::TASK_START_SCENARIO_AT_POSITION(
                                                companionPed, sitHash, foundAdjSeatPos, foundAdjSeatHdg, -1, TRUE, FALSE, 0, -1.0f, FALSE);
                                        }
                                        else
                                        {
                                            TASK::TASK_USE_NEAREST_SCENARIO_TO_COORD(companionPed, nearChairA, 8.0f, -1, FALSE, FALSE, FALSE, FALSE);
                                        }
                                        benchSitStage = 2;
                                    }
                                    else if (benchSitStage == 2 && elapsed >= 4.4)
                                    {
                                        TASK::TASK_USE_NEAREST_SCENARIO_TO_COORD(companionPed, nearChairB, 8.0f, -1, FALSE, FALSE, FALSE, FALSE);
                                        benchSitStage = 3;
                                    }
                                    else if (benchSitStage == 3 && elapsed >= 6.4)
                                    {
                                        TASK::TASK_USE_NEAREST_SCENARIO_TO_COORD(companionPed, nearChairC, 8.0f, -1, FALSE, FALSE, FALSE, FALSE);
                                        benchSitStage = 4;
                                    }
                                    else if (benchSitStage == 4 && elapsed >= 8.2)
                                    {
                                        // Yine bos yan koltuk bulamadiysa bankin yanina dogal yuruyusle (teleport=FALSE) otur!
                                        Vector3 finalPos = (foundAdjSeatPt.valid() || foundObjSeat) ? foundAdjSeatPos : benchBeside;
                                        float finalHdg = (foundAdjSeatPt.valid() || foundObjSeat) ? foundAdjSeatHdg : seatHdg;
                                        TASK::TASK_START_SCENARIO_AT_POSITION(
                                            companionPed, sitHash, finalPos, finalHdg, -1, TRUE, FALSE, 0, -1.0f, FALSE);
                                        benchSitStage = 5;
                                    }
                                }
                                lastCompanionFollow = now;
                                return;
                            }
                            else if (autoMood == MOOD_SIT_BENCH)
                            {
                                // Oyuncu koltuktan / banktan kalkti -> Mandy de kalkip pesine takilsin!
                                PED::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(companionPed, FALSE);
                                PED::SET_PED_KEEP_TASK(companionPed, FALSE);
                                if (herInScenario)
                                {
                                    PED::SET_PED_SHOULD_PLAY_NORMAL_SCENARIO_EXIT(companionPed);
                                    TASK::CLEAR_PED_TASKS(companionPed, TRUE, FALSE);
                                }
                                autoMood = MOOD_NONE;
                                benchSitStage = 0;
                                lastPlayerSeatPt = Entity{};
                                foundAdjSeatPt = Entity{};
                                foundObjSeat = false;
                                playerStillSince = 0.0;
                            }

                            // 4) Su & Yuzme Uyumu: oyuncu yuzuyorsa Mandy de yaninda yuzer!
                            if (meSwimming)
                            {
                                playerStillSince = 0.0;
                                if (dist > 3.6f)
                                {
                                    if (autoMood != MOOD_SWIM || (now - lastCompanionFollow) >= 1.5)
                                    {
                                        TASK::TASK_FOLLOW_TO_OFFSET_OF_ENTITY(
                                            companionPed, me, Vector3{ 1.4f, -1.6f, 0.0f, 0.0f },
                                            2.4f, -1, 1.8f, TRUE, TRUE, FALSE, FALSE, FALSE);
                                        autoMood = MOOD_SWIM;
                                        lastCompanionFollow = now;
                                    }
                                }
                                else if (mySpeed < 0.7f && autoMood != MOOD_IDLE_HANGOUT)
                                {
                                    TASK::TASK_WANDER_SWIM(companionPed, 1.2f);
                                    autoMood = MOOD_IDLE_HANGOUT;
                                    lastCompanionFollow = now;
                                }
                                return;
                            }

                            // 5) Hiz Uyumlu Dogal Takip ("Yurursen yurur, kosarsan kosar, depar atarsan depar atar")
                            // ONEMLI: Oyuncu sabit duruyorken Mandy 9.5m icinde tamamen ozgur yasasin (eski 3.4m siniri bosta AI'sini kilitliyordu!)
                            bool playerMoving = (mySpeed >= 0.45f) ||
                                                (TASK::IS_PED_WALKING(me) != FALSE) ||
                                                (TASK::IS_PED_RUNNING(me) != FALSE) ||
                                                (TASK::IS_PED_SPRINTING(me) != FALSE);
                            bool movedFromIdle = (playerStillSince > 0.0) &&
                                ((mp.x - idleAnchor.x) * (mp.x - idleAnchor.x) + (mp.y - idleAnchor.y) * (mp.y - idleAnchor.y) > 9.0f);

                            if (playerMoving || movedFromIdle || dist > 9.5f)
                            {
                                // Telefonla oynuyorsa veya senaryodaysa aninda dogal cikis yapip yurumeye gecsin
                                if ((autoMood == MOOD_IDLE_PHONE || autoMood == MOOD_IDLE_HANGOUT || herInScenario) &&
                                    (playerMoving || movedFromIdle || dist > 9.5f))
                                {
                                    PED::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(companionPed, FALSE);
                                    PED::SET_PED_KEEP_TASK(companionPed, FALSE);
                                    if (herInScenario)
                                    {
                                        PED::SET_PED_SHOULD_PLAY_NORMAL_SCENARIO_EXIT(companionPed);
                                        TASK::CLEAR_PED_TASKS(companionPed, TRUE, FALSE);
                                    }
                                    activePhoneTryHash = 0u;
                                }
                                if (playerMoving || movedFromIdle)
                                    playerStillSince = 0.0;

                                float wantSpeed = 1.25f; // Rahat yan yana yuruyus
                                if (dist > 9.0f || TASK::IS_PED_SPRINTING(me) != FALSE || mySpeed >= 4.4f)
                                    wantSpeed = 3.0f;    // Depar
                                else if (dist > 4.8f || TASK::IS_PED_RUNNING(me) != FALSE || mySpeed >= 2.2f)
                                    wantSpeed = 2.25f;   // Kosu

                                bool speedTierChanged = std::fabs(wantSpeed - lastFollowSpeed) > 0.65f;
                                if (autoMood != MOOD_FOLLOW || speedTierChanged || (dist > 3.6f && (now - lastCompanionFollow) >= 1.6))
                                {
                                    TASK::TASK_FOLLOW_TO_OFFSET_OF_ENTITY(
                                        companionPed, me, Vector3{ 1.2f, -1.25f, 0.0f, 0.0f },
                                        wantSpeed, -1, 1.5f, TRUE, TRUE, FALSE, FALSE, FALSE);
                                    autoMood = MOOD_FOLLOW;
                                    lastFollowSpeed = wantSpeed;
                                    lastCompanionFollow = now;
                                }
                            }
                            else
                            {
                                // 6) Dogal NPC Yasami: oyuncu sabitken Mandy kendi hayatini yasar!
                                // Grup kilitlerinden cikarak GTA 6'nin gercek NPC animasyonlarini (telefon, yaslanma, koltuk/yer oturma, gezinti) ozgurce yapar!
                                if (playerStillSince <= 0.0)
                                {
                                    playerStillSince = now;
                                    idleAnchor = mp;
                                    lastIdleCycle = 0.0;
                                    idleSubPhase = 0;
                                }
                                double stillDur = now - playerStillSince;

                                // Eger bir telefon/bosta senaryosu denediysek basarili olup olmadigini dogrula!
                                if (activePhoneTryHash != 0u && (now - phoneTryTime) >= 0.42)
                                {
                                    bool phoneRunning = (PED::IS_PED_RUNNING_MOBILE_PHONE_TASK(companionPed, FALSE) != FALSE) ||
                                                        (PED::IS_PED_USING_ANY_SCENARIO(companionPed, FALSE) != FALSE) ||
                                                        (TASK::IS_PED_ACTIVE_IN_SCENARIO(companionPed, FALSE) != FALSE) ||
                                                        (TASK::PED_HAS_USE_SCENARIO_TASK(companionPed) != FALSE);
                                    if (phoneRunning)
                                    {
                                        learnedPhoneScenarioHash = activePhoneTryHash;
                                        learnedHashesDirty = true;
                                        activePhoneTryHash = 0u;
                                        idleSubPhase++;
                                    }
                                    else
                                    {
                                        activePhoneTryHash = 0u;
                                        phoneProbeIdx++;
                                        lastIdleCycle = 0.0;
                                    }
                                }

                                if (stillDur >= 1.2)
                                {
                                    // Halihazirda bir dunya senaryosundaysa (korkuluga yaslanmis, oturmus veya telefonla oynuyorsa) 20 sn keyfini sursun!
                                    double cycleWait = herInScenario ? 20.0 : 12.0;
                                    if ((autoMood != MOOD_IDLE_PHONE && autoMood != MOOD_IDLE_HANGOUT) ||
                                        (now - lastIdleCycle) >= cycleWait)
                                    {
                                        static const uint32_t kPhoneCandidates[] = {
                                            JoaatMandy("WORLD_HUMAN_STAND_MOBILE"),
                                            JoaatMandy("WORLD_HUMAN_STAND_MOBILE_UPRIGHT"),
                                            JoaatMandy("WORLD_HUMAN_STAND_MOBILE_FEMALE"),
                                            JoaatMandy("WORLD_HUMAN_MOBILE_FILM_SHOCKING"),
                                            JoaatMandy("WORLD_HUMAN_TOURIST_MOBILE"),
                                            JoaatMandy("WORLD_HUMAN_LEANING"),
                                            JoaatMandy("WORLD_HUMAN_SIT_GROUND"),
                                            JoaatMandy("WORLD_HUMAN_PICNIC"),
                                            JoaatMandy("WORLD_HUMAN_SUNBATHE"),
                                            JoaatMandy("WORLD_HUMAN_STAND_IMPATIENT"),
                                            JoaatMandy("WORLD_HUMAN_STAND_WAITING"),
                                            JoaatMandy("WORLD_HUMAN_HANG_OUT_STREET"),
                                            JoaatMandy("WORLD_HUMAN_SMOKING"),
                                            JoaatMandy("WORLD_HUMAN_YOGA"),
                                            JoaatMandy("WORLD_HUMAN_PHONE_TEXTING"),
                                            JoaatMandy("WORLD_HUMAN_CELLPHONE")
                                        };
                                        constexpr int kPhoneCandCount = static_cast<int>(sizeof(kPhoneCandidates) / sizeof(kPhoneCandidates[0]));

                                        // Gruptan gecici cikar ki GTA 6'nin gercek NPC animasyonlari ve senaryolari serbestce calissin!
                                        if (PED::IS_PED_IN_GROUP(companionPed, TRUE) != FALSE)
                                            PED::REMOVE_PED_FROM_GROUP(companionPed);

                                        int phase = idleSubPhase % 3;
                                        if (phase == 0)
                                        {
                                            // 1) Normal NPC serbest dolasma & cevre etkilesimi (GTA 6 motoru kendi telefon/yaslanma/koltuk/jest animasyonlarini otomatik oynatir!)
                                            PED::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(companionPed, FALSE);
                                            PED::SET_PED_KEEP_TASK(companionPed, FALSE);
                                            if (herInScenario)
                                            {
                                                PED::SET_PED_SHOULD_PLAY_NORMAL_SCENARIO_EXIT(companionPed);
                                                TASK::CLEAR_PED_TASKS(companionPed, TRUE, FALSE);
                                            }
                                            TASK::TASK_WANDER_IN_AREA(companionPed, mp, 8.0f, 2.5f, 6.0f, FALSE);
                                            autoMood = MOOD_IDLE_HANGOUT;
                                            idleSubPhase++;
                                        }
                                        else if (phase == 1)
                                        {
                                            // 2) Yakindaki gercek dunya noktasini kullan (korkuluga yaslan, bos koltuga/sezlonga/banka otur, manzaraya bak!)
                                            PED::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(companionPed, TRUE);
                                            PED::SET_PED_KEEP_TASK(companionPed, TRUE);
                                            if (learnedPhoneScenarioHash != 0u && ((idleSubPhase / 3) % 2 == 0))
                                            {
                                                TASK::TASK_START_SCENARIO_IN_PLACE_HASH(companionPed, learnedPhoneScenarioHash, -1, TRUE, 0u, -1.0f, FALSE);
                                            }
                                            else
                                            {
                                                TASK::TASK_USE_NEAREST_SCENARIO_TO_COORD(companionPed, cp, 12.0f, -1, FALSE, FALSE, FALSE, FALSE);
                                            }
                                            autoMood = MOOD_IDLE_PHONE;
                                            idleSubPhase++;
                                        }
                                        else
                                        {
                                            // 3) Canli ogrenilen GTA 6 telefon/bosta senaryosu veya senaryo kesfi
                                            uint32_t scenHash = learnedPhoneScenarioHash;
                                            if (scenHash == 0u && learnedIdleCount > 0)
                                                scenHash = learnedIdleHashes[(idleSubPhase / 3) % learnedIdleCount];
                                            if (scenHash == 0u && phoneProbeIdx < kPhoneCandCount)
                                                scenHash = kPhoneCandidates[phoneProbeIdx];

                                            if (scenHash != 0u)
                                            {
                                                PED::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(companionPed, TRUE);
                                                PED::SET_PED_KEEP_TASK(companionPed, TRUE);
                                                TASK::TASK_START_SCENARIO_IN_PLACE_HASH(companionPed, scenHash, -1, TRUE, 0u, -1.0f, FALSE);
                                                if (learnedPhoneScenarioHash == 0u && learnedIdleCount == 0 && phoneProbeIdx < kPhoneCandCount)
                                                {
                                                    activePhoneTryHash = scenHash;
                                                    phoneTryTime = now;
                                                }
                                                else
                                                {
                                                    idleSubPhase++;
                                                }
                                                autoMood = MOOD_IDLE_PHONE;
                                            }
                                            else
                                            {
                                                PED::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(companionPed, FALSE);
                                                PED::SET_PED_KEEP_TASK(companionPed, FALSE);
                                                TASK::TASK_WANDER_IN_AREA(companionPed, mp, 8.0f, 2.5f, 6.0f, FALSE);
                                                autoMood = MOOD_IDLE_HANGOUT;
                                                idleSubPhase++;
                                            }
                                        }

                                        lastIdleCycle = now;
                                        lastCompanionFollow = now;
                                    }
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
