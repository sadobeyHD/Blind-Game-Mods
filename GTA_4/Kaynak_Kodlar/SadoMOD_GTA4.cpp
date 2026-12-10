#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <d3d9.h>
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <thread>
#include <vector>

#include "gta4_natives.h"

using namespace gta4;
using namespace gta4::NATIVES;

namespace
{
    // ---- SadoMOD GTA 4 Ayarlari ----
    int  g_VividColorMode     = 0;     // 0=Yuksek Canli (Varsayilan), 1=Dogal Canli, 2=Maksimum Canli, 3=Kapali (Orijinal)
    bool g_MarkersEnabled     = true;  // 3D Dusman Isaretci
    int  g_VisualMode         = 0;     // 0=Insan Vucut, 1=Insan Vucut (Kalin), 2=Sadece Kafa, 3=Ok + Kafa Halkasi, 4=Duz Cerceve (Kutu), 5=Kosesel Cerceve, 6=Sadece Isik
    int  g_EnemyColorIndex    = 0;     // 0=Kirmizi, 1=Mavi, 2=Yesil, 3=Beyaz
    int  g_EnemyAlphaIndex    = 2;     // 0=Hafif, 1=Orta, 2=Yuksek (Varsayilan), 3=Tam Parlak
    int  g_CrosshairStyle     = 0;     // 0=Daire, 1=Arti (+), 2=Daire+Arti, 3=Nokta+Daire, 4=T-Nisangah, 5=Kapali
    int  g_CrosshairSize      = 2;     // 0=0.75x, 1=1.00x, 2=1.35x (Buyuk), 3=1.75x
    int  g_CrosshairThickness = 2;     // 0=Ince, 1=Normal, 2=Kalin (Varsayilan), 3=Cok Kalin
    int  g_CrosshairColor     = 0;     // 0=Parlak Yesil, 1=Sari, 2=Turkuaz, 3=Beyaz, 4=Kirmizi
    bool g_CrosshairAlwaysOn  = true;  // true=Her Zaman Acik, false=Sadece Silah/Nisan
    bool g_GodModeEnabled     = true;  // Olumsuzluk (Karakter+Arac)
    bool g_InfiniteAmmoEnabled = true; // Sinirsiz Sarjor / Mermi
    bool g_NeverWantedEnabled = true;  // Polis / Aranma Yok
    bool g_FlyModeEnabled     = false; // Ucma Modu (Serbest)
    int  g_FlySpeedIndex      = 1;     // 0=Yavas, 1=Normal, 2=Hizli, 3=Cok Hizli
    int  g_WeatherIndex       = 0;     // 0=Gunesli, 1=Acik, 2=Bulutlu, 3=Yagmurlu, 4=Firtinali, 5=Sisli
    int  g_TimePresetIndex    = 0;     // 0=Ogle (12:00), 1=Gun Batimi (18:30), 2=Gece (00:00), 3=Sabah (07:00)

    // ---- Menu Durumu (F5) ----
    bool g_MenuOpen           = false;
    int  g_MenuIndex          = 0;
    int  g_MenuScrollOffset   = 0;
    constexpr int kMenuItemCount = 20;
    constexpr int kVisibleRows   = 11;
    bool g_MenuTookControl    = false;

    // ---- Tarama & Zamanlama ----
    constexpr float     kMaxEnemyDistance = 130.0f;
    constexpr ULONGLONG kScanIntervalMs   = 150;
    constexpr int       kCircleSegments   = 36;

    struct CachedEnemy
    {
        Ped   handle;
        float distSq;
    };

    std::vector<CachedEnemy> g_CachedEnemies;
    ULONGLONG g_LastScanTick = 0;
    ULONGLONG g_InitTick     = 0;
    bool      g_WelcomeShown = false;

    Vehicle   g_LastGodVehicle = 0;
    int32_t   g_LastFlyEntity  = 0;
    bool      g_LastFlyIsCar   = false;
    LARGE_INTEGER g_LastFrameQpc = {};
    LARGE_INTEGER g_QpcFreq      = {};

    // Toast bildirim bandi
    char      g_Toast[128] = "SADOMOD GTA 4 AKTIF! MENU ICIN F5 TUSUNA BASIN.";
    ULONGLONG g_ToastUntil = 0;

    // Key debounce
    bool g_PrevKey[256] = {};

    // Engine hook state
    bool* g_UserPause   = nullptr;
    bool* g_ScriptPause = nullptr;

    typedef void(__cdecl* FnScriptsProcess)();
    FnScriptsProcess g_OrigScriptsProcess = nullptr;

    typedef void(__fastcall* FnSetShaderParam)(void* _this, void* edx, void* a2, int index, void* pDataArr, int nArrSize, int a6, int a7);
    FnSetShaderParam g_OrigSetPostFxDeSat        = nullptr;
    FnSetShaderParam g_OrigSetPostFxColorCorrect = nullptr;

    // ---- Loglama ----
    void Log(const char* fmt, ...)
    {
        static char logPath[MAX_PATH] = {};
        if (!logPath[0])
        {
            GetTempPathA(MAX_PATH, logPath);
            strcat_s(logPath, "SadoMOD_GTA4.log");
        }
        FILE* f = nullptr;
        if (fopen_s(&f, logPath, "a") == 0 && f)
        {
            va_list args;
            va_start(args, fmt);
            std::vfprintf(f, fmt, args);
            va_end(args);
            std::fputc('\n', f);
            std::fclose(f);
        }
    }

    // ---- Ses & Bildirim ----
    void PlayToggleSound(int kind)
    {
        std::thread([kind]() {
            if (kind == 1)      { Beep(880, 45); Beep(1175, 60); }
            else if (kind == 0) { Beep(520, 50); Beep(360, 70); }
            else                { Beep(740, 45); }
        }).detach();
    }

    void ShowToast(const char* msg, int soundKind = 2, ULONGLONG durationMs = 2800)
    {
        strcpy_s(g_Toast, msg);
        g_ToastUntil = GetTickCount64() + durationMs;
        PRINT_STRING_WITH_LITERAL_STRING_NOW("STRING", msg, static_cast<uint32_t>(durationMs), true);
        if (soundKind >= 0)
            PlayToggleSound(soundKind);
    }

    bool IsKeyJustPressed(int vk)
    {
        bool down = (GetAsyncKeyState(vk) & 0x8000) != 0;
        bool just = down && !g_PrevKey[vk & 0xFF];
        g_PrevKey[vk & 0xFF] = down;
        return just;
    }

    // ---- Bellek / Pattern Tarama ----
    uint8_t* FindPattern(const char* pattern)
    {
        HMODULE hExe = GetModuleHandleA(nullptr);
        if (!hExe)
            return nullptr;

        auto* dos = reinterpret_cast<IMAGE_DOS_HEADER*>(hExe);
        auto* nt  = reinterpret_cast<IMAGE_NT_HEADERS*>(reinterpret_cast<uint8_t*>(hExe) + dos->e_lfanew);
        uint8_t* base = reinterpret_cast<uint8_t*>(hExe);
        size_t size   = nt->OptionalHeader.SizeOfImage;

        std::vector<int> bytes;
        const char* p = pattern;
        while (*p)
        {
            if (*p == ' ') { ++p; continue; }
            if (*p == '?')
            {
                bytes.push_back(-1);
                ++p;
                if (*p == '?') ++p;
            }
            else
            {
                unsigned int val = 0;
                if (sscanf_s(p, "%2x", &val) == 1)
                    bytes.push_back(static_cast<int>(val));
                while (*p && *p != ' ') ++p;
            }
        }

        if (bytes.empty() || size < bytes.size())
            return nullptr;

        size_t plen = bytes.size();
        for (size_t i = 0; i <= size - plen; ++i)
        {
            bool match = true;
            for (size_t j = 0; j < plen; ++j)
            {
                if (bytes[j] != -1 && base[i + j] != static_cast<uint8_t>(bytes[j]))
                {
                    match = false;
                    break;
                }
            }
            if (match)
                return base + i;
        }
        return nullptr;
    }

    std::vector<uint8_t*> FindPatternAll(const char* pattern, size_t maxMatches = 4)
    {
        std::vector<uint8_t*> results;
        HMODULE hExe = GetModuleHandleA(nullptr);
        if (!hExe)
            return results;

        auto* dos = reinterpret_cast<IMAGE_DOS_HEADER*>(hExe);
        auto* nt  = reinterpret_cast<IMAGE_NT_HEADERS*>(reinterpret_cast<uint8_t*>(hExe) + dos->e_lfanew);
        uint8_t* base = reinterpret_cast<uint8_t*>(hExe);
        size_t size   = nt->OptionalHeader.SizeOfImage;

        std::vector<int> bytes;
        const char* p = pattern;
        while (*p)
        {
            if (*p == ' ') { ++p; continue; }
            if (*p == '?')
            {
                bytes.push_back(-1);
                ++p;
                if (*p == '?') ++p;
            }
            else
            {
                unsigned int val = 0;
                if (sscanf_s(p, "%2x", &val) == 1)
                    bytes.push_back(static_cast<int>(val));
                while (*p && *p != ' ') ++p;
            }
        }

        if (bytes.empty() || size < bytes.size())
            return results;

        size_t plen = bytes.size();
        for (size_t i = 0; i <= size - plen; ++i)
        {
            bool match = true;
            for (size_t j = 0; j < plen; ++j)
            {
                if (bytes[j] != -1 && base[i + j] != static_cast<uint8_t>(bytes[j]))
                {
                    match = false;
                    break;
                }
            }
            if (match)
            {
                results.push_back(base + i);
                if (results.size() >= maxMatches)
                    break;
            }
        }
        return results;
    }

    void* HookRelCall(uint8_t* callSite, void* detour)
    {
        if (!callSite || callSite[0] != 0xE8)
            return nullptr;

        int32_t origRel = *reinterpret_cast<int32_t*>(callSite + 1);
        void* origTarget = callSite + 5 + origRel;

        DWORD oldProt = 0;
        if (VirtualProtect(callSite, 5, PAGE_EXECUTE_READWRITE, &oldProt))
        {
            int32_t newRel = static_cast<int32_t>(reinterpret_cast<uint8_t*>(detour) - (callSite + 5));
            *reinterpret_cast<int32_t*>(callSite + 1) = newRel;
            VirtualProtect(callSite, 5, oldProt, &oldProt);
            FlushInstructionCache(GetCurrentProcess(), callSite, 5);
        }
        return origTarget;
    }

    // ---- Canli Renk Modu (PostFX Canli Shader Parametre Kancalari) ----
    void __fastcall HookSetPostFxDeSat(void* _this, void* edx, void* a2, int index, void* pDataArr, int nArrSize, int a6, int a7)
    {
        if (g_VividColorMode != 3 && pDataArr && nArrSize >= 12)
        {
            const float* src = reinterpret_cast<const float*>(pDataArr);
            float modified[4] = { src[0], src[1], src[2], (nArrSize >= 16) ? src[3] : 1.0f };

            float sat = modified[0];
            float con = modified[1];
            float gam = modified[2];

            if (g_VividColorMode == 1) // Dogal Canli
            {
                sat = std::clamp(sat * 1.45f + 0.22f, 1.05f, 1.45f);
                con = std::clamp(con * 1.04f, 0.85f, 1.45f);
            }
            else if (g_VividColorMode == 2) // Maksimum Canli
            {
                sat = std::clamp(sat * 2.10f + 0.55f, 1.60f, 2.15f);
                con = std::clamp(con * 1.10f, 0.90f, 1.55f);
                gam = std::clamp(gam * 1.04f, 0.80f, 1.35f);
            }
            else // 0 = Yuksek Canli (Varsayilan)
            {
                sat = std::clamp(sat * 1.75f + 0.38f, 1.30f, 1.75f);
                con = std::clamp(con * 1.07f, 0.88f, 1.50f);
                gam = std::clamp(gam * 1.02f, 0.80f, 1.35f);
            }

            modified[0] = sat;
            modified[1] = con;
            modified[2] = gam;
            g_OrigSetPostFxDeSat(_this, edx, a2, index, modified, nArrSize, a6, a7);
            return;
        }

        g_OrigSetPostFxDeSat(_this, edx, a2, index, pDataArr, nArrSize, a6, a7);
    }

    void __fastcall HookSetPostFxColorCorrect(void* _this, void* edx, void* a2, int index, void* pDataArr, int nArrSize, int a6, int a7)
    {
        if (g_VividColorMode != 3 && pDataArr && nArrSize >= 12)
        {
            const float* src = reinterpret_cast<const float*>(pDataArr);
            float modified[4] = { src[0], src[1], src[2], (nArrSize >= 16) ? src[3] : 1.0f };

            float avg = (modified[0] + modified[1] + modified[2]) / 3.0f;
            float cleanBlend = (g_VividColorMode == 1) ? 0.50f : ((g_VividColorMode == 2) ? 0.80f : 0.68f);
            float lift       = (g_VividColorMode == 1) ? 1.04f : ((g_VividColorMode == 2) ? 1.12f : 1.08f);

            // GTA IV'un camurlu kahverengi/sari filtresini temiz gun isigi dengesine cek
            float targetR = avg * lift;
            float targetG = avg * lift;
            float targetB = avg * lift * 1.04f;

            modified[0] = modified[0] * (1.0f - cleanBlend) + targetR * cleanBlend;
            modified[1] = modified[1] * (1.0f - cleanBlend) + targetG * cleanBlend;
            modified[2] = modified[2] * (1.0f - cleanBlend) + targetB * cleanBlend;

            g_OrigSetPostFxColorCorrect(_this, edx, a2, index, modified, nArrSize, a6, a7);
            return;
        }

        g_OrigSetPostFxColorCorrect(_this, edx, a2, index, pDataArr, nArrSize, a6, a7);
    }

    // ---- Ekran Orani & Cizim Yardimcilari ----
    float GetScreenAspect()
    {
        float sw = 0.0f, sh = 0.0f;
        GET_SCREEN_RESOLUTION(&sw, &sh);
        if (sw > 100.0f && sh > 100.0f)
        {
            float a = sw / sh;
            if (a >= 0.5f && a <= 4.0f) return a;
        }
        int w = GetSystemMetrics(SM_CXSCREEN);
        int h = GetSystemMetrics(SM_CYSCREEN);
        if (w > 100 && h > 100) return static_cast<float>(w) / static_cast<float>(h);
        return 16.0f / 9.0f;
    }

    void DrawRectTopLeft(float xLeft, float yTop, float w, float h, int r, int g, int b, int a)
    {
        DRAW_RECT(xLeft + w * 0.5f, yTop + h * 0.5f, w, h, r, g, b, a);
    }

    void DrawTextLeft(const char* text, float x, float y, float sx, float sy, int r, int g, int b, int a, bool outline)
    {
        SET_TEXT_FONT(0);
        SET_TEXT_SCALE(sx, sy);
        SET_TEXT_COLOUR(r, g, b, a);
        SET_TEXT_CENTRE(false);
        SET_TEXT_RIGHT_JUSTIFY(false);
        SET_TEXT_WRAP(0.0f, 1.0f);
        SET_TEXT_DROPSHADOW(outline, 0, 0, 0, 255);
        SET_TEXT_EDGE(outline, 0, 0, 0, 255);
        DISPLAY_TEXT_WITH_LITERAL_STRING(x, y, "STRING", text);
    }

    void DrawTextCentered(const char* text, float cx, float y, float sx, float sy, int r, int g, int b, int a, bool outline)
    {
        SET_TEXT_FONT(0);
        SET_TEXT_SCALE(sx, sy);
        SET_TEXT_COLOUR(r, g, b, a);
        SET_TEXT_RIGHT_JUSTIFY(false);
        SET_TEXT_CENTRE(true);
        SET_TEXT_WRAP(0.0f, 1.0f);
        SET_TEXT_DROPSHADOW(outline, 0, 0, 0, 255);
        SET_TEXT_EDGE(outline, 0, 0, 0, 255);
        DISPLAY_TEXT_WITH_LITERAL_STRING(cx, y, "STRING", text);
    }

    void DrawTextRight(const char* text, float xLeftBound, float xRight, float y, float sx, float sy, int r, int g, int b, int a, bool outline)
    {
        SET_TEXT_FONT(0);
        SET_TEXT_SCALE(sx, sy);
        SET_TEXT_COLOUR(r, g, b, a);
        SET_TEXT_CENTRE(false);
        SET_TEXT_RIGHT_JUSTIFY(true);
        SET_TEXT_WRAP(xLeftBound, xRight);
        SET_TEXT_DROPSHADOW(outline, 0, 0, 0, 255);
        SET_TEXT_EDGE(outline, 0, 0, 0, 255);
        DISPLAY_TEXT_WITH_LITERAL_STRING(xRight, y, "STRING", text);
        SET_TEXT_RIGHT_JUSTIFY(false);
        SET_TEXT_WRAP(0.0f, 1.0f);
    }

    void DrawToastBanner()
    {
        ULONGLONG now = GetTickCount64();
        if (g_ToastUntil == 0) g_ToastUntil = now + 4500;
        if (now > g_ToastUntil) return;

        int len = static_cast<int>(std::strlen(g_Toast));
        if (len <= 0) return;

        float boxW = std::clamp(0.0115f * static_cast<float>(len) + 0.06f, 0.30f, 0.78f);
        constexpr float boxH = 0.048f;
        constexpr float cx = 0.50f;
        constexpr float cy = 0.058f;

        DRAW_RECT(cx, cy, boxW, boxH, 8, 12, 18, 220);
        DRAW_RECT(cx, cy - boxH * 0.5f, boxW, 0.0035f, 0, 255, 85, 255);
        DrawTextCentered(g_Toast, cx, cy - 0.015f, 0.32f, 0.44f, 240, 255, 240, 255, true);
    }

    // ---- Yuksek Kontrastli Crosshair ----
    bool IsHoldingFirearmOrAiming(Player playerId, Ped playerPed)
    {
        if (IS_PLAYER_TARGETTING_ANYTHING(playerId))
            return true;
        if ((GetAsyncKeyState(VK_RBUTTON) & 0x8000) != 0)
            return true;

        uint32_t w = 0;
        if (GET_CURRENT_CHAR_WEAPON(playerPed, &w))
        {
            if (w >= WEAPON_PISTOL && w <= WEAPON_EPISODIC_21)
                return true;
            if (w == WEAPON_GRENADE || w == WEAPON_MOLOTOV || w == WEAPON_ROCKET)
                return true;
        }
        return false;
    }

    void GetCrosshairRgb(int& r, int& g, int& b)
    {
        switch (g_CrosshairColor)
        {
        case 1:  r = 255; g = 235; b = 0;   break; // Sari
        case 2:  r = 0;   g = 245; b = 255; break; // Turkuaz
        case 3:  r = 255; g = 255; b = 255; break; // Beyaz
        case 4:  r = 255; g = 40;  b = 40;  break; // Kirmizi
        default: r = 0;   g = 255; b = 65;  break; // Parlak Yesil
        }
    }

    void DrawGreenCrosshair(Player playerId, Ped playerPed, float aspect)
    {
        if (g_CrosshairStyle == 5)
            return;
        if (!g_CrosshairAlwaysOn && !IsHoldingFirearmOrAiming(playerId, playerPed))
            return;

        constexpr float cx = 0.5f, cy = 0.5f;
        static constexpr float kSizeScale[4]  = { 0.75f, 1.00f, 1.35f, 1.75f };
        static constexpr float kThickScale[4] = { 0.75f, 1.00f, 1.35f, 1.75f };
        float sc = kSizeScale[(g_CrosshairSize >= 0 && g_CrosshairSize < 4) ? g_CrosshairSize : 2];
        float th = kThickScale[(g_CrosshairThickness >= 0 && g_CrosshairThickness < 4) ? g_CrosshairThickness : 2];

        int cr = 0, cg = 255, cb = 65;
        GetCrosshairRgb(cr, cg, cb);

        auto drawCenterDot = [&](float dotY) {
            dotY *= (0.7f + 0.3f * th);
            float dotX = dotY / aspect;
            DRAW_RECT(cx, cy, dotX * 1.65f, dotY * 1.65f, 0, 0, 0, 230);
            DRAW_RECT(cx, cy, dotX, dotY, cr, cg, cb, 255);
        };

        auto drawRing = [&](float ry, float thickY) {
            ry *= sc;
            thickY *= th;
            float rx = ry / aspect;
            float dotW = thickY / aspect;
            for (int i = 0; i < kCircleSegments; ++i)
            {
                float a = 6.2831853f * i / kCircleSegments;
                float x = cx + std::cos(a) * rx;
                float y = cy + std::sin(a) * ry;
                DRAW_RECT(x, y, dotW * 1.60f, thickY * 1.60f, 0, 0, 0, 225);
                DRAW_RECT(x, y, dotW, thickY, cr, cg, cb, 255);
            }
        };

        auto drawPlus = [&](float gapY, float lenY, float thickY, bool skipTop) {
            gapY   *= sc;
            lenY   *= sc;
            thickY *= th;
            float gapX = gapY / aspect;
            float lenX = lenY / aspect;
            float thickX = thickY / aspect;
            float oy = gapY + lenY * 0.5f;
            float ox = gapX + lenX * 0.5f;

            if (!skipTop) DRAW_RECT(cx, cy - oy, thickX * 1.65f, lenY + 0.003f, 0, 0, 0, 225);
            DRAW_RECT(cx, cy + oy, thickX * 1.65f, lenY + 0.003f, 0, 0, 0, 225);
            DRAW_RECT(cx - ox, cy, lenX + 0.002f, thickY * 1.65f, 0, 0, 0, 225);
            DRAW_RECT(cx + ox, cy, lenX + 0.002f, thickY * 1.65f, 0, 0, 0, 225);

            if (!skipTop) DRAW_RECT(cx, cy - oy, thickX, lenY, cr, cg, cb, 255);
            DRAW_RECT(cx, cy + oy, thickX, lenY, cr, cg, cb, 255);
            DRAW_RECT(cx - ox, cy, lenX, thickY, cr, cg, cb, 255);
            DRAW_RECT(cx + ox, cy, lenX, thickY, cr, cg, cb, 255);
        };

        switch (g_CrosshairStyle)
        {
        case 0: // Daire
            drawRing(0.022f, 0.0040f);
            break;
        case 1: // Arti (+)
            drawPlus(0.0075f, 0.017f, 0.0038f, false);
            break;
        case 2: // Daire + Arti
            drawRing(0.021f, 0.0036f);
            drawPlus(0.021f, 0.013f, 0.0036f, false);
            break;
        case 3: // Nokta + Daire
            drawRing(0.021f, 0.0038f);
            drawCenterDot(0.0055f * sc);
            break;
        case 4: // T-Nisangah
            drawPlus(0.0070f, 0.018f, 0.0040f, true);
            drawCenterDot(0.0048f * sc);
            break;
        default:
            break;
        }
    }

    // ---- 3D -> 2D Kamera Projeksiyonu & Dusman Isaretci ----
    struct CamBasis
    {
        float px, py, pz;
        float fx, fy, fz;
        float rx, ry, rz;
        float ux, uy, uz;
        float tanHalfY;
        float aspect;
        bool  valid;
    };

    CamBasis BuildCamBasis(float aspect)
    {
        CamBasis c{};
        Camera cam = 0;
        GET_ROOT_CAM(&cam);
        if (!cam)
            return c;

        float crx = 0.0f, cry = 0.0f, crz = 0.0f;
        float fov = 50.0f;
        GET_CAM_POS(cam, &c.px, &c.py, &c.pz);
        GET_CAM_ROT(cam, &crx, &cry, &crz);
        GET_CAM_FOV(cam, &fov);
        if (fov < 10.0f || fov > 130.0f) fov = 50.0f;

        constexpr float D2R = 0.0174532925f;
        float rx = crx * D2R;
        float rz = crz * D2R;
        float cx = std::cos(rx), sx = std::sin(rx);
        float cz = std::cos(rz), sz = std::sin(rz);

        c.fx = -sz * cx;
        c.fy =  cz * cx;
        c.fz =  sx;

        c.rx = cz;
        c.ry = sz;
        c.rz = 0.0f;

        c.ux = c.ry * c.fz - c.rz * c.fy;
        c.uy = c.rz * c.fx - c.rx * c.fz;
        c.uz = c.rx * c.fy - c.ry * c.fx;

        c.tanHalfY = std::tan(fov * 0.5f * D2R);
        c.aspect   = aspect;
        c.valid    = true;
        return c;
    }

    bool ProjectWorldToScreenDepth(const CamBasis& c, float wx, float wy, float wz, float& sx, float& sy, float& outVz)
    {
        if (!c.valid) return false;

        float dx = wx - c.px;
        float dy = wy - c.py;
        float dz = wz - c.pz;

        float vz = dx * c.fx + dy * c.fy + dz * c.fz;
        if (vz <= 0.35f) return false;

        float vx = dx * c.rx + dy * c.ry + dz * c.rz;
        float vy = dx * c.ux + dy * c.uy + dz * c.uz;

        sx = 0.5f + (vx / (vz * c.tanHalfY * c.aspect)) * 0.5f;
        sy = 0.5f - (vy / (vz * c.tanHalfY)) * 0.5f;
        outVz = vz;
        return true;
    }

    bool ProjectWorldToScreen(const CamBasis& c, float wx, float wy, float wz, float& sx, float& sy)
    {
        float vz = 0.0f;
        return ProjectWorldToScreenDepth(c, wx, wy, wz, sx, sy, vz);
    }

    Vector3 GetBonePosSafe(Ped ped, uint32_t boneId, const Vector3& fallbackPos)
    {
        Vector3 p{};
        GET_PED_BONE_POSITION(ped, boneId, 0.0f, 0.0f, 0.0f, &p);
        float dx = p.x - fallbackPos.x;
        float dy = p.y - fallbackPos.y;
        float dz = p.z - fallbackPos.z;
        if ((p.x == 0.0f && p.y == 0.0f && p.z == 0.0f) || (dx * dx + dy * dy + dz * dz) > 6.25f)
            return fallbackPos;
        return p;
    }

    void GetEnemyRgb(int& r, int& g, int& b)
    {
        switch (g_EnemyColorIndex)
        {
        case 1:  r = 30;  g = 145; b = 255; break; // Mavi
        case 2:  r = 20;  g = 255; b = 80;  break; // Yesil
        case 3:  r = 255; g = 255; b = 255; break; // Beyaz
        default: r = 255; g = 18;  b = 18;  break; // Kirmizi
        }
    }

    int GetEnemyBodyAlpha()
    {
        static constexpr int kAlphas[4] = { 145, 205, 248, 255 };
        return kAlphas[(g_EnemyAlphaIndex >= 0 && g_EnemyAlphaIndex < 4) ? g_EnemyAlphaIndex : 2];
    }

    int GetEnemyHeadAlpha()
    {
        static constexpr int kAlphas[4] = { 165, 215, 252, 255 };
        return kAlphas[(g_EnemyAlphaIndex >= 0 && g_EnemyAlphaIndex < 4) ? g_EnemyAlphaIndex : 2];
    }

    // ---- D3D9 Yumusak GPU Dusman Gorunumu (Mod 0..5; Mod 6 Sadece Isik oyun ici kalir) ----
    struct ProjectedBone
    {
        float sx = 0.0f;
        float sy = 0.0f;
        bool  valid = false;
    };

    struct EnemyRenderItem
    {
        int     mode      = 0;
        uint8_t r         = 255;
        uint8_t g         = 18;
        uint8_t b         = 18;
        uint8_t bodyAlpha = 200;
        uint8_t headAlpha = 225;
        float   dist      = 10.0f;
        float   tanHalfY  = 0.5f;
        float   aspect    = 1.777f;
        float   headVz    = 10.0f;

        ProjectedBone head, chest, spine1, pelvis;
        ProjectedBone lUpper, lFore, lHand;
        ProjectedBone rUpper, rFore, rHand;
        ProjectedBone lThigh, lCalf, lFoot;
        ProjectedBone rThigh, rCalf, rFoot;
        ProjectedBone boxTop, boxBot;
    };

    struct RenderSnapshot
    {
        bool active = false;
        std::vector<EnemyRenderItem> enemies;
    };

    CRITICAL_SECTION g_RenderLock;
    bool             g_RenderLockInit = false;
    RenderSnapshot   g_RenderSnapshot;

    void ClearRenderSnapshot()
    {
        if (!g_RenderLockInit)
            return;
        EnterCriticalSection(&g_RenderLock);
        g_RenderSnapshot.active = false;
        g_RenderSnapshot.enemies.clear();
        LeaveCriticalSection(&g_RenderLock);
    }

    ProjectedBone ProjectBonePoint(const CamBasis& cam, const Vector3& p, float* outVz = nullptr)
    {
        ProjectedBone out{};
        float sx = 0.0f, sy = 0.0f, vz = 0.0f;
        if (ProjectWorldToScreenDepth(cam, p.x, p.y, p.z, sx, sy, vz) &&
            sx >= -0.25f && sx <= 1.25f && sy >= -0.25f && sy <= 1.25f)
        {
            out.sx = sx;
            out.sy = sy;
            out.valid = true;
            if (outVz)
                *outVz = vz;
        }
        return out;
    }

    struct D3DVertex2D
    {
        float    x, y, z, rhw;
        D3DCOLOR col;
        float    u, v;
    };
    constexpr DWORD kD3DFvf2D = D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX1;

    inline D3DCOLOR MakeArgb(uint8_t a, uint8_t r, uint8_t g, uint8_t b)
    {
        return D3DCOLOR_ARGB(a, r, g, b);
    }

    inline D3DVertex2D MakeVert(float px, float py, D3DCOLOR col)
    {
        return D3DVertex2D{ px - 0.5f, py - 0.5f, 0.0f, 1.0f, col, 0.5f, 0.5f };
    }

    IDirect3DTexture9* GetOrCreateWhiteTexture(IDirect3DDevice9* dev)
    {
        static IDirect3DTexture9* s_WhiteTex = nullptr;
        static IDirect3DDevice9*  s_WhiteTexDev = nullptr;

        if (!dev)
            return nullptr;

        if (s_WhiteTex && s_WhiteTexDev != dev)
        {
            s_WhiteTex->Release();
            s_WhiteTex = nullptr;
            s_WhiteTexDev = nullptr;
        }

        if (!s_WhiteTex)
        {
            if (SUCCEEDED(dev->CreateTexture(1, 1, 1, 0, D3DFMT_A8R8G8B8, D3DPOOL_MANAGED, &s_WhiteTex, nullptr)) && s_WhiteTex)
            {
                D3DLOCKED_RECT lr{};
                if (SUCCEEDED(s_WhiteTex->LockRect(0, &lr, nullptr, 0)) && lr.pBits)
                {
                    *static_cast<uint32_t*>(lr.pBits) = 0xFFFFFFFFu;
                    s_WhiteTex->UnlockRect(0);
                    s_WhiteTexDev = dev;
                }
                else
                {
                    s_WhiteTex->Release();
                    s_WhiteTex = nullptr;
                }
            }
        }
        return s_WhiteTex;
    }

    void PushTri(std::vector<D3DVertex2D>& v, float x0, float y0, D3DCOLOR c0,
                 float x1, float y1, D3DCOLOR c1, float x2, float y2, D3DCOLOR c2)
    {
        v.push_back(MakeVert(x0, y0, c0));
        v.push_back(MakeVert(x1, y1, c1));
        v.push_back(MakeVert(x2, y2, c2));
    }

    void PushQuad(std::vector<D3DVertex2D>& v, float x0, float y0, D3DCOLOR c0,
                  float x1, float y1, D3DCOLOR c1,
                  float x2, float y2, D3DCOLOR c2,
                  float x3, float y3, D3DCOLOR c3)
    {
        PushTri(v, x0, y0, c0, x1, y1, c1, x2, y2, c2);
        PushTri(v, x0, y0, c0, x2, y2, c2, x3, y3, c3);
    }

    void AddSmoothDisc(std::vector<D3DVertex2D>& v, float cx, float cy, float radius,
                       D3DCOLOR centerCol, D3DCOLOR edgeCol, float featherPx = 2.0f, int segs = 22)
    {
        if (radius <= 0.3f)
            return;

        D3DCOLOR zeroCol = edgeCol & 0x00FFFFFFu;
        float outerR = radius + featherPx;
        constexpr float kTwoPi = 6.28318530718f;

        for (int i = 0; i < segs; ++i)
        {
            float a0 = (kTwoPi * i) / segs;
            float a1 = (kTwoPi * (i + 1)) / segs;
            float c0 = std::cos(a0), s0 = std::sin(a0);
            float c1 = std::cos(a1), s1 = std::sin(a1);

            float ix0 = cx + c0 * radius, iy0 = cy + s0 * radius;
            float ix1 = cx + c1 * radius, iy1 = cy + s1 * radius;
            PushTri(v, cx, cy, centerCol, ix0, iy0, edgeCol, ix1, iy1, edgeCol);

            if (featherPx > 0.1f)
            {
                float ox0 = cx + c0 * outerR, oy0 = cy + s0 * outerR;
                float ox1 = cx + c1 * outerR, oy1 = cy + s1 * outerR;
                PushQuad(v, ix0, iy0, edgeCol, ox0, oy0, zeroCol, ox1, oy1, zeroCol, ix1, iy1, edgeCol);
            }
        }
    }

    void AddSmoothRing(std::vector<D3DVertex2D>& v, float cx, float cy, float rInner, float rOuter,
                       D3DCOLOR col, float featherPx = 1.6f, int segs = 28)
    {
        if (rOuter <= rInner)
            return;

        D3DCOLOR zeroCol = col & 0x00FFFFFFu;
        float ri0 = (std::max)(0.2f, rInner - featherPx);
        float ro1 = rOuter + featherPx;
        constexpr float kTwoPi = 6.28318530718f;

        for (int i = 0; i < segs; ++i)
        {
            float a0 = (kTwoPi * i) / segs;
            float a1 = (kTwoPi * (i + 1)) / segs;
            float c0 = std::cos(a0), s0 = std::sin(a0);
            float c1 = std::cos(a1), s1 = std::sin(a1);

            float xIn0  = cx + c0 * rInner, yIn0  = cy + s0 * rInner;
            float xIn1  = cx + c1 * rInner, yIn1  = cy + s1 * rInner;
            float xOut0 = cx + c0 * rOuter, yOut0 = cy + s0 * rOuter;
            float xOut1 = cx + c1 * rOuter, yOut1 = cy + s1 * rOuter;

            PushQuad(v, xIn0, yIn0, col, xOut0, yOut0, col, xOut1, yOut1, col, xIn1, yIn1, col);

            if (featherPx > 0.1f)
            {
                float xFi0 = cx + c0 * ri0, yFi0 = cy + s0 * ri0;
                float xFi1 = cx + c1 * ri0, yFi1 = cy + s1 * ri0;
                PushQuad(v, xFi0, yFi0, zeroCol, xIn0, yIn0, col, xIn1, yIn1, col, xFi1, yFi1, zeroCol);

                float xFo0 = cx + c0 * ro1, yFo0 = cy + s0 * ro1;
                float xFo1 = cx + c1 * ro1, yFo1 = cy + s1 * ro1;
                PushQuad(v, xOut0, yOut0, col, xFo0, yFo0, zeroCol, xFo1, yFo1, zeroCol, xOut1, yOut1, col);
            }
        }
    }

    void AddSmoothSegment(std::vector<D3DVertex2D>& v, float ax, float ay, float bx, float by,
                          float halfThick, D3DCOLOR col, float featherPx = 1.4f)
    {
        float dx = bx - ax;
        float dy = by - ay;
        float len = std::sqrt(dx * dx + dy * dy);
        if (len < 0.5f)
            return;

        float nx = -dy / len;
        float ny = dx / len;
        float tx = dx / len;
        float ty = dy / len;

        float x0 = ax - tx * 0.4f, y0 = ay - ty * 0.4f;
        float x1 = bx + tx * 0.4f, y1 = by + ty * 0.4f;
        D3DCOLOR zeroCol = col & 0x00FFFFFFu;

        float p0x = x0 + nx * halfThick, p0y = y0 + ny * halfThick;
        float p1x = x0 - nx * halfThick, p1y = y0 - ny * halfThick;
        float p2x = x1 - nx * halfThick, p2y = y1 - ny * halfThick;
        float p3x = x1 + nx * halfThick, p3y = y1 + ny * halfThick;
        PushQuad(v, p0x, p0y, col, p1x, p1y, col, p2x, p2y, col, p3x, p3y, col);

        if (featherPx > 0.1f)
        {
            float oH = halfThick + featherPx;
            float q0x = x0 + nx * oH, q0y = y0 + ny * oH;
            float q1x = x1 + nx * oH, q1y = y1 + ny * oH;
            PushQuad(v, q0x, q0y, zeroCol, p0x, p0y, col, p3x, p3y, col, q1x, q1y, zeroCol);

            float r0x = x0 - nx * oH, r0y = y0 - ny * oH;
            float r1x = x1 - nx * oH, r1y = y1 - ny * oH;
            PushQuad(v, p1x, p1y, col, r0x, r0y, zeroCol, r1x, r1y, zeroCol, p2x, p2y, col);
        }
    }

    void AddSmoothCapsule(std::vector<D3DVertex2D>& v, float ax, float ay, float bx, float by,
                          float radius, D3DCOLOR coreCol, D3DCOLOR edgeCol, float featherPx = 2.0f)
    {
        float dx = bx - ax;
        float dy = by - ay;
        float len = std::sqrt(dx * dx + dy * dy);
        if (len < 1.0f)
        {
            AddSmoothDisc(v, ax, ay, radius, coreCol, edgeCol, featherPx, 18);
            return;
        }

        float nx = -dy / len;
        float ny = dx / len;
        float baseAngle = std::atan2(ny, nx);
        D3DCOLOR zeroCol = edgeCol & 0x00FFFFFFu;
        float outerR = radius + featherPx;

        // Orta dikdortgen (merkez cizgisi parlak, kenarlar yumusak)
        float e0x = ax + nx * radius, e0y = ay + ny * radius;
        float e1x = ax - nx * radius, e1y = ay - ny * radius;
        float e2x = bx - nx * radius, e2y = by - ny * radius;
        float e3x = bx + nx * radius, e3y = by + ny * radius;
        PushQuad(v, ax, ay, coreCol, e0x, e0y, edgeCol, e3x, e3y, edgeCol, bx, by, coreCol);
        PushQuad(v, e1x, e1y, edgeCol, ax, ay, coreCol, bx, by, coreCol, e2x, e2y, edgeCol);

        // Dis yumusak kenar (anti-alias)
        float f0x = ax + nx * outerR, f0y = ay + ny * outerR;
        float f3x = bx + nx * outerR, f3y = by + ny * outerR;
        PushQuad(v, f0x, f0y, zeroCol, e0x, e0y, edgeCol, e3x, e3y, edgeCol, f3x, f3y, zeroCol);

        float f1x = ax - nx * outerR, f1y = ay - ny * outerR;
        float f2x = bx - nx * outerR, f2y = by - ny * outerR;
        PushQuad(v, e1x, e1y, edgeCol, f1x, f1y, zeroCol, f2x, f2y, zeroCol, e2x, e2y, edgeCol);

        // Iki ucta yarim daire kapak
        constexpr int kCapSegs = 10;
        constexpr float kPi = 3.14159265359f;
        for (int end = 0; end < 2; ++end)
        {
            float cx = (end == 0) ? ax : bx;
            float cy = (end == 0) ? ay : by;
            float startAng = (end == 0) ? baseAngle : (baseAngle + kPi);
            for (int i = 0; i < kCapSegs; ++i)
            {
                float a0 = startAng + (kPi * i) / kCapSegs;
                float a1 = startAng + (kPi * (i + 1)) / kCapSegs;
                float c0 = std::cos(a0), s0 = std::sin(a0);
                float c1 = std::cos(a1), s1 = std::sin(a1);

                float ix0 = cx + c0 * radius, iy0 = cy + s0 * radius;
                float ix1 = cx + c1 * radius, iy1 = cy + s1 * radius;
                PushTri(v, cx, cy, coreCol, ix0, iy0, edgeCol, ix1, iy1, edgeCol);

                float ox0 = cx + c0 * outerR, oy0 = cy + s0 * outerR;
                float ox1 = cx + c1 * outerR, oy1 = cy + s1 * outerR;
                PushQuad(v, ix0, iy0, edgeCol, ox0, oy0, zeroCol, ox1, oy1, zeroCol, ix1, iy1, edgeCol);
            }
        }
    }

    void BuildEnemyVertices(const EnemyRenderItem& e, float vpX, float vpY, float vpW, float vpH, std::vector<D3DVertex2D>& verts)
    {
        auto toPx = [&](const ProjectedBone& b, float& outX, float& outY) -> bool {
            if (!b.valid)
                return false;
            outX = vpX + b.sx * vpW;
            outY = vpY + b.sy * vpH;
            return true;
        };

        float pxScale = (0.5f * vpH) / (std::max)(0.25f, e.headVz * e.tanHalfY);
        D3DCOLOR flatBody = MakeArgb(e.bodyAlpha, e.r, e.g, e.b);
        D3DCOLOR flatHead = MakeArgb(e.headAlpha, e.r, e.g, e.b);
        D3DCOLOR outBody  = MakeArgb(static_cast<uint8_t>(e.bodyAlpha * 0.75f), 0, 0, 0);
        D3DCOLOR outHead  = MakeArgb(static_cast<uint8_t>(e.headAlpha * 0.75f), 0, 0, 0);

        if (e.mode == 0 || e.mode == 1) // 0=Insan Vucut, 1=Insan Vucut (Kalin)
        {
            float s = (e.mode == 1) ? 1.28f : 1.0f;

            auto drawBonesPass = [&](float padPx, D3DCOLOR col) {
                auto cap = [&](const ProjectedBone& a, const ProjectedBone& b, float radM) {
                    float ax, ay, bx, by;
                    if (!toPx(a, ax, ay) || !toPx(b, bx, by))
                        return;
                    float rad = std::clamp(radM * s * pxScale, 1.1f * s, 14.0f * s) + padPx;
                    AddSmoothCapsule(verts, ax, ay, bx, by, rad, col, col, 0.9f);
                };

                // Bacaklar
                cap(e.pelvis, e.lThigh, 0.052f);
                cap(e.lThigh, e.lCalf,  0.058f);
                cap(e.lCalf,  e.lFoot,  0.046f);
                cap(e.pelvis, e.rThigh, 0.052f);
                cap(e.rThigh, e.rCalf,  0.058f);
                cap(e.rCalf,  e.rFoot,  0.046f);
                cap(e.lThigh, e.rThigh, 0.050f);

                // Govde & Boyun
                cap(e.pelvis, e.spine1, 0.092f);
                cap(e.spine1, e.chest,  0.100f);
                cap(e.lUpper, e.rUpper, 0.050f);
                cap(e.chest,  e.head,   0.044f);

                // Kollar
                cap(e.chest,  e.lUpper, 0.048f);
                cap(e.lUpper, e.lFore,  0.048f);
                cap(e.lFore,  e.lHand,  0.040f);
                cap(e.chest,  e.rUpper, 0.048f);
                cap(e.rUpper, e.rFore,  0.048f);
                cap(e.rFore,  e.rHand,  0.040f);
            };

            float hx = 0.0f, hy = 0.0f;
            bool hasHead = toPx(e.head, hx, hy);
            float headR = std::clamp(0.098f * s * pxScale, 2.2f * s, 18.0f * s);

            // 1. Gecis: Dis ince koyu kontur
            drawBonesPass(1.1f, outBody);
            if (hasHead)
                AddSmoothDisc(verts, hx, hy, headR + 1.1f, outHead, outHead, 0.9f, 22);

            // 2. Gecis: Duz tek renk dolgu
            drawBonesPass(0.0f, flatBody);
            if (hasHead)
                AddSmoothDisc(verts, hx, hy, headR, flatHead, flatHead, 0.9f, 22);
        }
        else if (e.mode == 2) // Sadece Kafa
        {
            float hx, hy;
            if (!toPx(e.head, hx, hy))
                return;

            float headR = std::clamp(0.115f * pxScale, 3.5f, 20.0f);
            AddSmoothRing(verts, hx, hy, (std::max)(0.6f, headR * 0.76f - 0.9f), headR * 1.04f + 0.9f, outHead, 0.9f, 28);
            AddSmoothRing(verts, hx, hy, headR * 0.76f, headR * 1.04f, flatHead, 0.9f, 28);
            AddSmoothDisc(verts, hx, hy, (std::max)(1.4f, headR * 0.24f), flatHead, flatHead, 0.9f, 16);
        }
        else if (e.mode == 3) // Ok + Kafa Halkasi
        {
            float hx, hy;
            if (!toPx(e.head, hx, hy))
                return;

            float headR = std::clamp(0.110f * pxScale, 3.5f, 19.0f);
            AddSmoothRing(verts, hx, hy, (std::max)(0.6f, headR * 0.76f - 0.9f), headR * 1.04f + 0.9f, outHead, 0.9f, 28);
            AddSmoothRing(verts, hx, hy, headR * 0.76f, headR * 1.04f, flatHead, 0.9f, 28);

            float tipY = hy - headR * 1.45f;
            float armW = std::clamp(headR * 0.90f, 4.5f, 16.0f);
            float armH = std::clamp(headR * 0.78f, 4.0f, 14.0f);
            float th   = std::clamp(headR * 0.16f, 1.3f, 2.8f);

            AddSmoothSegment(verts, hx - armW, tipY - armH, hx, tipY, th + 1.0f, outHead, 0.9f);
            AddSmoothSegment(verts, hx + armW, tipY - armH, hx, tipY, th + 1.0f, outHead, 0.9f);
            AddSmoothSegment(verts, hx - armW, tipY - armH, hx, tipY, th, flatHead, 0.9f);
            AddSmoothSegment(verts, hx + armW, tipY - armH, hx, tipY, th, flatHead, 0.9f);
        }
        else if (e.mode == 4) // Duz Cerceve (Kutu)
        {
            float tx, ty, bx, by;
            if (!toPx(e.boxTop, tx, ty) || !toPx(e.boxBot, bx, by))
                return;

            float top = (std::min)(ty, by);
            float bot = (std::max)(ty, by);
            float h = std::clamp(bot - top, 12.0f, vpH * 0.88f);
            float w = h * 0.46f;
            float cx = (tx + bx) * 0.5f;
            float l = cx - w * 0.5f;
            float r = cx + w * 0.5f;
            float th = std::clamp(h * 0.015f, 1.2f, 2.4f);

            auto drawRectFrame = [&](float halfT, D3DCOLOR col) {
                AddSmoothSegment(verts, l, top, r, top, halfT, col, 0.9f);
                AddSmoothSegment(verts, l, bot, r, bot, halfT, col, 0.9f);
                AddSmoothSegment(verts, l, top, l, bot, halfT, col, 0.9f);
                AddSmoothSegment(verts, r, top, r, bot, halfT, col, 0.9f);
            };
            drawRectFrame(th + 1.0f, outHead);
            drawRectFrame(th, flatHead);
        }
        else if (e.mode == 5) // Kosesel Cerceve
        {
            float tx, ty, bx, by;
            if (!toPx(e.boxTop, tx, ty) || !toPx(e.boxBot, bx, by))
                return;

            float top = (std::min)(ty, by);
            float bot = (std::max)(ty, by);
            float h = std::clamp(bot - top, 12.0f, vpH * 0.88f);
            float w = h * 0.48f;
            float cx = (tx + bx) * 0.5f;
            float l = cx - w * 0.5f;
            float r = cx + w * 0.5f;

            float armX = std::clamp(w * 0.28f, 4.0f, 22.0f);
            float armY = std::clamp(h * 0.22f, 5.0f, 26.0f);
            float th   = std::clamp(h * 0.016f, 1.2f, 2.5f);

            auto drawCorners = [&](float halfT, D3DCOLOR col) {
                AddSmoothSegment(verts, l, top, l + armX, top, halfT, col, 0.9f);
                AddSmoothSegment(verts, l, top, l, top + armY, halfT, col, 0.9f);
                AddSmoothSegment(verts, r - armX, top, r, top, halfT, col, 0.9f);
                AddSmoothSegment(verts, r, top, r, top + armY, halfT, col, 0.9f);
                AddSmoothSegment(verts, l, bot, l + armX, bot, halfT, col, 0.9f);
                AddSmoothSegment(verts, l, bot - armY, l, bot, halfT, col, 0.9f);
                AddSmoothSegment(verts, r - armX, bot, r, bot, halfT, col, 0.9f);
                AddSmoothSegment(verts, r, bot - armY, r, bot, halfT, col, 0.9f);
            };
            drawCorners(th + 1.0f, outHead);
            drawCorners(th, flatHead);

            float hx, hy;
            if (toPx(e.head, hx, hy))
            {
                float dotR = std::clamp(w * 0.09f, 1.8f, 4.8f);
                AddSmoothDisc(verts, hx, hy, dotR + 0.9f, outHead, outHead, 0.9f, 14);
                AddSmoothDisc(verts, hx, hy, dotR, flatHead, flatHead, 0.9f, 14);
            }
        }
    }

    IDirect3DDevice9** g_GameD3DDevicePtr = nullptr;

    void RenderD3D9Enemies(IDirect3DDevice9* dev)
    {
        if (!dev || !g_RenderLockInit)
            return;
        if (g_GameD3DDevicePtr && *g_GameD3DDevicePtr && dev != *g_GameD3DDevicePtr)
            return;

        RenderSnapshot snap;
        EnterCriticalSection(&g_RenderLock);
        snap = g_RenderSnapshot;
        LeaveCriticalSection(&g_RenderLock);

        if (!snap.active || snap.enemies.empty())
            return;

        if (FAILED(dev->TestCooperativeLevel()))
            return;

        IDirect3DSurface9* backbuffer = nullptr;
        if (FAILED(dev->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &backbuffer)) || !backbuffer)
            return;

        D3DSURFACE_DESC bbDesc{};
        if (FAILED(backbuffer->GetDesc(&bbDesc)) || bbDesc.Width < 16 || bbDesc.Height < 16)
        {
            backbuffer->Release();
            return;
        }

        std::vector<D3DVertex2D> verts;
        verts.reserve(snap.enemies.size() * 256);
        for (const auto& e : snap.enemies)
            BuildEnemyVertices(e, 0.0f, 0.0f,
                               static_cast<float>(bbDesc.Width), static_cast<float>(bbDesc.Height), verts);

        if (verts.empty())
        {
            backbuffer->Release();
            return;
        }

        D3DCAPS9 caps{};
        dev->GetDeviceCaps(&caps);
        DWORD rtCount = std::min<DWORD>(4, caps.NumSimultaneousRTs ? caps.NumSimultaneousRTs : 1);

        IDirect3DSurface9* savedRT[4] = {};
        for (DWORD i = 0; i < rtCount; ++i)
            dev->GetRenderTarget(i, &savedRT[i]);
        IDirect3DSurface9* savedDS = nullptr;
        dev->GetDepthStencilSurface(&savedDS);
        D3DVIEWPORT9 savedVP{};
        bool hasSavedVP = SUCCEEDED(dev->GetViewport(&savedVP));

        IDirect3DPixelShader9* savedPS = nullptr;
        dev->GetPixelShader(&savedPS);
        IDirect3DVertexShader9* savedVS = nullptr;
        dev->GetVertexShader(&savedVS);
        IDirect3DVertexDeclaration9* savedDecl = nullptr;
        dev->GetVertexDeclaration(&savedDecl);
        DWORD savedFVF = 0;
        dev->GetFVF(&savedFVF);

        IDirect3DVertexBuffer9* savedVB = nullptr;
        UINT savedVbOffset = 0, savedVbStride = 0;
        dev->GetStreamSource(0, &savedVB, &savedVbOffset, &savedVbStride);

        IDirect3DBaseTexture9* savedTex[4] = {};
        for (DWORD s = 0; s < 4; ++s)
            dev->GetTexture(s, &savedTex[s]);

        struct SavedRS { D3DRENDERSTATETYPE rs; DWORD val; bool ok; };
        SavedRS savedRS[] = {
            { D3DRS_FILLMODE, 0, false },
            { D3DRS_SHADEMODE, 0, false },
            { D3DRS_ZENABLE, 0, false },
            { D3DRS_ZWRITEENABLE, 0, false },
            { D3DRS_CULLMODE, 0, false },
            { D3DRS_ALPHABLENDENABLE, 0, false },
            { D3DRS_BLENDOP, 0, false },
            { D3DRS_SRCBLEND, 0, false },
            { D3DRS_DESTBLEND, 0, false },
            { D3DRS_SEPARATEALPHABLENDENABLE, 0, false },
            { D3DRS_SRCBLENDALPHA, 0, false },
            { D3DRS_DESTBLENDALPHA, 0, false },
            { D3DRS_ALPHATESTENABLE, 0, false },
            { D3DRS_SCISSORTESTENABLE, 0, false },
            { D3DRS_LIGHTING, 0, false },
            { D3DRS_FOGENABLE, 0, false },
            { D3DRS_SPECULARENABLE, 0, false },
            { D3DRS_STENCILENABLE, 0, false },
            { D3DRS_MULTISAMPLEANTIALIAS, 0, false },
            { D3DRS_SRGBWRITEENABLE, 0, false },
            { D3DRS_COLORWRITEENABLE, 0, false },
            { D3DRS_TEXTUREFACTOR, 0, false },
            { D3DRS_CLIPPLANEENABLE, 0, false }
        };
        for (auto& item : savedRS)
            item.ok = SUCCEEDED(dev->GetRenderState(item.rs, &item.val));

        struct SavedTSS { DWORD stage; D3DTEXTURESTAGESTATETYPE type; DWORD val; bool ok; };
        SavedTSS savedTSS[] = {
            { 0, D3DTSS_COLOROP, 0, false },
            { 0, D3DTSS_COLORARG1, 0, false },
            { 0, D3DTSS_COLORARG2, 0, false },
            { 0, D3DTSS_ALPHAOP, 0, false },
            { 0, D3DTSS_ALPHAARG1, 0, false },
            { 0, D3DTSS_ALPHAARG2, 0, false },
            { 0, D3DTSS_TEXCOORDINDEX, 0, false },
            { 0, D3DTSS_TEXTURETRANSFORMFLAGS, 0, false },
            { 0, D3DTSS_RESULTARG, 0, false },
            { 1, D3DTSS_COLOROP, 0, false },
            { 1, D3DTSS_ALPHAOP, 0, false }
        };
        for (auto& item : savedTSS)
            item.ok = SUCCEEDED(dev->GetTextureStageState(item.stage, item.type, &item.val));

        struct SavedSS { D3DSAMPLERSTATETYPE type; DWORD val; bool ok; };
        SavedSS savedSS[] = {
            { D3DSAMP_MINFILTER, 0, false },
            { D3DSAMP_MAGFILTER, 0, false },
            { D3DSAMP_MIPFILTER, 0, false },
            { D3DSAMP_SRGBTEXTURE, 0, false }
        };
        for (auto& item : savedSS)
            item.ok = SUCCEEDED(dev->GetSamplerState(0, item.type, &item.val));

        dev->SetDepthStencilSurface(nullptr);
        for (DWORD i = 1; i < rtCount; ++i)
            dev->SetRenderTarget(i, nullptr);
        dev->SetRenderTarget(0, backbuffer);

        D3DVIEWPORT9 fullVp{ 0, 0, bbDesc.Width, bbDesc.Height, 0.0f, 1.0f };
        dev->SetViewport(&fullVp);

        dev->SetPixelShader(nullptr);
        dev->SetVertexShader(nullptr);
        dev->SetFVF(kD3DFvf2D);

        IDirect3DTexture9* whiteTex = GetOrCreateWhiteTexture(dev);
        dev->SetTexture(0, whiteTex);
        for (DWORD s = 1; s < 4; ++s)
            dev->SetTexture(s, nullptr);

        dev->SetRenderState(D3DRS_FILLMODE, D3DFILL_SOLID);
        dev->SetRenderState(D3DRS_SHADEMODE, D3DSHADE_GOURAUD);
        dev->SetRenderState(D3DRS_ZENABLE, FALSE);
        dev->SetRenderState(D3DRS_ZWRITEENABLE, FALSE);
        dev->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
        dev->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
        dev->SetRenderState(D3DRS_BLENDOP, D3DBLENDOP_ADD);
        dev->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
        dev->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
        dev->SetRenderState(D3DRS_SEPARATEALPHABLENDENABLE, TRUE);
        dev->SetRenderState(D3DRS_SRCBLENDALPHA, D3DBLEND_ONE);
        dev->SetRenderState(D3DRS_DESTBLENDALPHA, D3DBLEND_INVSRCALPHA);
        dev->SetRenderState(D3DRS_ALPHATESTENABLE, FALSE);
        dev->SetRenderState(D3DRS_SCISSORTESTENABLE, FALSE);
        dev->SetRenderState(D3DRS_LIGHTING, FALSE);
        dev->SetRenderState(D3DRS_FOGENABLE, FALSE);
        dev->SetRenderState(D3DRS_SPECULARENABLE, FALSE);
        dev->SetRenderState(D3DRS_STENCILENABLE, FALSE);
        dev->SetRenderState(D3DRS_MULTISAMPLEANTIALIAS, FALSE);
        dev->SetRenderState(D3DRS_SRGBWRITEENABLE, FALSE);
        dev->SetRenderState(D3DRS_COLORWRITEENABLE, 0x0000000F);
        dev->SetRenderState(D3DRS_TEXTUREFACTOR, 0xFFFFFFFFu);
        dev->SetRenderState(D3DRS_CLIPPLANEENABLE, 0);

        if (whiteTex)
        {
            dev->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
            dev->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
            dev->SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
            dev->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
            dev->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
            dev->SetTextureStageState(0, D3DTSS_ALPHAARG2, D3DTA_DIFFUSE);
        }
        else
        {
            dev->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
            dev->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_DIFFUSE);
            dev->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
            dev->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_DIFFUSE);
        }
        dev->SetTextureStageState(0, D3DTSS_TEXCOORDINDEX, 0);
        dev->SetTextureStageState(0, D3DTSS_TEXTURETRANSFORMFLAGS, D3DTTFF_DISABLE);
        dev->SetTextureStageState(0, D3DTSS_RESULTARG, D3DTA_CURRENT);
        dev->SetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_DISABLE);
        dev->SetTextureStageState(1, D3DTSS_ALPHAOP, D3DTOP_DISABLE);

        dev->SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_LINEAR);
        dev->SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);
        dev->SetSamplerState(0, D3DSAMP_MIPFILTER, D3DTEXF_NONE);
        dev->SetSamplerState(0, D3DSAMP_SRGBTEXTURE, FALSE);

        bool ownScene = SUCCEEDED(dev->BeginScene());
        UINT triCount = static_cast<UINT>(verts.size() / 3);
        HRESULT hrDraw = D3D_OK;
        if (triCount > 0)
            hrDraw = dev->DrawPrimitiveUP(D3DPT_TRIANGLELIST, triCount, verts.data(), sizeof(D3DVertex2D));
        if (ownScene)
            dev->EndScene();

        static bool s_LoggedFirstDraw = false;
        if (!s_LoggedFirstDraw)
        {
            s_LoggedFirstDraw = true;
            Log("RenderD3D9Enemies first draw: enemies=%u tris=%u bb=%ux%u ownScene=%d hr=0x%08X whiteTex=%p",
                static_cast<unsigned>(snap.enemies.size()), static_cast<unsigned>(triCount),
                static_cast<unsigned>(bbDesc.Width), static_cast<unsigned>(bbDesc.Height),
                ownScene ? 1 : 0, static_cast<unsigned>(hrDraw), whiteTex);
        }

        for (const auto& item : savedSS)
        {
            if (item.ok)
                dev->SetSamplerState(0, item.type, item.val);
        }
        for (const auto& item : savedTSS)
        {
            if (item.ok)
                dev->SetTextureStageState(item.stage, item.type, item.val);
        }
        for (const auto& item : savedRS)
        {
            if (item.ok)
                dev->SetRenderState(item.rs, item.val);
        }

        for (DWORD s = 0; s < 4; ++s)
        {
            dev->SetTexture(s, savedTex[s]);
            if (savedTex[s])
                savedTex[s]->Release();
        }
        dev->SetStreamSource(0, savedVB, savedVbOffset, savedVbStride);
        if (savedVB)
            savedVB->Release();

        if (savedDecl)
        {
            dev->SetVertexDeclaration(savedDecl);
            savedDecl->Release();
        }
        else if (savedFVF)
        {
            dev->SetFVF(savedFVF);
        }

        dev->SetVertexShader(savedVS);
        if (savedVS)
            savedVS->Release();
        dev->SetPixelShader(savedPS);
        if (savedPS)
            savedPS->Release();

        for (DWORD i = 0; i < rtCount; ++i)
        {
            dev->SetRenderTarget(i, savedRT[i]);
            if (savedRT[i])
                savedRT[i]->Release();
        }
        dev->SetDepthStencilSurface(savedDS);
        if (savedDS)
            savedDS->Release();
        if (hasSavedVP)
            dev->SetViewport(&savedVP);

        backbuffer->Release();
    }

    bool g_FinalEndSceneHooked = false;

    HRESULT STDMETHODCALLTYPE HookFinalEndScene(IDirect3DDevice9* dev)
    {
        static bool s_Logged = false;
        if (!s_Logged)
        {
            s_Logged = true;
            Log("HookFinalEndScene active! dev=%p", dev);
        }
        if (dev)
            RenderD3D9Enemies(dev);
        return dev ? dev->EndScene() : D3D_OK;
    }

    bool InstallFinalEndSceneHook()
    {
        if (g_FinalEndSceneHooked)
            return true;

        uint8_t* pat = FindPattern("A1 ? ? ? ? 50 8B 08 FF 91 A8 00 00 00 8B 3D");
        if (!pat)
            pat = FindPattern("A1 ? ? ? ? 50 8B 08 FF 91 A8 00 00 00");
        if (!pat)
            pat = FindPattern("A1 ? ? ? ? 8B 10 50 FF 92 A8 00 00 00");

        if (!pat || pat[8] != 0xFF || (pat[9] != 0x91 && pat[9] != 0x92))
            return false;

        g_GameD3DDevicePtr = *reinterpret_cast<IDirect3DDevice9***>(pat + 1);
        uint8_t* callSite = pat + 8;
        DWORD oldProt = 0;
        if (!VirtualProtect(callSite, 6, PAGE_EXECUTE_READWRITE, &oldProt))
            return false;

        intptr_t rel = reinterpret_cast<intptr_t>(&HookFinalEndScene) - (reinterpret_cast<intptr_t>(callSite) + 5);
        callSite[0] = 0xE8;
        *reinterpret_cast<int32_t*>(callSite + 1) = static_cast<int32_t>(rel);
        callSite[5] = 0x90; // NOP
        VirtualProtect(callSite, 6, oldProt, &oldProt);
        FlushInstructionCache(GetCurrentProcess(), callSite, 6);

        g_FinalEndSceneHooked = true;
        Log("Final EndScene call hooked @ %p (pD3DDevice=%p)", callSite, g_GameD3DDevicePtr);
        return true;
    }

    bool IsHostileEnemy(Ped ped, Ped playerPed, Group playerGroup, uint32_t wantedLevel)
    {
        if (playerGroup != 0 && IS_GROUP_MEMBER(ped, playerGroup))
            return false;

        if (IS_PED_IN_COMBAT(ped) || IS_CHAR_SHOOTING(ped) || IS_CHAR_IN_MELEE_COMBAT(ped) || IS_PED_DOING_DRIVEBY(ped))
            return true;

        if (HAS_CHAR_BEEN_DAMAGED_BY_CHAR(playerPed, ped, false))
            return true;

        if (wantedLevel > 0)
        {
            uint32_t pedType = 0;
            GET_PED_TYPE(ped, &pedType);
            // GTA IV: 6 = PEDTYPE_COP
            if (pedType == 6)
                return true;
        }

        return false;
    }

    void ScanEnemies(Player playerId, Ped playerPed)
    {
        g_CachedEnemies.clear();
        if (!g_PedPool || !*g_PedPool)
            return;

        fwBasePool* pool = *g_PedPool;
        if (!pool->m_aFlags || pool->m_nSize <= 0)
            return;

        float px = 0.0f, py = 0.0f, pz = 0.0f;
        GET_CHAR_COORDINATES(playerPed, &px, &py, &pz);

        Group playerGroup = 0;
        GET_PLAYER_GROUP(playerId, &playerGroup);

        uint32_t wantedLevel = 0;
        STORE_WANTED_LEVEL(playerId, &wantedLevel);

        float maxDistSq = kMaxEnemyDistance * kMaxEnemyDistance;
        int32_t limit = std::min<int32_t>(pool->m_nSize, 256);

        for (int32_t i = 0; i < limit; ++i)
        {
            if (pool->GetIsFree(i))
                continue;

            Ped ped = pool->GetHandle(i);
            if (!ped || ped == playerPed || !DOES_CHAR_EXIST(ped))
                continue;
            if (IS_THIS_PED_A_PLAYER(ped) || IS_CHAR_DEAD(ped) || IS_CHAR_INJURED(ped))
                continue;

            float ex = 0.0f, ey = 0.0f, ez = 0.0f;
            GET_CHAR_COORDINATES(ped, &ex, &ey, &ez);
            float dx = ex - px, dy = ey - py, dz = ez - pz;
            float distSq = dx * dx + dy * dy + dz * dz;
            if (distSq > maxDistSq || distSq < 0.25f)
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

    void DrawEnemies(float aspect)
    {
        if (!g_MarkersEnabled || g_CachedEnemies.empty())
        {
            ClearRenderSnapshot();
            return;
        }

        int er = 255, eg = 18, eb = 18;
        GetEnemyRgb(er, eg, eb);
        int bodyA = GetEnemyBodyAlpha();
        int headA = GetEnemyHeadAlpha();

        // Mod 6: < SADECE ISIK > — kullanicinin begendigi orijinal isik efekti, hic dokunulmadi
        if (g_VisualMode == 6)
        {
            ClearRenderSnapshot();
            for (size_t i = 0; i < g_CachedEnemies.size() && i < 32; ++i)
            {
                Ped enemy = g_CachedEnemies[i].handle;
                if (!enemy || !DOES_CHAR_EXIST(enemy) || IS_CHAR_DEAD(enemy))
                    continue;
                float x = 0.0f, y = 0.0f, z = 0.0f;
                GET_CHAR_COORDINATES(enemy, &x, &y, &z);
                DRAW_LIGHT_WITH_RANGE(x, y, z + 0.35f, er, eg, eb, 5.0f, 18.0f);
                DRAW_LIGHT_WITH_RANGE(x, y, z + 0.75f, er, eg, eb, 3.0f, 14.0f);
            }
            return;
        }

        CamBasis cam = BuildCamBasis(aspect);
        std::vector<EnemyRenderItem> items;
        items.reserve(32);

        for (size_t i = 0; i < g_CachedEnemies.size() && i < 32; ++i)
        {
            Ped enemy = g_CachedEnemies[i].handle;
            if (!enemy || !DOES_CHAR_EXIST(enemy) || IS_CHAR_DEAD(enemy))
                continue;

            float x = 0.0f, y = 0.0f, z = 0.0f;
            GET_CHAR_COORDINATES(enemy, &x, &y, &z);
            Vector3 basePos{ x, y, z };

            EnemyRenderItem item{};
            item.mode      = g_VisualMode;
            item.r         = static_cast<uint8_t>(er);
            item.g         = static_cast<uint8_t>(eg);
            item.b         = static_cast<uint8_t>(eb);
            item.bodyAlpha = static_cast<uint8_t>(bodyA);
            item.headAlpha = static_cast<uint8_t>(headA);
            item.dist      = std::sqrt(g_CachedEnemies[i].distSq);
            item.tanHalfY  = cam.tanHalfY;
            item.aspect    = cam.aspect;
            item.headVz    = (std::max)(1.0f, item.dist);

            Vector3 head = GetBonePosSafe(enemy, BONE_HEAD, Vector3{ x, y, z + 0.68f });
            float hvz = item.headVz;
            item.head = ProjectBonePoint(cam, head, &hvz);
            if (item.head.valid)
                item.headVz = hvz;

            if (g_VisualMode == 0 || g_VisualMode == 1) // 0=Insan Vucut (Yumusak), 1=Parlak Vucut (Kalin)
            {
                Vector3 chest  = GetBonePosSafe(enemy, BONE_SPINE3, Vector3{ x, y, z + 0.34f });
                Vector3 pelvis = GetBonePosSafe(enemy, BONE_PELVIS, basePos);
                Vector3 spine1 = GetBonePosSafe(enemy, BONE_SPINE1, Vector3{ (chest.x + pelvis.x) * 0.5f, (chest.y + pelvis.y) * 0.5f, (chest.z + pelvis.z) * 0.5f });

                Vector3 lUpper = GetBonePosSafe(enemy, BONE_L_UPPERARM, chest);
                Vector3 lFore  = GetBonePosSafe(enemy, BONE_L_FOREARM,  lUpper);
                Vector3 lHand  = GetBonePosSafe(enemy, BONE_L_HAND,     lFore);
                Vector3 rUpper = GetBonePosSafe(enemy, BONE_R_UPPERARM, chest);
                Vector3 rFore  = GetBonePosSafe(enemy, BONE_R_FOREARM,  rUpper);
                Vector3 rHand  = GetBonePosSafe(enemy, BONE_R_HAND,     rFore);

                Vector3 lThigh = GetBonePosSafe(enemy, BONE_L_THIGH, pelvis);
                Vector3 lCalf  = GetBonePosSafe(enemy, BONE_L_CALF,  lThigh);
                Vector3 lFoot  = GetBonePosSafe(enemy, BONE_L_FOOT,  lCalf);
                Vector3 rThigh = GetBonePosSafe(enemy, BONE_R_THIGH, pelvis);
                Vector3 rCalf  = GetBonePosSafe(enemy, BONE_R_CALF,  rThigh);
                Vector3 rFoot  = GetBonePosSafe(enemy, BONE_R_FOOT,  rCalf);

                item.chest  = ProjectBonePoint(cam, chest);
                item.spine1 = ProjectBonePoint(cam, spine1);
                item.pelvis = ProjectBonePoint(cam, pelvis);
                item.lUpper = ProjectBonePoint(cam, lUpper);
                item.lFore  = ProjectBonePoint(cam, lFore);
                item.lHand  = ProjectBonePoint(cam, lHand);
                item.rUpper = ProjectBonePoint(cam, rUpper);
                item.rFore  = ProjectBonePoint(cam, rFore);
                item.rHand  = ProjectBonePoint(cam, rHand);
                item.lThigh = ProjectBonePoint(cam, lThigh);
                item.lCalf  = ProjectBonePoint(cam, lCalf);
                item.lFoot  = ProjectBonePoint(cam, lFoot);
                item.rThigh = ProjectBonePoint(cam, rThigh);
                item.rCalf  = ProjectBonePoint(cam, rCalf);
                item.rFoot  = ProjectBonePoint(cam, rFoot);
            }
            else if (g_VisualMode == 4 || g_VisualMode == 5) // 4=Yumusak Kapsul Hale, 5=Modern Kosesel Cerceve
            {
                item.boxTop = ProjectBonePoint(cam, Vector3{ x, y, z + 0.90f });
                item.boxBot = ProjectBonePoint(cam, Vector3{ x, y, z - 0.95f });
            }

            items.push_back(item);
        }

        if (g_RenderLockInit)
        {
            EnterCriticalSection(&g_RenderLock);
            g_RenderSnapshot.active = !items.empty();
            g_RenderSnapshot.enemies.swap(items);
            LeaveCriticalSection(&g_RenderLock);
        }
    }

    // ---- Olumsuzluk, Sinirsiz Mermi, Aranma Kapatma, Silahlar, Tamir ----
    void SetVehicleInvincibleSafe(Vehicle veh, bool enable)
    {
        if (!veh)
            return;
        SET_CAR_CAN_BE_DAMAGED(veh, !enable);
        SET_CAR_CAN_BE_VISIBLY_DAMAGED(veh, !enable);
        SET_CAN_BURST_CAR_TYRES(veh, !enable);
        SET_CAR_PROOFS(veh, enable, enable, enable, enable, enable);
    }

    void MaintainGodMode(Player playerId, Ped playerPed, bool enable)
    {
        SET_PLAYER_INVINCIBLE(playerId, enable);
        SET_PLAYER_NEVER_GETS_TIRED(playerId, enable);
        SET_CHAR_INVINCIBLE(playerPed, enable);
        SET_CHAR_PROOFS(playerPed, enable, enable, enable, enable, enable);

        if (enable && !IS_CHAR_DEAD(playerPed))
        {
            uint32_t hp = 0;
            GET_CHAR_HEALTH(playerPed, &hp);
            if (hp < 200)
                SET_CHAR_HEALTH(playerPed, 200);

            uint32_t armour = 0;
            GET_CHAR_ARMOUR(playerPed, &armour);
            if (armour < 100)
                ADD_ARMOUR_TO_CHAR(playerPed, 100 - armour);
        }

        Vehicle curVeh = 0;
        if (IS_CHAR_IN_ANY_CAR(playerPed))
            GET_CAR_CHAR_IS_USING(playerPed, &curVeh);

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
    }

    void MaintainInfiniteAmmo(Player playerId, Ped playerPed)
    {
        SET_PLAYER_FAST_RELOAD(playerId, true);
        uint32_t w = 0;
        if (!GET_CURRENT_CHAR_WEAPON(playerPed, &w))
            return;

        if (w < WEAPON_GRENADE || w == WEAPON_CAMERA || w == WEAPON_OBJECT)
            return;

        uint32_t maxClip = 0;
        GET_MAX_AMMO_IN_CLIP(playerPed, w, &maxClip);
        if (maxClip > 0)
        {
            uint32_t curClip = 0;
            if (GET_AMMO_IN_CLIP(playerPed, w, &curClip) && curClip < maxClip)
                SET_AMMO_IN_CLIP(playerPed, w, maxClip);
        }

        uint32_t totalAmmo = 0;
        GET_AMMO_IN_CHAR_WEAPON(playerPed, w, &totalAmmo);
        if (totalAmmo < 500)
            SET_CHAR_AMMO(playerPed, w, 9999);
    }

    void GiveAllWeaponsAndArmour(Ped playerPed)
    {
        if (!DOES_CHAR_EXIST(playerPed) || IS_CHAR_DEAD(playerPed))
            return;

        const uint32_t baseWeapons[] = {
            WEAPON_BASEBALLBAT,
            WEAPON_GRENADE,
            WEAPON_DEAGLE,
            WEAPON_BARETTA,
            WEAPON_MP5,
            WEAPON_M4,
            WEAPON_M40A1,
            WEAPON_RLAUNCHER
        };

        for (uint32_t w : baseWeapons)
        {
            if (!HAS_CHAR_GOT_WEAPON(playerPed, w))
                GIVE_WEAPON_TO_CHAR(playerPed, w, 9999, false);
            else
                SET_CHAR_AMMO(playerPed, w, 9999);
        }

        int32_t ep = g_CurrentEpisode ? *g_CurrentEpisode : 0;
        if (ep == 1) // TLAD
        {
            const uint32_t tladWeapons[] = { WEAPON_EPISODIC_1, WEAPON_EPISODIC_2, WEAPON_EPISODIC_6, WEAPON_EPISODIC_7 };
            for (uint32_t w : tladWeapons)
            {
                if (!HAS_CHAR_GOT_WEAPON(playerPed, w)) GIVE_WEAPON_TO_CHAR(playerPed, w, 9999, false);
                else SET_CHAR_AMMO(playerPed, w, 9999);
            }
        }
        else if (ep == 2) // TBoGT
        {
            const uint32_t tbogtWeapons[] = { WEAPON_EPISODIC_9, WEAPON_EPISODIC_10, WEAPON_EPISODIC_12, WEAPON_EPISODIC_14, WEAPON_EPISODIC_15, WEAPON_EPISODIC_16 };
            for (uint32_t w : tbogtWeapons)
            {
                if (!HAS_CHAR_GOT_WEAPON(playerPed, w)) GIVE_WEAPON_TO_CHAR(playerPed, w, 9999, false);
                else SET_CHAR_AMMO(playerPed, w, 9999);
            }
        }

        uint32_t armour = 0;
        GET_CHAR_ARMOUR(playerPed, &armour);
        if (armour < 100)
            ADD_ARMOUR_TO_CHAR(playerPed, 100 - armour);

        ShowToast("[SADOMOD] TUM SILAHLAR, MERMILER VE ZIRH VERILDI!", 1);
    }

    void HealAndFixVehicle(Ped playerPed)
    {
        if (!DOES_CHAR_EXIST(playerPed) || IS_CHAR_DEAD(playerPed))
            return;

        SET_CHAR_HEALTH(playerPed, 200);
        uint32_t armour = 0;
        GET_CHAR_ARMOUR(playerPed, &armour);
        if (armour < 100)
            ADD_ARMOUR_TO_CHAR(playerPed, 100 - armour);

        if (IS_CHAR_IN_ANY_CAR(playerPed))
        {
            Vehicle veh = 0;
            GET_CAR_CHAR_IS_USING(playerPed, &veh);
            if (veh)
            {
                FIX_CAR(veh);
                for (uint32_t t = 0; t < 4; ++t)
                    FIX_CAR_TYRE(veh, t);
                SET_VEHICLE_DIRT_LEVEL(veh, 0.0f);
                WASH_VEHICLE_TEXTURES(veh, 255);
            }
        }

        ShowToast("[SADOMOD] CAN, ZIRH VE ARAC YENILENDI!", 1);
    }

    // ---- Serbest Ucma Modu (Noclip) ----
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
        return static_cast<float>(std::clamp(dt, 0.001, 0.05));
    }

    void RestoreFlyEntity()
    {
        if (g_LastFlyEntity != 0)
        {
            if (g_LastFlyIsCar)
            {
                FREEZE_CAR_POSITION(g_LastFlyEntity, false);
                SET_CAR_COLLISION(g_LastFlyEntity, true);
            }
            else if (DOES_CHAR_EXIST(g_LastFlyEntity))
            {
                FREEZE_CHAR_POSITION(g_LastFlyEntity, false);
                SET_CHAR_COLLISION(g_LastFlyEntity, true);
                SET_CHAR_VELOCITY(g_LastFlyEntity, 0.0f, 0.0f, 0.0f);
            }
        }
        g_LastFlyEntity = 0;
        g_LastFlyIsCar  = false;
    }

    void UpdateFlyMode(Ped playerPed, float dt)
    {
        if (!g_FlyModeEnabled || !DOES_CHAR_EXIST(playerPed) || IS_CHAR_DEAD(playerPed))
        {
            RestoreFlyEntity();
            return;
        }

        bool inCar = IS_CHAR_IN_ANY_CAR(playerPed);
        int32_t target = playerPed;
        if (inCar)
        {
            Vehicle veh = 0;
            GET_CAR_CHAR_IS_USING(playerPed, &veh);
            if (veh) target = veh;
            else inCar = false;
        }

        if (g_LastFlyEntity != 0 && (g_LastFlyEntity != target || g_LastFlyIsCar != inCar))
            RestoreFlyEntity();

        g_LastFlyEntity = target;
        g_LastFlyIsCar  = inCar;

        if (inCar)
        {
            FREEZE_CAR_POSITION(target, true);
            SET_CAR_COLLISION(target, false);
        }
        else
        {
            FREEZE_CHAR_POSITION(target, true);
            SET_CHAR_COLLISION(target, false);
        }

        if (g_MenuOpen)
            return;

        Camera cam = 0;
        GET_ROOT_CAM(&cam);
        if (!cam)
            return;

        float crx = 0.0f, cry = 0.0f, crz = 0.0f;
        GET_CAM_ROT(cam, &crx, &cry, &crz);
        constexpr float D2R = 0.0174532925f;
        float pitch = crx * D2R;
        float yaw   = crz * D2R;

        float fx = -std::sin(yaw) * std::cos(pitch);
        float fy =  std::cos(yaw) * std::cos(pitch);
        float fz =  std::sin(pitch);
        float rx =  std::cos(yaw);
        float ry =  std::sin(yaw);

        float moveFwd = 0.0f, moveRight = 0.0f, moveUp = 0.0f;
        if ((GetAsyncKeyState('W') & 0x8000) != 0)        moveFwd += 1.0f;
        if ((GetAsyncKeyState('S') & 0x8000) != 0)        moveFwd -= 1.0f;
        if ((GetAsyncKeyState('D') & 0x8000) != 0)        moveRight += 1.0f;
        if ((GetAsyncKeyState('A') & 0x8000) != 0)        moveRight -= 1.0f;
        if ((GetAsyncKeyState(VK_SPACE) & 0x8000) != 0)   moveUp += 1.0f;
        if ((GetAsyncKeyState(VK_LCONTROL) & 0x8000) != 0 || (GetAsyncKeyState('C') & 0x8000) != 0) moveUp -= 1.0f;

        static constexpr float kSpeeds[4] = { 18.0f, 45.0f, 110.0f, 240.0f };
        float speed = kSpeeds[(g_FlySpeedIndex >= 0 && g_FlySpeedIndex < 4) ? g_FlySpeedIndex : 1];
        if ((GetAsyncKeyState(VK_SHIFT) & 0x8000) != 0)
            speed *= 2.5f;

        if (inCar) SET_CAR_HEADING(target, crz);
        else       SET_CHAR_HEADING(target, crz);

        if (moveFwd != 0.0f || moveRight != 0.0f || moveUp != 0.0f)
        {
            float px = 0.0f, py = 0.0f, pz = 0.0f;
            if (inCar) GET_CAR_COORDINATES(target, &px, &py, &pz);
            else       GET_CHAR_COORDINATES(target, &px, &py, &pz);

            float step = speed * dt;
            px += (fx * moveFwd + rx * moveRight) * step;
            py += (fy * moveFwd + ry * moveRight) * step;
            pz += (fz * moveFwd + moveUp) * step;

            if (inCar) SET_CAR_COORDINATES_NO_OFFSET(target, px, py, pz);
            else       SET_CHAR_COORDINATES_NO_OFFSET(target, px, py, pz);
        }
    }

    void ApplyWeatherPreset(int idx)
    {
        static constexpr uint32_t kWeathers[6] = { 0, 1, 3, 4, 7, 6 }; // ExtraSunny, Sunny, Cloudy, Rain, Lightning, Foggy
        uint32_t w = kWeathers[(idx >= 0 && idx < 6) ? idx : 0];
        FORCE_WEATHER_NOW(w);
    }

    void ApplyTimePreset(int idx)
    {
        static constexpr uint32_t kHours[4] = { 12, 18, 0, 7 };
        static constexpr uint32_t kMins[4]  = { 0, 30, 0, 0 };
        int i = (idx >= 0 && idx < 4) ? idx : 0;
        SET_TIME_OF_DAY(kHours[i], kMins[i]);
    }

    void TeleportToWaypoint(Ped playerPed)
    {
        int32_t blip = GET_FIRST_BLIP_INFO_ID(8); // 8 = BLIP_WAYPOINT in GTA IV
        if (!blip || !DOES_BLIP_EXIST(blip))
        {
            ShowToast("[SADOMOD] HARITADA ISARET (WAYPOINT) BULUNAMADI!", 0);
            return;
        }

        Vector3 wp{};
        GET_BLIP_COORDS(blip, &wp);

        REQUEST_COLLISION_AT_POSN(wp.x, wp.y, wp.z);
        LOAD_SCENE(wp.x, wp.y, wp.z);

        float groundZ = 0.0f;
        for (float probeZ = 400.0f; probeZ >= 40.0f; probeZ -= 60.0f)
        {
            GET_GROUND_Z_FOR_3D_COORD(wp.x, wp.y, probeZ, &groundZ);
            if (groundZ > 0.5f)
                break;
        }
        if (groundZ <= 0.5f)
            groundZ = (wp.z > 1.0f) ? wp.z : 35.0f;

        if (IS_CHAR_IN_ANY_CAR(playerPed))
        {
            Vehicle veh = 0;
            GET_CAR_CHAR_IS_USING(playerPed, &veh);
            if (veh)
                SET_CAR_COORDINATES_NO_OFFSET(veh, wp.x, wp.y, groundZ + 1.2f);
        }
        else
        {
            SET_CHAR_COORDINATES_NO_OFFSET(playerPed, wp.x, wp.y, groundZ + 1.0f);
        }

        ShowToast("[SADOMOD] HARITA ISARETINE ISINLANDI!", 1);
    }

    // ---- F5 Buyuk Yuksek Kontrastli Menu ----
    void ActivateMenuItem(int index, int dir, Player playerId, Ped playerPed)
    {
        switch (index)
        {
        case 0:
            g_VividColorMode = (g_VividColorMode + dir + 4) % 4;
            break;
        case 1:
            g_MarkersEnabled = !g_MarkersEnabled;
            break;
        case 2:
            g_VisualMode = (g_VisualMode + dir + 7) % 7;
            break;
        case 3:
            g_EnemyColorIndex = (g_EnemyColorIndex + dir + 4) % 4;
            break;
        case 4:
            g_EnemyAlphaIndex = (g_EnemyAlphaIndex + dir + 4) % 4;
            break;
        case 5:
            g_CrosshairStyle = (g_CrosshairStyle + dir + 6) % 6;
            break;
        case 6:
            g_CrosshairSize = (g_CrosshairSize + dir + 4) % 4;
            break;
        case 7:
            g_CrosshairThickness = (g_CrosshairThickness + dir + 4) % 4;
            break;
        case 8:
            g_CrosshairColor = (g_CrosshairColor + dir + 5) % 5;
            break;
        case 9:
            g_CrosshairAlwaysOn = !g_CrosshairAlwaysOn;
            break;
        case 10:
            g_GodModeEnabled = !g_GodModeEnabled;
            MaintainGodMode(playerId, playerPed, g_GodModeEnabled);
            break;
        case 11:
            g_InfiniteAmmoEnabled = !g_InfiniteAmmoEnabled;
            SET_PLAYER_FAST_RELOAD(playerId, g_InfiniteAmmoEnabled);
            break;
        case 12:
            g_NeverWantedEnabled = !g_NeverWantedEnabled;
            if (g_NeverWantedEnabled)
            {
                ALTER_WANTED_LEVEL(playerId, 0);
                SET_MAX_WANTED_LEVEL(0);
            }
            else
            {
                SET_MAX_WANTED_LEVEL(6);
            }
            break;
        case 13:
            g_FlyModeEnabled = !g_FlyModeEnabled;
            if (!g_FlyModeEnabled)
            {
                RestoreFlyEntity();
                ShowToast("[SADOMOD] UCMA MODU: KAPALI", 0);
            }
            else
            {
                ShowToast("[SADOMOD] UCMA MODU ACIK! WASD + SPACE (YUKARI) + CTRL/C (ASAGI)", 1, 4200);
            }
            break;
        case 14:
            g_FlySpeedIndex = (g_FlySpeedIndex + dir + 4) % 4;
            break;
        case 15:
            if (dir > 0) GiveAllWeaponsAndArmour(playerPed);
            break;
        case 16:
            if (dir > 0) HealAndFixVehicle(playerPed);
            break;
        case 17:
            if (dir > 0) TeleportToWaypoint(playerPed);
            break;
        case 18:
            g_WeatherIndex = (g_WeatherIndex + dir + 6) % 6;
            ApplyWeatherPreset(g_WeatherIndex);
            break;
        case 19:
            g_TimePresetIndex = (g_TimePresetIndex + dir + 4) % 4;
            ApplyTimePreset(g_TimePresetIndex);
            break;
        default:
            break;
        }
    }

    void HandleMenuInput(Player playerId, Ped playerPed)
    {
        if (IsKeyJustPressed(VK_F5))
        {
            g_MenuOpen = !g_MenuOpen;
            PlayToggleSound(g_MenuOpen ? 1 : 0);
            if (!g_MenuOpen && g_MenuTookControl)
            {
                SET_PLAYER_CONTROL(playerId, true);
                g_MenuTookControl = false;
            }
            return;
        }

        if (!g_MenuOpen)
        {
            if (g_MenuTookControl)
            {
                SET_PLAYER_CONTROL(playerId, true);
                g_MenuTookControl = false;
            }
            if (IsKeyJustPressed(VK_F2))
            {
                g_CrosshairStyle = (g_CrosshairStyle + 1) % 6;
                static constexpr const char* kCrossNames[6] = {
                    "[SADOMOD] CROSSHAIR: DAIRE",
                    "[SADOMOD] CROSSHAIR: ARTI (+)",
                    "[SADOMOD] CROSSHAIR: DAIRE + ARTI",
                    "[SADOMOD] CROSSHAIR: NOKTA + DAIRE",
                    "[SADOMOD] CROSSHAIR: T-NISANGAH",
                    "[SADOMOD] CROSSHAIR: KAPALI"
                };
                ShowToast(kCrossNames[g_CrosshairStyle], g_CrosshairStyle == 5 ? 0 : 2);
            }
            if (IsKeyJustPressed(VK_F6))
            {
                g_FlyModeEnabled = !g_FlyModeEnabled;
                ShowToast(g_FlyModeEnabled ? "[SADOMOD] UCMA MODU (F6): ACIK" : "[SADOMOD] UCMA MODU (F6): KAPALI",
                          g_FlyModeEnabled ? 1 : 0);
            }
            return;
        }

        if (!g_MenuTookControl)
        {
            SET_PLAYER_CONTROL(playerId, false);
            g_MenuTookControl = true;
        }

        if (IsKeyJustPressed(VK_BACK) || IsKeyJustPressed(VK_NUMPAD0))
        {
            g_MenuOpen = false;
            SET_PLAYER_CONTROL(playerId, true);
            g_MenuTookControl = false;
            PlayToggleSound(0);
            return;
        }

        if (IsKeyJustPressed(VK_UP) || IsKeyJustPressed(VK_NUMPAD8))
        {
            g_MenuIndex = (g_MenuIndex - 1 + kMenuItemCount) % kMenuItemCount;
            if (g_MenuIndex < g_MenuScrollOffset)
                g_MenuScrollOffset = g_MenuIndex;
            else if (g_MenuIndex >= g_MenuScrollOffset + kVisibleRows)
                g_MenuScrollOffset = g_MenuIndex - kVisibleRows + 1;
            PlayToggleSound(2);
        }
        else if (IsKeyJustPressed(VK_DOWN) || IsKeyJustPressed(VK_NUMPAD2))
        {
            g_MenuIndex = (g_MenuIndex + 1) % kMenuItemCount;
            if (g_MenuIndex < g_MenuScrollOffset)
                g_MenuScrollOffset = g_MenuIndex;
            else if (g_MenuIndex >= g_MenuScrollOffset + kVisibleRows)
                g_MenuScrollOffset = g_MenuIndex - kVisibleRows + 1;
            PlayToggleSound(2);
        }
        else if (IsKeyJustPressed(VK_RETURN) || IsKeyJustPressed(VK_NUMPAD5) || IsKeyJustPressed(VK_RIGHT) || IsKeyJustPressed(VK_NUMPAD6))
        {
            ActivateMenuItem(g_MenuIndex, 1, playerId, playerPed);
            PlayToggleSound(1);
        }
        else if (IsKeyJustPressed(VK_LEFT) || IsKeyJustPressed(VK_NUMPAD4))
        {
            ActivateMenuItem(g_MenuIndex, -1, playerId, playerPed);
            PlayToggleSound(2);
        }
    }

    void GetMenuItemDisplay(int index, const char** outLabel, const char** outValue, int* outR, int* outG, int* outB)
    {
        auto setBool = [&](bool on) {
            *outValue = on ? "[ACIK]" : "[KAPALI]";
            if (on) { *outR = 0;   *outG = 255; *outB = 95; }
            else    { *outR = 255; *outG = 85;  *outB = 85; }
        };

        switch (index)
        {
        case 0:
            *outLabel = "CANLI RENK MODU";
            if (g_VividColorMode == 0)      { *outValue = "< YUKSEK CANLI >"; *outR = 0; *outG = 255; *outB = 120; }
            else if (g_VividColorMode == 1) { *outValue = "< DOGAL CANLI >";  *outR = 120; *outG = 235; *outB = 255; }
            else if (g_VividColorMode == 2) { *outValue = "< MAKSIMUM CANLI >"; *outR = 255; *outG = 225; *outB = 75; }
            else                            { *outValue = "< KAPALI (ORIJINAL) >"; *outR = 255; *outG = 95; *outB = 95; }
            break;
        case 1:
            *outLabel = "3D DUSMAN ISARETCI";
            setBool(g_MarkersEnabled);
            break;
        case 2:
            *outLabel = "DUSMAN GORUNUMU";
            if (g_VisualMode == 0)      *outValue = "< INSAN VUCUT >";
            else if (g_VisualMode == 1) *outValue = "< INSAN VUCUT (KALIN) >";
            else if (g_VisualMode == 2) *outValue = "< SADECE KAFA >";
            else if (g_VisualMode == 3) *outValue = "< OK + KAFA HALKASI >";
            else if (g_VisualMode == 4) *outValue = "< DUZ CERCEVE (KUTU) >";
            else if (g_VisualMode == 5) *outValue = "< KOSESEL CERCEVE >";
            else                        *outValue = "< SADECE ISIK >";
            *outR = 120; *outG = 235; *outB = 255;
            break;
        case 3:
            *outLabel = "DUSMAN RENGI";
            if (g_EnemyColorIndex == 0)      { *outValue = "< KIRMIZI >"; *outR = 255; *outG = 85;  *outB = 85;  }
            else if (g_EnemyColorIndex == 1) { *outValue = "< MAVI >";    *outR = 90;  *outG = 185; *outB = 255; }
            else if (g_EnemyColorIndex == 2) { *outValue = "< YESIL >";   *outR = 80;  *outG = 255; *outB = 120; }
            else                             { *outValue = "< BEYAZ >";   *outR = 255; *outG = 255; *outB = 255; }
            break;
        case 4:
            *outLabel = "DUSMAN DOLGU / PARLAKLIK";
            if (g_EnemyAlphaIndex == 0)      *outValue = "< HAFIF >";
            else if (g_EnemyAlphaIndex == 1) *outValue = "< ORTA >";
            else if (g_EnemyAlphaIndex == 2) *outValue = "< YUKSEK >";
            else                             *outValue = "< TAM PARLAK >";
            *outR = 120; *outG = 235; *outB = 255;
            break;
        case 5:
            *outLabel = "CROSSHAIR SEKLI (F2)";
            if (g_CrosshairStyle == 0)      *outValue = "< DAIRE >";
            else if (g_CrosshairStyle == 1) *outValue = "< ARTI (+) >";
            else if (g_CrosshairStyle == 2) *outValue = "< DAIRE + ARTI >";
            else if (g_CrosshairStyle == 3) *outValue = "< NOKTA + DAIRE >";
            else if (g_CrosshairStyle == 4) *outValue = "< T-NISANGAH >";
            else                            *outValue = "< KAPALI >";
            *outR = 120; *outG = 235; *outB = 255;
            break;
        case 6:
            *outLabel = "CROSSHAIR BOYUTU";
            if (g_CrosshairSize == 0)      *outValue = "< 0.75x (KUCUK) >";
            else if (g_CrosshairSize == 1) *outValue = "< 1.00x (NORMAL) >";
            else if (g_CrosshairSize == 2) *outValue = "< 1.35x (BUYUK) >";
            else                           *outValue = "< 1.75x (COK BUYUK) >";
            *outR = 120; *outG = 235; *outB = 255;
            break;
        case 7:
            *outLabel = "CROSSHAIR KALINLIGI";
            if (g_CrosshairThickness == 0)      *outValue = "< INCE >";
            else if (g_CrosshairThickness == 1) *outValue = "< NORMAL >";
            else if (g_CrosshairThickness == 2) *outValue = "< KALIN >";
            else                                *outValue = "< COK KALIN >";
            *outR = 120; *outG = 235; *outB = 255;
            break;
        case 8:
            *outLabel = "CROSSHAIR RENGI";
            if (g_CrosshairColor == 0)      { *outValue = "< PARLAK YESIL >"; *outR = 0;   *outG = 255; *outB = 85;  }
            else if (g_CrosshairColor == 1) { *outValue = "< SARI >";         *outR = 255; *outG = 235; *outB = 0;   }
            else if (g_CrosshairColor == 2) { *outValue = "< TURKUAZ >";      *outR = 0;   *outG = 245; *outB = 255; }
            else if (g_CrosshairColor == 3) { *outValue = "< BEYAZ >";        *outR = 255; *outG = 255; *outB = 255; }
            else                            { *outValue = "< KIRMIZI >";      *outR = 255; *outG = 70;  *outB = 70;  }
            break;
        case 9:
            *outLabel = "CROSSHAIR GOSTERIMI";
            if (g_CrosshairAlwaysOn) { *outValue = "< HER ZAMAN >";     *outR = 0;   *outG = 255; *outB = 120; }
            else                     { *outValue = "< SILAH / NISAN >"; *outR = 120; *outG = 235; *outB = 255; }
            break;
        case 10:
            *outLabel = "OLUMSUZLUK (KARAKTER+ARAC)";
            setBool(g_GodModeEnabled);
            break;
        case 11:
            *outLabel = "SINIRSIZ SARJOR / MERMI";
            setBool(g_InfiniteAmmoEnabled);
            break;
        case 12:
            *outLabel = "POLIS / ARANMA YOK";
            setBool(g_NeverWantedEnabled);
            break;
        case 13:
            *outLabel = "UCMA MODU (F6)";
            setBool(g_FlyModeEnabled);
            break;
        case 14:
            *outLabel = "UCMA HIZI";
            if (g_FlySpeedIndex == 0)      *outValue = "< YAVAS >";
            else if (g_FlySpeedIndex == 1) *outValue = "< NORMAL >";
            else if (g_FlySpeedIndex == 2) *outValue = "< HIZLI >";
            else                           *outValue = "< COK HIZLI >";
            *outR = 120; *outG = 235; *outB = 255;
            break;
        case 15:
            *outLabel = "TUM SILAHLARI VE ZIRHI VER";
            *outValue = "[UYGULA]";
            *outR = 255; *outG = 230; *outB = 80;
            break;
        case 16:
            *outLabel = "CAN + ZIRH + ARAC TAMIR";
            *outValue = "[UYGULA]";
            *outR = 255; *outG = 230; *outB = 80;
            break;
        case 17:
            *outLabel = "HARITA ISARETINE ISINLAN";
            *outValue = "[UYGULA]";
            *outR = 255; *outG = 230; *outB = 80;
            break;
        case 18:
            *outLabel = "HAVA DURUMU";
            if (g_WeatherIndex == 0)      *outValue = "< GUNESLI >";
            else if (g_WeatherIndex == 1) *outValue = "< ACIK >";
            else if (g_WeatherIndex == 2) *outValue = "< BULUTLU >";
            else if (g_WeatherIndex == 3) *outValue = "< YAGMURLU >";
            else if (g_WeatherIndex == 4) *outValue = "< FIRTINALI >";
            else                          *outValue = "< SISLI >";
            *outR = 120; *outG = 235; *outB = 255;
            break;
        case 19:
            *outLabel = "SAAT (GUNUN ZAMANI)";
            if (g_TimePresetIndex == 0)      *outValue = "< OGLE (12:00) >";
            else if (g_TimePresetIndex == 1) *outValue = "< GUN BATIMI (18:30) >";
            else if (g_TimePresetIndex == 2) *outValue = "< GECE (00:00) >";
            else                             *outValue = "< SABAH (07:00) >";
            *outR = 120; *outG = 235; *outB = 255;
            break;
        default:
            *outLabel = ""; *outValue = ""; *outR = 255; *outG = 255; *outB = 255;
            break;
        }
    }

    void DrawAccessibleMenu(float aspect)
    {
        if (!g_MenuOpen)
            return;

        constexpr float panelWidth = 0.76f;
        constexpr float xLeft      = 0.50f - (panelWidth * 0.5f);
        constexpr float xRight     = xLeft + panelWidth;
        constexpr float splitX     = xRight - 0.30f;
        constexpr float valCenterX = xRight - 0.150f;
        constexpr float headerY    = 0.065f;
        constexpr float headerH    = 0.072f;
        constexpr float rowH       = 0.060f;
        constexpr float footerH    = 0.052f;
        constexpr float totalH     = headerH + (rowH * kVisibleRows) + footerH;

        constexpr float borderY = 0.0045f;
        float borderX = borderY / aspect;

        DrawRectTopLeft(xLeft - borderX, headerY - borderY, panelWidth + borderX * 2.0f, totalH + borderY * 2.0f, 0, 255, 95, 255);
        DrawRectTopLeft(xLeft, headerY, panelWidth, totalH, 8, 12, 18, 242);

        DrawRectTopLeft(xLeft, headerY, panelWidth, headerH, 0, 120, 48, 252);
        char headerText[64] = {};
        std::snprintf(headerText, sizeof(headerText), "SADOMOD GTA 4  (%d / %d)", g_MenuIndex + 1, kMenuItemCount);
        DrawTextCentered(headerText, 0.50f, headerY + 0.012f, 0.48f, 0.72f, 255, 255, 255, 255, true);

        float y = headerY + headerH;
        for (int r = 0; r < kVisibleRows; ++r)
        {
            int i = g_MenuScrollOffset + r;
            if (i >= kMenuItemCount)
                break;

            bool selected = (i == g_MenuIndex);
            if (selected)
                DrawRectTopLeft(xLeft, y, panelWidth, rowH, 255, 225, 0, 248);
            else if ((r % 2) == 0)
                DrawRectTopLeft(xLeft, y, panelWidth, rowH, 16, 22, 32, 236);
            else
                DrawRectTopLeft(xLeft, y, panelWidth, rowH, 24, 32, 46, 236);

            // Sutun ayirici ince cizgi
            DrawRectTopLeft(splitX, y + 0.006f, 0.0018f, rowH - 0.012f, selected ? 140 : 65, selected ? 120 : 85, selected ? 0 : 110, 190);

            const char* label = "";
            const char* value = "";
            int vr = 255, vg = 255, vb = 255;
            GetMenuItemDisplay(i, &label, &value, &vr, &vg, &vb);

            float textY = y + 0.012f;
            if (selected)
            {
                char selLabel[112] = {};
                std::snprintf(selLabel, sizeof(selLabel), "> %s", label);
                DrawTextLeft(selLabel, xLeft + 0.018f, textY, 0.32f, 0.47f, 0, 0, 0, 255, false);
                DrawTextCentered(value, valCenterX, textY, 0.32f, 0.47f, 0, 0, 0, 255, false);
            }
            else
            {
                DrawTextLeft(label, xLeft + 0.018f, textY, 0.32f, 0.47f, 255, 255, 255, 255, true);
                DrawTextCentered(value, valCenterX, textY, 0.32f, 0.47f, vr, vg, vb, 255, true);
            }

            DrawRectTopLeft(xLeft, y + rowH - 0.0015f, panelWidth, 0.0015f, 60, 80, 100, 180);
            y += rowH;
        }

        DrawRectTopLeft(xLeft, y, panelWidth, footerH, 10, 14, 22, 248);
        DrawTextCentered("YUKARI/ASAGI: Sec  |  ENTER / SAG-SOL: Degistir  |  F5 / BACKSPACE: Kapat",
            0.50f, y + 0.012f, 0.25f, 0.36f, 235, 245, 255, 255, true);
    }

    // ---- Ana Script Dongusu ----
    void UpdateTick()
    {
        float dt = GetFrameDeltaSeconds();
        if (IS_PAUSE_MENU_ACTIVE())
        {
            ClearRenderSnapshot();
            return;
        }

        Player playerId = CONVERT_INT_TO_PLAYERINDEX(GET_PLAYER_ID());
        if (!IS_PLAYER_PLAYING(playerId))
        {
            ClearRenderSnapshot();
            return;
        }

        Ped playerPed = 0;
        GET_PLAYER_CHAR(playerId, &playerPed);
        if (!playerPed || !DOES_CHAR_EXIST(playerPed))
        {
            ClearRenderSnapshot();
            return;
        }

        ULONGLONG now = GetTickCount64();
        if (g_InitTick == 0)
            g_InitTick = now;

        if (!g_WelcomeShown && !IS_SCREEN_FADED_OUT() && (now - g_InitTick) >= 1500)
        {
            g_WelcomeShown = true;
            ShowToast("SADOMOD GTA 4 AKTIF! MENU ICIN F5 TUSUNA BASIN.", 1, 4000);
        }

        HandleMenuInput(playerId, playerPed);

        if (g_GodModeEnabled)
            MaintainGodMode(playerId, playerPed, true);

        if (g_NeverWantedEnabled)
        {
            uint32_t wl = 0;
            STORE_WANTED_LEVEL(playerId, &wl);
            if (wl > 0)
                ALTER_WANTED_LEVEL(playerId, 0);
            SET_MAX_WANTED_LEVEL(0);
        }

        UpdateFlyMode(playerPed, dt);

        if (IS_CHAR_DEAD(playerPed))
        {
            ClearRenderSnapshot();
            float aspect = GetScreenAspect();
            DrawAccessibleMenu(aspect);
            DrawToastBanner();
            return;
        }

        if (g_InfiniteAmmoEnabled)
            MaintainInfiniteAmmo(playerId, playerPed);

        float aspect = GetScreenAspect();

        if (!IS_SCREEN_FADED_OUT())
        {
            if (!g_MenuOpen)
                DrawGreenCrosshair(playerId, playerPed, aspect);

            if (g_MarkersEnabled && !g_MenuOpen)
            {
                if (now - g_LastScanTick >= kScanIntervalMs)
                {
                    g_LastScanTick = now;
                    ScanEnemies(playerId, playerPed);
                }
                DrawEnemies(aspect);
            }
            else
            {
                ClearRenderSnapshot();
            }
        }
        else
        {
            ClearRenderSnapshot();
        }

        DrawAccessibleMenu(aspect);
        DrawToastBanner();

        // Sol ust durum gostergesi
        if (g_MarkersEnabled || g_GodModeEnabled || g_VividColorMode != 3)
            DRAW_RECT(0.010f, 0.018f, 0.007f, 0.012f, 0, 255, 65, 225);
        else
            DRAW_RECT(0.010f, 0.018f, 0.007f, 0.012f, 150, 150, 150, 180);
    }

    void __cdecl HookScriptsProcess()
    {
        if (g_OrigScriptsProcess)
            g_OrigScriptsProcess();

        if (!g_FinalEndSceneHooked)
        {
            static int s_Tries = 0;
            if (s_Tries < 10)
            {
                ++s_Tries;
                InstallFinalEndSceneHook();
            }
        }

        bool paused = (g_UserPause && *g_UserPause) || (g_ScriptPause && *g_ScriptPause);
        if (paused)
        {
            ClearRenderSnapshot();
            return;
        }

        // Bazi native'ler aktif bir scrThread bekler
        static uint8_t dummyThread[512] = {};
        bool restored = false;
        void* prevThread = nullptr;
        if (g_CurrentScriptThread && *g_CurrentScriptThread == nullptr)
        {
            prevThread = *g_CurrentScriptThread;
            *g_CurrentScriptThread = dummyThread;
            restored = true;
        }

        __try
        {
            UpdateTick();
        }
        __except (EXCEPTION_EXECUTE_HANDLER)
        {
        }

        if (restored && g_CurrentScriptThread)
            *g_CurrentScriptThread = prevThread;
    }

    // ---- Baslatma (Engine Imzalarini Coz & Kancala) ----
    void InitSadoMod()
    {
        InitializeCriticalSection(&g_RenderLock);
        g_RenderLockInit = true;
        Log("SadoMOD GTA 4 initializing...");

        // 1. Native table / GetNativeAddress
        auto natMatches = FindPatternAll("56 8B 35 ? ? ? ? 85 F6 75 06 33 C0 5E C2 04 00 53 57 8B 7C 24 10", 4);
        if (!natMatches.empty())
        {
            uint8_t* natFn = (natMatches.size() >= 2) ? natMatches[1] : natMatches[0];
            g_GetNativeAddress = reinterpret_cast<void* (__stdcall*)(uint32_t)>(natFn);
            Log("GetNativeAddress @ %p (matches=%u)", natFn, static_cast<unsigned>(natMatches.size()));
        }
        else
        {
            uint8_t* szPat = FindPattern("8B 35 ? ? ? ? 85 F6 75 06 33 C0 5E C2 04 00 53 57 8B 7C 24 10");
            uint8_t* tbPat = FindPattern("8B 1D ? ? ? ? 8B CF 8B 04 D3 3B C7 74 19 8D 64 24 00 85 C0");
            if (szPat) g_NativeTableSize = *reinterpret_cast<uint32_t**>(szPat + 2);
            if (tbPat) g_NativeTable     = *reinterpret_cast<uint32_t***>(tbPat + 2);
            Log("NativeTable fallback size=%p table=%p", g_NativeTableSize, g_NativeTable);
        }

        // 2. s_CurrentThread
        uint8_t* thrPat = FindPattern("8B 35 ? ? ? ? 8B 47 ? FF 77");
        if (!thrPat) thrPat = FindPattern("89 3D ? ? ? ? E8 ? ? ? ? 83 7D");
        if (thrPat)
        {
            g_CurrentScriptThread = *reinterpret_cast<void***>(thrPat + 2);
            Log("s_CurrentThread @ %p", g_CurrentScriptThread);
        }

        // 3. CPedPool
        uint8_t* pedPat = FindPattern("8B 3D ? ? ? ? 8B F1 8B 47");
        if (!pedPat) pedPat = FindPattern("8B 15 ? ? ? ? 81 EC ? ? ? ? 8B C1");
        if (pedPat)
        {
            g_PedPool = *reinterpret_cast<fwBasePool***>(pedPat + 2);
            Log("pPedPool @ %p", g_PedPool);
        }

        // 4. Current Episode
        uint8_t* epPat = FindPattern("83 3D ? ? ? ? ? 75 0F 6A 02");
        if (epPat)
        {
            g_CurrentEpisode = *reinterpret_cast<int32_t**>(epPat + 2);
            Log("pCurrentEpisode @ %p", g_CurrentEpisode);
        }

        // 5. CTimer pause flags (1.2.0.x ve eski surumler)
        uint8_t* pausePat = FindPattern("0F B6 0D ? ? ? ? 0F B6 C0 0B C1");
        if (pausePat)
        {
            g_UserPause   = *reinterpret_cast<bool**>(pausePat + 3);
            g_ScriptPause = *reinterpret_cast<bool**>(pausePat + 15);
        }
        else
        {
            pausePat = FindPattern("0F B6 0D ? ? ? ? 0F B6 15 ? ? ? ? 33 C0 0B C1");
            if (pausePat)
            {
                g_UserPause   = *reinterpret_cast<bool**>(pausePat + 3);
                g_ScriptPause = *reinterpret_cast<bool**>(pausePat + 10);
            }
        }
        Log("Pause flags: user=%p script=%p", g_UserPause, g_ScriptPause);

        // 6. Canli Renk Modu: CPostFX::ProcessPostProcess icindeki deSatContrastGamma ve ColorCorrect CALL'lari
        uint8_t* pfxPat = FindPattern("F3 0F 10 05 ? ? ? ? F3 0F 59 C6 F3 0F 11 4C 24");
        if (pfxPat && pfxPat[0x57] == 0xE8 && pfxPat[0x77] == 0xE8)
        {
            g_OrigSetPostFxDeSat        = reinterpret_cast<FnSetShaderParam>(HookRelCall(pfxPat + 0x57, HookSetPostFxDeSat));
            g_OrigSetPostFxColorCorrect = reinterpret_cast<FnSetShaderParam>(HookRelCall(pfxPat + 0x77, HookSetPostFxColorCorrect));
            Log("PostFX VividColor hooks installed @ %p (+0x57, +0x77)", pfxPat);
        }
        else
        {
            Log("PostFX pattern not matched (pfxPat=%p)", pfxPat);
        }

        // 7. CTheScripts::Process ana oyun dongusu kancasi
        uint8_t* gpPat = FindPattern("E8 ? ? ? ? E8 ? ? ? ? E8 ? ? ? ? B9 ? ? ? ? E8 ? ? ? ? E8 ? ? ? ? E8 ? ? ? ? E8 ? ? ? ? B9");
        if (gpPat && gpPat[0x1E] == 0xE8)
        {
            g_OrigScriptsProcess = reinterpret_cast<FnScriptsProcess>(HookRelCall(gpPat + 0x1E, HookScriptsProcess));
            Log("CTheScripts::Process hooked @ %p -> orig=%p", gpPat + 0x1E, g_OrigScriptsProcess);
        }
        else
        {
            Log("ERROR: CGameProcess pattern not found!");
        }

        // 8. D3D9 GPU Overlay kancasi (oyunun son EndScene cagrisini dogrudan kancala; COM vtable'a dokunmaz)
        if (!InstallFinalEndSceneHook())
            Log("Final EndScene pattern not matched at DllMain; will retry on script tick");
    }
}

BOOL APIENTRY DllMain(HMODULE hModule, DWORD reason, LPVOID)
{
    if (reason == DLL_PROCESS_ATTACH)
    {
        DisableThreadLibraryCalls(hModule);
        InitSadoMod();
    }
    return TRUE;
}
