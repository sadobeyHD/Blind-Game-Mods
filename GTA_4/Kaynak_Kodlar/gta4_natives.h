#pragma once
#include <cstdint>
#include <cstring>
#include <windows.h>

namespace gta4
{
    using Any = int32_t;
    using Player = int32_t;
    using Ped = int32_t;
    using Vehicle = int32_t;
    using Car = int32_t;
    using Camera = int32_t;
    using Group = int32_t;
    using Object = int32_t;

    struct Vector3
    {
        float x;
        float y;
        float z;
    };

    struct Vector4
    {
        float x;
        float y;
        float z;
        float w;
    };

    // RAGE 32-bit scrNativeCallContext (matches GTA IV 1.0.7.0 - 1.2.0.59)
    class NativeContext
    {
    protected:
        void* m_pReturn;
        uint32_t m_nArgCount;
        void* m_pArgs;
        uint32_t m_nDataCount;
        Vector3* m_pOriginalData[4];
        Vector4  m_TemporaryData[4];

    private:
        enum
        {
            MaxNativeParams = 16,
            ArgSize = 4
        };
        uint8_t m_TempStack[MaxNativeParams * ArgSize];

    public:
        inline NativeContext()
        {
            m_pReturn = &m_TempStack[0];
            m_nArgCount = 0;
            m_pArgs = &m_TempStack[0];
            m_nDataCount = 0;
            std::memset(m_TempStack, 0, sizeof(m_TempStack));
        }

        template <typename T>
        inline void Push(T value)
        {
            static_assert(sizeof(T) <= ArgSize, "Argument size must be <= 4 bytes on 32-bit");
            if (m_nArgCount >= MaxNativeParams)
                return;
            uint32_t* slot = reinterpret_cast<uint32_t*>(m_TempStack + ArgSize * m_nArgCount);
            *slot = 0;
            *reinterpret_cast<T*>(slot) = value;
            m_nArgCount++;
        }

        template <typename T>
        inline T GetResult()
        {
            return *reinterpret_cast<T*>(m_TempStack);
        }

        inline void SyncResults()
        {
            while (m_nDataCount > 0)
            {
                m_nDataCount--;
                if (m_pOriginalData[m_nDataCount])
                {
                    m_pOriginalData[m_nDataCount]->x = m_TemporaryData[m_nDataCount].x;
                    m_pOriginalData[m_nDataCount]->y = m_TemporaryData[m_nDataCount].y;
                    m_pOriginalData[m_nDataCount]->z = m_TemporaryData[m_nDataCount].z;
                }
            }
        }
    };

    // rage::fwBasePool (32-bit)
    struct fwBasePool
    {
        uint8_t* m_aStorage;
        uint8_t* m_aFlags;
        int32_t  m_nSize;
        int32_t  m_nStorageSize;
        int32_t  m_nFirstFreeIndex;
        int32_t  m_numSlotsUsed;

        inline bool GetIsFree(int32_t index) const
        {
            return (m_aFlags[index] & 0x80) != 0;
        }

        inline int32_t GetHandle(int32_t index) const
        {
            return static_cast<int32_t>(m_aFlags[index]) + (index << 8);
        }
    };

    // Global engine pointers resolved at runtime
    inline void* (__stdcall* g_GetNativeAddress)(uint32_t hash) = nullptr;
    inline uint32_t* g_NativeTableSize = nullptr;
    inline uint32_t** g_NativeTable = nullptr;
    inline void** g_CurrentScriptThread = nullptr;
    inline fwBasePool** g_PedPool = nullptr;
    inline int32_t* g_CurrentEpisode = nullptr;

    typedef void(__cdecl* NativeHandler)(NativeContext*);

    inline NativeHandler ResolveNative(uint32_t hash)
    {
        if (hash == 0)
            return nullptr;

        if (g_GetNativeAddress)
            return reinterpret_cast<NativeHandler>(g_GetNativeAddress(hash));

        if (!g_NativeTableSize || !g_NativeTable)
            return nullptr;

        uint32_t size = *g_NativeTableSize;
        uint32_t* table = *g_NativeTable;
        if (size == 0 || !table)
            return nullptr;

        uint32_t idx = hash % size;
        uint32_t tmp = hash;
        uint32_t curHash = table[2 * idx];

        if (curHash != hash)
        {
            uint32_t guard = 0;
            while (curHash && guard < size)
            {
                tmp = (tmp >> 1) + 1;
                idx = (tmp + idx) % size;
                curHash = table[2 * idx];
                if (curHash == hash)
                    break;
                guard++;
            }
        }

        if (curHash != hash)
            return nullptr;

        return reinterpret_cast<NativeHandler>(table[2 * idx + 1]);
    }

    template <uint32_t Hash, typename R, typename... Args>
    inline R Invoke(Args... args)
    {
        static NativeHandler cached = nullptr;
        if (!cached)
            cached = ResolveNative(Hash);

        if (!cached)
        {
            if constexpr (!std::is_void_v<R>)
                return R{};
            else
                return;
        }

        NativeContext ctx;
        (ctx.Push(args), ...);
        cached(&ctx);
        ctx.SyncResults();

        if constexpr (!std::is_void_v<R>)
            return ctx.GetResult<R>();
    }

    // ---- GTA IV Weapon Enum (matches WeaponInfo.xml / script engine) ----
    enum eWeaponType : uint32_t
    {
        WEAPON_UNARMED       = 0,
        WEAPON_BASEBALLBAT   = 1,
        WEAPON_POOLCUE       = 2,
        WEAPON_KNIFE         = 3,
        WEAPON_GRENADE       = 4,
        WEAPON_MOLOTOV       = 5,
        WEAPON_ROCKET        = 6,
        WEAPON_PISTOL        = 7,
        WEAPON_DEAGLE        = 9,
        WEAPON_SHOTGUN       = 10,
        WEAPON_BARETTA       = 11,
        WEAPON_MICRO_UZI     = 12,
        WEAPON_MP5           = 13,
        WEAPON_AK47          = 14,
        WEAPON_M4            = 15,
        WEAPON_SNIPERRIFLE   = 16,
        WEAPON_M40A1         = 17,
        WEAPON_RLAUNCHER     = 18,
        WEAPON_FTHROWER      = 19,
        WEAPON_MINIGUN       = 20,
        WEAPON_EPISODIC_1    = 21,
        WEAPON_EPISODIC_2    = 22,
        WEAPON_EPISODIC_3    = 23,
        WEAPON_EPISODIC_4    = 24,
        WEAPON_EPISODIC_5    = 25,
        WEAPON_EPISODIC_6    = 26,
        WEAPON_EPISODIC_7    = 27,
        WEAPON_EPISODIC_8    = 28,
        WEAPON_EPISODIC_9    = 29,
        WEAPON_EPISODIC_10   = 30,
        WEAPON_EPISODIC_11   = 31,
        WEAPON_EPISODIC_12   = 32,
        WEAPON_EPISODIC_13   = 33,
        WEAPON_EPISODIC_14   = 34,
        WEAPON_EPISODIC_15   = 35,
        WEAPON_EPISODIC_16   = 36,
        WEAPON_EPISODIC_17   = 37,
        WEAPON_EPISODIC_18   = 38,
        WEAPON_EPISODIC_19   = 39,
        WEAPON_EPISODIC_20   = 40,
        WEAPON_EPISODIC_21   = 41,
        WEAPON_CAMERA        = 45,
        WEAPON_OBJECT        = 46
    };

    // ---- GTA IV Ped Bone IDs ----
    enum ePedBone : uint32_t
    {
        BONE_PELVIS     = 0x1A1,
        BONE_SPINE1     = 0x4B3,
        BONE_SPINE3     = 0x36A1,
        BONE_NECK       = 0x4B4,
        BONE_HEAD       = 0x4B5,
        BONE_L_UPPERARM = 0x4C1,
        BONE_L_FOREARM  = 0x4C2,
        BONE_L_HAND     = 0x4C3,
        BONE_R_UPPERARM = 0x4C8,
        BONE_R_FOREARM  = 0x4C9,
        BONE_R_HAND     = 0x4D0,
        BONE_L_THIGH    = 0x1A2,
        BONE_L_CALF     = 0x1A3,
        BONE_L_FOOT     = 0x1A4,
        BONE_R_THIGH    = 0x1A7,
        BONE_R_CALF     = 0x1A8,
        BONE_R_FOOT     = 0x1A9
    };

    // ---- Verified GTA IV Native Wrappers (hashes from FusionFix natives.ixx) ----
    namespace NATIVES
    {
        inline Player GET_PLAYER_ID() { return Invoke<0x62E319C6, Player>(); }
        inline Player CONVERT_INT_TO_PLAYERINDEX(uint32_t id) { return Invoke<0x5996315E, Player>(id); }
        inline void GET_PLAYER_CHAR(Player p, Ped* outPed) { Invoke<0x511454A9, void>(p, outPed); }
        inline bool IS_PLAYER_PLAYING(Player p) { return Invoke<0x08274BA4, bool>(p); }
        inline void SET_PLAYER_CONTROL(Player p, bool enable) { Invoke<0x1A6203EA, void>(p, enable ? 1 : 0); }
        inline void SET_PLAYER_INVINCIBLE(Player p, bool enable) { Invoke<0x7E9E02E1, void>(p, enable ? 1 : 0); }
        inline void SET_PLAYER_NEVER_GETS_TIRED(Player p, bool enable) { Invoke<0x0DDC19F4, void>(p, enable ? 1 : 0); }
        inline void SET_PLAYER_FAST_RELOAD(Player p, bool enable) { Invoke<0x29B53DFF, void>(p, enable ? 1 : 0); }
        inline void ALTER_WANTED_LEVEL(Player p, uint32_t level) { Invoke<0x60C80EC9, void>(p, level); }
        inline void SET_MAX_WANTED_LEVEL(uint32_t level) { Invoke<0x5D622498, void>(level); }
        inline void STORE_WANTED_LEVEL(Player p, uint32_t* outLevel) { Invoke<0x12AA6D71, void>(p, outLevel); }
        inline bool IS_PLAYER_TARGETTING_ANYTHING(Player p) { return Invoke<0x665F6BB7, bool>(p); }
        inline void GET_PLAYER_GROUP(Player p, Group* outGroup) { Invoke<0x41AB3C30, void>(p, outGroup); }
        inline bool IS_GROUP_MEMBER(Ped ped, Group grp) { return Invoke<0x674D6F8E, bool>(ped, grp); }

        inline bool DOES_CHAR_EXIST(Ped ped) { return Invoke<0x46531797, bool>(ped); }
        inline bool IS_CHAR_DEAD(Ped ped) { return Invoke<0x6A6B4F18, bool>(ped); }
        inline bool IS_CHAR_INJURED(Ped ped) { return Invoke<0x4ECB2267, bool>(ped); }
        inline bool IS_THIS_PED_A_PLAYER(Ped ped) { return Invoke<0x37C85316, bool>(ped); }
        inline void GET_PED_TYPE(Ped ped, uint32_t* outType) { Invoke<0x18F477E1, void>(ped, outType); }
        inline void GET_CHAR_COORDINATES(Ped ped, float* x, float* y, float* z) { Invoke<0x2B5C06E6, void>(ped, x, y, z); }
        inline void GET_PED_BONE_POSITION(Ped ped, uint32_t bone, float ox, float oy, float oz, Vector3* outPos)
        {
            Invoke<0x43475BB3, void>(ped, bone, ox, oy, oz, outPos);
        }
        inline void SET_CHAR_COORDINATES_NO_OFFSET(Ped ped, float x, float y, float z) { Invoke<0x57C758F0, void>(ped, x, y, z); }
        inline void SET_CHAR_HEADING(Ped ped, float h) { Invoke<0x46B5523B, void>(ped, h); }
        inline void FREEZE_CHAR_POSITION(Ped ped, bool freeze) { Invoke<0x20266A86, void>(ped, freeze ? 1 : 0); }
        inline void SET_CHAR_COLLISION(Ped ped, bool enable) { Invoke<0x2A7413EB, void>(ped, enable ? 1 : 0); }
        inline void SET_CHAR_VELOCITY(Ped ped, float x, float y, float z) { Invoke<0x07C76803, void>(ped, x, y, z); }

        inline void GET_CHAR_HEALTH(Ped ped, uint32_t* outHp) { Invoke<0x4B6C2256, void>(ped, outHp); }
        inline void SET_CHAR_HEALTH(Ped ped, uint32_t hp) { Invoke<0x575E2880, void>(ped, hp); }
        inline void GET_CHAR_ARMOUR(Ped ped, uint32_t* outArmour) { Invoke<0x3C756E54, void>(ped, outArmour); }
        inline void ADD_ARMOUR_TO_CHAR(Ped ped, uint32_t amount) { Invoke<0x1C623537, void>(ped, amount); }
        inline void SET_CHAR_INVINCIBLE(Ped ped, bool enable) { Invoke<0x2A58578B, void>(ped, enable ? 1 : 0); }
        inline void SET_CHAR_PROOFS(Ped ped, bool bullet, bool fire, bool explosion, bool collision, bool melee)
        {
            Invoke<0x76F25B4B, void>(ped, bullet ? 1 : 0, fire ? 1 : 0, explosion ? 1 : 0, collision ? 1 : 0, melee ? 1 : 0);
        }

        inline bool IS_PED_IN_COMBAT(Ped ped) { return Invoke<0x020106D6, bool>(ped); }
        inline bool IS_CHAR_SHOOTING(Ped ped) { return Invoke<0x324D1594, bool>(ped); }
        inline bool IS_CHAR_IN_MELEE_COMBAT(Ped ped) { return Invoke<0x68855BE7, bool>(ped); }
        inline bool IS_PED_DOING_DRIVEBY(Ped ped) { return Invoke<0x080F3B37, bool>(ped); }
        inline bool HAS_CHAR_BEEN_DAMAGED_BY_CHAR(Ped ped, Ped attacker, bool unk) { return Invoke<0x1DD624A0, bool>(ped, attacker, unk ? 1 : 0); }

        inline bool IS_CHAR_IN_ANY_CAR(Ped ped) { return Invoke<0x71184DA3, bool>(ped); }
        inline void GET_CAR_CHAR_IS_USING(Ped ped, Vehicle* outVeh) { Invoke<0x1B067237, void>(ped, outVeh); }
        inline void GET_CAR_COORDINATES(Vehicle veh, float* x, float* y, float* z) { Invoke<0x2D432EAB, void>(veh, x, y, z); }
        inline void SET_CAR_COORDINATES_NO_OFFSET(Vehicle veh, float x, float y, float z) { Invoke<0x12D64378, void>(veh, x, y, z); }
        inline void SET_CAR_HEADING(Vehicle veh, float h) { Invoke<0x75E40528, void>(veh, h); }
        inline void FREEZE_CAR_POSITION(Vehicle veh, bool freeze) { Invoke<0x295C4C52, void>(veh, freeze ? 1 : 0); }
        inline void SET_CAR_COLLISION(Vehicle veh, bool enable) { Invoke<0x6A9033B3, void>(veh, enable ? 1 : 0); }
        inline void SET_CAR_CAN_BE_DAMAGED(Vehicle veh, bool can) { Invoke<0x394E733E, void>(veh, can ? 1 : 0); }
        inline void SET_CAR_CAN_BE_VISIBLY_DAMAGED(Vehicle veh, bool can) { Invoke<0x4727446B, void>(veh, can ? 1 : 0); }
        inline void SET_CAN_BURST_CAR_TYRES(Vehicle veh, bool can) { Invoke<0x24DE2039, void>(veh, can ? 1 : 0); }
        inline void SET_CAR_PROOFS(Vehicle veh, bool bullet, bool fire, bool explosion, bool collision, bool melee)
        {
            Invoke<0x137C35BA, void>(veh, bullet ? 1 : 0, fire ? 1 : 0, explosion ? 1 : 0, collision ? 1 : 0, melee ? 1 : 0);
        }
        inline void FIX_CAR(Vehicle veh) { Invoke<0x3D562F78, void>(veh); }
        inline void FIX_CAR_TYRE(Vehicle veh, uint32_t tyre) { Invoke<0x0FDA7965, void>(veh, tyre); }
        inline void SET_VEHICLE_DIRT_LEVEL(Vehicle veh, float dirt) { Invoke<0x02A57428, void>(veh, dirt); }
        inline void WASH_VEHICLE_TEXTURES(Vehicle veh, uint32_t intensity) { Invoke<0x69491CFA, void>(veh, intensity); }

        inline bool GET_CURRENT_CHAR_WEAPON(Ped ped, uint32_t* outWeapon) { return Invoke<0x5AB8289F, bool>(ped, outWeapon); }
        inline bool HAS_CHAR_GOT_WEAPON(Ped ped, uint32_t weapon) { return Invoke<0x11F759DE, bool>(ped, weapon); }
        inline void GIVE_WEAPON_TO_CHAR(Ped ped, uint32_t weapon, uint32_t ammo, bool unk) { Invoke<0x03E90416, void>(ped, weapon, ammo, unk ? 1 : 0); }
        inline void SET_CHAR_AMMO(Ped ped, uint32_t weapon, uint32_t ammo) { Invoke<0x437D247E, void>(ped, weapon, ammo); }
        inline void GET_AMMO_IN_CHAR_WEAPON(Ped ped, uint32_t weapon, uint32_t* outAmmo) { Invoke<0x23E140A9, void>(ped, weapon, outAmmo); }
        inline bool GET_AMMO_IN_CLIP(Ped ped, uint32_t weapon, uint32_t* outClip) { return Invoke<0x612C748F, bool>(ped, weapon, outClip); }
        inline void GET_MAX_AMMO_IN_CLIP(Ped ped, uint32_t weapon, uint32_t* outMaxClip) { Invoke<0x01794A3C, void>(ped, weapon, outMaxClip); }
        inline Any  SET_AMMO_IN_CLIP(Ped ped, uint32_t weapon, uint32_t ammo) { return Invoke<0x6E1A0A84, Any>(ped, weapon, ammo); }

        inline void GET_ROOT_CAM(Camera* outCam) { Invoke<0x75E005F1, void>(outCam); }
        inline void GET_CAM_POS(Camera cam, float* x, float* y, float* z) { Invoke<0x60C22E93, void>(cam, x, y, z); }
        inline void GET_CAM_ROT(Camera cam, float* rx, float* ry, float* rz) { Invoke<0x51A06698, void>(cam, rx, ry, rz); }
        inline void GET_CAM_FOV(Camera cam, float* fov) { Invoke<0x7BF4652D, void>(cam, fov); }

        inline void GET_SCREEN_RESOLUTION(float* w, float* h) { Invoke<0x0D8A1BCF, void>(w, h); }
        inline int32_t GET_SCREEN_FADE_ALPHA() { return Invoke<0x04161E66, int32_t>(); }
        inline bool IS_SCREEN_FADED_OUT() { return Invoke<0x59EE3A11, bool>(); }
        inline bool IS_PAUSE_MENU_ACTIVE() { return Invoke<0x6C4568A7, bool>(); }

        inline void DRAW_RECT(float cx, float cy, float w, float h, uint32_t r, uint32_t g, uint32_t b, uint32_t a)
        {
            Invoke<0x3B2526E3, void>(cx, cy, w, h, r, g, b, a);
        }
        inline void DRAW_LIGHT_WITH_RANGE(float x, float y, float z, int32_t r, int32_t g, int32_t b, float range, float intensity)
        {
            Invoke<0x30D27EB1, void>(x, y, z, r, g, b, range, intensity);
        }
        inline void DRAW_COLOURED_CYLINDER(float x, float y, float z, float radius, float height, int32_t r, int32_t g, int32_t b, int32_t a)
        {
            Invoke<0x309860C4, void>(x, y, z, radius, height, r, g, b, a);
        }

        inline void SET_TEXT_FONT(uint32_t font) { Invoke<0x75363BB5, void>(font); }
        inline void SET_TEXT_SCALE(float w, float h) { Invoke<0x02C069E5, void>(w, h); }
        inline void SET_TEXT_COLOUR(uint32_t r, uint32_t g, uint32_t b, uint32_t a) { Invoke<0x19C967B5, void>(r, g, b, a); }
        inline void SET_TEXT_CENTRE(bool value) { Invoke<0x204A6AA4, void>(value ? 1 : 0); }
        inline void SET_TEXT_RIGHT_JUSTIFY(bool value) { Invoke<0x748B78B6, void>(value ? 1 : 0); }
        inline void SET_TEXT_WRAP(float minX, float maxX) { Invoke<0x19D006EB, void>(minX, maxX); }
        inline void SET_TEXT_DROPSHADOW(bool enable, uint32_t r, uint32_t g, uint32_t b, uint32_t a)
        {
            Invoke<0x58F5023F, void>(enable ? 1 : 0, r, g, b, a);
        }
        inline void SET_TEXT_EDGE(bool enable, uint32_t r, uint32_t g, uint32_t b, uint32_t a)
        {
            Invoke<0x2D7A725D, void>(enable ? 1 : 0, r, g, b, a);
        }
        inline void DISPLAY_TEXT_WITH_LITERAL_STRING(float x, float y, const char* gxtName, const char* text)
        {
            Invoke<0x661B239A, void>(x, y, const_cast<char*>(gxtName), const_cast<char*>(text));
        }
        inline void PRINT_STRING_WITH_LITERAL_STRING_NOW(const char* gxtName, const char* text, uint32_t timeMs, bool enable)
        {
            Invoke<0x0CA539D6, void>(const_cast<char*>(gxtName), const_cast<char*>(text), timeMs, enable ? 1 : 0);
        }
        inline void PLAY_SOUND_FRONTEND(int32_t soundId, const char* audioName)
        {
            Invoke<0x4DAF2C87, void>(soundId, const_cast<char*>(audioName));
        }

        inline void FORCE_WEATHER_NOW(uint32_t weather) { Invoke<0x63737D31, void>(weather); }
        inline void SET_TIME_OF_DAY(uint32_t hour, uint32_t minute) { Invoke<0x52100540, void>(hour, minute); }
        inline int32_t GET_FIRST_BLIP_INFO_ID(uint32_t type) { return Invoke<0x3BD729E9, int32_t>(type); }
        inline bool DOES_BLIP_EXIST(int32_t blip) { return Invoke<0x590A6FF4, bool>(blip); }
        inline void GET_BLIP_COORDS(int32_t blip, Vector3* outPos) { Invoke<0x4C1E75DB, void>(blip, outPos); }
        inline void GET_GROUND_Z_FOR_3D_COORD(float x, float y, float z, float* outZ) { Invoke<0x6D902EE3, void>(x, y, z, outZ); }
        inline void REQUEST_COLLISION_AT_POSN(float x, float y, float z) { Invoke<0x12ED0BC9, void>(x, y, z); }
        inline void LOAD_SCENE(float x, float y, float z) { Invoke<0x39F62BFB, void>(x, y, z); }
    }
}
