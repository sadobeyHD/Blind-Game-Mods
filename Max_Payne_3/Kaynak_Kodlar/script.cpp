// SadoMOD - Max Payne 3 (ScriptHook .asi)
// Varsayilan: HEPSI ACIK!
//   F2 : Yesil Crosshair (Daire / Arti + / Daire+Arti / Kapali)
//   F3 : Tum Ozellikler Ac / Kapat (Olumsuzluk + Kirmizi Dusman Isaretci + Sinirsiz Mermi + 9 Agri Kesici)
//   F4 : Kirmizi Isaretci Modu (Her Zaman Duvar Arkasi / Normal Duvar Gizli / Ince Duvar Gizli)
//   F5 : Silah Seti Degistir (5 Set - Tum Max Payne 3 Silahlari)

#include "stdafx.h"
#include "main.h"
#include "script.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <thread>

static bool g_On = true;
static int  g_Cross = 0;       // 0=Daire, 1=Arti, 2=Daire+Arti, 3=Kapali
static int  g_Look = 0;        // 0=Buyuk (Duvar Arkasi Gorunur), 1=Normal (Duvar Gizli), 2=Ince (Duvar Gizli)
static int  g_Loadout = 0;     // 0..4
static int  g_Chapter = 0;     // 0..13 (14 story chapters)
static bool g_StartupGiven = false;
static bool g_P2 = false, g_P3 = false, g_P4 = false, g_P5 = false, g_P6 = false, g_P7 = false;

static char      g_Toast[96] = "SADOMOD MP3 AKTIF!";
static ULONGLONG g_ToastUntil = 0;
static char      g_LogPath[MAX_PATH] = {};

static void Log(const char* fmt, ...)
{
	if (!g_LogPath[0])
	{
		GetTempPathA(MAX_PATH, g_LogPath);
		strcat_s(g_LogPath, "SadoMOD_MP3.log");
	}
	FILE* f = nullptr;
	if (fopen_s(&f, g_LogPath, "a") == 0 && f)
	{
		va_list a; va_start(a, fmt); vfprintf(f, fmt, a); va_end(a); fputc('\n', f); fclose(f);
	}
}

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

static float GetScreenAspect()
{
	int w = GetSystemMetrics(SM_CXSCREEN);
	int h = GetSystemMetrics(SM_CYSCREEN);
	if (w > 0 && h > 0) return (float)w / (float)h;
	return 16.0f / 9.0f;
}

// ---- Max Payne 3 Yerel HD Yazi Motoru ile Ust Bildirim Bandi (tek cagri, sifir bozulma!) ----
static void DrawToastBanner(float)
{
	ULONGLONG now = GetTickCount64();
	if (g_ToastUntil == 0) g_ToastUntil = now + 4500;
	if (now > g_ToastUntil) return;
	int len = (int)strlen(g_Toast);
	if (len <= 0) return;

	float boxW = 0.012f * (float)len + 0.06f;
	if (boxW < 0.28f) boxW = 0.28f;
	if (boxW > 0.72f) boxW = 0.72f;
	const float boxH = 0.046f;
	const float cx = 0.5f, cy = 0.065f;

	// Koyu arka plan + yesil ust cizgi (sadece 2 DRAW_RECT!)
	GRAPHICS::DRAW_RECT(cx, cy, boxW, boxH, 10, 12, 16, 205);
	GRAPHICS::DRAW_RECT(cx, cy - boxH * 0.5f, boxW, 0.003f, 0, 255, 80, 245);

	// Net HD yerel oyun fontu
	HUD::SET_TEXT_SCALE(0.32f, 0.42f);
	HUD::SET_TEXT_COLOUR(240, 255, 240, 255);
	HUD::SET_TEXT_CENTRE(TRUE);
	HUD::SET_TEXT_DROPSHADOW(1, 0, 0, 0, 255);
	HUD::DISPLAY_TEXT_WITH_LITERAL_STRING(cx, cy - 0.014f, "STRING", g_Toast);
}

static void DrawCrosshair(float aspect)
{
	if (g_Cross == 3) return;
	const float cx = 0.5f, cy = 0.5f;

	auto drawRing = [&](float ry, float thickY) {
		const int N = 32;
		float rx = ry / aspect;
		float dotW = thickY / aspect;
		for (int i = 0; i < N; ++i)
		{
			float a = 6.2831853f * i / N;
			float x = cx + cosf(a) * rx;
			float y = cy + sinf(a) * ry;
			GRAPHICS::DRAW_RECT(x, y, dotW * 1.55f, thickY * 1.55f, 0, 0, 0, 210);
			GRAPHICS::DRAW_RECT(x, y, dotW, thickY, 0, 255, 65, 255);
		}
	};

	auto drawPlus = [&](float gapY, float lenY, float thickY) {
		float gapX = gapY / aspect;
		float lenX = lenY / aspect;
		float thickX = thickY / aspect;
		float oy = gapY + lenY * 0.5f;
		float ox = gapX + lenX * 0.5f;
		GRAPHICS::DRAW_RECT(cx, cy - oy, thickX * 1.6f, lenY + 0.003f, 0, 0, 0, 215);
		GRAPHICS::DRAW_RECT(cx, cy + oy, thickX * 1.6f, lenY + 0.003f, 0, 0, 0, 215);
		GRAPHICS::DRAW_RECT(cx - ox, cy, lenX + 0.002f, thickY * 1.6f, 0, 0, 0, 215);
		GRAPHICS::DRAW_RECT(cx + ox, cy, lenX + 0.002f, thickY * 1.6f, 0, 0, 0, 215);

		GRAPHICS::DRAW_RECT(cx, cy - oy, thickX, lenY, 0, 255, 65, 255);
		GRAPHICS::DRAW_RECT(cx, cy + oy, thickX, lenY, 0, 255, 65, 255);
		GRAPHICS::DRAW_RECT(cx - ox, cy, lenX, thickY, 0, 255, 65, 255);
		GRAPHICS::DRAW_RECT(cx + ox, cy, lenX, thickY, 0, 255, 65, 255);
	};

	if (g_Cross == 0) drawRing(0.022f, 0.0038f);
	else if (g_Cross == 1) drawPlus(0.008f, 0.018f, 0.0036f);
	else { drawRing(0.020f, 0.0034f); drawPlus(0.020f, 0.012f, 0.0034f); }
}

// ---- 3D -> 2D Projeksiyon + Kirmizi Taktik Dusman Kutusu (DRAW_RECT) ----
struct CamBasis {
	Vector3 pos;
	float fx, fy, fz;
	float rx, ry, rz;
	float ux, uy, uz;
	float tanHalfY;
	float aspect;
};

static CamBasis BuildCamBasis(float aspect)
{
	CamBasis c{};
	c.pos = CAM::GET_GAMEPLAY_CAM_COORD();
	Vector3 rot = CAM::GET_GAMEPLAY_CAM_ROT();
	float fov = CAM::GET_GAMEPLAY_CAM_FOV();
	if (fov < 10.0f || fov > 130.0f) fov = 50.0f;

	const float D2R = 0.0174532925f;
	float rx = rot.x * D2R;
	float rz = rot.z * D2R;
	float crx = cosf(rx), srx = sinf(rx);
	float crz = cosf(rz), srz = sinf(rz);

	// RAGE forward = (-sin(z)*cos(x), cos(z)*cos(x), sin(x))
	c.fx = -srz * crx;
	c.fy =  crz * crx;
	c.fz =  srx;

	// Right = normalize(cross(fwd, (0,0,1))) = (cos(z), sin(z), 0)
	c.rx = crz;
	c.ry = srz;
	c.rz = 0.0f;

	// Up = cross(right, fwd)
	c.ux = c.ry * c.fz - c.rz * c.fy;
	c.uy = c.rz * c.fx - c.rx * c.fz;
	c.uz = c.rx * c.fy - c.ry * c.fx;

	c.tanHalfY = tanf(fov * 0.5f * D2R);
	c.aspect = aspect;
	return c;
}

static bool ProjectWorldToScreen(const CamBasis& c, float wx, float wy, float wz, float& sx, float& sy)
{
	float dx = wx - c.pos.x;
	float dy = wy - c.pos.y;
	float dz = wz - c.pos.z;

	float vz = dx * c.fx + dy * c.fy + dz * c.fz;
	if (vz <= 0.35f) return false;

	float vx = dx * c.rx + dy * c.ry + dz * c.rz;
	float vy = dx * c.ux + dy * c.uy + dz * c.uz;

	sx = 0.5f + (vx / (vz * c.tanHalfY * c.aspect)) * 0.5f;
	sy = 0.5f - (vy / (vz * c.tanHalfY)) * 0.5f;
	return true;
}

static void DrawEnemyBox(float fx, float fy, float hx, float hy, float aspect)
{
	float cx = (fx + hx) * 0.5f;
	float top = (hy < fy) ? hy : fy;
	float bot = (hy > fy) ? hy : fy;
	float h = bot - top;
	if (h < 0.022f) h = 0.022f;
	if (h > 0.85f)  h = 0.85f;
	float cy = (top + bot) * 0.5f;

	float wRatio = (g_Look == 0) ? 0.54f : ((g_Look == 2) ? 0.38f : 0.46f);
	float w = (h * wRatio) / aspect;

	if (cx + w * 0.5f < 0.0f || cx - w * 0.5f > 1.0f || bot < 0.0f || top > 1.0f) return;

	int fillA = (g_Look == 0) ? 95 : ((g_Look == 2) ? 38 : 65);
	int lineA = (g_Look == 2) ? 215 : 255;

	float thY = h * 0.025f;
	if (thY < 0.0025f) thY = 0.0025f;
	if (thY > 0.0055f) thY = 0.0055f;
	float thX = thY / aspect;

	float armY = h * 0.24f;
	if (armY < 0.009f) armY = 0.009f;
	if (armY > 0.040f) armY = 0.040f;
	float armX = w * 0.30f;

	// Yari saydam kirmizi dolgu
	GRAPHICS::DRAW_RECT(cx, cy, w, h, 255, 15, 15, fillA);

	// 4 kose parlak kirmizi taktik cerceve
	float l = cx - w * 0.5f, r = cx + w * 0.5f;
	GRAPHICS::DRAW_RECT(l + armX * 0.5f, top, armX, thY, 255, 35, 35, lineA);
	GRAPHICS::DRAW_RECT(l, top + armY * 0.5f, thX, armY, 255, 35, 35, lineA);

	GRAPHICS::DRAW_RECT(r - armX * 0.5f, top, armX, thY, 255, 35, 35, lineA);
	GRAPHICS::DRAW_RECT(r, top + armY * 0.5f, thX, armY, 255, 35, 35, lineA);

	GRAPHICS::DRAW_RECT(l + armX * 0.5f, bot, armX, thY, 255, 35, 35, lineA);
	GRAPHICS::DRAW_RECT(l, bot - armY * 0.5f, thX, armY, 255, 35, 35, lineA);

	GRAPHICS::DRAW_RECT(r - armX * 0.5f, bot, armX, thY, 255, 35, 35, lineA);
	GRAPHICS::DRAW_RECT(r, bot - armY * 0.5f, thX, armY, 255, 35, 35, lineA);
}

static int DrawAllEnemies(Ped playerPed, float aspect, int& outTotalPeds)
{
	CamBasis cam = BuildCamBasis(aspect);
	Vector3 myPos = PED::GET_PED_COORDS(playerPed);

	Ped peds[256];
	int count = worldGetAllPeds(peds, 256);
	outTotalPeds = count;
	int drawn = 0;

	for (int i = 0; i < count; ++i)
	{
		Ped p = peds[i];
		if (!p || p == playerPed || !PED::DOES_PED_EXIST(p)) continue;
		if (PED::IS_PED_DEAD(p) || PED::IS_PED_INJURED(p)) continue;

		Vector3 pos = PED::GET_PED_COORDS(p);
		float dx = pos.x - myPos.x, dy = pos.y - myPos.y, dz = pos.z - myPos.z;
		float dist2 = dx * dx + dy * dy + dz * dz;
		if (dist2 > 95.0f * 95.0f || dist2 < 0.25f) continue;

		// Mod 1 ve 2'de duvar arkasi gizli (LOS kontrolu)
		if (g_Look != 0 && !PED::IS_PED_LOS_CLEAR_TO_TARGET_PED(playerPed, p)) continue;

		float fx, fy, hx, hy;
		if (!ProjectWorldToScreen(cam, pos.x, pos.y, pos.z - 0.95f, fx, fy)) continue;
		if (!ProjectWorldToScreen(cam, pos.x, pos.y, pos.z + 0.85f, hx, hy)) continue;

		DrawEnemyBox(fx, fy, hx, hy, aspect);
		drawn++;
	}
	return drawn;
}

// ---- Silah Setleri (Max Payne 3'un 3 silah slotu icin 5 set) ----
struct LoadoutDef {
	const char* name;
	Hash w1, w2, w3;
};
static const LoadoutDef kLoadouts[] = {
	{ "SET 1: DEAGLE + MP5 + AK47",        WEAPON_PISTOL_DEAGLE,   WEAPON_SMG_MP5,          WEAPON_RIFLE_AK47 },
	{ "SET 2: COLT1911 + UZI + M4",        WEAPON_PISTOL_COLT1911, WEAPON_SMG_UZI,          WEAPON_RIFLE_M4 },
	{ "SET 3: GLOCK18 + MAC10 + SPAS15",   WEAPON_PISTOL_GLOCK18,  WEAPON_SMG_MAC10,        WEAPON_SHOTGUN_SPAS15 },
	{ "SET 4: TAURUS608 + PM12 + SNIPER",  WEAPON_PISTOL_TAURUS608,WEAPON_SMG_PM12,         WEAPON_SNIPER_M82 },
	{ "SET 5: PT92 + BOMBAATAR + RPD LMG", WEAPON_PISTOL_PT92,     WEAPON_GRENADE_LAUNCHER, WEAPON_MG_RPD },
};

static void GiveLoadout(Ped playerPed, int idx)
{
	const LoadoutDef& L = kLoadouts[idx % 5];
	WEAPON::REMOVE_ALL_PED_WEAPONS(playerPed);
	WEAPON::GIVE_WEAPON_TO_PED(playerPed, L.w1, 9999, false);
	WEAPON::GIVE_WEAPON_TO_PED(playerPed, L.w2, 9999, false);
	WEAPON::GIVE_WEAPON_TO_PED(playerPed, L.w3, 9999, true);
}

static void RefillAllHeldAmmo(Ped playerPed)
{
	for (int h = 0; h < 2; ++h)
	{
		Weapon w = WEAPON::GET_WEAPON_FROM_HAND(playerPed, h, false);
		if (w) WEAPON::SET_WEAPON_AMMO(w, 9999);
	}
	for (int s = 0; s < 4; ++s)
	{
		Weapon w = WEAPON::GET_WEAPON_FROM_HOLSTER(playerPed, s);
		if (w) WEAPON::SET_WEAPON_AMMO(w, 9999);
	}
}

// ---- 14 Hikaye Bolumu (Social Club save kilidi olmadan aninda bolum gecisi!) ----
struct ChapterDef {
	const char* label;
	const char* levelName;
};
static const ChapterDef kChapters[] = {
	{ "BOLUM 1: PENTHOUSE",      "s_fashion" },
	{ "BOLUM 2: GECE KULUBU",    "s_club"    },
	{ "BOLUM 3: STADYUM",        "s_stad"    },
	{ "BOLUM 4: NEW YORK BAR",   "s_nyc"     },
	{ "BOLUM 5: MARINA / NEHIR", "s_marina"  },
	{ "BOLUM 6: OFIS BASKINI",   "s_office"  },
	{ "BOLUM 7: FAVELA 1",       "s_fav1"    },
	{ "BOLUM 8: MEZARLIK",       "s_cemet"   },
	{ "BOLUM 9: FAVELA 2",       "s_fav2"    },
	{ "BOLUM 10: OTOBUS DEPOSU", "s_busdep"  },
	{ "BOLUM 11: PANAMA YATI",   "s_pana"    },
	{ "BOLUM 12: OTEL",          "s_hotel"   },
	{ "BOLUM 13: POLIS MERKEZI", "s_police"  },
	{ "BOLUM 14: HAVAALANI SON", "s_air"     },
};

static void HandleHotkeys(Player player, Ped playerPed)
{
	bool f2 = (GetAsyncKeyState(VK_F2) & 0x8000) != 0;
	bool f3 = (GetAsyncKeyState(VK_F3) & 0x8000) != 0;
	bool f4 = (GetAsyncKeyState(VK_F4) & 0x8000) != 0;
	bool f5 = (GetAsyncKeyState(VK_F5) & 0x8000) != 0;
	bool f6 = (GetAsyncKeyState(VK_F6) & 0x8000) != 0;
	bool f7 = (GetAsyncKeyState(VK_F7) & 0x8000) != 0;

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
			PLAYER::SET_PLAYER_INVINCIBLE(player, TRUE);
			PED::SET_PED_INVINCIBLE(playerPed, TRUE);
			ShowToast("[SADOMOD] TUM OZELLIKLER: ACIK", 1);
		}
		else
		{
			PLAYER::SET_PLAYER_INVINCIBLE(player, FALSE);
			PED::SET_PED_INVINCIBLE(playerPed, FALSE);
			ShowToast("[SADOMOD] TUM OZELLIKLER: KAPALI", 0);
		}
	}
	if (f4 && !g_P4)
	{
		g_Look = (g_Look + 1) % 3;
		if (g_Look == 0) ShowToast("[SADOMOD] ISARETCI: BUYUK (DUVAR ARKASI)", 2);
		else if (g_Look == 1) ShowToast("[SADOMOD] ISARETCI: NORMAL (DUVAR GIZLI)", 2);
		else ShowToast("[SADOMOD] ISARETCI: INCE (DUVAR GIZLI)", 2);
	}
	if (f5 && !g_P5)
	{
		g_Loadout = (g_Loadout + 1) % 5;
		GiveLoadout(playerPed, g_Loadout);
		char msg[96];
		sprintf_s(msg, "[SADOMOD] %s", kLoadouts[g_Loadout].name);
		ShowToast(msg, 1);
	}
	if (f6 && !g_P6)
	{
		g_Chapter = (g_Chapter + 1) % 14;
		char msg[96];
		sprintf_s(msg, "[F7 ILE GIT] %s", kChapters[g_Chapter].label);
		ShowToast(msg, 2);
	}
	if (f7 && !g_P7)
	{
		char msg[96];
		sprintf_s(msg, "[SADOMOD] YUKLENIYOR: %s", kChapters[g_Chapter].label);
		ShowToast(msg, 1);
		g_StartupGiven = false;
		MISC::SET_HIGHEST_ARCADE_LEVEL_UNLOCKED(14);
		MISC::SWITCH_TO_LEVEL_NAME(kChapters[g_Chapter].levelName);
	}

	g_P2 = f2; g_P3 = f3; g_P4 = f4; g_P5 = f5; g_P6 = f6; g_P7 = f7;
}

void main()
{
	Log("SadoMOD MP3 v2 (3D->2D Red Enemy Box) started");
	int tick = 0;
	float aspect = GetScreenAspect();

	while (true)
	{
		CUTSCENE::CUTSCENE_ENABLE_SKIP(TRUE);

		if (PLAYER::DOES_MAIN_PLAYER_EXIST())
		{
			Player player = PLAYER::GET_PLAYER_ID();
			Ped playerPed = PLAYER::GET_PLAYER_PED(player);

			if (playerPed && PED::DOES_PED_EXIST(playerPed))
			{
				HandleHotkeys(player, playerPed);

				int totalPeds = 0, drawnEnemies = 0;
				if (g_On)
				{
					PLAYER::SET_PLAYER_INVINCIBLE(player, TRUE);
					PED::SET_PED_INVINCIBLE(playerPed, TRUE);

					int maxHp = PED::GET_PED_MAX_HEALTH(playerPed);
					if (maxHp > 0 && PED::GET_PED_HEALTH(playerPed) < maxHp)
						PED::SET_PED_HEALTH(playerPed, maxHp, 0);

					if (PLAYER::GET_PAYNEKILLER_AMT() < 9)
						PLAYER::SET_PAYNEKILLER_AMT(9);

					if (!g_StartupGiven && tick > 90)
					{
						g_StartupGiven = true;
						GiveLoadout(playerPed, g_Loadout);
						ShowToast("[SADOMOD] OLUMSUZLUK + SILAHLAR + KIRMIZI KUTU AKTIF!", 1);
					}

					if ((tick % 10) == 0)
						RefillAllHeldAmmo(playerPed);

					drawnEnemies = DrawAllEnemies(playerPed, aspect, totalPeds);
				}

				if ((tick % 240) == 0)
				{
					Vector3 cp = CAM::GET_GAMEPLAY_CAM_COORD();
					Vector3 cr = CAM::GET_GAMEPLAY_CAM_ROT();
					float fov = CAM::GET_GAMEPLAY_CAM_FOV();
					Log("tick=%d peds=%d drawn=%d cam=(%.1f,%.1f,%.1f) rot=(%.1f,%.1f,%.1f) fov=%.1f",
						tick, totalPeds, drawnEnemies, cp.x, cp.y, cp.z, cr.x, cr.y, cr.z, fov);
				}

				DrawCrosshair(aspect);
				DrawToastBanner(aspect);
				if (g_On) GRAPHICS::DRAW_RECT(0.012f, 0.020f, 0.008f, 0.014f, 0, 255, 65, 220);
				else      GRAPHICS::DRAW_RECT(0.012f, 0.020f, 0.008f, 0.014f, 140, 140, 140, 180);

				tick++;
			}
			else
			{
				g_StartupGiven = false;
				tick = 0;
			}
		}
		else
		{
			g_StartupGiven = false;
			tick = 0;
		}

		scriptWait(0);
	}
}

void ScriptMain()
{
	srand(GetTickCount());
	main();
}
