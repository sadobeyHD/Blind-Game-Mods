#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <malloc.h>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include "natives.h"
#include "gta6_vehicles.h"
#include "gta6_locations.h"
#include "gta6_missions.h"
#include "gta6_weapons.h"
#include "gta6_body_shape.h"
#include "gta6_suits.h"
#include "gta6_noclip.h"
#include "gta6_super_jump.h"
#include "gta6_combat_moves.h"
#include "gta6_style.h"
#include "gta6_mandy.h"
#include "gta6_menu_sounds.h"
#include "gta6_smooth_cursor.h"

namespace
{
    // ---- Sabitler & Native Kimlikleri (GTA 6 Build 1.0.2.1 / 1794606036) ----
    constexpr uint64_t kNidGetPlayerWantedLevel      = 0xF6740262543ACD06ull;
    constexpr uint64_t kNidPoliceIgnorePlayer        = 0x3CDC5451252F7504ull;
    constexpr uint64_t kNidGetPedNearbyPeds          = 0x8173B594DC070A03ull;
    constexpr uint64_t kNidGetPedNearbyVehicles      = 0x05DEF27D30079634ull;
    constexpr uint64_t kNidGetScreenCoordFromWorld   = 0x3374F13934AF2850ull;
    constexpr uint64_t kNidGetCurrentPedWeapon       = 0x465FE2ABC5781BB4ull;
    constexpr uint64_t kNidGetMaxAmmo                = 0x85DF36CC23E9EDD3ull;
    constexpr uint64_t kNidSetWeatherType            = 0x01F6A4A5A6E8B0E5ull;
    constexpr uint64_t kNidSetWeatherFrozen          = 0x247EEB5028B53208ull;
    constexpr uint64_t kNidClearWeatherPersist       = 0xECE1B51627A201A3ull;
    constexpr uint64_t kNidClearOverrideWeather      = 0x9001C33C7F5C670Eull;
    constexpr uint64_t kNidSetThermalVision          = 0xC9A1158E603136A2ull;
    constexpr uint64_t kNidDrawLightWithRange        = 0xF206D80B2D261FB3ull;
    constexpr uint64_t kNidGetPedBoneIndex           = 0x41A551CEC0BD72F7ull;
    constexpr uint64_t kNidGetPedBoneCoords          = 0xBF1794B1E83F8039ull;
    constexpr uint64_t kNidGetWorldPosOfEntityBone   = 0xCB97E35A7D305AF1ull;
    constexpr uint64_t kNidGetInteriorFromEntity     = 0xA89B909E4BE89767ull;
    constexpr uint64_t kNidMakePedDropWeapon         = 0x1AFD2C98310B39A2ull;

    constexpr uint32_t kHashJasonPersChar            = 0x072B3FF4u;
    constexpr uint32_t kHashLuciaPersChar            = 0xD058819Fu;
    constexpr int      kRagdollBlockAll              = 0x3FFFF & ~(1 << 12);

    // RAGE 9 (RDR2 / GTA 6) birincil kemik tag'leri + GTA 5 yedek tag'leri
    struct BoneTagPair { int primary; int fallback; };
    constexpr BoneTagPair kBoneHead      = { 21030, 31086 }; // 0x5226 SKEL_HEAD
    constexpr BoneTagPair kBoneNeck      = { 14283, 39317 }; // 0x37CB SKEL_NECK0
    constexpr BoneTagPair kBoneSpine3    = { 14413, 24818 }; // 0x384D SKEL_SPINE3
    constexpr BoneTagPair kBoneSpine1    = { 14411, 24816 }; // 0x384B SKEL_SPINE1
    constexpr BoneTagPair kBonePelvis    = { 56200, 11816 }; // 0xDB88 SKEL_PELVIS
    constexpr BoneTagPair kBoneLUpperArm = { 37873, 45509 }; // 0x93F1 SKEL_L_UPPERARM
    constexpr BoneTagPair kBoneLForearm  = { 53675, 61163 }; // 0xD1AB SKEL_L_FOREARM
    constexpr BoneTagPair kBoneLHand     = { 34606, 18905 }; // 0x872E SKEL_L_HAND
    constexpr BoneTagPair kBoneRUpperArm = { 46065, 40269 }; // 0xB3F1 SKEL_R_UPPERARM
    constexpr BoneTagPair kBoneRForearm  = { 54187, 28252 }; // 0xD3AB SKEL_R_FOREARM
    constexpr BoneTagPair kBoneRHand     = { 22798, 57005 }; // 0x590E SKEL_R_HAND
    constexpr BoneTagPair kBoneLThigh    = { 65478, 58271 }; // 0xFFC6 SKEL_L_THIGH
    constexpr BoneTagPair kBoneLCalf     = { 55120, 63931 }; // 0xD750 SKEL_L_CALF
    constexpr BoneTagPair kBoneLFoot     = { 45454, 14201 }; // 0xB18E SKEL_L_FOOT
    constexpr BoneTagPair kBoneRThigh    = {  6884, 51826 }; // 0x1AE4 SKEL_R_THIGH
    constexpr BoneTagPair kBoneRCalf     = { 43312, 36864 }; // 0xA930 SKEL_R_CALF
    constexpr BoneTagPair kBoneRFoot     = { 33646, 52301 }; // 0x836E SKEL_R_FOOT

    constexpr float kMaxEnemyDistance = 150.0f;
    constexpr ULONGLONG kScanIntervalMs = 350;
    constexpr double kHostileMemorySec = 4.0;
    constexpr int kMenuItemCount = 12;
    constexpr int kPlayerMenuItemCount = 21;
    constexpr int kVisualMenuItemCount = 8;
    constexpr int kFlyMenuItemCount = 3;
    constexpr int kWeatherMenuItemCount = 15;
    constexpr int kBodyShapeMenuItemCount = 17;
    constexpr int kSettingsMenuItemCount = 13;
    constexpr int kWeaponHeaderRows = 6;
    constexpr int kSuitHeaderRows = 5;
    constexpr int kStyleHeaderRows = 4;
    constexpr int kLocHeaderRows = 6;
    constexpr int kVisibleRows = 10;

    // ---- GTA 6 Build 1.0.2.1 (1794606036) Zemin Kar & Fizik (CFallenSnowMgr) ----
    constexpr uint32_t kBuild1021Timestamp       = 1794606036u;
    constexpr uint64_t kRvaFallenSnowMgr         = 0x092E32C8ull;
    constexpr uint64_t kRvaFallenSnowLevel       = 0x09165248ull;
    constexpr uint64_t kRvaSnowMaskTex           = 0x09165038ull;
    constexpr uint64_t kRvaFallenSnowSeason0     = 0x09165040ull;
    constexpr uint64_t kRvaFallenSnowSeason2     = 0x091650B0ull;
    constexpr uint64_t kRvaWeatherSnowOverride   = 0x0AB46408ull;
    constexpr uint64_t kRvaTexNoneWhite          = 0x09F361D0ull;
    constexpr uint64_t kRvaFallenSnowSetMode     = 0x03A07550ull;
    constexpr uint64_t kRvaFallenSnowCreateBuf   = 0x00AD0AD0ull;

    // ---- GTA 6 Build 1.0.2.1 (1794606036) Direct In-VM Story Replay Sandbox & Pause Controls ----
    constexpr uint64_t kRvaPauseSafeTickTarget      = 0x00B0C990ull;
    constexpr uint64_t kRvaScrThreads               = 0x09DF7858ull;
    constexpr uint64_t kRvaScrTypeMapCap            = 0x0AAE3870ull;
    constexpr uint64_t kRvaScrTypeMapPtr            = 0x0AAE3878ull;
    constexpr uint64_t kRvaMissionFlag              = 0x09E40E38ull;
    constexpr uint64_t kRvaUiScriptEventMgr         = 0x074FC240ull;
    constexpr uint64_t kRvaGameModeMgr              = 0x0AAE3B70ull;
    constexpr uint64_t kRvaFnScrGcScopeEnter        = 0x00644B10ull;
    constexpr uint64_t kRvaFnScrGcScopeExit         = 0x00644920ull;
    constexpr uint64_t kRvaFnScrVmSwitchThread      = 0x00066080ull;
    constexpr uint64_t kRvaFnScrVmRestoreThread     = 0x00065FD0ull;
    constexpr uint64_t kRvaFnScrGcHandleResolve     = 0x01540FD0ull;
    constexpr uint64_t kRvaFnScrVmInvokeMethod      = 0x00051860ull;
    constexpr uint64_t kRvaFnGetMissionReplayFlags  = 0x014EAB50ull;
    constexpr uint64_t kRvaFnDispatchUiScriptEvent  = 0x01B96760ull;
    constexpr uint64_t kRvaFnStatIdIsUnlockedMiss   = 0x0332FAD0ull;
    constexpr uint64_t kRvaFnStatIdSetInt           = 0x0332F990ull;
    constexpr uint64_t kRvaFnMarkGameModeForExit    = 0x05B78330ull;
    constexpr uint64_t kRvaFnLaunchGameMode         = 0x03C2B030ull;

    constexpr uint32_t kHashScriptMain              = 0x5B5EEFFEu;
    constexpr uint32_t kHashScrProgImp01            = 0x08D17348u;
    constexpr uint32_t kHashScrProgImp03            = 0x17CA1D94u;
    constexpr uint32_t kScrTypeIdMissionReplay      = 0x4861u;
    constexpr uint32_t kScrPcStoryTickSteady        = 0x03652Du;
    constexpr uint32_t kScrPcResolveMissionGuid     = 0x049A45u;
    constexpr uint32_t kScrPcStartReplayMoveNext    = 0x7A1FFEu;

    constexpr uint64_t kOffScrThreadProgPtr         = 0x270ull;
    constexpr uint64_t kOffScrThreadTickHandle      = 0x2B0ull;
    constexpr uint64_t kOffScrThreadScriptHash      = 0x2B8ull;
    constexpr uint64_t kOffScrThreadState           = 0x344ull;
    constexpr uint64_t kOffScrProgTypesPtr          = 0x30ull;
    constexpr uint64_t kOffScrProgImportsCnt        = 0x144ull;
    constexpr uint64_t kOffScrProgImportsPtr        = 0x148ull;

    constexpr uint32_t kHashUiChannelPause          = 0x01C46AD2u;
    constexpr uint32_t kHashUiEventItemSelected     = 0xB841988Cu;
    constexpr uint32_t kHashUiEventSkipStage        = 0xB0D1F534u;
    constexpr uint32_t kHashUiEventRestartStage     = 0x1BA4EF77u;
    constexpr uint32_t kHashUiEventRestartMission   = 0x686063B4u;
    constexpr uint32_t kHashUiEventQuitMission      = 0xC9738CD6u;
    constexpr uint32_t kHashStatBaseHighestMedal    = 0x88B7A27Fu;
    constexpr uint32_t kHashMissionGateProlo        = 0x62131F35u;
    constexpr uint32_t kHashMissionGateChase        = 0x03DA4607u;
    constexpr uint32_t kHashMissionGateCh2          = 0x3C9B93B4u;
    constexpr uint32_t kHashMissionGateCh3          = 0x44457A80u;
    constexpr uint32_t kHashMissionGateCh4          = 0x2625203Au;
    constexpr uint32_t kHashMissionGateCh5          = 0x5F04E6E1u;
    constexpr uint32_t kGameModeKeyStory000         = 0x1DE05EB0u;

    struct WeatherPresetDef
    {
        const char* internalName;
        const char* trLabel;
        const char* trDesc;
    };

    constexpr WeatherPresetDef kWeatherPresets[] = {
        { "AM_Sunny",             "Güneşli",                "Parlak güneşli ve açık Vice City havası." },
        { "AM_Clear",             "Açık Gökyüzü",           "Bulutsuz, berrak ve ferah gökyüzü." },
        { "AM_HighPressure",      "Yüksek Basınç (Berrak)", "Çok net görüş mesafeli berrak hava." },
        { "AM_Clear_cool",        "Serin ve Açık",          "Hafif serin tonlu açık gökyüzü." },
        { "AM_Scattered_Clouds",  "Parçalı Bulutlu",        "Gökyüzünde dağınık beyaz bulutlar." },
        { "AM_Clouds",            "Bulutlu",                "Orta yoğunlukta bulutlu hava." },
        { "AM_Mixed",             "Karışık Bulutlu",        "Güneş ve yoğun bulut geçişli değişken hava." },
        { "AM_Overcast_Bright",   "Aydınlık Kapalı",        "Güneşi örten ama aydınlık bulut örtüsü." },
        { "AM_Overcast",          "Kapalı / Kara Bulutlu",  "Yoğun gri bulutlu kasvetli gökyüzü." },
        { "AM_Misty",             "Hafif Sisli (Puslu)",    "Ufukta hafif sis ve yumuşak atmosfer." },
        { "AM_Fog",               "Sisli",                  "Görüş mesafesini azaltan yoğun sis." },
        { "AM_VeryFoggy",         "Yoğun Sisli",            "Çok kalın, ağır sis tabakası." },
        { "AM_Seafog",            "Deniz Sisi",             "Kıyıdan şehre yayılan okyanus sisi." },
        { "AM_VeryHaze",          "Sıcak Pus / Buhar",      "Nemli ve sıcak tropikal pus." },
        { "AM_Drizzle",           "Çiseleyen Yağmur",       "Hafif çiseleyen yağmur ve ıslak zemin." },
        { "AM_Shower",            "Kısa Sağanak",           "Ani bastıran tropikal sağanak yağış." },
        { "AM_Rain",              "Yağmurlu",               "Sürekli yağmur, ıslak yollar ve su birikintileri." },
        { "AM_HeavyRain",         "Şiddetli Yağmur",        "Çok yoğun sağanak yağış ve düşük görüş." },
        { "AM_Thunder",           "Gök Gürültülü",          "Gök gürültülü ve yoğun yağmurlu fırtına." },
        { "AM_Thunder_Lightning", "Şimşekli Fırtına",       "Sık şimşek çakan dramatik fırtına." },
        { "AM_Thunder_Storm",     "Gök Gürültülü Fırtına",  "Ağır rüzgar, şimşek ve sağanak fırtına." },
        { "AM_Tropical_Storm",    "Tropikal Fırtına",       "Leonida kıyılarına özgü sert tropikal fırtına." },
        { "AM_Hurricane",         "Kasırga (Hurricane)",    "Aşırı rüzgar, dev dalgalar ve kasırga koşulları!" },
        { "SandStorm",            "Kum Fırtınası",          "Tozlu, sarı tonlu kum fırtınası atmosferi." },
    };
    constexpr int kWeatherPresetCount = static_cast<int>(sizeof(kWeatherPresets) / sizeof(kWeatherPresets[0]));

    // ---- Mod Ayarlari ----
    bool g_EspEnabled         = true;   // F3
    int  g_EnemyVisualStyle   = 0;      // 0=Insan Vucut (Dolgu), 1=Kalin Dolgu, 2=Koseli Kutu+Dolgu, 3=Duz Kutu, 4=Kafa+Isik
    int  g_EnemyColorIndex    = 0;      // 0=Parlak Kirmizi, 1=Sari, 2=Turkuaz, 3=Pembe, 4=Beyaz
    int  g_EnemyAlphaIndex    = 2;      // 0=%25, 1=%50, 2=%75, 3=%100
    int  g_CrosshairStyle     = 0;      // 0=Daire, 1=Arti, 2=Daire+Arti, 3=Nokta+Daire, 4=T, 5=Kapali
    int  g_CrosshairSize      = 1;      // 0=Normal, 1=Buyuk, 2=Cok Buyuk, 3=Dev
    int  g_CrosshairColor     = 0;      // 0=Parlak Yesil, 1=Sari, 2=Turkuaz, 3=Beyaz, 4=Kirmizi
    bool g_CrosshairAlwaysOn  = true;   // true=Her Zaman Acik, false=Sadece Silah/Nisan
    bool g_GodModeEnabled     = true;   // Karakter Olumsuzlugu + Dusmeme + Sinirsiz Dayaniklilik
    bool g_VehicleGodRepairEnabled = false; // Arac Tamiri & Hasarsizlik (Acik=hasar almaz, Kapali=hasar alir)
    bool g_FirstPersonEnabled = false;  // F4: 1. Sahis Kamera Modu (Yaya)
    bool g_InfiniteAmmoEnabled = true;  // Sinirsiz Sarjor / Mermi
    bool g_NeverWantedEnabled = true;   // Polis Aranmasi Kapali (true=Aranma Yok, false=Normal Aranma)
    bool g_FlyModeEnabled     = false;  // F2: Serbest Ucma Modu (Noclip)
    int  g_FlySpeedIndex      = 1;      // 0=Yavas, 1=Normal, 2=Hizli, 3=Cok Hizli
    int  g_FlyCamMode         = 0;      // 0=Dogal Kamera, 1=Serbest Mouse (%10)
    bool g_DaylightLockEnabled = false; // F8: Aydinlik Gunduz Kilidi (12:00 + Gunesli)
    int  g_WeaponSetIndex     = 2;      // 0=Temel, 1=Silahsor, 2=Agir Silahlar, 3=Gizli
    int  g_UiScaleIndex       = 1;      // 0=Kompakt, 1=Orta, 2=Buyuk, 3=Cok Buyuk
    int  g_UiThemeMode        = 1;      // 0=Klasik, 1=Modern (Yan Menu), 2=Ust Sekmeli (Yatay), 3=Kompakt (Kenar)
    int  g_UiMenuPosIndex     = 2;      // 0=Sol, 1=Orta, 2=Sag
    int  g_UiBgColorIndex     = 0;      // 0..8 Arka Plan Rengi (7: Okyanus Degrade, 8: Visne Degrade)
    int  g_UiBgOpacityIndex   = 7;      // 0..7 (%30..%96) Arka Plan Opakligi
    int  g_UiCursorSizeIndex  = 2;      // 0=Normal, 1=Orta, 2=Buyuk, 3=Cok Buyuk, 4=Dev
    int  g_UiCursorColorIndex = 1;      // 0=Beyaz, 1=Sari, 2=Yesil, 3=Turkuaz, 4=Kirmizi, 5=Pembe, 6=Turuncu
    int  g_UiTextColorIndex     = 0;      // 0=Beyaz, 1=Sari, 2=Turuncu, 3=Yesil, 4=Mavi
    int  g_UiFontIndex          = 0;      // 0=Segoe UI, 1=Bahnschrift (Modern), 2=Segoe UI Kalin, 3=Verdana Kalin
    bool g_UiSoundsEnabled      = true;   // Menu ses efektleri (varsayilan acik)
    bool g_UiWheelSoundsEnabled = true;   // Mouse tekerlegi ses efektleri (yukari/asagi)
    int  g_UiSoundVolIndex      = 3;      // 0=Kapali, 1=%25, 2=%50, 3=%75, 4=%100
    int  g_MenuToggleKeyIndex = 0;      // 0=F5, 1=F1
    sado_sfx::Player g_MenuSfx;
    sado_cursor::Engine g_SmoothCursor;

    inline int CurrentMenuToggleVk()
    {
        return (g_MenuToggleKeyIndex == 1) ? VK_F1 : VK_F5;
    }

    inline const char* CurrentMenuToggleKeyName()
    {
        return (g_MenuToggleKeyIndex == 1) ? "F1" : "F5";
    }

    void PlayMenuSfx(sado_sfx::Id id, bool ignoreMute = false)
    {
        if (!ignoreMute && !g_UiSoundsEnabled)
            return;
        static constexpr float kVols[5] = { 0.0f, 0.25f, 0.50f, 0.75f, 1.0f };
        float v = kVols[std::clamp(g_UiSoundVolIndex, 0, 4)];
        if (ignoreMute && v <= 0.01f)
            v = 0.75f;
        if (v > 0.01f)
            g_MenuSfx.Play(id, v);
    }
    bool g_SpawnWarpIn        = true;   // Arac cagirinca icine bin

    // ---- Hava Durumu & Atmosfer Ayarlari ----
    int  g_WeatherIndex       = 0;      // kWeatherPresets index
    int  g_SnowLevelIndex     = 0;      // 0=Kapali, 1=%25, 2=%50, 3=%75, 4=%100
    int  g_SnowDepthIndex     = 2;      // 0=Ince(10cm), 1=Orta(25cm), 2=Kalin(45cm), 3=Cok Kalin(70cm)
    bool g_WeatherLocked      = false;  // Secili hava durumunu kilitle
    int  g_WeatherCycleIndex  = 0;      // 0=Kapali, 1=1 Dk, 2=3 Dk, 3=5 Dk, 4=10 Dk
    int  g_RainLevelIndex     = 0;      // 0=Otomatik, 1=%0, 2=%25, 3=%50, 4=%75, 5=%100
    int  g_WindSpeedIndex     = 0;      // 0=Otomatik, 1=0, 2=4, 3=10, 4=20, 5=35 m/s
    int  g_WindDirIndex       = 0;      // 0=Otomatik, 1..8=K,KD,D,GD,G,GB,B,KB
    int  g_WaveLevelIndex     = 0;      // 0=Normal(1.0), 1=Sakin(0.0), 2=Hafif(0.5), 3=Dalgali(2.0), 4=Firtina(3.0), 5=Dev(5.0)
    int  g_TimePresetIndex    = 0;      // 0=Degistirme, 1..7=Safak..Gece Yarisi
    bool g_ClockFrozen        = false;  // Saati dondur
    bool g_NightVisionEnabled = false;  // Gece gorusu
    bool g_ThermalVisionEnabled = false;// Termal gorus

    // ---- Calisma Durumu ----
    enum SubMenuId
    {
        SUB_NONE = 0,
        SUB_VEHICLE_SPAWNER = 1,
        SUB_TELEPORT_PLACES = 2,
        SUB_WEATHER_CONDITIONS = 3,
        SUB_PLAYER_COMBAT = 4,
        SUB_VISUAL_ASSIST = 5,
        SUB_FLY_MODE = 6,
        SUB_STORY_MISSIONS = 7,
        SUB_WEAPONS_MENU = 8,
        SUB_BODY_SHAPE = 9,
        SUB_SUITS_MENU = 10,
        SUB_SETTINGS_MENU = 11,
        SUB_STYLE_MENU = 12
    };

    struct SavedFavLoc
    {
        std::string name;
        float x = 0.0f;
        float y = 0.0f;
        float z = 0.0f;
    };

    HMODULE g_Module = nullptr;
    bool g_MenuOpen = false;
    SubMenuId g_SubMenu = SUB_NONE;
    int g_MenuIndex = 0;
    int g_MenuScrollOffset = 0;
    int g_VehMenuIndex = 0;
    int g_VehMenuScroll = 0;
    int g_VehCatIndex = 0;
    bool g_SpawnFilterCapture = true;
    std::string g_VehSearch;
    std::vector<int> g_VehSearchIndices;
    int g_PendingSpawnVehIdx = -1;
    Vehicle g_LastSpawnedVeh = {};

    // Hizli Isinlanma (152+ Mekan + Favoriler + En Yakin Metro/Tren/Otobus)
    int g_LocMenuIndex = 0;
    int g_LocMenuScroll = 0;
    int g_WeatherMenuIndex = 0;
    int g_WeatherMenuScroll = 0;
    int g_PlayerMenuIndex = 0;
    int g_PlayerMenuScroll = 0;
    int g_VisualMenuIndex = 0;
    int g_VisualMenuScroll = 0;
    int g_FlyMenuIndex = 0;
    int g_FlyMenuScroll = 0;
    int g_SettingsMenuIndex = 0;
    int g_SettingsMenuScroll = 0;
    int g_ModernCatIndex = 0;
    bool g_ModernSidebarFocus = false;
    float g_ModernPrevMouseX = -1.0f;
    float g_ModernPrevMouseY = -1.0f;
    uint32_t g_ModernPrevMouseBtns = 0;
    int32_t g_ModernPrevMouseWheel = 0;
    bool g_ModernMouseInit = false;
    int g_MissionMenuIndex = 0;
    int g_MissionMenuScroll = 0;
    int g_MissionCatIndex = 0;       // 0=Ana Hikaye, 1=Tumu, 2..6=Bolum 1..5, 7=Diger/Yan, 8=Aktif
    int g_MissionActionMode = 0;     // 0=Gorevi Baslat (Aninda Replay), 1=Flow Jump, 2=Flow Pass, 3=Flow Arm
    int g_MissionCtrlAction = 0;     // 0=Gorevden Cik, 1=Asamayi Gec, 2=Asamayi Yeniden Baslat, 3=Gorevi Yeniden Baslat
    std::string g_MissionSearch;
    std::vector<int> g_MissionSearchIndices;
    std::vector<uint32_t> g_ActiveFlowNodes;
    bool g_FlowStateKnown = false;
    bool g_FlowBusy = false;
    bool g_FlowInMission = false;
    bool g_PendingFlowRefresh = false;
    int  g_PendingMissionIdx = -1;
    int  g_PendingMissionAction = -1;

    // Silahlar Alt Menusu (106 Silah + Elimdeki Silahi Birak)
    int  g_WepMenuIndex = 0;
    int  g_WepMenuScroll = 0;
    int  g_WepCatIndex = 0; // 0=Tumu, 1..14=kGta6Weapons kategorileri
    bool g_AutoEquipWeapon = true;
    std::string g_WepSearch;
    std::vector<int> g_WepSearchIndices;
    int  g_PendingGiveWeaponIdx = -1;
    bool g_PendingDropWeapon = false;

    // Lucia & Jason (+ Yanindaki Mandy) Vucut Gelistirme / Bolgesel Sekillendirme (Build 1.0.2.1)
    int  g_BodyMenuIndex = 0;
    int  g_BodyMenuScroll = 0;
    bool g_BodyTargetMandy = false; // Acikken Vucut sekmesindeki tum ayarlar yanindaki Mandy'ye uygulanir
    bool g_BodyShapeEnabled = false;
    int  g_BodyEditChar = 0; // 0=Lucia, 1=Jason
    int  g_BodyPreset[sado_body::kCharCount] = { 0, 0 }; // 0=Ozel, 1=Atletik, 2=Kasli, 3=Vucut Gelistirmeci, 4=Fit/Belirgin, 5=Zayif/Ince, 6=Dolgun/Kivrimli, 7=Orijinal
    sado_body::Shape g_BodyWanted[sado_body::kCharCount] = {};
    int  g_BodySweatLevel = 0; // 0=Normal, 1=Hafif Terli, 2=Spor Terli, 3=Sirilsiklam
    bool g_BodySweatWasSet = false;
    bool g_MandyBodyShapeEnabled = false;
    int  g_MandyBodyPreset = 0;
    sado_body::Shape g_MandyBodyWanted = {};
    int  g_MandyBodySweatLevel = 0;
    bool g_MandyBodySweatWasSet = false;
    sado_body::Engine g_BodyShapeEngine = {};

    // Kiyafet Alt Menusu (Takim Elbiseler & Sik Dekolte Gece Kombinleri, Build 1.0.2.1 MetaPed)
    int  g_SuitMenuIndex = 0;
    int  g_SuitMenuScroll = 0;
    int  g_SuitCatIndex = 0;      // 0=Hazir Takim, 1=Sik Dekolte & Gece, 2=Ceket/Blazer, 3=Gomlek/Crop, 4=Pantolon/Etek, 5=Ayakkabi
    int  g_SuitGenderMode = 0;    // 0=Otomatik (Mevcut Karakter), 1=Jason (Erkek), 2=Lucia (Kadin)
    int  g_SuitDetectedGender = 0; // 0=Jason, 1=Lucia
    bool g_SuitTargetMandy = false; // Acikken Kiyafet sekmesindeki tum secimler (Ciplak dahil) yanindaki Mandy'ye uygulanir
    Ped  g_SuitActiveTargetPed{};
    std::vector<int> g_SuitVisibleIndices;
    sado_suits::Engine g_SuitEngine;

    // Oyuncu Ek Ozellikleri: Yuksek Ziplama, Silahli Koruma
    int  g_SwimSpeedIndex = 0;           // 0=1.0x, 1=1.2x, 2=1.4x, 3=1.6x, 4=2.0x, 5=2.5x
    int  g_SuperJumpIndex = 0;           // 0=Kapali, 1=3m, 2=5m, 3=8m, 4=12m, 5=20m, 6=30m
    bool g_SuperJumpExplosive = false;   // Yuksek ziplama patlayici inis
    bool g_CombatMovesEnabled = false;   // 1..5 tuslariyla ozel dovus / akrobasi hareketleri
    sado_combat::Engine g_CombatEngine;
    int  g_BodyguardWeaponIdx = 0;       // 0=Taarruz, 1=Hafif Makineli, 2=Pompali, 3=Tabanca, 4=Makineli Tufek
    int  g_BodyguardGenderIdx = 0;       // 0=Rastgele, 1=Kadin, 2=Erkek
    uint32_t g_GuardRelGroup = 0u;
    bool g_GuardRelGroupOwned = false;
    uint32_t g_MandyNaturalRelGroup = 0u;
    Ped  g_MandyRelCachedPed{};
    double g_PoliceCombatUntil = 0.0;
    std::vector<uint32_t> g_HostileRelGroups;
    bool   g_PlayerInCover = false;
    Vector3 g_PlayerCoverAnchor{};
    double g_PlayerCoverLastSignal = 0.0;
    double g_MandyLastCoverOrder = 0.0;
    double g_MandyLastFleeCancel = 0.0;
    bool   g_MandyDefensiveSet = false;
    Vector3 g_MandyDefensivePos{};
    sado_jump::Engine g_SuperJumpEngine;
    struct ActiveBodyguard
    {
        Ped ped{};
        uint32_t wepHash = 0;
        Ped target{};
        double lastOrderTime = 0.0;
        double lastFollowTime = 0.0;
        double lastEquipTime = 0.0;
        double lastVehOrderTime = 0.0;
        double vehWaitStart = 0.0;
        Vehicle lastTargetVeh{};
    };
    std::vector<ActiveBodyguard> g_Bodyguards;
    std::vector<Ped> g_GuardPriorityTargets;
    bool g_PendingSpawnBodyguard = false;
    bool g_PendingClearBodyguards = false;
    bool g_PendingReequipBodyguards = false;
    double g_LastBodyguardMaintTime = 0.0;

    // Mandy (cs_mandy): Yanina Cagirma + Silah Destegi (Oyuncu) + Karaktere Donusum (Gorunum)
    sado_mandy::Engine g_MandyEngine;
    int  g_MandyWeaponIdx = 0;        // 0=Silahsiz, 1=Taarruz, 2=Hafif Makineli, 3=Pompali, 4=Tabanca, 5=Makineli Tufek
    bool g_MandyGodModeEnabled = true;// Yanindaki Mandy olumsuzlugu (hasar ve ragdoll korumali)
    bool g_MandyGodWasApplied = false;
    bool g_MandyConvoyMode = false;   // Araca binince Mandy kendi spor arabasiyla konvoy halinde takip etsin
    Vehicle g_MandyConvoyVeh{};
    double g_MandyConvoyLastOrder = 0.0;
    double g_MandyWeaponReadyUntil = 0.0;
    bool   g_MandyInActionStance = false;
    double g_MandyLastAimFace = 0.0;
    double g_MandyCalmUntil = 0.0;
    std::atomic<bool> g_CoverKeyTapped{ false };
    bool   g_MandyPulledToCover = false;
    uint32_t g_MandyEquippedWepHash = 0u;
    Ped  g_MandyCombatTarget{};
    double g_MandyLastEquipTime = 0.0;
    double g_MandyLastOrderTime = 0.0;
    bool g_PendingReequipMandy = false;
    bool g_PendingSpawnMandy = false;
    bool g_PendingDismissMandy = false;
    int  g_PendingMandyTransform = 0; // 0=Yok, 1=Mandy'ye Donus, 2=Lucia/Jason/Onceki'ye Don
    int  g_MandyReturnCharMode = 0;   // 0=Onceki (Otomatik), 1=Lucia, 2=Jason
    bool g_CachedIsMandy = false;

    // Para Cekme / Banka Islemleri (ViceHook Build 1.0.2.1 moneyGet / moneyAdd / addStoryCash)
    int  g_MoneyAmountIdx = 3; // Varsayilan: $50.000
    int  g_PendingMoneyOp = 0; // 0=Yok, 1=Cuzdana Nakit Cek, 2=Bankaya Yatir (BuckMe)
    int64_t g_CachedWalletMoney = -1;
    int64_t g_CachedBankMoney = -1;
    int64_t g_CachedSavingsMoney = -1;
    double g_LastMoneyRefreshTime = 0.0;

    // Stil Alt Menusu (Sac Stilleri, Uzunluklar, Canli Sac Renkleri, Sakal & Aksesuarlar)
    int  g_StyleMenuIndex = 0;
    int  g_StyleMenuScroll = 0;
    int  g_StyleCatIndex = 0;            // sado_style::StyleCategory (0..6)
    int  g_StyleGenderMode = 0;          // 0=Otomatik, 1=Jason, 2=Lucia
    bool g_StyleTargetMandy = false;     // Acikken Stil sekmesindeki tum sac/renk/aksesuar secimleri yanindaki Mandy'ye uygulanir
    std::vector<int> g_StyleVisibleIndices;
    uint32_t g_ActiveHairColorHash = 0;
    bool g_HairColorApplyNow = false;
    uint32_t g_MandyActiveHairColorHash = 0;
    bool g_MandyHairColorApplyNow = false;
    uint32_t g_PendingRemoveCatHash = 0;
    bool g_PendingRemoveAccessories = false;
    Ped  g_PendingRemoveCatTargetPed{};

    // SadoVI Mod birebir Serbest Ucus (Noclip) + Isaret Degisince Otomatik Isinlanma
    sado_noclip::Engine g_SadoNoclip;
    int  g_F6FlyMode = 1;                // 0=Klasik Ucma Modu, 1=Serbest Ucus (Noclip)
    bool g_AutoWaypointEnabled = false;
    ULONGLONG g_AutoWpLastCheck = 0;
    bool g_AutoWpHasLastTarget = false;
    float g_AutoWpLastX = 0.0f;
    float g_AutoWpLastY = 0.0f;
    bool g_AutoWpRetrying = false;
    float g_AutoWpRetryX = 0.0f;
    float g_AutoWpRetryY = 0.0f;
    int g_AutoWpAttempts = 0;
    ULONGLONG g_AutoWpRetryAt = 0;

    // Direct In-VM Story Replay (Pause-Safe Main-Thread Hook Durumu)
    using PauseSafeTickFn = void(__stdcall*)();
    PauseSafeTickFn g_OrigPauseSafeTick = nullptr;
    int g_PauseSafeHookId = 0;
    bool g_PauseSafeHookTried = false;

    struct PendingMissionReplayJob
    {
        uint32_t candidateHashes[12] = {};
        int candidateCount = 0;
        uint32_t chapterGateHash = 0;
        char title[96] = {};
        int stage = 0;            // 0=PreClean, 1=InvokeDirectReplay
        int preCleanTicks = 0;
        bool preCleanQuitSent = false;
        bool preCleanExitingReplay = false;
        int preCleanSettleTicks = 0;
        int directRetries = 0;
        int directCooldown = 0;
    };

    std::mutex g_ReplayMutex;
    PendingMissionReplayJob g_ReplayJob{};
    std::atomic<bool> g_ReplayJobActive{ false };
    std::atomic<int>  g_PendingPauseCtrl{ -1 };
    std::mutex g_ReplayToastMutex;
    char g_ReplayToastMsg[256] = {};
    uint32_t g_ReplayToastCol = 0x00E599FFu;
    double g_ReplayToastSec = 4.0;
    std::atomic<bool> g_ReplayToastPending{ false };
    double g_LastWeatherCycleTime = 0.0;
    bool g_WeatherAppliedOnce = false;

    // Zemin Kar Durum Yedegi (CFallenSnowMgr)
    struct SavedSnowState
    {
        bool valid = false;
        uint32_t mode_220 = 0;
        uint8_t enabled_228 = 1;
        uint32_t flags_12c = 0;
        float cutoff_3e8 = 512.0f;
        uint64_t gpu_buf_2a0 = 0;
        uint64_t gpu_buf_2b0 = 0;
        uint8_t tech_808 = 0, en_809 = 0, en_80a = 0, en_80b = 0;
        float intensity_80c = 1.0f;
        uint8_t bypass_temp_810 = 0, en_811 = 1, en_812 = 0;
        uint8_t b3b8 = 0, b3b9 = 1, b3ba = 0;
        float f2f0[4] = {};
        float f310 = 0.25f, f314 = 80.0f, f350 = 0.45f;
        float snow_lvl = 0.0f;
        float snow_ovr = -0.01f;
        uint64_t snow_mask_tex = 0;
    };
    SavedSnowState g_SavedSnow = {};
    bool g_SnowActive = false;
    uint64_t g_SnowCachedBase = 0;
    size_t g_SnowCachedImgSize = 0;
    uint64_t g_SnowCachedWhiteTex = 0;
    uint64_t g_SnowCachedMgrPtr = 0;
    uint64_t g_SnowCachedMgr = 0;
    uint64_t g_SnowCachedBuf0 = 0;
    uint64_t g_SnowCachedBuf2 = 0;
    double g_LastSnowFastCheckTime = 0.0;
    double g_LastSnowFullCheckTime = 0.0;
    double g_LastSnowGridUpdateTime = 0.0;
    double g_LastSnowSetModeTime = 0.0;
    float g_LastSnowCenterX = 0.0f;
    float g_LastSnowCenterY = 0.0f;
    float g_LastSnowCenterZ = 0.0f;
    bool g_LastSnowCenterValid = false;
    uint8_t g_SnowGridCache[0x400] = {};
    uint8_t g_SnowGridCachedDepth = 0;

    // Kis Havasi Otomatik Cesitlendirme & 3D Yagan Kar Durumu
    bool g_SnowWeatherOwned = false;
    double g_NextSnowWeatherRotateTime = 0.0;
    int g_SnowWeatherPoolPos = 0;
    int g_SnowFlakeTex = -1;
    bool g_SnowFlakeTexTried = false;
    bool g_SnowPlayerIndoors = false;
    double g_LastIndoorCheckTime = 0.0;
    float g_SnowVisualFade = 0.0f;
    float g_SnowWindAngleRad = 0.55f;
    float g_SnowPrevCamYaw = 0.0f;
    float g_SnowPrevCamPitch = 0.0f;
    bool  g_SnowPrevCamValid = false;
    struct SnowFlake3D
    {
        float x, y, depth; // x, y: [0..1] ekran koordinati, depth: [0.25..1.0] derinlik katmani
        float fallMul;
        float phase;
        float sizeMul;
    };
    constexpr int kMaxSnowFlakes = 220;
    SnowFlake3D g_SnowFlakes[kMaxSnowFlakes] = {};
    bool g_SnowFlakesInit = false;
    int g_LocCatIndex = LCAT_FOOD_NIGHTLIFE;
    std::string g_LocSearch;
    std::vector<int> g_LocSearchIndices; // >=0: kGta6Locations[i], <0: g_FavLocations[-1 - i]
    std::vector<SavedFavLoc> g_FavLocations;
    bool g_PendingTeleportCoords = false;
    float g_PendingTpX = 0.0f, g_PendingTpY = 0.0f, g_PendingTpZ = 0.0f;
    char g_PendingTpLabel[96] = {};
    bool g_PendingTpNearestTransit = false;
    bool g_Unloading = false;

    std::atomic<bool> g_KeyDown[256] = {};
    std::atomic<bool> g_KeyJustPressed[256] = {};
    std::atomic<bool> g_KeyboardHookSeen{ false };
    bool g_PrevAsyncKey[256] = {};
    double g_LastToggleTime[256] = {};
    double g_BlockCloseKeysUntil = 0.0;

    char g_ToastText[256] = "SADOMOD GTA 6 AKTİF! BÜYÜK MENÜ İÇİN F5 TUŞUNA BASIN.";
    uint32_t g_ToastAccent = 0x00FF5FFFu;
    double g_ToastUntil = 0.0;
    bool g_WelcomeShown = false;
    double g_StartTime = 0.0;

    // Zaman & Pencere Olculeri
    LARGE_INTEGER g_QpcFreq = {};
    LARGE_INTEGER g_QpcStart = {};
    LARGE_INTEGER g_LastFrameQpc = {};
    float g_WinW = 1920.0f;
    float g_WinH = 1080.0f;
    HWND g_GameHwnd = nullptr;
    int g_HwndCheckCounter = 0;

    // Dusman Tarama Onbellegi
    struct CachedEnemy
    {
        Ped handle;
        float dist;
    };
    struct HostileMemo
    {
        Ped handle;
        double lastSeen;
    };
    std::vector<CachedEnemy> g_CachedEnemies;
    std::vector<HostileMemo> g_HostileMemo;
    ULONGLONG g_LastScanTick = 0;

    // GodMode / Noclip / Hava Durumu Takip
    Vehicle g_LastGodVehicle = {};
    Entity g_LastFlyEntity = {};
    Vector3 g_FlyPos = {};
    int g_FlyCam = 0;
    float g_FlyCamYaw = 0.0f;
    float g_FlyCamPitch = 0.0f;
    float g_FlyTargetYaw = 0.0f;
    float g_FlyTargetPitch = 0.0f;
    Vector3 g_FlyCamPos = {};
    bool g_FlyCamPosInit = false;
    float g_FlyVelX = 0.0f, g_FlyVelY = 0.0f, g_FlyVelZ = 0.0f;
    float g_FlyCamFov = 56.0f;
    bool g_FlyFocusActive = false;
    bool g_FlyMouseInit = false;
    float g_FlyPrevMouseX = 0.5f;
    float g_FlyPrevMouseY = 0.5f;
    bool g_FlyWheelInit = false;
    int32_t g_FlyPrevWheel = 0;
    Entity g_FlyLandEntity = {};
    Ped g_FlyLandPed = {};
    double g_FlyLandUntil = 0.0;
    double g_LastSlowTick = 0.0;
    double g_LastAmmoTick = 0.0;
    double g_LastGodRagdollTick = 0.0;
    double g_LastMeAliveTick = 0.0;
    bool g_MeDeadCached = false;
    bool g_DaylightApplied = false;
    bool g_TeleportBusy = false;

    // ---- Yardimci Fonksiyonlar ----
    uint32_t Joaat(const char* s)
    {
        uint32_t h = 0;
        while (*s)
        {
            unsigned char c = static_cast<unsigned char>(*s++);
            if (c >= 'A' && c <= 'Z') c += 32;
            h += c;
            h += (h << 10);
            h ^= (h >> 6);
        }
        h += (h << 3);
        h ^= (h >> 11);
        h += (h << 15);
        return h;
    }

    double NowSeconds()
    {
        if (g_QpcFreq.QuadPart == 0)
        {
            QueryPerformanceFrequency(&g_QpcFreq);
            QueryPerformanceCounter(&g_QpcStart);
        }
        LARGE_INTEGER now{};
        QueryPerformanceCounter(&now);
        return static_cast<double>(now.QuadPart - g_QpcStart.QuadPart) / static_cast<double>(g_QpcFreq.QuadPart);
    }

    float FrameDeltaSeconds()
    {
        if (g_QpcFreq.QuadPart == 0)
        {
            QueryPerformanceFrequency(&g_QpcFreq);
            QueryPerformanceCounter(&g_QpcStart);
            g_LastFrameQpc = g_QpcStart;
            return 0.016f;
        }
        LARGE_INTEGER now{};
        QueryPerformanceCounter(&now);
        double dt = static_cast<double>(now.QuadPart - g_LastFrameQpc.QuadPart) / static_cast<double>(g_QpcFreq.QuadPart);
        g_LastFrameQpc = now;
        if (dt < 0.001) dt = 0.001;
        if (dt > 0.05)  dt = 0.05;
        return static_cast<float>(dt);
    }

    bool SafeNativeExists(uint64_t id)
    {
        return nativeExists(id) != FALSE;
    }

    void ShowToast(const char* text, uint32_t accent = 0x00FF5FFFu, double durationSec = 2.8)
    {
        const char* clean = text ? text : "";
        if (std::strncmp(clean, "[SadoMOD", 8) == 0)
        {
            const char* close = std::strchr(clean, ']');
            if (close)
            {
                clean = close + 1;
                while (*clean == ' ')
                    ++clean;
            }
        }
        std::snprintf(g_ToastText, sizeof(g_ToastText), "%s", clean);
        g_ToastAccent = accent;
        g_ToastUntil = NowSeconds() + durationSec;
    }

    std::wstring IniPath()
    {
        wchar_t path[MAX_PATH] = {};
        if (g_Module && GetModuleFileNameW(g_Module, path, MAX_PATH) > 0)
        {
            std::wstring p(path);
            size_t slash = p.find_last_of(L"\\/");
            if (slash != std::wstring::npos)
                return p.substr(0, slash + 1) + L"SadoMOD_GTA6.ini";
        }
        return L"SadoMOD_GTA6.ini";
    }

    void SaveSettings()
    {
        std::wstring wpath = IniPath();
        FILE* f = nullptr;
        if (_wfopen_s(&f, wpath.c_str(), L"w") != 0 || !f)
            return;
        std::fprintf(f, "# SadoMOD v2 (GTA 6) Ayarlari\n");
        std::fprintf(f, "esp=%d\n", g_EspEnabled ? 1 : 0);
        std::fprintf(f, "enemy_style=%d\n", g_EnemyVisualStyle);
        std::fprintf(f, "enemy_color=%d\n", g_EnemyColorIndex);
        std::fprintf(f, "enemy_alpha=%d\n", g_EnemyAlphaIndex);
        std::fprintf(f, "crosshair_style=%d\n", g_CrosshairStyle);
        std::fprintf(f, "crosshair_size=%d\n", g_CrosshairSize);
        std::fprintf(f, "crosshair_color=%d\n", g_CrosshairColor);
        std::fprintf(f, "crosshair_always=%d\n", g_CrosshairAlwaysOn ? 1 : 0);
        std::fprintf(f, "god_mode=%d\n", g_GodModeEnabled ? 1 : 0);
        std::fprintf(f, "veh_god_repair=%d\n", g_VehicleGodRepairEnabled ? 1 : 0);
        std::fprintf(f, "infinite_ammo=%d\n", g_InfiniteAmmoEnabled ? 1 : 0);
        std::fprintf(f, "never_wanted=%d\n", g_NeverWantedEnabled ? 1 : 0);
        std::fprintf(f, "fly_speed=%d\n", g_FlySpeedIndex);
        std::fprintf(f, "fly_cam_mode=%d\n", g_FlyCamMode);
        std::fprintf(f, "daylight_lock=%d\n", g_DaylightLockEnabled ? 1 : 0);
        std::fprintf(f, "weapon_set=%d\n", g_WeaponSetIndex);
        std::fprintf(f, "ui_scale=%d\n", g_UiScaleIndex);
        std::fprintf(f, "ui_theme=%d\n", g_UiThemeMode);
        std::fprintf(f, "ui_menu_pos=%d\n", g_UiMenuPosIndex);
        std::fprintf(f, "ui_bg_color=%d\n", g_UiBgColorIndex);
        std::fprintf(f, "ui_bg_opacity=%d\n", g_UiBgOpacityIndex);
        std::fprintf(f, "ui_cursor_size=%d\n", g_UiCursorSizeIndex);
        std::fprintf(f, "ui_cursor_color=%d\n", g_UiCursorColorIndex);
        std::fprintf(f, "ui_text_color=%d\n", g_UiTextColorIndex);
        std::fprintf(f, "ui_font=%d\n", g_UiFontIndex);
        std::fprintf(f, "ui_sounds_enabled=%d\n", g_UiSoundsEnabled ? 1 : 0);
        std::fprintf(f, "ui_wheel_sounds=%d\n", g_UiWheelSoundsEnabled ? 1 : 0);
        std::fprintf(f, "ui_sound_vol=%d\n", g_UiSoundVolIndex);
        std::fprintf(f, "ui_menu_key=%d\n", g_MenuToggleKeyIndex);
        std::fprintf(f, "spawn_warp_in=%d\n", g_SpawnWarpIn ? 1 : 0);
        std::fprintf(f, "weather_index=%d\n", g_WeatherIndex);
        std::fprintf(f, "snow_level=%d\n", g_SnowLevelIndex);
        std::fprintf(f, "snow_depth=%d\n", g_SnowDepthIndex);
        std::fprintf(f, "weather_locked=%d\n", g_WeatherLocked ? 1 : 0);
        std::fprintf(f, "weather_cycle=%d\n", g_WeatherCycleIndex);
        std::fprintf(f, "rain_level=%d\n", g_RainLevelIndex);
        std::fprintf(f, "wind_speed=%d\n", g_WindSpeedIndex);
        std::fprintf(f, "wind_dir=%d\n", g_WindDirIndex);
        std::fprintf(f, "wave_level=%d\n", g_WaveLevelIndex);
        std::fprintf(f, "clock_frozen=%d\n", g_ClockFrozen ? 1 : 0);
        std::fprintf(f, "auto_equip_weapon=%d\n", g_AutoEquipWeapon ? 1 : 0);
        std::fprintf(f, "body_shape_on=%d\n", g_BodyShapeEnabled ? 1 : 0);
        std::fprintf(f, "lucia_muscle=%d\n", g_BodyWanted[0].muscle);
        std::fprintf(f, "lucia_fat=%d\n", g_BodyWanted[0].fat);
        std::fprintf(f, "lucia_def=%d\n", g_BodyWanted[0].muscleDef);
        for (int r = 0; r < sado_body::REG_COUNT; ++r)
            std::fprintf(f, "lucia_reg_%d=%d\n", r, g_BodyWanted[0].region[r]);
        std::fprintf(f, "jason_muscle=%d\n", g_BodyWanted[1].muscle);
        std::fprintf(f, "jason_fat=%d\n", g_BodyWanted[1].fat);
        std::fprintf(f, "jason_def=%d\n", g_BodyWanted[1].muscleDef);
        for (int r = 0; r < sado_body::REG_COUNT; ++r)
            std::fprintf(f, "jason_reg_%d=%d\n", r, g_BodyWanted[1].region[r]);
        std::fprintf(f, "body_sweat=%d\n", g_BodySweatLevel);
        std::fprintf(f, "mandy_body_on=%d\n", g_MandyBodyShapeEnabled ? 1 : 0);
        std::fprintf(f, "mandy_muscle=%d\n", g_MandyBodyWanted.muscle);
        std::fprintf(f, "mandy_fat=%d\n", g_MandyBodyWanted.fat);
        std::fprintf(f, "mandy_def=%d\n", g_MandyBodyWanted.muscleDef);
        for (int r = 0; r < sado_body::REG_COUNT; ++r)
            std::fprintf(f, "mandy_reg_%d=%d\n", r, g_MandyBodyWanted.region[r]);
        std::fprintf(f, "mandy_sweat=%d\n", g_MandyBodySweatLevel);
        std::fprintf(f, "auto_waypoint=%d\n", g_AutoWaypointEnabled ? 1 : 0);
        std::fprintf(f, "noclip_speed_tenths=%d\n", g_SadoNoclip.SpeedTenths());
        std::fprintf(f, "noclip_transparency=%d\n", g_SadoNoclip.Transparency());
        std::fprintf(f, "f6_fly_mode=%d\n", g_F6FlyMode);
        std::fprintf(f, "swim_speed=%d\n", g_SwimSpeedIndex);
        std::fprintf(f, "super_jump=%d\n", g_SuperJumpIndex);
        std::fprintf(f, "super_jump_explosive=%d\n", g_SuperJumpExplosive ? 1 : 0);
        std::fprintf(f, "combat_moves=%d\n", g_CombatMovesEnabled ? 1 : 0);
        std::fprintf(f, "guard_weapon=%d\n", g_BodyguardWeaponIdx);
        std::fprintf(f, "guard_gender=%d\n", g_BodyguardGenderIdx);
        std::fprintf(f, "mandy_weapon=%d\n", g_MandyWeaponIdx);
        std::fprintf(f, "mandy_god=%d\n", g_MandyGodModeEnabled ? 1 : 0);
        std::fprintf(f, "mandy_convoy=%d\n", g_MandyConvoyMode ? 1 : 0);
        if (g_MandyEngine.learnedPhoneScenarioHash != 0u)
            std::fprintf(f, "mandy_phone_scen=%d\n", static_cast<int>(g_MandyEngine.learnedPhoneScenarioHash));
        for (int i = 0; i < g_MandyEngine.learnedIdleCount; ++i)
            std::fprintf(f, "mandy_idle_scen_%d=%d\n", i, static_cast<int>(g_MandyEngine.learnedIdleHashes[i]));
        for (int i = 0; i < g_MandyEngine.learnedPersCount; ++i)
            std::fprintf(f, "mandy_pers_%d=%d\n", i, static_cast<int>(g_MandyEngine.learnedPersonalities[i]));
        std::fclose(f);
    }

    void LoadSettings()
    {
        std::wstring wpath = IniPath();
        FILE* f = nullptr;
        if (_wfopen_s(&f, wpath.c_str(), L"r") != 0 || !f)
            return;
        char line[256] = {};
        bool hasUiMenuPos = false;
        while (std::fgets(line, sizeof(line), f))
        {
            if (line[0] == '#' || line[0] == ';' || line[0] == '\n')
                continue;
            char key[64] = {};
            int val = 0;
            if (std::sscanf(line, " %63[^=]=%d", key, &val) == 2)
            {
                if (std::strcmp(key, "esp") == 0) g_EspEnabled = (val != 0);
                else if (std::strcmp(key, "enemy_style") == 0) g_EnemyVisualStyle = std::clamp(val, 0, 4);
                else if (std::strcmp(key, "enemy_color") == 0) g_EnemyColorIndex = std::clamp(val, 0, 4);
                else if (std::strcmp(key, "enemy_alpha") == 0) g_EnemyAlphaIndex = std::clamp(val, 0, 3);
                else if (std::strcmp(key, "crosshair_style") == 0) g_CrosshairStyle = std::clamp(val, 0, 5);
                else if (std::strcmp(key, "crosshair_size") == 0) g_CrosshairSize = std::clamp(val, 0, 3);
                else if (std::strcmp(key, "crosshair_color") == 0) g_CrosshairColor = std::clamp(val, 0, 4);
                else if (std::strcmp(key, "crosshair_always") == 0) g_CrosshairAlwaysOn = (val != 0);
                else if (std::strcmp(key, "god_mode") == 0) g_GodModeEnabled = (val != 0);
                else if (std::strcmp(key, "veh_god_repair") == 0) g_VehicleGodRepairEnabled = (val != 0);
                else if (std::strcmp(key, "infinite_ammo") == 0) g_InfiniteAmmoEnabled = (val != 0);
                else if (std::strcmp(key, "never_wanted") == 0) g_NeverWantedEnabled = (val != 0);
                else if (std::strcmp(key, "fly_speed") == 0) g_FlySpeedIndex = std::clamp(val, 0, 3);
                else if (std::strcmp(key, "fly_cam_mode") == 0) g_FlyCamMode = std::clamp(val, 0, 1);
                else if (std::strcmp(key, "daylight_lock") == 0) g_DaylightLockEnabled = (val != 0);
                else if (std::strcmp(key, "weapon_set") == 0) g_WeaponSetIndex = std::clamp(val, 0, 3);
                else if (std::strcmp(key, "ui_scale") == 0) g_UiScaleIndex = std::clamp(val, 0, 3);
                else if (std::strcmp(key, "ui_theme") == 0) g_UiThemeMode = std::clamp(val, 0, 3);
                else if (std::strcmp(key, "ui_menu_pos") == 0) { g_UiMenuPosIndex = std::clamp(val, 0, 2); hasUiMenuPos = true; }
                else if (std::strcmp(key, "ui_bg_color") == 0) g_UiBgColorIndex = std::clamp(val, 0, 8);
                else if (std::strcmp(key, "ui_bg_opacity") == 0) g_UiBgOpacityIndex = std::clamp(val, 0, 7);
                else if (std::strcmp(key, "ui_cursor_size") == 0) g_UiCursorSizeIndex = std::clamp(val, 0, 4);
                else if (std::strcmp(key, "ui_cursor_color") == 0) g_UiCursorColorIndex = std::clamp(val, 0, 6);
                else if (std::strcmp(key, "ui_text_color") == 0) g_UiTextColorIndex = std::clamp(val, 0, 4);
                else if (std::strcmp(key, "ui_font") == 0) g_UiFontIndex = std::clamp(val, 0, 3);
                else if (std::strcmp(key, "ui_sounds_enabled") == 0) g_UiSoundsEnabled = (val != 0);
                else if (std::strcmp(key, "ui_wheel_sounds") == 0) g_UiWheelSoundsEnabled = (val != 0);
                else if (std::strcmp(key, "ui_sound_vol") == 0) g_UiSoundVolIndex = std::clamp(val, 0, 4);
                else if (std::strcmp(key, "ui_menu_key") == 0) g_MenuToggleKeyIndex = std::clamp(val, 0, 1);
                else if (std::strcmp(key, "spawn_warp_in") == 0) g_SpawnWarpIn = (val != 0);
                else if (std::strcmp(key, "weather_index") == 0) g_WeatherIndex = std::clamp(val, 0, kWeatherPresetCount - 1);
                else if (std::strcmp(key, "weather_locked") == 0) g_WeatherLocked = (val != 0);
                else if (std::strcmp(key, "weather_cycle") == 0) g_WeatherCycleIndex = std::clamp(val, 0, 4);
                else if (std::strcmp(key, "rain_level") == 0) g_RainLevelIndex = std::clamp(val, 0, 5);
                else if (std::strcmp(key, "wind_speed") == 0) g_WindSpeedIndex = std::clamp(val, 0, 5);
                else if (std::strcmp(key, "wind_dir") == 0) g_WindDirIndex = std::clamp(val, 0, 8);
                else if (std::strcmp(key, "wave_level") == 0) g_WaveLevelIndex = std::clamp(val, 0, 5);
                else if (std::strcmp(key, "clock_frozen") == 0) g_ClockFrozen = (val != 0);
                else if (std::strcmp(key, "auto_equip_weapon") == 0) g_AutoEquipWeapon = (val != 0);
                else if (std::strcmp(key, "body_shape_on") == 0) g_BodyShapeEnabled = (val != 0);
                else if (std::strcmp(key, "lucia_muscle") == 0) g_BodyWanted[0].muscle = std::clamp(val, -100, sado_body::kMuscleMax);
                else if (std::strcmp(key, "lucia_fat") == 0) g_BodyWanted[0].fat = std::clamp(val, -100, 100);
                else if (std::strcmp(key, "lucia_def") == 0) g_BodyWanted[0].muscleDef = std::clamp(val, 0, sado_body::kDefMax);
                else if (std::strncmp(key, "lucia_reg_", 10) == 0) { int r = std::atoi(key + 10); if (r >= 0 && r < sado_body::REG_COUNT) g_BodyWanted[0].region[r] = std::clamp(val, sado_body::kRegMin, sado_body::MaxForRegion(r)); }
                else if (std::strcmp(key, "jason_muscle") == 0) g_BodyWanted[1].muscle = std::clamp(val, -100, sado_body::kMuscleMax);
                else if (std::strcmp(key, "jason_fat") == 0) g_BodyWanted[1].fat = std::clamp(val, -100, 100);
                else if (std::strcmp(key, "jason_def") == 0) g_BodyWanted[1].muscleDef = std::clamp(val, 0, sado_body::kDefMax);
                else if (std::strncmp(key, "jason_reg_", 10) == 0) { int r = std::atoi(key + 10); if (r >= 0 && r < sado_body::REG_COUNT) g_BodyWanted[1].region[r] = std::clamp(val, sado_body::kRegMin, sado_body::MaxForRegion(r)); }
                else if (std::strcmp(key, "body_sweat") == 0) g_BodySweatLevel = std::clamp(val, 0, 3);
                else if (std::strcmp(key, "mandy_body_on") == 0) g_MandyBodyShapeEnabled = (val != 0);
                else if (std::strcmp(key, "mandy_muscle") == 0) g_MandyBodyWanted.muscle = std::clamp(val, -100, sado_body::kMuscleMax);
                else if (std::strcmp(key, "mandy_fat") == 0) g_MandyBodyWanted.fat = std::clamp(val, -100, 100);
                else if (std::strcmp(key, "mandy_def") == 0) g_MandyBodyWanted.muscleDef = std::clamp(val, 0, sado_body::kDefMax);
                else if (std::strncmp(key, "mandy_reg_", 10) == 0) { int r = std::atoi(key + 10); if (r >= 0 && r < sado_body::REG_COUNT) g_MandyBodyWanted.region[r] = std::clamp(val, sado_body::kRegMin, sado_body::MaxForRegion(r)); }
                else if (std::strcmp(key, "mandy_sweat") == 0) g_MandyBodySweatLevel = std::clamp(val, 0, 3);
                else if (std::strcmp(key, "auto_waypoint") == 0) g_AutoWaypointEnabled = (val != 0);
                else if (std::strcmp(key, "noclip_speed_tenths") == 0) g_SadoNoclip.SetSpeedTenths(val);
                else if (std::strcmp(key, "noclip_transparency") == 0) g_SadoNoclip.SetTransparency(val);
                else if (std::strcmp(key, "f6_fly_mode") == 0) g_F6FlyMode = std::clamp(val, 0, 1);
                else if (std::strcmp(key, "swim_speed") == 0) g_SwimSpeedIndex = std::clamp(val, 0, 5);
                else if (std::strcmp(key, "super_jump") == 0) g_SuperJumpIndex = std::clamp(val, 0, 6);
                else if (std::strcmp(key, "super_jump_explosive") == 0) g_SuperJumpExplosive = (val != 0);
                else if (std::strcmp(key, "combat_moves") == 0) g_CombatMovesEnabled = (val != 0);
                else if (std::strcmp(key, "guard_weapon") == 0) g_BodyguardWeaponIdx = std::clamp(val, 0, 4);
                else if (std::strcmp(key, "guard_gender") == 0) g_BodyguardGenderIdx = std::clamp(val, 0, 2);
                else if (std::strcmp(key, "mandy_weapon") == 0) g_MandyWeaponIdx = std::clamp(val, 0, 5);
                else if (std::strcmp(key, "mandy_god") == 0) g_MandyGodModeEnabled = (val != 0);
                else if (std::strcmp(key, "mandy_convoy") == 0) g_MandyConvoyMode = (val != 0);
                else if (std::strcmp(key, "mandy_phone_scen") == 0) { uint32_t u = static_cast<uint32_t>(val); if (u != 0u && u != 0x6C8555B7u) g_MandyEngine.learnedPhoneScenarioHash = u; }
                else if (std::strncmp(key, "mandy_idle_scen_", 16) == 0) { uint32_t u = static_cast<uint32_t>(val); if (u != 0u && u != 0x6C8555B7u) g_MandyEngine.RememberIdleScenarioHash(u); }
                else if (std::strncmp(key, "mandy_pers_", 11) == 0) { uint32_t u = static_cast<uint32_t>(val); if (u != 0u) g_MandyEngine.RememberInteractionPersonality(u); }
            }
        }
        std::fclose(f);
        if (!hasUiMenuPos)
            g_UiMenuPosIndex = (g_UiThemeMode == 3) ? 2 : 1;
    }

    // ---- Pencere Boyutu & Overlay Yardimcilari ----
    BOOL CALLBACK FindLargestProcessWindowProc(HWND hwnd, LPARAM lParam)
    {
        DWORD pid = 0;
        GetWindowThreadProcessId(hwnd, &pid);
        if (pid != GetCurrentProcessId() || !IsWindowVisible(hwnd))
            return TRUE;
        wchar_t cls[64] = {};
        GetClassNameW(hwnd, cls, 64);
        if (std::wcscmp(cls, L"ConsoleWindowClass") == 0)
            return TRUE;
        LONG ex = GetWindowLongW(hwnd, GWL_EXSTYLE);
        if ((ex & WS_EX_LAYERED) && (ex & WS_EX_TRANSPARENT))
            return TRUE;
        RECT r{};
        if (!GetClientRect(hwnd, &r))
            return TRUE;
        long area = (r.right - r.left) * (r.bottom - r.top);
        auto* best = reinterpret_cast<std::pair<HWND, long>*>(lParam);
        if (area > best->second && (r.right - r.left) > 300)
        {
            best->first = hwnd;
            best->second = area;
        }
        return TRUE;
    }

    void UpdateWindowMetrics()
    {
        if (!g_GameHwnd || !IsWindow(g_GameHwnd) || !IsWindowVisible(g_GameHwnd) || (++g_HwndCheckCounter >= 180))
        {
            g_HwndCheckCounter = 0;
            std::pair<HWND, long> best{ nullptr, 0 };
            EnumWindows(FindLargestProcessWindowProc, reinterpret_cast<LPARAM>(&best));
            if (best.first)
                g_GameHwnd = best.first;
        }
        if (g_GameHwnd)
        {
            RECT r{};
            if (GetClientRect(g_GameHwnd, &r) && r.right > 100 && r.bottom > 100)
            {
                g_WinW = static_cast<float>(r.right - r.left);
                g_WinH = static_cast<float>(r.bottom - r.top);
            }
        }
    }

    float WinAspect() { return (g_WinH > 1.0f) ? (g_WinW / g_WinH) : (16.0f / 9.0f); }
    float PxX(float px) { return px / g_WinW; }
    float PxY(float py) { return py / g_WinH; }

    // ---- Klavye & Gamepad Giris Yonetimi ----
    bool IsDebouncedToggleKey(DWORD key)
    {
        return key == VK_F1 || key == VK_F5 || key == VK_F2 || key == VK_F3 ||
               key == VK_F4 || key == VK_F7 || key == VK_F8;
    }

    void OnKeyboardMessage(DWORD key, WORD, BYTE, BOOL, BOOL, BOOL wasDownBefore, BOOL isUpNow)
    {
        if (key >= 256)
            return;
        g_KeyboardHookSeen.store(true, std::memory_order_relaxed);
        bool down = (isUpNow == FALSE);
        if (key == 'Q' && down && !wasDownBefore && !g_MenuOpen)
            g_CoverKeyTapped.store(true, std::memory_order_release);
        g_KeyDown[key].store(down, std::memory_order_relaxed);
        g_PrevAsyncKey[key] = down;

        if (down && !wasDownBefore)
        {
            if (IsDebouncedToggleKey(key))
            {
                double now = NowSeconds();
                if (now - g_LastToggleTime[key] < 0.22)
                    return;
                g_LastToggleTime[key] = now;
            }
            g_KeyJustPressed[key].store(true, std::memory_order_relaxed);
        }
    }

    bool ConsumeKeyJustPressed(int vk)
    {
        if (vk < 0 || vk >= 256)
            return false;
        return g_KeyJustPressed[vk].exchange(false, std::memory_order_relaxed);
    }

    bool IsKeyHeld(int vk)
    {
        if (vk < 0 || vk >= 256)
            return false;
        if (g_KeyDown[vk].load(std::memory_order_relaxed))
            return true;
        if (gameInView())
            return sado_noclip::RawKeyDown(vk);
        return false;
    }

    void PollAsyncFallbackKeys()
    {
        // ViceHook klavye kancasi aktifken GetAsyncKeyState bloklandigi icin sentetik basim uretme!
        if (g_KeyboardHookSeen.load(std::memory_order_relaxed))
            return;
        if (!gameInView())
            return;
        const int watchKeys[] = {
            VK_F1, VK_F2, VK_F3, VK_F4, VK_F5, VK_F7, VK_F8,
            '1', '2', '3', '4', '5',
            VK_UP, VK_DOWN, VK_LEFT, VK_RIGHT, VK_RETURN, VK_BACK, VK_ESCAPE,
            VK_NUMPAD8, VK_NUMPAD2, VK_NUMPAD4, VK_NUMPAD6, VK_NUMPAD5, VK_NUMPAD0
        };
        for (int vk : watchKeys)
        {
            bool cur = sado_noclip::RawKeyDown(vk);
            if (cur && !g_PrevAsyncKey[vk])
                g_KeyJustPressed[vk].store(true, std::memory_order_relaxed);
            g_PrevAsyncKey[vk] = cur;
        }
    }

    // ---- Guvenli SEH Sarmalayicilar ----
    bool SafeExists(const Entity& e) { return e.valid() && ENTITY::DOES_ENTITY_EXIST(e) != FALSE; }

    Vector3 SafeCoords(const Entity& e) { return ENTITY::GET_ENTITY_COORDS(e, FALSE); }

    float Dist3D(const Vector3& a, const Vector3& b)
    {
        float dx = a.x - b.x, dy = a.y - b.y, dz = a.z - b.z;
        return std::sqrt(dx * dx + dy * dy + dz * dz);
    }

    bool IsPedDeadOrDown(const Ped& p)
    {
        if (!SafeExists(p) || ENTITY::IS_ENTITY_DEAD(p) != FALSE)
            return true;
        int hp = ENTITY::GET_ENTITY_HEALTH(p);
        int maxHp = ENTITY::GET_ENTITY_MAX_HEALTH(p, FALSE);
        if (maxHp > 60 && hp <= 20)
            return true;
        if (hp <= 25 && PED::IS_PED_RAGDOLL(p) != FALSE)
            return true;
        return false;
    }

    int SafeWantedLevel(int playerIdx)
    {
        if (!SafeNativeExists(kNidGetPlayerWantedLevel))
            return 0;
        return vh::invoke<int>(kNidGetPlayerWantedLevel, playerIdx);
    }

    // ---- Dunyadan Ekrana Projeksiyon (3D -> 2D) ----
    bool WorldToScreenSafe(const Vector3& w, float* outX, float* outY)
    {
        static bool nativeWorked = false;
        static int nativeFails = 0;
        if (SafeNativeExists(kNidGetScreenCoordFromWorld) && nativeFails < 300)
        {
            alignas(16) float sx[4] = {};
            alignas(16) float sy[4] = {};
            BOOL ok = GRAPHICS::GET_SCREEN_COORD_FROM_WORLD_COORD(
                w, reinterpret_cast<Any>(sx), reinterpret_cast<Any>(sy));
            if (ok && std::isfinite(sx[0]) && std::isfinite(sy[0]) &&
                sx[0] >= -0.05f && sx[0] <= 1.05f && sy[0] >= -0.05f && sy[0] <= 1.05f)
            {
                nativeWorked = true;
                *outX = sx[0];
                *outY = sy[0];
                return true;
            }
            if (nativeWorked)
                return false;
            ++nativeFails;
        }

        // Kamera matrisi ile yedek projeksiyon
        Vector3 cam = CAM::GET_FINAL_RENDERED_CAM_COORD();
        Vector3 rot = CAM::GET_FINAL_RENDERED_CAM_ROT(2);
        float fov = CAM::GET_FINAL_RENDERED_CAM_FOV();
        if (!(fov > 1.0f && fov < 170.0f))
            fov = 50.0f;

        constexpr float kDegToRad = 0.01745329252f;
        float yaw = rot.z * kDegToRad;
        float pitch = rot.x * kDegToRad;
        Vector3 fwd{ -std::sin(yaw) * std::cos(pitch), std::cos(yaw) * std::cos(pitch), std::sin(pitch), 0.0f };
        Vector3 right{ std::cos(yaw), std::sin(yaw), 0.0f, 0.0f };
        Vector3 up{
            right.y * fwd.z - right.z * fwd.y,
            right.z * fwd.x - right.x * fwd.z,
            right.x * fwd.y - right.y * fwd.x,
            0.0f
        };
        Vector3 d{ w.x - cam.x, w.y - cam.y, w.z - cam.z, 0.0f };
        float zf = d.x * fwd.x + d.y * fwd.y + d.z * fwd.z;
        if (zf < 0.2f)
            return false;

        float th = std::tan(fov * 0.5f * kDegToRad);
        float aspect = WinAspect();
        float nx = (d.x * right.x + d.y * right.y + d.z * right.z) / (zf * th * aspect);
        float ny = (d.x * up.x + d.y * up.y + d.z * up.z) / (zf * th);
        float sx = 0.5f + nx * 0.5f;
        float sy = 0.5f - ny * 0.5f;
        if (sx < -0.05f || sx > 1.05f || sy < -0.05f || sy > 1.05f)
            return false;
        *outX = sx;
        *outY = sy;
        return true;
    }

    bool IsBonePosPlausible(const Vector3& p, const Vector3& entityBase, bool allowAtBase)
    {
        if (!std::isfinite(p.x) || !std::isfinite(p.y) || !std::isfinite(p.z))
            return false;
        if (std::fabs(p.x) < 0.001f && std::fabs(p.y) < 0.001f && std::fabs(p.z) < 0.001f)
            return false;
        float d = Dist3D(p, entityBase);
        if (d > 2.2f)
            return false;
        if (!allowAtBase && d < 0.015f)
            return false;
        return true;
    }

    bool TryReadBoneTag(const Ped& ped, int boneTag, const Vector3& entityBase, bool allowAtBase, Vector3* out)
    {
        if (boneTag <= 0)
            return false;
        __try
        {
            // 1. En dogru yol: boneTag -> boneIndex -> GET_WORLD_POSITION_OF_ENTITY_BONE
            if (SafeNativeExists(kNidGetPedBoneIndex) && SafeNativeExists(kNidGetWorldPosOfEntityBone))
            {
                int idx = PED::GET_PED_BONE_INDEX(ped, boneTag);
                if (idx >= 0)
                {
                    Vector3 p = ENTITY::GET_WORLD_POSITION_OF_ENTITY_BONE(ped, idx);
                    if (IsBonePosPlausible(p, entityBase, allowAtBase))
                    {
                        *out = p;
                        return true;
                    }
                }
            }
            // 2. Yedek yol: GET_PED_BONE_COORDS dogrudan boneTag alir (boneIndex DEGIL!)
            if (SafeNativeExists(kNidGetPedBoneCoords))
            {
                Vector3 p = PED::GET_PED_BONE_COORDS(ped, boneTag, Vector3{ 0.0f, 0.0f, 0.0f, 0.0f });
                if (IsBonePosPlausible(p, entityBase, allowAtBase))
                {
                    *out = p;
                    return true;
                }
            }
        }
        __except (EXCEPTION_EXECUTE_HANDLER)
        {
            return false;
        }
        return false;
    }

    Vector3 GetBonePosSafe(const Ped& ped, const BoneTagPair& pair, const Vector3& entityBase, const Vector3& fallback, bool allowAtBase = false)
    {
        Vector3 p{};
        if (TryReadBoneTag(ped, pair.primary, entityBase, allowAtBase, &p))
            return p;
        if (TryReadBoneTag(ped, pair.fallback, entityBase, allowAtBase, &p))
            return p;
        return fallback;
    }

    // ---- Olay / Silah / Can / Polis Yardimcilari ----
    uint32_t GetCurrentWeaponSafe(const Ped& p, int attachPoint = 0)
    {
        if (!SafeNativeExists(kNidGetCurrentPedWeapon))
            return 0;
        alignas(16) uint64_t out[2] = {};
        vh::invoke<uint64_t>(kNidGetCurrentPedWeapon, p, out, attachPoint, FALSE);
        return static_cast<uint32_t>(out[0]);
    }

    void FillCurrentAmmoSafe(const Ped& p)
    {
        uint32_t w = GetCurrentWeaponSafe(p);
        if (w == 0 || w == Joaat("WEAPON_UNARMED"))
            return;
        uint32_t ammoType = WEAPON::GET_PED_AMMO_TYPE_FROM_WEAPON(p, w);
        if (ammoType != 0)
        {
            int mx = 0;
            if (SafeNativeExists(kNidGetMaxAmmo))
                vh::invoke<uint64_t>(kNidGetMaxAmmo, p, &mx, w);
            if (mx <= 0)
                mx = 9999;
            WEAPON::SET_PED_AMMO_BY_TYPE(p, ammoType, mx, 0);
        }
        WEAPON::_REFILL_AMMO_IN_CURRENT_PED_WEAPON(p);
    }

    void FillPedVitalsAndHealth(const Ped& p)
    {
        if (!SafeExists(p) || IsPedDeadOrDown(p))
            return;
        int maxHp = ENTITY::GET_ENTITY_MAX_HEALTH(p, FALSE);
        if (maxHp > 0 && ENTITY::GET_ENTITY_HEALTH(p) < maxHp)
            ENTITY::SET_ENTITY_HEALTH(p, maxHp, Entity{}, FALSE, FALSE);
        for (int i = 0; i < 6; ++i)
        {
            float mx = PED::VI_GET_PED_VITAL_MAX(p, i);
            if (mx > 0.0f)
                PED::VI_SET_PED_VITAL(p, mx, i);
        }
    }

    void SetVehicleGod(const Vehicle& v, bool on)
    {
        if (!SafeExists(v))
            return;
        ENTITY::SET_ENTITY_INVINCIBLE(v, on ? TRUE : FALSE);
        ENTITY::SET_ENTITY_CAN_BE_DAMAGED(v, on ? FALSE : TRUE);
        VEHICLE::SET_VEHICLE_CAN_BE_VISIBLY_DAMAGED(v, on ? FALSE : TRUE);
        VEHICLE::SET_VEHICLE_TYRES_CAN_BURST(v, on ? FALSE : TRUE);
    }

    void RepairVehicleFull(const Vehicle& v)
    {
        if (!SafeExists(v))
            return;
        VEHICLE::SET_VEHICLE_FIXED(v);
        VEHICLE::SET_VEHICLE_ENGINE_HEALTH(v, 1000.0f);
        VEHICLE::SET_VEHICLE_BODY_HEALTH(v, 1000.0f);
        VEHICLE::SET_VEHICLE_PETROL_TANK_HEALTH(v, 1000.0f);
        VEHICLE::SET_VEHICLE_DIRT_LEVEL(v, 0.0f);
    }

    void ApplyVehicleGodRepairTick(const Ped& me, bool on, bool slowStep)
    {
        if (!on || !SafeExists(me))
            return;
        Vehicle curVeh = PED::GET_VEHICLE_PED_IS_USING(me, FALSE);
        if (g_LastGodVehicle.valid() && g_LastGodVehicle != curVeh)
        {
            SetVehicleGod(g_LastGodVehicle, false);
            g_LastGodVehicle = Vehicle{};
        }
        if (curVeh.valid() && SafeExists(curVeh))
        {
            bool newlyEntered = (curVeh != g_LastGodVehicle);
            if (newlyEntered || slowStep)
            {
                if (newlyEntered)
                    RepairVehicleFull(curVeh);
                SetVehicleGod(curVeh, true);
                g_LastGodVehicle = curVeh;
            }
        }
    }

    void DisableVehicleGodRepair(const Ped& me)
    {
        if (SafeExists(me))
        {
            Vehicle curVeh = PED::GET_VEHICLE_PED_IS_USING(me, FALSE);
            if (SafeExists(curVeh))
                SetVehicleGod(curVeh, false);
        }
        if (g_LastGodVehicle.valid())
        {
            SetVehicleGod(g_LastGodVehicle, false);
            g_LastGodVehicle = Vehicle{};
        }
    }

    void ApplyGodModeTick(const Ped& me, bool on, bool slowStep, double now)
    {
        if (!on)
            return;

        if ((now - g_LastGodRagdollTick) >= 0.10)
        {
            g_LastGodRagdollTick = now;
            PED::SET_PED_CAN_RAGDOLL(me, FALSE);
            PED::SET_PED_CAN_RAGDOLL_FROM_PLAYER_IMPACT(me, FALSE);
            PED::SET_RAGDOLL_BLOCKING_FLAGS(me, kRagdollBlockAll);
            PED::SET_PED_CAN_BE_KNOCKED_OFF_VEHICLE(me, 1);
        }

        if (slowStep)
        {
            ENTITY::SET_ENTITY_INVINCIBLE(me, TRUE);
            ENTITY::SET_ENTITY_CAN_BE_DAMAGED(me, FALSE);
            PED::_RESTORE_PED_STAMINA(me, 100.0f);
            FillPedVitalsAndHealth(me);
        }
    }

    void DisableGodMode(const Ped& me)
    {
        if (SafeExists(me))
        {
            ENTITY::SET_ENTITY_INVINCIBLE(me, FALSE);
            ENTITY::SET_ENTITY_CAN_BE_DAMAGED(me, TRUE);
            PED::SET_PED_CAN_RAGDOLL(me, TRUE);
            PED::SET_PED_CAN_RAGDOLL_FROM_PLAYER_IMPACT(me, TRUE);
            PED::CLEAR_RAGDOLL_BLOCKING_FLAGS(me, static_cast<Hash>(kRagdollBlockAll));
            PED::SET_PED_CAN_BE_KNOCKED_OFF_VEHICLE(me, 0);
        }
    }

    void ApplyNeverWanted(int playerIdx, const Ped& me, bool on, bool slowStep)
    {
        if (!on || !slowStep)
            return;

        PLAYER::CLEAR_PLAYER_WANTED_LEVEL(me);
        PLAYER::_SET_DISABLE_PLAYER_WANTED_LEVEL(me, TRUE);
        PLAYER::SET_MAX_WANTED_LEVEL(0);
        if (SafeNativeExists(kNidPoliceIgnorePlayer))
        {
            vh::invoke<void>(kNidPoliceIgnorePlayer, me, TRUE);
            vh::invoke<void>(kNidPoliceIgnorePlayer, playerIdx, TRUE);
        }
    }

    void DisableNeverWanted(int playerIdx, const Ped& me)
    {
        if (SafeExists(me))
        {
            PLAYER::_SET_DISABLE_PLAYER_WANTED_LEVEL(me, FALSE);
            if (SafeNativeExists(kNidPoliceIgnorePlayer))
            {
                vh::invoke<void>(kNidPoliceIgnorePlayer, me, FALSE);
                vh::invoke<void>(kNidPoliceIgnorePlayer, playerIdx, FALSE);
            }
        }
        PLAYER::SET_MAX_WANTED_LEVEL(5);
    }

    void GiveStoryWeaponSet(const Ped& me)
    {
        if (!SafeExists(me) || IsPedDeadOrDown(me))
            return;
        static const char* const kSets[] = {
            "LOADOUT_CHEAT_BASIC_WEAPONS",
            "LOADOUT_CHEAT_GUNSLINGER_WEAPONS",
            "LOADOUT_CHEAT_HEAVY_WEAPONS",
            "LOADOUT_CHEAT_STEALTH_WEAPONS"
        };
        static const char* const kSetLabels[] = {
            "TEMEL SİLAHLAR",
            "SİLAHŞÖR SETİ",
            "AĞIR SİLAHLAR",
            "GİZLİ OPERASYON"
        };
        int idx = std::clamp(g_WeaponSetIndex, 0, 3);
        WEAPON::_GIVE_WEAPON_COLLECTION_TO_PED(me, Joaat(kSets[idx]), Joaat("loadout"));
        FillCurrentAmmoSafe(me);
        char msg[128] = {};
        std::snprintf(msg, sizeof(msg), "[SadoMOD] %s VE MERMİLER VERİLDİ!", kSetLabels[idx]);
        ShowToast(msg, 0xFFE14AFF);
    }

    void HealAndRepairNow(const Ped& me)
    {
        if (!SafeExists(me) || IsPedDeadOrDown(me))
            return;
        FillPedVitalsAndHealth(me);
        Vehicle v = PED::GET_VEHICLE_PED_IS_USING(me, FALSE);
        if (SafeExists(v))
        {
            VEHICLE::SET_VEHICLE_FIXED(v);
            VEHICLE::SET_VEHICLE_ENGINE_HEALTH(v, 1000.0f);
            VEHICLE::SET_VEHICLE_BODY_HEALTH(v, 1000.0f);
            VEHICLE::SET_VEHICLE_PETROL_TANK_HEALTH(v, 1000.0f);
            VEHICLE::SET_VEHICLE_DIRT_LEVEL(v, 0.0f);
        }
        ShowToast("[SadoMOD] CAN, ZIRH VE ARAÇ TAMİR EDİLDİ!", 0x00FF5FFFu);
    }

    template <typename T>
    bool SafeReadMem(uint64_t addr, T& out)
    {
        if (addr <= 0x10000ull)
            return false;
        return memRead(reinterpret_cast<const void*>(addr), &out, sizeof(T)) != FALSE;
    }

    template <typename T>
    bool SafeWriteMem(uint64_t addr, const T& val)
    {
        if (addr <= 0x10000ull)
            return false;
        return memWrite(reinterpret_cast<void*>(addr), &val, sizeof(T)) != FALSE;
    }

    bool GetBuild1021GameImage(uint64_t& outBase, size_t& outSize)
    {
        if (getGameVersion() != kBuild1021Timestamp)
            return false;
        size_t sz = 0;
        void* base = getGameImage(&sz);
        if (!base)
            base = getGameBase();
        uint64_t b = reinterpret_cast<uint64_t>(base);
        if (b <= 0x10000ull)
            return false;
        outBase = b;
        outSize = sz;
        return true;
    }

    struct alignas(16) SnowGpuBufInitDesc
    {
        uint64_t data_ptr;
        uint64_t byte_len;
        uint8_t pad[32];
    };

    void PatchSnowSeasonBlock(uint8_t blk[0x68])
    {
        const float one = 1.0f;
        const float zero = 0.0f;
        const size_t offsets[2] = { 0x00, 0x34 };
        for (size_t ch : offsets)
        {
            std::memcpy(blk + ch + 0x00, &one, sizeof(float));
            std::memcpy(blk + ch + 0x04, &zero, sizeof(float));
            std::memcpy(blk + ch + 0x08, &one, sizeof(float));
            std::memcpy(blk + ch + 0x30, &zero, sizeof(float));
        }
    }

    bool EnsureSnowGpuSeasonBuffers(uint64_t base, size_t imgSize, uint64_t mgr, uint64_t& outB0, uint64_t& outB2)
    {
        if (g_SnowCachedMgr == mgr && g_SnowCachedBuf0 > 0x10000ull && g_SnowCachedBuf2 > 0x10000ull)
        {
            outB0 = g_SnowCachedBuf0;
            outB2 = g_SnowCachedBuf2;
            return true;
        }
        if (imgSize != 0 && (kRvaFallenSnowCreateBuf >= imgSize || kRvaFallenSnowSeason2 + 0x68 > imgSize))
            return false;

        uint8_t blk0[0x68] = {};
        uint8_t blk2[0x68] = {};
        if (!memRead(reinterpret_cast<const void*>(base + kRvaFallenSnowSeason0), blk0, sizeof(blk0)))
            return false;
        if (!memRead(reinterpret_cast<const void*>(base + kRvaFallenSnowSeason2), blk2, sizeof(blk2)))
            return false;

        PatchSnowSeasonBlock(blk0);
        PatchSnowSeasonBlock(blk2);

        using CreateSnowBufFn = uint64_t(__stdcall*)(uint32_t, uint32_t, uint32_t, const SnowGpuBufInitDesc*, uint32_t, uint8_t, uint8_t, uint8_t, uint64_t);
        auto createBuf = reinterpret_cast<CreateSnowBufFn>(base + kRvaFallenSnowCreateBuf);

        SnowGpuBufInitDesc d0 = { reinterpret_cast<uint64_t>(blk0), 0x68, {} };
        SnowGpuBufInitDesc d2 = { reinterpret_cast<uint64_t>(blk2), 0x68, {} };
        uint64_t b0 = createBuf(2, 0x34, 0, &d0, 0x108, 0, 0x2D, 0, 0);
        uint64_t b2 = createBuf(2, 0x34, 0, &d2, 0x108, 0, 0x2D, 0, 0);
        if (b0 <= 0x10000ull || b2 <= 0x10000ull)
            return false;

        g_SnowCachedMgr = mgr;
        g_SnowCachedBuf0 = b0;
        g_SnowCachedBuf2 = b2;
        outB0 = b0;
        outB2 = b2;
        return true;
    }

    bool GetBuild1021GameImageCached(uint64_t& outBase, size_t& outSize)
    {
        if (g_SnowCachedBase > 0x10000ull)
        {
            outBase = g_SnowCachedBase;
            outSize = g_SnowCachedImgSize;
            return true;
        }
        if (!GetBuild1021GameImage(g_SnowCachedBase, g_SnowCachedImgSize))
            return false;
        outBase = g_SnowCachedBase;
        outSize = g_SnowCachedImgSize;
        return true;
    }

    #pragma pack(push, 1)
    struct SnowRenderFlagsBlock
    {
        uint8_t tech_808;
        uint8_t en_809;
        uint8_t en_80a;
        uint8_t en_80b;
        float intensity_80c;
        uint8_t bypass_temp_810;
        uint8_t en_811;
        uint8_t en_812;
    };
    #pragma pack(pop)
    static_assert(sizeof(SnowRenderFlagsBlock) == 11, "SnowRenderFlagsBlock size mismatch");

    constexpr float  kLocalSnowRadiusM        = 64.0f;  // Oyuncu cevresinde ~64m yerel kar (kamera cevirince kesilmez)
    constexpr float  kSnowGridMoveThresholdM  = 3.0f;   // Oyuncu >= 3m ilerleyince merkezi akici kaydir (cimlerde kar yok olmaz)
    constexpr double kSnowFastCheckIntervalS  = 0.12;   // Hafif kayma kontrolu (8 Hz, degismediyse yazmaz -> 0 bozulma)
    constexpr double kSnowFullCheckIntervalS  = 2.00;   // CFallenSnowMgr tam durum dogrulama araligi (2 sn'de bir)
    constexpr double kSnowGridMinIntervalS    = 0.20;   // Kar izgarasi en sik 5 Hz guncellenir (~0.01 ms)
    constexpr double kSnowGridRefreshIntervalS= 0.45;   // Oyun sicaklik eritmesini onlemek icin 0.45 sn'de bir izgarayi tazele
    constexpr double kSnowSetModeMinIntervalS = 6.00;   // Agir SetMode cagrisi en sik 6 sn'de bir
    constexpr double kSnowWeatherRotateSec    = 75.0;   // Kisa uygun hava durumu otomatik cesitlenme suresi

    struct SnowDepthProfile
    {
        float deformThreshold310; // mgr + 0x310: dusuk deger -> ayak/lastik izi daha belirgin
        float thicknessScale350;  // mgr + 0x350: kar kalinligi / derinlik olcegi
        uint8_t gridDepthByte;    // mgr + 0x400: 32x32 derinlik haritasi (0..255)
        const char* label;
    };

    constexpr SnowDepthProfile kSnowDepthProfiles[4] = {
        { 0.12f, 0.35f, 110, "İnce (10 cm)" },
        { 0.08f, 0.65f, 185, "Orta (25 cm)" },
        { 0.05f, 1.05f, 238, "Kalın (45 cm)" },
        { 0.03f, 1.45f, 255, "Çok Kalın (70 cm)" }
    };

    void BuildLocalSnowGrid(uint8_t depthByte)
    {
        if (g_SnowGridCachedDepth == depthByte && depthByte > 0)
            return;
        g_SnowGridCachedDepth = depthByte;
        // 32x32 izgarayi bos kenar hucre birakmadan doldur (cimlerde yururken bosluk/yok olma olmaz)
        std::memset(g_SnowGridCache, depthByte, sizeof(g_SnowGridCache));
    }

    // Kar yogunluguna uygun kis hava durumu havuzu (kWeatherPresets indeksleri)
    void ApplyWinterWeatherForSnow(int snowIdx, bool rotateNext, float transitionSec, double now, bool showToast)
    {
        if (snowIdx <= 0 || g_WeatherLocked || g_DaylightLockEnabled)
            return;

        // 3:AM_Clear_cool, 4:AM_Scattered_Clouds, 5:AM_Clouds, 7:AM_Overcast_Bright,
        // 8:AM_Overcast, 9:AM_Misty, 10:AM_Fog, 11:AM_VeryFoggy, 12:AM_Seafog
        static constexpr int kPools[4][4] = {
            { 3, 4, 7, 9 },    // %25 Hafif Kar: Serin Acik / Parcali Bulutlu / Aydinlik Kapali / Hafif Sisli
            { 7, 5, 9, 8 },    // %50 Orta Kar:  Aydinlik Kapali / Bulutlu / Hafif Sisli / Kapali
            { 8, 10, 9, 12 },  // %75 Yogun Kar: Kapali / Sisli / Hafif Sisli / Deniz Sisi
            { 11, 10, 8, 12 }  // %100 Tipi:     Yogun Sisli / Sisli / Kapali / Deniz Sisi
        };
        static constexpr float kWinterWind[4] = { 3.5f, 6.5f, 11.5f, 18.0f };

        int tier = std::clamp(snowIdx - 1, 0, 3);
        if (rotateNext)
            g_SnowWeatherPoolPos = (g_SnowWeatherPoolPos + 1) % 4;
        else
            g_SnowWeatherPoolPos = 0;

        int presetIdx = kPools[tier][g_SnowWeatherPoolPos];
        g_WeatherIndex = presetIdx;
        const WeatherPresetDef& wp = kWeatherPresets[presetIdx];

        if (SafeNativeExists(kNidSetWeatherType))
            MISC::SET_WEATHER_TYPE(Joaat(wp.internalName), TRUE, TRUE, TRUE, transitionSec, TRUE, FALSE);
        if (SafeNativeExists(kNidSetWeatherFrozen))
            MISC::_SET_WEATHER_TYPE_FROZEN(FALSE);
        if (g_RainLevelIndex == 0)
            MISC::SET_RAIN(0.0f);
        if (g_WindSpeedIndex == 0)
            MISC::SET_WIND_SPEED(kWinterWind[tier]);

        g_SnowWeatherOwned = true;
        g_WeatherAppliedOnce = true;
        g_NextSnowWeatherRotateTime = now + kSnowWeatherRotateSec;

        if (showToast)
        {
            char msg[128] = {};
            std::snprintf(msg, sizeof(msg), "[SadoMOD] KIŞ HAVASI DEĞİŞTİ: %s", wp.trLabel);
            ShowToast(msg, 0xBAE6FDFFu, 2.4);
        }
    }

    void EnsureSnowFlakeTexture()
    {
        if (g_SnowFlakeTexTried)
            return;
        g_SnowFlakeTexTried = true;

        constexpr int kSz = 24;
        uint32_t pixels[kSz * kSz] = {};
        const float half = (kSz - 1) * 0.5f;
        for (int y = 0; y < kSz; ++y)
        {
            for (int x = 0; x < kSz; ++x)
            {
                float dx = (static_cast<float>(x) - half) / half;
                float dy = (static_cast<float>(y) - half) / half;
                float r = std::sqrt(dx * dx + dy * dy);
                float a = 0.0f;
                if (r < 1.0f)
                {
                    float t = 1.0f - r;
                    a = t * t * (0.45f + 0.55f * t); // yumusak parlak kar tanesi cekirdegi
                }
                uint32_t ai = static_cast<uint32_t>(std::clamp(std::round(a * 255.0f), 0.0f, 255.0f));
                // Premultiplied BGRA (0xAARRGGBB): hafif buz mavisi-beyaz ton
                uint32_t ri = (ai * 244u) / 255u;
                uint32_t gi = (ai * 250u) / 255u;
                uint32_t bi = ai;
                pixels[y * kSz + x] = (ai << 24) | (ri << 16) | (gi << 8) | bi;
            }
        }
        g_SnowFlakeTex = createTextureFromPixels(pixels, kSz, kSz);
    }

    void InitSnowFlakesScreen()
    {
        uint32_t seed = 0x6A09E667u;
        auto nextRand = [&]() -> float {
            seed = seed * 1664525u + 1013904223u;
            return static_cast<float>((seed >> 8) & 0xFFFFu) / 65535.0f;
        };
        for (int i = 0; i < kMaxSnowFlakes; ++i)
        {
            g_SnowFlakes[i].x = nextRand();
            g_SnowFlakes[i].y = nextRand();
            g_SnowFlakes[i].depth = 0.28f + nextRand() * 0.72f; // uzak (0.28) .. yakin (1.0)
            g_SnowFlakes[i].fallMul = 0.75f + nextRand() * 0.55f;
            g_SnowFlakes[i].phase = nextRand() * 6.2831853f;
            g_SnowFlakes[i].sizeMul = 0.70f + nextRand() * 0.75f;
        }
        g_SnowFlakesInit = true;
    }

    void DrawFallingSnow3D(const Ped& me, float dt, double now)
    {
        if (g_SnowLevelIndex <= 0)
        {
            g_SnowVisualFade = 0.0f;
            g_SnowPrevCamValid = false;
            return;
        }

        // Ic mekan kontrolu (0.4 sn'de bir tek native cagrisi -> ev/bina icinde kar yagmaz)
        if ((now - g_LastIndoorCheckTime) >= 0.40)
        {
            g_LastIndoorCheckTime = now;
            if (SafeNativeExists(kNidGetInteriorFromEntity) && SafeExists(me))
                g_SnowPlayerIndoors = (INTERIOR::GET_INTERIOR_FROM_ENTITY(me) != 0);
            else
                g_SnowPlayerIndoors = false;
        }

        float targetFade = g_SnowPlayerIndoors ? 0.0f : 1.0f;
        float fadeAlpha = 1.0f - std::exp(-5.5f * dt);
        g_SnowVisualFade += (targetFade - g_SnowVisualFade) * fadeAlpha;
        if (g_SnowVisualFade < 0.02f)
            return;

        EnsureSnowFlakeTexture();
        if (!g_SnowFlakesInit)
            InitSnowFlakesScreen();

        // Yumusak ve sinirli kamera donus paralaksi (hizli mouse hareketinde asla bozulmaz / sicramaz!)
        float camShiftX = 0.0f;
        float camShiftY = 0.0f;
        Vector3 camRot = CAM::GET_FINAL_RENDERED_CAM_ROT(2);
        if (std::isfinite(camRot.z) && std::isfinite(camRot.x))
        {
            if (g_SnowPrevCamValid)
            {
                float dYaw = camRot.z - g_SnowPrevCamYaw;
                while (dYaw > 180.0f) dYaw -= 360.0f;
                while (dYaw < -180.0f) dYaw += 360.0f;
                float dPitch = camRot.x - g_SnowPrevCamPitch;
                dYaw = std::clamp(dYaw, -10.0f, 10.0f);
                dPitch = std::clamp(dPitch, -8.0f, 8.0f);
                camShiftX = dYaw * 0.0055f;
                camShiftY = dPitch * 0.0055f;
            }
            g_SnowPrevCamYaw = camRot.z;
            g_SnowPrevCamPitch = camRot.x;
            g_SnowPrevCamValid = true;
        }

        static constexpr int   kFlakeCounts[4] = { 45, 75, 105, 140 };
        static constexpr float kFallSpeeds[4]  = { 0.14f, 0.20f, 0.27f, 0.36f };
        static constexpr float kWindDrifts[4]  = { 0.025f, 0.055f, 0.095f, 0.165f };
        static constexpr float kBaseAlphas[4]  = { 0.56f, 0.66f, 0.76f, 0.85f };

        int tier = std::clamp(g_SnowLevelIndex - 1, 0, 3);
        int activeCount = kFlakeCounts[tier];
        float baseFall = kFallSpeeds[tier];
        float windMag = kWindDrifts[tier];
        float baseAlpha = kBaseAlphas[tier] * g_SnowVisualFade;

        g_SnowWindAngleRad += 0.18f * dt;
        float windX = std::sin(g_SnowWindAngleRad) * windMag;
        float tNow = static_cast<float>(now);

        for (int i = 0; i < activeCount; ++i)
        {
            SnowFlake3D& f = g_SnowFlakes[i];
            float d = f.depth;
            float sway = std::sin(tNow * (1.2f + d * 0.9f) + f.phase) * 0.032f * d;

            f.x += (windX * d + sway) * dt + camShiftX * d;
            f.y += (baseFall * f.fallMul * (0.45f + 0.75f * d)) * dt + camShiftY * d;

            if (f.x < -0.02f) f.x += 1.04f;
            else if (f.x > 1.02f) f.x -= 1.04f;
            if (f.y < -0.02f) f.y += 1.04f;
            else if (f.y > 1.02f) f.y -= 1.04f;

            float alpha = std::clamp(baseAlpha * (0.38f + 0.62f * d), 0.0f, 0.88f);
            float px = std::clamp((2.2f + 6.8f * d) * f.sizeMul, 2.2f, 10.0f);
            float w = PxX(px);
            float h = PxY(px);
            if (g_SnowFlakeTex >= 0)
            {
                drawImage(g_SnowFlakeTex, f.x - w * 0.5f, f.y - h * 0.5f, w, h, alpha);
            }
            else
            {
                uint32_t ai = static_cast<uint32_t>(std::clamp(std::round(alpha * 255.0f), 0.0f, 255.0f));
                drawRect(f.x - w * 0.5f, f.y - h * 0.5f, w, h, 0xF0F8FF00u | ai);
            }
        }
    }

    bool MaintainGroundSnow(const Ped& me, float cov, double now, bool forceFull)
    {
        float c = std::clamp(cov, 0.0f, 1.0f);
        if (c <= 0.001f)
            return false;

        if (!forceFull && (now - g_LastSnowFastCheckTime) < kSnowFastCheckIntervalS)
            return false;
        g_LastSnowFastCheckTime = now;

        uint64_t base = 0;
        size_t imgSize = 0;
        if (!GetBuild1021GameImageCached(base, imgSize))
            return false;

        const SnowDepthProfile& dp = kSnowDepthProfiles[std::clamp(g_SnowDepthIndex, 0, 3)];
        const float effectiveThickness = dp.thicknessScale350 * (0.65f + 0.35f * c);
        const bool doFullCheck = forceFull || ((now - g_LastSnowFullCheckTime) >= kSnowFullCheckIntervalS);
        if (doFullCheck)
            g_LastSnowFullCheckTime = now;

        bool didHeavyWork = forceFull || doFullCheck;

        // Hava kar seviyesi sabitleri: yalnizca oyun degistirdiyse yaz
        float curLvl = -1.0f;
        if (forceFull || !SafeReadMem(base + kRvaFallenSnowLevel, curLvl) || std::fabs(curLvl - c) > 0.005f)
            SafeWriteMem(base + kRvaFallenSnowLevel, c);
        float curOvr = -1.0f;
        if (forceFull || !SafeReadMem(base + kRvaWeatherSnowOverride, curOvr) || std::fabs(curOvr - c) > 0.005f)
            SafeWriteMem(base + kRvaWeatherSnowOverride, c);

        if (doFullCheck || g_SnowCachedMgrPtr <= 0x10000ull)
            SafeReadMem(base + kRvaFallenSnowMgr, g_SnowCachedMgrPtr);

        uint64_t mgr = g_SnowCachedMgrPtr;
        if (mgr > 0x10000ull)
        {
            // Kamera cevirirken karin sonmemesi icin hafif 11-byte + 3-byte kontrolu (degismediyse yazmaz!)
            float visualCov = std::clamp(std::max(c, effectiveThickness * 0.65f), 0.25f, 1.0f);
            SnowRenderFlagsBlock desiredFlags = { 0, 1, 1, 1, visualCov, 1, 1, 1 };
            SnowRenderFlagsBlock curFlags = {};
            if (forceFull || !memRead(reinterpret_cast<const void*>(mgr + 0x808), &curFlags, sizeof(curFlags)) ||
                std::memcmp(&curFlags, &desiredFlags, sizeof(desiredFlags)) != 0)
            {
                memWrite(reinterpret_cast<void*>(mgr + 0x808), &desiredFlags, sizeof(desiredFlags));
            }

            const uint8_t desiredB3b[3] = { 0, 0, 1 };
            uint8_t curB3b[3] = {};
            if (forceFull || !memRead(reinterpret_cast<const void*>(mgr + 0x3B8), curB3b, sizeof(curB3b)) ||
                std::memcmp(curB3b, desiredB3b, sizeof(desiredB3b)) != 0)
            {
                memWrite(reinterpret_cast<void*>(mgr + 0x3B8), desiredB3b, sizeof(desiredB3b));
            }

            if (doFullCheck)
            {
                uint32_t curMode = 0;
                SafeReadMem(mgr + 0x220, curMode);
                if (curMode != 2u && (forceFull || (now - g_LastSnowSetModeTime) >= kSnowSetModeMinIntervalS))
                {
                    g_LastSnowSetModeTime = now;
                    const uint32_t mode2 = 2u;
                    SafeWriteMem(mgr + 0x220, mode2);
                    if (imgSize == 0 || kRvaFallenSnowSetMode < imgSize)
                    {
                        using SetModeFn = void(__stdcall*)(uint64_t);
                        reinterpret_cast<SetModeFn>(base + kRvaFallenSnowSetMode)(mgr);
                    }
                }

                uint8_t curEn = 0;
                if (forceFull || !SafeReadMem(mgr + 0x228, curEn) || curEn != 1)
                {
                    const uint8_t one8 = 1;
                    SafeWriteMem(mgr + 0x228, one8);
                }

                uint32_t flags = 0;
                if (SafeReadMem(mgr + 0x12C, flags) && (flags & 1u) == 0u)
                {
                    flags |= 1u;
                    SafeWriteMem(mgr + 0x12C, flags);
                }

                float curCutoff = 512.0f;
                if (forceFull || !SafeReadMem(mgr + 0x3E8, curCutoff) || std::fabs(curCutoff) > 0.01f)
                {
                    const float cutoff = 0.0f;
                    SafeWriteMem(mgr + 0x3E8, cutoff);
                }

                uint64_t b0 = 0, b2 = 0;
                if (EnsureSnowGpuSeasonBuffers(base, imgSize, mgr, b0, b2))
                {
                    uint64_t curB0 = 0, curB2 = 0;
                    if (forceFull || !SafeReadMem(mgr + 0x2A0, curB0) || curB0 != b0)
                        SafeWriteMem(mgr + 0x2A0, b0);
                    if (forceFull || !SafeReadMem(mgr + 0x2B0, curB2) || curB2 != b2)
                        SafeWriteMem(mgr + 0x2B0, b2);
                }

                float cur310 = 0.0f, cur314 = 0.0f, cur350 = 0.0f;
                if (forceFull || !SafeReadMem(mgr + 0x310, cur310) || std::fabs(cur310 - dp.deformThreshold310) > 0.005f)
                    SafeWriteMem(mgr + 0x310, dp.deformThreshold310);
                if (forceFull || !SafeReadMem(mgr + 0x314, cur314) || std::fabs(cur314 - kLocalSnowRadiusM) > 0.5f)
                    SafeWriteMem(mgr + 0x314, kLocalSnowRadiusM);
                if (forceFull || !SafeReadMem(mgr + 0x350, cur350) || std::fabs(cur350 - effectiveThickness) > 0.005f)
                    SafeWriteMem(mgr + 0x350, effectiveThickness);
            }

            // Yerel 32x32 kar izgarasini akici guncelle (oyun sicaklik/yurume sirasinda cim karini silmesin)
            if (SafeExists(me))
            {
                Vector3 p = SafeCoords(me);
                if (std::isfinite(p.x) && std::isfinite(p.y) && std::isfinite(p.z))
                {
                    bool movedEnough = !g_LastSnowCenterValid;
                    if (!movedEnough)
                    {
                        float dx = p.x - g_LastSnowCenterX;
                        float dy = p.y - g_LastSnowCenterY;
                        float dz = p.z - g_LastSnowCenterZ;
                        if ((dx * dx + dy * dy) >= (kSnowGridMoveThresholdM * kSnowGridMoveThresholdM) || std::fabs(dz) >= 4.0f)
                            movedEnough = true;
                    }

                    uint8_t depthByte = dp.gridDepthByte;
                    bool depthChanged = (g_SnowGridCachedDepth != depthByte);
                    double sinceGrid = now - g_LastSnowGridUpdateTime;
                    bool periodicRefresh = (sinceGrid >= kSnowGridRefreshIntervalS);

                    if (forceFull || depthChanged || periodicRefresh || (movedEnough && sinceGrid >= kSnowGridMinIntervalS))
                    {
                        g_LastSnowGridUpdateTime = now;
                        g_LastSnowCenterX = p.x;
                        g_LastSnowCenterY = p.y;
                        g_LastSnowCenterZ = p.z;
                        g_LastSnowCenterValid = true;

                        BuildLocalSnowGrid(depthByte);
                        float center[4] = { p.x, p.y, p.z, 0.0f };
                        memWrite(reinterpret_cast<void*>(mgr + 0x2F0), center, sizeof(center));
                        memWrite(reinterpret_cast<void*>(mgr + 0x400), g_SnowGridCache, sizeof(g_SnowGridCache));
                        memWrite(reinterpret_cast<void*>(mgr + 0x3B8), desiredB3b, sizeof(desiredB3b));
                    }
                }
            }
        }

        if (g_SnowCachedWhiteTex <= 0x10000ull)
            SafeReadMem(base + kRvaTexNoneWhite, g_SnowCachedWhiteTex);
        if (g_SnowCachedWhiteTex > 0x10000ull)
        {
            uint64_t curMask = 0;
            if (forceFull || !SafeReadMem(base + kRvaSnowMaskTex, curMask) || curMask != g_SnowCachedWhiteTex)
                SafeWriteMem(base + kRvaSnowMaskTex, g_SnowCachedWhiteTex);
        }
        return didHeavyWork;
    }

    void ApplySnowCondition(const Ped& me, int idx, bool showFeedback)
    {
        static constexpr float kSnowVals[] = { 0.0f, 0.25f, 0.50f, 0.75f, 1.0f };
        static const char* const kSnowLabels[] = { "KAPALI", "%25 (Hafif Kar)", "%50 (Orta Kar)", "%75 (Yoğun Kar)", "%100 (Tam Kar / Tipi)" };
        g_SnowLevelIndex = std::clamp(idx, 0, 4);
        float c = kSnowVals[g_SnowLevelIndex];
        double now = NowSeconds();

        uint64_t base = 0;
        size_t imgSize = 0;
        if (!GetBuild1021GameImageCached(base, imgSize))
        {
            if (showFeedback)
                ShowToast("[SadoMOD] KAR ÖRTÜSÜ BU OYUN SÜRÜMÜNDE DESTEKLENMİYOR", 0xFF5A5AFFu);
            return;
        }

        if (c > 0.001f)
        {
            if (!g_SnowActive)
            {
                g_SnowActive = true;
                g_LastSnowCenterValid = false;
                g_SnowCachedMgrPtr = 0;
                if (!g_SavedSnow.valid)
                {
                    SavedSnowState st = {};
                    st.valid = true;
                    uint64_t mgr = 0;
                    if (SafeReadMem(base + kRvaFallenSnowMgr, mgr) && mgr > 0x10000ull)
                    {
                        SafeReadMem(mgr + 0x220, st.mode_220);
                        SafeReadMem(mgr + 0x228, st.enabled_228);
                        SafeReadMem(mgr + 0x12C, st.flags_12c);
                        SafeReadMem(mgr + 0x3E8, st.cutoff_3e8);
                        SafeReadMem(mgr + 0x2A0, st.gpu_buf_2a0);
                        SafeReadMem(mgr + 0x2B0, st.gpu_buf_2b0);
                        SafeReadMem(mgr + 0x808, st.tech_808);
                        SafeReadMem(mgr + 0x809, st.en_809);
                        SafeReadMem(mgr + 0x80A, st.en_80a);
                        SafeReadMem(mgr + 0x80B, st.en_80b);
                        SafeReadMem(mgr + 0x80C, st.intensity_80c);
                        SafeReadMem(mgr + 0x810, st.bypass_temp_810);
                        SafeReadMem(mgr + 0x811, st.en_811);
                        SafeReadMem(mgr + 0x812, st.en_812);
                        SafeReadMem(mgr + 0x3B8, st.b3b8);
                        SafeReadMem(mgr + 0x3B9, st.b3b9);
                        SafeReadMem(mgr + 0x3BA, st.b3ba);
                        memRead(reinterpret_cast<const void*>(mgr + 0x2F0), st.f2f0, sizeof(st.f2f0));
                        SafeReadMem(mgr + 0x310, st.f310);
                        SafeReadMem(mgr + 0x314, st.f314);
                        SafeReadMem(mgr + 0x350, st.f350);
                    }
                    SafeReadMem(base + kRvaFallenSnowLevel, st.snow_lvl);
                    SafeReadMem(base + kRvaWeatherSnowOverride, st.snow_ovr);
                    SafeReadMem(base + kRvaSnowMaskTex, st.snow_mask_tex);
                    g_SavedSnow = st;
                }
            }
            MaintainGroundSnow(me, c, now, true);
            ApplyWinterWeatherForSnow(g_SnowLevelIndex, false, 2.5f, now, false);
        }
        else if (g_SnowActive)
        {
            g_SnowActive = false;
            g_LastSnowCenterValid = false;
            g_LastSnowFastCheckTime = 0.0;
            g_LastSnowFullCheckTime = 0.0;
            g_LastSnowGridUpdateTime = 0.0;
            g_SnowCachedMgrPtr = 0;
            g_SnowVisualFade = 0.0f;
            if (g_SavedSnow.valid)
            {
                const SavedSnowState st = g_SavedSnow;
                g_SavedSnow.valid = false;
                SafeWriteMem(base + kRvaSnowMaskTex, st.snow_mask_tex);
                uint64_t mgr = 0;
                if (SafeReadMem(base + kRvaFallenSnowMgr, mgr) && mgr > 0x10000ull)
                {
                    if (st.gpu_buf_2a0 > 0x10000ull) SafeWriteMem(mgr + 0x2A0, st.gpu_buf_2a0);
                    if (st.gpu_buf_2b0 > 0x10000ull) SafeWriteMem(mgr + 0x2B0, st.gpu_buf_2b0);
                    SafeWriteMem(mgr + 0x220, st.mode_220);
                    SafeWriteMem(mgr + 0x228, st.enabled_228);
                    SafeWriteMem(mgr + 0x12C, st.flags_12c);
                    SafeWriteMem(mgr + 0x3E8, st.cutoff_3e8);
                    SnowRenderFlagsBlock restoredFlags = {
                        st.tech_808, st.en_809, st.en_80a, st.en_80b,
                        st.intensity_80c, st.bypass_temp_810, st.en_811, st.en_812
                    };
                    memWrite(reinterpret_cast<void*>(mgr + 0x808), &restoredFlags, sizeof(restoredFlags));
                    const uint8_t restoredB3b[3] = { st.b3b8, st.b3b9, st.b3ba };
                    memWrite(reinterpret_cast<void*>(mgr + 0x3B8), restoredB3b, sizeof(restoredB3b));
                    memWrite(reinterpret_cast<void*>(mgr + 0x2F0), st.f2f0, sizeof(st.f2f0));
                    SafeWriteMem(mgr + 0x310, st.f310);
                    SafeWriteMem(mgr + 0x314, st.f314);
                    SafeWriteMem(mgr + 0x350, st.f350);
                    uint8_t zeroGrid[0x400] = {};
                    memWrite(reinterpret_cast<void*>(mgr + 0x400), zeroGrid, sizeof(zeroGrid));
                    if (imgSize == 0 || kRvaFallenSnowSetMode < imgSize)
                    {
                        using SetModeFn = void(__stdcall*)(uint64_t);
                        reinterpret_cast<SetModeFn>(base + kRvaFallenSnowSetMode)(mgr);
                    }
                }
                SafeWriteMem(base + kRvaFallenSnowLevel, st.snow_lvl);
                SafeWriteMem(base + kRvaWeatherSnowOverride, st.snow_ovr);
            }

            if (g_SnowWeatherOwned && !g_WeatherLocked && !g_DaylightLockEnabled)
            {
                g_SnowWeatherOwned = false;
                if (SafeNativeExists(kNidClearOverrideWeather))
                    MISC::CLEAR_OVERRIDE_WEATHER();
                if (SafeNativeExists(kNidClearWeatherPersist))
                    MISC::CLEAR_WEATHER_TYPE_PERSIST();
                if (g_RainLevelIndex == 0)
                    MISC::SET_RAIN(-1.0f);
                if (g_WindSpeedIndex == 0)
                    MISC::SET_WIND_SPEED(-1.0f);
            }
        }

        if (showFeedback)
        {
            char msg[128] = {};
            std::snprintf(msg, sizeof(msg), "[SadoMOD] KAR YAĞIŞI & ÖRTÜSÜ: %s", kSnowLabels[g_SnowLevelIndex]);
            ShowToast(msg, (g_SnowLevelIndex > 0) ? 0xE0F2FEFFu : 0x94A3B8FFu);
        }
    }

    void ApplyWeatherByIndex(int idx, bool showFeedback)
    {
        int clamped = std::clamp(idx, 0, kWeatherPresetCount - 1);
        g_WeatherIndex = clamped;
        const WeatherPresetDef& wp = kWeatherPresets[clamped];
        if (SafeNativeExists(kNidSetWeatherType))
            MISC::SET_WEATHER_TYPE(Joaat(wp.internalName), TRUE, TRUE, TRUE, 0.0f, TRUE, FALSE);
        if (SafeNativeExists(kNidSetWeatherFrozen))
            MISC::_SET_WEATHER_TYPE_FROZEN(g_WeatherLocked ? TRUE : FALSE);
        g_WeatherAppliedOnce = true;
        if (showFeedback)
        {
            char msg[128] = {};
            std::snprintf(msg, sizeof(msg), "[SadoMOD] HAVA DURUMU: %s%s", wp.trLabel, g_WeatherLocked ? " (KİLİTLİ)" : "");
            ShowToast(msg, 0x38BDF8FFu);
        }
    }

    void ApplyRainCondition(int idx)
    {
        static constexpr float kRainVals[] = { -1.0f, 0.0f, 0.25f, 0.50f, 0.75f, 1.0f };
        g_RainLevelIndex = std::clamp(idx, 0, 5);
        MISC::SET_RAIN(kRainVals[g_RainLevelIndex]);
    }

    void ApplyWindSpeedCondition(int idx)
    {
        static constexpr float kWindVals[] = { -1.0f, 0.0f, 4.0f, 10.0f, 20.0f, 35.0f };
        g_WindSpeedIndex = std::clamp(idx, 0, 5);
        MISC::SET_WIND_SPEED(kWindVals[g_WindSpeedIndex]);
    }

    void ApplyWindDirCondition(int idx)
    {
        static constexpr float kDegToRad = 3.1415926535f / 180.0f;
        static constexpr float kDirDeg[] = { -1.0f, 0.0f, 45.0f, 90.0f, 135.0f, 180.0f, 225.0f, 270.0f, 315.0f };
        g_WindDirIndex = std::clamp(idx, 0, 8);
        float deg = kDirDeg[g_WindDirIndex];
        MISC::SET_WIND_DIRECTION((deg < 0.0f) ? -1.0f : (deg * kDegToRad));
    }

    void ApplyWaveCondition(int idx)
    {
        static constexpr float kWaveVals[] = { 1.0f, 0.0f, 0.5f, 2.0f, 3.0f, 5.0f };
        g_WaveLevelIndex = std::clamp(idx, 0, 5);
        MISC::WATER_OVERRIDE_SET_STRENGTH(kWaveVals[g_WaveLevelIndex]);
    }

    void ApplyTimePreset(int idx, bool showFeedback)
    {
        struct TimePreset { int h; int m; const char* label; };
        static constexpr TimePreset kTimes[] = {
            { -1,  0, "Değiştirme" },
            {  6,  0, "06:00 (Şafak)" },
            {  9,  0, "09:00 (Sabah)" },
            { 12,  0, "12:00 (Öğle)" },
            { 16, 30, "16:30 (İkindi)" },
            { 19, 30, "19:30 (Gün Batımı)" },
            { 22, 30, "22:30 (Gece)" },
            {  2,  0, "02:00 (Gece Yarısı)" },
        };
        g_TimePresetIndex = std::clamp(idx, 0, 7);
        if (kTimes[g_TimePresetIndex].h >= 0)
        {
            g_DaylightLockEnabled = false;
            g_DaylightApplied = false;
            CLOCK::SET_CLOCK_TIME(kTimes[g_TimePresetIndex].h, kTimes[g_TimePresetIndex].m, 0, FALSE);
            if (showFeedback)
            {
                char msg[96] = {};
                std::snprintf(msg, sizeof(msg), "[SadoMOD] SAAT AYARLANDI: %s", kTimes[g_TimePresetIndex].label);
                ShowToast(msg, 0xFBBF24FFu);
            }
        }
    }

    void ApplyNightVision(bool on)
    {
        g_NightVisionEnabled = on;
        if (on)
            GRAPHICS::SET_TRANSITION_TIMECYCLE_MODIFIER(static_cast<int>(Joaat("EquipmentNightVision")), 0.0f);
        else
            GRAPHICS::CLEAR_TIMECYCLE_MODIFIER();
    }

    void ApplyThermalVision(bool on)
    {
        g_ThermalVisionEnabled = on;
        if (SafeNativeExists(kNidSetThermalVision))
            vh::invoke<void>(kNidSetThermalVision, on ? TRUE : FALSE);
    }

    void ResetAllWeatherAndConditions(const Ped& me, bool showFeedback)
    {
        g_DaylightLockEnabled = false;
        g_DaylightApplied = false;
        g_WeatherLocked = false;
        g_WeatherCycleIndex = 0;
        g_RainLevelIndex = 0;
        g_WindSpeedIndex = 0;
        g_WindDirIndex = 0;
        g_WaveLevelIndex = 0;
        g_TimePresetIndex = 0;
        g_ClockFrozen = false;

        if (g_SnowActive || g_SnowLevelIndex > 0)
            ApplySnowCondition(me, 0, false);

        CLOCK::PAUSE_CLOCK(FALSE, FALSE);
        if (SafeNativeExists(kNidSetWeatherFrozen))
            MISC::_SET_WEATHER_TYPE_FROZEN(FALSE);
        if (SafeNativeExists(kNidClearOverrideWeather))
            MISC::CLEAR_OVERRIDE_WEATHER();
        if (SafeNativeExists(kNidClearWeatherPersist))
            MISC::CLEAR_WEATHER_TYPE_PERSIST();
        MISC::SET_RAIN(-1.0f);
        MISC::SET_WIND_SPEED(-1.0f);
        MISC::SET_WIND_DIRECTION(-1.0f);
        MISC::WATER_OVERRIDE_SET_STRENGTH(1.0f);
        if (g_NightVisionEnabled)
            ApplyNightVision(false);
        if (g_ThermalVisionEnabled)
            ApplyThermalVision(false);

        if (showFeedback)
            ShowToast("[SadoMOD] DOĞAL HAVA VE KOŞULLARA DÖNÜLDÜ!", 0x2EE88AFFu);
    }

    void ApplyDaylightLock(bool on)
    {
        if (on)
        {
            g_WeatherLocked = false;
            g_WeatherCycleIndex = 0;
            g_SnowWeatherOwned = false;
            g_ClockFrozen = false;
            CLOCK::SET_CLOCK_TIME(12, 0, 0, FALSE);
            CLOCK::PAUSE_CLOCK(TRUE, FALSE);
            if (SafeNativeExists(kNidSetWeatherType))
                MISC::SET_WEATHER_TYPE(Joaat("AM_Sunny"), TRUE, TRUE, TRUE, 0.0f, TRUE, FALSE);
            if (SafeNativeExists(kNidSetWeatherFrozen))
                MISC::_SET_WEATHER_TYPE_FROZEN(TRUE);
            g_DaylightApplied = true;
        }
        else if (g_DaylightApplied)
        {
            CLOCK::PAUSE_CLOCK(FALSE, FALSE);
            if (SafeNativeExists(kNidSetWeatherFrozen))
                MISC::_SET_WEATHER_TYPE_FROZEN(FALSE);
            if (SafeNativeExists(kNidClearOverrideWeather))
                MISC::CLEAR_OVERRIDE_WEATHER();
            if (SafeNativeExists(kNidClearWeatherPersist))
                MISC::CLEAR_WEATHER_TYPE_PERSIST();
            g_DaylightApplied = false;
        }
    }

    // ---- Harita Isaretine Guvenli Isinlanma (Waypoint) ----
    bool TeleportToWaypointFiber()
    {
        if (g_TeleportBusy)
        {
            ShowToast("[SadoMOD] IŞINLANMA DEVAM EDİYOR...", 0xFFE14AFF);
            return false;
        }
        if (!HUD::IS_WAYPOINT_ACTIVE())
        {
            ShowToast("[SadoMOD] HARİTADA İŞARET (WAYPOINT) SEÇİLİ DEĞİL!", 0xFF5555FF);
            return false;
        }

        Vector3 wp = MAP::_GET_WAYPOINT_COORDS();
        Ped me = PLAYER::PLAYER_PED_ID();
        Vehicle v = PED::GET_VEHICLE_PED_IS_USING(me, FALSE);
        Entity mover = SafeExists(v) ? static_cast<Entity>(v) : static_cast<Entity>(me);
        if (!SafeExists(mover) || IsPedDeadOrDown(me))
            return false;

        g_TeleportBusy = true;
        Vector3 home = SafeCoords(mover);
        float homeHdg = ENTITY::GET_ENTITY_HEADING(mover);

        ENTITY::FREEZE_ENTITY_POSITION(mover, TRUE);
        ENTITY::SET_ENTITY_INVINCIBLE(mover, TRUE);

        static const float kTestHeights[] = { 40.0f, 140.0f, 8.0f, 280.0f, 450.0f, 650.0f, 850.0f };
        bool foundGround = false;
        float groundZ = 0.0f;

        for (float h : kTestHeights)
        {
            Vector3 probeAt{ wp.x, wp.y, h, 0.0f };
            ENTITY::SET_ENTITY_COORDS(mover, probeAt, FALSE, FALSE, FALSE, FALSE, -1.0f);
            double stepEnd = NowSeconds() + 0.7;
            while (NowSeconds() < stepEnd)
            {
                if (!SafeExists(mover))
                {
                    g_TeleportBusy = false;
                    return false;
                }
                STREAMING::REQUEST_COLLISION_AT_COORD(probeAt);
                ENTITY::SET_ENTITY_COORDS(mover, probeAt, FALSE, FALSE, FALSE, FALSE, -1.0f);

                alignas(16) float zBuf[4] = {};
                alignas(16) float nBuf[4] = {};
                Vector3 castFrom{ wp.x, wp.y, 1000.0f, 0.0f };
                if (MISC::GET_GROUND_Z_AND_NORMAL_FOR_3D_COORD(
                        castFrom, reinterpret_cast<Any>(zBuf), reinterpret_cast<Any>(nBuf)) &&
                    std::isfinite(zBuf[0]))
                {
                    groundZ = zBuf[0];
                    foundGround = true;
                    break;
                }
                WAIT(0);
            }
            if (foundGround)
                break;
        }

        if (foundGround)
        {
            float lift = (mover == me) ? 1.0f : 1.3f;
            Vector3 dest{ wp.x, wp.y, groundZ + lift, 0.0f };
            ENTITY::SET_ENTITY_COORDS(mover, dest, FALSE, FALSE, FALSE, FALSE, -1.0f);
            double settleEnd = NowSeconds() + 0.5;
            while (NowSeconds() < settleEnd && SafeExists(mover))
            {
                STREAMING::REQUEST_COLLISION_AT_COORD(dest);
                if (ENTITY::HAS_COLLISION_LOADED_AROUND_ENTITY(mover) != FALSE)
                    break;
                WAIT(0);
            }
            ShowToast("[SadoMOD] HARİTA İŞARETİNE IŞINLANDIN!", 0x00FF5FFFu);
        }
        else
        {
            ENTITY::SET_ENTITY_COORDS(mover, home, FALSE, FALSE, FALSE, FALSE, -1.0f);
            ENTITY::SET_ENTITY_HEADING(mover, homeHdg);
            ShowToast("[SadoMOD] ZEMİN YÜKLENEMEDİ, BAŞLANGICA DÖNÜLDÜ.", 0xFF5555FF);
        }

        if (SafeExists(mover))
        {
            ENTITY::FREEZE_ENTITY_POSITION(mover, FALSE);
            ENTITY::SET_ENTITY_VELOCITY(mover, Vector3{ 0.0f, 0.0f, 0.0f, 0.0f });
            if (!g_GodModeEnabled)
                ENTITY::SET_ENTITY_INVINCIBLE(mover, FALSE);
        }
        g_TeleportBusy = false;
        return foundGround;
    }

    void ResetAutoWaypointState()
    {
        g_AutoWpLastCheck = 0;
        g_AutoWpHasLastTarget = false;
        g_AutoWpRetrying = false;
        g_AutoWpAttempts = 0;
        g_AutoWpRetryAt = 0;
    }

    // SadoVI Mod birebir: Isaret degisince otomatik isinlanma (100ms tarama, 150m varis korumasi, 3 tekrar)
    void TickAutoWaypointFiber(const Ped& me)
    {
        if (!g_AutoWaypointEnabled || g_TeleportBusy || !SafeExists(me) || IsPedDeadOrDown(me))
            return;

        constexpr int kMaxAttempts = 3;
        constexpr ULONGLONG kRetryDelayMs = 2000;
        constexpr float kArrivedRadius = 150.0f;

        ULONGLONG now = GetTickCount64();
        if (g_AutoWpLastCheck != 0 && (now - g_AutoWpLastCheck) < 100)
            return;
        g_AutoWpLastCheck = now;

        if (!HUD::IS_WAYPOINT_ACTIVE())
        {
            g_AutoWpRetrying = false;
            g_AutoWpAttempts = 0;
            return;
        }

        Vector3 wp = MAP::_GET_WAYPOINT_COORDS();
        if (!std::isfinite(wp.x) || !std::isfinite(wp.y) || !std::isfinite(wp.z) ||
            (wp.x == 0.0f && wp.y == 0.0f))
            return;

        auto movedFrom = [&](float ox, float oy) {
            return std::hypot(wp.x - ox, wp.y - oy) >= 2.0f;
        };

        if (g_AutoWpRetrying && movedFrom(g_AutoWpRetryX, g_AutoWpRetryY))
        {
            g_AutoWpRetrying = false;
            g_AutoWpAttempts = 0;
        }

        if (g_AutoWpRetrying)
        {
            if (now < g_AutoWpRetryAt)
                return;
        }
        else if (g_AutoWpHasLastTarget && !movedFrom(g_AutoWpLastX, g_AutoWpLastY))
        {
            return;
        }

        // Oyuncu isarete zaten 150m icindeyse tekrar isinlama (bina icinde dongu onleme)
        Vector3 player = SafeCoords(me);
        if (std::isfinite(player.x) && std::isfinite(player.y))
        {
            float dist = std::hypot(wp.x - player.x, wp.y - player.y);
            if (dist < kArrivedRadius)
            {
                g_AutoWpHasLastTarget = true;
                g_AutoWpLastX = wp.x;
                g_AutoWpLastY = wp.y;
                g_AutoWpRetrying = false;
                g_AutoWpAttempts = 0;
                return;
            }
        }

        bool ok = TeleportToWaypointFiber();
        if (ok)
        {
            g_AutoWpHasLastTarget = true;
            g_AutoWpLastX = wp.x;
            g_AutoWpLastY = wp.y;
            g_AutoWpRetrying = false;
            g_AutoWpAttempts = 0;
        }
        else
        {
            g_AutoWpAttempts++;
            if (g_AutoWpAttempts >= kMaxAttempts)
            {
                g_AutoWpHasLastTarget = true;
                g_AutoWpLastX = wp.x;
                g_AutoWpLastY = wp.y;
                g_AutoWpRetrying = false;
                g_AutoWpAttempts = 0;
            }
            else
            {
                g_AutoWpRetrying = true;
                g_AutoWpRetryX = wp.x;
                g_AutoWpRetryY = wp.y;
                g_AutoWpRetryAt = GetTickCount64() + kRetryDelayMs;
            }
        }
    }

    // ---- Serbest Ucma Modu (Noclip) ----
    void DestroyFlyCamera()
    {
        if (g_FlyCam != 0)
        {
            CAM::RENDER_SCRIPT_CAMS(FALSE, TRUE, 220, TRUE, FALSE, 0);
            CAM::DESTROY_CAM(g_FlyCam, FALSE);
            g_FlyCam = 0;
        }
        if (g_FlyFocusActive)
        {
            STREAMING::CLEAR_FOCUS();
            g_FlyFocusActive = false;
        }
        g_FlyCamPosInit = false;
        g_FlyMouseInit = false;
        g_FlyWheelInit = false;
        g_FlyVelX = g_FlyVelY = g_FlyVelZ = 0.0f;
        g_FlyCamFov = 56.0f;
    }

    void ReleaseFlyEntity(const Ped& me)
    {
        DestroyFlyCamera();
        if (SafeExists(g_LastFlyEntity))
        {
            ENTITY::FREEZE_ENTITY_POSITION(g_LastFlyEntity, FALSE);
            ENTITY::SET_ENTITY_COLLISION(g_LastFlyEntity, TRUE, TRUE, FALSE);
            ENTITY::SET_ENTITY_VELOCITY(g_LastFlyEntity, Vector3{ 0.0f, 0.0f, 0.0f, 0.0f });
            g_FlyLandEntity = g_LastFlyEntity;
            g_FlyLandPed = (g_LastFlyEntity != me) ? me : Ped{};
            g_FlyLandUntil = NowSeconds() + 6.0;
        }
        g_LastFlyEntity = Entity{};
    }

    void UpdateFlyLandingSafety(const Ped& me, double now)
    {
        if (g_FlyLandUntil <= 0.0)
            return;
        bool inAir = SafeExists(g_FlyLandEntity) && (ENTITY::IS_ENTITY_IN_AIR(g_FlyLandEntity) != FALSE);
        if (inAir && now < g_FlyLandUntil)
            return;
        if (SafeExists(g_FlyLandEntity) && !(g_FlyLandEntity == me && g_GodModeEnabled))
            ENTITY::SET_ENTITY_INVINCIBLE(g_FlyLandEntity, FALSE);
        if (SafeExists(g_FlyLandPed) && !g_GodModeEnabled)
            ENTITY::SET_ENTITY_INVINCIBLE(g_FlyLandPed, FALSE);
        g_FlyLandEntity = Entity{};
        g_FlyLandPed = Ped{};
        g_FlyLandUntil = 0.0;
    }

    void UpdateFlyMode(const Ped& me, float dt)
    {
        if (!g_FlyModeEnabled || !SafeExists(me) || IsPedDeadOrDown(me))
        {
            ReleaseFlyEntity(me);
            return;
        }

        Vehicle v = PED::GET_VEHICLE_PED_IS_USING(me, FALSE);
        Entity target = SafeExists(v) ? static_cast<Entity>(v) : static_cast<Entity>(me);

        if (g_LastFlyEntity.valid() && g_LastFlyEntity != target)
        {
            ReleaseFlyEntity(me);
        }
        if (g_LastFlyEntity != target)
        {
            g_LastFlyEntity = target;
            g_FlyPos = SafeCoords(target);
        }
        else
        {
            Vector3 curAt = SafeCoords(target);
            if (Dist3D(curAt, g_FlyPos) > 15.0f)
                g_FlyPos = curAt;
        }

        ENTITY::FREEZE_ENTITY_POSITION(target, TRUE);
        ENTITY::SET_ENTITY_COLLISION(target, FALSE, FALSE, FALSE);
        ENTITY::SET_ENTITY_INVINCIBLE(target, TRUE);
        if (target != me)
            ENTITY::SET_ENTITY_INVINCIBLE(me, TRUE);

        if (g_MenuOpen)
        {
            g_FlyMouseInit = false;
            return;
        }

        constexpr float kDegToRad = 0.01745329252f;
        float moveFwd = 0.0f, moveRight = 0.0f, moveUp = 0.0f;
        if (IsKeyHeld('W')) moveFwd += 1.0f;
        if (IsKeyHeld('S')) moveFwd -= 1.0f;
        if (IsKeyHeld('D')) moveRight += 1.0f;
        if (IsKeyHeld('A')) moveRight -= 1.0f;
        if (IsKeyHeld(VK_SPACE) || IsKeyHeld('E') || IsKeyHeld(VK_PRIOR)) moveUp += 1.0f;
        if (IsKeyHeld(VK_LCONTROL) || IsKeyHeld(VK_RCONTROL) || IsKeyHeld('C') || IsKeyHeld('Q') || IsKeyHeld(VK_NEXT)) moveUp -= 1.0f;

        bool fastBoost = IsKeyHeld(VK_SHIFT);
        float padRX = 0.0f, padRY = 0.0f;
        VhPad pad{};
        if (getPadState(&pad))
        {
            auto axis = [](SHORT v) -> float {
                float f = static_cast<float>(v) / 32767.0f;
                return (std::fabs(f) < 0.20f) ? 0.0f : f;
            };
            moveRight += axis(pad.thumbLX);
            moveFwd += axis(pad.thumbLY);
            padRX = axis(pad.thumbRX);
            padRY = axis(pad.thumbRY);
            if (pad.rightTrigger > 30 || (pad.buttons & 0x1000) != 0 || (pad.buttons & 0x0200) != 0)
                moveUp += 1.0f;
            if (pad.leftTrigger > 30 || (pad.buttons & 0x0100) != 0)
                moveUp -= 1.0f;
            if ((pad.buttons & 0x0040) != 0)
                fastBoost = true;
        }

        moveFwd   = std::clamp(moveFwd,   -1.0f, 1.0f);
        moveRight = std::clamp(moveRight, -1.0f, 1.0f);
        moveUp    = std::clamp(moveUp,    -1.0f, 1.0f);

        static constexpr float kSpeeds[4] = { 15.0f, 40.0f, 95.0f, 220.0f };
        float speed = kSpeeds[std::clamp(g_FlySpeedIndex, 0, 3)];
        if (fastBoost)
            speed *= 2.5f;

        if (g_FlyCamMode == 1)
        {
            // MOD 2: GELISMIS SERBEST MOUSE (%10 HASSASIYET) — sonsuz 360° donus + gimbal yumusatma + drone ivmesi
            blockGameInput(VH_BLOCK_KEYBOARD | VH_BLOCK_MOUSE_POINTER);

            if (g_FlyCam == 0)
            {
                Vector3 curCam = CAM::GET_FINAL_RENDERED_CAM_COORD();
                Vector3 initRot = CAM::GET_FINAL_RENDERED_CAM_ROT(2);
                float dx = g_FlyPos.x - curCam.x;
                float dy = g_FlyPos.y - curCam.y;
                if ((dx * dx + dy * dy) > 0.25f)
                    g_FlyCamYaw = g_FlyTargetYaw = std::atan2(-dx, dy) * (180.0f / 3.14159265359f);
                else
                    g_FlyCamYaw = g_FlyTargetYaw = initRot.z;
                g_FlyCamPitch = g_FlyTargetPitch = std::clamp(initRot.x, -80.0f, 80.0f);
                g_FlyCamPosInit = false;
                g_FlyMouseInit = false;
                g_FlyWheelInit = false;
                g_FlyVelX = g_FlyVelY = g_FlyVelZ = 0.0f;
                g_FlyCamFov = 56.0f;
            }

            // Mouse tekerlegi ile anlik hiz degistirme (Scroll Up/Down) + yedek fare durumu
            VhMouse ms{};
            ms.size = sizeof(VhMouse);
            bool hasVhMouse = (getMouseState(&ms) != FALSE);
            if (hasVhMouse)
            {
                if (!g_FlyWheelInit)
                {
                    g_FlyPrevWheel = ms.wheel;
                    g_FlyWheelInit = true;
                }
                else
                {
                    int32_t dw = ms.wheel - g_FlyPrevWheel;
                    if (dw >= 120)
                    {
                        g_FlyPrevWheel = ms.wheel;
                        g_FlySpeedIndex = std::min(3, g_FlySpeedIndex + 1);
                        SaveSettings();
                    }
                    else if (dw <= -120)
                    {
                        g_FlyPrevWheel = ms.wheel;
                        g_FlySpeedIndex = std::max(0, g_FlySpeedIndex - 1);
                        SaveSettings();
                    }
                }
            }

            // Sonsuz 360° fare okuma: pencere merkezine sabitleyerek kenara dayanmayi tamamen kaldir
            bool usedWinCursor = false;
            if (gameInView() && g_GameHwnd && IsWindow(g_GameHwnd))
            {
                RECT cr{};
                if (GetClientRect(g_GameHwnd, &cr) && (cr.right - cr.left) > 200 && (cr.bottom - cr.top) > 200)
                {
                    POINT center{ (cr.left + cr.right) / 2, (cr.top + cr.bottom) / 2 };
                    ClientToScreen(g_GameHwnd, &center);
                    POINT cur{};
                    if (GetCursorPos(&cur))
                    {
                        if (!g_FlyMouseInit)
                        {
                            SetCursorPos(center.x, center.y);
                            if (hasVhMouse) { g_FlyPrevMouseX = ms.x; g_FlyPrevMouseY = ms.y; }
                            g_FlyMouseInit = true;
                            usedWinCursor = true;
                        }
                        else
                        {
                            int pxDx = cur.x - center.x;
                            int pxDy = cur.y - center.y;
                            if (pxDx != 0 || pxDy != 0)
                            {
                                SetCursorPos(center.x, center.y);
                                if (std::abs(pxDx) < 350 && std::abs(pxDy) < 350)
                                {
                                    // %10 sakin sinematik hassasiyet (piksel bazli, cozunurlukten bagimsiz)
                                    float cdx = static_cast<float>(std::clamp(pxDx, -80, 80));
                                    float cdy = static_cast<float>(std::clamp(pxDy, -80, 80));
                                    g_FlyTargetYaw -= cdx * 0.042f;
                                    g_FlyTargetPitch = std::clamp(g_FlyTargetPitch - cdy * 0.032f, -85.0f, 85.0f);
                                }
                                if (hasVhMouse) { g_FlyPrevMouseX = ms.x; g_FlyPrevMouseY = ms.y; }
                                usedWinCursor = true;
                            }
                        }
                    }
                }
            }

            // Yedek: larp imleci dahili kilitlediyse ViceHook getMouseState delta'sini oku
            if (!usedWinCursor && hasVhMouse && ms.inside)
            {
                if (!g_FlyMouseInit)
                {
                    g_FlyPrevMouseX = ms.x;
                    g_FlyPrevMouseY = ms.y;
                    g_FlyMouseInit = true;
                }
                else
                {
                    float dx = ms.x - g_FlyPrevMouseX;
                    float dy = ms.y - g_FlyPrevMouseY;
                    g_FlyPrevMouseX = ms.x;
                    g_FlyPrevMouseY = ms.y;
                    if (std::fabs(dx) < 0.25f && std::fabs(dy) < 0.25f)
                    {
                        dx = std::clamp(dx, -0.04f, 0.04f);
                        dy = std::clamp(dy, -0.04f, 0.04f);
                        g_FlyTargetYaw -= dx * 22.0f;
                        g_FlyTargetPitch = std::clamp(g_FlyTargetPitch - dy * 16.0f, -85.0f, 85.0f);
                    }
                }
            }

            if (padRX != 0.0f || padRY != 0.0f)
            {
                g_FlyTargetYaw -= padRX * 85.0f * dt;
                g_FlyTargetPitch = std::clamp(g_FlyTargetPitch + padRY * 62.0f * dt, -85.0f, 85.0f);
            }

            // Kare hizindan bagimsiz gimbal aci yumusatmasi (sifir titresim!)
            float rotAlpha = 1.0f - std::exp(-16.0f * dt);
            g_FlyCamYaw   += (g_FlyTargetYaw   - g_FlyCamYaw)   * rotAlpha;
            g_FlyCamPitch += (g_FlyTargetPitch - g_FlyCamPitch) * rotAlpha;

            float pitchRad = g_FlyCamPitch * kDegToRad;
            float yawRad   = g_FlyCamYaw * kDegToRad;
            Vector3 fwd{ -std::sin(yawRad) * std::cos(pitchRad), std::cos(yawRad) * std::cos(pitchRad), std::sin(pitchRad), 0.0f };
            Vector3 right{ std::cos(yawRad), std::sin(yawRad), 0.0f, 0.0f };

            // Drone tarzi yumusak ivmelenme ve frenleme
            bool hasInput = (moveFwd != 0.0f || moveRight != 0.0f || moveUp != 0.0f);
            float wantVx = (fwd.x * moveFwd + right.x * moveRight) * speed;
            float wantVy = (fwd.y * moveFwd + right.y * moveRight) * speed;
            float wantVz = (fwd.z * moveFwd + moveUp) * speed;
            float velAlpha = 1.0f - std::exp((hasInput ? -10.0f : -13.0f) * dt);
            g_FlyVelX += (wantVx - g_FlyVelX) * velAlpha;
            g_FlyVelY += (wantVy - g_FlyVelY) * velAlpha;
            g_FlyVelZ += (wantVz - g_FlyVelZ) * velAlpha;
            if (!hasInput && std::fabs(g_FlyVelX) + std::fabs(g_FlyVelY) + std::fabs(g_FlyVelZ) < 0.05f)
                g_FlyVelX = g_FlyVelY = g_FlyVelZ = 0.0f;

            g_FlyPos.x += g_FlyVelX * dt;
            g_FlyPos.y += g_FlyVelY * dt;
            g_FlyPos.z += g_FlyVelZ * dt;

            float headingDeg = std::fmod(g_FlyCamYaw + 3600.0f, 360.0f);
            ENTITY::SET_ENTITY_HEADING(target, headingDeg);
            ENTITY::SET_ENTITY_COORDS(target, g_FlyPos, FALSE, FALSE, FALSE, FALSE, -1.0f);

            // Hizli ucusta sehir dokularini onden net yukle
            STREAMING::SET_FOCUS_POS_AND_VEL(g_FlyPos, Vector3{ g_FlyVelX, g_FlyVelY, g_FlyVelZ, 0.0f });
            g_FlyFocusActive = true;

            // Yumusak kamera takibi + POINT_CAM_AT_COORD (Euler tersligini %100 engeller -> W/S/A/D her yonde dogru!)
            float camDist = (target == me) ? 3.2f : 6.2f;
            float camUp   = (target == me) ? 0.95f : 1.95f;
            Vector3 desiredCamPos{
                g_FlyPos.x - fwd.x * camDist,
                g_FlyPos.y - fwd.y * camDist,
                g_FlyPos.z - fwd.z * camDist + camUp,
                0.0f
            };
            if (!g_FlyCamPosInit)
            {
                g_FlyCamPos = desiredCamPos;
                g_FlyCamPosInit = true;
            }
            else
            {
                float camAlpha = 1.0f - std::exp(-20.0f * dt);
                g_FlyCamPos.x += (desiredCamPos.x - g_FlyCamPos.x) * camAlpha;
                g_FlyCamPos.y += (desiredCamPos.y - g_FlyCamPos.y) * camAlpha;
                g_FlyCamPos.z += (desiredCamPos.z - g_FlyCamPos.z) * camAlpha;
            }

            float targetFov = (fastBoost && hasInput) ? 65.0f : 56.0f;
            g_FlyCamFov += (targetFov - g_FlyCamFov) * (1.0f - std::exp(-6.0f * dt));

            Vector3 lookTarget{
                g_FlyPos.x + fwd.x * 12.0f,
                g_FlyPos.y + fwd.y * 12.0f,
                g_FlyPos.z + fwd.z * 12.0f + camUp * 0.45f,
                0.0f
            };
            Vector3 camRotVec{ g_FlyCamPitch, 0.0f, g_FlyCamYaw, 0.0f };
            if (g_FlyCam == 0)
            {
                g_FlyCam = CAM::CREATE_CAMERA_WITH_PARAMS(Joaat("DEFAULT_SCRIPTED_CAMERA"), g_FlyCamPos, camRotVec, g_FlyCamFov, TRUE, 2);
                if (g_FlyCam != 0)
                    CAM::RENDER_SCRIPT_CAMS(TRUE, TRUE, 220, TRUE, FALSE, 0);
            }
            if (g_FlyCam != 0)
            {
                CAM::SET_CAM_COORD(g_FlyCam, g_FlyCamPos, TRUE);
                CAM::POINT_CAM_AT_COORD(g_FlyCam, lookTarget);
                CAM::SET_CAM_FOV(g_FlyCam, g_FlyCamFov);
            }
        }
        else
        {
            // MOD 1: DOGAL OYUN KAMERASI — sadece ucus tuslarini gizle, mouse dogal kalsin
            DestroyFlyCamera();
            const int flyKeys[] = {
                'W', 'A', 'S', 'D', 'E', 'Q', 'C',
                VK_SPACE, VK_LCONTROL, VK_RCONTROL, VK_SHIFT, VK_PRIOR, VK_NEXT
            };
            for (int vk : flyKeys)
                blockGameKey(vk);

            Vector3 camPos = CAM::GET_FINAL_RENDERED_CAM_COORD();
            Vector3 camRot = CAM::GET_FINAL_RENDERED_CAM_ROT(2);
            float pitchRad = std::clamp(camRot.x, -80.0f, 80.0f) * kDegToRad;

            float dx = g_FlyPos.x - camPos.x;
            float dy = g_FlyPos.y - camPos.y;
            float horizLen = std::sqrt(dx * dx + dy * dy);
            float flatFx = 0.0f, flatFy = 1.0f;
            if (horizLen > 0.45f)
            {
                flatFx = dx / horizLen;
                flatFy = dy / horizLen;
            }
            else
            {
                float yawRad = camRot.z * kDegToRad;
                flatFx = -std::sin(yawRad);
                flatFy =  std::cos(yawRad);
            }

            float rightX =  flatFy;
            float rightY = -flatFx;
            float cosP = std::cos(pitchRad);
            float sinP = std::sin(pitchRad);
            Vector3 fwd{ flatFx * cosP, flatFy * cosP, sinP, 0.0f };

            if (moveFwd != 0.0f || moveRight != 0.0f || moveUp != 0.0f)
            {
                float targetHeading = std::atan2(-flatFx, flatFy) * (180.0f / 3.14159265359f);
                if (targetHeading < 0.0f)
                    targetHeading += 360.0f;
                ENTITY::SET_ENTITY_HEADING(target, targetHeading);

                float step = speed * dt;
                g_FlyPos.x += (fwd.x * moveFwd + rightX * moveRight) * step;
                g_FlyPos.y += (fwd.y * moveFwd + rightY * moveRight) * step;
                g_FlyPos.z += (fwd.z * moveFwd + moveUp) * step;
            }
            ENTITY::SET_ENTITY_COORDS(target, g_FlyPos, FALSE, FALSE, FALSE, FALSE, -1.0f);
        }
    }

    // ---- Dusman Tarama (Sadece Dusmanlar - Sivil ve Hayvan Haric) ----
    bool IsStoryLeadPed(const Ped& p)
    {
        Entity pc = PERSCHAR::_GET_PERSCHAR_INDEX_FROM_PED_INDEX(p);
        if (!pc.valid())
            return false;
        uint32_t ch = static_cast<uint32_t>(PERSCHAR::VI_GET_PERSCHAR_CHARACTER_HASH(pc));
        return ch == kHashJasonPersChar || ch == kHashLuciaPersChar;
    }

    bool IsHostileEnemy(const Ped& p, const Ped& me, int wantedLevel, double now)
    {
        static const uint32_t kCopGroup = Joaat("COP");
        static const uint32_t kSecGroup = Joaat("SECURITY_GUARD");
        static const uint32_t kArmyGroup = Joaat("ARMY");

        bool activeCombat = (PED::IS_PED_IN_COMBAT(p, me) != FALSE) || (PED::IS_PED_SHOOTING(p) != FALSE);

        if (activeCombat)
        {
            for (auto& m : g_HostileMemo)
            {
                if (m.handle == p) { m.lastSeen = now; return true; }
            }
            if (g_HostileMemo.size() >= 128)
                g_HostileMemo.erase(g_HostileMemo.begin());
            g_HostileMemo.push_back(HostileMemo{ p, now });
            return true;
        }

        for (const auto& m : g_HostileMemo)
        {
            if (m.handle == p && (now - m.lastSeen) < kHostileMemorySec)
                return true;
        }

        uint32_t rel = PED::GET_RELATIONSHIP_BETWEEN_PEDS(p, me);
        if (rel == 5 && (PED::IS_PED_IN_COMBAT(p, Entity{}) != FALSE || PED::IS_PED_SHOOTING(p) != FALSE))
            return true;

        if (wantedLevel > 0)
        {
            uint32_t grp = PED::GET_PED_RELATIONSHIP_GROUP_HASH(p);
            if (grp == kCopGroup || grp == kSecGroup || grp == kArmyGroup)
                return true;
        }

        return false;
    }

    void AddUniqueEntity(std::vector<Entity>& out, const Entity& e, size_t cap)
    {
        if (!e.valid() || out.size() >= cap)
            return;
        for (const Entity& o : out)
            if (o == e) return;
        out.push_back(e);
    }

    void ReadManagedArraySafe(uint64_t arr, std::vector<Entity>& out, size_t cap)
    {
        if (arr < 0x10000)
            return;
        __try
        {
            const uint64_t* q = reinterpret_cast<const uint64_t*>(arr);
            uint64_t count = q[2];
            if (count > 256) count = 256;
            for (uint64_t i = 0; i < count && out.size() < cap; ++i)
            {
                Entity e{ q[5 + i * 2], q[6 + i * 2] };
                if (e.valid())
                    AddUniqueEntity(out, e, cap);
            }
        }
        __except (EXCEPTION_EXECUTE_HANDLER) {}
    }

    void CollectNearbyFallback(const Ped& me, std::vector<Entity>& out)
    {
        constexpr size_t kCap = 36;
        if (SafeNativeExists(kNidGetPedNearbyPeds))
        {
            alignas(16) uint64_t buf[8] = {};
            PED::GET_PED_NEARBY_PEDS(me, reinterpret_cast<Any>(buf), -1);
            ReadManagedArraySafe(buf[0], out, kCap);

            // Sadece aktif catisma varsa 1 ek tarama yap; sakin gezintide sifir ek yuk
            size_t hopLimit = g_CachedEnemies.empty() ? 0 : std::min<size_t>(1, out.size());
            for (size_t i = 0; i < hopLimit && out.size() < kCap; ++i)
            {
                const Entity src = out[i];
                if (!SafeExists(src) || IsPedDeadOrDown(src) || PED::IS_PED_HUMAN(src) == FALSE)
                    continue;
                alignas(16) uint64_t hopBuf[8] = {};
                PED::GET_PED_NEARBY_PEDS(src, reinterpret_cast<Any>(hopBuf), -1);
                ReadManagedArraySafe(hopBuf[0], out, kCap);
            }
        }

        if (SafeNativeExists(kNidGetPedNearbyVehicles) && out.size() < kCap)
        {
            std::vector<Entity> vehs;
            alignas(16) uint64_t vbuf[8] = {};
            PED::GET_PED_NEARBY_VEHICLES(me, reinterpret_cast<Any>(vbuf));
            ReadManagedArraySafe(vbuf[0], vehs, 8);
            size_t vLimit = std::min<size_t>(4, vehs.size());
            for (size_t i = 0; i < vLimit && out.size() < kCap; ++i)
            {
                if (!SafeExists(vehs[i]))
                    continue;
                for (int seat = -1; seat <= 0; ++seat)
                {
                    Ped occ = VEHICLE::GET_PED_IN_VEHICLE_SEAT(vehs[i], seat);
                    if (occ.valid() && occ != me)
                        AddUniqueEntity(out, occ, kCap);
                }
            }
        }
    }

    // ---- Para Cekme & Silahli Koruma Yardimcilari ----
    static constexpr float kMoveSpeedMults[6] = { 1.0f, 1.5f, 2.0f, 2.5f, 3.5f, 5.0f };
    static constexpr float kSuperJumpHeights[7] = { 0.0f, 3.0f, 5.0f, 8.0f, 12.0f, 20.0f, 30.0f };
    static constexpr int64_t kMoneyPresets[8] = { 1000, 5000, 10000, 50000, 100000, 250000, 1000000, 5000000 };
    static const char* const kMoneyPresetLabels[8] = {
        "$1.000", "$5.000", "$10.000", "$50.000", "$100.000", "$250.000", "$1.000.000", "$5.000.000"
    };
    static constexpr int kMaxBodyguards = 3;

    void FormatMoneyTr(int64_t val, char* out, size_t cap)
    {
        if (!out || cap == 0) return;
        if (val < 0)
        {
            std::snprintf(out, cap, "—");
            return;
        }
        char raw[32] = {};
        std::snprintf(raw, sizeof(raw), "%lld", static_cast<long long>(val));
        int len = static_cast<int>(std::strlen(raw));
        char tmp[48] = {};
        int p = 0;
        tmp[p++] = '$';
        for (int i = 0; i < len && p < 46; ++i)
        {
            if (i > 0 && ((len - i) % 3) == 0)
                tmp[p++] = '.';
            tmp[p++] = raw[i];
        }
        tmp[p] = '\0';
        std::snprintf(out, cap, "%s", tmp);
    }

    void RefreshMoneyBalancesFiber()
    {
        using MoneyGetFn = int64_t(__cdecl*)(int);
        HMODULE vhMod = GetModuleHandleW(L"ViceHook.dll");
        auto fnGet = vhMod ? reinterpret_cast<MoneyGetFn>(GetProcAddress(vhMod, "moneyGet")) : nullptr;
        if (!fnGet)
            return;
        g_CachedWalletMoney  = fnGet(VH_MONEY_WALLET);
        g_CachedBankMoney    = fnGet(VH_MONEY_CHECKING);
        g_CachedSavingsMoney = fnGet(VH_MONEY_SAVINGS);
    }

    void ExecutePendingMoneyOpFiber(int op)
    {
        int idx = std::clamp(g_MoneyAmountIdx, 0, 7);
        int64_t amount = kMoneyPresets[idx];

        using MoneyAddFn = BOOL(__cdecl*)(int, int64_t);
        using StoryCashFn = BOOL(__cdecl*)();
        HMODULE vhMod = GetModuleHandleW(L"ViceHook.dll");
        auto fnAdd  = vhMod ? reinterpret_cast<MoneyAddFn>(GetProcAddress(vhMod, "moneyAdd")) : nullptr;
        auto fnCheat = vhMod ? reinterpret_cast<StoryCashFn>(GetProcAddress(vhMod, "addStoryCash")) : nullptr;

        if (op == 1)
        {
            BOOL ok = fnAdd ? fnAdd(VH_MONEY_WALLET, amount) : FALSE;
            if (!ok && fnCheat)
            {
                ok = fnCheat();
                if (ok)
                {
                    WAIT(0);
                    RefreshMoneyBalancesFiber();
                    char wBuf[32] = {};
                    FormatMoneyTr(g_CachedWalletMoney, wBuf, sizeof(wBuf));
                    char msg[160] = {};
                    std::snprintf(msg, sizeof(msg), "[SadoMOD v2] CÜZDANA +$250.000 ÇEKİLDİ! (Nakit: %s)", wBuf);
                    ShowToast(msg, 0x2EE88AFFu, 3.6);
                    return;
                }
            }
            if (ok)
            {
                WAIT(0);
                RefreshMoneyBalancesFiber();
                char wBuf[32] = {};
                FormatMoneyTr(g_CachedWalletMoney, wBuf, sizeof(wBuf));
                char msg[160] = {};
                std::snprintf(msg, sizeof(msg), "[SadoMOD v2] CÜZDANA +%s ÇEKİLDİ! (Nakit: %s)", kMoneyPresetLabels[idx], wBuf);
                ShowToast(msg, 0x2EE88AFFu, 3.6);
            }
            else
            {
                ShowToast("[SadoMOD v2] CÜZDANA PARA ÇEKİLEMEDİ! (Cüzdan limitinde olabilir)", 0xFF5A5AFFu, 3.8);
            }
        }
        else if (op == 2)
        {
            BOOL ok = fnAdd ? fnAdd(VH_MONEY_CHECKING, amount) : FALSE;
            if (ok)
            {
                WAIT(0);
                RefreshMoneyBalancesFiber();
                char bBuf[32] = {};
                FormatMoneyTr(g_CachedBankMoney, bBuf, sizeof(bBuf));
                char msg[160] = {};
                std::snprintf(msg, sizeof(msg), "[SadoMOD v2] BUCKME BANKAYA +%s YATIRILDI! (Banka: %s)", kMoneyPresetLabels[idx], bBuf);
                ShowToast(msg, 0x38BDF8FFu, 3.6);
            }
            else
            {
                ShowToast("[SadoMOD v2] BANKAYA YATIRILAMADI! (BuckMe hesabı henüz açılmamış olabilir)", 0xFF5A5AFFu, 4.0);
            }
        }
    }

    bool IsOwnBodyguard(const Ped& p)
    {
        for (const auto& bg : g_Bodyguards)
            if (bg.ped == p) return true;
        return false;
    }

    int CountAliveBodyguards()
    {
        int n = 0;
        for (const auto& bg : g_Bodyguards)
            if (SafeExists(bg.ped) && !IsPedDeadOrDown(bg.ped))
                ++n;
        return n;
    }

    static constexpr int kGuardWeaponCount = 5;
    static constexpr uint32_t kGuardWeapons[kGuardWeaponCount] = {
        0x298D4E30u, // Duke 556 Assault Rifle
        0x9B877501u, // Vom Feuer VF5 SMG
        0xF238661Cu, // Fortune & Son Moreland 850 Shotgun
        0x5875B5DCu, // Klose K17 Pistol
        0xF2FB85F4u  // Goodwin LMG 6
    };
    static const char* const kGuardWepNames[kGuardWeaponCount] = {
        "Taarruz Tüfeği (Duke 556)",
        "Hafif Makineli (VF5)",
        "Pompalı Tüfek (Moreland 850)",
        "Tabanca (Klose K17)",
        "Makineli Tüfek (LMG 6)"
    };

    void EquipAndLoadBodyguardWeapon(const Ped& guard, uint32_t wepHash)
    {
        if (!SafeExists(guard) || IsPedDeadOrDown(guard) || wepHash == 0)
            return;

        uint32_t targetWep = wepHash;
        if (WEAPON::HAS_PED_GOT_WEAPON(guard, targetWep, 0, FALSE) == FALSE)
        {
            uint32_t best = WEAPON::GET_BEST_PED_WEAPON(guard, FALSE, FALSE);
            if (best != 0 && best != Joaat("WEAPON_UNARMED"))
                targetWep = best;
        }

        // 1. Mermi tipine bol yedek mermi yukle (mermisiz NPC silahi cekmez veya ates etmez!)
        uint32_t ammoType = WEAPON::GET_PED_AMMO_TYPE_FROM_WEAPON(guard, targetWep);
        if (ammoType == 0)
            ammoType = WEAPON::_GET_AMMO_RECOMMENDED_TYPE_FOR_WEAPON(targetWep);
        if (ammoType != 0)
            WEAPON::SET_PED_AMMO_BY_TYPE(guard, ammoType, 9999, 0);

        // 2. Silahi dogrudan eline zorla tak ve gorunur yap
        WEAPON::SET_CURRENT_PED_WEAPON(guard, targetWep, TRUE, 0, FALSE, FALSE, 0);
        WEAPON::SET_CURRENT_PED_WEAPON(guard, targetWep, TRUE, 0, FALSE, FALSE, 4);
        WEAPON::SET_PED_CURRENT_WEAPON_VISIBLE(guard, TRUE, TRUE, FALSE);
        WEAPON::_SET_PED_WEAPON_ATTACH_POINT_VISIBILITY(guard, 0, TRUE);

        // 3. Sarjoru tam doldur ve sinirsiz sarjor ac (SET_AMMO_IN_CLIP Build 1.0.2.1'de hash ile fault verdigi icin _REFILL kullanilir)
        WEAPON::_REFILL_AMMO_IN_CURRENT_PED_WEAPON(guard);
        WEAPON::SET_PED_INFINITE_AMMO_CLIP(guard, TRUE);
    }

    uint32_t GiveAndEquipBodyguardWeaponFiber(const Ped& guard, uint32_t desiredWep)
    {
        if (!SafeExists(guard) || IsPedDeadOrDown(guard))
            return desiredWep;

        if (WEAPON::HAS_PED_GOT_WEAPON(guard, desiredWep, 0, FALSE) == FALSE)
        {
            giveWeapon(guard, desiredWep);
            WAIT(100);
        }

        // Ilk denemede pedin mevcut slotu doluysa eski silahini biraktirip tekrar ver
        if (SafeExists(guard) && WEAPON::HAS_PED_GOT_WEAPON(guard, desiredWep, 0, FALSE) == FALSE)
        {
            uint32_t oldW = GetCurrentWeaponSafe(guard);
            if (oldW != 0 && oldW != Joaat("WEAPON_UNARMED") && oldW != desiredWep)
            {
                if (SafeNativeExists(kNidMakePedDropWeapon))
                    vh::invoke<Entity>(kNidMakePedDropWeapon, guard, FALSE, 0, FALSE, FALSE);
                WAIT(80);
            }
            giveWeapon(guard, desiredWep);
            WAIT(120);
        }

        // Hala alamadiysa oyunun LoadOut koleksiyonunu verip tekrar dene
        if (SafeExists(guard) && WEAPON::HAS_PED_GOT_WEAPON(guard, desiredWep, 0, FALSE) == FALSE)
        {
            WEAPON::_GIVE_WEAPON_COLLECTION_TO_PED(guard, Joaat("LoadOut"), Joaat("loadout"));
            WAIT(100);
            giveWeapon(guard, desiredWep);
            WAIT(100);
        }

        uint32_t finalWep = desiredWep;
        if (SafeExists(guard))
        {
            if (WEAPON::HAS_PED_GOT_WEAPON(guard, desiredWep, 0, FALSE) == FALSE)
            {
                uint32_t best = WEAPON::GET_BEST_PED_WEAPON(guard, FALSE, FALSE);
                if (best != 0 && best != Joaat("WEAPON_UNARMED"))
                    finalWep = best;
            }
            EquipAndLoadBodyguardWeapon(guard, finalWep);
            WAIT(60);
            if (SafeExists(guard))
                EquipAndLoadBodyguardWeapon(guard, finalWep);
        }
        return finalWep;
    }

    void RegisterGuardPriorityTarget(const Ped& target, const Ped& me, bool frontPriority)
    {
        if (!SafeExists(target) || target == me || IsOwnBodyguard(target) ||
            g_MandyEngine.IsCompanionPed(target) || g_MandyEngine.IsHiddenOriginalPed(target) ||
            IsPedDeadOrDown(target))
            return;
        if (ENTITY::IS_ENTITY_A_PED(target) == FALSE)
            return;

        for (auto it = g_GuardPriorityTargets.begin(); it != g_GuardPriorityTargets.end(); ++it)
        {
            if (*it == target)
            {
                if (frontPriority && it != g_GuardPriorityTargets.begin())
                {
                    Ped t = *it;
                    g_GuardPriorityTargets.erase(it);
                    g_GuardPriorityTargets.insert(g_GuardPriorityTargets.begin(), t);
                }
                return;
            }
        }
        if (frontPriority)
            g_GuardPriorityTargets.insert(g_GuardPriorityTargets.begin(), target);
        else
            g_GuardPriorityTargets.push_back(target);

        if (g_GuardPriorityTargets.size() > 16)
            g_GuardPriorityTargets.resize(16);
    }

    void DismissAllBodyguards(bool showToastMsg)
    {
        int removed = 0;
        for (auto& bg : g_Bodyguards)
        {
            if (SafeExists(bg.ped))
            {
                PED::REMOVE_PED_FROM_GROUP(bg.ped);
                alignas(16) Ped del = bg.ped;
                if (SafeNativeExists(0x066C9A3A33F10EBFull))
                    PED::DELETE_PED(reinterpret_cast<Any>(&del));
                else
                    ENTITY::SET_ENTITY_AS_NO_LONGER_NEEDED(reinterpret_cast<Any>(&del));
                ++removed;
            }
        }
        g_Bodyguards.clear();
        g_GuardPriorityTargets.clear();
        if (showToastMsg)
        {
            if (removed > 0)
                ShowToast("[SadoMOD v2] TÜM KORUMALAR GÖNDERİLDİ!", 0xFBBF24FFu);
            else
                ShowToast("[SadoMOD v2] AKTİF KORUMA YOK.", 0x94A3B8FFu);
        }
    }

    void ReequipAllBodyguardsFiber()
    {
        if (g_Bodyguards.empty())
            return;
        int wIdx = std::clamp(g_BodyguardWeaponIdx, 0, kGuardWeaponCount - 1);
        uint32_t wepHash = kGuardWeapons[wIdx];
        int updated = 0;
        for (auto& bg : g_Bodyguards)
        {
            if (!SafeExists(bg.ped) || IsPedDeadOrDown(bg.ped))
                continue;
            bg.wepHash = GiveAndEquipBodyguardWeaponFiber(bg.ped, wepHash);
            ++updated;
        }
        if (updated > 0)
        {
            char msg[160] = {};
            std::snprintf(msg, sizeof(msg), "[SadoMOD v2] KORUMA SİLAHI DEĞİŞTİRİLDİ: %s", kGuardWepNames[wIdx]);
            ShowToast(msg, 0xFBBF24FFu, 2.8);
        }
    }

    void ApplyMandyGodMode(const Ped& mandy, bool on)
    {
        if (!SafeExists(mandy))
            return;
        if (on)
        {
            ENTITY::SET_ENTITY_INVINCIBLE(mandy, TRUE);
            ENTITY::SET_ENTITY_CAN_BE_DAMAGED(mandy, FALSE);
            PED::SET_PED_CAN_RAGDOLL(mandy, FALSE);
            PED::SET_PED_CAN_RAGDOLL_FROM_PLAYER_IMPACT(mandy, FALSE);
            PED::SET_RAGDOLL_BLOCKING_FLAGS(mandy, kRagdollBlockAll);
            int maxHp = ENTITY::GET_ENTITY_MAX_HEALTH(mandy, FALSE);
            if (maxHp < 500) maxHp = 500;
            if (ENTITY::GET_ENTITY_HEALTH(mandy) < maxHp)
                ENTITY::SET_ENTITY_HEALTH(mandy, maxHp, Entity{}, FALSE, FALSE);
            g_MandyGodWasApplied = true;
        }
        else
        {
            ENTITY::SET_ENTITY_INVINCIBLE(mandy, FALSE);
            ENTITY::SET_ENTITY_CAN_BE_DAMAGED(mandy, TRUE);
            PED::SET_PED_CAN_RAGDOLL(mandy, TRUE);
            PED::SET_PED_CAN_RAGDOLL_FROM_PLAYER_IMPACT(mandy, TRUE);
            PED::CLEAR_RAGDOLL_BLOCKING_FLAGS(mandy, static_cast<Hash>(kRagdollBlockAll));
            g_MandyGodWasApplied = false;
        }
    }

    void EquipOrDisarmMandyFiber(bool showToastMsg)
    {
        if (!g_MandyEngine.IsCompanionAlive())
            return;
        Ped mandy = g_MandyEngine.companionPed;
        int mIdx = std::clamp(g_MandyWeaponIdx, 0, kGuardWeaponCount);
        if (mIdx == 0)
        {
            g_MandyEquippedWepHash = 0u;
            g_MandyCombatTarget = {};
            g_MandyEngine.companionInCombat = false;
            g_MandyWeaponReadyUntil = 0.0;
            WEAPON::SET_PED_INFINITE_AMMO_CLIP(mandy, FALSE);
            uint32_t unarmed = WEAPON::_GET_DEFAULT_UNARMED_WEAPON_HASH(mandy);
            if (unarmed != 0u)
                WEAPON::SET_CURRENT_PED_WEAPON(mandy, unarmed, TRUE, 0, FALSE, FALSE, 0);
            WEAPON::SET_PED_CURRENT_WEAPON_VISIBLE(mandy, FALSE, FALSE, FALSE);
            TASK::CLEAR_PED_TASKS(mandy, TRUE, FALSE);
            PED::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(mandy, FALSE);
            if (showToastMsg)
                ShowToast("[SadoMOD v2] MANDY SİLAHSIZ MODA GEÇTİ.", 0x94A3B8FFu, 2.6);
            return;
        }

        uint32_t desiredWep = kGuardWeapons[mIdx - 1];
        for (int fi = 0; fi < 4; ++fi)
        {
            if (PED::GET_PED_CONFIG_FLAG(mandy, sado_mandy::kFightBlockFlags[fi]) != FALSE)
                PED::SET_PED_CONFIG_FLAG(mandy, sado_mandy::kFightBlockFlags[fi], FALSE);
        }
        PED::SET_PED_COMBAT_ABILITY(mandy, 2);
        PED::SET_PED_ACCURACY(mandy, 90);
        PED::SET_PED_SHOOT_RATE(mandy, 100);
        PED::SET_PED_COMBAT_MOVEMENT(mandy, 2);
        PED::SET_PED_COMBAT_RANGE(mandy, 2);
        PED::SET_PED_TARGET_LOSS_RESPONSE(mandy, 1);
        PED::SET_PED_FLEE_ATTRIBUTES(mandy, 0, FALSE);
        PED::SET_PED_COMBAT_ATTRIBUTES(mandy, 46, TRUE);  // Her zaman savas
        PED::SET_PED_COMBAT_ATTRIBUTES(mandy, 5, TRUE);   // Silahli hedefe karsi savas
        PED::SET_PED_COMBAT_ATTRIBUTES(mandy, 0, TRUE);   // Siper alabilir
        PED::SET_PED_COMBAT_ATTRIBUTES(mandy, 2, TRUE);   // Aractan ates edebilir
        PED::SET_PED_COMBAT_ATTRIBUTES(mandy, 3, TRUE);   // Aractan inebilir
        PED::SET_PED_COMBAT_ATTRIBUTES(mandy, 17, FALSE); // Asla kacma
        PED::SET_PED_COMBAT_ATTRIBUTES(mandy, 58, TRUE);  // Catismadan asla kacma

        g_MandyEquippedWepHash = GiveAndEquipBodyguardWeaponFiber(mandy, desiredWep);
        g_MandyLastEquipTime = NowSeconds();
        g_MandyWeaponReadyUntil = g_MandyLastEquipTime + 6.0;
        if (showToastMsg)
        {
            char msg[160] = {};
            std::snprintf(msg, sizeof(msg), "[SadoMOD v2] MANDY SİLAHLANDIRILDI: %s", kGuardWepNames[mIdx - 1]);
            ShowToast(msg, 0xF472B6FFu, 2.8);
        }
    }

    bool IsCopOrLawPed(const Ped& p)
    {
        if (!SafeExists(p)) return false;
        static const uint32_t kLawGroups[] = {
            Joaat("COP"),
            Joaat("LAW"),
            Joaat("POLICE"),
            Joaat("VCPD"),
            Joaat("SWAT"),
            Joaat("NOOSE"),
            Joaat("FIB"),
            Joaat("ARMY"),
            Joaat("SECURITY_GUARD"),
            Joaat("PRISON_GUARD"),
            Joaat("COAST_GUARD")
        };
        uint32_t rg = PED::GET_PED_RELATIONSHIP_GROUP_HASH(p);
        uint32_t dg = PED::GET_PED_RELATIONSHIP_GROUP_DEFAULT_HASH(p);
        for (uint32_t lg : kLawGroups)
        {
            if (rg == lg || dg == lg)
                return true;
        }
        return false;
    }

    bool IsKnownHostileRelGroup(uint32_t grp)
    {
        if (grp == 0u) return false;
        for (uint32_t g : g_HostileRelGroups)
            if (g == grp) return true;
        return false;
    }

    bool IsProtectedAllyGroup(uint32_t grp, uint32_t myRel, uint32_t myDefRel, uint32_t allyRel)
    {
        if (grp == 0u || grp == myRel || grp == myDefRel || grp == allyRel)
            return true;
        if (grp == Joaat("PLAYER") || grp == Joaat("PLAYER_LUCIA") || grp == Joaat("PLAYER_JASON"))
            return true;
        return false;
    }

    void RememberHostileRelGroup(uint32_t grp, uint32_t myRel, uint32_t myDefRel, uint32_t allyRel)
    {
        if (IsProtectedAllyGroup(grp, myRel, myDefRel, allyRel))
            return;
        if (!IsKnownHostileRelGroup(grp))
        {
            if (g_HostileRelGroups.size() >= 16)
                g_HostileRelGroups.erase(g_HostileRelGroups.begin());
            g_HostileRelGroups.push_back(grp);
        }
    }

    uint32_t EnsureGuardAllyRelGroup(uint32_t myRel, uint32_t myDefRel = 0u)
    {
        if (g_GuardRelGroup == 0u && SafeNativeExists(0xD6A6DBC9C781CF9Aull))
        {
            alignas(16) uint64_t outCell = 0ull;
            BOOL ok = vh::invoke<BOOL>(0xD6A6DBC9C781CF9Aull, "RG_SADOMOD_ALLY", reinterpret_cast<Any>(&outCell));
            uint32_t h = static_cast<uint32_t>(outCell & 0xFFFFFFFFull);
            if (ok != FALSE && h != 0u)
            {
                g_GuardRelGroup = h;
                g_GuardRelGroupOwned = true;
            }
        }
        uint32_t allyRel = (g_GuardRelGroup != 0u) ? g_GuardRelGroup : myRel;
        if (allyRel != 0u)
        {
            PED::SET_RELATIONSHIP_BETWEEN_GROUPS(0, allyRel, allyRel);
            const uint32_t friendlyGroups[5] = {
                myRel, myDefRel, Joaat("PLAYER"), Joaat("PLAYER_LUCIA"), Joaat("PLAYER_JASON")
            };
            for (uint32_t fg : friendlyGroups)
            {
                if (fg != 0u && fg != allyRel)
                {
                    PED::SET_RELATIONSHIP_BETWEEN_GROUPS(0, allyRel, fg);
                    PED::SET_RELATIONSHIP_BETWEEN_GROUPS(0, fg, allyRel);
                }
            }
        }
        return allyRel;
    }

    void SyncAllyHostilityRelationships(uint32_t allyRel, uint32_t myRel, uint32_t myDefRel, bool policeCombatActive)
    {
        if (allyRel == 0u)
            return;
        static const uint32_t kLawGroups[] = {
            Joaat("COP"),
            Joaat("LAW"),
            Joaat("POLICE"),
            Joaat("VCPD"),
            Joaat("SWAT"),
            Joaat("NOOSE"),
            Joaat("FIB"),
            Joaat("ARMY"),
            Joaat("SECURITY_GUARD")
        };

        // 1. Tum kayitli dusman iliski gruplarina karsi HATE(5) veya baris halinde Neutral(2)
        int lawRel = policeCombatActive ? 5 : 2;
        if (allyRel != myRel)
        {
            for (uint32_t lg : kLawGroups)
            {
                if (IsProtectedAllyGroup(lg, myRel, myDefRel, allyRel))
                    continue;
                PED::SET_RELATIONSHIP_BETWEEN_GROUPS(lawRel, allyRel, lg);
                PED::SET_RELATIONSHIP_BETWEEN_GROUPS(lawRel, lg, allyRel);
            }
        }
        for (uint32_t hg : g_HostileRelGroups)
        {
            if (IsProtectedAllyGroup(hg, myRel, myDefRel, allyRel))
                continue;
            int rel = (!g_GuardPriorityTargets.empty() || policeCombatActive) ? 5 : 2;
            PED::SET_RELATIONSHIP_BETWEEN_GROUPS(rel, allyRel, hg);
            PED::SET_RELATIONSHIP_BETWEEN_GROUPS(rel, hg, allyRel);
        }
        // Oyuncu iliskisini her zaman Companion(0) kilitle!
        EnsureGuardAllyRelGroup(myRel, myDefRel);
    }

    void CollectAllNearbyPedsFast(const Ped& me, std::vector<Entity>& out)
    {
        out.clear();
        static bool s_WorldPoolBroken = false;
        if (!s_WorldPoolBroken)
        {
            Entity pool[256] = {};
            int n = worldGetAll(VH_WORLD_PEDS, pool, 256);
            if (n > 0)
            {
                int lim = std::min(n, 256);
                out.reserve(static_cast<size_t>(lim));
                for (int i = 0; i < lim; ++i)
                    if (pool[i].valid())
                        out.push_back(pool[i]);
                return;
            }
            s_WorldPoolBroken = true;
        }
        CollectNearbyFallback(me, out);
    }

    void ExtractTargetsFromEntity(const Entity& ent, const Ped& me, std::vector<Ped>& out)
    {
        if (!ent.valid() || !SafeExists(ent))
            return;
        if (ENTITY::IS_ENTITY_A_PED(ent) != FALSE)
        {
            if (ent != me && !IsOwnBodyguard(ent) && !g_MandyEngine.IsCompanionPed(ent) &&
                !g_MandyEngine.IsHiddenOriginalPed(ent) && !IsPedDeadOrDown(ent) &&
                PED::IS_PED_HUMAN(ent) != FALSE)
            {
                out.push_back(ent);
            }
        }
        else if (ENTITY::IS_ENTITY_A_VEHICLE(ent) != FALSE)
        {
            int maxP = VEHICLE::GET_VEHICLE_MAX_NUMBER_OF_PASSENGERS(ent);
            if (maxP < 0) maxP = 0;
            if (maxP > 6) maxP = 6;
            for (int s = -1; s < maxP; ++s)
            {
                Ped occ = VEHICLE::GET_PED_IN_VEHICLE_SEAT(ent, s);
                if (occ.valid() && SafeExists(occ) && occ != me && !IsOwnBodyguard(occ) &&
                    !g_MandyEngine.IsCompanionPed(occ) && !g_MandyEngine.IsHiddenOriginalPed(occ) &&
                    !IsPedDeadOrDown(occ) && PED::IS_PED_HUMAN(occ) != FALSE)
                {
                    out.push_back(occ);
                }
            }
        }
    }

    void FindAimedTargets(int playerIdx, const Ped& me, std::vector<Ped>& out, float minCos = 0.985f)
    {
        out.clear();
        alignas(16) Entity aimEnt{};
        if (SafeNativeExists(0xF47CF152597E83EEull) &&
            PLAYER::GET_ENTITY_PLAYER_IS_FREE_AIMING_AT(playerIdx, reinterpret_cast<Any>(&aimEnt)) != FALSE &&
            aimEnt.valid())
        {
            ExtractTargetsFromEntity(aimEnt, me, out);
        }
        alignas(16) Entity tgtEnt{};
        if (SafeNativeExists(0x6637598F5199C222ull) &&
            PLAYER::GET_PLAYER_TARGET_ENTITY(playerIdx, reinterpret_cast<Any>(&tgtEnt)) != FALSE &&
            tgtEnt.valid())
        {
            ExtractTargetsFromEntity(tgtEnt, me, out);
        }
        if (!out.empty())
            return;

        // Kamera nisangah konisi yedegi (serbest atis, polis araci icindekiler veya Polis Aranmasi kapaliyken %100 yakalar!)
        Vector3 camPos = CAM::GET_GAMEPLAY_CAM_COORD();
        Vector3 camRot = vh::invoke<Vector3>(0xA7D6A859FDAD2D4Aull, 2); // radyan
        float cp = std::cos(camRot.x), sp = std::sin(camRot.x);
        float cy = std::cos(camRot.z), sy = std::sin(camRot.z);
        float fx = -sy * cp;
        float fy =  cy * cp;
        float fz =  sp;

        std::vector<Entity> peds;
        CollectAllNearbyPedsFast(me, peds);
        Ped bestPed{};
        float bestScore = -1.0f;
        for (const Entity& p : peds)
        {
            if (!SafeExists(p) || p == me || IsOwnBodyguard(p) ||
                g_MandyEngine.IsCompanionPed(p) || g_MandyEngine.IsHiddenOriginalPed(p) ||
                IsPedDeadOrDown(p) || PED::IS_PED_HUMAN(p) == FALSE)
                continue;
            Vector3 pp = SafeCoords(p);
            float dx = pp.x - camPos.x;
            float dy = pp.y - camPos.y;
            float dz = (pp.z + 0.55f) - camPos.z;
            float dist = std::sqrt(dx * dx + dy * dy + dz * dz);
            if (dist < 1.2f || dist > 75.0f)
                continue;
            float invD = 1.0f / dist;
            float dot = (dx * fx + dy * fy + dz * fz) * invD;
            if (dot >= minCos)
            {
                float score = dot - dist * 0.00025f;
                if (score > bestScore)
                {
                    bestScore = score;
                    bestPed = p;
                }
            }
        }
        if (bestPed.valid())
        {
            out.push_back(bestPed);
            Vehicle v = PED::GET_VEHICLE_PED_IS_USING(bestPed, FALSE);
            if (v.valid() && ENTITY::DOES_ENTITY_EXIST(v) != FALSE)
                ExtractTargetsFromEntity(v, me, out);
        }
    }

    void CleanupMandyConvoyVehicle()
    {
        if (g_MandyConvoyVeh.valid() && SafeExists(g_MandyConvoyVeh))
        {
            ENTITY::SET_ENTITY_AS_MISSION_ENTITY(g_MandyConvoyVeh, TRUE, TRUE);
            Entity ref = g_MandyConvoyVeh;
            ENTITY::DELETE_ENTITY(reinterpret_cast<Any>(&ref));
        }
        g_MandyConvoyVeh = {};
        g_MandyConvoyLastOrder = 0.0;
    }

    void MaintainMandyConvoyFiber(const Ped& me, double now)
    {
        g_MandyEngine.companionConvoyMode = g_MandyConvoyMode;
        if (!g_MandyConvoyMode || !g_MandyEngine.IsCompanionAlive())
        {
            if (!g_MandyConvoyMode && g_MandyConvoyVeh.valid())
                CleanupMandyConvoyVehicle();
            return;
        }

        Ped mandy = g_MandyEngine.companionPed;
        Vehicle myVeh = PED::GET_VEHICLE_PED_IS_USING(me, FALSE);
        bool meInVeh = (myVeh.valid() && ENTITY::DOES_ENTITY_EXIST(myVeh) != FALSE &&
                        PED::IS_PED_IN_ANY_VEHICLE(me, FALSE, FALSE, FALSE) != FALSE);
        bool isGroundVeh = meInVeh &&
                           (ENTITY::IS_ENTITY_IN_WATER(myVeh) == FALSE) &&
                           (ENTITY::GET_ENTITY_HEIGHT_ABOVE_GROUND(myVeh, FALSE) <= 5.0f);

        if (isGroundVeh)
        {
            // Eger oyuncu kara aracindaysa Mandy kendi Invetero Coquette D10 spor arabasiyla konvoy olarak gelsin!
            static constexpr uint64_t kConvoyCarModel = 0x96f79e5e3405b7e9ULL; // Invetero Coquette D10
            Vector3 vp = SafeCoords(myVeh);
            float hdg = ENTITY::GET_ENTITY_HEADING(myVeh);
            float rad = hdg * 0.01745329252f;
            float fwdX = -std::sin(rad), fwdY = std::cos(rad);

            bool needSpawn = !g_MandyConvoyVeh.valid() || !SafeExists(g_MandyConvoyVeh) ||
                             (ENTITY::IS_ENTITY_DEAD(g_MandyConvoyVeh) != FALSE);
            if (!needSpawn && Dist3D(vp, SafeCoords(g_MandyConvoyVeh)) > 110.0f &&
                PED::IS_PED_IN_VEHICLE(mandy, g_MandyConvoyVeh, FALSE, FALSE, FALSE) == FALSE)
            {
                CleanupMandyConvoyVehicle();
                needSpawn = true;
            }

            if (needSpawn)
            {
                Vector3 sp{ vp.x - fwdX * 8.5f, vp.y - fwdY * 8.5f, vp.z + 0.4f, 0.0f };
                Vehicle cv{};
                if (spawnVehicle(kConvoyCarModel, sp, hdg, &cv) && SafeExists(cv))
                {
                    g_MandyConvoyVeh = cv;
                    ENTITY::SET_ENTITY_AS_MISSION_ENTITY(cv, TRUE, TRUE);
                    VEHICLE::SET_VEHICLE_ON_GROUND_PROPERLY(cv, TRUE, 0, FALSE);
                    VEHICLE::SET_VEHICLE_ENGINE_ON(cv, TRUE, TRUE, FALSE);
                    ENTITY::SET_ENTITY_INVINCIBLE(cv, g_MandyGodModeEnabled ? TRUE : FALSE);
                    TASK::CLEAR_PED_TASKS_IMMEDIATELY(mandy, FALSE, FALSE);
                    PED::SET_PED_INTO_VEHICLE(mandy, cv, -1);
                    g_MandyConvoyLastOrder = 0.0;
                }
            }

            if (SafeExists(g_MandyConvoyVeh))
            {
                ENTITY::SET_ENTITY_INVINCIBLE(g_MandyConvoyVeh, g_MandyGodModeEnabled ? TRUE : FALSE);
                bool inConvoyCar = (PED::IS_PED_IN_VEHICLE(mandy, g_MandyConvoyVeh, FALSE, FALSE, FALSE) != FALSE);
                if (!inConvoyCar)
                {
                    TASK::CLEAR_PED_TASKS_IMMEDIATELY(mandy, FALSE, FALSE);
                    PED::SET_PED_INTO_VEHICLE(mandy, g_MandyConvoyVeh, -1);
                    g_MandyConvoyLastOrder = 0.0;
                }

                float carDist = Dist3D(vp, SafeCoords(g_MandyConvoyVeh));
                if (carDist > 95.0f)
                {
                    Vector3 warpPos{ vp.x - fwdX * 12.0f, vp.y - fwdY * 12.0f, vp.z + 0.4f, 0.0f };
                    ENTITY::SET_ENTITY_COORDS_NO_OFFSET(g_MandyConvoyVeh, warpPos, FALSE, FALSE, FALSE, -1.0f);
                    ENTITY::SET_ENTITY_HEADING(g_MandyConvoyVeh, hdg);
                    VEHICLE::SET_VEHICLE_ON_GROUND_PROPERLY(g_MandyConvoyVeh, TRUE, 0, FALSE);
                    g_MandyConvoyLastOrder = 0.0;
                }

                if ((now - g_MandyConvoyLastOrder) >= 2.0)
                {
                    PED::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(mandy, TRUE);
                    TASK::TASK_VEHICLE_ESCORT(mandy, g_MandyConvoyVeh, myVeh, -1, 48.0f, 786603u, 9.0f);
                    if (g_MandyWeaponIdx > 0 && !g_GuardPriorityTargets.empty() &&
                        SafeExists(g_GuardPriorityTargets[0]) && g_GuardPriorityTargets[0] != me &&
                        PED::IS_PED_A_PLAYER(g_GuardPriorityTargets[0]) == FALSE)
                    {
                        PED::SET_PED_COMBAT_ATTRIBUTES(mandy, 2, TRUE);
                        TASK::TASK_VEHICLE_SHOOT_AT_PED(mandy, g_GuardPriorityTargets[0], 20.0f);
                    }
                    g_MandyConvoyLastOrder = now;
                }
            }
        }
        else if (!meInVeh)
        {
            // Oyuncu yaya -> Mandy konvoy aracindan inip yanina gelsin
            if (SafeExists(g_MandyConvoyVeh) &&
                PED::IS_PED_IN_VEHICLE(mandy, g_MandyConvoyVeh, FALSE, FALSE, FALSE) != FALSE &&
                (now - g_MandyConvoyLastOrder) >= 1.8)
            {
                TASK::TASK_LEAVE_VEHICLE(mandy, g_MandyConvoyVeh, 0, Entity{}, 0, 0);
                g_MandyConvoyLastOrder = now;
            }
        }
    }

    void MaintainBodyguardsTick(int playerIdx, const Ped& me, double now)
    {
        bool mandyAlive = g_MandyEngine.IsCompanionAlive();
        bool mandyArmed = mandyAlive && (g_MandyWeaponIdx > 0);
        if ((g_Bodyguards.empty() && !mandyAlive) || !SafeExists(me))
        {
            g_MandyEngine.companionInCombat = false;
            return;
        }

        uint32_t myRel = PED::GET_PED_RELATIONSHIP_GROUP_HASH(me);
        uint32_t myDefRel = PED::GET_PED_RELATIONSHIP_GROUP_DEFAULT_HASH(me);
        uint32_t allyRel = EnsureGuardAllyRelGroup(myRel, myDefRel);
        if (allyRel != 0u)
            ENTITY::SET_ENTITY_CAN_BE_DAMAGED_BY_RELATIONSHIP_GROUP(me, FALSE, allyRel);

        // HER KARE ANLIK DOST ATESI KALKANI: Mandy veya korumalar ASLA oyuncuya ates edemez / saldiramaz!
        auto cancelFriendlyAggro = [&](const Ped& ally) {
            if (!SafeExists(ally)) return;
            if (ENTITY::HAS_ENTITY_BEEN_DAMAGED_BY_ENTITY(ally, me, TRUE, TRUE) != FALSE)
                ENTITY::CLEAR_ENTITY_LAST_DAMAGE_ENTITY(ally);
            if (PED::IS_PED_IN_COMBAT(ally, me) != FALSE)
            {
                TASK::CLEAR_PED_TASKS_IMMEDIATELY(ally, FALSE, FALSE);
                ENTITY::CLEAR_ENTITY_LAST_DAMAGE_ENTITY(ally);
                PED::SET_PED_COMBAT_ATTRIBUTES(ally, 46, FALSE);
                PED::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(ally, TRUE);
                EnsureGuardAllyRelGroup(myRel, myDefRel);
                if (g_MandyEngine.IsCompanionPed(ally))
                {
                    g_MandyCalmUntil = now + 2.5;
                    g_MandyCombatTarget = {};
                }
            }
        };
        if (mandyAlive)
            cancelFriendlyAggro(g_MandyEngine.companionPed);
        for (const auto& bg : g_Bodyguards)
            cancelFriendlyAggro(bg.ped);
        g_MandyEngine.companionCalmBlock = (now < g_MandyCalmUntil);

        int actualWanted = SafeWantedLevel(playerIdx);
        if (actualWanted > 0)
            g_PoliceCombatUntil = std::max(g_PoliceCombatUntil, now + 15.0);

        // 1. HER KARE hafif hedef tespiti + dogrulanmis siper durumu takibi + Nisanla Hedef Goster (G)
        bool playerShooting = (PED::IS_PED_SHOOTING(me) != FALSE);
        bool playerAiming = (PLAYER::IS_PLAYER_FREE_AIMING(playerIdx) != FALSE);
        bool meInVehFast = (PED::IS_PED_IN_ANY_VEHICLE(me, FALSE, FALSE, FALSE) != FALSE);
        bool qCoverTap = g_CoverKeyTapped.exchange(false, std::memory_order_acq_rel);

        if (meInVehFast)
        {
            g_PlayerInCover = false;
            g_MandyPulledToCover = false;
        }
        else
        {
            bool coverSignal = (PED::IS_PED_GOING_INTO_COVER(me) != 0) ||
                               (PED::IS_PED_AIMING_FROM_COVER(me) != 0);
            if (coverSignal)
            {
                if (!g_PlayerInCover) g_MandyPulledToCover = false;
                g_PlayerInCover = true;
                g_PlayerCoverAnchor = SafeCoords(me);
                g_PlayerCoverLastSignal = now;
            }
            else if (qCoverTap && ENTITY::GET_ENTITY_SPEED(me) < 2.6f)
            {
                if (g_PlayerInCover && (now - g_PlayerCoverLastSignal) > 0.45)
                {
                    g_PlayerInCover = false;
                    g_MandyPulledToCover = false;
                }
                else
                {
                    g_PlayerInCover = true;
                    g_PlayerCoverAnchor = SafeCoords(me);
                    g_PlayerCoverLastSignal = now;
                    g_MandyPulledToCover = false;
                }
            }
            else if (g_PlayerInCover)
            {
                float moved = Dist3D(SafeCoords(me), g_PlayerCoverAnchor);
                if (moved > 2.3f || ENTITY::GET_ENTITY_SPEED(me) > 2.9f || PED::IS_PED_JUMPING(me) != FALSE)
                {
                    g_PlayerInCover = false;
                    g_MandyPulledToCover = false;
                }
            }
        }

        {
            auto registerAttackedPed = [&](const Ped& tgt, bool frontPrio) {
                if (!tgt.valid() || !SafeExists(tgt) || tgt == me ||
                    ENTITY::IS_ENTITY_A_PED(tgt) == FALSE || PED::IS_PED_A_PLAYER(tgt) != FALSE)
                    return;
                RegisterGuardPriorityTarget(tgt, me, frontPrio);
                uint32_t tRel = PED::GET_PED_RELATIONSHIP_GROUP_HASH(tgt);
                uint32_t tDef = PED::GET_PED_RELATIONSHIP_GROUP_DEFAULT_HASH(tgt);
                RememberHostileRelGroup(tRel, myRel, myDefRel, allyRel);
                RememberHostileRelGroup(tDef, myRel, myDefRel, allyRel);
                if (!IsProtectedAllyGroup(tRel, myRel, myDefRel, allyRel))
                {
                    PED::SET_RELATIONSHIP_BETWEEN_GROUPS(5, allyRel, tRel);
                    PED::SET_RELATIONSHIP_BETWEEN_GROUPS(5, tRel, allyRel);
                }
                if (!IsProtectedAllyGroup(tDef, myRel, myDefRel, allyRel))
                {
                    PED::SET_RELATIONSHIP_BETWEEN_GROUPS(5, allyRel, tDef);
                    PED::SET_RELATIONSHIP_BETWEEN_GROUPS(5, tDef, allyRel);
                }
                if (IsCopOrLawPed(tgt) || actualWanted > 0 || WEAPON::IS_PED_ARMED(tgt, 7) != FALSE)
                    g_PoliceCombatUntil = std::max(g_PoliceCombatUntil, now + 15.0);
            };

            // A) Oyuncu ates ediyorsa -> Polis Aranmasi acik/kapali fark etmeksizin nisan aldigi NPC/polis/aractakileri ANINDA kilitle!
            if (playerShooting)
            {
                std::vector<Ped> shotTargets;
                FindAimedTargets(playerIdx, me, shotTargets, 0.982f);
                for (size_t ti = 0; ti < shotTargets.size(); ++ti)
                    registerAttackedPed(shotTargets[ti], ti == 0);
            }

            // B) Nisanla Hedef Goster (G): nisan alirken G'ye basinca hedefi aninda Mandy & korumalara ver (her zaman aktif)!
            bool gMarkPressed = ConsumeKeyJustPressed('G');
            if (!g_MenuOpen && playerAiming && gMarkPressed)
            {
                std::vector<Ped> markTargets;
                FindAimedTargets(playerIdx, me, markTargets, 0.980f);
                if (!markTargets.empty())
                {
                    for (size_t ti = 0; ti < markTargets.size(); ++ti)
                        registerAttackedPed(markTargets[ti], ti == 0);
                    g_MandyLastOrderTime = 0.0;
                    PlayMenuSfx(sado_sfx::SFX_ON);
                    ShowToast("[SadoMOD v2] HEDEF İŞARETLENDİ — MANDY VE KORUMALAR SALDIRIYOR!", 0xFF4D6DFFu, 2.2);
                }
                else
                {
                    PlayMenuSfx(sado_sfx::SFX_OFF);
                    ShowToast("[SadoMOD v2] Nişangah üzerinde hedef bulunamadı.", 0xFBBF24FFu, 1.8);
                }
            }

            Ped meleeTgt = PED::GET_MELEE_TARGET_FOR_PED(me);
            if (meleeTgt.valid())
                registerAttackedPed(meleeTgt, true);
        }

        // 2. Her 0.25 saniyede bir yakin cevre taramasi + silah kilidi + saldiri/arac/takip komutlari
        if ((now - g_LastBodyguardMaintTime) < 0.25)
            return;
        g_LastBodyguardMaintTime = now;

        Vector3 myPos = SafeCoords(me);
        Entity grp = PED::GET_PED_GROUP_INDEX(me);
        Vehicle myVeh = PED::GET_VEHICLE_PED_IS_USING(me, FALSE);
        bool meInVeh = (myVeh.valid() && ENTITY::DOES_ENTITY_EXIST(myVeh) != FALSE &&
                        PED::IS_PED_IN_ANY_VEHICLE(me, FALSE, FALSE, FALSE) != FALSE);

        // Olu korumalari temizle
        for (auto it = g_Bodyguards.begin(); it != g_Bodyguards.end(); )
        {
            if (!SafeExists(it->ped) || IsPedDeadOrDown(it->ped))
                it = g_Bodyguards.erase(it);
            else
                ++it;
        }
        mandyAlive = g_MandyEngine.IsCompanionAlive();
        mandyArmed = mandyAlive && (g_MandyWeaponIdx > 0);
        if (g_Bodyguards.empty() && !mandyAlive)
        {
            g_GuardPriorityTargets.clear();
            g_MandyEngine.companionInCombat = false;
            return;
        }

        // Olu veya cok uzak (85m+) hedefleri temizle
        for (auto it = g_GuardPriorityTargets.begin(); it != g_GuardPriorityTargets.end(); )
        {
            if (!SafeExists(*it) || IsPedDeadOrDown(*it) || Dist3D(myPos, SafeCoords(*it)) > 85.0f)
                it = g_GuardPriorityTargets.erase(it);
            else
                ++it;
        }

        // Yakin NPC'leri tara: worldGetAll ile 256 ped havuzundan tam tarama (Polis Aranmasi acik/kapali fark etmez!)
        std::vector<Entity> nearby;
        CollectAllNearbyPedsFast(me, nearby);
        bool policeCombatActive = (actualWanted > 0) || (now < g_PoliceCombatUntil);

        // Ilk gecis: tek atista olen veya yaralanan polislerin gercek iliski grubunu yakala
        for (const Entity& ent : nearby)
        {
            if (!SafeExists(ent) || ent == me || IsOwnBodyguard(ent) ||
                g_MandyEngine.IsCompanionPed(ent) || g_MandyEngine.IsHiddenOriginalPed(ent))
                continue;
            if (ENTITY::IS_ENTITY_A_PED(ent) == FALSE || PED::IS_PED_HUMAN(ent) == FALSE)
                continue;
            if (ENTITY::HAS_ENTITY_BEEN_DAMAGED_BY_ENTITY(ent, me, TRUE, TRUE) != FALSE)
            {
                bool isLaw = IsCopOrLawPed(ent);
                uint32_t entRel = PED::GET_PED_RELATIONSHIP_GROUP_HASH(ent);
                uint32_t entDef = PED::GET_PED_RELATIONSHIP_GROUP_DEFAULT_HASH(ent);
                RememberHostileRelGroup(entRel, myRel, myDefRel, allyRel);
                RememberHostileRelGroup(entDef, myRel, myDefRel, allyRel);
                if (isLaw || actualWanted > 0 || WEAPON::IS_PED_ARMED(ent, 7) != FALSE)
                {
                    policeCombatActive = true;
                    g_PoliceCombatUntil = std::max(g_PoliceCombatUntil, now + 15.0);
                }
            }
        }

        for (const Entity& ent : nearby)
        {
            if (!SafeExists(ent) || ent == me || IsOwnBodyguard(ent) ||
                g_MandyEngine.IsCompanionPed(ent) || g_MandyEngine.IsHiddenOriginalPed(ent) ||
                IsPedDeadOrDown(ent))
                continue;
            if (ENTITY::IS_ENTITY_A_PED(ent) == FALSE || PED::IS_PED_HUMAN(ent) == FALSE)
                continue;

            float entDist = Dist3D(myPos, SafeCoords(ent));
            if (entDist > 80.0f)
                continue;

            bool isLaw = IsCopOrLawPed(ent);
            uint32_t entRel = PED::GET_PED_RELATIONSHIP_GROUP_HASH(ent);
            uint32_t entDef = PED::GET_PED_RELATIONSHIP_GROUP_DEFAULT_HASH(ent);
            bool inHostileGrp = IsKnownHostileRelGroup(entRel) || IsKnownHostileRelGroup(entDef);
            bool damagedByMe = (ENTITY::HAS_ENTITY_BEEN_DAMAGED_BY_ENTITY(ent, me, TRUE, TRUE) != FALSE);
            bool entShooting = (PED::IS_PED_SHOOTING(ent) != FALSE);
            bool entInCombatMe = (PED::IS_PED_IN_COMBAT(ent, me) != FALSE);
            bool entInAnyCombat = entInCombatMe || (PED::IS_PED_IN_COMBAT(ent, Entity{}) != FALSE);
            bool attackingMe = entInCombatMe ||
                               (ENTITY::HAS_ENTITY_BEEN_DAMAGED_BY_ENTITY(me, ent, TRUE, TRUE) != FALSE);
            bool attackingAlly = false;
            for (const auto& bg : g_Bodyguards)
            {
                if (PED::IS_PED_IN_COMBAT(ent, bg.ped) != FALSE ||
                    ENTITY::HAS_ENTITY_BEEN_DAMAGED_BY_ENTITY(bg.ped, ent, TRUE, TRUE) != FALSE)
                {
                    attackingAlly = true;
                    break;
                }
            }
            if (!attackingAlly && mandyAlive)
            {
                Ped mp = g_MandyEngine.companionPed;
                if (PED::IS_PED_IN_COMBAT(ent, mp) != FALSE ||
                    ENTITY::HAS_ENTITY_BEEN_DAMAGED_BY_ENTITY(mp, ent, TRUE, TRUE) != FALSE)
                    attackingAlly = true;
            }

            // Canli NPC Telefon, Bosta Senaryo ve Kadin Sohbet Kisiligi Ogrenici (calisan GET_PED_NEARBY_PEDS ile!)
            if (mandyAlive)
            {
                if (g_MandyEngine.learnedPersCount < 8 && PED::IS_PED_MALE(ent) == FALSE)
                {
                    uint32_t pers = PED::_GET_PED_INTERACTION_PERSONALITY(ent);
                    if (pers != 0u)
                        g_MandyEngine.RememberInteractionPersonality(pers);
                }
                if (g_MandyEngine.learnedPhoneScenarioHash == 0u &&
                    PED::IS_PED_RUNNING_MOBILE_PHONE_TASK(ent, FALSE) != FALSE)
                {
                    uint32_t ph = static_cast<uint32_t>(TASK::_GET_SCENARIO_POINT_TYPE_PED_IS_USING(ent));
                    if (ph != 0u && ph != 0x6C8555B7u)
                    {
                        g_MandyEngine.learnedPhoneScenarioHash = ph;
                        g_MandyEngine.learnedHashesDirty = true;
                    }
                }
                else if (PED::IS_PED_IN_ANY_VEHICLE(ent, FALSE, FALSE, FALSE) == FALSE &&
                         PED::IS_PED_USING_ANY_SCENARIO(ent, FALSE) != FALSE &&
                         ENTITY::GET_ENTITY_SPEED(ent) < 0.25f)
                {
                    uint32_t ih = static_cast<uint32_t>(TASK::_GET_SCENARIO_POINT_TYPE_PED_IS_USING(ent));
                    if (ih != 0u && ih != 0x6C8555B7u)
                        g_MandyEngine.RememberIdleScenarioHash(ih);
                }
                if (g_MandyEngine.learnedHashesDirty)
                {
                    g_MandyEngine.learnedHashesDirty = false;
                    SaveSettings();
                }
            }

            // Polis / guvenlik / silahli dusman agresif tespiti (ESP kapaliyken bile calisir!)
            bool relHostileToMe = (PED::GET_RELATIONSHIP_BETWEEN_PEDS(ent, me) >= 4u);
            bool copShootingOrHostile = isLaw && (entShooting || entInAnyCombat || attackingMe || attackingAlly || damagedByMe || relHostileToMe);
            if (copShootingOrHostile || (damagedByMe && (isLaw || actualWanted > 0)))
            {
                policeCombatActive = true;
                g_PoliceCombatUntil = std::max(g_PoliceCombatUntil, now + 15.0);
                RememberHostileRelGroup(entRel, myRel, myDefRel, allyRel);
                RememberHostileRelGroup(entDef, myRel, myDefRel, allyRel);
            }

            bool wantedHostile = (actualWanted > 0) &&
                (isLaw || inHostileGrp || relHostileToMe ||
                 ((entShooting || entInAnyCombat) && WEAPON::IS_PED_ARMED(ent, 7) != FALSE));
            bool policeCrossfire = policeCombatActive && (isLaw || inHostileGrp);

            if (damagedByMe)
            {
                RememberHostileRelGroup(entRel, myRel, myDefRel, allyRel);
                RememberHostileRelGroup(entDef, myRel, myDefRel, allyRel);
                RegisterGuardPriorityTarget(ent, me, true);
            }
            else if (attackingMe || attackingAlly || wantedHostile || policeCrossfire)
            {
                RememberHostileRelGroup(entRel, myRel, myDefRel, allyRel);
                RememberHostileRelGroup(entDef, myRel, myDefRel, allyRel);
                RegisterGuardPriorityTarget(ent, me, false);
            }
        }

        // ESP dusman listesinde canli dusman varsa onlari da destek hedefi olarak ekle
        for (const auto& ce : g_CachedEnemies)
        {
            if (SafeExists(ce.handle) && !IsPedDeadOrDown(ce.handle))
            {
                RememberHostileRelGroup(PED::GET_PED_RELATIONSHIP_GROUP_HASH(ce.handle), myRel, myDefRel, allyRel);
                RegisterGuardPriorityTarget(ce.handle, me, false);
            }
        }

        // Ilk hedef (oyuncunun dogrudan vurdugu) sabit kalsin, gerisini en yakindan uzaga sirala
        if (g_GuardPriorityTargets.size() > 2)
        {
            std::sort(g_GuardPriorityTargets.begin() + 1, g_GuardPriorityTargets.end(),
                [&](const Ped& a, const Ped& b) {
                    return Dist3D(myPos, SafeCoords(a)) < Dist3D(myPos, SafeCoords(b));
                });
        }

        if (g_GuardPriorityTargets.empty() && !policeCombatActive)
        {
            SyncAllyHostilityRelationships(allyRel, myRel, myDefRel, false);
            g_HostileRelGroups.clear();
        }
        else
        {
            SyncAllyHostilityRelationships(allyRel, myRel, myDefRel, policeCombatActive);
        }

        // Aracta koltuk cakismasini onle: Mandy varsa koltuk 0'i ona ayir
        uint32_t reservedSeats = 0u;
        if (meInVeh && g_MandyEngine.IsCompanionAlive())
        {
            int mSeat = sado_mandy::GetSeatOfPed(g_MandyEngine.companionPed, myVeh);
            if (mSeat >= 0 && mSeat < 12) reservedSeats |= (1u << mSeat);
            else if (VEHICLE::IS_VEHICLE_SEAT_FREE(myVeh, 0) != FALSE) reservedSeats |= 1u; // koltuk 0 Mandy icin
        }

        // 3. Her koruma icin silah kontrolu + aktif catisma + araca binme/inme + yakin takip
        for (size_t i = 0; i < g_Bodyguards.size(); ++i)
        {
            auto& bg = g_Bodyguards[i];
            if (allyRel != 0u)
            {
                PED::SET_PED_RELATIONSHIP_GROUP_HASH(bg.ped, allyRel);
                PED::SET_PED_RELATIONSHIP_GROUP_DEFAULT_HASH(bg.ped, allyRel);
                ENTITY::SET_ENTITY_CAN_BE_DAMAGED_BY_RELATIONSHIP_GROUP(bg.ped, FALSE, allyRel);
            }
            if (myRel != 0u)
                ENTITY::SET_ENTITY_CAN_BE_DAMAGED_BY_RELATIONSHIP_GROUP(bg.ped, FALSE, myRel);
            if (grp.valid())
            {
                if (PED::IS_PED_GROUP_MEMBER(bg.ped, grp, FALSE) == FALSE)
                    PED::SET_PED_AS_GROUP_MEMBER(bg.ped, grp);
                PED::SET_PED_CAN_TELEPORT_TO_GROUP_LEADER(bg.ped, grp, TRUE);
            }

            // Silahi her zaman elinde ve dolu tut (NPC'lerin silahi kilifa sokmasini engeller)
            uint32_t curWep = GetCurrentWeaponSafe(bg.ped);
            bool holstered = (WEAPON::_IS_PED_CURRENT_WEAPON_HOLSTERED(bg.ped) != FALSE);
            if ((curWep != bg.wepHash || holstered) && (now - bg.lastEquipTime) >= 0.75)
            {
                bg.lastEquipTime = now;
                EquipAndLoadBodyguardWeapon(bg.ped, bg.wepHash);
            }
            WEAPON::SET_PED_INFINITE_AMMO_CLIP(bg.ped, TRUE);

            // Aktif hedef kontrolu
            if (bg.target.valid() && (!SafeExists(bg.target) || IsPedDeadOrDown(bg.target) ||
                Dist3D(myPos, SafeCoords(bg.target)) > 85.0f))
            {
                bg.target = {};
            }

            Vehicle guardVeh = PED::GET_VEHICLE_PED_IS_USING(bg.ped, FALSE);
            bool guardInVeh = (guardVeh.valid() && ENTITY::DOES_ENTITY_EXIST(guardVeh) != FALSE &&
                               PED::IS_PED_IN_ANY_VEHICLE(bg.ped, FALSE, FALSE, FALSE) != FALSE);

            // A) Oyuncu aractaysa -> koruma da araca binsin! (aractayken de dusmana/polise ates edebilir)
            if (meInVeh)
            {
                bool inSameVeh = (PED::IS_PED_IN_VEHICLE(bg.ped, myVeh, FALSE, FALSE, FALSE) != FALSE);
                if (inSameVeh)
                {
                    int gSeat = sado_mandy::GetSeatOfPed(bg.ped, myVeh);
                    if (gSeat >= 0 && gSeat < 12) reservedSeats |= (1u << gSeat);
                    bg.vehWaitStart = 0.0;
                    bg.lastTargetVeh = myVeh;
                    // Aractayken de aktif hedefe ates etsin (drive-by)
                    if (!g_GuardPriorityTargets.empty())
                    {
                        Ped chosen = g_GuardPriorityTargets[i % g_GuardPriorityTargets.size()];
                        if (SafeExists(chosen) && !IsPedDeadOrDown(chosen) && (bg.target != chosen || (now - bg.lastOrderTime) >= 1.5))
                        {
                            PED::SET_PED_COMBAT_ATTRIBUTES(bg.ped, 2, TRUE);
                            PED::SET_PED_COMBAT_ATTRIBUTES(bg.ped, 46, TRUE);
                            TASK::TASK_COMBAT_PED(bg.ped, chosen, 0, 16, 0, 0);
                            PED::REGISTER_HATED_TARGETS_AROUND_PED(bg.ped, 75.0f, TRUE);
                            bg.target = chosen;
                            bg.lastOrderTime = now;
                        }
                    }
                }
                else
                {
                    int freeSeat = sado_mandy::FindFreePassengerSeat(myVeh, reservedSeats);
                    if (freeSeat < 0) freeSeat = sado_mandy::FindFreePassengerSeat(myVeh, 0u);
                    if (freeSeat >= 0)
                    {
                        if (freeSeat < 12) reservedSeats |= (1u << freeSeat);
                        if (bg.lastTargetVeh != myVeh)
                        {
                            bg.lastTargetVeh = myVeh;
                            bg.vehWaitStart = now;
                            bg.lastVehOrderTime = 0.0;
                        }
                        else if (bg.vehWaitStart <= 0.0)
                        {
                            bg.vehWaitStart = now;
                        }

                        Vector3 vp = SafeCoords(myVeh);
                        Vector3 gp = SafeCoords(bg.ped);
                        float dist = Dist3D(vp, gp);
                        float vehSpeed = ENTITY::GET_ENTITY_SPEED(myVeh);

                        bool shouldWarp = (dist > 28.0f) || (vehSpeed > 6.5f && dist > 7.0f) || ((now - bg.vehWaitStart) >= 9.0);
                        if (shouldWarp)
                        {
                            TASK::CLEAR_PED_TASKS_IMMEDIATELY(bg.ped, FALSE, FALSE);
                            PED::SET_PED_INTO_VEHICLE(bg.ped, myVeh, freeSeat);
                            bg.vehWaitStart = 0.0;
                            bg.lastVehOrderTime = now;
                        }
                        else if ((now - bg.lastVehOrderTime) >= 3.0)
                        {
                            PED::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(bg.ped, FALSE);
                            if (guardInVeh && guardVeh != myVeh)
                                TASK::TASK_LEAVE_VEHICLE(bg.ped, guardVeh, 0, Entity{}, 0, 0);
                            else
                                TASK::TASK_ENTER_VEHICLE(bg.ped, myVeh, 10000, freeSeat, 2.2f, 1);
                            bg.lastVehOrderTime = now;
                        }
                    }
                }
                continue;
            }

            // B) Oyuncu yaya iken koruma hala aractaysa -> koruma da aractan insin!
            bg.lastTargetVeh = Vehicle{};
            bg.vehWaitStart = 0.0;
            if (guardInVeh)
            {
                if ((now - bg.lastVehOrderTime) >= 2.0)
                {
                    TASK::TASK_LEAVE_VEHICLE(bg.ped, guardVeh, 0, Entity{}, 0, 0);
                    bg.lastVehOrderTime = now;
                }
                continue;
            }

            // C) Yaya catisma veya yakin takip
            if (!g_GuardPriorityTargets.empty())
            {
                Ped chosen = g_GuardPriorityTargets[0];
                if (g_GuardPriorityTargets.size() > 1 && i > 0)
                {
                    size_t altIdx = i % g_GuardPriorityTargets.size();
                    if (SafeExists(g_GuardPriorityTargets[altIdx]) && !IsPedDeadOrDown(g_GuardPriorityTargets[altIdx]))
                        chosen = g_GuardPriorityTargets[altIdx];
                }

                bool alreadyFightingTarget = (bg.target == chosen) && (PED::IS_PED_IN_COMBAT(bg.ped, chosen) != FALSE);
                if (!alreadyFightingTarget && (bg.target != chosen || (now - bg.lastOrderTime) >= 1.0))
                {
                    PED::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(bg.ped, TRUE);
                    PED::SET_PED_FLEE_ATTRIBUTES(bg.ped, 0, FALSE);
                    PED::SET_PED_COMBAT_ATTRIBUTES(bg.ped, 0, TRUE);
                    PED::SET_PED_COMBAT_ATTRIBUTES(bg.ped, 46, TRUE);
                    PED::SET_PED_COMBAT_ATTRIBUTES(bg.ped, 5, TRUE);
                    PED::SET_PED_COMBAT_ATTRIBUTES(bg.ped, 17, FALSE);
                    PED::SET_PED_COMBAT_ATTRIBUTES(bg.ped, 58, TRUE);
                    PED::SET_PED_COMBAT_MOVEMENT(bg.ped, g_PlayerInCover ? 1 : 2);
                    EquipAndLoadBodyguardWeapon(bg.ped, bg.wepHash);
                    if (bg.target != chosen)
                        TASK::CLEAR_PED_TASKS(bg.ped, TRUE, FALSE);
                    TASK::TASK_COMBAT_PED(bg.ped, chosen, 0, 16, 0, 0);
                    PED::REGISTER_HATED_TARGETS_AROUND_PED(bg.ped, 75.0f, TRUE);
                    bg.target = chosen;
                    bg.lastOrderTime = now;
                }
            }
            else
            {
                PED::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(bg.ped, TRUE);
                float dist = Dist3D(myPos, SafeCoords(bg.ped));
                if (dist > 48.0f)
                {
                    float hdg = ENTITY::GET_ENTITY_HEADING(me);
                    float rad = hdg * 0.01745329252f;
                    float sideSign = (i == 0) ? 1.0f : (i == 1 ? -1.0f : 0.0f);
                    Vector3 tpPos{
                        myPos.x + std::sin(rad) * 2.4f + std::cos(rad) * (1.8f * sideSign),
                        myPos.y - std::cos(rad) * 2.4f + std::sin(rad) * (1.8f * sideSign),
                        myPos.z + 0.15f,
                        0.0f
                    };
                    ENTITY::SET_ENTITY_COORDS_NO_OFFSET(bg.ped, tpPos, FALSE, FALSE, FALSE, -1.0f);
                    bg.lastFollowTime = 0.0;
                }
                else if (dist > 6.5f && (now - bg.lastFollowTime) >= 1.8)
                {
                    float sideOff = (i == 0) ? 1.8f : (i == 1 ? -1.8f : 0.0f);
                    float backOff = (i == 2) ? -2.8f : -1.8f;
                    TASK::TASK_FOLLOW_TO_OFFSET_OF_ENTITY(
                        bg.ped, me, Vector3{ sideOff, backOff, 0.0f, 0.0f },
                        2.5f, -1, 2.0f, TRUE, TRUE, FALSE, FALSE, FALSE);
                    bg.lastFollowTime = now;
                }
            }
        }

        // 4. Mandy (cs_mandy) koruma/catisma destegi (oyuncu hasar korumasi + polis catismasi + aractan ates + yakindovus!)
        if (mandyAlive)
        {
            Ped mandy = g_MandyEngine.companionPed;
            if (g_MandyRelCachedPed != mandy)
            {
                g_MandyRelCachedPed = mandy;
                g_MandyNaturalRelGroup = PED::GET_PED_RELATIONSHIP_GROUP_HASH(mandy);
            }

            // Mandy her zaman senin muttefikin ve grubunun uyesi kalsin — oyuncunun ona saldirmasi/hasar vermesi imkansiz!
            if (allyRel != 0u)
            {
                PED::SET_PED_RELATIONSHIP_GROUP_HASH(mandy, allyRel);
                PED::SET_PED_RELATIONSHIP_GROUP_DEFAULT_HASH(mandy, allyRel);
                ENTITY::SET_ENTITY_CAN_BE_DAMAGED_BY_RELATIONSHIP_GROUP(mandy, FALSE, allyRel);
            }
            if (myRel != 0u)
                ENTITY::SET_ENTITY_CAN_BE_DAMAGED_BY_RELATIONSHIP_GROUP(mandy, FALSE, myRel);
            bool mandyUsingOwnScenario = !g_MandyEngine.companionInCombat &&
                (g_MandyEngine.autoMood == sado_mandy::Engine::MOOD_SIT_BENCH ||
                 g_MandyEngine.autoMood == sado_mandy::Engine::MOOD_IDLE_PHONE ||
                 g_MandyEngine.autoMood == sado_mandy::Engine::MOOD_IDLE_HANGOUT);
            if (grp.valid())
            {
                if (mandyUsingOwnScenario)
                {
                    // Koltukta otururken veya telefon senaryosundayken RAGE grup formasyon AI'si senaryoyu iptal etmesin!
                    if (PED::IS_PED_IN_GROUP(mandy, TRUE) != FALSE)
                        PED::REMOVE_PED_FROM_GROUP(mandy);
                }
                else
                {
                    if (PED::IS_PED_GROUP_MEMBER(mandy, grp, FALSE) == FALSE)
                        PED::SET_PED_AS_GROUP_MEMBER(mandy, grp);
                    PED::SET_PED_CAN_TELEPORT_TO_GROUP_LEADER(mandy, grp, TRUE);
                }
            }
            if (g_MandyGodModeEnabled)
                ApplyMandyGodMode(mandy, true);
            else if (g_MandyGodWasApplied)
                ApplyMandyGodMode(mandy, false);

            bool playerInWater = (PED::IS_PED_SWIMMING(me) != FALSE) ||
                                 (ENTITY::IS_ENTITY_IN_WATER(me) != FALSE && ENTITY::GET_ENTITY_SUBMERGED_LEVEL(me) > 0.35f);
            bool playerHasGunOut = (WEAPON::IS_PED_ARMED(me, 4) != FALSE);

            if (g_MandyCombatTarget.valid() && (!SafeExists(g_MandyCombatTarget) || IsPedDeadOrDown(g_MandyCombatTarget) ||
                Dist3D(myPos, SafeCoords(g_MandyCombatTarget)) > 85.0f))
            {
                g_MandyCombatTarget = {};
            }

            bool mandyInMyVeh = meInVeh && (PED::IS_PED_IN_VEHICLE(mandy, myVeh, FALSE, FALSE, FALSE) != FALSE);
            // Silahliyken 85m icindeki tum hedeflere (aractan dahil), silahsızken yakin hedeflere (30m) saldirsin! (ASLA oyuncuya degil!)
            Ped chosen{};
            if (!g_GuardPriorityTargets.empty() && (!meInVeh || (mandyInMyVeh && mandyArmed)))
            {
                Ped cand = g_GuardPriorityTargets[0];
                if (SafeExists(cand) && cand != me && PED::IS_PED_A_PLAYER(cand) == FALSE && !IsPedDeadOrDown(cand))
                {
                    float maxDist = mandyArmed ? 85.0f : 30.0f;
                    if (Dist3D(myPos, SafeCoords(cand)) <= maxDist)
                        chosen = cand;
                }
            }

            // Akilli Silah Cek / Kilifa Koy: tehdit, nisan, siper veya senin elinde silah varken silahini ceker;
            // bariscil yuruyus / yuzme / sohbette dogal olarak silahini indirir!
            uint32_t wantWep = 0u;
            if (mandyArmed)
            {
                wantWep = (g_MandyEquippedWepHash != 0u) ? g_MandyEquippedWepHash : kGuardWeapons[std::clamp(g_MandyWeaponIdx - 1, 0, kGuardWeaponCount - 1)];
                bool needWeaponDrawn = !playerInWater &&
                    (chosen.valid() || playerAiming || playerShooting || playerHasGunOut ||
                     actualWanted > 0 || policeCombatActive || g_PlayerInCover);
                if (needWeaponDrawn)
                    g_MandyWeaponReadyUntil = now + 4.5;

                if (now <= g_MandyWeaponReadyUntil && !playerInWater)
                {
                    uint32_t curWep = GetCurrentWeaponSafe(mandy);
                    bool holstered = (WEAPON::_IS_PED_CURRENT_WEAPON_HOLSTERED(mandy) != FALSE);
                    if ((curWep != wantWep || holstered) && (now - g_MandyLastEquipTime) >= 0.85)
                    {
                        g_MandyLastEquipTime = now;
                        EquipAndLoadBodyguardWeapon(mandy, wantWep);
                    }
                    WEAPON::SET_PED_INFINITE_AMMO_CLIP(mandy, TRUE);
                }
                else if ((now - g_MandyLastEquipTime) >= 1.2)
                {
                    uint32_t unarmed = WEAPON::_GET_DEFAULT_UNARMED_WEAPON_HASH(mandy);
                    uint32_t curWep = GetCurrentWeaponSafe(mandy);
                    if (unarmed != 0u && curWep != unarmed)
                    {
                        WEAPON::SET_CURRENT_PED_WEAPON(mandy, unarmed, TRUE, 0, FALSE, FALSE, 0);
                        g_MandyLastEquipTime = now;
                    }
                }
            }

            // Oyuncu siperdeyken Mandy'in savunma/siper alanini yanina kilitle ("ben siper aliyorsam o da yanima gelip alacak")
            float mandyDistToMe = Dist3D(myPos, SafeCoords(mandy));
            if (g_PlayerInCover && !meInVeh)
            {
                if (!g_MandyDefensiveSet || Dist3D(myPos, g_MandyDefensivePos) > 3.0f)
                {
                    PED::SET_PED_COMBAT_ATTRIBUTES(mandy, 0, TRUE);
                    PED::SET_PED_COMBAT_MOVEMENT(mandy, 1); // Defensive (siper kullan!)
                    PED::SET_PED_SPHERE_DEFENSIVE_AREA(mandy, myPos, 5.5f, FALSE, FALSE, FALSE);
                    g_MandyDefensivePos = myPos;
                    g_MandyDefensiveSet = true;
                }
            }
            else if (g_MandyDefensiveSet)
            {
                PED::REMOVE_PED_DEFENSIVE_AREA(mandy, FALSE);
                PED::SET_PED_COMBAT_MOVEMENT(mandy, 2); // WillAdvance
                g_MandyDefensiveSet = false;
                if (!chosen.valid())
                    TASK::CLEAR_PED_TASKS(mandy, TRUE, FALSE);
            }

            if (chosen.valid())
            {
                g_MandyEngine.companionInCombat = true;
                if (!g_MandyInActionStance)
                {
                    PED::SET_PED_USING_ACTION_MODE(mandy, TRUE, -1);
                    g_MandyInActionStance = true;
                }
                for (int fi = 0; fi < 4; ++fi)
                {
                    if (PED::GET_PED_CONFIG_FLAG(mandy, sado_mandy::kFightBlockFlags[fi]) != FALSE)
                        PED::SET_PED_CONFIG_FLAG(mandy, sado_mandy::kFightBlockFlags[fi], FALSE);
                }

                // Oyuncu siper aldiginda Mandy uzaktaysa (>4.5m) tek sefer yanindaki sipere cek, sonra siperden catissin!
                if (g_PlayerInCover && !mandyInMyVeh && !g_MandyPulledToCover && mandyDistToMe > 4.5f)
                {
                    PED::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(mandy, TRUE);
                    TASK::CLEAR_PED_TASKS(mandy, TRUE, FALSE);
                    TASK::TASK_GO_TO_ENTITY(mandy, me, 3000, 1.8f, 3.2f);
                    g_MandyPulledToCover = true;
                    g_MandyLastCoverOrder = now;
                    g_MandyCombatTarget = {};
                    g_MandyLastOrderTime = now + 0.6;
                }
                else if (!mandyInMyVeh && !g_PlayerInCover && mandyDistToMe > 18.0f && (now - g_MandyLastCoverOrder) >= 2.5)
                {
                    // "Ben nereye o oraya": catismada bile 18m'den fazla geride kalirsa oyuncunun yanina kossun!
                    TASK::TASK_GO_TO_ENTITY(mandy, me, 3000, 3.5f, 3.2f);
                    g_MandyLastCoverOrder = now;
                    g_MandyCombatTarget = {};
                    g_MandyLastOrderTime = now + 0.5;
                }
                else
                {
                    bool isFleeing = (PED::IS_PED_FLEEING(mandy) != FALSE) && ((now - g_MandyLastFleeCancel) >= 1.5);
                    bool alreadyFighting = (g_MandyCombatTarget == chosen) && (PED::IS_PED_IN_COMBAT(mandy, chosen) != FALSE) && !isFleeing;
                    if (!alreadyFighting && (g_MandyCombatTarget != chosen || isFleeing || (now - g_MandyLastOrderTime) >= 1.0))
                    {
                        PED::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(mandy, TRUE);
                        PED::SET_PED_KEEP_TASK(mandy, TRUE);
                        PED::SET_PED_COMBAT_ABILITY(mandy, 2);
                        PED::SET_PED_ACCURACY(mandy, 90);
                        PED::SET_PED_SHOOT_RATE(mandy, 100);
                        PED::SET_PED_COMBAT_MOVEMENT(mandy, g_PlayerInCover ? 1 : 2);
                        PED::SET_PED_COMBAT_RANGE(mandy, 2);
                        PED::SET_PED_TARGET_LOSS_RESPONSE(mandy, 1);
                        PED::SET_PED_FLEE_ATTRIBUTES(mandy, 0, FALSE);
                        PED::SET_PED_COMBAT_ATTRIBUTES(mandy, 0, TRUE);
                        PED::SET_PED_COMBAT_ATTRIBUTES(mandy, 46, TRUE);
                        PED::SET_PED_COMBAT_ATTRIBUTES(mandy, 5, TRUE);
                        PED::SET_PED_COMBAT_ATTRIBUTES(mandy, 2, TRUE);
                        PED::SET_PED_COMBAT_ATTRIBUTES(mandy, 17, FALSE);
                        PED::SET_PED_COMBAT_ATTRIBUTES(mandy, 58, TRUE);
                        if (mandyArmed && wantWep != 0u)
                            EquipAndLoadBodyguardWeapon(mandy, wantWep);
                        if (!mandyInMyVeh && (g_MandyCombatTarget != chosen || isFleeing))
                            TASK::CLEAR_PED_TASKS(mandy, TRUE, FALSE);
                        TASK::TASK_COMBAT_PED(mandy, chosen, 0, 16, 0, 0);
                        PED::REGISTER_HATED_TARGETS_AROUND_PED(mandy, 75.0f, TRUE);
                        g_MandyCombatTarget = chosen;
                        g_MandyLastOrderTime = now;
                        if (isFleeing)
                            g_MandyLastFleeCancel = now;
                    }
                }
            }
            else if (g_PlayerInCover && !meInVeh)
            {
                // Hedef yokken oyuncu siper aldiysa Mandy de yanina gelip siper alsin / egilsin!
                g_MandyEngine.companionInCombat = true;
                PED::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(mandy, TRUE);
                PED::SET_PED_FLEE_ATTRIBUTES(mandy, 0, FALSE);
                if (!g_MandyInActionStance)
                {
                    PED::SET_PED_USING_ACTION_MODE(mandy, TRUE, -1);
                    g_MandyInActionStance = true;
                }
                if (mandyDistToMe > 2.8f)
                {
                    if ((now - g_MandyLastCoverOrder) >= 1.5)
                    {
                        TASK::TASK_GO_TO_ENTITY(mandy, me, 3500, 1.5f, 3.0f);
                        g_MandyLastCoverOrder = now;
                    }
                }
                else if ((now - g_MandyLastCoverOrder) >= 2.0)
                {
                    TASK::TASK_DUCK(mandy, 2400);
                    g_MandyLastCoverOrder = now;
                }
            }
            else if (playerAiming && !meInVeh && !playerInWater)
            {
                // Oyuncu nisan aldiginda Mandy tetikte aksiyon durusuna gecip ayni aciyi kollar!
                g_MandyEngine.companionInCombat = true;
                PED::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(mandy, TRUE);
                if (!g_MandyInActionStance)
                {
                    PED::SET_PED_USING_ACTION_MODE(mandy, TRUE, -1);
                    g_MandyInActionStance = true;
                }
                if (mandyDistToMe > 4.2f)
                {
                    if ((now - g_MandyLastAimFace) >= 1.4)
                    {
                        TASK::TASK_GO_TO_ENTITY(mandy, me, 2800, 2.2f, 2.8f);
                        g_MandyLastAimFace = now;
                    }
                }
                else if ((now - g_MandyLastAimFace) >= 0.85)
                {
                    Vector3 camPos = CAM::GET_GAMEPLAY_CAM_COORD();
                    Vector3 camRot = vh::invoke<Vector3>(0xA7D6A859FDAD2D4Aull, 2);
                    float cp = std::cos(camRot.x);
                    Vector3 lookPt{
                        camPos.x + (-std::sin(camRot.z) * cp) * 28.0f,
                        camPos.y + ( std::cos(camRot.z) * cp) * 28.0f,
                        camPos.z + ( std::sin(camRot.x)) * 28.0f,
                        0.0f
                    };
                    TASK::TASK_TURN_PED_TO_FACE_COORD(mandy, lookPt, 1200);
                    g_MandyLastAimFace = now;
                }
            }
            else if (actualWanted > 0 || policeCombatActive)
            {
                // Polis aranmasi / catisma surerken Mandy korkup kacmasin; tetikte seninle birlikte hareket etsin
                g_MandyEngine.companionInCombat = true;
                g_MandyCombatTarget = {};
                PED::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(mandy, TRUE);
                PED::SET_PED_FLEE_ATTRIBUTES(mandy, 0, FALSE);
                if (!g_MandyInActionStance)
                {
                    PED::SET_PED_USING_ACTION_MODE(mandy, TRUE, -1);
                    g_MandyInActionStance = true;
                }
                if (PED::IS_PED_FLEEING(mandy) != FALSE && (now - g_MandyLastFleeCancel) >= 1.5)
                {
                    TASK::CLEAR_PED_TASKS(mandy, TRUE, FALSE);
                    g_MandyLastFleeCancel = now;
                }
                if (!meInVeh && mandyDistToMe > 3.5f && (now - g_MandyLastCoverOrder) >= 1.2)
                {
                    TASK::TASK_FOLLOW_TO_OFFSET_OF_ENTITY(
                        mandy, me, Vector3{ 1.3f, -1.4f, 0.0f, 0.0f },
                        2.8f, -1, 1.6f, TRUE, TRUE, FALSE, FALSE, FALSE);
                    g_MandyLastCoverOrder = now;
                }
            }
            else
            {
                if (g_MandyEngine.companionInCombat)
                    PED::SET_PED_KEEP_TASK(mandy, FALSE);
                if (g_MandyInActionStance)
                {
                    PED::SET_PED_USING_ACTION_MODE(mandy, FALSE, -1);
                    g_MandyInActionStance = false;
                }
                // Bariscil modda AlwaysFight(46) kapali kalsin ki kazara carpma/yakindan atis/TAUNT sonucu oyuncuya ASLA saldirmasin!
                PED::SET_PED_COMBAT_ATTRIBUTES(mandy, 46, FALSE);
                g_MandyEngine.companionInCombat = false;
                g_MandyCombatTarget = {};
                bool focusedByPlayer = (PLAYER::IS_PLAYER_TARGETTING_ENTITY(playerIdx, mandy, FALSE) != FALSE) ||
                                       (PED::GET_IS_PED_RESPONDING_TO_POSITIVE_INTERACTION(mandy, me) != FALSE);
                bool keepScenarioLock = !focusedByPlayer &&
                    (g_MandyEngine.autoMood == sado_mandy::Engine::MOOD_SIT_BENCH ||
                     g_MandyEngine.autoMood == sado_mandy::Engine::MOOD_IDLE_PHONE);
                PED::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(mandy, (now < g_MandyCalmUntil || keepScenarioLock) ? TRUE : FALSE);
            }
        }
        else
        {
            g_MandyEngine.companionInCombat = false;
            g_MandyCombatTarget = {};
        }
    }

    void SpawnArmedBodyguardFiber(const Ped& me)
    {
        if (!SafeExists(me) || IsPedDeadOrDown(me))
            return;

        // Olu veya silinmis korumalari listeden temizle
        for (auto it = g_Bodyguards.begin(); it != g_Bodyguards.end(); )
        {
            if (!SafeExists(it->ped) || IsPedDeadOrDown(it->ped))
                it = g_Bodyguards.erase(it);
            else
                ++it;
        }

        if (static_cast<int>(g_Bodyguards.size()) >= kMaxBodyguards)
        {
            ShowToast("[SadoMOD v2] EN FAZLA 3 SİLAHLI KORUMA ÇAĞIRABİLİRSİNİZ!", 0xFBBF24FFu);
            return;
        }

        static constexpr uint64_t kMaleGuardModels[2] = {
            0x396657C76EE9A2D0ull, // Pro Security Guard M
            0x805B0BB8D215893Full  // Vice City SWAT Light M
        };
        static constexpr uint64_t kFemaleGuardModel = 0x5AFE11B347F51E5Bull; // Security Guard F

        int slot = static_cast<int>(g_Bodyguards.size());
        static uint32_t s_GuardSpawnSeq = 0u;
        ++s_GuardSpawnSeq;
        uint64_t rnd = GetTickCount64() ^ (static_cast<uint64_t>(s_GuardSpawnSeq) * 2654435761ull);

        uint64_t modelKey = kFemaleGuardModel;
        bool spawnedFemale = false;
        int gMode = std::clamp(g_BodyguardGenderIdx, 0, 2);
        if (gMode == 1)
        {
            modelKey = kFemaleGuardModel;
            spawnedFemale = true;
        }
        else if (gMode == 2)
        {
            modelKey = kMaleGuardModels[(static_cast<uint32_t>(slot) + s_GuardSpawnSeq) % 2u];
            spawnedFemale = false;
        }
        else
        {
            // Rastgele: dengeli %50 Kadin / %50 Erkek
            if ((rnd & 1ull) != 0ull)
            {
                modelKey = kFemaleGuardModel;
                spawnedFemale = true;
            }
            else
            {
                modelKey = kMaleGuardModels[(rnd >> 1) & 1ull];
                spawnedFemale = false;
            }
        }

        int wIdx = std::clamp(g_BodyguardWeaponIdx, 0, kGuardWeaponCount - 1);
        uint32_t wepHash = kGuardWeapons[wIdx];

        Vector3 myPos = SafeCoords(me);
        float heading = ENTITY::GET_ENTITY_HEADING(me);
        float rad = heading * 0.01745329252f;
        float sideSign = (slot == 0) ? 1.0f : (slot == 1 ? -1.0f : 0.0f);
        float backDist = (slot == 2) ? 2.8f : 1.6f;
        float sideDist = 1.9f * sideSign;
        float fwdX = -std::sin(rad), fwdY = std::cos(rad);
        float rightX = std::cos(rad), rightY = std::sin(rad);

        Vector3 sp{
            myPos.x - fwdX * backDist + rightX * sideDist,
            myPos.y - fwdY * backDist + rightY * sideDist,
            myPos.z + 0.15f,
            0.0f
        };

        Ped guard{};
        BOOL ok = spawnPed(modelKey, sp, heading, &guard);
        if (!ok || !SafeExists(guard))
        {
            ShowToast("[SadoMOD v2] SİLAHLI KORUMA ÇAĞRILAMADI!", 0xFF5A5AFFu);
            return;
        }

        // MetaPed korumanin kiyafetini HD olarak kesinlikle yukle ve yerlesmesini bekle
        uint64_t sBase = 0;
        size_t sSize = 0;
        if (GetBuild1021GameImageCached(sBase, sSize))
            sado_style::EnsureSpawnedPedOutfitSeh(sBase, sSize, guard);
        WAIT(100);
        if (!SafeExists(guard))
            return;

        uint32_t myRel = PED::GET_PED_RELATIONSHIP_GROUP_HASH(me);
        uint32_t allyRel = EnsureGuardAllyRelGroup(myRel);
        if (allyRel != 0u)
        {
            PED::SET_PED_RELATIONSHIP_GROUP_HASH(guard, allyRel);
            PED::SET_PED_RELATIONSHIP_GROUP_DEFAULT_HASH(guard, allyRel);
            ENTITY::SET_ENTITY_CAN_BE_DAMAGED_BY_RELATIONSHIP_GROUP(guard, FALSE, allyRel);
        }
        if (myRel != 0u)
            ENTITY::SET_ENTITY_CAN_BE_DAMAGED_BY_RELATIONSHIP_GROUP(guard, FALSE, myRel);

        Entity grp = PED::GET_PED_GROUP_INDEX(me);
        if (grp.valid())
        {
            PED::SET_PED_AS_GROUP_MEMBER(guard, grp);
            PED::SET_PED_CAN_TELEPORT_TO_GROUP_LEADER(guard, grp, TRUE);
            PED::SET_GROUP_FORMATION(grp, 3);
            PED::SET_GROUP_FORMATION_SPACING(grp, 2.0f, 1.5f, 1.5f);
        }

        PED::SET_PED_MAX_HEALTH(guard, 500);
        ENTITY::SET_ENTITY_HEALTH(guard, 500, Entity{}, FALSE, FALSE);
        PED::SET_PED_COMBAT_ABILITY(guard, 2);
        PED::SET_PED_ACCURACY(guard, 90);
        PED::SET_PED_SHOOT_RATE(guard, 100);
        PED::SET_PED_COMBAT_MOVEMENT(guard, 2);
        PED::SET_PED_COMBAT_RANGE(guard, 2);
        PED::SET_PED_TARGET_LOSS_RESPONSE(guard, 1);
        PED::SET_PED_FLEE_ATTRIBUTES(guard, 0, FALSE);
        PED::SET_PED_COMBAT_ATTRIBUTES(guard, 46, TRUE);  // Her zaman savas
        PED::SET_PED_COMBAT_ATTRIBUTES(guard, 5, TRUE);   // Silahli hedefe karsi savas
        PED::SET_PED_COMBAT_ATTRIBUTES(guard, 0, TRUE);   // Siper alabilir
        PED::SET_PED_COMBAT_ATTRIBUTES(guard, 2, TRUE);   // Aractan ates edebilir
        PED::SET_PED_COMBAT_ATTRIBUTES(guard, 3, TRUE);   // Aractan inebilir
        PED::SET_PED_COMBAT_ATTRIBUTES(guard, 17, FALSE); // Asla kacma
        PED::SET_PED_COMBAT_ATTRIBUTES(guard, 58, TRUE);  // Catismadan asla kacma
        PED::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(guard, TRUE);
        PED::SET_PED_KEEP_TASK(guard, TRUE);

        uint32_t equippedWep = GiveAndEquipBodyguardWeaponFiber(guard, wepHash);

        // Oyuncu cagirirken zaten aractaysa korumayi dogrudan bos yolcu koltuguna oturt
        Vehicle curVeh = PED::GET_VEHICLE_PED_IS_USING(me, FALSE);
        if (curVeh.valid() && ENTITY::DOES_ENTITY_EXIST(curVeh) != FALSE &&
            PED::IS_PED_IN_ANY_VEHICLE(me, FALSE, FALSE, FALSE) != FALSE)
        {
            int freeSeat = sado_mandy::FindFreePassengerSeat(curVeh);
            if (freeSeat >= 0)
                PED::SET_PED_INTO_VEHICLE(guard, curVeh, freeSeat);
        }

        ActiveBodyguard bg{};
        bg.ped = guard;
        bg.wepHash = equippedWep;
        bg.lastEquipTime = NowSeconds();
        g_Bodyguards.push_back(bg);

        char msg[192] = {};
        std::snprintf(msg, sizeof(msg), "[SadoMOD v2] SİLAHLI KORUMA ÇAĞRILDI (%d/%d • %s • %s)",
            static_cast<int>(g_Bodyguards.size()), kMaxBodyguards,
            spawnedFemale ? "Kadın" : "Erkek", kGuardWepNames[wIdx]);
        ShowToast(msg, spawnedFemale ? 0xF472B6FFu : 0x2EE88AFFu, 3.2);
    }

    void ScanHostileEnemies(int playerIdx, const Ped& me, double now)
    {
        g_CachedEnemies.clear();
        if (!SafeExists(me))
            return;

        static int s_WorldGetAllFails = 0;
        std::vector<Entity> pool;
        int count = 0;
        if (s_WorldGetAllFails < 2)
        {
            pool.resize(256);
            count = worldGetAll(VH_WORLD_PEDS, pool.data(), static_cast<int>(pool.size()));
            if (count <= 0)
            {
                ++s_WorldGetAllFails;
                pool.clear();
            }
            else if (count < static_cast<int>(pool.size()))
            {
                pool.resize(count);
            }
        }

        if (count <= 0)
        {
            CollectNearbyFallback(me, pool);
            count = static_cast<int>(pool.size());
        }

        Vector3 myPos = SafeCoords(me);
        Vehicle myVeh = PED::GET_VEHICLE_PED_IS_USING(me, FALSE);
        int wanted = g_NeverWantedEnabled ? 0 : SafeWantedLevel(playerIdx);

        for (const Entity& p : pool)
        {
            if (!p.valid() || p == me)
                continue;
            if (!SafeExists(p) || IsPedDeadOrDown(p))
                continue;
            float d = Dist3D(myPos, SafeCoords(p));
            if (d > kMaxEnemyDistance)
                continue;
            if (PED::IS_PED_A_PLAYER(p) != FALSE || PED::IS_PED_HUMAN(p) == FALSE)
                continue;
            if (SafeExists(myVeh) && PED::GET_VEHICLE_PED_IS_USING(p, FALSE) == myVeh)
                continue;
            if (IsStoryLeadPed(p))
                continue;
            if (IsOwnBodyguard(p))
                continue;
            if (g_MandyEngine.IsCompanionPed(p) || g_MandyEngine.IsHiddenOriginalPed(p))
                continue;

            if (IsHostileEnemy(p, me, wanted, now))
                g_CachedEnemies.push_back(CachedEnemy{ p, d });
        }

        std::sort(g_CachedEnemies.begin(), g_CachedEnemies.end(), [](const CachedEnemy& a, const CachedEnemy& b) {
            return a.dist < b.dist;
        });
    }

    // ---- Cizim Yardimcilari (ViceHook Direct2D Overlay) ----
    uint32_t GetEnemyColorRGBA()
    {
        static constexpr uint32_t kColors[] = {
            0xFF1A1AFFu, // 0: Parlak Kirmizi
            0xFFE600FFu, // 1: Parlak Sari
            0x00F0FFFFu, // 2: Parlak Turkuaz
            0xFF33CCFFu, // 3: Parlak Pembe
            0xFFFFFFFFu  // 4: Beyaz
        };
        return kColors[std::clamp(g_EnemyColorIndex, 0, 4)];
    }

    uint32_t GetCrosshairColorRGBA()
    {
        static constexpr uint32_t kColors[] = {
            0x00FF41FFu, // 0: Parlak Yesil
            0xFFE600FFu, // 1: Parlak Sari
            0x00F0FFFFu, // 2: Turkuaz
            0xFFFFFFFFu, // 3: Beyaz
            0xFF1A1AFFu  // 4: Kirmizi
        };
        return kColors[std::clamp(g_CrosshairColor, 0, 4)];
    }

    void DrawOutlinedLine(float x1, float y1, float x2, float y2, float thickPx, uint32_t rgba)
    {
        drawLine(x1, y1, x2, y2, PxY(thickPx + 2.5f), 0x000000D8u);
        drawLine(x1, y1, x2, y2, PxY(thickPx), rgba);
    }

    void DrawOutlinedRectBox(float x, float y, float w, float h, float thickPx, uint32_t rgba)
    {
        float tx = PxX(thickPx), ty = PxY(thickPx);
        float ox = PxX(1.5f), oy = PxY(1.5f);
        drawRect(x - ox, y - oy, w + ox * 2.0f, ty + oy * 2.0f, 0x000000D8u);
        drawRect(x - ox, y + h - ty - oy, w + ox * 2.0f, ty + oy * 2.0f, 0x000000D8u);
        drawRect(x - ox, y - oy, tx + ox * 2.0f, h + oy * 2.0f, 0x000000D8u);
        drawRect(x + w - tx - ox, y - oy, tx + ox * 2.0f, h + oy * 2.0f, 0x000000D8u);

        drawRect(x, y, w, ty, rgba);
        drawRect(x, y + h - ty, w, ty, rgba);
        drawRect(x, y, tx, h, rgba);
        drawRect(x + w - tx, y, tx, h, rgba);
    }

    void DrawCornerBox(float x, float y, float w, float h, float thickPx, uint32_t rgba)
    {
        float lw = w * 0.30f;
        float lh = h * 0.24f;
        DrawOutlinedLine(x, y, x + lw, y, thickPx, rgba);
        DrawOutlinedLine(x, y, x, y + lh, thickPx, rgba);
        DrawOutlinedLine(x + w - lw, y, x + w, y, thickPx, rgba);
        DrawOutlinedLine(x + w, y, x + w, y + lh, thickPx, rgba);
        DrawOutlinedLine(x, y + h, x + lw, y + h, thickPx, rgba);
        DrawOutlinedLine(x, y + h - lh, x, y + h, thickPx, rgba);
        DrawOutlinedLine(x + w - lw, y + h, x + w, y + h, thickPx, rgba);
        DrawOutlinedLine(x + w, y + h - lh, x + w, y + h, thickPx, rgba);
    }

    void DrawCircleRing(float cx, float cy, float radiusY, float thickPx, uint32_t rgba)
    {
        constexpr int kSeg = 36;
        constexpr float kTwoPi = 6.28318530718f;
        float aspect = WinAspect();
        float rx = radiusY / aspect;
        for (int i = 0; i < kSeg; ++i)
        {
            float a0 = (kTwoPi * i) / kSeg;
            float a1 = (kTwoPi * (i + 1)) / kSeg;
            DrawOutlinedLine(
                cx + std::cos(a0) * rx, cy + std::sin(a0) * radiusY,
                cx + std::cos(a1) * rx, cy + std::sin(a1) * radiusY,
                thickPx, rgba
            );
        }
    }

    void DrawFilledCircle(float cx, float cy, float radiusY, uint32_t rgba)
    {
        constexpr int kSeg = 18;
        constexpr float kTwoPi = 6.28318530718f;
        float aspect = WinAspect();
        float rx = radiusY / aspect;
        float xy[kSeg * 2] = {};
        for (int i = 0; i < kSeg; ++i)
        {
            float a = (kTwoPi * i) / kSeg;
            xy[i * 2] = cx + std::cos(a) * rx;
            xy[i * 2 + 1] = cy + std::sin(a) * radiusY;
        }
        drawPoly(xy, kSeg, rgba);
    }

    int ActiveUiFontId()
    {
        static int sResolved[4] = { 0, 3, -2, -2 }; // 0=Segoe UI, 1=Bahnschrift, 2=Segoe UI Kalin, 3=Verdana Kalin
        int idx = std::clamp(g_UiFontIndex, 0, 3);
        if (sResolved[idx] == -2)
        {
            using CreateFontFn = int(*)(const char*, int, BOOL);
            static CreateFontFn sCreateFont = reinterpret_cast<CreateFontFn>(
                GetProcAddress(GetModuleHandleW(L"ViceHook.dll"), "createFont"));
            int id = -1;
            if (sCreateFont)
            {
                if (idx == 2) id = sCreateFont("Segoe UI", 800, FALSE);
                else if (idx == 3) id = sCreateFont("Verdana", 700, FALSE);
            }
            sResolved[idx] = (id >= 0) ? id : 2; // Yedek: Bahnschrift Bold Condensed
        }
        return sResolved[idx];
    }

    float MeasureUiTextWidth(const char* text, float size)
    {
        using GetTextWidthFontFn = float(*)(const char*, float, int);
        static GetTextWidthFontFn sGetWidthFont = reinterpret_cast<GetTextWidthFontFn>(
            GetProcAddress(GetModuleHandleW(L"ViceHook.dll"), "getTextWidthFont"));
        int font = ActiveUiFontId();
        if (sGetWidthFont)
            return sGetWidthFont(text, size, font);
        return getTextWidth(text, size);
    }

    void DrawTextShadow(const char* text, float x, float y, float size, uint32_t rgba, int align)
    {
        int font = ActiveUiFontId();
        drawTextFont(text, x + PxX(1.5f), y + PxY(1.5f), size, 0x000000E0u, align, font);
        drawTextFont(text, x, y, size, rgba, align, font);
    }

    // ---- Crosshair Cizimi ----
    bool IsHoldingWeaponOrAiming(int playerIdx, const Ped& me)
    {
        if (PLAYER::IS_PLAYER_FREE_AIMING(playerIdx) != FALSE ||
            PLAYER::IS_PLAYER_TARGETTING_ANYTHING(playerIdx) != FALSE)
            return true;
        uint32_t w = GetCurrentWeaponSafe(me);
        return (w != 0 && w != Joaat("WEAPON_UNARMED"));
    }

    void DrawCrosshair(int playerIdx, const Ped& me)
    {
        if (g_CrosshairStyle == 5 || g_MenuOpen)
            return;
        if (!g_CrosshairAlwaysOn && !IsHoldingWeaponOrAiming(playerIdx, me))
            return;

        static constexpr float kScales[4] = { 0.80f, 1.15f, 1.55f, 2.05f };
        float sc = kScales[std::clamp(g_CrosshairSize, 0, 3)];
        uint32_t col = GetCrosshairColorRGBA();
        float aspect = WinAspect();
        float thickPx = 3.2f * sc;

        float rY = 0.021f * sc;
        float gapY = 0.0075f * sc;
        float lenY = 0.017f * sc;

        if (g_CrosshairStyle == 0) // Daire
        {
            DrawCircleRing(0.5f, 0.5f, rY, thickPx, col);
        }
        else if (g_CrosshairStyle == 1) // Arti (+)
        {
            DrawOutlinedLine(0.5f - (gapY + lenY) / aspect, 0.5f, 0.5f - gapY / aspect, 0.5f, thickPx, col);
            DrawOutlinedLine(0.5f + gapY / aspect, 0.5f, 0.5f + (gapY + lenY) / aspect, 0.5f, thickPx, col);
            DrawOutlinedLine(0.5f, 0.5f - (gapY + lenY), 0.5f, 0.5f - gapY, thickPx, col);
            DrawOutlinedLine(0.5f, 0.5f + gapY, 0.5f, 0.5f + (gapY + lenY), thickPx, col);
        }
        else if (g_CrosshairStyle == 2) // Daire + Arti
        {
            DrawCircleRing(0.5f, 0.5f, rY, thickPx * 0.9f, col);
            float armGap = rY * 0.85f;
            float armLen = lenY * 0.85f;
            DrawOutlinedLine(0.5f - (armGap + armLen) / aspect, 0.5f, 0.5f - armGap / aspect, 0.5f, thickPx * 0.9f, col);
            DrawOutlinedLine(0.5f + armGap / aspect, 0.5f, 0.5f + (armGap + armLen) / aspect, 0.5f, thickPx * 0.9f, col);
            DrawOutlinedLine(0.5f, 0.5f - (armGap + armLen), 0.5f, 0.5f - armGap, thickPx * 0.9f, col);
            DrawOutlinedLine(0.5f, 0.5f + armGap, 0.5f, 0.5f + (armGap + armLen), thickPx * 0.9f, col);
        }
        else if (g_CrosshairStyle == 3) // Nokta + Daire
        {
            DrawCircleRing(0.5f, 0.5f, rY, thickPx, col);
            DrawFilledCircle(0.5f, 0.5f, 0.0045f * sc, 0x000000FFu);
            DrawFilledCircle(0.5f, 0.5f, 0.0033f * sc, col);
        }
        else if (g_CrosshairStyle == 4) // T-Nisangah
        {
            DrawOutlinedLine(0.5f - (gapY + lenY) / aspect, 0.5f, 0.5f - gapY / aspect, 0.5f, thickPx, col);
            DrawOutlinedLine(0.5f + gapY / aspect, 0.5f, 0.5f + (gapY + lenY) / aspect, 0.5f, thickPx, col);
            DrawOutlinedLine(0.5f, 0.5f + gapY, 0.5f, 0.5f + (gapY + lenY), thickPx, col);
            DrawFilledCircle(0.5f, 0.5f, 0.0032f * sc, col);
        }
    }

    // ---- Dusman Gorsellestirme ----
    void DrawOffscreenThreatArrow(const Vector3& enemyPos, float dist, uint32_t col)
    {
        Vector3 camPos = CAM::GET_FINAL_RENDERED_CAM_COORD();
        Vector3 camRot = CAM::GET_FINAL_RENDERED_CAM_ROT(2);
        float yaw = camRot.z * 0.01745329252f;
        float dx = enemyPos.x - camPos.x;
        float dy = enemyPos.y - camPos.y;
        float r = dx * std::cos(yaw) + dy * std::sin(yaw);
        float f = -dx * std::sin(yaw) + dy * std::cos(yaw);
        float ang = std::atan2(r, f);

        float ax = 0.5f + std::sin(ang) * 0.43f;
        float ay = 0.5f - std::cos(ang) * 0.40f;
        DrawFilledCircle(ax, ay, 0.011f, 0x000000E0u);
        DrawFilledCircle(ax, ay, 0.008f, col);

        char distBuf[24] = {};
        std::snprintf(distBuf, sizeof(distBuf), "%.0fm", dist);
        DrawTextShadow(distBuf, ax, ay + 0.014f, 0.016f, col, 1);
    }

    void DrawFilledCirclePx(float cx, float cy, float radPx, uint32_t rgba)
    {
        constexpr int kSeg = 18;
        constexpr float kTwoPi = 6.28318530718f;
        float rx = PxX(radPx);
        float ry = PxY(radPx);
        float xy[kSeg * 2] = {};
        for (int i = 0; i < kSeg; ++i)
        {
            float a = (kTwoPi * i) / kSeg;
            xy[i * 2]     = cx + std::cos(a) * rx;
            xy[i * 2 + 1] = cy + std::sin(a) * ry;
        }
        drawPoly(xy, kSeg, rgba);
    }

    void DrawCapsulePx(float ax, float ay, float bx, float by, float radPx, uint32_t rgba)
    {
        float apx = ax * g_WinW, apy = ay * g_WinH;
        float bpx = bx * g_WinW, bpy = by * g_WinH;
        float dx = bpx - apx;
        float dy = bpy - apy;
        float len = std::sqrt(dx * dx + dy * dy);
        if (len < 0.75f)
        {
            DrawFilledCirclePx(ax, ay, radPx, rgba);
            return;
        }
        // Piksel uzayinda 16 koseli yuvarlak uclu kapsul
        constexpr int kHalf = 8;
        constexpr float kPi = 3.14159265359f;
        float baseAng = std::atan2(dy, dx);
        float xy[(kHalf * 2) * 2] = {};
        int k = 0;
        // B ucu yarim dairesi (baseAng - pi/2 -> baseAng + pi/2)
        for (int i = 0; i < kHalf; ++i)
        {
            float a = baseAng - kPi * 0.5f + (kPi * i) / (kHalf - 1);
            xy[k++] = (bpx + std::cos(a) * radPx) / g_WinW;
            xy[k++] = (bpy + std::sin(a) * radPx) / g_WinH;
        }
        // A ucu yarim dairesi (baseAng + pi/2 -> baseAng + 3*pi/2)
        for (int i = 0; i < kHalf; ++i)
        {
            float a = baseAng + kPi * 0.5f + (kPi * i) / (kHalf - 1);
            xy[k++] = (apx + std::cos(a) * radPx) / g_WinW;
            xy[k++] = (apy + std::sin(a) * radPx) / g_WinH;
        }
        drawPoly(xy, kHalf * 2, rgba);
    }

    struct ProjPt { float x = 0.0f; float y = 0.0f; bool ok = false; };

    struct EnemyPose2D
    {
        ProjPt head, chest, spine1, pelvis;
        ProjPt lUpper, lFore, lHand;
        ProjPt rUpper, rFore, rHand;
        ProjPt lThigh, lCalf, lFoot;
        ProjPt rThigh, rCalf, rFoot;
        float pxScale = 20.0f;
        float boxX = 0.0f, boxY = 0.0f, boxW = 0.0f, boxH = 0.0f;
        bool validBox = false;
    };

    bool BuildEnemyPose2D(const Ped& enemy, const Vector3& basePos, EnemyPose2D* out)
    {
        // Karakterin yonu (kemik okunamazsa sag/sol uzuvlar ust uste binmesin)
        float hRad = ENTITY::GET_ENTITY_HEADING(enemy) * 0.01745329252f;
        float rx = std::cos(hRad), ry = std::sin(hRad);
        auto off = [&](float rightM, float upM) -> Vector3 {
            return Vector3{ basePos.x + rx * rightM, basePos.y + ry * rightM, basePos.z + upM, 0.0f };
        };

        Vector3 wPelvis = GetBonePosSafe(enemy, kBonePelvis,    basePos, off( 0.00f,  0.00f), true);
        Vector3 wSpine1 = GetBonePosSafe(enemy, kBoneSpine1,    basePos, off( 0.00f,  0.20f));
        Vector3 wChest  = GetBonePosSafe(enemy, kBoneSpine3,    basePos, off( 0.00f,  0.40f));
        Vector3 wHead   = GetBonePosSafe(enemy, kBoneHead,      basePos, off( 0.00f,  0.70f));

        Vector3 wLUpper = GetBonePosSafe(enemy, kBoneLUpperArm, basePos, off(-0.20f,  0.38f));
        Vector3 wLFore  = GetBonePosSafe(enemy, kBoneLForearm,  basePos, off(-0.26f,  0.14f));
        Vector3 wLHand  = GetBonePosSafe(enemy, kBoneLHand,     basePos, off(-0.28f, -0.06f));

        Vector3 wRUpper = GetBonePosSafe(enemy, kBoneRUpperArm, basePos, off( 0.20f,  0.38f));
        Vector3 wRFore  = GetBonePosSafe(enemy, kBoneRForearm,  basePos, off( 0.26f,  0.14f));
        Vector3 wRHand  = GetBonePosSafe(enemy, kBoneRHand,     basePos, off( 0.28f, -0.06f));

        Vector3 wLThigh = GetBonePosSafe(enemy, kBoneLThigh,    basePos, off(-0.11f, -0.06f));
        Vector3 wLCalf  = GetBonePosSafe(enemy, kBoneLCalf,     basePos, off(-0.12f, -0.48f));
        Vector3 wLFoot  = GetBonePosSafe(enemy, kBoneLFoot,     basePos, off(-0.12f, -0.90f));

        Vector3 wRThigh = GetBonePosSafe(enemy, kBoneRThigh,    basePos, off( 0.11f, -0.06f));
        Vector3 wRCalf  = GetBonePosSafe(enemy, kBoneRCalf,     basePos, off( 0.12f, -0.48f));
        Vector3 wRFoot  = GetBonePosSafe(enemy, kBoneRFoot,     basePos, off( 0.12f, -0.90f));

        auto proj = [](const Vector3& w) -> ProjPt {
            ProjPt p{};
            p.ok = WorldToScreenSafe(w, &p.x, &p.y);
            return p;
        };

        out->head   = proj(wHead);
        out->chest  = proj(wChest);
        out->spine1 = proj(wSpine1);
        out->pelvis = proj(wPelvis);
        out->lUpper = proj(wLUpper);
        out->lFore  = proj(wLFore);
        out->lHand  = proj(wLHand);
        out->rUpper = proj(wRUpper);
        out->rFore  = proj(wRFore);
        out->rHand  = proj(wRHand);
        out->lThigh = proj(wLThigh);
        out->lCalf  = proj(wLCalf);
        out->lFoot  = proj(wLFoot);
        out->rThigh = proj(wRThigh);
        out->rCalf  = proj(wRCalf);
        out->rFoot  = proj(wRFoot);

        if (!out->head.ok && !out->chest.ok && !out->pelvis.ok)
            return false;

        // Gercek kamera mesafesi + FOV ile perspektif piksel olcegi (GTA 4/5 ile ayni)
        Vector3 camPos = CAM::GET_FINAL_RENDERED_CAM_COORD();
        float fov = CAM::GET_FINAL_RENDERED_CAM_FOV();
        if (!(fov > 1.0f && fov < 170.0f))
            fov = 50.0f;
        float tanHalfY = std::tan(fov * 0.5f * 0.01745329252f);
        float camDist = std::max(0.45f, Dist3D(camPos, wChest));
        out->pxScale = (0.5f * g_WinH) / std::max(0.25f, camDist * tanHalfY);

        // Gercek kemiklerden milimetrik ekran sinir kutusu
        ProjPt topPt = proj(Vector3{ wHead.x, wHead.y, wHead.z + 0.19f, 0.0f });
        float minFootZ = std::min(wLFoot.z, wRFoot.z);
        ProjPt botPt = proj(Vector3{ wPelvis.x, wPelvis.y, minFootZ - 0.07f, 0.0f });

        float minX = 1e9f, maxX = -1e9f, minY = 1e9f, maxY = -1e9f;
        int validCount = 0;
        const ProjPt* allPts[] = {
            &topPt, &botPt, &out->head, &out->chest, &out->pelvis,
            &out->lUpper, &out->lFore, &out->lHand, &out->rUpper, &out->rFore, &out->rHand,
            &out->lThigh, &out->lCalf, &out->lFoot, &out->rThigh, &out->rCalf, &out->rFoot
        };
        for (const ProjPt* p : allPts)
        {
            if (!p->ok) continue;
            minX = std::min(minX, p->x);
            maxX = std::max(maxX, p->x);
            minY = std::min(minY, p->y);
            maxY = std::max(maxY, p->y);
            ++validCount;
        }
        if (validCount < 2)
            return false;

        float padX = PxX(std::clamp(0.14f * out->pxScale, 4.0f, 18.0f));
        float padY = PxY(std::clamp(0.06f * out->pxScale, 2.0f, 10.0f));
        out->boxX = minX - padX;
        out->boxY = minY - padY;
        out->boxW = std::max(PxX(14.0f), (maxX - minX) + padX * 2.0f);
        out->boxH = std::max(PxY(22.0f), (maxY - minY) + padY * 2.0f);
        out->validBox = true;
        return true;
    }

    void DrawEnemyHumanSilhouette(const EnemyPose2D& e, float thickScale, uint32_t col, bool drawHeadArrow)
    {
        static constexpr uint32_t kBodyAlpha[4] = { 0x40u, 0x80u, 0xC0u, 0xFFu }; // %25, %50, %75, %100
        static constexpr uint32_t kHeadAlpha[4] = { 0x54u, 0x98u, 0xD8u, 0xFFu };
        static constexpr uint32_t kOutAlpha[4]  = { 0x38u, 0x68u, 0x98u, 0xC8u };
        int ai = std::clamp(g_EnemyAlphaIndex, 0, 3);
        uint32_t bodyCol = (col & 0xFFFFFF00u) | kBodyAlpha[ai];
        uint32_t headCol = (col & 0xFFFFFF00u) | kHeadAlpha[ai];
        uint32_t outCol  = kOutAlpha[ai];

        auto drawPass = [&](float padPx, uint32_t c) {
            auto cap = [&](const ProjPt& a, const ProjPt& b, float radM) {
                if (!a.ok || !b.ok)
                    return;
                float r = std::clamp(radM * thickScale * e.pxScale, 2.5f * thickScale, 140.0f * thickScale) + padPx;
                DrawCapsulePx(a.x, a.y, b.x, b.y, r, c);
            };

            // 1. Dolu Govde Poligonu (Omuzlar -> Kalcalar, iskelet gibi bosluk kalmaz!)
            if (e.lUpper.ok && e.rUpper.ok && e.rThigh.ok && e.lThigh.ok)
            {
                float torsoPts[8] = {
                    e.lUpper.x, e.lUpper.y,
                    e.rUpper.x, e.rUpper.y,
                    e.rThigh.x, e.rThigh.y,
                    e.lThigh.x, e.lThigh.y
                };
                drawPoly(torsoPts, 4, c);
            }

            // 2. Dolgun Govde, Omuz, Kalca ve Boyun (GTA 5 insan vucut kalinligi)
            cap(e.pelvis, e.spine1, 0.165f);
            cap(e.spine1, e.chest,  0.185f);
            cap(e.lUpper, e.rUpper, 0.115f);
            cap(e.lThigh, e.rThigh, 0.125f);
            cap(e.chest,  e.head,   0.085f);

            // 3. Dolgun Bacaklar
            cap(e.pelvis, e.lThigh, 0.110f);
            cap(e.lThigh, e.lCalf,  0.105f);
            cap(e.lCalf,  e.lFoot,  0.082f);
            cap(e.pelvis, e.rThigh, 0.110f);
            cap(e.rThigh, e.rCalf,  0.105f);
            cap(e.rCalf,  e.rFoot,  0.082f);

            // 4. Dolgun Kollar
            cap(e.chest,  e.lUpper, 0.095f);
            cap(e.lUpper, e.lFore,  0.085f);
            cap(e.lFore,  e.lHand,  0.070f);
            cap(e.chest,  e.rUpper, 0.095f);
            cap(e.rUpper, e.rFore,  0.085f);
            cap(e.rFore,  e.rHand,  0.070f);
        };

        float headR = std::clamp(0.148f * thickScale * e.pxScale, 4.5f * thickScale, 120.0f * thickScale);

        // 1. Gecis: Dis ince siyah kontur
        drawPass(2.0f, outCol);
        if (e.head.ok)
            DrawFilledCirclePx(e.head.x, e.head.y, headR + 2.0f, outCol);

        // 2. Gecis: Tek parca parlak insan vucut dolgusu
        drawPass(0.0f, bodyCol);
        if (e.head.ok)
        {
            DrawFilledCirclePx(e.head.x, e.head.y, headR, headCol);
            if (drawHeadArrow)
            {
                float tipY = e.head.y - PxY(headR + 8.0f);
                DrawOutlinedLine(e.head.x - PxX(10.0f), tipY - PxY(10.0f), e.head.x, tipY, 3.5f, 0xFFE600FFu);
                DrawOutlinedLine(e.head.x + PxX(10.0f), tipY - PxY(10.0f), e.head.x, tipY, 3.5f, 0xFFE600FFu);
            }
        }
    }

    void DrawEnemyEsp(const Ped& enemy, float dist, int rankIdx)
    {
        if (!SafeExists(enemy))
            return;

        Vector3 basePos = SafeCoords(enemy);
        uint32_t col = GetEnemyColorRGBA();

        // 3D dunya ici nokta isik (karanlik mekanlari ve dusmani aydinlatir)
        if (rankIdx < 12 && SafeNativeExists(kNidDrawLightWithRange))
        {
            int lr = (col >> 24) & 0xFF;
            int lg = (col >> 16) & 0xFF;
            int lb = (col >> 8) & 0xFF;
            Vector3 lightPos{ basePos.x, basePos.y, basePos.z + 0.35f, 0.0f };
            GRAPHICS::DRAW_LIGHT_WITH_RANGE(lightPos, lr, lg, lb, 4.2f, 16.0f);
        }

        EnemyPose2D pose{};
        if (!BuildEnemyPose2D(enemy, basePos, &pose) || !pose.validBox)
        {
            DrawOffscreenThreatArrow(basePos, dist, col);
            return;
        }

        if (g_EnemyVisualStyle == 0) // 0: Insan Vucut (Dolgu)
        {
            DrawEnemyHumanSilhouette(pose, 1.0f, col, false);
        }
        else if (g_EnemyVisualStyle == 1) // 1: Insan Vucut (Kalin Dolgu + Ok)
        {
            DrawEnemyHumanSilhouette(pose, 1.28f, col, true);
        }
        else if (g_EnemyVisualStyle == 2) // 2: Koseli Kutu + Dolgu
        {
            DrawEnemyHumanSilhouette(pose, 0.92f, (col & 0xFFFFFF00u) | 0xB8u, false);
            DrawCornerBox(pose.boxX, pose.boxY, pose.boxW, pose.boxH, 3.2f, col);
        }
        else if (g_EnemyVisualStyle == 3) // 3: Duz Kutu + Can Bari
        {
            DrawOutlinedRectBox(pose.boxX, pose.boxY, pose.boxW, pose.boxH, 3.2f, col);
        }
        else // 4: Sadece Kafa + Isik
        {
            if (pose.head.ok)
            {
                static constexpr uint32_t kHeadFill[4] = { 0x40u, 0x80u, 0xC0u, 0xFFu };
                static constexpr uint32_t kHeadOut[4]  = { 0x38u, 0x68u, 0x98u, 0xD0u };
                int ai = std::clamp(g_EnemyAlphaIndex, 0, 3);
                float headR = std::clamp(0.145f * pose.pxScale, 5.0f, 90.0f);
                DrawFilledCirclePx(pose.head.x, pose.head.y, headR + 2.0f, kHeadOut[ai]);
                DrawFilledCirclePx(pose.head.x, pose.head.y, headR, (col & 0xFFFFFF00u) | kHeadFill[ai]);
                float tipY = pose.head.y - PxY(headR + 8.0f);
                DrawOutlinedLine(pose.head.x - PxX(9.0f), tipY - PxY(9.0f), pose.head.x, tipY, 3.2f, 0xFFE600FFu);
                DrawOutlinedLine(pose.head.x + PxX(9.0f), tipY - PxY(9.0f), pose.head.x, tipY, 3.2f, 0xFFE600FFu);
            }
        }

        // Can cubugu (kutu stillerinde sol kenarda)
        if (g_EnemyVisualStyle == 2 || g_EnemyVisualStyle == 3)
        {
            int hp = ENTITY::GET_ENTITY_HEALTH(enemy);
            int maxHp = ENTITY::GET_ENTITY_MAX_HEALTH(enemy, FALSE);
            if (maxHp > 0)
            {
                float frac = std::clamp(static_cast<float>(hp) / static_cast<float>(maxHp), 0.0f, 1.0f);
                float barW = PxX(4.5f);
                float barX = pose.boxX - barW - PxX(4.0f);
                drawRect(barX - PxX(1.0f), pose.boxY - PxY(1.0f), barW + PxX(2.0f), pose.boxH + PxY(2.0f), 0x000000D8u);
                uint32_t hpCol = (frac > 0.6f) ? 0x00FF5FFFu : (frac > 0.3f) ? 0xFFE600FFu : 0xFF2222FFu;
                drawRect(barX, pose.boxY + pose.boxH * (1.0f - frac), barW, pose.boxH * frac, hpCol);
            }
        }

        // Temiz mesafe etiketi (kafa ustu, cakisimsiz)
        char lbl[24] = {};
        std::snprintf(lbl, sizeof(lbl), "%.0f m", dist);
        float lblX = pose.head.ok ? pose.head.x : (pose.boxX + pose.boxW * 0.5f);
        float lblY = pose.boxY - PxY((g_EnemyVisualStyle == 1 || g_EnemyVisualStyle == 4) ? 32.0f : 22.0f);
        DrawTextShadow(lbl, lblX, lblY, 0.0165f, col, 1);
    }

    // ---- Arac Cagirma (Vehicle Spawner) ----
    const char* VehicleCatLabel(int cat)
    {
        static const char* const kCatNames[9] = {
            "Favori & Süper",
            "Spor & Coupe",
            "Sedan & Klasik",
            "SUV & Arazi",
            "Motosiklet & ATV",
            "Helikopter & Uçak",
            "Tekne & Airboat",
            "Polis & Ağır",
            "Tüm Araçlar (A-Z)"
        };
        return kCatNames[std::clamp(cat, 0, 8)];
    }

    bool ContainsCaseInsensitive(const char* hay, const std::string& needle)
    {
        if (needle.empty())
            return true;
        if (!hay)
            return false;
        size_t hlen = std::strlen(hay);
        size_t nlen = needle.size();
        if (nlen > hlen)
            return false;
        for (size_t i = 0; i <= hlen - nlen; ++i)
        {
            bool ok = true;
            for (size_t j = 0; j < nlen; ++j)
            {
                char a = hay[i + j];
                char b = needle[j];
                if (a >= 'A' && a <= 'Z') a += 32;
                if (b >= 'A' && b <= 'Z') b += 32;
                if (a != b) { ok = false; break; }
            }
            if (ok)
                return true;
        }
        return false;
    }

    void RebuildVehicleSearchList()
    {
        g_VehSearchIndices.clear();
        for (int i = 0; i < kGta6VehicleCount; ++i)
        {
            const auto& v = kGta6Vehicles[i];
            if (g_VehCatIndex != VCAT_ALL && v.cat != static_cast<uint8_t>(g_VehCatIndex))
                continue;
            if (!ContainsCaseInsensitive(v.name, g_VehSearch))
                continue;
            g_VehSearchIndices.push_back(i);
        }
        int totalRows = 3 + static_cast<int>(g_VehSearchIndices.size());
        if (g_VehMenuIndex >= totalRows)
            g_VehMenuIndex = std::max(0, totalRows - 1);
        if (g_VehMenuScroll > g_VehMenuIndex)
            g_VehMenuScroll = g_VehMenuIndex;
    }

    void SpawnSelectedVehicleFiber(int vehIdx, const Ped& me)
    {
        if (vehIdx < 0 || vehIdx >= kGta6VehicleCount || !SafeExists(me))
            return;

        const Gta6VehicleDef& def = kGta6Vehicles[vehIdx];
        Vector3 pos = SafeCoords(me);
        float heading = ENTITY::GET_ENTITY_HEADING(me);
        float rad = heading * 0.01745329252f;
        Vector3 fwd{ -std::sin(rad), std::cos(rad), 0.0f, 0.0f };

        Vehicle curVeh = PED::GET_VEHICLE_PED_IS_USING(me, FALSE);
        if (g_LastSpawnedVeh.valid() && SafeExists(g_LastSpawnedVeh))
        {
            if (curVeh != g_LastSpawnedVeh)
            {
                alignas(16) Entity oldEnt = g_LastSpawnedVeh;
                ENTITY::SET_ENTITY_AS_NO_LONGER_NEEDED(reinterpret_cast<Any>(&oldEnt));
                g_LastSpawnedVeh = {};
            }
        }

        if (g_SpawnWarpIn && SafeExists(curVeh))
            pos = SafeCoords(curVeh);

        float distAhead = g_SpawnWarpIn ? 3.0f : 5.5f;
        Vector3 spawnPos{
            pos.x + fwd.x * distAhead,
            pos.y + fwd.y * distAhead,
            pos.z + (def.isAirOrBoat ? 1.2f : 0.45f),
            0.0f
        };

        Vehicle spawned{};
        BOOL ok = spawnVehicle(def.modelKey, spawnPos, heading, &spawned);
        if (!ok || !SafeExists(spawned))
        {
            char msg[160] = {};
            std::snprintf(msg, sizeof(msg), "Araç Yüklenemedi: %s", def.name);
            ShowToast(msg, 0xFF5A5AFFu, 3.0);
            return;
        }

        if (!def.isAirOrBoat && !g_FlyModeEnabled)
            VEHICLE::SET_VEHICLE_ON_GROUND_PROPERLY(spawned, TRUE, 0, FALSE);
        VEHICLE::SET_VEHICLE_ENGINE_ON(spawned, TRUE, TRUE, FALSE);

        if (g_GodModeEnabled)
            SetVehicleGod(spawned, true);

        if (g_SpawnWarpIn)
            PED::SET_PED_INTO_VEHICLE(me, spawned, -1);

        g_LastSpawnedVeh = spawned;
        char msg[160] = {};
        std::snprintf(msg, sizeof(msg), "Araç Çağrıldı: %s", def.name);
        ShowToast(msg, 0x00E599FFu, 3.2);
    }

    // ---- Favori Konumlar (SadoMOD_GTA6_Favoriler.ini) ----
    std::wstring FavLocPath()
    {
        wchar_t path[MAX_PATH] = {};
        if (g_Module && GetModuleFileNameW(g_Module, path, MAX_PATH) > 0)
        {
            std::wstring p(path);
            size_t slash = p.find_last_of(L"\\/");
            if (slash != std::wstring::npos)
                return p.substr(0, slash + 1) + L"SadoMOD_GTA6_Favoriler.ini";
        }
        return L"SadoMOD_GTA6_Favoriler.ini";
    }

    void SaveFavoriteLocations()
    {
        std::wstring wpath = FavLocPath();
        FILE* f = nullptr;
        if (_wfopen_s(&f, wpath.c_str(), L"w") != 0 || !f)
            return;
        std::fprintf(f, "# SadoMOD GTA 6 Kayitli Favori Konumlar (Ad|X|Y|Z)\n");
        for (const auto& fav : g_FavLocations)
            std::fprintf(f, "%s|%.2f|%.2f|%.2f\n", fav.name.c_str(), fav.x, fav.y, fav.z);
        std::fclose(f);
    }

    void LoadFavoriteLocations()
    {
        g_FavLocations.clear();
        std::wstring wpath = FavLocPath();
        FILE* f = nullptr;
        if (_wfopen_s(&f, wpath.c_str(), L"r") != 0 || !f)
            return;
        char line[256] = {};
        while (std::fgets(line, sizeof(line), f))
        {
            if (line[0] == '#' || line[0] == ';' || line[0] == '\n' || line[0] == '\r')
                continue;
            char nameBuf[128] = {};
            float x = 0.0f, y = 0.0f, z = 0.0f;
            if (std::sscanf(line, " %127[^|]|%f|%f|%f", nameBuf, &x, &y, &z) == 4)
            {
                g_FavLocations.push_back(SavedFavLoc{ nameBuf, x, y, z });
            }
        }
        std::fclose(f);
    }

    void TeleportToCoordsFiber(float x, float y, float z, const char* label)
    {
        if (g_TeleportBusy)
        {
            ShowToast("[SadoMOD] IŞINLANMA DEVAM EDİYOR...", 0xFFE14AFF);
            return;
        }
        Ped me = PLAYER::PLAYER_PED_ID();
        Vehicle v = PED::GET_VEHICLE_PED_IS_USING(me, FALSE);
        Entity mover = SafeExists(v) ? static_cast<Entity>(v) : static_cast<Entity>(me);
        if (!SafeExists(mover) || IsPedDeadOrDown(me))
            return;

        g_TeleportBusy = true;
        ENTITY::FREEZE_ENTITY_POSITION(mover, TRUE);
        ENTITY::SET_ENTITY_INVINCIBLE(mover, TRUE);

        Vector3 dest{ x, y, z + 0.6f, 0.0f };
        if (z <= -900.0f)
        {
            // Otomatik zemin (Ground-Z) tespiti: durak / restoran / kuafor koordinatlari icin
            static const float kProbeHeights[] = { 35.0f, 110.0f, 10.0f, 220.0f, 400.0f };
            bool foundGround = false;
            float groundZ = 8.0f;
            for (float h : kProbeHeights)
            {
                Vector3 probeAt{ x, y, h, 0.0f };
                ENTITY::SET_ENTITY_COORDS(mover, probeAt, FALSE, FALSE, FALSE, FALSE, -1.0f);
                double stepEnd = NowSeconds() + 0.45;
                while (NowSeconds() < stepEnd)
                {
                    if (!SafeExists(mover))
                    {
                        g_TeleportBusy = false;
                        return;
                    }
                    STREAMING::REQUEST_COLLISION_AT_COORD(probeAt);
                    ENTITY::SET_ENTITY_COORDS(mover, probeAt, FALSE, FALSE, FALSE, FALSE, -1.0f);

                    alignas(16) float zBuf[4] = {};
                    alignas(16) float nBuf[4] = {};
                    Vector3 castFrom{ x, y, 800.0f, 0.0f };
                    if (MISC::GET_GROUND_Z_AND_NORMAL_FOR_3D_COORD(
                            castFrom, reinterpret_cast<Any>(zBuf), reinterpret_cast<Any>(nBuf)) &&
                        std::isfinite(zBuf[0]) && zBuf[0] > -20.0f)
                    {
                        groundZ = zBuf[0];
                        foundGround = true;
                        break;
                    }
                    WAIT(0);
                }
                if (foundGround)
                    break;
            }
            dest = Vector3{ x, y, groundZ + 1.0f, 0.0f };
        }

        ENTITY::SET_ENTITY_COORDS(mover, dest, FALSE, FALSE, FALSE, FALSE, -1.0f);

        // Ic mekan / zemin carpisma yuklenmesini bekle
        double waitUntil = NowSeconds() + 0.50;
        while (NowSeconds() < waitUntil)
        {
            if (!SafeExists(mover))
            {
                g_TeleportBusy = false;
                return;
            }
            STREAMING::REQUEST_COLLISION_AT_COORD(dest);
            ENTITY::SET_ENTITY_COORDS(mover, dest, FALSE, FALSE, FALSE, FALSE, -1.0f);
            WAIT(0);
        }

        if (SafeExists(mover))
        {
            ENTITY::SET_ENTITY_VELOCITY(mover, Vector3{ 0.0f, 0.0f, 0.0f, 0.0f });
            if (!g_FlyModeEnabled)
                ENTITY::FREEZE_ENTITY_POSITION(mover, FALSE);
            else
                g_FlyPos = dest;
            if (!g_GodModeEnabled && !(mover == me && g_FlyModeEnabled))
                ENTITY::SET_ENTITY_INVINCIBLE(mover, FALSE);
        }
        g_TeleportBusy = false;

        char msg[160] = {};
        std::snprintf(msg, sizeof(msg), "Işınlandın: %s", (label && label[0]) ? label : "Hedef Konum");
        ShowToast(msg, 0x00E599FFu, 3.4);
    }

    void TeleportToNearestTransitFiber(const Ped& me)
    {
        (void)me;
        if (kGta6TransitStopCount <= 0)
            return;
        static int s_LastStopIdx = -1;
        static uint32_t s_Rng = 0x5A0D0616u;
        s_Rng ^= static_cast<uint32_t>(GetTickCount64() & 0xFFFFFFFFu);
        s_Rng = s_Rng * 1664525u + 1013904223u;

        int pick = static_cast<int>(s_Rng % static_cast<uint32_t>(kGta6TransitStopCount));
        if (kGta6TransitStopCount > 1 && pick == s_LastStopIdx)
            pick = (pick + 1) % kGta6TransitStopCount;
        s_LastStopIdx = pick;

        const auto& stop = kGta6TransitStops[pick];
        TeleportToCoordsFiber(stop.x, stop.y, stop.z, stop.name);
    }

    const char* LocationCatLabel(int cat)
    {
        static const char* const kCatNames[9] = {
            "Favorilerim (Kayıtlı)",
            "Kuaför, Restoran, AVM & Bar",
            "Metro, Metrobüs & Havalimanı",
            "Evler, Moteller & Spor",
            "Modifiye, Oto & Silah",
            "Önemli Yerler & Bankalar",
            "Adalar, Yatlar & Manzara",
            "Askeri, Polis & Hapishane",
            "Tüm Mekanlar (A-Z)"
        };
        return kCatNames[std::clamp(cat, 0, 8)];
    }

    void RebuildLocationSearchList()
    {
        g_LocSearchIndices.clear();
        if (g_LocCatIndex == LCAT_FAVORITES || g_LocCatIndex == LCAT_ALL)
        {
            for (int i = 0; i < static_cast<int>(g_FavLocations.size()); ++i)
            {
                if (ContainsCaseInsensitive(g_FavLocations[i].name.c_str(), g_LocSearch))
                    g_LocSearchIndices.push_back(-1 - i);
            }
        }
        if (g_LocCatIndex != LCAT_FAVORITES)
        {
            for (int i = 0; i < kGta6LocationCount; ++i)
            {
                const auto& loc = kGta6Locations[i];
                if (g_LocCatIndex != LCAT_ALL && loc.cat != static_cast<uint8_t>(g_LocCatIndex))
                    continue;
                if (ContainsCaseInsensitive(loc.name, g_LocSearch) || ContainsCaseInsensitive(loc.desc, g_LocSearch))
                    g_LocSearchIndices.push_back(i);
            }
        }
        int totalRows = std::max(kLocHeaderRows + 1, kLocHeaderRows + static_cast<int>(g_LocSearchIndices.size()));
        if (g_LocMenuIndex >= totalRows)
            g_LocMenuIndex = std::max(0, totalRows - 1);
        if (g_LocMenuScroll > g_LocMenuIndex)
            g_LocMenuScroll = g_LocMenuIndex;
    }

    void SaveCurrentLocationToFavorites(const Ped& me)
    {
        if (!SafeExists(me))
            return;
        Vector3 pos = SafeCoords(me);
        char nameBuf[64] = {};
        std::snprintf(nameBuf, sizeof(nameBuf), "Favori Konum #%d (%.0f, %.0f)",
            static_cast<int>(g_FavLocations.size()) + 1, pos.x, pos.y);
        g_FavLocations.push_back(SavedFavLoc{ nameBuf, pos.x, pos.y, pos.z });
        SaveFavoriteLocations();
        RebuildLocationSearchList();
        char msg[128] = {};
        std::snprintf(msg, sizeof(msg), "Konum Kaydedildi: %s", nameBuf);
        ShowToast(msg, 0x00E599FFu, 3.2);
    }

    void GetLocationMenuItemDisplay(int index, const char** outLabel, char* outVal, size_t valCap, uint32_t* outCol, const char** outDesc)
    {
        if (index == 0)
        {
            *outLabel = "İşarete Git";
            *outDesc = "Haritadaki işaretli noktaya (Waypoint) zemini bekleyerek güvenle ışınlar.";
            std::snprintf(outVal, valCap, "⏎ GİT");
            *outCol = 0xFBBF24FFu;
            return;
        }
        if (index == 1)
        {
            *outLabel = "İşaret Değişince Otomatik Işınlan";
            *outDesc = "Haritada yeni işaret koyduğunuzda veya değiştirdiğinizde otomatik oraya ışınlar (150m yakınsa tekrarlamaz).";
            std::snprintf(outVal, valCap, "%s", g_AutoWaypointEnabled ? "● AÇIK" : "○ KAPALI");
            *outCol = g_AutoWaypointEnabled ? 0x2EE88AFFu : 0x94A3B8FFu;
            return;
        }
        if (index == 2)
        {
            *outLabel = "Kategori";
            *outDesc = "Sol / Sağ ok ile mekan kategorisini değiştir (AVM, Bar, Ulaşım, Favorilerim).";
            std::snprintf(outVal, valCap, "‹ %s ›", LocationCatLabel(g_LocCatIndex));
            *outCol = 0x38BDF8FFu;
            return;
        }
        if (index == 3)
        {
            *outLabel = "Ara";
            *outDesc = "Harf yazarak mekan ara (Delete: Temizle, Backspace: Sil / Geri).";
            if (g_LocSearch.empty())
            {
                std::snprintf(outVal, valCap, "(Yazarak Ara...)");
                *outCol = 0x94A3B8FFu;
            }
            else
            {
                std::snprintf(outVal, valCap, "[%s]", g_LocSearch.c_str());
                *outCol = 0xFBBF24FFu;
            }
            return;
        }
        if (index == 4)
        {
            *outLabel = "Konumu Favorile";
            *outDesc = "Bulunduğun yeri kalıcı favori listesine ekler.";
            std::snprintf(outVal, valCap, "+ KAYDET");
            *outCol = 0x00E599FFu;
            return;
        }
        if (index == 5)
        {
            *outLabel = "Rastgele Durak";
            *outDesc = "Vice City'deki 13 Metro / Metrobüs durağından rastgele birine ışınlar.";
            std::snprintf(outVal, valCap, "⏎ RASTGELE");
            *outCol = 0xFBBF24FFu;
            return;
        }

        int listIdx = index - kLocHeaderRows;
        if (listIdx >= 0 && listIdx < static_cast<int>(g_LocSearchIndices.size()))
        {
            int entry = g_LocSearchIndices[listIdx];
            if (entry < 0)
            {
                int favIdx = -1 - entry;
                if (favIdx >= 0 && favIdx < static_cast<int>(g_FavLocations.size()))
                {
                    *outLabel = g_FavLocations[favIdx].name.c_str();
                    *outDesc = "Kayıtlı favori konumun (Enter: Işınlan).";
                    std::snprintf(outVal, valCap, "★ IŞINLAN");
                    *outCol = 0xFBBF24FFu;
                    return;
                }
            }
            else if (entry < kGta6LocationCount)
            {
                const auto& loc = kGta6Locations[entry];
                *outLabel = loc.name;
                *outDesc = loc.desc;
                std::snprintf(outVal, valCap, "⏎ IŞINLAN");
                *outCol = 0x00E599FFu;
                return;
            }
        }

        *outLabel = (g_LocCatIndex == LCAT_FAVORITES) ? "Kayıtlı Favori Yok" : "Eşleşen Mekan Yok";
        *outDesc = (g_LocCatIndex == LCAT_FAVORITES)
            ? "Yukarıdan 'Bulunduğum Yeri Kaydet' ile kuaför/restoran/durak ekleyebilirsin."
            : "Farklı bir kategori seç veya Delete ile aramayı temizle.";
        outVal[0] = '\0';
        *outCol = 0x94A3B8FFu;
    }

    // ---- Erisilebilirlik Menusu (F5) - Kategorize Ana Menu & Alt Menuler ----
    void RebuildMissionSearchList();
    void RebuildWeaponSearchList();
    int GetActiveMenuVisibleRows();
    void GetVehicleMenuItemDisplay(int index, const char** outLabel, char* outVal, size_t valCap, uint32_t* outCol, const char** outDesc);

    void RebuildSuitList(const Ped& me);
    void RebuildStyleList(const Ped& me);

    void ActivateMenuItem(int index, int dir, int playerIdx, const Ped& me)
    {
        (void)playerIdx;
        switch (index)
        {
        case 0:
            if (dir > 0)
            {
                g_SubMenu = SUB_PLAYER_COMBAT;
                g_PlayerMenuIndex = 0;
                g_PlayerMenuScroll = 0;
            }
            return;
        case 1:
            if (dir > 0)
            {
                g_SubMenu = SUB_WEAPONS_MENU;
                RebuildWeaponSearchList();
            }
            return;
        case 2:
            if (dir > 0)
            {
                g_SubMenu = SUB_BODY_SHAPE;
                g_BodyMenuIndex = 0;
                g_BodyMenuScroll = 0;
            }
            return;
        case 3:
            if (dir > 0)
            {
                g_SubMenu = SUB_SUITS_MENU;
                RebuildSuitList(me);
            }
            return;
        case 4:
            if (dir > 0)
            {
                g_SubMenu = SUB_STYLE_MENU;
                RebuildStyleList(me);
            }
            return;
        case 5:
            if (dir > 0)
            {
                g_SubMenu = SUB_VISUAL_ASSIST;
                g_VisualMenuIndex = 0;
                g_VisualMenuScroll = 0;
            }
            return;
        case 6:
            if (dir > 0)
            {
                g_SubMenu = SUB_FLY_MODE;
                g_FlyMenuIndex = 0;
                g_FlyMenuScroll = 0;
            }
            return;
        case 7:
            if (dir > 0)
            {
                g_SubMenu = SUB_VEHICLE_SPAWNER;
                RebuildVehicleSearchList();
            }
            return;
        case 8:
            if (dir > 0)
            {
                g_SubMenu = SUB_TELEPORT_PLACES;
                RebuildLocationSearchList();
            }
            return;
        case 9:
            if (dir > 0)
            {
                g_SubMenu = SUB_WEATHER_CONDITIONS;
                g_WeatherMenuIndex = 0;
                g_WeatherMenuScroll = 0;
            }
            return;
        case 10:
            if (dir > 0)
            {
                g_SubMenu = SUB_STORY_MISSIONS;
                RebuildMissionSearchList();
            }
            return;
        case 11:
            if (dir > 0)
            {
                g_SubMenu = SUB_SETTINGS_MENU;
                g_SettingsMenuIndex = 0;
                g_SettingsMenuScroll = 0;
            }
            return;
        default:
            return;
        }
    }

    constexpr uint64_t kNidFirstPersonCameraMode   = 0xF800DCFF50A3EC2Bull;
    constexpr uint64_t kNidIsFirstPersonCameraMode = 0x6BA55EF6A2A154F5ull;
    constexpr uint64_t kNidIsGameplayCamRendering  = 0xB7CB1BED799F158Eull;
    constexpr uint64_t kNidGetVehiclePedIsInFp     = 0xE5D157829F6B52FEull;

    bool SetFirstPersonCamera(const Ped& me, bool wantOn, bool showToast)
    {
        if (!SafeNativeExists(kNidFirstPersonCameraMode))
        {
            if (showToast)
                ShowToast("[SadoMOD v2] 1. ŞAHIS KAMERA BU SÜRÜMDE DESTEKLENMİYOR!", 0xFF5A5AFFu);
            return false;
        }
        if (wantOn)
        {
            if (!SafeExists(me))
            {
                if (showToast)
                    ShowToast("[SadoMOD v2] KARAKTER HAZIR DEĞİL!", 0xFF5A5AFFu);
                return false;
            }
            if (SafeNativeExists(kNidGetVehiclePedIsInFp))
            {
                Entity veh = vh::invoke<Entity>(kNidGetVehiclePedIsInFp, me, false);
                if (SafeExists(veh))
                {
                    if (showToast)
                        ShowToast("[SadoMOD v2] 1. ŞAHIS KAMERA YAYA İKEN AÇILIR (Araçtan inin)", 0xFBBF24FFu);
                    return false;
                }
            }
            if (SafeNativeExists(kNidIsFirstPersonCameraMode))
                (void)vh::invoke<bool>(kNidIsFirstPersonCameraMode);
            if (SafeNativeExists(kNidIsGameplayCamRendering))
                (void)vh::invoke<bool>(kNidIsGameplayCamRendering);
        }
        vh::invoke<void>(kNidFirstPersonCameraMode, wantOn);
        g_FirstPersonEnabled = wantOn;
        if (showToast)
        {
            ShowToast(wantOn
                ? "[SadoMOD v2] 1. ŞAHIS KAMERA: AÇIK (F4: Kapat)"
                : "[SadoMOD v2] 1. ŞAHIS KAMERA: KAPALI (3. Şahıs)",
                wantOn ? 0x2EE88AFFu : 0xFBBF24FFu);
        }
        return true;
    }

    void ActivatePlayerMenuItem(int index, int dir, int playerIdx, const Ped& me)
    {
        switch (index)
        {
        case 0:
            g_GodModeEnabled = !g_GodModeEnabled;
            if (!g_GodModeEnabled)
            {
                DisableGodMode(me);
            }
            else
            {
                g_LastGodRagdollTick = 0.0;
                ApplyGodModeTick(me, true, true, NowSeconds());
            }
            break;
        case 1:
            g_NeverWantedEnabled = !g_NeverWantedEnabled;
            if (g_NeverWantedEnabled)
                ApplyNeverWanted(playerIdx, me, true, true);
            else
                DisableNeverWanted(playerIdx, me);
            break;
        case 2:
            g_VehicleGodRepairEnabled = !g_VehicleGodRepairEnabled;
            if (g_VehicleGodRepairEnabled)
            {
                Vehicle curVeh = PED::GET_VEHICLE_PED_IS_USING(me, FALSE);
                if (SafeExists(curVeh))
                {
                    RepairVehicleFull(curVeh);
                    SetVehicleGod(curVeh, true);
                    g_LastGodVehicle = curVeh;
                }
                ShowToast("[SadoMOD v2] ARAÇ TAMİRİ & HASARSIZLIK: AÇIK (Araç hasar almaz)", 0x2EE88AFFu);
            }
            else
            {
                DisableVehicleGodRepair(me);
                ShowToast("[SadoMOD v2] ARAÇ TAMİRİ: KAPALI (Araç normal hasar alır)", 0xFBBF24FFu);
            }
            break;
        case 3:
            SetFirstPersonCamera(me, !g_FirstPersonEnabled, true);
            return;
        case 4:
            g_SuperJumpIndex = (g_SuperJumpIndex + dir + 7) % 7;
            if (g_SuperJumpIndex == 0)
                g_SuperJumpEngine.Shutdown(g_GodModeEnabled);
            break;
        case 5:
            g_SuperJumpExplosive = !g_SuperJumpExplosive;
            break;
        case 6:
            g_CombatMovesEnabled = !g_CombatMovesEnabled;
            for (int k = '1'; k <= '5'; ++k)
                ConsumeKeyJustPressed(k);
            if (!g_CombatMovesEnabled)
            {
                g_CombatEngine.Shutdown(g_GodModeEnabled);
                ShowToast("[SadoMOD v2] ÖZEL DÖVÜŞ HAREKETLERİ: KAPALI", 0xFBBF24FFu, 2.2);
            }
            else
            {
                ShowToast("[SadoMOD v2] ÖZEL DÖVÜŞ AÇIK • 1:Ağır Darbe • 2:Boğuşma • 3:Yere Çalma • 4:3'lü Kombo • 5:Ters Takla", 0x2EE88AFFu, 4.2);
            }
            break;
        case 7:
            g_BodyguardWeaponIdx = (g_BodyguardWeaponIdx + dir + kGuardWeaponCount) % kGuardWeaponCount;
            if (!g_Bodyguards.empty())
                g_PendingReequipBodyguards = true;
            break;
        case 8:
            if (dir > 0)
                g_PendingSpawnBodyguard = true;
            return;
        case 9:
            g_BodyguardGenderIdx = (g_BodyguardGenderIdx + dir + 3) % 3;
            break;
        case 10:
            if (dir > 0)
                g_PendingClearBodyguards = true;
            return;
        case 11:
            if (dir > 0)
                g_PendingSpawnMandy = true;
            return;
        case 12:
            g_MandyWeaponIdx = (g_MandyWeaponIdx + dir + (kGuardWeaponCount + 1)) % (kGuardWeaponCount + 1);
            if (g_MandyEngine.IsCompanionAlive())
                g_PendingReequipMandy = true;
            break;
        case 13:
            g_MandyGodModeEnabled = !g_MandyGodModeEnabled;
            if (g_MandyEngine.IsCompanionAlive())
                ApplyMandyGodMode(g_MandyEngine.companionPed, g_MandyGodModeEnabled);
            ShowToast(g_MandyGodModeEnabled
                ? "[SadoMOD v2] MANDY - ÖLÜMSÜZLÜK: AÇIK"
                : "[SadoMOD v2] MANDY - ÖLÜMSÜZLÜK: KAPALI",
                g_MandyGodModeEnabled ? 0x2EE88AFFu : 0xFBBF24FFu, 2.4);
            break;
        case 14:
            g_MandyConvoyMode = !g_MandyConvoyMode;
            g_MandyEngine.companionConvoyMode = g_MandyConvoyMode;
            if (!g_MandyConvoyMode)
                CleanupMandyConvoyVehicle();
            ShowToast(g_MandyConvoyMode
                ? "[SadoMOD v2] MANDY KONVOY MODU: AÇIK (Kendi spor arabasıyla takip eder)"
                : "[SadoMOD v2] MANDY KONVOY MODU: KAPALI (Yan koltuğuna biner)",
                g_MandyConvoyMode ? 0xF472B6FFu : 0x38BDF8FFu, 2.8);
            break;
        case 15:
            if (dir > 0)
                g_PendingDismissMandy = true;
            return;
        case 16:
            g_PendingMandyTransform = g_CachedIsMandy ? 2 : 1;
            return;
        case 17:
            g_MandyReturnCharMode = (g_MandyReturnCharMode + dir + 3) % 3;
            return;
        case 18:
            g_MoneyAmountIdx = (g_MoneyAmountIdx + dir + 8) % 8;
            return;
        case 19:
            if (dir > 0)
                g_PendingMoneyOp = 1;
            return;
        case 20:
            if (dir > 0)
                g_PendingMoneyOp = 2;
            return;
        default:
            break;
        }
        SaveSettings();
    }

    void ActivateVisualMenuItem(int index, int dir)
    {
        switch (index)
        {
        case 0:
            g_EspEnabled = !g_EspEnabled;
            break;
        case 1:
            g_EnemyVisualStyle = (g_EnemyVisualStyle + dir + 5) % 5;
            break;
        case 2:
            g_EnemyColorIndex = (g_EnemyColorIndex + dir + 5) % 5;
            break;
        case 3:
            g_EnemyAlphaIndex = (g_EnemyAlphaIndex + dir + 4) % 4;
            break;
        case 4:
            g_CrosshairStyle = (g_CrosshairStyle + dir + 6) % 6;
            break;
        case 5:
            g_CrosshairSize = (g_CrosshairSize + dir + 4) % 4;
            break;
        case 6:
            g_CrosshairColor = (g_CrosshairColor + dir + 5) % 5;
            break;
        case 7:
            g_CrosshairAlwaysOn = !g_CrosshairAlwaysOn;
            break;
        default:
            break;
        }
        SaveSettings();
    }

    void ActivateFlyMenuItem(int index, int dir, const Ped& me)
    {
        switch (index)
        {
        case 0: {
            bool wantOn = !g_SadoNoclip.Enabled();
            if (g_FlyModeEnabled)
            {
                g_FlyModeEnabled = false;
                ReleaseFlyEntity(me);
            }
            if (g_SadoNoclip.SetEnabled(wantOn))
            {
                if (wantOn)
                {
                    // Menuyu kapat ki fare ve WASD ucusu aninda baslasin
                    g_MenuOpen = false;
                    g_SubMenu = SUB_NONE;
                    g_ModernSidebarFocus = false;
                    g_ModernMouseInit = false;
                    g_BlockCloseKeysUntil = NowSeconds() + 0.25;
                }
                ShowToast(wantOn
                    ? "[SadoMOD] SERBEST UÇUŞ (NOCLIP): AÇIK • Fare + WASD / Space / Ctrl • F2: Kapat"
                    : "[SadoMOD] SERBEST UÇUŞ (NOCLIP): KAPALI",
                    wantOn ? 0x2EE88AFFu : 0xFBBF24FFu, 3.6);
            }
            else
                ShowToast("[SadoMOD] SERBEST UÇUŞ AÇILAMADI!", 0xFF5A5AFFu);
            break;
        }
        case 1:
            g_SadoNoclip.StepSpeed(dir);
            break;
        case 2:
            g_SadoNoclip.StepTransparency(dir);
            break;
        default:
            break;
        }
        SaveSettings();
    }

    void GetMenuItemDisplay(int index, const char** outLabel, char* outVal, size_t valCap, uint32_t* outCol, const char** outDesc)
    {
        switch (index)
        {
        case 0:
            *outLabel = "Oyuncu & Koruma";
            *outDesc = "Ölümsüzlük, polis, araç tamiri, 1. şahıs kamera, yüksek zıplama, silahlı koruma ve para çekme.";
            std::snprintf(outVal, valCap, "AÇ ▸");
            *outCol = 0x2EE88AFFu;
            break;
        case 1:
            *outLabel = "Silahlar (106 Silah)";
            *outDesc = "Sınırsız mermi, istediğin silahı al/kuşan + elindeki silahı bırakarak yer aç.";
            std::snprintf(outVal, valCap, "AÇ ▸");
            *outCol = 0xFBBF24FFu;
            break;
        case 2:
            *outLabel = "Lucia & Vücut Geliştirme";
            *outDesc = "Lucia (ve Jason) için canlı kas ve yağ geliştirme profilleri (kayda yazmaz).";
            std::snprintf(outVal, valCap, "%s", g_BodyShapeEnabled ? "● AÇIK ▸" : "AÇ ▸");
            *outCol = g_BodyShapeEnabled ? 0x2EE88AFFu : 0xF472B6FFu;
            break;
        case 3:
            *outLabel = "Kıyafet (Takım, Bikini & Crop)";
            *outDesc = "Takımlar, şık dekolte elbiseler, 18 bikini, 18 crop+şort kombini ve Çıplak (kıyafetsiz) seçeneği.";
            std::snprintf(outVal, valCap, "AÇ ▸");
            *outCol = 0xE2E8F0FFu;
            break;
        case 4:
            *outLabel = "Stil (Saç, Renk & Aksesuar)";
            *outDesc = "Kısa/Orta/Uzun saç stilleri, 28 canlı saç rengi, Jason sakal/bıyık, gözlük, saat ve şapka.";
            std::snprintf(outVal, valCap, "%s", g_ActiveHairColorHash ? "● RENKLİ ▸" : "AÇ ▸");
            *outCol = 0xF472B6FFu;
            break;
        case 5:
            *outLabel = "Görünüm (Düşman & Nişangah)";
            *outDesc = "Düşman işaretçi (F3), vücut dolgusu, renkler ve nişangah ayarları.";
            std::snprintf(outVal, valCap, "AÇ ▸");
            *outCol = 0x38BDF8FFu;
            break;
        case 6:
            *outLabel = "Uçma Modu (F2)";
            *outDesc = "Serbest Uçuş (Noclip), hız, saydamlık ve F2 kısayol ayarları.";
            std::snprintf(outVal, valCap, "%s", (g_FlyModeEnabled || g_SadoNoclip.Enabled()) ? "● AÇIK ▸" : "AÇ ▸");
            *outCol = (g_FlyModeEnabled || g_SadoNoclip.Enabled()) ? 0x2EE88AFFu : 0x38BDF8FFu;
            break;
        case 7:
            *outLabel = "Araç Çağır";
            *outDesc = "290+ araba, motor, helikopter ve tekneyi kategori/arama ile çağır.";
            std::snprintf(outVal, valCap, "AÇ ▸");
            *outCol = 0x00E599FFu;
            break;
        case 8:
            *outLabel = "Işınlanma";
            *outDesc = "İşaret değişince otomatik ışınlan, 206 mekan ve favoriler.";
            std::snprintf(outVal, valCap, "%s", g_AutoWaypointEnabled ? "● AÇIK ▸" : "AÇ ▸");
            *outCol = g_AutoWaypointEnabled ? 0x2EE88AFFu : 0x00E599FFu;
            break;
        case 9:
            *outLabel = "Hava Durumu";
            *outDesc = "24 hava durumu (F8), gündüz kilidi, yağmur, rüzgar, dalga, saat ve görüş.";
            std::snprintf(outVal, valCap, "AÇ ▸");
            *outCol = 0xBAE6FDFFu;
            break;
        case 10:
            *outLabel = "Görevler (145 Görev)";
            *outDesc = "Bölüm 1–5 tüm hikaye/yan görevleri ANINDA başlat (%100 save uyumlu) veya aktif görevi yönet.";
            std::snprintf(outVal, valCap, "AÇ ▸");
            *outCol = 0xFBBF24FFu;
            break;
        case 11: {
            static const char* const tNames[] = { "Klasik", "Yan Menü", "Üst Sekme", "Kompakt" };
            *outLabel = "Ayarlar (Stil, Renk & Boyut)";
            *outDesc = "4 arayüz görünüm stili, arka plan rengi, arka plan opaklığı ve menü boyutu.";
            std::snprintf(outVal, valCap, "%s ▸", tNames[std::clamp(g_UiThemeMode, 0, 3)]);
            *outCol = 0x38BDF8FFu;
            break;
        }
        default:
            *outLabel = "";
            *outDesc = "";
            outVal[0] = '\0';
            *outCol = 0xFFFFFFFFu;
            break;
        }
    }

    void GetPlayerMenuItemDisplay(int index, const char** outLabel, char* outVal, size_t valCap, uint32_t* outCol, const char** outDesc)
    {
        auto setBool = [&](bool on) {
            std::snprintf(outVal, valCap, "%s", on ? "● AÇIK" : "○ KAPALI");
            *outCol = on ? 0x2EE88AFFu : 0x94A3B8FFu;
        };
        switch (index)
        {
        case 0:
            *outLabel = "Ölümsüzlük";
            *outDesc = "Karakter ölümsüz, yere düşme ve motordan uçma yok (araç hasarını Araç Tamiri yönetir).";
            setBool(g_GodModeEnabled);
            break;
        case 1:
            *outLabel = "Polis Aranması";
            *outDesc = "Kapalıyken aranma yıldızı çıkmaz ve polis saldırmaz; açıkken normal polis aranması çalışır.";
            setBool(!g_NeverWantedEnabled);
            break;
        case 2:
            *outLabel = "Araç Tamiri";
            *outDesc = "Açıkken bindiğin araç anında tamir edilir ve hiç hasar almaz; kapalıyken normal hasar alır.";
            setBool(g_VehicleGodRepairEnabled);
            break;
        case 3:
            *outLabel = "1. Şahıs Kamera (F4)";
            *outDesc = "Yaya iken birinci şahıs (FPS) kamera açısını açar veya kapatır. Oyun içinde F4 ile de geçiş yapabilirsiniz.";
            setBool(g_FirstPersonEnabled);
            break;
        case 4: {
            static const char* const kJumps[7] = { "‹ Kapalı ›", "‹ 3m ›", "‹ 5m ›", "‹ 8m ›", "‹ 12m ›", "‹ 20m ›", "‹ 30m ›" };
            *outLabel = "Yüksek Zıplama";
            *outDesc = "Süper zıplama yüksekliğini seçin (3m – 30m). İnişte düşme hasarı ve ragdoll korumalıdır.";
            std::snprintf(outVal, valCap, "%s", kJumps[std::clamp(g_SuperJumpIndex, 0, 6)]);
            *outCol = (g_SuperJumpIndex > 0) ? 0x2EE88AFFu : 0x94A3B8FFu;
            break;
        }
        case 5:
            *outLabel = "Patlayıcı İniş (Zıplama)";
            *outDesc = "Yüksek zıplamadan yere indiğinizde etrafta şok patlaması oluşturur (size zarar vermez).";
            setBool(g_SuperJumpExplosive);
            break;
        case 6:
            *outLabel = "Özel Dövüş Hareketleri (1–5)";
            *outDesc = "1:Ağır Darbe, 2:Yakalama & Boğuşma, 3:Koşarak Yere Çalma (Tackle), 4:3'lü Kombo, 5:Geriye Ters Takla.";
            setBool(g_CombatMovesEnabled);
            break;
        case 7: {
            static const char* const kWeps[5] = {
                "‹ Taarruz Tüfeği ›",
                "‹ Hafif Makineli ›",
                "‹ Pompalı Tüfek ›",
                "‹ Tabanca ›",
                "‹ Makineli Tüfek ›"
            };
            *outLabel = "Koruma Silahı";
            *outDesc = "Korumaların kullanacağı silahı seçin (aktif korumalar da anında yeni silaha geçer).";
            std::snprintf(outVal, valCap, "%s", kWeps[std::clamp(g_BodyguardWeaponIdx, 0, 4)]);
            *outCol = 0xFBBF24FFu;
            break;
        }
        case 8: {
            int alive = CountAliveBodyguards();
            *outLabel = "Silahlı Koruma Çağır";
            *outDesc = "Sizi takip eden, polis dahil tüm düşmanlara ateş eden silahlı koruma çağırır (en fazla 3 koruma).";
            std::snprintf(outVal, valCap, "+ ÇAĞIR (%d/%d)", alive, kMaxBodyguards);
            *outCol = (alive < kMaxBodyguards) ? 0x00E599FFu : 0xFBBF24FFu;
            break;
        }
        case 9: {
            static const char* const kGenders[3] = { "‹ Rastgele ›", "‹ Kadın ›", "‹ Erkek ›" };
            int gi = std::clamp(g_BodyguardGenderIdx, 0, 2);
            *outLabel = "Koruma Cinsiyeti";
            *outDesc = "Silahlı Koruma Çağır'a bastığınızda çağrılacak korumanın cinsiyetini seçin (Rastgele, Kadın veya Erkek).";
            std::snprintf(outVal, valCap, "%s", kGenders[gi]);
            *outCol = (gi == 1) ? 0xF472B6FFu : (gi == 2 ? 0x60A5FAFFu : 0x38BDF8FFu);
            break;
        }
        case 10:
            *outLabel = "Korumaları Gönder";
            *outDesc = "Çağrılmış tüm silahlı korumaları gruptan çıkarır ve sahneden kaldırır.";
            std::snprintf(outVal, valCap, "⏎ GÖNDER");
            *outCol = 0xFF7B7BFFu;
            break;
        case 11: {
            bool alive = g_MandyEngine.IsCompanionAlive();
            *outLabel = "Mandy'i Yanına Çağır";
            *outDesc = "Mandy karakterini (cs_mandy) hemen yanınıza çağırır; araca biner/iner, seçili silahla sizi korur.";
            std::snprintf(outVal, valCap, "%s", alive ? "⏎ YANINA GETİR" : "+ ÇAĞIR");
            *outCol = alive ? 0xF472B6FFu : 0x00E599FFu;
            break;
        }
        case 12: {
            static const char* const kMandyWeps[6] = {
                "‹ Silahsız ›",
                "‹ Taarruz Tüfeği ›",
                "‹ Hafif Makineli ›",
                "‹ Pompalı Tüfek ›",
                "‹ Tabanca ›",
                "‹ Makineli Tüfek ›"
            };
            *outLabel = "Mandy'in Silahı";
            *outDesc = "Yanınıza çağırdığınız Mandy'in eline silah verin (silahlıyken polis dahil düşmanlara ateş edip sizi korur).";
            std::snprintf(outVal, valCap, "%s", kMandyWeps[std::clamp(g_MandyWeaponIdx, 0, 5)]);
            *outCol = (g_MandyWeaponIdx > 0) ? 0xF472B6FFu : 0x94A3B8FFu;
            break;
        }
        case 13:
            *outLabel = "Mandy - Ölümsüzlük";
            *outDesc = "Açıkken yanınıza çağırdığınız Mandy çatışmada hiç hasar almaz, yere düşmez ve ölmez.";
            setBool(g_MandyGodModeEnabled);
            break;
        case 14:
            *outLabel = "Mandy - Konvoy Modu";
            *outDesc = "Açıkken kara araçlarında Mandy kendi spor arabasıyla (Coquette D10) konvoy halinde gelir; tekne/helikopterde yanına biner.";
            setBool(g_MandyConvoyMode);
            break;
        case 15:
            *outLabel = "Mandy'i Gönder";
            *outDesc = "Yanınıza çağırdığınız Mandy karakterini sahneden kaldırır.";
            std::snprintf(outVal, valCap, "⏎ GÖNDER");
            *outCol = g_MandyEngine.IsCompanionAlive() ? 0xFF7B7BFFu : 0x94A3B8FFu;
            break;
        case 16:
            *outLabel = "Mandy'ye Dönüş";
            *outDesc = "Açıkken Mandy olarak oynarsınız (Kıyafet, Stil ve Vücut ayarları uygulanabilir); kapalıyken seçili ana karaktere döner.";
            setBool(g_CachedIsMandy);
            break;
        case 17: {
            static const char* const v[] = { "‹ Önceki Karakter ›", "‹ Lucia ›", "‹ Jason ›" };
            *outLabel = "Seçili Karakter";
            *outDesc = "Mandy'ye Dönüş'ü kapattığınızda dönülecek ana karakteri seçin (Sol / Sağ).";
            std::snprintf(outVal, valCap, "%s", v[std::clamp(g_MandyReturnCharMode, 0, 2)]);
            *outCol = (g_MandyReturnCharMode == 1) ? 0xF472B6FFu : (g_MandyReturnCharMode == 2 ? 0x60A5FAFFu : 0x38BDF8FFu);
            break;
        }
        case 18: {
            static char sMoneyDesc[192] = {};
            char wBuf[32] = {}, bBuf[32] = {}, sBuf[32] = {};
            FormatMoneyTr(g_CachedWalletMoney, wBuf, sizeof(wBuf));
            FormatMoneyTr(g_CachedBankMoney, bBuf, sizeof(bBuf));
            FormatMoneyTr(g_CachedSavingsMoney, sBuf, sizeof(sBuf));
            if (g_CachedWalletMoney >= 0 || g_CachedBankMoney >= 0)
                std::snprintf(sMoneyDesc, sizeof(sMoneyDesc),
                    "Cüzdan: %s  |  Banka: %s  |  Birikim: %s  — Sol / Sağ okla miktar seçin.",
                    wBuf, bBuf, sBuf);
            else
                std::snprintf(sMoneyDesc, sizeof(sMoneyDesc),
                    "Çekilecek veya yatırılacak para miktarını Sol / Sağ ok ile seçin ($1.000 – $5.000.000).");
            *outLabel = "Para Miktarı";
            *outDesc = sMoneyDesc;
            std::snprintf(outVal, valCap, "‹ %s ›", kMoneyPresetLabels[std::clamp(g_MoneyAmountIdx, 0, 7)]);
            *outCol = 0xFBBF24FFu;
            break;
        }
        case 19:
            *outLabel = "Cüzdana Para Çek (Nakit)";
            *outDesc = "ATM'ye gitmeden seçili tutarı anında elindeki nakit cüzdana aktarır (gerçek oyun işlemi).";
            std::snprintf(outVal, valCap, "⏎ NAKİT ÇEK");
            *outCol = 0x2EE88AFFu;
            break;
        case 20:
            *outLabel = "Bankaya Para Yatır (BuckMe)";
            *outDesc = "Seçili tutarı doğrudan BuckMe banka hesabına yatırır.";
            std::snprintf(outVal, valCap, "⏎ YATIR");
            *outCol = 0x38BDF8FFu;
            break;
        default:
            *outLabel = "";
            *outDesc = "";
            outVal[0] = '\0';
            *outCol = 0xFFFFFFFFu;
            break;
        }
    }

    void GetVisualMenuItemDisplay(int index, const char** outLabel, char* outVal, size_t valCap, uint32_t* outCol, const char** outDesc)
    {
        auto setBool = [&](bool on) {
            std::snprintf(outVal, valCap, "%s", on ? "● AÇIK" : "○ KAPALI");
            *outCol = on ? 0x2EE88AFFu : 0x94A3B8FFu;
        };
        switch (index)
        {
        case 0:
            *outLabel = "Düşman İşaretçi (F3)";
            *outDesc = "Sadece saldıran düşmanları işaretler (sivil ve hayvanları atlar).";
            setBool(g_EspEnabled);
            break;
        case 1: {
            static const char* const v[] = {
                "‹ Vücut Dolgu ›",
                "‹ Kalın + Ok ›",
                "‹ Köşeli Kutu ›",
                "‹ Düz Kutu ›",
                "‹ Kafa + Işık ›"
            };
            *outLabel = "İşaret Stili";
            *outDesc = "Düşman vücut dolgusu, kutu veya kafa hedefi stili seçer.";
            std::snprintf(outVal, valCap, "%s", v[std::clamp(g_EnemyVisualStyle, 0, 4)]);
            *outCol = 0x38BDF8FFu;
            break;
        }
        case 2: {
            static const char* const v[] = { "‹ Kırmızı ›", "‹ Sarı ›", "‹ Turkuaz ›", "‹ Pembe ›", "‹ Beyaz ›" };
            *outLabel = "İşaret Rengi";
            *outDesc = "Düşman işaretçi ve 3D ışık rengini değiştirir.";
            std::snprintf(outVal, valCap, "%s", v[std::clamp(g_EnemyColorIndex, 0, 4)]);
            *outCol = 0x38BDF8FFu;
            break;
        }
        case 3: {
            static const char* const v[] = { "‹ %25 ›", "‹ %50 ›", "‹ %75 ›", "‹ %100 ›" };
            *outLabel = "Dolgu Saydamlığı";
            *outDesc = "Düşman dolgusunun saydamlık oranını ayarlar.";
            std::snprintf(outVal, valCap, "%s", v[std::clamp(g_EnemyAlphaIndex, 0, 3)]);
            *outCol = 0x38BDF8FFu;
            break;
        }
        case 4: {
            static const char* const v[] = { "‹ Daire ›", "‹ Artı (+) ›", "‹ Daire+Artı ›", "‹ Nokta ›", "‹ T-Stil ›", "‹ Kapalı ›" };
            *outLabel = "Nişangah (F7)";
            *outDesc = "Ekran ortası nişangah stili (Oyun içinde F7'ye basarak stiller arasında gezip kapatabilirsiniz).";
            std::snprintf(outVal, valCap, "%s", v[std::clamp(g_CrosshairStyle, 0, 5)]);
            *outCol = (g_CrosshairStyle == 5) ? 0x94A3B8FFu : 0x38BDF8FFu;
            break;
        }
        case 5: {
            static const char* const v[] = { "‹ Normal ›", "‹ Büyük ›", "‹ Çok Büyük ›", "‹ Dev ›" };
            *outLabel = "Nişangah Boyutu";
            *outDesc = "Nişangah büyüklüğünü ve çizgi kalınlığını ayarlar.";
            std::snprintf(outVal, valCap, "%s", v[std::clamp(g_CrosshairSize, 0, 3)]);
            *outCol = 0x38BDF8FFu;
            break;
        }
        case 6: {
            static const char* const v[] = { "‹ Yeşil ›", "‹ Sarı ›", "‹ Turkuaz ›", "‹ Beyaz ›", "‹ Kırmızı ›" };
            *outLabel = "Nişangah Rengi";
            *outDesc = "Yüksek kontrastlı nişangah rengi seçer.";
            std::snprintf(outVal, valCap, "%s", v[std::clamp(g_CrosshairColor, 0, 4)]);
            *outCol = 0x38BDF8FFu;
            break;
        }
        case 7:
            *outLabel = "Nişangah Modu";
            *outDesc = "Her zaman görünür veya sadece silah elde/nişan alırken.";
            std::snprintf(outVal, valCap, "%s", g_CrosshairAlwaysOn ? "‹ Her Zaman ›" : "‹ Sadece Silah ›");
            *outCol = 0x38BDF8FFu;
            break;
        default:
            *outLabel = "";
            *outDesc = "";
            outVal[0] = '\0';
            *outCol = 0xFFFFFFFFu;
            break;
        }
    }

    void GetFlyMenuItemDisplay(int index, const char** outLabel, char* outVal, size_t valCap, uint32_t* outCol, const char** outDesc)
    {
        auto setBool = [&](bool on) {
            std::snprintf(outVal, valCap, "%s", on ? "● AÇIK" : "○ KAPALI");
            *outCol = on ? 0x2EE88AFFu : 0x94A3B8FFu;
        };
        switch (index)
        {
        case 0:
            *outLabel = "Serbest Uçuş (Noclip) (F2)";
            *outDesc = "Yaya veya araçla duvarlardan geçerek fare/WASD ile uçun (Space/Ctrl yukarı-aşağı, Shift hızlı, Alt yavaş, F2 ile aç/kapat).";
            setBool(g_SadoNoclip.Enabled());
            break;
        case 1:
            *outLabel = "Uçuş Hızı";
            *outDesc = "Serbest Uçuş (Noclip) hız çarpanı (0.1x – 10.0x, Sol / Sağ ok ile ayarlayın).";
            std::snprintf(outVal, valCap, "‹ %.1fx ›", g_SadoNoclip.SpeedFactor());
            *outCol = 0x38BDF8FFu;
            break;
        case 2:
            *outLabel = "Uçuş Saydamlığı";
            *outDesc = "Serbest Uçuş açıkken karakter, araç ve silahların saydamlığı (%0 – %100, Sol / Sağ ok).";
            std::snprintf(outVal, valCap, "‹ %%%d ›", g_SadoNoclip.Transparency());
            *outCol = 0x38BDF8FFu;
            break;
        default:
            *outLabel = "";
            *outDesc = "";
            outVal[0] = '\0';
            *outCol = 0xFFFFFFFFu;
            break;
        }
    }

    void GetWeatherMenuItemDisplay(int index, const char** outLabel, char* outVal, size_t valCap, uint32_t* outCol, const char** outDesc)
    {
        auto setBool = [&](bool on) {
            std::snprintf(outVal, valCap, "%s", on ? "● AÇIK" : "○ KAPALI");
            *outCol = on ? 0x2EE88AFFu : 0x94A3B8FFu;
        };

        switch (index)
        {
        case 0: {
            int w = std::clamp(g_WeatherIndex, 0, kWeatherPresetCount - 1);
            *outLabel = "Hava Durumu (F8)";
            *outDesc = kWeatherPresets[w].trDesc;
            std::snprintf(outVal, valCap, "‹ %s ›", kWeatherPresets[w].trLabel);
            *outCol = 0x38BDF8FFu;
            break;
        }
        case 1:
            *outLabel = "Gündüz Kilidi";
            *outDesc = "Saati 12:00 öğle ve havayı güneşli tutarak karanlığı açar.";
            setBool(g_DaylightLockEnabled);
            break;
        case 2:
            *outLabel = "Hava Kilidi";
            *outDesc = "Seçili hava durumunu sabit tutar, oyunun değiştirmesini engeller.";
            setBool(g_WeatherLocked);
            break;
        case 3:
            *outLabel = "Rastgele Hava";
            *outDesc = "24 GTA 6 hava durumundan rastgele birini anında uygular.";
            std::snprintf(outVal, valCap, "⏎ UYGULA");
            *outCol = 0xFBBF24FFu;
            break;
        case 4: {
            static const char* const v[] = { "‹ Kapalı ›", "‹ 1 Dk ›", "‹ 3 Dk ›", "‹ 5 Dk ›", "‹ 10 Dk ›" };
            *outLabel = "Hava Döngüsü";
            *outDesc = "Seçilen aralıkta havayı otomatik olarak farklı koşullara geçirir.";
            std::snprintf(outVal, valCap, "%s", v[std::clamp(g_WeatherCycleIndex, 0, 4)]);
            *outCol = (g_WeatherCycleIndex > 0) ? 0x2EE88AFFu : 0x94A3B8FFu;
            break;
        }
        case 5: {
            static const char* const v[] = { "‹ Otomatik ›", "‹ %0 Kuru ›", "‹ %25 ›", "‹ %50 ›", "‹ %75 ›", "‹ %100 ›" };
            *outLabel = "Yağmur";
            *outDesc = "Yağmur yoğunluğunu ve yol ıslaklığını anlık olarak ayarlar.";
            std::snprintf(outVal, valCap, "%s", v[std::clamp(g_RainLevelIndex, 0, 5)]);
            *outCol = 0x38BDF8FFu;
            break;
        }
        case 6: {
            static const char* const v[] = { "‹ Otomatik ›", "‹ 0 m/s ›", "‹ 4 m/s ›", "‹ 10 m/s ›", "‹ 20 m/s ›", "‹ 35 m/s ›" };
            *outLabel = "Rüzgar Hızı";
            *outDesc = "Ağaçları, yağmuru ve ortamı etkileyen rüzgar hızını belirler.";
            std::snprintf(outVal, valCap, "%s", v[std::clamp(g_WindSpeedIndex, 0, 5)]);
            *outCol = 0x38BDF8FFu;
            break;
        }
        case 7: {
            static const char* const v[] = {
                "‹ Otomatik ›", "‹ Kuzey ›", "‹ Kuzeydoğu ›", "‹ Doğu ›",
                "‹ Güneydoğu ›", "‹ Güney ›", "‹ Güneybatı ›", "‹ Batı ›", "‹ Kuzeybatı ›"
            };
            *outLabel = "Rüzgar Yönü";
            *outDesc = "Rüzgarın estiği pusula yönünü ayarlar.";
            std::snprintf(outVal, valCap, "%s", v[std::clamp(g_WindDirIndex, 0, 8)]);
            *outCol = 0x38BDF8FFu;
            break;
        }
        case 8: {
            static const char* const v[] = { "‹ Normal ›", "‹ Sakin ›", "‹ Hafif ›", "‹ Dalgalı ›", "‹ Fırtına ›", "‹ Dev ›" };
            *outLabel = "Dalga Boyu";
            *outDesc = "Deniz ve okyanus dalga şiddetini ayarlar.";
            std::snprintf(outVal, valCap, "%s", v[std::clamp(g_WaveLevelIndex, 0, 5)]);
            *outCol = 0x38BDF8FFu;
            break;
        }
        case 9:
            *outLabel = "Şimşek Çaktır";
            *outDesc = "Gökyüzünde anında şimşek parlaması oluşturur.";
            std::snprintf(outVal, valCap, "⏎ ÇAKTIR");
            *outCol = 0xFBBF24FFu;
            break;
        case 10: {
            static const char* const v[] = {
                "‹ Değiştirme ›", "‹ 06:00 Şafak ›", "‹ 09:00 Sabah ›", "‹ 12:00 Öğle ›",
                "‹ 16:30 İkindi ›", "‹ 19:30 Akşam ›", "‹ 22:30 Gece ›", "‹ 02:00 Yarısı ›"
            };
            *outLabel = "Saat";
            *outDesc = "Oyun içi saat dilimini anında değiştirir.";
            std::snprintf(outVal, valCap, "%s", v[std::clamp(g_TimePresetIndex, 0, 7)]);
            *outCol = 0xFBBF24FFu;
            break;
        }
        case 11:
            *outLabel = "Saati Dondur";
            *outDesc = "Oyun saatinin akmasını durdurur veya devam ettirir.";
            setBool(g_ClockFrozen);
            break;
        case 12:
            *outLabel = "Gece Görüşü";
            *outDesc = "Karanlık ve fırtınalı havalarda gece görüş filtresi açar.";
            setBool(g_NightVisionEnabled);
            break;
        case 13:
            *outLabel = "Termal Görüş";
            *outDesc = "Yoğun sis ve yağmurda ısı tabanlı termal görüşü açar.";
            setBool(g_ThermalVisionEnabled);
            break;
        case 14:
            *outLabel = "Doğal Havaya Dön";
            *outDesc = "Hava, yağmur, rüzgar, dalga, saat ve görüş kilitlerini kapatır.";
            std::snprintf(outVal, valCap, "⏎ SIFIRLA");
            *outCol = 0x2EE88AFFu;
            break;
        default:
            *outLabel = "";
            *outDesc = "";
            outVal[0] = '\0';
            *outCol = 0xFFFFFFFFu;
            break;
        }
    }

    // ---- Hikaye & Gorev Secici (Aninda Story Replay Sandbox + ViceHook Flow — Build 1.0.2.1) ----
    struct alignas(8) ScrFnDesc16
    {
        uint32_t fn_pc;
        uint32_t flags;
        uint64_t prog_ptr;
    };
    static_assert(sizeof(ScrFnDesc16) == 16, "ScrFnDesc16 size mismatch");

    struct alignas(16) StartReplaySM
    {
        int32_t  state;            // +0x00: -1
        uint32_t pad_04;           // +0x04: 0
        uint64_t builder_box;      // +0x08: 0
        uint64_t builder_task;     // +0x10: 0
        uint64_t mrs_ptr;          // +0x18: live MissionReplayService*
        uint8_t  mission_guid[16]; // +0x20: 16B GUID
        uint64_t cancel_token;     // +0x30: 0
        uint64_t awaiter1;         // +0x38: 0
        uint64_t awaiter2;         // +0x40: 0
        uint64_t pad_48;           // +0x48: 0
    };
    static_assert(sizeof(StartReplaySM) == 0x50, "StartReplaySM size mismatch");

    struct CStatId
    {
        uint32_t base_hash;
        uint32_t perm_hash;
        uint32_t prefix_hash;
    };
    static_assert(sizeof(CStatId) == 12, "CStatId size mismatch");

    struct UiScriptEventPayload
    {
        uint32_t event_type_hash;
        uint32_t int_param;
        uint32_t hash_param;
        uint32_t pad_0c;
        uint32_t data_hash;
        uint32_t pad_14;
    };
    static_assert(sizeof(UiScriptEventPayload) == 24, "UiScriptEventPayload size mismatch");

    void PostReplayToast(const char* text, uint32_t rgba, double seconds = 4.2)
    {
        std::lock_guard<std::mutex> lk(g_ReplayToastMutex);
        std::snprintf(g_ReplayToastMsg, sizeof(g_ReplayToastMsg), "%s", text ? text : "");
        g_ReplayToastCol = rgba;
        g_ReplayToastSec = seconds;
        g_ReplayToastPending.store(true, std::memory_order_release);
    }

    uint64_t SplitMix64ScrTypeHash(uint64_t x)
    {
        x ^= x >> 33;
        x *= 0xFF51AFD7ED558CCDull;
        x ^= x >> 33;
        x *= 0xC4CEB9FE1A85EC53ull;
        return x ^ (x >> 33);
    }

    // SEH-guarded POD call wrappers (no C++ destructors inside __try!)
    using ScrGcScopeEnterFn   = void(__stdcall*)(uint32_t*, uint32_t);
    using ScrGcScopeExitFn    = void(__stdcall*)(uint32_t*);
    using ScrVmSwitchFn       = void(__stdcall*)(uint64_t, void*, uint8_t*, uint8_t, uint8_t);
    using ScrVmRestoreFn      = void(__stdcall*)(uint8_t*);
    using ScrGcHandleResolveFn= uint64_t(__stdcall*)(uint32_t);
    using ScrVmInvokeMethodFn = void(__stdcall*)(void*, const ScrFnDesc16*, uint32_t, const uint64_t*, uint64_t*, uint32_t);
    using DispatchUiEventFn   = uint8_t(__stdcall*)(const void*, uint32_t, const UiScriptEventPayload*);
    using GetReplayFlagsFn    = uint32_t(__stdcall*)();
    using StatIsUnlockedFn    = uint8_t(__stdcall*)(const CStatId*);
    using StatSetIntFn        = uint8_t(__stdcall*)(const CStatId*, int32_t, uint64_t);
    using MarkExitFn          = void(__stdcall*)();
    using LaunchGameModeFn    = uint8_t(__stdcall*)(uint32_t);

    bool SafeCallInvokeScrVmMethod(
        ScrVmInvokeMethodFn fn,
        void* vm,
        const ScrFnDesc16* desc,
        uint32_t argc,
        const uint64_t* argv,
        uint64_t* retOut,
        uint32_t retFlag,
        DWORD* outExc)
    {
        __try
        {
            fn(vm, desc, argc, argv, retOut, retFlag);
            return true;
        }
        __except (EXCEPTION_EXECUTE_HANDLER)
        {
            if (outExc) *outExc = GetExceptionCode();
            return false;
        }
    }

    uint64_t SafeCallResolveGcHandle(ScrGcHandleResolveFn fn, uint32_t handle)
    {
        __try
        {
            return fn(handle);
        }
        __except (EXCEPTION_EXECUTE_HANDLER)
        {
            return 0;
        }
    }

    uint32_t SafeCallReadMissionReplayFlags(uint64_t base)
    {
        __try
        {
            auto fn = reinterpret_cast<GetReplayFlagsFn>(base + kRvaFnGetMissionReplayFlags);
            return fn();
        }
        __except (EXCEPTION_EXECUTE_HANDLER)
        {
            return 0;
        }
    }

    uint8_t SafeCallDispatchPauseAction(uint64_t base, uint32_t actionHash)
    {
        uint64_t mgr = 0;
        if (!SafeReadMem(base + kRvaUiScriptEventMgr, mgr) || mgr <= 0x10000ull)
            return 0;
        UiScriptEventPayload payload{};
        payload.event_type_hash = kHashUiEventItemSelected;
        payload.hash_param = actionHash;
        __try
        {
            auto fn = reinterpret_cast<DispatchUiEventFn>(base + kRvaFnDispatchUiScriptEvent);
            return fn(reinterpret_cast<const void*>(mgr), kHashUiChannelPause, &payload);
        }
        __except (EXCEPTION_EXECUTE_HANDLER)
        {
            return 0;
        }
    }

    void SafeUnlockMissionMedalGate(uint64_t base, uint32_t missionHash)
    {
        if (missionHash == 0)
            return;
        CStatId id{ kHashStatBaseHighestMedal, 0u, missionHash };
        __try
        {
            auto isUnl = reinterpret_cast<StatIsUnlockedFn>(base + kRvaFnStatIdIsUnlockedMiss);
            if (isUnl(&id) != 0)
                return;
            auto setI = reinterpret_cast<StatSetIntFn>(base + kRvaFnStatIdSetInt);
            setI(&id, 1, 1);
        }
        __except (EXCEPTION_EXECUTE_HANDLER)
        {
        }
    }

    bool SafeTriggerExitReplaySandbox(uint64_t base)
    {
        uint64_t slotAddr = base + kRvaGameModeMgr;
        uint64_t gm = 0;
        if (!SafeReadMem(slotAddr, gm) || gm <= 0x10000ull || gm >= 0x00007FFFFFFF0000ull)
            gm = slotAddr;

        uint64_t retUrlPtr = 0;
        uint32_t retUrlPrefix = 0;
        if (gm > 0x10000ull && SafeReadMem(gm + 0x50ull, retUrlPtr) && retUrlPtr > 0x10000ull)
            SafeReadMem(retUrlPtr, retUrlPrefix);

        // "amer" little-endian = 0x72656D61
        bool validReturnUrl = (retUrlPtr > 0x10000ull && retUrlPrefix == 0x72656D61u);
        if (validReturnUrl)
        {
            __try
            {
                reinterpret_cast<MarkExitFn>(base + kRvaFnMarkGameModeForExit)();
            }
            __except (EXCEPTION_EXECUTE_HANDLER)
            {
            }
            uint32_t mState = 0;
            uint8_t fail1b2 = 0;
            SafeReadMem(gm + 0x74ull, mState);
            SafeReadMem(gm + 0x1B2ull, fail1b2);
            if (mState == 3u && fail1b2 == 0u)
                return true;
        }

        uint8_t ret = 0;
        __try
        {
            ret = reinterpret_cast<LaunchGameModeFn>(base + kRvaFnLaunchGameMode)(kGameModeKeyStory000);
        }
        __except (EXCEPTION_EXECUTE_HANDLER)
        {
            ret = 0;
        }
        uint32_t mState = 0;
        SafeReadMem(gm + 0x74ull, mState);
        return (ret != 0u || mState == 3u);
    }

    struct VmThreadScopeGuard
    {
        uint32_t* gcGuard = nullptr;
        uint8_t*  vmCtx = nullptr;
        bool switched = false;
        ScrVmRestoreFn restoreFn = nullptr;
        ScrGcScopeExitFn gcExitFn = nullptr;

        VmThreadScopeGuard(ScrVmRestoreFn rFn, ScrGcScopeExitFn gFn)
            : restoreFn(rFn), gcExitFn(gFn)
        {
            gcGuard = static_cast<uint32_t*>(_aligned_malloc(8, 8));
            vmCtx = static_cast<uint8_t*>(_aligned_malloc(0x68, 16));
            if (gcGuard) std::memset(gcGuard, 0, 8);
            if (vmCtx) std::memset(vmCtx, 0, 0x68);
        }

        ~VmThreadScopeGuard()
        {
            if (switched && vmCtx && vmCtx[0x60] == 1 && restoreFn)
                restoreFn(vmCtx);
            if (gcGuard && gcExitFn)
                gcExitFn(gcGuard);
            if (vmCtx) _aligned_free(vmCtx);
            if (gcGuard) _aligned_free(gcGuard);
        }
    };

    int CollectMainStoryScriptThreads(uint64_t base, uint64_t* outArr, int maxCount)
    {
        uint64_t arrPtr = 0;
        uint16_t arrCnt = 0;
        if (!SafeReadMem(base + kRvaScrThreads, arrPtr) || arrPtr <= 0x10000ull)
            return 0;
        if (!SafeReadMem(base + kRvaScrThreads + 8ull, arrCnt))
            return 0;
        int limit = std::min<int>(arrCnt, 512);
        int found = 0;
        for (int i = 0; i < limit && found < maxCount; ++i)
        {
            uint64_t tptr = 0;
            if (!SafeReadMem(arrPtr + static_cast<uint64_t>(i) * 8ull, tptr) || tptr <= 0x10000ull)
                continue;
            uint32_t shash = 0;
            if (!SafeReadMem(tptr + kOffScrThreadScriptHash, shash) || shash != kHashScriptMain)
                continue;
            uint8_t st = 0xFF;
            if (!SafeReadMem(tptr + kOffScrThreadState, st) || (st >= 4 && st <= 7))
                continue;
            bool dup = false;
            for (int k = 0; k < found; ++k)
                if (outArr[k] == tptr) { dup = true; break; }
            if (!dup)
                outArr[found++] = tptr;
        }
        return found;
    }

    bool ResolveStoryImportProgs(uint64_t storyThread, uint64_t* outImp01, uint64_t* outImp03)
    {
        uint64_t storyProg = 0;
        if (!SafeReadMem(storyThread + kOffScrThreadProgPtr, storyProg) || storyProg <= 0x10000ull)
            return false;
        uint32_t impCnt = 0;
        uint64_t impArr = 0;
        if (!SafeReadMem(storyProg + kOffScrProgImportsCnt, impCnt) || impCnt == 0)
            return false;
        if (impCnt > 256) impCnt = 256;
        if (!SafeReadMem(storyProg + kOffScrProgImportsPtr, impArr) || impArr <= 0x10000ull)
            return false;
        uint64_t imp01 = 0, imp03 = 0;
        for (uint32_t i = 0; i < impCnt; ++i)
        {
            uint64_t entry = impArr + static_cast<uint64_t>(i) * 0x18ull;
            uint64_t p = 0;
            uint32_t h = 0;
            if (!SafeReadMem(entry, p) || p <= 0x10000ull)
                continue;
            if (!SafeReadMem(entry + 8ull, h))
                continue;
            if (h == kHashScrProgImp01) imp01 = p;
            else if (h == kHashScrProgImp03) imp03 = p;
        }
        if (imp01 > 0x10000ull && imp03 > 0x10000ull)
        {
            *outImp01 = imp01;
            *outImp03 = imp03;
            return true;
        }
        return false;
    }

    uint64_t ResolveCanonicalScrType(uint64_t base, uint64_t imp01Prog)
    {
        uint64_t typesPtr = 0;
        if (!SafeReadMem(imp01Prog + kOffScrProgTypesPtr, typesPtr) || typesPtr <= 0x10000ull)
            return 0;
        uint64_t rawType = typesPtr + static_cast<uint64_t>(kScrTypeIdMissionReplay) * 0x88ull;
        int32_t dedupFlag = 0;
        if (!SafeReadMem(rawType + 0x6Cull, dedupFlag))
            return 0;
        if (dedupFlag >= 0)
            return rawType;

        uint32_t cap = 0;
        uint64_t tbl = 0;
        if (SafeReadMem(base + kRvaScrTypeMapCap, cap) && cap > 0 && ((cap & (cap - 1u)) == 0) &&
            SafeReadMem(base + kRvaScrTypeMapPtr, tbl) && tbl > 0x10000ull)
        {
            uint64_t mask = static_cast<uint64_t>(cap - 1u);
            uint64_t start = SplitMix64ScrTypeHash(rawType) & mask;
            uint32_t maxSteps = std::min<uint32_t>(cap, 4096u);
            for (uint32_t step = 0; step < maxSteps; ++step)
            {
                uint64_t slot = tbl + ((start + step) & mask) * 16ull;
                uint64_t k = 0;
                if (!SafeReadMem(slot, k) || k == 0)
                    break;
                if (k == rawType)
                {
                    uint64_t v = 0;
                    if (SafeReadMem(slot + 8ull, v) && v > 0x10000ull)
                        return v;
                    break;
                }
            }
        }
        return rawType;
    }

    int ProbeLiveMissionReplayServiceInScope(
        uint64_t base,
        uint64_t storyThread,
        uint64_t expectedMrsType,
        uint64_t* outMrsPtr,
        uint8_t* outIsInReplay)
    {
        uint32_t tickHandle = 0;
        if (!SafeReadMem(storyThread + kOffScrThreadTickHandle, tickHandle) || tickHandle == 0)
            return 6;
        auto resolveFn = reinterpret_cast<ScrGcHandleResolveFn>(base + kRvaFnScrGcHandleResolve);
        uint64_t tickCb = SafeCallResolveGcHandle(resolveFn, tickHandle);
        if (tickCb <= 0x10000ull)
            return 6;
        uint32_t pc = 0;
        if (!SafeReadMem(tickCb + 0x18ull, pc) || pc != kScrPcStoryTickSteady)
            return 6;

        uint64_t obj0236 = 0, enum0431 = 0, runner089c = 0, container0047 = 0, list0187 = 0, arr = 0;
        if (!SafeReadMem(tickCb + 0x28ull, obj0236) || obj0236 <= 0x10000ull) return 7;
        if (!SafeReadMem(obj0236 + 0x08ull, enum0431) || enum0431 <= 0x10000ull) return 7;
        if (!SafeReadMem(enum0431 + 0x18ull, runner089c) || runner089c <= 0x10000ull) return 7;
        if (!SafeReadMem(runner089c + 0x08ull, container0047) || container0047 <= 0x10000ull) return 7;
        if (!SafeReadMem(container0047 + 0x08ull, list0187) || list0187 <= 0x10000ull) return 7;
        if (!SafeReadMem(list0187 + 0x08ull, arr) || arr <= 0x10000ull) return 7;

        uint32_t cnt = 0, arrLen = 0, stride = 0;
        if (!SafeReadMem(list0187 + 0x10ull, cnt)) return 7;
        if (!SafeReadMem(arr + 0x08ull, arrLen)) return 7;
        if (!SafeReadMem(arr + 0x10ull, stride) || stride != 8u) return 7;

        uint32_t n = std::min<uint32_t>(std::min<uint32_t>(cnt, arrLen), 4096u);
        for (uint32_t i = 0; i < n; ++i)
        {
            uint64_t svc = 0;
            if (!SafeReadMem(arr + 0x28ull + static_cast<uint64_t>(i) * 8ull, svc) || svc <= 0x10000ull)
                continue;
            uint64_t svcType = 0;
            if (SafeReadMem(svc, svcType) && svcType == expectedMrsType)
            {
                uint8_t inReplay = 0;
                SafeReadMem(svc + 0x08ull, inReplay);
                if (outMrsPtr) *outMrsPtr = svc;
                if (outIsInReplay) *outIsInReplay = inReplay;
                return 0;
            }
        }
        return 7;
    }

    bool ProbeLiveMissionReplayServiceStandalone(uint64_t base, uint64_t* outMrsPtr, uint8_t* outIsInReplay)
    {
        uint64_t threads[8] = {};
        int tcnt = CollectMainStoryScriptThreads(base, threads, 8);
        if (tcnt <= 0)
            return false;

        auto enterGc   = reinterpret_cast<ScrGcScopeEnterFn>(base + kRvaFnScrGcScopeEnter);
        auto exitGc    = reinterpret_cast<ScrGcScopeExitFn>(base + kRvaFnScrGcScopeExit);
        auto switchVm  = reinterpret_cast<ScrVmSwitchFn>(base + kRvaFnScrVmSwitchThread);
        auto restoreVm = reinterpret_cast<ScrVmRestoreFn>(base + kRvaFnScrVmRestoreThread);

        bool hasFirst = false;
        uint64_t firstMrs = 0;
        uint8_t firstInReplay = 0;

        for (int i = 0; i < tcnt; ++i)
        {
            uint64_t imp01 = 0, imp03 = 0;
            if (!ResolveStoryImportProgs(threads[i], &imp01, &imp03))
                continue;
            uint64_t expectedType = ResolveCanonicalScrType(base, imp01);
            if (expectedType <= 0x10000ull)
                continue;

            VmThreadScopeGuard scope(restoreVm, exitGc);
            if (!scope.gcGuard || !scope.vmCtx)
                continue;
            enterGc(scope.gcGuard, 2);
            scope.vmCtx[0x60] = 1;
            switchVm(threads[i], nullptr, scope.vmCtx, 1, 0);
            scope.switched = true;

            uint64_t mrs = 0;
            uint8_t inRep = 0;
            if (ProbeLiveMissionReplayServiceInScope(base, threads[i], expectedType, &mrs, &inRep) == 0)
            {
                if (inRep != 0)
                {
                    if (outMrsPtr) *outMrsPtr = mrs;
                    if (outIsInReplay) *outIsInReplay = inRep;
                    return true;
                }
                if (!hasFirst)
                {
                    hasFirst = true;
                    firstMrs = mrs;
                    firstInReplay = inRep;
                }
            }
        }
        if (hasFirst)
        {
            if (outMrsPtr) *outMrsPtr = firstMrs;
            if (outIsInReplay) *outIsInReplay = firstInReplay;
            return true;
        }
        return false;
    }

    bool IsInMissionReplaySandboxLive(uint64_t base)
    {
        uint8_t inRep = 0;
        return ProbeLiveMissionReplayServiceStandalone(base, nullptr, &inRep) && inRep != 0;
    }

    bool IsFreeRoamMissionActiveLive(uint64_t base)
    {
        uint8_t mflag = 0;
        if (SafeReadMem(base + kRvaMissionFlag, mflag) && mflag != 0)
            return true;
        uint32_t rflags = SafeCallReadMissionReplayFlags(base);
        return (rflags & 1u) != 0;
    }

    // Returns 0 on success, or non-zero error code (2/6/8=transient retryable, 9=GUID not found, 10=bad SM state, 11=VM fault)
    int InvokeDirectMissionReplayMainThread(uint64_t base, const uint32_t* candidates, int candCount, int32_t* outSmState, uint32_t* outResolvedHash)
    {
        if (!candidates || candCount <= 0)
            return 1;
        uint64_t threads[4] = {};
        if (CollectMainStoryScriptThreads(base, threads, 4) <= 0)
            return 2;
        uint64_t tptr = threads[0];
        uint8_t tstate = 0xFF;
        if (!SafeReadMem(tptr + kOffScrThreadState, tstate) || tstate > 3)
            return 2;

        uint64_t imp01 = 0, imp03 = 0;
        if (!ResolveStoryImportProgs(tptr, &imp01, &imp03))
            return 3;
        uint64_t expectedMrsType = ResolveCanonicalScrType(base, imp01);
        if (expectedMrsType <= 0x10000ull)
            return 4;

        auto enterGc   = reinterpret_cast<ScrGcScopeEnterFn>(base + kRvaFnScrGcScopeEnter);
        auto exitGc    = reinterpret_cast<ScrGcScopeExitFn>(base + kRvaFnScrGcScopeExit);
        auto switchVm  = reinterpret_cast<ScrVmSwitchFn>(base + kRvaFnScrVmSwitchThread);
        auto restoreVm = reinterpret_cast<ScrVmRestoreFn>(base + kRvaFnScrVmRestoreThread);
        auto invokeFn  = reinterpret_cast<ScrVmInvokeMethodFn>(base + kRvaFnScrVmInvokeMethod);

        VmThreadScopeGuard scope(restoreVm, exitGc);
        if (!scope.gcGuard || !scope.vmCtx)
            return 5;
        enterGc(scope.gcGuard, 2);
        scope.vmCtx[0x60] = 1;
        switchVm(tptr, nullptr, scope.vmCtx, 1, 0);
        scope.switched = true;

        uint64_t vmPtr = 0;
        std::memcpy(&vmPtr, scope.vmCtx + 0x18, sizeof(uint64_t));
        if (vmPtr <= 0x10000ull)
            return 5;
        void* vm = reinterpret_cast<void*>(vmPtr);

        uint64_t mrsPtr = 0;
        uint8_t isInReplay = 0;
        int probeErr = ProbeLiveMissionReplayServiceInScope(base, tptr, expectedMrsType, &mrsPtr, &isInReplay);
        if (probeErr != 0)
            return probeErr;
        if (isInReplay != 0)
            return 8;

        // Sanity-check internal DI fields [mrs+0x10..+0x30]
        bool saneField = false;
        for (uint64_t off = 0x10ull; off <= 0x30ull; off += 8ull)
        {
            uint64_t fp = 0;
            if (!SafeReadMem(mrsPtr + off, fp))
                return 7;
            if (fp > 0x10000ull && fp < 0x0000800000000000ull)
                saneField = true;
        }
        if (!saneField)
            return 7;

        // Call #1: ResolveMissionGuidFromHash (imp03_prog, PC=0x049A45)
        alignas(16) uint8_t guid16[16] = {};
        uint32_t resolvedHash = 0;
        ScrFnDesc16 fnResolve{ kScrPcResolveMissionGuid, 0u, imp03 };
        for (int i = 0; i < candCount; ++i)
        {
            uint32_t ch = candidates[i];
            if (ch == 0)
                continue;
            std::memset(guid16, 0, sizeof(guid16));
            uint64_t argv1[3] = { 0ull, static_cast<uint64_t>(ch), reinterpret_cast<uint64_t>(guid16) };
            uint64_t ret1 = 0;
            DWORD exc = 0;
            if (!SafeCallInvokeScrVmMethod(invokeFn, vm, &fnResolve, 3u, argv1, &ret1, 1u, &exc))
            {
                char logMsg[160] = {};
                std::snprintf(logMsg, sizeof(logMsg), "[SadoMOD] ResolveMissionGuidFromHash SEH exc=0x%08lX cand=0x%08X", exc, ch);
                logLine(logMsg);
                return 11;
            }
            bool nonZeroGuid = false;
            for (int b = 0; b < 16; ++b)
                if (guid16[b] != 0) { nonZeroGuid = true; break; }
            if ((ret1 & 0xFFull) != 0 && nonZeroGuid)
            {
                resolvedHash = ch;
                break;
            }
        }
        if (resolvedHash == 0)
            return 9;

        // Call #2: MissionReplayService::StartReplayAsync::MoveNext (imp01_prog, PC=0x7A1FFE)
        StartReplaySM sm{};
        sm.state = -1;
        sm.mrs_ptr = mrsPtr;
        std::memcpy(sm.mission_guid, guid16, 16);
        ScrFnDesc16 fnStart{ kScrPcStartReplayMoveNext, 0u, imp01 };
        uint64_t argv2[1] = { reinterpret_cast<uint64_t>(&sm) };
        DWORD exc2 = 0;
        if (!SafeCallInvokeScrVmMethod(invokeFn, vm, &fnStart, 1u, argv2, nullptr, 0u, &exc2))
        {
            char logMsg[160] = {};
            std::snprintf(logMsg, sizeof(logMsg), "[SadoMOD] StartReplayAsync SEH exc=0x%08lX hash=0x%08X", exc2, resolvedHash);
            logLine(logMsg);
            return 11;
        }
        int32_t smState = sm.state;
        if (outSmState) *outSmState = smState;
        if (outResolvedHash) *outResolvedHash = resolvedHash;

        if (smState == 0 || smState == 1 || smState == -2)
            return 0;
        return 10;
    }

    void StepMissionReplayOnMainThread(uint64_t base)
    {
        // 1) Anlik Aktif Gorev Kontrolu (Cik / Asama Gec / Yeniden Baslat)
        int ctrl = g_PendingPauseCtrl.exchange(-1, std::memory_order_acq_rel);
        if (ctrl >= 0)
        {
            if (ctrl == 0)
            {
                if (IsInMissionReplaySandboxLive(base))
                {
                    bool ok = SafeTriggerExitReplaySandbox(base);
                    logLine(ok ? "[SadoMOD] Replay Sandbox cikisi tetiklendi (Serbest Dolasim)." : "[SadoMOD] Replay Sandbox cikisi basarisiz.");
                    PostReplayToast(ok ? "[SadoMOD] GÖREVDEN ÇIKILIYOR (SERBEST DOLAŞIM)..." : "[SadoMOD] GÖREVDEN ÇIKILAMADI!", ok ? 0x2EE88AFFu : 0xFF5A5AFFu);
                }
                else
                {
                    uint8_t r = SafeCallDispatchPauseAction(base, kHashUiEventQuitMission);
                    PostReplayToast(r ? "[SadoMOD] AKTİF GÖREVDEN ÇIKILDI!" : "[SadoMOD] ŞU AN AKTİF GÖREV YOK.", r ? 0x2EE88AFFu : 0xFBBF24FFu);
                }
            }
            else
            {
                uint32_t h = (ctrl == 1) ? kHashUiEventSkipStage
                           : (ctrl == 2) ? kHashUiEventRestartStage
                                         : kHashUiEventRestartMission;
                const char* okTxt = (ctrl == 1) ? "[SadoMOD] AŞAMA GEÇİLDİ!"
                                  : (ctrl == 2) ? "[SadoMOD] AŞAMA YENİDEN BAŞLATILIYOR..."
                                                : "[SadoMOD] GÖREV YENİDEN BAŞLATILIYOR...";
                uint8_t r = SafeCallDispatchPauseAction(base, h);
                PostReplayToast(r ? okTxt : "[SadoMOD] ŞU AN AKTİF GÖREV YOK.", r ? 0x2EE88AFFu : 0xFBBF24FFu);
            }
        }

        // 2) Aninda Gorev Baslatma Durum Makinesi (PreClean -> InvokeDirectReplay)
        if (!g_ReplayJobActive.load(std::memory_order_acquire))
            return;

        std::unique_lock<std::mutex> lk(g_ReplayMutex, std::try_to_lock);
        if (!lk.owns_lock())
            return;
        if (!g_ReplayJobActive.load(std::memory_order_relaxed))
            return;

        PendingMissionReplayJob& job = g_ReplayJob;
        if (job.stage == 0)
        {
            // Stage 0: PreClean (mevcut Replay veya aktif gorev varsa once temizce cik)
            if (job.preCleanExitingReplay)
            {
                uint8_t inRep = 1;
                bool freeRoamReady = ProbeLiveMissionReplayServiceStandalone(base, nullptr, &inRep) && inRep == 0;
                if (freeRoamReady)
                {
                    ++job.preCleanSettleTicks;
                    if (job.preCleanSettleTicks >= 30)
                        job.stage = 1;
                }
                else if (job.preCleanTicks >= 900)
                {
                    job.stage = 1;
                }
                else
                {
                    job.preCleanSettleTicks = 0;
                }
                ++job.preCleanTicks;
                return;
            }
            if (!job.preCleanQuitSent)
            {
                if (IsInMissionReplaySandboxLive(base))
                {
                    SafeTriggerExitReplaySandbox(base);
                    job.preCleanQuitSent = true;
                    job.preCleanExitingReplay = true;
                    job.preCleanTicks = 1;
                    job.preCleanSettleTicks = 0;
                    PostReplayToast("[SadoMOD] MEVCUT GÖREVDEN ÇIKILIP YENİ GÖREV AÇILIYOR...", 0xFBBF24FFu, 5.0);
                    return;
                }
                if (IsFreeRoamMissionActiveLive(base))
                {
                    SafeCallDispatchPauseAction(base, kHashUiEventQuitMission);
                    job.preCleanQuitSent = true;
                    job.preCleanExitingReplay = false;
                    job.preCleanTicks = 1;
                    return;
                }
                job.stage = 1;
            }
            else
            {
                if (!IsFreeRoamMissionActiveLive(base) || job.preCleanTicks >= 45)
                {
                    job.stage = 1;
                }
                else
                {
                    ++job.preCleanTicks;
                    return;
                }
            }
        }

        if (job.stage == 1)
        {
            if (job.directCooldown > 0)
            {
                --job.directCooldown;
                return;
            }

            // Bellek ici madalya kilitlerini ac (diske autosave yazmaz!)
            SafeUnlockMissionMedalGate(base, kHashMissionGateProlo);
            SafeUnlockMissionMedalGate(base, kHashMissionGateChase);
            if (job.chapterGateHash != 0)
                SafeUnlockMissionMedalGate(base, job.chapterGateHash);
            for (int i = 0; i < job.candidateCount; ++i)
                SafeUnlockMissionMedalGate(base, job.candidateHashes[i]);

            int32_t smState = -99;
            uint32_t resolvedHash = 0;
            int err = InvokeDirectMissionReplayMainThread(base, job.candidateHashes, job.candidateCount, &smState, &resolvedHash);
            if (err == 0)
            {
                SafeUnlockMissionMedalGate(base, resolvedHash);
                char logMsg[196] = {};
                std::snprintf(logMsg, sizeof(logMsg), "[SadoMOD] Direct Story Replay baslatildi: %s (hash=0x%08X, sm=%d)", job.title, resolvedHash, smState);
                logLine(logMsg);
                char toast[196] = {};
                std::snprintf(toast, sizeof(toast), "[SadoMOD] GÖREV BAŞLATILIYOR: %s", job.title);
                PostReplayToast(toast, 0x2EE88AFFu, 4.5);
                g_ReplayJobActive.store(false, std::memory_order_release);
                return;
            }

            // Gecici mesgul hata kodlarinda (2/6/8) 8 kez dene
            if ((err == 2 || err == 6 || err == 8) && job.directRetries < 8)
            {
                ++job.directRetries;
                job.directCooldown = 15;
                return;
            }

            char logMsg[196] = {};
            std::snprintf(logMsg, sizeof(logMsg), "[SadoMOD] Direct Story Replay basarisiz: %s (err=%d)", job.title, err);
            logLine(logMsg);
            char toast[196] = {};
            if (err == 9)
                std::snprintf(toast, sizeof(toast), "[SadoMOD] %s replay listesinde değil — Flow Jump modunu deneyin.", job.title);
            else
                std::snprintf(toast, sizeof(toast), "[SadoMOD] GÖREV BAŞLATILAMADI (%s • Hata %d)", job.title, err);
            PostReplayToast(toast, 0xFF5A5AFFu, 4.5);
            g_ReplayJobActive.store(false, std::memory_order_release);
        }
    }

    void __stdcall PauseSafeTickDetour()
    {
        if (g_OrigPauseSafeTick)
            g_OrigPauseSafeTick();

        if (g_Unloading)
            return;

        // Sifir maliyetli hizli yol: gorev istegi yoksa ~1 ns icinde cik
        if (!g_ReplayJobActive.load(std::memory_order_acquire) &&
            g_PendingPauseCtrl.load(std::memory_order_acquire) < 0)
            return;

        thread_local bool s_InPauseSafeTick = false;
        if (s_InPauseSafeTick)
            return;
        s_InPauseSafeTick = true;

        uint64_t base = g_SnowCachedBase;
        if (base > 0x10000ull)
            StepMissionReplayOnMainThread(base);

        s_InPauseSafeTick = false;
    }

    bool EnsurePauseSafeTickHookInstalled()
    {
        if (g_PauseSafeHookId > 0)
            return true;
        if (g_PauseSafeHookTried)
            return false;
        g_PauseSafeHookTried = true;

        uint64_t base = 0;
        size_t imgSize = 0;
        if (!GetBuild1021GameImageCached(base, imgSize))
            return false;
        if (imgSize != 0 && kRvaPauseSafeTickTarget >= imgSize)
            return false;

        void* target = reinterpret_cast<void*>(base + kRvaPauseSafeTickTarget);
        void* orig = nullptr;
        int hid = hookInstall(g_Module, target, reinterpret_cast<void*>(&PauseSafeTickDetour), &orig, nullptr, 0);
        if (hid > 0 && orig)
        {
            g_OrigPauseSafeTick = reinterpret_cast<PauseSafeTickFn>(orig);
            g_PauseSafeHookId = hid;
            logLine("[SadoMOD] Pause-safe Story Replay kancasi kuruldu (Build 1.0.2.1).");
            return true;
        }
        logLine("[SadoMOD] UYARI: Pause-safe Story Replay kancasi kurulamadi.");
        return false;
    }

    uint32_t ChapterGateHashFor(uint8_t chapter)
    {
        switch (chapter)
        {
        case 2: return kHashMissionGateCh2;
        case 3: return kHashMissionGateCh3;
        case 4: return kHashMissionGateCh4;
        case 5: return kHashMissionGateCh5;
        default: return 0u;
        }
    }

    void QueueDirectMissionReplay(int missionIdx)
    {
        if (missionIdx < 0 || missionIdx >= kGta6MissionCount)
            return;
        if (!EnsurePauseSafeTickHookInstalled())
        {
            ShowToast("[SadoMOD] Anında Replay yalnızca GTA 6 Build 1.0.2.1'de desteklenir!", 0xFF5A5AFFu, 4.5);
            return;
        }

        const auto& m = kGta6Missions[missionIdx];
        PendingMissionReplayJob job{};
        auto pushCand = [&](uint32_t h) {
            if (h == 0 || job.candidateCount >= 12)
                return;
            for (int i = 0; i < job.candidateCount; ++i)
                if (job.candidateHashes[i] == h)
                    return;
            job.candidateHashes[job.candidateCount++] = h;
        };
        auto pushMid = [&](const char* s) {
            if (!s || !s[0])
                return;
            pushCand(Joaat(s));
            size_t len = std::strlen(s);
            if (len > 7 && _stricmp(s + len - 7, "_PARENT") == 0)
            {
                std::string stripped(s, len - 7);
                pushCand(Joaat(stripped.c_str()));
            }
        };

        // 1) Secili gorevin kendi missionId'si
        pushMid(m.missionId);
        // 2) Ayni scriptHash'i paylasan tum kardes varyantlar (parent group -> somut DB kaydi cozumlemesi)
        if (m.scriptHash != 0)
        {
            for (int i = 0; i < kGta6MissionCount; ++i)
            {
                if (i != missionIdx && kGta6Missions[i].scriptHash == m.scriptHash)
                    pushMid(kGta6Missions[i].missionId);
            }
            pushCand(m.scriptHash);
        }
        job.chapterGateHash = ChapterGateHashFor(m.chapter);
        std::snprintf(job.title, sizeof(job.title), "%s", m.title);
        job.stage = 0;

        {
            std::lock_guard<std::mutex> lk(g_ReplayMutex);
            g_ReplayJob = job;
            g_ReplayJobActive.store(true, std::memory_order_release);
        }
        char msg[160] = {};
        std::snprintf(msg, sizeof(msg), "[SadoMOD] GÖREV HAZIRLANIYOR: %s...", m.title);
        ShowToast(msg, 0x38BDF8FFu, 3.0);
    }

    constexpr int kMissionHeaderRows = 5;

    bool IsMissionNodeActive(uint32_t node)
    {
        return node != 0 && std::binary_search(g_ActiveFlowNodes.begin(), g_ActiveFlowNodes.end(), node);
    }

    const char* MissionCatLabel(int cat)
    {
        static const char* const kLabels[] = {
            "Ana Hikaye (102)",
            "Tüm Görevler (145)",
            "Bölüm 1",
            "Bölüm 2",
            "Bölüm 3",
            "Bölüm 4",
            "Bölüm 5",
            "Diğer / Yan",
            "Aktif / Sıradaki"
        };
        return kLabels[std::clamp(cat, 0, 8)];
    }

    const char* MissionKindTr(uint8_t kind)
    {
        switch (kind)
        {
        case MKIND_STORY:     return "Ana Hikaye";
        case MKIND_CONTACT:   return "Kontak";
        case MKIND_CHARACTER: return "Karakter";
        default:              return "Yan Görev";
        }
    }

    void RebuildMissionSearchList()
    {
        g_MissionSearchIndices.clear();
        for (int i = 0; i < kGta6MissionCount; ++i)
        {
            const auto& m = kGta6Missions[i];
            if (g_MissionCatIndex == 0 && m.kind != MKIND_STORY)
                continue;
            else if (g_MissionCatIndex >= 2 && g_MissionCatIndex <= 6 && m.chapter != (g_MissionCatIndex - 1))
                continue;
            else if (g_MissionCatIndex == 7 && m.chapter != 0 && m.kind == MKIND_STORY)
                continue;
            else if (g_MissionCatIndex == 8 && !IsMissionNodeActive(m.flowNode))
                continue;

            if (!g_MissionSearch.empty())
            {
                if (!ContainsCaseInsensitive(m.title, g_MissionSearch) &&
                    !ContainsCaseInsensitive(m.missionId, g_MissionSearch))
                    continue;
            }
            g_MissionSearchIndices.push_back(i);
        }
        int totalRows = std::max(kMissionHeaderRows + 1, kMissionHeaderRows + static_cast<int>(g_MissionSearchIndices.size()));
        if (g_MissionMenuIndex >= totalRows)
            g_MissionMenuIndex = std::max(0, totalRows - 1);
        if (g_MissionMenuScroll > g_MissionMenuIndex)
            g_MissionMenuScroll = g_MissionMenuIndex;
    }

    void RefreshStoryFlowFiber(bool showToastMsg)
    {
        using GetFlowStateFn = BOOL(__cdecl*)(VhFlow*);
        using GetFlowNodesFn = int(__cdecl*)(uint32_t*, int);
        HMODULE vhMod = GetModuleHandleW(L"ViceHook.dll");
        auto fnState = vhMod ? reinterpret_cast<GetFlowStateFn>(GetProcAddress(vhMod, "getFlowState")) : nullptr;
        auto fnNodes = vhMod ? reinterpret_cast<GetFlowNodesFn>(GetProcAddress(vhMod, "getFlowActiveNodes")) : nullptr;

        g_ActiveFlowNodes.clear();
        g_FlowStateKnown = false;
        g_FlowBusy = false;
        g_FlowInMission = false;

        if (!fnState || !fnNodes)
        {
            if (showToastMsg)
                ShowToast("[SadoMOD] ViceHook hikaye akışı bu sürümde bulunamadı.", 0xFF5A5AFFu);
            RebuildMissionSearchList();
            return;
        }

        VhFlow st{};
        if (fnState(&st))
        {
            g_FlowStateKnown = true;
            g_FlowBusy = (st.busy != FALSE);
            g_FlowInMission = (st.running != FALSE && st.ticking == FALSE);
        }

        std::vector<uint32_t> buf(4096, 0u);
        int count = fnNodes(buf.data(), static_cast<int>(buf.size()));
        if (count > 0)
        {
            if (count > static_cast<int>(buf.size()))
                count = static_cast<int>(buf.size());
            g_ActiveFlowNodes.assign(buf.begin(), buf.begin() + count);
            std::sort(g_ActiveFlowNodes.begin(), g_ActiveFlowNodes.end());
        }

        int activeNamed = 0;
        for (int i = 0; i < kGta6MissionCount; ++i)
            if (IsMissionNodeActive(kGta6Missions[i].flowNode))
                ++activeNamed;

        RebuildMissionSearchList();
        if (showToastMsg)
        {
            char msg[160] = {};
            if (g_FlowInMission)
                std::snprintf(msg, sizeof(msg), "[SadoMOD] HİKAYE: Görev devam ediyor (%d aktif görev düğümü)", activeNamed);
            else
                std::snprintf(msg, sizeof(msg), "[SadoMOD] HİKAYE YENİLENDİ: Şu an %d aktif/sıradaki görev var", activeNamed);
            ShowToast(msg, 0x38BDF8FFu);
        }
    }

    void ExecutePendingMissionActionFiber(int missionIdx, int actionMode)
    {
        if (missionIdx < 0 || missionIdx >= kGta6MissionCount)
            return;
        const auto& m = kGta6Missions[missionIdx];

        // Mod 0 (Varsayilan): Aninda Story Replay Sandbox (%100 save uyumlu, kaydi bozmaz!)
        if (actionMode == 0)
        {
            QueueDirectMissionReplay(missionIdx);
            return;
        }

        // Ikincil Flow modlari (1=Jump, 2=Pass, 3=Arm)
        if (m.flowNode == 0)
        {
            ShowToast("[SadoMOD] Bu görev için Flow düğümü yok — Anında Replay modunu kullanın!", 0xFBBF24FFu, 4.0);
            return;
        }

        using FlowRunFn = int(__cdecl*)(const char*, char*, int);
        HMODULE vhMod = GetModuleHandleW(L"ViceHook.dll");
        auto fnFlowRun = vhMod ? reinterpret_cast<FlowRunFn>(GetProcAddress(vhMod, "flowRun")) : nullptr;
        if (!fnFlowRun)
        {
            ShowToast("[SadoMOD] ViceHook flowRun bulunamadı!", 0xFF5A5AFFu);
            return;
        }

        RefreshStoryFlowFiber(false);
        if (g_FlowBusy)
        {
            ShowToast("[SadoMOD] Önceki hikaye zıplaması sürüyor, biraz bekleyin!", 0xFBBF24FFu);
            return;
        }
        if (g_FlowInMission && actionMode != 3)
        {
            ShowToast("[SadoMOD] Şu an bir görev açık! Serbest dolaşımda deneyin.", 0xFF5A5AFFu, 3.8);
            return;
        }

        char cmd[128] = {};
        char out[512] = {};
        if (actionMode == 1)
            std::snprintf(cmd, sizeof(cmd), "jump 0x%08X timeout=6000", m.flowNode);
        else if (actionMode == 2)
            std::snprintf(cmd, sizeof(cmd), "pass 0x%08X", m.flowNode);
        else
            std::snprintf(cmd, sizeof(cmd), "arm 0x%08X", m.flowNode);

        int ok = fnFlowRun(cmd, out, static_cast<int>(sizeof(out)));
        char toast[220] = {};
        if (ok)
        {
            if (actionMode == 1)
                std::snprintf(toast, sizeof(toast), "[SadoMOD] HİKAYE ZIPLANDI: %s • Haritada görev simgesi açıldı.", m.title);
            else if (actionMode == 2)
                std::snprintf(toast, sizeof(toast), "[SadoMOD] GÖREV GEÇİLDİ: %s", m.title);
            else
                std::snprintf(toast, sizeof(toast), "[SadoMOD] OTOMATİK GEÇİŞ KURULDU: %s", m.title);
            ShowToast(toast, (actionMode == 1) ? 0xFBBF24FFu : 0x2EE88AFFu, 4.5);
        }
        else
        {
            const char* errLine = (out[0] != '\0') ? out : "İşlem reddedildi (aktif görev olmayabilir).";
            char shortErr[110] = {};
            size_t j = 0;
            for (size_t i = 0; errLine[i] != '\0' && j + 1 < sizeof(shortErr); ++i)
            {
                char ch = errLine[i];
                if (ch == '\r' || ch == '\n') ch = ' ';
                shortErr[j++] = ch;
            }
            shortErr[j] = '\0';
            std::snprintf(toast, sizeof(toast), "[SadoMOD] %s", shortErr);
            ShowToast(toast, 0xFF5A5AFFu, 4.5);
        }
        RefreshStoryFlowFiber(false);
    }

    void GetMissionMenuItemDisplay(int index, const char** outLabel, char* outVal, size_t valCap, uint32_t* outCol, const char** outDesc)
    {
        static char sLabelBuf[128] = {};
        static char sDescBuf[220] = {};

        if (index == 0)
        {
            *outLabel = "Bölüm / Filtre";
            *outDesc = "Sol / Sağ ok ile Ana Hikaye, Bölüm 1–5, Tümü, Diğer veya Aktif Görevler seçin.";
            std::snprintf(outVal, valCap, "‹ %s ›", MissionCatLabel(g_MissionCatIndex));
            *outCol = 0x38BDF8FFu;
            return;
        }
        if (index == 1)
        {
            *outLabel = "Görev Ara";
            *outDesc = "Klavyeden harf yazarak arayın (Delete: Temizle, Backspace: Sil / Geri).";
            if (g_MissionSearch.empty())
            {
                std::snprintf(outVal, valCap, "(Yazarak Ara...)");
                *outCol = 0x94A3B8FFu;
            }
            else
            {
                std::snprintf(outVal, valCap, "\"%s\" (%d)", g_MissionSearch.c_str(), static_cast<int>(g_MissionSearchIndices.size()));
                *outCol = 0xFBBF24FFu;
            }
            return;
        }
        if (index == 2)
        {
            static const char* const kModes[] = {
                "‹ Görevi Başlat (Replay) ›",
                "‹ Hikayeyi Zıplat (Jump) ›",
                "‹ Görevi Geç (Pass) ›",
                "‹ Otomatik Geç (Arm) ›"
            };
            static const char* const kModeDescs[] = {
                "Enter ile seçili görevi ANINDA başlatır! %100 save uyumludur, kaydınızı bozmaz.",
                "Hikaye zaman çizgisini o göreve çeker ve haritada görev ikonunu açar (autosave güncellenir).",
                "Şu an hikaye akışında aktif olan görevi tamamlandı sayıp sonrakine geçirir.",
                "Seçili görevi sırası gelince başlamadan otomatik geçecek şekilde kurar."
            };
            int m = std::clamp(g_MissionActionMode, 0, 3);
            *outLabel = "İşlem Modu";
            *outDesc = kModeDescs[m];
            std::snprintf(outVal, valCap, "%s", kModes[m]);
            *outCol = (m == 0) ? 0x2EE88AFFu : 0xFBBF24FFu;
            return;
        }
        if (index == 3)
        {
            static const char* const kCtrls[] = {
                "‹ Görevden Çık ›",
                "‹ Aşamayı Geç ›",
                "‹ Aşamayı Yeniden ›",
                "‹ Görevi Yeniden ›"
            };
            static const char* const kCtrlDescs[] = {
                "Enter: Açık olan görevden veya Replay oturumundan çıkıp Serbest Dolaşıma döner.",
                "Enter: Oynanan görevdeki mevcut aşamayı / kontrol noktasını atlar.",
                "Enter: Oynanan görevdeki mevcut aşamayı baştan başlatır.",
                "Enter: Oynanan görevi en baştan yeniden başlatır."
            };
            int c = std::clamp(g_MissionCtrlAction, 0, 3);
            *outLabel = "Aktif Görev Kontrolü";
            *outDesc = kCtrlDescs[c];
            std::snprintf(outVal, valCap, "%s", kCtrls[c]);
            *outCol = (c == 0) ? 0xFF7B7BFFu : 0x38BDF8FFu;
            return;
        }
        if (index == 4)
        {
            *outLabel = "Aktif Görevleri Yenile";
            *outDesc = "Oyun belleğinden hikaye akışındaki aktif görev düğümlerini tarar.";
            std::snprintf(outVal, valCap, "⏎ YENİLE");
            *outCol = 0x00E599FFu;
            return;
        }

        int listIdx = index - kMissionHeaderRows;
        if (g_MissionSearchIndices.empty() || listIdx < 0 || listIdx >= static_cast<int>(g_MissionSearchIndices.size()))
        {
            *outLabel = "(Eşleşen görev yok)";
            *outDesc = "Filtreyi veya aramayı değiştirin (Delete ile aramayı temizleyebilirsiniz).";
            std::snprintf(outVal, valCap, "—");
            *outCol = 0x94A3B8FFu;
            return;
        }

        const auto& m = kGta6Missions[g_MissionSearchIndices[listIdx]];
        bool active = IsMissionNodeActive(m.flowNode);
        if (m.chapter > 0)
            std::snprintf(sLabelBuf, sizeof(sLabelBuf), "[B%d] %s", static_cast<int>(m.chapter), m.title);
        else
            std::snprintf(sLabelBuf, sizeof(sLabelBuf), "[Ek] %s", m.title);
        *outLabel = sLabelBuf;
        std::snprintf(sDescBuf, sizeof(sDescBuf), "%s • %s • ID: %s%s",
            (m.chapter > 0) ? (std::string("Bölüm ") + std::to_string(m.chapter)).c_str() : "Ek Hikaye",
            MissionKindTr(m.kind), m.missionId,
            active ? " • ŞU AN AKTİF" : "");
        *outDesc = sDescBuf;
        if (g_MissionActionMode == 0)
        {
            std::snprintf(outVal, valCap, "▶ BAŞLAT");
            *outCol = (m.kind == MKIND_STORY) ? 0x2EE88AFFu : 0x38BDF8FFu;
        }
        else if (active)
        {
            std::snprintf(outVal, valCap, "● AKTİF");
            *outCol = 0x2EE88AFFu;
        }
        else
        {
            std::snprintf(outVal, valCap, "%s", MissionKindTr(m.kind));
            *outCol = (m.kind == MKIND_STORY) ? 0xFBBF24FFu : 0x94A3B8FFu;
        }
    }

    // ---- Silahlar Alt Menusu (106 Silah + Elimdeki Silahi Birak) ----
    const char* WeaponMenuCatLabel(int cat)
    {
        if (cat <= 0)
            return "Tüm Silahlar (106)";
        return Gta6WeaponCategoryNameTr(cat - 1);
    }

    void RebuildWeaponSearchList()
    {
        g_WepSearchIndices.clear();
        for (int i = 0; i < kGta6WeaponCount; ++i)
        {
            const auto& w = kGta6Weapons[i];
            if (g_WepCatIndex > 0 && static_cast<int>(w.category) != (g_WepCatIndex - 1))
                continue;
            if (!g_WepSearch.empty())
            {
                if (!ContainsCaseInsensitive(w.name, g_WepSearch) &&
                    !ContainsCaseInsensitive(Gta6WeaponCategoryNameTr(w.category), g_WepSearch))
                    continue;
            }
            g_WepSearchIndices.push_back(i);
        }
        int totalRows = kWeaponHeaderRows + static_cast<int>(g_WepSearchIndices.size());
        if (g_WepMenuIndex >= totalRows)
            g_WepMenuIndex = std::max(0, totalRows - 1);
        if (g_WepMenuScroll > g_WepMenuIndex)
            g_WepMenuScroll = g_WepMenuIndex;
    }

    void DropCurrentWeaponFiber(const Ped& me)
    {
        if (!SafeExists(me) || IsPedDeadOrDown(me))
            return;
        if (!SafeNativeExists(kNidMakePedDropWeapon))
        {
            ShowToast("[SadoMOD] SİLAH BIRAKMA BU OYUN SÜRÜMÜNDE DESTEKLENMİYOR!", 0xFF5A5AFFu);
            return;
        }
        vh::invoke<Entity>(kNidMakePedDropWeapon, me, TRUE, 0, FALSE, FALSE);
        ShowToast("[SadoMOD] ELİNİZDEKİ SİLAH BIRAKILDI! ARTIK YENİ SİLAH ALABİLİRSİNİZ.", 0x2EE88AFFu, 3.6);
    }

    void GiveOrEquipWeaponFiber(int wepIdx, const Ped& me)
    {
        if (wepIdx < 0 || wepIdx >= kGta6WeaponCount)
            return;
        if (!SafeExists(me) || IsPedDeadOrDown(me))
            return;
        const auto& w = kGta6Weapons[wepIdx];
        bool alreadyOwned = (WEAPON::HAS_PED_GOT_WEAPON(me, w.hash, 0, FALSE) != FALSE);
        if (alreadyOwned)
        {
            WEAPON::SET_CURRENT_PED_WEAPON(me, w.hash, TRUE, 0, FALSE, FALSE, 4);
            FillCurrentAmmoSafe(me);
            char msg[160] = {};
            std::snprintf(msg, sizeof(msg), "[SadoMOD] KUŞANILDI: %s", w.name);
            ShowToast(msg, 0x38BDF8FFu, 3.0);
            return;
        }

        BOOL ok = giveWeapon(me, w.hash);
        if (ok)
        {
            if (g_AutoEquipWeapon)
                WEAPON::SET_CURRENT_PED_WEAPON(me, w.hash, TRUE, 0, FALSE, FALSE, 4);
            FillCurrentAmmoSafe(me);
            char msg[160] = {};
            std::snprintf(msg, sizeof(msg), "[SadoMOD] SİLAH ALINDI: %s", w.name);
            ShowToast(msg, 0x2EE88AFFu, 3.2);
        }
        else
        {
            char msg[192] = {};
            std::snprintf(msg, sizeof(msg), "[SadoMOD] %s ALINAMADI (Slot dolu olabilir) — Önce 'Elimdeki Silahı Bırak' yapın!", w.name);
            ShowToast(msg, 0xFF5A5AFFu, 4.5);
        }
    }

    void GetWeaponMenuItemDisplay(int index, const Ped& me, const char** outLabel, char* outVal, size_t valCap, uint32_t* outCol, const char** outDesc)
    {
        static char sWepDescBuf[192] = {};
        if (index == 0)
        {
            *outLabel = "Kategori";
            *outDesc = "Sol / Sağ ok ile silah kategorisini seçin (Tabanca, Pompalı, Taarruz, Keskin Nişancı vb.).";
            std::snprintf(outVal, valCap, "‹ %s ›", WeaponMenuCatLabel(g_WepCatIndex));
            *outCol = 0x38BDF8FFu;
            return;
        }
        if (index == 1)
        {
            *outLabel = "Silah Ara";
            *outDesc = "Bu satırdayken harf yazarak silah arayın (Enter / Delete: Aramayı temizle).";
            if (g_WepSearch.empty())
            {
                std::snprintf(outVal, valCap, "(Burada Yazarak Ara...)");
                *outCol = 0x94A3B8FFu;
            }
            else
            {
                std::snprintf(outVal, valCap, "\"%s\" (%d)", g_WepSearch.c_str(), static_cast<int>(g_WepSearchIndices.size()));
                *outCol = 0xFBBF24FFu;
            }
            return;
        }
        if (index == 2)
        {
            *outLabel = "Sınırsız Mermi";
            *outDesc = "Şarjör değiştirme yok ve mermi her zaman dolu kalır.";
            std::snprintf(outVal, valCap, "%s", g_InfiniteAmmoEnabled ? "● AÇIK" : "○ KAPALI");
            *outCol = g_InfiniteAmmoEnabled ? 0x2EE88AFFu : 0x94A3B8FFu;
            return;
        }
        if (index == 3)
        {
            *outLabel = "Elimdeki Silahı Bırak";
            *outDesc = "Elinizdeki silahı yere bırakır — oyunun 2 silahlık slotunda yeni silah için yer açar!";
            std::snprintf(outVal, valCap, "⏎ BIRAK");
            *outCol = 0xFF7B7BFFu;
            return;
        }
        if (index == 4)
        {
            *outLabel = "Alınca Otomatik Kuşan";
            *outDesc = "Açıkken yeni aldığınız silahı doğrudan elinize verir ve mermisini doldurur.";
            std::snprintf(outVal, valCap, "%s", g_AutoEquipWeapon ? "● AÇIK" : "○ KAPALI");
            *outCol = g_AutoEquipWeapon ? 0x2EE88AFFu : 0x94A3B8FFu;
            return;
        }
        if (index == 5)
        {
            *outLabel = "Mevcut Silah Mermisini Doldur";
            *outDesc = "Elinizdeki silahın şarjörünü ve yedek mermisini anında doldurur.";
            std::snprintf(outVal, valCap, "⏎ DOLDUR");
            *outCol = 0x00E599FFu;
            return;
        }

        int listIdx = index - kWeaponHeaderRows;
        if (g_WepSearchIndices.empty() || listIdx < 0 || listIdx >= static_cast<int>(g_WepSearchIndices.size()))
        {
            *outLabel = "";
            *outDesc = "";
            outVal[0] = '\0';
            *outCol = 0x94A3B8FFu;
            return;
        }

        const auto& w = kGta6Weapons[g_WepSearchIndices[listIdx]];
        bool owned = SafeExists(me) && (WEAPON::HAS_PED_GOT_WEAPON(me, w.hash, 0, FALSE) != FALSE);
        *outLabel = w.name;
        std::snprintf(sWepDescBuf, sizeof(sWepDescBuf), "%s • %s",
            Gta6WeaponCategoryNameTr(w.category),
            owned ? "Envanterinizde var — Enter ile kuşan" : "Enter ile envantere al (slot doluysa önce elinizdekini bırakın)");
        *outDesc = sWepDescBuf;
        if (owned)
        {
            std::snprintf(outVal, valCap, "● KUŞAN");
            *outCol = 0x2EE88AFFu;
        }
        else
        {
            std::snprintf(outVal, valCap, "+ AL");
            *outCol = 0xFBBF24FFu;
        }
    }

    // ---- Lucia, Jason & Yanindaki Mandy Vucut Gelistirme / Bolgesel Sekillendirme Alt Menusu ----
    void ApplyBodyPresetToTarget(sado_body::Shape& outShape, int& outPreset, bool& outEnabled, int presetIdx)
    {
        outPreset = std::clamp(presetIdx, 0, 7);
        sado_body::Shape s{};
        switch (outPreset)
        {
        case 1: // Atletik
            s.muscle = 45; s.fat = -15; s.muscleDef = 50;
            s.region[sado_body::REG_SHOULDERS] = 20;
            s.region[sado_body::REG_ARMS] = 20;
            s.region[sado_body::REG_LEGS] = 20;
            outEnabled = true;
            break;
        case 2: // Kasli
            s.muscle = 80; s.fat = -25; s.muscleDef = 100;
            s.region[sado_body::REG_CHEST] = 30;
            s.region[sado_body::REG_ARMS] = 40;
            s.region[sado_body::REG_SHOULDERS] = 40;
            s.region[sado_body::REG_LEGS] = 30;
            outEnabled = true;
            break;
        case 3: // Vucut Gelistirmeci
            s.muscle = 100; s.fat = -40; s.muscleDef = 150;
            s.region[sado_body::REG_CHEST] = 60;
            s.region[sado_body::REG_ARMS] = 80;
            s.region[sado_body::REG_SHOULDERS] = 70;
            s.region[sado_body::REG_LEGS] = 60;
            s.region[sado_body::REG_NECK] = 40;
            s.region[sado_body::REG_WAIST] = -30;
            outEnabled = true;
            break;
        case 4: // Fit & Belirgin
            s.muscle = 30; s.fat = -35; s.muscleDef = 120;
            s.region[sado_body::REG_WAIST] = -40;
            s.region[sado_body::REG_GLUTES] = 30;
            outEnabled = true;
            break;
        case 5: // Zayif / Ince
            s.muscle = -20; s.fat = -70; s.muscleDef = 20;
            s.region[sado_body::REG_WAIST] = -50;
            outEnabled = true;
            break;
        case 6: // Dolgun / Kivrimli
            s.muscle = 10; s.fat = 35; s.muscleDef = 20;
            s.region[sado_body::REG_CHEST] = 60;
            s.region[sado_body::REG_GLUTES] = 80;
            s.region[sado_body::REG_WAIST] = -30;
            s.region[sado_body::REG_LEGS] = 30;
            outEnabled = true;
            break;
        case 7: // Orijinal
        default:
            break;
        }
        outShape = s;
    }

    void ActivateBodyShapeMenuItem(int index, int dir)
    {
        if (index == 0)
        {
            if (g_BodyTargetMandy)
            {
                g_BodyTargetMandy = false;
                ShowToast("[SadoMOD v2] VÜCUT HEDEFİ: KENDİ KARAKTERİNİZ", 0x38BDF8FFu);
            }
            else if (g_MandyEngine.IsCompanionAlive())
            {
                g_BodyTargetMandy = true;
                ShowToast("[SadoMOD v2] VÜCUT HEDEFİ: YANINDAKİ MANDY (Tüm vücut ayarları ona uygulanır)", 0xF472B6FFu, 3.2);
            }
            else
            {
                ShowToast("[SadoMOD v2] Önce Oyuncu sekmesinden Mandy'i yanınıza çağırın!", 0xFBBF24FFu, 3.0);
            }
            return;
        }

        bool toMandy = g_BodyTargetMandy && g_MandyEngine.IsCompanionAlive();
        int c = std::clamp(g_BodyEditChar, 0, 1);
        auto& s = toMandy ? g_MandyBodyWanted : g_BodyWanted[c];
        int& presetRef = toMandy ? g_MandyBodyPreset : g_BodyPreset[c];
        bool& enabledRef = toMandy ? g_MandyBodyShapeEnabled : g_BodyShapeEnabled;
        int& sweatRef = toMandy ? g_MandyBodySweatLevel : g_BodySweatLevel;

        switch (index)
        {
        case 1:
            enabledRef = !enabledRef;
            if (toMandy)
                ShowToast(enabledRef ? "[SadoMOD] YANINDAKİ MANDY VÜCUT GELİŞTİRME: AÇIK (Anında uygulanır)"
                                     : "[SadoMOD] YANINDAKİ MANDY VÜCUT GELİŞTİRME: KAPALI (Orijinal vücuda dönüldü)",
                          enabledRef ? 0xF472B6FFu : 0xFBBF24FFu);
            else
                ShowToast(enabledRef ? "[SadoMOD] VÜCUT GELİŞTİRME: AÇIK (Anında uygulanır)"
                                     : "[SadoMOD] VÜCUT GELİŞTİRME: KAPALI (Orijinal vücuda dönüldü)",
                          enabledRef ? 0x2EE88AFFu : 0xFBBF24FFu);
            break;
        case 2:
            if (toMandy)
                ShowToast("[SadoMOD v2] Yanındaki Mandy modu açık — Lucia/Jason için üstteki ayarı kapatın.", 0xF472B6FFu, 2.8);
            else
                g_BodyEditChar = (g_BodyEditChar + 1) % 2;
            break;
        case 3:
        {
            int next = (presetRef + dir + 8) % 8;
            if (next == 0) next = (dir > 0) ? 1 : 7;
            ApplyBodyPresetToTarget(s, presetRef, enabledRef, next);
            static const char* const kPNames[] = { "Özel", "Atletik", "Kaslı", "Vücut Geliştirmeci", "Fit & Belirgin", "Zayıf / İnce", "Dolgun / Kıvrımlı", "Orijinal" };
            char msg[160] = {};
            std::snprintf(msg, sizeof(msg), "[SadoMOD] %s PROFİL: %s (Kas %+d%%, Yağ %+d%%)",
                toMandy ? "YANINDAKİ MANDY" : ((c == 0) ? "LUCIA" : "JASON"), kPNames[presetRef], s.muscle, s.fat);
            ShowToast(msg, (toMandy || c == 0) ? 0xF472B6FFu : 0x60A5FAFFu);
            break;
        }
        case 4:
        {
            s.muscle = std::clamp(s.muscle + dir * 10, -100, sado_body::kMuscleMax);
            presetRef = 0;
            if (s.muscle != 0) enabledRef = true;
            break;
        }
        case 5:
            s.fat = std::clamp(s.fat + dir * 10, -100, 100);
            presetRef = 0;
            if (s.fat != 0) enabledRef = true;
            break;
        case 6:
        case 7:
        case 8:
        case 9:
        case 10:
        case 11:
        case 12:
        {
            int reg = index - 6; // 0..6 = REG_CHEST..REG_NECK
            bool superReg = (sado_body::MaxForRegion(reg) >= 250);
            int step = (superReg && s.region[reg] >= 100 && !(s.region[reg] == 100 && dir < 0)) ? 25 : 10;
            s.region[reg] = std::clamp(s.region[reg] + dir * step, sado_body::kRegMin, sado_body::MaxForRegion(reg));
            presetRef = 0;
            if (s.region[reg] != 0) enabledRef = true;
            break;
        }
        case 13:
        {
            int step = (s.muscleDef >= 100 && !(s.muscleDef == 100 && dir < 0)) ? 25 : 10;
            s.muscleDef = std::clamp(s.muscleDef + dir * step, 0, sado_body::kDefMax);
            presetRef = 0;
            if (s.muscleDef != 0) enabledRef = true;
            break;
        }
        case 14:
            sweatRef = (sweatRef + dir + 4) % 4;
            break;
        case 15:
            if (dir > 0)
            {
                s = sado_body::Shape{};
                presetRef = 7;
                if (toMandy)
                {
                    g_MandyBodySweatLevel = 0;
                    ShowToast("[SadoMOD] YANINDAKİ MANDY ORİJİNAL VÜCUDUNA SIFIRLANDI!", 0xF472B6FFu);
                }
                else
                {
                    ShowToast((c == 0) ? "[SadoMOD] LUCIA ORİJİNAL VÜCUDUNA SIFIRLANDI!" : "[SadoMOD] JASON ORİJİNAL VÜCUDUNA SIFIRLANDI!", 0x38BDF8FFu);
                }
            }
            break;
        case 16:
            if (dir > 0)
            {
                g_BodyWanted[0] = sado_body::Shape{};
                g_BodyWanted[1] = sado_body::Shape{};
                g_BodyPreset[0] = 7;
                g_BodyPreset[1] = 7;
                g_BodySweatLevel = 0;
                g_BodyShapeEnabled = false;
                g_MandyBodyWanted = sado_body::Shape{};
                g_MandyBodyPreset = 7;
                g_MandyBodySweatLevel = 0;
                g_MandyBodyShapeEnabled = false;
                ShowToast("[SadoMOD] LUCIA, JASON VE MANDY ORİJİNAL VÜCUTLARINA DÖNDÜ!", 0x2EE88AFFu);
            }
            break;
        default:
            break;
        }
        SaveSettings();
    }

    void GetBodyShapeMenuItemDisplay(int index, const char** outLabel, char* outVal, size_t valCap, uint32_t* outCol, const char** outDesc)
    {
        bool toMandy = g_BodyTargetMandy && g_MandyEngine.IsCompanionAlive();
        int c = std::clamp(g_BodyEditChar, 0, 1);
        const auto& s = toMandy ? g_MandyBodyWanted : g_BodyWanted[c];
        int curPreset = toMandy ? g_MandyBodyPreset : g_BodyPreset[c];
        bool curEnabled = toMandy ? g_MandyBodyShapeEnabled : g_BodyShapeEnabled;
        int curSweat = toMandy ? g_MandyBodySweatLevel : g_BodySweatLevel;
        bool isFem = toMandy || (c == 0);

        auto fmtPct = [&](int pct, uint32_t posCol) {
            std::snprintf(outVal, valCap, "‹ %+d%% ›", pct);
            *outCol = (pct > 0) ? posCol : (pct < 0) ? 0x38BDF8FFu : 0x94A3B8FFu;
        };
        switch (index)
        {
        case 0:
            *outLabel = "Mandy'ye Uygula (Yanındaki)";
            *outDesc = "Açıkken hazır profiller, kas/yağ, göğüs/kalça/bel ve terleme dahil tüm vücut ayarları yanınızdaki Mandy'ye uygulanır.";
            std::snprintf(outVal, valCap, "%s", toMandy ? "● AÇIK" : "○ KAPALI");
            *outCol = toMandy ? 0xF472B6FFu : 0x94A3B8FFu;
            break;
        case 1:
            *outLabel = toMandy ? "Mandy Vücut Geliştirme" : "Vücut Geliştirme";
            *outDesc = toMandy
                ? "Açıkken yanınızdaki Mandy'in vücut ayarları anında uygulanır. Kayda yazmaz; kapatınca orijinale döner."
                : "Açıkken Lucia ve Jason vücut ayarları anında uygulanır. Kayda yazmaz; kapatınca orijinale döner.";
            std::snprintf(outVal, valCap, "%s", curEnabled ? "● AÇIK" : "○ KAPALI");
            *outCol = curEnabled ? (toMandy ? 0xF472B6FFu : 0x2EE88AFFu) : 0x94A3B8FFu;
            break;
        case 2:
            *outLabel = "Hedef Karakter";
            *outDesc = toMandy
                ? "Mandy'ye Uygula (Yanındaki) açık — şu an yanınızdaki Mandy'in vücudunu düzenliyorsunuz."
                : "Düzenlemek istediğiniz karakteri seçin (Mandy açıkken Lucia/Mandy slotu doğrudan Mandy'ye uygulanır).";
            std::snprintf(outVal, valCap, "%s",
                toMandy ? "‹ Yanındaki Mandy ›"
                        : ((c == 0) ? (g_CachedIsMandy ? "‹ Mandy (Lucia Slotu) ›" : "‹ Lucia ›") : "‹ Jason ›"));
            *outCol = isFem ? 0xF472B6FFu : 0x60A5FAFFu;
            break;
        case 3:
        {
            static const char* const kPresets[] = {
                "‹ Özel ›",
                "‹ Atletik ›",
                "‹ Kaslı ›",
                "‹ Vücut Geliştirmeci ›",
                "‹ Fit & Belirgin ›",
                "‹ Zayıf / İnce ›",
                "‹ Dolgun / Kıvrımlı ›",
                "‹ Orijinal ›"
            };
            *outLabel = "Hazır Vücut Profili";
            *outDesc = "Seçili karakter için tek tıkla hazır vücut geliştirme/fit/kıvrımlı profil uygular.";
            std::snprintf(outVal, valCap, "%s", kPresets[std::clamp(curPreset, 0, 7)]);
            *outCol = isFem ? 0xF472B6FFu : 0x60A5FAFFu;
            break;
        }
        case 4:
            *outLabel = "Genel Kas Oranı";
            *outDesc = "Tüm vücut kas kütlesini ve kas ifadelerini büyütür (-100% .. +200%).";
            fmtPct(s.muscle, 0x2EE88AFFu);
            break;
        case 5:
            *outLabel = "Genel Yağ / Kilo";
            *outDesc = "Tüm vücut yağ oranını ayarlar (-100% ince, 0% orijinal, +100% kilolu).";
            fmtPct(s.fat, 0xFBBF24FFu);
            break;
        case 6:
            *outLabel = isFem ? "Göğüs / Üst Gövde" : "Göğüs Kası (Pecs)";
            *outDesc = isFem ? "Göğüs boyutu, dekolte dolgunluğu ve üst gövde hacmi (-100% .. +200%)."
                             : "Jason göğüs kası ve üst gövde hacmi (-100% .. +200%).";
            fmtPct(s.region[sado_body::REG_CHEST], 0xF472B6FFu);
            break;
        case 7:
            *outLabel = "Kalça & Basen";
            *outDesc = "Kalça, basen ve glute kas/hacim şekillendirmesi (-100% .. +200%).";
            fmtPct(s.region[sado_body::REG_GLUTES], 0xF472B6FFu);
            break;
        case 8:
            *outLabel = "Bel & Karın";
            *outDesc = "Negatif değer beli inceltir, pozitif değer karın/gövde hacmi ekler (-100% .. +150%).";
            fmtPct(s.region[sado_body::REG_WAIST], 0xFBBF24FFu);
            break;
        case 9:
            *outLabel = "Kollar (Biceps & Triceps)";
            *outDesc = "Üst kol, biceps, triceps ve ön kol kas/hacim ayarı (-100% .. +200%).";
            fmtPct(s.region[sado_body::REG_ARMS], 0x2EE88AFFu);
            break;
        case 10:
            *outLabel = "Omuzlar & Sırt";
            *outDesc = "Omuz genişliği (Delts) ve sırt (Lats) kas/hacim ayarı (-100% .. +250%).";
            fmtPct(s.region[sado_body::REG_SHOULDERS], 0x2EE88AFFu);
            break;
        case 11:
            *outLabel = "Bacaklar (Uyluk & Baldır)";
            *outDesc = "Uyluk (Quads) ve baldır kas/hacim şekillendirmesi (-100% .. +250%).";
            fmtPct(s.region[sado_body::REG_LEGS], 0x2EE88AFFu);
            break;
        case 12:
            *outLabel = "Boyun Kalınlığı";
            *outDesc = "Boyun kalınlığı ve trapez kası ayarı (-100% .. +150%).";
            fmtPct(s.region[sado_body::REG_NECK], 0x2EE88AFFu);
            break;
        case 13:
            *outLabel = "Kas Belirginliği (Definisyon)";
            *outDesc = "Karın, kol, sırt ve bacak kas çizgilerini çok belirginleştirir (%0 .. %250).";
            std::snprintf(outVal, valCap, "‹ +%d%% ›", s.muscleDef);
            *outCol = (s.muscleDef > 0) ? 0x00E5A3FFu : 0x94A3B8FFu;
            break;
        case 14: {
            static const char* const kSw[] = { "‹ Normal ›", "‹ Hafif Terli ›", "‹ Spor Terli ›", "‹ Sırılsıklam ›" };
            *outLabel = "Terleme / Islaklık";
            *outDesc = toMandy
                ? "Yanınızdaki Mandy'in cildinde spor sonrası canlı terli parlaklık ve ıslaklık oluşturur."
                : "Karakterin cildinde spor sonrası canlı terli parlaklık ve ıslaklık oluşturur.";
            std::snprintf(outVal, valCap, "%s", kSw[std::clamp(curSweat, 0, 3)]);
            *outCol = (curSweat > 0) ? 0x38BDF8FFu : 0x94A3B8FFu;
            break;
        }
        case 15:
            *outLabel = toMandy ? "Yanındaki Mandy'i Orijinale Sıfırla"
                                : ((c == 0) ? "Lucia'yı Orijinale Sıfırla" : "Jason'ı Orijinale Sıfırla");
            *outDesc = "Sadece seçili karakterin tüm kas, yağ ve bölgesel ayarlarını orijinale döndürür.";
            std::snprintf(outVal, valCap, "⏎ SIFIRLA");
            *outCol = 0x38BDF8FFu;
            break;
        case 16:
            *outLabel = "Tümünü Orijinale Sıfırla";
            *outDesc = "Lucia, Jason ve yanındaki Mandy'in vücudunu orijinale döndürür ve vücut modunu kapatır.";
            std::snprintf(outVal, valCap, "⏎ SIFIRLA");
            *outCol = 0xFF7B7BFFu;
            break;
        default:
            *outLabel = "";
            *outDesc = "";
            outVal[0] = '\0';
            *outCol = 0xFFFFFFFFu;
            break;
        }
    }

    int ResolveActiveSuitGender()
    {
        if (g_SuitGenderMode == 1) return sado_suits::GENDER_MALE;
        if (g_SuitGenderMode == 2) return sado_suits::GENDER_FEMALE;
        if (g_SuitTargetMandy && g_MandyEngine.IsCompanionAlive())
            return sado_suits::GENDER_FEMALE;
        return g_SuitDetectedGender;
    }

    Ped ResolveSuitTargetPed(const Ped& me)
    {
        if (g_SuitTargetMandy && g_MandyEngine.IsCompanionAlive())
            return g_MandyEngine.companionPed;
        return me;
    }

    int GetActiveMenuVisibleRows();
    void GetVehicleMenuItemDisplay(int index, const char** outLabel, char* outVal, size_t valCap, uint32_t* outCol, const char** outDesc);

    void RebuildSuitList(const Ped& me)
    {
        uint64_t sBase = 0;
        size_t sSize = 0;
        if (GetBuild1021GameImageCached(sBase, sSize))
        {
            int detected = sado_suits::DetectPlayerGenderSeh(sBase, sSize, me);
            if (detected == sado_suits::GENDER_MALE || detected == sado_suits::GENDER_FEMALE)
                g_SuitDetectedGender = detected;
        }

        g_SuitVisibleIndices.clear();
        int gender = ResolveActiveSuitGender();
        if (g_SuitCatIndex == 0)
        {
            for (int i = 0; i < sado_suits::kSuitComboCount; ++i)
            {
                if (sado_suits::kSuitCombos[i].gender == gender)
                    g_SuitVisibleIndices.push_back(i);
            }
        }
        else if (g_SuitCatIndex == 1)
        {
            for (int i = 0; i < sado_suits::kChicComboCount; ++i)
                g_SuitVisibleIndices.push_back(i);
        }
        else if (g_SuitCatIndex == 2)
        {
            for (int i = 0; i < sado_suits::kBikiniComboCount; ++i)
                g_SuitVisibleIndices.push_back(i);
        }
        else if (g_SuitCatIndex == 3)
        {
            for (int i = 0; i < sado_suits::kCropShortComboCount; ++i)
                g_SuitVisibleIndices.push_back(i);
        }
        else
        {
            uint8_t wantSlot = static_cast<uint8_t>(g_SuitCatIndex - 4);
            for (int i = 0; i < sado_suits::kSuitPieceCount; ++i)
            {
                if (sado_suits::kSuitPieces[i].gender == gender && sado_suits::kSuitPieces[i].slot == wantSlot)
                    g_SuitVisibleIndices.push_back(i);
            }
        }

        int totalItems = std::max(kSuitHeaderRows + 1, kSuitHeaderRows + static_cast<int>(g_SuitVisibleIndices.size()));
        if (g_SuitMenuIndex >= totalItems)
            g_SuitMenuIndex = std::max(0, totalItems - 1);
        g_SuitMenuScroll = 0;
        int maxVis = GetActiveMenuVisibleRows();
        if (g_SuitMenuIndex >= maxVis)
            g_SuitMenuScroll = g_SuitMenuIndex - maxVis + 1;
    }

    void GetSuitMenuItemDisplay(int index, const char** outLabel, char* outVal, size_t valCap, uint32_t* outCol, const char** outDesc)
    {
        if (index == 0)
        {
            bool active = g_SuitTargetMandy && g_MandyEngine.IsCompanionAlive();
            *outLabel = "Mandy'ye Giydir (Yanındaki)";
            *outDesc = "Açıkken seçtiğiniz tüm kıyafetler, bikiniler, dekolte kombinler ve Çıplak seçeneği yanınızdaki Mandy'ye uygulanır.";
            std::snprintf(outVal, valCap, "%s", active ? "● AÇIK" : "○ KAPALI");
            *outCol = active ? 0xF472B6FFu : 0x94A3B8FFu;
            return;
        }
        if (index == 1)
        {
            static const char* const kCats[8] = {
                "‹ Hazır Takım Kombinleri ›",
                "‹ Şık Dekolte & Gece Elbiseleri ›",
                "‹ Bikini & Plaj Kombinleri (Lucia) ›",
                "‹ Crop & Şort Kombinleri (Lucia) ›",
                "‹ Takım Ceketleri / Blazer ›",
                "‹ Gömlek & Şık Crop Üstler ›",
                "‹ Pantolon, Etek & Şortlar ›",
                "‹ Klasik Ayakkabı & Sneaker ›"
            };
            *outLabel = "Kategori";
            *outDesc = "Takım elbise, dekolte gece elbisesi, bikini, crop+şort veya tekil parçalar arasında geç (Sol / Sağ).";
            std::snprintf(outVal, valCap, "%s", kCats[std::clamp(g_SuitCatIndex, 0, 7)]);
            *outCol = (g_SuitCatIndex >= 1 && g_SuitCatIndex <= 3) ? 0xF472B6FFu : 0x38BDF8FFu;
            return;
        }
        if (index == 2)
        {
            *outLabel = "Karakter Filtresi";
            *outDesc = "Mevcut karakteri (Mandy, Lucia, Jason) otomatik algılar veya kıyafet kataloğunu manuel seçtirir.";
            if (g_SuitGenderMode == 0)
                std::snprintf(outVal, valCap, "‹ Otomatik (%s) ›",
                    (g_SuitTargetMandy && g_MandyEngine.IsCompanionAlive()) ? "Yanındaki Mandy"
                    : (g_CachedIsMandy ? "Mandy" : ((g_SuitDetectedGender == sado_suits::GENDER_FEMALE) ? "Lucia" : "Jason")));
            else if (g_SuitGenderMode == 1)
                std::snprintf(outVal, valCap, "‹ Jason (Erkek) ›");
            else
                std::snprintf(outVal, valCap, "‹ Lucia / Mandy (Kadın) ›");
            *outCol = (ResolveActiveSuitGender() == sado_suits::GENDER_FEMALE) ? 0xF472B6FFu : 0x60A5FAFFu;
            return;
        }
        if (index == 3)
        {
            bool toMandy = g_SuitTargetMandy && g_MandyEngine.IsCompanionAlive();
            *outLabel = toMandy ? "Mandy'i Soy (Tamamen Çıplak)" : "Çıplak (Tamamen Kıyafetsiz)";
            *outDesc = toMandy
                ? "Yanınızdaki Mandy'in tüm dış kıyafetlerini ve bikini/iç çamaşırını tamamen çıkarır."
                : "Tüm dış kıyafetleri ve bikini/iç çamaşırını tamamen çıkarır (saç, sakal ve dövmeler korunur).";
            std::snprintf(outVal, valCap, "⏎ UYGULA");
            *outCol = 0xF472B6FFu;
            return;
        }
        if (index == 4)
        {
            bool toMandy = g_SuitTargetMandy && g_MandyEngine.IsCompanionAlive();
            *outLabel = toMandy ? "Mandy Orijinal Kıyafete Dön" : "Orijinal Kıyafete Dön";
            *outDesc = toMandy
                ? "Yanınızdaki Mandy'i kendi varsayılan kıyafetine geri döndürür."
                : "Karakteri varsayılan hikaye kıyafetine geri döndürür.";
            std::snprintf(outVal, valCap, "⏎ SIFIRLA");
            *outCol = 0xFF7B7BFFu;
            return;
        }

        int listIdx = index - kSuitHeaderRows;
        if (listIdx >= 0 && listIdx < static_cast<int>(g_SuitVisibleIndices.size()))
        {
            int itemIdx = g_SuitVisibleIndices[listIdx];
            if (g_SuitCatIndex == 0 && itemIdx >= 0 && itemIdx < sado_suits::kSuitComboCount)
            {
                const auto& combo = sado_suits::kSuitCombos[itemIdx];
                *outLabel = combo.trName;
                *outDesc = combo.trDesc;
                std::snprintf(outVal, valCap, "⏎ KOMBİN GİY");
                *outCol = 0x00E599FFu;
                return;
            }
            if (g_SuitCatIndex == 1 && itemIdx >= 0 && itemIdx < sado_suits::kChicComboCount)
            {
                const auto& combo = sado_suits::kChicCombos[itemIdx];
                *outLabel = combo.trName;
                *outDesc = combo.trDesc;
                std::snprintf(outVal, valCap, "⏎ GİY");
                *outCol = 0xF472B6FFu;
                return;
            }
            if (g_SuitCatIndex == 2 && itemIdx >= 0 && itemIdx < sado_suits::kBikiniComboCount)
            {
                const auto& combo = sado_suits::kBikiniCombos[itemIdx];
                *outLabel = combo.trName;
                *outDesc = combo.trDesc;
                std::snprintf(outVal, valCap, "⏎ BİKİNİ GİY");
                *outCol = 0xF472B6FFu;
                return;
            }
            if (g_SuitCatIndex == 3 && itemIdx >= 0 && itemIdx < sado_suits::kCropShortComboCount)
            {
                const auto& combo = sado_suits::kCropShortCombos[itemIdx];
                *outLabel = combo.trName;
                *outDesc = combo.trDesc;
                std::snprintf(outVal, valCap, "⏎ KOMBİN GİY");
                *outCol = 0x38BDF8FFu;
                return;
            }
            if (g_SuitCatIndex >= 4 && itemIdx >= 0 && itemIdx < sado_suits::kSuitPieceCount)
            {
                const auto& piece = sado_suits::kSuitPieces[itemIdx];
                *outLabel = piece.trName;
                *outDesc = piece.trDesc;
                std::snprintf(outVal, valCap, "⏎ GİY");
                *outCol = 0x2EE88AFFu;
                return;
            }
        }

        *outLabel = "Takım Bulunamadı";
        *outDesc = "Farklı bir kategori veya karakter filtresi seçin.";
        outVal[0] = '\0';
        *outCol = 0x94A3B8FFu;
    }

    // ---- Stil Alt Menusu (Sac Stilleri, Uzunluklar, Canli Sac Renkleri, Sakal & Aksesuarlar) ----
    int ResolveActiveStyleGender()
    {
        if (g_StyleGenderMode == 1) return sado_suits::GENDER_MALE;
        if (g_StyleGenderMode == 2) return sado_suits::GENDER_FEMALE;
        if (g_StyleTargetMandy && g_MandyEngine.IsCompanionAlive())
            return sado_suits::GENDER_FEMALE;
        return g_SuitDetectedGender;
    }

    Ped ResolveStyleTargetPed(const Ped& me)
    {
        if (g_StyleTargetMandy && g_MandyEngine.IsCompanionAlive())
            return g_MandyEngine.companionPed;
        return me;
    }

    void RebuildStyleList(const Ped& me)
    {
        uint64_t sBase = 0;
        size_t sSize = 0;
        if (GetBuild1021GameImageCached(sBase, sSize))
        {
            int detected = sado_suits::DetectPlayerGenderSeh(sBase, sSize, me);
            if (detected == sado_suits::GENDER_MALE || detected == sado_suits::GENDER_FEMALE)
                g_SuitDetectedGender = detected;
        }

        g_StyleVisibleIndices.clear();
        int gender = ResolveActiveStyleGender();
        int cat = std::clamp(g_StyleCatIndex, 0, static_cast<int>(sado_style::SCAT_COUNT) - 1);

        for (int i = 0; i < sado_style::kStyleItemCount; ++i)
        {
            const auto& it = sado_style::kStyleItems[i];
            if (it.category != static_cast<uint8_t>(cat))
                continue;
            // Sac renkleri unisex (2); Sakal kategorisi her zaman Jason sakallarini gosterir
            if (it.gender == 2 || cat == sado_style::SCAT_BEARD || it.gender == static_cast<uint8_t>(gender))
                g_StyleVisibleIndices.push_back(i);
        }

        int totalItems = std::max(kStyleHeaderRows + 1, kStyleHeaderRows + static_cast<int>(g_StyleVisibleIndices.size()));
        if (g_StyleMenuIndex >= totalItems)
            g_StyleMenuIndex = std::max(0, totalItems - 1);
        g_StyleMenuScroll = 0;
        int maxVis = GetActiveMenuVisibleRows();
        if (g_StyleMenuIndex >= maxVis)
            g_StyleMenuScroll = g_StyleMenuIndex - maxVis + 1;
    }

    void GetStyleMenuItemDisplay(int index, const char** outLabel, char* outVal, size_t valCap, uint32_t* outCol, const char** outDesc)
    {
        bool toMandy = g_StyleTargetMandy && g_MandyEngine.IsCompanionAlive();
        int cat = std::clamp(g_StyleCatIndex, 0, static_cast<int>(sado_style::SCAT_COUNT) - 1);
        if (index == 0)
        {
            *outLabel = "Mandy'ye Uygula (Yanındaki)";
            *outDesc = "Açıkken seçtiğiniz tüm saç stilleri, canlı saç renkleri, gözlük, saat ve şapkalar yanınızdaki Mandy'ye uygulanır.";
            std::snprintf(outVal, valCap, "%s", toMandy ? "● AÇIK" : "○ KAPALI");
            *outCol = toMandy ? 0xF472B6FFu : 0x94A3B8FFu;
            return;
        }
        if (index == 1)
        {
            static const char* const kCats[sado_style::SCAT_COUNT] = {
                "‹ Kısa Saçlar ›",
                "‹ Orta Saçlar ›",
                "‹ Uzun Saçlar ›",
                "‹ Saç Renkleri (28) ›",
                "‹ Sakal & Bıyık (Jason) ›",
                "‹ Güneş Gözlükleri ›",
                "‹ Saatler & Şapkalar ›"
            };
            *outLabel = "Stil Kategorisi";
            *outDesc = "Saç uzunluğu (Kısa/Orta/Uzun), canlı saç renkleri, sakal, gözlük ve saat/şapka seçin (Sol/Sağ).";
            std::snprintf(outVal, valCap, "%s", kCats[cat]);
            *outCol = (cat == sado_style::SCAT_HAIR_COLOR) ? 0xF472B6FFu : 0x38BDF8FFu;
            return;
        }
        if (index == 2)
        {
            *outLabel = "Karakter Filtresi";
            *outDesc = "Mevcut karakteri (Mandy, Lucia, Jason) otomatik algılar veya stil kataloğunu manuel seçtirir.";
            if (g_StyleGenderMode == 0)
                std::snprintf(outVal, valCap, "‹ Otomatik (%s) ›",
                    toMandy ? "Yanındaki Mandy"
                    : (g_CachedIsMandy ? "Mandy" : ((g_SuitDetectedGender == sado_suits::GENDER_FEMALE) ? "Lucia" : "Jason")));
            else if (g_StyleGenderMode == 1)
                std::snprintf(outVal, valCap, "‹ Jason (Erkek) ›");
            else
                std::snprintf(outVal, valCap, "‹ Lucia / Mandy (Kadın) ›");
            *outCol = (ResolveActiveStyleGender() == sado_suits::GENDER_FEMALE) ? 0xF472B6FFu : 0x60A5FAFFu;
            return;
        }
        if (index == 3)
        {
            if (cat == sado_style::SCAT_HAIR_COLOR)
            {
                *outLabel = toMandy ? "Mandy Saç Boyasını Kaldır" : "Canlı Saç Boyasını Kaldır";
                *outDesc = toMandy
                    ? "Yanınızdaki Mandy'in özel saç rengi kilidini temizler ve orijinal saç rengine dönmesine izin verir."
                    : "Uygulanan özel saç rengi kilidini temizler ve karakterin orijinal saç rengine dönmesine izin verir.";
                std::snprintf(outVal, valCap, "⏎ SIFIRLA");
                *outCol = 0xFF7B7BFFu;
            }
            else if (cat == sado_style::SCAT_BEARD)
            {
                *outLabel = "Temiz Tıraş (Sakalı Kaldır)";
                *outDesc = "Jason'ın sakal ve bıyığını tamamen kaldırıp temiz tıraş yapar.";
                std::snprintf(outVal, valCap, "⏎ TIRAŞ ET");
                *outCol = 0xFF7B7BFFu;
            }
            else if (cat == sado_style::SCAT_SHADES)
            {
                *outLabel = toMandy ? "Mandy'in Gözlüğünü Çıkar" : "Güneş Gözlüğünü Çıkar";
                *outDesc = toMandy ? "Yanınızdaki Mandy'in takılı güneş gözlüğünü anında çıkarır." : "Takılı olan güneş gözlüğünü anında çıkarır.";
                std::snprintf(outVal, valCap, "⏎ ÇIKAR");
                *outCol = 0xFF7B7BFFu;
            }
            else if (cat == sado_style::SCAT_ACCESSORY)
            {
                *outLabel = toMandy ? "Mandy Şapka & Saatini Çıkar" : "Şapka & Saati Çıkar";
                *outDesc = toMandy ? "Yanınızdaki Mandy'in takılı şapka ve kol saatini anında çıkarır." : "Takılı olan şapkayı ve kol saatini anında çıkarır.";
                std::snprintf(outVal, valCap, "⏎ ÇIKAR");
                *outCol = 0xFF7B7BFFu;
            }
            else
            {
                *outLabel = toMandy ? "Mandy Orijinal Görünüme Dön" : "Orijinal Görünüme Dön";
                *outDesc = toMandy
                    ? "Yanınızdaki Mandy'in saçını ve görünümünü varsayılan haline sıfırlar."
                    : "Karakterin saçını ve görünümünü varsayılan haline sıfırlar.";
                std::snprintf(outVal, valCap, "⏎ SIFIRLA");
                *outCol = 0xFF7B7BFFu;
            }
            return;
        }

        int listIdx = index - kStyleHeaderRows;
        if (listIdx >= 0 && listIdx < static_cast<int>(g_StyleVisibleIndices.size()))
        {
            int itemIdx = g_StyleVisibleIndices[listIdx];
            if (itemIdx >= 0 && itemIdx < sado_style::kStyleItemCount)
            {
                const auto& it = sado_style::kStyleItems[itemIdx];
                *outLabel = it.trName;
                *outDesc = it.trDesc;
                if (cat == sado_style::SCAT_HAIR_COLOR)
                {
                    uint32_t activeHash = toMandy ? g_MandyActiveHairColorHash : g_ActiveHairColorHash;
                    bool active = (activeHash == it.itemHash);
                    std::snprintf(outVal, valCap, "%s", active ? "● SEÇİLİ" : "⏎ BOYA");
                    *outCol = active ? 0x2EE88AFFu : 0xF472B6FFu;
                }
                else
                {
                    std::snprintf(outVal, valCap, "⏎ UYGULA");
                    *outCol = 0x00E599FFu;
                }
                return;
            }
        }

        *outLabel = "Stil Bulunamadı";
        *outDesc = "Farklı bir kategori veya karakter filtresi seçin.";
        outVal[0] = '\0';
        *outCol = 0x94A3B8FFu;
    }

    struct UiPalette
    {
        uint32_t winBg;
        uint32_t sideBg;
        uint32_t cardBg;
        uint32_t rowAltBg;
        uint32_t borderCol;
        uint32_t accentCol;
        uint32_t selBg;
        uint32_t hoverBg;
        uint32_t pillBg;
        uint32_t textPrimary;
        uint32_t textSecondary;
        uint32_t textMuted;
        int      gradientId;   // 0=duz renk, 1=Okyanus Degrade, 2=Visne Degrade
        uint32_t gradTopRgb;
        uint32_t gradMidRgb;
        uint32_t gradBotRgb;
        uint8_t  winAlpha;
    };

    inline uint32_t RgbaWithAlpha(uint32_t rgb24, uint8_t alpha)
    {
        return ((rgb24 & 0x00FFFFFFu) << 8) | static_cast<uint32_t>(alpha);
    }

    inline uint8_t CurrentUiBgOpacityPct()
    {
        static constexpr uint8_t kOpacities[8] = { 30, 40, 50, 60, 70, 80, 90, 96 };
        return kOpacities[std::clamp(g_UiBgOpacityIndex, 0, 7)];
    }

    int EnsureUiGradientTexture(int gradId, uint32_t topRgb, uint32_t midRgb, uint32_t botRgb, uint32_t glowRgb)
    {
        if (gradId < 1 || gradId > 2)
            return -1;
        static int s_GradTex[2] = { -2, -2 }; // -2 = henuz denenmedi, -1 = yok, >=0 = hazir
        int& cached = s_GradTex[gradId - 1];
        if (cached != -2)
            return cached;

        using CreateTexPixelsFn = int(*)(const uint32_t*, int, int);
        static bool s_Resolved = false;
        static CreateTexPixelsFn s_CreateTexPixels = nullptr;
        if (!s_Resolved)
        {
            s_Resolved = true;
            HMODULE vh = GetModuleHandleA("ViceHook.dll");
            if (vh)
                s_CreateTexPixels = reinterpret_cast<CreateTexPixelsFn>(GetProcAddress(vh, "createTextureFromPixels"));
        }
        if (!s_CreateTexPixels)
        {
            cached = -1;
            return -1;
        }

        constexpr int W = 128;
        constexpr int H = 128;
        std::vector<uint32_t> pixels(W * H);

        auto unpack = [](uint32_t rgb, float& r, float& g, float& b) {
            r = static_cast<float>((rgb >> 16) & 0xFFu);
            g = static_cast<float>((rgb >> 8) & 0xFFu);
            b = static_cast<float>(rgb & 0xFFu);
        };
        float r0, g0, b0, r1, g1, b1, r2, g2, b2, rg, gg, bg;
        unpack(topRgb,  r0, g0, b0);
        unpack(midRgb,  r1, g1, b1);
        unpack(botRgb,  r2, g2, b2);
        unpack(glowRgb, rg, gg, bg);

        for (int py = 0; py < H; ++py)
        {
            float v = static_cast<float>(py) / static_cast<float>(H - 1);
            for (int px = 0; px < W; ++px)
            {
                float u = static_cast<float>(px) / static_cast<float>(W - 1);
                float t = std::clamp(0.68f * v + 0.32f * u, 0.0f, 1.0f);
                float r, g, b;
                if (t < 0.5f)
                {
                    float s = t * 2.0f;
                    r = r0 + (r1 - r0) * s;
                    g = g0 + (g1 - g0) * s;
                    b = b0 + (b1 - b0) * s;
                }
                else
                {
                    float s = (t - 0.5f) * 2.0f;
                    r = r1 + (r2 - r1) * s;
                    g = g1 + (g2 - g1) * s;
                    b = b1 + (b2 - b1) * s;
                }
                // Yumusak ust-sol cam pariltisi
                float dx = (u - 0.16f) * 1.15f;
                float dy = (v - 0.10f) * 1.35f;
                float dist = std::sqrt(dx * dx + dy * dy);
                float glow = std::max(0.0f, 1.0f - dist);
                glow = glow * glow * 0.18f;
                r = std::clamp(r + (rg - r) * glow, 0.0f, 255.0f);
                g = std::clamp(g + (gg - g) * glow, 0.0f, 255.0f);
                b = std::clamp(b + (bg - b) * glow, 0.0f, 255.0f);

                uint32_t R = static_cast<uint32_t>(r + 0.5f);
                uint32_t G = static_cast<uint32_t>(g + 0.5f);
                uint32_t B = static_cast<uint32_t>(b + 0.5f);
                // Premultiplied BGRA (0xAARRGGBB as uint32, A=0xFF)
                pixels[py * W + px] = (0xFFu << 24) | (R << 16) | (G << 8) | B;
            }
        }
        cached = s_CreateTexPixels(pixels.data(), W, H);
        return cached;
    }

    void DrawUiPanelBg(float x, float y, float w, float h, const UiPalette& P)
    {
        if (P.gradientId <= 0)
        {
            drawRect(x, y, w, h, P.winBg);
            return;
        }
        uint32_t glowRgb = (P.gradientId == 1) ? 0x22E5FFu : 0xFF5C8Au;
        int tex = EnsureUiGradientTexture(P.gradientId, P.gradTopRgb, P.gradMidRgb, P.gradBotRgb, glowRgb);
        if (tex >= 0)
        {
            float op = std::clamp(static_cast<float>(P.winAlpha) / 255.0f, 0.0f, 1.0f);
            drawImage(tex, x, y, w, h, op);
            return;
        }
        // Yedek (eski ViceHook): 48 kesintisiz yatay degrade seridi
        constexpr int kBands = 48;
        auto unpack = [](uint32_t rgb, float& r, float& g, float& b) {
            r = static_cast<float>((rgb >> 16) & 0xFFu);
            g = static_cast<float>((rgb >> 8) & 0xFFu);
            b = static_cast<float>(rgb & 0xFFu);
        };
        float r0, g0, b0, r1, g1, b1, r2, g2, b2;
        unpack(P.gradTopRgb, r0, g0, b0);
        unpack(P.gradMidRgb, r1, g1, b1);
        unpack(P.gradBotRgb, r2, g2, b2);
        for (int i = 0; i < kBands; ++i)
        {
            float y0 = y + h * (static_cast<float>(i) / static_cast<float>(kBands));
            float y1 = y + h * (static_cast<float>(i + 1) / static_cast<float>(kBands));
            float t = (static_cast<float>(i) + 0.5f) / static_cast<float>(kBands);
            float r, g, b;
            if (t < 0.5f)
            {
                float s = t * 2.0f;
                r = r0 + (r1 - r0) * s;
                g = g0 + (g1 - g0) * s;
                b = b0 + (b1 - b0) * s;
            }
            else
            {
                float s = (t - 0.5f) * 2.0f;
                r = r1 + (r2 - r1) * s;
                g = g1 + (g2 - g1) * s;
                b = b1 + (b2 - b1) * s;
            }
            uint32_t rgb = (static_cast<uint32_t>(r + 0.5f) << 16)
                         | (static_cast<uint32_t>(g + 0.5f) << 8)
                         | static_cast<uint32_t>(b + 0.5f);
            drawRect(x, y0, w, y1 - y0, RgbaWithAlpha(rgb, P.winAlpha));
        }
    }

    UiPalette ComputeUiPalette()
    {
        struct BaseTheme
        {
            uint32_t winRgb;
            uint32_t sideRgb;
            uint32_t cardRgb;
            uint32_t altRgb;
            uint32_t borderRgb;
            uint32_t accentRgb;
            uint32_t selRgb;
            uint32_t hoverRgb;
            uint32_t pillRgb;
            int      gradientId;
            uint32_t gradTopRgb;
            uint32_t gradMidRgb;
            uint32_t gradBotRgb;
        };
        static constexpr BaseTheme kThemes[9] = {
            // 0: Gece Laciverti
            { 0x0B1018u, 0x0D131Eu, 0x0A0F17u, 0x0F1724u, 0x223349u, 0x00E5A3u, 0x0C3A34u, 0x152234u, 0x142031u, 0, 0, 0, 0 },
            // 1: Saf Siyah
            { 0x050608u, 0x090A0Du, 0x06070Au, 0x0E1015u, 0x262B35u, 0x00E5A3u, 0x0B382Eu, 0x171B22u, 0x141820u, 0, 0, 0, 0 },
            // 2: Koyu Zumrut
            { 0x071412u, 0x091A17u, 0x06110Fu, 0x0B1F1Cu, 0x1D4039u, 0x2EE88Au, 0x0E4639u, 0x132E28u, 0x102823u, 0, 0, 0, 0 },
            // 3: Gece Moru
            { 0x110B1Cu, 0x160F24u, 0x0D0817u, 0x19122Au, 0x352554u, 0xC084FCu, 0x341E59u, 0x23173Cu, 0x1E1533u, 0, 0, 0, 0 },
            // 4: Bordo Komur
            { 0x180B10u, 0x1F0F16u, 0x13080Cu, 0x24121Au, 0x4A2231u, 0xFB7185u, 0x4E1B2Du, 0x311521u, 0x29131Cu, 0, 0, 0, 0 },
            // 5: Celik Grisi
            { 0x141922u, 0x191F2Au, 0x11151Du, 0x1D2432u, 0x364255u, 0x38BDF8u, 0x143A52u, 0x222B3Bu, 0x1E2635u, 0, 0, 0, 0 },
            // 6: Okyanus Mavisi
            { 0x081524u, 0x0B1C2Fu, 0x06111Eu, 0x0E2238u, 0x1F4266u, 0x38BDF8u, 0x0F3E61u, 0x142E4Bu, 0x112840u, 0, 0, 0, 0 },
            // 7: Okyanus Degrade (Turkuaz -> Safir -> Derin Okyanus)
            { 0x07345Au, 0x04182Au, 0x031324u, 0x0E5274u, 0x2994BDu, 0x22E5FFu, 0x0E617Du, 0x0B4463u, 0x06253Bu, 1, 0x0C5F7Au, 0x07345Au, 0x041226u },
            // 8: Visne Degrade (Visne Kirmizisi -> Kadife Bordo -> Koyu Visne)
            { 0x4A0B22u, 0x200510u, 0x19040Cu, 0x6E1535u, 0xB8325Bu, 0xFF5C8Au, 0x8C1940u, 0x61132Eu, 0x38091Au, 2, 0x781332u, 0x4A0B22u, 0x17040Cu },
        };
        const auto& t = kThemes[std::clamp(g_UiBgColorIndex, 0, 8)];
        int pct = CurrentUiBgOpacityPct();
        uint8_t aWin  = static_cast<uint8_t>(std::clamp((pct * 255) / 100, 64, 248));
        uint8_t aCard = static_cast<uint8_t>(std::clamp(((pct - 4) * 255) / 100, 56, 245));
        uint8_t aAlt  = static_cast<uint8_t>(std::clamp((pct * 180) / 100, 35, 190));
        uint8_t aSel  = static_cast<uint8_t>(std::clamp((pct * 235) / 100, 125, 240));
        uint8_t aHov  = static_cast<uint8_t>(std::clamp((pct * 205) / 100, 95, 215));
        uint8_t aPill = static_cast<uint8_t>(std::clamp((pct * 235) / 100, 145, 240));

        // Degrade temalarda ic kartlar yari saydam cam gibi cizilsin ki degrade butun menude gorunsun
        uint8_t aSideEff = (t.gradientId != 0) ? static_cast<uint8_t>(std::clamp((pct * 76) / 100, 22, 74)) : aCard;
        uint8_t aCardEff = (t.gradientId != 0) ? static_cast<uint8_t>(std::clamp((pct * 56) / 100, 16, 56)) : aCard;
        uint8_t aAltEff  = (t.gradientId != 0) ? static_cast<uint8_t>(std::clamp((pct * 52) / 100, 16, 52)) : aAlt;

        UiPalette p{};
        p.winBg      = RgbaWithAlpha(t.winRgb, aWin);
        p.sideBg     = RgbaWithAlpha(t.sideRgb, aSideEff);
        p.cardBg     = RgbaWithAlpha(t.cardRgb, aCardEff);
        p.rowAltBg   = RgbaWithAlpha(t.altRgb, aAltEff);
        p.borderCol  = RgbaWithAlpha(t.borderRgb, 0xEEu);
        p.accentCol  = RgbaWithAlpha(t.accentRgb, 0xFFu);
        p.selBg      = RgbaWithAlpha(t.selRgb, aSel);
        p.hoverBg    = RgbaWithAlpha(t.hoverRgb, aHov);
        p.pillBg     = RgbaWithAlpha(t.pillRgb, aPill);
        p.gradientId = t.gradientId;
        p.gradTopRgb = t.gradTopRgb;
        p.gradMidRgb = t.gradMidRgb;
        p.gradBotRgb = t.gradBotRgb;
        p.winAlpha   = aWin;

        struct TextTheme { uint32_t pri, sec, mut; };
        static constexpr TextTheme kTextThemes[5] = {
            { 0xFFFFFFFFu, 0xD6E1F0FFu, 0xCBD8E8FFu }, // 0: Beyaz
            { 0xFFE838FFu, 0xF2D45CFFu, 0xDEC46EFFu }, // 1: Sari
            { 0xFF9422FFu, 0xF5A452FFu, 0xE0A062FFu }, // 2: Turuncu
            { 0x34FF7AFFu, 0x5CE08EFFu, 0x76CC96FFu }, // 3: Yesil
            { 0x4CC9FFFFu, 0x6BBDF5FFu, 0x86BCE2FFu }  // 4: Mavi
        };
        const auto& tt = kTextThemes[std::clamp(g_UiTextColorIndex, 0, 4)];
        p.textPrimary   = tt.pri;
        p.textSecondary = tt.sec;
        p.textMuted     = tt.mut;
        return p;
    }

    void ActivateSettingsMenuItem(int index, int dir)
    {
        switch (index)
        {
        case 0: {
            static const char* const kStyleToasts[4] = {
                "[SadoMOD] ARAYÜZ: KLASİK (ESKİ TASARIM)",
                "[SadoMOD] ARAYÜZ: MODERN (SOL YAN MENÜ)",
                "[SadoMOD] ARAYÜZ: ÜST SEKMELİ (YATAY)",
                "[SadoMOD] ARAYÜZ: KOMPAKT (KENAR)"
            };
            g_UiThemeMode = (g_UiThemeMode + dir + 4) % 4;
            g_ModernSidebarFocus = false;
            g_ModernMouseInit = false;
            if (g_UiThemeMode >= 1)
            {
                g_ModernCatIndex = 11;
                g_SubMenu = SUB_SETTINGS_MENU;
            }
            ShowToast(kStyleToasts[g_UiThemeMode], ComputeUiPalette().accentCol, 2.8);
            SaveSettings();
            break;
        }
        case 1: {
            static const char* const kPosToasts[3] = {
                "[SadoMOD] MENÜ KONUMU: SOL KENAR",
                "[SadoMOD] MENÜ KONUMU: ORTA",
                "[SadoMOD] MENÜ KONUMU: SAĞ KENAR"
            };
            g_UiMenuPosIndex = (g_UiMenuPosIndex + dir + 3) % 3;
            ShowToast(kPosToasts[g_UiMenuPosIndex], ComputeUiPalette().accentCol, 2.2);
            SaveSettings();
            break;
        }
        case 2:
            g_UiScaleIndex = (g_UiScaleIndex + dir + 4) % 4;
            SaveSettings();
            break;
        case 3:
            g_UiBgColorIndex = (g_UiBgColorIndex + dir + 9) % 9;
            SaveSettings();
            break;
        case 4:
            g_UiBgOpacityIndex = std::clamp(g_UiBgOpacityIndex + dir, 0, 7);
            SaveSettings();
            break;
        case 5:
            g_UiTextColorIndex = (g_UiTextColorIndex + dir + 5) % 5;
            SaveSettings();
            break;
        case 6:
            g_UiFontIndex = (g_UiFontIndex + dir + 4) % 4;
            SaveSettings();
            break;
        case 7:
            g_UiCursorSizeIndex = (g_UiCursorSizeIndex + dir + 5) % 5;
            SaveSettings();
            break;
        case 8:
            g_UiCursorColorIndex = (g_UiCursorColorIndex + dir + 7) % 7;
            SaveSettings();
            break;
        case 9:
            if (g_UiSoundsEnabled)
                PlayMenuSfx(sado_sfx::SFX_OFF, true);
            g_UiSoundsEnabled = !g_UiSoundsEnabled;
            SaveSettings();
            break;
        case 10:
            g_UiWheelSoundsEnabled = !g_UiWheelSoundsEnabled;
            SaveSettings();
            break;
        case 11:
            g_UiSoundVolIndex = std::clamp(g_UiSoundVolIndex + dir, 0, 4);
            SaveSettings();
            break;
        case 12:
            g_MenuToggleKeyIndex = (g_MenuToggleKeyIndex + 1) % 2;
            SaveSettings();
            ShowToast(g_MenuToggleKeyIndex == 1
                ? "[SadoMOD] MENÜ AÇMA KISAYOLU: F1"
                : "[SadoMOD] MENÜ AÇMA KISAYOLU: F5", 0xFBBF24FFu, 2.8);
            break;
        default:
            break;
        }
    }

    uint32_t GetCustomCursorColorRGBA()
    {
        static constexpr uint32_t kCursorColors[7] = {
            0xFFFFFFFFu, // 0: Beyaz
            0xFFE600FFu, // 1: Parlak Sari
            0x00FF55FFu, // 2: Parlak Yesil
            0x00F0FFFFu, // 3: Turkuaz
            0xFF2233FFu, // 4: Parlak Kirmizi
            0xFF33CCFFu, // 5: Neon Pembe
            0xFF8800FFu  // 6: Parlak Turuncu
        };
        return kCursorColors[std::clamp(g_UiCursorColorIndex, 0, 6)];
    }

    void GetSettingsMenuItemDisplay(int index, const char** outLabel, char* outVal, size_t valCap, uint32_t* outCol, const char** outDesc)
    {
        switch (index)
        {
        case 0: {
            static const char* const kStyles[4] = {
                "‹ Klasik (Eski) ›",
                "‹ Modern (Yan Menü) ›",
                "‹ Üst Sekmeli (Yatay) ›",
                "‹ Kompakt (Kenar) ›"
            };
            *outLabel = "Arayüz Tasarımı";
            *outDesc = "4 görünüm stili arasında anında geç: Klasik, Modern Yan Menü, Üst Sekmeli Yatay veya Kompakt (Kenar).";
            std::snprintf(outVal, valCap, "%s", kStyles[std::clamp(g_UiThemeMode, 0, 3)]);
            *outCol = ComputeUiPalette().accentCol;
            break;
        }
        case 1: {
            static const char* const kPosNames[3] = {
                "‹ Sol Kenar ›",
                "‹ Orta ›",
                "‹ Sağ Kenar ›"
            };
            *outLabel = "Menü Konumu";
            *outDesc = "Menüyü ekranın Sol kenarına, Ortasına veya Sağ kenarına alır (üst çubuktaki 3 hızlı butonla da anında değişir).";
            std::snprintf(outVal, valCap, "%s", kPosNames[std::clamp(g_UiMenuPosIndex, 0, 2)]);
            *outCol = ComputeUiPalette().accentCol;
            break;
        }
        case 2: {
            static const char* const v[] = { "‹ Kompakt ›", "‹ Orta ›", "‹ Büyük ›", "‹ Çok Büyük ›" };
            *outLabel = "Menü Boyutu";
            *outDesc = "Menü penceresinin ve yazıların ekran boyutunu ayarlar.";
            std::snprintf(outVal, valCap, "%s", v[std::clamp(g_UiScaleIndex, 0, 3)]);
            *outCol = 0x38BDF8FFu;
            break;
        }
        case 3: {
            static const char* const kColors[9] = {
                "‹ Gece Laciverti ›",
                "‹ Saf Siyah ›",
                "‹ Koyu Zümrüt ›",
                "‹ Gece Moru ›",
                "‹ Bordo Kömür ›",
                "‹ Çelik Grisi ›",
                "‹ Okyanus Mavisi ›",
                "‹ Okyanus Degrade ›",
                "‹ Vişne Degrade ›"
            };
            *outLabel = "Arka Plan Rengi";
            *outDesc = "Tüm arayüz stillerinin arka plan rengini, degrade temasını ve vurgu tonunu değiştirir.";
            std::snprintf(outVal, valCap, "%s", kColors[std::clamp(g_UiBgColorIndex, 0, 8)]);
            *outCol = ComputeUiPalette().accentCol;
            break;
        }
        case 4:
            *outLabel = "Arka Plan Opaklığı";
            *outDesc = "Menü arka planının saydamlık/opaklık düzeyini ayarlar (%30 saydam – %96 koyu).";
            std::snprintf(outVal, valCap, "‹ %%%d ›", static_cast<int>(CurrentUiBgOpacityPct()));
            *outCol = 0x38BDF8FFu;
            break;
        case 5: {
            static const char* const kTxtNames[5] = {
                "‹ Beyaz ›", "‹ Sarı ›", "‹ Turuncu ›", "‹ Yeşil ›", "‹ Mavi ›"
            };
            *outLabel = "Yazı Rengi";
            *outDesc = "Menüdeki tüm başlık, sekme, seçenek ve açıklama yazılarının rengini değiştirir.";
            std::snprintf(outVal, valCap, "%s", kTxtNames[std::clamp(g_UiTextColorIndex, 0, 4)]);
            *outCol = ComputeUiPalette().textPrimary;
            break;
        }
        case 6: {
            static const char* const kFontNames[4] = {
                "‹ Segoe UI (Standart) ›",
                "‹ Bahnschrift (Modern) ›",
                "‹ Segoe UI Kalın ›",
                "‹ Verdana Kalın ›"
            };
            *outLabel = "Yazı Fontu";
            *outDesc = "Menü yazı tipini değiştirir: 2 modern standart font + az görenler için 2 ekstra kalın okunaklı font.";
            std::snprintf(outVal, valCap, "%s", kFontNames[std::clamp(g_UiFontIndex, 0, 3)]);
            *outCol = (g_UiFontIndex >= 2) ? 0x2EE88AFFu : 0x38BDF8FFu;
            break;
        }
        case 7: {
            static const char* const kCurSizes[5] = {
                "‹ Normal ›", "‹ Orta ›", "‹ Büyük ›", "‹ Çok Büyük ›", "‹ Dev ›"
            };
            *outLabel = "Fare İmleci Boyutu";
            *outDesc = "SadoMOD menüsü açıkken görünen 250 Hz akıcı yüksek kontrastlı fare imlecinin boyutunu ayarlar.";
            std::snprintf(outVal, valCap, "%s", kCurSizes[std::clamp(g_UiCursorSizeIndex, 0, 4)]);
            *outCol = GetCustomCursorColorRGBA();
            break;
        }
        case 8: {
            static const char* const kCurCols[7] = {
                "‹ Beyaz ›", "‹ Parlak Sarı ›", "‹ Parlak Yeşil ›",
                "‹ Turkuaz ›", "‹ Kırmızı ›", "‹ Neon Pembe ›", "‹ Turuncu ›"
            };
            *outLabel = "Fare İmleci Rengi";
            *outDesc = "SadoMOD menüsü açıkken görünen fare imlecinin rengini değiştirir.";
            std::snprintf(outVal, valCap, "%s", kCurCols[std::clamp(g_UiCursorColorIndex, 0, 6)]);
            *outCol = GetCustomCursorColorRGBA();
            break;
        }
        case 9:
            *outLabel = "Ses Efektleri";
            *outDesc = "Menüdeki sekme geçişi, aç/kapat ve değer artırma/azaltma ses efektlerini açar veya kapatır.";
            std::snprintf(outVal, valCap, "%s", g_UiSoundsEnabled ? "● AÇIK" : "○ KAPALI");
            *outCol = g_UiSoundsEnabled ? 0x2EE88AFFu : 0x94A3B8FFu;
            break;
        case 10:
            *outLabel = "Tekerlek Sesleri";
            *outDesc = "Menü seçeneklerinde fare tekerleği ile yukarı/aşağı gezerken özel tekerlek seslerini çalar.";
            std::snprintf(outVal, valCap, "%s", g_UiWheelSoundsEnabled ? "● AÇIK" : "○ KAPALI");
            *outCol = g_UiWheelSoundsEnabled ? 0x2EE88AFFu : 0x94A3B8FFu;
            break;
        case 11: {
            static const char* const kVolLabels[5] = {
                "‹ Kapalı ›", "‹ %25 ›", "‹ %50 ›", "‹ %75 ›", "‹ %100 ›"
            };
            *outLabel = "Menü Ses Seviyesi";
            *outDesc = "Menü ses efektlerinin yüksekliğini ayarlar (%25 – %100).";
            std::snprintf(outVal, valCap, "%s", kVolLabels[std::clamp(g_UiSoundVolIndex, 0, 4)]);
            *outCol = (g_UiSoundsEnabled && g_UiSoundVolIndex > 0) ? 0x2EE88AFFu : 0x94A3B8FFu;
            break;
        }
        case 12:
            *outLabel = "Menü Açma Tuşu";
            *outDesc = "SadoMOD menüsünü açıp kapatmak için kullanılacak kısayol tuşunu seçin (F5 veya F1).";
            std::snprintf(outVal, valCap, "‹ %s ›", CurrentMenuToggleKeyName());
            *outCol = 0xFBBF24FFu;
            break;
        default:
            *outLabel = "";
            *outDesc = "";
            outVal[0] = '\0';
            *outCol = 0xFFFFFFFFu;
            break;
        }
    }

    // ---- Modern 3-Stilli Arayuz Yardimcilari (1=Yan Menu, 2=Ust Sekmeli, 3=Sag Kenar) ----
    constexpr int kModernCatCount = 12;
    struct ModernCatInfo
    {
        const char* shortLabel; // Kisa sekme basligi
        const char* fullTitle;  // Icerik paneli ust basligi
        SubMenuId subMenu;
    };

    constexpr ModernCatInfo kModernCats[kModernCatCount] = {
        { "Oyuncu",   "OYUNCU & KORUMA",                 SUB_PLAYER_COMBAT      },
        { "Silahlar", "SİLAHLAR (106 SİLAH)",            SUB_WEAPONS_MENU       },
        { "Vücut",    "LUCIA & VÜCUT GELİŞTİRME",        SUB_BODY_SHAPE         },
        { "Kıyafet",  "KIYAFET (TAKIM, DEKOLTE, BİKİNİ, CROP & ÇIPLAK)", SUB_SUITS_MENU },
        { "Stil",     "STİL (SAÇ, RENK, SAKAL & AKSESUAR)", SUB_STYLE_MENU      },
        { "Görünüm",  "GÖRÜNÜM (DÜŞMAN & NİŞANGAH)",     SUB_VISUAL_ASSIST      },
        { "Uçuş",     "UÇMA MODU (F2)",                  SUB_FLY_MODE           },
        { "Araçlar",  "ARAÇ ÇAĞIR (290+ ARAÇ)",          SUB_VEHICLE_SPAWNER    },
        { "Harita",   "HARİTA, IŞINLANMA & SERBEST UÇUŞ",SUB_TELEPORT_PLACES    },
        { "Hava",     "HAVA DURUMU & ATMOSFER",          SUB_WEATHER_CONDITIONS },
        { "Görevler", "GÖREVLER (145 GÖREV)",            SUB_STORY_MISSIONS     },
        { "Ayarlar",  "AYARLAR (STİL, RENK & BOYUT)",    SUB_SETTINGS_MENU      },
    };

    struct RectF { float x, y, w, h; };

    struct ModernUiLayout
    {
        bool horizontalTabs;
        bool rightDrawer;
        float winX, winY, winW, winH;
        float headerH, pad, gap;
        float closeX, closeY, closeW, closeH;
        RectF posBtns[3]; // 0=Sol, 1=Orta, 2=Sag hizli konum butonlari
        float statusY, statusH;
        float tabBarX, tabBarY, tabBarW, tabBarH;
        RectF tabRects[kModernCatCount];
        float contentX, contentY, contentW, contentH, subBarH;
        float listY, listH, rowH;
        int visSlots;
        float titleSz, tabSz, rowSz, smallSz;
    };

    inline float ResolveMenuWinX(float winW, int posIdx)
    {
        int p = std::clamp(posIdx, 0, 2);
        if (p == 0) return 0.016f;
        if (p == 2) return 1.0f - winW - 0.016f;
        return 0.50f - winW * 0.5f;
    }

    inline void FillHeaderPosButtons(ModernUiLayout& L)
    {
        float bw = L.closeW * 0.86f;
        float bgap = 0.003f;
        float rightEdge = L.closeX - 0.007f;
        L.posBtns[2] = { rightEdge - bw, L.closeY, bw, L.closeH };
        L.posBtns[1] = { L.posBtns[2].x - bgap - bw, L.closeY, bw, L.closeH };
        L.posBtns[0] = { L.posBtns[1].x - bgap - bw, L.closeY, bw, L.closeH };
    }

    ModernUiLayout ComputeModernLayout()
    {
        int sc = std::clamp(g_UiScaleIndex, 0, 3);
        int mode = std::clamp(g_UiThemeMode, 1, 3);
        ModernUiLayout L{};
        L.horizontalTabs = (mode == 2);
        L.rightDrawer    = (mode == 3);

        if (mode == 2)
        {
            // STIL 2: UST SEKMELI (YATAY) GENIS DASHBOARD
            static constexpr float kW[4] = { 0.780f, 0.835f, 0.885f, 0.930f };
            static constexpr float kH[4] = { 0.730f, 0.780f, 0.830f, 0.875f };
            static constexpr float kHdr[4] = { 0.060f, 0.066f, 0.072f, 0.078f };
            static constexpr float kTBar[4]= { 0.052f, 0.056f, 0.062f, 0.068f };
            static constexpr float kSt[4]  = { 0.056f, 0.062f, 0.068f, 0.074f };
            static constexpr float kSub[4] = { 0.036f, 0.040f, 0.044f, 0.048f };
            static constexpr float kRow[4] = { 0.046f, 0.050f, 0.055f, 0.060f };
            static constexpr float kTi[4]  = { 0.0290f, 0.0330f, 0.0365f, 0.0405f };
            static constexpr float kTb[4]  = { 0.0175f, 0.0195f, 0.0215f, 0.0235f };
            static constexpr float kRw[4]  = { 0.0220f, 0.0245f, 0.0275f, 0.0305f };
            static constexpr float kSm[4]  = { 0.0175f, 0.0195f, 0.0218f, 0.0240f };

            L.winW = kW[sc]; L.winH = kH[sc];
            L.winX = ResolveMenuWinX(L.winW, g_UiMenuPosIndex);
            L.winY = 0.50f - L.winH * 0.5f;
            L.headerH = kHdr[sc]; L.pad = 0.013f; L.gap = 0.010f;
            L.statusH = kSt[sc];
            L.statusY = L.winY + L.winH - L.pad - L.statusH;

            L.closeW = 0.032f; L.closeH = L.headerH * 0.58f;
            L.closeX = L.winX + L.winW - L.pad - L.closeW;
            L.closeY = L.winY + (L.headerH - L.closeH) * 0.5f;
            FillHeaderPosButtons(L);

            L.tabBarX = L.winX + L.pad;
            L.tabBarY = L.winY + L.headerH + 0.008f;
            L.tabBarW = L.winW - L.pad * 2.0f;
            L.tabBarH = kTBar[sc];
            float cellW = (L.tabBarW - 0.012f) / static_cast<float>(kModernCatCount);
            for (int i = 0; i < kModernCatCount; ++i)
            {
                L.tabRects[i] = {
                    L.tabBarX + 0.006f + i * cellW + 0.002f,
                    L.tabBarY + 0.005f,
                    cellW - 0.004f,
                    L.tabBarH - 0.010f
                };
            }

            L.contentX = L.winX + L.pad;
            L.contentY = L.tabBarY + L.tabBarH + L.gap;
            L.contentW = L.winW - L.pad * 2.0f;
            L.contentH = std::max(0.18f, L.statusY - L.gap - L.contentY);
            L.subBarH  = kSub[sc];
            L.listY    = L.contentY + L.subBarH + 0.006f;
            L.listH    = std::max(0.10f, (L.contentY + L.contentH - 0.008f) - L.listY);
            L.rowH     = kRow[sc];
            L.visSlots = std::max(5, static_cast<int>(L.listH / L.rowH));
            L.titleSz = kTi[sc]; L.tabSz = kTb[sc]; L.rowSz = kRw[sc]; L.smallSz = kSm[sc];
            return L;
        }

        if (mode == 3)
        {
            // STIL 3: SAG KENAR (KOMPAKT) — Oyun ortasi tamamen acik kalir!
            static constexpr float kW[4]   = { 0.430f, 0.470f, 0.515f, 0.560f };
            static constexpr float kH[4]   = { 0.820f, 0.860f, 0.895f, 0.925f };
            static constexpr float kHdr[4] = { 0.056f, 0.062f, 0.068f, 0.074f };
            static constexpr float kSt[4]  = { 0.058f, 0.064f, 0.070f, 0.076f };
            static constexpr float kSub[4] = { 0.036f, 0.040f, 0.044f, 0.048f };
            static constexpr float kRow[4] = { 0.044f, 0.048f, 0.053f, 0.058f };
            static constexpr float kTi[4]  = { 0.0265f, 0.0300f, 0.0335f, 0.0370f };
            static constexpr float kTb[4]  = { 0.0185f, 0.0205f, 0.0230f, 0.0255f };
            static constexpr float kRw[4]  = { 0.0198f, 0.0222f, 0.0250f, 0.0278f };
            static constexpr float kSm[4]  = { 0.0160f, 0.0180f, 0.0200f, 0.0220f };

            L.winW = kW[sc]; L.winH = kH[sc];
            L.winX = ResolveMenuWinX(L.winW, g_UiMenuPosIndex);
            L.winY = 0.50f - L.winH * 0.5f;
            L.headerH = kHdr[sc]; L.pad = 0.011f; L.gap = 0.009f;
            L.statusH = kSt[sc];
            L.statusY = L.winY + L.winH - L.pad - L.statusH;

            L.closeW = 0.028f; L.closeH = L.headerH * 0.58f;
            L.closeX = L.winX + L.winW - L.pad - L.closeW;
            L.closeY = L.winY + (L.headerH - L.closeH) * 0.5f;
            FillHeaderPosButtons(L);

            L.tabBarX = L.winX + L.pad;
            L.tabBarY = L.winY + L.headerH + L.pad * 0.85f;
            L.tabBarW = L.winW * 0.255f;
            L.tabBarH = std::max(0.20f, L.statusY - L.gap - L.tabBarY);
            float th = (L.tabBarH - 0.012f) / static_cast<float>(kModernCatCount);
            for (int i = 0; i < kModernCatCount; ++i)
            {
                L.tabRects[i] = {
                    L.tabBarX + 0.005f,
                    L.tabBarY + 0.006f + i * th,
                    L.tabBarW - 0.010f,
                    th - 0.003f
                };
            }

            L.contentX = L.tabBarX + L.tabBarW + L.gap;
            L.contentY = L.tabBarY;
            L.contentW = (L.winX + L.winW - L.pad) - L.contentX;
            L.contentH = L.tabBarH;
            L.subBarH  = kSub[sc];
            L.listY    = L.contentY + L.subBarH + 0.006f;
            L.listH    = std::max(0.10f, (L.contentY + L.contentH - 0.008f) - L.listY);
            L.rowH     = kRow[sc];
            L.visSlots = std::max(6, static_cast<int>(L.listH / L.rowH));
            L.titleSz = kTi[sc]; L.tabSz = kTb[sc]; L.rowSz = kRw[sc]; L.smallSz = kSm[sc];
            return L;
        }

        // STIL 1: MODERN (SOL YAN MENU) — Varsayilan SadoVI tarzi
        static constexpr float kWinW[4]     = { 0.720f, 0.780f, 0.840f, 0.900f };
        static constexpr float kWinH[4]     = { 0.720f, 0.770f, 0.820f, 0.865f };
        static constexpr float kHeaderH[4]  = { 0.064f, 0.070f, 0.076f, 0.082f };
        static constexpr float kStatusH[4]  = { 0.058f, 0.064f, 0.070f, 0.076f };
        static constexpr float kSubBarH[4]  = { 0.038f, 0.042f, 0.046f, 0.050f };
        static constexpr float kRowH[4]     = { 0.046f, 0.050f, 0.055f, 0.060f };
        static constexpr float kTitleSz[4]  = { 0.0300f, 0.0340f, 0.0380f, 0.0420f };
        static constexpr float kTabSz[4]    = { 0.0215f, 0.0240f, 0.0265f, 0.0290f };
        static constexpr float kRowSz[4]    = { 0.0220f, 0.0245f, 0.0275f, 0.0305f };
        static constexpr float kSmallSz[4]  = { 0.0175f, 0.0195f, 0.0218f, 0.0240f };

        L.winW = kWinW[sc]; L.winH = kWinH[sc];
        L.winX = ResolveMenuWinX(L.winW, g_UiMenuPosIndex);
        L.winY = 0.50f - L.winH * 0.5f;
        L.headerH = kHeaderH[sc]; L.pad = 0.014f; L.gap = 0.012f;
        L.statusH = kStatusH[sc];
        L.statusY = L.winY + L.winH - L.pad - L.statusH;

        L.closeW = 0.032f; L.closeH = L.headerH * 0.58f;
        L.closeX = L.winX + L.winW - L.pad - L.closeW;
        L.closeY = L.winY + (L.headerH - L.closeH) * 0.5f;
        FillHeaderPosButtons(L);

        L.tabBarX = L.winX + L.pad;
        L.tabBarY = L.winY + L.headerH + L.pad * 0.95f;
        L.tabBarW = L.winW * 0.205f;
        L.tabBarH = std::max(0.20f, L.statusY - L.gap - L.tabBarY);
        float th = (L.tabBarH - 0.016f) / static_cast<float>(kModernCatCount);
        for (int i = 0; i < kModernCatCount; ++i)
        {
            L.tabRects[i] = {
                L.tabBarX + 0.008f,
                L.tabBarY + 0.008f + i * th,
                L.tabBarW - 0.016f,
                th - 0.004f
            };
        }

        L.contentX = L.tabBarX + L.tabBarW + L.gap;
        L.contentY = L.tabBarY;
        L.contentW = (L.winX + L.winW - L.pad) - L.contentX;
        L.contentH = L.tabBarH;
        L.subBarH  = kSubBarH[sc];
        L.listY    = L.contentY + L.subBarH + 0.006f;
        L.listH    = std::max(0.10f, (L.contentY + L.contentH - 0.008f) - L.listY);
        L.rowH     = kRowH[sc];
        L.visSlots = std::max(5, static_cast<int>(L.listH / L.rowH));
        L.titleSz = kTitleSz[sc]; L.tabSz = kTabSz[sc]; L.rowSz = kRowSz[sc]; L.smallSz = kSmallSz[sc];
        return L;
    }

    int GetActiveMenuVisibleRows()
    {
        if (g_UiThemeMode >= 1)
            return ComputeModernLayout().visSlots;
        return (std::clamp(g_UiScaleIndex, 0, 3) >= 2) ? 9 : kVisibleRows;
    }

    int FindModernCatForSubMenu(SubMenuId sub)
    {
        for (int i = 0; i < kModernCatCount; ++i)
            if (kModernCats[i].subMenu == sub)
                return i;
        return 0;
    }

    void SwitchToModernCategory(int catIdx, const Ped& me)
    {
        g_ModernCatIndex = (catIdx % kModernCatCount + kModernCatCount) % kModernCatCount;
        SubMenuId sub = kModernCats[g_ModernCatIndex].subMenu;
        g_SubMenu = sub;
        if (sub == SUB_VEHICLE_SPAWNER) RebuildVehicleSearchList();
        else if (sub == SUB_TELEPORT_PLACES) RebuildLocationSearchList();
        else if (sub == SUB_STORY_MISSIONS) RebuildMissionSearchList();
        else if (sub == SUB_WEAPONS_MENU)
        {
            if (!g_WepSearch.empty() && g_WepSearchIndices.empty())
                g_WepSearch.clear();
            RebuildWeaponSearchList();
        }
        else if (sub == SUB_SUITS_MENU) RebuildSuitList(me);
        else if (sub == SUB_STYLE_MENU) RebuildStyleList(me);
    }

    void GetActiveSubMenuStats(int& outTotal, int*& outIdxPtr, int*& outScrollPtr)
    {
        switch (g_SubMenu)
        {
        case SUB_VEHICLE_SPAWNER:
            outTotal = std::max(4, 3 + static_cast<int>(g_VehSearchIndices.size()));
            outIdxPtr = &g_VehMenuIndex; outScrollPtr = &g_VehMenuScroll; return;
        case SUB_TELEPORT_PLACES:
            outTotal = std::max(kLocHeaderRows + 1, kLocHeaderRows + static_cast<int>(g_LocSearchIndices.size()));
            outIdxPtr = &g_LocMenuIndex; outScrollPtr = &g_LocMenuScroll; return;
        case SUB_WEATHER_CONDITIONS:
            outTotal = kWeatherMenuItemCount;
            outIdxPtr = &g_WeatherMenuIndex; outScrollPtr = &g_WeatherMenuScroll; return;
        case SUB_PLAYER_COMBAT:
            outTotal = kPlayerMenuItemCount;
            outIdxPtr = &g_PlayerMenuIndex; outScrollPtr = &g_PlayerMenuScroll; return;
        case SUB_VISUAL_ASSIST:
            outTotal = kVisualMenuItemCount;
            outIdxPtr = &g_VisualMenuIndex; outScrollPtr = &g_VisualMenuScroll; return;
        case SUB_FLY_MODE:
            outTotal = kFlyMenuItemCount;
            outIdxPtr = &g_FlyMenuIndex; outScrollPtr = &g_FlyMenuScroll; return;
        case SUB_STORY_MISSIONS:
            outTotal = std::max(kMissionHeaderRows + 1, kMissionHeaderRows + static_cast<int>(g_MissionSearchIndices.size()));
            outIdxPtr = &g_MissionMenuIndex; outScrollPtr = &g_MissionMenuScroll; return;
        case SUB_WEAPONS_MENU:
            outTotal = kWeaponHeaderRows + static_cast<int>(g_WepSearchIndices.size());
            outIdxPtr = &g_WepMenuIndex; outScrollPtr = &g_WepMenuScroll; return;
        case SUB_BODY_SHAPE:
            outTotal = kBodyShapeMenuItemCount;
            outIdxPtr = &g_BodyMenuIndex; outScrollPtr = &g_BodyMenuScroll; return;
        case SUB_SUITS_MENU:
            outTotal = std::max(kSuitHeaderRows + 1, kSuitHeaderRows + static_cast<int>(g_SuitVisibleIndices.size()));
            outIdxPtr = &g_SuitMenuIndex; outScrollPtr = &g_SuitMenuScroll; return;
        case SUB_STYLE_MENU:
            outTotal = std::max(kStyleHeaderRows + 1, kStyleHeaderRows + static_cast<int>(g_StyleVisibleIndices.size()));
            outIdxPtr = &g_StyleMenuIndex; outScrollPtr = &g_StyleMenuScroll; return;
        case SUB_SETTINGS_MENU:
            outTotal = kSettingsMenuItemCount;
            outIdxPtr = &g_SettingsMenuIndex; outScrollPtr = &g_SettingsMenuScroll; return;
        default:
            outTotal = kMenuItemCount;
            outIdxPtr = &g_MenuIndex; outScrollPtr = &g_MenuScrollOffset; return;
        }
    }

    void GetSubMenuItemDisplay(SubMenuId sub, int idx, const char** label, char* val, size_t valCap, uint32_t* valCol, const char** desc)
    {
        switch (sub)
        {
        case SUB_VEHICLE_SPAWNER:    GetVehicleMenuItemDisplay(idx, label, val, valCap, valCol, desc); break;
        case SUB_TELEPORT_PLACES:    GetLocationMenuItemDisplay(idx, label, val, valCap, valCol, desc); break;
        case SUB_WEATHER_CONDITIONS: GetWeatherMenuItemDisplay(idx, label, val, valCap, valCol, desc); break;
        case SUB_PLAYER_COMBAT:      GetPlayerMenuItemDisplay(idx, label, val, valCap, valCol, desc); break;
        case SUB_VISUAL_ASSIST:      GetVisualMenuItemDisplay(idx, label, val, valCap, valCol, desc); break;
        case SUB_FLY_MODE:           GetFlyMenuItemDisplay(idx, label, val, valCap, valCol, desc); break;
        case SUB_STORY_MISSIONS:     GetMissionMenuItemDisplay(idx, label, val, valCap, valCol, desc); break;
        case SUB_WEAPONS_MENU:       GetWeaponMenuItemDisplay(idx, PLAYER::PLAYER_PED_ID(), label, val, valCap, valCol, desc); break;
        case SUB_BODY_SHAPE:         GetBodyShapeMenuItemDisplay(idx, label, val, valCap, valCol, desc); break;
        case SUB_SUITS_MENU:         GetSuitMenuItemDisplay(idx, label, val, valCap, valCol, desc); break;
        case SUB_STYLE_MENU:         GetStyleMenuItemDisplay(idx, label, val, valCap, valCol, desc); break;
        case SUB_SETTINGS_MENU:      GetSettingsMenuItemDisplay(idx, label, val, valCap, valCol, desc); break;
        default:                     GetMenuItemDisplay(idx, label, val, valCap, valCol, desc); break;
        }
    }

    void DrawOutlineBox(float x, float y, float w, float h, float tPx, uint32_t col)
    {
        float tx = PxX(tPx);
        float ty = PxY(tPx);
        drawRect(x, y, w, ty, col);
        drawRect(x, y + h - ty, w, ty, col);
        drawRect(x, y, tx, h, col);
        drawRect(x + w - tx, y, tx, h, col);
    }

    bool IsModernCatHasActiveFeature(int catIdx)
    {
        switch (catIdx)
        {
        case 0: return g_GodModeEnabled || g_VehicleGodRepairEnabled || g_NeverWantedEnabled ||
                       g_FirstPersonEnabled || g_SuperJumpIndex > 0 || g_CombatMovesEnabled || !g_Bodyguards.empty();
        case 1: return g_InfiniteAmmoEnabled;
        case 2: return g_BodyShapeEnabled || (g_MandyBodyShapeEnabled && g_MandyEngine.IsCompanionAlive()) || g_BodyTargetMandy;
        case 4: return g_ActiveHairColorHash != 0 || g_MandyActiveHairColorHash != 0 || g_StyleTargetMandy;
        case 5: return g_EspEnabled;
        case 6: return g_FlyModeEnabled || g_SadoNoclip.Enabled();
        case 8: return g_AutoWaypointEnabled;
        case 9: return g_DaylightLockEnabled || g_WeatherLocked;
        default: return false;
        }
    }

    void DrawCustomCursor(float mx, float my)
    {
        if (!g_MenuOpen)
            return;
        static constexpr float kSizesPx[5] = { 22.0f, 30.0f, 40.0f, 52.0f, 66.0f };
        float px = kSizesPx[std::clamp(g_UiCursorSizeIndex, 0, 4)];
        float sx = PxX(px);
        float sy = PxY(px);
        float borderPx = std::max(2.4f, px * 0.085f);
        float bx = PxX(borderPx);
        float by = PxY(borderPx);

        // Yuksek kontrastli koyu dis cerceve (hem acik hem koyu arka planda net okunur)
        float outPts[14] = {
            mx - bx,                  my - by * 1.15f,
            mx - bx,                  my + sy * 1.06f + by,
            mx + sx * 0.30f,          my + sy * 0.78f + by * 0.4f,
            mx + sx * 0.51f - bx * 0.2f, my + sy * 1.18f + by * 0.7f,
            mx + sx * 0.70f + bx * 0.5f, my + sy * 1.08f + by * 0.4f,
            mx + sx * 0.49f + bx * 0.4f, my + sy * 0.69f,
            mx + sx * 0.85f + bx,     my + sy * 0.66f + by * 0.1f
        };
        // Secilen parlak renkte ic ok
        float inPts[14] = {
            mx,                       my,
            mx,                       my + sy * 0.96f,
            mx + sx * 0.28f,          my + sy * 0.72f,
            mx + sx * 0.49f,          my + sy * 1.10f,
            mx + sx * 0.61f,          my + sy * 1.03f,
            mx + sx * 0.42f,          my + sy * 0.66f,
            mx + sx * 0.74f,          my + sy * 0.62f
        };
        drawPoly(outPts, 7, 0x05080EF5u);
        drawPoly(inPts, 7, GetCustomCursorColorRGBA());
    }

    void DrawModernSidebarMenu()
    {
        if (g_SubMenu == SUB_NONE)
            g_SubMenu = kModernCats[std::clamp(g_ModernCatIndex, 0, kModernCatCount - 1)].subMenu;
        else
            g_ModernCatIndex = FindModernCatForSubMenu(g_SubMenu);

        ModernUiLayout L = ComputeModernLayout();
        UiPalette P = ComputeUiPalette();

        VhMouse ms{};
        ms.size = sizeof(VhMouse);
        bool hasMouse = (getMouseState(&ms) != FALSE && ms.inside != FALSE);

        // Dis golge + modern koyu cam pencere cercevesi (renk, degrade & opaklik ayarli)
        drawRect(L.winX + PxX(6.0f), L.winY + PxY(6.0f), L.winW, L.winH, 0x00000066u);
        DrawUiPanelBg(L.winX, L.winY, L.winW, L.winH, P);
        DrawOutlineBox(L.winX, L.winY, L.winW, L.winH, 1.5f, P.borderCol);

        // Ust baslik cubugu
        DrawTextShadow("SadoMOD v2", L.winX + L.pad, L.winY + (L.headerH - L.titleSz) * 0.45f, L.titleSz, P.accentCol, 0);

        // Arama destekleyen kategorilerde ust orta arama kutusu (Sag Kenar disinda)
        const std::string* activeSearch = nullptr;
        if (g_SubMenu == SUB_VEHICLE_SPAWNER) activeSearch = &g_VehSearch;
        else if (g_SubMenu == SUB_TELEPORT_PLACES) activeSearch = &g_LocSearch;
        else if (g_SubMenu == SUB_STORY_MISSIONS) activeSearch = &g_MissionSearch;
        else if (g_SubMenu == SUB_WEAPONS_MENU) activeSearch = &g_WepSearch;
        if (activeSearch && !L.rightDrawer)
        {
            float sbX = L.winX + L.winW * 0.22f;
            float sbW = L.winW * 0.26f;
            float sbH = L.headerH * 0.56f;
            float sbY = L.winY + (L.headerH - sbH) * 0.5f;
            drawRect(sbX, sbY, sbW, sbH, P.pillBg);
            DrawOutlineBox(sbX, sbY, sbW, sbH, 1.0f, activeSearch->empty() ? P.borderCol : P.accentCol);
            char srchBuf[64] = {};
            if (activeSearch->empty())
                std::snprintf(srchBuf, sizeof(srchBuf), "Ara (A-Z yazın)...");
            else
                std::snprintf(srchBuf, sizeof(srchBuf), "%s_", activeSearch->c_str());
            DrawTextShadow(srchBuf, sbX + 0.010f, sbY + (sbH - L.smallSz) * 0.44f, L.smallSz,
                activeSearch->empty() ? 0x8CA0B8FFu : 0xFBBF24FFu, 0);
        }

        // Sag ust kisayollar + Sol/Orta/Sag hizli konum butonlari + kapatma 'X' butonu
        bool hoverClose = hasMouse && ms.x >= L.closeX && ms.x <= (L.closeX + L.closeW) &&
                                      ms.y >= L.closeY && ms.y <= (L.closeY + L.closeH);
        int hoverPosBtn = -1;
        for (int pi = 0; pi < 3; ++pi)
        {
            const RectF& pr = L.posBtns[pi];
            bool hPos = hasMouse && ms.x >= pr.x && ms.x <= (pr.x + pr.w) && ms.y >= pr.y && ms.y <= (pr.y + pr.h);
            bool aPos = (std::clamp(g_UiMenuPosIndex, 0, 2) == pi);
            if (hPos) hoverPosBtn = pi;
            drawRect(pr.x, pr.y, pr.w, pr.h, aPos ? P.selBg : (hPos ? P.hoverBg : P.pillBg));
            DrawOutlineBox(pr.x, pr.y, pr.w, pr.h, aPos ? 1.4f : 1.0f, aPos ? P.accentCol : (hPos ? P.textPrimary : P.borderCol));
            // Mini pencere hizalama ikonu (Sol / Orta / Sag)
            float ix = pr.x + pr.w * 0.17f;
            float iy = pr.y + pr.h * 0.24f;
            float iw = pr.w * 0.66f;
            float ih = pr.h * 0.52f;
            DrawOutlineBox(ix, iy, iw, ih, 1.0f, aPos ? P.textPrimary : P.textMuted);
            float barW = iw * 0.42f;
            float barX = (pi == 0) ? (ix + PxX(1.2f))
                       : (pi == 2) ? (ix + iw - barW - PxX(1.2f))
                                   : (ix + (iw - barW) * 0.5f);
            drawRect(barX, iy + PxY(1.2f), barW, std::max(PxY(2.0f), ih - PxY(2.4f)),
                aPos ? P.accentCol : (hPos ? P.textPrimary : P.textMuted));
        }

        char hdrHint[96] = {};
        if (L.rightDrawer)
            std::snprintf(hdrHint, sizeof(hdrHint), "Tab: Sekme | Esc: Kapat");
        else
            std::snprintf(hdrHint, sizeof(hdrHint), "%s: Menü  |  Tab: Sekme  |  Esc: Kapat", CurrentMenuToggleKeyName());
        float hintRightX = L.posBtns[0].x - 0.010f;
        float hintLeftLimit = activeSearch && !L.rightDrawer
            ? (L.winX + L.winW * 0.49f)
            : (L.winX + L.pad + MeasureUiTextWidth("SadoMOD v2", L.titleSz) + 0.014f);
        float availHintW = hintRightX - hintLeftLimit;
        if (MeasureUiTextWidth(hdrHint, L.smallSz) > availHintW)
            std::snprintf(hdrHint, sizeof(hdrHint), "Tab | Esc");
        if (MeasureUiTextWidth(hdrHint, L.smallSz) <= availHintW)
            DrawTextShadow(hdrHint, hintRightX, L.winY + (L.headerH - L.smallSz) * 0.48f, L.smallSz, P.textMuted, 2);

        drawRect(L.closeX, L.closeY, L.closeW, L.closeH, hoverClose ? 0x991B1BE8u : P.pillBg);
        DrawOutlineBox(L.closeX, L.closeY, L.closeW, L.closeH, 1.0f, hoverClose ? 0xEF4444FFu : P.borderCol);
        DrawTextShadow("X", L.closeX + L.closeW * 0.5f, L.closeY + (L.closeH - L.smallSz) * 0.42f, L.smallSz, P.textPrimary, 1);

        // Parlak vurgu ayirici cizgi
        drawRect(L.winX + L.pad, L.winY + L.headerH - PxY(2.0f), L.winW - L.pad * 2.0f, PxY(2.2f), P.accentCol);

        // ---- KATEGORI CUBUGU (SOL YAN MENU veya UST YATAY SEKMELER) ----
        drawRect(L.tabBarX, L.tabBarY, L.tabBarW, L.tabBarH, P.sideBg);
        DrawOutlineBox(L.tabBarX, L.tabBarY, L.tabBarW, L.tabBarH, g_ModernSidebarFocus ? 1.8f : 1.0f,
            g_ModernSidebarFocus ? P.accentCol : P.borderCol);

        for (int i = 0; i < kModernCatCount; ++i)
        {
            const RectF& r = L.tabRects[i];
            bool isActive = (i == g_ModernCatIndex);
            bool isHover = hasMouse && ms.x >= r.x && ms.x <= (r.x + r.w) && ms.y >= r.y && ms.y <= (r.y + r.h);

            if (isActive)
            {
                drawRect(r.x, r.y, r.w, r.h, P.selBg);
                if (L.horizontalTabs)
                    drawRect(r.x + PxX(3.0f), r.y + r.h - PxY(3.0f), r.w - PxX(6.0f), PxY(3.0f), P.accentCol);
                else
                    drawRect(r.x, r.y + PxY(2.0f), PxX(4.0f), r.h - PxY(4.0f), P.accentCol);
            }
            else if (isHover)
            {
                drawRect(r.x, r.y, r.w, r.h, P.hoverBg);
            }

            if (L.horizontalTabs)
            {
                DrawTextShadow(kModernCats[i].shortLabel, r.x + r.w * 0.5f, r.y + (r.h - L.tabSz) * 0.42f, L.tabSz,
                    isActive ? P.textPrimary : (isHover ? P.textSecondary : P.textMuted), 1);
                if (IsModernCatHasActiveFeature(i))
                    drawRect(r.x + r.w * 0.5f - PxX(2.5f), r.y + PxY(2.0f), PxX(5.0f), PxY(4.0f), P.accentCol);
            }
            else
            {
                DrawTextShadow(kModernCats[i].shortLabel, r.x + (L.rightDrawer ? 0.010f : 0.014f), r.y + (r.h - L.tabSz) * 0.44f, L.tabSz,
                    isActive ? P.textPrimary : (isHover ? P.textSecondary : P.textMuted), 0);
                if (IsModernCatHasActiveFeature(i))
                    drawRect(r.x + r.w - 0.010f, r.y + r.h * 0.5f - PxY(2.5f), PxX(5.0f), PxY(5.0f), P.accentCol);
            }
        }

        // ---- ICERIK KARTI ----
        drawRect(L.contentX, L.contentY, L.contentW, L.contentH, P.cardBg);
        DrawOutlineBox(L.contentX, L.contentY, L.contentW, L.contentH, g_ModernSidebarFocus ? 1.0f : 1.5f,
            g_ModernSidebarFocus ? P.borderCol : P.accentCol);

        int totalItems = 0;
        int* idxPtr = nullptr;
        int* scrollPtr = nullptr;
        GetActiveSubMenuStats(totalItems, idxPtr, scrollPtr);
        int curIndex = idxPtr ? *idxPtr : 0;
        int curScroll = scrollPtr ? *scrollPtr : 0;
        if (curIndex >= totalItems) curIndex = std::max(0, totalItems - 1);
        int maxScroll = std::max(0, totalItems - L.visSlots);
        if (curScroll > maxScroll) curScroll = maxScroll;
        if (curScroll < 0) curScroll = 0;

        // Icerik ust baslik seridi
        float subPadX = 0.012f;
        drawRect(L.contentX + subPadX, L.contentY + L.subBarH * 0.22f, PxX(3.5f), L.subBarH * 0.56f, P.accentCol);
        DrawTextShadow(kModernCats[g_ModernCatIndex].fullTitle,
            L.contentX + subPadX + 0.009f, L.contentY + (L.subBarH - L.smallSz) * 0.46f, L.smallSz, P.accentCol, 0);
        char cntBuf[32] = {};
        std::snprintf(cntBuf, sizeof(cntBuf), "%d / %d", curIndex + 1, totalItems);
        DrawTextShadow(cntBuf, L.contentX + L.contentW - 0.014f, L.contentY + (L.subBarH - L.smallSz) * 0.46f, L.smallSz, 0x8BA0B8FFu, 2);
        drawRect(L.contentX + subPadX, L.contentY + L.subBarH, L.contentW - subPadX * 2.0f, PxY(1.0f), P.borderCol);

        // Satir listesi
        int visSlots = std::min(L.visSlots, totalItems);
        float sbReserve = (totalItems > L.visSlots) ? 0.015f : 0.008f;
        float rowX = L.contentX + 0.009f;
        float rowW = L.contentW - 0.009f - sbReserve;
        const char* activeDesc = "";

        for (int slot = 0; slot < visSlots; ++slot)
        {
            int idx = curScroll + slot;
            if (idx >= totalItems) break;

            float ry = L.listY + slot * L.rowH;
            float rh = L.rowH - 0.004f;
            bool selected = (!g_ModernSidebarFocus && idx == curIndex);
            bool hoverRow = hasMouse && ms.x >= rowX && ms.x <= (rowX + rowW) && ms.y >= ry && ms.y <= (ry + rh);

            if (selected)
            {
                drawRect(rowX, ry, rowW, rh, P.selBg);
                drawRect(rowX, ry + PxY(2.0f), PxX(3.5f), rh - PxY(4.0f), P.accentCol);
            }
            else if (hoverRow)
            {
                drawRect(rowX, ry, rowW, rh, P.hoverBg);
            }
            else if (slot % 2 == 1)
            {
                drawRect(rowX, ry, rowW, rh, P.rowAltBg);
            }

            const char* label = "";
            const char* desc = "";
            char value[80] = {};
            uint32_t valCol = 0xFFFFFFFFu;
            GetSubMenuItemDisplay(g_SubMenu, idx, &label, value, sizeof(value), &valCol, &desc);
            if (idx == curIndex)
                activeDesc = desc;

            float textY = ry + (rh - L.rowSz) * 0.44f;
            DrawTextShadow(label, rowX + 0.012f, textY, L.rowSz, selected ? P.textPrimary : P.textSecondary, 0);

            if (value[0] != '\0')
            {
                float vw = MeasureUiTextWidth(value, L.smallSz);
                float pillW = std::clamp(vw + 0.020f, 0.062f, rowW * 0.46f);
                float pillH = rh * 0.70f;
                float pillX = rowX + rowW - 0.008f - pillW;
                float pillY = ry + (rh - pillH) * 0.5f;
                bool isOn = (std::strstr(value, "● AÇIK") != nullptr);
                bool isOff = (std::strstr(value, "○ KAPALI") != nullptr);
                uint32_t pillBg = isOn ? 0x0B3D2EEEu : (isOff ? P.sideBg : P.pillBg);
                uint32_t pillBd = isOn ? 0x00E59999u : (selected ? P.accentCol : P.borderCol);
                drawRect(pillX, pillY, pillW, pillH, pillBg);
                DrawOutlineBox(pillX, pillY, pillW, pillH, 1.0f, pillBd);
                DrawTextShadow(value, pillX + pillW * 0.5f, pillY + (pillH - L.smallSz) * 0.42f, L.smallSz, valCol, 1);
            }
        }

        // Sag kaydirma cubugu
        if (totalItems > L.visSlots)
        {
            float sbX = L.contentX + L.contentW - 0.009f;
            float sbW = PxX(5.0f);
            float sbY = L.listY + PxY(2.0f);
            float sbH = L.listH - PxY(4.0f);
            drawRect(sbX, sbY, sbW, sbH, P.rowAltBg);
            float thumbFrac = static_cast<float>(L.visSlots) / static_cast<float>(totalItems);
            float thumbH = std::max(PxY(22.0f), sbH * thumbFrac);
            float scrollFrac = (maxScroll > 0) ? (static_cast<float>(curScroll) / static_cast<float>(maxScroll)) : 0.0f;
            float thumbY = sbY + (sbH - thumbH) * scrollFrac;
            drawRect(sbX, thumbY, sbW, thumbH, P.accentCol);
        }

        // ---- ALT ACIKLAMA / DURUM KARTI ----
        drawRect(L.winX + L.pad, L.statusY, L.winW - L.pad * 2.0f, L.statusH, P.cardBg);
        DrawOutlineBox(L.winX + L.pad, L.statusY, L.winW - L.pad * 2.0f, L.statusH, 1.0f, P.borderCol);
        static const char* const kPosHoverHints[3] = {
            "Tek tıkla menüyü ekranın SOL kenarına al.",
            "Tek tıkla menüyü ekranın ORTASINA al.",
            "Tek tıkla menüyü ekranın SAĞ kenarına al."
        };
        const char* statusLine = (hoverPosBtn >= 0)
            ? kPosHoverHints[hoverPosBtn]
            : (g_ModernSidebarFocus
                ? (L.horizontalTabs
                    ? "Sekme çubuğu seçili: ←→ ile sekme seçin, ↓ / Enter ile içeriğe geçin."
                    : "Kategori seçili: ↑↓ ile kategori seçin, → / Enter ile sağ panele geçin.")
                : ((activeDesc && activeDesc[0] != '\0') ? activeDesc : "↑↓ Seç  •  Enter / ←→ Değiştir  •  Tab: Sekme Değiştir  •  Fare destekli."));
        DrawTextShadow(statusLine, L.winX + L.pad + 0.012f, L.statusY + (L.statusH - L.smallSz) * 0.46f, L.smallSz, P.textMuted, 0);

        if (hasMouse && !g_SmoothCursor.IsVisibleOnScreen())
            DrawCustomCursor(ms.x, ms.y);
    }

    void GetVehicleMenuItemDisplay(int index, const char** outLabel, char* outVal, size_t valCap, uint32_t* outCol, const char** outDesc)
    {
        if (index == 0)
        {
            *outLabel = "Kategori";
            *outDesc = "Sol / Sağ ok ile araç kategorisini değiştir.";
            std::snprintf(outVal, valCap, "‹ %s ›", VehicleCatLabel(g_VehCatIndex));
            *outCol = 0x38BDF8FFu;
            return;
        }
        if (index == 1)
        {
            *outLabel = "Ara";
            *outDesc = "Harf yazarak araç ara (Delete: Temizle, Backspace: Sil / Geri).";
            if (g_VehSearch.empty())
            {
                std::snprintf(outVal, valCap, "(Yazarak Ara...)");
                *outCol = 0x94A3B8FFu;
            }
            else
            {
                std::snprintf(outVal, valCap, "[%s]", g_VehSearch.c_str());
                *outCol = 0xFBBF24FFu;
            }
            return;
        }
        if (index == 2)
        {
            *outLabel = "İçine Bin";
            *outDesc = "Araç çağrıldığında karakteri doğrudan sürücü koltuğuna oturtur.";
            std::snprintf(outVal, valCap, "%s", g_SpawnWarpIn ? "● AÇIK" : "○ KAPALI");
            *outCol = g_SpawnWarpIn ? 0x2EE88AFFu : 0x94A3B8FFu;
            return;
        }

        int listIdx = index - 3;
        if (listIdx >= 0 && listIdx < static_cast<int>(g_VehSearchIndices.size()))
        {
            int vehIdx = g_VehSearchIndices[listIdx];
            const auto& def = kGta6Vehicles[vehIdx];
            *outLabel = def.name;
            *outDesc = "Enter veya Sağ ok ile bu aracı hemen çağır.";
            std::snprintf(outVal, valCap, "⏎ ÇAĞIR");
            *outCol = 0x00E599FFu;
            return;
        }

        *outLabel = "Eşleşen Araç Yok";
        *outDesc = "Farklı bir kategori seç veya Delete ile aramayı temizle.";
        outVal[0] = '\0';
        *outCol = 0x94A3B8FFu;
    }

    void DrawToastBanner(double now)
    {
        if (now >= g_ToastUntil || g_ToastText[0] == '\0')
            return;
        constexpr float textSize = 0.0220f;
        float tw = MeasureUiTextWidth(g_ToastText, textSize);
        float w = std::clamp(tw + 0.052f, 0.24f, 0.68f);
        constexpr float h = 0.044f;
        float x = 0.50f - w * 0.5f;
        bool flyHudShown = (!g_MenuOpen && (g_FlyModeEnabled || g_SadoNoclip.Enabled()));
        float y = flyHudShown ? 0.825f : 0.825f;

        drawRect(x + PxX(2.0f), y + PxY(2.0f), w, h, 0x00000066u);
        drawRect(x, y, w, h, 0x0B0F17F0u);
        drawRect(x, y, PxX(4.0f), h, g_ToastAccent);
        drawRect(x, y + h - PxY(1.5f), w, PxY(1.5f), 0x253346E8u);
        DrawTextShadow(g_ToastText, 0.50f, y + (h - textSize) * 0.44f, textSize, 0xFFFFFFFFu, 1);
    }

    void DrawFlyModeHud()
    {
        if (g_MenuOpen || (!g_FlyModeEnabled && !g_SadoNoclip.Enabled()))
            return;
        char hud[256] = {};
        if (g_SadoNoclip.Enabled())
        {
            std::snprintf(hud, sizeof(hud),
                "SERBEST UÇUŞ [%.1fx • Saydamlık %%%d]   |   WASD: Hareket   •   Space/Ctrl: Yukarı/Aşağı   •   Shift: 4x   •   F2: Kapat",
                g_SadoNoclip.SpeedFactor(), g_SadoNoclip.Transparency());
        }
        else
        {
            static const char* const kSpeedLabels[] = { "Yavaş", "Normal", "Hızlı", "Çok Hızlı" };
            std::snprintf(hud, sizeof(hud),
                "UÇMA MODU [%s • %s]   |   SPACE/E: Yukarı   •   CTRL/Q/C: Aşağı   •   Tekerlek: Hız   •   SHIFT: Boost   •   F2: Kapat",
                kSpeedLabels[std::clamp(g_FlySpeedIndex, 0, 3)],
                (g_FlyCamMode == 1) ? "Serbest %10" : "Doğal");
        }
        constexpr float textSize = 0.0195f;
        float tw = MeasureUiTextWidth(hud, textSize);
        float w = std::clamp(tw + 0.046f, 0.50f, 0.94f);
        constexpr float h = 0.042f;
        float x = 0.50f - w * 0.5f;
        constexpr float y = 0.934f;

        drawRect(x + PxX(2.0f), y + PxY(2.0f), w, h, 0x00000066u);
        drawRect(x, y, w, h, 0x0B0F17E6u);
        drawRect(x, y, w, PxY(2.0f), 0x00E599FFu);
        DrawTextShadow(hud, 0.50f, y + (h - textSize) * 0.46f, textSize, 0xE6EEF8FFu, 1);
    }

    void DrawAccessibleMenu()
    {
        if (!g_MenuOpen)
            return;
        if (g_UiThemeMode >= 1)
        {
            DrawModernSidebarMenu();
            return;
        }

        static constexpr float kPanelW[4]     = { 0.380f, 0.440f, 0.500f, 0.560f };
        static constexpr float kHeaderH[4]    = { 0.062f, 0.070f, 0.078f, 0.086f };
        static constexpr float kSubH[4]       = { 0.030f, 0.034f, 0.038f, 0.042f };
        static constexpr float kRowH[4]       = { 0.043f, 0.049f, 0.055f, 0.061f };
        static constexpr float kDescH[4]      = { 0.044f, 0.049f, 0.054f, 0.059f };
        static constexpr float kFooterH[4]    = { 0.035f, 0.039f, 0.044f, 0.048f };
        static constexpr float kTitleSz[4]    = { 0.0310f, 0.0355f, 0.0405f, 0.0455f };
        static constexpr float kRowSz[4]      = { 0.0235f, 0.0270f, 0.0305f, 0.0345f };
        static constexpr float kSmallSz[4]    = { 0.0180f, 0.0205f, 0.0235f, 0.0265f };

        int sc = std::clamp(g_UiScaleIndex, 0, 3);
        int maxVis = (sc >= 2) ? 9 : kVisibleRows;

        bool isVeh = (g_SubMenu == SUB_VEHICLE_SPAWNER);
        bool isLoc = (g_SubMenu == SUB_TELEPORT_PLACES);
        bool isWeather = (g_SubMenu == SUB_WEATHER_CONDITIONS);
        bool isPlayer = (g_SubMenu == SUB_PLAYER_COMBAT);
        bool isVisual = (g_SubMenu == SUB_VISUAL_ASSIST);
        bool isFly = (g_SubMenu == SUB_FLY_MODE);
        bool isMission = (g_SubMenu == SUB_STORY_MISSIONS);
        bool isWeapon = (g_SubMenu == SUB_WEAPONS_MENU);
        bool isBody = (g_SubMenu == SUB_BODY_SHAPE);
        bool isSuits = (g_SubMenu == SUB_SUITS_MENU);
        bool isStyle = (g_SubMenu == SUB_STYLE_MENU);
        bool isSettings = (g_SubMenu == SUB_SETTINGS_MENU);

        int totalItems = isVeh ? std::max(4, 3 + static_cast<int>(g_VehSearchIndices.size()))
                       : isLoc ? std::max(kLocHeaderRows + 1, kLocHeaderRows + static_cast<int>(g_LocSearchIndices.size()))
                       : isWeather ? kWeatherMenuItemCount
                       : isPlayer ? kPlayerMenuItemCount
                       : isVisual ? kVisualMenuItemCount
                       : isFly ? kFlyMenuItemCount
                       : isMission ? std::max(kMissionHeaderRows + 1, kMissionHeaderRows + static_cast<int>(g_MissionSearchIndices.size()))
                       : isWeapon ? (kWeaponHeaderRows + static_cast<int>(g_WepSearchIndices.size()))
                       : isBody ? kBodyShapeMenuItemCount
                       : isSuits ? std::max(kSuitHeaderRows + 1, kSuitHeaderRows + static_cast<int>(g_SuitVisibleIndices.size()))
                       : isStyle ? std::max(kStyleHeaderRows + 1, kStyleHeaderRows + static_cast<int>(g_StyleVisibleIndices.size()))
                       : isSettings ? kSettingsMenuItemCount
                                : kMenuItemCount;
        int curIndex = isVeh ? g_VehMenuIndex
                     : isLoc ? g_LocMenuIndex
                     : isWeather ? g_WeatherMenuIndex
                     : isPlayer ? g_PlayerMenuIndex
                     : isVisual ? g_VisualMenuIndex
                     : isFly ? g_FlyMenuIndex
                     : isMission ? g_MissionMenuIndex
                     : isWeapon ? g_WepMenuIndex
                     : isBody ? g_BodyMenuIndex
                     : isSuits ? g_SuitMenuIndex
                     : isStyle ? g_StyleMenuIndex
                     : isSettings ? g_SettingsMenuIndex
                              : g_MenuIndex;
        int curScroll = isVeh ? g_VehMenuScroll
                      : isLoc ? g_LocMenuScroll
                      : isWeather ? g_WeatherMenuScroll
                      : isPlayer ? g_PlayerMenuScroll
                      : isVisual ? g_VisualMenuScroll
                      : isFly ? g_FlyMenuScroll
                      : isMission ? g_MissionMenuScroll
                      : isWeapon ? g_WepMenuScroll
                      : isBody ? g_BodyMenuScroll
                      : isSuits ? g_SuitMenuScroll
                      : isStyle ? g_StyleMenuScroll
                      : isSettings ? g_SettingsMenuScroll
                               : g_MenuScrollOffset;

        float panelW  = kPanelW[sc];
        float headerH = kHeaderH[sc];
        float subH    = kSubH[sc];
        float rowH    = kRowH[sc];
        float descH   = kDescH[sc];
        float footerH = kFooterH[sc];
        float titleSz = kTitleSz[sc];
        float rowSz   = kRowSz[sc];
        float smallSz = kSmallSz[sc];

        int visSlots = std::min(maxVis, totalItems);
        float rowsTotalH = rowH * visSlots;
        float totalH = headerH + subH + rowsTotalH + descH + footerH;
        float xLeft = ResolveMenuWinX(panelW, g_UiMenuPosIndex);
        float xRight = xLeft + panelW;
        float headerY = std::max(0.05f, (1.0f - totalH) * 0.46f);

        UiPalette P = ComputeUiPalette();
        drawRect(xLeft + PxX(4.0f), headerY + PxY(4.0f), panelW, totalH, 0x00000066u);
        drawRect(xLeft - PxX(1.5f), headerY - PxY(1.5f), panelW + PxX(3.0f), totalH + PxY(3.0f), P.borderCol);
        DrawUiPanelBg(xLeft, headerY, panelW, totalH, P);

        drawRect(xLeft, headerY, panelW, headerH, P.sideBg);
        drawRect(xLeft, headerY + headerH - PxY(2.5f), panelW, PxY(2.5f), P.accentCol);
        DrawTextShadow("SADOMOD v2", xLeft + 0.014f, headerY + (headerH - titleSz) * 0.44f, titleSz, P.textPrimary, 0);
        char verBadge[32] = {};
        std::snprintf(verBadge, sizeof(verBadge), "v2.5 • %s", CurrentMenuToggleKeyName());
        DrawTextShadow(verBadge, xRight - 0.014f, headerY + (headerH - smallSz) * 0.48f, smallSz, P.accentCol, 2);

        float subY = headerY + headerH;
        drawRect(xLeft, subY, panelW, subH, P.cardBg);
        const char* subTitle = isVeh ? "ARAÇ ÇAĞIR"
                             : isLoc ? "IŞINLANMA"
                             : isWeather ? "HAVA DURUMU"
                             : isPlayer ? "OYUNCU & KORUMA"
                             : isVisual ? "GÖRÜNÜM (DÜŞMAN & NİŞANGAH)"
                             : isFly ? "UÇMA MODU"
                             : isMission ? "GÖREVLER (HİKAYE & SEÇİCİ)"
                             : isWeapon ? "SİLAHLAR (106 SİLAH + SİLAH BIRAK)"
                             : isBody ? "LUCIA & VÜCUT GELİŞTİRME"
                             : isSuits ? "KIYAFET & TAKIM ELBİSELER"
                             : isStyle ? "STİL (SAÇ, RENK, SAKAL & AKSESUAR)"
                             : isSettings ? "AYARLAR (STİL, RENK & BOYUT)"
                                      : "ANA MENÜ";
        DrawTextShadow(subTitle, xLeft + 0.014f, subY + (subH - smallSz) * 0.45f, smallSz, P.accentCol, 0);
        char counter[32] = {};
        std::snprintf(counter, sizeof(counter), "%d / %d", curIndex + 1, totalItems);
        DrawTextShadow(counter, xRight - 0.014f, subY + (subH - smallSz) * 0.45f, smallSz, 0x8CA8C8FFu, 2);

        float y = subY + subH;
        const char* activeDesc = "";
        for (int slot = 0; slot < visSlots; ++slot)
        {
            int idx = curScroll + slot;
            if (idx >= totalItems)
                break;

            bool selected = (idx == curIndex);
            uint32_t rowBg = selected ? P.selBg : ((slot % 2 == 0) ? P.cardBg : P.rowAltBg);
            drawRect(xLeft, y, panelW, rowH, rowBg);
            if (selected)
                drawRect(xLeft, y, PxX(4.0f), rowH, P.accentCol);

            const char* label = "";
            const char* desc = "";
            char value[80] = {};
            uint32_t valCol = 0xFFFFFFFFu;
            if (isVeh)
                GetVehicleMenuItemDisplay(idx, &label, value, sizeof(value), &valCol, &desc);
            else if (isLoc)
                GetLocationMenuItemDisplay(idx, &label, value, sizeof(value), &valCol, &desc);
            else if (isWeather)
                GetWeatherMenuItemDisplay(idx, &label, value, sizeof(value), &valCol, &desc);
            else if (isPlayer)
                GetPlayerMenuItemDisplay(idx, &label, value, sizeof(value), &valCol, &desc);
            else if (isVisual)
                GetVisualMenuItemDisplay(idx, &label, value, sizeof(value), &valCol, &desc);
            else if (isFly)
                GetFlyMenuItemDisplay(idx, &label, value, sizeof(value), &valCol, &desc);
            else if (isMission)
                GetMissionMenuItemDisplay(idx, &label, value, sizeof(value), &valCol, &desc);
            else if (isWeapon)
                GetWeaponMenuItemDisplay(idx, PLAYER::PLAYER_PED_ID(), &label, value, sizeof(value), &valCol, &desc);
            else if (isBody)
                GetBodyShapeMenuItemDisplay(idx, &label, value, sizeof(value), &valCol, &desc);
            else if (isSuits)
                GetSuitMenuItemDisplay(idx, &label, value, sizeof(value), &valCol, &desc);
            else if (isStyle)
                GetStyleMenuItemDisplay(idx, &label, value, sizeof(value), &valCol, &desc);
            else if (isSettings)
                GetSettingsMenuItemDisplay(idx, &label, value, sizeof(value), &valCol, &desc);
            else
                GetMenuItemDisplay(idx, &label, value, sizeof(value), &valCol, &desc);
            if (selected)
                activeDesc = desc;

            float textY = y + (rowH - rowSz) * 0.45f;
            float rightPad = 0.016f;
            DrawTextShadow(label, xLeft + 0.014f, textY, rowSz, selected ? P.textPrimary : P.textSecondary, 0);
            DrawTextShadow(value, xRight - rightPad, textY, rowSz, valCol, 2);

            drawRect(xLeft, y + rowH - PxY(1.0f), panelW, PxY(1.0f), 0x1E293B99u);
            y += rowH;
        }

        if (totalItems > visSlots)
        {
            float sbX = xRight - PxX(5.0f);
            float sbY = subY + subH + PxY(2.0f);
            float sbH = rowsTotalH - PxY(4.0f);
            drawRect(sbX, sbY, PxX(3.0f), sbH, 0x1E293B90u);
            float thumbFrac = static_cast<float>(visSlots) / static_cast<float>(totalItems);
            float thumbH = std::max(PxY(14.0f), sbH * thumbFrac);
            float maxScroll = static_cast<float>(totalItems - visSlots);
            float scrollFrac = (maxScroll > 0.0f) ? (static_cast<float>(curScroll) / maxScroll) : 0.0f;
            float thumbY = sbY + (sbH - thumbH) * scrollFrac;
            drawRect(sbX, thumbY, PxX(3.0f), thumbH, 0x00E599CCu);
        }

        drawRect(xLeft, y, panelW, descH, P.cardBg);
        drawRect(xLeft, y, panelW, PxY(1.0f), P.borderCol);
        if (activeDesc && activeDesc[0] != '\0')
            DrawTextShadow(activeDesc, xLeft + 0.014f, y + (descH - smallSz) * 0.45f, smallSz, P.textMuted, 0);
        y += descH;

        drawRect(xLeft, y, panelW, footerH, P.sideBg);
        drawRect(xLeft, y, panelW, PxY(1.0f), P.borderCol);
        char footerBuf[160] = {};
        const char* mk = CurrentMenuToggleKeyName();
        if (isVeh) std::snprintf(footerBuf, sizeof(footerBuf), "↑↓ Seç  •  Enter Çağır  •  A-Z Ara  •  Backspace Geri  •  %s Kapat", mk);
        else if (isLoc) std::snprintf(footerBuf, sizeof(footerBuf), "↑↓ Seç  •  Enter Işınlan  •  A-Z Ara  •  Backspace Geri  •  %s Kapat", mk);
        else if (isMission) std::snprintf(footerBuf, sizeof(footerBuf), "↑↓ Seç  •  Enter Uygula  •  A-Z Ara  •  Backspace Geri  •  %s Kapat", mk);
        else if (isWeapon) std::snprintf(footerBuf, sizeof(footerBuf), "↑↓ Seç  •  Enter Al/Kuşan/Bırak  •  A-Z Ara  •  Backspace Geri  •  %s Kapat", mk);
        else if (isSuits) std::snprintf(footerBuf, sizeof(footerBuf), "↑↓ Seç  •  ←→ Kategori/Karakter  •  Enter Giy  •  Backspace Geri  •  %s Kapat", mk);
        else if (isStyle) std::snprintf(footerBuf, sizeof(footerBuf), "↑↓ Seç  •  ←→ Kategori/Karakter  •  Enter Uygula  •  Backspace Geri  •  %s Kapat", mk);
        else if (g_SubMenu != SUB_NONE) std::snprintf(footerBuf, sizeof(footerBuf), "↑↓ Seç  •  ←→ / Enter Değiştir  •  Backspace / ESC Geri  •  %s Kapat", mk);
        else std::snprintf(footerBuf, sizeof(footerBuf), "↑↓ Seç  •  Enter / → Aç  •  ESC / %s Kapat", mk);
        DrawTextShadow(footerBuf, xLeft + panelW * 0.5f, y + (footerH - smallSz) * 0.45f, smallSz, P.textMuted, 1);

        if (!g_SmoothCursor.IsVisibleOnScreen())
        {
            VhMouse msClassic{};
            msClassic.size = sizeof(VhMouse);
            if (getMouseState(&msClassic) != FALSE && msClassic.inside != FALSE)
                DrawCustomCursor(msClassic.x, msClassic.y);
        }
    }

    void ClampMenuScroll(int& idx, int& scroll, int count)
    {
        int maxVis = GetActiveMenuVisibleRows();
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

    void HandleVehicleSubMenuInputs(double now)
    {
        // Canli arama: A-Z ve 0-9 tuslari ile filtrele
        for (int vk = 'A'; vk <= 'Z'; ++vk)
        {
            if (ConsumeKeyJustPressed(vk))
            {
                if (g_VehSearch.size() < 20)
                {
                    g_VehSearch.push_back(static_cast<char>(vk + 32));
                    RebuildVehicleSearchList();
                    g_VehMenuIndex = (g_VehSearchIndices.empty()) ? 1 : 3;
                    g_VehMenuScroll = 0;
                    ClampMenuScroll(g_VehMenuIndex, g_VehMenuScroll, std::max(4, 3 + static_cast<int>(g_VehSearchIndices.size())));
                }
            }
        }
        for (int vk = '0'; vk <= '9'; ++vk)
        {
            if (ConsumeKeyJustPressed(vk))
            {
                if (g_VehSearch.size() < 20)
                {
                    g_VehSearch.push_back(static_cast<char>(vk));
                    RebuildVehicleSearchList();
                    g_VehMenuIndex = (g_VehSearchIndices.empty()) ? 1 : 3;
                    g_VehMenuScroll = 0;
                    ClampMenuScroll(g_VehMenuIndex, g_VehMenuScroll, std::max(4, 3 + static_cast<int>(g_VehSearchIndices.size())));
                }
            }
        }
        if (ConsumeKeyJustPressed(VK_SPACE) && !g_VehSearch.empty())
        {
            if (g_VehSearch.size() < 20)
            {
                g_VehSearch.push_back(' ');
                RebuildVehicleSearchList();
                g_VehMenuIndex = (g_VehSearchIndices.empty()) ? 1 : 3;
                g_VehMenuScroll = 0;
            }
        }
        if (ConsumeKeyJustPressed(VK_DELETE))
        {
            if (!g_VehSearch.empty())
            {
                g_VehSearch.clear();
                RebuildVehicleSearchList();
                PlayMenuSfx(sado_sfx::SFX_OFF);
            }
        }

        if (ConsumeKeyJustPressed(VK_ESCAPE) || ConsumeKeyJustPressed(VK_NUMPAD0) || ConsumeKeyJustPressed(VK_GAMEPAD_B))
        {
            PlayMenuSfx(sado_sfx::SFX_OFF);
            g_SubMenu = SUB_NONE;
            return;
        }
        if (ConsumeKeyJustPressed(VK_BACK))
        {
            if (!g_VehSearch.empty())
            {
                g_VehSearch.pop_back();
                RebuildVehicleSearchList();
                PlayMenuSfx(sado_sfx::SFX_DEC);
            }
            else
            {
                PlayMenuSfx(sado_sfx::SFX_OFF);
                g_SubMenu = SUB_NONE;
            }
            return;
        }

        int totalItems = std::max(4, 3 + static_cast<int>(g_VehSearchIndices.size()));
        if (ConsumeKeyJustPressed(VK_UP) || ConsumeKeyJustPressed(VK_NUMPAD8) || ConsumeKeyJustPressed(VK_GAMEPAD_DPAD_UP))
        {
            g_VehMenuIndex = (g_VehMenuIndex - 1 + totalItems) % totalItems;
            ClampMenuScroll(g_VehMenuIndex, g_VehMenuScroll, totalItems);
            PlayMenuSfx(sado_sfx::SFX_TAB);
        }
        else if (ConsumeKeyJustPressed(VK_DOWN) || ConsumeKeyJustPressed(VK_NUMPAD2) || ConsumeKeyJustPressed(VK_GAMEPAD_DPAD_DOWN))
        {
            g_VehMenuIndex = (g_VehMenuIndex + 1) % totalItems;
            ClampMenuScroll(g_VehMenuIndex, g_VehMenuScroll, totalItems);
            PlayMenuSfx(sado_sfx::SFX_TAB);
        }
        else if (ConsumeKeyJustPressed(VK_LEFT) || ConsumeKeyJustPressed(VK_NUMPAD4) || ConsumeKeyJustPressed(VK_GAMEPAD_DPAD_LEFT))
        {
            if (g_VehMenuIndex == 0)
            {
                g_VehCatIndex = (g_VehCatIndex + 8) % 9;
                RebuildVehicleSearchList();
                PlayMenuSfx(sado_sfx::SFX_DEC);
            }
            else if (g_VehMenuIndex == 1 && !g_VehSearch.empty())
            {
                g_VehSearch.clear();
                RebuildVehicleSearchList();
                PlayMenuSfx(sado_sfx::SFX_OFF);
            }
            else if (g_VehMenuIndex == 2)
            {
                g_SpawnWarpIn = !g_SpawnWarpIn;
                SaveSettings();
                PlayMenuSfx(g_SpawnWarpIn ? sado_sfx::SFX_ON : sado_sfx::SFX_OFF);
            }
        }
        else if (ConsumeKeyJustPressed(VK_RIGHT) || ConsumeKeyJustPressed(VK_NUMPAD6) || ConsumeKeyJustPressed(VK_GAMEPAD_DPAD_RIGHT) ||
                 ConsumeKeyJustPressed(VK_RETURN) || ConsumeKeyJustPressed(VK_NUMPAD5) || ConsumeKeyJustPressed(VK_GAMEPAD_A))
        {
            if (g_VehMenuIndex == 0)
            {
                g_VehCatIndex = (g_VehCatIndex + 1) % 9;
                RebuildVehicleSearchList();
                PlayMenuSfx(sado_sfx::SFX_INC);
            }
            else if (g_VehMenuIndex == 1)
            {
                if (!g_VehSearch.empty())
                {
                    g_VehSearch.clear();
                    RebuildVehicleSearchList();
                    PlayMenuSfx(sado_sfx::SFX_OFF);
                }
            }
            else if (g_VehMenuIndex == 2)
            {
                g_SpawnWarpIn = !g_SpawnWarpIn;
                SaveSettings();
                PlayMenuSfx(g_SpawnWarpIn ? sado_sfx::SFX_ON : sado_sfx::SFX_OFF);
            }
            else
            {
                int listIdx = g_VehMenuIndex - 3;
                if (listIdx >= 0 && listIdx < static_cast<int>(g_VehSearchIndices.size()))
                {
                    g_PendingSpawnVehIdx = g_VehSearchIndices[listIdx];
                    PlayMenuSfx(sado_sfx::SFX_ON);
                    (void)now;
                }
            }
        }
    }

    void HandleLocationSubMenuInputs(const Ped& me)
    {
        for (int vk = 'A'; vk <= 'Z'; ++vk)
        {
            if (ConsumeKeyJustPressed(vk))
            {
                if (g_LocSearch.size() < 20)
                {
                    g_LocSearch.push_back(static_cast<char>(vk + 32));
                    RebuildLocationSearchList();
                    g_LocMenuIndex = g_LocSearchIndices.empty() ? 3 : kLocHeaderRows;
                    g_LocMenuScroll = 0;
                    ClampMenuScroll(g_LocMenuIndex, g_LocMenuScroll, std::max(kLocHeaderRows + 1, kLocHeaderRows + static_cast<int>(g_LocSearchIndices.size())));
                }
            }
        }
        for (int vk = '0'; vk <= '9'; ++vk)
        {
            if (ConsumeKeyJustPressed(vk))
            {
                if (g_LocSearch.size() < 20)
                {
                    g_LocSearch.push_back(static_cast<char>(vk));
                    RebuildLocationSearchList();
                    g_LocMenuIndex = g_LocSearchIndices.empty() ? 3 : kLocHeaderRows;
                    g_LocMenuScroll = 0;
                    ClampMenuScroll(g_LocMenuIndex, g_LocMenuScroll, std::max(kLocHeaderRows + 1, kLocHeaderRows + static_cast<int>(g_LocSearchIndices.size())));
                }
            }
        }
        if (ConsumeKeyJustPressed(VK_SPACE) && !g_LocSearch.empty())
        {
            if (g_LocSearch.size() < 20)
            {
                g_LocSearch.push_back(' ');
                RebuildLocationSearchList();
                g_LocMenuIndex = g_LocSearchIndices.empty() ? 3 : kLocHeaderRows;
                g_LocMenuScroll = 0;
                ClampMenuScroll(g_LocMenuIndex, g_LocMenuScroll, std::max(kLocHeaderRows + 1, kLocHeaderRows + static_cast<int>(g_LocSearchIndices.size())));
            }
        }
        if (ConsumeKeyJustPressed(VK_DELETE))
        {
            if (!g_LocSearch.empty())
            {
                g_LocSearch.clear();
                RebuildLocationSearchList();
                PlayMenuSfx(sado_sfx::SFX_OFF);
            }
        }

        if (ConsumeKeyJustPressed(VK_ESCAPE) || ConsumeKeyJustPressed(VK_NUMPAD0) || ConsumeKeyJustPressed(VK_GAMEPAD_B))
        {
            PlayMenuSfx(sado_sfx::SFX_OFF);
            g_SubMenu = SUB_NONE;
            return;
        }
        if (ConsumeKeyJustPressed(VK_BACK))
        {
            if (!g_LocSearch.empty())
            {
                g_LocSearch.pop_back();
                RebuildLocationSearchList();
                PlayMenuSfx(sado_sfx::SFX_DEC);
            }
            else
            {
                PlayMenuSfx(sado_sfx::SFX_OFF);
                g_SubMenu = SUB_NONE;
            }
            return;
        }

        int totalItems = std::max(kLocHeaderRows + 1, kLocHeaderRows + static_cast<int>(g_LocSearchIndices.size()));
        if (ConsumeKeyJustPressed(VK_UP) || ConsumeKeyJustPressed(VK_NUMPAD8) || ConsumeKeyJustPressed(VK_GAMEPAD_DPAD_UP))
        {
            g_LocMenuIndex = (g_LocMenuIndex - 1 + totalItems) % totalItems;
            ClampMenuScroll(g_LocMenuIndex, g_LocMenuScroll, totalItems);
            PlayMenuSfx(sado_sfx::SFX_TAB);
        }
        else if (ConsumeKeyJustPressed(VK_DOWN) || ConsumeKeyJustPressed(VK_NUMPAD2) || ConsumeKeyJustPressed(VK_GAMEPAD_DPAD_DOWN))
        {
            g_LocMenuIndex = (g_LocMenuIndex + 1) % totalItems;
            ClampMenuScroll(g_LocMenuIndex, g_LocMenuScroll, totalItems);
            PlayMenuSfx(sado_sfx::SFX_TAB);
        }
        else if (ConsumeKeyJustPressed(VK_LEFT) || ConsumeKeyJustPressed(VK_NUMPAD4) || ConsumeKeyJustPressed(VK_GAMEPAD_DPAD_LEFT))
        {
            if (g_LocMenuIndex == 1)
            {
                g_AutoWaypointEnabled = !g_AutoWaypointEnabled;
                ResetAutoWaypointState();
                SaveSettings();
                PlayMenuSfx(g_AutoWaypointEnabled ? sado_sfx::SFX_ON : sado_sfx::SFX_OFF);
                ShowToast(g_AutoWaypointEnabled
                    ? "[SadoMOD] İŞARET DEĞİŞİNCE OTOMATİK IŞINLAN: AÇIK"
                    : "[SadoMOD] OTOMATİK İŞARET IŞINLANMA: KAPALI",
                    g_AutoWaypointEnabled ? 0x2EE88AFFu : 0x94A3B8FFu);
            }
            else if (g_LocMenuIndex == 2)
            {
                g_LocCatIndex = (g_LocCatIndex + 8) % 9;
                RebuildLocationSearchList();
                PlayMenuSfx(sado_sfx::SFX_DEC);
            }
            else if (g_LocMenuIndex == 3 && !g_LocSearch.empty())
            {
                g_LocSearch.clear();
                RebuildLocationSearchList();
                PlayMenuSfx(sado_sfx::SFX_OFF);
            }
        }
        else if (ConsumeKeyJustPressed(VK_RIGHT) || ConsumeKeyJustPressed(VK_NUMPAD6) || ConsumeKeyJustPressed(VK_GAMEPAD_DPAD_RIGHT) ||
                 ConsumeKeyJustPressed(VK_RETURN) || ConsumeKeyJustPressed(VK_NUMPAD5) || ConsumeKeyJustPressed(VK_GAMEPAD_A))
        {
            if (g_LocMenuIndex == 0)
            {
                PlayMenuSfx(sado_sfx::SFX_ON);
                g_MenuOpen = false;
                g_SubMenu = SUB_NONE;
                TeleportToWaypointFiber();
            }
            else if (g_LocMenuIndex == 1)
            {
                g_AutoWaypointEnabled = !g_AutoWaypointEnabled;
                ResetAutoWaypointState();
                SaveSettings();
                PlayMenuSfx(g_AutoWaypointEnabled ? sado_sfx::SFX_ON : sado_sfx::SFX_OFF);
                ShowToast(g_AutoWaypointEnabled
                    ? "[SadoMOD] İŞARET DEĞİŞİNCE OTOMATİK IŞINLAN: AÇIK"
                    : "[SadoMOD] OTOMATİK İŞARET IŞINLANMA: KAPALI",
                    g_AutoWaypointEnabled ? 0x2EE88AFFu : 0x94A3B8FFu);
            }
            else if (g_LocMenuIndex == 2)
            {
                g_LocCatIndex = (g_LocCatIndex + 1) % 9;
                RebuildLocationSearchList();
                PlayMenuSfx(sado_sfx::SFX_INC);
            }
            else if (g_LocMenuIndex == 3)
            {
                if (!g_LocSearch.empty())
                {
                    g_LocSearch.clear();
                    RebuildLocationSearchList();
                    PlayMenuSfx(sado_sfx::SFX_OFF);
                }
            }
            else if (g_LocMenuIndex == 4)
            {
                PlayMenuSfx(sado_sfx::SFX_ON);
                SaveCurrentLocationToFavorites(me);
            }
            else if (g_LocMenuIndex == 5)
            {
                PlayMenuSfx(sado_sfx::SFX_ON);
                g_MenuOpen = false;
                g_SubMenu = SUB_NONE;
                g_PendingTpNearestTransit = true;
            }
            else
            {
                int listIdx = g_LocMenuIndex - kLocHeaderRows;
                if (listIdx >= 0 && listIdx < static_cast<int>(g_LocSearchIndices.size()))
                {
                    int entry = g_LocSearchIndices[listIdx];
                    if (entry < 0)
                    {
                        int favIdx = -1 - entry;
                        if (favIdx >= 0 && favIdx < static_cast<int>(g_FavLocations.size()))
                        {
                            PlayMenuSfx(sado_sfx::SFX_ON);
                            const auto& fav = g_FavLocations[favIdx];
                            g_PendingTpX = fav.x; g_PendingTpY = fav.y; g_PendingTpZ = fav.z;
                            std::snprintf(g_PendingTpLabel, sizeof(g_PendingTpLabel), "%s", fav.name.c_str());
                            g_PendingTeleportCoords = true;
                            g_MenuOpen = false;
                            g_SubMenu = SUB_NONE;
                        }
                    }
                    else if (entry < kGta6LocationCount)
                    {
                        PlayMenuSfx(sado_sfx::SFX_ON);
                        const auto& loc = kGta6Locations[entry];
                        g_PendingTpX = loc.x; g_PendingTpY = loc.y; g_PendingTpZ = loc.z;
                        std::snprintf(g_PendingTpLabel, sizeof(g_PendingTpLabel), "%s", loc.name);
                        g_PendingTeleportCoords = true;
                        g_MenuOpen = false;
                        g_SubMenu = SUB_NONE;
                    }
                }
            }
        }
    }

    void ActivateWeatherMenuItem(int index, int dir, const Ped& me, double now)
    {
        switch (index)
        {
        case 0:
            g_DaylightLockEnabled = false;
            g_DaylightApplied = false;
            g_SnowWeatherOwned = false;
            g_WeatherIndex = (g_WeatherIndex + dir + kWeatherPresetCount) % kWeatherPresetCount;
            ApplyWeatherByIndex(g_WeatherIndex, true);
            break;
        case 1:
            g_DaylightLockEnabled = !g_DaylightLockEnabled;
            ApplyDaylightLock(g_DaylightLockEnabled);
            ShowToast(g_DaylightLockEnabled ? "[SadoMOD] GÜNDÜZ KİLİDİ (12:00): AÇIK" : "[SadoMOD] GÜNDÜZ KİLİDİ: KAPALI",
                      g_DaylightLockEnabled ? 0xFFE650FFu : 0x94A3B8FFu);
            break;
        case 2:
            g_DaylightLockEnabled = false;
            g_DaylightApplied = false;
            g_SnowWeatherOwned = false;
            g_WeatherLocked = !g_WeatherLocked;
            if (g_WeatherLocked)
            {
                g_WeatherCycleIndex = 0;
                ApplyWeatherByIndex(g_WeatherIndex, true);
            }
            else
            {
                if (SafeNativeExists(kNidSetWeatherFrozen))
                    MISC::_SET_WEATHER_TYPE_FROZEN(FALSE);
                if (SafeNativeExists(kNidClearOverrideWeather))
                    MISC::CLEAR_OVERRIDE_WEATHER();
                if (SafeNativeExists(kNidClearWeatherPersist))
                    MISC::CLEAR_WEATHER_TYPE_PERSIST();
                ShowToast("[SadoMOD] HAVA KİLİDİ AÇILDI (DOĞAL AKIŞ)", 0x94A3B8FFu);
            }
            break;
        case 3:
            if (dir > 0)
            {
                g_DaylightLockEnabled = false;
                g_DaylightApplied = false;
                g_SnowWeatherOwned = false;
                int next = static_cast<int>(GetTickCount64() % static_cast<ULONGLONG>(kWeatherPresetCount));
                if (next == g_WeatherIndex)
                    next = (next + 1) % kWeatherPresetCount;
                ApplyWeatherByIndex(next, true);
                g_LastWeatherCycleTime = now;
            }
            break;
        case 4:
            g_WeatherCycleIndex = (g_WeatherCycleIndex + dir + 5) % 5;
            if (g_WeatherCycleIndex > 0)
            {
                g_DaylightLockEnabled = false;
                g_DaylightApplied = false;
                g_SnowWeatherOwned = false;
                g_WeatherLocked = false;
                if (SafeNativeExists(kNidSetWeatherFrozen))
                    MISC::_SET_WEATHER_TYPE_FROZEN(FALSE);
                g_LastWeatherCycleTime = now;
                ShowToast("[SadoMOD] OTOMATİK HAVA DÖNGÜSÜ AKTİF!", 0x2EE88AFFu);
            }
            else
            {
                ShowToast("[SadoMOD] OTOMATİK HAVA DÖNGÜSÜ KAPATILDI", 0x94A3B8FFu);
            }
            break;
        case 5:
            ApplyRainCondition((g_RainLevelIndex + dir + 6) % 6);
            break;
        case 6:
            ApplyWindSpeedCondition((g_WindSpeedIndex + dir + 6) % 6);
            break;
        case 7:
            ApplyWindDirCondition((g_WindDirIndex + dir + 9) % 9);
            break;
        case 8:
            ApplyWaveCondition((g_WaveLevelIndex + dir + 6) % 6);
            break;
        case 9:
            if (dir > 0)
            {
                MISC::FORCE_LIGHTNING_FLASH();
                ShowToast("[SadoMOD] ŞİMŞEK ÇAKTIRILDI!", 0xFBBF24FFu);
            }
            break;
        case 10:
            ApplyTimePreset((g_TimePresetIndex + dir + 8) % 8, true);
            break;
        case 11:
            g_DaylightLockEnabled = false;
            g_DaylightApplied = false;
            g_ClockFrozen = !g_ClockFrozen;
            CLOCK::PAUSE_CLOCK(g_ClockFrozen ? TRUE : FALSE, FALSE);
            ShowToast(g_ClockFrozen ? "[SadoMOD] SAAT DONDURULDU" : "[SadoMOD] SAAT NORMAL AKIŞTA",
                      g_ClockFrozen ? 0x38BDF8FFu : 0x94A3B8FFu);
            break;
        case 12:
            ApplyNightVision(!g_NightVisionEnabled);
            ShowToast(g_NightVisionEnabled ? "[SadoMOD] GECE GÖRÜŞÜ: AÇIK" : "[SadoMOD] GECE GÖRÜŞÜ: KAPALI",
                      g_NightVisionEnabled ? 0x2EE88AFFu : 0x94A3B8FFu);
            break;
        case 13:
            ApplyThermalVision(!g_ThermalVisionEnabled);
            ShowToast(g_ThermalVisionEnabled ? "[SadoMOD] TERMAL GÖRÜŞ: AÇIK" : "[SadoMOD] TERMAL GÖRÜŞ: KAPALI",
                      g_ThermalVisionEnabled ? 0xFBBF24FFu : 0x94A3B8FFu);
            break;
        case 14:
            if (dir > 0)
                ResetAllWeatherAndConditions(me, true);
            break;
        default:
            break;
        }
        SaveSettings();
    }

    template <typename ActivateFn>
    void HandleSimpleSubMenuInputs(int& idx, int& scroll, int count, ActivateFn&& onActivate)
    {
        if (ConsumeKeyJustPressed(VK_ESCAPE) || ConsumeKeyJustPressed(VK_BACK) ||
            ConsumeKeyJustPressed(VK_NUMPAD0) || ConsumeKeyJustPressed(VK_GAMEPAD_B))
        {
            PlayMenuSfx(sado_sfx::SFX_OFF);
            g_SubMenu = SUB_NONE;
            return;
        }

        if (ConsumeKeyJustPressed(VK_UP) || ConsumeKeyJustPressed(VK_NUMPAD8) || ConsumeKeyJustPressed(VK_GAMEPAD_DPAD_UP))
        {
            idx = (idx - 1 + count) % count;
            ClampMenuScroll(idx, scroll, count);
            PlayMenuSfx(sado_sfx::SFX_TAB);
        }
        else if (ConsumeKeyJustPressed(VK_DOWN) || ConsumeKeyJustPressed(VK_NUMPAD2) || ConsumeKeyJustPressed(VK_GAMEPAD_DPAD_DOWN))
        {
            idx = (idx + 1) % count;
            ClampMenuScroll(idx, scroll, count);
            PlayMenuSfx(sado_sfx::SFX_TAB);
        }
        else
        {
            int dir = 0;
            if (ConsumeKeyJustPressed(VK_RETURN) || ConsumeKeyJustPressed(VK_NUMPAD5) ||
                ConsumeKeyJustPressed(VK_RIGHT)  || ConsumeKeyJustPressed(VK_NUMPAD6) ||
                ConsumeKeyJustPressed(VK_GAMEPAD_A) || ConsumeKeyJustPressed(VK_GAMEPAD_DPAD_RIGHT))
                dir = 1;
            else if (ConsumeKeyJustPressed(VK_LEFT) || ConsumeKeyJustPressed(VK_NUMPAD4) || ConsumeKeyJustPressed(VK_GAMEPAD_DPAD_LEFT))
                dir = -1;

            if (dir != 0)
            {
                const char* dummyL = ""; const char* dummyD = ""; uint32_t dummyC = 0;
                char beforeVal[80] = {}, afterVal[80] = {};
                SubMenuId subBefore = g_SubMenu;
                GetSubMenuItemDisplay(subBefore, idx, &dummyL, beforeVal, sizeof(beforeVal), &dummyC, &dummyD);

                onActivate(idx, dir);

                GetSubMenuItemDisplay(subBefore, idx, &dummyL, afterVal, sizeof(afterVal), &dummyC, &dummyD);
                bool wasOn  = (std::strstr(beforeVal, "● AÇIK") != nullptr);
                bool wasOff = (std::strstr(beforeVal, "○ KAPALI") != nullptr);
                bool nowOn  = (std::strstr(afterVal,  "● AÇIK") != nullptr);
                bool nowOff = (std::strstr(afterVal,  "○ KAPALI") != nullptr);

                if (nowOn && !wasOn)
                    PlayMenuSfx(sado_sfx::SFX_ON);
                else if (nowOff && !wasOff)
                    PlayMenuSfx(sado_sfx::SFX_OFF);
                else if (std::strstr(afterVal, "‹") != nullptr || std::strstr(beforeVal, "‹") != nullptr)
                    PlayMenuSfx((dir < 0) ? sado_sfx::SFX_DEC : sado_sfx::SFX_INC);
                else if (std::strstr(afterVal, "GÖNDER") != nullptr || std::strstr(afterVal, "SIFIRLA") != nullptr ||
                         std::strstr(afterVal, "BIRAK") != nullptr  || std::strstr(afterVal, "ÇIKAR") != nullptr)
                    PlayMenuSfx(sado_sfx::SFX_OFF);
                else
                    PlayMenuSfx(sado_sfx::SFX_ON);
            }
        }
    }

    void HandleMissionSubMenuInputs()
    {
        for (int vk = 'A'; vk <= 'Z'; ++vk)
        {
            if (ConsumeKeyJustPressed(vk))
            {
                if (g_MissionSearch.size() < 24)
                {
                    g_MissionSearch.push_back(static_cast<char>(vk + 32));
                    RebuildMissionSearchList();
                    g_MissionMenuIndex = g_MissionSearchIndices.empty() ? 1 : kMissionHeaderRows;
                    g_MissionMenuScroll = 0;
                    ClampMenuScroll(g_MissionMenuIndex, g_MissionMenuScroll, std::max(kMissionHeaderRows + 1, kMissionHeaderRows + static_cast<int>(g_MissionSearchIndices.size())));
                }
            }
        }
        for (int vk = '0'; vk <= '9'; ++vk)
        {
            if (ConsumeKeyJustPressed(vk))
            {
                if (g_MissionSearch.size() < 24)
                {
                    g_MissionSearch.push_back(static_cast<char>(vk));
                    RebuildMissionSearchList();
                    g_MissionMenuIndex = g_MissionSearchIndices.empty() ? 1 : kMissionHeaderRows;
                    g_MissionMenuScroll = 0;
                    ClampMenuScroll(g_MissionMenuIndex, g_MissionMenuScroll, std::max(kMissionHeaderRows + 1, kMissionHeaderRows + static_cast<int>(g_MissionSearchIndices.size())));
                }
            }
        }
        if (ConsumeKeyJustPressed(VK_SPACE) && !g_MissionSearch.empty())
        {
            if (g_MissionSearch.size() < 24)
            {
                g_MissionSearch.push_back(' ');
                RebuildMissionSearchList();
                g_MissionMenuIndex = g_MissionSearchIndices.empty() ? 1 : kMissionHeaderRows;
                g_MissionMenuScroll = 0;
            }
        }
        if (ConsumeKeyJustPressed(VK_DELETE))
        {
            if (!g_MissionSearch.empty())
            {
                g_MissionSearch.clear();
                RebuildMissionSearchList();
                PlayMenuSfx(sado_sfx::SFX_OFF);
            }
        }

        if (ConsumeKeyJustPressed(VK_ESCAPE) || ConsumeKeyJustPressed(VK_NUMPAD0) || ConsumeKeyJustPressed(VK_GAMEPAD_B))
        {
            PlayMenuSfx(sado_sfx::SFX_OFF);
            g_SubMenu = SUB_NONE;
            return;
        }
        if (ConsumeKeyJustPressed(VK_BACK))
        {
            if (!g_MissionSearch.empty())
            {
                g_MissionSearch.pop_back();
                RebuildMissionSearchList();
                PlayMenuSfx(sado_sfx::SFX_DEC);
            }
            else
            {
                PlayMenuSfx(sado_sfx::SFX_OFF);
                g_SubMenu = SUB_NONE;
            }
            return;
        }

        int totalItems = std::max(kMissionHeaderRows + 1, kMissionHeaderRows + static_cast<int>(g_MissionSearchIndices.size()));
        if (ConsumeKeyJustPressed(VK_UP) || ConsumeKeyJustPressed(VK_NUMPAD8) || ConsumeKeyJustPressed(VK_GAMEPAD_DPAD_UP))
        {
            g_MissionMenuIndex = (g_MissionMenuIndex - 1 + totalItems) % totalItems;
            ClampMenuScroll(g_MissionMenuIndex, g_MissionMenuScroll, totalItems);
            PlayMenuSfx(sado_sfx::SFX_TAB);
        }
        else if (ConsumeKeyJustPressed(VK_DOWN) || ConsumeKeyJustPressed(VK_NUMPAD2) || ConsumeKeyJustPressed(VK_GAMEPAD_DPAD_DOWN))
        {
            g_MissionMenuIndex = (g_MissionMenuIndex + 1) % totalItems;
            ClampMenuScroll(g_MissionMenuIndex, g_MissionMenuScroll, totalItems);
            PlayMenuSfx(sado_sfx::SFX_TAB);
        }
        else if (ConsumeKeyJustPressed(VK_LEFT) || ConsumeKeyJustPressed(VK_NUMPAD4) || ConsumeKeyJustPressed(VK_GAMEPAD_DPAD_LEFT))
        {
            if (g_MissionMenuIndex == 0)
            {
                g_MissionCatIndex = (g_MissionCatIndex + 8) % 9;
                if (g_MissionCatIndex == 8 && !g_FlowStateKnown)
                    g_PendingFlowRefresh = true;
                RebuildMissionSearchList();
                PlayMenuSfx(sado_sfx::SFX_DEC);
            }
            else if (g_MissionMenuIndex == 2)
            {
                g_MissionActionMode = (g_MissionActionMode + 3) % 4;
                PlayMenuSfx(sado_sfx::SFX_DEC);
            }
            else if (g_MissionMenuIndex == 3)
            {
                g_MissionCtrlAction = (g_MissionCtrlAction + 3) % 4;
                PlayMenuSfx(sado_sfx::SFX_DEC);
            }
        }
        else if (ConsumeKeyJustPressed(VK_RIGHT) || ConsumeKeyJustPressed(VK_NUMPAD6) || ConsumeKeyJustPressed(VK_GAMEPAD_DPAD_RIGHT))
        {
            if (g_MissionMenuIndex == 0)
            {
                g_MissionCatIndex = (g_MissionCatIndex + 1) % 9;
                if (g_MissionCatIndex == 8 && !g_FlowStateKnown)
                    g_PendingFlowRefresh = true;
                RebuildMissionSearchList();
                PlayMenuSfx(sado_sfx::SFX_INC);
            }
            else if (g_MissionMenuIndex == 2)
            {
                g_MissionActionMode = (g_MissionActionMode + 1) % 4;
                PlayMenuSfx(sado_sfx::SFX_INC);
            }
            else if (g_MissionMenuIndex == 3)
            {
                g_MissionCtrlAction = (g_MissionCtrlAction + 1) % 4;
                PlayMenuSfx(sado_sfx::SFX_INC);
            }
        }
        else if (ConsumeKeyJustPressed(VK_RETURN) || ConsumeKeyJustPressed(VK_NUMPAD5) || ConsumeKeyJustPressed(VK_GAMEPAD_A))
        {
            if (g_MissionMenuIndex == 0)
            {
                g_MissionCatIndex = (g_MissionCatIndex + 1) % 9;
                if (g_MissionCatIndex == 8 && !g_FlowStateKnown)
                    g_PendingFlowRefresh = true;
                RebuildMissionSearchList();
                PlayMenuSfx(sado_sfx::SFX_INC);
            }
            else if (g_MissionMenuIndex == 1)
            {
                if (!g_MissionSearch.empty())
                {
                    g_MissionSearch.clear();
                    RebuildMissionSearchList();
                    PlayMenuSfx(sado_sfx::SFX_OFF);
                }
            }
            else if (g_MissionMenuIndex == 2)
            {
                g_MissionActionMode = (g_MissionActionMode + 1) % 4;
                PlayMenuSfx(sado_sfx::SFX_INC);
            }
            else if (g_MissionMenuIndex == 3)
            {
                if (EnsurePauseSafeTickHookInstalled())
                {
                    PlayMenuSfx(sado_sfx::SFX_ON);
                    g_PendingPauseCtrl.store(std::clamp(g_MissionCtrlAction, 0, 3), std::memory_order_release);
                    g_MenuOpen = false;
                    g_SubMenu = SUB_NONE;
                }
                else
                {
                    PlayMenuSfx(sado_sfx::SFX_OFF);
                    ShowToast("[SadoMOD] Görev kontrolü yalnızca GTA 6 Build 1.0.2.1'de desteklenir!", 0xFF5A5AFFu);
                }
            }
            else if (g_MissionMenuIndex == 4)
            {
                PlayMenuSfx(sado_sfx::SFX_ON);
                g_PendingFlowRefresh = true;
            }
            else
            {
                int listIdx = g_MissionMenuIndex - kMissionHeaderRows;
                if (listIdx >= 0 && listIdx < static_cast<int>(g_MissionSearchIndices.size()))
                {
                    PlayMenuSfx(sado_sfx::SFX_ON);
                    g_PendingMissionIdx = g_MissionSearchIndices[listIdx];
                    g_PendingMissionAction = g_MissionActionMode;
                    if (g_MissionActionMode == 0 || g_MissionActionMode == 1)
                    {
                        g_MenuOpen = false;
                        g_SubMenu = SUB_NONE;
                    }
                }
            }
        }
    }

    void HandleWeaponSubMenuInputs(const Ped& me)
    {
        // Yalnizca 'Silah Ara' satiri seciliyken harf/rakam yazimini aramaya al (WASD ile gezinirken yanlislikla aramayi bozmasin!)
        if (g_WepMenuIndex == 1)
        {
            for (int vk = 'A'; vk <= 'Z'; ++vk)
            {
                if (ConsumeKeyJustPressed(vk))
                {
                    if (g_WepSearch.size() < 24)
                    {
                        g_WepSearch.push_back(static_cast<char>(vk + 32));
                        RebuildWeaponSearchList();
                    }
                }
            }
            for (int vk = '0'; vk <= '9'; ++vk)
            {
                if (ConsumeKeyJustPressed(vk))
                {
                    if (g_WepSearch.size() < 24)
                    {
                        g_WepSearch.push_back(static_cast<char>(vk));
                        RebuildWeaponSearchList();
                    }
                }
            }
            if (ConsumeKeyJustPressed(VK_SPACE) && !g_WepSearch.empty())
            {
                if (g_WepSearch.size() < 24)
                {
                    g_WepSearch.push_back(' ');
                    RebuildWeaponSearchList();
                }
            }
        }
        if (ConsumeKeyJustPressed(VK_DELETE))
        {
            if (!g_WepSearch.empty())
            {
                g_WepSearch.clear();
                RebuildWeaponSearchList();
                PlayMenuSfx(sado_sfx::SFX_OFF);
            }
        }

        if (ConsumeKeyJustPressed(VK_ESCAPE) || ConsumeKeyJustPressed(VK_NUMPAD0) || ConsumeKeyJustPressed(VK_GAMEPAD_B))
        {
            PlayMenuSfx(sado_sfx::SFX_OFF);
            g_SubMenu = SUB_NONE;
            return;
        }
        if (ConsumeKeyJustPressed(VK_BACK))
        {
            if (!g_WepSearch.empty())
            {
                g_WepSearch.pop_back();
                RebuildWeaponSearchList();
                PlayMenuSfx(sado_sfx::SFX_DEC);
            }
            else
            {
                PlayMenuSfx(sado_sfx::SFX_OFF);
                g_SubMenu = SUB_NONE;
            }
            return;
        }

        int totalCats = kGta6WeaponCategoryCount + 1;
        int totalItems = kWeaponHeaderRows + static_cast<int>(g_WepSearchIndices.size());
        if (ConsumeKeyJustPressed(VK_UP) || ConsumeKeyJustPressed(VK_NUMPAD8) || ConsumeKeyJustPressed(VK_GAMEPAD_DPAD_UP))
        {
            g_WepMenuIndex = (g_WepMenuIndex - 1 + totalItems) % totalItems;
            ClampMenuScroll(g_WepMenuIndex, g_WepMenuScroll, totalItems);
            PlayMenuSfx(sado_sfx::SFX_TAB);
        }
        else if (ConsumeKeyJustPressed(VK_DOWN) || ConsumeKeyJustPressed(VK_NUMPAD2) || ConsumeKeyJustPressed(VK_GAMEPAD_DPAD_DOWN))
        {
            g_WepMenuIndex = (g_WepMenuIndex + 1) % totalItems;
            ClampMenuScroll(g_WepMenuIndex, g_WepMenuScroll, totalItems);
            PlayMenuSfx(sado_sfx::SFX_TAB);
        }
        else if (ConsumeKeyJustPressed(VK_LEFT) || ConsumeKeyJustPressed(VK_NUMPAD4) || ConsumeKeyJustPressed(VK_GAMEPAD_DPAD_LEFT))
        {
            if (g_WepMenuIndex == 0)
            {
                g_WepCatIndex = (g_WepCatIndex - 1 + totalCats) % totalCats;
                RebuildWeaponSearchList();
                PlayMenuSfx(sado_sfx::SFX_DEC);
            }
            else if (g_WepMenuIndex == 2)
            {
                g_InfiniteAmmoEnabled = !g_InfiniteAmmoEnabled;
                if (SafeExists(me))
                {
                    WEAPON::SET_PED_INFINITE_AMMO_CLIP(me, g_InfiniteAmmoEnabled ? TRUE : FALSE);
                    if (g_InfiniteAmmoEnabled)
                        FillCurrentAmmoSafe(me);
                }
                SaveSettings();
                PlayMenuSfx(g_InfiniteAmmoEnabled ? sado_sfx::SFX_ON : sado_sfx::SFX_OFF);
            }
            else if (g_WepMenuIndex == 4)
            {
                g_AutoEquipWeapon = !g_AutoEquipWeapon;
                SaveSettings();
                PlayMenuSfx(g_AutoEquipWeapon ? sado_sfx::SFX_ON : sado_sfx::SFX_OFF);
            }
        }
        else if (ConsumeKeyJustPressed(VK_RIGHT) || ConsumeKeyJustPressed(VK_NUMPAD6) || ConsumeKeyJustPressed(VK_GAMEPAD_DPAD_RIGHT))
        {
            if (g_WepMenuIndex == 0)
            {
                g_WepCatIndex = (g_WepCatIndex + 1) % totalCats;
                RebuildWeaponSearchList();
                PlayMenuSfx(sado_sfx::SFX_INC);
            }
            else if (g_WepMenuIndex == 2)
            {
                g_InfiniteAmmoEnabled = !g_InfiniteAmmoEnabled;
                if (SafeExists(me))
                {
                    WEAPON::SET_PED_INFINITE_AMMO_CLIP(me, g_InfiniteAmmoEnabled ? TRUE : FALSE);
                    if (g_InfiniteAmmoEnabled)
                        FillCurrentAmmoSafe(me);
                }
                SaveSettings();
                PlayMenuSfx(g_InfiniteAmmoEnabled ? sado_sfx::SFX_ON : sado_sfx::SFX_OFF);
            }
            else if (g_WepMenuIndex == 4)
            {
                g_AutoEquipWeapon = !g_AutoEquipWeapon;
                SaveSettings();
                PlayMenuSfx(g_AutoEquipWeapon ? sado_sfx::SFX_ON : sado_sfx::SFX_OFF);
            }
        }
        else if (ConsumeKeyJustPressed(VK_RETURN) || ConsumeKeyJustPressed(VK_NUMPAD5) || ConsumeKeyJustPressed(VK_GAMEPAD_A))
        {
            if (g_WepMenuIndex == 0)
            {
                g_WepCatIndex = (g_WepCatIndex + 1) % totalCats;
                RebuildWeaponSearchList();
                PlayMenuSfx(sado_sfx::SFX_INC);
            }
            else if (g_WepMenuIndex == 1)
            {
                if (!g_WepSearch.empty())
                {
                    g_WepSearch.clear();
                    RebuildWeaponSearchList();
                    PlayMenuSfx(sado_sfx::SFX_OFF);
                }
            }
            else if (g_WepMenuIndex == 2)
            {
                g_InfiniteAmmoEnabled = !g_InfiniteAmmoEnabled;
                if (SafeExists(me))
                {
                    WEAPON::SET_PED_INFINITE_AMMO_CLIP(me, g_InfiniteAmmoEnabled ? TRUE : FALSE);
                    if (g_InfiniteAmmoEnabled)
                        FillCurrentAmmoSafe(me);
                }
                SaveSettings();
                PlayMenuSfx(g_InfiniteAmmoEnabled ? sado_sfx::SFX_ON : sado_sfx::SFX_OFF);
            }
            else if (g_WepMenuIndex == 3)
            {
                PlayMenuSfx(sado_sfx::SFX_OFF);
                g_PendingDropWeapon = true;
            }
            else if (g_WepMenuIndex == 4)
            {
                g_AutoEquipWeapon = !g_AutoEquipWeapon;
                SaveSettings();
                PlayMenuSfx(g_AutoEquipWeapon ? sado_sfx::SFX_ON : sado_sfx::SFX_OFF);
            }
            else if (g_WepMenuIndex == 5)
            {
                PlayMenuSfx(sado_sfx::SFX_ON);
                FillCurrentAmmoSafe(me);
                ShowToast("[SadoMOD] MEVCUT SİLAH MERMİSİ DOLDURULDU!", 0x00E599FFu);
            }
            else
            {
                int listIdx = g_WepMenuIndex - kWeaponHeaderRows;
                if (listIdx >= 0 && listIdx < static_cast<int>(g_WepSearchIndices.size()))
                {
                    PlayMenuSfx(sado_sfx::SFX_ON);
                    g_PendingGiveWeaponIdx = g_WepSearchIndices[listIdx];
                }
            }
        }
    }

    void HandleSuitSubMenuInputs(const Ped& me)
    {
        if (ConsumeKeyJustPressed(VK_ESCAPE) || ConsumeKeyJustPressed(VK_BACK) ||
            ConsumeKeyJustPressed(VK_NUMPAD0) || ConsumeKeyJustPressed(VK_GAMEPAD_B))
        {
            PlayMenuSfx(sado_sfx::SFX_OFF);
            g_SubMenu = SUB_NONE;
            return;
        }

        int totalItems = std::max(kSuitHeaderRows + 1, kSuitHeaderRows + static_cast<int>(g_SuitVisibleIndices.size()));
        if (ConsumeKeyJustPressed(VK_UP) || ConsumeKeyJustPressed(VK_NUMPAD8) || ConsumeKeyJustPressed(VK_GAMEPAD_DPAD_UP))
        {
            g_SuitMenuIndex = (g_SuitMenuIndex - 1 + totalItems) % totalItems;
            ClampMenuScroll(g_SuitMenuIndex, g_SuitMenuScroll, totalItems);
            PlayMenuSfx(sado_sfx::SFX_TAB);
        }
        else if (ConsumeKeyJustPressed(VK_DOWN) || ConsumeKeyJustPressed(VK_NUMPAD2) || ConsumeKeyJustPressed(VK_GAMEPAD_DPAD_DOWN))
        {
            g_SuitMenuIndex = (g_SuitMenuIndex + 1) % totalItems;
            ClampMenuScroll(g_SuitMenuIndex, g_SuitMenuScroll, totalItems);
            PlayMenuSfx(sado_sfx::SFX_TAB);
        }
        else if (ConsumeKeyJustPressed(VK_LEFT) || ConsumeKeyJustPressed(VK_NUMPAD4) || ConsumeKeyJustPressed(VK_GAMEPAD_DPAD_LEFT))
        {
            if (g_SuitMenuIndex == 0)
            {
                if (g_SuitTargetMandy)
                {
                    g_SuitTargetMandy = false;
                    RebuildSuitList(me);
                    PlayMenuSfx(sado_sfx::SFX_OFF);
                    ShowToast("[SadoMOD v2] KIYAFET HEDEFİ: KENDİ KARAKTERİNİZ", 0x38BDF8FFu);
                }
                else if (g_MandyEngine.IsCompanionAlive())
                {
                    g_SuitTargetMandy = true;
                    RebuildSuitList(me);
                    PlayMenuSfx(sado_sfx::SFX_ON);
                    ShowToast("[SadoMOD v2] KIYAFET HEDEFİ: YANINDAKİ MANDY (Çıplak dahil tüm kıyafetler ona uygulanır)", 0xF472B6FFu, 3.2);
                }
                else
                {
                    PlayMenuSfx(sado_sfx::SFX_OFF);
                    ShowToast("[SadoMOD v2] Önce Oyuncu sekmesinden Mandy'i yanınıza çağırın!", 0xFBBF24FFu, 3.0);
                }
            }
            else if (g_SuitMenuIndex == 1)
            {
                g_SuitCatIndex = (g_SuitCatIndex + 7) % 8;
                RebuildSuitList(me);
                PlayMenuSfx(sado_sfx::SFX_DEC);
            }
            else if (g_SuitMenuIndex == 2)
            {
                g_SuitGenderMode = (g_SuitGenderMode + 2) % 3;
                RebuildSuitList(me);
                PlayMenuSfx(sado_sfx::SFX_DEC);
            }
        }
        else if (ConsumeKeyJustPressed(VK_RIGHT) || ConsumeKeyJustPressed(VK_NUMPAD6) || ConsumeKeyJustPressed(VK_GAMEPAD_DPAD_RIGHT) ||
                 ConsumeKeyJustPressed(VK_RETURN) || ConsumeKeyJustPressed(VK_NUMPAD5) || ConsumeKeyJustPressed(VK_GAMEPAD_A))
        {
            if (g_SuitMenuIndex == 0)
            {
                if (g_SuitTargetMandy)
                {
                    g_SuitTargetMandy = false;
                    RebuildSuitList(me);
                    PlayMenuSfx(sado_sfx::SFX_OFF);
                    ShowToast("[SadoMOD v2] KIYAFET HEDEFİ: KENDİ KARAKTERİNİZ", 0x38BDF8FFu);
                }
                else if (g_MandyEngine.IsCompanionAlive())
                {
                    g_SuitTargetMandy = true;
                    RebuildSuitList(me);
                    PlayMenuSfx(sado_sfx::SFX_ON);
                    ShowToast("[SadoMOD v2] KIYAFET HEDEFİ: YANINDAKİ MANDY (Çıplak dahil tüm kıyafetler ona uygulanır)", 0xF472B6FFu, 3.2);
                }
                else
                {
                    PlayMenuSfx(sado_sfx::SFX_OFF);
                    ShowToast("[SadoMOD v2] Önce Oyuncu sekmesinden Mandy'i yanınıza çağırın!", 0xFBBF24FFu, 3.0);
                }
            }
            else if (g_SuitMenuIndex == 1)
            {
                g_SuitCatIndex = (g_SuitCatIndex + 1) % 8;
                RebuildSuitList(me);
                PlayMenuSfx(sado_sfx::SFX_INC);
            }
            else if (g_SuitMenuIndex == 2)
            {
                g_SuitGenderMode = (g_SuitGenderMode + 1) % 3;
                RebuildSuitList(me);
                PlayMenuSfx(sado_sfx::SFX_INC);
            }
            else if (g_SuitMenuIndex == 3)
            {
                bool toMandy = g_SuitTargetMandy && g_MandyEngine.IsCompanionAlive();
                g_SuitActiveTargetPed = ResolveSuitTargetPed(me);
                PlayMenuSfx(sado_sfx::SFX_ON);
                g_SuitEngine.RequestStripNude();
                ShowToast(toMandy
                    ? "[SadoMOD v2] MANDY İÇİN ÇIPLAK GÖRÜNÜM HAZIRLANIYOR..."
                    : "[SadoMOD v2] ÇIPLAK GÖRÜNÜM HAZIRLANIYOR...", 0xF472B6FFu);
            }
            else if (g_SuitMenuIndex == 4)
            {
                bool toMandy = g_SuitTargetMandy && g_MandyEngine.IsCompanionAlive();
                g_SuitActiveTargetPed = ResolveSuitTargetPed(me);
                PlayMenuSfx(sado_sfx::SFX_OFF);
                g_SuitEngine.RequestReset();
                ShowToast(toMandy
                    ? "[SadoMOD v2] MANDY ORİJİNAL KIYAFETİNE DÖNÜYOR..."
                    : "[SadoMOD v2] ORİJİNAL KIYAFETE DÖNÜLÜYOR...", 0x38BDF8FFu);
            }
            else
            {
                int listIdx = g_SuitMenuIndex - kSuitHeaderRows;
                if (listIdx >= 0 && listIdx < static_cast<int>(g_SuitVisibleIndices.size()))
                {
                    bool toMandy = g_SuitTargetMandy && g_MandyEngine.IsCompanionAlive();
                    const char* who = toMandy ? "MANDY • " : "";
                    g_SuitActiveTargetPed = ResolveSuitTargetPed(me);
                    PlayMenuSfx(sado_sfx::SFX_ON);
                    int itemIdx = g_SuitVisibleIndices[listIdx];
                    if (g_SuitCatIndex == 0 && itemIdx >= 0 && itemIdx < sado_suits::kSuitComboCount)
                    {
                        const auto& combo = sado_suits::kSuitCombos[itemIdx];
                        g_SuitEngine.QueueCombo(combo, 0);
                        char msg[192] = {};
                        std::snprintf(msg, sizeof(msg), "[SadoMOD v2] %sTAKIM GİYDİRİLİYOR: %s", who, combo.trName);
                        ShowToast(msg, 0x00E599FFu);
                    }
                    else if (g_SuitCatIndex == 1 && itemIdx >= 0 && itemIdx < sado_suits::kChicComboCount)
                    {
                        const auto& combo = sado_suits::kChicCombos[itemIdx];
                        g_SuitEngine.QueueCombo(combo, -1);
                        char msg[192] = {};
                        std::snprintf(msg, sizeof(msg), "[SadoMOD v2] %sŞIK KOMBİN GİYDİRİLİYOR: %s", who, combo.trName);
                        ShowToast(msg, 0xF472B6FFu);
                    }
                    else if (g_SuitCatIndex == 2 && itemIdx >= 0 && itemIdx < sado_suits::kBikiniComboCount)
                    {
                        const auto& combo = sado_suits::kBikiniCombos[itemIdx];
                        g_SuitEngine.QueueCombo(combo, 2);
                        char msg[192] = {};
                        std::snprintf(msg, sizeof(msg), "[SadoMOD v2] %sBİKİNİ GİYDİRİLİYOR: %s", who, combo.trName);
                        ShowToast(msg, 0xF472B6FFu);
                    }
                    else if (g_SuitCatIndex == 3 && itemIdx >= 0 && itemIdx < sado_suits::kCropShortComboCount)
                    {
                        const auto& combo = sado_suits::kCropShortCombos[itemIdx];
                        g_SuitEngine.QueueCombo(combo, 3);
                        char msg[192] = {};
                        std::snprintf(msg, sizeof(msg), "[SadoMOD v2] %sCROP & ŞORT GİYDİRİLİYOR: %s", who, combo.trName);
                        ShowToast(msg, 0x38BDF8FFu);
                    }
                    else if (g_SuitCatIndex >= 4 && itemIdx >= 0 && itemIdx < sado_suits::kSuitPieceCount)
                    {
                        const auto& piece = sado_suits::kSuitPieces[itemIdx];
                        g_SuitEngine.QueueItem(piece.itemHash);
                        char msg[192] = {};
                        std::snprintf(msg, sizeof(msg), "[SadoMOD v2] %sPARÇA GİYDİRİLİYOR: %s", who, piece.trName);
                        ShowToast(msg, 0x2EE88AFFu);
                    }
                }
            }
        }
    }

    void HandleStyleSubMenuInputs(const Ped& me)
    {
        if (ConsumeKeyJustPressed(VK_ESCAPE) || ConsumeKeyJustPressed(VK_BACK) ||
            ConsumeKeyJustPressed(VK_NUMPAD0) || ConsumeKeyJustPressed(VK_GAMEPAD_B))
        {
            PlayMenuSfx(sado_sfx::SFX_OFF);
            g_SubMenu = SUB_NONE;
            return;
        }

        int totalItems = std::max(kStyleHeaderRows + 1, kStyleHeaderRows + static_cast<int>(g_StyleVisibleIndices.size()));
        if (ConsumeKeyJustPressed(VK_UP) || ConsumeKeyJustPressed(VK_NUMPAD8) || ConsumeKeyJustPressed(VK_GAMEPAD_DPAD_UP))
        {
            g_StyleMenuIndex = (g_StyleMenuIndex - 1 + totalItems) % totalItems;
            ClampMenuScroll(g_StyleMenuIndex, g_StyleMenuScroll, totalItems);
            PlayMenuSfx(sado_sfx::SFX_TAB);
        }
        else if (ConsumeKeyJustPressed(VK_DOWN) || ConsumeKeyJustPressed(VK_NUMPAD2) || ConsumeKeyJustPressed(VK_GAMEPAD_DPAD_DOWN))
        {
            g_StyleMenuIndex = (g_StyleMenuIndex + 1) % totalItems;
            ClampMenuScroll(g_StyleMenuIndex, g_StyleMenuScroll, totalItems);
            PlayMenuSfx(sado_sfx::SFX_TAB);
        }
        else if (ConsumeKeyJustPressed(VK_LEFT) || ConsumeKeyJustPressed(VK_NUMPAD4) || ConsumeKeyJustPressed(VK_GAMEPAD_DPAD_LEFT))
        {
            if (g_StyleMenuIndex == 0)
            {
                if (g_StyleTargetMandy)
                {
                    g_StyleTargetMandy = false;
                    RebuildStyleList(me);
                    PlayMenuSfx(sado_sfx::SFX_OFF);
                    ShowToast("[SadoMOD v2] STİL HEDEFİ: KENDİ KARAKTERİNİZ", 0x38BDF8FFu);
                }
                else if (g_MandyEngine.IsCompanionAlive())
                {
                    g_StyleTargetMandy = true;
                    RebuildStyleList(me);
                    PlayMenuSfx(sado_sfx::SFX_ON);
                    ShowToast("[SadoMOD v2] STİL HEDEFİ: YANINDAKİ MANDY (Saç, renk ve aksesuarlar ona uygulanır)", 0xF472B6FFu, 3.2);
                }
                else
                {
                    PlayMenuSfx(sado_sfx::SFX_OFF);
                    ShowToast("[SadoMOD v2] Önce Oyuncu sekmesinden Mandy'i yanınıza çağırın!", 0xFBBF24FFu, 3.0);
                }
            }
            else if (g_StyleMenuIndex == 1)
            {
                g_StyleCatIndex = (g_StyleCatIndex + static_cast<int>(sado_style::SCAT_COUNT) - 1) % static_cast<int>(sado_style::SCAT_COUNT);
                RebuildStyleList(me);
                PlayMenuSfx(sado_sfx::SFX_DEC);
            }
            else if (g_StyleMenuIndex == 2)
            {
                g_StyleGenderMode = (g_StyleGenderMode + 2) % 3;
                RebuildStyleList(me);
                PlayMenuSfx(sado_sfx::SFX_DEC);
            }
        }
        else if (ConsumeKeyJustPressed(VK_RIGHT) || ConsumeKeyJustPressed(VK_NUMPAD6) || ConsumeKeyJustPressed(VK_GAMEPAD_DPAD_RIGHT) ||
                 ConsumeKeyJustPressed(VK_RETURN) || ConsumeKeyJustPressed(VK_NUMPAD5) || ConsumeKeyJustPressed(VK_GAMEPAD_A))
        {
            if (g_StyleMenuIndex == 0)
            {
                if (g_StyleTargetMandy)
                {
                    g_StyleTargetMandy = false;
                    RebuildStyleList(me);
                    PlayMenuSfx(sado_sfx::SFX_OFF);
                    ShowToast("[SadoMOD v2] STİL HEDEFİ: KENDİ KARAKTERİNİZ", 0x38BDF8FFu);
                }
                else if (g_MandyEngine.IsCompanionAlive())
                {
                    g_StyleTargetMandy = true;
                    RebuildStyleList(me);
                    PlayMenuSfx(sado_sfx::SFX_ON);
                    ShowToast("[SadoMOD v2] STİL HEDEFİ: YANINDAKİ MANDY (Saç, renk ve aksesuarlar ona uygulanır)", 0xF472B6FFu, 3.2);
                }
                else
                {
                    PlayMenuSfx(sado_sfx::SFX_OFF);
                    ShowToast("[SadoMOD v2] Önce Oyuncu sekmesinden Mandy'i yanınıza çağırın!", 0xFBBF24FFu, 3.0);
                }
            }
            else if (g_StyleMenuIndex == 1)
            {
                g_StyleCatIndex = (g_StyleCatIndex + 1) % static_cast<int>(sado_style::SCAT_COUNT);
                RebuildStyleList(me);
                PlayMenuSfx(sado_sfx::SFX_INC);
            }
            else if (g_StyleMenuIndex == 2)
            {
                g_StyleGenderMode = (g_StyleGenderMode + 1) % 3;
                RebuildStyleList(me);
                PlayMenuSfx(sado_sfx::SFX_INC);
            }
            else if (g_StyleMenuIndex == 3)
            {
                bool toMandy = g_StyleTargetMandy && g_MandyEngine.IsCompanionAlive();
                Ped targetPed = ResolveStyleTargetPed(me);
                PlayMenuSfx(sado_sfx::SFX_OFF);
                int cat = std::clamp(g_StyleCatIndex, 0, static_cast<int>(sado_style::SCAT_COUNT) - 1);
                if (cat == sado_style::SCAT_HAIR_COLOR)
                {
                    if (toMandy)
                    {
                        g_MandyActiveHairColorHash = 0;
                        g_MandyHairColorApplyNow = false;
                        ShowToast("[SadoMOD v2] MANDY SAÇ RENGİ KİLİDİ SIFIRLANDI!", 0x38BDF8FFu);
                    }
                    else
                    {
                        g_ActiveHairColorHash = 0;
                        g_HairColorApplyNow = false;
                        ShowToast("[SadoMOD v2] SAÇ RENGİ KİLİDİ SIFIRLANDI!", 0x38BDF8FFu);
                    }
                }
                else if (cat == sado_style::SCAT_BEARD)
                {
                    g_PendingRemoveCatTargetPed = targetPed;
                    g_PendingRemoveCatHash = sado_style::kCatBeard;
                    ShowToast(toMandy ? "[SadoMOD v2] MANDY • TEMİZ TIRAŞ UYGULANIYOR..." : "[SadoMOD v2] TEMİZ TIRAŞ UYGULANIYOR...", 0x38BDF8FFu);
                }
                else if (cat == sado_style::SCAT_SHADES)
                {
                    g_PendingRemoveCatTargetPed = targetPed;
                    g_PendingRemoveCatHash = sado_style::kCatShades;
                    ShowToast(toMandy ? "[SadoMOD v2] MANDY • GÜNEŞ GÖZLÜĞÜ ÇIKARILIYOR..." : "[SadoMOD v2] GÜNEŞ GÖZLÜĞÜ ÇIKARILIYOR...", 0x38BDF8FFu);
                }
                else if (cat == sado_style::SCAT_ACCESSORY)
                {
                    g_PendingRemoveCatTargetPed = targetPed;
                    g_PendingRemoveAccessories = true;
                    ShowToast(toMandy ? "[SadoMOD v2] MANDY • ŞAPKA VE SAAT ÇIKARILIYOR..." : "[SadoMOD v2] ŞAPKA VE SAAT ÇIKARILIYOR...", 0x38BDF8FFu);
                }
                else
                {
                    if (toMandy)
                    {
                        g_MandyActiveHairColorHash = 0;
                        g_MandyHairColorApplyNow = false;
                    }
                    else
                    {
                        g_ActiveHairColorHash = 0;
                    }
                    g_SuitActiveTargetPed = targetPed;
                    g_SuitEngine.RequestReset();
                    ShowToast(toMandy ? "[SadoMOD v2] MANDY ORİJİNAL GÖRÜNÜME DÖNÜYOR..." : "[SadoMOD v2] ORİJİNAL GÖRÜNÜME DÖNÜLÜYOR...", 0x38BDF8FFu);
                }
            }
            else
            {
                int listIdx = g_StyleMenuIndex - kStyleHeaderRows;
                if (listIdx >= 0 && listIdx < static_cast<int>(g_StyleVisibleIndices.size()))
                {
                    bool toMandy = g_StyleTargetMandy && g_MandyEngine.IsCompanionAlive();
                    const char* who = toMandy ? "MANDY • " : "";
                    PlayMenuSfx(sado_sfx::SFX_ON);
                    int itemIdx = g_StyleVisibleIndices[listIdx];
                    if (itemIdx >= 0 && itemIdx < sado_style::kStyleItemCount)
                    {
                        const auto& it = sado_style::kStyleItems[itemIdx];
                        if (it.category == sado_style::SCAT_HAIR_COLOR)
                        {
                            if (toMandy)
                            {
                                g_MandyActiveHairColorHash = it.itemHash;
                                g_MandyHairColorApplyNow = true;
                            }
                            else
                            {
                                g_ActiveHairColorHash = it.itemHash;
                                g_HairColorApplyNow = true;
                            }
                            char msg[192] = {};
                            std::snprintf(msg, sizeof(msg), "[SadoMOD v2] %sSAÇ RENGİ UYGULANIYOR: %s", who, it.trName);
                            ShowToast(msg, 0xF472B6FFu);
                        }
                        else
                        {
                            g_SuitActiveTargetPed = ResolveStyleTargetPed(me);
                            g_SuitEngine.QueueItem(it.itemHash);
                            char msg[192] = {};
                            std::snprintf(msg, sizeof(msg), "[SadoMOD v2] %sSTİL UYGULANIYOR: %s", who, it.trName);
                            ShowToast(msg, 0x00E599FFu);
                        }
                    }
                }
            }
        }
    }

    void HandleAllInputs(int playerIdx, const Ped& me, double now)
    {
        PollAsyncFallbackKeys();

        // Hizli kisayollar (Vodka F9/F10 ve MFG F11 tuslarindan tamamen ayri)
        int menuVk = CurrentMenuToggleVk();

        // SadoMOD kisayol tuslarini her karede Vodka'dan koru!
        // NOT: Vodka'da F6 cursor lock (fareyi kilitler) oldugu icin Ucma Modu F2'ye alindi; F6'ya dokunulmuyor.
        blockGameKey(menuVk);
        blockGameKey(VK_F2);
        blockGameKey(VK_F3);
        blockGameKey(VK_F4);
        blockGameKey(VK_F7);
        blockGameKey(VK_F8);

        if (ConsumeKeyJustPressed(menuVk))
        {
            g_MenuOpen = !g_MenuOpen;
            PlayMenuSfx(g_MenuOpen ? sado_sfx::SFX_ON : sado_sfx::SFX_OFF);
            if (!g_MenuOpen)
            {
                g_SubMenu = SUB_NONE;
                g_ModernSidebarFocus = false;
                g_ModernMouseInit = false;
                g_BlockCloseKeysUntil = now + 0.30;
            }
            else
            {
                blockGameKey(menuVk);
                g_ModernSidebarFocus = false;
                g_ModernMouseInit = false;
                if (g_UiThemeMode >= 1)
                    SwitchToModernCategory(g_ModernCatIndex, me);
            }
            return;
        }
        if (ConsumeKeyJustPressed(VK_F2))
        {
            if (g_FlyModeEnabled)
            {
                g_FlyModeEnabled = false;
                ReleaseFlyEntity(me);
            }
            bool wantOn = !g_SadoNoclip.Enabled();
            if (g_SadoNoclip.SetEnabled(wantOn))
            {
                PlayMenuSfx(wantOn ? sado_sfx::SFX_ON : sado_sfx::SFX_OFF);
                ShowToast(wantOn
                    ? "[SadoMOD] SERBEST UÇUŞ (NOCLIP): AÇIK • WASD / Space / Ctrl • F2: Kapat"
                    : "[SadoMOD] SERBEST UÇUŞ (NOCLIP): KAPALI",
                    wantOn ? 0x2EE88AFFu : 0xFBBF24FFu, 3.8);
            }
            else
            {
                PlayMenuSfx(sado_sfx::SFX_OFF);
                ShowToast("[SadoMOD] SERBEST UÇUŞ AÇILAMADI!", 0xFF5A5AFFu);
            }
        }
        if (ConsumeKeyJustPressed(VK_F3))
        {
            g_EspEnabled = !g_EspEnabled;
            SaveSettings();
            PlayMenuSfx(g_EspEnabled ? sado_sfx::SFX_ON : sado_sfx::SFX_OFF);
            ShowToast(g_EspEnabled ? "[SadoMOD] DÜŞMAN İŞARETÇİ: AÇIK" : "[SadoMOD] DÜŞMAN İŞARETÇİ: KAPALI",
                      g_EspEnabled ? 0x00FF5FFFu : 0xFF5A5AFFu);
        }
        if (ConsumeKeyJustPressed(VK_F4))
        {
            bool wantOn = !g_FirstPersonEnabled;
            if (SetFirstPersonCamera(me, wantOn, true))
                PlayMenuSfx(wantOn ? sado_sfx::SFX_ON : sado_sfx::SFX_OFF);
            else
                PlayMenuSfx(sado_sfx::SFX_OFF);
        }
        if (ConsumeKeyJustPressed(VK_F7))
        {
            g_CrosshairStyle = (g_CrosshairStyle + 1) % 6;
            SaveSettings();
            PlayMenuSfx((g_CrosshairStyle == 5) ? sado_sfx::SFX_OFF : sado_sfx::SFX_INC);
            static const char* const st[] = { "DAİRE", "ARTI (+)", "DAİRE + ARTI", "NOKTA + DAİRE", "T-NİŞANGAH", "KAPALI" };
            char msg[112] = {};
            std::snprintf(msg, sizeof(msg), "[SadoMOD] NİŞANGAH: %s  (F7: Değiştir)", st[g_CrosshairStyle]);
            ShowToast(msg, (g_CrosshairStyle == 5) ? 0xFBBF24FFu : 0x00FF5FFFu);
        }
        if (ConsumeKeyJustPressed(VK_F8))
        {
            if (g_DaylightLockEnabled)
            {
                g_DaylightLockEnabled = false;
                ApplyDaylightLock(false);
            }
            g_WeatherIndex = (g_WeatherIndex + 1) % kWeatherPresetCount;
            ApplyWeatherByIndex(g_WeatherIndex, false);
            SaveSettings();
            PlayMenuSfx(sado_sfx::SFX_INC);
            char msg[144] = {};
            std::snprintf(msg, sizeof(msg), "[SadoMOD] HAVA DURUMU (%d/%d): %s  (F8: Değiştir)",
                          g_WeatherIndex + 1, kWeatherPresetCount, kWeatherPresets[g_WeatherIndex].trLabel);
            ShowToast(msg, 0x38BDF8FFu, 2.8);
        }

        if (!g_MenuOpen)
        {
            if (now < g_BlockCloseKeysUntil)
            {
                blockGameKey(menuVk);
                blockGameKey(VK_ESCAPE);
                blockGameKey(VK_BACK);
                blockGameInput(VH_BLOCK_PAD_NAV | VH_BLOCK_MOUSE);
            }
            return;
        }

        // Menu acikken oyun kontrollerini, telefonu ve Menu/ESC tuslarini engelle
        blockGameInput(VH_BLOCK_KEYBOARD | VH_BLOCK_PAD_NAV | VH_BLOCK_MOUSE_POINTER);
        blockGameKey(menuVk);
        blockGameKey(VK_ESCAPE);
        blockGameKey(VK_BACK);

        // Modern Arayuzler (1=Yan Menu, 2=Ust Sekmeli, 3=Sag Kenar): Sekme gecisi, Fare & Odak
        if (g_UiThemeMode >= 1)
        {
            if (g_SubMenu == SUB_NONE)
                SwitchToModernCategory(g_ModernCatIndex, me);

            // ESC modern arayuzde menuyu dogrudan kapatir
            if (ConsumeKeyJustPressed(VK_ESCAPE))
            {
                PlayMenuSfx(sado_sfx::SFX_OFF);
                g_MenuOpen = false;
                g_SubMenu = SUB_NONE;
                g_ModernSidebarFocus = false;
                g_ModernMouseInit = false;
                g_BlockCloseKeysUntil = now + 0.30;
                return;
            }

            // Tab / PageUp / PageDown / LB / RB ile aninda kategori degistir
            if (ConsumeKeyJustPressed(VK_TAB))
            {
                bool shiftHeld = ((GetAsyncKeyState(VK_SHIFT) & 0x8000) != 0);
                SwitchToModernCategory(g_ModernCatIndex + (shiftHeld ? -1 : 1), me);
                g_ModernSidebarFocus = false;
                PlayMenuSfx(sado_sfx::SFX_TAB);
                return;
            }
            if (ConsumeKeyJustPressed(VK_NEXT) || ConsumeKeyJustPressed(VK_GAMEPAD_RIGHT_SHOULDER))
            {
                SwitchToModernCategory(g_ModernCatIndex + 1, me);
                g_ModernSidebarFocus = false;
                PlayMenuSfx(sado_sfx::SFX_TAB);
                return;
            }
            if (ConsumeKeyJustPressed(VK_PRIOR) || ConsumeKeyJustPressed(VK_GAMEPAD_LEFT_SHOULDER))
            {
                SwitchToModernCategory(g_ModernCatIndex - 1, me);
                g_ModernSidebarFocus = false;
                PlayMenuSfx(sado_sfx::SFX_TAB);
                return;
            }

            // Fare destegi: tum modern stillerde (Yan Menu / Ust Sekme / Sag Kenar) birebir hit-test
            VhMouse ms{};
            ms.size = sizeof(VhMouse);
            if (getMouseState(&ms) != FALSE && ms.inside != FALSE)
            {
                if (!g_ModernMouseInit)
                {
                    g_ModernPrevMouseX = ms.x;
                    g_ModernPrevMouseY = ms.y;
                    g_ModernPrevMouseBtns = ms.buttons;
                    g_ModernPrevMouseWheel = ms.wheel;
                    g_ModernMouseInit = true;
                }
                else
                {
                    bool moved = (std::fabs(ms.x - g_ModernPrevMouseX) > 0.0004f) ||
                                 (std::fabs(ms.y - g_ModernPrevMouseY) > 0.0004f);
                    bool leftClick  = ((ms.buttons & 1u) != 0) && ((g_ModernPrevMouseBtns & 1u) == 0);
                    bool rightClick = ((ms.buttons & 2u) != 0) && ((g_ModernPrevMouseBtns & 2u) == 0);
                    int32_t dWheel = ms.wheel - g_ModernPrevMouseWheel;
                    int wheelSteps = dWheel / 120;
                    g_ModernPrevMouseX = ms.x;
                    g_ModernPrevMouseY = ms.y;
                    g_ModernPrevMouseBtns = ms.buttons;
                    if (wheelSteps != 0)
                        g_ModernPrevMouseWheel += wheelSteps * 120;

                    ModernUiLayout L = ComputeModernLayout();

                    // Sag ust 'X' kapatma tusu
                    if (leftClick && ms.x >= L.closeX && ms.x <= (L.closeX + L.closeW) &&
                        ms.y >= L.closeY && ms.y <= (L.closeY + L.closeH))
                    {
                        PlayMenuSfx(sado_sfx::SFX_OFF);
                        g_MenuOpen = false;
                        g_SubMenu = SUB_NONE;
                        g_ModernSidebarFocus = false;
                        g_ModernMouseInit = false;
                        g_BlockCloseKeysUntil = now + 0.30;
                        return;
                    }

                    // Ust bar Sol / Orta / Sag hizli konum butonlari
                    if (leftClick)
                    {
                        static const char* const kPosToasts[3] = {
                            "[SadoMOD] MENÜ KONUMU: SOL KENAR",
                            "[SadoMOD] MENÜ KONUMU: ORTA",
                            "[SadoMOD] MENÜ KONUMU: SAĞ KENAR"
                        };
                        for (int pi = 0; pi < 3; ++pi)
                        {
                            const RectF& pr = L.posBtns[pi];
                            if (ms.x >= pr.x && ms.x <= (pr.x + pr.w) && ms.y >= pr.y && ms.y <= (pr.y + pr.h))
                            {
                                if (g_UiMenuPosIndex != pi)
                                {
                                    g_UiMenuPosIndex = pi;
                                    SaveSettings();
                                    PlayMenuSfx(sado_sfx::SFX_TAB);
                                    ShowToast(kPosToasts[pi], ComputeUiPalette().accentCol, 2.0);
                                }
                                return;
                            }
                        }
                    }

                    // Kategori sekmesine tiklama (dikey veya yatay)
                    if (leftClick)
                    {
                        for (int ti = 0; ti < kModernCatCount; ++ti)
                        {
                            const RectF& r = L.tabRects[ti];
                            if (ms.x >= r.x && ms.x <= (r.x + r.w) && ms.y >= r.y && ms.y <= (r.y + r.h))
                            {
                                SwitchToModernCategory(ti, me);
                                g_ModernSidebarFocus = false;
                                PlayMenuSfx(sado_sfx::SFX_TAB);
                                return;
                            }
                        }
                    }

                    // Icerik paneli hover / tiklama / tekerlek
                    int totalItems = 0;
                    int* idxPtr = nullptr;
                    int* scrollPtr = nullptr;
                    GetActiveSubMenuStats(totalItems, idxPtr, scrollPtr);
                    if (idxPtr && scrollPtr && ms.x >= L.contentX && ms.x <= (L.contentX + L.contentW) &&
                        ms.y >= L.listY && ms.y <= (L.listY + L.listH))
                    {
                        bool wheeled = false;
                        if (wheelSteps > 0)
                        {
                            wheeled = true;
                            int prevIdx = *idxPtr;
                            *idxPtr = std::max(0, *idxPtr - wheelSteps);
                            ClampMenuScroll(*idxPtr, *scrollPtr, totalItems);
                            if (*idxPtr != prevIdx && g_UiWheelSoundsEnabled)
                                PlayMenuSfx(sado_sfx::SFX_WHEEL_UP);
                        }
                        else if (wheelSteps < 0)
                        {
                            wheeled = true;
                            int prevIdx = *idxPtr;
                            *idxPtr = std::min(totalItems - 1, *idxPtr - wheelSteps);
                            ClampMenuScroll(*idxPtr, *scrollPtr, totalItems);
                            if (*idxPtr != prevIdx && g_UiWheelSoundsEnabled)
                                PlayMenuSfx(sado_sfx::SFX_WHEEL_DOWN);
                        }

                        int slot = static_cast<int>((ms.y - L.listY) / L.rowH);
                        int hitIdx = *scrollPtr + slot;
                        if (slot >= 0 && slot < L.visSlots && hitIdx >= 0 && hitIdx < totalItems)
                        {
                            if ((!wheeled && moved) || leftClick || rightClick)
                            {
                                g_ModernSidebarFocus = false;
                                *idxPtr = hitIdx;
                                ClampMenuScroll(*idxPtr, *scrollPtr, totalItems);
                            }
                            if (leftClick)
                                g_KeyJustPressed[VK_RETURN].store(true, std::memory_order_release);
                            else if (rightClick)
                                g_KeyJustPressed[VK_LEFT].store(true, std::memory_order_release);
                        }
                    }
                }
            }

            // Kategori cubugu klavye/gamepad odagi aktifken (yatay veya dikey)
            if (g_ModernSidebarFocus)
            {
                bool horiz = (g_UiThemeMode == 2);
                if (ConsumeKeyJustPressed(VK_BACK) || ConsumeKeyJustPressed(VK_NUMPAD0) || ConsumeKeyJustPressed(VK_GAMEPAD_B))
                {
                    PlayMenuSfx(sado_sfx::SFX_OFF);
                    g_MenuOpen = false;
                    g_SubMenu = SUB_NONE;
                    g_ModernSidebarFocus = false;
                    g_ModernMouseInit = false;
                    g_BlockCloseKeysUntil = now + 0.30;
                    return;
                }
                bool prevTab = horiz
                    ? (ConsumeKeyJustPressed(VK_LEFT) || ConsumeKeyJustPressed(VK_NUMPAD4) || ConsumeKeyJustPressed(VK_GAMEPAD_DPAD_LEFT))
                    : (ConsumeKeyJustPressed(VK_UP)   || ConsumeKeyJustPressed(VK_NUMPAD8) || ConsumeKeyJustPressed(VK_GAMEPAD_DPAD_UP));
                bool nextTab = horiz
                    ? (ConsumeKeyJustPressed(VK_RIGHT) || ConsumeKeyJustPressed(VK_NUMPAD6) || ConsumeKeyJustPressed(VK_GAMEPAD_DPAD_RIGHT))
                    : (ConsumeKeyJustPressed(VK_DOWN)  || ConsumeKeyJustPressed(VK_NUMPAD2) || ConsumeKeyJustPressed(VK_GAMEPAD_DPAD_DOWN));
                bool enterContent = horiz
                    ? (ConsumeKeyJustPressed(VK_DOWN)  || ConsumeKeyJustPressed(VK_NUMPAD2) || ConsumeKeyJustPressed(VK_RETURN) || ConsumeKeyJustPressed(VK_NUMPAD5) || ConsumeKeyJustPressed(VK_GAMEPAD_A) || ConsumeKeyJustPressed(VK_GAMEPAD_DPAD_DOWN))
                    : (ConsumeKeyJustPressed(VK_RIGHT) || ConsumeKeyJustPressed(VK_NUMPAD6) || ConsumeKeyJustPressed(VK_RETURN) || ConsumeKeyJustPressed(VK_NUMPAD5) || ConsumeKeyJustPressed(VK_GAMEPAD_A) || ConsumeKeyJustPressed(VK_GAMEPAD_DPAD_RIGHT));

                if (prevTab)
                {
                    SwitchToModernCategory(g_ModernCatIndex - 1, me);
                    PlayMenuSfx(sado_sfx::SFX_TAB);
                    return;
                }
                if (nextTab)
                {
                    SwitchToModernCategory(g_ModernCatIndex + 1, me);
                    PlayMenuSfx(sado_sfx::SFX_TAB);
                    return;
                }
                if (enterContent)
                {
                    g_ModernSidebarFocus = false;
                    PlayMenuSfx(sado_sfx::SFX_TAB);
                    return;
                }
                return;
            }
        }

        if (g_SubMenu == SUB_VEHICLE_SPAWNER)
        {
            HandleVehicleSubMenuInputs(now);
            if (g_UiThemeMode >= 1 && g_SubMenu == SUB_NONE)
            {
                g_SubMenu = SUB_VEHICLE_SPAWNER;
                g_ModernSidebarFocus = true;
            }
            return;
        }
        if (g_SubMenu == SUB_TELEPORT_PLACES)
        {
            HandleLocationSubMenuInputs(me);
            if (g_UiThemeMode >= 1 && g_SubMenu == SUB_NONE)
            {
                g_SubMenu = SUB_TELEPORT_PLACES;
                g_ModernSidebarFocus = true;
            }
            return;
        }
        if (g_SubMenu == SUB_WEATHER_CONDITIONS)
        {
            HandleSimpleSubMenuInputs(g_WeatherMenuIndex, g_WeatherMenuScroll, kWeatherMenuItemCount,
                [&](int i, int d) { ActivateWeatherMenuItem(i, d, me, now); });
            if (g_UiThemeMode >= 1 && g_SubMenu == SUB_NONE)
            {
                g_SubMenu = SUB_WEATHER_CONDITIONS;
                g_ModernSidebarFocus = true;
            }
            return;
        }
        if (g_SubMenu == SUB_PLAYER_COMBAT)
        {
            HandleSimpleSubMenuInputs(g_PlayerMenuIndex, g_PlayerMenuScroll, kPlayerMenuItemCount,
                [&](int i, int d) { ActivatePlayerMenuItem(i, d, playerIdx, me); });
            if (g_UiThemeMode >= 1 && g_SubMenu == SUB_NONE)
            {
                g_SubMenu = SUB_PLAYER_COMBAT;
                g_ModernSidebarFocus = true;
            }
            return;
        }
        if (g_SubMenu == SUB_VISUAL_ASSIST)
        {
            HandleSimpleSubMenuInputs(g_VisualMenuIndex, g_VisualMenuScroll, kVisualMenuItemCount,
                [&](int i, int d) { ActivateVisualMenuItem(i, d); });
            if (g_UiThemeMode >= 1 && g_SubMenu == SUB_NONE)
            {
                g_SubMenu = SUB_VISUAL_ASSIST;
                g_ModernSidebarFocus = true;
            }
            return;
        }
        if (g_SubMenu == SUB_FLY_MODE)
        {
            HandleSimpleSubMenuInputs(g_FlyMenuIndex, g_FlyMenuScroll, kFlyMenuItemCount,
                [&](int i, int d) { ActivateFlyMenuItem(i, d, me); });
            if (g_UiThemeMode >= 1 && g_SubMenu == SUB_NONE)
            {
                g_SubMenu = SUB_FLY_MODE;
                g_ModernSidebarFocus = true;
            }
            return;
        }
        if (g_SubMenu == SUB_STORY_MISSIONS)
        {
            HandleMissionSubMenuInputs();
            if (g_UiThemeMode >= 1 && g_SubMenu == SUB_NONE)
            {
                g_SubMenu = SUB_STORY_MISSIONS;
                g_ModernSidebarFocus = true;
            }
            return;
        }
        if (g_SubMenu == SUB_WEAPONS_MENU)
        {
            HandleWeaponSubMenuInputs(me);
            if (g_UiThemeMode >= 1 && g_SubMenu == SUB_NONE)
            {
                g_SubMenu = SUB_WEAPONS_MENU;
                g_ModernSidebarFocus = true;
            }
            return;
        }
        if (g_SubMenu == SUB_BODY_SHAPE)
        {
            HandleSimpleSubMenuInputs(g_BodyMenuIndex, g_BodyMenuScroll, kBodyShapeMenuItemCount,
                [&](int i, int d) { ActivateBodyShapeMenuItem(i, d); });
            if (g_UiThemeMode >= 1 && g_SubMenu == SUB_NONE)
            {
                g_SubMenu = SUB_BODY_SHAPE;
                g_ModernSidebarFocus = true;
            }
            return;
        }
        if (g_SubMenu == SUB_SUITS_MENU)
        {
            HandleSuitSubMenuInputs(me);
            if (g_UiThemeMode >= 1 && g_SubMenu == SUB_NONE)
            {
                g_SubMenu = SUB_SUITS_MENU;
                g_ModernSidebarFocus = true;
            }
            return;
        }
        if (g_SubMenu == SUB_STYLE_MENU)
        {
            HandleStyleSubMenuInputs(me);
            if (g_UiThemeMode >= 1 && g_SubMenu == SUB_NONE)
            {
                g_SubMenu = SUB_STYLE_MENU;
                g_ModernSidebarFocus = true;
            }
            return;
        }
        if (g_SubMenu == SUB_SETTINGS_MENU)
        {
            HandleSimpleSubMenuInputs(g_SettingsMenuIndex, g_SettingsMenuScroll, kSettingsMenuItemCount,
                [&](int i, int d) { ActivateSettingsMenuItem(i, d); });
            if (g_UiThemeMode >= 1 && g_SubMenu == SUB_NONE)
            {
                g_SubMenu = SUB_SETTINGS_MENU;
                g_ModernSidebarFocus = true;
            }
            return;
        }

        if (ConsumeKeyJustPressed(VK_ESCAPE) || ConsumeKeyJustPressed(VK_BACK) ||
            ConsumeKeyJustPressed(VK_NUMPAD0) || ConsumeKeyJustPressed(VK_GAMEPAD_B))
        {
            PlayMenuSfx(sado_sfx::SFX_OFF);
            g_MenuOpen = false;
            g_SubMenu = SUB_NONE;
            g_BlockCloseKeysUntil = now + 0.30;
            return;
        }

        if (ConsumeKeyJustPressed(VK_UP) || ConsumeKeyJustPressed(VK_NUMPAD8) || ConsumeKeyJustPressed(VK_GAMEPAD_DPAD_UP))
        {
            g_MenuIndex = (g_MenuIndex - 1 + kMenuItemCount) % kMenuItemCount;
            ClampMenuScroll(g_MenuIndex, g_MenuScrollOffset, kMenuItemCount);
            PlayMenuSfx(sado_sfx::SFX_TAB);
        }
        else if (ConsumeKeyJustPressed(VK_DOWN) || ConsumeKeyJustPressed(VK_NUMPAD2) || ConsumeKeyJustPressed(VK_GAMEPAD_DPAD_DOWN))
        {
            g_MenuIndex = (g_MenuIndex + 1) % kMenuItemCount;
            ClampMenuScroll(g_MenuIndex, g_MenuScrollOffset, kMenuItemCount);
            PlayMenuSfx(sado_sfx::SFX_TAB);
        }
        else if (ConsumeKeyJustPressed(VK_RETURN) || ConsumeKeyJustPressed(VK_NUMPAD5) ||
                 ConsumeKeyJustPressed(VK_RIGHT)  || ConsumeKeyJustPressed(VK_NUMPAD6) ||
                 ConsumeKeyJustPressed(VK_GAMEPAD_A) || ConsumeKeyJustPressed(VK_GAMEPAD_DPAD_RIGHT))
        {
            PlayMenuSfx(sado_sfx::SFX_TAB);
            ActivateMenuItem(g_MenuIndex, 1, playerIdx, me);
        }
        else if (ConsumeKeyJustPressed(VK_LEFT) || ConsumeKeyJustPressed(VK_NUMPAD4) || ConsumeKeyJustPressed(VK_GAMEPAD_DPAD_LEFT))
        {
            ActivateMenuItem(g_MenuIndex, -1, playerIdx, me);
        }
    }

    // ---- Ana Dongu & Temizlik ----
    void UpdateTick()
    {
        if (g_Unloading)
            return;

        UpdateWindowMetrics();
        float dt = FrameDeltaSeconds();
        double now = NowSeconds();
        if (g_StartTime == 0.0)
            g_StartTime = now;

        int playerIdx = PLAYER::GET_PLAYER_INDEX();
        Ped me = PLAYER::PLAYER_PED_ID();
        if (!SafeExists(me))
            return;

        if (!g_WelcomeShown && !CAM::IS_SCREEN_FADED_OUT() && (now - g_StartTime) >= 2.0)
        {
            g_WelcomeShown = true;
            char welcomeBuf[160] = {};
            std::snprintf(welcomeBuf, sizeof(welcomeBuf),
                "SADOMOD v2 AKTİF! MENÜ: %s  |  UÇMA: F2  |  DÜŞMAN: F3  |  GÜNDÜZ: F8",
                CurrentMenuToggleKeyName());
            ShowToast(welcomeBuf, 0x00FF5FFFu, 4.5);
        }

        HandleAllInputs(playerIdx, me, now);

        if (g_PendingSpawnVehIdx >= 0)
        {
            int spawnIdx = g_PendingSpawnVehIdx;
            g_PendingSpawnVehIdx = -1;
            SpawnSelectedVehicleFiber(spawnIdx, me);
        }
        if (g_PendingTeleportCoords)
        {
            g_PendingTeleportCoords = false;
            TeleportToCoordsFiber(g_PendingTpX, g_PendingTpY, g_PendingTpZ, g_PendingTpLabel);
        }
        if (g_PendingTpNearestTransit)
        {
            g_PendingTpNearestTransit = false;
            TeleportToNearestTransitFiber(me);
        }
        if (g_ReplayToastPending.exchange(false, std::memory_order_acq_rel))
        {
            std::lock_guard<std::mutex> lk(g_ReplayToastMutex);
            ShowToast(g_ReplayToastMsg, g_ReplayToastCol, g_ReplayToastSec);
        }

        if (g_PendingFlowRefresh)
        {
            g_PendingFlowRefresh = false;
            RefreshStoryFlowFiber(true);
        }
        if (g_PendingMissionIdx >= 0)
        {
            int mIdx = g_PendingMissionIdx;
            int mAct = g_PendingMissionAction;
            g_PendingMissionIdx = -1;
            g_PendingMissionAction = -1;
            ExecutePendingMissionActionFiber(mIdx, mAct);
        }

        if (g_PendingDropWeapon)
        {
            g_PendingDropWeapon = false;
            DropCurrentWeaponFiber(me);
        }
        if (g_PendingGiveWeaponIdx >= 0)
        {
            int wIdx = g_PendingGiveWeaponIdx;
            g_PendingGiveWeaponIdx = -1;
            GiveOrEquipWeaponFiber(wIdx, me);
        }

        if (g_PendingClearBodyguards)
        {
            g_PendingClearBodyguards = false;
            DismissAllBodyguards(true);
        }
        if (g_PendingSpawnBodyguard)
        {
            g_PendingSpawnBodyguard = false;
            SpawnArmedBodyguardFiber(me);
        }
        if (g_PendingReequipBodyguards)
        {
            g_PendingReequipBodyguards = false;
            ReequipAllBodyguardsFiber();
        }
        MaintainBodyguardsTick(playerIdx, me, now);
        MaintainMandyConvoyFiber(me, now);

        if (g_PendingDismissMandy)
        {
            g_PendingDismissMandy = false;
            g_MandyEquippedWepHash = 0u;
            g_MandyCombatTarget = {};
            g_MandyEngine.companionInCombat = false;
            g_MandyInActionStance = false;
            g_MandyWeaponReadyUntil = 0.0;
            g_MandyNaturalRelGroup = 0u;
            g_MandyRelCachedPed = {};
            CleanupMandyConvoyVehicle();
            if (g_MandyEngine.DismissCompanion())
                ShowToast("[SadoMOD v2] MANDY GÖNDERİLDİ.", 0xFBBF24FFu);
            else
                ShowToast("[SadoMOD v2] YANINIZDA ÇAĞRILMIŞ MANDY YOK.", 0x94A3B8FFu);
        }
        if (g_PendingSpawnMandy)
        {
            g_PendingSpawnMandy = false;
            uint64_t mBase = 0;
            size_t mSize = 0;
            GetBuild1021GameImageCached(mBase, mSize);
            int res = g_MandyEngine.SpawnOrSummonCompanionFiber(me, mBase, mSize);
            if (res == 1 || res == 2)
            {
                g_MandyCombatTarget = {};
                g_MandyEngine.companionInCombat = false;
                g_MandyInActionStance = false;
                g_MandyWeaponReadyUntil = 0.0;
                g_MandyPulledToCover = false;
                if (g_MandyEngine.IsCompanionAlive())
                {
                    Ped mp = g_MandyEngine.companionPed;
                    uint32_t myRel = PED::GET_PED_RELATIONSHIP_GROUP_HASH(me);
                    uint32_t myDefRel = PED::GET_PED_RELATIONSHIP_GROUP_DEFAULT_HASH(me);
                    uint32_t allyRel = EnsureGuardAllyRelGroup(myRel, myDefRel);
                    if (allyRel != 0u)
                    {
                        PED::SET_PED_RELATIONSHIP_GROUP_HASH(mp, allyRel);
                        PED::SET_PED_RELATIONSHIP_GROUP_DEFAULT_HASH(mp, allyRel);
                        ENTITY::SET_ENTITY_CAN_BE_DAMAGED_BY_RELATIONSHIP_GROUP(mp, FALSE, allyRel);
                        ENTITY::SET_ENTITY_CAN_BE_DAMAGED_BY_RELATIONSHIP_GROUP(me, FALSE, allyRel);
                    }
                    if (myRel != 0u)
                        ENTITY::SET_ENTITY_CAN_BE_DAMAGED_BY_RELATIONSHIP_GROUP(mp, FALSE, myRel);
                    ApplyMandyGodMode(mp, g_MandyGodModeEnabled);
                    if (g_MandyWeaponIdx > 0)
                        EquipOrDisarmMandyFiber(false);
                }
                if (res == 1)
                {
                    if (g_MandyWeaponIdx > 0)
                    {
                        char msg[180] = {};
                        std::snprintf(msg, sizeof(msg), "[SadoMOD v2] MANDY YANINIZA ÇAĞRILDI! (%s)",
                            kGuardWepNames[std::clamp(g_MandyWeaponIdx - 1, 0, kGuardWeaponCount - 1)]);
                        ShowToast(msg, 0xF472B6FFu, 3.2);
                    }
                    else
                        ShowToast("[SadoMOD v2] MANDY YANINIZA ÇAĞRILDI!", 0xF472B6FFu, 3.0);
                }
                else
                {
                    ShowToast("[SadoMOD v2] MANDY YANINIZA GETİRİLDİ!", 0xF472B6FFu, 2.5);
                }
            }
            else
                ShowToast("[SadoMOD v2] MANDY ÇAĞRILAMADI (Model yüklenemedi).", 0xFF5A5AFFu);
        }
        if (g_PendingReequipMandy)
        {
            g_PendingReequipMandy = false;
            EquipOrDisarmMandyFiber(true);
        }
        if (g_PendingMandyTransform != 0)
        {
            int act = g_PendingMandyTransform;
            g_PendingMandyTransform = 0;
            uint64_t mBase = 0;
            size_t mSize = 0;
            GetBuild1021GameImageCached(mBase, mSize);
            if (act == 1)
            {
                std::vector<uint32_t> wepHashes;
                wepHashes.reserve(sizeof(kGta6Weapons) / sizeof(kGta6Weapons[0]));
                for (const auto& w : kGta6Weapons) wepHashes.push_back(w.hash);
                if (g_MandyEngine.TransformToMandyFiber(playerIdx, mBase, mSize, wepHashes.data(), wepHashes.size(), now))
                {
                    me = PLAYER::PLAYER_PED_ID();
                    g_CachedIsMandy = true;
                    g_SuitDetectedGender = sado_suits::GENDER_FEMALE;
                    g_BodyEditChar = 0;
                    RebuildSuitList(me);
                    RebuildStyleList(me);
                    if (g_GodModeEnabled)
                        ApplyGodModeTick(me, true, true, now);
                    if (g_BodyShapeEnabled)
                        g_BodyShapeEngine.ForceMetaResync();
                    ShowToast("[SadoMOD v2] MANDY'YE DÖNÜŞÜLDÜ! (Kıyafet, Stil ve Vücut ayarları aktif)", 0xF472B6FFu, 3.5);
                }
                else
                {
                    ShowToast("[SadoMOD v2] MANDY'YE DÖNÜŞÜLEMEDİ!", 0xFF5A5AFFu);
                }
            }
            else if (act == 2)
            {
                int mode = std::clamp(g_MandyReturnCharMode, 0, 2);
                if (g_MandyEngine.RestoreOrSwitchStoryCharFiber(playerIdx, mode, now))
                {
                    me = PLAYER::PLAYER_PED_ID();
                    g_CachedIsMandy = g_MandyEngine.IsPlayingAsMandy(me);
                    int det = (mBase && mSize) ? sado_suits::DetectPlayerGenderSeh(mBase, mSize, me) : -1;
                    if (det >= 0) g_SuitDetectedGender = det;
                    g_BodyEditChar = (g_SuitDetectedGender == sado_suits::GENDER_FEMALE) ? 0 : 1;
                    RebuildSuitList(me);
                    RebuildStyleList(me);
                    if (g_GodModeEnabled)
                        ApplyGodModeTick(me, true, true, now);
                    if (g_BodyShapeEnabled)
                        g_BodyShapeEngine.ForceMetaResync();
                    const char* chName = (g_SuitDetectedGender == sado_suits::GENDER_FEMALE) ? "LUCIA" : "JASON";
                    char msg[128] = {};
                    std::snprintf(msg, sizeof(msg), "[SadoMOD v2] %s KARAKTERİNE DÖNÜLDÜ!", chName);
                    ShowToast(msg, 0x2EE88AFFu, 3.0);
                }
                else
                {
                    ShowToast("[SadoMOD v2] ANA KARAKTERE DÖNÜLEMEDİ!", 0xFF5A5AFFu);
                }
            }
        }
        g_MandyEngine.Tick(me, now);
        g_CachedIsMandy = g_MandyEngine.IsPlayingAsMandy(me);

        if (g_PendingMoneyOp != 0)
        {
            int op = g_PendingMoneyOp;
            g_PendingMoneyOp = 0;
            ExecutePendingMoneyOpFiber(op);
            g_LastMoneyRefreshTime = now;
        }
        else if (g_MenuOpen && g_SubMenu == SUB_PLAYER_COMBAT && (now - g_LastMoneyRefreshTime) >= 1.0)
        {
            g_LastMoneyRefreshTime = now;
            RefreshMoneyBalancesFiber();
        }

        if (g_PendingRemoveCatHash != 0 || g_PendingRemoveAccessories)
        {
            uint64_t sBase = 0;
            size_t sSize = 0;
            if (GetBuild1021GameImageCached(sBase, sSize))
            {
                Ped rmTarget = (g_PendingRemoveCatTargetPed.valid() && SafeExists(g_PendingRemoveCatTargetPed))
                    ? g_PendingRemoveCatTargetPed
                    : me;
                if (g_PendingRemoveCatHash != 0)
                {
                    sado_style::RemoveCategorySeh(sBase, sSize, rmTarget, g_PendingRemoveCatHash);
                    g_PendingRemoveCatHash = 0;
                }
                if (g_PendingRemoveAccessories)
                {
                    sado_style::RemoveCategorySeh(sBase, sSize, rmTarget, sado_style::kCatHats);
                    sado_style::RemoveCategorySeh(sBase, sSize, rmTarget, sado_style::kCatWatches);
                    g_PendingRemoveAccessories = false;
                }
                g_PendingRemoveCatTargetPed = {};
            }
            else
            {
                g_PendingRemoveCatHash = 0;
                g_PendingRemoveAccessories = false;
                g_PendingRemoveCatTargetPed = {};
            }
        }

        if (!g_MandyEngine.IsCompanionAlive())
        {
            g_SuitTargetMandy = false;
            g_StyleTargetMandy = false;
            g_BodyTargetMandy = false;
            g_MandyActiveHairColorHash = 0;
            g_MandyHairColorApplyNow = false;
            g_MandyBodySweatWasSet = false;
        }

        if (g_BodyShapeEnabled || g_MandyBodyShapeEnabled || g_BodyShapeEngine.HasAnyWork())
        {
            uint64_t bBase = 0;
            size_t bSize = 0;
            if (GetBuild1021GameImageCached(bBase, bSize))
            {
                if (g_BodyShapeEnabled ||
                    g_BodyShapeEngine.chars[0].holder.Holding() || g_BodyShapeEngine.chars[1].holder.Holding() ||
                    g_BodyShapeEngine.chars[0].metaApplied || g_BodyShapeEngine.chars[1].metaApplied)
                {
                    g_BodyShapeEngine.Tick(bBase, bSize, g_BodyShapeEnabled, g_BodyWanted, me);
                }
                if (g_MandyBodyShapeEnabled || g_BodyShapeEngine.HasCompanionWork())
                {
                    Ped compPed = g_MandyEngine.IsCompanionAlive() ? g_MandyEngine.companionPed : Ped{};
                    g_BodyShapeEngine.TickCompanion(bBase, bSize, g_MandyBodyShapeEnabled, g_MandyBodyWanted, compPed);
                }
            }
        }

        if (g_SuitEngine.HasWork())
        {
            uint64_t sBase = 0;
            size_t sSize = 0;
            if (GetBuild1021GameImageCached(sBase, sSize))
            {
                Ped suitTarget = (g_SuitActiveTargetPed.valid() && SafeExists(g_SuitActiveTargetPed))
                    ? g_SuitActiveTargetPed
                    : me;
                bool appliedToCompanion = g_MandyEngine.IsCompanionPed(suitTarget);
                int sr = g_SuitEngine.Tick(sBase, sSize, suitTarget);
                if (sr < 0)
                {
                    ShowToast(appliedToCompanion
                        ? "[SadoMOD v2] MANDY ORİJİNAL KIYAFETİNE DÖNDÜ!"
                        : "[SadoMOD v2] ORİJİNAL KIYAFETE DÖNÜLDÜ!", 0x38BDF8FFu);
                    if (appliedToCompanion && g_MandyBodyShapeEnabled)
                        g_BodyShapeEngine.ForceCompanionMetaResync();
                }
                else if (sr == 2)
                {
                    ShowToast(appliedToCompanion
                        ? "[SadoMOD v2] MANDY ÇIPLAK GÖRÜNÜM UYGULANDI!"
                        : "[SadoMOD v2] ÇIPLAK GÖRÜNÜM UYGULANDI!", 0xF472B6FFu);
                    if (appliedToCompanion)
                    {
                        if (g_MandyActiveHairColorHash != 0)
                            g_MandyHairColorApplyNow = true;
                        if (g_MandyBodyShapeEnabled)
                            g_BodyShapeEngine.ForceCompanionMetaResync();
                    }
                    else
                    {
                        if (g_ActiveHairColorHash != 0)
                            g_HairColorApplyNow = true;
                        if (g_BodyShapeEnabled)
                            g_BodyShapeEngine.ForceMetaResync();
                    }
                }
                else if (sr > 0)
                {
                    if (appliedToCompanion)
                    {
                        if (g_MandyActiveHairColorHash != 0)
                            g_MandyHairColorApplyNow = true;
                        if (g_MandyBodyShapeEnabled)
                            g_BodyShapeEngine.ForceCompanionMetaResync();
                    }
                    else
                    {
                        if (g_ActiveHairColorHash != 0)
                            g_HairColorApplyNow = true;
                        if (g_BodyShapeEnabled)
                            g_BodyShapeEngine.ForceMetaResync();
                    }
                }
            }
        }

        bool slowStep = (now - g_LastSlowTick >= 0.5);
        if (slowStep)
            g_LastSlowTick = now;

        if ((g_HairColorApplyNow || (slowStep && g_ActiveHairColorHash != 0)) && g_ActiveHairColorHash != 0)
        {
            uint64_t sBase = 0;
            size_t sSize = 0;
            if (GetBuild1021GameImageCached(sBase, sSize))
            {
                int recolored = sado_style::ApplyHairColorSeh(sBase, sSize, me, g_ActiveHairColorHash);
                if (g_HairColorApplyNow && recolored == 0)
                    ShowToast("[SadoMOD v2] Saç rengi şu anki saçta uygulanamadı — başka bir saç stili deneyin.", 0xFBBF24FFu, 3.2);
            }
            g_HairColorApplyNow = false;
        }

        if (g_MandyEngine.IsCompanionAlive() && g_MandyActiveHairColorHash != 0 &&
            (g_MandyHairColorApplyNow || slowStep))
        {
            uint64_t sBase = 0;
            size_t sSize = 0;
            if (GetBuild1021GameImageCached(sBase, sSize))
            {
                int recolored = sado_style::ApplyHairColorSeh(sBase, sSize, g_MandyEngine.companionPed, g_MandyActiveHairColorHash);
                if (g_MandyHairColorApplyNow && recolored == 0)
                    ShowToast("[SadoMOD v2] Mandy'in bu saçında renk uygulanamadı — başka bir saç stili deneyin.", 0xFBBF24FFu, 3.2);
            }
            g_MandyHairColorApplyNow = false;
        }

        if (g_GodModeEnabled)
            ApplyGodModeTick(me, true, slowStep, now);

        if (g_VehicleGodRepairEnabled)
            ApplyVehicleGodRepairTick(me, true, slowStep);

        if (g_NeverWantedEnabled)
            ApplyNeverWanted(playerIdx, me, true, slowStep);

        if (slowStep && SafeExists(me))
        {
            static constexpr float kSweatVals[4] = { 0.0f, 35.0f, 80.0f, 100.0f };
            static constexpr float kWetVals[4]   = { 0.0f, 0.20f, 0.55f, 1.0f };
            if (g_BodySweatLevel > 0)
            {
                int lv = std::clamp(g_BodySweatLevel, 0, 3);
                PED::SET_PED_SWEAT(me, kSweatVals[lv]);
                PED::_SET_PED_WETNESS_AMOUNT(me, kWetVals[lv]);
                g_BodySweatWasSet = true;
            }
            else if (g_BodySweatWasSet)
            {
                PED::SET_PED_SWEAT(me, 0.0f);
                PED::CLEAR_PED_WETNESS(me);
                g_BodySweatWasSet = false;
            }

            if (g_MandyEngine.IsCompanionAlive())
            {
                Ped mp = g_MandyEngine.companionPed;
                if (g_MandyBodySweatLevel > 0)
                {
                    int lv = std::clamp(g_MandyBodySweatLevel, 0, 3);
                    PED::SET_PED_SWEAT(mp, kSweatVals[lv]);
                    PED::_SET_PED_WETNESS_AMOUNT(mp, kWetVals[lv]);
                    g_MandyBodySweatWasSet = true;
                }
                else if (g_MandyBodySweatWasSet)
                {
                    PED::SET_PED_SWEAT(mp, 0.0f);
                    PED::CLEAR_PED_WETNESS(mp);
                    g_MandyBodySweatWasSet = false;
                }
            }
        }

        bool snowDidHeavyWork = false;
        if (g_SnowLevelIndex > 0)
        {
            static constexpr float kSnowVals[] = { 0.0f, 0.25f, 0.50f, 0.75f, 1.0f };
            if (!g_SnowActive)
            {
                ApplySnowCondition(me, g_SnowLevelIndex, false);
                snowDidHeavyWork = true;
            }
            else
            {
                snowDidHeavyWork = MaintainGroundSnow(me, kSnowVals[std::clamp(g_SnowLevelIndex, 0, 4)], now, false);
            }
        }

        if (g_DaylightLockEnabled && slowStep)
            ApplyDaylightLock(true);
        else if (slowStep)
        {
            if (g_WeatherLocked)
                ApplyWeatherByIndex(g_WeatherIndex, false);
            else if (g_WeatherCycleIndex > 0)
            {
                static constexpr double kCycleSecs[] = { 0.0, 60.0, 180.0, 300.0, 600.0 };
                double interval = kCycleSecs[std::clamp(g_WeatherCycleIndex, 0, 4)];
                if (g_LastWeatherCycleTime == 0.0)
                    g_LastWeatherCycleTime = now;
                else if ((now - g_LastWeatherCycleTime) >= interval)
                {
                    g_LastWeatherCycleTime = now;
                    int next = static_cast<int>((GetTickCount64() / 17ull) % static_cast<ULONGLONG>(kWeatherPresetCount));
                    if (next == g_WeatherIndex)
                        next = (next + 1) % kWeatherPresetCount;
                    ApplyWeatherByIndex(next, true);
                }
            }
            else if (g_SnowLevelIndex > 0 && g_SnowWeatherOwned && now >= g_NextSnowWeatherRotateTime)
            {
                ApplyWinterWeatherForSnow(g_SnowLevelIndex, true, 12.0f, now, false);
            }
            if (g_ClockFrozen)
                CLOCK::PAUSE_CLOCK(TRUE, FALSE);
        }

        UpdateFlyLandingSafety(me, now);
        {
            uint64_t nBase = 0;
            size_t nSize = 0;
            GetBuild1021GameImageCached(nBase, nSize);
            g_SadoNoclip.Tick(me, dt, g_MenuOpen, g_TeleportBusy, g_GodModeEnabled, nBase);
        }
        g_SuperJumpEngine.Tick(me, dt,
            kSuperJumpHeights[std::clamp(g_SuperJumpIndex, 0, 6)],
            g_SuperJumpExplosive,
            g_FlyModeEnabled || g_SadoNoclip.Enabled() || g_TeleportBusy || g_CombatEngine.IsBackflipping(),
            g_GodModeEnabled);
        {
            auto isAllyPed = [&](const Ped& p) -> bool {
                if (p == me) return true;
                if (g_MandyEngine.companionPed.valid() && p == g_MandyEngine.companionPed) return true;
                for (const auto& g : g_Bodyguards)
                    if (g.ped.valid() && p == g.ped) return true;
                return false;
            };
            bool combatBlocked = g_FlyModeEnabled || g_SadoNoclip.Enabled() || g_TeleportBusy;
            if (g_CombatMovesEnabled && !g_MenuOpen && !combatBlocked && !g_MeDeadCached)
            {
                sado_combat::MoveType req = sado_combat::MOVE_NONE;
                if (ConsumeKeyJustPressed('1')) req = sado_combat::MOVE_HEAVY_HIT;
                else if (ConsumeKeyJustPressed('2')) req = sado_combat::MOVE_GRAPPLE;
                else if (ConsumeKeyJustPressed('3')) req = sado_combat::MOVE_TACKLE;
                else if (ConsumeKeyJustPressed('4')) req = sado_combat::MOVE_COMBO;
                else if (ConsumeKeyJustPressed('5')) req = sado_combat::MOVE_BACKFLIP;
                if (req != sado_combat::MOVE_NONE)
                {
                    std::vector<Entity> nearPeds;
                    if (req != sado_combat::MOVE_BACKFLIP)
                        CollectNearbyFallback(me, nearPeds);
                    int res = g_CombatEngine.Trigger(req, me, now, nearPeds, isAllyPed);
                    if (res > 0)
                    {
                        PlayMenuSfx(sado_sfx::SFX_ON);
                        char cmsg[96] = {};
                        std::snprintf(cmsg, sizeof(cmsg), "[DÖVÜŞ] %s!", sado_combat::MoveName(req));
                        ShowToast(cmsg, 0x22E5FFu, 1.3);
                    }
                }
            }
            g_CombatEngine.Tick(me, dt, now, g_GodModeEnabled, combatBlocked);
        }
        TickAutoWaypointFiber(me);

        if ((now - g_LastMeAliveTick) >= 0.15)
        {
            g_LastMeAliveTick = now;
            g_MeDeadCached = IsPedDeadOrDown(me);
        }

        if (!g_MeDeadCached)
        {
            if (g_InfiniteAmmoEnabled && (now - g_LastAmmoTick >= 0.25))
            {
                g_LastAmmoTick = now;
                WEAPON::SET_PED_INFINITE_AMMO_CLIP(me, TRUE);
                FillCurrentAmmoSafe(me);
            }

            if (CAM::IS_SCREEN_FADED_OUT() == FALSE)
            {
                if (g_SnowLevelIndex > 0)
                    DrawFallingSnow3D(me, dt, now);

                DrawCrosshair(playerIdx, me);

                if (g_EspEnabled)
                {
                    ULONGLONG tickMs = GetTickCount64();
                    // Agir kar/slowStep karesiyle ESP taramasini cakistirma (kare suresi sabit kalsin)
                    if (!snowDidHeavyWork && !slowStep && (tickMs - g_LastScanTick >= kScanIntervalMs))
                    {
                        g_LastScanTick = tickMs;
                        ScanHostileEnemies(playerIdx, me, now);
                    }

                    if (!g_CachedEnemies.empty())
                    {
                        Vector3 myPos = SafeCoords(me);
                        for (int i = 0; i < static_cast<int>(g_CachedEnemies.size()); ++i)
                        {
                            const Ped& enemy = g_CachedEnemies[i].handle;
                            if (!SafeExists(enemy) || IsPedDeadOrDown(enemy))
                                continue;
                            float d = Dist3D(myPos, SafeCoords(enemy));
                            if (d <= kMaxEnemyDistance)
                                DrawEnemyEsp(enemy, d, i);
                        }
                    }
                }
            }
        }

        DrawToastBanner(now);
        DrawFlyModeHud();
        g_SmoothCursor.Sync(g_MenuOpen && !g_Unloading, g_GameHwnd, g_UiCursorSizeIndex, GetCustomCursorColorRGBA());
        DrawAccessibleMenu();
    }

    void OnUnloadCleanup()
    {
        g_Unloading = true;
        g_SmoothCursor.Stop();
        g_ReplayJobActive.store(false, std::memory_order_release);
        g_PendingPauseCtrl.store(-1, std::memory_order_release);
        if (g_PauseSafeHookId > 0)
        {
            hookRemove(g_PauseSafeHookId);
            g_PauseSafeHookId = 0;
            g_OrigPauseSafeTick = nullptr;
        }
        Ped me = PLAYER::PLAYER_PED_ID();
        int playerIdx = PLAYER::GET_PLAYER_INDEX();
        ReleaseFlyEntity(me);
        g_SadoNoclip.Shutdown(g_GodModeEnabled);
        g_SuperJumpEngine.Shutdown(g_GodModeEnabled);
        g_CombatEngine.Shutdown(g_GodModeEnabled);
        if (g_FirstPersonEnabled && SafeNativeExists(kNidFirstPersonCameraMode))
        {
            vh::invoke<void>(kNidFirstPersonCameraMode, false);
            g_FirstPersonEnabled = false;
        }
        DismissAllBodyguards(false);
        if (g_GuardRelGroupOwned && g_GuardRelGroup != 0u)
        {
            PED::REMOVE_RELATIONSHIP_GROUP(g_GuardRelGroup);
            g_GuardRelGroup = 0u;
            g_GuardRelGroupOwned = false;
        }
        CleanupMandyConvoyVehicle();
        g_MandyEngine.Shutdown(playerIdx);
        if (g_GodModeEnabled)
            DisableGodMode(me);
        if (g_VehicleGodRepairEnabled)
            DisableVehicleGodRepair(me);
        if (g_NeverWantedEnabled)
            DisableNeverWanted(playerIdx, me);
        if (g_DaylightApplied)
            ApplyDaylightLock(false);
        if (g_WeatherLocked || g_SnowActive || g_SnowLevelIndex > 0 || g_ClockFrozen || g_NightVisionEnabled || g_ThermalVisionEnabled ||
            g_RainLevelIndex > 0 || g_WindSpeedIndex > 0 || g_WindDirIndex > 0 || g_WaveLevelIndex > 0)
            ResetAllWeatherAndConditions(me, false);
        if (g_SnowFlakeTex >= 0)
        {
            releaseTexture(g_SnowFlakeTex);
            g_SnowFlakeTex = -1;
        }
        if (g_BodyShapeEngine.HasAnyWork())
        {
            uint64_t bBase = 0;
            size_t bSize = 0;
            if (GetBuild1021GameImageCached(bBase, bSize))
                g_BodyShapeEngine.Shutdown(bBase, bSize);
        }
        SaveSettings();
    }

    void ScriptMain()
    {
        LoadSettings();
        LoadFavoriteLocations();
        g_SmoothCursor.Start(g_Module);
        while (!g_Unloading)
        {
            UpdateTick();
            WAIT(0);
        }
        g_SmoothCursor.Stop();
    }
} // namespace

BOOL APIENTRY DllMain(HMODULE hModule, DWORD reason, LPVOID)
{
    if (reason == DLL_PROCESS_ATTACH)
    {
        g_Module = hModule;
        DisableThreadLibraryCalls(hModule);
        scriptRegister(hModule, ScriptMain);
        keyboardHandlerRegister(OnKeyboardMessage);
        unloadHandlerRegister(hModule, OnUnloadCleanup);
    }
    else if (reason == DLL_PROCESS_DETACH)
    {
        g_Unloading = true;
        g_SmoothCursor.RequestStopNoWait();
        keyboardHandlerUnregister(OnKeyboardMessage);
        scriptUnregister(hModule);
    }
    return TRUE;
}
