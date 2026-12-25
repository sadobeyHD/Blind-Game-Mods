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

// GTA 6 Build 1.0.2.1 (1794606036) Vucut Sekli / Gelistirme Motoru (Lucia & Jason)
// Kayda hicbir sey yazmaz: kapatilinca veya mod kaldirilinca karakterlerin orijinal vucudu geri gelir.
namespace sado_body
{
    enum class Kind : uint8_t { Fat, Muscle };

    struct Control
    {
        Kind kind;
        uint32_t more;
        uint32_t less;
        float room;
    };

    constexpr int kCharCount = 2; // 0 = Lucia, 1 = Jason
    constexpr int kPctMin = -100;
    constexpr int kPctMax = 100;
    constexpr size_t kControlCount = 26;
    constexpr size_t kInputCount = kControlCount * 2;

    constexpr float kLowest = -0.5f;
    constexpr float kHighest = 1.5f;
    constexpr float kFatLess = 1.0f;
    constexpr float kFatMore = 1.5f;
    constexpr float kMuscleLess = 0.5f;
    constexpr float kMuscleMore = 1.5f;
    constexpr float kSideRoom = 1.0f;
    constexpr float kFrontRoom = 1.5f;
    constexpr float kFree = kFatMore + kMuscleMore;
    constexpr float kSame = 1e-4f;
    constexpr int kFights = 45;
    constexpr uint64_t kFightMs = 3000;
    constexpr uint32_t kBodyControlType = 0x2DEEFADDu;
    constexpr uint32_t kMostEntries = 50000u;

    constexpr uint64_t kModels[kCharCount] = { 0x6B13B6B43F959856ull, 0xFBF1DAE41545B75Dull };
    constexpr uint32_t kCharHashes[kCharCount] = { 0xD058819Fu, 0x072B3FF4u }; // Lucia, Jason

    constexpr uint64_t kRvaPedFromRef  = 0x0526E340ull;
    constexpr uint64_t kRvaEntityFromId= 0x04D9FA40ull;
    constexpr uint64_t kRvaSetControl  = 0x04F95310ull;
    constexpr uint64_t kRvaEntityType  = 0x0ABC3B18ull;
    constexpr uint64_t kRvaObjectType  = 0x099A9FE8ull;
    constexpr uint64_t kRvaStoreType   = 0x0A95DF30ull;
    constexpr uint64_t kOffPedEntityId = 0x9Cull;

    constexpr Control kControls[kControlCount] = {
        { Kind::Fat,    0xFBC18785u, 0x47164EB7u, kSideRoom  }, // chest
        { Kind::Fat,    0xEFC858C0u, 0x74A5940Eu, kFrontRoom }, // belly
        { Kind::Fat,    0xB0C81E7Fu, 0x9FFEC641u, kSideRoom  }, // love handles
        { Kind::Fat,    0x0978BF99u, 0x596B89F1u, kSideRoom  }, // hips
        { Kind::Fat,    0xB65F7951u, 0x1D70BFC2u, kSideRoom  }, // butt
        { Kind::Fat,    0x525A6395u, 0x7636CA63u, kSideRoom  }, // thighs
        { Kind::Fat,    0x4C92B04Au, 0xB3925C52u, kFree      }, // calves
        { Kind::Fat,    0x6D8264CAu, 0xFB039566u, kFree      }, // shoulders
        { Kind::Fat,    0xC8A41369u, 0x5A7029E5u, kFrontRoom }, // upper arms
        { Kind::Fat,    0x7E5F130Bu, 0x49C5AC98u, kFrontRoom }, // forearms
        { Kind::Fat,    0x722B3991u, 0xE79422CFu, kSideRoom  }, // back
        { Kind::Fat,    0x334633C1u, 0xEFC4DBFFu, kFree      }, // neck
        { Kind::Muscle, 0xF8CA1901u, 0u,          kSideRoom  }, // chest
        { Kind::Muscle, 0x860A629Au, 0u,          kFrontRoom }, // belly
        { Kind::Muscle, 0x3F088CD7u, 0u,          kSideRoom  }, // love handles
        { Kind::Muscle, 0xFC1AAED3u, 0u,          kSideRoom  }, // hips
        { Kind::Muscle, 0x2267FEEBu, 0u,          kSideRoom  }, // butt
        { Kind::Muscle, 0x9E37DC2Eu, 0u,          kSideRoom  }, // thighs
        { Kind::Muscle, 0x798AA11Fu, 0u,          kFree      }, // calves
        { Kind::Muscle, 0xAB82DA7Bu, 0u,          kFree      }, // shoulders
        { Kind::Muscle, 0x37657A6Bu, 0u,          kFrontRoom }, // upper arms
        { Kind::Muscle, 0xC0FD5915u, 0u,          kFree      }, // biceps
        { Kind::Muscle, 0xA981E727u, 0u,          kFree      }, // triceps
        { Kind::Muscle, 0x33C4E1EAu, 0u,          kFrontRoom }, // forearms
        { Kind::Muscle, 0x083E8443u, 0u,          kSideRoom  }, // back
        { Kind::Muscle, 0x97D111CFu, 0u,          kFree      }, // neck
    };

    struct Shape
    {
        int fat = 0;
        int muscle = 0;
        bool Own() const { return fat == 0 && muscle == 0; }
        bool operator==(const Shape& o) const { return fat == o.fat && muscle == o.muscle; }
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

    inline uintptr_t ComponentOf(uintptr_t obj, uint8_t type)
    {
        if (!obj) return 0;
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
        if (!holder) return 0;
        uintptr_t animated = ComponentOf(ReadRaw<uintptr_t>(holder + 8), objectType);
        if (!animated) return 0;
        uintptr_t stores = ReadRaw<uintptr_t>(animated + 0x18);
        if (!stores) return 0;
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
        if (!list || !values || !count || count > kMostEntries)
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

    inline void ComputeAmounts(const Shape& s, float room, float& outFat, float& outMuscle)
    {
        auto scaled = [](int pct, float less, float more) {
            pct = std::clamp(pct, kPctMin, kPctMax);
            return (static_cast<float>(pct) / 100.0f) * ((pct < 0) ? less : more);
        };
        float f = scaled(s.fat, kFatLess, kFatMore);
        float m = scaled(s.muscle, kMuscleLess, kMuscleMore);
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
        if (!store) return false;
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
            bool isFat = (c.kind == Kind::Fat);
            int pct = isFat ? s.fat : s.muscle;
            if (!pct && !inp.written) continue;

            float addF = 0.0f, addM = 0.0f;
            ComputeAmounts(s, c.room, addF, addM);
            float add = isFat ? addF : addM;
            if (i % 2) add = std::max(-add, 0.0f);
            else if (c.less && readings[i + 1].present) add = std::max(add, 0.0f);

            float want = pct ? std::clamp(inp.own + add, kLowest, kHighest) : inp.own;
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
        if (!store || !ReadReadings(store, readings)) return false;
        for (size_t i = 0; i < kInputCount; ++i)
            if (h.inputs[i].written && h.inputs[i].known && readings[i].present)
                setFn(store, InputId(i), h.inputs[i].own);
        h.Forget();
        return true;
    }

    // POD-only SEH wrapper (no C++ destructors inside __try)
    inline bool SafeApplyBodyStore(uint64_t base, Ped ped, Holder* holder, const Shape* shape, bool doRestore, uint64_t now, bool* outFaulted, DWORD* outExc)
    {
        __try
        {
            alignas(16) const Ped ref = ped;
            using PedFromRefFn = uintptr_t(*)(const Ped*);
            using EntityFromIdFn = uintptr_t(*)(uint32_t);
            uintptr_t obj = reinterpret_cast<PedFromRefFn>(base + kRvaPedFromRef)(&ref);
            uint32_t id = obj ? *reinterpret_cast<const uint32_t*>(obj + kOffPedEntityId) : 0u;
            if (!id) return false;
            uintptr_t entity = reinterpret_cast<EntityFromIdFn>(base + kRvaEntityFromId)(id);
            if (!entity) return false;
            uint8_t et = *reinterpret_cast<const uint8_t*>(base + kRvaEntityType);
            uint8_t ot = *reinterpret_cast<const uint8_t*>(base + kRvaObjectType);
            uint8_t st = *reinterpret_cast<const uint8_t*>(base + kRvaStoreType);
            uintptr_t store = StoreOf(entity, et, ot, st);
            if (!store) return false;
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

    struct CharacterSlot
    {
        Holder holder;
        Ped ped = {};
    };

    struct Engine
    {
        int codeState = 0; // 0=unchecked, 1=ok, -1=mismatch
        bool faulted = false;
        CharacterSlot chars[kCharCount] = {};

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

        static bool PedExists(const Ped& p)
        {
            return p.valid() && ENTITY::DOES_ENTITY_EXIST(p) != FALSE;
        }

        static bool IsCharModel(const Ped& p, int idx)
        {
            return PedExists(p) && ENTITY::GET_ENTITY_MODEL(p) == kModels[idx];
        }

        static int CharOf(const Ped& p)
        {
            uint64_t mdl = ENTITY::GET_ENTITY_MODEL(p);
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
                return;
            }
            DWORD exc = 0;
            Shape dummy{};
            SafeApplyBodyStore(base, c.ped, &c.holder, &dummy, true, 0, &faulted, &exc);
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
                if (!wanted[i].Own() || chars[i].holder.Holding())
                    anyWork = true;
            }
            if (!anyWork)
                return;

            for (int i = 0; i < kCharCount; ++i)
            {
                if (wanted[i].Own() && chars[i].holder.Holding())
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
                CharacterSlot& slot = chars[i];
                if (target != slot.ped)
                {
                    slot.ped = target;
                    slot.holder.NewBody();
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
            }
        }

        void Shutdown(uint64_t base, size_t imgSize)
        {
            if (faulted || !CheckCodeBytes(base, imgSize))
                return;
            for (int i = 0; i < kCharCount; ++i)
                if (chars[i].holder.Holding())
                    GiveBack(base, i);
        }
    };
} // namespace sado_body
