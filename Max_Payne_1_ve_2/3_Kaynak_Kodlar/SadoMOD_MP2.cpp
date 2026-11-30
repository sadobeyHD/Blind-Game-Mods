// SadoMOD - Max Payne 2 (32-bit d3d8.dll proxy)
// Tuslar (varsayilan: HEPSI ACIK):
//   F2 : Yesil crosshair (Daire / Arti / Daire+Arti / Kapali)
//   F3 : Tum ozellikler ac/kapat (olumsuzluk, sinirsiz mermi, silahlar, dusman isaretci)
//   F4 : Dusman silindir boyutu (Normal / Buyuk / Ince)
#include "d3d8_min.h"
#include <cmath>
#include <cstdio>
#include <cstring>
#include <vector>
#include <mutex>
#include <thread>

struct Vec3 { float x, y, z; };
struct CharRec { void* self; Vec3 feet; Vec3 head; int dead; float hp; int ai; int weapon; };
struct ScreenEnemy { float feetX, feetY, headX, headY, z; };
struct Vtx { float x, y, z, rhw; D3DCOLOR c; };

static bool g_On = true;            // F3: tum ozellikler
static int  g_Look = 0;             // F4
static int  g_Cross = 0;            // F2 (3 = kapali)
static bool g_WeaponsQueued = true; // oyuna girince bir kere tum silahlari ver
static bool g_P2 = false, g_P3 = false, g_P4 = false;

static void* g_Player = nullptr;
static void* g_Hud = nullptr;           // HUD'un sagligini okudugu karakter = oyuncu
static LONG g_HudFrame = 0;
typedef int (__thiscall *FnHud)(void*);
static FnHud oHud;
struct HudCnt { void* p; int c; };
static HudCnt g_HudTbl[8];
static int g_HudTotal = 0;
static int __fastcall HookHud(void* self, void*)
{
    // HUD hem oyuncuyu (her kare) hem de nisan alinan dusmani sorgulayabilir -> en cok sorgulanan = oyuncu
    int slot = -1, low = 0;
    for (int i = 0; i < 8; ++i)
    {
        if (g_HudTbl[i].p == self) { slot = i; break; }
        if (g_HudTbl[i].c < g_HudTbl[low].c) low = i;
    }
    if (slot < 0) { slot = low; g_HudTbl[slot].p = self; g_HudTbl[slot].c = 0; }
    ++g_HudTbl[slot].c;
    if (++g_HudTotal >= 600) { g_HudTotal = 0; for (int i = 0; i < 8; ++i) g_HudTbl[i].c /= 2; }
    int best = 0;
    for (int i = 1; i < 8; ++i) if (g_HudTbl[i].c > g_HudTbl[best].c) best = i;
    g_Hud = g_HudTbl[best].p;
    return oHud(self);
}
typedef void* (__fastcall *FnNextCam)();
static FnNextCam pNextCam;
struct CacheRec { CharRec r; int age; };
static std::vector<CacheRec> g_Cache;
static std::mutex g_Mx;
static std::vector<CharRec> g_Chars;
static volatile LONG g_Calls = 0, g_Exc = 0, g_CamErr = 0;
static float g_P22 = 1.001f, g_P32 = -0.25f;
static bool g_HasProjZ = false;
typedef HRESULT (__stdcall *FnSetTr)(IDirect3DDevice8*, DWORD, const float*);
static FnSetTr oSetTr = nullptr;
static char g_LogPath[MAX_PATH];

static void Log(const char* fmt, ...)
{
    FILE* f = nullptr;
    if (fopen_s(&f, g_LogPath, "a") == 0 && f)
    {
        va_list a; va_start(a, fmt); vfprintf(f, fmt, a); va_end(a); fputc('\n', f); fclose(f);
    }
}

// ---- Max Payne 2 motor fonksiyonlari (__thiscall) ----
typedef bool (__thiscall *FnBoolVoid)(void*);
typedef const Vec3& (__thiscall *FnVecRef)(void*);
typedef void (__thiscall *FnHeadPos)(void*, Vec3*);
typedef void (__thiscall *FnSetBool)(void*, bool);
typedef void* (__thiscall *FnPtr)(void*);
typedef float (__thiscall *FnFloat)(void*);
typedef bool (__thiscall *FnPropAI)(void*);
static FnFloat pHealth; static FnPtr pProps; static FnPropAI pAiActive;
typedef int (__thiscall *FnInt)(void*);
typedef int (__thiscall *FnByName)(void*, const char*);
typedef void (__thiscall *FnAddAmmo)(void*, int, int);
typedef const Vec3& (__thiscall *FnViewportCoord)(void*, const Vec3&);
typedef void (__thiscall *FnPre)(void*, void*);
typedef void (__thiscall *FnDmg)(void*, float, float, int, void*, void*);
typedef void (__thiscall *FnExpl)(void*, void*, float, void*, int, bool, bool);
typedef void* (__fastcall *FnFirstCam)();

static FnBoolVoid pDead; static FnVecRef pGround, pCamPos; static FnHeadPos pHead;
static FnBoolVoid pFillHealth; static FnSetBool pImmortal; static FnPtr pArsenal;
static FnFloat pMaxHealth; typedef void (__thiscall *FnSetFloat)(void*, float); static FnSetFloat pSetHealth;
typedef void* (__thiscall *FnAccessInv)(void*, int); static FnAccessInv pAccessInv;
static FnSetBool pSetInvAvail;
static FnInt pActiveW, pClips; static FnByName pByName; static FnAddAmmo pAddAmmo;
static FnViewportCoord pViewport; static FnFirstCam pFirstCam;
static FnPre oPre; static FnDmg oDmg; static FnExpl oExpl;

static void* Hook(void* target, void* detour, size_t steal)
{
    if (!target) return nullptr;
    uint8_t* tr = (uint8_t*)VirtualAlloc(nullptr, steal + 5, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
    if (!tr) return nullptr;
    memcpy(tr, target, steal);
    tr[steal] = 0xE9;
    *(int32_t*)(tr + steal + 1) = (int32_t)(((uint8_t*)target + steal) - (tr + steal + 5));
    DWORD old;
    VirtualProtect(target, steal, PAGE_EXECUTE_READWRITE, &old);
    uint8_t* d = (uint8_t*)target;
    d[0] = 0xE9;
    *(int32_t*)(d + 1) = (int32_t)((uint8_t*)detour - (d + 5));
    for (size_t i = 5; i < steal; ++i) d[i] = 0x90;
    VirtualProtect(target, steal, old, &old);
    FlushInstructionCache(GetCurrentProcess(), target, steal);
    return tr;
}

// ---- oyuncuya uygulanan islemler (SEH, nesnesiz fonksiyonlar) ----
static void GiveAllWeapons(void* arsenal)
{
    static const char* names[] = { "beretta","berettadual","deserteagle","deserteagledual","sawedshotgun",
        "pumpshotgun","striker","ingram","ingramdual","mp5","kalashnikov","coltcommando",
        "sniper","dragunov","grenade","molotov","painkiller" };
    for (const char* n : names)
    {
        __try
        {
            int id = pByName(arsenal, n);
            if (id >= 0 && id < 32)
            {
                if (pAccessInv && pSetInvAvail)
                {
                    void* inv = pAccessInv(arsenal, id);
                    if (inv) pSetInvAvail(inv, true);
                }
                pAddAmmo(arsenal, id, 300);
            }
        }
        __except (EXCEPTION_EXECUTE_HANDLER) {}
    }
}

static void PlayerTick(void* self)
{
    __try
    {
        if (pImmortal) pImmortal(self, g_On);
        if (!g_On || pDead(self)) return;
        if (pFillHealth) pFillHealth(self);
        if (pProps && pMaxHealth && pSetHealth) { void* pr = pProps(self); if (pr) pSetHealth(pr, pMaxHealth(self)); }
        void* ars = pArsenal ? pArsenal(self) : nullptr;
        if (!ars) return;
        if (g_WeaponsQueued) { g_WeaponsQueued = false; GiveAllWeapons(ars); }
        int w = pActiveW(ars);
        if (w >= 0 && pClips(ars) <= 3) pAddAmmo(ars, w, 60);
    }
    __except (EXCEPTION_EXECUTE_HANDLER) { InterlockedIncrement(&g_Exc); }
}

static bool ReadChar(void* self, CharRec& r)
{
    __try
    {
        r.hp = pHealth ? pHealth(self) : -1.0f; { void* pr = pProps ? pProps(self) : nullptr; r.ai = (pr && pAiActive) ? (pAiActive(pr) ? 1 : 0) : -1; }
        r.self = self; r.dead = pDead(self) ? 1 : 0;
        { void* ars = pArsenal ? pArsenal(self) : nullptr; r.weapon = (ars && pActiveW) ? pActiveW(ars) : -1; } r.feet = pGround(self); pHead(self, &r.head); r.head.y += 0.22f;
        return true;
    }
    __except (EXCEPTION_EXECUTE_HANDLER) { InterlockedIncrement(&g_Exc); return false; }
}

static void __fastcall HookPre(void* self, void*, void* tu)
{
    InterlockedIncrement(&g_Calls);
    if (self == g_Player) PlayerTick(self);
    CharRec r{};
    if (ReadChar(self, r))
    {
        std::lock_guard<std::mutex> lk(g_Mx);
        bool found = false;
        for (auto& c : g_Cache) if (c.r.self == self) { c.r = r; c.age = 0; found = true; break; }
        if (!found && g_Cache.size() < 96) g_Cache.push_back({ r, 0 });
    }
    oPre(self, tu);
}
static void __fastcall HookDmg(void* self, void*, float a, float b, int c, void* d, void* e)
{
    if (g_On && self && self == g_Player) return;
    oDmg(self, a, b, c, d, e);
}
static void __fastcall HookExpl(void* self, void*, void* a, float b, void* c, int d, bool e, bool f)
{
    if (g_On && self && self == g_Player) return;
    oExpl(self, a, b, c, d, e, f);
}

static std::mutex g_VisMx;
static std::vector<Vec3> g_VisPos;
typedef void (__thiscall *FnSkinProc)(void*, const void*, int, void*);
static FnSkinProc oSkinProc = nullptr;

static bool ReadVObjPos(const void* vobj, Vec3& out)
{
    __try { out = pCamPos((void*)vobj); return true; }
    __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
static void __fastcall HookSkinProc(void* self, void*, const void* vobj, int idx, void* sb)
{
    Vec3 vp{};
    if (vobj && pCamPos && ReadVObjPos(vobj, vp))
    {
        std::lock_guard<std::mutex> lk(g_VisMx);
        if (g_VisPos.size() < 96) g_VisPos.push_back(vp);
    }
    oSkinProc(self, vobj, idx, sb);
}
static bool IsVisibleInScene(const Vec3& p, const std::vector<Vec3>& vis)
{
    for (const auto& v : vis)
    {
        float dx = p.x - v.x, dz = p.z - v.z, dy = fabsf(p.y - v.y);
        if (dx * dx + dz * dz < 1.5f * 1.5f && dy < 2.2f) return true;
    }
    return false;
}

static bool g_Hooked = false;
static void InstallGameHooks()
{
    if (g_Hooked) return;
    HMODULE go = GetModuleHandleA("X_GameObjectsMFC.dll"), e2 = GetModuleHandleA("e2mfc.dll");
    if (!go || !e2) return;
    auto P = [](HMODULE m, const char* n) { return (void*)GetProcAddress(m, n); };
    pDead = (FnBoolVoid)P(go, "?isCharacterDead@X_Character@@QBE_NXZ");
    pGround = (FnVecRef)P(go, "?getGroundPosition@X_Character@@QBEABV?$M_Vector3Template@M@@XZ");
    pHead = (FnHeadPos)P(go, "?getHeadPosition@X_Character@@QBEXAAV?$M_Vector3Template@M@@@Z");
    pFillHealth = (FnBoolVoid)P(go, "?fillHealth@X_Character@@QAE_NXZ");
    pImmortal = (FnSetBool)P(go, "?setDodgeImmortal@X_Character@@QAEX_N@Z");
    pHealth = (FnFloat)P(go, "?getHealth@X_Character@@QBEMXZ");
    pProps = (FnPtr)P(go, "?accessCharacterProperties@X_Character@@QAEAAVX_CharacterProperties@@XZ");
    pAiActive = (FnPropAI)P(go, "?isAIActive@X_CharacterProperties@@QBE_NXZ");
    pArsenal = (FnPtr)P(go, "?getWeaponArsenal@X_Character@@QBEPAVX_WeaponArsenal@@XZ");
    pActiveW = (FnInt)P(go, "?getActiveWeaponID@X_WeaponArsenal@@QBEHXZ");
    pClips = (FnInt)P(go, "?getAmmoInClips@X_WeaponArsenal@@QBEHXZ");
    pByName = (FnByName)P(go, "?getWeaponIDByName@X_WeaponArsenal@@QBEHPBD@Z");
    pAddAmmo = (FnAddAmmo)P(go, "?addAmmo@X_WeaponArsenal@@QAEXHH@Z");
    pMaxHealth = (FnFloat)P(go, "?getMaximumHealth@X_Character@@QBEMXZ");
    pSetHealth = (FnSetFloat)P(go, "?setHealth@X_CharacterProperties@@QAEXM@Z");
    pAccessInv = (FnAccessInv)P(go, "?accessWeaponInventory@X_WeaponArsenal@@QAEPAVX_WeaponInventory@@H@Z");
    pSetInvAvail = (FnSetBool)((uint8_t*)go + 0x7BC60);
    pCamPos = (FnVecRef)P(e2, "?getPosition@P_BaseObject@@UBEABV?$M_Vector3Template@M@@XZ");
    pViewport = (FnViewportCoord)P(e2, "?getViewportCoordinate@P_Camera@@QAEABV?$M_Vector3Template@M@@ABV2@@Z");
    pFirstCam = (FnFirstCam)P(e2, "?getFirstCamera@P_Camera@@SIPAV1@XZ");
    oPre = (FnPre)Hook(P(go, "?updatePrePhysics@X_Character@@QAEXABVX_TimeUpdate@@@Z"), (void*)&HookPre, 8);
    oDmg = (FnDmg)Hook(P(go, "?causeDamage@X_Character@@QAEXMMW4DeathAnim@1@PAV1@PBVX_SharedDBShootingTarget@@@Z"), (void*)&HookDmg, 6);
    oExpl = (FnExpl)Hook(P(go, "?explosionDamage@X_Character@@QAEXABVX_ObjectID@@MABV?$M_Vector3Template@M@@H_N2@Z"), (void*)&HookExpl, 5);
    HMODULE drv = GetModuleHandleA("e2_d3d8_driver_mfc.dll");
    if (drv) oSkinProc = (FnSkinProc)Hook((uint8_t*)drv + 0x16950, (void*)&HookSkinProc, 7);

    oHud = (FnHud)Hook(P(go, "?getHUDHealthSpriteIndex@X_Character@@QBEHXZ"), (void*)&HookHud, 6);
    pNextCam = (FnNextCam)P(e2, "?getNextCamera@P_Camera@@SIPAV1@XZ");
    Log("hooks installed pre=%p hud=%p cam=%p next=%p", oPre, oHud, pFirstCam, pNextCam);
    g_Hooked = true;
}

// ---- kamera secimi + projeksiyon ----
static void* g_Cam = nullptr;
static float g_Sw = 1920, g_Sh = 1080;

static bool ProjectOne(void* cam, const Vec3& w, float& x, float& y, float* outZ = nullptr)
{
    __try
    {
        Vec3 s = pViewport(cam, w);
        if (s.z <= 0.0f) return false;
        x = s.x * (g_Sw / 640.0f);
        y = s.y * (g_Sh / 480.0f);
        if (outZ)
        {
            // s.z = 1/z_cam -> z_ndc = P22 + P32 * (1/z_cam)
            float zndc = g_P22 + g_P32 * s.z - 0.0003f;
            if (zndc < 0.0f) zndc = 0.0f;
            if (zndc > 0.9999f) zndc = 0.9999f;
            *outZ = zndc;
        }
        return true;
    }
    __except (EXCEPTION_EXECUTE_HANDLER) { InterlockedIncrement(&g_CamErr); return false; }
}

// Oyuncuya en yakin kamera = oyun kamerasi
static void* PickCamera(const Vec3& playerPos, float& bestD2)
{
    __try
    {
        void* best = nullptr; bestD2 = 1e30f;
        void* c = pFirstCam ? pFirstCam() : nullptr;
        for (int i = 0; c && i < 16; ++i)
        {
            Vec3 cp = pCamPos(c);
            float dx = cp.x - playerPos.x, dy = cp.y - playerPos.y, dz = cp.z - playerPos.z;
            float d = dx * dx + dy * dy + dz * dz;
            if (d < bestD2) { bestD2 = d; best = c; }
            c = pNextCam ? pNextCam() : nullptr;
        }
        return best;
    }
    __except (EXCEPTION_EXECUTE_HANDLER) { InterlockedIncrement(&g_CamErr); return nullptr; }
}

static const float kMaxEnemyDist = 14.0f;   // bundan uzaktaki dusmanlar (yan odalar vb.) isaretlenmez
static bool IsStillAlive(void* self)
{
    __try
    {
        if (!self || pDead(self)) return false;
        if (pHealth && pHealth(self) <= 0.5f) return false;
        return true;
    }
    __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}

static size_t Project(void* cam, const CharRec* a, size_t n, ScreenEnemy* out, const Vec3& pp, const std::vector<Vec3>& vis)
{
    size_t k = 0;
    for (size_t i = 0; i < n && k < 96; ++i)
    {
        if (a[i].self == g_Player || a[i].dead) continue;
        if (a[i].hp <= 0.5f || a[i].weapon < 1 || !IsStillAlive(a[i].self)) continue;
        if (g_Look != 1 && !vis.empty() && !IsVisibleInScene(a[i].feet, vis)) continue;
        if (fabsf(a[i].feet.y - pp.y) > 3.5f) continue;                  // farkli kattakiler disarida
        if (a[i].head.y - a[i].feet.y < 1.2f) continue;                  // yerde yatanlar disarida
        float dx = a[i].feet.x - pp.x, dy = a[i].feet.y - pp.y, dz = a[i].feet.z - pp.z;
        if (dx * dx + dy * dy + dz * dz > kMaxEnemyDist * kMaxEnemyDist) continue;
        float fx, fy, hx, hy, fz = 0.0f, hz = 0.0f;
        if (!ProjectOne(cam, a[i].feet, fx, fy, &fz) || !ProjectOne(cam, a[i].head, hx, hy, &hz)) continue;
        float z = (fz < hz) ? fz : hz;
        out[k++] = { fx, fy, hx, hy, z };
    }
    return k;
}

// ---- cizim ----
static void Quad(IDirect3DDevice8* d, float cx, float cy, float w, float h, D3DCOLOR c)
{
    Vtx v[4] = { {cx - w / 2, cy - h / 2, 0, 1, c}, {cx + w / 2, cy - h / 2, 0, 1, c}, {cx - w / 2, cy + h / 2, 0, 1, c}, {cx + w / 2, cy + h / 2, 0, 1, c} };
    d3d8_vt::DrawUP(d, D3DPT_TRIANGLESTRIP, 2, v, sizeof(Vtx));
}
static void OQuad(IDirect3DDevice8* d, float cx, float cy, float w, float h, D3DCOLOR c)
{
    Quad(d, cx, cy, w + 2, h + 2, D3DCOLOR_ARGB(215, 0, 0, 0)); Quad(d, cx, cy, w, h, c);
}
static void Annulus(IDirect3DDevice8* d, float cx, float cy, float rx, float ry, float t, D3DCOLOR c)
{
    const int N = 40; Vtx v[(N + 1) * 2];
    for (int i = 0; i <= N; ++i)
    {
        float a = 6.2831853f * i / N, cs = cosf(a), sn = sinf(a);
        v[i * 2] = { cx + cs * (rx - t), cy + sn * (ry - t * 0.5f), 0, 1, c };
        v[i * 2 + 1] = { cx + cs * (rx + t), cy + sn * (ry + t * 0.5f), 0, 1, c };
    }
    d3d8_vt::DrawUP(d, D3DPT_TRIANGLESTRIP, N * 2, v, sizeof(Vtx));
}
static void QuadZ(IDirect3DDevice8* d, float cx, float cy, float w, float h, float z, D3DCOLOR c)
{
    Vtx v[4] = { {cx - w / 2, cy - h / 2, z, 1, c}, {cx + w / 2, cy - h / 2, z, 1, c}, {cx - w / 2, cy + h / 2, z, 1, c}, {cx + w / 2, cy + h / 2, z, 1, c} };
    d3d8_vt::DrawUP(d, D3DPT_TRIANGLESTRIP, 2, v, sizeof(Vtx));
}

static void EnemyTarget(IDirect3DDevice8* d, const ScreenEnemy& e, float sw, float sh)
{
    if (e.feetX < -200 || e.feetX > sw + 200 || e.headY > sh + 200 || e.feetY < -200) return;
    float h = fabsf(e.feetY - e.headY); if (h < 22) h = 22; if (h > sh * 0.9f) h = sh * 0.9f;
    float cx = (e.feetX + e.headX) * 0.5f;
    float top = fminf(e.headY, e.feetY), bot = fmaxf(e.headY, e.feetY);
    float w = h * (g_Look == 1 ? 0.52f : (g_Look == 2 ? 0.36f : 0.44f));
    float cy = (top + bot) * 0.5f;
    float z = e.z;

    int fillA = (g_Look == 1) ? 75 : ((g_Look == 2) ? 28 : 48);
    int lineA = (g_Look == 2) ? 200 : 255;
    float th = fminf(fmaxf(h * 0.022f, 2.0f), 4.5f);
    float arm = fminf(fmaxf(w * 0.28f, 7.0f), 26.0f);

    // 1. Hafif seffaf kirmizi govde vurgusu
    QuadZ(d, cx, cy, w, h, z, D3DCOLOR_ARGB(fillA, 255, 15, 15));

    // 2. Koseli taktik kirmizi cerceve (4 kose)
    D3DCOLOR col = D3DCOLOR_ARGB(lineA, 255, 35, 35);
    float l = cx - w * 0.5f, r = cx + w * 0.5f;
    // Sol ust
    QuadZ(d, l + arm * 0.5f, top, arm, th, z, col);
    QuadZ(d, l, top + arm * 0.5f, th, arm, z, col);
    // Sag ust
    QuadZ(d, r - arm * 0.5f, top, arm, th, z, col);
    QuadZ(d, r, top + arm * 0.5f, th, arm, z, col);
    // Sol alt
    QuadZ(d, l + arm * 0.5f, bot, arm, th, z, col);
    QuadZ(d, l, bot - arm * 0.5f, th, arm, z, col);
    // Sag alt
    QuadZ(d, r - arm * 0.5f, bot, arm, th, z, col);
    QuadZ(d, r, bot - arm * 0.5f, th, arm, z, col);


}

static void Crosshair(IDirect3DDevice8* d, float sw, float sh)
{
    if (g_Cross == 3) return;
    float cx = sw / 2, cy = sh / 2, s = fmaxf(sh / 1080.0f, 0.5f);
    D3DCOLOR g = D3DCOLOR_ARGB(255, 0, 255, 65), k = D3DCOLOR_ARGB(210, 0, 0, 0);
    auto ring = [&](float r, float t) { Annulus(d, cx, cy, r + 1.5f, r + 1.5f, t * 0.5f + 1.5f, k); Annulus(d, cx, cy, r, r, t * 0.5f, g); };
    auto plus = [&](float gap, float len, float t) {
        float o = gap + len / 2;
        OQuad(d, cx, cy - o, t, len, g); OQuad(d, cx, cy + o, t, len, g); OQuad(d, cx - o, cy, len, t, g); OQuad(d, cx + o, cy, len, t, g); };
    if (g_Cross == 0) ring(24 * s, 4 * s);
    else if (g_Cross == 1) plus(9 * s, 20 * s, 4 * s);
    else { ring(22 * s, 3.6f * s); plus(22 * s, 14 * s, 3.6f * s); }
}

// ---- D3D8 hook'lari ----
static HMODULE g_Real; static IDirect3D8* (__stdcall *pReal)(UINT);
typedef HRESULT(__stdcall* FnCreateDev)(IDirect3D8*, UINT, DWORD, HWND, DWORD, void*, IDirect3DDevice8**);
typedef HRESULT(__stdcall* FnEnd)(IDirect3DDevice8*);
typedef HRESULT(__stdcall* FnReset)(IDirect3DDevice8*, void*);
static FnCreateDev oCreate; static FnEnd oEnd; static FnReset oReset; static DWORD g_SB = 0; static bool g_DevHooked = false;

static char g_Toast[96] = "SADOMOD MP2 AKTIF!";
static ULONGLONG g_ToastUntil = 0;

static void PlayToggleSound(int kind)
{
    std::thread([kind]() {
        if (kind == 1) { Beep(880, 55); Beep(1175, 70); }
        else if (kind == 0) { Beep(520, 60); Beep(360, 80); }
        else { Beep(740, 55); }
    }).detach();
}

static void ShowToast(const char* msg, int soundKind)
{
    strcpy_s(g_Toast, msg);
    g_ToastUntil = GetTickCount64() + 2600;
    PlayToggleSound(soundKind);
}

static const uint8_t* GetGlyph5x7(char c)
{
    if (c >= 'a' && c <= 'z') c -= 32;
    static const uint8_t sp[7] = {0,0,0,0,0,0,0};
    static const uint8_t tbl[][7] = {
        {0x0E,0x11,0x11,0x1F,0x11,0x11,0x11},{0x1E,0x11,0x11,0x1E,0x11,0x11,0x1E},
        {0x0E,0x11,0x10,0x10,0x10,0x11,0x0E},{0x1C,0x12,0x11,0x11,0x11,0x12,0x1C},
        {0x1F,0x10,0x10,0x1E,0x10,0x10,0x1F},{0x1F,0x10,0x10,0x1E,0x10,0x10,0x10},
        {0x0E,0x11,0x10,0x17,0x11,0x11,0x0F},{0x11,0x11,0x11,0x1F,0x11,0x11,0x11},
        {0x0E,0x04,0x04,0x04,0x04,0x04,0x0E},{0x07,0x02,0x02,0x02,0x02,0x12,0x0C},
        {0x11,0x12,0x14,0x18,0x14,0x12,0x11},{0x10,0x10,0x10,0x10,0x10,0x10,0x1F},
        {0x11,0x1B,0x15,0x15,0x11,0x11,0x11},{0x11,0x19,0x15,0x13,0x11,0x11,0x11},
        {0x0E,0x11,0x11,0x11,0x11,0x11,0x0E},{0x1E,0x11,0x11,0x1E,0x10,0x10,0x10},
        {0x0E,0x11,0x11,0x11,0x15,0x12,0x0D},{0x1E,0x11,0x11,0x1E,0x14,0x12,0x11},
        {0x0F,0x10,0x10,0x0E,0x01,0x01,0x1E},{0x1F,0x04,0x04,0x04,0x04,0x04,0x04},
        {0x11,0x11,0x11,0x11,0x11,0x11,0x0E},{0x11,0x11,0x11,0x11,0x11,0x0A,0x04},
        {0x11,0x11,0x11,0x15,0x15,0x1B,0x11},{0x11,0x11,0x0A,0x04,0x0A,0x11,0x11},
        {0x11,0x11,0x0A,0x04,0x04,0x04,0x04},{0x1F,0x01,0x02,0x04,0x08,0x10,0x1F},
    };
    static const uint8_t dig[][7] = {
        {0x0E,0x11,0x13,0x15,0x19,0x11,0x0E},{0x04,0x0C,0x04,0x04,0x04,0x04,0x0E},
        {0x0E,0x11,0x01,0x06,0x08,0x10,0x1F},{0x1E,0x01,0x01,0x0E,0x01,0x01,0x1E},
        {0x02,0x06,0x0A,0x12,0x1F,0x02,0x02},{0x1F,0x10,0x1E,0x01,0x01,0x11,0x0E},
        {0x06,0x08,0x10,0x1E,0x11,0x11,0x0E},{0x1F,0x01,0x02,0x04,0x08,0x08,0x08},
        {0x0E,0x11,0x11,0x0E,0x11,0x11,0x0E},{0x0E,0x11,0x11,0x0F,0x01,0x02,0x0C},
    };
    static const uint8_t colon[7]={0,4,4,0,4,4,0}, plus[7]={0,4,4,0x1F,4,4,0}, dash[7]={0,0,0,0x1F,0,0,0},
                         excl[7]={4,4,4,4,4,0,4}, lbr[7]={0x0E,8,8,8,8,8,0x0E}, rbr[7]={0x0E,2,2,2,2,2,0x0E},
                         lp[7]={2,4,8,8,8,4,2}, rp[7]={8,4,2,2,2,4,8};
    if (c >= 'A' && c <= 'Z') return tbl[c - 'A'];
    if (c >= '0' && c <= '9') return dig[c - '0'];
    if (c == ':') return colon; if (c == '+') return plus; if (c == '-') return dash;
    if (c == '!') return excl;  if (c == '[') return lbr;  if (c == ']') return rbr;
    if (c == '(') return lp;    if (c == ')') return rp;
    return sp;
}

static void DrawToastBanner(IDirect3DDevice8* d, float sw, float sh)
{
    ULONGLONG now = GetTickCount64();
    if (g_ToastUntil == 0) g_ToastUntil = now + 4500;
    if (now > g_ToastUntil) return;
    int len = (int)strlen(g_Toast);
    if (len <= 0) return;

    float px = (sh >= 900.0f) ? 3.0f : 2.2f;
    float adv = 6.0f * px, tw = len * adv, th = 7.0f * px;
    float cx = sw * 0.5f, cy = sh * 0.08f;

    Quad(d, cx, cy, tw + 28.0f, th + 16.0f, D3DCOLOR_ARGB(195, 12, 12, 16));
    Quad(d, cx, cy - (th + 16.0f) * 0.5f, tw + 28.0f, 2.0f, D3DCOLOR_ARGB(240, 0, 255, 80));

    float sx = cx - tw * 0.5f, sy = cy - th * 0.5f;
    D3DCOLOR col = D3DCOLOR_ARGB(255, 240, 255, 240);
    for (int i = 0; i < len; ++i)
    {
        const uint8_t* g = GetGlyph5x7(g_Toast[i]);
        float gx = sx + i * adv;
        for (int row = 0; row < 7; ++row)
        {
            uint8_t bits = g[row];
            if (!bits) continue;
            for (int colb = 0; colb < 5; ++colb)
                if (bits & (1 << (4 - colb)))
                    Quad(d, gx + colb * px + px * 0.5f, sy + row * px + px * 0.5f, px, px, col);
        }
    }
}

static void Hotkeys()
{
    bool f2 = (GetAsyncKeyState(VK_F2) & 0x8000) != 0;
    bool f3 = (GetAsyncKeyState(VK_F3) & 0x8000) != 0;
    bool f4 = (GetAsyncKeyState(VK_F4) & 0x8000) != 0;

    if (f2 && !g_P2)
    {
        g_Cross = (g_Cross + 1) % 4;
        if (g_Cross == 0) ShowToast("[SADOMOD] CROSSHAIR: YESIL DAIRE", 2);
        else if (g_Cross == 1) ShowToast("[SADOMOD] CROSSHAIR: YESIL ARTI +", 2);
        else if (g_Cross == 2) ShowToast("[SADOMOD] CROSSHAIR: DAIRE + ARTI", 2);
        else ShowToast("[SADOMOD] CROSSHAIR: KAPALI", 0);
    }
    if (f3 && !g_P3)
    {
        g_On = !g_On;
        if (g_On) { g_WeaponsQueued = true; ShowToast("[SADOMOD] TUM OZELLIKLER: ACIK", 1); }
        else ShowToast("[SADOMOD] TUM OZELLIKLER: KAPALI", 0);
    }
    if (f4 && !g_P4)
    {
        g_Look = (g_Look + 1) % 3;
        if (g_Look == 0) ShowToast("[SADOMOD] ISARETCI: NORMAL (DUVAR GIZLI)", 2);
        else if (g_Look == 1) ShowToast("[SADOMOD] ISARETCI: BUYUK (DUVAR ARKASI)", 2);
        else ShowToast("[SADOMOD] ISARETCI: INCE (DUVAR GIZLI)", 2);
    }

    g_P2 = f2; g_P3 = f3; g_P4 = f4;
}

static HRESULT __stdcall HookSetTr(IDirect3DDevice8* d, DWORD state, const float* m)
{
    if (state == 3 && m && fabsf(m[15]) < 0.01f && fabsf(m[11]) > 0.5f && fabsf(m[14]) > 0.01f && fabsf(m[14]) < 0.5f)
    {
        g_P22 = m[10];
        g_P32 = m[14];
        g_HasProjZ = true;
    }
    return oSetTr(d, state, m);
}

static HRESULT __stdcall HookReset(IDirect3DDevice8* d, void* pp)
{
    if (g_SB) { d3d8_vt::DeleteStateBlock(d, g_SB); g_SB = 0; }
    return oReset(d, pp);
}

static HRESULT __stdcall HookEnd(IDirect3DDevice8* d)
{
    InstallGameHooks();
    Hotkeys();

    std::vector<Vec3> vis;
    { std::lock_guard<std::mutex> lk(g_VisMx); vis.swap(g_VisPos); }
    std::vector<CharRec> chars;
    {
        std::lock_guard<std::mutex> lk(g_Mx);
        for (auto it = g_Cache.begin(); it != g_Cache.end();)
        {
            if (++it->age > 90) it = g_Cache.erase(it);   // ~1.5 sn gorunmeyen karakteri at
            else { chars.push_back(it->r); ++it; }
        }
    }

    // oyuncu: HUD'un okudugu karakter (kesin). Yoksa kameraya en yakin.
    if (g_Hud) g_Player = g_Hud;
    Vec3 pp{ 0, 0, 0 }; bool havePP = false;
    for (const auto& c : chars) if (c.self == g_Player) { pp = c.feet; havePP = true; break; }
    float bd = -1.0f;
    if (havePP) { float d2; void* c = PickCamera(pp, d2); if (c) { g_Cam = c; bd = sqrtf(d2); } }

    ScreenEnemy en[96]; size_t n = 0;
    if (g_On && g_Cam && pViewport && havePP) n = Project(g_Cam, chars.data(), chars.size(), en, pp, vis);

    static int fr = 0;
    if ((fr++ % 120) == 0)
    {
        Log("f=%d calls=%ld cache=%zu enemies=%zu p22=%.3f p32=%.3f player=%p on=%d",
            fr, g_Calls, chars.size(), n, g_P22, g_P32, g_Player, (int)g_On);
        for (size_t i = 0; i < chars.size() && i < 14; ++i)
        {
            float x = 0, y = 0; bool ok = g_Cam ? ProjectOne(g_Cam, chars[i].feet, x, y) : false;
            Log("  char%zu %s dead=%d hp=%.1f ai=%d h=%.2f feet=(%.1f,%.1f,%.1f) screen=%d(%.0f,%.0f)", i, chars[i].self == g_Player ? "PLAYER" : "npc", chars[i].dead, chars[i].hp, chars[i].ai, chars[i].head.y - chars[i].feet.y,
                chars[i].feet.x, chars[i].feet.y, chars[i].feet.z, ok ? 1 : 0, x, y);
        }
    }

    if (!g_SB) d3d8_vt::CreateStateBlock(d, D3DSBT_ALL, &g_SB);
    if (g_SB) d3d8_vt::CaptureStateBlock(d, g_SB);
    D3DVIEWPORT8 vp{}; d3d8_vt::GetViewport(d, &vp);
    if (vp.Width > 100 && vp.Height > 100)
    {
        float sw = (float)vp.Width, sh = (float)vp.Height; g_Sw = sw; g_Sh = sh;
        d3d8_vt::SetPixelShader(d, 0); d3d8_vt::SetTexture(d, 0, nullptr);
        d3d8_vt::SetTSS(d, 0, D3DTSS_COLOROP, D3DTOP_SELECTARG1); d3d8_vt::SetTSS(d, 0, D3DTSS_COLORARG1, D3DTA_DIFFUSE);
        d3d8_vt::SetTSS(d, 0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1); d3d8_vt::SetTSS(d, 0, D3DTSS_ALPHAARG1, D3DTA_DIFFUSE);
        d3d8_vt::SetRenderState(d, D3DRS_ALPHABLENDENABLE, TRUE); d3d8_vt::SetRenderState(d, D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
        d3d8_vt::SetRenderState(d, D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA); d3d8_vt::SetRenderState(d, D3DRS_ALPHATESTENABLE, FALSE);
        d3d8_vt::SetRenderState(d, D3DRS_LIGHTING, FALSE); d3d8_vt::SetRenderState(d, D3DRS_FOGENABLE, FALSE);
        d3d8_vt::SetRenderState(d, D3DRS_CULLMODE, D3DCULL_NONE); d3d8_vt::SetRenderState(d, D3DRS_SHADEMODE, D3DSHADE_GOURAUD);
        d3d8_vt::SetRenderState(d, D3DRS_FILLMODE, D3DFILL_SOLID); d3d8_vt::SetRenderState(d, D3DRS_ZENABLE, FALSE);
        d3d8_vt::SetRenderState(d, D3DRS_ZWRITEENABLE, FALSE); d3d8_vt::SetVertexShader(d, D3DFVF_XYZRHW | D3DFVF_DIFFUSE);
        if (g_HasProjZ && g_Look != 1) d3d8_vt::SetRenderState(d, D3DRS_ZENABLE, TRUE);
        for (size_t i = 0; i < n; ++i) EnemyTarget(d, en[i], sw, sh);
        d3d8_vt::SetRenderState(d, D3DRS_ZENABLE, FALSE);
        Crosshair(d, sw, sh);
        DrawToastBanner(d, sw, sh);
        OQuad(d, 14, 14, 10, 10, g_On ? D3DCOLOR_ARGB(230, 0, 255, 65) : D3DCOLOR_ARGB(180, 140, 140, 140));
    }
    if (g_SB) d3d8_vt::ApplyStateBlock(d, g_SB);
    return oEnd(d);
}

static void HookSlot(void** vt, int i, void* fn, void** orig)
{
    if (*orig) return;
    DWORD old; VirtualProtect(&vt[i], 4, PAGE_EXECUTE_READWRITE, &old);
    *orig = vt[i]; vt[i] = fn; VirtualProtect(&vt[i], 4, old, &old);
}
static HRESULT __stdcall HookCreate(IDirect3D8* d3d, UINT a, DWORD t, HWND w, DWORD f, void* pp, IDirect3DDevice8** out)
{
    HRESULT hr = oCreate(d3d, a, t, w, f, pp, out);
    if (SUCCEEDED(hr) && out && *out && !g_DevHooked)
    {
        void** vt = d3d8_vt::VT(*out);
        HookSlot(vt, d3d8_vt::DEV_EndScene, (void*)&HookEnd, (void**)&oEnd);
        HookSlot(vt, d3d8_vt::DEV_Reset, (void*)&HookReset, (void**)&oReset);
        HookSlot(vt, 37, (void*)&HookSetTr, (void**)&oSetTr);
        g_DevHooked = true;
    }
    return hr;
}

extern "C" IDirect3D8* __stdcall Proxy_Direct3DCreate8(UINT sdk)
{
    if (!g_Real)
    {
        char p[MAX_PATH]; GetSystemDirectoryA(p, MAX_PATH); strcat_s(p, "\\d3d8.dll");
        g_Real = LoadLibraryA(p);
        if (g_Real) pReal = (IDirect3D8*(__stdcall*)(UINT))GetProcAddress(g_Real, "Direct3DCreate8");
    }
    if (!pReal) return nullptr;
    IDirect3D8* d3d = pReal(sdk);
    if (d3d) HookSlot(d3d8_vt::VT(d3d), d3d8_vt::ID3D8_CreateDevice, (void*)&HookCreate, (void**)&oCreate);
    return d3d;
}

BOOL APIENTRY DllMain(HMODULE h, DWORD reason, LPVOID)
{
    if (reason == DLL_PROCESS_ATTACH)
    {
        DisableThreadLibraryCalls(h);
        GetTempPathA(MAX_PATH, g_LogPath); strcat_s(g_LogPath, "SadoMOD_MaxPayne.log");
        FILE* f = nullptr; if (fopen_s(&f, g_LogPath, "w") == 0 && f) { fprintf(f, "SadoMOD loaded\n"); fclose(f); }
    }
    return TRUE;
}

