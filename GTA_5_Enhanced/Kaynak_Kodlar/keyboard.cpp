#include "keyboard.h"
#include <cstring>

const int KEYS_SIZE = 255;

struct KeyStateEntry
{
    ULONGLONG time;
    BOOL isWithAlt;
    BOOL wasDownBefore;
    BOOL isUpNow;
};

static KeyStateEntry g_KeyStates[KEYS_SIZE] = {};

void OnKeyboardMessage(DWORD key, WORD repeats, BYTE scanCode, BOOL isExtended, BOOL isWithAlt, BOOL wasDownBefore, BOOL isUpNow)
{
    (void)repeats;
    (void)scanCode;
    (void)isExtended;
    if (key < KEYS_SIZE)
    {
        g_KeyStates[key].time = GetTickCount64();
        g_KeyStates[key].isWithAlt = isWithAlt;
        g_KeyStates[key].wasDownBefore = wasDownBefore;
        g_KeyStates[key].isUpNow = isUpNow;
    }
}

const ULONGLONG NOW_PERIOD = 150;
const ULONGLONG MAX_DOWN = 5000;

bool IsKeyDown(DWORD key)
{
    return (key < KEYS_SIZE)
        ? ((GetTickCount64() < g_KeyStates[key].time + MAX_DOWN) && !g_KeyStates[key].isUpNow)
        : false;
}

bool IsKeyJustUp(DWORD key, bool exclusive)
{
    bool b = (key < KEYS_SIZE)
        ? (GetTickCount64() < g_KeyStates[key].time + NOW_PERIOD && g_KeyStates[key].isUpNow)
        : false;
    if (b && exclusive)
        ResetKeyState(key);
    return b;
}

void ResetKeyState(DWORD key)
{
    if (key < KEYS_SIZE)
        std::memset(&g_KeyStates[key], 0, sizeof(g_KeyStates[0]));
}
