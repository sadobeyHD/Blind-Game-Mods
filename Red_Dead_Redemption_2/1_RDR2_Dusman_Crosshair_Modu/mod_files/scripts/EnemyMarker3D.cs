using System;
using System.Collections.Generic;
using System.Drawing;
using System.Windows.Forms;
using RDR2;
using RDR2.Math;
using RDR2.Native;
using RDR2.UI;

namespace EnemyMarker3DMod
{
    /// <summary>
    /// Red Dead Redemption 2 - Erisilebilirlik + Olumsuzluk + Sinirsiz Mermi + Tum Silahlar Modu
    ///
    /// Tuslar:
    /// F6  : 3D Kirmizi Dusman Isaretci Ac / Kapat
    /// F7  : Olumsuzluk + Sinirsiz Mermi Ac / Kapat (Acikken otomatik aktif)
    /// F9  : Kirmizi Silindir Boyut Modu (Normal -> Buyuk -> Ince)
    /// F10 : Yesil Crosshair Cesidi (1: Daire -> 2: Arti -> 3: Daire+Arti -> Kapali)
    /// F11 : Tum Silahlari ve Mermileri Ver
    /// </summary>
    public class EnemyMarker3D : Script
    {
        private bool _markersEnabled = true;
        private bool _godAndAmmoEnabled = true;
        private int _visualMode = 0;     // 0 = Normal (Parlak), 1 = Buyuk / Cok Parlak, 2 = Ince / Hafif
        private int _crosshairStyle = 0; // 0 = Yesil Daire, 1 = Yesil Arti (+), 2 = Daire + Arti, 3 = Kapali

        private const float MaxDistance = 150.0f;
        private const int ScanIntervalMs = 150;
        private const int CircleSegments = 48;

        private int _lastScanTick = 0;
        private readonly List<Ped> _cachedEnemies = new List<Ped>();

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

        public EnemyMarker3D()
        {
            Interval = 0;
            Tick += OnTick;
            KeyDown += OnKeyDown;
        }

        private void OnKeyDown(object sender, KeyEventArgs e)
        {
            if (e.KeyCode == Keys.F6)
            {
                _markersEnabled = !_markersEnabled;
                RDR2.UI.Screen.DisplaySubtitle(_markersEnabled
                    ? "~COLOR_RED~Dusman 3D Isaretci: ACIK"
                    : "Dusman 3D Isaretci: KAPALI");
            }
            else if (e.KeyCode == Keys.F7)
            {
                _godAndAmmoEnabled = !_godAndAmmoEnabled;
                ApplyGodAndAmmoState(_godAndAmmoEnabled);
                RDR2.UI.Screen.DisplaySubtitle(_godAndAmmoEnabled
                    ? "~COLOR_GREEN~Olumsuzluk + Sinirsiz Mermi: ACIK"
                    : "Olumsuzluk + Sinirsiz Mermi: KAPALI");
            }
            else if (e.KeyCode == Keys.F9)
            {
                _visualMode = (_visualMode + 1) % 3;
                if (_visualMode == 0)
                    RDR2.UI.Screen.DisplaySubtitle("~COLOR_RED~Isaretci Modu: Normal (Parlak)");
                else if (_visualMode == 1)
                    RDR2.UI.Screen.DisplaySubtitle("~COLOR_RED~Isaretci Modu: Buyuk / Cok Parlak");
                else
                    RDR2.UI.Screen.DisplaySubtitle("~COLOR_RED~Isaretci Modu: Ince / Hafif");
            }
            else if (e.KeyCode == Keys.F10)
            {
                _crosshairStyle = (_crosshairStyle + 1) % 4;
                if (_crosshairStyle == 0)
                    RDR2.UI.Screen.DisplaySubtitle("~COLOR_GREEN~Yesil Crosshair 1: Daire");
                else if (_crosshairStyle == 1)
                    RDR2.UI.Screen.DisplaySubtitle("~COLOR_GREEN~Yesil Crosshair 2: Arti (+)");
                else if (_crosshairStyle == 2)
                    RDR2.UI.Screen.DisplaySubtitle("~COLOR_GREEN~Yesil Crosshair 3: Daire + Arti");
                else
                    RDR2.UI.Screen.DisplaySubtitle("Yesil Crosshair: KAPALI");
            }
            else if (e.KeyCode == Keys.F11)
            {
                GiveAllWeapons();
            }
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

            RDR2.UI.Screen.DisplaySubtitle("~COLOR_GREEN~Tum Silahlar ve Mermiler Verildi!");
        }

        private void ApplyGodAndAmmoState(bool enable)
        {
            Player playerObj = Game.Player;
            Ped player = playerObj != null ? playerObj.Character : null;
            if (playerObj != null)
            {
                playerObj.Invincible = enable;
            }
            if (player != null && player.Exists())
            {
                player.IsInvincible = enable;
                player.CanBeDamaged = !enable;
                if (enable && player.IsAlive && player.Health < player.MaxHealth)
                {
                    player.Health = player.MaxHealth;
                }

                // Sinirsiz mermi + sarjor degistirmeme
                WEAPON._SET_PED_INFINITE_AMMO_CLIP(player.Handle, enable);
                Weapon cur = player.Weapons != null ? player.Weapons.Current : null;
                if (cur != null && cur.Hash != eWeapon.Unarmed)
                {
                    WEAPON.SET_PED_INFINITE_AMMO(player.Handle, enable, (uint)cur.Hash);
                    if (enable)
                    {
                        WEAPON._REFILL_AMMO_IN_CURRENT_PED_WEAPON(player.Handle);
                    }
                }
            }
        }

        private void OnTick(object sender, EventArgs e)
        {
            if (Game.IsPaused)
                return;

            Player playerObj = Game.Player;
            Ped player = playerObj != null ? playerObj.Character : null;
            if (player == null || !player.Exists())
                return;

            if (_godAndAmmoEnabled)
            {
                ApplyGodAndAmmoState(true);
            }

            if (!player.IsAlive)
                return;

            // 1. Yesil Crosshair (ele silah alinca veya nisan alinca aninda cikar)
            DrawGreenCrosshair(playerObj, player);

            // 2. 3D Kirmizi Dusman Isaretci
            if (!_markersEnabled)
                return;

            int now = Environment.TickCount;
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
                if (playerPos.DistanceTo(pos) > MaxDistance)
                    continue;

                DrawEnemy3DMarker(pos);
            }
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
            float padY = 0.0018f;
            float padX = padY / aspect;
            DrawRectNorm(x, y, w + padX, h + padY, 0, 0, 0, 210);
            DrawRectNorm(x, y, w, h, r, g, b, a);
        }

        private void DrawRing(float radiusY, float thicknessY, float aspect, int r, int g, int b, int a)
        {
            float padY = 0.0018f;

            for (int i = 0; i < CircleSegments; i++)
            {
                double angle = (Math.PI * 2.0 * i) / CircleSegments;
                float cx = 0.5f + (float)(Math.Cos(angle) * radiusY / aspect);
                float cy = 0.5f + (float)(Math.Sin(angle) * radiusY);
                DrawRectNorm(cx, cy, (thicknessY + padY) / aspect, thicknessY + padY, 0, 0, 0, 210);
            }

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

            float aspect = RDR2.UI.Screen.AspectRatio;
            if (aspect < 0.5f || aspect > 4.0f)
                aspect = 16.0f / 9.0f;

            int r = 0;
            int g = 255;
            int b = 65;
            int a = 255;

            if (_crosshairStyle == 0)
            {
                DrawRing(0.024f, 0.0042f, aspect, r, g, b, a);
            }
            else if (_crosshairStyle == 1)
            {
                DrawPlusLines(0.0085f, 0.019f, 0.0042f, aspect, r, g, b, a);
            }
            else if (_crosshairStyle == 2)
            {
                DrawRing(0.022f, 0.0038f, aspect, r, g, b, a);
                DrawPlusLines(0.022f, 0.014f, 0.0038f, aspect, r, g, b, a);
            }
        }

        private void ScanEnemies(Ped player)
        {
            _cachedEnemies.Clear();

            Ped[] allPeds = World.GetAllPeds();
            if (allPeds == null)
                return;

            Vector3 playerPos = player.Position;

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
                }
            }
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

        private void DrawEnemy3DMarker(Vector3 basePos)
        {
            float cylWidth;
            float cylHeight;
            int cylAlpha;

            if (_visualMode == 1)
            {
                cylWidth = 1.05f;
                cylHeight = 2.15f;
                cylAlpha = 235;
            }
            else if (_visualMode == 2)
            {
                cylWidth = 0.60f;
                cylHeight = 1.85f;
                cylAlpha = 135;
            }
            else
            {
                cylWidth = 0.80f;
                cylHeight = 1.95f;
                cylAlpha = 195;
            }

            Vector3 cylPos = new Vector3(basePos.X, basePos.Y, basePos.Z - 0.95f);
            World.DrawMarker(
                MarkerType.Cylinder,
                cylPos,
                Vector3.Zero,
                Vector3.Zero,
                new Vector3(cylWidth, cylWidth, cylHeight),
                Color.FromArgb(cylAlpha, 255, 10, 10),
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
