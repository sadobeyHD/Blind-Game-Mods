using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Drawing;
using System.Runtime.InteropServices;
using System.Windows.Forms;
using RDR2;
using RDR2.Math;
using RDR2.Native;
using RDR2.UI;

namespace EnemyMarker3DMod
{
    /// <summary>
    /// SadoMOD RDR2 - Buyuk Yazili Erisilebilirlik Menusu (F5)
    /// Ozellikler:
    /// - 3D Kirmizi Dusman Vucut Isaretcisi (Sivilleri/atlari isaretlemez)
    /// - Yuksek Kontrastli Yesil Crosshair
    /// - Olumsuzluk + Sinirsiz Mermi + Sinirsiz Dead Eye
    /// - Sinirsiz Sarjor (No Reload, tekli/cift silah dahil)
    /// - Sinirsiz At Dayanikliligi + At Korumasi
    /// - Serbest Ucma Modu (Noclip, yaya ve at ustunde) + Ucma Hizi
    /// - Tum Hikaye Silahlarini Verme & Can/Dead Eye/At Yenileme
    /// </summary>
    public class EnemyMarker3D : Script
    {
        [DllImport("user32.dll")]
        private static extern short GetAsyncKeyState(int vKey);

        private bool _markersEnabled = true;
        private int _visualMode = 0;       // 0 = Insan Vucut, 1 = Ince + Kafa, 2 = Kirmizi Isik, 3 = Silindir
        private int _enemyColorIndex = 0;  // 0 = Kirmizi, 1 = Mavi, 2 = Yesil, 3 = Beyaz
        private int _enemyAlphaIndex = 1;  // 0 = Hafif, 1 = Orta, 2 = Yuksek, 3 = Tam
        private int _weatherIndex = 0;     // 0 = Gunesli, 1 = Bulutlu, 2 = Yagmurlu, 3 = Firtinali, 4 = Sisli, 5 = Karli
        private int _timePresetIndex = 0;  // 0 = Ogle (12:00), 1 = Gun Batimi (18:30), 2 = Gece (00:00), 3 = Sabah (07:00)
        private bool _neverWantedEnabled = false;
        private int _crosshairStyle = 0;   // 0 = Daire, 1 = Arti (+), 2 = Daire+Arti, 3 = Kapali
        private float _crosshairSizeScale = 1.0f;
        private float _crosshairThicknessScale = 1.0f;
        private bool _godAndAmmoEnabled = true;
        private bool _infiniteClipEnabled = true;
        private bool _horseStaminaEnabled = true;
        private bool _flyModeEnabled = false;
        private int _flySpeedIndex = 1;    // 0 = Yavas, 1 = Normal, 2 = Hizli, 3 = Cok Hizli

        private bool _menuOpen = false;
        private int _menuIndex = 0;
        private const int MenuItemCount = 19;

        private const float MaxDistance = 150.0f;
        private const int ScanIntervalMs = 150;
        private const int OffhandClipIntervalMs = 60;
        private const int CircleSegments = 48;

        private int _lastScanTick = 0;
        private int _lastOffhandClipTick = 0;
        private int _lastVitalsTick = 0;
        private readonly List<Ped> _cachedEnemies = new List<Ped>();

        private int _lastFlyEntity = 0;
        private int _lastGodHorse = 0;
        private readonly Stopwatch _frameTimer = new Stopwatch();
        private bool _welcomeShown = false;
        private int _initTick = 0;

        private static readonly float[] FlySpeeds = new float[] { 14.0f, 35.0f, 85.0f, 180.0f };

        private static readonly eWeapon[] AllStoryWeapons = new eWeapon[]
        {
            eWeapon.RevolverCattleman,
            eWeapon.RevolverDoubleAction,
            eWeapon.RevolverSchofield,
            eWeapon.RevolverLemat,
            eWeapon.PistolVolcanic,
            eWeapon.PistolSemiauto,
            eWeapon.PistolMauser,
            eWeapon.PistolM1899,
            eWeapon.RepeaterCarbine,
            eWeapon.RepeaterLancaster,
            eWeapon.RepeaterHenry,
            eWeapon.RepeaterEvans,
            eWeapon.RifleVarmint,
            eWeapon.RifleSpringfield,
            eWeapon.RifleBoltAction,
            eWeapon.SniperRifleRollingblock,
            eWeapon.SniperRifleCarcano,
            eWeapon.ShotgunSawedoff,
            eWeapon.ShotgunDoubleBarrel,
            eWeapon.ShotgunPump,
            eWeapon.ShotgunSemiauto,
            eWeapon.ShotgunRepeating,
            eWeapon.Bow
        };

        private static readonly eWeapon[] AllSidearmWeapons = new eWeapon[]
        {
            eWeapon.RevolverCattleman,
            eWeapon.RevolverDoubleAction,
            eWeapon.RevolverSchofield,
            eWeapon.RevolverLemat,
            eWeapon.PistolVolcanic,
            eWeapon.PistolSemiauto,
            eWeapon.PistolMauser,
            eWeapon.PistolM1899,
            eWeapon.ShotgunSawedoff
        };

        public EnemyMarker3D()
        {
            Interval = 0;
            Tick += OnTick;
            KeyDown += OnKeyDown;
            _frameTimer.Start();
        }

        private static bool IsVkPressed(int vk)
        {
            return (GetAsyncKeyState(vk) & 0x8000) != 0;
        }

        private void PlayMenuSound(string soundName)
        {
            try
            {
                AUDIO.PLAY_SOUND_FRONTEND(soundName, "HUD_PLAYER_MENU", true, 0);
            }
            catch
            {
            }
        }

        private void OnKeyDown(object sender, KeyEventArgs e)
        {
            if (e.KeyCode == Keys.F3)
            {
                _markersEnabled = !_markersEnabled;
                RDR2.UI.Screen.DisplaySubtitle(_markersEnabled
                    ? "~COLOR_GREEN~[SadoMOD] Dusman Isaretci: Acik"
                    : "[SadoMOD] Dusman Isaretci: Kapali");
                return;
            }

            if (e.KeyCode == Keys.F5)
            {
                _menuOpen = !_menuOpen;
                PlayMenuSound(_menuOpen ? "SELECT" : "BACK");
                return;
            }

            if (e.KeyCode == Keys.F7)
            {
                _flyModeEnabled = !_flyModeEnabled;
                if (!_flyModeEnabled)
                {
                    RestoreFlyEntity();
                    RDR2.UI.Screen.DisplaySubtitle("[SadoMOD] Ucma Modu: Kapali");
                }
                else
                {
                    RDR2.UI.Screen.DisplaySubtitle("~COLOR_GREEN~[SadoMOD] Ucma Modu Acik! WASD + Space (Yukari) + Ctrl/C (Asagi) + Shift (Hiz)");
                }
                return;
            }

            if (!_menuOpen)
                return;

            if (e.KeyCode == Keys.Back || e.KeyCode == Keys.NumPad0 || e.KeyCode == Keys.Escape)
            {
                _menuOpen = false;
                PlayMenuSound("BACK");
                return;
            }

            if (e.KeyCode == Keys.Up || e.KeyCode == Keys.NumPad8)
            {
                _menuIndex = (_menuIndex - 1 + MenuItemCount) % MenuItemCount;
                PlayMenuSound("NAV_UP");
            }
            else if (e.KeyCode == Keys.Down || e.KeyCode == Keys.NumPad2)
            {
                _menuIndex = (_menuIndex + 1) % MenuItemCount;
                PlayMenuSound("NAV_DOWN");
            }
            else if (e.KeyCode == Keys.Enter || e.KeyCode == Keys.Return || e.KeyCode == Keys.NumPad5 ||
                     e.KeyCode == Keys.Right || e.KeyCode == Keys.NumPad6)
            {
                ActivateMenuItem(_menuIndex, 1);
                PlayMenuSound("SELECT");
            }
            else if (e.KeyCode == Keys.Left || e.KeyCode == Keys.NumPad4)
            {
                ActivateMenuItem(_menuIndex, -1);
                PlayMenuSound("NAV_LEFT");
            }
        }

        private void ActivateMenuItem(int index, int dir)
        {
            switch (index)
            {
                case 0:
                    _markersEnabled = !_markersEnabled;
                    break;
                case 1:
                    _visualMode = (_visualMode + dir + 5) % 5;
                    break;
                case 2:
                    _enemyColorIndex = (_enemyColorIndex + dir + 4) % 4;
                    break;
                case 3:
                    _enemyAlphaIndex = (_enemyAlphaIndex + dir + 4) % 4;
                    break;
                case 4:
                    _crosshairStyle = (_crosshairStyle + dir + 4) % 4;
                    break;
                case 5:
                    _crosshairSizeScale = Math.Max(0.5f, Math.Min(2.5f, (float)Math.Round(_crosshairSizeScale + dir * 0.25f, 2)));
                    break;
                case 6:
                    _crosshairThicknessScale = Math.Max(0.5f, Math.Min(2.5f, (float)Math.Round(_crosshairThicknessScale + dir * 0.25f, 2)));
                    break;
                case 7:
                    _godAndAmmoEnabled = !_godAndAmmoEnabled;
                    ApplyGodAndAmmoState(_godAndAmmoEnabled);
                    break;
                case 8:
                    _infiniteClipEnabled = !_infiniteClipEnabled;
                    Ped p = Game.Player != null ? Game.Player.Character : null;
                    if (p != null && p.Exists())
                    {
                        WEAPON._SET_PED_INFINITE_AMMO_CLIP(p.Handle, _infiniteClipEnabled);
                        if (_infiniteClipEnabled)
                            MaintainInfiniteClip(p);
                    }
                    break;
                case 9:
                    _horseStaminaEnabled = !_horseStaminaEnabled;
                    ApplyHorseStaminaState(true);
                    break;
                case 10:
                    _flyModeEnabled = !_flyModeEnabled;
                    if (!_flyModeEnabled)
                    {
                        RestoreFlyEntity();
                        RDR2.UI.Screen.DisplaySubtitle("[SadoMOD] Ucma Modu: KAPALI");
                    }
                    else
                    {
                        RDR2.UI.Screen.DisplaySubtitle("~COLOR_GREEN~[SadoMOD] Ucma Modu ACIK! WASD + Space (Yukari) + Ctrl/C (Asagi) + Shift (Hiz)");
                    }
                    break;
                case 11:
                    _flySpeedIndex = (_flySpeedIndex + dir + 4) % 4;
                    break;
                case 12:
                    if (dir > 0)
                        GiveAllWeapons();
                    break;
                case 13:
                    if (dir > 0)
                        RestorePlayerAndHorse();
                    break;
                case 14:
                    if (dir > 0)
                        TeleportOrSpawnHorse();
                    break;
                case 15:
                    _weatherIndex = (_weatherIndex + dir + 6) % 6;
                    ApplyWeatherPreset(_weatherIndex);
                    break;
                case 16:
                    _timePresetIndex = (_timePresetIndex + dir + 4) % 4;
                    ApplyTimePreset(_timePresetIndex);
                    break;
                case 17:
                    _neverWantedEnabled = !_neverWantedEnabled;
                    if (_neverWantedEnabled && Game.Player != null)
                    {
                        PLAYER.CLEAR_PLAYER_WANTED_LEVEL(Game.Player.Handle);
                        PLAYER.SET_MAX_WANTED_LEVEL(0);
                    }
                    else
                    {
                        PLAYER.SET_MAX_WANTED_LEVEL(5);
                    }
                    break;
                case 18:
                    if (dir > 0)
                        TeleportToWaypoint();
                    break;
            }
        }

        private void TeleportToWaypoint()
        {
            if (!MAP.IS_WAYPOINT_ACTIVE())
            {
                RDR2.UI.Screen.DisplaySubtitle("[SadoMOD] Haritada isaretli bir nokta yok!");
                return;
            }

            Vector3 wp = Function.Call<Vector3>(0x29B30D07C3F7873BUL);
            Ped player = Game.Player != null ? Game.Player.Character : null;
            if (player == null || !player.Exists())
                return;

            Entity target = player.IsOnMount && player.CurrentMount != null && player.CurrentMount.Exists()
                ? (Entity)player.CurrentMount
                : (Entity)player;

            target.PositionNoOffset = new Vector3(wp.X, wp.Y, 150.0f);
            RDR2.UI.Screen.DisplaySubtitle("~COLOR_GREEN~[SadoMOD] Harita isaretine isinlanildi!");
        }

        private void ApplyWeatherPreset(int index)
        {
            string[] weathers = new string[] { "SUNNY", "OVERCAST", "RAIN", "THUNDER", "FOG", "SNOW" };
            string w = weathers[Math.Max(0, Math.Min(weathers.Length - 1, index))];
            MISC.SET_WEATHER_TYPE(MISC.GET_HASH_KEY(w), true, true, false, 0.0f, false);
        }

        private void ApplyTimePreset(int index)
        {
            int[] hours = new int[] { 12, 18, 0, 7 };
            int[] mins = new int[] { 0, 30, 0, 0 };
            int idx = Math.Max(0, Math.Min(hours.Length - 1, index));
            CLOCK.SET_CLOCK_TIME(hours[idx], mins[idx], 0);
        }

        private void GiveAllWeapons()
        {
            Ped player = Game.Player != null ? Game.Player.Character : null;
            if (player == null || !player.Exists() || !player.IsAlive || player.Weapons == null)
                return;

            for (int i = 0; i < AllStoryWeapons.Length; i++)
            {
                uint wHash = (uint)AllStoryWeapons[i];
                if (!player.Weapons.HasWeapon(wHash))
                {
                    player.Weapons.Give(wHash, 999);
                }
                else
                {
                    WEAPON.SET_PED_AMMO(player.Handle, wHash, 999);
                }
            }

            if (_infiniteClipEnabled)
            {
                MaintainInfiniteClip(player);
            }

            RDR2.UI.Screen.DisplaySubtitle("~COLOR_GREEN~[SadoMOD] Tum Silahlar ve Mermiler Verildi!");
        }

        private void RestorePlayerAndHorse()
        {
            Player playerObj = Game.Player;
            Ped player = playerObj != null ? playerObj.Character : null;
            if (player == null || !player.Exists())
                return;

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

            RDR2.UI.Screen.DisplaySubtitle("~COLOR_GREEN~[SadoMOD] Can, Dead Eye ve At Yenilendi!");
        }

        private void TeleportOrSpawnHorse()
        {
            Player playerObj = Game.Player;
            Ped player = playerObj != null ? playerObj.Character : null;
            if (player == null || !player.Exists())
                return;

            if (player.IsOnMount)
            {
                RestorePlayerAndHorse();
                RDR2.UI.Screen.DisplaySubtitle("~COLOR_GREEN~[SadoMOD] Zaten Atin Ustundesin! At Yenilendi.");
                return;
            }

            Vector3 targetPos = ENTITY.GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(player.Handle, 0.0f, 2.8f, 0.5f);
            float groundZ = World.GetGroundZ(new Vector3(targetPos.X, targetPos.Y, targetPos.Z + 4.0f));
            if (groundZ > -500.0f && Math.Abs(groundZ - targetPos.Z) < 25.0f)
            {
                targetPos.Z = groundZ + 0.1f;
            }

            Ped horse = GetPlayerHorse(playerObj, player);
            if (horse == null || !horse.Exists() || !horse.IsAlive)
            {
                int ownedHandle = PLAYER.GET_MOUNT_OWNED_BY_PLAYER(playerObj.Handle);
                if (ownedHandle == 0 || !ENTITY.DOES_ENTITY_EXIST(ownedHandle))
                    ownedHandle = PLAYER._GET_ACTIVE_HORSE_FOR_PLAYER(playerObj.Handle);
                if (ownedHandle == 0 || !ENTITY.DOES_ENTITY_EXIST(ownedHandle))
                    ownedHandle = PLAYER._GET_SADDLE_HORSE_FOR_PLAYER(playerObj.Handle);
                if (ownedHandle == 0 || !ENTITY.DOES_ENTITY_EXIST(ownedHandle))
                    ownedHandle = PED._GET_LAST_MOUNT(player.Handle);

                if (ownedHandle != 0 && ENTITY.DOES_ENTITY_EXIST(ownedHandle) && !ENTITY.IS_ENTITY_DEAD(ownedHandle))
                {
                    horse = new Ped(ownedHandle);
                }
            }

            if (horse != null && horse.Exists() && horse.IsAlive)
            {
                ENTITY.FREEZE_ENTITY_POSITION(horse.Handle, false);
                ENTITY.SET_ENTITY_COLLISION(horse.Handle, true, true);
                TASK.CLEAR_PED_TASKS(horse.Handle, true, true);
                ENTITY.SET_ENTITY_COORDS_NO_OFFSET(horse.Handle, targetPos.X, targetPos.Y, targetPos.Z, true, true, true);
                ENTITY.SET_ENTITY_HEADING(horse.Handle, (player.Heading + 90.0f) % 360.0f);
                ApplyHorseStaminaState(true);
                RDR2.UI.Screen.DisplaySubtitle("~COLOR_GREEN~[SadoMOD] Atin Yanina Isinlandi!");
                return;
            }

            Ped spawned = World.CreatePed(PedHash.a_c_horse_turkoman_perlino, targetPos, (player.Heading + 90.0f) % 360.0f);
            if (spawned != null && spawned.Exists())
            {
                PED._SET_RANDOM_OUTFIT_VARIATION(spawned.Handle, true);
                PLAYER._SET_PLAYER_OWNS_MOUNT(playerObj.Handle, spawned.Handle);
                PLAYER._SET_PED_ACTIVE_PLAYER_HORSE(playerObj.Handle, spawned.Handle);
                PLAYER._SET_PED_AS_SADDLE_HORSE_FOR_PLAYER(playerObj.Handle, spawned.Handle);
                PED._SET_MOUNT_BONDING_LEVEL(spawned.Handle, 4);
                ApplyHorseStaminaState(true);
                RDR2.UI.Screen.DisplaySubtitle("~COLOR_GREEN~[SadoMOD] Yeni At Yanina Cagirildi!");
            }
        }

        private Ped GetPlayerHorse(Player playerObj, Ped player)
        {
            if (player != null && player.Exists() && player.IsOnMount)
            {
                Ped mount = player.CurrentMount;
                if (mount != null && mount.Exists())
                    return mount;
            }
            if (playerObj != null)
            {
                Ped activeHorse = playerObj.ActiveHorse;
                if (activeHorse != null && activeHorse.Exists())
                    return activeHorse;
            }
            return null;
        }

        private void ApplyHorseStaminaState(bool refreshVitals)
        {
            Player playerObj = Game.Player;
            Ped player = playerObj != null ? playerObj.Character : null;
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

            if (!_horseStaminaEnabled || horse == null || !horse.Exists())
                return;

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
                if (horse.IsAlive && horse.Health < horse.MaxHealth)
                {
                    horse.Health = horse.MaxHealth;
                }
            }
        }

        private void ApplyGodAndAmmoState(bool enable, bool refreshVitals = true)
        {
            Player playerObj = Game.Player;
            Ped player = playerObj != null ? playerObj.Character : null;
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
                if (enable && refreshVitals && player.IsAlive)
                {
                    if (player.Health < player.MaxHealth)
                        player.Health = player.MaxHealth;

                    ATTRIBUTE._SET_ATTRIBUTE_CORE_VALUE(player.Handle, 0, 100);
                    ATTRIBUTE._SET_ATTRIBUTE_CORE_VALUE(player.Handle, 1, 100);
                    ATTRIBUTE._SET_ATTRIBUTE_CORE_VALUE(player.Handle, 2, 100);
                    PED._RESTORE_PED_STAMINA(player.Handle, 100.0f);
                }

                WEAPON._SET_PED_INFINITE_AMMO_CLIP(player.Handle, _infiniteClipEnabled);
                Weapon cur = player.Weapons != null ? player.Weapons.Current : null;
                if (cur != null && cur.Hash != eWeapon.Unarmed)
                {
                    WEAPON.SET_PED_INFINITE_AMMO(player.Handle, enable, (uint)cur.Hash);
                }
            }
        }

        private void ApplyClipFill(Ped player, uint wHash, Weapon curWeapon)
        {
            if (wHash == 0 || wHash == (uint)eWeapon.Unarmed)
                return;

            int maxClip = WEAPON.GET_MAX_AMMO_IN_CLIP(player.Handle, wHash, true);
            if (maxClip <= 0)
            {
                maxClip = WEAPON.GET_WEAPON_CLIP_SIZE(wHash);
            }
            if (maxClip <= 0 && curWeapon != null)
            {
                maxClip = curWeapon.ClipSize;
            }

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
                {
                    WEAPON.SET_PED_AMMO_BY_TYPE(player.Handle, ammoType, 200);
                }
            }
            else if (WEAPON.GET_AMMO_IN_PED_WEAPON(player.Handle, wHash) < 50)
            {
                WEAPON.SET_PED_AMMO(player.Handle, wHash, 200);
            }
        }

        private void MaintainInfiniteClip(Ped player)
        {
            WEAPON._SET_PED_INFINITE_AMMO_CLIP(player.Handle, true);

            Weapon cur = player.Weapons != null ? player.Weapons.Current : null;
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
                        if (sideHash == activeHash || sideHash == heldHash)
                            continue;

                        if (player.Weapons.HasWeapon(sideHash))
                        {
                            ApplyClipFill(player, sideHash, null);
                        }
                    }
                }
            }
        }

        private void RestoreFlyEntity()
        {
            if (_lastFlyEntity != 0 && ENTITY.DOES_ENTITY_EXIST(_lastFlyEntity))
            {
                ENTITY.FREEZE_ENTITY_POSITION(_lastFlyEntity, false);
                ENTITY.SET_ENTITY_COLLISION(_lastFlyEntity, true, true);
                ENTITY.SET_ENTITY_VELOCITY(_lastFlyEntity, 0.0f, 0.0f, 0.0f);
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
            {
                target = player.CurrentMount.Handle;
            }

            if (_lastFlyEntity != 0 && _lastFlyEntity != target)
            {
                RestoreFlyEntity();
            }
            _lastFlyEntity = target;

            ENTITY.FREEZE_ENTITY_POSITION(target, true);
            ENTITY.SET_ENTITY_COLLISION(target, false, true);

            Game.DisableControlThisFrame(eInputType.Jump);
            Game.DisableControlThisFrame(eInputType.Duck);
            Game.DisableControlThisFrame(eInputType.HorseJump);

            if (_menuOpen)
                return;

            Vector3 camRot = CAM.GET_GAMEPLAY_CAM_ROT(2);
            const double degToRad = Math.PI / 180.0;
            double pitch = camRot.X * degToRad;
            double yaw = camRot.Z * degToRad;

            float fwdX = (float)(-Math.Sin(yaw) * Math.Cos(pitch));
            float fwdY = (float)(Math.Cos(yaw) * Math.Cos(pitch));
            float fwdZ = (float)(Math.Sin(pitch));

            float rightX = (float)(Math.Cos(yaw));
            float rightY = (float)(Math.Sin(yaw));

            float moveFwd = 0.0f;
            float moveRight = 0.0f;
            float moveUp = 0.0f;

            if (IsVkPressed((int)Keys.W) || Game.IsControlPressed(eInputType.MoveUpOnly))
                moveFwd += 1.0f;
            if (IsVkPressed((int)Keys.S) || Game.IsControlPressed(eInputType.MoveDownOnly))
                moveFwd -= 1.0f;
            if (IsVkPressed((int)Keys.D) || Game.IsControlPressed(eInputType.MoveRightOnly))
                moveRight += 1.0f;
            if (IsVkPressed((int)Keys.A) || Game.IsControlPressed(eInputType.MoveLeftOnly))
                moveRight -= 1.0f;
            if (IsVkPressed((int)Keys.Space) || Game.IsDisabledControlPressed(eInputType.Jump))
                moveUp += 1.0f;
            if (IsVkPressed(0xA2) || IsVkPressed((int)Keys.C) || Game.IsDisabledControlPressed(eInputType.Duck))
                moveUp -= 1.0f;

            float speed = FlySpeeds[(_flySpeedIndex >= 0 && _flySpeedIndex < 4) ? _flySpeedIndex : 1];
            if (IsVkPressed((int)Keys.ShiftKey) || IsVkPressed(0xA0))
                speed *= 2.5f;

            ENTITY.SET_ENTITY_HEADING(target, camRot.Z);

            if (moveFwd != 0.0f || moveRight != 0.0f || moveUp != 0.0f)
            {
                Vector3 pos = ENTITY.GET_ENTITY_COORDS(target, false, false);
                float step = speed * dt;
                float nx = pos.X + (fwdX * moveFwd + rightX * moveRight) * step;
                float ny = pos.Y + (fwdY * moveFwd + rightY * moveRight) * step;
                float nz = pos.Z + (fwdZ * moveFwd + moveUp) * step;
                ENTITY.SET_ENTITY_COORDS_NO_OFFSET(target, nx, ny, nz, true, true, true);
            }
        }

        private void OnTick(object sender, EventArgs e)
        {
            double elapsed = _frameTimer.Elapsed.TotalSeconds;
            _frameTimer.Restart();
            float dt = (float)Math.Max(0.001, Math.Min(0.05, elapsed));

            if (Game.IsPaused)
                return;

            Player playerObj = Game.Player;
            Ped player = playerObj != null ? playerObj.Character : null;
            if (player == null || !player.Exists())
                return;

            int now = Environment.TickCount;
            if (_initTick == 0)
                _initTick = now;

            if (!_welcomeShown && (now - _initTick) >= 1500)
            {
                _welcomeShown = true;
                RDR2.UI.Screen.DisplaySubtitle("~COLOR_GREEN~[SadoMOD RDR2] Aktif! Buyuk menuyu acmak icin F5 tusuna basin.");
            }

            if (_menuOpen)
            {
                Game.DisableControlThisFrame(eInputType.FrontendUp);
                Game.DisableControlThisFrame(eInputType.FrontendDown);
                Game.DisableControlThisFrame(eInputType.FrontendLeft);
                Game.DisableControlThisFrame(eInputType.FrontendRight);
                Game.DisableControlThisFrame(eInputType.FrontendAccept);
                Game.DisableControlThisFrame(eInputType.FrontendCancel);
            }

            bool refreshVitals = (now - _lastVitalsTick >= 250);
            if (refreshVitals)
                _lastVitalsTick = now;

            if (_godAndAmmoEnabled)
            {
                ApplyGodAndAmmoState(true, refreshVitals);
            }

            if (_neverWantedEnabled && playerObj != null)
            {
                PLAYER.CLEAR_PLAYER_WANTED_LEVEL(playerObj.Handle);
                PLAYER.SET_MAX_WANTED_LEVEL(0);
            }

            ApplyHorseStaminaState(refreshVitals);
            UpdateFlyMode(player, dt);

            if (!player.IsAlive)
            {
                DrawAccessibleMenu();
                return;
            }

            if (_infiniteClipEnabled)
            {
                MaintainInfiniteClip(player);
            }

            // 1. Yesil Crosshair (menu kapaliyken)
            if (!_menuOpen)
            {
                DrawGreenCrosshair(playerObj, player);
            }

            // 2. 3D Dusman Vucut Isaretcisi (menu kapaliyken - menu acikken titremeyi azaltir)
            if (_markersEnabled && !_menuOpen)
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
                    if (enemy == null || !enemy.Exists() || !enemy.IsAlive)
                        continue;

                    Vector3 pos = enemy.Position;
                    float dist = playerPos.DistanceTo(pos);
                    if (dist > MaxDistance)
                        continue;

                    DrawEnemyVisual(enemy, i, dist);
                }
            }

            // 3. Buyuk Yazili Yuksek Kontrastli Menu
            DrawAccessibleMenu();
        }

        private void DrawRectTopLeft(float xLeft, float yTop, float w, float h, int r, int g, int b, int a)
        {
            GRAPHICS.DRAW_RECT(xLeft + w * 0.5f, yTop + h * 0.5f, w, h, r, g, b, a, false, false);
        }

        private void DrawHudText(string text, float x, float y, float scale, int r, int g, int b, int a, bool centered)
        {
            Function.Call(0x4170B650590B3B00UL, 0.0f, scale);              // SET_TEXT_SCALE
            HUD._SET_TEXT_COLOR(r, g, b, a);                               // 0x50A41AD966910F03
            Function.Call(0xBE5261939FBECB8CUL, centered);                 // SET_TEXT_CENTRE
            Function.Call(0x1BE39DBAA7263CA5UL, 1, 0, 0, 0, 220);          // SET_TEXT_DROPSHADOW
            string varStr = MISC.VAR_STRING(10, "LITERAL_STRING", text);
            HUD._DISPLAY_TEXT(varStr, x, y);                               // 0xD79334A4BB99BAD1
        }

        private void GetMenuItemDisplay(int index, out string label, out string valText, out Color valColor)
        {
            Color green = Color.FromArgb(255, 0, 255, 95);
            Color red = Color.FromArgb(255, 255, 90, 90);
            Color cyan = Color.FromArgb(255, 120, 235, 255);
            Color gold = Color.FromArgb(255, 255, 230, 80);

            switch (index)
            {
                case 0:
                    label = "Dusman Isaretci";
                    valText = _markersEnabled ? "[Acik]" : "[Kapali]";
                    valColor = _markersEnabled ? green : red;
                    break;
                case 1:
                    label = "Dusman Gorunumu";
                    if (_visualMode == 0) valText = "< Insan Vucut >";
                    else if (_visualMode == 1) valText = "< Ince + Kafa >";
                    else if (_visualMode == 2) valText = "< Kirmizi Isik >";
                    else if (_visualMode == 3) valText = "< Silindir >";
                    else valText = "< Ince Kutu >";
                    valColor = cyan;
                    break;
                case 2:
                    label = "Dusman Rengi";
                    if (_enemyColorIndex == 0) valText = "< Kirmizi >";
                    else if (_enemyColorIndex == 1) valText = "< Mavi >";
                    else if (_enemyColorIndex == 2) valText = "< Yesil >";
                    else valText = "< Beyaz >";
                    valColor = cyan;
                    break;
                case 3:
                    label = "Dusman Dolgu";
                    if (_enemyAlphaIndex == 0) valText = "< Hafif >";
                    else if (_enemyAlphaIndex == 1) valText = "< Orta >";
                    else if (_enemyAlphaIndex == 2) valText = "< Yuksek >";
                    else valText = "< Tam >";
                    valColor = cyan;
                    break;
                case 4:
                    label = "Yesil Crosshair";
                    if (_crosshairStyle == 0) valText = "< Daire >";
                    else if (_crosshairStyle == 1) valText = "< Arti (+) >";
                    else if (_crosshairStyle == 2) valText = "< Daire + Arti >";
                    else valText = "< Kapali >";
                    valColor = cyan;
                    break;
                case 5:
                    label = "Crosshair Boyutu";
                    valText = string.Format("< {0:0.00}x >", _crosshairSizeScale);
                    valColor = cyan;
                    break;
                case 6:
                    label = "Crosshair Kalinligi";
                    valText = string.Format("< {0:0.00}x >", _crosshairThicknessScale);
                    valColor = cyan;
                    break;
                case 7:
                    label = "Olumsuzluk + Dead Eye";
                    valText = _godAndAmmoEnabled ? "[Acik]" : "[Kapali]";
                    valColor = _godAndAmmoEnabled ? green : red;
                    break;
                case 8:
                    label = "Sinirsiz Sarjor / Mermi";
                    valText = _infiniteClipEnabled ? "[Acik]" : "[Kapali]";
                    valColor = _infiniteClipEnabled ? green : red;
                    break;
                case 9:
                    label = "At Dayanikliligi + Koruma";
                    valText = _horseStaminaEnabled ? "[Acik]" : "[Kapali]";
                    valColor = _horseStaminaEnabled ? green : red;
                    break;
                case 10:
                    label = "Ucma Modu (Serbest)";
                    valText = _flyModeEnabled ? "[Acik]" : "[Kapali]";
                    valColor = _flyModeEnabled ? green : red;
                    break;
                case 11:
                    label = "Ucma Hizi";
                    if (_flySpeedIndex == 0) valText = "< Yavas >";
                    else if (_flySpeedIndex == 1) valText = "< Normal >";
                    else if (_flySpeedIndex == 2) valText = "< Hizli >";
                    else valText = "< Cok Hizli >";
                    valColor = cyan;
                    break;
                case 12:
                    label = "Tum Silahlari ve Mermi Ver";
                    valText = "[Uygula]";
                    valColor = gold;
                    break;
                case 13:
                    label = "Can + Dead Eye + At Yenile";
                    valText = "[Uygula]";
                    valColor = gold;
                    break;
                case 14:
                    label = "Atini Yanina Cagir (Isinla)";
                    valText = "[Uygula]";
                    valColor = gold;
                    break;
                case 15:
                    label = "Hava Durumu";
                    if (_weatherIndex == 0) valText = "< Gunesli >";
                    else if (_weatherIndex == 1) valText = "< Bulutlu >";
                    else if (_weatherIndex == 2) valText = "< Yagmurlu >";
                    else if (_weatherIndex == 3) valText = "< Firtinali >";
                    else if (_weatherIndex == 4) valText = "< Sisli >";
                    else valText = "< Karli >";
                    valColor = cyan;
                    break;
                case 16:
                    label = "Saat (Gunun Zamani)";
                    if (_timePresetIndex == 0) valText = "< Ogle (12:00) >";
                    else if (_timePresetIndex == 1) valText = "< Gun Batimi (18:30) >";
                    else if (_timePresetIndex == 2) valText = "< Gece (00:00) >";
                    else valText = "< Sabah (07:00) >";
                    valColor = cyan;
                    break;
                case 17:
                    label = "Polis Aranmasi Engelle";
                    valText = _neverWantedEnabled ? "[Acik]" : "[Kapali]";
                    valColor = _neverWantedEnabled ? green : red;
                    break;
                case 18:
                    label = "Harita Isaretine Isinlan";
                    valText = "[Uygula]";
                    valColor = gold;
                    break;
                default:
                    label = "";
                    valText = "";
                    valColor = Color.White;
                    break;
            }
        }

        private void DrawAccessibleMenu()
        {
            if (!_menuOpen)
                return;

            const float panelWidth = 0.58f;
            const float xLeft = 0.50f - (panelWidth * 0.5f);
            const float headerY = 0.05f;
            const float headerH = 0.068f;
            const float rowH = 0.039f;
            const float sepH = 0.002f;
            const float footerH = 0.054f;
            const float totalH = headerH + (rowH * MenuItemCount) + footerH;

            float aspect = RDR2.UI.Screen.AspectRatio;
            if (aspect < 0.5f || aspect > 4.0f)
                aspect = 16.0f / 9.0f;

            const float borderY = 0.0045f;
            float borderX = borderY / aspect;

            GRAPHICS.SET_SCRIPT_GFX_DRAW_ORDER(1);

            // 4 ayri kenar seridi (ic kisimla ust uste binmez, titreme yapmaz)
            DrawRectTopLeft(xLeft - borderX, headerY - borderY, panelWidth + borderX * 2.0f, borderY, 0, 255, 95, 255);
            DrawRectTopLeft(xLeft - borderX, headerY + totalH, panelWidth + borderX * 2.0f, borderY, 0, 255, 95, 255);
            DrawRectTopLeft(xLeft - borderX, headerY, borderX, totalH, 0, 255, 95, 255);
            DrawRectTopLeft(xLeft + panelWidth, headerY, borderX, totalH, 0, 255, 95, 255);

            // Baslik cubugu (buyuk yazi)
            DrawRectTopLeft(xLeft, headerY, panelWidth, headerH, 0, 120, 48, 250);

            // Satirlar (tek katman, ust uste binen dikdortgen yok)
            float y = headerY + headerH;
            for (int i = 0; i < MenuItemCount; i++)
            {
                bool selected = (i == _menuIndex);
                float bodyH = rowH - sepH;
                if (selected)
                {
                    DrawRectTopLeft(xLeft, y, panelWidth, bodyH, 255, 225, 0, 248);
                }
                else if ((i % 2) == 0)
                {
                    DrawRectTopLeft(xLeft, y, panelWidth, bodyH, 18, 22, 32, 238);
                }
                else
                {
                    DrawRectTopLeft(xLeft, y, panelWidth, bodyH, 26, 32, 46, 238);
                }

                DrawRectTopLeft(xLeft, y + bodyH, panelWidth, sepH, 60, 80, 100, 210);
                y += rowH;
            }

            // Alt bilgi cubugu
            DrawRectTopLeft(xLeft, y, panelWidth, footerH, 10, 14, 22, 248);

            // Yazilari ust katmanda (order 4) ciz - arka planla cakismaz ve titremez
            GRAPHICS.SET_SCRIPT_GFX_DRAW_ORDER(4);
            DrawHudText("SADOMOD RDR2", 0.50f, headerY + 0.017f, 0.65f, 255, 255, 255, 255, true);

            y = headerY + headerH;
            for (int i = 0; i < MenuItemCount; i++)
            {
                bool selected = (i == _menuIndex);
                string label;
                string valText;
                Color valColor;
                GetMenuItemDisplay(i, out label, out valText, out valColor);

                float textY = y + 0.011f;
                if (selected)
                {
                    DrawHudText("> " + label, xLeft + 0.022f, textY, 0.48f, 0, 0, 0, 255, false);
                    DrawHudText(valText, xLeft + 0.44f, textY, 0.48f, 0, 0, 0, 255, false);
                }
                else
                {
                    DrawHudText(label, xLeft + 0.022f, textY, 0.48f, 255, 255, 255, 255, false);
                    DrawHudText(valText, xLeft + 0.44f, textY, 0.48f, valColor.R, valColor.G, valColor.B, 255, false);
                }

                y += rowH;
            }

            DrawHudText("Yukari/Asagi: Sec  |  Enter / Sag-Sol: Degistir  |  F5 / Backspace: Kapat",
                0.50f, y + 0.014f, 0.38f, 235, 245, 255, 255, true);
        }

        private bool IsHoldingWeaponOrAiming(Player playerObj, Ped player)
        {
            if (playerObj.IsAiming || playerObj.IsTargettingAnything || playerObj.IsFreeFocusing)
                return true;

            if (WEAPON.IS_PED_WEAPON_READY_TO_SHOOT(player.Handle))
                return true;

            if (WEAPON.GET_CURRENT_PED_WEAPON_ENTITY_INDEX(player.Handle, 0) != 0)
                return true;

            Weapon cur = player.Weapons != null ? player.Weapons.Current : null;
            if (cur != null && cur.Hash != eWeapon.Unarmed && !cur.IsMelee)
                return true;

            return false;
        }

        private void DrawRectNorm(float x, float y, float w, float h, int r, int g, int b, int a)
        {
            GRAPHICS.DRAW_RECT(x, y, w, h, r, g, b, a, false, false);
        }

        private void DrawOutlinedRect(float x, float y, float w, float h, float aspect, int r, int g, int b, int a)
        {
            DrawRectNorm(x, y, w, h, r, g, b, a);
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

        private void DrawPlusLines(float gapY, float lenY, float thickY, float aspect, int r, int g, int b, int a)
        {
            float halfLenY = lenY * 0.5f;
            float offsetY = gapY + halfLenY;
            float offsetX = offsetY / aspect;

            DrawOutlinedRect(0.5f, 0.5f - offsetY, thickY / aspect, lenY, aspect, r, g, b, a);
            DrawOutlinedRect(0.5f, 0.5f + offsetY, thickY / aspect, lenY, aspect, r, g, b, a);
            DrawOutlinedRect(0.5f - offsetX, 0.5f, lenY / aspect, thickY, aspect, r, g, b, a);
            DrawOutlinedRect(0.5f + offsetX, 0.5f, lenY / aspect, thickY, aspect, r, g, b, a);
        }

        private void DrawGreenCrosshair(Player playerObj, Ped player)
        {
            if (_crosshairStyle == 3)
                return;

            if (!IsHoldingWeaponOrAiming(playerObj, player))
                return;

            float aspect = 16.0f / 9.0f;
            if (RDR2.UI.Screen.Resolution.Height > 0)
                aspect = (float)RDR2.UI.Screen.Resolution.Width / (float)RDR2.UI.Screen.Resolution.Height;
            if (aspect < 0.5f || aspect > 4.0f)
                aspect = 16.0f / 9.0f;

            int r = 0;
            int g = 255;
            int b = 65;
            int a = 255;
            float sz = _crosshairSizeScale;
            float th = _crosshairThicknessScale;

            if (_crosshairStyle == 0)
            {
                DrawRing(0.024f * sz, 0.0042f * th, aspect, r, g, b, a);
            }
            else if (_crosshairStyle == 1)
            {
                DrawPlusLines(0.0085f * sz, 0.019f * sz, 0.0042f * th, aspect, r, g, b, a);
            }
            else if (_crosshairStyle == 2)
            {
                DrawRing(0.022f * sz, 0.0038f * th, aspect, r, g, b, a);
                DrawPlusLines(0.022f * sz, 0.014f * sz, 0.0038f * th, aspect, r, g, b, a);
            }
        }

        private void ScanEnemies(Ped player)
        {
            _cachedEnemies.Clear();

            Ped[] allPeds = World.GetAllPeds();
            if (allPeds == null)
                return;

            Vector3 playerPos = player.Position;
            int playerId = PLAYER.PLAYER_ID();

            for (int i = 0; i < allPeds.Length; i++)
            {
                Ped ped = allPeds[i];
                if (ped == null || !ped.Exists() || !ped.IsAlive)
                    continue;

                if (ped.IsPlayer || !ped.IsHuman)
                    continue;

                if (playerPos.DistanceTo(ped.Position) > MaxDistance)
                    continue;

                if (IsHostileEnemy(ped, player))
                {
                    _cachedEnemies.Add(ped);

                    try
                    {
                        if (!PLAYER._IS_EAGLE_EYE_REGISTERED_FOR_ENTITY(playerId, ped.Handle))
                        {
                            PLAYER._REGISTER_EAGLE_EYE_FOR_ENTITY(playerId, ped.Handle, false);
                        }
                        PLAYER.EAGLE_EYE_SET_CUSTOM_ENTITY_TINT(ped.Handle, 255, 15, 15);
                    }
                    catch
                    {
                    }
                }
            }

            _cachedEnemies.Sort(delegate(Ped a, Ped b)
            {
                float da = playerPos.DistanceToSquared(a.Position);
                float db = playerPos.DistanceToSquared(b.Position);
                return da.CompareTo(db);
            });
        }

        private bool IsHostileEnemy(Ped ped, Ped player)
        {
            if (ped.IsInCombatAgainst(player))
                return true;

            eRelationshipType rel = ped.GetRelationshipWithPed(player);
            if (rel == eRelationshipType.Hate || rel == eRelationshipType.Wanted)
                return true;

            if ((ped.IsInCombat || ped.IsShooting) &&
                rel != eRelationshipType.Respect &&
                rel != eRelationshipType.Like)
                return true;

            return false;
        }

        private Vector3 GetBonePosSafe(Ped enemy, BoneID bone, Vector3 fallbackPos)
        {
            Vector3 p = PED.GET_PED_BONE_COORDS(enemy.Handle, (int)bone, 0.0f, 0.0f, 0.0f);
            if (p == Vector3.Zero || p.DistanceTo(fallbackPos) > 2.2f)
                return fallbackPos;
            return p;
        }

        private Vector3 LerpVec(Vector3 a, Vector3 b, float t)
        {
            return new Vector3(
                a.X + (b.X - a.X) * t,
                a.Y + (b.Y - a.Y) * t,
                a.Z + (b.Z - a.Z) * t
            );
        }

        private void DrawBodyPart(Vector3 pos, float sx, float sy, float sz, Color color)
        {
            World.DrawMarker(
                MarkerType.Sphere,
                pos,
                Vector3.Zero,
                Vector3.Zero,
                new Vector3(sx, sy, sz),
                color,
                false,
                false,
                false,
                null,
                null,
                false
            );
        }

        private void DrawEnemyVisual(Ped enemy, int rankIndex, float dist)
        {
            Vector3 basePos = enemy.Position;

            if (_visualMode == 3)
            {
                DrawEnemyCylinderLegacy(basePos);
                return;
            }

            Vector3 head = GetBonePosSafe(enemy, BoneID.ID_SKEL_HEAD, new Vector3(basePos.X, basePos.Y, basePos.Z + 0.68f));
            head = new Vector3(head.X, head.Y, head.Z + 0.06f);
            Vector3 chest = GetBonePosSafe(enemy, BoneID.ID_SKEL_SPINE3, new Vector3(basePos.X, basePos.Y, basePos.Z + 0.35f));

            int er = 255, eg = 15, eb = 15;
            if (_enemyColorIndex == 1) { er = 30; eg = 140; eb = 255; }
            else if (_enemyColorIndex == 2) { er = 20; eg = 255; eb = 80; }
            else if (_enemyColorIndex == 3) { er = 255; eg = 255; eb = 255; }

            if (_visualMode == 4)
            {
                Vector3 topW = new Vector3(basePos.X, basePos.Y, basePos.Z + 0.95f);
                Vector3 botW = new Vector3(basePos.X, basePos.Y, basePos.Z - 0.95f);
                PointF topS = RDR2.UI.Screen.WorldToScreen(topW);
                PointF botS = RDR2.UI.Screen.WorldToScreen(botW);
                if (topS.X > 0.0f && topS.X < 1.0f && botS.X > 0.0f && botS.X < 1.0f &&
                    topS.Y > 0.0f && topS.Y < 1.0f && botS.Y > 0.0f && botS.Y < 1.0f)
                {
                    float aspect = 16.0f / 9.0f;
                    if (RDR2.UI.Screen.Resolution.Height > 0)
                        aspect = (float)RDR2.UI.Screen.Resolution.Width / (float)RDR2.UI.Screen.Resolution.Height;
                    float bh = Math.Max(0.025f, Math.Abs(botS.Y - topS.Y));
                    float bw = (bh * 0.48f) / aspect;
                    float cx = (topS.X + botS.X) * 0.5f;
                    float cy = (topS.Y + botS.Y) * 0.5f;
                    float thY = 0.0022f;
                    float thX = thY / aspect;
                    DrawRectNorm(cx, cy - bh * 0.5f, bw, thY, er, eg, eb, 235);
                    DrawRectNorm(cx, cy + bh * 0.5f, bw, thY, er, eg, eb, 235);
                    DrawRectNorm(cx - bw * 0.5f, cy, thX, bh, er, eg, eb, 235);
                    DrawRectNorm(cx + bw * 0.5f, cy, thX, bh, er, eg, eb, 235);
                }
                return;
            }

            if (_visualMode == 2)
            {
                World.DrawLight(chest, Color.FromArgb(255, er, eg, eb), 4.2f, 20.0f);
                World.DrawLight(head, Color.FromArgb(255, er, eg, eb), 2.2f, 14.0f);
                DrawBodyPart(head, 0.22f, 0.22f, 0.24f, Color.FromArgb(165, er, eg, eb));
                return;
            }

            float s = (_visualMode == 1) ? 0.80f : 1.0f;
            int[] bodyAlphas = new int[] { 55, 95, 140, 190 };
            int[] headAlphas = new int[] { 80, 130, 175, 220 };
            int bAlpha = (_visualMode == 1) ? Math.Min(90, bodyAlphas[_enemyAlphaIndex]) : bodyAlphas[_enemyAlphaIndex];
            int hAlpha = headAlphas[_enemyAlphaIndex];
            Color bodyColor = Color.FromArgb(bAlpha, er, eg, eb);
            Color headColor = Color.FromArgb(hAlpha, er, eg, eb);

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
                Vector3 lFore = GetBonePosSafe(enemy, BoneID.ID_SKEL_L_FOREARM, chest);
                Vector3 rFore = GetBonePosSafe(enemy, BoneID.ID_SKEL_R_FOREARM, chest);
                Vector3 lCalf = GetBonePosSafe(enemy, BoneID.ID_SKEL_L_CALF, pelvis);
                Vector3 rCalf = GetBonePosSafe(enemy, BoneID.ID_SKEL_R_CALF, pelvis);

                DrawBodyPart(head, 0.24f * s, 0.24f * s, 0.25f * s, headColor);
                DrawBodyPart(chest, 0.38f * s, 0.32f * s, 0.36f * s, bodyColor);
                DrawBodyPart(pelvis, 0.34f * s, 0.28f * s, 0.32f * s, bodyColor);
                DrawBodyPart(lFore, 0.18f * s, 0.18f * s, 0.18f * s, bodyColor);
                DrawBodyPart(rFore, 0.18f * s, 0.18f * s, 0.18f * s, bodyColor);
                DrawBodyPart(lCalf, 0.20f * s, 0.20f * s, 0.20f * s, bodyColor);
                DrawBodyPart(rCalf, 0.20f * s, 0.20f * s, 0.20f * s, bodyColor);
                World.DrawLight(chest, Color.FromArgb(255, er, eg, eb), 3.8f, 14.0f);
                return;
            }

            // Yakin mesafe: tam eklemli insan vucut silueti
            Vector3 spine1 = GetBonePosSafe(enemy, BoneID.ID_SKEL_SPINE1, LerpVec(pelvis, chest, 0.45f));

            Vector3 lUpper = GetBonePosSafe(enemy, BoneID.ID_SKEL_L_UPPERARM, chest);
            Vector3 lForearm = GetBonePosSafe(enemy, BoneID.ID_SKEL_L_FOREARM, lUpper);
            Vector3 lHand = GetBonePosSafe(enemy, BoneID.ID_SKEL_L_HAND, lForearm);

            Vector3 rUpper = GetBonePosSafe(enemy, BoneID.ID_SKEL_R_UPPERARM, chest);
            Vector3 rForearm = GetBonePosSafe(enemy, BoneID.ID_SKEL_R_FOREARM, rUpper);
            Vector3 rHand = GetBonePosSafe(enemy, BoneID.ID_SKEL_R_HAND, rForearm);

            Vector3 lThigh = GetBonePosSafe(enemy, BoneID.ID_SKEL_L_THIGH, pelvis);
            Vector3 lCalfClose = GetBonePosSafe(enemy, BoneID.ID_SKEL_L_CALF, lThigh);
            Vector3 lFoot = GetBonePosSafe(enemy, BoneID.ID_SKEL_L_FOOT, lCalfClose);

            Vector3 rThigh = GetBonePosSafe(enemy, BoneID.ID_SKEL_R_THIGH, pelvis);
            Vector3 rCalfClose = GetBonePosSafe(enemy, BoneID.ID_SKEL_R_CALF, rThigh);
            Vector3 rFoot = GetBonePosSafe(enemy, BoneID.ID_SKEL_R_FOOT, rCalfClose);

            // Kafa
            DrawBodyPart(head, 0.21f * s, 0.21f * s, 0.23f * s, headColor);

            // Govde (gogus, bel, kalca)
            DrawBodyPart(chest, 0.36f * s, 0.28f * s, 0.30f * s, bodyColor);
            DrawBodyPart(spine1, 0.31f * s, 0.25f * s, 0.28f * s, bodyColor);
            DrawBodyPart(pelvis, 0.32f * s, 0.25f * s, 0.25f * s, bodyColor);

            // Sol kol
            DrawBodyPart(lUpper, 0.16f * s, 0.16f * s, 0.16f * s, bodyColor);
            if (dist <= 35.0f)
                DrawBodyPart(LerpVec(lUpper, lForearm, 0.5f), 0.145f * s, 0.145f * s, 0.145f * s, bodyColor);
            DrawBodyPart(lForearm, 0.14f * s, 0.14f * s, 0.14f * s, bodyColor);
            DrawBodyPart(LerpVec(lForearm, lHand, 0.55f), 0.12f * s, 0.12f * s, 0.12f * s, bodyColor);

            // Sag kol
            DrawBodyPart(rUpper, 0.16f * s, 0.16f * s, 0.16f * s, bodyColor);
            if (dist <= 35.0f)
                DrawBodyPart(LerpVec(rUpper, rForearm, 0.5f), 0.145f * s, 0.145f * s, 0.145f * s, bodyColor);
            DrawBodyPart(rForearm, 0.14f * s, 0.14f * s, 0.14f * s, bodyColor);
            DrawBodyPart(LerpVec(rForearm, rHand, 0.55f), 0.12f * s, 0.12f * s, 0.12f * s, bodyColor);

            // Sol bacak
            DrawBodyPart(LerpVec(lThigh, lCalfClose, 0.38f), 0.19f * s, 0.19f * s, 0.21f * s, bodyColor);
            DrawBodyPart(lCalfClose, 0.16f * s, 0.16f * s, 0.18f * s, bodyColor);
            DrawBodyPart(LerpVec(lCalfClose, lFoot, 0.52f), 0.14f * s, 0.14f * s, 0.17f * s, bodyColor);
            if (dist <= 35.0f)
                DrawBodyPart(lFoot, 0.13f * s, 0.13f * s, 0.11f * s, bodyColor);

            // Sag bacak
            DrawBodyPart(LerpVec(rThigh, rCalfClose, 0.38f), 0.19f * s, 0.19f * s, 0.21f * s, bodyColor);
            DrawBodyPart(rCalfClose, 0.16f * s, 0.16f * s, 0.18f * s, bodyColor);
            DrawBodyPart(LerpVec(rCalfClose, rFoot, 0.52f), 0.14f * s, 0.14f * s, 0.17f * s, bodyColor);
            if (dist <= 35.0f)
                DrawBodyPart(rFoot, 0.13f * s, 0.13f * s, 0.11f * s, bodyColor);

            World.DrawLight(chest, Color.FromArgb(255, 255, 15, 15), 3.8f, 14.0f);
        }

        private void DrawEnemyCylinderLegacy(Vector3 basePos)
        {
            Vector3 cylPos = new Vector3(basePos.X, basePos.Y, basePos.Z - 0.95f);
            World.DrawMarker(
                MarkerType.Cylinder,
                cylPos,
                Vector3.Zero,
                Vector3.Zero,
                new Vector3(0.80f, 0.80f, 1.95f),
                Color.FromArgb(195, 255, 10, 10),
                false,
                false,
                false,
                null,
                null,
                false
            );

            Vector3 lightPos = new Vector3(basePos.X, basePos.Y, basePos.Z + 0.5f);
            World.DrawLight(lightPos, Color.FromArgb(255, 255, 15, 15), 4.5f, 12.0f);
        }
    }
}
