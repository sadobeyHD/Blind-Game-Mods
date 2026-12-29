#pragma once
#include <windows.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include "natives.h"

// GTA 6 Build 1.0.2.1 (1794606036) Vucut Sekillendirme & Gelistirme Motoru (Lucia & Jason)
// - 26 bolgesel canli body_controls deposu (kSetControl 0x04F95310)
// - MetaPed bolgesel ifadeler (Gogus/Bust, Kalca, Bel, Kollar, Omuz, Bacak, Boyun, Kas Belirginligi)
// - Kayda hicbir sey yazmaz: kapatilinca veya mod kaldirilinca orijinal vucut geri gelir.
namespace sado_body
{
    enum class Kind : uint8_t { Fat, Muscle };

    enum Region : uint8_t
    {
        REG_CHEST     = 0, // Gogus / Ust Govde
        REG_GLUTES    = 1, // Kalca & Basen
        REG_WAIST     = 2, // Bel & Karin
        REG_ARMS      = 3, // Kollar (Biceps & Triceps)
        REG_SHOULDERS = 4, // Omuzlar & Sirt
        REG_LEGS      = 5, // Bacaklar (Uyluk & Baldir)
        REG_NECK      = 6, // Boyun
        REG_COUNT     = 7
    };

    struct Control
    {
        Kind kind;
        Region region;
        uint32_t more;
        uint32_t less;
        float room;
    };

    constexpr int kCharCount = 2; // 0 = Lucia, 1 = Jason
    constexpr int kPctMin = -100;
    constexpr int kPctMax = 100;
    constexpr int kMuscleMax = 200;
    constexpr int kRegMin = -100;
    constexpr int kRegMax = 150;
    constexpr int kChestMax = 200;
    constexpr int kGlutesMax = 200;
    constexpr int kArmsMax = 200;
    constexpr int kShouldersMax = 250;
    constexpr int kLegsMax = 250;
    constexpr int kDefMax = 250;
    constexpr size_t kControlCount = 26;
    constexpr size_t kInputCount = kControlCount * 2;

    inline int MaxForRegion(int reg)
    {
        if (reg == REG_CHEST) return kChestMax;
        if (reg == REG_GLUTES) return kGlutesMax;
        if (reg == REG_ARMS) return kArmsMax;
        if (reg == REG_SHOULDERS) return kShouldersMax;
        if (reg == REG_LEGS) return kLegsMax;
        return kRegMax;
    }

    constexpr float kLowest = -0.5f;
    constexpr float kHighest = 1.65f;
    constexpr float kSuperHighest = 2.50f;
    constexpr float kFatLess = 1.0f;
    constexpr float kFatMore = 1.5f;
    constexpr float kMuscleLess = 0.5f;
    constexpr float kMuscleMore = 1.5f;
    constexpr float kSideRoom = 1.25f;
    constexpr float kFrontRoom = 1.65f;
    constexpr float kSuperRoom = 2.50f;
    constexpr float kFree = kFatMore + kMuscleMore;
    constexpr float kSame = 1e-4f;
    constexpr int kFights = 45;
    constexpr uint64_t kFightMs = 3000;
    constexpr uint32_t kBodyControlType = 0x2DEEFADDu;
    constexpr uint32_t kMostEntries = 50000u;

    constexpr uint64_t kModels[kCharCount] = { 0x6B13B6B43F959856ull, 0xFBF1DAE41545B75Dull }; // Lucia, Jason
    constexpr uint32_t kCharHashes[kCharCount] = { 0xD058819Fu, 0x072B3FF4u };                 // Lucia, Jason

    constexpr uint64_t kRvaPedFromRef        = 0x0526E340ull;
    constexpr uint64_t kRvaEntityFromId      = 0x04D9FA40ull;
    constexpr uint64_t kRvaSetControl        = 0x04F95310ull;
    constexpr uint64_t kRvaEntityType        = 0x0ABC3B18ull;
    constexpr uint64_t kRvaObjectType        = 0x099A9FE8ull;
    constexpr uint64_t kRvaStoreType         = 0x0A95DF30ull;
    constexpr uint64_t kRvaSetMetaPedExpr    = 0x027AB8D0ull;
    constexpr uint64_t kRvaApplyMetaPedExprs = 0x027AB9E0ull;
    constexpr uint64_t kRvaGetMetaPedData    = 0x00FE83B0ull;
    constexpr uint64_t kOffPedEntityId       = 0x9Cull;
    constexpr uint64_t kMetaPedExprNs        = 0x833288FB00000000ull;

    constexpr Control kControls[kControlCount] = {
        { Kind::Fat,    REG_CHEST,     0xFBC18785u, 0x47164EB7u, kSuperRoom }, // chest
        { Kind::Fat,    REG_WAIST,     0xEFC858C0u, 0x74A5940Eu, kFrontRoom }, // belly
        { Kind::Fat,    REG_WAIST,     0xB0C81E7Fu, 0x9FFEC641u, kSideRoom  }, // love handles
        { Kind::Fat,    REG_GLUTES,    0x0978BF99u, 0x596B89F1u, kSuperRoom }, // hips
        { Kind::Fat,    REG_GLUTES,    0xB65F7951u, 0x1D70BFC2u, kSuperRoom }, // butt
        { Kind::Fat,    REG_LEGS,      0x525A6395u, 0x7636CA63u, kSuperRoom }, // thighs
        { Kind::Fat,    REG_LEGS,      0x4C92B04Au, 0xB3925C52u, kFree      }, // calves
        { Kind::Fat,    REG_SHOULDERS, 0x6D8264CAu, 0xFB039566u, kFree      }, // shoulders
        { Kind::Fat,    REG_ARMS,      0xC8A41369u, 0x5A7029E5u, kSuperRoom }, // upper arms
        { Kind::Fat,    REG_ARMS,      0x7E5F130Bu, 0x49C5AC98u, kSuperRoom }, // forearms
        { Kind::Fat,    REG_SHOULDERS, 0x722B3991u, 0xE79422CFu, kSuperRoom }, // back
        { Kind::Fat,    REG_NECK,      0x334633C1u, 0xEFC4DBFFu, kFree      }, // neck
        { Kind::Muscle, REG_CHEST,     0xF8CA1901u, 0u,          kSuperRoom }, // chest
        { Kind::Muscle, REG_WAIST,     0x860A629Au, 0u,          kFrontRoom }, // belly
        { Kind::Muscle, REG_WAIST,     0x3F088CD7u, 0u,          kSideRoom  }, // love handles
        { Kind::Muscle, REG_GLUTES,    0xFC1AAED3u, 0u,          kSuperRoom }, // hips
        { Kind::Muscle, REG_GLUTES,    0x2267FEEBu, 0u,          kSuperRoom }, // butt
        { Kind::Muscle, REG_LEGS,      0x9E37DC2Eu, 0u,          kSuperRoom }, // thighs
        { Kind::Muscle, REG_LEGS,      0x798AA11Fu, 0u,          kFree      }, // calves
        { Kind::Muscle, REG_SHOULDERS, 0xAB82DA7Bu, 0u,          kFree      }, // shoulders
        { Kind::Muscle, REG_ARMS,      0x37657A6Bu, 0u,          kSuperRoom }, // upper arms
        { Kind::Muscle, REG_ARMS,      0xC0FD5915u, 0u,          kFree      }, // biceps
        { Kind::Muscle, REG_ARMS,      0xA981E727u, 0u,          kFree      }, // triceps
        { Kind::Muscle, REG_ARMS,      0x33C4E1EAu, 0u,          kSuperRoom }, // forearms
        { Kind::Muscle, REG_SHOULDERS, 0x083E8443u, 0u,          kSuperRoom }, // back
        { Kind::Muscle, REG_NECK,      0x97D111CFu, 0u,          kFree      }, // neck
    };

    // Dogrulanmis Build 1.0.2.1 MetaPed bolgesel ifade hash'leri
    struct ExprEntry
    {
        uint32_t hash;
        uint8_t kind; // 0=region, 1=muscle_def, 2=female_bust_only
        Region region;
    };

    constexpr ExprEntry kMetaPedExprs[] = {
        { 0x70B0D600u, 2, REG_CHEST     }, // Breasts Size (Lucia)
        { 0x046FC973u, 2, REG_CHEST     }, // Cleavage (Lucia)
        { 0x4C36E931u, 0, REG_CHEST     }, // Chest Weight
        { 0xACC9E540u, 1, REG_CHEST     }, // Chest / Pecs Muscle
        { 0x6771D74Bu, 0, REG_GLUTES    }, // Buttocks Size
        { 0x7D605FDCu, 0, REG_GLUTES    }, // Buttocks Weight
        { 0x1342F586u, 1, REG_GLUTES    }, // Buttocks Muscle
        { 0x15D0A4A8u, 0, REG_GLUTES    }, // Hips Width
        { 0x2BAE83F2u, 1, REG_GLUTES    }, // Hips Muscle
        { 0xDE96EAB6u, 0, REG_WAIST     }, // Waist / Love Handles
        { 0x3CE443F0u, 0, REG_WAIST     }, // Belly / Stomach Size
        { 0x020FBAE0u, 1, REG_WAIST     }, // Waist / Obliques
        { 0x9E38A73Eu, 1, REG_WAIST     }, // Abs / Core Muscle
        { 0x488AAFC9u, 0, REG_ARMS      }, // Upper Arms Weight
        { 0x7F76781Du, 1, REG_ARMS      }, // Upper Arms / Biceps
        { 0xD58EF471u, 0, REG_ARMS      }, // Forearms Weight
        { 0x10E5DBA7u, 1, REG_ARMS      }, // Forearms Muscle
        { 0x4FA37EEAu, 0, REG_SHOULDERS }, // Shoulders Width
        { 0xF4992B1Fu, 1, REG_SHOULDERS }, // Shoulders / Delts
        { 0x8D9F6ACFu, 0, REG_SHOULDERS }, // Back Weight
        { 0x9CE13CA4u, 1, REG_SHOULDERS }, // Back / Lats Muscle
        { 0x8AB16CDEu, 0, REG_LEGS      }, // Thighs Weight
        { 0x5E046BF7u, 1, REG_LEGS      }, // Thighs / Quads Muscle
        { 0x04C1466Fu, 0, REG_LEGS      }, // Calves Weight
        { 0x38E83680u, 1, REG_LEGS      }, // Calves Muscle
        { 0x9CEDFC34u, 0, REG_NECK      }, // Neck Thickness
        { 0xAF123D68u, 1, REG_NECK      }, // Neck / Traps Muscle
    };
    constexpr size_t kMetaPedExprCount = sizeof(kMetaPedExprs) / sizeof(kMetaPedExprs[0]);

    struct Shape
    {
        int fat = 0;                 // -100..+100
        int muscle = 0;              // -100..+100
        int region[REG_COUNT] = {};  // -100..+150 bolgesel ek ayarlar
        int muscleDef = 0;           // 0..+150 kas belirginligi (definisyon)

        bool Own() const
        {
            if (fat != 0 || muscle != 0 || muscleDef != 0) return false;
            for (int i = 0; i < REG_COUNT; ++i)
                if (region[i] != 0) return false;
            return true;
        }

        bool HasMetaPedExtras() const
        {
            if (muscle != 0 || muscleDef != 0) return true;
            for (int i = 0; i < REG_COUNT; ++i)
                if (region[i] != 0) return true;
            return false;
        }

        bool operator==(const Shape& o) const
        {
            if (fat != o.fat || muscle != o.muscle || muscleDef != o.muscleDef) return false;
            for (int i = 0; i < REG_COUNT; ++i)
                if (region[i] != o.region[i]) return false;
            return true;
        }
        bool operator!=(const Shape& o) const { return !(*this == o); }
    };

    struct StoreEntry
    {
        uint32_t id;
        uint32_t type;
        uint16_t unknown;
        uint16_t slot;
    };
    static_assert(sizeof(StoreEntry) == 12, "StoreEntry size mismatch");

    struct Reading
    {
        float value = 0.0f;
        bool present = false;
        bool known = false;
    };

    struct InputState
    {
        float own = 0.0f;
        bool known = false;
        bool written = false;
        bool letGo = false;
        int fights = 0;
        uint64_t fightsSince = 0;
    };

    struct Holder
    {
        InputState inputs[kInputCount] = {};
        Shape shape = {};
        int held = 0;

        void NewBody()
        {
            for (size_t i = 0; i < kInputCount; ++i)
            {
                inputs[i].written = false;
                inputs[i].letGo = false;
                inputs[i].fights = 0;
            }
        }
        void Forget() { *this = Holder{}; }
        bool Holding() const
        {
            for (size_t i = 0; i < kInputCount; ++i)
                if (inputs[i].written) return true;
            return false;
        }
    };

    using SetterFn = void(*)(uintptr_t, uint32_t, float);

    template <typename T>
    inline T ReadRaw(uintptr_t addr)
    {
        T v{};
        std::memcpy(&v, reinterpret_cast<const void*>(addr), sizeof(T));
        return v;
    }

    inline bool PtrOk(uintptr_t p)
    {
        return p >= 0x10000ull && p < 0x00007FFFFFFFFFFFull;
    }

    inline uintptr_t ComponentOf(uintptr_t obj, uint8_t type)
    {
        if (!PtrOk(obj)) return 0;
        for (size_t i = 0; i < 6; ++i)
        {
            uint8_t slot = ReadRaw<uint8_t>(obj + 0x18 + static_cast<size_t>(type) * 6 + i);
            if (slot != 0x1E)
                return ReadRaw<uintptr_t>(obj + 0xA0 + static_cast<size_t>(slot) * 8);
        }
        return 0;
    }

    inline uintptr_t StoreOf(uintptr_t entity, uint8_t entityType, uint8_t objectType, uint8_t storeType)
    {
        uintptr_t holder = ComponentOf(entity, entityType);
        if (!PtrOk(holder)) return 0;
        uintptr_t animated = ComponentOf(ReadRaw<uintptr_t>(holder + 8), objectType);
        if (!PtrOk(animated)) return 0;
        uintptr_t stores = ReadRaw<uintptr_t>(animated + 0x18);
        if (!PtrOk(stores)) return 0;
        uint8_t idx = ReadRaw<uint8_t>(stores + 0xC0 + storeType);
        return (idx == 0xFF) ? 0 : ReadRaw<uintptr_t>(stores + 0x10 + static_cast<size_t>(idx) * 8);
    }

    inline uint32_t InputId(size_t input)
    {
        const Control& c = kControls[input / 2];
        return (input % 2) ? c.less : c.more;
    }

    inline bool ReadReadings(uintptr_t store, Reading* outReadings)
    {
        uintptr_t list = ReadRaw<uintptr_t>(store + 0x20);
        uint32_t count = ReadRaw<uint32_t>(store + 0x50);
        uintptr_t values = ReadRaw<uintptr_t>(store + 0x68);
        if (!PtrOk(list) || !PtrOk(values) || !count || count > kMostEntries)
            return false;
        bool any = false;
        for (uint32_t i = 0; i < count; ++i)
        {
            StoreEntry e = ReadRaw<StoreEntry>(list + static_cast<size_t>(i) * sizeof(StoreEntry));
            if (e.type != kBodyControlType || !e.id)
                continue;
            for (size_t inp = 0; inp < kInputCount; ++inp)
            {
                if (InputId(inp) != e.id) continue;
                Reading& r = outReadings[inp];
                r.present = true;
                r.value = ReadRaw<float>(values + static_cast<size_t>(e.slot) * sizeof(float));
                r.known = std::isfinite(r.value);
                any = any || r.known;
                break;
            }
        }
        return any;
    }

    inline void ComputePartPercents(const Shape& s, Region reg, int& outFatPct, int& outMusPct)
    {
        int r = s.region[reg];
        if (reg == REG_WAIST)
        {
            // Bel/Karin: negatif deger beli inceltir, pozitif deger hacim + kas ekler
            outFatPct = std::clamp(s.fat + r, -100, 150);
            outMusPct = std::clamp(s.muscle + (r > 0 ? r / 2 : 0), -100, 150);
        }
        else if (reg == REG_CHEST || reg == REG_GLUTES || reg == REG_ARMS)
        {
            // Gogus, Kalca & Kollar: +200% MetaPed + iskelet araligi
            outFatPct = std::clamp(s.fat + (reg == REG_ARMS ? (r * 2) / 3 : r), -100, 200);
            outMusPct = std::clamp(s.muscle + r, -100, 200);
        }
        else
        {
            // Omuzlar, Bacaklar, Boyun: genel kas + bolgesel hacim
            outFatPct = std::clamp(s.fat + r / 3, -100, 200);
            outMusPct = std::clamp(s.muscle + r, -100, 250);
        }
    }

    inline void ComputeAmounts(int fatPct, int musPct, float room, float& outFat, float& outMuscle)
    {
        auto scaled = [](int pct, float less, float more) {
            pct = std::clamp(pct, -100, 250);
            return (static_cast<float>(pct) / 100.0f) * ((pct < 0) ? less : more);
        };
        float f = scaled(fatPct, kFatLess, kFatMore);
        float m = scaled(musPct, kMuscleLess, kMuscleMore);
        float over = f + m - room;
        if (over > 0.0f)
        {
            float grown = std::max(f, 0.0f) + std::max(m, 0.0f);
            if (grown > 0.0001f)
            {
                float keep = (grown - over) / grown;
                if (f > 0.0f) f *= keep;
                if (m > 0.0f) m *= keep;
            }
        }
        outFat = f;
        outMuscle = m;
    }

    inline bool HoldInStore(Holder& h, uintptr_t store, const Shape& s, SetterFn setFn, uint64_t now)
    {
        if (!PtrOk(store)) return false;
        Reading readings[kInputCount] = {};
        if (!ReadReadings(store, readings)) return false;

        if (s != h.shape)
        {
            h.shape = s;
            for (size_t i = 0; i < kInputCount; ++i)
            {
                h.inputs[i].letGo = false;
                h.inputs[i].fights = 0;
            }
        }
        for (size_t i = 0; i < kInputCount; ++i)
        {
            if (!h.inputs[i].known && readings[i].known)
            {
                h.inputs[i].own = std::clamp(readings[i].value, kLowest, kHighest);
                h.inputs[i].known = true;
            }
        }

        h.held = 0;
        for (size_t i = 0; i < kInputCount; ++i)
        {
            InputState& inp = h.inputs[i];
            const Reading& r = readings[i];
            if (!r.present || !inp.known || inp.letGo) continue;
            const Control& c = kControls[i / 2];
            int fatPct = 0, musPct = 0;
            ComputePartPercents(s, c.region, fatPct, musPct);
            bool isFat = (c.kind == Kind::Fat);
            int pct = isFat ? fatPct : musPct;
            if (!pct && !inp.written) continue;

            float addF = 0.0f, addM = 0.0f;
            ComputeAmounts(fatPct, musPct, c.room, addF, addM);
            float add = isFat ? addF : addM;
            if (i % 2) add = std::max(-add, 0.0f);
            else if (c.less && readings[i + 1].present) add = std::max(add, 0.0f);

            bool isSuper = (c.region == REG_CHEST || c.region == REG_GLUTES || c.region == REG_ARMS || c.kind == Kind::Muscle);
            float hiLim = isSuper ? kSuperHighest : kHighest;
            float want = pct ? std::clamp(inp.own + add, kLowest, hiLim) : inp.own;
            if (!pct) inp.written = false;
            if (r.known && std::fabs(r.value - want) <= kSame)
            {
                inp.written = inp.written || (pct != 0);
                ++h.held;
                continue;
            }
            if (now - inp.fightsSince > kFightMs)
            {
                inp.fights = 0;
                inp.fightsSince = now;
            }
            if (++inp.fights > kFights)
            {
                inp.letGo = true;
                continue;
            }
            setFn(store, InputId(i), want);
            inp.written = (pct != 0);
        }
        return true;
    }

    inline bool RestoreInStore(Holder& h, uintptr_t store, SetterFn setFn)
    {
        Reading readings[kInputCount] = {};
        if (!PtrOk(store) || !ReadReadings(store, readings)) return false;
        for (size_t i = 0; i < kInputCount; ++i)
            if (h.inputs[i].written && h.inputs[i].known && readings[i].present)
                setFn(store, InputId(i), h.inputs[i].own);
        h.Forget();
        return true;
    }

    // POD-only SEH: 26 bolgesel body_controls deposuna uygula/geri yukle
    inline bool SafeApplyBodyStore(uint64_t base, Ped ped, Holder* holder, const Shape* shape, bool doRestore, uint64_t now, bool* outFaulted, DWORD* outExc)
    {
        __try
        {
            alignas(16) const Ped ref = ped;
            using PedFromRefFn = uintptr_t(*)(const Ped*);
            using EntityFromIdFn = uintptr_t(*)(uint32_t);
            uintptr_t obj = reinterpret_cast<PedFromRefFn>(base + kRvaPedFromRef)(&ref);
            uint32_t id = PtrOk(obj) ? *reinterpret_cast<const uint32_t*>(obj + kOffPedEntityId) : 0u;
            if (!id) return false;
            uintptr_t entity = reinterpret_cast<EntityFromIdFn>(base + kRvaEntityFromId)(id);
            if (!PtrOk(entity)) return false;
            uint8_t et = *reinterpret_cast<const uint8_t*>(base + kRvaEntityType);
            uint8_t ot = *reinterpret_cast<const uint8_t*>(base + kRvaObjectType);
            uint8_t st = *reinterpret_cast<const uint8_t*>(base + kRvaStoreType);
            uintptr_t store = StoreOf(entity, et, ot, st);
            if (!PtrOk(store)) return false;
            auto setter = reinterpret_cast<SetterFn>(base + kRvaSetControl);
            if (doRestore)
                return RestoreInStore(*holder, store, setter);
            return HoldInStore(*holder, store, *shape, setter, now);
        }
        __except (EXCEPTION_EXECUTE_HANDLER)
        {
            if (outFaulted) *outFaulted = true;
            if (outExc) *outExc = GetExceptionCode();
            return false;
        }
    }

    // POD-only SEH: MetaPed bolgesel ifadeleri (Bust/Gogus, Kalca, Bel, Kas Belirginligi vb.) uygula veya sifirla
    inline bool SafeApplyMetaPedMorphs(uint64_t base, Ped ped, int charIdx, const Shape* shape, bool doReset, bool doRebind = true)
    {
        __try
        {
            alignas(16) const Ped ref = ped;
            using PedFromRefFn = uintptr_t(*)(const Ped*);
            uintptr_t obj = reinterpret_cast<PedFromRefFn>(base + kRvaPedFromRef)(&ref);
            if (!PtrOk(obj)) return false;
            uint32_t entId = *reinterpret_cast<const uint32_t*>(obj + kOffPedEntityId);
            if (!entId) return false;

            using GetMpDataFn = uintptr_t(__fastcall*)(uint32_t);
            if (!PtrOk(reinterpret_cast<GetMpDataFn>(base + kRvaGetMetaPedData)(entId)))
                return false;

            // ped_metaped_exprs_ready dogrulamasi (drawHandler -> vtable+0x120 -> get_mp > 0x10000)
            uintptr_t dh = *reinterpret_cast<const uintptr_t*>(obj + 0x28ull);
            if (!PtrOk(dh)) return false;
            uintptr_t vt = *reinterpret_cast<const uintptr_t*>(dh);
            if (!PtrOk(vt)) return false;
            uintptr_t getMpAddr = *reinterpret_cast<const uintptr_t*>(vt + 0x120ull);
            if (!PtrOk(getMpAddr)) return false;
            using GetMpFn = uintptr_t(__fastcall*)(uintptr_t);
            if (!PtrOk(reinterpret_cast<GetMpFn>(getMpAddr)(dh)))
                return false;

            using SetExprFn = void(__fastcall*)(uintptr_t, uint64_t, float);
            using ApplyExprsFn = void(__fastcall*)(uintptr_t);
            auto setExpr = reinterpret_cast<SetExprFn>(base + kRvaSetMetaPedExpr);
            auto applyExprs = reinterpret_cast<ApplyExprsFn>(base + kRvaApplyMetaPedExprs);

            auto writeAll = [&]() {
                for (size_t i = 0; i < kMetaPedExprCount; ++i)
                {
                    const auto& e = kMetaPedExprs[i];
                    if (e.kind == 2 && charIdx != 0) // Bust/Cleavage sadece Lucia (charIdx==0)
                        continue;
                    float val = 0.0f;
                    if (!doReset && shape)
                    {
                        if (e.kind == 2)
                        {
                            // Lucia / Mandy Breasts Size (0x70B0D600) & Cleavage (0x046FC973): +200% ust sinir
                            val = std::clamp(static_cast<float>(shape->region[REG_CHEST]) / 100.0f, -1.0f, 2.0f);
                        }
                        else if (e.kind == 1)
                        {
                            // Tum kas ifadeleri (Genel Kas + Bolgesel + Definisyon)
                            float regBoost = static_cast<float>(shape->region[e.region]) / 100.0f;
                            float musBoost = static_cast<float>(shape->muscle) / 100.0f;
                            float defBoost = static_cast<float>(shape->muscleDef) / 100.0f;
                            float combined = std::max(defBoost, musBoost + regBoost);
                            float hi = (e.region == REG_ARMS || e.region == REG_GLUTES || e.region == REG_CHEST) ? 2.0f : 2.5f;
                            val = std::clamp(combined, -0.5f, hi);
                        }
                        else
                        {
                            // Bolgesel hacim ifadeleri (Kalca, Kollar, Gogus +200%; Omuz/Bacak +250%)
                            float hi = (e.region == REG_CHEST || e.region == REG_GLUTES || e.region == REG_ARMS) ? 2.0f
                                     : (e.region == REG_SHOULDERS || e.region == REG_LEGS) ? 2.5f : 1.5f;
                            val = std::clamp(static_cast<float>(shape->region[e.region]) / 100.0f, -1.0f, hi);
                        }
                    }
                    setExpr(obj, kMetaPedExprNs | static_cast<uint64_t>(e.hash), val);
                }
            };

            writeAll();
            if (doRebind)
            {
                uint8_t* f32 = reinterpret_cast<uint8_t*>(obj + 0x32ull);
                *f32 = static_cast<uint8_t>((*f32) | 1u);
                applyExprs(obj);
                writeAll();
            }
            return true;
        }
        __except (EXCEPTION_EXECUTE_HANDLER)
        {
            return false;
        }
    }

    struct CharacterSlot
    {
        Holder holder;
        Ped ped = {};
        Shape lastMetaShape = {};
        bool metaApplied = false;
        uint64_t nextMetaSyncMs = 0;
        uint64_t nextFastExprMs = 0;
    };

    struct Engine
    {
        int codeState = 0; // 0=unchecked, 1=ok, -1=mismatch
        bool faulted = false;
        CharacterSlot chars[kCharCount] = {};
        CharacterSlot companionMandy = {};

        bool HasCompanionWork() const
        {
            return companionMandy.holder.Holding() || companionMandy.metaApplied;
        }

        bool HasAnyWork() const
        {
            for (int i = 0; i < kCharCount; ++i)
                if (chars[i].holder.Holding() || chars[i].metaApplied)
                    return true;
            return HasCompanionWork();
        }

        bool CheckCodeBytes(uint64_t base, size_t imgSize)
        {
            if (codeState != 0) return codeState > 0;
            if (base <= 0x10000ull) return false;
            struct Sig { uint64_t rva; size_t len; uint8_t bytes[16]; };
            static constexpr Sig kSigs[3] = {
                { kRvaPedFromRef,   6, { 0x56, 0x48, 0x83, 0xEC, 0x20, 0xE8 } },
                { kRvaEntityFromId, 16, { 0x48, 0x83, 0xEC, 0x28, 0xE8, 0x17, 0x00, 0x00, 0x00, 0x48, 0x85, 0xC0, 0x74, 0x09, 0x48, 0x8B } },
                { kRvaSetControl,   16, { 0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54, 0x56, 0x57, 0x55, 0x53, 0x48, 0x83, 0xEC, 0x58 } },
            };
            for (const auto& s : kSigs)
            {
                if (imgSize != 0 && s.rva + s.len > imgSize)
                {
                    codeState = -1;
                    return false;
                }
                uint8_t buf[16] = {};
                if (!memRead(reinterpret_cast<const void*>(base + s.rva), buf, s.len) ||
                    std::memcmp(buf, s.bytes, s.len) != 0)
                {
                    codeState = -1;
                    logLine("[SadoMOD] Vucut sekli devre disi: Build 1.0.2.1 kod imzasi eslesmedi.");
                    return false;
                }
            }
            codeState = 1;
            return true;
        }

        // ONEMLI: natives.h'deki ENTITY::GET_ENTITY_MODEL 32-bit Hash dondurdugu icin
        // 64-bit model key'ini dogrudan vh::invoke<uint64_t> ile okuyoruz!
        static uint64_t GetModel64(const Ped& p)
        {
            if (!p.valid()) return 0ull;
            return vh::invoke<uint64_t>(0x6DEF2C9A2589560Cull, p);
        }

        static bool PedExists(const Ped& p)
        {
            return p.valid() && ENTITY::DOES_ENTITY_EXIST(p) != FALSE;
        }

        static constexpr uint64_t kModelMandy = 0x95460BFDB3907738ull; // cs_mandy (kadin/Lucia slotu)

        static bool IsCharModel(const Ped& p, int idx)
        {
            if (!PedExists(p)) return false;
            uint64_t mdl = GetModel64(p);
            if (mdl == kModels[idx]) return true;
            return (idx == 0 && mdl == kModelMandy);
        }

        static int CharOf(const Ped& p)
        {
            uint64_t mdl = GetModel64(p);
            if (mdl == kModelMandy) return 0; // Mandy -> kadin/Lucia vucut sekillendirme slotu
            for (int i = 0; i < kCharCount; ++i)
                if (mdl == kModels[i]) return i;
            return -1;
        }

        static Ped FindCompanion(int idx)
        {
            if (nativeExists(0xCFF4391AEED220A9ull) && nativeExists(0x9351E011CE38F58Eull))
            {
                Entity rec = vh::invoke<Entity>(0xCFF4391AEED220A9ull, kCharHashes[idx]);
                if (rec.valid())
                {
                    Ped p = vh::invoke<Ped>(0x9351E011CE38F58Eull, rec);
                    if (IsCharModel(p, idx)) return p;
                }
            }
            if (nativeExists(0xDA47D31E9BE29968ull))
            {
                Ped p = vh::invoke<Ped>(0xDA47D31E9BE29968ull);
                if (IsCharModel(p, idx)) return p;
            }
            return {};
        }

        void GiveBack(uint64_t base, int idx)
        {
            CharacterSlot& c = chars[idx];
            if (!IsCharModel(c.ped, idx))
            {
                c.holder.NewBody();
                c.metaApplied = false;
                return;
            }
            DWORD exc = 0;
            Shape dummy{};
            SafeApplyBodyStore(base, c.ped, &c.holder, &dummy, true, 0, &faulted, &exc);
            if (c.metaApplied)
            {
                SafeApplyMetaPedMorphs(base, c.ped, idx, nullptr, true);
                c.metaApplied = false;
                c.lastMetaShape = Shape{};
            }
            if (faulted)
            {
                char msg[128] = {};
                std::snprintf(msg, sizeof(msg), "[SadoMOD] Vucut sekli restore SEH hatasi: 0x%08lX", exc);
                logLine(msg);
            }
        }

        void Tick(uint64_t base, size_t imgSize, bool enabled, const Shape wantedIn[kCharCount], const Ped& me)
        {
            if (faulted || !CheckCodeBytes(base, imgSize))
                return;
            Shape wanted[kCharCount] = {};
            bool anyWork = false;
            for (int i = 0; i < kCharCount; ++i)
            {
                if (enabled) wanted[i] = wantedIn[i];
                if (!wanted[i].Own() || chars[i].holder.Holding() || chars[i].metaApplied)
                    anyWork = true;
            }
            if (!anyWork)
                return;

            for (int i = 0; i < kCharCount; ++i)
            {
                if (wanted[i].Own() && (chars[i].holder.Holding() || chars[i].metaApplied))
                    GiveBack(base, i);
            }
            if (faulted || !PedExists(me))
                return;

            int played = CharOf(me);
            uint64_t now = GetTickCount64();
            for (int i = 0; i < kCharCount; ++i)
            {
                if (wanted[i].Own()) continue;
                Ped target = (i == played) ? me : FindCompanion(i);
                if (!target.valid()) continue;
                if (i != played && companionMandy.ped.valid() && target == companionMandy.ped) continue;
                CharacterSlot& slot = chars[i];
                bool pedChanged = (target != slot.ped);
                if (pedChanged)
                {
                    slot.ped = target;
                    slot.holder.NewBody();
                    slot.nextMetaSyncMs = 0;
                }

                DWORD exc = 0;
                SafeApplyBodyStore(base, target, &slot.holder, &wanted[i], false, now, &faulted, &exc);
                if (faulted)
                {
                    char msg[128] = {};
                    std::snprintf(msg, sizeof(msg), "[SadoMOD] Vucut sekli SEH hatasi (0x%08lX) — devre disi birakildi.", exc);
                    logLine(msg);
                    return;
                }

                // MetaPed bolgesel ifadeleri: degisimde/2 sn'de bir tam rebind, arada 120ms'de bir hafif kilit
                bool wantMeta = wanted[i].HasMetaPedExtras();
                if (wantMeta)
                {
                    bool needFullRebind = pedChanged || !slot.metaApplied || (wanted[i] != slot.lastMetaShape) || now >= slot.nextMetaSyncMs;
                    if (needFullRebind)
                    {
                        if (SafeApplyMetaPedMorphs(base, target, i, &wanted[i], false, true))
                        {
                            slot.metaApplied = true;
                            slot.lastMetaShape = wanted[i];
                            slot.nextMetaSyncMs = now + 2000;
                            slot.nextFastExprMs = now + 120;
                        }
                    }
                    else if (now >= slot.nextFastExprMs)
                    {
                        SafeApplyMetaPedMorphs(base, target, i, &wanted[i], false, false);
                        slot.nextFastExprMs = now + 120;
                    }
                }
                else if (slot.metaApplied)
                {
                    SafeApplyMetaPedMorphs(base, target, i, nullptr, true, true);
                    slot.metaApplied = false;
                    slot.lastMetaShape = Shape{};
                }
            }
        }

        void GiveBackCompanion(uint64_t base)
        {
            CharacterSlot& c = companionMandy;
            if (!PedExists(c.ped))
            {
                c.holder.NewBody();
                c.ped = {};
                c.metaApplied = false;
                c.lastMetaShape = Shape{};
                return;
            }
            DWORD exc = 0;
            Shape dummy{};
            SafeApplyBodyStore(base, c.ped, &c.holder, &dummy, true, 0, &faulted, &exc);
            if (c.metaApplied)
            {
                SafeApplyMetaPedMorphs(base, c.ped, 0, nullptr, true);
                c.metaApplied = false;
                c.lastMetaShape = Shape{};
            }
            if (faulted)
            {
                char msg[128] = {};
                std::snprintf(msg, sizeof(msg), "[SadoMOD] Mandy vucut sekli restore SEH hatasi: 0x%08lX", exc);
                logLine(msg);
            }
        }

        void TickCompanion(uint64_t base, size_t imgSize, bool enabled, const Shape& wantedIn, const Ped& compPed)
        {
            if (faulted || !CheckCodeBytes(base, imgSize))
                return;

            if (!PedExists(compPed))
            {
                if (companionMandy.ped.valid() || companionMandy.holder.Holding() || companionMandy.metaApplied)
                {
                    companionMandy.holder.NewBody();
                    companionMandy.ped = {};
                    companionMandy.metaApplied = false;
                    companionMandy.lastMetaShape = Shape{};
                }
                return;
            }

            Shape wanted = enabled ? wantedIn : Shape{};
            if (wanted.Own())
            {
                if (companionMandy.holder.Holding() || companionMandy.metaApplied)
                    GiveBackCompanion(base);
                return;
            }

            CharacterSlot& slot = companionMandy;
            bool pedChanged = (compPed != slot.ped);
            if (pedChanged)
            {
                slot.ped = compPed;
                slot.holder.NewBody();
                slot.metaApplied = false;
                slot.lastMetaShape = Shape{};
                slot.nextMetaSyncMs = 0;
                slot.nextFastExprMs = 0;
            }

            uint64_t now = GetTickCount64();
            DWORD exc = 0;
            SafeApplyBodyStore(base, compPed, &slot.holder, &wanted, false, now, &faulted, &exc);
            if (faulted)
            {
                char msg[128] = {};
                std::snprintf(msg, sizeof(msg), "[SadoMOD] Mandy vucut sekli SEH hatasi (0x%08lX) — devre disi birakildi.", exc);
                logLine(msg);
                return;
            }

            bool wantMeta = wanted.HasMetaPedExtras();
            if (wantMeta)
            {
                bool needFullRebind = pedChanged || !slot.metaApplied || (wanted != slot.lastMetaShape) || now >= slot.nextMetaSyncMs;
                if (needFullRebind)
                {
                    if (SafeApplyMetaPedMorphs(base, compPed, 0, &wanted, false, true))
                    {
                        slot.metaApplied = true;
                        slot.lastMetaShape = wanted;
                        slot.nextMetaSyncMs = now + 2000;
                        slot.nextFastExprMs = now + 120;
                    }
                }
                else if (now >= slot.nextFastExprMs)
                {
                    SafeApplyMetaPedMorphs(base, compPed, 0, &wanted, false, false);
                    slot.nextFastExprMs = now + 120;
                }
            }
            else if (slot.metaApplied)
            {
                SafeApplyMetaPedMorphs(base, compPed, 0, nullptr, true, true);
                slot.metaApplied = false;
                slot.lastMetaShape = Shape{};
            }
        }

        void ForceMetaResync()
        {
            for (int i = 0; i < kCharCount; ++i)
            {
                chars[i].nextMetaSyncMs = 0;
                chars[i].nextFastExprMs = 0;
            }
        }

        void ForceCompanionMetaResync()
        {
            companionMandy.nextMetaSyncMs = 0;
            companionMandy.nextFastExprMs = 0;
        }

        void Shutdown(uint64_t base, size_t imgSize)
        {
            if (faulted || !CheckCodeBytes(base, imgSize))
                return;
            for (int i = 0; i < kCharCount; ++i)
                if (chars[i].holder.Holding() || chars[i].metaApplied)
                    GiveBack(base, i);
            if (HasCompanionWork())
                GiveBackCompanion(base);
        }
    };
} // namespace sado_body
