#pragma once
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cstdint>

// Minimal Direct3D 8 tanimlari (DX8.1 vtable sirasi birebir)
typedef DWORD D3DCOLOR;
#define D3DCOLOR_ARGB(a,r,g,b) ((D3DCOLOR)((((a)&0xff)<<24)|(((r)&0xff)<<16)|(((g)&0xff)<<8)|((b)&0xff)))

struct D3DVIEWPORT8 { DWORD X, Y, Width, Height; float MinZ, MaxZ; };
struct IDirect3D8;
struct IDirect3DDevice8;

enum D3DRENDERSTATETYPE {
    D3DRS_ZENABLE = 7, D3DRS_FILLMODE = 8, D3DRS_SHADEMODE = 9, D3DRS_ZWRITEENABLE = 14,
    D3DRS_ALPHATESTENABLE = 15, D3DRS_SRCBLEND = 19, D3DRS_DESTBLEND = 20, D3DRS_CULLMODE = 22,
    D3DRS_ALPHABLENDENABLE = 27, D3DRS_FOGENABLE = 28, D3DRS_LIGHTING = 137, D3DRS_AMBIENT = 139, D3DRS_TEXTUREFACTOR = 60
};
enum D3DTEXTURESTAGESTATETYPE { D3DTSS_COLOROP = 1, D3DTSS_COLORARG1 = 2, D3DTSS_ALPHAOP = 4, D3DTSS_COLORARG2 = 3, D3DTSS_ALPHAARG1 = 5 };
enum D3DPRIMITIVETYPE { D3DPT_TRIANGLELIST = 4, D3DPT_TRIANGLESTRIP = 5 };
enum D3DSTATEBLOCKTYPE { D3DSBT_ALL = 1 };

#define D3DCULL_NONE 1
#define D3DBLEND_SRCALPHA 5
#define D3DBLEND_INVSRCALPHA 6
#define D3DTOP_SELECTARG1 2
#define D3DTA_DIFFUSE 0
#define D3DTA_TEXTURE 2
#define D3DTA_TFACTOR 3
#define D3DTOP_MODULATE 4
#define D3DTOP_ADD 7
#define D3DSHADE_GOURAUD 2
#define D3DFILL_SOLID 3
#define D3DFVF_XYZRHW 0x004
#define D3DFVF_DIFFUSE 0x040

namespace d3d8_vt
{
    constexpr int ID3D8_CreateDevice = 15;
    constexpr int DEV_Reset = 14, DEV_EndScene = 35, DEV_GetViewport = 41, DEV_SetRenderState = 50,
        DEV_ApplyStateBlock = 54, DEV_CaptureStateBlock = 55, DEV_DeleteStateBlock = 56, DEV_CreateStateBlock = 57,
        DEV_SetTexture = 61, DEV_SetTextureStageState = 63, DEV_DrawIndexedPrimitive = 70, DEV_DrawPrimitiveUP = 72,
        DEV_SetVertexShader = 76, DEV_SetPixelShader = 88;

    inline void** VT(void* o) { return *reinterpret_cast<void***>(o); }
    template <class F> inline F Fn(IDirect3DDevice8* d, int i) { return reinterpret_cast<F>(VT(d)[i]); }

    inline HRESULT GetViewport(IDirect3DDevice8* d, D3DVIEWPORT8* v) { return Fn<HRESULT(__stdcall*)(void*, D3DVIEWPORT8*)>(d, DEV_GetViewport)(d, v); }
    inline HRESULT GetRenderState(IDirect3DDevice8* d, D3DRENDERSTATETYPE s, DWORD* v) { return Fn<HRESULT(__stdcall*)(void*, D3DRENDERSTATETYPE, DWORD*)>(d, 51)(d, s, v); }
    inline HRESULT GetTSS(IDirect3DDevice8* d, DWORD st, D3DTEXTURESTAGESTATETYPE t, DWORD* v) { return Fn<HRESULT(__stdcall*)(void*, DWORD, D3DTEXTURESTAGESTATETYPE, DWORD*)>(d, 62)(d, st, t, v); }
    inline HRESULT SetRenderState(IDirect3DDevice8* d, D3DRENDERSTATETYPE s, DWORD v) { return Fn<HRESULT(__stdcall*)(void*, D3DRENDERSTATETYPE, DWORD)>(d, DEV_SetRenderState)(d, s, v); }
    inline HRESULT CreateStateBlock(IDirect3DDevice8* d, D3DSTATEBLOCKTYPE t, DWORD* tok) { return Fn<HRESULT(__stdcall*)(void*, D3DSTATEBLOCKTYPE, DWORD*)>(d, DEV_CreateStateBlock)(d, t, tok); }
    inline HRESULT CaptureStateBlock(IDirect3DDevice8* d, DWORD tok) { return Fn<HRESULT(__stdcall*)(void*, DWORD)>(d, DEV_CaptureStateBlock)(d, tok); }
    inline HRESULT ApplyStateBlock(IDirect3DDevice8* d, DWORD tok) { return Fn<HRESULT(__stdcall*)(void*, DWORD)>(d, DEV_ApplyStateBlock)(d, tok); }
    inline HRESULT DeleteStateBlock(IDirect3DDevice8* d, DWORD tok) { return Fn<HRESULT(__stdcall*)(void*, DWORD)>(d, DEV_DeleteStateBlock)(d, tok); }
    inline HRESULT SetTexture(IDirect3DDevice8* d, DWORD st, void* t) { return Fn<HRESULT(__stdcall*)(void*, DWORD, void*)>(d, DEV_SetTexture)(d, st, t); }
    inline HRESULT SetTSS(IDirect3DDevice8* d, DWORD st, D3DTEXTURESTAGESTATETYPE t, DWORD v) { return Fn<HRESULT(__stdcall*)(void*, DWORD, D3DTEXTURESTAGESTATETYPE, DWORD)>(d, DEV_SetTextureStageState)(d, st, t, v); }
    inline HRESULT SetVertexShader(IDirect3DDevice8* d, DWORD h) { return Fn<HRESULT(__stdcall*)(void*, DWORD)>(d, DEV_SetVertexShader)(d, h); }
    inline HRESULT SetPixelShader(IDirect3DDevice8* d, DWORD h) { return Fn<HRESULT(__stdcall*)(void*, DWORD)>(d, DEV_SetPixelShader)(d, h); }
    inline HRESULT DrawUP(IDirect3DDevice8* d, D3DPRIMITIVETYPE p, UINT n, const void* data, UINT stride) { return Fn<HRESULT(__stdcall*)(void*, D3DPRIMITIVETYPE, UINT, const void*, UINT)>(d, DEV_DrawPrimitiveUP)(d, p, n, data, stride); }
}
