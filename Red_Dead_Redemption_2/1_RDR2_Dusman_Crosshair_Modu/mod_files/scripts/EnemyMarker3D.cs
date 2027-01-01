using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Drawing;
using System.Globalization;
using System.IO;
using System.Runtime.InteropServices;
using System.Text;
using System.Threading;
using System.Windows.Forms;
using RDR2;
using RDR2.Math;
using RDR2.Native;
using RDR2.UI;

namespace EnemyMarker3DMod
{
    /// <summary>
    /// SadoMOD v2 RDR2 - Modern Erisilebilirlik & Oyun Yardimcisi (GTA 6 SadoMOD Arayuzu)
    /// - 4 Arayuz Stili: Klasik, Modern (Sol Yan Menu), Ust Sekmeli (Yatay), Sag Kenar (Kompakt)
    /// - 9 Arka Plan Temasi (Okyanus Degrade & Visne Degrade dahil) + %30-%96 Opaklik + 5 Yazi Rengi
    /// - Ozellestirilebilir Yuksek Kontrastli Fare Imleci (5 Boyut, 7 Renk) + Tam Fare & Klavye Kontrolu
    /// - 8 Kategori: Oyuncu, Silahlar, Gorunum, Ucus, At & Arac, Harita, Hava, Ayarlar
    /// - Kalici Ayar Kaydi (SadoMOD_RDR2.ini) & Favori Konumlar (SadoMOD_RDR2_Favoriler.ini)
    /// </summary>
    public class EnemyMarker3D : Script
    {
        #region Win32 Interop (Keyboard + Mouse + Wheel)

        [StructLayout(LayoutKind.Sequential)]
        private struct WIN_POINT { public int X; public int Y; }

        [StructLayout(LayoutKind.Sequential)]
        private struct WIN_RECT { public int Left, Top, Right, Bottom; }

        [DllImport("user32.dll")]
        private static extern short GetAsyncKeyState(int vKey);

        [DllImport("user32.dll")]
        private static extern bool GetCursorPos(out WIN_POINT lpPoint);

        [DllImport("user32.dll")]
        private static extern IntPtr GetForegroundWindow();

        [DllImport("user32.dll")]
        private static extern bool ScreenToClient(IntPtr hWnd, ref WIN_POINT lpPoint);

        [DllImport("user32.dll")]
        private static extern bool GetClientRect(IntPtr hWnd, out WIN_RECT lpRect);

        [DllImport("kernel32.dll", CharSet = CharSet.Ansi, SetLastError = true)]
        private static extern IntPtr OpenFileMappingA(uint dwDesiredAccess, bool bInheritHandle, string lpName);

        [DllImport("kernel32.dll", SetLastError = true)]
        private static extern IntPtr MapViewOfFile(IntPtr hFileMappingObject, uint dwDesiredAccess, uint dwFileOffsetHigh, uint dwFileOffsetLow, UIntPtr dwNumberOfBytesToMap);

        [DllImport("kernel32.dll", SetLastError = true)]
        private static extern bool UnmapViewOfFile(IntPtr lpBaseAddress);

        [DllImport("kernel32.dll", SetLastError = true)]
        private static extern bool CloseHandle(IntPtr hObject);

        [DllImport("kernel32.dll")]
        private static extern ulong GetTickCount64();

        [StructLayout(LayoutKind.Explicit)]
        private struct FloatIntBits
        {
            [FieldOffset(0)] public float F;
            [FieldOffset(0)] public int I;
        }

        private static int FloatToIntBits(float v)
        {
            FloatIntBits fi = new FloatIntBits();
            fi.F = v;
            return fi.I;
        }

        private static float IntBitsToFloat(int bits)
        {
            FloatIntBits fi = new FloatIntBits();
            fi.I = bits;
            return fi.F;
        }

        private static uint PackRgba(Rgba c)
        {
            return ((uint)(c.R & 0xFF) << 24) | ((uint)(c.G & 0xFF) << 16) | ((uint)(c.B & 0xFF) << 8) | (uint)(c.A & 0xFF);
        }

        private static uint PackRgbAlpha(uint rgb, int alpha)
        {
            return ((rgb & 0xFFFFFFu) << 8) | (uint)(alpha & 0xFF);
        }

        private static bool IsVkPressed(int vk)
        {
            return (GetAsyncKeyState(vk) & 0x8000) != 0;
        }

        private bool GetNormalizedMouse(out float mx, out float my)
        {
            mx = 0.5f;
            my = 0.5f;
            try
            {
                IntPtr fg = GetForegroundWindow();
                if (fg == IntPtr.Zero) return false;
                WIN_RECT rc;
                if (!GetClientRect(fg, out rc)) return false;
                int w = rc.Right - rc.Left;
                int h = rc.Bottom - rc.Top;
                if (w <= 10 || h <= 10) return false;
                WIN_POINT pt;
                if (!GetCursorPos(out pt)) return false;
                if (!ScreenToClient(fg, ref pt)) return false;
                if (pt.X < 0 || pt.Y < 0 || pt.X > w || pt.Y > h) return false;
                mx = (float)pt.X / (float)w;
                my = (float)pt.Y / (float)h;
                return true;
            }
            catch
            {
                return false;
            }
        }

        #endregion

        #region Structs & Data Tables

        private struct Rgba
        {
            public int R, G, B, A;
            public Rgba(int r, int g, int b, int a) { R = r; G = g; B = b; A = a; }
            public static Rgba FromRgbA(uint rgb, int a)
            {
                return new Rgba((int)((rgb >> 16) & 0xFF), (int)((rgb >> 8) & 0xFF), (int)(rgb & 0xFF), a);
            }
            public static Rgba FromRgba(uint rgba)
            {
                return new Rgba((int)((rgba >> 24) & 0xFF), (int)((rgba >> 16) & 0xFF), (int)((rgba >> 8) & 0xFF), (int)(rgba & 0xFF));
            }
        }

        private struct BaseTheme
        {
            public uint WinRgb, SideRgb, CardRgb, AltRgb, BorderRgb, AccentRgb, SelRgb, HoverRgb, PillRgb;
            public int GradientId;
            public uint GradTopRgb, GradMidRgb, GradBotRgb;
        }

        private struct UiPalette
        {
            public Rgba WinBg, SideBg, CardBg, RowAltBg, BorderCol, AccentCol, SelBg, HoverBg, PillBg;
            public Rgba TextPrimary, TextSecondary, TextMuted;
            public int GradientId;
            public uint GradTopRgb, GradMidRgb, GradBotRgb;
            public int WinAlpha;
        }

        private struct RectF
        {
            public float X, Y, W, H;
            public RectF(float x, float y, float w, float h) { X = x; Y = y; W = w; H = h; }
            public bool Contains(float px, float py) { return px >= X && px <= (X + W) && py >= Y && py <= (Y + H); }
        }

        private struct ModernUiLayout
        {
            public bool HorizontalTabs;
            public bool RightDrawer;
            public float WinX, WinY, WinW, WinH;
            public float HeaderH, Pad, Gap;
            public float CloseX, CloseY, CloseW, CloseH;
            public float StatusY, StatusH;
            public float TabBarX, TabBarY, TabBarW, TabBarH;
            public RectF[] TabRects;
            public float ContentX, ContentY, ContentW, ContentH, SubBarH;
            public float ListY, ListH, RowH;
            public int VisSlots;
            public float TitleSz, TabSz, RowSz, SmallSz;
        }

        private struct CatInfo
        {
            public string ShortLabel;
            public string FullTitle;
            public CatInfo(string s, string f) { ShortLabel = s; FullTitle = f; }
        }

        private struct PlacePreset
        {
            public string Name;
            public float X, Y, Z;
            public PlacePreset(string name, float x, float y, float z) { Name = name; X = x; Y = y; Z = z; }
        }

        private struct WeatherDef
        {
            public string Code;
            public string Label;
            public string Desc;
            public WeatherDef(string c, string l, string d) { Code = c; Label = l; Desc = d; }
        }

        private struct SavedFavLoc
        {
            public string Name;
            public float X, Y, Z;
        }

        private const int CatCount = 8;
        private const int CAT_PLAYER = 0;
        private const int CAT_WEAPONS = 1;
        private const int CAT_VISUAL = 2;
        private const int CAT_FLIGHT = 3;
        private const int CAT_HORSE_VEH = 4;
        private const int CAT_MAP = 5;
        private const int CAT_WEATHER = 6;
        private const int CAT_SETTINGS = 7;

        private static readonly CatInfo[] Categories = new CatInfo[]
        {
            new CatInfo("Oyuncu",    "OYUNCU & KORUMA"),
            new CatInfo("Silahlar",  "SILAHLAR & CEPHANE"),
            new CatInfo("Gorunum",   "GORUNUM (DUSMAN & NISANGAH)"),
            new CatInfo("Ucus",      "SERBEST UCUS (NOCLIP)"),
            new CatInfo("At & Arac", "AT & AT ARABASI"),
            new CatInfo("Harita",    "HARITA & HIZLI ISINLANMA"),
            new CatInfo("Hava",      "HAVA DURUMU & ATMOSFER"),
            new CatInfo("Ayarlar",   "AYARLAR (STIL, RENK & BOYUT)")
        };

        // GTA 6 SadoMOD 9 arka plan temasi (birebir RGB degerleri)
        private static readonly BaseTheme[] BgThemes = new BaseTheme[]
        {
            // 0: Gece Laciverti
            new BaseTheme { WinRgb=0x0B1018u, SideRgb=0x0D131Eu, CardRgb=0x0A0F17u, AltRgb=0x0F1724u, BorderRgb=0x223349u, AccentRgb=0x00E5A3u, SelRgb=0x0C3A34u, HoverRgb=0x152234u, PillRgb=0x142031u },
            // 1: Saf Siyah
            new BaseTheme { WinRgb=0x050608u, SideRgb=0x090A0Du, CardRgb=0x06070Au, AltRgb=0x0E1015u, BorderRgb=0x262B35u, AccentRgb=0x00E5A3u, SelRgb=0x0B382Eu, HoverRgb=0x171B22u, PillRgb=0x141820u },
            // 2: Koyu Zumrut
            new BaseTheme { WinRgb=0x071412u, SideRgb=0x091A17u, CardRgb=0x06110Fu, AltRgb=0x0B1F1Cu, BorderRgb=0x1D4039u, AccentRgb=0x2EE88Au, SelRgb=0x0E4639u, HoverRgb=0x132E28u, PillRgb=0x102823u },
            // 3: Gece Moru
            new BaseTheme { WinRgb=0x110B1Cu, SideRgb=0x160F24u, CardRgb=0x0D0817u, AltRgb=0x19122Au, BorderRgb=0x352554u, AccentRgb=0xC084FCu, SelRgb=0x341E59u, HoverRgb=0x23173Cu, PillRgb=0x1E1533u },
            // 4: Bordo Komur
            new BaseTheme { WinRgb=0x180B10u, SideRgb=0x1F0F16u, CardRgb=0x13080Cu, AltRgb=0x24121Au, BorderRgb=0x4A2231u, AccentRgb=0xFB7185u, SelRgb=0x4E1B2Du, HoverRgb=0x311521u, PillRgb=0x29131Cu },
            // 5: Celik Grisi
            new BaseTheme { WinRgb=0x141922u, SideRgb=0x191F2Au, CardRgb=0x11151Du, AltRgb=0x1D2432u, BorderRgb=0x364255u, AccentRgb=0x38BDF8u, SelRgb=0x143A52u, HoverRgb=0x222B3Bu, PillRgb=0x1E2635u },
            // 6: Okyanus Mavisi
            new BaseTheme { WinRgb=0x081524u, SideRgb=0x0B1C2Fu, CardRgb=0x06111Eu, AltRgb=0x0E2238u, BorderRgb=0x1F4266u, AccentRgb=0x38BDF8u, SelRgb=0x0F3E61u, HoverRgb=0x142E4Bu, PillRgb=0x112840u },
            // 7: Okyanus Degrade
            new BaseTheme { WinRgb=0x07345Au, SideRgb=0x04182Au, CardRgb=0x031324u, AltRgb=0x0E5274u, BorderRgb=0x2994BDu, AccentRgb=0x22E5FFu, SelRgb=0x0E617Du, HoverRgb=0x0B4463u, PillRgb=0x06253Bu, GradientId=1, GradTopRgb=0x0C5F7Au, GradMidRgb=0x07345Au, GradBotRgb=0x041226u },
            // 8: Visne Degrade
            new BaseTheme { WinRgb=0x4A0B22u, SideRgb=0x200510u, CardRgb=0x19040Cu, AltRgb=0x6E1535u, BorderRgb=0xB8325Bu, AccentRgb=0xFF5C8Au, SelRgb=0x8C1940u, HoverRgb=0x61132Eu, PillRgb=0x38091Au, GradientId=2, GradTopRgb=0x781332u, GradMidRgb=0x4A0B22u, GradBotRgb=0x17040Cu }
        };

        private static readonly int[] OpacityPcts = new int[] { 30, 40, 50, 60, 70, 80, 90, 96 };

        private static readonly uint[,] TextThemeColors = new uint[,]
        {
            { 0xFFFFFFFFu, 0xD6E1F0FFu, 0xCBD8E8FFu }, // 0: Beyaz
            { 0xFFE838FFu, 0xF2D45CFFu, 0xDEC46EFFu }, // 1: Sari
            { 0xFF9422FFu, 0xF5A452FFu, 0xE0A062FFu }, // 2: Turuncu
            { 0x34FF7AFFu, 0x5CE08EFFu, 0x76CC96FFu }, // 3: Yesil
            { 0x4CC9FFFFu, 0x6BBDF5FFu, 0x86BCE2FFu }  // 4: Mavi
        };

        private static readonly uint[] CursorColors = new uint[]
        {
            0xFFFFFFFFu, // 0: Beyaz
            0xFFE600FFu, // 1: Parlak Sari
            0x00FF55FFu, // 2: Parlak Yesil
            0x00F0FFFFu, // 3: Turkuaz
            0xFF2233FFu, // 4: Kirmizi
            0xFF33CCFFu, // 5: Neon Pembe
            0xFF8800FFu  // 6: Turuncu
        };

        private static readonly WeatherDef[] WeatherPresets = new WeatherDef[]
        {
            new WeatherDef("SUNNY",         "Gunesli",         "Parlak ve acik gokyuzu, maksimum gorus."),
            new WeatherDef("HIGHPRESSURE",  "Acik Hava",       "Temiz ve berrak batili gokyuzu."),
            new WeatherDef("CLOUDS",        "Parcali Bulutlu", "Hafif bulutlu, yumusak gun isigi."),
            new WeatherDef("OVERCAST",      "Kapali Bulutlu",  "Bulutlarla kapli serin hava."),
            new WeatherDef("OVERCASTDARK",  "Koyu Bulutlu",    "Firtina oncesi karanlik bulutlar."),
            new WeatherDef("FOG",           "Sisli",           "Yogun sis tabakasi."),
            new WeatherDef("MISTY",         "Puslu",           "Hafif sabah pusu."),
            new WeatherDef("DRIZZLE",       "Ciseleyen",       "Hafif ciseleyen yagmur."),
            new WeatherDef("RAIN",          "Yagmurlu",        "Surekli yagmur ve islak zemin."),
            new WeatherDef("THUNDER",       "Gok Gurultulu",   "Gok gurultulu yogun yagmur."),
            new WeatherDef("THUNDERSTORM",  "Firtina",         "Siddetli simsekli firtina."),
            new WeatherDef("HURRICANE",     "Kasirga",         "Sert ruzgar ve siddetli firtina."),
            new WeatherDef("SNOWLIGHT",     "Hafif Kar",       "Hafif kar yagisi."),
            new WeatherDef("SNOW",          "Karli",           "Yogun kar yagisi ve kis atmosferi."),
            new WeatherDef("BLIZZARD",      "Tipi (Blizzard)", "Cok yogun kar firtinasi."),
            new WeatherDef("SANDSTORM",     "Kum Firtinasi",   "Col toz ve kum firtinasi.")
        };

        private static readonly PlacePreset[] IconicPlaces = new PlacePreset[]
        {
            new PlacePreset("Valentine (Merkez)",        -281.0f,   785.0f,  118.5f),
            new PlacePreset("Saint Denis (Meydan)",      2632.0f, -1312.0f,   51.5f),
            new PlacePreset("Rhodes (Kasaba)",           1293.0f, -1302.0f,   76.5f),
            new PlacePreset("Strawberry (Kasaba)",      -1791.0f,  -387.0f,  160.3f),
            new PlacePreset("Blackwater (Liman)",        -813.0f, -1324.0f,   43.6f),
            new PlacePreset("Tumbleweed (Bati)",        -5512.0f, -2952.0f,   -2.0f),
            new PlacePreset("Armadillo (Col)",          -3685.0f, -2622.0f,  -13.4f),
            new PlacePreset("Annesburg (Maden)",         2932.0f,  1288.0f,   44.5f),
            new PlacePreset("Van Horn (Liman)",          2961.0f,   534.0f,   44.5f),
            new PlacePreset("Emerald Ranch",             1417.0f,   268.0f,   89.6f),
            new PlacePreset("Horseshoe Overlook (Kamp)", -118.0f,   -27.0f,   96.0f),
            new PlacePreset("Clemens Point (Kamp)",       665.0f, -1245.0f,   44.5f),
            new PlacePreset("Beecher's Hope (Ciftlik)", -1640.0f, -1374.0f,   84.0f),
            new PlacePreset("Colter (Karli Kamp)",      -1346.0f,  2409.0f,  307.5f)
        };

        private static readonly string[] HorseNames = new string[]
        {
            "Perlino Turkmen",
            "Beyaz Arap",
            "Siyah Arap",
            "Missouri Fox Trotter",
            "Buell (Altin)",
            "Kaplan Mustang",
            "Siyah Shire",
            "Perlino Andalusian"
        };

        private static readonly PedHash[] HorseHashes = new PedHash[]
        {
            PedHash.a_c_horse_turkoman_perlino,
            PedHash.a_c_horse_arabian_white,
            PedHash.a_c_horse_arabian_black,
            PedHash.a_c_horse_missourifoxtrotter_silverdapplepinto,
            PedHash.a_c_horse_buell_warvets,
            PedHash.a_c_horse_mustang_tigerstripedbay,
            PedHash.a_c_horse_shire_ravenblack,
            PedHash.a_c_horse_andalusian_perlino
        };

        private static readonly string[] WagonNames = new string[]
        {
            "Posta Arabasi (Stagecoach)",
            "Hizli Buggy",
            "Luks Fayton (Coach)",
            "Gatling Silahli Vagon",
            "Ordu Ikmal Vagonu",
            "Buharli Tekne"
        };

        private static readonly VehicleHash[] WagonHashes = new VehicleHash[]
        {
            VehicleHash.StageCoach001X,
            VehicleHash.Buggy03,
            VehicleHash.Coach2,
            VehicleHash.PoliceWagonGatling01X,
            VehicleHash.ArmySupplyWagon,
            VehicleHash.BoatSteam02X
        };

        private static readonly int[] MoneyAmountsDollars = new int[] { 100, 500, 1000, 5000, 25000, 100000 };
        private static readonly string[] MoneyLabels = new string[] { "$100", "$500", "$1.000", "$5.000", "$25.000", "$100.000" };
        private static readonly float[] SuperJumpHeights = new float[] { 0.0f, 3.0f, 5.0f, 8.0f, 12.0f, 20.0f };
        private static readonly string[] GuardWeaponNames = new string[] { "Tekrarli Tufek", "Altipatlar", "Pompali Tufek", "Tufek", "Keskin Nisanci" };
        private static readonly eWeapon[] GuardWeaponHashes = new eWeapon[]
        {
            eWeapon.RepeaterLancaster,
            eWeapon.RevolverSchofield,
            eWeapon.ShotgunPump,
            eWeapon.RifleBoltAction,
            eWeapon.SniperRifleCarcano
        };

        private static readonly eWeapon[] AllStoryWeapons = new eWeapon[]
        {
            eWeapon.RevolverCattleman, eWeapon.RevolverDoubleAction, eWeapon.RevolverSchofield, eWeapon.RevolverLemat,
            eWeapon.PistolVolcanic, eWeapon.PistolSemiauto, eWeapon.PistolMauser, eWeapon.PistolM1899,
            eWeapon.RepeaterCarbine, eWeapon.RepeaterLancaster, eWeapon.RepeaterHenry, eWeapon.RepeaterEvans,
            eWeapon.RifleVarmint, eWeapon.RifleSpringfield, eWeapon.RifleBoltAction,
            eWeapon.SniperRifleRollingblock, eWeapon.SniperRifleCarcano,
            eWeapon.ShotgunSawedoff, eWeapon.ShotgunDoubleBarrel, eWeapon.ShotgunPump,
            eWeapon.ShotgunSemiauto, eWeapon.ShotgunRepeating, eWeapon.Bow,
            eWeapon.MeleeKnife, eWeapon.MeleeMachete, eWeapon.MeleeHatchet,
            eWeapon.ThrownDynamite, eWeapon.ThrownMolotov
        };

        private static readonly eWeapon[] AllSidearmWeapons = new eWeapon[]
        {
            eWeapon.RevolverCattleman, eWeapon.RevolverDoubleAction, eWeapon.RevolverSchofield, eWeapon.RevolverLemat,
            eWeapon.PistolVolcanic, eWeapon.PistolSemiauto, eWeapon.PistolMauser, eWeapon.PistolM1899,
            eWeapon.ShotgunSawedoff
        };

        #endregion

        #region Persistent Mod Settings (GTA 6 SadoMOD Parity)

        // UI & Ayarlar (GTA 6 ile birebir)
        private int _uiThemeMode = 1;           // 0=Klasik, 1=Modern (Sol Yan), 2=Ust Sekmeli, 3=Sag Kenar
        private int _uiScaleIndex = 1;          // 0=Kompakt, 1=Orta, 2=Buyuk, 3=Cok Buyuk
        private int _uiBgColorIndex = 0;        // 0..8 (7=Okyanus Degrade, 8=Visne Degrade)
        private int _uiBgOpacityIndex = 7;      // 0..7 (%30..%96)
        private int _uiTextColorIndex = 0;      // 0=Beyaz, 1=Sari, 2=Turuncu, 3=Yesil, 4=Mavi
        private int _uiFontIndex = 0;           // 0=Segoe UI, 1=Segoe UI Kalin, 2=Arial Kalin, 3=Tahoma
        private int _uiCursorSizeIndex = 2;     // 0=Normal..4=Dev
        private int _uiCursorColorIndex = 1;    // 0=Beyaz, 1=Sari..6=Turuncu
        private bool _uiSoundsEnabled = true;
        private bool _uiWheelSoundsEnabled = true;
        private int _menuToggleKeyIndex = 0;    // 0=F5, 1=F1

        // Oyuncu & Koruma
        private bool _godAndAmmoEnabled = true;
        private bool _neverWantedEnabled = false;
        private int _superJumpIndex = 0;        // 0=Kapali, 1=3m..5=20m
        private bool _superJumpExplosive = false;
        private int _guardWeaponIndex = 0;
        private int _moneyAmountIndex = 2;      // $1.000

        // Silahlar
        private bool _infiniteClipEnabled = true;
        private bool _explosiveAmmoEnabled = false;

        // Gorunum (Dusman & Nisangah)
        private bool _markersEnabled = true;
        private int _visualMode = 0;            // 0=Vucut Dolgu, 1=Ince+Kafa, 2=3D Isik, 3=Silindir, 4=Duz Kutu, 5=Koseli Kutu
        private int _enemyColorIndex = 0;       // 0=Kirmizi, 1=Sari, 2=Turkuaz, 3=Pembe, 4=Yesil, 5=Mavi, 6=Beyaz
        private int _enemyAlphaIndex = 2;       // 0=%25, 1=%50, 2=%75, 3=%100
        private int _crosshairStyle = 0;        // 0=Daire, 1=Arti, 2=Daire+Arti, 3=Nokta+Daire, 4=T-Stil, 5=Kapali
        private int _crosshairSizeIdx = 1;      // 0=Normal, 1=Buyuk, 2=Cok Buyuk, 3=Dev
        private float _crosshairThicknessScale = 1.0f;
        private int _crosshairColorIdx = 0;     // 0=Yesil, 1=Sari, 2=Turkuaz, 3=Beyaz, 4=Kirmizi
        private bool _crosshairAlwaysOn = false;

        // Ucus
        private bool _flyModeEnabled = false;
        private float _flySpeedFactor = 1.5f;   // 0.5x .. 10.0x
        private int _flyTransparency = 100;     // %0 .. %100

        // At & Arac
        private bool _horseStaminaEnabled = true;
        private int _selectedHorseIndex = 0;
        private int _selectedWagonIndex = 0;

        // Harita
        private bool _autoTeleportWaypoint = false;
        private int _selectedFavIndex = 0;

        // Hava
        private int _weatherIndex = 0;
        private bool _daylightLockEnabled = false;
        private bool _weatherLocked = false;
        private int _weatherCycleIndex = 0;     // 0=Kapali, 1=1dk, 2=3dk, 3=5dk, 4=10dk
        private int _rainLevelIndex = 0;        // 0=Otomatik, 1=%0..5=%100
        private int _snowLevelIndex = 0;        // 0=Otomatik, 1=%0..5=%100
        private int _windSpeedIndex = 0;        // 0=Otomatik, 1=0..5=35m/s
        private int _timePresetIndex = 0;       // 0=Degistirme, 1..7
        private bool _clockFrozen = false;

        #endregion

        #region Runtime State

        private bool _menuOpen = false;
        private int _activeCat = 0;
        private bool _sidebarFocus = false;
        private readonly int[] _catItemIdx = new int[CatCount];
        private readonly int[] _catScroll = new int[CatCount];

        // Toast Banner
        private string _toastText = "";
        private Rgba _toastAccent = new Rgba(0, 229, 163, 255);
        private int _toastUntilTick = 0;

        // Timers & caches
        private const float MaxDistance = 150.0f;
        private const int ScanIntervalMs = 150;
        private const int OffhandClipIntervalMs = 60;
        private const int CircleSegments = 64;

        // Cached real screen resolution & aspect ratio (RDR2.UI.Screen.AspectRatio hardcodes 1.0f!)
        private int _screenW = 1920;
        private int _screenH = 1080;
        private float _cachedAspect = 16.0f / 9.0f;
        private int _lastAspectCheckTick = 0;

        // Persistent unmanaged UTF-8 text cache to prevent ScriptHookRDRDotNet CleanupStrings()
        // from freeing HUD._DISPLAY_TEXT pointers before RDR2's render thread reads them,
        // and to avoid overflowing RDR2's finite MISC.VAR_STRING ring buffer every frame.
        private readonly Dictionary<string, ulong> _pinnedTextCache = new Dictionary<string, ulong>(256);
        private readonly List<IntPtr> _deferredFreePtrs = new List<IntPtr>();
        private int _deferredFreeTick = 0;

        // Reusable UI arrays to avoid per-frame GC churn
        private readonly RectF[] _tabRectsCache = new RectF[CatCount];
        private string[] _rowLabelsCache = new string[16];
        private string[] _rowValsCache = new string[16];
        private Rgba[] _rowValColsCache = new Rgba[16];

        // Debounced INI persistence (avoids blocking frame ticks on disk I/O)
        private bool _settingsDirty = false;
        private int _settingsDirtyTick = 0;

        // DX12 Native ImGui Overlay Shared-Memory Bridge (SadoMOD_RDR2_UI.asi)
        private const uint SharedUiMagic = 0x53414432u; // 'SAD2'
        private const uint SharedUiVersion = 2u;
        private const int SharedUiMaxRects = 512;
        private const int SharedUiMaxTexts = 128;
        private const int SharedUiMaxCursor = 64;
        private const int SharedUiMaxTextBytes = 160;
        private const int SharedUiHeaderBytes = 32;
        private const int SharedUiFrameBytes = 41488;
        private const int SharedUiTotalBytes = SharedUiHeaderBytes + SharedUiFrameBytes * 2;
        private const int SharedUiRectsOffset = 16;
        private const int SharedUiTextsOffset = 16400;
        private const int SharedUiCursorOffset = 39440;

        private IntPtr _sharedUiMap = IntPtr.Zero;
        private IntPtr _sharedUiPtr = IntPtr.Zero;
        private int _lastSharedUiRetryTick = 0;
        private bool _useDx12Overlay = false;
        private bool _cursorLayerActive = false;
        private int _buildBufIdx = 0;
        private int _buildRectCount = 0;
        private int _buildTextCount = 0;
        private int _buildCursorCount = 0;
        private readonly byte[] _utf8Scratch = new byte[SharedUiMaxTextBytes];

        private int _lastToggleTick = 0;
        private int _lastScanTick = 0;
        private int _lastOffhandClipTick = 0;
        private int _lastVitalsTick = 0;
        private int _lastWeatherCycleTick = 0;
        private int _lastDaylightTick = 0;
        private int _initTick = 0;
        private bool _welcomeShown = false;

        private readonly List<Ped> _cachedEnemies = new List<Ped>();
        private readonly List<Ped> _bodyguards = new List<Ped>();
        private readonly List<SavedFavLoc> _favLocations = new List<SavedFavLoc>();
        private readonly Random _rng = new Random();
        private readonly Stopwatch _frameTimer = new Stopwatch();

        // Fly / Jump / Waypoint tracking
        private int _lastFlyEntity = 0;
        private int _lastGodHorse = 0;
        private bool _wasJumping = false;
        private bool _superJumpAirborne = false;
        private float _superJumpPeakZ = 0.0f;
        private int _lastJumpBoostTick = 0;
        private Vector3 _lastWaypointPos = Vector3.Zero;
        private bool _hadWaypoint = false;
        private int _lastAutoTpTick = 0;
        private Vector3 _lastExplosiveImpact = Vector3.Zero;
        private int _lastExplosiveTick = 0;
        private int _pendingShotTick = 0;
        private IntPtr _impactScrVecPtr = IntPtr.Zero;

        // Guvenli Zemin Yuklemeli Isinlanma (GTA 6 SadoMOD tarzi)
        private bool _tpInProgress = false;
        private float _tpTargetX = 0.0f;
        private float _tpTargetY = 0.0f;
        private float _tpFallbackZ = 120.0f;
        private string _tpLabel = "";
        private int _tpStartTick = 0;
        private int _tpEntityHandle = 0;
        private int _tpProbeStep = 0;

        // Mouse input state
        private bool _prevLButton = false;
        private bool _prevRButton = false;
        private int _lastWheelTick = 0;
        private bool _prevF10Down = false;
        private int _lastFlyToggleTick = 0;
        private int _lastCrosshairToggleTick = 0;

        // Settings file paths
        private string _iniPath;
        private string _favPath;

        #endregion

        public EnemyMarker3D()
        {
            Interval = 0;
            Tick += OnTick;
            KeyDown += OnKeyDown;
            Aborted += OnAborted;
            _frameTimer.Start();

            string baseDir = AppDomain.CurrentDomain.BaseDirectory;
            string scriptsDir = Path.Combine(baseDir, "scripts");
            if (!Directory.Exists(scriptsDir)) scriptsDir = baseDir;
            _iniPath = Path.Combine(scriptsDir, "SadoMOD_RDR2.ini");
            _favPath = Path.Combine(scriptsDir, "SadoMOD_RDR2_Favoriler.ini");

            LoadSettings();
            LoadFavorites();
            TryConnectSharedUi();
            _impactScrVecPtr = Marshal.AllocHGlobal(64);
        }

        private void OnAborted(object sender, EventArgs e)
        {
            CloseSharedUi();
            if (_impactScrVecPtr != IntPtr.Zero)
            {
                try { Marshal.FreeHGlobal(_impactScrVecPtr); } catch { }
                _impactScrVecPtr = IntPtr.Zero;
            }
            FlushPendingSettings(true);
            FreeAllPinnedTexts();
            RestoreFlyEntity();
            DismissBodyguards(true);
            try { GRAPHICS.SET_SCRIPT_GFX_DRAW_ORDER(4); } catch { }
            try { CLOCK.PAUSE_CLOCK(false, 0UL); } catch { }
            try { MISC._SET_WEATHER_TYPE_FROZEN(false); } catch { }
        }

        private void TryConnectSharedUi()
        {
            if (_sharedUiPtr != IntPtr.Zero) return;
            try
            {
                const uint FILE_MAP_ALL_ACCESS = 0xF001F;
                IntPtr hMap = OpenFileMappingA(FILE_MAP_ALL_ACCESS, false, "Local\\SadoMOD_RDR2_DrawList_v2");
                if (hMap == IntPtr.Zero) return;
                IntPtr ptr = MapViewOfFile(hMap, FILE_MAP_ALL_ACCESS, 0, 0, new UIntPtr((uint)SharedUiTotalBytes));
                if (ptr == IntPtr.Zero)
                {
                    CloseHandle(hMap);
                    return;
                }
                _sharedUiMap = hMap;
                _sharedUiPtr = ptr;
            }
            catch { }
        }

        private void CloseSharedUi()
        {
            try
            {
                if (_sharedUiPtr != IntPtr.Zero)
                {
                    Marshal.WriteInt64(_sharedUiPtr, 24, 0L); // scriptHeartbeatMs = 0 (hide immediately)
                    UnmapViewOfFile(_sharedUiPtr);
                    _sharedUiPtr = IntPtr.Zero;
                }
                if (_sharedUiMap != IntPtr.Zero)
                {
                    CloseHandle(_sharedUiMap);
                    _sharedUiMap = IntPtr.Zero;
                }
            }
            catch { }
            _useDx12Overlay = false;
        }

        private bool BeginDx12Frame(int nowTick)
        {
            if (_sharedUiPtr == IntPtr.Zero)
            {
                if ((nowTick - _lastSharedUiRetryTick) >= 1000)
                {
                    _lastSharedUiRetryTick = nowTick;
                    TryConnectSharedUi();
                }
                if (_sharedUiPtr == IntPtr.Zero)
                {
                    _useDx12Overlay = false;
                    return false;
                }
            }

            uint magic = (uint)Marshal.ReadInt32(_sharedUiPtr, 0);
            uint ver = (uint)Marshal.ReadInt32(_sharedUiPtr, 4);
            int ready = Marshal.ReadInt32(_sharedUiPtr, 8);
            ulong hookHb = (ulong)Marshal.ReadInt64(_sharedUiPtr, 16);
            ulong nowMs = GetTickCount64();

            if (magic != SharedUiMagic || ver != SharedUiVersion || ready != 1 || nowMs < hookHb || (nowMs - hookHb) > 1500UL)
            {
                _useDx12Overlay = false;
                return false;
            }

            int curActive = Marshal.ReadInt32(_sharedUiPtr, 12) & 1;
            _buildBufIdx = curActive ^ 1;
            _buildRectCount = 0;
            _buildTextCount = 0;
            _buildCursorCount = 0;
            _cursorLayerActive = false;
            _useDx12Overlay = true;
            return true;
        }

        private void CommitDx12Frame()
        {
            if (!_useDx12Overlay || _sharedUiPtr == IntPtr.Zero) return;
            int frameOff = SharedUiHeaderBytes + _buildBufIdx * SharedUiFrameBytes;
            Marshal.WriteInt32(_sharedUiPtr, frameOff + 0, _buildRectCount);
            Marshal.WriteInt32(_sharedUiPtr, frameOff + 4, _buildTextCount);
            Marshal.WriteInt32(_sharedUiPtr, frameOff + 8, _buildCursorCount);
            Marshal.WriteInt32(_sharedUiPtr, frameOff + 12, 0);
            Thread.MemoryBarrier();
            Marshal.WriteInt32(_sharedUiPtr, 12, _buildBufIdx);
            Marshal.WriteInt64(_sharedUiPtr, 24, (long)GetTickCount64());
        }

        private void SubmitEmptyDx12Frame()
        {
            if (_sharedUiPtr == IntPtr.Zero) return;
            if ((uint)Marshal.ReadInt32(_sharedUiPtr, 0) != SharedUiMagic) return;
            int curActive = Marshal.ReadInt32(_sharedUiPtr, 12) & 1;
            int nextIdx = curActive ^ 1;
            int frameOff = SharedUiHeaderBytes + nextIdx * SharedUiFrameBytes;
            Marshal.WriteInt32(_sharedUiPtr, frameOff + 0, 0);
            Marshal.WriteInt32(_sharedUiPtr, frameOff + 4, 0);
            Marshal.WriteInt32(_sharedUiPtr, frameOff + 8, 0);
            Thread.MemoryBarrier();
            Marshal.WriteInt32(_sharedUiPtr, 12, nextIdx);
            Marshal.WriteInt64(_sharedUiPtr, 24, (long)GetTickCount64());
        }

        private void PushDx12Rect(float x, float y, float w, float h, uint col1, uint col2, uint col3, uint flags)
        {
            int frameOff = SharedUiHeaderBytes + _buildBufIdx * SharedUiFrameBytes;
            int off;
            if (_cursorLayerActive)
            {
                if (_buildCursorCount >= SharedUiMaxCursor) return;
                off = frameOff + SharedUiCursorOffset + _buildCursorCount * 32;
                _buildCursorCount++;
            }
            else
            {
                if (_buildRectCount >= SharedUiMaxRects) return;
                off = frameOff + SharedUiRectsOffset + _buildRectCount * 32;
                _buildRectCount++;
            }
            Marshal.WriteInt32(_sharedUiPtr, off + 0, FloatToIntBits(x));
            Marshal.WriteInt32(_sharedUiPtr, off + 4, FloatToIntBits(y));
            Marshal.WriteInt32(_sharedUiPtr, off + 8, FloatToIntBits(w));
            Marshal.WriteInt32(_sharedUiPtr, off + 12, FloatToIntBits(h));
            Marshal.WriteInt32(_sharedUiPtr, off + 16, (int)col1);
            Marshal.WriteInt32(_sharedUiPtr, off + 20, (int)col2);
            Marshal.WriteInt32(_sharedUiPtr, off + 24, (int)col3);
            Marshal.WriteInt32(_sharedUiPtr, off + 28, (int)flags);
        }

        private void PushDx12Text(string text, float x, float y, float scale, Rgba c, bool centered)
        {
            if (_buildTextCount >= SharedUiMaxTexts || string.IsNullOrEmpty(text)) return;
            int frameOff = SharedUiHeaderBytes + _buildBufIdx * SharedUiFrameBytes;
            int off = frameOff + SharedUiTextsOffset + _buildTextCount * 180;
            _buildTextCount++;

            Marshal.WriteInt32(_sharedUiPtr, off + 0, FloatToIntBits(x));
            Marshal.WriteInt32(_sharedUiPtr, off + 4, FloatToIntBits(y));
            Marshal.WriteInt32(_sharedUiPtr, off + 8, FloatToIntBits(scale));
            Marshal.WriteInt32(_sharedUiPtr, off + 12, (int)PackRgba(c));
            int textFlags = (centered ? 1 : 0) | ((ClampInt(_uiFontIndex, 0, 3) & 0xF) << 8);
            Marshal.WriteInt32(_sharedUiPtr, off + 16, textFlags);

            int maxChars = Math.Min(text.Length, SharedUiMaxTextBytes - 1);
            int byteCount = Encoding.UTF8.GetBytes(text, 0, maxChars, _utf8Scratch, 0);
            if (byteCount >= SharedUiMaxTextBytes) byteCount = SharedUiMaxTextBytes - 1;
            _utf8Scratch[byteCount] = 0;
            IntPtr dstPtr = new IntPtr(_sharedUiPtr.ToInt64() + off + 20);
            Marshal.Copy(_utf8Scratch, 0, dstPtr, byteCount + 1);
        }

        private ulong GetPinnedDisplayTextPtr(string text)
        {
            ulong ptrUlong;
            if (_pinnedTextCache.TryGetValue(text, out ptrUlong))
                return ptrUlong;

            string formatted = text;
            try
            {
                string varStr = MISC.VAR_STRING(10, "LITERAL_STRING", text);
                if (!string.IsNullOrEmpty(varStr)) formatted = varStr;
            }
            catch { }

            byte[] utf8 = Encoding.UTF8.GetBytes(formatted);
            IntPtr mem = Marshal.AllocHGlobal(utf8.Length + 1);
            Marshal.Copy(utf8, 0, mem, utf8.Length);
            Marshal.WriteByte(mem, utf8.Length, 0);
            ptrUlong = (ulong)mem.ToInt64();

            if (_pinnedTextCache.Count >= 1536)
            {
                foreach (KeyValuePair<string, ulong> kv in _pinnedTextCache)
                    _deferredFreePtrs.Add(new IntPtr((long)kv.Value));
                _pinnedTextCache.Clear();
                _deferredFreeTick = Environment.TickCount + 3000;
            }

            _pinnedTextCache[text] = ptrUlong;
            return ptrUlong;
        }

        private void ProcessDeferredPinnedFrees(int now)
        {
            if (_deferredFreePtrs.Count == 0 || (now - _deferredFreeTick) < 0) return;
            for (int i = 0; i < _deferredFreePtrs.Count; i++)
            {
                try { Marshal.FreeHGlobal(_deferredFreePtrs[i]); } catch { }
            }
            _deferredFreePtrs.Clear();
        }

        private void FreeAllPinnedTexts()
        {
            foreach (KeyValuePair<string, ulong> kv in _pinnedTextCache)
            {
                try { Marshal.FreeHGlobal(new IntPtr((long)kv.Value)); } catch { }
            }
            _pinnedTextCache.Clear();
            for (int i = 0; i < _deferredFreePtrs.Count; i++)
            {
                try { Marshal.FreeHGlobal(_deferredFreePtrs[i]); } catch { }
            }
            _deferredFreePtrs.Clear();
        }

        #region Settings & Favorites Persistence

        private void LoadSettings()
        {
            try
            {
                if (!File.Exists(_iniPath)) return;
                string[] lines = File.ReadAllLines(_iniPath);
                for (int i = 0; i < lines.Length; i++)
                {
                    string line = lines[i].Trim();
                    if (line.Length == 0 || line.StartsWith("#") || line.StartsWith(";")) continue;
                    int eq = line.IndexOf('=');
                    if (eq <= 0) continue;
                    string k = line.Substring(0, eq).Trim().ToLowerInvariant();
                    string v = line.Substring(eq + 1).Trim();
                    int iv;
                    float fv;
                    bool hasInt = int.TryParse(v, out iv);
                    bool hasFloat = float.TryParse(v, NumberStyles.Float, CultureInfo.InvariantCulture, out fv);

                    if (k == "ui_theme" && hasInt) _uiThemeMode = ClampInt(iv, 0, 3);
                    else if (k == "ui_scale" && hasInt) _uiScaleIndex = ClampInt(iv, 0, 3);
                    else if (k == "ui_bg_color" && hasInt) _uiBgColorIndex = ClampInt(iv, 0, 8);
                    else if (k == "ui_bg_opacity" && hasInt) _uiBgOpacityIndex = ClampInt(iv, 0, 7);
                    else if (k == "ui_text_color" && hasInt) _uiTextColorIndex = ClampInt(iv, 0, 4);
                    else if (k == "ui_font" && hasInt) _uiFontIndex = ClampInt(iv, 0, 3);
                    else if (k == "ui_cursor_size" && hasInt) _uiCursorSizeIndex = ClampInt(iv, 0, 4);
                    else if (k == "ui_cursor_color" && hasInt) _uiCursorColorIndex = ClampInt(iv, 0, 6);
                    else if (k == "ui_sounds" && hasInt) _uiSoundsEnabled = (iv != 0);
                    else if (k == "ui_wheel_sounds" && hasInt) _uiWheelSoundsEnabled = (iv != 0);
                    else if (k == "menu_key" && hasInt) _menuToggleKeyIndex = ClampInt(iv, 0, 1);
                    else if (k == "markers" && hasInt) _markersEnabled = (iv != 0);
                    else if (k == "visual_mode" && hasInt) _visualMode = ClampInt(iv, 0, 5);
                    else if (k == "enemy_color" && hasInt) _enemyColorIndex = ClampInt(iv, 0, 6);
                    else if (k == "enemy_alpha" && hasInt) _enemyAlphaIndex = ClampInt(iv, 0, 3);
                    else if (k == "crosshair_style" && hasInt) _crosshairStyle = ClampInt(iv, 0, 5);
                    else if (k == "crosshair_size" && hasInt) _crosshairSizeIdx = ClampInt(iv, 0, 3);
                    else if (k == "crosshair_thick" && hasFloat) _crosshairThicknessScale = ClampFloat(fv, 0.5f, 2.5f);
                    else if (k == "crosshair_color" && hasInt) _crosshairColorIdx = ClampInt(iv, 0, 4);
                    else if (k == "crosshair_always" && hasInt) _crosshairAlwaysOn = (iv != 0);
                    else if (k == "god_mode" && hasInt) _godAndAmmoEnabled = (iv != 0);
                    else if (k == "never_wanted" && hasInt) _neverWantedEnabled = (iv != 0);
                    else if (k == "super_jump" && hasInt) _superJumpIndex = ClampInt(iv, 0, 5);
                    else if (k == "super_jump_exp" && hasInt) _superJumpExplosive = (iv != 0);
                    else if (k == "guard_weapon" && hasInt) _guardWeaponIndex = ClampInt(iv, 0, 4);
                    else if (k == "inf_clip" && hasInt) _infiniteClipEnabled = (iv != 0);
                    else if (k == "exp_ammo" && hasInt) _explosiveAmmoEnabled = (iv != 0);
                    else if (k == "horse_stamina" && hasInt) _horseStaminaEnabled = (iv != 0);
                    else if (k == "fly_speed" && hasFloat) _flySpeedFactor = ClampFloat(fv, 0.5f, 10.0f);
                    else if (k == "fly_alpha" && hasInt) _flyTransparency = ClampInt(iv, 0, 100);
                    else if (k == "auto_wp_tp" && hasInt) _autoTeleportWaypoint = (iv != 0);
                    else if (k == "daylight_lock" && hasInt) _daylightLockEnabled = (iv != 0);
                }
            }
            catch { }
        }

        private void SaveSettings()
        {
            _settingsDirty = true;
            _settingsDirtyTick = Environment.TickCount;
        }

        private void FlushPendingSettings(bool force)
        {
            if (!_settingsDirty) return;
            if (!force && (Environment.TickCount - _settingsDirtyTick) < 350) return;
            _settingsDirty = false;
            try
            {
                List<string> lines = new List<string>();
                lines.Add("# SadoMOD v2 (RDR2) Ayarlari");
                lines.Add("ui_theme=" + _uiThemeMode);
                lines.Add("ui_scale=" + _uiScaleIndex);
                lines.Add("ui_bg_color=" + _uiBgColorIndex);
                lines.Add("ui_bg_opacity=" + _uiBgOpacityIndex);
                lines.Add("ui_text_color=" + _uiTextColorIndex);
                lines.Add("ui_font=" + _uiFontIndex);
                lines.Add("ui_cursor_size=" + _uiCursorSizeIndex);
                lines.Add("ui_cursor_color=" + _uiCursorColorIndex);
                lines.Add("ui_sounds=" + (_uiSoundsEnabled ? 1 : 0));
                lines.Add("ui_wheel_sounds=" + (_uiWheelSoundsEnabled ? 1 : 0));
                lines.Add("menu_key=" + _menuToggleKeyIndex);
                lines.Add("markers=" + (_markersEnabled ? 1 : 0));
                lines.Add("visual_mode=" + _visualMode);
                lines.Add("enemy_color=" + _enemyColorIndex);
                lines.Add("enemy_alpha=" + _enemyAlphaIndex);
                lines.Add("crosshair_style=" + _crosshairStyle);
                lines.Add("crosshair_size=" + _crosshairSizeIdx);
                lines.Add("crosshair_thick=" + _crosshairThicknessScale.ToString("0.00", CultureInfo.InvariantCulture));
                lines.Add("crosshair_color=" + _crosshairColorIdx);
                lines.Add("crosshair_always=" + (_crosshairAlwaysOn ? 1 : 0));
                lines.Add("god_mode=" + (_godAndAmmoEnabled ? 1 : 0));
                lines.Add("never_wanted=" + (_neverWantedEnabled ? 1 : 0));
                lines.Add("super_jump=" + _superJumpIndex);
                lines.Add("super_jump_exp=" + (_superJumpExplosive ? 1 : 0));
                lines.Add("guard_weapon=" + _guardWeaponIndex);
                lines.Add("inf_clip=" + (_infiniteClipEnabled ? 1 : 0));
                lines.Add("exp_ammo=" + (_explosiveAmmoEnabled ? 1 : 0));
                lines.Add("horse_stamina=" + (_horseStaminaEnabled ? 1 : 0));
                lines.Add("fly_speed=" + _flySpeedFactor.ToString("0.0", CultureInfo.InvariantCulture));
                lines.Add("fly_alpha=" + _flyTransparency);
                lines.Add("auto_wp_tp=" + (_autoTeleportWaypoint ? 1 : 0));
                lines.Add("daylight_lock=" + (_daylightLockEnabled ? 1 : 0));
                File.WriteAllLines(_iniPath, lines.ToArray());
            }
            catch { }
        }

        private void LoadFavorites()
        {
            _favLocations.Clear();
            try
            {
                if (!File.Exists(_favPath)) return;
                string[] lines = File.ReadAllLines(_favPath);
                for (int i = 0; i < lines.Length; i++)
                {
                    string line = lines[i].Trim();
                    if (line.Length == 0 || line.StartsWith("#")) continue;
                    string[] parts = line.Split('|');
                    if (parts.Length < 4) continue;
                    float x, y, z;
                    if (float.TryParse(parts[1], NumberStyles.Float, CultureInfo.InvariantCulture, out x) &&
                        float.TryParse(parts[2], NumberStyles.Float, CultureInfo.InvariantCulture, out y) &&
                        float.TryParse(parts[3], NumberStyles.Float, CultureInfo.InvariantCulture, out z))
                    {
                        SavedFavLoc loc = new SavedFavLoc();
                        loc.Name = parts[0].Trim();
                        loc.X = x; loc.Y = y; loc.Z = z;
                        _favLocations.Add(loc);
                    }
                }
            }
            catch { }
        }

        private void SaveFavorites()
        {
            try
            {
                List<string> lines = new List<string>();
                lines.Add("# SadoMOD RDR2 Kayitli Favori Konumlar (Ad|X|Y|Z)");
                for (int i = 0; i < _favLocations.Count; i++)
                {
                    SavedFavLoc f = _favLocations[i];
                    lines.Add(string.Format(CultureInfo.InvariantCulture, "{0}|{1:0.00}|{2:0.00}|{3:0.00}", f.Name, f.X, f.Y, f.Z));
                }
                File.WriteAllLines(_favPath, lines.ToArray());
            }
            catch { }
        }

        #endregion

        #region Helpers (Math, Sound, Toast, Palette)

        private static int ClampInt(int v, int min, int max)
        {
            if (v < min) return min;
            if (v > max) return max;
            return v;
        }

        private static float ClampFloat(float v, float min, float max)
        {
            if (v < min) return min;
            if (v > max) return max;
            return v;
        }

        private string CurrentToggleKeyName()
        {
            return (_menuToggleKeyIndex == 1) ? "F1" : "F5";
        }

        private Keys CurrentToggleKey()
        {
            return (_menuToggleKeyIndex == 1) ? Keys.F1 : Keys.F5;
        }

        private void PlayMenuSound(string soundName, bool isWheel = false)
        {
            if (!_uiSoundsEnabled) return;
            if (isWheel && !_uiWheelSoundsEnabled) return;
            try { AUDIO.PLAY_SOUND_FRONTEND(soundName, "HUD_PLAYER_MENU", true, 0); } catch { }
        }

        private void ShowToast(string msg, Rgba accent, int durationMs = 2800)
        {
            _toastText = msg;
            _toastAccent = accent;
            _toastUntilTick = Environment.TickCount + durationMs;
        }

        private void ShowToastAccent(string msg, int durationMs = 2800)
        {
            ShowToast(msg, ComputeUiPalette().AccentCol, durationMs);
        }

        private int CurrentBgOpacityPct()
        {
            return OpacityPcts[ClampInt(_uiBgOpacityIndex, 0, OpacityPcts.Length - 1)];
        }

        private UiPalette ComputeUiPalette()
        {
            BaseTheme t = BgThemes[ClampInt(_uiBgColorIndex, 0, BgThemes.Length - 1)];
            int pct = CurrentBgOpacityPct();
            int aWin = ClampInt((pct * 255) / 100, 64, 248);
            int aCard = ClampInt(((pct - 4) * 255) / 100, 56, 245);
            int aAlt = ClampInt((pct * 180) / 100, 35, 190);
            int aSel = ClampInt((pct * 235) / 100, 125, 240);
            int aHov = ClampInt((pct * 205) / 100, 95, 215);
            int aPill = ClampInt((pct * 235) / 100, 145, 240);

            int aSideEff = (t.GradientId != 0) ? ClampInt((pct * 76) / 100, 22, 74) : aCard;
            int aCardEff = (t.GradientId != 0) ? ClampInt((pct * 56) / 100, 16, 56) : aCard;
            int aAltEff = (t.GradientId != 0) ? ClampInt((pct * 52) / 100, 16, 52) : aAlt;

            UiPalette p = new UiPalette();
            p.WinBg = Rgba.FromRgbA(t.WinRgb, aWin);
            p.SideBg = Rgba.FromRgbA(t.SideRgb, aSideEff);
            p.CardBg = Rgba.FromRgbA(t.CardRgb, aCardEff);
            p.RowAltBg = Rgba.FromRgbA(t.AltRgb, aAltEff);
            p.BorderCol = Rgba.FromRgbA(t.BorderRgb, 238);
            p.AccentCol = Rgba.FromRgbA(t.AccentRgb, 255);
            p.SelBg = Rgba.FromRgbA(t.SelRgb, aSel);
            p.HoverBg = Rgba.FromRgbA(t.HoverRgb, aHov);
            p.PillBg = Rgba.FromRgbA(t.PillRgb, aPill);
            p.GradientId = t.GradientId;
            p.GradTopRgb = t.GradTopRgb;
            p.GradMidRgb = t.GradMidRgb;
            p.GradBotRgb = t.GradBotRgb;
            p.WinAlpha = aWin;

            int ti = ClampInt(_uiTextColorIndex, 0, 4);
            p.TextPrimary = Rgba.FromRgba(TextThemeColors[ti, 0]);
            p.TextSecondary = Rgba.FromRgba(TextThemeColors[ti, 1]);
            p.TextMuted = Rgba.FromRgba(TextThemeColors[ti, 2]);
            return p;
        }

        private Rgba GetCustomCursorColor()
        {
            return Rgba.FromRgba(CursorColors[ClampInt(_uiCursorColorIndex, 0, CursorColors.Length - 1)]);
        }

        private void UpdateScreenMetrics()
        {
            int w = 0, h = 0;
            try
            {
                IntPtr hwnd = IntPtr.Zero;
                try { hwnd = Process.GetCurrentProcess().MainWindowHandle; } catch { }
                if (hwnd == IntPtr.Zero) hwnd = GetForegroundWindow();
                if (hwnd != IntPtr.Zero)
                {
                    WIN_RECT rc;
                    if (GetClientRect(hwnd, out rc))
                    {
                        w = rc.Right - rc.Left;
                        h = rc.Bottom - rc.Top;
                    }
                }
            }
            catch { }

            if (w < 320 || h < 200)
            {
                try
                {
                    Rectangle bounds = System.Windows.Forms.Screen.PrimaryScreen.Bounds;
                    w = bounds.Width;
                    h = bounds.Height;
                }
                catch { }
            }

            if (w >= 320 && h >= 200)
            {
                float a = (float)w / (float)h;
                if (a >= 0.8f && a <= 4.0f)
                {
                    _screenW = w;
                    _screenH = h;
                    _cachedAspect = a;
                    return;
                }
            }

            _screenW = 1920;
            _screenH = 1080;
            _cachedAspect = 16.0f / 9.0f;
        }

        private float GetAspect()
        {
            int now = Environment.TickCount;
            if (_lastAspectCheckTick == 0 || (now - _lastAspectCheckTick) >= 500)
            {
                _lastAspectCheckTick = now;
                UpdateScreenMetrics();
            }
            return _cachedAspect;
        }

        private float PxX(float px) { return px / (1080.0f * GetAspect()); }
        private float PxY(float px) { return px / 1080.0f; }

        #endregion

        #region Category Item Counts & Active Dot Indicators

        private int GetCatItemCount(int cat)
        {
            switch (cat)
            {
                case CAT_PLAYER:    return 12;
                case CAT_WEAPONS:   return 8;
                case CAT_VISUAL:    return 9;
                case CAT_FLIGHT:    return 3;
                case CAT_HORSE_VEH: return 7;
                case CAT_MAP:       return 4 + IconicPlaces.Length;
                case CAT_WEATHER:   return 12;
                case CAT_SETTINGS:  return 12;
                default: return 0;
            }
        }

        private bool IsCatActive(int cat)
        {
            switch (cat)
            {
                case CAT_PLAYER:    return _godAndAmmoEnabled || _neverWantedEnabled || _superJumpIndex > 0 || CountAliveBodyguards() > 0;
                case CAT_WEAPONS:   return _infiniteClipEnabled || _explosiveAmmoEnabled;
                case CAT_VISUAL:    return _markersEnabled || _crosshairStyle != 5;
                case CAT_FLIGHT:    return _flyModeEnabled;
                case CAT_HORSE_VEH: return _horseStaminaEnabled;
                case CAT_MAP:       return _autoTeleportWaypoint;
                case CAT_WEATHER:   return _daylightLockEnabled || _weatherLocked || _clockFrozen || _weatherCycleIndex > 0;
                default:            return false;
            }
        }

        private void ClampCatScroll(int cat, int visSlots)
        {
            int total = GetCatItemCount(cat);
            if (_catItemIdx[cat] >= total) _catItemIdx[cat] = Math.Max(0, total - 1);
            if (_catItemIdx[cat] < 0) _catItemIdx[cat] = 0;

            if (_catItemIdx[cat] < _catScroll[cat])
                _catScroll[cat] = _catItemIdx[cat];
            else if (_catItemIdx[cat] >= _catScroll[cat] + visSlots)
                _catScroll[cat] = _catItemIdx[cat] - visSlots + 1;

            int maxScroll = Math.Max(0, total - visSlots);
            if (_catScroll[cat] > maxScroll) _catScroll[cat] = maxScroll;
            if (_catScroll[cat] < 0) _catScroll[cat] = 0;
        }

        #endregion

        #region Keyboard & Mouse Input Handling

        private void OnKeyDown(object sender, KeyEventArgs e)
        {
            int now = Environment.TickCount;

            // Menu Toggle (F5 veya F1)
            if (e.KeyCode == CurrentToggleKey())
            {
                if (now - _lastToggleTick < 220) return;
                _lastToggleTick = now;
                _menuOpen = !_menuOpen;
                _sidebarFocus = false;
                if (!_menuOpen) FlushPendingSettings(true);
                PlayMenuSound(_menuOpen ? "SELECT" : "BACK");
                return;
            }

            // F2: Atini Yanina Cagir (Isinla)
            if (e.KeyCode == Keys.F2)
            {
                TeleportOrSpawnHorse(false);
                PlayMenuSound("SELECT");
                return;
            }

            // F3: Dusman Isaretci Hizli Ac/Kapat
            if (e.KeyCode == Keys.F3)
            {
                _markersEnabled = !_markersEnabled;
                SaveSettings();
                ShowToast(_markersEnabled ? "[SadoMOD] Dusman Isaretci: ACIK" : "[SadoMOD] Dusman Isaretci: KAPALI",
                    _markersEnabled ? new Rgba(46, 232, 138, 255) : new Rgba(148, 163, 184, 255));
                return;
            }

            // F7: Serbest Ucus Ac/Kapat
            if (e.KeyCode == Keys.F7)
            {
                ToggleFlyMode();
                return;
            }

            // F10: Nisangah (Crosshair) Stilleri Hizli Gecis
            if (e.KeyCode == Keys.F10)
            {
                CycleCrosshairStyle();
                return;
            }

            // F9: Hava Durumu Hizli Gecis
            if (e.KeyCode == Keys.F9)
            {
                _weatherIndex = (_weatherIndex + 1) % WeatherPresets.Length;
                ApplyWeatherPreset(_weatherIndex);
                ShowToast("[SadoMOD] Hava Durumu: " + WeatherPresets[_weatherIndex].Label, new Rgba(56, 189, 248, 255));
                return;
            }

            if (!_menuOpen) return;

            // Kapatma tuslari
            if (e.KeyCode == Keys.Escape || e.KeyCode == Keys.Back || e.KeyCode == Keys.NumPad0)
            {
                if (_sidebarFocus && e.KeyCode == Keys.Back)
                {
                    _sidebarFocus = false;
                    PlayMenuSound("NAV_LEFT");
                    return;
                }
                _menuOpen = false;
                FlushPendingSettings(true);
                PlayMenuSound("BACK");
                return;
            }

            // Tab: Sekmeler arasi hizli gecis (Shift+Tab geri)
            if (e.KeyCode == Keys.Tab)
            {
                int dir = e.Shift ? -1 : 1;
                _activeCat = (_activeCat + dir + CatCount) % CatCount;
                _sidebarFocus = false;
                PlayMenuSound("NAV_RIGHT");
                return;
            }

            ModernUiLayout layout = ComputeModernLayout();
            int visSlots = (_uiThemeMode == 0) ? 10 : layout.VisSlots;
            bool horiz = (_uiThemeMode == 2);

            if (_uiThemeMode >= 1 && _sidebarFocus)
            {
                if ((!horiz && (e.KeyCode == Keys.Up || e.KeyCode == Keys.NumPad8)) ||
                    (horiz && (e.KeyCode == Keys.Left || e.KeyCode == Keys.NumPad4)))
                {
                    _activeCat = (_activeCat - 1 + CatCount) % CatCount;
                    PlayMenuSound("NAV_UP");
                }
                else if ((!horiz && (e.KeyCode == Keys.Down || e.KeyCode == Keys.NumPad2)) ||
                         (horiz && (e.KeyCode == Keys.Right || e.KeyCode == Keys.NumPad6)))
                {
                    _activeCat = (_activeCat + 1) % CatCount;
                    PlayMenuSound("NAV_DOWN");
                }
                else if (e.KeyCode == Keys.Enter || e.KeyCode == Keys.Return || e.KeyCode == Keys.NumPad5 ||
                         (!horiz && (e.KeyCode == Keys.Right || e.KeyCode == Keys.NumPad6)) ||
                         (horiz && (e.KeyCode == Keys.Down || e.KeyCode == Keys.NumPad2)))
                {
                    _sidebarFocus = false;
                    PlayMenuSound("SELECT");
                }
                return;
            }

            int total = GetCatItemCount(_activeCat);
            if (e.KeyCode == Keys.Up || e.KeyCode == Keys.NumPad8)
            {
                if (horiz && _catItemIdx[_activeCat] == 0)
                {
                    _sidebarFocus = true;
                    PlayMenuSound("NAV_UP");
                    return;
                }
                _catItemIdx[_activeCat] = (_catItemIdx[_activeCat] - 1 + total) % total;
                ClampCatScroll(_activeCat, visSlots);
                PlayMenuSound("NAV_UP");
            }
            else if (e.KeyCode == Keys.Down || e.KeyCode == Keys.NumPad2)
            {
                _catItemIdx[_activeCat] = (_catItemIdx[_activeCat] + 1) % total;
                ClampCatScroll(_activeCat, visSlots);
                PlayMenuSound("NAV_DOWN");
            }
            else if (e.KeyCode == Keys.Enter || e.KeyCode == Keys.Return || e.KeyCode == Keys.NumPad5 ||
                     e.KeyCode == Keys.Right || e.KeyCode == Keys.NumPad6)
            {
                ActivateCatItem(_activeCat, _catItemIdx[_activeCat], 1);
                PlayMenuSound("SELECT");
            }
            else if (e.KeyCode == Keys.Left || e.KeyCode == Keys.NumPad4)
            {
                // Eger eylem butonuysa sol ok yan menuye odak gecirir, aksi halde degeri azaltir
                if (_uiThemeMode >= 1 && !horiz && IsActionItem(_activeCat, _catItemIdx[_activeCat]))
                {
                    _sidebarFocus = true;
                    PlayMenuSound("NAV_LEFT");
                }
                else
                {
                    ActivateCatItem(_activeCat, _catItemIdx[_activeCat], -1);
                    PlayMenuSound("NAV_LEFT");
                }
            }
        }

        private bool IsActionItem(int cat, int idx)
        {
            if (cat == CAT_PLAYER) return (idx == 2 || idx == 3 || idx == 4 || idx == 8 || idx == 9 || idx == 11);
            if (cat == CAT_WEAPONS) return (idx >= 2);
            if (cat == CAT_HORSE_VEH) return (idx == 1 || idx == 2 || idx == 4 || idx == 6);
            if (cat == CAT_MAP) return (idx == 0 || idx == 2 || idx >= 4);
            if (cat == CAT_WEATHER) return (idx == 3 || idx == 8 || idx == 11);
            if (cat == CAT_SETTINGS) return (idx == 11);
            return false;
        }

        private void HandleMenuMouseInput(ModernUiLayout L)
        {
            float mx, my;
            bool hasMouse = GetNormalizedMouse(out mx, out my);
            bool lDown = IsVkPressed(0x01); // VK_LBUTTON
            bool rDown = IsVkPressed(0x02); // VK_RBUTTON
            bool lClick = lDown && !_prevLButton;
            bool rClick = rDown && !_prevRButton;
            _prevLButton = lDown;
            _prevRButton = rDown;

            // Mouse tekerlegi ile kaydirma
            int now = Environment.TickCount;
            if (now - _lastWheelTick >= 65)
            {
                int total = GetCatItemCount(_activeCat);
                if (Game.IsDisabledControlPressed(eInputType.CursorScrollUp) || Game.IsControlPressed(eInputType.CursorScrollUp) ||
                    Game.IsDisabledControlPressed(eInputType.PrevWeapon) || Game.IsControlPressed(eInputType.PrevWeapon))
                {
                    _lastWheelTick = now;
                    _catItemIdx[_activeCat] = (_catItemIdx[_activeCat] - 1 + total) % total;
                    ClampCatScroll(_activeCat, L.VisSlots);
                    PlayMenuSound("NAV_UP", true);
                }
                else if (Game.IsDisabledControlPressed(eInputType.CursorScrollDown) || Game.IsControlPressed(eInputType.CursorScrollDown) ||
                         Game.IsDisabledControlPressed(eInputType.NextWeapon) || Game.IsControlPressed(eInputType.NextWeapon))
                {
                    _lastWheelTick = now;
                    _catItemIdx[_activeCat] = (_catItemIdx[_activeCat] + 1) % total;
                    ClampCatScroll(_activeCat, L.VisSlots);
                    PlayMenuSound("NAV_DOWN", true);
                }
            }

            if (!hasMouse || _uiThemeMode == 0) return;

            // Kapatma 'X' butonu
            RectF closeR = new RectF(L.CloseX, L.CloseY, L.CloseW, L.CloseH);
            if (lClick && closeR.Contains(mx, my))
            {
                _menuOpen = false;
                FlushPendingSettings(true);
                PlayMenuSound("BACK");
                return;
            }

            // Sekme tiklama
            for (int i = 0; i < CatCount; i++)
            {
                if (L.TabRects[i].Contains(mx, my))
                {
                    if (lClick)
                    {
                        _activeCat = i;
                        _sidebarFocus = false;
                        ClampCatScroll(_activeCat, L.VisSlots);
                        PlayMenuSound("SELECT");
                        return;
                    }
                }
            }

            // Satir hover + sol/sag tiklama
            int totalItems = GetCatItemCount(_activeCat);
            int visSlots = Math.Min(L.VisSlots, totalItems);
            float sbReserve = (totalItems > L.VisSlots) ? 0.015f : 0.008f;
            float rowX = L.ContentX + 0.009f;
            float rowW = L.ContentW - 0.009f - sbReserve;

            for (int slot = 0; slot < visSlots; slot++)
            {
                int idx = _catScroll[_activeCat] + slot;
                if (idx >= totalItems) break;
                float ry = L.ListY + slot * L.RowH;
                float rh = L.RowH - 0.004f;
                if (mx >= rowX && mx <= (rowX + rowW) && my >= ry && my <= (ry + rh))
                {
                    if (lClick || rClick)
                    {
                        _sidebarFocus = false;
                        _catItemIdx[_activeCat] = idx;
                        ActivateCatItem(_activeCat, idx, rClick ? -1 : 1);
                        PlayMenuSound(rClick ? "NAV_LEFT" : "SELECT");
                        return;
                    }
                }
            }
        }

        #endregion

        #region Menu Item Display & Activation (All 8 Categories)

        private void GetCatItemDisplay(int cat, int idx, out string label, out string valText, out Rgba valCol, out string desc)
        {
            Rgba green = new Rgba(46, 232, 138, 255);
            Rgba slate = new Rgba(148, 163, 184, 255);
            Rgba cyan  = new Rgba(56, 189, 248, 255);
            Rgba gold  = new Rgba(251, 191, 36, 255);
            Rgba red   = new Rgba(255, 115, 115, 255);
            UiPalette pal = ComputeUiPalette();

            label = ""; valText = ""; valCol = pal.TextPrimary; desc = "";

            if (cat == CAT_PLAYER)
            {
                switch (idx)
                {
                    case 0:
                        label = "Olumsuzluk + Dead Eye";
                        desc = "Karakter olmez, dusme/ragdoll korumasi, Dead Eye ve dayaniklilik sinirsiz kalir.";
                        valText = _godAndAmmoEnabled ? "[ACIK]" : "[KAPALI]";
                        valCol = _godAndAmmoEnabled ? green : slate;
                        break;
                    case 1:
                        label = "Kanun / Aranma Engelle";
                        desc = "Aranma seviyesi cikmaz, serife/kanun adamlarina yakalanmazsin.";
                        valText = _neverWantedEnabled ? "[ACIK]" : "[KAPALI]";
                        valCol = _neverWantedEnabled ? green : slate;
                        break;
                    case 2:
                        label = "Kafa Odulu (Bounty) Temizle";
                        desc = "Uzerindeki tum aranma ve kafa odulunu aninda sifirlar.";
                        valText = "[TEMIZLE]";
                        valCol = gold;
                        break;
                    case 3:
                        label = "Can + Dead Eye + At Yenile";
                        desc = "Canini, Dead Eye barini ve atinin tum cekirdeklerini %100 doldurur.";
                        valText = "[YENILE]";
                        valCol = green;
                        break;
                    case 4:
                        label = "Karakteri Temizle (Kan/Camur)";
                        desc = "Arthur/John uzerindeki kan, camur ve islakligi aninda temizler.";
                        valText = "[TEMIZLE]";
                        valCol = cyan;
                        break;
                    case 5:
                        string[] jNames = new string[] { "< Kapali >", "< 3m >", "< 5m >", "< 8m >", "< 12m >", "< 20m >" };
                        label = "Yuksek Ziplama";
                        desc = "Super ziplama yuksekligi (3m - 20m). Iniste dusme hasari korumasi aktif.";
                        valText = jNames[ClampInt(_superJumpIndex, 0, 5)];
                        valCol = (_superJumpIndex > 0) ? green : slate;
                        break;
                    case 6:
                        label = "Patlayici Inis (Ziplama)";
                        desc = "Yuksek ziplamadan yere inince etrafta sana zarar vermeyen sok patlamasi olusturur.";
                        valText = _superJumpExplosive ? "[ACIK]" : "[KAPALI]";
                        valCol = _superJumpExplosive ? green : slate;
                        break;
                    case 7:
                        label = "Koruma Silahi";
                        desc = "Cagirdigin korumalarin kullanacagi silahi secer (aktif korumalar da degisir).";
                        valText = "< " + GuardWeaponNames[ClampInt(_guardWeaponIndex, 0, 4)] + " >";
                        valCol = gold;
                        break;
                    case 8:
                        int alive = CountAliveBodyguards();
                        label = "Silahli Koruma Cagir";
                        desc = "Seni takip eden ve dusmanlara ates eden sadik koruma cagirir (en fazla 3).";
                        valText = string.Format("+ CAGIR ({0}/3)", alive);
                        valCol = (alive < 3) ? green : gold;
                        break;
                    case 9:
                        label = "Korumalari Gonder";
                        desc = "Tum aktif silahli korumalari gruptan cikarip kaldirir.";
                        valText = "[GONDER]";
                        valCol = red;
                        break;
                    case 10:
                        int cashCents = 0;
                        try { cashCents = MONEY._MONEY_GET_CASH_BALANCE(); } catch { }
                        label = "Para Miktari";
                        desc = string.Format("Mevcut Nakit: ${0:N2}  |  Sol/Sag ok ile eklenecek tutari secin.", cashCents / 100.0);
                        valText = "< " + MoneyLabels[ClampInt(_moneyAmountIndex, 0, MoneyLabels.Length - 1)] + " >";
                        valCol = gold;
                        break;
                    case 11:
                        label = "Cuzdana Nakit Ekle";
                        desc = "Secili para miktarini aninda cuzdanina ekler.";
                        valText = "[EKLE]";
                        valCol = green;
                        break;
                }
                return;
            }

            if (cat == CAT_WEAPONS)
            {
                switch (idx)
                {
                    case 0:
                        label = "Sinirsiz Sarjor / Mermi";
                        desc = "Sarjor degistirmeden (cift silah dahil) kesintisiz ates et.";
                        valText = _infiniteClipEnabled ? "[ACIK]" : "[KAPALI]";
                        valCol = _infiniteClipEnabled ? green : slate;
                        break;
                    case 1:
                        label = "Patlayici Mermi";
                        desc = "Ates ettigin her noktada guclu patlama olusturur (sana zarar vermez).";
                        valText = _explosiveAmmoEnabled ? "[ACIK]" : "[KAPALI]";
                        valCol = _explosiveAmmoEnabled ? gold : slate;
                        break;
                    case 2:
                        label = "Tum Hikaye Silahlarini Ver";
                        desc = "Tum 28 hikaye silahi, yakin dovus ve patlayicilari tam mermiyle verir.";
                        valText = "[UYGULA]";
                        valCol = green;
                        break;
                    case 3:
                        label = "Altipatlar & Tabanca Seti";
                        desc = "Tum revolver ve tabancalari tam mermiyle verir.";
                        valText = "[VER]";
                        valCol = gold;
                        break;
                    case 4:
                        label = "Tufek & Keskin Nisanci Seti";
                        desc = "Tekrarli tufekler, Bolt Action, Carcano ve Rolling Block verir.";
                        valText = "[VER]";
                        valCol = gold;
                        break;
                    case 5:
                        label = "Pompali & Yakin Dovus Seti";
                        desc = "Tum pompalilar, yay, pala, balta, dinamit ve molotof verir.";
                        valText = "[VER]";
                        valCol = gold;
                        break;
                    case 6:
                        label = "Elimdeki Silahi Temizle";
                        desc = "Elindeki silahin pas, kir ve isini %0 yaparak kondisyonu %100'e cikarir.";
                        valText = "[TEMIZLE]";
                        valCol = cyan;
                        break;
                    case 7:
                        label = "Elimdeki Silahi Birak";
                        desc = "Su an elinde tutulan silahi yere birakir.";
                        valText = "[BIRAK]";
                        valCol = red;
                        break;
                }
                return;
            }

            if (cat == CAT_VISUAL)
            {
                switch (idx)
                {
                    case 0:
                        label = "Dusman Isaretci (F3)";
                        desc = "Sadece saldiran dusmanlari isaretler (sivil ve hayvanlari atlar).";
                        valText = _markersEnabled ? "[ACIK]" : "[KAPALI]";
                        valCol = _markersEnabled ? green : slate;
                        break;
                    case 1:
                        string[] vModes = new string[] { "Vucut Dolgu", "Ince + Kafa", "3D Isik", "Silindir", "Duz Kutu", "Koseli Kutu" };
                        label = "Isaret Stili";
                        desc = "Dusmanlarin ekranda nasil vurgulanacagini secer (Koseli Kutu dahil).";
                        valText = "< " + vModes[ClampInt(_visualMode, 0, 5)] + " >";
                        valCol = cyan;
                        break;
                    case 2:
                        string[] eCols = new string[] { "Kirmizi", "Sari", "Turkuaz", "Pembe", "Yesil", "Mavi", "Beyaz" };
                        label = "Isaret Rengi";
                        desc = "Dusman isaretci ve 3D isik rengini degistirir.";
                        valText = "< " + eCols[ClampInt(_enemyColorIndex, 0, 6)] + " >";
                        valCol = cyan;
                        break;
                    case 3:
                        string[] alphas = new string[] { "%25", "%50", "%75", "%100" };
                        label = "Dolgu Saydamligi";
                        desc = "3D dusman isaretcisinin gorunurluk yogunlugunu ayarlar.";
                        valText = "< " + alphas[ClampInt(_enemyAlphaIndex, 0, 3)] + " >";
                        valCol = cyan;
                        break;
                    case 4:
                        string[] cStyles = new string[] { "Daire", "Arti (+)", "Daire+Arti", "Nokta+Daire", "T-Stil", "Kapali" };
                        label = "Nisangah (F10)";
                        desc = "Ekran ortasi yuksek kontrastli nisangah stili (F10 ile hizli gecis).";
                        valText = "< " + cStyles[ClampInt(_crosshairStyle, 0, 5)] + " >";
                        valCol = (_crosshairStyle == 5) ? slate : cyan;
                        break;
                    case 5:
                        string[] cSizes = new string[] { "Normal", "Buyuk", "Cok Buyuk", "Dev" };
                        label = "Nisangah Boyutu";
                        desc = "Nisangah buyuklugunu 4 kademede ayarlar.";
                        valText = "< " + cSizes[ClampInt(_crosshairSizeIdx, 0, 3)] + " >";
                        valCol = cyan;
                        break;
                    case 6:
                        label = "Nisangah Kalinligi";
                        desc = "Nisangah cizgi kalinligini ince ayarlar.";
                        valText = string.Format("< {0:0.00}x >", _crosshairThicknessScale);
                        valCol = cyan;
                        break;
                    case 7:
                        string[] cCols = new string[] { "Yesil", "Sari", "Turkuaz", "Beyaz", "Kirmizi" };
                        label = "Nisangah Rengi";
                        desc = "Yuksek kontrastli nisangah rengini degistirir.";
                        valText = "< " + cCols[ClampInt(_crosshairColorIdx, 0, 4)] + " >";
                        valCol = cyan;
                        break;
                    case 8:
                        label = "Nisangah Modu";
                        desc = "Her zaman gorunur veya sadece silah elde/nisan alirken.";
                        valText = _crosshairAlwaysOn ? "< Her Zaman >" : "< Sadece Silah >";
                        valCol = cyan;
                        break;
                }
                return;
            }

            if (cat == CAT_FLIGHT)
            {
                switch (idx)
                {
                    case 0:
                        label = "Serbest Ucus (Noclip) (F7)";
                        desc = "Yaya veya atla duvarlardan gecerek uc (WASD + Space/Ctrl + Shift 3x + Alt yavas).";
                        valText = _flyModeEnabled ? "[ACIK]" : "[KAPALI]";
                        valCol = _flyModeEnabled ? green : slate;
                        break;
                    case 1:
                        label = "Ucus Hizi";
                        desc = "Serbest Ucus hiz carpani (0.5x - 10.0x, Sol/Sag ok ile ayarla).";
                        valText = string.Format(CultureInfo.InvariantCulture, "< {0:0.0}x >", _flySpeedFactor);
                        valCol = cyan;
                        break;
                    case 2:
                        label = "Ucus Saydamligi";
                        desc = "Ucus sirasinda karakter ve atin gorunurlugu (%0 gorunmez - %100 tam).";
                        valText = string.Format("< %{0} >", _flyTransparency);
                        valCol = cyan;
                        break;
                }
                return;
            }

            if (cat == CAT_HORSE_VEH)
            {
                switch (idx)
                {
                    case 0:
                        label = "At Dayanikliligi + Koruma";
                        desc = "Atin yorulmaz, cekirdekleri dusmez ve hasar almaz.";
                        valText = _horseStaminaEnabled ? "[ACIK]" : "[KAPALI]";
                        valCol = _horseStaminaEnabled ? green : slate;
                        break;
                    case 1:
                        label = "Atini Yanina Cagir (F2)";
                        desc = "Mevcut atini hemen yanina getirir (yoksa yeni at cagirir). Kisayol: F2";
                        valText = "[CAGIR]";
                        valCol = green;
                        break;
                    case 2:
                        label = "Ati Temizle & Iyilestir";
                        desc = "Atin camur/kirini temizler, can ve dayanikliligini doldurur.";
                        valText = "[TEMIZLE]";
                        valCol = cyan;
                        break;
                    case 3:
                        label = "At Modeli";
                        desc = "Cagirmak istedigin efsanevi at cinsini sec.";
                        valText = "< " + HorseNames[ClampInt(_selectedHorseIndex, 0, HorseNames.Length - 1)] + " >";
                        valCol = gold;
                        break;
                    case 4:
                        label = "Secili Ati Cagir (Seviye 4)";
                        desc = "Secili ati Seviye 4 bag ve tam dayaniklilikla hemen yanina cagirir.";
                        valText = "+ CAGIR";
                        valCol = green;
                        break;
                    case 5:
                        label = "Vagon / Tekne Sec";
                        desc = "Cagirmak istedigin at arabasi, Gatling vagonu veya tekneyi sec.";
                        valText = "< " + WagonNames[ClampInt(_selectedWagonIndex, 0, WagonNames.Length - 1)] + " >";
                        valCol = gold;
                        break;
                    case 6:
                        label = "Secili Araci Cagir";
                        desc = "Secili vagonu/tekneyi hemen onune guvenli sekilde cagirir.";
                        valText = "+ CAGIR";
                        valCol = green;
                        break;
                }
                return;
            }

            if (cat == CAT_MAP)
            {
                if (idx == 0)
                {
                    label = "Harita Isaretine Isinlan";
                    desc = "Haritada isaretli (Waypoint) noktaya guvenli zemin taramasiyla isinlanir.";
                    valText = "[ISINLAN]";
                    valCol = green;
                }
                else if (idx == 1)
                {
                    label = "Isaret Degisince Oto Isinlan";
                    desc = "Haritada yeni bir nokta isaretledigin anda otomatik olarak oraya isinlanir.";
                    valText = _autoTeleportWaypoint ? "[ACIK]" : "[KAPALI]";
                    valCol = _autoTeleportWaypoint ? green : slate;
                }
                else if (idx == 2)
                {
                    label = "Mevcut Konumu Favori Kaydet";
                    desc = "Su an bulundugun koordinati SadoMOD_RDR2_Favoriler.ini dosyasina ekler.";
                    valText = "+ KAYDET";
                    valCol = gold;
                }
                else if (idx == 3)
                {
                    label = "Kayitli Favoriye Isinlan";
                    if (_favLocations.Count == 0)
                    {
                        desc = "Henuz kayitli favori yok. Ustteki secenekle konum kaydedebilirsin.";
                        valText = "(Bos)";
                        valCol = slate;
                    }
                    else
                    {
                        int fi = ClampInt(_selectedFavIndex, 0, _favLocations.Count - 1);
                        desc = "Sol/Sag okla favori sec, Enter ile isinlan (" + _favLocations.Count + " kayit).";
                        valText = "< " + _favLocations[fi].Name + " >";
                        valCol = cyan;
                    }
                }
                else
                {
                    int pi = idx - 4;
                    if (pi >= 0 && pi < IconicPlaces.Length)
                    {
                        label = IconicPlaces[pi].Name;
                        desc = "Enter veya tiklama ile bu unlu RDR 2 noktasina aninda isinlan.";
                        valText = "[GIT]";
                        valCol = pal.AccentCol;
                    }
                }
                return;
            }

            if (cat == CAT_WEATHER)
            {
                switch (idx)
                {
                    case 0:
                        WeatherDef wd = WeatherPresets[ClampInt(_weatherIndex, 0, WeatherPresets.Length - 1)];
                        label = "Hava Durumu (F9)";
                        desc = wd.Desc;
                        valText = "< " + wd.Label + " >";
                        valCol = cyan;
                        break;
                    case 1:
                        label = "Gunduz Kilidi";
                        desc = "Saati 12:00 ogle ve havayi gunesli tutarak karanligi tamamen acar.";
                        valText = _daylightLockEnabled ? "[ACIK]" : "[KAPALI]";
                        valCol = _daylightLockEnabled ? green : slate;
                        break;
                    case 2:
                        label = "Hava Kilidi";
                        desc = "Secili hava durumunu sabit tutar, oyunun degistirmesini engeller.";
                        valText = _weatherLocked ? "[ACIK]" : "[KAPALI]";
                        valCol = _weatherLocked ? green : slate;
                        break;
                    case 3:
                        label = "Rastgele Hava";
                        desc = "16 RDR 2 hava durumundan rastgele birini aninda uygular.";
                        valText = "[UYGULA]";
                        valCol = gold;
                        break;
                    case 4:
                        string[] cyc = new string[] { "Kapali", "1 Dk", "3 Dk", "5 Dk", "10 Dk" };
                        label = "Hava Dongusu";
                        desc = "Secilen aralikta havayi otomatik degistirir.";
                        valText = "< " + cyc[ClampInt(_weatherCycleIndex, 0, 4)] + " >";
                        valCol = (_weatherCycleIndex > 0) ? green : slate;
                        break;
                    case 5:
                        string[] lvls = new string[] { "Otomatik", "%0 Kuru", "%25", "%50", "%75", "%100" };
                        label = "Yagmur Siddeti";
                        desc = "Yagmur yogunlugunu anlik ayarlar.";
                        valText = "< " + lvls[ClampInt(_rainLevelIndex, 0, 5)] + " >";
                        valCol = cyan;
                        break;
                    case 6:
                        string[] slvls = new string[] { "Otomatik", "%0 Yok", "%25", "%50", "%75", "%100" };
                        label = "Kar Yogunlugu";
                        desc = "Kar seviyesini anlik ayarlar.";
                        valText = "< " + slvls[ClampInt(_snowLevelIndex, 0, 5)] + " >";
                        valCol = cyan;
                        break;
                    case 7:
                        string[] winds = new string[] { "Otomatik", "0 m/s", "4 m/s", "10 m/s", "20 m/s", "35 m/s" };
                        label = "Ruzgar Hizi";
                        desc = "Agac ve ortam ruzgar siddetini ayarlar.";
                        valText = "< " + winds[ClampInt(_windSpeedIndex, 0, 5)] + " >";
                        valCol = cyan;
                        break;
                    case 8:
                        label = "Simsek Caktir";
                        desc = "Gokyuzunde aninda simsek parlamasi olusturur.";
                        valText = "[CAKTIR]";
                        valCol = gold;
                        break;
                    case 9:
                        string[] times = new string[] { "Degistirme", "06:00 Safak", "09:00 Sabah", "12:00 Ogle", "16:30 Ikindi", "19:30 Aksam", "22:30 Gece", "02:00 Yarisi" };
                        label = "Saat";
                        desc = "Oyun ici saat dilimini aninda degistirir.";
                        valText = "< " + times[ClampInt(_timePresetIndex, 0, 7)] + " >";
                        valCol = gold;
                        break;
                    case 10:
                        label = "Saati Dondur";
                        desc = "Oyun saatinin akmasini durdurur veya devam ettirir.";
                        valText = _clockFrozen ? "[ACIK]" : "[KAPALI]";
                        valCol = _clockFrozen ? green : slate;
                        break;
                    case 11:
                        label = "Dogal Havaya Don";
                        desc = "Tum hava, ruzgar ve saat kilitlerini kapatir.";
                        valText = "[SIFIRLA]";
                        valCol = green;
                        break;
                }
                return;
            }

            if (cat == CAT_SETTINGS)
            {
                switch (idx)
                {
                    case 0:
                        string[] styles = new string[] { "Klasik (Eski)", "Modern (Yan Menu)", "Ust Sekmeli (Yatay)", "Sag Kenar (Kompakt)" };
                        label = "Arayuz Tasarimi";
                        desc = "4 gorunum stili arasinda aninda gec: Klasik, Modern, Ust Sekmeli veya Sag Kenar.";
                        valText = "< " + styles[ClampInt(_uiThemeMode, 0, 3)] + " >";
                        valCol = pal.AccentCol;
                        break;
                    case 1:
                        string[] scales = new string[] { "Kompakt", "Orta", "Buyuk", "Cok Buyuk" };
                        label = "Menu Boyutu";
                        desc = "Menu penceresinin ve yazilarin ekran boyutunu ayarlar.";
                        valText = "< " + scales[ClampInt(_uiScaleIndex, 0, 3)] + " >";
                        valCol = cyan;
                        break;
                    case 2:
                        string[] bgs = new string[] {
                            "Gece Laciverti", "Saf Siyah", "Koyu Zumrut", "Gece Moru",
                            "Bordo Komur", "Celik Grisi", "Okyanus Mavisi", "Okyanus Degrade", "Visne Degrade"
                        };
                        label = "Arka Plan Rengi";
                        desc = "Tum arayuz stillerinin arka plan rengini, degrade temasini ve vurgu tonunu degistirir.";
                        valText = "< " + bgs[ClampInt(_uiBgColorIndex, 0, 8)] + " >";
                        valCol = pal.AccentCol;
                        break;
                    case 3:
                        label = "Arka Plan Opakligi";
                        desc = "Menu arka planinin saydamlik/opaklik duzeyi (%30 saydam - %96 koyu).";
                        valText = string.Format("< %{0} >", CurrentBgOpacityPct());
                        valCol = cyan;
                        break;
                    case 4:
                        string[] txts = new string[] { "Beyaz", "Sari", "Turuncu", "Yesil", "Mavi" };
                        label = "Yazi Rengi";
                        desc = "Menudeki tum baslik, sekme, secenek ve aciklama yazilarinin rengi.";
                        valText = "< " + txts[ClampInt(_uiTextColorIndex, 0, 4)] + " >";
                        valCol = pal.TextPrimary;
                        break;
                    case 5:
                        string[] fonts = new string[] { "Segoe UI", "Segoe UI Kalin", "Arial Kalin", "Tahoma" };
                        label = "Yazi Fontu";
                        desc = "Menu yazi tipi: 2 normal (Segoe UI, Tahoma) ve 2 kalin (Segoe UI Kalin, Arial Kalin).";
                        valText = "< " + fonts[ClampInt(_uiFontIndex, 0, 3)] + " >";
                        valCol = pal.AccentCol;
                        break;
                    case 6:
                        string[] csz = new string[] { "Normal", "Orta", "Buyuk", "Cok Buyuk", "Dev" };
                        label = "Fare Imleci Boyutu";
                        desc = "Menu acikken gorunen yuksek kontrastli fare imlecinin boyutu.";
                        valText = "< " + csz[ClampInt(_uiCursorSizeIndex, 0, 4)] + " >";
                        valCol = GetCustomCursorColor();
                        break;
                    case 7:
                        string[] ccl = new string[] { "Beyaz", "Parlak Sari", "Parlak Yesil", "Turkuaz", "Kirmizi", "Neon Pembe", "Turuncu" };
                        label = "Fare Imleci Rengi";
                        desc = "Menu acikken gorunen yuksek kontrastli fare imlecinin rengi.";
                        valText = "< " + ccl[ClampInt(_uiCursorColorIndex, 0, 6)] + " >";
                        valCol = GetCustomCursorColor();
                        break;
                    case 8:
                        label = "Ses Efektleri";
                        desc = "Menudeki gezinme, ac/kapat ve degistirme ses efektlerini acar/kapatir.";
                        valText = _uiSoundsEnabled ? "[ACIK]" : "[KAPALI]";
                        valCol = _uiSoundsEnabled ? green : slate;
                        break;
                    case 9:
                        label = "Tekerlek Sesleri";
                        desc = "Fare tekerlegi ile menude gezerken kaydirma seslerini calar.";
                        valText = _uiWheelSoundsEnabled ? "[ACIK]" : "[KAPALI]";
                        valCol = _uiWheelSoundsEnabled ? green : slate;
                        break;
                    case 10:
                        label = "Menu Acma Tusu";
                        desc = "SadoMOD menusunu acip kapatmak icin kisayol tusu (F5 veya F1).";
                        valText = "< " + CurrentToggleKeyName() + " >";
                        valCol = gold;
                        break;
                    case 11:
                        label = "Ayarlari Varsayilana Sifirla";
                        desc = "Tum gorunum, renk ve boyut ayarlarini fabrika degerlerine dondurur.";
                        valText = "[SIFIRLA]";
                        valCol = red;
                        break;
                }
            }
        }

        private void ActivateCatItem(int cat, int idx, int dir)
        {
            if (cat == CAT_PLAYER)
            {
                switch (idx)
                {
                    case 0:
                        _godAndAmmoEnabled = !_godAndAmmoEnabled;
                        ApplyGodAndAmmoState(_godAndAmmoEnabled, true);
                        SaveSettings();
                        ShowToastAccent(_godAndAmmoEnabled ? "[SadoMOD] Olumsuzluk + Dead Eye: ACIK" : "[SadoMOD] Olumsuzluk: KAPALI");
                        break;
                    case 1:
                        _neverWantedEnabled = !_neverWantedEnabled;
                        ApplyWantedState();
                        SaveSettings();
                        ShowToastAccent(_neverWantedEnabled ? "[SadoMOD] Kanun / Aranma: ENGELLENDI" : "[SadoMOD] Kanun / Aranma: NORMAL");
                        break;
                    case 2:
                        ClearBountyAndWanted();
                        break;
                    case 3:
                        RestorePlayerAndHorse();
                        break;
                    case 4:
                        CleanPlayerPed();
                        break;
                    case 5:
                        _superJumpIndex = (_superJumpIndex + dir + 6) % 6;
                        SaveSettings();
                        break;
                    case 6:
                        _superJumpExplosive = !_superJumpExplosive;
                        SaveSettings();
                        break;
                    case 7:
                        _guardWeaponIndex = (_guardWeaponIndex + dir + 5) % 5;
                        UpdateBodyguardWeapons();
                        SaveSettings();
                        break;
                    case 8:
                        if (dir > 0) SpawnBodyguard();
                        break;
                    case 9:
                        if (dir > 0) DismissBodyguards(false);
                        break;
                    case 10:
                        _moneyAmountIndex = (_moneyAmountIndex + dir + MoneyAmountsDollars.Length) % MoneyAmountsDollars.Length;
                        break;
                    case 11:
                        if (dir > 0) AddPlayerMoney();
                        break;
                }
                return;
            }

            if (cat == CAT_WEAPONS)
            {
                switch (idx)
                {
                    case 0:
                        _infiniteClipEnabled = !_infiniteClipEnabled;
                        Ped p = (Game.Player != null) ? Game.Player.Character : null;
                        if (p != null && p.Exists())
                        {
                            WEAPON._SET_PED_INFINITE_AMMO_CLIP(p.Handle, _infiniteClipEnabled);
                            if (_infiniteClipEnabled) MaintainInfiniteClip(p);
                        }
                        SaveSettings();
                        break;
                    case 1:
                        _explosiveAmmoEnabled = !_explosiveAmmoEnabled;
                        SaveSettings();
                        ShowToastAccent(_explosiveAmmoEnabled ? "[SadoMOD] Patlayici Mermi: ACIK" : "[SadoMOD] Patlayici Mermi: KAPALI");
                        break;
                    case 2:
                        if (dir > 0) GiveWeaponList(AllStoryWeapons, "Tum Hikaye Silahlari");
                        break;
                    case 3:
                        if (dir > 0) GiveWeaponList(AllSidearmWeapons, "Altipatlar & Tabanca Seti");
                        break;
                    case 4:
                        if (dir > 0) GiveWeaponList(new eWeapon[] {
                            eWeapon.RepeaterCarbine, eWeapon.RepeaterLancaster, eWeapon.RepeaterHenry, eWeapon.RepeaterEvans,
                            eWeapon.RifleVarmint, eWeapon.RifleSpringfield, eWeapon.RifleBoltAction,
                            eWeapon.SniperRifleRollingblock, eWeapon.SniperRifleCarcano
                        }, "Tufek & Keskin Nisanci Seti");
                        break;
                    case 5:
                        if (dir > 0) GiveWeaponList(new eWeapon[] {
                            eWeapon.ShotgunSawedoff, eWeapon.ShotgunDoubleBarrel, eWeapon.ShotgunPump,
                            eWeapon.ShotgunSemiauto, eWeapon.ShotgunRepeating, eWeapon.Bow,
                            eWeapon.MeleeKnife, eWeapon.MeleeMachete, eWeapon.MeleeHatchet,
                            eWeapon.ThrownDynamite, eWeapon.ThrownMolotov
                        }, "Pompali & Yakin Dovus Seti");
                        break;
                    case 6:
                        if (dir > 0) CleanCurrentWeapon();
                        break;
                    case 7:
                        if (dir > 0) DropCurrentWeapon();
                        break;
                }
                return;
            }

            if (cat == CAT_VISUAL)
            {
                switch (idx)
                {
                    case 0: _markersEnabled = !_markersEnabled; break;
                    case 1: _visualMode = (_visualMode + dir + 6) % 6; break;
                    case 2: _enemyColorIndex = (_enemyColorIndex + dir + 7) % 7; break;
                    case 3: _enemyAlphaIndex = (_enemyAlphaIndex + dir + 4) % 4; break;
                    case 4: _crosshairStyle = (_crosshairStyle + dir + 6) % 6; break;
                    case 5: _crosshairSizeIdx = (_crosshairSizeIdx + dir + 4) % 4; break;
                    case 6: _crosshairThicknessScale = ClampFloat((float)Math.Round(_crosshairThicknessScale + dir * 0.25f, 2), 0.5f, 2.5f); break;
                    case 7: _crosshairColorIdx = (_crosshairColorIdx + dir + 5) % 5; break;
                    case 8: _crosshairAlwaysOn = !_crosshairAlwaysOn; break;
                }
                SaveSettings();
                return;
            }

            if (cat == CAT_FLIGHT)
            {
                switch (idx)
                {
                    case 0: ToggleFlyMode(); break;
                    case 1:
                        float step = (_flySpeedFactor >= 3.0f) ? 0.5f : 0.25f;
                        _flySpeedFactor = ClampFloat((float)Math.Round(_flySpeedFactor + dir * step, 2), 0.5f, 10.0f);
                        SaveSettings();
                        break;
                    case 2:
                        _flyTransparency = ClampInt(_flyTransparency + dir * 10, 0, 100);
                        ApplyFlyTransparency();
                        SaveSettings();
                        break;
                }
                return;
            }

            if (cat == CAT_HORSE_VEH)
            {
                switch (idx)
                {
                    case 0:
                        _horseStaminaEnabled = !_horseStaminaEnabled;
                        ApplyHorseStaminaState(true);
                        SaveSettings();
                        break;
                    case 1:
                        if (dir > 0) TeleportOrSpawnHorse(false);
                        break;
                    case 2:
                        if (dir > 0) CleanAndHealHorse();
                        break;
                    case 3:
                        _selectedHorseIndex = (_selectedHorseIndex + dir + HorseHashes.Length) % HorseHashes.Length;
                        break;
                    case 4:
                        if (dir > 0) SpawnSelectedHorse();
                        break;
                    case 5:
                        _selectedWagonIndex = (_selectedWagonIndex + dir + WagonHashes.Length) % WagonHashes.Length;
                        break;
                    case 6:
                        if (dir > 0) SpawnSelectedWagon();
                        break;
                }
                return;
            }

            if (cat == CAT_MAP)
            {
                if (idx == 0 && dir > 0)
                {
                    TeleportToWaypoint();
                }
                else if (idx == 1)
                {
                    _autoTeleportWaypoint = !_autoTeleportWaypoint;
                    SaveSettings();
                    ShowToastAccent(_autoTeleportWaypoint ? "[SadoMOD] Oto Waypoint Isinlanma: ACIK" : "[SadoMOD] Oto Waypoint Isinlanma: KAPALI");
                }
                else if (idx == 2 && dir > 0)
                {
                    SaveCurrentFavoriteLocation();
                }
                else if (idx == 3 && _favLocations.Count > 0)
                {
                    if (dir < 0 || (_favLocations.Count > 1 && IsVkPressed((int)Keys.Right)))
                    {
                        _selectedFavIndex = (_selectedFavIndex + dir + _favLocations.Count) % _favLocations.Count;
                    }
                    else
                    {
                        SavedFavLoc fav = _favLocations[ClampInt(_selectedFavIndex, 0, _favLocations.Count - 1)];
                        TeleportToCoords(fav.X, fav.Y, fav.Z, fav.Name);
                    }
                }
                else if (idx >= 4 && dir > 0)
                {
                    int pi = idx - 4;
                    if (pi >= 0 && pi < IconicPlaces.Length)
                    {
                        PlacePreset pp = IconicPlaces[pi];
                        TeleportToCoords(pp.X, pp.Y, pp.Z, pp.Name);
                    }
                }
                return;
            }

            if (cat == CAT_WEATHER)
            {
                switch (idx)
                {
                    case 0:
                        _weatherIndex = (_weatherIndex + dir + WeatherPresets.Length) % WeatherPresets.Length;
                        ApplyWeatherPreset(_weatherIndex);
                        ShowToastAccent("[SadoMOD] Hava: " + WeatherPresets[_weatherIndex].Label);
                        break;
                    case 1:
                        _daylightLockEnabled = !_daylightLockEnabled;
                        if (_daylightLockEnabled)
                        {
                            CLOCK.SET_CLOCK_TIME(12, 0, 0);
                            MISC.SET_WEATHER_TYPE(MISC.GET_HASH_KEY("SUNNY"), true, true, false, 0.0f, false);
                        }
                        SaveSettings();
                        ShowToastAccent(_daylightLockEnabled ? "[SadoMOD] Gunduz Kilidi: ACIK (12:00 Gunesli)" : "[SadoMOD] Gunduz Kilidi: KAPALI");
                        break;
                    case 2:
                        _weatherLocked = !_weatherLocked;
                        try { MISC._SET_WEATHER_TYPE_FROZEN(_weatherLocked); } catch { }
                        ShowToastAccent(_weatherLocked ? "[SadoMOD] Hava Kilidi: ACIK" : "[SadoMOD] Hava Kilidi: KAPALI");
                        break;
                    case 3:
                        if (dir > 0)
                        {
                            _weatherIndex = _rng.Next(WeatherPresets.Length);
                            ApplyWeatherPreset(_weatherIndex);
                            ShowToastAccent("[SadoMOD] Rastgele Hava: " + WeatherPresets[_weatherIndex].Label);
                        }
                        break;
                    case 4:
                        _weatherCycleIndex = (_weatherCycleIndex + dir + 5) % 5;
                        _lastWeatherCycleTick = Environment.TickCount;
                        break;
                    case 5:
                        _rainLevelIndex = (_rainLevelIndex + dir + 6) % 6;
                        ApplyWeatherModifiers();
                        break;
                    case 6:
                        _snowLevelIndex = (_snowLevelIndex + dir + 6) % 6;
                        ApplyWeatherModifiers();
                        break;
                    case 7:
                        _windSpeedIndex = (_windSpeedIndex + dir + 6) % 6;
                        ApplyWeatherModifiers();
                        break;
                    case 8:
                        if (dir > 0)
                        {
                            try { MISC.FORCE_LIGHTNING_FLASH(); } catch { }
                            ShowToastAccent("[SadoMOD] Simsek caktirildi!");
                        }
                        break;
                    case 9:
                        _timePresetIndex = (_timePresetIndex + dir + 8) % 8;
                        ApplyTimePreset(_timePresetIndex);
                        break;
                    case 10:
                        _clockFrozen = !_clockFrozen;
                        try { CLOCK.PAUSE_CLOCK(_clockFrozen, 0UL); } catch { }
                        ShowToastAccent(_clockFrozen ? "[SadoMOD] Saat Donduruldu" : "[SadoMOD] Saat Akiyor");
                        break;
                    case 11:
                        if (dir > 0) ResetWeatherToNatural();
                        break;
                }
                return;
            }

            if (cat == CAT_SETTINGS)
            {
                switch (idx)
                {
                    case 0:
                        _uiThemeMode = (_uiThemeMode + dir + 4) % 4;
                        _sidebarFocus = false;
                        string[] sNames = new string[] {
                            "[SadoMOD] ARAYUZ: KLASIK (ESKI)",
                            "[SadoMOD] ARAYUZ: MODERN (SOL YAN MENU)",
                            "[SadoMOD] ARAYUZ: UST SEKMELI (YATAY)",
                            "[SadoMOD] ARAYUZ: SAG KENAR (KOMPAKT)"
                        };
                        ShowToastAccent(sNames[_uiThemeMode]);
                        break;
                    case 1: _uiScaleIndex = (_uiScaleIndex + dir + 4) % 4; break;
                    case 2: _uiBgColorIndex = (_uiBgColorIndex + dir + BgThemes.Length) % BgThemes.Length; break;
                    case 3: _uiBgOpacityIndex = ClampInt(_uiBgOpacityIndex + dir, 0, OpacityPcts.Length - 1); break;
                    case 4: _uiTextColorIndex = (_uiTextColorIndex + dir + 5) % 5; break;
                    case 5: _uiFontIndex = (_uiFontIndex + dir + 4) % 4; break;
                    case 6: _uiCursorSizeIndex = (_uiCursorSizeIndex + dir + 5) % 5; break;
                    case 7: _uiCursorColorIndex = (_uiCursorColorIndex + dir + CursorColors.Length) % CursorColors.Length; break;
                    case 8: _uiSoundsEnabled = !_uiSoundsEnabled; break;
                    case 9: _uiWheelSoundsEnabled = !_uiWheelSoundsEnabled; break;
                    case 10:
                        _menuToggleKeyIndex = (_menuToggleKeyIndex + 1) % 2;
                        ShowToast("[SadoMOD] Menu Acma Tusu: " + CurrentToggleKeyName(), new Rgba(251, 191, 36, 255));
                        break;
                    case 11:
                        if (dir > 0)
                        {
                            _uiThemeMode = 1; _uiScaleIndex = 1; _uiBgColorIndex = 0; _uiBgOpacityIndex = 7;
                            _uiTextColorIndex = 0; _uiFontIndex = 0; _uiCursorSizeIndex = 2; _uiCursorColorIndex = 1;
                            _uiSoundsEnabled = true; _uiWheelSoundsEnabled = true; _menuToggleKeyIndex = 0;
                            ShowToastAccent("[SadoMOD] Arayuz ayarlari varsayilana sifirlandi!");
                        }
                        break;
                }
                SaveSettings();
            }
        }

        #endregion

        #region Feature Implementations (RDR2 Native Safe)

        private void ApplyWantedState()
        {
            if (Game.Player == null) return;
            int ph = Game.Player.Handle;
            if (_neverWantedEnabled)
            {
                try { PLAYER.CLEAR_PLAYER_WANTED_LEVEL(ph); } catch { }
                try { PLAYER.SET_MAX_WANTED_LEVEL(0); } catch { }
                try { LAW.CLEAR_WANTED_SCORE(ph); } catch { }
                try { LAW.SET_WANTED_SCORE(ph, 0); } catch { }
            }
            else
            {
                try { PLAYER.SET_MAX_WANTED_LEVEL(5); } catch { }
            }
        }

        private void ClearBountyAndWanted()
        {
            if (Game.Player == null) return;
            int ph = Game.Player.Handle;
            try { LAW.CLEAR_BOUNTY(ph); } catch { }
            try { LAW.SET_BOUNTY(ph, 0); } catch { }
            try { LAW.CLEAR_WANTED_SCORE(ph); } catch { }
            try { LAW.CLEAR_PLAYER_PAST_CRIMES(ph); } catch { }
            try { LAW._SET_BOUNTY_HUNTER_PURSUIT_CLEARED(); } catch { }
            try { PLAYER.CLEAR_PLAYER_WANTED_LEVEL(ph); } catch { }
            ShowToast("[SadoMOD] Tum Bounty ve Aranma Temizlendi!", new Rgba(46, 232, 138, 255));
        }

        private void CleanPlayerPed()
        {
            Ped p = (Game.Player != null) ? Game.Player.Character : null;
            if (p == null || !p.Exists()) return;
            try { PED.CLEAR_PED_BLOOD_DAMAGE(p.Handle); } catch { }
            try { PED.CLEAR_PED_ENV_DIRT(p.Handle); } catch { }
            try { PED.CLEAR_PED_WETNESS(p.Handle); } catch { }
            ShowToastAccent("[SadoMOD] Karakter temizlendi!");
        }

        private void AddPlayerMoney()
        {
            int dollars = MoneyAmountsDollars[ClampInt(_moneyAmountIndex, 0, MoneyAmountsDollars.Length - 1)];
            int cents = dollars * 100;
            try
            {
                MONEY._MONEY_INCREMENT_CASH_BALANCE(cents, 0x2CD419DCu);
                int nowCents = MONEY._MONEY_GET_CASH_BALANCE();
                ShowToast(string.Format("[SadoMOD] +${0:N0} Eklendi! (Toplam: ${1:N2})", dollars, nowCents / 100.0), new Rgba(46, 232, 138, 255));
            }
            catch
            {
                ShowToast("[SadoMOD] Para eklenemedi!", new Rgba(255, 90, 90, 255));
            }
        }

        // ---- Super Jump & Explosive Landing (GTA 6 Feature Port) ----
        private void UpdateSuperJump(Ped player)
        {
            if (_superJumpIndex <= 0 || player == null || !player.Exists() || !player.IsAlive || player.IsOnMount)
            {
                _superJumpAirborne = false;
                return;
            }

            bool inAir = ENTITY.IS_ENTITY_IN_AIR(player.Handle, 0UL);
            bool jumpHeld = IsVkPressed((int)Keys.Space) || Game.IsControlPressed(eInputType.Jump);
            int now = Environment.TickCount;

            if (jumpHeld && !_wasJumping && !inAir && (now - _lastJumpBoostTick) > 350)
            {
                float targetH = SuperJumpHeights[ClampInt(_superJumpIndex, 0, SuperJumpHeights.Length - 1)];
                // v = sqrt(2 * g * h) with RDR2 gravity ~9.8 m/s^2
                float vz = (float)Math.Sqrt(2.0 * 9.8 * targetH);
                Vector3 vel = ENTITY.GET_ENTITY_VELOCITY(player.Handle, 0);
                Vector3 fwd = ENTITY.GET_ENTITY_FORWARD_VECTOR(player.Handle);
                float horizBoost = Math.Min(12.0f, targetH * 0.65f);
                ENTITY.SET_ENTITY_VELOCITY(player.Handle, vel.X + fwd.X * horizBoost, vel.Y + fwd.Y * horizBoost, vz);
                _superJumpAirborne = true;
                _superJumpPeakZ = player.Position.Z;
                _lastJumpBoostTick = now;
            }
            _wasJumping = jumpHeld;

            if (_superJumpAirborne)
            {
                PED.SET_PED_CAN_RAGDOLL(player.Handle, false);
                if (player.Position.Z > _superJumpPeakZ) _superJumpPeakZ = player.Position.Z;

                if (!inAir && (now - _lastJumpBoostTick) > 250)
                {
                    _superJumpAirborne = false;
                    if (_superJumpExplosive && (_superJumpPeakZ - player.Position.Z) >= 2.2f)
                    {
                        Vector3 pPos = player.Position;
                        try
                        {
                            FIRE.ADD_OWNED_EXPLOSION(player.Handle, pPos.X, pPos.Y, pPos.Z - 0.5f, 25, 1.0f, true, false, 0.4f);
                        }
                        catch { }
                    }
                    if (!_godAndAmmoEnabled)
                    {
                        PED.SET_PED_CAN_RAGDOLL(player.Handle, true);
                    }
                }
            }
        }

        // ---- Bodyguards (GTA 6 Feature Port: max 3 loyal armed guards) ----
        private int CountAliveBodyguards()
        {
            int count = 0;
            for (int i = _bodyguards.Count - 1; i >= 0; i--)
            {
                Ped g = _bodyguards[i];
                if (g == null || !g.Exists() || !g.IsAlive)
                {
                    _bodyguards.RemoveAt(i);
                }
                else
                {
                    count++;
                }
            }
            return count;
        }

        private void SpawnBodyguard()
        {
            Ped player = (Game.Player != null) ? Game.Player.Character : null;
            if (player == null || !player.Exists() || !player.IsAlive) return;

            int alive = CountAliveBodyguards();
            if (alive >= 3)
            {
                ShowToast("[SadoMOD] En fazla 3 silahli koruma cagirabilirsin!", new Rgba(251, 191, 36, 255));
                return;
            }

            PedHash[] guardModels = new PedHash[] { PedHash.g_m_m_bountyhunters_01, PedHash.cs_famousgunslinger_01, PedHash.cs_famousgunslinger_04 };
            PedHash model = guardModels[alive % guardModels.Length];
            Vector3 spawnPos = ENTITY.GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(player.Handle, (alive - 1) * 1.8f, -2.5f, 0.2f);
            float gz = World.GetGroundZ(new Vector3(spawnPos.X, spawnPos.Y, spawnPos.Z + 5.0f));
            if (gz > -500.0f && Math.Abs(gz - spawnPos.Z) < 20.0f) spawnPos.Z = gz + 0.1f;

            Ped guard = World.CreatePed(model, spawnPos, player.Heading);
            if (guard == null || !guard.Exists())
            {
                ShowToast("[SadoMOD] Koruma cagirilamadi!", new Rgba(255, 90, 90, 255));
                return;
            }

            try
            {
                PED._SET_RANDOM_OUTFIT_VARIATION(guard.Handle, true);
                int grp = PLAYER.GET_PLAYER_GROUP(Game.Player.Handle);
                uint playerRel = PED.GET_PED_RELATIONSHIP_GROUP_HASH(player.Handle);
                PED.SET_PED_RELATIONSHIP_GROUP_HASH(guard.Handle, playerRel);
                PED.SET_PED_AS_GROUP_LEADER(player.Handle, grp, true);
                PED.SET_PED_AS_GROUP_MEMBER(guard.Handle, grp);
                PED.SET_PED_CAN_TELEPORT_TO_GROUP_LEADER(guard.Handle, grp, true);
                PED.SET_PED_COMBAT_ABILITY(guard.Handle, 2);
                ENTITY.SET_ENTITY_INVINCIBLE(guard.Handle, true);
                uint wHash = (uint)GuardWeaponHashes[ClampInt(_guardWeaponIndex, 0, GuardWeaponHashes.Length - 1)];
                WEAPON.GIVE_DELAYED_WEAPON_TO_PED(guard.Handle, wHash, 999, true, 0x2CD419DCu);
                WEAPON.SET_CURRENT_PED_WEAPON(guard.Handle, wHash, true, 0, false, false);
                WEAPON._SET_PED_INFINITE_AMMO_CLIP(guard.Handle, true);
            }
            catch { }

            _bodyguards.Add(guard);
            ShowToast(string.Format("[SadoMOD] Silahli Koruma Cagirildi ({0}/3 - {1})", _bodyguards.Count, GuardWeaponNames[_guardWeaponIndex]),
                new Rgba(46, 232, 138, 255));
        }

        private void UpdateBodyguardWeapons()
        {
            uint wHash = (uint)GuardWeaponHashes[ClampInt(_guardWeaponIndex, 0, GuardWeaponHashes.Length - 1)];
            for (int i = 0; i < _bodyguards.Count; i++)
            {
                Ped g = _bodyguards[i];
                if (g == null || !g.Exists() || !g.IsAlive) continue;
                try
                {
                    WEAPON.GIVE_DELAYED_WEAPON_TO_PED(g.Handle, wHash, 999, true, 0x2CD419DCu);
                    WEAPON.SET_CURRENT_PED_WEAPON(g.Handle, wHash, true, 0, false, false);
                }
                catch { }
            }
        }

        private void DismissBodyguards(bool silent)
        {
            int removed = 0;
            for (int i = _bodyguards.Count - 1; i >= 0; i--)
            {
                Ped g = _bodyguards[i];
                if (g != null && g.Exists())
                {
                    try { g.Delete(); removed++; } catch { }
                }
            }
            _bodyguards.Clear();
            if (!silent)
            {
                ShowToast(removed > 0 ? "[SadoMOD] Tum korumalar gonderildi!" : "[SadoMOD] Aktif koruma yok.",
                    new Rgba(251, 191, 36, 255));
            }
        }

        // ---- Weapons ----
        private void GiveWeaponList(eWeapon[] list, string setName)
        {
            Ped player = (Game.Player != null) ? Game.Player.Character : null;
            if (player == null || !player.Exists() || !player.IsAlive || player.Weapons == null) return;

            for (int i = 0; i < list.Length; i++)
            {
                uint wHash = (uint)list[i];
                try
                {
                    if (!player.Weapons.HasWeapon(wHash))
                        player.Weapons.Give(wHash, 999);
                    else
                        WEAPON.SET_PED_AMMO(player.Handle, wHash, 999);
                }
                catch { }
            }
            if (_infiniteClipEnabled) MaintainInfiniteClip(player);
            ShowToast("[SadoMOD] " + setName + " Verildi!", new Rgba(46, 232, 138, 255));
        }

        private void CleanCurrentWeapon()
        {
            Ped player = (Game.Player != null) ? Game.Player.Character : null;
            if (player == null || !player.Exists()) return;
            try
            {
                int wObj = WEAPON.GET_CURRENT_PED_WEAPON_ENTITY_INDEX(player.Handle, 0);
                if (wObj != 0 && ENTITY.DOES_ENTITY_EXIST(wObj))
                {
                    WEAPON._SET_WEAPON_DEGRADATION(wObj, 0.0f);
                    WEAPON._SET_WEAPON_DIRT(wObj, 0.0f, true);
                    WEAPON._SET_WEAPON_SOOT(wObj, 0.0f, true);
                    ShowToastAccent("[SadoMOD] Elindeki silah tertemiz yapildi (%100)!");
                }
                else
                {
                    ShowToast("[SadoMOD] Elinde temizlenecek silah yok!", new Rgba(251, 191, 36, 255));
                }
            }
            catch { }
        }

        private void DropCurrentWeapon()
        {
            Ped player = (Game.Player != null) ? Game.Player.Character : null;
            if (player == null || !player.Exists()) return;
            try
            {
                WEAPON.MAKE_PED_DROP_WEAPON(player.Handle, true, 0, false, false);
                ShowToast("[SadoMOD] Elindeki silah birakildi.", new Rgba(251, 191, 36, 255));
            }
            catch { }
        }

        private bool TryGetLastWeaponImpactScrVec(int pedHandle, out Vector3 impactPos)
        {
            impactPos = Vector3.Zero;
            if (_impactScrVecPtr == IntPtr.Zero) _impactScrVecPtr = Marshal.AllocHGlobal(64);
            // RDR2 GET_PED_LAST_WEAPON_IMPACT_COORD (0x6C4D0409BA1A2BC2) writes a 24-byte scrVector3
            // with X@0, Y@8, Z@16. ScriptHookRDRNetAPI's Ped.GetLastWeaponImpactCoords() passes a
            // packed 16-byte Vector3* (X@0, Y@4, Z@8), corrupting Y/Z!
            Marshal.WriteInt64(_impactScrVecPtr, 0, 0L);
            Marshal.WriteInt64(_impactScrVecPtr, 8, 0L);
            Marshal.WriteInt64(_impactScrVecPtr, 16, 0L);

            bool hit = Function.Call<bool>(0x6C4D0409BA1A2BC2UL,
                new InputArgument(pedHandle),
                new InputArgument((ulong)_impactScrVecPtr.ToInt64()));
            if (!hit) return false;

            float x = IntBitsToFloat(Marshal.ReadInt32(_impactScrVecPtr, 0));
            float y = IntBitsToFloat(Marshal.ReadInt32(_impactScrVecPtr, 8));
            float z = IntBitsToFloat(Marshal.ReadInt32(_impactScrVecPtr, 16));
            if (float.IsNaN(x) || float.IsNaN(y) || float.IsNaN(z) ||
                float.IsInfinity(x) || float.IsInfinity(y) || float.IsInfinity(z))
                return false;
            if (Math.Abs(x) + Math.Abs(y) + Math.Abs(z) < 0.01f)
                return false;

            impactPos = new Vector3(x, y, z);
            return true;
        }

        private bool TryCrosshairRaycastScrVec(int ignoreEntity, float maxDist, out Vector3 hitPos)
        {
            hitPos = Vector3.Zero;
            if (_impactScrVecPtr == IntPtr.Zero) _impactScrVecPtr = Marshal.AllocHGlobal(64);

            Vector3 camPos = CAM.GET_GAMEPLAY_CAM_COORD();
            Vector3 camRot = CAM.GET_GAMEPLAY_CAM_ROT(2);
            double degToRad = Math.PI / 180.0;
            double pitch = camRot.X * degToRad;
            double yaw = camRot.Z * degToRad;
            float dx = (float)(-Math.Sin(yaw) * Math.Cos(pitch));
            float dy = (float)(Math.Cos(yaw) * Math.Cos(pitch));
            float dz = (float)(Math.Sin(pitch));

            float endX = camPos.X + dx * maxDist;
            float endY = camPos.Y + dy * maxDist;
            float endZ = camPos.Z + dz * maxDist;

            int handle = SHAPETEST.START_EXPENSIVE_SYNCHRONOUS_SHAPE_TEST_LOS_PROBE(
                camPos.X, camPos.Y, camPos.Z, endX, endY, endZ, -1, ignoreEntity, 7);
            if (handle == 0) return false;

            for (int off = 0; off < 64; off += 8)
                Marshal.WriteInt64(_impactScrVecPtr, off, 0L);

            long baseAddr = _impactScrVecPtr.ToInt64();
            int status = Function.Call<int>(0xEDE8AC7C5108FB1DUL,
                new InputArgument(handle),
                new InputArgument((ulong)(baseAddr + 48)),  // BOOL* hit
                new InputArgument((ulong)(baseAddr + 0)),   // scrVector3* endCoords
                new InputArgument((ulong)(baseAddr + 24)),  // scrVector3* surfaceNormal
                new InputArgument((ulong)(baseAddr + 56))); // Entity* entityHit

            if (status != 2) return false;
            if (Marshal.ReadInt32(_impactScrVecPtr, 48) == 0) return false;

            float x = IntBitsToFloat(Marshal.ReadInt32(_impactScrVecPtr, 0));
            float y = IntBitsToFloat(Marshal.ReadInt32(_impactScrVecPtr, 8));
            float z = IntBitsToFloat(Marshal.ReadInt32(_impactScrVecPtr, 16));
            if (float.IsNaN(x) || float.IsNaN(y) || float.IsNaN(z) ||
                float.IsInfinity(x) || float.IsInfinity(y) || float.IsInfinity(z))
                return false;
            if (Math.Abs(x) + Math.Abs(y) + Math.Abs(z) < 0.01f)
                return false;

            hitPos = new Vector3(x, y, z);
            return true;
        }

        private void UpdateExplosiveAmmo(Ped player)
        {
            if (!_explosiveAmmoEnabled || player == null || !player.Exists() || !player.IsAlive) return;
            try
            {
                int now = Environment.TickCount;
                bool isShooting = PED.IS_PED_SHOOTING(player.Handle);
                if (isShooting && _pendingShotTick == 0)
                    _pendingShotTick = now;

                Vector3 pos;
                if (TryGetLastWeaponImpactScrVec(player.Handle, out pos))
                {
                    bool moved = (pos.DistanceTo(_lastExplosiveImpact) > 0.05f);
                    if ((moved || isShooting) && (now - _lastExplosiveTick) >= 45)
                    {
                        _lastExplosiveImpact = pos;
                        _lastExplosiveTick = now;
                        _pendingShotTick = 0;
                        FIRE.ADD_OWNED_EXPLOSION(player.Handle, pos.X, pos.Y, pos.Z, (int)eExplosionTag.Dynamite, 1.0f, true, false, 0.35f);
                        return;
                    }
                }

                // Fallback: if a shot didn't populate GET_PED_LAST_WEAPON_IMPACT_COORD within 30ms, raycast with safe 24-byte scrVector3
                if (_pendingShotTick != 0 && (now - _pendingShotTick) >= 30)
                {
                    _pendingShotTick = 0;
                    if ((now - _lastExplosiveTick) >= 60)
                    {
                        Vector3 hp;
                        if (TryCrosshairRaycastScrVec(player.Handle, 250.0f, out hp))
                        {
                            _lastExplosiveImpact = hp;
                            _lastExplosiveTick = now;
                            FIRE.ADD_OWNED_EXPLOSION(player.Handle, hp.X, hp.Y, hp.Z, (int)eExplosionTag.Dynamite, 1.0f, true, false, 0.35f);
                        }
                    }
                }
            }
            catch { }
        }

        // ---- Horse & Wagons ----
        private void CleanAndHealHorse()
        {
            Player playerObj = Game.Player;
            Ped player = (playerObj != null) ? playerObj.Character : null;
            Ped horse = GetPlayerHorse(playerObj, player);
            if (horse == null || !horse.Exists())
            {
                ShowToast("[SadoMOD] Aktif at bulunamadi!", new Rgba(251, 191, 36, 255));
                return;
            }
            try
            {
                PED.CLEAR_PED_ENV_DIRT(horse.Handle);
                PED.CLEAR_PED_BLOOD_DAMAGE(horse.Handle);
                PED.CLEAR_PED_WETNESS(horse.Handle);
                horse.Health = horse.MaxHealth;
                ATTRIBUTE._SET_ATTRIBUTE_CORE_VALUE(horse.Handle, 0, 100);
                ATTRIBUTE._SET_ATTRIBUTE_CORE_VALUE(horse.Handle, 1, 100);
                PED._RESTORE_PED_STAMINA(horse.Handle, 100.0f);
                ShowToastAccent("[SadoMOD] At temizlendi ve tum cekirdekleri doldu!");
            }
            catch { }
        }

        private void SpawnSelectedHorse()
        {
            Player playerObj = Game.Player;
            Ped player = (playerObj != null) ? playerObj.Character : null;
            if (player == null || !player.Exists()) return;

            int idx = ClampInt(_selectedHorseIndex, 0, HorseHashes.Length - 1);
            Vector3 targetPos = ENTITY.GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(player.Handle, 0.0f, 3.2f, 0.5f);
            float gz = World.GetGroundZ(new Vector3(targetPos.X, targetPos.Y, targetPos.Z + 5.0f));
            if (gz > -500.0f && Math.Abs(gz - targetPos.Z) < 25.0f) targetPos.Z = gz + 0.1f;

            Ped spawned = World.CreatePed(HorseHashes[idx], targetPos, (player.Heading + 90.0f) % 360.0f);
            if (spawned != null && spawned.Exists())
            {
                try
                {
                    PED._SET_RANDOM_OUTFIT_VARIATION(spawned.Handle, true);
                    PLAYER._SET_PLAYER_OWNS_MOUNT(playerObj.Handle, spawned.Handle);
                    PLAYER._SET_PED_ACTIVE_PLAYER_HORSE(playerObj.Handle, spawned.Handle);
                    PLAYER._SET_PED_AS_SADDLE_HORSE_FOR_PLAYER(playerObj.Handle, spawned.Handle);
                    PED._SET_MOUNT_BONDING_LEVEL(spawned.Handle, 4);
                    ApplyHorseStaminaState(true);
                }
                catch { }
                ShowToast("[SadoMOD] " + HorseNames[idx] + " Cagirildi (Seviye 4)!", new Rgba(46, 232, 138, 255));
            }
        }

        private void SpawnSelectedWagon()
        {
            Ped player = (Game.Player != null) ? Game.Player.Character : null;
            if (player == null || !player.Exists()) return;

            int idx = ClampInt(_selectedWagonIndex, 0, WagonHashes.Length - 1);
            Vector3 targetPos = ENTITY.GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(player.Handle, 0.0f, 6.5f, 0.8f);
            float gz = World.GetGroundZ(new Vector3(targetPos.X, targetPos.Y, targetPos.Z + 8.0f));
            if (gz > -500.0f && Math.Abs(gz - targetPos.Z) < 30.0f) targetPos.Z = gz + 0.25f;

            Vehicle veh = World.CreateVehicle(WagonHashes[idx], targetPos, player.Heading);
            if (veh != null && veh.Exists())
            {
                ShowToast("[SadoMOD] " + WagonNames[idx] + " Cagirildi!", new Rgba(46, 232, 138, 255));
            }
            else
            {
                ShowToast("[SadoMOD] Arac cagirilamadi (alan dar olabilir).", new Rgba(255, 90, 90, 255));
            }
        }

        // ---- Map & Teleport (Guvenli Zemin Yuklemeli + Oto Waypoint) ----
        private void StartSafeTeleport(float x, float y, float fallbackZ, string label)
        {
            Ped player = (Game.Player != null) ? Game.Player.Character : null;
            if (player == null || !player.Exists()) return;

            Entity target = (player.IsOnMount && player.CurrentMount != null && player.CurrentMount.Exists())
                ? (Entity)player.CurrentMount
                : (Entity)player;

            _tpInProgress = true;
            _tpTargetX = x;
            _tpTargetY = y;
            _tpFallbackZ = fallbackZ;
            _tpLabel = label;
            _tpStartTick = Environment.TickCount;
            _tpEntityHandle = target.Handle;
            _tpProbeStep = 0;

            try
            {
                ENTITY.FREEZE_ENTITY_POSITION(target.Handle, true);
                ENTITY.SET_ENTITY_VELOCITY(target.Handle, 0.0f, 0.0f, 0.0f);
                STREAMING.REQUEST_COLLISION_AT_COORD(x, y, fallbackZ);
                STREAMING.REQUEST_ADDITIONAL_COLLISION_AT_COORD(x, y, fallbackZ);
                ENTITY.SET_ENTITY_COORDS_NO_OFFSET(target.Handle, x, y, fallbackZ + 40.0f, true, true, true);
            }
            catch { }
            ShowToast("[SadoMOD] Zemin yukleniyor: " + label + "...", new Rgba(251, 191, 36, 255), 1800);
        }

        private void UpdateSafeTeleport()
        {
            if (!_tpInProgress) return;
            if (_tpEntityHandle == 0 || !ENTITY.DOES_ENTITY_EXIST(_tpEntityHandle))
            {
                _tpInProgress = false;
                return;
            }

            float[] probeHeights = new float[] { 420.0f, 320.0f, 220.0f, 150.0f, 95.0f, 55.0f, 20.0f, -5.0f };
            float curProbeZ = probeHeights[_tpProbeStep % probeHeights.Length];
            _tpProbeStep++;

            try
            {
                ENTITY.FREEZE_ENTITY_POSITION(_tpEntityHandle, true);
                STREAMING.REQUEST_COLLISION_AT_COORD(_tpTargetX, _tpTargetY, curProbeZ);
                STREAMING.REQUEST_ADDITIONAL_COLLISION_AT_COORD(_tpTargetX, _tpTargetY, curProbeZ);

                float foundZ = -9999.0f;
                for (int i = 0; i < probeHeights.Length; i++)
                {
                    float gz = World.GetGroundZ(new Vector3(_tpTargetX, _tpTargetY, probeHeights[i]));
                    if (gz > -400.0f && Math.Abs(gz) > 0.05f)
                    {
                        foundZ = gz;
                        break;
                    }
                }

                int elapsed = Environment.TickCount - _tpStartTick;
                if (foundZ > -400.0f)
                {
                    ENTITY.SET_ENTITY_COORDS_NO_OFFSET(_tpEntityHandle, _tpTargetX, _tpTargetY, foundZ + 0.9f, true, true, true);
                    ENTITY.SET_ENTITY_VELOCITY(_tpEntityHandle, 0.0f, 0.0f, 0.0f);
                    if (!_flyModeEnabled) ENTITY.FREEZE_ENTITY_POSITION(_tpEntityHandle, false);
                    _tpInProgress = false;
                    ShowToast("[SadoMOD] Isinlanildi: " + _tpLabel, new Rgba(46, 232, 138, 255));
                }
                else if (elapsed >= 2200)
                {
                    ENTITY.SET_ENTITY_COORDS_NO_OFFSET(_tpEntityHandle, _tpTargetX, _tpTargetY, _tpFallbackZ + 1.5f, true, true, true);
                    ENTITY.SET_ENTITY_VELOCITY(_tpEntityHandle, 0.0f, 0.0f, 0.0f);
                    if (!_flyModeEnabled) ENTITY.FREEZE_ENTITY_POSITION(_tpEntityHandle, false);
                    _tpInProgress = false;
                    ShowToast("[SadoMOD] Isinlanildi: " + _tpLabel, new Rgba(46, 232, 138, 255));
                }
                else if ((_tpProbeStep % 4) == 0)
                {
                    ENTITY.SET_ENTITY_COORDS_NO_OFFSET(_tpEntityHandle, _tpTargetX, _tpTargetY, curProbeZ, true, true, true);
                }
            }
            catch
            {
                try { if (!_flyModeEnabled) ENTITY.FREEZE_ENTITY_POSITION(_tpEntityHandle, false); } catch { }
                _tpInProgress = false;
            }
        }

        private void TeleportToCoords(float x, float y, float z, string label)
        {
            StartSafeTeleport(x, y, z, label);
        }

        private void TeleportToWaypoint()
        {
            if (!MAP.IS_WAYPOINT_ACTIVE())
            {
                ShowToast("[SadoMOD] Haritada isaretli bir nokta yok!", new Rgba(255, 90, 90, 255));
                return;
            }

            Vector3 wp = Function.Call<Vector3>(0x29B30D07C3F7873BUL);
            StartSafeTeleport(wp.X, wp.Y, 120.0f, "Harita Isareti");
        }

        private void SaveCurrentFavoriteLocation()
        {
            Ped player = (Game.Player != null) ? Game.Player.Character : null;
            if (player == null || !player.Exists()) return;
            Vector3 p = player.Position;
            SavedFavLoc loc = new SavedFavLoc();
            loc.Name = string.Format("Favori #{0}", _favLocations.Count + 1);
            loc.X = p.X; loc.Y = p.Y; loc.Z = p.Z;
            _favLocations.Add(loc);
            _selectedFavIndex = _favLocations.Count - 1;
            SaveFavorites();
            ShowToast("[SadoMOD] Konum kaydedildi: " + loc.Name, new Rgba(251, 191, 36, 255));
        }

        private static float Dist2D(float x1, float y1, float x2, float y2)
        {
            float dx = x1 - x2;
            float dy = y1 - y2;
            return (float)Math.Sqrt(dx * dx + dy * dy);
        }

        private void UpdateAutoWaypointTeleport()
        {
            if (!_autoTeleportWaypoint)
            {
                _hadWaypoint = MAP.IS_WAYPOINT_ACTIVE();
                if (_hadWaypoint) _lastWaypointPos = Function.Call<Vector3>(0x29B30D07C3F7873BUL);
                return;
            }
            if (_tpInProgress) return;

            bool active = MAP.IS_WAYPOINT_ACTIVE();
            if (!active) { _hadWaypoint = false; return; }

            Vector3 wp = Function.Call<Vector3>(0x29B30D07C3F7873BUL);
            if (Math.Abs(wp.X) < 0.01f && Math.Abs(wp.Y) < 0.01f) return;

            Ped player = (Game.Player != null) ? Game.Player.Character : null;
            if (player == null || !player.Exists()) return;

            int now = Environment.TickCount;
            bool changed = (!_hadWaypoint || Dist2D(wp.X, wp.Y, _lastWaypointPos.X, _lastWaypointPos.Y) > 15.0f);
            if (changed && (now - _lastAutoTpTick) > 1200)
            {
                _hadWaypoint = true;
                _lastWaypointPos = wp;
                // 150m varis korumasi (GTA 6 SadoMOD gibi: zaten hedefe yakinsan tekrar isinlama)
                if (Dist2D(player.Position.X, player.Position.Y, wp.X, wp.Y) > 150.0f)
                {
                    _lastAutoTpTick = now;
                    StartSafeTeleport(wp.X, wp.Y, 120.0f, "Oto Harita Isareti");
                }
            }
        }

        // ---- Weather & Time ----
        private void ApplyWeatherPreset(int index)
        {
            WeatherDef wd = WeatherPresets[ClampInt(index, 0, WeatherPresets.Length - 1)];
            try { MISC.SET_WEATHER_TYPE(MISC.GET_HASH_KEY(wd.Code), true, true, false, 0.0f, false); } catch { }
        }

        private void ApplyWeatherModifiers()
        {
            try
            {
                if (_rainLevelIndex > 0)
                {
                    float[] rv = new float[] { -1f, 0.0f, 0.25f, 0.50f, 0.75f, 1.0f };
                    MISC.SET_RAIN(rv[_rainLevelIndex]);
                }
                if (_snowLevelIndex > 0)
                {
                    float[] sv = new float[] { -1f, 0.0f, 0.25f, 0.50f, 0.75f, 1.0f };
                    MISC._SET_SNOW_LEVEL(sv[_snowLevelIndex]);
                }
                if (_windSpeedIndex > 0)
                {
                    float[] wv = new float[] { -1f, 0.0f, 4.0f, 10.0f, 20.0f, 35.0f };
                    MISC.SET_WIND_SPEED(wv[_windSpeedIndex]);
                }
            }
            catch { }
        }

        private void ApplyTimePreset(int index)
        {
            if (index <= 0) return;
            int[] hrs = new int[] { 12, 6, 9, 12, 16, 19, 22, 2 };
            int[] mns = new int[] { 0,  0, 0,  0, 30, 30, 30, 0 };
            int idx = ClampInt(index, 1, 7);
            try { CLOCK.SET_CLOCK_TIME(hrs[idx], mns[idx], 0); } catch { }
            ShowToastAccent(string.Format("[SadoMOD] Saat: {0:00}:{1:00}", hrs[idx], mns[idx]));
        }

        private void ResetWeatherToNatural()
        {
            _daylightLockEnabled = false;
            _weatherLocked = false;
            _weatherCycleIndex = 0;
            _rainLevelIndex = 0;
            _snowLevelIndex = 0;
            _windSpeedIndex = 0;
            _clockFrozen = false;
            try
            {
                MISC._SET_WEATHER_TYPE_FROZEN(false);
                MISC.CLEAR_OVERRIDE_WEATHER();
                MISC.CLEAR_WEATHER_TYPE_PERSIST();
                MISC.SET_RAIN(-1.0f);
                MISC._SET_SNOW_LEVEL(-1.0f);
                MISC.SET_WIND_SPEED(-1.0f);
                CLOCK.PAUSE_CLOCK(false, 0UL);
            }
            catch { }
            SaveSettings();
            ShowToast("[SadoMOD] Dogal hava ve saate donuldu!", new Rgba(46, 232, 138, 255));
        }

        // ---- Existing Proven RDR2 Core Features ----
        private void RestorePlayerAndHorse()
        {
            Player playerObj = Game.Player;
            Ped player = (playerObj != null) ? playerObj.Character : null;
            if (player == null || !player.Exists()) return;

            if (player.IsAlive)
            {
                player.Health = player.MaxHealth;
                ATTRIBUTE._SET_ATTRIBUTE_CORE_VALUE(player.Handle, 0, 100);
                ATTRIBUTE._SET_ATTRIBUTE_CORE_VALUE(player.Handle, 1, 100);
                ATTRIBUTE._SET_ATTRIBUTE_CORE_VALUE(player.Handle, 2, 100);
                PED._RESTORE_PED_STAMINA(player.Handle, 100.0f);
                if (playerObj != null)
                {
                    PLAYER.RESTORE_PLAYER_STAMINA(playerObj.Handle, 100.0f);
                    PLAYER._SPECIAL_ABILITY_RESTORE_BY_AMOUNT(playerObj.Handle, 100.0f, 0, 0, 0);
                }
            }

            Ped horse = GetPlayerHorse(playerObj, player);
            if (horse != null && horse.Exists() && horse.IsAlive)
            {
                horse.Health = horse.MaxHealth;
                ATTRIBUTE._SET_ATTRIBUTE_CORE_VALUE(horse.Handle, 0, 100);
                ATTRIBUTE._SET_ATTRIBUTE_CORE_VALUE(horse.Handle, 1, 100);
                PED._RESTORE_PED_STAMINA(horse.Handle, 100.0f);
            }

            ShowToast("[SadoMOD] Can, Dead Eye ve At Yenilendi!", new Rgba(46, 232, 138, 255));
        }

        private void TeleportOrSpawnHorse(bool forceNew)
        {
            Player playerObj = Game.Player;
            Ped player = (playerObj != null) ? playerObj.Character : null;
            if (player == null || !player.Exists()) return;

            if (!forceNew && player.IsOnMount)
            {
                RestorePlayerAndHorse();
                ShowToastAccent("[SadoMOD] Zaten atin ustundesin, at yenilendi!");
                return;
            }

            Vector3 targetPos = ENTITY.GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(player.Handle, 0.0f, 2.8f, 0.5f);
            float groundZ = World.GetGroundZ(new Vector3(targetPos.X, targetPos.Y, targetPos.Z + 4.0f));
            if (groundZ > -500.0f && Math.Abs(groundZ - targetPos.Z) < 25.0f) targetPos.Z = groundZ + 0.1f;

            Ped horse = GetPlayerHorse(playerObj, player);
            if (horse == null || !horse.Exists() || !horse.IsAlive)
            {
                int ownedHandle = PLAYER.GET_MOUNT_OWNED_BY_PLAYER(playerObj.Handle);
                if (ownedHandle == 0 || !ENTITY.DOES_ENTITY_EXIST(ownedHandle)) ownedHandle = PLAYER._GET_ACTIVE_HORSE_FOR_PLAYER(playerObj.Handle);
                if (ownedHandle == 0 || !ENTITY.DOES_ENTITY_EXIST(ownedHandle)) ownedHandle = PLAYER._GET_SADDLE_HORSE_FOR_PLAYER(playerObj.Handle);
                if (ownedHandle == 0 || !ENTITY.DOES_ENTITY_EXIST(ownedHandle)) ownedHandle = PED._GET_LAST_MOUNT(player.Handle);
                if (ownedHandle != 0 && ENTITY.DOES_ENTITY_EXIST(ownedHandle) && !ENTITY.IS_ENTITY_DEAD(ownedHandle))
                    horse = new Ped(ownedHandle);
            }

            if (!forceNew && horse != null && horse.Exists() && horse.IsAlive)
            {
                ENTITY.FREEZE_ENTITY_POSITION(horse.Handle, false);
                ENTITY.SET_ENTITY_COLLISION(horse.Handle, true, true);
                TASK.CLEAR_PED_TASKS(horse.Handle, true, true);
                ENTITY.SET_ENTITY_COORDS_NO_OFFSET(horse.Handle, targetPos.X, targetPos.Y, targetPos.Z, true, true, true);
                ENTITY.SET_ENTITY_HEADING(horse.Handle, (player.Heading + 90.0f) % 360.0f);
                ApplyHorseStaminaState(true);
                ShowToast("[SadoMOD] Atin yanina isinlandi!", new Rgba(46, 232, 138, 255));
                return;
            }

            SpawnSelectedHorse();
        }

        private Ped GetPlayerHorse(Player playerObj, Ped player)
        {
            if (player != null && player.Exists() && player.IsOnMount)
            {
                Ped mount = player.CurrentMount;
                if (mount != null && mount.Exists()) return mount;
            }
            if (playerObj != null)
            {
                Ped activeHorse = playerObj.ActiveHorse;
                if (activeHorse != null && activeHorse.Exists()) return activeHorse;
            }
            return null;
        }

        private void ApplyHorseStaminaState(bool refreshVitals)
        {
            Player playerObj = Game.Player;
            Ped player = (playerObj != null) ? playerObj.Character : null;
            Ped horse = GetPlayerHorse(playerObj, player);

            if (_lastGodHorse != 0 && (horse == null || horse.Handle != _lastGodHorse || !_horseStaminaEnabled))
            {
                if (ENTITY.DOES_ENTITY_EXIST(_lastGodHorse))
                {
                    ENTITY.SET_ENTITY_INVINCIBLE(_lastGodHorse, false);
                    PED._SET_STAMINA_DEPLETION_MULTIPLIER(_lastGodHorse, 1);
                }
                _lastGodHorse = 0;
            }

            if (!_horseStaminaEnabled || horse == null || !horse.Exists()) return;

            if (_lastGodHorse != horse.Handle)
            {
                _lastGodHorse = horse.Handle;
                ENTITY.SET_ENTITY_INVINCIBLE(horse.Handle, true);
                PED._SET_STAMINA_DEPLETION_MULTIPLIER(horse.Handle, 0);
            }

            if (refreshVitals)
            {
                ENTITY.SET_ENTITY_INVINCIBLE(horse.Handle, true);
                PED._SET_STAMINA_DEPLETION_MULTIPLIER(horse.Handle, 0);
                PED._RESTORE_PED_STAMINA(horse.Handle, 100.0f);
                ATTRIBUTE._SET_ATTRIBUTE_CORE_VALUE(horse.Handle, 0, 100);
                ATTRIBUTE._SET_ATTRIBUTE_CORE_VALUE(horse.Handle, 1, 100);
                if (horse.IsAlive && horse.Health < horse.MaxHealth) horse.Health = horse.MaxHealth;
            }
        }

        private void ApplyGodAndAmmoState(bool enable, bool refreshVitals)
        {
            Player playerObj = Game.Player;
            Ped player = (playerObj != null) ? playerObj.Character : null;
            if (playerObj != null)
            {
                playerObj.Invincible = enable;
                if (enable && refreshVitals)
                {
                    PLAYER.RESTORE_PLAYER_STAMINA(playerObj.Handle, 100.0f);
                    PLAYER._SPECIAL_ABILITY_RESTORE_BY_AMOUNT(playerObj.Handle, 100.0f, 0, 0, 0);
                }
            }
            if (player != null && player.Exists())
            {
                player.IsInvincible = enable;
                player.CanBeDamaged = !enable;
                PED.SET_PED_CAN_RAGDOLL(player.Handle, !enable);
                if (enable && refreshVitals && player.IsAlive)
                {
                    if (player.Health < player.MaxHealth) player.Health = player.MaxHealth;
                    ATTRIBUTE._SET_ATTRIBUTE_CORE_VALUE(player.Handle, 0, 100);
                    ATTRIBUTE._SET_ATTRIBUTE_CORE_VALUE(player.Handle, 1, 100);
                    ATTRIBUTE._SET_ATTRIBUTE_CORE_VALUE(player.Handle, 2, 100);
                    PED._RESTORE_PED_STAMINA(player.Handle, 100.0f);
                }

                WEAPON._SET_PED_INFINITE_AMMO_CLIP(player.Handle, _infiniteClipEnabled);
                Weapon cur = (player.Weapons != null) ? player.Weapons.Current : null;
                if (cur != null && cur.Hash != eWeapon.Unarmed)
                {
                    WEAPON.SET_PED_INFINITE_AMMO(player.Handle, enable, (uint)cur.Hash);
                }
            }
        }

        private void ApplyClipFill(Ped player, uint wHash, Weapon curWeapon)
        {
            if (wHash == 0 || wHash == (uint)eWeapon.Unarmed) return;
            int maxClip = WEAPON.GET_MAX_AMMO_IN_CLIP(player.Handle, wHash, true);
            if (maxClip <= 0) maxClip = WEAPON.GET_WEAPON_CLIP_SIZE(wHash);
            if (maxClip <= 0 && curWeapon != null) maxClip = curWeapon.ClipSize;

            if (maxClip > 0)
            {
                if (curWeapon != null)
                {
                    if (curWeapon.AmmoInClip < maxClip)
                    {
                        WEAPON.SET_AMMO_IN_CLIP(player.Handle, wHash, maxClip);
                        curWeapon.AmmoInClip = maxClip;
                    }
                }
                else
                {
                    WEAPON.SET_AMMO_IN_CLIP(player.Handle, wHash, maxClip);
                }
            }

            WEAPON.SET_PED_INFINITE_AMMO(player.Handle, true, wHash);
            uint ammoType = WEAPON.GET_PED_AMMO_TYPE_FROM_WEAPON(player.Handle, wHash);
            if (ammoType != 0)
            {
                if (WEAPON.GET_PED_AMMO_BY_TYPE(player.Handle, ammoType) < 50)
                    WEAPON.SET_PED_AMMO_BY_TYPE(player.Handle, ammoType, 200);
            }
            else if (WEAPON.GET_AMMO_IN_PED_WEAPON(player.Handle, wHash) < 50)
            {
                WEAPON.SET_PED_AMMO(player.Handle, wHash, 200);
            }
        }

        private void MaintainInfiniteClip(Ped player)
        {
            WEAPON._SET_PED_INFINITE_AMMO_CLIP(player.Handle, true);
            Weapon cur = (player.Weapons != null) ? player.Weapons.Current : null;
            uint activeHash = 0;

            if (cur != null && cur.Hash != eWeapon.Unarmed && !cur.IsMelee)
            {
                activeHash = (uint)cur.Hash;
                ApplyClipFill(player, activeHash, cur);
            }

            uint heldHash = WEAPON._GET_PED_CURRENT_HELD_WEAPON(player.Handle);
            if (heldHash != 0 && heldHash != (uint)eWeapon.Unarmed && heldHash != activeHash)
            {
                ApplyClipFill(player, heldHash, null);
            }

            int now = Environment.TickCount;
            if (now - _lastOffhandClipTick >= OffhandClipIntervalMs)
            {
                _lastOffhandClipTick = now;
                if (player.Weapons != null)
                {
                    for (int i = 0; i < AllSidearmWeapons.Length; i++)
                    {
                        uint sideHash = (uint)AllSidearmWeapons[i];
                        if (sideHash == activeHash || sideHash == heldHash) continue;
                        if (player.Weapons.HasWeapon(sideHash)) ApplyClipFill(player, sideHash, null);
                    }
                }
            }
        }

        private void CycleCrosshairStyle()
        {
            int now = Environment.TickCount;
            if (now - _lastCrosshairToggleTick < 220) return;
            _lastCrosshairToggleTick = now;

            _crosshairStyle = (_crosshairStyle + 1) % 6;
            SaveSettings();
            string[] cNames = new string[] { "Daire", "Arti (+)", "Daire + Arti", "Nokta + Daire", "T-Stil", "Kapali" };
            ShowToast("[SadoMOD] Nisangah: " + cNames[_crosshairStyle],
                _crosshairStyle == 5 ? new Rgba(148, 163, 184, 255) : new Rgba(46, 232, 138, 255));
        }

        private void ToggleFlyMode()
        {
            int now = Environment.TickCount;
            if (now - _lastFlyToggleTick < 220) return;
            _lastFlyToggleTick = now;

            _flyModeEnabled = !_flyModeEnabled;
            if (!_flyModeEnabled)
            {
                RestoreFlyEntity();
                ShowToast("[SadoMOD] Serbest Ucus (Noclip): KAPALI", new Rgba(148, 163, 184, 255));
            }
            else
            {
                ShowToast("[SadoMOD] Serbest Ucus (Noclip): ACIK  |  WASD + Space/Ctrl + Shift (3x) + F7 Kapat", new Rgba(46, 232, 138, 255), 3600);
            }
        }

        private void ApplyFlyTransparency()
        {
            if (!_flyModeEnabled || _lastFlyEntity == 0 || !ENTITY.DOES_ENTITY_EXIST(_lastFlyEntity)) return;
            try
            {
                if (_flyTransparency >= 100) ENTITY.RESET_ENTITY_ALPHA(_lastFlyEntity);
                else ENTITY.SET_ENTITY_ALPHA(_lastFlyEntity, ClampInt((_flyTransparency * 255) / 100, 0, 255), false);
            }
            catch { }
        }

        private void RestoreFlyEntity()
        {
            if (_lastFlyEntity != 0 && ENTITY.DOES_ENTITY_EXIST(_lastFlyEntity))
            {
                try
                {
                    ENTITY.RESET_ENTITY_ALPHA(_lastFlyEntity);
                    ENTITY.FREEZE_ENTITY_POSITION(_lastFlyEntity, false);
                    ENTITY.SET_ENTITY_COLLISION(_lastFlyEntity, true, true);
                    ENTITY.SET_ENTITY_VELOCITY(_lastFlyEntity, 0.0f, 0.0f, 0.0f);
                }
                catch { }
            }
            _lastFlyEntity = 0;
        }

        private void UpdateFlyMode(Ped player, float dt)
        {
            if (!_flyModeEnabled || player == null || !player.Exists() || !player.IsAlive)
            {
                RestoreFlyEntity();
                return;
            }

            int target = player.Handle;
            if (player.IsOnMount && player.CurrentMount != null && player.CurrentMount.Exists())
                target = player.CurrentMount.Handle;

            if (_lastFlyEntity != 0 && _lastFlyEntity != target) RestoreFlyEntity();
            _lastFlyEntity = target;

            ENTITY.FREEZE_ENTITY_POSITION(target, true);
            ENTITY.SET_ENTITY_COLLISION(target, false, true);
            ApplyFlyTransparency();

            Game.DisableControlThisFrame(eInputType.Jump);
            Game.DisableControlThisFrame(eInputType.Duck);
            Game.DisableControlThisFrame(eInputType.HorseJump);

            if (_menuOpen) return;

            Vector3 camRot = CAM.GET_GAMEPLAY_CAM_ROT(2);
            const double degToRad = Math.PI / 180.0;
            double pitch = camRot.X * degToRad;
            double yaw = camRot.Z * degToRad;

            float fwdX = (float)(-Math.Sin(yaw) * Math.Cos(pitch));
            float fwdY = (float)(Math.Cos(yaw) * Math.Cos(pitch));
            float fwdZ = (float)(Math.Sin(pitch));
            float rightX = (float)(Math.Cos(yaw));
            float rightY = (float)(Math.Sin(yaw));

            float moveFwd = 0.0f, moveRight = 0.0f, moveUp = 0.0f;
            if (IsVkPressed((int)Keys.W) || Game.IsControlPressed(eInputType.MoveUpOnly)) moveFwd += 1.0f;
            if (IsVkPressed((int)Keys.S) || Game.IsControlPressed(eInputType.MoveDownOnly)) moveFwd -= 1.0f;
            if (IsVkPressed((int)Keys.D) || Game.IsControlPressed(eInputType.MoveRightOnly)) moveRight += 1.0f;
            if (IsVkPressed((int)Keys.A) || Game.IsControlPressed(eInputType.MoveLeftOnly)) moveRight -= 1.0f;
            if (IsVkPressed((int)Keys.Space) || IsVkPressed((int)Keys.E) || IsVkPressed((int)Keys.PageUp) || Game.IsDisabledControlPressed(eInputType.Jump)) moveUp += 1.0f;
            if (IsVkPressed(0xA2) || IsVkPressed((int)Keys.Q) || IsVkPressed((int)Keys.C) || IsVkPressed((int)Keys.PageDown) || Game.IsDisabledControlPressed(eInputType.Duck)) moveUp -= 1.0f;

            float speed = 24.0f * _flySpeedFactor;
            if (IsVkPressed((int)Keys.ShiftKey) || IsVkPressed(0xA0)) speed *= 3.0f;
            else if (IsVkPressed(0xA4)) speed *= 0.30f; // Left Alt yavas

            ENTITY.SET_ENTITY_HEADING(target, camRot.Z);

            if (moveFwd != 0.0f || moveRight != 0.0f || moveUp != 0.0f)
            {
                Vector3 pos = ENTITY.GET_ENTITY_COORDS(target, false, false);
                float step = speed * dt;
                ENTITY.SET_ENTITY_COORDS_NO_OFFSET(
                    target,
                    pos.X + (fwdX * moveFwd + rightX * moveRight) * step,
                    pos.Y + (fwdY * moveFwd + rightY * moveRight) * step,
                    pos.Z + (fwdZ * moveFwd + moveUp) * step,
                    true, true, true);
            }
        }

        #endregion

        #region Main Tick

        private void OnTick(object sender, EventArgs e)
        {
            double elapsed = _frameTimer.Elapsed.TotalSeconds;
            _frameTimer.Restart();
            float dt = (float)Math.Max(0.001, Math.Min(0.05, elapsed));

            if (Game.IsPaused)
            {
                SubmitEmptyDx12Frame();
                return;
            }

            Player playerObj = Game.Player;
            Ped player = (playerObj != null) ? playerObj.Character : null;
            if (player == null || !player.Exists())
            {
                SubmitEmptyDx12Frame();
                return;
            }

            int now = Environment.TickCount;
            if (_initTick == 0) _initTick = now;
            ProcessDeferredPinnedFrees(now);
            FlushPendingSettings(false);
            BeginDx12Frame(now);

            // F10 WM_SYSKEYDOWN yedek algilama (Windows F10'u sistem tusu olarak yutsa bile calisir)
            bool f10Down = IsVkPressed((int)Keys.F10);
            if (f10Down && !_prevF10Down)
            {
                CycleCrosshairStyle();
            }
            _prevF10Down = f10Down;

            if (!_welcomeShown && (now - _initTick) >= 1500)
            {
                _welcomeShown = true;
                ShowToastAccent(string.Format("SADOMOD v2 RDR2 AKTIF!  |  {0}: Menu  •  F2: At  •  F3: Dusman  •  F7: Ucus  •  F9: Hava  •  F10: Nisangah", CurrentToggleKeyName()), 4500);
            }

            if (_menuOpen)
            {
                Game.DisableControlThisFrame(eInputType.FrontendUp);
                Game.DisableControlThisFrame(eInputType.FrontendDown);
                Game.DisableControlThisFrame(eInputType.FrontendLeft);
                Game.DisableControlThisFrame(eInputType.FrontendRight);
                Game.DisableControlThisFrame(eInputType.FrontendAccept);
                Game.DisableControlThisFrame(eInputType.FrontendCancel);
                Game.DisableControlThisFrame(eInputType.LookLR);
                Game.DisableControlThisFrame(eInputType.LookUD);
                Game.DisableControlThisFrame(eInputType.Attack);
                Game.DisableControlThisFrame(eInputType.Attack2);
                Game.DisableControlThisFrame(eInputType.Aim);
                Game.DisableControlThisFrame(eInputType.MeleeAttack);
                Game.DisableControlThisFrame(eInputType.NextWeapon);
                Game.DisableControlThisFrame(eInputType.PrevWeapon);
            }

            bool refreshVitals = (now - _lastVitalsTick >= 250);
            if (refreshVitals) _lastVitalsTick = now;

            if (_godAndAmmoEnabled) ApplyGodAndAmmoState(true, refreshVitals);
            if (_neverWantedEnabled && refreshVitals) ApplyWantedState();

            if (_daylightLockEnabled && (now - _lastDaylightTick >= 1500))
            {
                _lastDaylightTick = now;
                try
                {
                    CLOCK.SET_CLOCK_TIME(12, 0, 0);
                    MISC.SET_WEATHER_TYPE(MISC.GET_HASH_KEY("SUNNY"), true, true, false, 0.0f, false);
                }
                catch { }
            }

            if (_weatherCycleIndex > 0)
            {
                int[] cycleMs = new int[] { 0, 60000, 180000, 300000, 600000 };
                if (now - _lastWeatherCycleTick >= cycleMs[_weatherCycleIndex])
                {
                    _lastWeatherCycleTick = now;
                    _weatherIndex = _rng.Next(WeatherPresets.Length);
                    ApplyWeatherPreset(_weatherIndex);
                }
            }

            ApplyHorseStaminaState(refreshVitals);
            UpdateFlyMode(player, dt);
            UpdateSuperJump(player);
            UpdateSafeTeleport();
            UpdateAutoWaypointTeleport();

            if (player.IsAlive)
            {
                if (_infiniteClipEnabled && !_menuOpen) MaintainInfiniteClip(player);
                if (!_menuOpen) UpdateExplosiveAmmo(player);

                if (!_menuOpen)
                {
                    DrawCustomCrosshair(playerObj, player);
                    if (_markersEnabled)
                    {
                        if (now - _lastScanTick >= ScanIntervalMs)
                        {
                            _lastScanTick = now;
                            ScanEnemies(player);
                        }
                        Vector3 playerPos = player.Position;
                        for (int i = 0; i < _cachedEnemies.Count; i++)
                        {
                            Ped enemy = _cachedEnemies[i];
                            if (enemy == null || !enemy.Exists() || !enemy.IsAlive) continue;
                            float dist = playerPos.DistanceTo(enemy.Position);
                            if (dist <= MaxDistance) DrawEnemyVisual(enemy, i, dist);
                        }
                    }
                }
            }

            DrawFlyModeHud();
            DrawToastBanner(now);
            DrawAccessibleMenu();
            CommitDx12Frame();
        }

        #endregion

        #region Modern GTA 6 UI Renderer (4 Styles + 9 Themes + Degrade + Custom Cursor)

        private void DrawRectTL(float x, float y, float w, float h, Rgba c)
        {
            if (w <= 0.0f || h <= 0.0f || c.A <= 0) return;
            if (_useDx12Overlay)
            {
                PushDx12Rect(x, y, w, h, PackRgba(c), 0u, 0u, 0u);
                return;
            }
            GRAPHICS.DRAW_RECT(x + w * 0.5f, y + h * 0.5f, w, h, c.R, c.G, c.B, c.A, false, false);
        }

        private void DrawOutlineBox(float x, float y, float w, float h, float px, Rgba c)
        {
            float bx = PxX(px);
            float by = PxY(px);
            DrawRectTL(x, y, w, by, c);
            DrawRectTL(x, y + h - by, w, by, c);
            DrawRectTL(x, y, bx, h, c);
            DrawRectTL(x + w - bx, y, bx, h, c);
        }

        private void DrawUiPanelBg(float x, float y, float w, float h, UiPalette P)
        {
            if (P.GradientId == 0)
            {
                DrawRectTL(x, y, w, h, P.WinBg);
                return;
            }
            if (_useDx12Overlay)
            {
                PushDx12Rect(x, y, w, h,
                    PackRgbAlpha(P.GradTopRgb, P.WinAlpha),
                    PackRgbAlpha(P.GradMidRgb, P.WinAlpha),
                    PackRgbAlpha(P.GradBotRgb, P.WinAlpha),
                    1u);
                return;
            }
            const int bands = 16;
            float r0 = (P.GradTopRgb >> 16) & 0xFF, g0 = (P.GradTopRgb >> 8) & 0xFF, b0 = P.GradTopRgb & 0xFF;
            float r1 = (P.GradMidRgb >> 16) & 0xFF, g1 = (P.GradMidRgb >> 8) & 0xFF, b1 = P.GradMidRgb & 0xFF;
            float r2 = (P.GradBotRgb >> 16) & 0xFF, g2 = (P.GradBotRgb >> 8) & 0xFF, b2 = P.GradBotRgb & 0xFF;

            for (int i = 0; i < bands; i++)
            {
                float y0 = y + h * ((float)i / (float)bands);
                float y1 = y + h * ((float)(i + 1) / (float)bands);
                float t = ((float)i + 0.5f) / (float)bands;
                float r, g, b;
                if (t < 0.5f)
                {
                    float s = t * 2.0f;
                    r = r0 + (r1 - r0) * s; g = g0 + (g1 - g0) * s; b = b0 + (b1 - b0) * s;
                }
                else
                {
                    float s = (t - 0.5f) * 2.0f;
                    r = r1 + (r2 - r1) * s; g = g1 + (g2 - g1) * s; b = b1 + (b2 - b1) * s;
                }
                DrawRectTL(x, y0, w, (y1 - y0) + 0.0004f, new Rgba((int)(r + 0.5f), (int)(g + 0.5f), (int)(b + 0.5f), P.WinAlpha));
            }
        }

        private void DrawHudText(string text, float x, float y, float scale, Rgba c, bool centered)
        {
            if (string.IsNullOrEmpty(text)) return;
            if (_useDx12Overlay)
            {
                PushDx12Text(text, x, y, scale, c, centered);
                return;
            }
            ulong strPtr = GetPinnedDisplayTextPtr(text);
            if (strPtr == 0UL) return;
            Function.Call(0x4170B650590B3B00UL, 0.0f, scale);
            HUD._SET_TEXT_COLOR(c.R, c.G, c.B, c.A);
            Function.Call(0xBE5261939FBECB8CUL, centered);
            Function.Call(0x1BE39DBAA7263CA5UL, 1, 0, 0, 0, 220);
            Function.Call(0xD79334A4BB99BAD1UL, new InputArgument(strPtr), new InputArgument(x), new InputArgument(y));
        }

        private void EnsureRowCacheCapacity(int slots)
        {
            if (_rowLabelsCache.Length >= slots) return;
            _rowLabelsCache = new string[slots];
            _rowValsCache = new string[slots];
            _rowValColsCache = new Rgba[slots];
        }

        private ModernUiLayout ComputeModernLayout()
        {
            int sc = ClampInt(_uiScaleIndex, 0, 3);
            int mode = ClampInt(_uiThemeMode, 1, 3);
            ModernUiLayout L = new ModernUiLayout();
            L.TabRects = _tabRectsCache;
            L.HorizontalTabs = (mode == 2);
            L.RightDrawer = (mode == 3);

            if (mode == 2)
            {
                // STIL 2: UST SEKMELI (YATAY) DASHBOARD
                float[] kW   = new float[] { 0.76f, 0.82f, 0.88f, 0.93f };
                float[] kH   = new float[] { 0.72f, 0.77f, 0.82f, 0.87f };
                float[] kHdr = new float[] { 0.058f, 0.064f, 0.070f, 0.076f };
                float[] kTB  = new float[] { 0.048f, 0.053f, 0.058f, 0.064f };
                float[] kSt  = new float[] { 0.050f, 0.055f, 0.060f, 0.066f };
                float[] kSub = new float[] { 0.036f, 0.040f, 0.044f, 0.048f };
                float[] kRow = new float[] { 0.044f, 0.049f, 0.054f, 0.059f };
                float[] kTi  = new float[] { 0.50f, 0.56f, 0.62f, 0.68f };
                float[] kTa  = new float[] { 0.31f, 0.35f, 0.39f, 0.43f };
                float[] kRw  = new float[] { 0.36f, 0.41f, 0.46f, 0.51f };
                float[] kSm  = new float[] { 0.28f, 0.32f, 0.36f, 0.40f };

                L.WinW = kW[sc]; L.WinH = kH[sc];
                L.WinX = 0.50f - L.WinW * 0.5f; L.WinY = 0.50f - L.WinH * 0.5f;
                L.HeaderH = kHdr[sc]; L.Pad = 0.013f; L.Gap = 0.009f;
                L.StatusH = kSt[sc]; L.StatusY = L.WinY + L.WinH - L.Pad - L.StatusH;
                L.CloseW = 0.030f; L.CloseH = L.HeaderH * 0.58f;
                L.CloseX = L.WinX + L.WinW - L.Pad - L.CloseW;
                L.CloseY = L.WinY + (L.HeaderH - L.CloseH) * 0.5f;

                L.TabBarX = L.WinX + L.Pad; L.TabBarY = L.WinY + L.HeaderH + 0.007f;
                L.TabBarW = L.WinW - L.Pad * 2.0f; L.TabBarH = kTB[sc];
                float cw = (L.TabBarW - 0.010f) / (float)CatCount;
                for (int i = 0; i < CatCount; i++)
                    L.TabRects[i] = new RectF(L.TabBarX + 0.005f + i * cw + 0.002f, L.TabBarY + 0.005f, cw - 0.004f, L.TabBarH - 0.010f);

                L.ContentX = L.WinX + L.Pad; L.ContentY = L.TabBarY + L.TabBarH + L.Gap;
                L.ContentW = L.WinW - L.Pad * 2.0f;
                L.ContentH = Math.Max(0.18f, L.StatusY - L.Gap - L.ContentY);
                L.SubBarH = kSub[sc]; L.ListY = L.ContentY + L.SubBarH + 0.006f;
                L.ListH = Math.Max(0.10f, (L.ContentY + L.ContentH - 0.008f) - L.ListY);
                L.RowH = kRow[sc]; L.VisSlots = Math.Max(5, (int)(L.ListH / L.RowH));
                L.TitleSz = kTi[sc]; L.TabSz = kTa[sc]; L.RowSz = kRw[sc]; L.SmallSz = kSm[sc];
                return L;
            }

            if (mode == 3)
            {
                // STIL 3: SAG KENAR (KOMPAKT) — Oyun ortasini acik birakir
                float[] kW   = new float[] { 0.43f, 0.47f, 0.515f, 0.56f };
                float[] kH   = new float[] { 0.80f, 0.84f, 0.88f, 0.92f };
                float[] kHdr = new float[] { 0.054f, 0.060f, 0.066f, 0.072f };
                float[] kSt  = new float[] { 0.052f, 0.057f, 0.063f, 0.068f };
                float[] kSub = new float[] { 0.035f, 0.039f, 0.043f, 0.047f };
                float[] kRow = new float[] { 0.043f, 0.047f, 0.052f, 0.057f };
                float[] kTi  = new float[] { 0.46f, 0.52f, 0.57f, 0.62f };
                float[] kTa  = new float[] { 0.30f, 0.34f, 0.38f, 0.42f };
                float[] kRw  = new float[] { 0.33f, 0.38f, 0.42f, 0.47f };
                float[] kSm  = new float[] { 0.26f, 0.30f, 0.33f, 0.37f };

                L.WinW = kW[sc]; L.WinH = kH[sc];
                L.WinX = 1.0f - L.WinW - 0.014f; L.WinY = 0.50f - L.WinH * 0.5f;
                L.HeaderH = kHdr[sc]; L.Pad = 0.010f; L.Gap = 0.008f;
                L.StatusH = kSt[sc]; L.StatusY = L.WinY + L.WinH - L.Pad - L.StatusH;
                L.CloseW = 0.026f; L.CloseH = L.HeaderH * 0.58f;
                L.CloseX = L.WinX + L.WinW - L.Pad - L.CloseW;
                L.CloseY = L.WinY + (L.HeaderH - L.CloseH) * 0.5f;

                L.TabBarX = L.WinX + L.Pad; L.TabBarY = L.WinY + L.HeaderH + L.Pad * 0.8f;
                L.TabBarW = L.WinW * 0.255f; L.TabBarH = Math.Max(0.20f, L.StatusY - L.Gap - L.TabBarY);
                float th = (L.TabBarH - 0.012f) / (float)CatCount;
                for (int i = 0; i < CatCount; i++)
                    L.TabRects[i] = new RectF(L.TabBarX + 0.004f, L.TabBarY + 0.006f + i * th, L.TabBarW - 0.008f, th - 0.004f);

                L.ContentX = L.TabBarX + L.TabBarW + L.Gap; L.ContentY = L.TabBarY;
                L.ContentW = (L.WinX + L.WinW - L.Pad) - L.ContentX; L.ContentH = L.TabBarH;
                L.SubBarH = kSub[sc]; L.ListY = L.ContentY + L.SubBarH + 0.006f;
                L.ListH = Math.Max(0.10f, (L.ContentY + L.ContentH - 0.008f) - L.ListY);
                L.RowH = kRow[sc]; L.VisSlots = Math.Max(6, (int)(L.ListH / L.RowH));
                L.TitleSz = kTi[sc]; L.TabSz = kTa[sc]; L.RowSz = kRw[sc]; L.SmallSz = kSm[sc];
                return L;
            }

            // STIL 1: MODERN (SOL YAN MENU) — Varsayilan GTA 6 SadoMOD tarzi
            float[] mW   = new float[] { 0.70f, 0.76f, 0.82f, 0.88f };
            float[] mH   = new float[] { 0.70f, 0.75f, 0.80f, 0.85f };
            float[] mHdr = new float[] { 0.060f, 0.066f, 0.072f, 0.078f };
            float[] mSt  = new float[] { 0.052f, 0.058f, 0.064f, 0.070f };
            float[] mSub = new float[] { 0.036f, 0.040f, 0.044f, 0.048f };
            float[] mRow = new float[] { 0.045f, 0.050f, 0.055f, 0.060f };
            float[] mTi  = new float[] { 0.52f, 0.58f, 0.64f, 0.70f };
            float[] mTa  = new float[] { 0.35f, 0.40f, 0.44f, 0.48f };
            float[] mRw  = new float[] { 0.37f, 0.42f, 0.47f, 0.52f };
            float[] mSm  = new float[] { 0.28f, 0.32f, 0.36f, 0.40f };

            L.WinW = mW[sc]; L.WinH = mH[sc];
            L.WinX = 0.50f - L.WinW * 0.5f; L.WinY = 0.50f - L.WinH * 0.5f;
            L.HeaderH = mHdr[sc]; L.Pad = 0.013f; L.Gap = 0.011f;
            L.StatusH = mSt[sc]; L.StatusY = L.WinY + L.WinH - L.Pad - L.StatusH;
            L.CloseW = 0.030f; L.CloseH = L.HeaderH * 0.58f;
            L.CloseX = L.WinX + L.WinW - L.Pad - L.CloseW;
            L.CloseY = L.WinY + (L.HeaderH - L.CloseH) * 0.5f;

            L.TabBarX = L.WinX + L.Pad; L.TabBarY = L.WinY + L.HeaderH + L.Pad * 0.85f;
            L.TabBarW = L.WinW * 0.21f; L.TabBarH = Math.Max(0.20f, L.StatusY - L.Gap - L.TabBarY);
            float sth = (L.TabBarH - 0.016f) / (float)CatCount;
            for (int i = 0; i < CatCount; i++)
                L.TabRects[i] = new RectF(L.TabBarX + 0.007f, L.TabBarY + 0.008f + i * sth, L.TabBarW - 0.014f, sth - 0.004f);

            L.ContentX = L.TabBarX + L.TabBarW + L.Gap; L.ContentY = L.TabBarY;
            L.ContentW = (L.WinX + L.WinW - L.Pad) - L.ContentX; L.ContentH = L.TabBarH;
            L.SubBarH = mSub[sc]; L.ListY = L.ContentY + L.SubBarH + 0.006f;
            L.ListH = Math.Max(0.10f, (L.ContentY + L.ContentH - 0.008f) - L.ListY);
            L.RowH = mRow[sc]; L.VisSlots = Math.Max(5, (int)(L.ListH / L.RowH));
            L.TitleSz = mTi[sc]; L.TabSz = mTa[sc]; L.RowSz = mRw[sc]; L.SmallSz = mSm[sc];
            return L;
        }

        private void DrawCustomCursor(float mx, float my)
        {
            float[] pxSizes = new float[] { 20.0f, 28.0f, 38.0f, 50.0f, 64.0f };
            float sz = pxSizes[ClampInt(_uiCursorSizeIndex, 0, 4)];
            float aspect = GetAspect();
            float h = sz / 1080.0f;
            float w = h / aspect;
            Rgba c = GetCustomCursorColor();
            Rgba blk = new Rgba(5, 8, 14, 245);

            // Yuksek kontrastli kalin dis cizgili ok/arti imleci (RDR2 DRAW_RECT ile net ve keskin)
            float thickY = Math.Max(0.0030f, h * 0.14f);
            float thickX = thickY / aspect;
            float outY = PxY(2.2f);
            float outX = outY / aspect;

            // Dis siyah kontur
            DrawRectTL(mx - outX, my - outY, w * 0.72f + outX * 2.0f, thickY + outY * 2.0f, blk);
            DrawRectTL(mx - outX, my - outY, thickX + outX * 2.0f, h * 0.72f + outY * 2.0f, blk);
            // Capraz govde (4 adim)
            for (int i = 0; i < 5; i++)
            {
                float t = (float)i / 5.0f;
                DrawRectTL(mx + w * 0.55f * t - outX, my + h * 0.55f * t - outY, thickX * 1.2f + outX * 2.0f, thickY * 1.2f + outY * 2.0f, blk);
            }
            // Ic parlak renk
            DrawRectTL(mx, my, w * 0.72f, thickY, c);
            DrawRectTL(mx, my, thickX, h * 0.72f, c);
            for (int i = 0; i < 5; i++)
            {
                float t = (float)i / 5.0f;
                DrawRectTL(mx + w * 0.55f * t, my + h * 0.55f * t, thickX * 1.2f, thickY * 1.2f, c);
            }
        }

        private void DrawAccessibleMenu()
        {
            if (!_menuOpen) return;

            if (_uiThemeMode == 0)
            {
                DrawClassicMenu();
                return;
            }

            ModernUiLayout L = ComputeModernLayout();
            UiPalette P = ComputeUiPalette();
            ClampCatScroll(_activeCat, L.VisSlots);
            HandleMenuMouseInput(L);
            if (!_menuOpen) return;

            float mx, my;
            bool hasMouse = GetNormalizedMouse(out mx, out my);

            // Katman 1: Tum kutular, paneller, degrade, rozetler
            if (!_useDx12Overlay)
            {
                GRAPHICS.SET_SCRIPT_GFX_DRAW_BEHIND_PAUSEMENU(false);
                GRAPHICS.SET_SCRIPT_GFX_DRAW_ORDER(1);
            }

            // Dis golge + ana pencere + cerceve
            DrawRectTL(L.WinX + PxX(6.0f), L.WinY + PxY(6.0f), L.WinW, L.WinH, new Rgba(0, 0, 0, 115));
            DrawUiPanelBg(L.WinX, L.WinY, L.WinW, L.WinH, P);
            DrawOutlineBox(L.WinX, L.WinY, L.WinW, L.WinH, 1.8f, P.BorderCol);

            // Kapatma X kutusu
            bool hoverClose = hasMouse && new RectF(L.CloseX, L.CloseY, L.CloseW, L.CloseH).Contains(mx, my);
            DrawRectTL(L.CloseX, L.CloseY, L.CloseW, L.CloseH, hoverClose ? new Rgba(153, 27, 27, 235) : P.PillBg);
            DrawOutlineBox(L.CloseX, L.CloseY, L.CloseW, L.CloseH, 1.0f, hoverClose ? new Rgba(239, 68, 68, 255) : P.BorderCol);

            // Ust parlak vurgu cizgisi
            DrawRectTL(L.WinX + L.Pad, L.WinY + L.HeaderH - PxY(2.2f), L.WinW - L.Pad * 2.0f, PxY(2.4f), P.AccentCol);

            // Kategori cubugu (Sol Yan veya Ust Yatay)
            DrawRectTL(L.TabBarX, L.TabBarY, L.TabBarW, L.TabBarH, P.SideBg);
            DrawOutlineBox(L.TabBarX, L.TabBarY, L.TabBarW, L.TabBarH, _sidebarFocus ? 2.0f : 1.0f, _sidebarFocus ? P.AccentCol : P.BorderCol);

            for (int i = 0; i < CatCount; i++)
            {
                RectF r = L.TabRects[i];
                bool isActive = (i == _activeCat);
                bool isHover = hasMouse && r.Contains(mx, my);
                if (isActive)
                {
                    DrawRectTL(r.X, r.Y, r.W, r.H, P.SelBg);
                    if (L.HorizontalTabs)
                        DrawRectTL(r.X + PxX(3.0f), r.Y + r.H - PxY(3.0f), r.W - PxX(6.0f), PxY(3.0f), P.AccentCol);
                    else
                        DrawRectTL(r.X, r.Y + PxY(2.0f), PxX(4.0f), r.H - PxY(4.0f), P.AccentCol);
                }
                else if (isHover)
                {
                    DrawRectTL(r.X, r.Y, r.W, r.H, P.HoverBg);
                }

                if (IsCatActive(i))
                {
                    if (L.HorizontalTabs)
                        DrawRectTL(r.X + r.W * 0.5f - PxX(2.5f), r.Y + PxY(2.0f), PxX(5.0f), PxY(4.0f), P.AccentCol);
                    else
                        DrawRectTL(r.X + r.W - 0.010f, r.Y + r.H * 0.5f - PxY(2.5f), PxX(5.0f), PxY(5.0f), P.AccentCol);
                }
            }

            // Icerik karti
            DrawRectTL(L.ContentX, L.ContentY, L.ContentW, L.ContentH, P.CardBg);
            DrawOutlineBox(L.ContentX, L.ContentY, L.ContentW, L.ContentH, _sidebarFocus ? 1.0f : 1.6f, _sidebarFocus ? P.BorderCol : P.AccentCol);

            float subPadX = 0.012f;
            DrawRectTL(L.ContentX + subPadX, L.ContentY + L.SubBarH * 0.22f, PxX(3.5f), L.SubBarH * 0.56f, P.AccentCol);
            DrawRectTL(L.ContentX + subPadX, L.ContentY + L.SubBarH, L.ContentW - subPadX * 2.0f, PxY(1.2f), P.BorderCol);

            int totalItems = GetCatItemCount(_activeCat);
            int curIndex = _catItemIdx[_activeCat];
            int curScroll = _catScroll[_activeCat];
            int visSlots = Math.Min(L.VisSlots, totalItems);
            float sbReserve = (totalItems > L.VisSlots) ? 0.015f : 0.008f;
            float rowX = L.ContentX + 0.009f;
            float rowW = L.ContentW - 0.009f - sbReserve;

            EnsureRowCacheCapacity(visSlots);
            string[] rowLabels = _rowLabelsCache;
            string[] rowVals = _rowValsCache;
            Rgba[] rowValCols = _rowValColsCache;
            string activeDesc = "";

            for (int slot = 0; slot < visSlots; slot++)
            {
                int idx = curScroll + slot;
                if (idx >= totalItems) break;

                float ry = L.ListY + slot * L.RowH;
                float rh = L.RowH - 0.004f;
                bool selected = (!_sidebarFocus && idx == curIndex);
                bool hoverRow = hasMouse && mx >= rowX && mx <= (rowX + rowW) && my >= ry && my <= (ry + rh);

                if (selected)
                {
                    DrawRectTL(rowX, ry, rowW, rh, P.SelBg);
                    DrawRectTL(rowX, ry + PxY(2.0f), PxX(3.5f), rh - PxY(4.0f), P.AccentCol);
                }
                else if (hoverRow)
                {
                    DrawRectTL(rowX, ry, rowW, rh, P.HoverBg);
                }
                else if ((slot % 2) == 1)
                {
                    DrawRectTL(rowX, ry, rowW, rh, P.RowAltBg);
                }

                string lbl, val, dsc;
                Rgba vc;
                GetCatItemDisplay(_activeCat, idx, out lbl, out val, out vc, out dsc);
                rowLabels[slot] = lbl;
                rowVals[slot] = val;
                rowValCols[slot] = vc;
                if (idx == curIndex) activeDesc = dsc;

                if (!string.IsNullOrEmpty(val))
                {
                    float pillW = ClampFloat(rowW * 0.30f, 0.085f, rowW * 0.44f);
                    float pillH = rh * 0.72f;
                    float pillX = rowX + rowW - 0.008f - pillW;
                    float pillY = ry + (rh - pillH) * 0.5f;
                    bool isOn = (val == "[ACIK]");
                    bool isOff = (val == "[KAPALI]");
                    Rgba pillBg = isOn ? new Rgba(11, 61, 46, 238) : (isOff ? P.SideBg : P.PillBg);
                    Rgba pillBd = isOn ? new Rgba(0, 229, 153, 180) : (selected ? P.AccentCol : P.BorderCol);
                    DrawRectTL(pillX, pillY, pillW, pillH, pillBg);
                    DrawOutlineBox(pillX, pillY, pillW, pillH, 1.0f, pillBd);
                }
            }

            // Kaydirma cubugu
            if (totalItems > L.VisSlots)
            {
                float sbX = L.ContentX + L.ContentW - 0.009f;
                float sbW = PxX(5.0f);
                float sbY = L.ListY + PxY(2.0f);
                float sbH = L.ListH - PxY(4.0f);
                DrawRectTL(sbX, sbY, sbW, sbH, P.RowAltBg);
                float thumbFrac = (float)L.VisSlots / (float)totalItems;
                float thumbH = Math.Max(PxY(22.0f), sbH * thumbFrac);
                int maxScroll = Math.Max(1, totalItems - L.VisSlots);
                float scrollFrac = (float)curScroll / (float)maxScroll;
                DrawRectTL(sbX, sbY + (sbH - thumbH) * scrollFrac, sbW, thumbH, P.AccentCol);
            }

            // Alt aciklama / durum karti
            DrawRectTL(L.WinX + L.Pad, L.StatusY, L.WinW - L.Pad * 2.0f, L.StatusH, P.CardBg);
            DrawOutlineBox(L.WinX + L.Pad, L.StatusY, L.WinW - L.Pad * 2.0f, L.StatusH, 1.0f, P.BorderCol);

            // Katman 5: Tum yazilar (panellerin ve varsayilan oyun HUD katmaninin ustunde net gorunur)
            if (!_useDx12Overlay) GRAPHICS.SET_SCRIPT_GFX_DRAW_ORDER(5);

            DrawHudText("SadoMOD v2  |  RDR2", L.WinX + L.Pad, L.WinY + (L.HeaderH - 0.032f) * 0.42f, L.TitleSz, P.AccentCol, false);

            string hdrHint = L.RightDrawer
                ? "Tab: Sekme | Esc: Kapat"
                : string.Format("{0}: Menu  |  Tab: Sekme  |  Esc: Kapat", CurrentToggleKeyName());
            DrawHudText(hdrHint, L.CloseX - (L.RightDrawer ? 0.088f : 0.145f), L.WinY + (L.HeaderH - 0.018f) * 0.46f, L.SmallSz, P.TextMuted, true);
            DrawHudText("X", L.CloseX + L.CloseW * 0.5f, L.CloseY + (L.CloseH - 0.020f) * 0.36f, L.SmallSz, P.TextPrimary, true);

            // Sekme yazilari
            for (int i = 0; i < CatCount; i++)
            {
                RectF r = L.TabRects[i];
                bool isActive = (i == _activeCat);
                bool isHover = hasMouse && r.Contains(mx, my);
                Rgba tc = isActive ? P.TextPrimary : (isHover ? P.TextSecondary : P.TextMuted);
                if (L.HorizontalTabs)
                    DrawHudText(Categories[i].ShortLabel, r.X + r.W * 0.5f, r.Y + (r.H - 0.020f) * 0.38f, L.TabSz, tc, true);
                else
                    DrawHudText(Categories[i].ShortLabel, r.X + (L.RightDrawer ? 0.008f : 0.012f), r.Y + (r.H - 0.022f) * 0.40f, L.TabSz, tc, false);
            }

            // Icerik ust baslik + sayac
            DrawHudText(Categories[_activeCat].FullTitle, L.ContentX + subPadX + 0.009f, L.ContentY + (L.SubBarH - 0.018f) * 0.42f, L.SmallSz, P.AccentCol, false);
            DrawHudText(string.Format("{0} / {1}", curIndex + 1, totalItems), L.ContentX + L.ContentW - 0.028f, L.ContentY + (L.SubBarH - 0.018f) * 0.42f, L.SmallSz, P.TextMuted, true);

            // Satir yazilari + deger rozetleri
            for (int slot = 0; slot < visSlots; slot++)
            {
                int idx = curScroll + slot;
                if (idx >= totalItems) break;

                float ry = L.ListY + slot * L.RowH;
                float rh = L.RowH - 0.004f;
                bool selected = (!_sidebarFocus && idx == curIndex);
                float textY = ry + (rh - 0.022f) * 0.40f;

                DrawHudText(rowLabels[slot], rowX + 0.012f, textY, L.RowSz, selected ? P.TextPrimary : P.TextSecondary, false);

                if (!string.IsNullOrEmpty(rowVals[slot]))
                {
                    float pillW = ClampFloat(rowW * 0.30f, 0.085f, rowW * 0.44f);
                    float pillX = rowX + rowW - 0.008f - pillW;
                    DrawHudText(rowVals[slot], pillX + pillW * 0.5f, textY, L.SmallSz, rowValCols[slot], true);
                }
            }

            // Alt aciklama satiri
            string statusLine = _sidebarFocus
                ? (L.HorizontalTabs ? "Sekme secili: Sol/Sag ile sec, Asagi/Enter ile icerige gec." : "Kategori secili: Yukari/Asagi ile sec, Sag/Enter ile icerige gec.")
                : (!string.IsNullOrEmpty(activeDesc) ? activeDesc : "Yukari/Asagi Sec  |  Enter/Sag-Sol Degistir  |  Tab: Sekme  |  Fare destekli.");
            DrawHudText(statusLine, L.WinX + L.Pad + 0.012f, L.StatusY + (L.StatusH - 0.018f) * 0.42f, L.SmallSz, P.TextMuted, false);

            // En ust katmanda yuksek kontrastli fare imleci
            if (hasMouse)
            {
                if (!_useDx12Overlay) GRAPHICS.SET_SCRIPT_GFX_DRAW_ORDER(7);
                _cursorLayerActive = true;
                DrawCustomCursor(mx, my);
                _cursorLayerActive = false;
            }
            if (!_useDx12Overlay) GRAPHICS.SET_SCRIPT_GFX_DRAW_ORDER(4);
        }

        // Stil 0: Klasik Tek Panel Gorunum (eski tasarimi sevenler icin, kategorili!)
        private void DrawClassicMenu()
        {
            UiPalette P = ComputeUiPalette();
            int sc = ClampInt(_uiScaleIndex, 0, 3);
            float[] kPanelW  = new float[] { 0.40f, 0.46f, 0.52f, 0.58f };
            float[] kHeaderH = new float[] { 0.058f, 0.066f, 0.074f, 0.082f };
            float[] kSubH    = new float[] { 0.032f, 0.036f, 0.040f, 0.044f };
            float[] kRowH    = new float[] { 0.041f, 0.046f, 0.052f, 0.058f };
            float[] kDescH   = new float[] { 0.040f, 0.045f, 0.050f, 0.055f };
            float[] kFootH   = new float[] { 0.034f, 0.038f, 0.042f, 0.046f };
            float[] kTi      = new float[] { 0.50f, 0.56f, 0.62f, 0.68f };
            float[] kRw      = new float[] { 0.36f, 0.41f, 0.46f, 0.51f };
            float[] kSm      = new float[] { 0.28f, 0.32f, 0.36f, 0.40f };

            int maxVis = (sc >= 2) ? 9 : 10;
            ClampCatScroll(_activeCat, maxVis);
            int total = GetCatItemCount(_activeCat);
            int visSlots = Math.Min(maxVis, total);

            float panelW = kPanelW[sc], headerH = kHeaderH[sc], subH = kSubH[sc], rowH = kRowH[sc], descH = kDescH[sc], footH = kFootH[sc];
            float totalH = headerH + subH + rowH * visSlots + descH + footH;
            float xLeft = 0.50f - panelW * 0.5f;
            float xRight = xLeft + panelW;
            float headerY = Math.Max(0.05f, (1.0f - totalH) * 0.46f);

            if (!_useDx12Overlay)
            {
                GRAPHICS.SET_SCRIPT_GFX_DRAW_BEHIND_PAUSEMENU(false);
                GRAPHICS.SET_SCRIPT_GFX_DRAW_ORDER(1);
            }
            DrawRectTL(xLeft + PxX(4f), headerY + PxY(4f), panelW, totalH, new Rgba(0, 0, 0, 115));
            DrawUiPanelBg(xLeft, headerY, panelW, totalH, P);
            DrawOutlineBox(xLeft, headerY, panelW, totalH, 1.8f, P.BorderCol);
            DrawRectTL(xLeft, headerY + headerH - PxY(2.5f), panelW, PxY(2.5f), P.AccentCol);

            float subY = headerY + headerH;
            DrawRectTL(xLeft, subY, panelW, subH, P.SideBg);

            float y = subY + subH;
            EnsureRowCacheCapacity(visSlots);
            string[] lbls = _rowLabelsCache;
            string[] vals = _rowValsCache;
            Rgba[] vcols = _rowValColsCache;
            string activeDesc = "";

            for (int slot = 0; slot < visSlots; slot++)
            {
                int idx = _catScroll[_activeCat] + slot;
                if (idx >= total) break;
                bool sel = (idx == _catItemIdx[_activeCat]);
                if (sel)
                {
                    DrawRectTL(xLeft, y, PxX(4f), rowH - 0.001f, P.AccentCol);
                    DrawRectTL(xLeft + PxX(4f), y, panelW - PxX(4f), rowH - 0.001f, P.SelBg);
                }
                else if (slot % 2 == 1)
                {
                    DrawRectTL(xLeft, y, panelW, rowH - 0.001f, P.RowAltBg);
                }
                string d;
                GetCatItemDisplay(_activeCat, idx, out lbls[slot], out vals[slot], out vcols[slot], out d);
                if (sel) activeDesc = d;
                y += rowH;
            }
            DrawRectTL(xLeft, y, panelW, descH, P.SideBg);
            y += descH;
            DrawRectTL(xLeft, y, panelW, footH, P.CardBg);

            if (!_useDx12Overlay) GRAPHICS.SET_SCRIPT_GFX_DRAW_ORDER(5);
            DrawHudText("SADOMOD v2 RDR2", xLeft + 0.012f, headerY + (headerH - 0.030f) * 0.42f, kTi[sc], P.AccentCol, false);
            DrawHudText("TAB: " + Categories[_activeCat].ShortLabel, xRight - 0.068f, headerY + (headerH - 0.018f) * 0.46f, kSm[sc], P.TextPrimary, true);
            DrawHudText(Categories[_activeCat].FullTitle, xLeft + 0.012f, subY + (subH - 0.018f) * 0.42f, kSm[sc], P.TextMuted, false);
            DrawHudText(string.Format("{0} / {1}", _catItemIdx[_activeCat] + 1, total), xRight - 0.032f, subY + (subH - 0.018f) * 0.42f, kSm[sc], P.TextMuted, true);

            y = subY + subH;
            for (int slot = 0; slot < visSlots; slot++)
            {
                int idx = _catScroll[_activeCat] + slot;
                if (idx >= total) break;
                bool sel = (idx == _catItemIdx[_activeCat]);
                float ty = y + (rowH - 0.020f) * 0.42f;
                DrawHudText(lbls[slot], xLeft + 0.014f, ty, kRw[sc], sel ? P.TextPrimary : P.TextSecondary, false);
                DrawHudText(vals[slot], xRight - 0.075f, ty, kSm[sc], vcols[slot], true);
                y += rowH;
            }
            DrawHudText(activeDesc, xLeft + 0.012f, y + (descH - 0.018f) * 0.42f, kSm[sc], P.TextMuted, false);
            y += descH;
            DrawHudText("TAB: Kategori  |  Yukari/Asagi: Sec  |  Sag/Sol/Enter: Degistir  |  ESC: Kapat",
                xLeft + panelW * 0.5f, y + (footH - 0.018f) * 0.42f, kSm[sc], P.TextMuted, true);
            if (!_useDx12Overlay) GRAPHICS.SET_SCRIPT_GFX_DRAW_ORDER(4);
        }

        private void DrawToastBanner(int now)
        {
            if (now >= _toastUntilTick || string.IsNullOrEmpty(_toastText)) return;
            float w = ClampFloat(0.26f + _toastText.Length * 0.0068f, 0.30f, 0.72f);
            const float h = 0.042f;
            float x = 0.50f - w * 0.5f;
            const float y = 0.020f;
            if (!_useDx12Overlay) GRAPHICS.SET_SCRIPT_GFX_DRAW_ORDER(2);
            DrawRectTL(x + PxX(2.0f), y + PxY(2.0f), w, h, new Rgba(0, 0, 0, 115));
            DrawRectTL(x, y, w, h, new Rgba(11, 15, 23, 240));
            DrawRectTL(x, y, PxX(4.0f), h, _toastAccent);
            DrawRectTL(x, y + h - PxY(1.5f), w, PxY(1.5f), new Rgba(37, 51, 70, 232));
            if (!_useDx12Overlay) GRAPHICS.SET_SCRIPT_GFX_DRAW_ORDER(6);
            DrawHudText(_toastText, 0.50f, y + 0.009f, 0.34f, new Rgba(255, 255, 255, 255), true);
            if (!_useDx12Overlay) GRAPHICS.SET_SCRIPT_GFX_DRAW_ORDER(4);
        }

        private void DrawFlyModeHud()
        {
            if (!_flyModeEnabled || _menuOpen) return;
            string hud = string.Format(CultureInfo.InvariantCulture,
                "SERBEST UCUS [{0:0.0}x  •  Saydamlik %{1}]  |  WASD: Hareket  |  Space/Ctrl: Yukari/Asagi  |  Shift: 3x  |  F7: Kapat",
                _flySpeedFactor, _flyTransparency);
            const float w = 0.74f;
            const float h = 0.038f;
            const float x = 0.50f - w * 0.5f;
            const float y = 0.936f;
            UiPalette P = ComputeUiPalette();
            if (!_useDx12Overlay) GRAPHICS.SET_SCRIPT_GFX_DRAW_ORDER(1);
            DrawRectTL(x + PxX(2f), y + PxY(2f), w, h, new Rgba(0, 0, 0, 110));
            DrawRectTL(x, y, w, h, new Rgba(11, 15, 23, 232));
            DrawRectTL(x, y, w, PxY(2.2f), P.AccentCol);
            if (!_useDx12Overlay) GRAPHICS.SET_SCRIPT_GFX_DRAW_ORDER(5);
            DrawHudText(hud, 0.50f, y + 0.007f, 0.31f, new Rgba(230, 238, 248, 255), true);
            if (!_useDx12Overlay) GRAPHICS.SET_SCRIPT_GFX_DRAW_ORDER(4);
        }

        #endregion

        #region Crosshair & 3D Enemy Marker (Upgraded with GTA 6 Styles & Colors)

        private bool IsHoldingWeaponOrAiming(Player playerObj, Ped player)
        {
            if (playerObj.IsAiming || playerObj.IsTargettingAnything || playerObj.IsFreeFocusing) return true;
            if (WEAPON.IS_PED_WEAPON_READY_TO_SHOOT(player.Handle)) return true;
            if (WEAPON.GET_CURRENT_PED_WEAPON_ENTITY_INDEX(player.Handle, 0) != 0) return true;
            Weapon cur = (player.Weapons != null) ? player.Weapons.Current : null;
            if (cur != null && cur.Hash != eWeapon.Unarmed && !cur.IsMelee) return true;
            return false;
        }

        private void DrawRectNorm(float x, float y, float w, float h, int r, int g, int b, int a)
        {
            if (_useDx12Overlay)
            {
                PushDx12Rect(x - w * 0.5f, y - h * 0.5f, w, h, PackRgba(new Rgba(r, g, b, a)), 0u, 0u, 0u);
                return;
            }
            GRAPHICS.DRAW_RECT(x, y, w, h, r, g, b, a, false, false);
        }

        private void DrawRing(float radiusY, float thicknessY, float aspect, int r, int g, int b, int a)
        {
            for (int i = 0; i < CircleSegments; i++)
            {
                double angle = (Math.PI * 2.0 * i) / CircleSegments;
                float cx = 0.5f + (float)(Math.Cos(angle) * radiusY / aspect);
                float cy = 0.5f + (float)(Math.Sin(angle) * radiusY);
                DrawRectNorm(cx, cy, thicknessY / aspect, thicknessY, r, g, b, a);
            }
        }

        private void DrawPlusLines(float gapY, float lenY, float thickY, float aspect, int r, int g, int b, int a, bool tStyle)
        {
            float halfLenY = lenY * 0.5f;
            float offsetY = gapY + halfLenY;
            float offsetX = offsetY / aspect;

            if (!tStyle) DrawRectNorm(0.5f, 0.5f - offsetY, thickY / aspect, lenY, r, g, b, a);
            DrawRectNorm(0.5f, 0.5f + offsetY, thickY / aspect, lenY, r, g, b, a);
            DrawRectNorm(0.5f - offsetX, 0.5f, lenY / aspect, thickY, r, g, b, a);
            DrawRectNorm(0.5f + offsetX, 0.5f, lenY / aspect, thickY, r, g, b, a);
        }

        private void DrawCustomCrosshair(Player playerObj, Ped player)
        {
            if (_crosshairStyle == 5) return;
            if (!_crosshairAlwaysOn && !IsHoldingWeaponOrAiming(playerObj, player)) return;

            float aspect = GetAspect();
            if (!_useDx12Overlay) GRAPHICS.SET_SCRIPT_GFX_DRAW_ORDER(4);
            float[] sizeMults = new float[] { 0.85f, 1.15f, 1.50f, 1.95f };
            float sz = sizeMults[ClampInt(_crosshairSizeIdx, 0, 3)];
            float th = _crosshairThicknessScale;

            // 0=Yesil, 1=Sari, 2=Turkuaz, 3=Beyaz, 4=Kirmizi
            int r = 0, g = 255, b = 75;
            if (_crosshairColorIdx == 1) { r = 255; g = 232; b = 30; }
            else if (_crosshairColorIdx == 2) { r = 0; g = 235; b = 255; }
            else if (_crosshairColorIdx == 3) { r = 255; g = 255; b = 255; }
            else if (_crosshairColorIdx == 4) { r = 255; g = 35; b = 45; }

            if (_crosshairStyle == 0)
            {
                DrawRing(0.022f * sz, 0.0040f * th, aspect, r, g, b, 255);
            }
            else if (_crosshairStyle == 1)
            {
                DrawPlusLines(0.008f * sz, 0.018f * sz, 0.0040f * th, aspect, r, g, b, 255, false);
            }
            else if (_crosshairStyle == 2)
            {
                DrawRing(0.021f * sz, 0.0036f * th, aspect, r, g, b, 255);
                DrawPlusLines(0.021f * sz, 0.013f * sz, 0.0036f * th, aspect, r, g, b, 255, false);
            }
            else if (_crosshairStyle == 3)
            {
                DrawRing(0.020f * sz, 0.0034f * th, aspect, r, g, b, 255);
                float dot = 0.0055f * th;
                DrawRectNorm(0.5f, 0.5f, dot / aspect, dot, r, g, b, 255);
            }
            else if (_crosshairStyle == 4)
            {
                DrawPlusLines(0.007f * sz, 0.019f * sz, 0.0042f * th, aspect, r, g, b, 255, true);
            }
        }

        private void ScanEnemies(Ped player)
        {
            _cachedEnemies.Clear();
            Ped[] allPeds = World.GetAllPeds();
            if (allPeds == null) return;

            Vector3 playerPos = player.Position;
            int playerId = PLAYER.PLAYER_ID();

            for (int i = 0; i < allPeds.Length; i++)
            {
                Ped ped = allPeds[i];
                if (ped == null || !ped.Exists() || !ped.IsAlive) continue;
                if (ped.IsPlayer || !ped.IsHuman) continue;
                if (_bodyguards.Contains(ped)) continue;
                if (playerPos.DistanceTo(ped.Position) > MaxDistance) continue;

                if (IsHostileEnemy(ped, player))
                {
                    _cachedEnemies.Add(ped);
                    try
                    {
                        if (!PLAYER._IS_EAGLE_EYE_REGISTERED_FOR_ENTITY(playerId, ped.Handle))
                            PLAYER._REGISTER_EAGLE_EYE_FOR_ENTITY(playerId, ped.Handle, false);
                        PLAYER.EAGLE_EYE_SET_CUSTOM_ENTITY_TINT(ped.Handle, 255, 15, 15);
                    }
                    catch { }
                }
            }

            _cachedEnemies.Sort(delegate(Ped a, Ped b)
            {
                return playerPos.DistanceToSquared(a.Position).CompareTo(playerPos.DistanceToSquared(b.Position));
            });
        }

        private bool IsHostileEnemy(Ped ped, Ped player)
        {
            if (ped.IsInCombatAgainst(player)) return true;
            eRelationshipType rel = ped.GetRelationshipWithPed(player);
            if (rel == eRelationshipType.Hate || rel == eRelationshipType.Wanted) return true;
            if ((ped.IsInCombat || ped.IsShooting) && rel != eRelationshipType.Respect && rel != eRelationshipType.Like) return true;
            return false;
        }

        private Vector3 GetBonePosSafe(Ped enemy, BoneID bone, Vector3 fallbackPos)
        {
            Vector3 p = PED.GET_PED_BONE_COORDS(enemy.Handle, (int)bone, 0.0f, 0.0f, 0.0f);
            if (p == Vector3.Zero || p.DistanceTo(fallbackPos) > 2.2f) return fallbackPos;
            return p;
        }

        private Vector3 LerpVec(Vector3 a, Vector3 b, float t)
        {
            return new Vector3(a.X + (b.X - a.X) * t, a.Y + (b.Y - a.Y) * t, a.Z + (b.Z - a.Z) * t);
        }

        private void DrawBodyPart(Vector3 pos, float sx, float sy, float sz, Color color)
        {
            World.DrawMarker(MarkerType.Sphere, pos, Vector3.Zero, Vector3.Zero, new Vector3(sx, sy, sz), color, false, false, false, null, null, false);
        }

        private void GetEnemyRgb(out int er, out int eg, out int eb)
        {
            // 0=Kirmizi, 1=Sari, 2=Turkuaz, 3=Pembe, 4=Yesil, 5=Mavi, 6=Beyaz
            er = 255; eg = 20; eb = 20;
            if (_enemyColorIndex == 1) { er = 255; eg = 232; eb = 30; }
            else if (_enemyColorIndex == 2) { er = 0; eg = 235; eb = 255; }
            else if (_enemyColorIndex == 3) { er = 255; eg = 60; eb = 200; }
            else if (_enemyColorIndex == 4) { er = 20; eg = 255; eb = 80; }
            else if (_enemyColorIndex == 5) { er = 40; eg = 150; eb = 255; }
            else if (_enemyColorIndex == 6) { er = 255; eg = 255; eb = 255; }
        }

        private void DrawEnemyVisual(Ped enemy, int rankIndex, float dist)
        {
            Vector3 basePos = enemy.Position;
            int er, eg, eb;
            GetEnemyRgb(out er, out eg, out eb);

            if (_visualMode == 3)
            {
                Vector3 cylPos = new Vector3(basePos.X, basePos.Y, basePos.Z - 0.95f);
                World.DrawMarker(MarkerType.Cylinder, cylPos, Vector3.Zero, Vector3.Zero, new Vector3(0.80f, 0.80f, 1.95f), Color.FromArgb(195, er, eg, eb), false, false, false, null, null, false);
                World.DrawLight(new Vector3(basePos.X, basePos.Y, basePos.Z + 0.5f), Color.FromArgb(255, er, eg, eb), 4.5f, 12.0f);
                return;
            }

            if (_visualMode == 4 || _visualMode == 5)
            {
                PointF topS = RDR2.UI.Screen.WorldToScreen(new Vector3(basePos.X, basePos.Y, basePos.Z + 0.95f));
                PointF botS = RDR2.UI.Screen.WorldToScreen(new Vector3(basePos.X, basePos.Y, basePos.Z - 0.95f));
                if (topS.X > 0.0f && topS.X < 1.0f && botS.X > 0.0f && botS.X < 1.0f &&
                    topS.Y > 0.0f && topS.Y < 1.0f && botS.Y > 0.0f && botS.Y < 1.0f)
                {
                    float aspect = GetAspect();
                    float bh = Math.Max(0.025f, Math.Abs(botS.Y - topS.Y));
                    float bw = (bh * 0.48f) / aspect;
                    float x = (topS.X + botS.X) * 0.5f - bw * 0.5f;
                    float y = (topS.Y + botS.Y) * 0.5f - bh * 0.5f;
                    float thY = 0.0026f;
                    float thX = thY / aspect;
                    Rgba col = new Rgba(er, eg, eb, 240);

                    if (_visualMode == 4)
                    {
                        DrawRectTL(x, y, bw, thY, col);
                        DrawRectTL(x, y + bh - thY, bw, thY, col);
                        DrawRectTL(x, y, thX, bh, col);
                        DrawRectTL(x + bw - thX, y, thX, bh, col);
                    }
                    else
                    {
                        // GTA 6 tarzi Koseli Kutu + yari saydam dolgu
                        int[] fillAlphas = new int[] { 28, 52, 82, 115 };
                        DrawRectTL(x, y, bw, bh, new Rgba(er, eg, eb, fillAlphas[ClampInt(_enemyAlphaIndex, 0, 3)]));
                        float cw = bw * 0.28f;
                        float ch = bh * 0.22f;
                        DrawRectTL(x, y, cw, thY, col); DrawRectTL(x, y, thX, ch, col);
                        DrawRectTL(x + bw - cw, y, cw, thY, col); DrawRectTL(x + bw - thX, y, thX, ch, col);
                        DrawRectTL(x, y + bh - thY, cw, thY, col); DrawRectTL(x, y + bh - ch, thX, ch, col);
                        DrawRectTL(x + bw - cw, y + bh - thY, cw, thY, col); DrawRectTL(x + bw - thX, y + bh - ch, thX, ch, col);
                    }
                }
                return;
            }

            Vector3 head = GetBonePosSafe(enemy, BoneID.ID_SKEL_HEAD, new Vector3(basePos.X, basePos.Y, basePos.Z + 0.68f));
            head = new Vector3(head.X, head.Y, head.Z + 0.06f);
            Vector3 chest = GetBonePosSafe(enemy, BoneID.ID_SKEL_SPINE3, new Vector3(basePos.X, basePos.Y, basePos.Z + 0.35f));

            if (_visualMode == 2)
            {
                World.DrawLight(chest, Color.FromArgb(255, er, eg, eb), 4.2f, 20.0f);
                World.DrawLight(head, Color.FromArgb(255, er, eg, eb), 2.2f, 14.0f);
                DrawBodyPart(head, 0.22f, 0.22f, 0.24f, Color.FromArgb(165, er, eg, eb));
                return;
            }

            float s = (_visualMode == 1) ? 0.80f : 1.0f;
            int[] bodyAlphas = new int[] { 55, 95, 145, 200 };
            int[] headAlphas = new int[] { 80, 130, 180, 230 };
            int bAlpha = (_visualMode == 1) ? Math.Min(90, bodyAlphas[_enemyAlphaIndex]) : bodyAlphas[_enemyAlphaIndex];
            Color bodyColor = Color.FromArgb(bAlpha, er, eg, eb);
            Color headColor = Color.FromArgb(headAlphas[_enemyAlphaIndex], er, eg, eb);

            Vector3 pelvis = GetBonePosSafe(enemy, BoneID.ID_SKEL_PELVIS, basePos);

            if (dist > 105.0f || rankIndex >= 16)
            {
                DrawBodyPart(head, 0.28f * s, 0.28f * s, 0.28f * s, headColor);
                DrawBodyPart(chest, 0.42f * s, 0.36f * s, 0.42f * s, bodyColor);
                DrawBodyPart(pelvis, 0.38f * s, 0.32f * s, 0.36f * s, bodyColor);
                World.DrawLight(chest, Color.FromArgb(255, er, eg, eb), 3.8f, 14.0f);
                return;
            }

            if (dist > 55.0f || rankIndex >= 10)
            {
                DrawBodyPart(head, 0.24f * s, 0.24f * s, 0.25f * s, headColor);
                DrawBodyPart(chest, 0.38f * s, 0.32f * s, 0.36f * s, bodyColor);
                DrawBodyPart(pelvis, 0.34f * s, 0.28f * s, 0.32f * s, bodyColor);
                DrawBodyPart(GetBonePosSafe(enemy, BoneID.ID_SKEL_L_FOREARM, chest), 0.18f * s, 0.18f * s, 0.18f * s, bodyColor);
                DrawBodyPart(GetBonePosSafe(enemy, BoneID.ID_SKEL_R_FOREARM, chest), 0.18f * s, 0.18f * s, 0.18f * s, bodyColor);
                DrawBodyPart(GetBonePosSafe(enemy, BoneID.ID_SKEL_L_CALF, pelvis), 0.20f * s, 0.20f * s, 0.20f * s, bodyColor);
                DrawBodyPart(GetBonePosSafe(enemy, BoneID.ID_SKEL_R_CALF, pelvis), 0.20f * s, 0.20f * s, 0.20f * s, bodyColor);
                World.DrawLight(chest, Color.FromArgb(255, er, eg, eb), 3.8f, 14.0f);
                return;
            }

            Vector3 spine1 = GetBonePosSafe(enemy, BoneID.ID_SKEL_SPINE1, LerpVec(pelvis, chest, 0.45f));
            Vector3 lUpper = GetBonePosSafe(enemy, BoneID.ID_SKEL_L_UPPERARM, chest);
            Vector3 lForearm = GetBonePosSafe(enemy, BoneID.ID_SKEL_L_FOREARM, lUpper);
            Vector3 lHand = GetBonePosSafe(enemy, BoneID.ID_SKEL_L_HAND, lForearm);
            Vector3 rUpper = GetBonePosSafe(enemy, BoneID.ID_SKEL_R_UPPERARM, chest);
            Vector3 rForearm = GetBonePosSafe(enemy, BoneID.ID_SKEL_R_FOREARM, rUpper);
            Vector3 rHand = GetBonePosSafe(enemy, BoneID.ID_SKEL_R_HAND, rForearm);
            Vector3 lThigh = GetBonePosSafe(enemy, BoneID.ID_SKEL_L_THIGH, pelvis);
            Vector3 lCalf = GetBonePosSafe(enemy, BoneID.ID_SKEL_L_CALF, lThigh);
            Vector3 lFoot = GetBonePosSafe(enemy, BoneID.ID_SKEL_L_FOOT, lCalf);
            Vector3 rThigh = GetBonePosSafe(enemy, BoneID.ID_SKEL_R_THIGH, pelvis);
            Vector3 rCalf = GetBonePosSafe(enemy, BoneID.ID_SKEL_R_CALF, rThigh);
            Vector3 rFoot = GetBonePosSafe(enemy, BoneID.ID_SKEL_R_FOOT, rCalf);

            DrawBodyPart(head, 0.21f * s, 0.21f * s, 0.23f * s, headColor);
            DrawBodyPart(chest, 0.36f * s, 0.28f * s, 0.30f * s, bodyColor);
            DrawBodyPart(spine1, 0.31f * s, 0.25f * s, 0.28f * s, bodyColor);
            DrawBodyPart(pelvis, 0.32f * s, 0.25f * s, 0.25f * s, bodyColor);

            DrawBodyPart(lUpper, 0.16f * s, 0.16f * s, 0.16f * s, bodyColor);
            if (dist <= 35.0f) DrawBodyPart(LerpVec(lUpper, lForearm, 0.5f), 0.145f * s, 0.145f * s, 0.145f * s, bodyColor);
            DrawBodyPart(lForearm, 0.14f * s, 0.14f * s, 0.14f * s, bodyColor);
            DrawBodyPart(LerpVec(lForearm, lHand, 0.55f), 0.12f * s, 0.12f * s, 0.12f * s, bodyColor);

            DrawBodyPart(rUpper, 0.16f * s, 0.16f * s, 0.16f * s, bodyColor);
            if (dist <= 35.0f) DrawBodyPart(LerpVec(rUpper, rForearm, 0.5f), 0.145f * s, 0.145f * s, 0.145f * s, bodyColor);
            DrawBodyPart(rForearm, 0.14f * s, 0.14f * s, 0.14f * s, bodyColor);
            DrawBodyPart(LerpVec(rForearm, rHand, 0.55f), 0.12f * s, 0.12f * s, 0.12f * s, bodyColor);

            DrawBodyPart(LerpVec(lThigh, lCalf, 0.38f), 0.19f * s, 0.19f * s, 0.21f * s, bodyColor);
            DrawBodyPart(lCalf, 0.16f * s, 0.16f * s, 0.18f * s, bodyColor);
            DrawBodyPart(LerpVec(lCalf, lFoot, 0.52f), 0.14f * s, 0.14f * s, 0.17f * s, bodyColor);
            if (dist <= 35.0f) DrawBodyPart(lFoot, 0.13f * s, 0.13f * s, 0.11f * s, bodyColor);

            DrawBodyPart(LerpVec(rThigh, rCalf, 0.38f), 0.19f * s, 0.19f * s, 0.21f * s, bodyColor);
            DrawBodyPart(rCalf, 0.16f * s, 0.16f * s, 0.18f * s, bodyColor);
            DrawBodyPart(LerpVec(rCalf, rFoot, 0.52f), 0.14f * s, 0.14f * s, 0.17f * s, bodyColor);
            if (dist <= 35.0f) DrawBodyPart(rFoot, 0.13f * s, 0.13f * s, 0.11f * s, bodyColor);

            World.DrawLight(chest, Color.FromArgb(255, er, eg, eb), 3.8f, 14.0f);
        }

        #endregion
    }
}
