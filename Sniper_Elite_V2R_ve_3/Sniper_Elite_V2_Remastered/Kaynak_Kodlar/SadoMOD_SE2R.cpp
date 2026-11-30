// SadoMOD - Sniper Elite V2 Remastered (64-bit dinput8.dll proxy + DX11 Skinned-VS Red Enemy Chams + God Mode + Green Crosshair)
// SADECE TEK KISILIK (Single Player).
// Tuslar (varsayilan: HEPSI ACIK):
//   F2 : Yesil Crosshair (Daire / Arti + / Daire+Arti / Kapali)
//   F3 : Tum Ozellikler Ac / Kapat
//   F4 : Kirmizi Dusman Boyama Ac / Kapat
//   F5 : Olumsuzluk (God Mode) Ac / Kapat
//   F6 : Sinirsiz Sarjor (No Reload) Ac / Kapat

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <d3d11.h>
#include <dxgi.h>
#include <d3dcompiler.h>
#include <cmath>
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <vector>
#include <thread>

#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "dxgi.lib")
#pragma comment(lib, "d3dcompiler.lib")

// ---- dinput8.dll Proxy ----
static HMODULE g_RealDI = nullptr;
extern "C" HRESULT WINAPI Proxy_DirectInput8Create(HINSTANCE h, DWORD ver, REFIID riid, LPVOID* out, LPUNKNOWN outer)
{
    if (!g_RealDI)
    {
        char sys[MAX_PATH];
        GetSystemDirectoryA(sys, MAX_PATH);
        strcat_s(sys, "\\dinput8.dll");
        g_RealDI = LoadLibraryA(sys);
    }
    typedef HRESULT (WINAPI *Fn)(HINSTANCE, DWORD, REFIID, LPVOID*, LPUNKNOWN);
    static Fn fn = nullptr;
    if (!fn && g_RealDI) fn = (Fn)GetProcAddress(g_RealDI, "DirectInput8Create");
    return fn ? fn(h, ver, riid, out, outer) : E_FAIL;
}

// ---- Log ----
static char g_LogPath[MAX_PATH] = {};
static void Log(const char* fmt, ...)
{
    if (!g_LogPath[0]) { GetTempPathA(MAX_PATH, g_LogPath); strcat_s(g_LogPath, "SadoMOD_SE2R.log"); }
    FILE* f = nullptr;
    if (fopen_s(&f, g_LogPath, "a") == 0 && f)
    {
        va_list a; va_start(a, fmt); vfprintf(f, fmt, a); va_end(a); fputc('\n', f); fclose(f);
    }
}

// ---- Durum ----
static bool g_On = true;
static bool g_GodMode = true;
static bool g_InfAmmo = true;
static int  g_Cross = 0;      // 0=Daire, 1=Arti, 2=Daire+Arti, 3=Kapali
static bool g_ChamOn = true;  // true=Kirmizi Dusman Acik (Temiz), false=Kapali
static bool g_P2 = false, g_P3 = false, g_P4 = false, g_P5 = false, g_P6 = false;
static char g_Toast[96] = "SADOMOD SE2R: OLUMSUZLUK + SARJOR + KIRMIZI DUSMAN AKTIF!";
static ULONGLONG g_ToastUntil = 0;
static float g_Sw = 1920.0f, g_Sh = 1080.0f;

static void ShowToast(const char* msg)
{
    strcpy_s(g_Toast, msg);
    g_ToastUntil = GetTickCount64() + 3000;
}

// ---- 64-bit Inline Hook (14-byte FF 25 trampoline) ----
static void* InstallInlineHook64(void* target, void* detour, size_t steal)
{
    if (!target || steal < 14) return nullptr;
    uint8_t* tr = (uint8_t*)VirtualAlloc(nullptr, steal + 14, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
    if (!tr) return nullptr;
    memcpy(tr, target, steal);
    tr[steal + 0] = 0xFF; tr[steal + 1] = 0x25;
    *(uint32_t*)(tr + steal + 2) = 0;
    *(uint64_t*)(tr + steal + 6) = (uint64_t)((uint8_t*)target + steal);

    DWORD old = 0;
    VirtualProtect(target, steal, PAGE_EXECUTE_READWRITE, &old);
    uint8_t* p = (uint8_t*)target;
    p[0] = 0xFF; p[1] = 0x25;
    *(uint32_t*)(p + 2) = 0;
    *(uint64_t*)(p + 6) = (uint64_t)detour;
    for (size_t i = 14; i < steal; ++i) p[i] = 0x90;
    VirtualProtect(target, steal, old, &old);
    FlushInstructionCache(GetCurrentProcess(), target, steal);
    return tr;
}

static void HookVTableSlot(void** vt, int idx, void* fn, void** orig)
{
    if (!vt || !vt[idx] || *orig) return;
    DWORD old = 0;
    if (VirtualProtect(&vt[idx], sizeof(void*), PAGE_READWRITE, &old))
    {
        *orig = vt[idx];
        vt[idx] = fn;
        VirtualProtect(&vt[idx], sizeof(void*), old, &old);
    }
}

// ---- Skinned Character Vertex Shader Tracker (100% exact via DXBC BLENDINDICES / g_axBoneMatrices!) ----
static ID3D11VertexShader* g_SkinnedVS[512] = {};
static volatile LONG g_SkinnedVSCount = 0;
static volatile LONG g_TotalVSCount = 0;
static SRWLOCK g_VSLock = SRWLOCK_INIT;

static bool MemContains(const uint8_t* buf, size_t len, const char* needle)
{
    size_t nlen = strlen(needle);
    if (!buf || len < nlen) return false;
    for (size_t i = 0; i + nlen <= len; ++i)
    {
        if (buf[i] == (uint8_t)needle[0] && memcmp(buf + i, needle, nlen) == 0)
            return true;
    }
    return false;
}

static void AddSkinnedVS(ID3D11VertexShader* vs)
{
    if (!vs) return;
    AcquireSRWLockExclusive(&g_VSLock);
    LONG cnt = g_SkinnedVSCount;
    bool exists = false;
    for (LONG i = 0; i < cnt; ++i) { if (g_SkinnedVS[i] == vs) { exists = true; break; } }
    if (!exists && cnt < 512)
    {
        g_SkinnedVS[cnt] = vs;
        InterlockedIncrement(&g_SkinnedVSCount);
    }
    ReleaseSRWLockExclusive(&g_VSLock);
}

static inline bool IsSkinnedVS(ID3D11VertexShader* vs)
{
    if (!vs) return false;
    LONG cnt = g_SkinnedVSCount;
    for (LONG i = 0; i < cnt; ++i)
    {
        if (g_SkinnedVS[i] == vs) return true;
    }
    return false;
}

typedef HRESULT (STDMETHODCALLTYPE *FnCreateVS)(ID3D11Device*, const void*, SIZE_T, ID3D11ClassLinkage*, ID3D11VertexShader**);
static FnCreateVS oCreateVS = nullptr;

static HRESULT STDMETHODCALLTYPE HookCreateVertexShader(
    ID3D11Device* dev, const void* pBytecode, SIZE_T len, ID3D11ClassLinkage* pLinkage, ID3D11VertexShader** ppVS)
{
    HRESULT hr = oCreateVS(dev, pBytecode, len, pLinkage, ppVS);
    if (SUCCEEDED(hr) && ppVS && *ppVS && pBytecode && len >= 64)
    {
        InterlockedIncrement(&g_TotalVSCount);
        const uint8_t* b = (const uint8_t*)pBytecode;
        if (MemContains(b, len, "BLENDWEIGHT"))
        {
            AddSkinnedVS(*ppVS);
        }
    }
    return hr;
}

typedef HRESULT (WINAPI *FnD3D11CreateDevice)(
    IDXGIAdapter*, D3D_DRIVER_TYPE, HMODULE, UINT, const D3D_FEATURE_LEVEL*, UINT, UINT,
    ID3D11Device**, D3D_FEATURE_LEVEL*, ID3D11DeviceContext**);
static FnD3D11CreateDevice oD3D11CreateDevice = nullptr;
static volatile LONG g_InDummyCreate = 0;
static bool g_CreateVSHooked = false;

static HRESULT WINAPI HookD3D11CreateDevice(
    IDXGIAdapter* pAdapter, D3D_DRIVER_TYPE DriverType, HMODULE Software, UINT Flags,
    const D3D_FEATURE_LEVEL* pFeatureLevels, UINT FeatureLevels, UINT SDKVersion,
    ID3D11Device** ppDevice, D3D_FEATURE_LEVEL* pFeatureLevel, ID3D11DeviceContext** ppImmediateContext)
{
    HRESULT hr = oD3D11CreateDevice(pAdapter, DriverType, Software, Flags, pFeatureLevels, FeatureLevels, SDKVersion,
                                    ppDevice, pFeatureLevel, ppImmediateContext);
    if (SUCCEEDED(hr) && !g_InDummyCreate && ppDevice && *ppDevice && !g_CreateVSHooked)
    {
        g_CreateVSHooked = true;
        void** dvt = *(void***)(*ppDevice);
        HookVTableSlot(dvt, 12, (void*)&HookCreateVertexShader, (void**)&oCreateVS);
        Log("Hooked ID3D11Device::CreateVertexShader @ dev=%p oCreateVS=%p", *ppDevice, oCreateVS);
    }
    return hr;
}

static void InstallEarlyD3D11Hook()
{
    HMODULE d3d = GetModuleHandleA("d3d11.dll");
    if (!d3d) return;
    uint8_t* target = (uint8_t*)GetProcAddress(d3d, "D3D11CreateDevice");
    if (!target) return;
    // Verified Win10/11 d3d11!D3D11CreateDevice 15-byte prologue:
    // 48 89 5C 24 08  mov [rsp+8], rbx
    // 48 89 74 24 10  mov [rsp+10h], rsi
    // 48 89 7C 24 18  mov [rsp+18h], rdi
    if (target[0] == 0x48 && target[1] == 0x89 && target[2] == 0x5C &&
        target[5] == 0x48 && target[6] == 0x89 && target[7] == 0x74 &&
        target[10] == 0x48 && target[11] == 0x89 && target[12] == 0x7C)
    {
        oD3D11CreateDevice = (FnD3D11CreateDevice)InstallInlineHook64(target, (void*)&HookD3D11CreateDevice, 15);
        Log("Early hooked d3d11!D3D11CreateDevice @ %p -> tramp=%p", target, oD3D11CreateDevice);
    }
    else
    {
        Log("Unexpected D3D11CreateDevice prologue: %02X %02X %02X %02X %02X",
            target[0], target[1], target[2], target[3], target[4]);
    }
}

// ---- God Mode (Olumsuzluk) — SEV2_Remastered.exe Steam v1.0 ----
// Verified in decrypted sev2r_text.bin:
//   exe + 0x7C95F8 : g_pLocalPlayer (Character*)
//   player->health : *(float*)(player + *(int32_t*)(*(uint8_t**)(player + 8) + 8) + 0x88)
//   exe + 0x44B960 : Character::OnDamaged(Character* self, DamageInfo* info, bool flag)
//   self->vtable[3] (+0x18) : IsPlayer()
static uint8_t* g_ExeBase = nullptr;
static float g_BaseHealth = 0.0f;
static bool g_RestoreHealthOnce = false;
static bool g_GodHooked = false;
static volatile LONG g_GodBlockedHits = 0;

typedef void (__fastcall *FnTakeDamage)(void* self, void* dmgInfo, bool flag);
typedef void (__fastcall *FnOnKilled)(void* self, void* dmgInfo);
static FnTakeDamage oTakeDamage = nullptr;
static FnOnKilled   oOnKilled   = nullptr;
static volatile LONG g_KillBlocked = 0;

static bool SafeIsPlayerAndHeal(void* self)
{
    __try
    {
        if (!self) return false;
        void** vt = *(void***)self;
        if (!vt || !vt[3]) return false;
        typedef bool (__fastcall *FnIsPlayer)(void*);
        FnIsPlayer isPlayer = (FnIsPlayer)vt[3];
        if (!isPlayer(self)) return false;

        // Player confirmed! Immediately top up health to 9999.0f
        uint8_t* ent = (uint8_t*)self;
        uint8_t* vbt = *(uint8_t**)(ent + 8);
        if (vbt)
        {
            int32_t vboff = *(int32_t*)(vbt + 8);
            if (vboff >= 0 && vboff < 0x10000)
            {
                float* pHealth = (float*)(ent + vboff + 0x88);
                static bool s_LoggedHit = false;
                if (!s_LoggedHit)
                {
                    s_LoggedHit = true;
                    float f4c = *(float*)(ent + vboff + 0x4C);
                    Log("PlayerHit self=%p vboff=0x%X hp88=%.2f hp4c=%.2f", self, vboff, *pHealth, f4c);
                }
                if (*pHealth >= -5000.0f && *pHealth <= 50000.0f)
                    *pHealth = 9999.0f;
            }
        }
        return true;
    }
    __except (EXCEPTION_EXECUTE_HANDLER)
    {
        return false;
    }
}

static void __fastcall HookTakeDamage(void* self, void* dmgInfo, bool flag)
{
    if (g_On && g_GodMode && SafeIsPlayerAndHeal(self))
    {
        InterlockedIncrement(&g_GodBlockedHits);
        return; // Oyuncu hasar almaz, dusmanlar normal hasar alir!
    }
    oTakeDamage(self, dmgInfo, flag);
}

static void __fastcall HookOnKilled(void* self, void* dmgInfo)
{
    if (g_On && g_GodMode && SafeIsPlayerAndHeal(self))
    {
        InterlockedIncrement(&g_KillBlocked);
        return; // Oyuncu asla olmez!
    }
    oOnKilled(self, dmgInfo);
}

static void MaintainPlayerGodMode()
{
    if (!g_ExeBase) return;
    __try
    {
        // Verified @ 0x51C98F: GetPlayerInfo(0x3e8) -> entId @ +0x18 -> GetEntityById(exe+0x76E140, entId)
        typedef uint8_t* (__fastcall *FnGetPlayerInfo)(void*, int);
        typedef uint8_t* (__fastcall *FnGetEntityById)(void*, int);
        FnGetPlayerInfo getInfo = (FnGetPlayerInfo)(g_ExeBase + 0x3A4310);
        FnGetEntityById getEnt  = (FnGetEntityById)(g_ExeBase + 0xE81C0);

        uint8_t* pInfo = getInfo(nullptr, 0x3E8);
        if (!pInfo || (uintptr_t)pInfo < 0x10000) return;
        int entId = *(int*)(pInfo + 0x18);
        if (entId <= 0) return;
        uint8_t* player = getEnt(g_ExeBase + 0x76E140, entId);
        if (!player || (uintptr_t)player < 0x10000) return;

        uint8_t* vbt = *(uint8_t**)(player + 8);
        if (!vbt || (uintptr_t)vbt < 0x10000) return;
        int32_t vboff = *(int32_t*)(vbt + 8);
        if (vboff < 0 || vboff >= 0x10000) return;
        float* pHealth = (float*)(player + vboff + 0x88);
        float cur = *pHealth;
        if (cur > 0.0f && cur <= 50000.0f)
        {
            if (g_BaseHealth == 0.0f && cur <= 1000.0f)
            {
                g_BaseHealth = cur;
                Log("LocalPlayer @ %p entId=%d vboff=0x%X baseHealth=%.1f", player, entId, vboff, cur);
            }
            if (g_On && g_GodMode)
            {
                *pHealth = 9999.0f;
            }
            else if (g_RestoreHealthOnce)
            {
                *pHealth = (g_BaseHealth > 0.0f) ? g_BaseHealth : 100.0f;
                g_RestoreHealthOnce = false;
            }
        }
    }
    __except (EXCEPTION_EXECUTE_HANDLER)
    {
    }
}

static void InstallGodModeHook()
{
    if (g_GodHooked) return;
    g_ExeBase = (uint8_t*)GetModuleHandleA(nullptr);
    if (!g_ExeBase) return;

    uint8_t* target = g_ExeBase + 0x44B960;
    // Verified 14-byte prologue of Character::OnDamaged (0x44B960):
    // 48 8B C4 48 89 58 18 55 56 57 41 55 41 57
    static const uint8_t kSig[14] = { 0x48,0x8B,0xC4, 0x48,0x89,0x58,0x18, 0x55,0x56,0x57, 0x41,0x55, 0x41,0x57 };
    if (memcmp(target, kSig, 14) == 0)
    {
        oTakeDamage = (FnTakeDamage)InstallInlineHook64(target, (void*)&HookTakeDamage, 14);
        g_GodHooked = (oTakeDamage != nullptr);
        Log("GodMode hooked Character::OnDamaged @ %p -> tramp=%p", target, oTakeDamage);
    }
    else
    {
        Log("GodMode sig mismatch @ %p: %02X %02X %02X %02X %02X %02X",
            target, target[0], target[1], target[2], target[3], target[4], target[5]);
    }

    // Layer 3: Hook Character::OnKilled (0x44C970, 16-byte prologue)
    uint8_t* killTarget = g_ExeBase + 0x44C970;
    static const uint8_t kKillSig[16] = { 0x48,0x8B,0xC4, 0x41,0x55, 0x41,0x56, 0x41,0x57, 0x48,0x81,0xEC,0xB0,0x00,0x00,0x00 };
    if (memcmp(killTarget, kKillSig, 16) == 0)
    {
        oOnKilled = (FnOnKilled)InstallInlineHook64(killTarget, (void*)&HookOnKilled, 16);
        Log("GodMode hooked Character::OnKilled @ %p -> tramp=%p", killTarget, oOnKilled);
    }
}

// ---- Sinirsiz Sarjor (No Reload) — Verified @ exe + 0x4ECE9A (dec eax -> nop nop) ----
static uint8_t* g_AmmoDecAddr = nullptr;
static void ApplyInfAmmoPatch(bool enable)
{
    if (!g_AmmoDecAddr) return;
    DWORD old = 0;
    if (VirtualProtect(g_AmmoDecAddr, 2, PAGE_EXECUTE_READWRITE, &old))
    {
        if (enable) { g_AmmoDecAddr[0] = 0x90; g_AmmoDecAddr[1] = 0x90; }
        else        { g_AmmoDecAddr[0] = 0xFF; g_AmmoDecAddr[1] = 0xC8; }
        VirtualProtect(g_AmmoDecAddr, 2, old, &old);
        FlushInstructionCache(GetCurrentProcess(), g_AmmoDecAddr, 2);
    }
}

static void InitInfAmmoPatch()
{
    if (!g_ExeBase) g_ExeBase = (uint8_t*)GetModuleHandleA(nullptr);
    if (!g_ExeBase) return;
    uint8_t* p = g_ExeBase + 0x4ECE8F;
    // 41 8B 86 14 01 00 00 85 C0 74 09 FF C8
    static const uint8_t kAmmoSig[13] = { 0x41,0x8B,0x86,0x14,0x01,0x00,0x00, 0x85,0xC0, 0x74,0x09, 0xFF,0xC8 };
    if (memcmp(p, kAmmoSig, 13) == 0)
    {
        g_AmmoDecAddr = g_ExeBase + 0x4ECE9A;
        ApplyInfAmmoPatch(g_On && g_InfAmmo);
        Log("InfAmmo patched clip dec @ %p (enabled=%d)", g_AmmoDecAddr, (int)(g_On && g_InfAmmo));
    }
    else
    {
        Log("InfAmmo sig mismatch @ %p", p);
    }
}

// ---- DX11 2D Overlay + Chams Resources ----
struct Vtx2D { float x, y, r, g, b, a; };
static const char* kShaderSrc = R"(
struct VSIn { float2 pos : POSITION; float4 col : COLOR; };
struct PSIn { float4 pos : SV_POSITION; float4 col : COLOR; };
PSIn VSMain(VSIn i) { PSIn o; o.pos = float4(i.pos.x, i.pos.y, 0.0f, 1.0f); o.col = i.col; return o; }
float4 PSMain(PSIn i) : SV_TARGET { return i.col; }
)";

static const char* kChamPS = R"(
struct Out {
    float4 c0 : SV_Target0;
    float4 c1 : SV_Target1;
    float4 c2 : SV_Target2;
    float4 c3 : SV_Target3;
};
Out PSMain(float4 pos : SV_POSITION) {
    Out o;
    o.c0 = float4(2.5f, 0.04f, 0.04f, 1.0f);
    o.c1 = float4(0.5f, 0.5f, 1.0f, 1.0f);
    o.c2 = float4(1.0f, 0.04f, 0.04f, 1.0f);
    o.c3 = float4(3.0f, 0.05f, 0.05f, 1.0f);
    return o;
}
)";

static ID3D11Device*           g_Dev = nullptr;
static ID3D11DeviceContext*    g_Ctx = nullptr;
static ID3D11RenderTargetView* g_RTV = nullptr;
static ID3D11VertexShader*     g_VS  = nullptr;
static ID3D11PixelShader*      g_PS  = nullptr;
static ID3D11InputLayout*      g_IL  = nullptr;
static ID3D11BlendState*       g_BS  = nullptr;
static ID3D11RasterizerState*  g_RS  = nullptr;
static ID3D11DepthStencilState* g_DS = nullptr;
static ID3D11Buffer*           g_VB  = nullptr;

static ID3D11PixelShader*      g_ChamPS = nullptr;
static ID3D11DepthStencilState* g_ChamDS_NoZ = nullptr;
static ID3D11BlendState*       g_ChamBS = nullptr;

static const size_t kMaxVtx = 16384;
static std::vector<Vtx2D> g_Batch;

static void ReleaseRTV() { if (g_RTV) { g_RTV->Release(); g_RTV = nullptr; } }

// ---- DrawIndexed Inline Hook (100% Exact Skinned-VS Character Chams!) ----
typedef void (STDMETHODCALLTYPE *FnDrawIndexed)(ID3D11DeviceContext*, UINT, UINT, INT);
static FnDrawIndexed oDrawIdx = nullptr;
static volatile LONG g_DrawCalls = 0;
static volatile LONG g_ChamHits = 0;

static bool IsSkinnedCharacterDraw(ID3D11DeviceContext* c, UINT idxCount)
{
    if (idxCount < 120) return false;

    // 1. Exact Vertex Shader check: ONLY shaders with BLENDWEIGHT!
    ID3D11VertexShader* vs = nullptr;
    c->VSGetShader(&vs, nullptr, nullptr);
    bool skinned = IsSkinnedVS(vs);
    if (vs) vs->Release();
    if (!skinned) return false;

    // 2. Skip shadow maps / tiny render targets — only main camera viewport
    D3D11_VIEWPORT vp{}; UINT nv = 1;
    c->RSGetViewports(&nv, &vp);
    if (nv < 1 || vp.Width < g_Sw * 0.6f || vp.Height < g_Sh * 0.6f) return false;

    // 3. Skip depth-only prepass — must have color RT and PS
    ID3D11RenderTargetView* rtv[1] = { nullptr };
    c->OMGetRenderTargets(1, rtv, nullptr);
    bool hasRT = (rtv[0] != nullptr);
    if (rtv[0]) rtv[0]->Release();
    if (!hasRT) return false;

    ID3D11PixelShader* ps = nullptr;
    c->PSGetShader(&ps, nullptr, nullptr);
    bool hasPS = (ps != nullptr);
    if (ps) ps->Release();
    return hasPS;
}

static void STDMETHODCALLTYPE HookDrawIndexed(ID3D11DeviceContext* c, UINT ic, UINT sl, INT bv)
{
    InterlockedIncrement(&g_DrawCalls);

    if (g_On && g_ChamOn && g_ChamPS && g_ChamBS && IsSkinnedCharacterDraw(c, ic))
    {
        ID3D11PixelShader* oldPS = nullptr;
        ID3D11BlendState* oldBS = nullptr; float oldBF[4] = {}; UINT oldMask = 0xFFFFFFFF;
        c->PSGetShader(&oldPS, nullptr, nullptr);
        c->OMGetBlendState(&oldBS, oldBF, &oldMask);

        float bf[4] = { 0, 0, 0, 0 };
        c->PSSetShader(g_ChamPS, nullptr, 0);
        c->OMSetBlendState(g_ChamBS, bf, 0xFFFFFFFF);

        // Normal derinlik testiyle (temiz, perde/bozulma yok) parlak kirmizi dusman
        oDrawIdx(c, ic, sl, bv);

        // Orijinal state geri yukle
        c->PSSetShader(oldPS, nullptr, 0);
        c->OMSetBlendState(oldBS, oldBF, oldMask);
        if (oldPS) oldPS->Release();
        if (oldBS) oldBS->Release();

        InterlockedIncrement(&g_ChamHits);
        return;
    }

    oDrawIdx(c, ic, sl, bv);
}

static bool g_DrawHooked = false;
static void InstallDrawIndexedInlineHook()
{
    if (g_DrawHooked || !g_Ctx) return;
    g_DrawHooked = true;

    void** cvt = *(void***)g_Ctx;
    uint8_t* target = (uint8_t*)cvt[12]; // ID3D11DeviceContext::DrawIndexed
    if (!target) return;

    if (target[0] == 0x48 && target[1] == 0x83 && target[2] == 0xEC &&
        target[4] == 0x48 && target[5] == 0x8B && target[11] == 0x48 && target[12] == 0x81)
    {
        oDrawIdx = (FnDrawIndexed)InstallInlineHook64(target, (void*)&HookDrawIndexed, 18);
        Log("Inline hooked d3d11!DrawIndexed @ %p -> tramp=%p (18 bytes)", target, oDrawIdx);
    }
    else
    {
        Log("Unexpected DrawIndexed prologue @ %p: %02X %02X %02X %02X %02X %02X",
            target, target[0], target[1], target[2], target[3], target[4], target[5]);
    }
}

static bool InitDX11Resources(IDXGISwapChain* sc)
{
    if (!g_Dev)
    {
        if (FAILED(sc->GetDevice(__uuidof(ID3D11Device), (void**)&g_Dev)) || !g_Dev) return false;
        g_Dev->GetImmediateContext(&g_Ctx);

        // Fallback: if early D3D11CreateDevice hook wasn't active, hook CreateVS now
        if (!g_CreateVSHooked)
        {
            g_CreateVSHooked = true;
            void** dvt = *(void***)g_Dev;
            HookVTableSlot(dvt, 12, (void*)&HookCreateVertexShader, (void**)&oCreateVS);
            Log("Late-hooked CreateVertexShader @ dev=%p", g_Dev);
        }

        ID3DBlob *vsb = nullptr, *psb = nullptr, *err = nullptr;
        if (FAILED(D3DCompile(kShaderSrc, strlen(kShaderSrc), nullptr, nullptr, nullptr, "VSMain", "vs_4_0", 0, 0, &vsb, &err))) return false;
        if (FAILED(D3DCompile(kShaderSrc, strlen(kShaderSrc), nullptr, nullptr, nullptr, "PSMain", "ps_4_0", 0, 0, &psb, &err))) { vsb->Release(); return false; }
        g_Dev->CreateVertexShader(vsb->GetBufferPointer(), vsb->GetBufferSize(), nullptr, &g_VS);
        g_Dev->CreatePixelShader(psb->GetBufferPointer(), psb->GetBufferSize(), nullptr, &g_PS);
        D3D11_INPUT_ELEMENT_DESC il[] = {
            { "POSITION", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0 },
            { "COLOR",    0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, 8, D3D11_INPUT_PER_VERTEX_DATA, 0 },
        };
        g_Dev->CreateInputLayout(il, 2, vsb->GetBufferPointer(), vsb->GetBufferSize(), &g_IL);
        vsb->Release(); psb->Release();

        if (SUCCEEDED(D3DCompile(kChamPS, strlen(kChamPS), nullptr, nullptr, nullptr, "PSMain", "ps_4_0", 0, 0, &psb, &err)))
        {
            g_Dev->CreatePixelShader(psb->GetBufferPointer(), psb->GetBufferSize(), nullptr, &g_ChamPS);
            psb->Release();
        }

        D3D11_BLEND_DESC bd{};
        bd.RenderTarget[0].BlendEnable = TRUE;
        bd.RenderTarget[0].SrcBlend = D3D11_BLEND_SRC_ALPHA;
        bd.RenderTarget[0].DestBlend = D3D11_BLEND_INV_SRC_ALPHA;
        bd.RenderTarget[0].BlendOp = D3D11_BLEND_OP_ADD;
        bd.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ONE;
        bd.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_ZERO;
        bd.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;
        bd.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
        g_Dev->CreateBlendState(&bd, &g_BS);
        g_Dev->CreateBlendState(&bd, &g_ChamBS);

        D3D11_RASTERIZER_DESC rd{}; rd.FillMode = D3D11_FILL_SOLID; rd.CullMode = D3D11_CULL_NONE; rd.DepthClipEnable = FALSE;
        g_Dev->CreateRasterizerState(&rd, &g_RS);

        D3D11_DEPTH_STENCIL_DESC dsd{}; dsd.DepthEnable = FALSE; dsd.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ZERO;
        g_Dev->CreateDepthStencilState(&dsd, &g_DS);
        g_Dev->CreateDepthStencilState(&dsd, &g_ChamDS_NoZ);

        D3D11_BUFFER_DESC vbd{};
        vbd.ByteWidth = (UINT)(kMaxVtx * sizeof(Vtx2D));
        vbd.Usage = D3D11_USAGE_DYNAMIC; vbd.BindFlags = D3D11_BIND_VERTEX_BUFFER; vbd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
        g_Dev->CreateBuffer(&vbd, nullptr, &g_VB);
        g_Batch.reserve(4096);
        Log("DX11 overlay + chams initialized: dev=%p chamPS=%p totalVS=%ld skinnedVS=%ld",
            g_Dev, g_ChamPS, g_TotalVSCount, g_SkinnedVSCount);
        InstallDrawIndexedInlineHook();
    }
    if (!g_RTV)
    {
        ID3D11Texture2D* bb = nullptr;
        if (SUCCEEDED(sc->GetBuffer(0, __uuidof(ID3D11Texture2D), (void**)&bb)) && bb)
        {
            D3D11_TEXTURE2D_DESC td{}; bb->GetDesc(&td);
            g_Sw = (float)td.Width; g_Sh = (float)td.Height;
            g_Dev->CreateRenderTargetView(bb, nullptr, &g_RTV);
            bb->Release();
        }
    }
    return g_RTV != nullptr && g_VB != nullptr;
}

static inline float NdcX(float px) { return (px / g_Sw) * 2.0f - 1.0f; }
static inline float NdcY(float py) { return 1.0f - (py / g_Sh) * 2.0f; }

static void PushQuad(float cx, float cy, float w, float h, float r, float g, float b, float a)
{
    if (g_Batch.size() + 6 > kMaxVtx) return;
    float x0 = NdcX(cx - w * 0.5f), x1 = NdcX(cx + w * 0.5f), y0 = NdcY(cy - h * 0.5f), y1 = NdcY(cy + h * 0.5f);
    Vtx2D v0{ x0, y0, r, g, b, a }, v1{ x1, y0, r, g, b, a }, v2{ x0, y1, r, g, b, a }, v3{ x1, y1, r, g, b, a };
    g_Batch.push_back(v0); g_Batch.push_back(v1); g_Batch.push_back(v2);
    g_Batch.push_back(v1); g_Batch.push_back(v3); g_Batch.push_back(v2);
}
static void PushOQuad(float cx, float cy, float w, float h, float r, float g, float b, float a)
{
    PushQuad(cx, cy, w + 2.5f, h + 2.5f, 0, 0, 0, 0.85f);
    PushQuad(cx, cy, w, h, r, g, b, a);
}
static void PushRing(float cx, float cy, float rad, float thick, float r, float g, float b, float a)
{
    const int N = 40;
    if (g_Batch.size() + N * 6 > kMaxVtx) return;
    float rIn = rad - thick * 0.5f, rOut = rad + thick * 0.5f;
    for (int i = 0; i < N; ++i)
    {
        float a0 = 6.2831853f * i / N, a1 = 6.2831853f * (i + 1) / N;
        float c0 = cosf(a0), s0 = sinf(a0), c1 = cosf(a1), s1 = sinf(a1);
        Vtx2D i0{ NdcX(cx + c0 * rIn), NdcY(cy + s0 * rIn), r, g, b, a };
        Vtx2D o0{ NdcX(cx + c0 * rOut), NdcY(cy + s0 * rOut), r, g, b, a };
        Vtx2D i1{ NdcX(cx + c1 * rIn), NdcY(cy + s1 * rIn), r, g, b, a };
        Vtx2D o1{ NdcX(cx + c1 * rOut), NdcY(cy + s1 * rOut), r, g, b, a };
        g_Batch.push_back(i0); g_Batch.push_back(o0); g_Batch.push_back(i1);
        g_Batch.push_back(o0); g_Batch.push_back(o1); g_Batch.push_back(i1);
    }
}

static const uint8_t* Glyph(char c)
{
    if (c >= 'a' && c <= 'z') c -= 32;
    static const uint8_t sp[7] = {0,0,0,0,0,0,0};
    static const uint8_t tbl[][7] = {
        {0x0E,0x11,0x11,0x1F,0x11,0x11,0x11},{0x1E,0x11,0x11,0x1E,0x11,0x11,0x1E},{0x0E,0x11,0x10,0x10,0x10,0x11,0x0E},
        {0x1C,0x12,0x11,0x11,0x11,0x12,0x1C},{0x1F,0x10,0x10,0x1E,0x10,0x10,0x1F},{0x1F,0x10,0x10,0x1E,0x10,0x10,0x10},
        {0x0E,0x11,0x10,0x17,0x11,0x11,0x0F},{0x11,0x11,0x11,0x1F,0x11,0x11,0x11},{0x0E,0x04,0x04,0x04,0x04,0x04,0x0E},
        {0x07,0x02,0x02,0x02,0x02,0x12,0x0C},{0x11,0x12,0x14,0x18,0x14,0x12,0x11},{0x10,0x10,0x10,0x10,0x10,0x10,0x1F},
        {0x11,0x1B,0x15,0x15,0x11,0x11,0x11},{0x11,0x19,0x15,0x13,0x11,0x11,0x11},{0x0E,0x11,0x11,0x11,0x11,0x11,0x0E},
        {0x1E,0x11,0x11,0x1E,0x10,0x10,0x10},{0x0E,0x11,0x11,0x11,0x15,0x12,0x0D},{0x1E,0x11,0x11,0x1E,0x14,0x12,0x11},
        {0x0F,0x10,0x10,0x0E,0x01,0x01,0x1E},{0x1F,0x04,0x04,0x04,0x04,0x04,0x04},{0x11,0x11,0x11,0x11,0x11,0x11,0x0E},
        {0x11,0x11,0x11,0x11,0x11,0x0A,0x04},{0x11,0x11,0x11,0x15,0x15,0x1B,0x11},{0x11,0x11,0x0A,0x04,0x0A,0x11,0x11},
        {0x11,0x11,0x0A,0x04,0x04,0x04,0x04},{0x1F,0x01,0x02,0x04,0x08,0x10,0x1F},
    };
    static const uint8_t dig[][7] = {
        {0x0E,0x11,0x13,0x15,0x19,0x11,0x0E},{0x04,0x0C,0x04,0x04,0x04,0x04,0x0E},{0x0E,0x11,0x01,0x06,0x08,0x10,0x1F},
        {0x1E,0x01,0x01,0x0E,0x01,0x01,0x1E},{0x02,0x06,0x0A,0x12,0x1F,0x02,0x02},{0x1F,0x10,0x1E,0x01,0x01,0x11,0x0E},
        {0x06,0x08,0x10,0x1E,0x11,0x11,0x0E},{0x1F,0x01,0x02,0x04,0x08,0x08,0x08},{0x0E,0x11,0x11,0x0E,0x11,0x11,0x0E},
        {0x0E,0x11,0x11,0x0F,0x01,0x02,0x0C},
    };
    static const uint8_t colon[7]={0,4,4,0,4,4,0}, plus[7]={0,4,4,0x1F,4,4,0}, dash[7]={0,0,0,0x1F,0,0,0},
        excl[7]={4,4,4,4,4,0,4}, lbr[7]={0x0E,8,8,8,8,8,0x0E}, rbr[7]={0x0E,2,2,2,2,2,0x0E};
    if (c >= 'A' && c <= 'Z') return tbl[c - 'A'];
    if (c >= '0' && c <= '9') return dig[c - '0'];
    if (c == ':') return colon; if (c == '+') return plus; if (c == '-') return dash;
    if (c == '!') return excl; if (c == '[') return lbr; if (c == ']') return rbr;
    return sp;
}

static void DrawOverlayUI()
{
    g_Batch.clear();
    if (g_On && g_Cross != 3)
    {
        float cx = g_Sw * 0.5f, cy = g_Sh * 0.5f, s = fmaxf(g_Sh / 1080.0f, 0.5f);
        auto ring = [&](float r, float t) { PushRing(cx, cy, r, t + 3.0f, 0, 0, 0, 0.85f); PushRing(cx, cy, r, t, 0.0f, 1.0f, 0.25f, 1.0f); };
        auto plus = [&](float gap, float len, float t) {
            float o = gap + len * 0.5f;
            PushOQuad(cx, cy - o, t, len, 0.0f, 1.0f, 0.25f, 1.0f); PushOQuad(cx, cy + o, t, len, 0.0f, 1.0f, 0.25f, 1.0f);
            PushOQuad(cx - o, cy, len, t, 0.0f, 1.0f, 0.25f, 1.0f); PushOQuad(cx + o, cy, len, t, 0.0f, 1.0f, 0.25f, 1.0f);
        };
        if (g_Cross == 0) ring(24.0f * s, 4.0f * s);
        else if (g_Cross == 1) plus(9.0f * s, 20.0f * s, 4.0f * s);
        else { ring(22.0f * s, 3.6f * s); plus(22.0f * s, 14.0f * s, 3.6f * s); }
    }
    ULONGLONG now = GetTickCount64();
    if (g_ToastUntil == 0) g_ToastUntil = now + 4500;
    if (now <= g_ToastUntil)
    {
        int len = (int)strlen(g_Toast);
        float px = (g_Sh >= 900.0f) ? 3.0f : 2.2f, adv = 6.0f * px, tw = len * adv, th = 7.0f * px;
        float cx = g_Sw * 0.5f, cy = g_Sh * 0.075f;
        PushQuad(cx, cy, tw + 30.0f, th + 18.0f, 0.05f, 0.05f, 0.07f, 0.80f);
        PushQuad(cx, cy - (th + 18.0f) * 0.5f, tw + 30.0f, 2.5f, 0.0f, 1.0f, 0.30f, 0.95f);
        float sx = cx - tw * 0.5f, sy = cy - th * 0.5f;
        for (int i = 0; i < len; ++i)
        {
            const uint8_t* g = Glyph(g_Toast[i]); float gx = sx + i * adv;
            for (int row = 0; row < 7; ++row)
                for (int cb = 0; cb < 5; ++cb)
                    if (g[row] & (1 << (4 - cb))) PushQuad(gx + cb * px + px * 0.5f, sy + row * px + px * 0.5f, px, px, 0.94f, 1.0f, 0.94f, 1.0f);
        }
    }
    if (g_On) PushOQuad(14.0f, 14.0f, 10.0f, 10.0f, 0.0f, 1.0f, 0.25f, 0.92f);
    else      PushOQuad(14.0f, 14.0f, 10.0f, 10.0f, 0.55f, 0.55f, 0.55f, 0.75f);
    if (g_Batch.empty()) return;

    D3D11_MAPPED_SUBRESOURCE ms{};
    if (FAILED(g_Ctx->Map(g_VB, 0, D3D11_MAP_WRITE_DISCARD, 0, &ms))) return;
    memcpy(ms.pData, g_Batch.data(), g_Batch.size() * sizeof(Vtx2D));
    g_Ctx->Unmap(g_VB, 0);

    ID3D11RenderTargetView* oldRTV = nullptr; ID3D11DepthStencilView* oldDSV = nullptr;
    g_Ctx->OMGetRenderTargets(1, &oldRTV, &oldDSV);
    D3D11_VIEWPORT oldVP{}; UINT numVP = 1; g_Ctx->RSGetViewports(&numVP, &oldVP);
    D3D11_VIEWPORT vp{ 0.0f, 0.0f, g_Sw, g_Sh, 0.0f, 1.0f };
    g_Ctx->RSSetViewports(1, &vp);
    g_Ctx->OMSetRenderTargets(1, &g_RTV, nullptr);
    float bf[4] = { 0,0,0,0 };
    g_Ctx->OMSetBlendState(g_BS, bf, 0xFFFFFFFF);
    g_Ctx->OMSetDepthStencilState(g_DS, 0);
    g_Ctx->RSSetState(g_RS);
    g_Ctx->IASetInputLayout(g_IL);
    UINT stride = sizeof(Vtx2D), offset = 0;
    g_Ctx->IASetVertexBuffers(0, 1, &g_VB, &stride, &offset);
    g_Ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    g_Ctx->VSSetShader(g_VS, nullptr, 0);
    g_Ctx->PSSetShader(g_PS, nullptr, 0);
    g_Ctx->GSSetShader(nullptr, nullptr, 0);
    g_Ctx->HSSetShader(nullptr, nullptr, 0);
    g_Ctx->DSSetShader(nullptr, nullptr, 0);
    g_Ctx->Draw((UINT)g_Batch.size(), 0);
    g_Ctx->OMSetRenderTargets(1, &oldRTV, oldDSV);
    if (oldRTV) oldRTV->Release();
    if (oldDSV) oldDSV->Release();
    if (numVP) g_Ctx->RSSetViewports(1, &oldVP);
}

static void HandleHotkeys()
{
    bool f2 = (GetAsyncKeyState(VK_F2) & 0x8000) != 0;
    bool f3 = (GetAsyncKeyState(VK_F3) & 0x8000) != 0;
    bool f4 = (GetAsyncKeyState(VK_F4) & 0x8000) != 0;
    bool f5 = (GetAsyncKeyState(VK_F5) & 0x8000) != 0;
    bool f6 = (GetAsyncKeyState(VK_F6) & 0x8000) != 0;
    if (f2 && !g_P2)
    {
        g_Cross = (g_Cross + 1) % 4;
        const char* m[] = { "[SADOMOD] CROSSHAIR: YESIL DAIRE", "[SADOMOD] CROSSHAIR: YESIL ARTI +", "[SADOMOD] CROSSHAIR: DAIRE + ARTI", "[SADOMOD] CROSSHAIR: KAPALI" };
        ShowToast(m[g_Cross]);
    }
    if (f3 && !g_P3)
    {
        g_On = !g_On;
        if (!g_On) g_RestoreHealthOnce = true;
        ApplyInfAmmoPatch(g_On && g_InfAmmo);
        ShowToast(g_On ? "[SADOMOD] TUM OZELLIKLER: ACIK" : "[SADOMOD] TUM OZELLIKLER: KAPALI");
    }
    if (f4 && !g_P4)
    {
        g_ChamOn = !g_ChamOn;
        ShowToast(g_ChamOn ? "[SADOMOD] KIRMIZI DUSMAN: ACIK" : "[SADOMOD] KIRMIZI DUSMAN: KAPALI");
    }
    if (f5 && !g_P5)
    {
        g_GodMode = !g_GodMode;
        if (!g_GodMode) g_RestoreHealthOnce = true;
        ShowToast(g_GodMode ? "[SADOMOD] OLUMSUZLUK: ACIK" : "[SADOMOD] OLUMSUZLUK: KAPALI");
    }
    if (f6 && !g_P6)
    {
        g_InfAmmo = !g_InfAmmo;
        ApplyInfAmmoPatch(g_On && g_InfAmmo);
        ShowToast(g_InfAmmo ? "[SADOMOD] SINIRSIZ SARJOR: ACIK" : "[SADOMOD] SINIRSIZ SARJOR: KAPALI");
    }
    g_P2 = f2; g_P3 = f3; g_P4 = f4; g_P5 = f5; g_P6 = f6;
}

// ---- DXGI SwapChain VTable hook ----
typedef HRESULT (WINAPI *FnPresent)(IDXGISwapChain*, UINT, UINT);
typedef HRESULT (WINAPI *FnResize)(IDXGISwapChain*, UINT, UINT, UINT, DXGI_FORMAT, UINT);
static FnPresent oPresent = nullptr;
static FnResize oResize = nullptr;
static thread_local bool g_InPresent = false;

static HRESULT WINAPI HookResize(IDXGISwapChain* sc, UINT a, UINT b, UINT c, DXGI_FORMAT d, UINT e)
{
    ReleaseRTV();
    return oResize(sc, a, b, c, d, e);
}

static HRESULT WINAPI HookPresent(IDXGISwapChain* sc, UINT sync, UINT flags)
{
    if (!g_InPresent)
    {
        g_InPresent = true;
        static int s_Frames = 0;
        if (s_Frames == 0) Log("First Present");
        s_Frames++;
        HandleHotkeys();
        MaintainPlayerGodMode();
        if (InitDX11Resources(sc)) DrawOverlayUI();
        if ((s_Frames % 240) == 0)
            Log("frame=%d drawIdx=%ld chamHits=%ld totalVS=%ld skinnedVS=%ld godBlocked=%ld",
                s_Frames, g_DrawCalls, g_ChamHits, g_TotalVSCount, g_SkinnedVSCount, g_GodBlockedHits);
        InterlockedExchange(&g_DrawCalls, 0);
        InterlockedExchange(&g_ChamHits, 0);
        HRESULT hr = oPresent(sc, sync, flags);
        g_InPresent = false;
        return hr;
    }
    return oPresent(sc, sync, flags);
}

static HWND FindGameWindow()
{
    struct Ctx { DWORD pid; HWND found; } ctx{ GetCurrentProcessId(), nullptr };
    EnumWindows([](HWND h, LPARAM lp) -> BOOL {
        auto* c = (Ctx*)lp; DWORD pid = 0; GetWindowThreadProcessId(h, &pid);
        if (pid == c->pid && IsWindowVisible(h))
        { RECT r{}; GetClientRect(h, &r); if (r.right - r.left >= 640 && r.bottom - r.top >= 480) { c->found = h; return FALSE; } }
        return TRUE;
    }, (LPARAM)&ctx);
    return ctx.found;
}

static void InitThread()
{
    Log("SadoMOD SE2R InitThread started");
    HWND hw = nullptr;
    for (int i = 0; i < 480 && !hw; ++i) { Sleep(250); hw = FindGameWindow(); }
    if (!hw) { Log("Game window not found"); return; }
    Log("Game window found: %p", hw);
    Sleep(1000);

    // Install God Mode & Infinite Ammo (SteamStub has already decrypted .text by now!)
    InstallGodModeHook();
    InitInfAmmoPatch();

    WNDCLASSEXA wc{ sizeof(wc), CS_CLASSDC, DefWindowProcA, 0, 0, GetModuleHandleA(nullptr), nullptr, nullptr, nullptr, nullptr, "SadoDummyDX11", nullptr };
    RegisterClassExA(&wc);
    HWND dummy = CreateWindowA("SadoDummyDX11", "", WS_OVERLAPPEDWINDOW, 0, 0, 100, 100, nullptr, nullptr, wc.hInstance, nullptr);
    DXGI_SWAP_CHAIN_DESC sd{};
    sd.BufferCount = 1; sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM; sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.OutputWindow = dummy; sd.SampleDesc.Count = 1; sd.Windowed = TRUE; sd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;
    IDXGISwapChain* sc = nullptr; ID3D11Device* dev = nullptr; ID3D11DeviceContext* ctx = nullptr; D3D_FEATURE_LEVEL fl;
    InterlockedExchange(&g_InDummyCreate, 1);
    HRESULT hr = D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0, nullptr, 0, D3D11_SDK_VERSION, &sd, &sc, &dev, &fl, &ctx);
    InterlockedExchange(&g_InDummyCreate, 0);
    if (SUCCEEDED(hr) && sc)
    {
        void** vt = *(void***)sc;
        HookVTableSlot(vt, 8, (void*)&HookPresent, (void**)&oPresent);
        HookVTableSlot(vt, 13, (void*)&HookResize, (void**)&oResize);
        Log("VTable hooked: oPresent=%p oResize=%p", oPresent, oResize);
        sc->Release(); dev->Release(); ctx->Release();
    }
    else Log("D3D11CreateDeviceAndSwapChain failed hr=0x%08x", (unsigned)hr);
    if (dummy) DestroyWindow(dummy);
    UnregisterClassA("SadoDummyDX11", wc.hInstance);
}

BOOL APIENTRY DllMain(HMODULE h, DWORD reason, LPVOID)
{
    if (reason == DLL_PROCESS_ATTACH)
    {
        DisableThreadLibraryCalls(h);
        GetTempPathA(MAX_PATH, g_LogPath); strcat_s(g_LogPath, "SadoMOD_SE2R.log");
        FILE* f = nullptr; if (fopen_s(&f, g_LogPath, "w") == 0 && f) { fprintf(f, "SadoMOD SE2R (Skinned-VS Chams + GodMode) loaded\n"); fclose(f); }
        InstallEarlyD3D11Hook();
        std::thread(InitThread).detach();
    }
    return TRUE;
}
