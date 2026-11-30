#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cmath>
#include <cstdint>
#include <vector>
#include <algorithm>

#include <RedHook.h>
#include "Headers/NativesCaller.h"
#include "Headers/Math.h"
#include "Headers/Enums.h"
#include "Headers/Structs.h"
#include "Headers/Natives.h"

namespace
{
    // Varsayilan olarak hepsi acik (RDR2 modumuzdaki gibi)
    bool g_MarkersEnabled = true;
    bool g_GodAndAmmoEnabled = true;
    int g_VisualMode = 0;      // 0 = Normal (Parlak), 1 = Buyuk / Cok Parlak, 2 = Ince / Hafif
    int g_CrosshairStyle = 0;  // 0 = Yesil Daire, 1 = Yesil Arti (+), 2 = Daire + Arti, 3 = Kapali

    constexpr float kMaxDistance = 150.0f;
    constexpr ULONGLONG kScanIntervalMs = 150;
    constexpr int kCircleSegments = 48;

    ULONGLONG g_LastScanTick = 0;
    std::vector<Actor> g_CachedEnemies;

    HMODULE g_Module = nullptr;
    uint64_t g_CylinderTex = UINT64_MAX;
    bool g_TexLoadAttempted = false;

    void EnsureCylinderTextureLoaded()
    {
        if (g_TexLoadAttempted)
            return;
        g_TexLoadAttempted = true;

        char modPath[MAX_PATH] = {};
        if (g_Module && GetModuleFileNameA(g_Module, modPath, MAX_PATH) > 0)
        {
            char* lastSlash = strrchr(modPath, '\\');
            if (lastSlash)
            {
                *(lastSlash + 1) = '\0';
                strcat_s(modPath, "SadoMOD_cylinder3d.png");
                g_CylinderTex = RH_LoadImage(modPath);
            }
        }
        if (g_CylinderTex == UINT64_MAX || g_CylinderTex == 0)
        {
            g_CylinderTex = RH_LoadImage("SadoMOD_cylinder3d.png");
        }
    }

    const WeaponModel kAllStoryWeapons[] = {
        WEAPON_PISTOL_Volcanic,
        WEAPON_PISTOL_SemiAuto,
        WEAPON_PISTOL_HighPower,
        WEAPON_PISTOL_Mauser,
        WEAPON_REVOLVER_Cattleman,
        WEAPON_REVOLVER_Schofield,
        WEAPON_REVOLVER_DoubleAction,
        WEAPON_REVOLVER_Lemat,
        WEAPON_REPEATER_Carbine,
        WEAPON_REPEATER_Winchester,
        WEAPON_REPEATER_Henry,
        WEAPON_REPEATER_Evans,
        WEAPON_RIFLE_Springfield,
        WEAPON_RIFLE_BoltAction,
        WEAPON_RIFLE_Buffalo,
        WEAPON_SHOTGUN_SawedOff,
        WEAPON_SHOTGUN_DoubleBarrel,
        WEAPON_SHOTGUN_PumpAction,
        WEAPON_SHOTGUN_SemiAuto,
        WEAPON_SNIPERRIFLE_RollingBlock,
        WEAPON_SNIPERRIFLE_Carcano,
        WEAPON_LASSO_Lasso,
        WEAPON_MELEE_Knife,
        WEAPON_THROWN_FireBottle,
        WEAPON_THROWN_Dynamite,
        WEAPON_THROWN_ThrowingKnife,
        WEAPON_THROWN_Tomahawk
    };

    void ShowStatus(const char* text)
    {
        HUD::PRINT_SMALL_B(text, 2.5f, true, 0, 0, 0, 0);
    }

    float GetScreenAspectRatio()
    {
        HWND hwnd = GetForegroundWindow();
        if (hwnd)
        {
            RECT rc{};
            if (GetClientRect(hwnd, &rc))
            {
                int cw = rc.right - rc.left;
                int ch = rc.bottom - rc.top;
                if (cw > 100 && ch > 100)
                {
                    float aspect = static_cast<float>(cw) / static_cast<float>(ch);
                    if (aspect >= 0.5f && aspect <= 4.0f)
                        return aspect;
                }
            }
        }
        int w = GetSystemMetrics(SM_CXSCREEN);
        int h = GetSystemMetrics(SM_CYSCREEN);
        if (w > 0 && h > 0)
        {
            float aspect = static_cast<float>(w) / static_cast<float>(h);
            if (aspect >= 0.5f && aspect <= 4.0f)
                return aspect;
        }
        return 16.0f / 9.0f;
    }

    float Distance3D(const Vector3& a, const Vector3& b)
    {
        float dx = a.x - b.x;
        float dy = a.y - b.y;
        float dz = a.z - b.z;
        return std::sqrt(dx * dx + dy * dy + dz * dz);
    }

    // RedHook's RH_DrawRect is already center-anchored (x-w/2..x+w/2, y-h/2..y+h/2)
    void DrawRectCentered(float cx, float cy, float w, float h, int r, int g, int b, int a)
    {
        RH_DrawRect(cx, cy, w, h, r, g, b, a);
    }

    void DrawOutlinedRectCentered(float cx, float cy, float w, float h, float aspect, int r, int g, int b, int a)
    {
        constexpr float padY = 0.0018f;
        float padX = padY / aspect;
        DrawRectCentered(cx, cy, w + padX, h + padY, 0, 0, 0, 210);
        DrawRectCentered(cx, cy, w, h, r, g, b, a);
    }

    void DrawRing(float radiusY, float thicknessY, float aspect, int r, int g, int b, int a)
    {
        constexpr float padY = 0.0018f;
        const double twoPi = 3.14159265358979323846 * 2.0;

        for (int i = 0; i < kCircleSegments; ++i)
        {
            double angle = (twoPi * i) / kCircleSegments;
            float cx = 0.5f + static_cast<float>(std::cos(angle) * radiusY / aspect);
            float cy = 0.5f + static_cast<float>(std::sin(angle) * radiusY);
            DrawRectCentered(cx, cy, (thicknessY + padY) / aspect, thicknessY + padY, 0, 0, 0, 210);
        }

        for (int i = 0; i < kCircleSegments; ++i)
        {
            double angle = (twoPi * i) / kCircleSegments;
            float cx = 0.5f + static_cast<float>(std::cos(angle) * radiusY / aspect);
            float cy = 0.5f + static_cast<float>(std::sin(angle) * radiusY);
            DrawRectCentered(cx, cy, thicknessY / aspect, thicknessY, r, g, b, a);
        }
    }

    void DrawPlusLines(float gapY, float lenY, float thickY, float aspect, int r, int g, int b, int a)
    {
        float halfLenY = lenY * 0.5f;
        float offsetY = gapY + halfLenY;
        float offsetX = offsetY / aspect;

        DrawOutlinedRectCentered(0.5f, 0.5f - offsetY, thickY / aspect, lenY, aspect, r, g, b, a);
        DrawOutlinedRectCentered(0.5f, 0.5f + offsetY, thickY / aspect, lenY, aspect, r, g, b, a);
        DrawOutlinedRectCentered(0.5f - offsetX, 0.5f, lenY / aspect, thickY, aspect, r, g, b, a);
        DrawOutlinedRectCentered(0.5f + offsetX, 0.5f, lenY / aspect, thickY, aspect, r, g, b, a);
    }

    bool IsFirearm(WeaponModel w)
    {
        return w >= WEAPON_PISTOL_Volcanic && w <= WEAPON_SNIPERRIFLE_Carcano;
    }

    bool IsHoldingWeaponOrAiming(Actor player)
    {
        // Sag tik (nisan alma) basiliysa hemen goster
        if ((GetAsyncKeyState(VK_RBUTTON) & 0x8000) != 0)
            return true;

        WeaponModel inHand = INVENTORY::GET_WEAPON_IN_HAND(player);
        if (IsFirearm(inHand) || inHand == WEAPON_BOW_ShortBow || inHand == WEAPON_RIFLE_Antitank || inHand == WEAPON_SHOTGUN_Blunderbuss)
            return true;

        if (INVENTORY::IS_WEAPON_DRAWN(player) != 0 && inHand != WEAPON_INVALID && inHand != WEAPON_MELEE_Knife && inHand != WEAPON_LASSO_Lasso)
            return true;

        return false;
    }

    void DrawGreenCrosshair(Actor player)
    {
        if (g_CrosshairStyle == 3)
            return;

        if (!IsHoldingWeaponOrAiming(player))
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

    void ApplyGodAndAmmoState(Actor player, bool enable)
    {
        if (!ENTITY::IS_ACTOR_VALID(player))
            return;

        ACTOR::SET_ACTOR_INVULNERABILITY(player, enable);
        ACTOR::SET_INFINITE_DEADEYE(player, enable);
        REDHOOK::SET_PLAYER_RELOAD_TIME_SCALE(enable, enable ? 6.0f : 0.5f);

        if (enable && HEALTH::IS_ACTOR_ALIVE(player))
        {
            float maxHp = HEALTH::GET_ACTOR_MAX_HEALTH(player);
            if (maxHp > 0.0f && HEALTH::GET_ACTOR_HEALTH(player) < maxHp)
            {
                HEALTH::SET_ACTOR_HEALTH(player, maxHp);
            }
        }

        WeaponModel cur = INVENTORY::GET_WEAPON_IN_HAND(player);
        if (cur != WEAPON_INVALID && cur < NUM_WEAPONS)
        {
            INVENTORY::ACTOR_SET_INV_AMMO_INFINITE(player, cur, enable);
            if (enable && IsFirearm(cur))
            {
                float maxAmmo = WEAPON::GET_WEAPON_MAX_AMMO(cur);
                if (maxAmmo <= 0.0f) maxAmmo = 200.0f;
                if (INVENTORY::ACTOR_GET_WEAPON_AMMO(player, cur) < maxAmmo * 0.5f)
                {
                    INVENTORY::ACTOR_SET_WEAPON_AMMO(player, cur, maxAmmo);
                }
            }
        }
    }

    void GiveAllWeapons(Actor player)
    {
        if (!ENTITY::IS_ACTOR_VALID(player) || !HEALTH::IS_ACTOR_ALIVE(player))
            return;

        for (WeaponModel w : kAllStoryWeapons)
        {
            if (!INVENTORY::ACTOR_HAS_WEAPON(player, w))
            {
                INVENTORY::GIVE_WEAPON_TO_ACTOR(player, w, 1, false, false);
            }
            float maxAmmo = WEAPON::GET_WEAPON_MAX_AMMO(w);
            if (maxAmmo <= 0.0f) maxAmmo = 200.0f;
            INVENTORY::ACTOR_SET_WEAPON_AMMO(player, w, maxAmmo);
            if (g_GodAndAmmoEnabled)
            {
                INVENTORY::ACTOR_SET_INV_AMMO_INFINITE(player, w, true);
            }
        }

        ShowStatus("<green>[SadoMOD] Tum Silahlar ve Mermiler Verildi!");
    }

    bool IsHostileEnemy(Actor actor, Actor player)
    {
        if (AI_MISC::AI_IS_HOSTILE_OR_ENEMY(actor, player) != 0)
            return true;

        if (AI_MISC::AI_IS_AGGROING(actor, player) != 0)
            return true;

        if (ENTITY::GET_LAST_ATTACK_TARGET(actor) == player)
            return true;

        if (AI_MISC::IS_AI_ACTOR_ENGAGED_IN_COMBAT(actor) != 0 ||
            AI_MISC::IS_AI_ACTOR_IN_COMBAT(actor) != 0 ||
            ENTITY::IS_ACTOR_SHOOTING(actor))
        {
            // Dost/sivil filtrelemesi: oyuncuyla ayni faction degilse isaretle
            int playerFac = FACTION::GET_ACTOR_FACTION(player);
            int actorFac = FACTION::GET_ACTOR_FACTION(actor);
            if (actorFac != playerFac)
                return true;
        }

        return false;
    }

    void ScanEnemies(Actor player)
    {
        g_CachedEnemies.clear();

        Actor actors[70];
        int count = REDHOOK::WORLD_GET_ALL_ACTORS(actors);
        if (count <= 0)
            return;
        if (count > 70)
            count = 70;

        Vector3 playerPos = ACTOR::GET_POSITION(player);

        for (int i = 0; i < count; ++i)
        {
            Actor a = actors[i];
            if (!ENTITY::IS_ACTOR_VALID(a))
                continue;
            if (ACTOR::IS_ACTOR_LOCAL_PLAYER(a) || ACTOR::IS_ACTOR_PLAYER(a))
                continue;
            if (!HEALTH::IS_ACTOR_ALIVE(a))
                continue;
            if (!ENTITY::IS_ACTOR_HUMAN(a))
                continue;
            if (RIDING::IS_ACTOR_HORSE(a) || ENTITY::IS_ACTOR_ANIMAL(a))
                continue;

            Vector3 pos = ACTOR::GET_POSITION(a);
            if (Distance3D(playerPos, pos) > kMaxDistance)
                continue;

            if (IsHostileEnemy(a, player))
            {
                g_CachedEnemies.push_back(a);
            }
        }
    }

    void DrawEnemyMarker(const Vector3& basePos)
    {
        EnsureCylinderTextureLoaded();

        // RDR1'de Y ekseni yukari yondur ve GET_POSITION govde merkezini (bel/kalca) verir
        Vector3 feetPos(basePos.x, basePos.y - 0.98f, basePos.z);
        Vector3 headPos(basePos.x, basePos.y + 0.92f, basePos.z);

        float feetX = 0.0f, feetY = 0.0f;
        float headX = 0.0f, headY = 0.0f;

        if (!REDHOOK::WORLD_TO_SCREEN(&feetPos, &feetX, &feetY))
            return;
        if (!REDHOOK::WORLD_TO_SCREEN(&headPos, &headX, &headY))
            return;

        // Ekran disindaysa cizme
        if (feetX < -0.15f || feetX > 1.15f || headY < -0.15f || feetY > 1.25f)
            return;

        float bodyH = feetY - headY;
        if (bodyH < 0.018f) bodyH = 0.018f;
        if (bodyH > 0.85f)  bodyH = 0.85f;

        float widthFactor = 0.80f;
        float heightFactor = 1.38f; // PNG icinde silindir %72 yukseklik kaplar, %28 aura/halka payi
        int tintAlpha = 225;

        if (g_VisualMode == 1) // Buyuk / Cok Parlak
        {
            widthFactor = 1.05f;
            heightFactor = 1.48f;
            tintAlpha = 255;
        }
        else if (g_VisualMode == 2) // Ince / Hafif
        {
            widthFactor = 0.60f;
            heightFactor = 1.32f;
            tintAlpha = 165;
        }

        float aspect = GetScreenAspectRatio();
        float cx = (feetX + headX) * 0.5f;
        float cy = (feetY + headY) * 0.5f;
        float imgH = bodyH * heightFactor;
        float imgW = (imgH * widthFactor) / aspect;

        if (g_CylinderTex != UINT64_MAX && g_CylinderTex != 0)
        {
            // 3D Fresnel golgeli, perspektif halkali ve parlayan kirmizi 3D silindir
            RH_DrawImage(g_CylinderTex, cx, cy, imgW, imgH, 255, 255, 255, tintAlpha);
        }
        else
        {
            // Yedek cizim (PNG bulunamazsa yumusak katmanli silindir)
            float w = (bodyH * 0.48f) / aspect;
            RH_DrawRect(cx, cy, w * 1.25f, bodyH * 1.04f, 255, 10, 10, 55);
            RH_DrawRect(cx, cy, w, bodyH, 255, 15, 15, 115);
            RH_DrawRect(cx, cy, w * 0.6f, bodyH, 255, 35, 35, 70);
        }
    }

    void HandleHotkeys(Actor player)
    {
        if (REDHOOK::IS_KEY_PRESSED(KEY_F6))
        {
            g_MarkersEnabled = !g_MarkersEnabled;
            ShowStatus(g_MarkersEnabled
                ? "<red>[SadoMOD] Dusman Isaretci: ACIK"
                : "[SadoMOD] Dusman Isaretci: KAPALI");
        }
        else if (REDHOOK::IS_KEY_PRESSED(KEY_F7))
        {
            g_GodAndAmmoEnabled = !g_GodAndAmmoEnabled;
            ApplyGodAndAmmoState(player, g_GodAndAmmoEnabled);
            ShowStatus(g_GodAndAmmoEnabled
                ? "<green>[SadoMOD] Olumsuzluk + Sinirsiz Mermi: ACIK"
                : "[SadoMOD] Olumsuzluk + Sinirsiz Mermi: KAPALI");
        }
        else if (REDHOOK::IS_KEY_PRESSED(KEY_F9))
        {
            g_VisualMode = (g_VisualMode + 1) % 3;
            if (g_VisualMode == 0)
                ShowStatus("<red>[SadoMOD] Isaretci Modu: Normal (Parlak)");
            else if (g_VisualMode == 1)
                ShowStatus("<red>[SadoMOD] Isaretci Modu: Buyuk / Cok Parlak");
            else
                ShowStatus("<red>[SadoMOD] Isaretci Modu: Ince / Hafif");
        }
        else if (REDHOOK::IS_KEY_PRESSED(KEY_F10))
        {
            g_CrosshairStyle = (g_CrosshairStyle + 1) % 4;
            if (g_CrosshairStyle == 0)
                ShowStatus("<green>[SadoMOD] Yesil Crosshair 1: Daire");
            else if (g_CrosshairStyle == 1)
                ShowStatus("<green>[SadoMOD] Yesil Crosshair 2: Arti (+)");
            else if (g_CrosshairStyle == 2)
                ShowStatus("<green>[SadoMOD] Yesil Crosshair 3: Daire + Arti");
            else
                ShowStatus("[SadoMOD] Yesil Crosshair: KAPALI");
        }
        else if (REDHOOK::IS_KEY_PRESSED(KEY_F11))
        {
            GiveAllWeapons(player);
        }
    }

    void ScriptMain()
    {
        HUD::PRINT_HELP_B(
            "<green>SadoMOD RDR1 Aktif!\n</green>"
            "[F6] Dusman Isaretci\n"
            "[F7] Olumsuzluk + Sinirsiz Mermi\n"
            "[F9] Isaretci Boyutu\n"
            "[F10] Yesil Crosshair\n"
            "[F11] Tum Silahlar",
            10.0f, true, 1, 0, 0, 0, 0);

        while (true)
        {
            if (!CORE::IS_GAME_PAUSED())
            {
                Actor player = ACTOR::GET_PLAYER_ACTOR(-1);
                if (ENTITY::IS_ACTOR_VALID(player))
                {
                    HandleHotkeys(player);

                    if (g_GodAndAmmoEnabled)
                    {
                        ApplyGodAndAmmoState(player, true);
                    }

                    if (HEALTH::IS_ACTOR_ALIVE(player))
                    {
                        // 1. Yesil Crosshair
                        DrawGreenCrosshair(player);

                        // 2. Kirmizi Dusman Isaretci
                        if (g_MarkersEnabled)
                        {
                            ULONGLONG now = GetTickCount64();
                            if (now - g_LastScanTick >= kScanIntervalMs)
                            {
                                g_LastScanTick = now;
                                ScanEnemies(player);
                            }

                            Vector3 playerPos = ACTOR::GET_POSITION(player);
                            for (Actor enemy : g_CachedEnemies)
                            {
                                if (!ENTITY::IS_ACTOR_VALID(enemy) || !HEALTH::IS_ACTOR_ALIVE(enemy))
                                    continue;

                                Vector3 pos = ACTOR::GET_POSITION(enemy);
                                if (Distance3D(playerPos, pos) > kMaxDistance)
                                    continue;

                                DrawEnemyMarker(pos);
                            }
                        }
                    }
                }
            }

            ScriptWait(0);
        }
    }
}

BOOL APIENTRY DllMain(HMODULE hModule, DWORD reason, LPVOID)
{
    if (reason == DLL_PROCESS_ATTACH)
    {
        g_Module = hModule;
        DisableThreadLibraryCalls(hModule);
        ScriptRegister(hModule, ScriptMain);
    }
    else if (reason == DLL_PROCESS_DETACH)
    {
        ScriptUnregister(hModule);
    }
    return TRUE;
}
