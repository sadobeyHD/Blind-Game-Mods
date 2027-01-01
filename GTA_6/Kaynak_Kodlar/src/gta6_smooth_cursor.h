#pragma once
#include <windows.h>
#include <mmsystem.h>
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include "main.h"

// SadoMOD GTA 6 — 250 Hz Donanim Destekli (DWM Layered) Akici Fare Imleci
// - Oyun script dongusunden (~28 FPS) tamamen bagimsiz calisir.
// - ViceHook getMouseState(&ms) (thread-safe) uzerinden ~250 Hz konum okur.
// - 4x4 supersampled anti-aliased yuksek kontrastli ok bitmap'i sadece boyut/renk
//   degistiginde uretilir; harekette yalnizca SetWindowPos (sifir yeniden cizim) kullanir.
namespace sado_cursor
{
    class Engine
    {
    public:
        static constexpr int kBmpSize = 96;
        static constexpr int kHotX = 6;
        static constexpr int kHotY = 6;

        void Start(HMODULE hMod)
        {
            if (m_thread)
                return;
            m_module = hMod;
            m_stop.store(false, std::memory_order_release);
            m_visibleOnScreen.store(false, std::memory_order_release);
            m_thread = CreateThread(nullptr, 0, &Engine::ThreadProc, this, 0, nullptr);
        }

        void Sync(bool menuOpen, HWND gameHwnd, int sizeIdx, uint32_t colorRgba)
        {
            m_menuOpen.store(menuOpen, std::memory_order_release);
            m_gameHwnd.store(gameHwnd, std::memory_order_release);
            m_sizeIdx.store(std::clamp(sizeIdx, 0, 4), std::memory_order_release);
            m_colorRgba.store(colorRgba, std::memory_order_release);
        }

        bool IsVisibleOnScreen() const
        {
            return m_visibleOnScreen.load(std::memory_order_acquire);
        }

        void RequestStopNoWait()
        {
            m_stop.store(true, std::memory_order_release);
            m_visibleOnScreen.store(false, std::memory_order_release);
            HWND hw = m_hwnd.load(std::memory_order_acquire);
            if (hw && IsWindow(hw))
                PostMessageW(hw, WM_NULL, 0, 0);
        }

        void Stop()
        {
            RequestStopNoWait();
            if (m_thread)
            {
                WaitForSingleObject(m_thread, 80);
                CloseHandle(m_thread);
                m_thread = nullptr;
            }
        }

    private:
        struct Pt { float x, y; };

        static bool PointInPoly(float px, float py, const Pt* poly, int n)
        {
            bool inside = false;
            for (int i = 0, j = n - 1; i < n; j = i++)
            {
                float xi = poly[i].x, yi = poly[i].y;
                float xj = poly[j].x, yj = poly[j].y;
                bool intersect = ((yi > py) != (yj > py)) &&
                    (px < (xj - xi) * (py - yi) / ((yj - yi) + 1e-12f) + xi);
                if (intersect)
                    inside = !inside;
            }
            return inside;
        }

        static void RenderArrowPixels(uint32_t* pixels, int sizeIdx, uint32_t fillRgba)
        {
            static constexpr float kSizesPx[5] = { 22.0f, 30.0f, 40.0f, 52.0f, 66.0f };
            float s = kSizesPx[std::clamp(sizeIdx, 0, 4)];
            float b = std::max(2.4f, s * 0.085f);
            float ox = static_cast<float>(kHotX);
            float oy = static_cast<float>(kHotY);

            Pt outPoly[7] = {
                { ox - b,             oy - b * 1.15f        },
                { ox - b,             oy + s * 1.06f + b    },
                { ox + s * 0.30f,     oy + s * 0.78f + b * 0.4f },
                { ox + s * 0.51f - b * 0.2f, oy + s * 1.18f + b * 0.7f },
                { ox + s * 0.70f + b * 0.5f, oy + s * 1.08f + b * 0.4f },
                { ox + s * 0.49f + b * 0.4f, oy + s * 0.69f },
                { ox + s * 0.85f + b, oy + s * 0.66f + b * 0.1f }
            };
            Pt inPoly[7] = {
                { ox,                 oy                    },
                { ox,                 oy + s * 0.96f        },
                { ox + s * 0.28f,     oy + s * 0.72f        },
                { ox + s * 0.49f,     oy + s * 1.10f        },
                { ox + s * 0.61f,     oy + s * 1.03f        },
                { ox + s * 0.42f,     oy + s * 0.66f        },
                { ox + s * 0.74f,     oy + s * 0.62f        }
            };

            float fr = static_cast<float>((fillRgba >> 24) & 0xFFu);
            float fg = static_cast<float>((fillRgba >> 16) & 0xFFu);
            float fb = static_cast<float>((fillRgba >>  8) & 0xFFu);
            float fa = static_cast<float>((fillRgba >>  0) & 0xFFu) / 255.0f;

            constexpr float br = 5.0f, bg = 8.0f, bb = 14.0f, ba = 245.0f / 255.0f;

            int maxX = std::min(kBmpSize, static_cast<int>(std::ceil(ox + s * 0.90f + b + 2.0f)));
            int maxY = std::min(kBmpSize, static_cast<int>(std::ceil(oy + s * 1.24f + b + 2.0f)));

            for (int i = 0; i < kBmpSize * kBmpSize; ++i)
                pixels[i] = 0u;

            for (int y = 0; y < maxY; ++y)
            {
                for (int x = 0; x < maxX; ++x)
                {
                    float accR = 0.0f, accG = 0.0f, accB = 0.0f, accA = 0.0f;
                    for (int sy = 0; sy < 4; ++sy)
                    {
                        float py = static_cast<float>(y) + (static_cast<float>(sy) + 0.5f) * 0.25f;
                        for (int sx = 0; sx < 4; ++sx)
                        {
                            float px = static_cast<float>(x) + (static_cast<float>(sx) + 0.5f) * 0.25f;
                            if (PointInPoly(px, py, inPoly, 7))
                            {
                                accR += fr * fa;
                                accG += fg * fa;
                                accB += fb * fa;
                                accA += fa;
                            }
                            else if (PointInPoly(px, py, outPoly, 7))
                            {
                                accR += br * ba;
                                accG += bg * ba;
                                accB += bb * ba;
                                accA += ba;
                            }
                        }
                    }
                    if (accA > 0.001f)
                    {
                        constexpr float inv16 = 1.0f / 16.0f;
                        uint32_t a8 = static_cast<uint32_t>(std::clamp(std::lround(accA * inv16 * 255.0f), 0l, 255l));
                        uint32_t r8 = static_cast<uint32_t>(std::clamp(std::lround(accR * inv16), 0l, static_cast<long>(a8)));
                        uint32_t g8 = static_cast<uint32_t>(std::clamp(std::lround(accG * inv16), 0l, static_cast<long>(a8)));
                        uint32_t b8 = static_cast<uint32_t>(std::clamp(std::lround(accB * inv16), 0l, static_cast<long>(a8)));
                        pixels[y * kBmpSize + x] = (a8 << 24) | (r8 << 16) | (g8 << 8) | b8;
                    }
                }
            }
        }

        static LRESULT CALLBACK CursorWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
        {
            if (msg == WM_NCHITTEST)
                return HTTRANSPARENT;
            if (msg == WM_MOUSEACTIVATE)
                return MA_NOACTIVATE;
            return DefWindowProcW(hwnd, msg, wp, lp);
        }

        static DWORD WINAPI ThreadProc(LPVOID param)
        {
            auto* self = static_cast<Engine*>(param);
            self->Run();
            return 0;
        }

        void Run()
        {
            wchar_t clsName[64] = {};
            std::swprintf(clsName, 64, L"SadoSmoothCursor_%p", static_cast<void*>(m_module));

            HINSTANCE hInst = m_module ? reinterpret_cast<HINSTANCE>(m_module) : GetModuleHandleW(nullptr);
            WNDCLASSEXW wc{};
            wc.cbSize = sizeof(wc);
            wc.lpfnWndProc = &Engine::CursorWndProc;
            wc.hInstance = hInst;
            wc.lpszClassName = clsName;
            RegisterClassExW(&wc);

            DWORD exStyle = WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE;
            HWND hwnd = CreateWindowExW(exStyle, clsName, L"", WS_POPUP,
                0, 0, kBmpSize, kBmpSize, nullptr, nullptr, hInst, nullptr);
            if (!hwnd)
            {
                UnregisterClassW(clsName, hInst);
                return;
            }
            m_hwnd.store(hwnd, std::memory_order_release);

            HDC screenDC = GetDC(nullptr);
            HDC memDC = CreateCompatibleDC(screenDC);
            BITMAPINFO bmi{};
            bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
            bmi.bmiHeader.biWidth = kBmpSize;
            bmi.bmiHeader.biHeight = -kBmpSize; // top-down DIB
            bmi.bmiHeader.biPlanes = 1;
            bmi.bmiHeader.biBitCount = 32;
            bmi.bmiHeader.biCompression = BI_RGB;
            void* dibBits = nullptr;
            HBITMAP hBmp = CreateDIBSection(memDC, &bmi, DIB_RGB_COLORS, &dibBits, nullptr, 0);
            HGDIOBJ oldObj = hBmp ? SelectObject(memDC, hBmp) : nullptr;

            if (!hBmp || !dibBits)
            {
                if (memDC) DeleteDC(memDC);
                if (screenDC) ReleaseDC(nullptr, screenDC);
                DestroyWindow(hwnd);
                m_hwnd.store(nullptr, std::memory_order_release);
                UnregisterClassW(clsName, hInst);
                return;
            }

            int renderedSize = -1;
            uint32_t renderedColor = 0u;
            bool isVisible = false;
            bool timerBoosted = false;
            int lastPx = -99999;
            int lastPy = -99999;
            ULONGLONG lastTopCheckMs = 0;

            BLENDFUNCTION bf{};
            bf.BlendOp = AC_SRC_OVER;
            bf.SourceConstantAlpha = 255;
            bf.AlphaFormat = AC_SRC_ALPHA;
            SIZE bmpSz{ kBmpSize, kBmpSize };
            POINT ptSrc{ 0, 0 };

            while (!m_stop.load(std::memory_order_acquire))
            {
                MSG msg{};
                while (PeekMessageW(&msg, hwnd, 0, 0, PM_REMOVE))
                {
                    TranslateMessage(&msg);
                    DispatchMessageW(&msg);
                }

                bool wantShow = false;
                int px = 0, py = 0;

                if (m_menuOpen.load(std::memory_order_acquire) && gameInView() != FALSE)
                {
                    HWND gameHwnd = m_gameHwnd.load(std::memory_order_acquire);
                    if (gameHwnd && IsWindow(gameHwnd))
                    {
                        VhMouse ms{};
                        ms.size = sizeof(VhMouse);
                        if (getMouseState(&ms) != FALSE && ms.inside != FALSE)
                        {
                            RECT cr{};
                            if (GetClientRect(gameHwnd, &cr) && (cr.right - cr.left) > 100 && (cr.bottom - cr.top) > 100)
                            {
                                POINT tl{ cr.left, cr.top };
                                ClientToScreen(gameHwnd, &tl);
                                px = tl.x + static_cast<int>(std::lround(ms.x * static_cast<float>(cr.right - cr.left)));
                                py = tl.y + static_cast<int>(std::lround(ms.y * static_cast<float>(cr.bottom - cr.top)));
                                wantShow = true;
                            }
                        }
                    }
                }

                if (wantShow)
                {
                    if (!timerBoosted)
                    {
                        timeBeginPeriod(1);
                        timerBoosted = true;
                    }

                    int curSize = m_sizeIdx.load(std::memory_order_acquire);
                    uint32_t curColor = m_colorRgba.load(std::memory_order_acquire);
                    bool styleChanged = (curSize != renderedSize || curColor != renderedColor);
                    int winX = px - kHotX;
                    int winY = py - kHotY;

                    if (styleChanged)
                    {
                        RenderArrowPixels(static_cast<uint32_t*>(dibBits), curSize, curColor);
                        renderedSize = curSize;
                        renderedColor = curColor;
                        POINT ptDst{ winX, winY };
                        UpdateLayeredWindow(hwnd, screenDC, &ptDst, &bmpSz, memDC, &ptSrc, 0, &bf, ULW_ALPHA);
                        lastPx = px;
                        lastPy = py;
                        if (!isVisible)
                        {
                            SetWindowPos(hwnd, HWND_TOPMOST, winX, winY, 0, 0,
                                SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW | SWP_NOREDRAW);
                            isVisible = true;
                            lastTopCheckMs = GetTickCount64();
                        }
                    }
                    else if (!isVisible)
                    {
                        SetWindowPos(hwnd, HWND_TOPMOST, winX, winY, 0, 0,
                            SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW | SWP_NOREDRAW);
                        isVisible = true;
                        lastPx = px;
                        lastPy = py;
                        lastTopCheckMs = GetTickCount64();
                    }
                    else
                    {
                        ULONGLONG nowMs = GetTickCount64();
                        bool needTop = false;
                        if (nowMs - lastTopCheckMs >= 120)
                        {
                            lastTopCheckMs = nowMs;
                            HWND prev = GetWindow(hwnd, GW_HWNDPREV);
                            if (prev != nullptr && IsWindowVisible(prev))
                                needTop = true;
                        }
                        if (px != lastPx || py != lastPy || needTop)
                        {
                            UINT flags = SWP_NOSIZE | SWP_NOACTIVATE | SWP_NOREDRAW | (needTop ? 0u : SWP_NOZORDER);
                            SetWindowPos(hwnd, HWND_TOPMOST, winX, winY, 0, 0, flags);
                            lastPx = px;
                            lastPy = py;
                        }
                    }

                    m_visibleOnScreen.store(true, std::memory_order_release);
                    MsgWaitForMultipleObjects(0, nullptr, FALSE, 4, QS_ALLINPUT);
                }
                else
                {
                    if (isVisible)
                    {
                        ShowWindow(hwnd, SW_HIDE);
                        isVisible = false;
                    }
                    m_visibleOnScreen.store(false, std::memory_order_release);
                    if (timerBoosted)
                    {
                        timeEndPeriod(1);
                        timerBoosted = false;
                    }
                    MsgWaitForMultipleObjects(0, nullptr, FALSE, 20, QS_ALLINPUT);
                }
            }

            if (timerBoosted)
                timeEndPeriod(1);
            m_visibleOnScreen.store(false, std::memory_order_release);
            if (oldObj) SelectObject(memDC, oldObj);
            DeleteObject(hBmp);
            DeleteDC(memDC);
            ReleaseDC(nullptr, screenDC);
            DestroyWindow(hwnd);
            m_hwnd.store(nullptr, std::memory_order_release);
            UnregisterClassW(clsName, hInst);
        }

        HMODULE m_module = nullptr;
        HANDLE m_thread = nullptr;
        std::atomic<HWND> m_hwnd{ nullptr };
        std::atomic<bool> m_stop{ false };
        std::atomic<bool> m_menuOpen{ false };
        std::atomic<HWND> m_gameHwnd{ nullptr };
        std::atomic<int>  m_sizeIdx{ 2 };
        std::atomic<uint32_t> m_colorRgba{ 0xFFE600FFu };
        std::atomic<bool> m_visibleOnScreen{ false };
    };
} // namespace sado_cursor
