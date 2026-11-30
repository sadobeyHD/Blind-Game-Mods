// SadoMOD - Max Payne 1 (32-bit d3d8.dll proxy)
// Dogrudan oyun motoru komut calistiricisi (konsol/F12 gerektirmez!)
// Tuslar (varsayilan: HEPSI ACIK):
//   F2 : Yesil crosshair (Daire / Arti / Daire+Arti / Kapali)
//   F3 : Olumsuzluk + Tum Silahlar + Sinirsiz Mermi (Ac / Kapat)
//   F4 : Tum Silahlar + Mermi + Agri Kesici Yenile
#include "d3d8_min.h"
#include <cmath>
#include <cstdio>
#include <cstring>
#include <thread>

struct Vtx { float x, y, z, rhw; D3DCOLOR c; };
struct XObjectID { int a; int b; };

static bool g_On = true;
static int  g_Cross = 0;
static bool g_AppliedThisLevel = false;
static bool g_P2 = false, g_P3 = false, g_P4 = false;

static char g_LogPath[MAX_PATH];
static void Log(const char* fmt, ...)
{
    FILE* f = nullptr;
    if (fopen_s(&f, g_LogPath, "a") == 0 && f)
    {
        va_list a; va_start(a, fmt); vfprintf(f, fmt, a); va_end(a); fputc('\n', f); fclose(f);
    }
}

// ---- Hafif seviye algilama hook'u (sadece karakter cizimi sayaci) ----
static volatile LONG g_SkinCalls = 0;
typedef void (__thiscall *FnSkinProc)(void*, const void*, int, void*);
static FnSkinProc oSkinProc = nullptr;
static bool g_Hooked = false;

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

static void __fastcall HookSkinProc(void* self, void*, const void* vobj, int idx, void* sb)
{
    InterlockedIncrement(&g_SkinCalls);
    oSkinProc(self, vobj, idx, sb);
}

static void InstallEngineHooks()
{
    if (g_Hooked) return;
    HMODULE drv = GetModuleHandleA("e2_d3d8_driver_mfc.dll");
    if (!drv) return;
    oSkinProc = (FnSkinProc)Hook((uint8_t*)drv + 0x1B290, (void*)&HookSkinProc, 10);
    Log("hooks: skinProc=%p", oSkinProc);
    g_Hooked = true;
}

// ---- Max Payne 1 Yerel Motor Komut Calistiricisi (MaxPayne.exe) ----
// 0x511C10: X_ObjectID copy ctor (__thiscall, ret 4)
// 0x512CB0: LookupSenderName(X_ObjectID by val, ret 8) -> const char*
// 0x51E7C0: ParseMessage(ECX=cmd, EDX=senderName, ret 0) -> X_Message*
// 0x51B6A0: DispatchMessage(ECX=msg, EDX=&senderId, 0, 0, ret 8)
// 0x51FDF0: FreeMessage(ECX=msg, ret 0)
static bool ExecMP1Command(const char* cmd)
{
    if (!cmd || !*cmd) return false;
    HMODULE exe = GetModuleHandleA(nullptr);
    if ((uintptr_t)exe != 0x00400000) return false;

    XObjectID sender = { -1, -1 };
    XObjectID* pSender = &sender;
    void* msg = nullptr;
    __try
    {
        void* objMap = *(void**)0x008ABC30;
        if (!objMap) return false;

        __asm
        {
            mov  edi, pSender
            sub  esp, 8
            mov  ecx, esp
            push edi
            mov  eax, 0x00511C10
            call eax
            mov  eax, 0x00512CB0
            call eax

            mov  edx, eax
            mov  ecx, cmd
            mov  eax, 0x0051E7C0
            call eax
            mov  msg, eax

            test eax, eax
            jz   skip_dispatch
            push 0
            push 0
            mov  edx, pSender
            mov  ecx, eax
            mov  eax, 0x0051B6A0
            call eax
            mov  ecx, msg
            mov  eax, 0x0051FDF0
            call eax
        skip_dispatch:
        }
        return msg != nullptr;
    }
    __except (EXCEPTION_EXECUTE_HANDLER)
    {
        Log("exec EXC: %s", cmd);
        return false;
    }
}

static void ApplyAllWeaponsAndAmmo()
{
    static const char* kWeapons[] = {
        "leadpipe", "baseballbat", "beretta", "berettadual", "deserteagle",
        "sawedshotgun", "pumpshotgun", "ingram", "ingramdual", "sniper",
        "mp5", "coltcommando", "jackhammer", "m79", "grenade", "molotov", "painkiller"
    };
    int ok = 0;
    char buf[128];
    for (const char* w : kWeapons)
    {
        sprintf_s(buf, "player->c_pickupweapon( \"%s\" );", w);
        if (ExecMP1Command(buf)) ++ok;
        sprintf_s(buf, "player->c_pickupammo( \"%s\", 999 );", w);
        ExecMP1Command(buf);
        sprintf_s(buf, "player->C_SetInfiniteAmmo( \"%s\", 1 );", w);
        ExecMP1Command(buf);
    }
    ExecMP1Command("player->C_SetInfiniteAmmo( \"empty\", 1 );");
    Log("weapons applied: %d/%zu", ok, sizeof(kWeapons) / sizeof(kWeapons[0]));
}

static void ApplyGodMode(bool enable)
{
    if (enable)
    {
        bool a = ExecMP1Command("player->C_SetImmortal( false );");
        bool b = ExecMP1Command("player->C_SetHealth( 1 );");
        bool c = ExecMP1Command("player->C_SetImmortal( true );");
        Log("god ON: %d %d %d", (int)a, (int)b, (int)c);
    }
    else
    {
        bool a = ExecMP1Command("player->C_SetImmortal( false );");
        Log("god OFF: %d", (int)a);
    }
}

// ---- Cizim + Bildirim Yazisi + Ses ----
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

static char g_Toast[96] = "SADOMOD MP1 AKTIF!";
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
    g_ToastUntil = GetTickCount64() + 2800;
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

static void Hotkeys(bool inLevel)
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
        if (g_On)
        {
            if (inLevel)
            {
                ApplyGodMode(true);
                ApplyAllWeaponsAndAmmo();
                g_AppliedThisLevel = true;
            }
            ShowToast("[SADOMOD] OLUMSUZLUK + SILAHLAR: ACIK", 1);
        }
        else
        {
            if (inLevel) ApplyGodMode(false);
            ShowToast("[SADOMOD] OLUMSUZLUK: KAPALI", 0);
        }
    }
    if (f4 && !g_P4)
    {
        if (inLevel)
        {
            ApplyAllWeaponsAndAmmo();
            if (g_On) ApplyGodMode(true);
            ShowToast("[SADOMOD] TUM SILAHLAR + MERMI VERILDI!", 1);
        }
        else
        {
            ShowToast("[SADOMOD] ONCE BIR BOLUME GIRIN", 0);
        }
    }

    g_P2 = f2; g_P3 = f3; g_P4 = f4;
}

// ---- D3D8 Hook'lari ----
static HMODULE g_Real; static IDirect3D8* (__stdcall *pReal)(UINT);
typedef HRESULT(__stdcall* FnCreateDev)(IDirect3D8*, UINT, DWORD, HWND, DWORD, void*, IDirect3DDevice8**);
typedef HRESULT(__stdcall* FnEnd)(IDirect3DDevice8*);
typedef HRESULT(__stdcall* FnReset)(IDirect3DDevice8*, void*);
static FnCreateDev oCreate; static FnEnd oEnd; static FnReset oReset;
static DWORD g_SB = 0; static bool g_DevHooked = false;

static HRESULT __stdcall HookReset(IDirect3DDevice8* d, void* pp)
{
    if (g_SB) { d3d8_vt::DeleteStateBlock(d, g_SB); g_SB = 0; }
    return oReset(d, pp);
}

static HRESULT __stdcall HookEnd(IDirect3DDevice8* d)
{
    InstallEngineHooks();

    // 3D karakter cizimi aktifse bolum icindeyiz (ana menu/yukleme ekrani degil)
    static LONG s_PrevSkin = 0;
    static int  s_ActiveFrames = 0;
    static int  s_IdleFrames = 0;
    LONG curSkin = g_SkinCalls;
    if (curSkin != s_PrevSkin)
    {
        s_PrevSkin = curSkin;
        s_ActiveFrames++;
        s_IdleFrames = 0;
    }
    else
    {
        s_IdleFrames++;
        if (s_IdleFrames > 120)
        {
            s_ActiveFrames = 0;
            g_AppliedThisLevel = false; // yeni bolum / kayit yuklenince tekrar uygula
        }
    }
    bool inLevel = (s_ActiveFrames >= 30);

    Hotkeys(inLevel);

    // Bolume girince varsayilan olarak otomatik Olumsuzluk + Tum Silahlar + Sinirsiz Mermi uygula
    if (g_On && !g_AppliedThisLevel && s_ActiveFrames >= 90)
    {
        g_AppliedThisLevel = true;
        ApplyGodMode(true);
        ApplyAllWeaponsAndAmmo();
        ShowToast("[SADOMOD] OLUMSUZLUK + TUM SILAHLAR AKTIF!", 1);
    }

    static int fr = 0;
    if ((fr++ % 240) == 0)
        Log("f=%d skin=%ld active=%d inLevel=%d applied=%d on=%d", fr, curSkin, s_ActiveFrames, (int)inLevel, (int)g_AppliedThisLevel, (int)g_On);

    if (!g_SB) d3d8_vt::CreateStateBlock(d, D3DSBT_ALL, &g_SB);
    if (g_SB) d3d8_vt::CaptureStateBlock(d, g_SB);
    D3DVIEWPORT8 vp{}; d3d8_vt::GetViewport(d, &vp);
    if (vp.Width > 100 && vp.Height > 100)
    {
        float sw = (float)vp.Width, sh = (float)vp.Height;
        d3d8_vt::SetPixelShader(d, 0); d3d8_vt::SetTexture(d, 0, nullptr);
        d3d8_vt::SetTSS(d, 0, D3DTSS_COLOROP, D3DTOP_SELECTARG1); d3d8_vt::SetTSS(d, 0, D3DTSS_COLORARG1, D3DTA_DIFFUSE);
        d3d8_vt::SetTSS(d, 0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1); d3d8_vt::SetTSS(d, 0, D3DTSS_ALPHAARG1, D3DTA_DIFFUSE);
        d3d8_vt::SetRenderState(d, D3DRS_ALPHABLENDENABLE, TRUE); d3d8_vt::SetRenderState(d, D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
        d3d8_vt::SetRenderState(d, D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA); d3d8_vt::SetRenderState(d, D3DRS_ALPHATESTENABLE, FALSE);
        d3d8_vt::SetRenderState(d, D3DRS_LIGHTING, FALSE); d3d8_vt::SetRenderState(d, D3DRS_FOGENABLE, FALSE);
        d3d8_vt::SetRenderState(d, D3DRS_CULLMODE, D3DCULL_NONE); d3d8_vt::SetRenderState(d, D3DRS_SHADEMODE, D3DSHADE_GOURAUD);
        d3d8_vt::SetRenderState(d, D3DRS_FILLMODE, D3DFILL_SOLID); d3d8_vt::SetRenderState(d, D3DRS_ZWRITEENABLE, FALSE);
        d3d8_vt::SetRenderState(d, D3DRS_ZENABLE, FALSE);
        d3d8_vt::SetVertexShader(d, D3DFVF_XYZRHW | D3DFVF_DIFFUSE);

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
        GetTempPathA(MAX_PATH, g_LogPath); strcat_s(g_LogPath, "SadoMOD_MP1.log");
        FILE* f = nullptr; if (fopen_s(&f, g_LogPath, "w") == 0 && f) { fprintf(f, "MP1 SadoMOD (Native Engine) loaded\n"); fclose(f); }
    }
    return TRUE;
}
