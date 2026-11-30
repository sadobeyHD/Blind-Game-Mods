// SadoMOD - Crysis Remastered (64-bit version.dll proxy + DirectX 11 Overlay + CryEngine Runtime Hook)
// Varsayilan: HEPSI ACIK!
//   F2 : Yesil Crosshair (Daire / Arti + / Daire+Arti / Kapali)
//   F3 : Tum Ozellikler Ac / Kapat (Olumsuzluk + Sinirsiz Mermi + Sinirsiz Nanosuit + Tum Silahlar)
//   F4 : Kirmizi Dusman Isaretci Modu
//   F5 : Tum Silahlar + Mermi Ver (i_giveallitems)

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
#include <atomic>

#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "dxgi.lib")
#pragma comment(lib, "d3dcompiler.lib")

// ---- version.dll 64-bit Proxy ----
static HMODULE g_RealVer = nullptr;
static void EnsureRealVer()
{
    if (g_RealVer) return;
    char sys[MAX_PATH];
    GetSystemDirectoryA(sys, MAX_PATH);
    strcat_s(sys, "\\version.dll");
    g_RealVer = LoadLibraryA(sys);
}

#define FWD_PROC(ret, name, params, args) \
    extern "C" ret WINAPI Proxy_##name params { \
        EnsureRealVer(); \
        typedef ret (WINAPI *Fn) params; \
        static Fn fn = nullptr; \
        if (!fn && g_RealVer) fn = (Fn)GetProcAddress(g_RealVer, #name); \
        return fn ? fn args : (ret)0; \
    }

FWD_PROC(BOOL,  GetFileVersionInfoA,        (LPCSTR a, DWORD b, DWORD c, LPVOID d), (a,b,c,d))
FWD_PROC(DWORD, GetFileVersionInfoByHandle, (DWORD a, HANDLE b, LPVOID* c, LPDWORD d), (a,b,c,d))
FWD_PROC(BOOL,  GetFileVersionInfoExA,      (DWORD a, LPCSTR b, DWORD c, DWORD d, LPVOID e), (a,b,c,d,e))
FWD_PROC(BOOL,  GetFileVersionInfoExW,      (DWORD a, LPCWSTR b, DWORD c, DWORD d, LPVOID e), (a,b,c,d,e))
FWD_PROC(DWORD, GetFileVersionInfoSizeA,    (LPCSTR a, LPDWORD b), (a,b))
FWD_PROC(DWORD, GetFileVersionInfoSizeExA,  (DWORD a, LPCSTR b, LPDWORD c), (a,b,c))
FWD_PROC(DWORD, GetFileVersionInfoSizeExW,  (DWORD a, LPCWSTR b, LPDWORD c), (a,b,c))
FWD_PROC(DWORD, GetFileVersionInfoSizeW,    (LPCWSTR a, LPDWORD b), (a,b))
FWD_PROC(BOOL,  GetFileVersionInfoW,        (LPCWSTR a, DWORD b, DWORD c, LPVOID d), (a,b,c,d))
FWD_PROC(DWORD, VerFindFileA,               (DWORD a, LPCSTR b, LPCSTR c, LPCSTR d, LPSTR e, PUINT f, LPSTR g, PUINT h), (a,b,c,d,e,f,g,h))
FWD_PROC(DWORD, VerFindFileW,               (DWORD a, LPCWSTR b, LPCWSTR c, LPCWSTR d, LPWSTR e, PUINT f, LPWSTR g, PUINT h), (a,b,c,d,e,f,g,h))
FWD_PROC(DWORD, VerInstallFileA,            (DWORD a, LPCSTR b, LPCSTR c, LPCSTR d, LPCSTR e, LPCSTR f, LPSTR g, PUINT h), (a,b,c,d,e,f,g,h))
FWD_PROC(DWORD, VerInstallFileW,            (DWORD a, LPCWSTR b, LPCWSTR c, LPCWSTR d, LPCWSTR e, LPCWSTR f, LPWSTR g, PUINT h), (a,b,c,d,e,f,g,h))
FWD_PROC(DWORD, VerLanguageNameA,           (DWORD a, LPSTR b, DWORD c), (a,b,c))
FWD_PROC(DWORD, VerLanguageNameW,           (DWORD a, LPWSTR b, DWORD c), (a,b,c))
FWD_PROC(BOOL,  VerQueryValueA,             (LPCVOID a, LPCSTR b, LPVOID* c, PUINT d), (a,b,c,d))
FWD_PROC(BOOL,  VerQueryValueW,             (LPCVOID a, LPCWSTR b, LPVOID* c, PUINT d), (a,b,c,d))

// ---- Logging ----
static char g_LogPath[MAX_PATH] = {};
static void Log(const char* fmt, ...)
{
    if (!g_LogPath[0])
    {
        GetTempPathA(MAX_PATH, g_LogPath);
        strcat_s(g_LogPath, "SadoMOD_Crysis1.log");
    }
    FILE* f = nullptr;
    if (fopen_s(&f, g_LogPath, "a") == 0 && f)
    {
        va_list a; va_start(a, fmt); vfprintf(f, fmt, a); va_end(a); fputc('\n', f); fclose(f);
    }
}

// ---- Mod State ----
static bool g_On = true;
static int  g_Cross = 0;       // 0=Daire, 1=Arti, 2=Daire+Arti, 3=Kapali
static int  g_Look = 0;        // 0=Buyuk, 1=Normal, 2=Ince
static bool g_P2 = false, g_P3 = false, g_P4 = false, g_P5 = false;

static char      g_Toast[96] = "SADOMOD CRYSIS REMASTERED AKTIF!";
static ULONGLONG g_ToastUntil = 0;
static float     g_Sw = 1920.0f, g_Sh = 1080.0f;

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
    g_ToastUntil = GetTickCount64() + 3000;
    PlayToggleSound(soundKind);
}

// ---- CryEngine Runtime Scanner + Entity ESP (gEnv=base+0x22EEAF0, pConsole=+0x38, pEntitySystem=+0x78) ----
static bool     g_EngineScanned = false;
static uint8_t* g_Env = nullptr;
static void*    g_Console = nullptr;
static void*    g_EntitySys = nullptr;
static void*    g_Renderer = nullptr;

typedef void (*FnExecStr)(void* pConsole, const char* cmd, bool silent, bool defer);
typedef bool (*FnProjToScreen)(void* pRenderer, float ptx, float pty, float ptz, float* sx, float* sy, float* sz);
typedef void* (*FnGetEntityIt)(void* pEntSys);
typedef void (*FnItVoid)(void* pIt);
typedef void* (*FnItNext)(void* pIt);
typedef const char* (*FnEntName)(void* pEnt);

static FnExecStr      g_ExecStr = nullptr;
static FnProjToScreen g_ProjFn = nullptr;
static int            g_EntNameSlot = -1;
static int            g_EntPosOff = -1;

struct ScreenEnemyBox { float fx, fy, hx, hy; };
static ScreenEnemyBox g_Enemies[64];
static int            g_EnemyCount = 0;

static void ExecCryCmd(const char* cmd)
{
    if (!g_Console || !g_ExecStr || !cmd) return;
    __try { g_ExecStr(g_Console, cmd, true, false); }
    __except (EXCEPTION_EXECUTE_HANDLER) { Log("ExecCryCmd EXC: %s", cmd); }
}

static void ApplyCrysisCheats(bool enable, bool giveWeapons)
{
    if (!g_Console || !g_ExecStr) return;
    ExecCryCmd("con_restricted 0");
    if (enable)
    {
        ExecCryCmd("g_godMode 1");
        ExecCryCmd("i_unlimitedammo 1");
        ExecCryCmd("g_playerHealthValue 9999");
        ExecCryCmd("g_suitArmorHealthValue 9999");
        ExecCryCmd("g_suitCloakEnergyDrainAdjuster 0");
        ExecCryCmd("g_suitCloakEnergyDrainWhenDamaged 0");
        ExecCryCmd("g_suitRecoilEnergyCost 0");
        ExecCryCmd("g_suitSpeedEnergyConsumption 0");
        ExecCryCmd("g_suitSpeedEnergyConsumptionClassicSuit 0");
        ExecCryCmd("g_suitArmorModeEnergyDrainClassicSuit 0");
        ExecCryCmd("g_suitPowerJumpEnergyConsumptionClassic 0");
        if (giveWeapons)
        {
            ExecCryCmd("i_giveallitems");
            ExecCryCmd("i_giveammo");
        }
        Log("Crysis cheats ON (weapons=%d)", (int)giveWeapons);
    }
    else
    {
        ExecCryCmd("g_godMode 0");
        ExecCryCmd("i_unlimitedammo 0");
        Log("Crysis cheats OFF");
    }
}

static bool IsPrintableAscii(const char* s)
{
    if (!s || (uintptr_t)s < 0x10000 || (uintptr_t)s > 0x7FFFFFFFFFFF) return false;
    __try
    {
        int n = 0;
        for (; n < 64 && s[n]; ++n)
            if ((unsigned char)s[n] < 0x20 || (unsigned char)s[n] > 0x7E) return false;
        return n >= 3 && n < 64;
    }
    __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}

static bool IsLikelyEnemyName(const char* name)
{
    if (!name || !name[0]) return false;
    // Exclude player & friendly squad
    auto hasCI = [](const char* hay, const char* needle) -> bool {
        size_t nl = strlen(needle);
        for (const char* p = hay; *p; ++p)
        {
            size_t i = 0;
            while (i < nl && p[i] && tolower((unsigned char)p[i]) == tolower((unsigned char)needle[i])) ++i;
            if (i == nl) return true;
        }
        return false;
    };
    if (hasCI(name, "dude") || hasCI(name, "player") || hasCI(name, "prophet") || hasCI(name, "psycho") ||
        hasCI(name, "jester") || hasCI(name, "aztec") || hasCI(name, "dead") || hasCI(name, "corpse") ||
        hasCI(name, "camera") || hasCI(name, "light") || hasCI(name, "sound") || hasCI(name, "trigger"))
        return false;

    return hasCI(name, "grunt") || hasCI(name, "korean") || hasCI(name, "kpa") || hasCI(name, "soldier") ||
           hasCI(name, "nk_") || hasCI(name, "enemy") || hasCI(name, "officer") || hasCI(name, "sniper") ||
           hasCI(name, "alien") || hasCI(name, "trooper") || hasCI(name, "scout") || hasCI(name, "hunter") ||
           hasCI(name, "nanosuit") || hasCI(name, "rifle") || hasCI(name, "guard") || hasCI(name, "patrol") ||
           hasCI(name, "ai_") || hasCI(name, "human");
}

// Find Matrix34 m_worldTM inside IEntity (orthonormal 3x3 rotation + translation at [3],[7],[11])
static int DetectEntityPosOffset(void* ent)
{
    __try
    {
        const float* f = (const float*)ent;
        // Scan offsets 0x20..0x180 (in 4-byte steps) for a 3x4 row-major Matrix34
        for (int off = 0x20; off <= 0x160; off += 4)
        {
            const float* m = (const float*)((uint8_t*)ent + off);
            float r0 = m[0]*m[0] + m[1]*m[1] + m[2]*m[2];
            float r1 = m[4]*m[4] + m[5]*m[5] + m[6]*m[6];
            float r2 = m[8]*m[8] + m[9]*m[9] + m[10]*m[10];
            if (fabsf(r0 - 1.0f) < 0.05f && fabsf(r1 - 1.0f) < 0.05f && fabsf(r2 - 1.0f) < 0.05f)
            {
                float d01 = m[0]*m[4] + m[1]*m[5] + m[2]*m[6];
                if (fabsf(d01) < 0.05f)
                {
                    float tx = m[3], ty = m[7], tz = m[11];
                    if (fabsf(tx) > 1.0f && fabsf(tx) < 8192.0f && fabsf(ty) > 1.0f && fabsf(ty) < 8192.0f && tz > -200.0f && tz < 4096.0f)
                        return off;
                }
            }
        }
    }
    __except (EXCEPTION_EXECUTE_HANDLER) {}
    return -1;
}

static bool TryProject(float wx, float wy, float wz, float& px, float& py)
{
    if (!g_Renderer || !g_ProjFn) return false;
    __try
    {
        float sx = 0, sy = 0, sz = 0;
        g_ProjFn(g_Renderer, wx, wy, wz, &sx, &sy, &sz);
        if (sz <= 0.0f || sz >= 1.0f) return false;
        px = sx * g_Sw * 0.01f;
        py = sy * g_Sh * 0.01f;
        return (px > -250.0f && px < g_Sw + 250.0f && py > -250.0f && py < g_Sh + 250.0f);
    }
    __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}

static void CalibrateRendererAndEntities()
{
    if (!g_Env || !g_EntitySys) return;
    __try
    {
        // 1. Find pRenderer (try gEnv+0x58 first, then gEnv+0xC8, gEnv+0x60, gEnv+0x50)
        if (!g_Renderer)
        {
            static const int kCand[] = { 0x58, 0xC8, 0x50, 0x60 };
            for (int off : kCand)
            {
                void* r = *(void**)(g_Env + off);
                if (!r) continue;
                __try
                {
                    void** vt = *(void***)r;
                    FnProjToScreen fn = (FnProjToScreen)vt[0x2E0 / 8];
                    float sx = -999, sy = -999, sz = -999;
                    fn(r, 100.0f, 100.0f, 50.0f, &sx, &sy, &sz);
                    if (sx != -999.0f && sy != -999.0f && isfinite(sx) && isfinite(sy))
                    {
                        g_Renderer = r;
                        g_ProjFn = fn;
                        Log("Calibrated pRenderer at gEnv+0x%02X=%p fn=%p (test=%.1f,%.1f,%.3f)", off, r, fn, sx, sy, sz);
                        break;
                    }
                }
                __except (EXCEPTION_EXECUTE_HANDLER) {}
            }
        }

        // 2. Calibrate IEntity::GetName slot & Matrix34 m_worldTM offset
        if (g_EntNameSlot < 0 || g_EntPosOff < 0)
        {
            void** esVt = *(void***)g_EntitySys;
            FnGetEntityIt fnIt = (FnGetEntityIt)esVt[0x78 / 8];
            void* pIt = fnIt(g_EntitySys);
            if (!pIt) return;
            void** itVt = *(void***)pIt;
            ((FnItVoid)itVt[6])(pIt); // MoveFirst
            for (int k = 0; k < 200; ++k)
            {
                void* ent = ((FnItNext)itVt[4])(pIt); // Next
                if (!ent) break;
                if (g_EntPosOff < 0)
                {
                    int po = DetectEntityPosOffset(ent);
                    if (po >= 0) { g_EntPosOff = po; Log("Calibrated IEntity m_worldTM off=0x%X", po); }
                }
                if (g_EntNameSlot < 0)
                {
                    void** eVt = *(void***)ent;
                    for (int sl = 8; sl <= 18; ++sl)
                    {
                        __try
                        {
                            const char* nm = ((FnEntName)eVt[sl])(ent);
                            if (IsPrintableAscii(nm))
                            {
                                g_EntNameSlot = sl;
                                Log("Calibrated IEntity::GetName slot=%d sample='%s'", sl, nm);
                                break;
                            }
                        }
                        __except (EXCEPTION_EXECUTE_HANDLER) {}
                    }
                }
                if (g_EntNameSlot >= 0 && g_EntPosOff >= 0) break;
            }
            ((FnItVoid)itVt[2])(pIt); // Release
        }
    }
    __except (EXCEPTION_EXECUTE_HANDLER) { Log("Calibrate EXC"); }
}

static void UpdateCrysisEnemies()
{
    g_EnemyCount = 0;
    if (!g_On || !g_EntitySys || !g_Renderer || !g_ProjFn || g_EntNameSlot < 0 || g_EntPosOff < 0) return;

    __try
    {
        void** esVt = *(void***)g_EntitySys;
        FnGetEntityIt fnIt = (FnGetEntityIt)esVt[0x78 / 8];
        void* pIt = fnIt(g_EntitySys);
        if (!pIt) return;
        void** itVt = *(void***)pIt;
        ((FnItVoid)itVt[6])(pIt); // MoveFirst

        while (g_EnemyCount < 64)
        {
            void* ent = ((FnItNext)itVt[4])(pIt);
            if (!ent) break;
            void** eVt = *(void***)ent;
            const char* nm = ((FnEntName)eVt[g_EntNameSlot])(ent);
            if (!IsPrintableAscii(nm) || !IsLikelyEnemyName(nm)) continue;

            const float* m = (const float*)((uint8_t*)ent + g_EntPosOff);
            float wx = m[3], wy = m[7], wz = m[11];
            if (!isfinite(wx) || !isfinite(wy) || !isfinite(wz)) continue;

            float fx, fy, hx, hy;
            if (!TryProject(wx, wy, wz, fx, fy)) continue;
            if (!TryProject(wx, wy, wz + 1.75f, hx, hy)) continue;

            g_Enemies[g_EnemyCount++] = { fx, fy, hx, hy };
        }
        ((FnItVoid)itVt[2])(pIt); // Release
    }
    __except (EXCEPTION_EXECUTE_HANDLER) {}
}

static void ScanCryEngineOnce()
{
    if (g_EngineScanned) return;
    g_EngineScanned = true;

    __try
    {
        uint8_t* base = (uint8_t*)GetModuleHandleA(nullptr);
        if (!base) return;
        g_Env = *(uint8_t**)(base + 0x22EEAF0);
        if (g_Env)
        {
            g_Console   = *(void**)(g_Env + 0x38);
            g_EntitySys = *(void**)(g_Env + 0x78);
        }
        Log("gEnv=%p pConsole=%p pEntitySys=%p", g_Env, g_Console, g_EntitySys);

        if (g_Console)
        {
            void** vt = *(void***)g_Console;
            g_ExecStr = (FnExecStr)vt[0x110 / 8];
            Log("g_ExecStr=%p (slot 34) READY!", g_ExecStr);
            if (g_On) ApplyCrysisCheats(true, true);
        }
    }
    __except (EXCEPTION_EXECUTE_HANDLER)
    {
        Log("CryEngine scan exception");
    }
}

// ---- DirectX 11 2D Batched Renderer ----
struct Vtx2D {
    float x, y;
    float r, g, b, a;
};

static const char* kShaderSrc = R"(
struct VSIn {
    float2 pos : POSITION;
    float4 col : COLOR;
};
struct PSIn {
    float4 pos : SV_POSITION;
    float4 col : COLOR;
};
PSIn VSMain(VSIn i) {
    PSIn o;
    o.pos = float4(i.pos.x, i.pos.y, 0.0f, 1.0f);
    o.col = i.col;
    return o;
}
float4 PSMain(PSIn i) : SV_TARGET {
    return i.col;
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
static const size_t            kMaxVtx = 16384;
static std::vector<Vtx2D>      g_Batch;

static void ReleaseRTV()
{
    if (g_RTV) { g_RTV->Release(); g_RTV = nullptr; }
}

static bool InitDX11Resources(IDXGISwapChain* sc)
{
    if (!g_Dev)
    {
        if (FAILED(sc->GetDevice(__uuidof(ID3D11Device), (void**)&g_Dev)) || !g_Dev)
            return false;
        g_Dev->GetImmediateContext(&g_Ctx);

        ID3DBlob* vsb = nullptr, *psb = nullptr, *err = nullptr;
        if (FAILED(D3DCompile(kShaderSrc, strlen(kShaderSrc), nullptr, nullptr, nullptr, "VSMain", "vs_4_0", 0, 0, &vsb, &err)))
            return false;
        if (FAILED(D3DCompile(kShaderSrc, strlen(kShaderSrc), nullptr, nullptr, nullptr, "PSMain", "ps_4_0", 0, 0, &psb, &err)))
        { vsb->Release(); return false; }

        g_Dev->CreateVertexShader(vsb->GetBufferPointer(), vsb->GetBufferSize(), nullptr, &g_VS);
        g_Dev->CreatePixelShader(psb->GetBufferPointer(), psb->GetBufferSize(), nullptr, &g_PS);

        D3D11_INPUT_ELEMENT_DESC il[] = {
            { "POSITION", 0, DXGI_FORMAT_R32G32_FLOAT,       0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0 },
            { "COLOR",    0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, 8, D3D11_INPUT_PER_VERTEX_DATA, 0 },
        };
        g_Dev->CreateInputLayout(il, 2, vsb->GetBufferPointer(), vsb->GetBufferSize(), &g_IL);
        vsb->Release(); psb->Release();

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

        D3D11_RASTERIZER_DESC rd{};
        rd.FillMode = D3D11_FILL_SOLID;
        rd.CullMode = D3D11_CULL_NONE;
        rd.DepthClipEnable = FALSE;
        g_Dev->CreateRasterizerState(&rd, &g_RS);

        D3D11_DEPTH_STENCIL_DESC dsd{};
        dsd.DepthEnable = FALSE;
        g_Dev->CreateDepthStencilState(&dsd, &g_DS);

        D3D11_BUFFER_DESC vbd{};
        vbd.ByteWidth = (UINT)(kMaxVtx * sizeof(Vtx2D));
        vbd.Usage = D3D11_USAGE_DYNAMIC;
        vbd.BindFlags = D3D11_BIND_VERTEX_BUFFER;
        vbd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
        g_Dev->CreateBuffer(&vbd, nullptr, &g_VB);
        g_Batch.reserve(4096);
        Log("DX11 overlay initialized: dev=%p", g_Dev);
    }

    if (!g_RTV)
    {
        ID3D11Texture2D* bb = nullptr;
        if (SUCCEEDED(sc->GetBuffer(0, __uuidof(ID3D11Texture2D), (void**)&bb)) && bb)
        {
            D3D11_TEXTURE2D_DESC td{};
            bb->GetDesc(&td);
            g_Sw = (float)td.Width;
            g_Sh = (float)td.Height;
            g_Dev->CreateRenderTargetView(bb, nullptr, &g_RTV);
            bb->Release();
        }
    }
    return g_RTV != nullptr && g_VB != nullptr;
}

static inline float ToNdcX(float px) { return (px / g_Sw) * 2.0f - 1.0f; }
static inline float ToNdcY(float py) { return 1.0f - (py / g_Sh) * 2.0f; }

static void PushQuad(float cx, float cy, float w, float h, float r, float g, float b, float a)
{
    if (g_Batch.size() + 6 > kMaxVtx) return;
    float x0 = ToNdcX(cx - w * 0.5f), x1 = ToNdcX(cx + w * 0.5f);
    float y0 = ToNdcY(cy - h * 0.5f), y1 = ToNdcY(cy + h * 0.5f);
    Vtx2D v0{ x0, y0, r, g, b, a }, v1{ x1, y0, r, g, b, a };
    Vtx2D v2{ x0, y1, r, g, b, a }, v3{ x1, y1, r, g, b, a };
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
        float a0 = 6.2831853f * i / N;
        float a1 = 6.2831853f * (i + 1) / N;
        float c0 = cosf(a0), s0 = sinf(a0), c1 = cosf(a1), s1 = sinf(a1);
        Vtx2D i0{ ToNdcX(cx + c0 * rIn),  ToNdcY(cy + s0 * rIn),  r, g, b, a };
        Vtx2D o0{ ToNdcX(cx + c0 * rOut), ToNdcY(cy + s0 * rOut), r, g, b, a };
        Vtx2D i1{ ToNdcX(cx + c1 * rIn),  ToNdcY(cy + s1 * rIn),  r, g, b, a };
        Vtx2D o1{ ToNdcX(cx + c1 * rOut), ToNdcY(cy + s1 * rOut), r, g, b, a };
        g_Batch.push_back(i0); g_Batch.push_back(o0); g_Batch.push_back(i1);
        g_Batch.push_back(o0); g_Batch.push_back(o1); g_Batch.push_back(i1);
    }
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

static void DrawOverlayUI()
{
    g_Batch.clear();

    // 0. Kirmizi Taktik Dusman Kutulari (4 kose cerceve + yari saydam kirmizi dolgu)
    for (int i = 0; i < g_EnemyCount; ++i)
    {
        const auto& e = g_Enemies[i];
        float cx = (e.fx + e.hx) * 0.5f;
        float top = fminf(e.hy, e.fy), bot = fmaxf(e.hy, e.fy);
        float h = bot - top;
        if (h < 22.0f) h = 22.0f;
        if (h > g_Sh * 0.88f) h = g_Sh * 0.88f;
        float w = h * (g_Look == 0 ? 0.54f : (g_Look == 2 ? 0.36f : 0.45f));
        float cy = (top + bot) * 0.5f;

        float fillA = (g_Look == 0) ? 0.34f : ((g_Look == 2) ? 0.14f : 0.24f);
        float lineA = (g_Look == 2) ? 0.82f : 1.0f;
        float th = fminf(fmaxf(h * 0.025f, 2.2f), 4.8f);
        float arm = fminf(fmaxf(w * 0.28f, 8.0f), 28.0f);

        PushQuad(cx, cy, w, h, 1.0f, 0.06f, 0.06f, fillA);
        float l = cx - w * 0.5f, r = cx + w * 0.5f;
        PushQuad(l + arm * 0.5f, top, arm, th, 1.0f, 0.14f, 0.14f, lineA);
        PushQuad(l, top + arm * 0.5f, th, arm, 1.0f, 0.14f, 0.14f, lineA);
        PushQuad(r - arm * 0.5f, top, arm, th, 1.0f, 0.14f, 0.14f, lineA);
        PushQuad(r, top + arm * 0.5f, th, arm, 1.0f, 0.14f, 0.14f, lineA);
        PushQuad(l + arm * 0.5f, bot, arm, th, 1.0f, 0.14f, 0.14f, lineA);
        PushQuad(l, bot - arm * 0.5f, th, arm, 1.0f, 0.14f, 0.14f, lineA);
        PushQuad(r - arm * 0.5f, bot, arm, th, 1.0f, 0.14f, 0.14f, lineA);
        PushQuad(r, bot - arm * 0.5f, th, arm, 1.0f, 0.14f, 0.14f, lineA);
    }

    // 1. Yesil Crosshair
    if (g_Cross != 3)
    {
        float cx = g_Sw * 0.5f, cy = g_Sh * 0.5f, s = fmaxf(g_Sh / 1080.0f, 0.5f);
        auto ring = [&](float r, float t) {
            PushRing(cx, cy, r, t + 3.0f, 0, 0, 0, 0.85f);
            PushRing(cx, cy, r, t, 0.0f, 1.0f, 0.25f, 1.0f);
        };
        auto plus = [&](float gap, float len, float t) {
            float o = gap + len * 0.5f;
            PushOQuad(cx, cy - o, t, len, 0.0f, 1.0f, 0.25f, 1.0f);
            PushOQuad(cx, cy + o, t, len, 0.0f, 1.0f, 0.25f, 1.0f);
            PushOQuad(cx - o, cy, len, t, 0.0f, 1.0f, 0.25f, 1.0f);
            PushOQuad(cx + o, cy, len, t, 0.0f, 1.0f, 0.25f, 1.0f);
        };
        if (g_Cross == 0) ring(24.0f * s, 4.0f * s);
        else if (g_Cross == 1) plus(9.0f * s, 20.0f * s, 4.0f * s);
        else { ring(22.0f * s, 3.6f * s); plus(22.0f * s, 14.0f * s, 3.6f * s); }
    }

    // 2. Ust Bildirim Bandi (tek DX11 batch - sifir bozulma!)
    ULONGLONG now = GetTickCount64();
    if (g_ToastUntil == 0) g_ToastUntil = now + 4500;
    if (now <= g_ToastUntil)
    {
        int len = (int)strlen(g_Toast);
        if (len > 0)
        {
            float px = (g_Sh >= 900.0f) ? 3.0f : 2.2f;
            float adv = 6.0f * px, tw = len * adv, th = 7.0f * px;
            float cx = g_Sw * 0.5f, cy = g_Sh * 0.075f;
            PushQuad(cx, cy, tw + 30.0f, th + 18.0f, 0.05f, 0.05f, 0.07f, 0.80f);
            PushQuad(cx, cy - (th + 18.0f) * 0.5f, tw + 30.0f, 2.5f, 0.0f, 1.0f, 0.30f, 0.95f);
            float sx = cx - tw * 0.5f, sy = cy - th * 0.5f;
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
                            PushQuad(gx + colb * px + px * 0.5f, sy + row * px + px * 0.5f, px, px, 0.94f, 1.0f, 0.94f, 1.0f);
                }
            }
        }
    }

    // 3. Sol ust durum noktasi
    if (g_On) PushOQuad(14.0f, 14.0f, 10.0f, 10.0f, 0.0f, 1.0f, 0.25f, 0.92f);
    else      PushOQuad(14.0f, 14.0f, 10.0f, 10.0f, 0.55f, 0.55f, 0.55f, 0.75f);

    if (g_Batch.empty()) return;

    D3D11_MAPPED_SUBRESOURCE ms{};
    if (FAILED(g_Ctx->Map(g_VB, 0, D3D11_MAP_WRITE_DISCARD, 0, &ms))) return;
    memcpy(ms.pData, g_Batch.data(), g_Batch.size() * sizeof(Vtx2D));
    g_Ctx->Unmap(g_VB, 0);

    // Save minimal state
    ID3D11RenderTargetView* oldRTV = nullptr;
    ID3D11DepthStencilView* oldDSV = nullptr;
    g_Ctx->OMGetRenderTargets(1, &oldRTV, &oldDSV);
    D3D11_VIEWPORT oldVP{}; UINT numVP = 1;
    g_Ctx->RSGetViewports(&numVP, &oldVP);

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

    // Restore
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
        ApplyCrysisCheats(g_On, g_On);
        if (g_On) ShowToast("[SADOMOD] TUM OZELLIKLER: ACIK", 1);
        else      ShowToast("[SADOMOD] TUM OZELLIKLER: KAPALI", 0);
    }
    if (f4 && !g_P4)
    {
        g_Look = (g_Look + 1) % 3;
        if (g_Look == 0) ShowToast("[SADOMOD] ISARETCI: BUYUK", 2);
        else if (g_Look == 1) ShowToast("[SADOMOD] ISARETCI: NORMAL", 2);
        else ShowToast("[SADOMOD] ISARETCI: INCE", 2);
    }
    if (f5 && !g_P5)
    {
        ApplyCrysisCheats(true, true);
        ShowToast("[SADOMOD] TUM SILAHLAR + MERMI VERILDI!", 1);
    }

    g_P2 = f2; g_P3 = f3; g_P4 = f4; g_P5 = f5;
}

// ---- DXGI SwapChain Hook (Temiz VTable degisimi - Steam Overlay & Win11 %100 uyumlu!) ----
typedef HRESULT (WINAPI *FnPresent)(IDXGISwapChain*, UINT, UINT);
typedef HRESULT (WINAPI *FnPresent1)(IDXGISwapChain*, UINT, UINT, const void*);
typedef HRESULT (WINAPI *FnResize)(IDXGISwapChain*, UINT, UINT, UINT, DXGI_FORMAT, UINT);
static FnPresent  oPresent  = nullptr;
static FnPresent1 oPresent1 = nullptr;
static FnResize   oResize   = nullptr;
static thread_local bool g_InPresent = false;

static HRESULT WINAPI HookResize(IDXGISwapChain* sc, UINT a, UINT b, UINT c, DXGI_FORMAT d, UINT e)
{
    ReleaseRTV();
    return oResize(sc, a, b, c, d, e);
}

static void OnPresentFrame(IDXGISwapChain* sc)
{
    static int s_Frames = 0;
    if (s_Frames == 60) ScanCryEngineOnce();
    if (s_Frames == 0) Log("Present frame=0 dev=%p sw=%.0f sh=%.0f", g_Dev, g_Sw, g_Sh);
    if (s_Frames > 60 && (s_Frames % 120) == 0 && (!g_Renderer || g_EntNameSlot < 0 || g_EntPosOff < 0))
        CalibrateRendererAndEntities();
    s_Frames++;

    HandleHotkeys();
    if (InitDX11Resources(sc))
    {
        UpdateCrysisEnemies();
        DrawOverlayUI();
    }
}

static HRESULT WINAPI HookPresent(IDXGISwapChain* sc, UINT sync, UINT flags)
{
    if (!g_InPresent)
    {
        g_InPresent = true;
        OnPresentFrame(sc);
        HRESULT hr = oPresent(sc, sync, flags);
        g_InPresent = false;
        return hr;
    }
    return oPresent(sc, sync, flags);
}

static HRESULT WINAPI HookPresent1(IDXGISwapChain* sc, UINT sync, UINT flags, const void* params)
{
    if (!g_InPresent)
    {
        g_InPresent = true;
        OnPresentFrame(sc);
        HRESULT hr = oPresent1(sc, sync, flags, params);
        g_InPresent = false;
        return hr;
    }
    return oPresent1(sc, sync, flags, params);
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

static HWND FindGameWindow()
{
    struct Ctx { DWORD pid; HWND found; } ctx{ GetCurrentProcessId(), nullptr };
    EnumWindows([](HWND h, LPARAM lp) -> BOOL {
        auto* c = (Ctx*)lp;
        DWORD pid = 0;
        GetWindowThreadProcessId(h, &pid);
        if (pid == c->pid && IsWindowVisible(h))
        {
            RECT r{}; GetClientRect(h, &r);
            if (r.right - r.left >= 640 && r.bottom - r.top >= 480)
            {
                c->found = h;
                return FALSE;
            }
        }
        return TRUE;
    }, (LPARAM)&ctx);
    return ctx.found;
}

static void InitThread()
{
    Log("SadoMOD Crysis Remastered InitThread started - waiting for game window");

    // Oyun penceresi acilana kadar bekle (DXGI / SteamOverlay baslatma kilitlenmesini %100 onler!)
    HWND gameHwnd = nullptr;
    for (int i = 0; i < 240 && !gameHwnd; ++i)
    {
        Sleep(250);
        gameHwnd = FindGameWindow();
    }
    if (!gameHwnd) { Log("Game window not found, aborting hook"); return; }
    Log("Game window found: %p", gameHwnd);
    Sleep(1000);

    WNDCLASSEXA wc{ sizeof(wc), CS_CLASSDC, DefWindowProcA, 0, 0, GetModuleHandleA(nullptr), nullptr, nullptr, nullptr, nullptr, "SadoDummyDX11", nullptr };
    RegisterClassExA(&wc);
    HWND hwnd = CreateWindowA("SadoDummyDX11", "", WS_OVERLAPPEDWINDOW, 0, 0, 100, 100, nullptr, nullptr, wc.hInstance, nullptr);

    DXGI_SWAP_CHAIN_DESC sd{};
    sd.BufferCount = 1;
    sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.OutputWindow = hwnd;
    sd.SampleDesc.Count = 1;
    sd.Windowed = TRUE;
    sd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

    IDXGISwapChain* sc = nullptr;
    ID3D11Device* dev = nullptr;
    ID3D11DeviceContext* ctx = nullptr;
    D3D_FEATURE_LEVEL fl;
    HRESULT hr = D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0, nullptr, 0, D3D11_SDK_VERSION, &sd, &sc, &dev, &fl, &ctx);
    if (SUCCEEDED(hr) && sc)
    {
        void** vt = *(void***)sc;
        HookVTableSlot(vt, 8,  (void*)&HookPresent, (void**)&oPresent);
        HookVTableSlot(vt, 13, (void*)&HookResize,  (void**)&oResize);
        Log("VTable hooked OK: vt=%p oPresent=%p oResize=%p", vt, oPresent, oResize);
        sc->Release();
        dev->Release();
        ctx->Release();
    }
    else
    {
        Log("D3D11CreateDeviceAndSwapChain failed hr=0x%08x", (unsigned)hr);
    }
    if (hwnd) DestroyWindow(hwnd);
    UnregisterClassA("SadoDummyDX11", wc.hInstance);
}

BOOL APIENTRY DllMain(HMODULE h, DWORD reason, LPVOID)
{
    if (reason == DLL_PROCESS_ATTACH)
    {
        DisableThreadLibraryCalls(h);
        GetTempPathA(MAX_PATH, g_LogPath);
        strcat_s(g_LogPath, "SadoMOD_Crysis1.log");
        FILE* f = nullptr;
        if (fopen_s(&f, g_LogPath, "w") == 0 && f) { fprintf(f, "SadoMOD Crysis Remastered loaded\n"); fclose(f); }
        std::thread(InitThread).detach();
    }
    return TRUE;
}
