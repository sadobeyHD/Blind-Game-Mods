#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

#include "main.h"
#include "types.h"
#include "natives.h"
#include "keyboard.h"

namespace
{
    // Varsayilan SadoMOD ayarlari
    bool g_InfiniteClipEnabled = true;  // Menu: Sinirsiz Sarjor / Mermi
    bool g_MarkersEnabled = true;       // Menu: 3D Dusman Isaretci
    bool g_GodAndAmmoEnabled = true;    // Menu: Olumsuzluk (Karakter+Arac)
    bool g_NeverWantedEnabled = true;   // Menu: Polis / Aranma Yok (Varsayilan: ACIK)
    bool g_FlyModeEnabled = false;      // Menu: Ucma Modu (Istege bagli - varsayilan kapali)
    int g_FlySpeedIndex = 1;            // Menu: 0=Yavas, 1=Normal, 2=Hizli, 3=Cok Hizli
    int g_VisualMode = 0;               // Menu: 0=Normal Vucut, 1=Buyuk Parlak, 2=Kirmizi Isik, 3=Silindir
    int g_CrosshairStyle = 0;           // Menu: 0=Daire, 1=Arti(+), 2=Daire+Arti, 3=Kapali
    int g_UiScaleIndex = 1;             // Menu: 0=Kompakt, 1=Orta, 2=Buyuk, 3=Cok Buyuk
    bool g_SpawnWarpIn = true;          // Arac cagirinca icine bin

    // Modern erisilebilirlik menusu durumu (F5)
    enum SubMenuId { SUB_NONE = 0, SUB_VEHICLE_SPAWNER = 1 };
    bool g_MenuOpen = false;
    SubMenuId g_SubMenu = SUB_NONE;
    int g_MenuIndex = 0;
    int g_MenuScroll = 0;
    int g_VehMenuIndex = 0;
    int g_VehMenuScroll = 0;
    int g_VehCatIndex = 0;
    Vehicle g_LastSpawnedVehicle = 0;
    constexpr int kMenuItemCount = 12;
    constexpr int kVisibleRows = 10;

    constexpr float kMaxDistance = 150.0f;
    constexpr ULONGLONG kScanIntervalMs = 150;
    constexpr int kCircleSegments = 48;
    constexpr int kMaxWorldPeds = 256;

    // GTA V Ped Kemik ID'leri
    constexpr int kBonePelvis    = 11816;
    constexpr int kBoneSpine1    = 24816;
    constexpr int kBoneSpine3    = 24818;
    constexpr int kBoneHead      = 31086;
    constexpr int kBoneLUpperArm = 45509;
    constexpr int kBoneLForearm  = 61163;
    constexpr int kBoneLHand     = 18905;
    constexpr int kBoneRUpperArm = 40269;
    constexpr int kBoneRForearm  = 28252;
    constexpr int kBoneRHand     = 57005;
    constexpr int kBoneLThigh    = 58271;
    constexpr int kBoneLCalf     = 63931;
    constexpr int kBoneLFoot     = 14201;
    constexpr int kBoneRThigh    = 51826;
    constexpr int kBoneRCalf     = 36864;
    constexpr int kBoneRFoot     = 52301;

    struct Vec3
    {
        float x;
        float y;
        float z;
    };

    struct CachedEnemy
    {
        Ped handle;
        float distSq;
    };

    Vec3 ToVec3(const Vector3& v)
    {
        return Vec3{ v.x, v.y, v.z };
    }

    float DistanceSq(const Vec3& a, const Vec3& b)
    {
        float dx = a.x - b.x;
        float dy = a.y - b.y;
        float dz = a.z - b.z;
        return dx * dx + dy * dy + dz * dz;
    }

    float Distance3D(const Vec3& a, const Vec3& b)
    {
        return std::sqrt(DistanceSq(a, b));
    }

    Vec3 LerpVec(const Vec3& a, const Vec3& b, float t)
    {
        return Vec3{
            a.x + (b.x - a.x) * t,
            a.y + (b.y - a.y) * t,
            a.z + (b.z - a.z) * t
        };
    }

    ULONGLONG g_LastScanTick = 0;
    std::vector<CachedEnemy> g_CachedEnemies;
    Vehicle g_LastGodVehicle = 0;
    Entity g_LastFlyEntity = 0;
    LARGE_INTEGER g_LastFrameQpc = {};
    LARGE_INTEGER g_QpcFreq = {};
    bool g_WelcomeShown = false;
    ULONGLONG g_InitTick = 0;

    Hash g_HashUnarmed = 0;
    Hash g_NonFirearmHashes[24] = {};
    int g_NonFirearmCount = 0;
    bool g_HashesInitialized = false;

    const char* kStoryWeapons[] = {
        "WEAPON_PISTOL",
        "WEAPON_COMBATPISTOL",
        "WEAPON_APPISTOL",
        "WEAPON_HEAVYPISTOL",
        "WEAPON_MICROSMG",
        "WEAPON_SMG",
        "WEAPON_ASSAULTSMG",
        "WEAPON_ASSAULTRIFLE",
        "WEAPON_CARBINERIFLE",
        "WEAPON_ADVANCEDRIFLE",
        "WEAPON_SPECIALCARBINE",
        "WEAPON_MG",
        "WEAPON_COMBATMG",
        "WEAPON_PUMPSHOTGUN",
        "WEAPON_SAWNOFFSHOTGUN",
        "WEAPON_ASSAULTSHOTGUN",
        "WEAPON_SNIPERRIFLE",
        "WEAPON_HEAVYSNIPER",
        "WEAPON_RPG",
        "WEAPON_GRENADELAUNCHER",
        "WEAPON_MINIGUN",
        "WEAPON_HOMINGLAUNCHER",
        "WEAPON_GRENADE",
        "WEAPON_STICKYBOMB"
    };

    void InitWeaponHashes()
    {
        if (g_HashesInitialized)
            return;
        g_HashesInitialized = true;

        g_HashUnarmed = GAMEPLAY::GET_HASH_KEY((char*)"WEAPON_UNARMED");

        const char* nonFirearms[] = {
            "WEAPON_UNARMED",
            "WEAPON_KNIFE",
            "WEAPON_NIGHTSTICK",
            "WEAPON_HAMMER",
            "WEAPON_BAT",
            "WEAPON_GOLFCLUB",
            "WEAPON_CROWBAR",
            "WEAPON_BOTTLE",
            "WEAPON_DAGGER",
            "WEAPON_HATCHET",
            "WEAPON_KNUCKLE",
            "WEAPON_MACHETE",
            "WEAPON_FLASHLIGHT",
            "WEAPON_SWITCHBLADE",
            "WEAPON_BATTLEAXE",
            "WEAPON_POOLCUE",
            "WEAPON_WRENCH",
            "GADGET_PARACHUTE",
            "WEAPON_PETROLCAN",
            "WEAPON_FIREEXTINGUISHER",
            "OBJECT"
        };

        g_NonFirearmCount = 0;
        for (int i = 0; i < (int)(sizeof(nonFirearms) / sizeof(nonFirearms[0])); ++i)
        {
            if (g_NonFirearmCount < 24)
            {
                g_NonFirearmHashes[g_NonFirearmCount++] = GAMEPLAY::GET_HASH_KEY((char*)nonFirearms[i]);
            }
        }
    }

    bool IsNonFirearmWeapon(Hash wHash)
    {
        if (wHash == 0 || wHash == g_HashUnarmed)
            return true;

        for (int i = 0; i < g_NonFirearmCount; ++i)
        {
            if (g_NonFirearmHashes[i] == wHash)
                return true;
        }
        return false;
    }

    void ShowStatus(const char* text, int durationMs = 2600)
    {
        UI::_SET_TEXT_ENTRY_2((char*)"STRING");
        UI::_ADD_TEXT_COMPONENT_STRING((char*)text);
        UI::_DRAW_SUBTITLE_TIMED(durationMs, TRUE);
    }

    void PlayMenuSound(const char* soundName)
    {
        AUDIO::PLAY_SOUND_FRONTEND(-1, (char*)soundName, (char*)"HUD_FRONTEND_DEFAULT_SOUNDSET", FALSE);
    }

    float GetScreenAspectRatio()
    {
        float aspect = GRAPHICS::_GET_SCREEN_ASPECT_RATIO(FALSE);
        if (aspect >= 0.5f && aspect <= 4.0f)
            return aspect;

        int w = 0, h = 0;
        GRAPHICS::GET_SCREEN_RESOLUTION(&w, &h);
        if (w > 100 && h > 100)
        {
            float resAspect = static_cast<float>(w) / static_cast<float>(h);
            if (resAspect >= 0.5f && resAspect <= 4.0f)
                return resAspect;
        }
        return 16.0f / 9.0f;
    }

    void DrawRectNorm(float cx, float cy, float w, float h, int r, int g, int b, int a)
    {
        GRAPHICS::DRAW_RECT(cx, cy, w, h, r, g, b, a);
    }

    void DrawRectTopLeft(float xLeft, float yTop, float w, float h, int r, int g, int b, int a)
    {
        GRAPHICS::DRAW_RECT(xLeft + w * 0.5f, yTop + h * 0.5f, w, h, r, g, b, a);
    }

    void DrawMenuTextLeft(const char* text, float x, float y, float scale, int r, int g, int b, int a, bool outline)
    {
        UI::SET_TEXT_FONT(4);
        UI::SET_TEXT_SCALE(scale, scale);
        UI::SET_TEXT_COLOUR(r, g, b, a);
        UI::SET_TEXT_CENTRE(FALSE);
        UI::SET_TEXT_RIGHT_JUSTIFY(FALSE);
        UI::SET_TEXT_WRAP(0.0f, 1.0f);
        UI::SET_TEXT_DROPSHADOW(0, 0, 0, 0, 0);
        if (outline)
            UI::SET_TEXT_OUTLINE();
        UI::_SET_TEXT_ENTRY((char*)"STRING");
        UI::_ADD_TEXT_COMPONENT_STRING((char*)text);
        UI::_DRAW_TEXT(x, y);
    }

    void DrawMenuTextCentered(const char* text, float cx, float y, float scale, int r, int g, int b, int a, bool outline)
    {
        UI::SET_TEXT_FONT(4);
        UI::SET_TEXT_SCALE(scale, scale);
        UI::SET_TEXT_COLOUR(r, g, b, a);
        UI::SET_TEXT_RIGHT_JUSTIFY(FALSE);
        UI::SET_TEXT_CENTRE(TRUE);
        UI::SET_TEXT_WRAP(0.0f, 1.0f);
        UI::SET_TEXT_DROPSHADOW(0, 0, 0, 0, 0);
        if (outline)
            UI::SET_TEXT_OUTLINE();
        UI::_SET_TEXT_ENTRY((char*)"STRING");
        UI::_ADD_TEXT_COMPONENT_STRING((char*)text);
        UI::_DRAW_TEXT(cx, y);
    }

    void DrawMenuTextRight(const char* text, float xLeftBound, float xRight, float y, float scale, int r, int g, int b, int a, bool outline)
    {
        UI::SET_TEXT_FONT(4);
        UI::SET_TEXT_SCALE(scale, scale);
        UI::SET_TEXT_COLOUR(r, g, b, a);
        UI::SET_TEXT_CENTRE(FALSE);
        UI::SET_TEXT_RIGHT_JUSTIFY(TRUE);
        UI::SET_TEXT_WRAP(xLeftBound, xRight);
        UI::SET_TEXT_DROPSHADOW(0, 0, 0, 0, 0);
        if (outline)
            UI::SET_TEXT_OUTLINE();
        UI::_SET_TEXT_ENTRY((char*)"STRING");
        UI::_ADD_TEXT_COMPONENT_STRING((char*)text);
        UI::_DRAW_TEXT(xRight, y);
        UI::SET_TEXT_RIGHT_JUSTIFY(FALSE);
        UI::SET_TEXT_WRAP(0.0f, 1.0f);
    }

    void DrawOutlinedRect(float cx, float cy, float w, float h, float aspect, int r, int g, int b, int a)
    {
        constexpr float padY = 0.0018f;
        float padX = padY / aspect;
        DrawRectNorm(cx, cy, w + padX, h + padY, 0, 0, 0, 210);
        DrawRectNorm(cx, cy, w, h, r, g, b, a);
    }

    void DrawRing(float radiusY, float thicknessY, float aspect, int r, int g, int b, int a)
    {
        constexpr float padY = 0.0018f;
        constexpr double twoPi = 3.14159265358979323846 * 2.0;

        for (int i = 0; i < kCircleSegments; ++i)
        {
            double angle = (twoPi * i) / kCircleSegments;
            float cx = 0.5f + static_cast<float>(std::cos(angle) * radiusY / aspect);
            float cy = 0.5f + static_cast<float>(std::sin(angle) * radiusY);
            DrawRectNorm(cx, cy, (thicknessY + padY) / aspect, thicknessY + padY, 0, 0, 0, 210);
        }

        for (int i = 0; i < kCircleSegments; ++i)
        {
            double angle = (twoPi * i) / kCircleSegments;
            float cx = 0.5f + static_cast<float>(std::cos(angle) * radiusY / aspect);
            float cy = 0.5f + static_cast<float>(std::sin(angle) * radiusY);
            DrawRectNorm(cx, cy, thicknessY / aspect, thicknessY, r, g, b, a);
        }
    }

    void DrawPlusLines(float gapY, float lenY, float thickY, float aspect, int r, int g, int b, int a)
    {
        float halfLenY = lenY * 0.5f;
        float offsetY = gapY + halfLenY;
        float offsetX = offsetY / aspect;

        DrawOutlinedRect(0.5f, 0.5f - offsetY, thickY / aspect, lenY, aspect, r, g, b, a);
        DrawOutlinedRect(0.5f, 0.5f + offsetY, thickY / aspect, lenY, aspect, r, g, b, a);
        DrawOutlinedRect(0.5f - offsetX, 0.5f, lenY / aspect, thickY, aspect, r, g, b, a);
        DrawOutlinedRect(0.5f + offsetX, 0.5f, lenY / aspect, thickY, aspect, r, g, b, a);
    }

    bool IsHoldingWeaponOrAiming(Player playerId, Ped playerPed)
    {
        if (PLAYER::IS_PLAYER_FREE_AIMING(playerId) || PLAYER::IS_PLAYER_TARGETTING_ANYTHING(playerId))
            return true;

        if ((GetAsyncKeyState(VK_RBUTTON) & 0x8000) != 0)
            return true;

        Hash selWeapon = WEAPON::GET_SELECTED_PED_WEAPON(playerPed);
        if (!IsNonFirearmWeapon(selWeapon))
            return true;

        if (WEAPON::IS_PED_WEAPON_READY_TO_SHOOT(playerPed) && !IsNonFirearmWeapon(selWeapon))
            return true;

        return false;
    }

    void DrawGreenCrosshair(Player playerId, Ped playerPed)
    {
        if (g_CrosshairStyle == 3)
            return;

        if (!IsHoldingWeaponOrAiming(playerId, playerPed))
            return;

        float aspect = GetScreenAspectRatio();
        constexpr int r = 0;
        constexpr int g = 255;
        constexpr int b = 65;
        constexpr int a = 255;

        if (g_CrosshairStyle == 0)
        {
            DrawRing(0.024f, 0.0042f, aspect, r, g, b, a);
        }
        else if (g_CrosshairStyle == 1)
        {
            DrawPlusLines(0.0085f, 0.019f, 0.0042f, aspect, r, g, b, a);
        }
        else if (g_CrosshairStyle == 2)
        {
            DrawRing(0.022f, 0.0038f, aspect, r, g, b, a);
            DrawPlusLines(0.022f, 0.014f, 0.0038f, aspect, r, g, b, a);
        }
    }

    void SetVehicleInvincibleSafe(Vehicle veh, bool enable)
    {
        if (!veh || !ENTITY::DOES_ENTITY_EXIST(veh))
            return;

        ENTITY::SET_ENTITY_INVINCIBLE(veh, enable ? TRUE : FALSE);
        ENTITY::SET_ENTITY_PROOFS(
            veh,
            enable ? TRUE : FALSE,
            enable ? TRUE : FALSE,
            enable ? TRUE : FALSE,
            enable ? TRUE : FALSE,
            enable ? TRUE : FALSE,
            enable ? TRUE : FALSE,
            enable ? TRUE : FALSE,
            enable ? TRUE : FALSE
        );
        VEHICLE::SET_VEHICLE_TYRES_CAN_BURST(veh, enable ? FALSE : TRUE);
        VEHICLE::SET_VEHICLE_CAN_BE_VISIBLY_DAMAGED(veh, enable ? FALSE : TRUE);
    }

    void ApplyGodAndAmmoState(Player playerId, Ped playerPed, bool enable)
    {
        PLAYER::SET_PLAYER_INVINCIBLE(playerId, enable ? TRUE : FALSE);

        if (ENTITY::DOES_ENTITY_EXIST(playerPed))
        {
            ENTITY::SET_ENTITY_INVINCIBLE(playerPed, enable ? TRUE : FALSE);
            ENTITY::SET_ENTITY_PROOFS(
                playerPed,
                enable ? TRUE : FALSE,
                enable ? TRUE : FALSE,
                enable ? TRUE : FALSE,
                enable ? TRUE : FALSE,
                enable ? TRUE : FALSE,
                enable ? TRUE : FALSE,
                enable ? TRUE : FALSE,
                enable ? TRUE : FALSE
            );

            if (enable && !ENTITY::IS_ENTITY_DEAD(playerPed))
            {
                int maxHp = PED::GET_PED_MAX_HEALTH(playerPed);
                if (maxHp <= 0)
                    maxHp = ENTITY::GET_ENTITY_MAX_HEALTH(playerPed);
                if (maxHp > 0 && ENTITY::GET_ENTITY_HEALTH(playerPed) < maxHp)
                    ENTITY::SET_ENTITY_HEALTH(playerPed, maxHp);

                if (PED::GET_PED_ARMOUR(playerPed) < 100)
                    PED::SET_PED_ARMOUR(playerPed, 100);

                PLAYER::SPECIAL_ABILITY_FILL_METER(playerId, TRUE);
            }

            Vehicle curVeh = 0;
            if (PED::IS_PED_IN_ANY_VEHICLE(playerPed, FALSE))
                curVeh = PED::GET_VEHICLE_PED_IS_IN(playerPed, FALSE);

            if (g_LastGodVehicle != 0 && (!enable || g_LastGodVehicle != curVeh))
            {
                SetVehicleInvincibleSafe(g_LastGodVehicle, false);
                g_LastGodVehicle = 0;
            }

            if (enable && curVeh != 0)
            {
                SetVehicleInvincibleSafe(curVeh, true);
                g_LastGodVehicle = curVeh;
            }

            WEAPON::SET_PED_INFINITE_AMMO_CLIP(playerPed, g_InfiniteClipEnabled ? TRUE : FALSE);
            Hash curWeapon = WEAPON::GET_SELECTED_PED_WEAPON(playerPed);
            if (!IsNonFirearmWeapon(curWeapon))
            {
                WEAPON::SET_PED_INFINITE_AMMO(playerPed, enable ? TRUE : FALSE, curWeapon);
            }
        }
    }

    void MaintainInfiniteClip(Ped playerPed)
    {
        WEAPON::SET_PED_INFINITE_AMMO_CLIP(playerPed, TRUE);

        Hash curWeapon = WEAPON::GET_SELECTED_PED_WEAPON(playerPed);
        if (IsNonFirearmWeapon(curWeapon))
            return;

        WEAPON::SET_PED_INFINITE_AMMO(playerPed, TRUE, curWeapon);

        int maxClip = WEAPON::GET_MAX_AMMO_IN_CLIP(playerPed, curWeapon, TRUE);
        if (maxClip > 0)
        {
            int curClip = 0;
            if (WEAPON::GET_AMMO_IN_CLIP(playerPed, curWeapon, &curClip) && curClip < maxClip)
            {
                WEAPON::SET_AMMO_IN_CLIP(playerPed, curWeapon, maxClip);
            }
        }
    }

    void GiveAllStoryWeapons(Ped playerPed)
    {
        if (!ENTITY::DOES_ENTITY_EXIST(playerPed) || ENTITY::IS_ENTITY_DEAD(playerPed))
            return;

        for (int i = 0; i < (int)(sizeof(kStoryWeapons) / sizeof(kStoryWeapons[0])); ++i)
        {
            Hash wHash = GAMEPLAY::GET_HASH_KEY((char*)kStoryWeapons[i]);
            if (wHash == 0)
                continue;

            if (!WEAPON::HAS_PED_GOT_WEAPON(playerPed, wHash, FALSE))
            {
                WEAPON::GIVE_WEAPON_TO_PED(playerPed, wHash, 9999, FALSE, FALSE);
            }
            else
            {
                WEAPON::SET_PED_AMMO(playerPed, wHash, 9999);
            }

            if (g_InfiniteClipEnabled)
            {
                WEAPON::SET_PED_INFINITE_AMMO(playerPed, TRUE, wHash);
            }
        }

        PED::SET_PED_ARMOUR(playerPed, 100);
        ShowStatus("~g~[SadoMOD] Tum Hikaye Silahlari, Mermiler ve Zirh Verildi!");
    }

    void HealPlayerAndFixVehicle(Ped playerPed)
    {
        if (!ENTITY::DOES_ENTITY_EXIST(playerPed) || ENTITY::IS_ENTITY_DEAD(playerPed))
            return;

        int maxHp = PED::GET_PED_MAX_HEALTH(playerPed);
        if (maxHp <= 0)
            maxHp = ENTITY::GET_ENTITY_MAX_HEALTH(playerPed);
        if (maxHp > 0)
            ENTITY::SET_ENTITY_HEALTH(playerPed, maxHp);

        PED::SET_PED_ARMOUR(playerPed, 100);

        if (PED::IS_PED_IN_ANY_VEHICLE(playerPed, FALSE))
        {
            Vehicle veh = PED::GET_VEHICLE_PED_IS_IN(playerPed, FALSE);
            if (veh && ENTITY::DOES_ENTITY_EXIST(veh))
            {
                VEHICLE::SET_VEHICLE_FIXED(veh);
                VEHICLE::SET_VEHICLE_DIRT_LEVEL(veh, 0.0f);
            }
        }

        ShowStatus("~g~[SadoMOD] Can, Zirh ve Arac Yenilendi!");
    }

    bool IsHostileEnemy(Ped ped, Ped playerPed, Hash playerGroup, int wantedLevel)
    {
        if (PED::IS_PED_IN_COMBAT(ped, playerPed))
            return true;

        int rel = PED::GET_RELATIONSHIP_BETWEEN_PEDS(ped, playerPed);
        if (rel == 5) // Hate
            return true;

        if (wantedLevel > 0)
        {
            int pedType = PED::GET_PED_TYPE(ped);
            // 6 = COP, 27 = SWAT, 29 = ARMY
            if (pedType == 6 || pedType == 27 || pedType == 29)
                return true;
        }

        if ((PED::IS_PED_IN_COMBAT(ped, 0) || PED::IS_PED_SHOOTING(ped)) &&
            rel != 0 && rel != 1 && rel != 2) // Companion / Respect / Like degilse
        {
            if (PED::GET_PED_RELATIONSHIP_GROUP_HASH(ped) != playerGroup)
                return true;
        }

        return false;
    }

    void ScanEnemies(Player playerId, Ped playerPed)
    {
        g_CachedEnemies.clear();

        int peds[kMaxWorldPeds] = {};
        int count = worldGetAllPeds(peds, kMaxWorldPeds);
        if (count <= 0)
            return;

        Vec3 playerPos = ToVec3(ENTITY::GET_ENTITY_COORDS(playerPed, TRUE));
        Hash playerGroup = PED::GET_PED_RELATIONSHIP_GROUP_HASH(playerPed);
        int wantedLevel = PLAYER::GET_PLAYER_WANTED_LEVEL(playerId);
        float maxDistSq = kMaxDistance * kMaxDistance;

        for (int i = 0; i < count; ++i)
        {
            Ped ped = peds[i];
            if (!ped || ped == playerPed)
                continue;

            if (!ENTITY::DOES_ENTITY_EXIST(ped) || ENTITY::IS_ENTITY_DEAD(ped))
                continue;

            if (PED::IS_PED_A_PLAYER(ped) || !PED::IS_PED_HUMAN(ped))
                continue;

            Vec3 pedPos = ToVec3(ENTITY::GET_ENTITY_COORDS(ped, TRUE));
            float distSq = DistanceSq(playerPos, pedPos);
            if (distSq > maxDistSq)
                continue;

            if (IsHostileEnemy(ped, playerPed, playerGroup, wantedLevel))
            {
                g_CachedEnemies.push_back(CachedEnemy{ ped, distSq });
            }
        }

        std::sort(g_CachedEnemies.begin(), g_CachedEnemies.end(), [](const CachedEnemy& a, const CachedEnemy& b) {
            return a.distSq < b.distSq;
        });
    }

    Vec3 GetBonePosSafe(Ped enemy, int boneId, const Vec3& fallbackPos)
    {
        Vec3 p = ToVec3(PED::GET_PED_BONE_COORDS(enemy, boneId, 0.0f, 0.0f, 0.0f));
        if ((p.x == 0.0f && p.y == 0.0f && p.z == 0.0f) || Distance3D(p, fallbackPos) > 2.2f)
            return fallbackPos;
        return p;
    }

    void DrawBodySphere(const Vec3& pos, float sx, float sy, float sz, int r, int g, int b, int a)
    {
        GRAPHICS::DRAW_MARKER(
            28, // DebugSphere (scale = cap)
            pos.x, pos.y, pos.z,
            0.0f, 0.0f, 0.0f,
            0.0f, 0.0f, 0.0f,
            sx, sy, sz,
            r, g, b, a,
            FALSE, FALSE, 2, FALSE, nullptr, nullptr, FALSE
        );
    }

    void DrawEnemyCylinder(const Vec3& basePos)
    {
        GRAPHICS::DRAW_MARKER(
            1, // Dikey Silindir
            basePos.x, basePos.y, basePos.z - 0.95f,
            0.0f, 0.0f, 0.0f,
            0.0f, 0.0f, 0.0f,
            0.85f, 0.85f, 1.95f,
            255, 10, 10, 195,
            FALSE, FALSE, 2, FALSE, nullptr, nullptr, FALSE
        );
        GRAPHICS::DRAW_LIGHT_WITH_RANGE(basePos.x, basePos.y, basePos.z + 0.5f, 255, 15, 15, 4.5f, 12.0f);
    }

    void DrawEnemyVisual(Ped enemy, int rankIndex, float dist)
    {
        Vec3 basePos = ToVec3(ENTITY::GET_ENTITY_COORDS(enemy, TRUE));

        if (g_VisualMode == 3)
        {
            DrawEnemyCylinder(basePos);
            return;
        }

        Vec3 head = GetBonePosSafe(enemy, kBoneHead, Vec3{ basePos.x, basePos.y, basePos.z + 0.68f });
        Vec3 chest = GetBonePosSafe(enemy, kBoneSpine3, Vec3{ basePos.x, basePos.y, basePos.z + 0.35f });

        if (g_VisualMode == 2)
        {
            GRAPHICS::DRAW_LIGHT_WITH_RANGE(chest.x, chest.y, chest.z, 255, 12, 12, 4.5f, 20.0f);
            GRAPHICS::DRAW_LIGHT_WITH_RANGE(head.x, head.y, head.z, 255, 20, 20, 2.5f, 14.0f);
            DrawBodySphere(head, 0.22f, 0.22f, 0.24f, 255, 25, 20, 175);
            return;
        }

        // Mod 0 = Normal Vucut Sekli (s = 0.72), Mod 1 = Buyuk / Parlak Vucut (s = 1.05)
        float s = (g_VisualMode == 1) ? 1.05f : 0.72f;
        int bodyA = (g_VisualMode == 1) ? 215 : 175;
        int headA = (g_VisualMode == 1) ? 240 : 215;

        Vec3 pelvis = GetBonePosSafe(enemy, kBonePelvis, basePos);

        if (dist > 105.0f || rankIndex >= 16)
        {
            DrawBodySphere(head,   0.34f * s, 0.34f * s, 0.34f * s, 255, 35, 18, headA);
            DrawBodySphere(chest,  0.42f * s, 0.36f * s, 0.42f * s, 255, 12, 12, bodyA);
            DrawBodySphere(pelvis, 0.38f * s, 0.32f * s, 0.36f * s, 255, 12, 12, bodyA);
            GRAPHICS::DRAW_LIGHT_WITH_RANGE(chest.x, chest.y, chest.z, 255, 15, 15, 3.8f, 14.0f);
            return;
        }

        if (dist > 55.0f || rankIndex >= 10)
        {
            Vec3 lFore = GetBonePosSafe(enemy, kBoneLForearm, chest);
            Vec3 rFore = GetBonePosSafe(enemy, kBoneRForearm, chest);
            Vec3 lCalf = GetBonePosSafe(enemy, kBoneLCalf, pelvis);
            Vec3 rCalf = GetBonePosSafe(enemy, kBoneRCalf, pelvis);

            DrawBodySphere(head,   0.29f * s, 0.29f * s, 0.30f * s, 255, 35, 18, headA);
            DrawBodySphere(chest,  0.38f * s, 0.32f * s, 0.36f * s, 255, 12, 12, bodyA);
            DrawBodySphere(pelvis, 0.34f * s, 0.28f * s, 0.32f * s, 255, 12, 12, bodyA);
            DrawBodySphere(lFore,  0.18f * s, 0.18f * s, 0.18f * s, 255, 12, 12, bodyA);
            DrawBodySphere(rFore,  0.18f * s, 0.18f * s, 0.18f * s, 255, 12, 12, bodyA);
            DrawBodySphere(lCalf,  0.20f * s, 0.20f * s, 0.20f * s, 255, 12, 12, bodyA);
            DrawBodySphere(rCalf,  0.20f * s, 0.20f * s, 0.20f * s, 255, 12, 12, bodyA);
            GRAPHICS::DRAW_LIGHT_WITH_RANGE(chest.x, chest.y, chest.z, 255, 15, 15, 3.8f, 14.0f);
            return;
        }

        // Yakin mesafe: tam eklemli insan vucut silueti
        Vec3 spine1 = GetBonePosSafe(enemy, kBoneSpine1, LerpVec(pelvis, chest, 0.45f));

        Vec3 lUpper   = GetBonePosSafe(enemy, kBoneLUpperArm, chest);
        Vec3 lForearm = GetBonePosSafe(enemy, kBoneLForearm, lUpper);
        Vec3 lHand    = GetBonePosSafe(enemy, kBoneLHand, lForearm);

        Vec3 rUpper   = GetBonePosSafe(enemy, kBoneRUpperArm, chest);
        Vec3 rForearm = GetBonePosSafe(enemy, kBoneRForearm, rUpper);
        Vec3 rHand    = GetBonePosSafe(enemy, kBoneRHand, rForearm);

        Vec3 lThigh = GetBonePosSafe(enemy, kBoneLThigh, pelvis);
        Vec3 lCalf  = GetBonePosSafe(enemy, kBoneLCalf, lThigh);
        Vec3 lFoot  = GetBonePosSafe(enemy, kBoneLFoot, lCalf);

        Vec3 rThigh = GetBonePosSafe(enemy, kBoneRThigh, pelvis);
        Vec3 rCalf  = GetBonePosSafe(enemy, kBoneRCalf, rThigh);
        Vec3 rFoot  = GetBonePosSafe(enemy, kBoneRFoot, rCalf);

        // Kafa & Govde
        DrawBodySphere(head,   0.25f * s, 0.25f * s, 0.27f * s, 255, 35, 18, headA);
        DrawBodySphere(chest,  0.36f * s, 0.28f * s, 0.30f * s, 255, 12, 12, bodyA);
        DrawBodySphere(spine1, 0.31f * s, 0.25f * s, 0.28f * s, 255, 12, 12, bodyA);
        DrawBodySphere(pelvis, 0.32f * s, 0.25f * s, 0.25f * s, 255, 12, 12, bodyA);

        // Sol kol
        DrawBodySphere(lUpper, 0.16f * s, 0.16f * s, 0.16f * s, 255, 12, 12, bodyA);
        if (dist <= 35.0f)
            DrawBodySphere(LerpVec(lUpper, lForearm, 0.5f), 0.145f * s, 0.145f * s, 0.145f * s, 255, 12, 12, bodyA);
        DrawBodySphere(lForearm, 0.14f * s, 0.14f * s, 0.14f * s, 255, 12, 12, bodyA);
        DrawBodySphere(LerpVec(lForearm, lHand, 0.55f), 0.12f * s, 0.12f * s, 0.12f * s, 255, 12, 12, bodyA);

        // Sag kol
        DrawBodySphere(rUpper, 0.16f * s, 0.16f * s, 0.16f * s, 255, 12, 12, bodyA);
        if (dist <= 35.0f)
            DrawBodySphere(LerpVec(rUpper, rForearm, 0.5f), 0.145f * s, 0.145f * s, 0.145f * s, 255, 12, 12, bodyA);
        DrawBodySphere(rForearm, 0.14f * s, 0.14f * s, 0.14f * s, 255, 12, 12, bodyA);
        DrawBodySphere(LerpVec(rForearm, rHand, 0.55f), 0.12f * s, 0.12f * s, 0.12f * s, 255, 12, 12, bodyA);

        // Sol bacak
        DrawBodySphere(LerpVec(lThigh, lCalf, 0.38f), 0.19f * s, 0.19f * s, 0.21f * s, 255, 12, 12, bodyA);
        DrawBodySphere(lCalf, 0.16f * s, 0.16f * s, 0.18f * s, 255, 12, 12, bodyA);
        DrawBodySphere(LerpVec(lCalf, lFoot, 0.52f), 0.14f * s, 0.14f * s, 0.17f * s, 255, 12, 12, bodyA);
        if (dist <= 35.0f)
            DrawBodySphere(lFoot, 0.13f * s, 0.13f * s, 0.11f * s, 255, 12, 12, bodyA);

        // Sag bacak
        DrawBodySphere(LerpVec(rThigh, rCalf, 0.38f), 0.19f * s, 0.19f * s, 0.21f * s, 255, 12, 12, bodyA);
        DrawBodySphere(rCalf, 0.16f * s, 0.16f * s, 0.18f * s, 255, 12, 12, bodyA);
        DrawBodySphere(LerpVec(rCalf, rFoot, 0.52f), 0.14f * s, 0.14f * s, 0.17f * s, 255, 12, 12, bodyA);
        if (dist <= 35.0f)
            DrawBodySphere(rFoot, 0.13f * s, 0.13f * s, 0.11f * s, 255, 12, 12, bodyA);

        GRAPHICS::DRAW_LIGHT_WITH_RANGE(chest.x, chest.y, chest.z, 255, 15, 15, 3.8f, 14.0f);
    }

    void RestoreFlyEntity()
    {
        if (g_LastFlyEntity != 0 && ENTITY::DOES_ENTITY_EXIST(g_LastFlyEntity))
        {
            ENTITY::FREEZE_ENTITY_POSITION(g_LastFlyEntity, FALSE);
            ENTITY::SET_ENTITY_COLLISION(g_LastFlyEntity, TRUE, TRUE);
            ENTITY::SET_ENTITY_VELOCITY(g_LastFlyEntity, 0.0f, 0.0f, 0.0f);
        }
        g_LastFlyEntity = 0;
    }

    float GetFrameDeltaSeconds()
    {
        if (g_QpcFreq.QuadPart == 0)
        {
            QueryPerformanceFrequency(&g_QpcFreq);
            QueryPerformanceCounter(&g_LastFrameQpc);
            return 0.016f;
        }
        LARGE_INTEGER nowQpc{};
        QueryPerformanceCounter(&nowQpc);
        double dt = static_cast<double>(nowQpc.QuadPart - g_LastFrameQpc.QuadPart) / static_cast<double>(g_QpcFreq.QuadPart);
        g_LastFrameQpc = nowQpc;
        if (dt < 0.001) dt = 0.001;
        if (dt > 0.05)  dt = 0.05;
        return static_cast<float>(dt);
    }

    void UpdateFlyMode(Ped playerPed, float dt)
    {
        if (!g_FlyModeEnabled || !ENTITY::DOES_ENTITY_EXIST(playerPed) || ENTITY::IS_ENTITY_DEAD(playerPed))
        {
            RestoreFlyEntity();
            return;
        }

        Entity target = playerPed;
        if (PED::IS_PED_IN_ANY_VEHICLE(playerPed, FALSE))
        {
            Vehicle veh = PED::GET_VEHICLE_PED_IS_IN(playerPed, FALSE);
            if (veh && ENTITY::DOES_ENTITY_EXIST(veh))
                target = veh;
        }

        if (g_LastFlyEntity != 0 && g_LastFlyEntity != target)
        {
            RestoreFlyEntity();
        }
        g_LastFlyEntity = target;

        ENTITY::FREEZE_ENTITY_POSITION(target, TRUE);
        ENTITY::SET_ENTITY_COLLISION(target, FALSE, TRUE);

        // Ucarken ziplama/egilme aksiyonlarini engelle
        CONTROLS::DISABLE_CONTROL_ACTION(0, 22, TRUE); // Jump (Space)
        CONTROLS::DISABLE_CONTROL_ACTION(0, 36, TRUE); // Duck (Ctrl)

        if (g_MenuOpen)
            return;

        Vec3 camRot = ToVec3(CAM::GET_GAMEPLAY_CAM_ROT(2));
        constexpr float kDegToRad = 3.14159265358979323846f / 180.0f;
        float pitch = camRot.x * kDegToRad;
        float yaw   = camRot.z * kDegToRad;

        Vec3 fwd{
            -std::sin(yaw) * std::cos(pitch),
             std::cos(yaw) * std::cos(pitch),
             std::sin(pitch)
        };
        Vec3 right{
            std::cos(yaw),
            std::sin(yaw),
            0.0f
        };

        float moveFwd = 0.0f;
        float moveRight = 0.0f;
        float moveUp = 0.0f;

        if ((GetAsyncKeyState('W') & 0x8000) != 0 || CONTROLS::IS_CONTROL_PRESSED(0, 32))
            moveFwd += 1.0f;
        if ((GetAsyncKeyState('S') & 0x8000) != 0 || CONTROLS::IS_CONTROL_PRESSED(0, 33))
            moveFwd -= 1.0f;
        if ((GetAsyncKeyState('D') & 0x8000) != 0 || CONTROLS::IS_CONTROL_PRESSED(0, 35))
            moveRight += 1.0f;
        if ((GetAsyncKeyState('A') & 0x8000) != 0 || CONTROLS::IS_CONTROL_PRESSED(0, 34))
            moveRight -= 1.0f;
        if ((GetAsyncKeyState(VK_SPACE) & 0x8000) != 0 || (GetAsyncKeyState('E') & 0x8000) != 0 ||
            (GetAsyncKeyState(VK_PRIOR) & 0x8000) != 0 || CONTROLS::IS_DISABLED_CONTROL_PRESSED(0, 22))
            moveUp += 1.0f;
        if ((GetAsyncKeyState(VK_LCONTROL) & 0x8000) != 0 || (GetAsyncKeyState('Q') & 0x8000) != 0 ||
            (GetAsyncKeyState('C') & 0x8000) != 0 || (GetAsyncKeyState(VK_NEXT) & 0x8000) != 0 ||
            CONTROLS::IS_DISABLED_CONTROL_PRESSED(0, 36))
            moveUp -= 1.0f;

        static constexpr float kFlySpeeds[4] = { 18.0f, 45.0f, 110.0f, 240.0f };
        float speed = kFlySpeeds[(g_FlySpeedIndex >= 0 && g_FlySpeedIndex < 4) ? g_FlySpeedIndex : 1];
        if ((GetAsyncKeyState(VK_SHIFT) & 0x8000) != 0)
            speed *= 2.5f;

        ENTITY::SET_ENTITY_HEADING(target, camRot.z);

        if (moveFwd != 0.0f || moveRight != 0.0f || moveUp != 0.0f)
        {
            Vec3 pos = ToVec3(ENTITY::GET_ENTITY_COORDS(target, FALSE));
            float step = speed * dt;
            pos.x += (fwd.x * moveFwd + right.x * moveRight) * step;
            pos.y += (fwd.y * moveFwd + right.y * moveRight) * step;
            pos.z += (fwd.z * moveFwd + moveUp) * step;
            ENTITY::SET_ENTITY_COORDS_NO_OFFSET(target, pos.x, pos.y, pos.z, TRUE, TRUE, TRUE);
        }
    }

    struct Gta5VehDef {
        const char* model;
        const char* label;
        int cat;
        bool isAirOrBoat;
    };

    static const Gta5VehDef kGta5Vehicles[] = {
        // 0: Super & Hizli
        { "zentorno",  "Pegassi Zentorno",          0, false },
        { "t20",       "Progen T20",                0, false },
        { "adder",     "Truffade Adder",            0, false },
        { "osiris",    "Pegassi Osiris",            0, false },
        { "turismor",  "Grotti Turismo R",          0, false },
        { "entityxf",  "Overflod Entity XF",        0, false },
        { "nero",      "Truffade Nero",             0, false },
        { "vagner",    "Dewbauchee Vagner",         0, false },
        { "krieger",   "Benefactor Krieger",        0, false },
        { "emerus",    "Progen Emerus",             0, false },
        { "ignus",     "Pegassi Ignus",             0, false },
        { "deveste",   "Principe Deveste Eight",    0, false },
        { "thrax",     "Truffade Thrax",            0, false },
        { "xa21",      "Ocelot XA-21",              0, false },
        // 1: Spor & Klasik
        { "kuruma2",   "Karin Kuruma (Zirhli)",     1, false },
        { "elegy",     "Annis Elegy Retro",         1, false },
        { "jester",    "Dinka Jester",              1, false },
        { "banshee2",  "Bravado Banshee 900R",      1, false },
        { "comet2",    "Pfister Comet",             1, false },
        { "buffalo2",  "Bravado Buffalo S",         1, false },
        { "pariah",    "Ocelot Pariah",             1, false },
        { "italigto",  "Grotti Itali GTO",          1, false },
        { "sultanrs",  "Karin Sultan RS",           1, false },
        { "massacro",  "Dewbauchee Massacro",       1, false },
        { "dukes2",    "Imponte Duke O'Death",      1, false },
        { "dominator", "Vapid Dominator",           1, false },
        // 2: Motosiklet & ATV
        { "bati",      "Pegassi Bati 801",          2, false },
        { "hakuchou",  "Shitzu Hakuchou",           2, false },
        { "hakuchou2", "Shitzu Hakuchou Drag",      2, false },
        { "shotaro",   "Nagasaki Shotaro",          2, false },
        { "oppressor", "Pegassi Oppressor",         2, false },
        { "sanchez",   "Maibatsu Sanchez",          2, false },
        { "bf400",     "Nagasaki BF400",            2, false },
        { "akuma",     "Dinka Akuma",               2, false },
        { "blazer",    "Nagasaki Blazer (ATV)",     2, false },
        { "faggio",    "Pegassi Faggio",            2, false },
        // 3: SUV & Arazi
        { "insurgent2","HVY Insurgent (Zirhli)",    3, false },
        { "dubsta3",   "Benefactor Dubsta 6x6",     3, false },
        { "sandking",  "Vapid Sandking XL",         3, false },
        { "baller3",   "Gallivanter Baller LE",     3, false },
        { "toros",     "Pegassi Toros",             3, false },
        { "trophytruck","Vapid Trophy Truck",       3, false },
        { "kamacho",   "Canis Kamacho",             3, false },
        { "caracara2", "Vapid Caracara 4x4",        3, false },
        { "mesa3",     "Canis Mesa (Arazi)",        3, false },
        // 4: Helikopter & Ucak
        { "buzzard",   "Nagasaki Buzzard",          4, true },
        { "frogger",   "Maibatsu Frogger",          4, true },
        { "maverick",  "Buckingham Maverick",       4, true },
        { "savage",    "Savage (Saldiri Heli)",     4, true },
        { "valkyrie",  "Buckingham Valkyrie",       4, true },
        { "akula",     "Akula (Gizli Heli)",        4, true },
        { "lazer",     "P-996 Lazer (Jet)",         4, true },
        { "hydra",     "Mammoth Hydra (Jet)",       4, true },
        { "besra",     "Western Besra",             4, true },
        { "luxor2",    "Buckingham Luxor Deluxe",   4, true },
        { "titan",     "Titan (Kargo Ucak)",        4, true },
        // 5: Zirhli, Polis & Tekne
        { "rhino",     "Rhino Tank",                5, false },
        { "khanjali",  "TM-02 Khanjali Tank",       5, false },
        { "police3",   "Polis Kruvazoru",           5, false },
        { "fbi2",      "FIB SUV",                   5, false },
        { "riot",      "SWAT Zirhli Arac",          5, false },
        { "dinghy",    "Nagasaki Dinghy (Tekne)",   5, true },
        { "jetmax",    "Shitzu Jetmax (Tekne)",     5, true },
        { "seashark",  "Speedophile Seashark",      5, true },
        { "submersible2","Kraken Denizalti",        5, true }
    };
    constexpr int kGta5VehCount = (int)(sizeof(kGta5Vehicles) / sizeof(kGta5Vehicles[0]));

    const char* Gta5VehCatName(int cat)
    {
        static const char* const names[6] = {
            "Super & Hizli",
            "Spor & Klasik",
            "Motosiklet & ATV",
            "SUV & Arazi",
            "Helikopter & Ucak",
            "Zirhli, Polis & Tekne"
        };
        return names[(cat >= 0 && cat < 6) ? cat : 0];
    }

    std::vector<int> GetGta5CatVehicleIndices(int cat)
    {
        std::vector<int> out;
        for (int i = 0; i < kGta5VehCount; ++i)
        {
            if (kGta5Vehicles[i].cat == cat)
                out.push_back(i);
        }
        return out;
    }

    void SpawnGta5Vehicle(int vehIdx, Ped playerPed)
    {
        if (vehIdx < 0 || vehIdx >= kGta5VehCount || !ENTITY::DOES_ENTITY_EXIST(playerPed))
            return;

        const Gta5VehDef& def = kGta5Vehicles[vehIdx];
        Hash model = GAMEPLAY::GET_HASH_KEY(const_cast<char*>(def.model));
        if (!STREAMING::IS_MODEL_IN_CDIMAGE(model) || !STREAMING::IS_MODEL_A_VEHICLE(model))
        {
            ShowStatus("~r~[SadoMOD] Arac modeli bulunamadi.");
            return;
        }

        STREAMING::REQUEST_MODEL(model);
        for (int t = 0; t < 100 && !STREAMING::HAS_MODEL_LOADED(model); ++t)
            WAIT(0);

        if (!STREAMING::HAS_MODEL_LOADED(model))
        {
            ShowStatus("~r~[SadoMOD] Arac yuklenemedi.");
            return;
        }

        if (g_LastSpawnedVehicle != 0 && ENTITY::DOES_ENTITY_EXIST(g_LastSpawnedVehicle))
        {
            if (!PED::IS_PED_IN_VEHICLE(playerPed, g_LastSpawnedVehicle, FALSE))
            {
                ENTITY::SET_ENTITY_AS_NO_LONGER_NEEDED(&g_LastSpawnedVehicle);
                g_LastSpawnedVehicle = 0;
            }
        }

        Vec3 pos = ToVec3(ENTITY::GET_ENTITY_COORDS(playerPed, TRUE));
        float heading = ENTITY::GET_ENTITY_HEADING(playerPed);
        float rad = heading * (3.14159265358979323846f / 180.0f);
        float dist = g_SpawnWarpIn ? 3.0f : 5.5f;
        float sx = pos.x - std::sin(rad) * dist;
        float sy = pos.y + std::cos(rad) * dist;
        float sz = pos.z + (def.isAirOrBoat ? 1.5f : 0.5f);

        Vehicle veh = VEHICLE::CREATE_VEHICLE(model, sx, sy, sz, heading, TRUE, FALSE);
        STREAMING::SET_MODEL_AS_NO_LONGER_NEEDED(model);

        if (!veh || !ENTITY::DOES_ENTITY_EXIST(veh))
        {
            ShowStatus("~r~[SadoMOD] Arac olusturulamadi.");
            return;
        }

        if (!def.isAirOrBoat && !g_FlyModeEnabled)
            VEHICLE::SET_VEHICLE_ON_GROUND_PROPERLY(veh);
        VEHICLE::SET_VEHICLE_ENGINE_ON(veh, TRUE, TRUE, FALSE);

        if (g_GodAndAmmoEnabled)
        {
            ENTITY::SET_ENTITY_INVINCIBLE(veh, TRUE);
            VEHICLE::SET_VEHICLE_CAN_BE_VISIBLY_DAMAGED(veh, FALSE);
            VEHICLE::SET_VEHICLE_TYRES_CAN_BURST(veh, FALSE);
        }

        if (g_SpawnWarpIn)
            PED::SET_PED_INTO_VEHICLE(playerPed, veh, -1);

        g_LastSpawnedVehicle = veh;
        char msg[128] = {};
        std::snprintf(msg, sizeof(msg), "~g~[SadoMOD] Arac Cagrildi: %s", def.label);
        ShowStatus(msg, 3200);
    }

    void ClampGta5MenuScroll(int& idx, int& scroll, int count)
    {
        int maxVis = (g_UiScaleIndex >= 2) ? 9 : kVisibleRows;
        if (idx < scroll)
            scroll = idx;
        else if (idx >= scroll + maxVis)
            scroll = idx - maxVis + 1;
        if (scroll < 0)
            scroll = 0;
        int maxScroll = std::max(0, count - maxVis);
        if (scroll > maxScroll)
            scroll = maxScroll;
    }

    void ActivateMenuItem(int index, int dir, Player playerId, Ped playerPed)
    {
        switch (index)
        {
        case 0:
            g_MarkersEnabled = !g_MarkersEnabled;
            break;
        case 1:
            g_VisualMode = (g_VisualMode + dir + 4) % 4;
            break;
        case 2:
            g_CrosshairStyle = (g_CrosshairStyle + dir + 4) % 4;
            break;
        case 3:
            if (dir > 0)
            {
                g_SubMenu = SUB_VEHICLE_SPAWNER;
                g_VehMenuIndex = 0;
                g_VehMenuScroll = 0;
            }
            return;
        case 4:
            g_GodAndAmmoEnabled = !g_GodAndAmmoEnabled;
            ApplyGodAndAmmoState(playerId, playerPed, g_GodAndAmmoEnabled);
            break;
        case 5:
            g_InfiniteClipEnabled = !g_InfiniteClipEnabled;
            if (ENTITY::DOES_ENTITY_EXIST(playerPed))
            {
                WEAPON::SET_PED_INFINITE_AMMO_CLIP(playerPed, g_InfiniteClipEnabled ? TRUE : FALSE);
                if (g_InfiniteClipEnabled)
                    MaintainInfiniteClip(playerPed);
            }
            break;
        case 6:
            g_NeverWantedEnabled = !g_NeverWantedEnabled;
            if (g_NeverWantedEnabled)
            {
                PLAYER::CLEAR_PLAYER_WANTED_LEVEL(playerId);
                PLAYER::SET_MAX_WANTED_LEVEL(0);
            }
            else
            {
                PLAYER::SET_MAX_WANTED_LEVEL(5);
            }
            break;
        case 7:
            g_FlyModeEnabled = !g_FlyModeEnabled;
            if (!g_FlyModeEnabled)
            {
                RestoreFlyEntity();
                ShowStatus("~y~[SadoMOD] Ucma Modu: KAPALI");
            }
            else
            {
                ShowStatus("~g~[SadoMOD] Ucma Modu ACIK! SPACE/E: Yukari | CTRL/Q/C: Asagi | SHIFT: Hiz", 4500);
            }
            break;
        case 8:
            g_FlySpeedIndex = (g_FlySpeedIndex + dir + 4) % 4;
            break;
        case 9:
            if (dir > 0)
                GiveAllStoryWeapons(playerPed);
            break;
        case 10:
            if (dir > 0)
                HealPlayerAndFixVehicle(playerPed);
            break;
        case 11:
            g_UiScaleIndex = (g_UiScaleIndex + dir + 4) % 4;
            ClampGta5MenuScroll(g_MenuIndex, g_MenuScroll, kMenuItemCount);
            break;
        default:
            break;
        }
    }

    void HandleMenuInput(Player playerId, Ped playerPed)
    {
        if (IsKeyJustUp(VK_F5))
        {
            g_MenuOpen = !g_MenuOpen;
            if (!g_MenuOpen)
                g_SubMenu = SUB_NONE;
            PlayMenuSound(g_MenuOpen ? "SELECT" : "BACK");
            return;
        }
        if (IsKeyJustUp(VK_F6))
        {
            ActivateMenuItem(7, 1, playerId, playerPed);
            PlayMenuSound(g_FlyModeEnabled ? "SELECT" : "BACK");
        }

        if (!g_MenuOpen)
            return;

        // Menu acikken telefon, duraklatma ve karakter secme gibi oyun kontrollerini engelle
        CONTROLS::DISABLE_CONTROL_ACTION(0, 27, TRUE);   // Phone
        CONTROLS::DISABLE_CONTROL_ACTION(0, 172, TRUE);  // PhoneUp
        CONTROLS::DISABLE_CONTROL_ACTION(0, 173, TRUE);  // PhoneDown
        CONTROLS::DISABLE_CONTROL_ACTION(0, 174, TRUE);  // PhoneLeft
        CONTROLS::DISABLE_CONTROL_ACTION(0, 175, TRUE);  // PhoneRight
        CONTROLS::DISABLE_CONTROL_ACTION(0, 176, TRUE);  // PhoneSelect
        CONTROLS::DISABLE_CONTROL_ACTION(0, 177, TRUE);  // PhoneCancel
        CONTROLS::DISABLE_CONTROL_ACTION(0, 19, TRUE);   // CharacterWheel
        CONTROLS::DISABLE_CONTROL_ACTION(0, 20, TRUE);   // MultiplayerInfo
        CONTROLS::DISABLE_CONTROL_ACTION(0, 199, TRUE);  // PauseMenu
        CONTROLS::DISABLE_CONTROL_ACTION(0, 200, TRUE);  // PauseMenuAlternate

        if (g_SubMenu == SUB_VEHICLE_SPAWNER)
        {
            std::vector<int> list = GetGta5CatVehicleIndices(g_VehCatIndex);
            int total = 2 + (int)list.size();

            if (IsKeyJustUp(VK_BACK) || IsKeyJustUp(VK_NUMPAD0) || IsKeyJustUp(VK_ESCAPE))
            {
                g_SubMenu = SUB_NONE;
                PlayMenuSound("BACK");
                return;
            }
            if (IsKeyJustUp(VK_UP) || IsKeyJustUp(VK_NUMPAD8))
            {
                g_VehMenuIndex = (g_VehMenuIndex - 1 + total) % total;
                ClampGta5MenuScroll(g_VehMenuIndex, g_VehMenuScroll, total);
                PlayMenuSound("NAV_UP_DOWN");
            }
            else if (IsKeyJustUp(VK_DOWN) || IsKeyJustUp(VK_NUMPAD2))
            {
                g_VehMenuIndex = (g_VehMenuIndex + 1) % total;
                ClampGta5MenuScroll(g_VehMenuIndex, g_VehMenuScroll, total);
                PlayMenuSound("NAV_UP_DOWN");
            }
            else if (IsKeyJustUp(VK_LEFT) || IsKeyJustUp(VK_NUMPAD4))
            {
                if (g_VehMenuIndex == 0)
                {
                    g_VehCatIndex = (g_VehCatIndex + 5) % 6;
                    PlayMenuSound("NAV_LEFT_RIGHT");
                }
                else if (g_VehMenuIndex == 1)
                {
                    g_SpawnWarpIn = !g_SpawnWarpIn;
                    PlayMenuSound("SELECT");
                }
            }
            else if (IsKeyJustUp(VK_RIGHT) || IsKeyJustUp(VK_NUMPAD6) || IsKeyJustUp(VK_RETURN) || IsKeyJustUp(VK_NUMPAD5))
            {
                if (g_VehMenuIndex == 0)
                {
                    g_VehCatIndex = (g_VehCatIndex + 1) % 6;
                    PlayMenuSound("NAV_LEFT_RIGHT");
                }
                else if (g_VehMenuIndex == 1)
                {
                    g_SpawnWarpIn = !g_SpawnWarpIn;
                    PlayMenuSound("SELECT");
                }
                else
                {
                    int idx = g_VehMenuIndex - 2;
                    if (idx >= 0 && idx < (int)list.size())
                    {
                        PlayMenuSound("SELECT");
                        SpawnGta5Vehicle(list[idx], playerPed);
                    }
                }
            }
            return;
        }

        if (IsKeyJustUp(VK_BACK) || IsKeyJustUp(VK_NUMPAD0) || IsKeyJustUp(VK_ESCAPE))
        {
            g_MenuOpen = false;
            g_SubMenu = SUB_NONE;
            PlayMenuSound("BACK");
            return;
        }

        if (IsKeyJustUp(VK_UP) || IsKeyJustUp(VK_NUMPAD8))
        {
            g_MenuIndex = (g_MenuIndex - 1 + kMenuItemCount) % kMenuItemCount;
            ClampGta5MenuScroll(g_MenuIndex, g_MenuScroll, kMenuItemCount);
            PlayMenuSound("NAV_UP_DOWN");
        }
        else if (IsKeyJustUp(VK_DOWN) || IsKeyJustUp(VK_NUMPAD2))
        {
            g_MenuIndex = (g_MenuIndex + 1) % kMenuItemCount;
            ClampGta5MenuScroll(g_MenuIndex, g_MenuScroll, kMenuItemCount);
            PlayMenuSound("NAV_UP_DOWN");
        }
        else if (IsKeyJustUp(VK_RETURN) || IsKeyJustUp(VK_NUMPAD5) || IsKeyJustUp(VK_RIGHT) || IsKeyJustUp(VK_NUMPAD6))
        {
            ActivateMenuItem(g_MenuIndex, 1, playerId, playerPed);
            PlayMenuSound("SELECT");
        }
        else if (IsKeyJustUp(VK_LEFT) || IsKeyJustUp(VK_NUMPAD4))
        {
            ActivateMenuItem(g_MenuIndex, -1, playerId, playerPed);
            PlayMenuSound("NAV_LEFT_RIGHT");
        }
    }

    void GetMenuItemDisplay(int index, const char** outLabel, char* outVal, size_t valCap, int* outValR, int* outValG, int* outValB, const char** outDesc)
    {
        auto setBoolStyle = [&](bool enabled) {
            std::snprintf(outVal, valCap, "%s", enabled ? "[ACIK]" : "[KAPALI]");
            if (enabled) { *outValR = 46; *outValG = 232; *outValB = 138; }
            else         { *outValR = 148; *outValG = 163; *outValB = 184; }
        };

        switch (index)
        {
        case 0:
            *outLabel = "3D Dusman Isaretci";
            *outDesc = "Yakindaki dusmanlari 3D kutu/iskelet ile isaretler.";
            setBoolStyle(g_MarkersEnabled);
            break;
        case 1:
            *outLabel = "Dusman Gorunumu";
            *outDesc = "Dusmanlarin ekranda nasil vurgulanacagini secer.";
            if (g_VisualMode == 0)      std::snprintf(outVal, valCap, "< Normal Vucut >");
            else if (g_VisualMode == 1) std::snprintf(outVal, valCap, "< Buyuk Parlak >");
            else if (g_VisualMode == 2) std::snprintf(outVal, valCap, "< Kirmizi Isik >");
            else                        std::snprintf(outVal, valCap, "< Silindir >");
            *outValR = 56; *outValG = 189; *outValB = 248;
            break;
        case 2:
            *outLabel = "Yesil Crosshair";
            *outDesc = "Ekran ortasinda yuksek kontrastli nisangah gosterir.";
            if (g_CrosshairStyle == 0)      std::snprintf(outVal, valCap, "< Daire >");
            else if (g_CrosshairStyle == 1) std::snprintf(outVal, valCap, "< Arti (+) >");
            else if (g_CrosshairStyle == 2) std::snprintf(outVal, valCap, "< Daire + Arti >");
            else                            std::snprintf(outVal, valCap, "< Kapali >");
            *outValR = 56; *outValG = 189; *outValB = 248;
            break;
        case 3:
            *outLabel = "Arac Cagir (60+ Arac)";
            *outDesc = "Super araba, motor, helikopter, jet veya tekne cagir.";
            std::snprintf(outVal, valCap, "AC >");
            *outValR = 0; *outValG = 229; *outValB = 153;
            break;
        case 4:
            *outLabel = "Olumsuzluk (Karakter+Arac)";
            *outDesc = "Karakter ve bindigin arac hasar almaz.";
            setBoolStyle(g_GodAndAmmoEnabled);
            break;
        case 5:
            *outLabel = "Sinirsiz Sarjor / Mermi";
            *outDesc = "Sarjor degistirmeden kesintisiz ates et.";
            setBoolStyle(g_InfiniteClipEnabled);
            break;
        case 6:
            *outLabel = "Polis / Aranma Yok";
            *outDesc = "Aranma yildizi cikmaz, polisler saldirmaz.";
            setBoolStyle(g_NeverWantedEnabled);
            break;
        case 7:
            *outLabel = "Ucma Modu (F6)";
            *outDesc = "SPACE/E: Yukari  |  CTRL/Q/C: Asagi  |  SHIFT: Hizli";
            setBoolStyle(g_FlyModeEnabled);
            break;
        case 8:
            *outLabel = "Ucma Hizi";
            *outDesc = "Serbest ucma modundaki hareket hizini ayarlar.";
            if (g_FlySpeedIndex == 0)      std::snprintf(outVal, valCap, "< Yavas >");
            else if (g_FlySpeedIndex == 1) std::snprintf(outVal, valCap, "< Normal >");
            else if (g_FlySpeedIndex == 2) std::snprintf(outVal, valCap, "< Hizli >");
            else                           std::snprintf(outVal, valCap, "< Cok Hizli >");
            *outValR = 56; *outValG = 189; *outValB = 248;
            break;
        case 9:
            *outLabel = "Tum Silahlari ve Zirhi Ver";
            *outDesc = "Tum hikaye silahlarini tam mermi ile verir.";
            std::snprintf(outVal, valCap, "[UYGULA]");
            *outValR = 251; *outValG = 191; *outValB = 36;
            break;
        case 10:
            *outLabel = "Can + Zirh + Arac Tamir";
            *outDesc = "Canini, zirhini ve aracini aninda yeniler.";
            std::snprintf(outVal, valCap, "[UYGULA]");
            *outValR = 251; *outValG = 191; *outValB = 36;
            break;
        case 11: {
            static const char* const scLabels[4] = { "< Kompakt >", "< Orta >", "< Buyuk >", "< Cok Buyuk >" };
            *outLabel = "Menu Boyutu";
            *outDesc = "Menu panelinin ve yazilarin boyutunu ayarlar.";
            std::snprintf(outVal, valCap, "%s", scLabels[(g_UiScaleIndex >= 0 && g_UiScaleIndex <= 3) ? g_UiScaleIndex : 1]);
            *outValR = 56; *outValG = 189; *outValB = 248;
            break;
        }
        default:
            *outLabel = "";
            *outDesc = "";
            outVal[0] = '\0';
            *outValR = 255; *outValG = 255; *outValB = 255;
            break;
        }
    }

    void GetVehMenuItemDisplay(int index, const std::vector<int>& list, const char** outLabel, char* outVal, size_t valCap, int* outValR, int* outValG, int* outValB, const char** outDesc)
    {
        if (index == 0)
        {
            *outLabel = "Kategori";
            *outDesc = "Sol / Sag ok ile arac kategorisini degistir.";
            std::snprintf(outVal, valCap, "< %s >", Gta5VehCatName(g_VehCatIndex));
            *outValR = 56; *outValG = 189; *outValB = 248;
            return;
        }
        if (index == 1)
        {
            *outLabel = "Cagirinca Icine Bin";
            *outDesc = "Acikken arac cagrildiginda dogrudan surucu koltuguna oturtur.";
            std::snprintf(outVal, valCap, "%s", g_SpawnWarpIn ? "[ACIK]" : "[KAPALI]");
            if (g_SpawnWarpIn) { *outValR = 46; *outValG = 232; *outValB = 138; }
            else               { *outValR = 148; *outValG = 163; *outValB = 184; }
            return;
        }
        int vpos = index - 2;
        if (vpos >= 0 && vpos < (int)list.size())
        {
            *outLabel = kGta5Vehicles[list[vpos]].label;
            *outDesc = "Enter veya Sag ok ile bu araci hemen cagir.";
            std::snprintf(outVal, valCap, "[CAGIR]");
            *outValR = 0; *outValG = 229; *outValB = 153;
            return;
        }
        *outLabel = "";
        *outDesc = "";
        outVal[0] = '\0';
        *outValR = 255; *outValG = 255; *outValB = 255;
    }

    void DrawFlyModeHud()
    {
        if (!g_FlyModeEnabled || g_MenuOpen)
            return;
        static const char* const kSpeedLabels[4] = { "Yavas", "Normal", "Hizli", "Cok Hizli" };
        char hud[192] = {};
        std::snprintf(hud, sizeof(hud),
            "UCMA MODU [%s]  |  Yuksel: SPACE / E / PgUp  |  Alcal: CTRL / Q / C  |  Hizli: SHIFT  |  F6: Kapat",
            kSpeedLabels[(g_FlySpeedIndex >= 0 && g_FlySpeedIndex < 4) ? g_FlySpeedIndex : 1]);
        constexpr float w = 0.64f;
        constexpr float h = 0.036f;
        constexpr float x = 0.50f - w * 0.5f;
        constexpr float y = 0.938f;
        DrawRectTopLeft(x + 0.002f, y + 0.002f, w, h, 0, 0, 0, 110);
        DrawRectTopLeft(x, y, w, h, 11, 15, 23, 232);
        DrawRectTopLeft(x, y, w, 0.0025f, 0, 229, 153, 255);
        DrawMenuTextCentered(hud, 0.50f, y + 0.007f, 0.34f, 230, 238, 248, 255, true);
    }

    void DrawAccessibleMenu()
    {
        if (!g_MenuOpen)
            return;

        static constexpr float kPanelW[4]  = { 0.370f, 0.430f, 0.490f, 0.550f };
        static constexpr float kHeaderH[4] = { 0.058f, 0.066f, 0.074f, 0.082f };
        static constexpr float kSubH[4]    = { 0.030f, 0.034f, 0.038f, 0.042f };
        static constexpr float kRowH[4]    = { 0.041f, 0.047f, 0.053f, 0.059f };
        static constexpr float kDescH[4]   = { 0.040f, 0.045f, 0.050f, 0.055f };
        static constexpr float kFooterH[4] = { 0.033f, 0.037f, 0.041f, 0.045f };
        static constexpr float kTitleSz[4] = { 0.58f,  0.65f,  0.72f,  0.80f  };
        static constexpr float kRowSz[4]   = { 0.42f,  0.48f,  0.54f,  0.60f  };
        static constexpr float kSmallSz[4] = { 0.32f,  0.36f,  0.40f,  0.45f  };

        int sc = (g_UiScaleIndex >= 0 && g_UiScaleIndex <= 3) ? g_UiScaleIndex : 1;
        int maxVis = (sc >= 2) ? 9 : kVisibleRows;

        bool isVeh = (g_SubMenu == SUB_VEHICLE_SPAWNER);
        std::vector<int> vehList;
        if (isVeh)
            vehList = GetGta5CatVehicleIndices(g_VehCatIndex);
        int totalItems = isVeh ? (2 + (int)vehList.size()) : kMenuItemCount;
        int curIndex = isVeh ? g_VehMenuIndex : g_MenuIndex;
        int curScroll = isVeh ? g_VehMenuScroll : g_MenuScroll;

        float panelW  = kPanelW[sc];
        float headerH = kHeaderH[sc];
        float subH    = kSubH[sc];
        float rowH    = kRowH[sc];
        float descH   = kDescH[sc];
        float footerH = kFooterH[sc];
        float titleSz = kTitleSz[sc];
        float rowSz   = kRowSz[sc];
        float smallSz = kSmallSz[sc];

        int visSlots = (totalItems < maxVis) ? totalItems : maxVis;
        float rowsTotalH = rowH * visSlots;
        float totalH = headerH + subH + rowsTotalH + descH + footerH;
        float xLeft = 0.50f - panelW * 0.5f;
        float xRight = xLeft + panelW;
        float headerY = (1.0f - totalH) * 0.46f;
        if (headerY < 0.05f) headerY = 0.05f;

        float aspect = GetScreenAspectRatio();
        float borderY = 0.0018f;
        float borderX = borderY / aspect;

        // Golge + koyu cam arka plan + ince cerceve
        DrawRectTopLeft(xLeft + borderX * 2.0f, headerY + borderY * 2.0f, panelW, totalH, 0, 0, 0, 115);
        DrawRectTopLeft(xLeft - borderX, headerY - borderY, panelW + borderX * 2.0f, totalH + borderY * 2.0f, 37, 51, 70, 232);
        DrawRectTopLeft(xLeft, headerY, panelW, totalH, 11, 15, 23, 238);

        // Iki tonlu koyu lacivert baslik + zumrut yesili alt cizgi
        DrawRectTopLeft(xLeft, headerY, panelW, headerH * 0.55f, 16, 32, 52, 255);
        DrawRectTopLeft(xLeft, headerY + headerH * 0.55f, panelW, headerH * 0.45f, 13, 25, 41, 255);
        DrawRectTopLeft(xLeft, headerY + headerH - 0.0025f, panelW, 0.0025f, 0, 229, 153, 255);
        DrawMenuTextLeft("SADOMOD V", xLeft + 0.012f, headerY + (headerH - 0.032f) * 0.42f, titleSz, 255, 255, 255, 255, true);
        DrawMenuTextRight("v1.2 | F5", xLeft, xRight - 0.012f, headerY + (headerH - 0.022f) * 0.48f, smallSz, 0, 229, 153, 255, true);

        // Alt baslik cubugu
        float subY = headerY + headerH;
        DrawRectTopLeft(xLeft, subY, panelW, subH, 9, 13, 20, 245);
        DrawMenuTextLeft(isVeh ? "ARAC CAGIRMA" : "ERISILEBILIRLIK YARDIMCISI",
            xLeft + 0.012f, subY + (subH - 0.018f) * 0.42f, smallSz, 140, 168, 200, 255, true);
        char counter[24] = {};
        std::snprintf(counter, sizeof(counter), "%d / %d", curIndex + 1, totalItems);
        DrawMenuTextRight(counter, xLeft, xRight - 0.012f, subY + (subH - 0.018f) * 0.42f, smallSz, 140, 168, 200, 255, true);

        // Satirlar
        float y = subY + subH;
        const char* activeDesc = "";
        for (int slot = 0; slot < visSlots; ++slot)
        {
            int i = curScroll + slot;
            if (i >= totalItems)
                break;

            bool selected = (i == curIndex);
            if (selected)
                DrawRectTopLeft(xLeft, y, panelW, rowH, 16, 62, 50, 240);
            else if ((slot % 2) == 0)
                DrawRectTopLeft(xLeft, y, panelW, rowH, 13, 19, 29, 232);
            else
                DrawRectTopLeft(xLeft, y, panelW, rowH, 17, 24, 36, 232);

            if (selected)
                DrawRectTopLeft(xLeft, y, 0.0032f, rowH, 0, 255, 136, 255);

            const char* label = "";
            const char* desc = "";
            char value[64] = {};
            int valR = 255, valG = 255, valB = 255;
            if (isVeh)
                GetVehMenuItemDisplay(i, vehList, &label, value, sizeof(value), &valR, &valG, &valB, &desc);
            else
                GetMenuItemDisplay(i, &label, value, sizeof(value), &valR, &valG, &valB, &desc);
            if (selected)
                activeDesc = desc;

            float textY = y + (rowH - 0.022f) * 0.40f;
            float rightPad = (totalItems > visSlots) ? 0.016f : 0.012f;
            DrawMenuTextLeft(label, xLeft + 0.012f, textY, rowSz,
                selected ? 255 : 216, selected ? 255 : 226, selected ? 255 : 240, 255, true);
            DrawMenuTextRight(value, xLeft, xRight - rightPad, textY, rowSz, valR, valG, valB, 255, true);

            DrawRectTopLeft(xLeft, y + rowH - 0.001f, panelW, 0.001f, 30, 41, 59, 155);
            y += rowH;
        }

        // Sag kaydirma cubugu
        if (totalItems > visSlots)
        {
            float sbW = 0.0028f;
            float sbX = xRight - 0.0045f;
            float sbY = subY + subH + 0.002f;
            float sbH = rowsTotalH - 0.004f;
            DrawRectTopLeft(sbX, sbY, sbW, sbH, 30, 41, 59, 150);
            float thumbFrac = (float)visSlots / (float)totalItems;
            float thumbH = (sbH * thumbFrac > 0.016f) ? (sbH * thumbFrac) : 0.016f;
            float maxScroll = (float)(totalItems - visSlots);
            float scrollFrac = (maxScroll > 0.0f) ? ((float)curScroll / maxScroll) : 0.0f;
            float thumbY = sbY + (sbH - thumbH) * scrollFrac;
            DrawRectTopLeft(sbX, thumbY, sbW, thumbH, 0, 229, 153, 220);
        }

        // Aciklama cubugu
        DrawRectTopLeft(xLeft, y, panelW, descH, 9, 13, 20, 245);
        DrawRectTopLeft(xLeft, y, panelW, 0.0012f, 37, 51, 70, 232);
        if (activeDesc && activeDesc[0] != '\0')
            DrawMenuTextLeft(activeDesc, xLeft + 0.012f, y + (descH - 0.018f) * 0.42f, smallSz, 203, 213, 225, 255, true);
        y += descH;

        // Alt bilgi cubugu
        DrawRectTopLeft(xLeft, y, panelW, footerH, 7, 10, 16, 250);
        DrawRectTopLeft(xLeft, y, panelW, 0.0012f, 30, 41, 59, 205);
        DrawMenuTextCentered(isVeh ? "Yukari/Asagi Sec  |  Enter Cagir  |  Backspace Geri  |  F5 Kapat"
                                   : "Yukari/Asagi Sec  |  Sag/Sol/Enter Degistir  |  ESC / F5 Kapat",
            xLeft + panelW * 0.5f, y + (footerH - 0.018f) * 0.42f, smallSz, 148, 163, 184, 255, true);
    }

    void UpdateTick()
    {
        float dt = GetFrameDeltaSeconds();
        if (UI::IS_PAUSE_MENU_ACTIVE())
            return;

        InitWeaponHashes();

        Player playerId = PLAYER::PLAYER_ID();
        Ped playerPed = PLAYER::PLAYER_PED_ID();
        if (!ENTITY::DOES_ENTITY_EXIST(playerPed))
            return;

        ULONGLONG now = GetTickCount64();
        if (g_InitTick == 0)
            g_InitTick = now;

        if (!g_WelcomeShown && !CAM::IS_SCREEN_FADED_OUT() && !CUTSCENE::IS_CUTSCENE_ACTIVE() && (now - g_InitTick) >= 1500)
        {
            g_WelcomeShown = true;
            ShowStatus("~g~[SadoMOD GTA 5] Aktif! Buyuk menuyu acmak icin F5 tusuna basin.", 4000);
        }

        HandleMenuInput(playerId, playerPed);

        if (g_GodAndAmmoEnabled)
        {
            ApplyGodAndAmmoState(playerId, playerPed, true);
        }

        if (g_NeverWantedEnabled)
        {
            if (PLAYER::GET_PLAYER_WANTED_LEVEL(playerId) > 0)
                PLAYER::CLEAR_PLAYER_WANTED_LEVEL(playerId);
            PLAYER::SET_MAX_WANTED_LEVEL(0);
        }

        UpdateFlyMode(playerPed, dt);

        if (ENTITY::IS_ENTITY_DEAD(playerPed))
        {
            DrawAccessibleMenu();
            return;
        }

        if (g_InfiniteClipEnabled)
        {
            MaintainInfiniteClip(playerPed);
        }

        if (!CUTSCENE::IS_CUTSCENE_ACTIVE() && !CAM::IS_SCREEN_FADED_OUT())
        {
            // 1. Yuksek Kontrastli Yesil Crosshair (menu kapaliyken ciz)
            if (!g_MenuOpen)
            {
                DrawGreenCrosshair(playerId, playerPed);
            }

            // 2. 3D Kirmizi Dusman Isaretcileri
            if (g_MarkersEnabled)
            {
                if (now - g_LastScanTick >= kScanIntervalMs)
                {
                    g_LastScanTick = now;
                    ScanEnemies(playerId, playerPed);
                }

                Vec3 playerPos = ToVec3(ENTITY::GET_ENTITY_COORDS(playerPed, TRUE));
                for (int i = 0; i < (int)g_CachedEnemies.size(); ++i)
                {
                    Ped enemy = g_CachedEnemies[i].handle;
                    if (!enemy || !ENTITY::DOES_ENTITY_EXIST(enemy) || ENTITY::IS_ENTITY_DEAD(enemy))
                        continue;

                    Vec3 enemyPos = ToVec3(ENTITY::GET_ENTITY_COORDS(enemy, TRUE));
                    float dist = Distance3D(playerPos, enemyPos);
                    if (dist > kMaxDistance)
                        continue;

                    DrawEnemyVisual(enemy, i, dist);
                }
            }
        }

        // 3. Modern Yuksek Kontrastli Menu & Ucma HUD (en ustte cizilir)
        DrawFlyModeHud();
        DrawAccessibleMenu();
    }
}

void ScriptMain()
{
    while (true)
    {
        UpdateTick();
        WAIT(0);
    }
}
