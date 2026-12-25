#pragma once
#include <windows.h>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <deque>
#include "natives.h"

// GTA 6 Build 1.0.2.1 (1794606036) Takim Elbise & Kombin Motoru (Jason & Lucia)
// MetaPed 12-byte item streaming + direct merge/stack applier (SEH korumali).
namespace sado_suits
{
    enum SuitSlot : uint8_t
    {
        SLOT_JACKET = 0, // Takim Ceket / Blazer
        SLOT_SHIRT  = 1, // Resmi Gomlek
        SLOT_PANTS  = 2, // Kumas Pantolon / Kalem Etek
        SLOT_SHOES  = 3, // Klasik Ayakkabi / Oxford
    };

    enum SuitGender : uint8_t
    {
        GENDER_MALE   = 0, // Jason
        GENDER_FEMALE = 1, // Lucia
    };

    struct SuitComboDef
    {
        const char* trName;
        const char* trDesc;
        uint8_t gender; // 0=Jason, 1=Lucia
        uint32_t jacketHash;
        uint32_t shirtHash;
        uint32_t pantsHash;
        uint32_t shoesHash;
    };

    struct SuitPieceDef
    {
        const char* trName;
        const char* trDesc;
        uint8_t gender; // 0=Jason, 1=Lucia
        uint8_t slot;   // SuitSlot
        uint32_t itemHash;
    };

    // ---- Dogrulanmis Build 1.0.2.1 Hazir Takim Elbise Kombinleri (Jason & Lucia) ----
    constexpr SuitComboDef kSuitCombos[] = {
        // ==================== JASON (ERKEK) KOMBINLERI ====================
        {
            "Klasik Siyah Takım",
            "Siyah ceket + beyaz gömlek + siyah kumaş pantolon + siyah Oxford.",
            GENDER_MALE, 0x7486532Fu, 0x42927735u, 0x0E4CE3C3u, 0xAA3D323Fu
        },
        {
            "Simsiyah John Wick Takım",
            "Siyah ceket #02 + siyah gömlek + siyah pantolon + siyah Oxford.",
            GENDER_MALE, 0x822F6E81u, 0x34CC5BA9u, 0x2BDB9191u, 0xAA3D323Fu
        },
        {
            "Lacivert İş Takımı",
            "Lacivert ceket + beyaz gömlek + lacivert pantolon + kahverengi ayakkabı.",
            GENDER_MALE, 0x5ADDA0FEu, 0x502C7A23u, 0x26727434u, 0x20FBB4A3u
        },
        {
            "Beyaz Vice City Takımı",
            "Beyaz takım ceket + siyah gömlek + beyaz pantolon + siyah Oxford.",
            GENDER_MALE, 0xB9DC5EFAu, 0x6F314202u, 0x553B6450u, 0xAA3D323Fu
        },
        {
            "Tam Beyaz VIP Takım",
            "Beyaz ceket #02 + beyaz gömlek + beyaz pantolon + beyaz klasik ayakkabı.",
            GENDER_MALE, 0xFDDC53D6u, 0x42927735u, 0x56692E76u, 0x082967B1u
        },
        {
            "Gri İtalyan Takımı",
            "Gri takım ceket + beyaz gömlek + gri pantolon + siyah Oxford.",
            GENDER_MALE, 0x08B17DD3u, 0xA1A426E7u, 0x8E52BB0Fu, 0xAA3D323Fu
        },
        {
            "Antrasit Gri & Siyah Takım",
            "Gri ceket #02 + siyah gömlek + siyah pantolon + siyah Oxford.",
            GENDER_MALE, 0x607CF1F2u, 0x34CC5BA9u, 0x4506512Du, 0xAA3D323Fu
        },
        {
            "Mavi Modern Takım",
            "Mavi takım ceket + mavi gömlek + mavi pantolon + klasik Oxford.",
            GENDER_MALE, 0x50B48CACu, 0x0D778A04u, 0x14D3D0F7u, 0xA597E8F8u
        },
        {
            "Kahverengi Klasik Takım",
            "Kahverengi ceket + krem gömlek + kahverengi pantolon + kahverengi ayakkabı.",
            GENDER_MALE, 0x4C22A5E7u, 0x630A3308u, 0x6DCB9FCFu, 0x20FBB4A3u
        },
        {
            "Haki Yazlık Takım",
            "Haki ceket + beyaz gömlek + haki pantolon + klasik Oxford #02.",
            GENDER_MALE, 0x531556EBu, 0x42927735u, 0x52DCCD08u, 0xF968AEB4u
        },
        {
            "Zeytin Yeşili Takım",
            "Zeytin yeşili ceket + siyah gömlek + zeytin pantolon + siyah Oxford.",
            GENDER_MALE, 0x2520B585u, 0x34CC5BA9u, 0x9050DA7Au, 0xAA3D323Fu
        },
        {
            "Altın VIP Takım",
            "Altın takım ceket + siyah gömlek + siyah pantolon + siyah Oxford.",
            GENDER_MALE, 0x4E5807F7u, 0x34CC5BA9u, 0x0E4CE3C3u, 0xAA3D323Fu
        },
        {
            "Pembe Vice City Takımı",
            "Pembe takım ceket + beyaz gömlek + pembe pantolon + beyaz ayakkabı.",
            GENDER_MALE, 0xE4E40FCAu, 0x42927735u, 0x3A8AAEEFu, 0x082967B1u
        },
        {
            "Siyah Blazer & Gri Kombin",
            "Siyah blazer + mavi gömlek + gri pantolon + siyah Oxford.",
            GENDER_MALE, 0x9519B992u, 0x0D778A04u, 0x8E52BB0Fu, 0xAA3D323Fu
        },
        {
            "Beyaz Blazer & Lacivert Kombin",
            "Beyaz blazer + lacivert gömlek + lacivert pantolon + kahverengi ayakkabı.",
            GENDER_MALE, 0x4D41FCECu, 0xFFBEEE93u, 0x26727434u, 0x20FBB4A3u
        },
        {
            "Yeşil Kulüp Takımı",
            "Yeşil takım ceket + beyaz gömlek + siyah pantolon + siyah Oxford.",
            GENDER_MALE, 0xAC0C448Au, 0x42927735u, 0x0E4CE3C3u, 0xAA3D323Fu
        },

        // ==================== LUCIA (KADIN) KOMBINLERI ====================
        {
            "Siyah Yönetici Blazer Takım",
            "Siyah blazer + beyaz gömlek + siyah kumaş pantolon + siyah klasik ayakkabı.",
            GENDER_FEMALE, 0x4CCBB1A8u, 0xAF0A0CF2u, 0x6E3733F4u, 0x01732501u
        },
        {
            "Simsiyah Klasik Takım",
            "Siyah takım ceket + siyah gömlek + siyah kumaş pantolon + siyah ayakkabı.",
            GENDER_FEMALE, 0x91D6C617u, 0x249D1F28u, 0xA86884D4u, 0x0277EB31u
        },
        {
            "Siyah Blazer & Kalem Etek",
            "Siyah blazer #03 + beyaz gömlek + siyah kalem etek + siyah klasik ayakkabı.",
            GENDER_FEMALE, 0x999ECB4Du, 0xE62D5228u, 0x840F48ACu, 0x01732501u
        },
        {
            "Beyaz Vice City Blazer Takım",
            "Beyaz blazer + beyaz gömlek + beyaz kumaş pantolon + beyaz ayakkabı.",
            GENDER_FEMALE, 0x283DEC85u, 0xAF0A0CF2u, 0x85B4BF6Du, 0x095094FEu
        },
        {
            "Beyaz Blazer & Siyah Kombin",
            "Beyaz blazer #02 + siyah gömlek + siyah pantolon + siyah klasik ayakkabı.",
            GENDER_FEMALE, 0xC19F9B4Eu, 0x249D1F28u, 0x6E3733F4u, 0x01732501u
        },
        {
            "Kırmızı Güç Takımı",
            "Kırmızı blazer + beyaz gömlek + kırmızı kumaş pantolon + kırmızı ayakkabı.",
            GENDER_FEMALE, 0xB81A5005u, 0xAF0A0CF2u, 0xD7476291u, 0x4D28A924u
        },
        {
            "Kırmızı Blazer & Siyah Etek",
            "Kırmızı blazer + siyah gömlek + siyah kalem etek + siyah klasik ayakkabı.",
            GENDER_FEMALE, 0xB81A5005u, 0x249D1F28u, 0x880C0CDBu, 0x01732501u
        },
        {
            "Pembe Vice City Takımı",
            "Pembe blazer + beyaz gömlek + pembe kumaş pantolon + pembe ayakkabı.",
            GENDER_FEMALE, 0x2A8310C1u, 0xAF0A0CF2u, 0x1B0B63F0u, 0x03A51574u
        },
        {
            "Mavi Ofis Takımı",
            "Mavi blazer + beyaz gömlek + mavi kumaş pantolon + siyah klasik ayakkabı.",
            GENDER_FEMALE, 0x7027E3E8u, 0xF92F9309u, 0x3573D0FEu, 0x01732501u
        },
        {
            "Gri Klasik Takım",
            "Gri blazer + beyaz gömlek + gri kumaş pantolon + siyah klasik ayakkabı.",
            GENDER_FEMALE, 0x5E35547Bu, 0xAF0A0CF2u, 0xF5231E70u, 0x01732501u
        },
        {
            "Kahverengi Şık Takım",
            "Kahverengi blazer + haki gömlek + kahverengi pantolon + siyah ayakkabı.",
            GENDER_FEMALE, 0x2F837714u, 0x48314B75u, 0x227BF921u, 0x01732501u
        },
        {
            "Haki Yazlık Takım",
            "Haki takım ceket + beyaz gömlek + haki pantolon + beyaz klasik ayakkabı.",
            GENDER_FEMALE, 0x88C9200Bu, 0xAF0A0CF2u, 0x03E1DF4Bu, 0x095094FEu
        },
        {
            "Mor VIP Blazer Takım",
            "Mor blazer + siyah gömlek + siyah kumaş pantolon + siyah klasik ayakkabı.",
            GENDER_FEMALE, 0xA6BE62EEu, 0x249D1F28u, 0x6E3733F4u, 0x01732501u
        },
        {
            "Zeytin Yeşili Takım",
            "Zeytin yeşili blazer + beyaz gömlek + zeytin pantolon + siyah ayakkabı.",
            GENDER_FEMALE, 0x4DDB4AAEu, 0xAF0A0CF2u, 0x10B0D58Bu, 0x01732501u
        },
    };

    constexpr int kSuitComboCount = (int)(sizeof(kSuitCombos) / sizeof(kSuitCombos[0]));

    // ---- Dogrulanmis Build 1.0.2.1 Sik Dekolte & Gece Kiyafet Kombinleri (Lucia) ----
    // jacketHash == 0 ise onceki ceket/blazer kategorisi (0xB82D0DBA) otomatik cikarilir.
    constexpr SuitComboDef kChicCombos[] = {
        {
            "Kırmızı Gece Kokteyl Elbisesi #01",
            "Şık kırmızı kokteyl elbisesi + kırmızı klasik ayakkabı.",
            GENDER_FEMALE, 0u, 0x35F03B3Fu, 0u, 0x4D28A924u
        },
        {
            "Kırmızı Gece Kokteyl Elbisesi #02",
            "Zarif kırmızı gece kokteyl elbisesi #02 + kırmızı ayakkabı.",
            GENDER_FEMALE, 0u, 0x9F5CB215u, 0u, 0x4D28A924u
        },
        {
            "Kırmızı Gala Kokteyl Elbisesi #03",
            "Gösterişli kırmızı gala kokteyl elbisesi + siyah klasik ayakkabı.",
            GENDER_FEMALE, 0u, 0xC8AAA854u, 0u, 0x01732501u
        },
        {
            "Kırmızı Dekolte Kokteyl #04",
            "Şık kırmızı dekolte kokteyl elbisesi #04 + kırmızı ayakkabı.",
            GENDER_FEMALE, 0u, 0xE39CFEBAu, 0u, 0x4D28A924u
        },
        {
            "Kırmızı VIP Kokteyl #05",
            "VIP kırmızı gece elbisesi #05 + siyah klasik ayakkabı.",
            GENDER_FEMALE, 0u, 0xE9FC5726u, 0u, 0x01732501u
        },
        {
            "Siyah Gece Kokteyl Elbisesi #01",
            "Klasik siyah gece kokteyl elbisesi + siyah klasik ayakkabı.",
            GENDER_FEMALE, 0u, 0x07E3474Au, 0u, 0x01732501u
        },
        {
            "Siyah Gece Kokteyl Elbisesi #02",
            "Şık siyah gece kokteyl elbisesi #02 + siyah klasik ayakkabı.",
            GENDER_FEMALE, 0u, 0x1BDEA9BFu, 0u, 0x0277EB31u
        },
        {
            "Siyah Dekolte Kokteyl #03",
            "Zarif siyah kokteyl elbisesi #03 + siyah klasik ayakkabı.",
            GENDER_FEMALE, 0u, 0x59E8C019u, 0u, 0x01732501u
        },
        {
            "Siyah Gala Kokteyl #04",
            "Siyah gala gece elbisesi #04 + siyah klasik ayakkabı.",
            GENDER_FEMALE, 0u, 0x5B36BABDu, 0u, 0x0277EB31u
        },
        {
            "Siyah VIP Kokteyl #05",
            "VIP siyah gece elbisesi #05 + siyah klasik ayakkabı.",
            GENDER_FEMALE, 0u, 0xFE834C66u, 0u, 0x01732501u
        },
        {
            "Beyaz Vice City Kokteyl Elbisesi",
            "Parlak beyaz kokteyl elbisesi + beyaz klasik ayakkabı.",
            GENDER_FEMALE, 0u, 0xC5240D76u, 0u, 0x095094FEu
        },
        {
            "Pembe Parti Kokteyl Elbisesi",
            "Vice City pembe kokteyl elbisesi + pembe klasik ayakkabı.",
            GENDER_FEMALE, 0u, 0x0C6E1C09u, 0u, 0x03A51574u
        },
        {
            "Zümrüt Yeşili Kokteyl Elbisesi",
            "Şık zümrüt yeşili kokteyl elbisesi + siyah klasik ayakkabı.",
            GENDER_FEMALE, 0u, 0x64187FB3u, 0u, 0x01732501u
        },
        {
            "Turuncu Yazlık Kokteyl Elbisesi",
            "Canlı turuncu yazlık kokteyl elbisesi + beyaz klasik ayakkabı.",
            GENDER_FEMALE, 0u, 0x14DF89B3u, 0u, 0x095094FEu
        },
        {
            "Siyah Mini Gece Elbisesi #01",
            "Modern siyah mini gece elbisesi + siyah klasik ayakkabı.",
            GENDER_FEMALE, 0u, 0x2C868A97u, 0u, 0x01732501u
        },
        {
            "Siyah Mini Gece Elbisesi #02",
            "Şık siyah mini gece elbisesi #02 + siyah klasik ayakkabı.",
            GENDER_FEMALE, 0u, 0x2E686ADDu, 0u, 0x0277EB31u
        },
        {
            "Kırmızı Mini Gece Elbisesi",
            "Dikkat çekici kırmızı mini gece elbisesi + kırmızı ayakkabı.",
            GENDER_FEMALE, 0u, 0x6970846Au, 0u, 0x4D28A924u
        },
        {
            "Beyaz Mini Gece Elbisesi",
            "Zarif beyaz mini gece elbisesi + beyaz klasik ayakkabı.",
            GENDER_FEMALE, 0u, 0x3E552E34u, 0u, 0x095094FEu
        },
        {
            "Mor Gece Mini Elbisesi",
            "Şık mor gece mini elbisesi + siyah klasik ayakkabı.",
            GENDER_FEMALE, 0u, 0x219574E1u, 0u, 0x01732501u
        },
        {
            "Lacivert Gece Mini Elbisesi",
            "Koyu lacivert mini elbise + siyah klasik ayakkabı.",
            GENDER_FEMALE, 0u, 0xF8A5EB55u, 0u, 0x01732501u
        },
        {
            "Siyah Crop Üst & Dar Siyah Etek",
            "Siyah dekolte crop üst + siyah dar tüp etek + siyah ayakkabı.",
            GENDER_FEMALE, 0u, 0x84807AF7u, 0x42E3E18Fu, 0x01732501u
        },
        {
            "Kırmızı Crop Üst & Siyah Kalem Etek",
            "Kırmızı crop üst + siyah kalem etek + kırmızı klasik ayakkabı.",
            GENDER_FEMALE, 0u, 0x3AFB1023u, 0x840F48ACu, 0x4D28A924u
        },
        {
            "Beyaz Crop Üst & Kırmızı Kalem Etek",
            "Beyaz crop üst + kırmızı kalem etek + beyaz klasik ayakkabı.",
            GENDER_FEMALE, 0u, 0x1546D86Bu, 0x26660A2Au, 0x095094FEu
        },
        {
            "Siyah Kadife Ceket & Crop Gece Kombini",
            "Siyah kadife ceket + siyah crop üst + siyah dar etek + siyah ayakkabı.",
            GENDER_FEMALE, 0xB577082Fu, 0x8BCE0286u, 0x42E3E18Fu, 0x01732501u
        },
    };

    constexpr int kChicComboCount = (int)(sizeof(kChicCombos) / sizeof(kChicCombos[0]));

    // ---- Tekil Takim Elbise Parcalari (Kendi Kombinini Olustur) ----
    constexpr SuitPieceDef kSuitPieces[] = {
        // ---- JASON CEKETLER & BLAZERLAR ----
        { "Siyah Takım Ceket #01",      "Klasik siyah kesim takım elbise ceketi.",      GENDER_MALE, SLOT_JACKET, 0x7486532Fu },
        { "Siyah Takım Ceket #02",      "Modern siyah takım elbise ceketi.",            GENDER_MALE, SLOT_JACKET, 0x822F6E81u },
        { "Siyah Takım Ceket #03",      "Resmi siyah takım elbise ceketi.",             GENDER_MALE, SLOT_JACKET, 0xFEC167A3u },
        { "Siyah Blazer Ceket",         "Şık siyah blazer ceket.",                      GENDER_MALE, SLOT_JACKET, 0x9519B992u },
        { "Lacivert Takım Ceket #01",   "Koyu lacivert iş takımı ceketi.",              GENDER_MALE, SLOT_JACKET, 0x5ADDA0FEu },
        { "Lacivert Takım Ceket #02",   "Alternatif lacivert takım ceketi.",            GENDER_MALE, SLOT_JACKET, 0x5C60A408u },
        { "Beyaz Takım Ceket #01",      "Vice City stili beyaz takım ceketi.",          GENDER_MALE, SLOT_JACKET, 0xB9DC5EFAu },
        { "Beyaz Takım Ceket #02",      "Parlak beyaz resmi takım ceketi.",             GENDER_MALE, SLOT_JACKET, 0xFDDC53D6u },
        { "Beyaz Blazer Ceket",         "Beyaz spor-resmi blazer ceket.",               GENDER_MALE, SLOT_JACKET, 0x4D41FCECu },
        { "Gri Takım Ceket #01",        "Klasik gri İtalyan kesim ceket.",              GENDER_MALE, SLOT_JACKET, 0x08B17DD3u },
        { "Gri Takım Ceket #02",        "Koyu antrasit gri takım ceketi.",              GENDER_MALE, SLOT_JACKET, 0x607CF1F2u },
        { "Gri Blazer Ceket",           "Gri blazer ceket.",                            GENDER_MALE, SLOT_JACKET, 0x522B554Fu },
        { "Mavi Takım Ceket",           "Canlı mavi takım elbise ceketi.",              GENDER_MALE, SLOT_JACKET, 0x50B48CACu },
        { "Kahverengi Takım Ceket",     "Klasik kahverengi takım ceketi.",              GENDER_MALE, SLOT_JACKET, 0x4C22A5E7u },
        { "Haki Takım Ceket",           "Yazlık haki takım ceketi.",                    GENDER_MALE, SLOT_JACKET, 0x531556EBu },
        { "Zeytin Yeşili Takım Ceket",  "Zeytin yeşili takım ceketi.",                  GENDER_MALE, SLOT_JACKET, 0x2520B585u },
        { "Altın VIP Takım Ceket",      "Gösterişli altın rengi takım ceketi.",         GENDER_MALE, SLOT_JACKET, 0x4E5807F7u },
        { "Yeşil Takım Ceket",          "Zümrüt yeşili takım ceketi.",                  GENDER_MALE, SLOT_JACKET, 0xAC0C448Au },
        { "Pembe Vice Takım Ceket",     "Vice City pembe takım ceketi.",                GENDER_MALE, SLOT_JACKET, 0xE4E40FCAu },

        // ---- LUCIA BLAZERLAR & CEKETLER ----
        { "Siyah Blazer #01",           "Klasik siyah kadın blazer ceket.",             GENDER_FEMALE, SLOT_JACKET, 0x4CCBB1A8u },
        { "Siyah Blazer #03",           "Şık siyah ofis blazer ceketi.",                GENDER_FEMALE, SLOT_JACKET, 0x999ECB4Du },
        { "Siyah Blazer #04",           "Modern siyah blazer ceket.",                   GENDER_FEMALE, SLOT_JACKET, 0x9D080C67u },
        { "Siyah Takım Ceket #04",      "Resmi siyah kadın takım ceketi.",              GENDER_FEMALE, SLOT_JACKET, 0x91D6C617u },
        { "Beyaz Blazer #01",           "Beyaz Vice City blazer ceket.",                GENDER_FEMALE, SLOT_JACKET, 0x283DEC85u },
        { "Beyaz Blazer #02",           "Alternatif beyaz blazer ceket.",               GENDER_FEMALE, SLOT_JACKET, 0xC19F9B4Eu },
        { "Kırmızı Blazer",             "Dikkat çekici kırmızı blazer ceket.",          GENDER_FEMALE, SLOT_JACKET, 0xB81A5005u },
        { "Pembe Blazer",               "Vice City pembe blazer ceket.",                GENDER_FEMALE, SLOT_JACKET, 0x2A8310C1u },
        { "Mavi Blazer",                "Mavi ofis blazer ceketi.",                     GENDER_FEMALE, SLOT_JACKET, 0x7027E3E8u },
        { "Gri Blazer",                 "Klasik gri blazer ceket.",                     GENDER_FEMALE, SLOT_JACKET, 0x5E35547Bu },
        { "Kahverengi Blazer",          "Kahverengi şık blazer ceket.",                 GENDER_FEMALE, SLOT_JACKET, 0x2F837714u },
        { "Haki Takım Ceket",           "Yazlık haki takım ceketi.",                    GENDER_FEMALE, SLOT_JACKET, 0x88C9200Bu },
        { "Mor Blazer",                 "VIP mor blazer ceket.",                        GENDER_FEMALE, SLOT_JACKET, 0xA6BE62EEu },
        { "Zeytin Yeşili Blazer",       "Zeytin yeşili blazer ceket.",                  GENDER_FEMALE, SLOT_JACKET, 0x4DDB4AAEu },

        // ---- JASON RESMI GOMLEKLER ----
        { "Beyaz Resmi Gömlek #01",     "Klasik beyaz takım elbise gömleği.",           GENDER_MALE, SLOT_SHIRT, 0x42927735u },
        { "Beyaz Resmi Gömlek #02",     "İnce kesim beyaz resmi gömlek.",               GENDER_MALE, SLOT_SHIRT, 0x502C7A23u },
        { "Siyah Resmi Gömlek #01",     "Siyah klasik takım gömleği.",                  GENDER_MALE, SLOT_SHIRT, 0x34CC5BA9u },
        { "Siyah Resmi Gömlek #02",     "Alternatif siyah resmi gömlek.",               GENDER_MALE, SLOT_SHIRT, 0x6F314202u },
        { "Mavi Resmi Gömlek #01",      "Açık mavi resmi gömlek.",                      GENDER_MALE, SLOT_SHIRT, 0x0D778A04u },
        { "Lacivert Resmi Gömlek",      "Koyu lacivert resmi gömlek.",                  GENDER_MALE, SLOT_SHIRT, 0xFFBEEE93u },
        { "Krem Resmi Gömlek",          "Krem tonlu klasik gömlek.",                    GENDER_MALE, SLOT_SHIRT, 0x630A3308u },
        { "Kırmızı Resmi Gömlek",       "Kırmızı resmi gömlek.",                        GENDER_MALE, SLOT_SHIRT, 0x3B48E5A6u },
        { "Haki Resmi Gömlek",          "Haki tonlu resmi gömlek.",                     GENDER_MALE, SLOT_SHIRT, 0x2A05431Fu },

        // ---- LUCIA RESMI GOMLEKLER ----
        { "Beyaz Resmi Gömlek #04",     "Klasik beyaz kadın resmi gömleği.",            GENDER_FEMALE, SLOT_SHIRT, 0xAF0A0CF2u },
        { "Beyaz Resmi Gömlek #05",     "Şık beyaz ofis gömleği.",                      GENDER_FEMALE, SLOT_SHIRT, 0xE62D5228u },
        { "Beyaz Resmi Gömlek #06",     "Alternatif beyaz resmi gömlek.",               GENDER_FEMALE, SLOT_SHIRT, 0xF92F9309u },
        { "Siyah Resmi Gömlek #04",     "Siyah kadın takım gömleği.",                   GENDER_FEMALE, SLOT_SHIRT, 0x249D1F28u },
        { "Haki Resmi Gömlek #03",      "Haki kadın resmi gömleği.",                    GENDER_FEMALE, SLOT_SHIRT, 0x48314B75u },
        { "Klasik Resmi Gömlek #01",    "Düğmeli resmi kadın gömleği.",                 GENDER_FEMALE, SLOT_SHIRT, 0x55136539u },
        { "Siyah Dekolte Crop Üst #01", "Şık siyah askılı crop üst.",                   GENDER_FEMALE, SLOT_SHIRT, 0x84807AF7u },
        { "Siyah Dekolte Crop Üst #02", "Alternatif siyah dekolte crop üst.",           GENDER_FEMALE, SLOT_SHIRT, 0x8BCE0286u },
        { "Kırmızı Dekolte Crop Üst",   "Canlı kırmızı askılı crop üst.",               GENDER_FEMALE, SLOT_SHIRT, 0x3AFB1023u },
        { "Beyaz Dekolte Crop Üst",     "Şık beyaz askılı crop üst.",                   GENDER_FEMALE, SLOT_SHIRT, 0x1546D86Bu },
        { "Mor Dekolte Crop Üst",       "Şık mor askılı crop üst.",                     GENDER_FEMALE, SLOT_SHIRT, 0xF1B9B653u },
        { "Pembe Crop Gömlek",          "Açık pembe şık crop gömlek.",                  GENDER_FEMALE, SLOT_SHIRT, 0x967D4685u },
        { "Beyaz Crop Gömlek",          "Şık beyaz crop gömlek.",                       GENDER_FEMALE, SLOT_SHIRT, 0x8E967C99u },

        // ---- JASON KUMAS PANTOLONLAR ----
        { "Siyah Kumaş Pantolon #01",   "Klasik siyah takım elbise pantolonu.",         GENDER_MALE, SLOT_PANTS, 0x0E4CE3C3u },
        { "Siyah Kumaş Pantolon #02",   "Dar kesim siyah kumaş pantolon.",              GENDER_MALE, SLOT_PANTS, 0x2BDB9191u },
        { "Lacivert Kumaş Pantolon",    "Lacivert takım pantolonu.",                    GENDER_MALE, SLOT_PANTS, 0x26727434u },
        { "Beyaz Kumaş Pantolon #01",   "Beyaz Vice City takım pantolonu.",             GENDER_MALE, SLOT_PANTS, 0x553B6450u },
        { "Gri Kumaş Pantolon #01",     "Gri klasik kumaş pantolon.",                   GENDER_MALE, SLOT_PANTS, 0x8E52BB0Fu },
        { "Mavi Kumaş Pantolon",        "Mavi takım pantolonu.",                        GENDER_MALE, SLOT_PANTS, 0x14D3D0F7u },
        { "Kahverengi Kumaş Pantolon",  "Kahverengi klasik kumaş pantolon.",            GENDER_MALE, SLOT_PANTS, 0x6DCB9FCFu },
        { "Haki Kumaş Pantolon",        "Haki yazlık kumaş pantolon.",                  GENDER_MALE, SLOT_PANTS, 0x52DCCD08u },
        { "Zeytin Kumaş Pantolon",      "Zeytin yeşili kumaş pantolon.",                GENDER_MALE, SLOT_PANTS, 0x9050DA7Au },
        { "Pembe Kumaş Pantolon",       "Vice City pembe kumaş pantolon.",              GENDER_MALE, SLOT_PANTS, 0x3A8AAEEFu },
        { "Krem Kumaş Pantolon",        "Krem rengi kumaş pantolon.",                   GENDER_MALE, SLOT_PANTS, 0x3266B406u },

        // ---- LUCIA KUMAS PANTOLONLAR & KALEM ETEKLER ----
        { "Siyah Kumaş Pantolon #08",   "Klasik siyah kadın kumaş pantolonu.",          GENDER_FEMALE, SLOT_PANTS, 0x6E3733F4u },
        { "Siyah Kumaş Pantolon #09",   "Alternatif siyah kadın kumaş pantolonu.",      GENDER_FEMALE, SLOT_PANTS, 0xA86884D4u },
        { "Siyah Kalem Etek #01",       "Şık siyah resmi kalem etek.",                  GENDER_FEMALE, SLOT_PANTS, 0x840F48ACu },
        { "Siyah Kalem Etek #02",       "Alternatif siyah kalem etek.",                 GENDER_FEMALE, SLOT_PANTS, 0x880C0CDBu },
        { "Siyah Dar Tüp Etek #01",     "Şık vücuda oturan siyah tüp etek.",            GENDER_FEMALE, SLOT_PANTS, 0x42E3E18Fu },
        { "Kırmızı Kalem Etek",         "Şık kırmızı kalem etek.",                      GENDER_FEMALE, SLOT_PANTS, 0x26660A2Au },
        { "Pembe Kalem Etek",           "Vice City pembe kalem etek.",                  GENDER_FEMALE, SLOT_PANTS, 0xAC75D41Au },
        { "Beyaz Kumaş Pantolon #03",   "Beyaz kadın kumaş pantolonu.",                 GENDER_FEMALE, SLOT_PANTS, 0x85B4BF6Du },
        { "Lacivert Kumaş Pantolon",    "Lacivert kadın kumaş pantolonu.",              GENDER_FEMALE, SLOT_PANTS, 0x83865E92u },
        { "Mavi Kumaş Pantolon",        "Mavi ofis kumaş pantolonu.",                   GENDER_FEMALE, SLOT_PANTS, 0x3573D0FEu },
        { "Gri Kumaş Pantolon",         "Gri kadın kumaş pantolonu.",                   GENDER_FEMALE, SLOT_PANTS, 0xF5231E70u },
        { "Kırmızı Kumaş Pantolon",     "Kırmızı kadın takım pantolonu.",               GENDER_FEMALE, SLOT_PANTS, 0xD7476291u },
        { "Pembe Kumaş Pantolon",       "Pembe Vice City kumaş pantolonu.",             GENDER_FEMALE, SLOT_PANTS, 0x1B0B63F0u },
        { "Kahverengi Kumaş Pantolon",  "Kahverengi kadın kumaş pantolonu.",            GENDER_FEMALE, SLOT_PANTS, 0x227BF921u },
        { "Haki Kumaş Pantolon",        "Haki kadın kumaş pantolonu.",                  GENDER_FEMALE, SLOT_PANTS, 0x03E1DF4Bu },
        { "Zeytin Kumaş Pantolon",      "Zeytin yeşili kadın kumaş pantolonu.",         GENDER_FEMALE, SLOT_PANTS, 0x10B0D58Bu },

        // ---- JASON KLASIK AYAKKABILAR ----
        { "Siyah Oxford Ayakkabı",      "Parlak siyah klasik takım elbise Oxford'u.",   GENDER_MALE, SLOT_SHOES, 0xAA3D323Fu },
        { "Klasik Oxford #01",          "Klasik Oxford erkek ayakkabısı.",              GENDER_MALE, SLOT_SHOES, 0xA597E8F8u },
        { "Klasik Oxford #02",          "Alternatif klasik Oxford ayakkabı.",           GENDER_MALE, SLOT_SHOES, 0xF968AEB4u },
        { "Kahverengi Klasik Ayakkabı", "Kahverengi takım elbise ayakkabısı.",          GENDER_MALE, SLOT_SHOES, 0x20FBB4A3u },
        { "Beyaz Klasik Ayakkabı",      "Beyaz takım elbise ayakkabısı.",               GENDER_MALE, SLOT_SHOES, 0x082967B1u },

        // ---- LUCIA KLASIK AYAKKABILAR ----
        { "Siyah Klasik Ayakkabı #01",  "Siyah resmi kadın ayakkabısı.",                GENDER_FEMALE, SLOT_SHOES, 0x01732501u },
        { "Siyah Klasik Ayakkabı #02",  "Alternatif siyah klasik kadın ayakkabısı.",    GENDER_FEMALE, SLOT_SHOES, 0x0277EB31u },
        { "Beyaz Klasik Ayakkabı",      "Beyaz klasik kadın ayakkabısı.",               GENDER_FEMALE, SLOT_SHOES, 0x095094FEu },
        { "Kırmızı Klasik Ayakkabı",    "Kırmızı klasik kadın ayakkabısı.",             GENDER_FEMALE, SLOT_SHOES, 0x4D28A924u },
        { "Pembe Klasik Ayakkabı",      "Pembe klasik kadın ayakkabısı.",               GENDER_FEMALE, SLOT_SHOES, 0x03A51574u },
    };

    constexpr int kSuitPieceCount = (int)(sizeof(kSuitPieces) / sizeof(kSuitPieces[0]));

    // ---- Build 1.0.2.1 (1794606036) MetaPed RVA Sabitleri ----
    constexpr uint64_t kRvaLocalPlayerPed         = 0x0AB56E38ull;
    constexpr uint64_t kRvaPedFromRef             = 0x0526E340ull;
    constexpr uint64_t kRvaGetPedMetapedComp      = 0x050A16E0ull;
    constexpr uint64_t kRvaGetPedMetapedData      = 0x00FE83B0ull;
    constexpr uint64_t kRvaGetMetapedType         = 0x02799490ull;
    constexpr uint64_t kRvaMetapedLookupItem      = 0x00065FB0ull;
    constexpr uint64_t kRvaMetapedValidateItemVar = 0x03E47940ull;
    constexpr uint64_t kRvaMetapedGetVariations   = 0x03E46030ull;
    constexpr uint64_t kRvaBuildItemHandle12b     = 0x01A67930ull;
    constexpr uint64_t kRvaSetHandleLodMask       = 0x03997E50ull;
    constexpr uint64_t kRvaRequestHandleStream    = 0x007A0E80ull;
    constexpr uint64_t kRvaIsHandleLoaded         = 0x019E4DD0ull;
    constexpr uint64_t kRvaApplyItemDirect        = 0x019E4E60ull;
    constexpr uint64_t kRvaPinOutfitRecord        = 0x01DB7CA0ull;
    constexpr uint64_t kRvaLookupMetapedOutfit    = 0x0075E940ull;
    constexpr uint64_t kRvaStreamApplyOutfit      = 0x02797AE0ull;
    constexpr uint64_t kRvaRemoveCategories       = 0x027AB720ull;
    constexpr uint32_t kCatJackets                = 0xB82D0DBAu;

    constexpr uint64_t kOffPedModelInfo           = 0x20ull;
    constexpr uint64_t kOffPedEntityId            = 0x9Cull;
    constexpr uint64_t kOffModelInfoId            = 0x5Cull;
    constexpr uint64_t kOffModelInfoHash64        = 0x60ull;
    constexpr uint64_t kOffMpItemParentHash       = 0x04ull;
    constexpr uint64_t kOffMpItemVarCount         = 0x0Cull;
    constexpr uint64_t kOffMpItemVarPtr           = 0x10ull;
    constexpr uint64_t kMpItemVarStride           = 0xB8ull;

    constexpr uint32_t kDefaultVarHash            = 0x44E21C90u;
    constexpr uint32_t kHiddenWearVarHash         = 0x6E40CCF6u;
    constexpr uint32_t kDefaultOutfitHash         = 0x2F6863DDu;

    struct MetaPedVarBuf
    {
        uint32_t cap;
        uint32_t count;
        uint32_t* data;
    };

    struct MetaPedOutfitHandle
    {
        uint32_t outfitHash;
        uint32_t metapedKey;
        uint32_t flags;
    };

    struct alignas(32) Zero32
    {
        uint8_t bytes[32];
    };

    struct ActiveStream
    {
        bool active = false;
        uint64_t ped = 0;
        uint32_t itemHash = 0;
        uint8_t handle12b[12] = {};
        int ticksLeft = 0;
    };

    inline bool IsPtrOk(uint64_t p)
    {
        return p >= 0x10000ull && p < 0x00007FFFFFFFFFFFull;
    }

    inline uint8_t NextLodFallback(uint8_t mask)
    {
        if (mask > 0x07u) return 0x07u;
        if (mask > 0x03u) return 0x03u;
        if (mask > 0x01u) return 0x01u;
        return 0u;
    }

    // POD-only SEH: Canli oyuncu CPed* cozumlemesi
    inline uint64_t ResolvePlayerPedSeh(uint64_t base, size_t imgSize, Ped me)
    {
        if (!base || imgSize < 0x0B000000ull) return 0;
        __try
        {
            if (me.valid())
            {
                alignas(16) const Ped ref = me;
                using PedFromRefFn = uint64_t(__fastcall*)(const Ped*);
                auto fn = reinterpret_cast<PedFromRefFn>(base + kRvaPedFromRef);
                uint64_t ped = fn(&ref);
                if (IsPtrOk(ped)) return ped;
            }
            uint64_t ped = *reinterpret_cast<const uint64_t*>(base + kRvaLocalPlayerPed);
            if (IsPtrOk(ped)) return ped;
        }
        __except (EXCEPTION_EXECUTE_HANDLER)
        {
            return 0;
        }
        return 0;
    }

    // POD-only SEH: Mevcut karakterin MetaPed cinsiyetini tespit et (0=Jason/Erkek, 1=Lucia/Kadin, -1=Bilinmiyor)
    inline int DetectPlayerGenderSeh(uint64_t base, size_t imgSize, Ped me)
    {
        uint64_t ped = ResolvePlayerPedSeh(base, imgSize, me);
        if (!IsPtrOk(ped)) return -1;
        __try
        {
            uint64_t mi = *reinterpret_cast<const uint64_t*>(ped + kOffPedModelInfo);
            if (!IsPtrOk(mi)) return -1;
            uint64_t h64 = *reinterpret_cast<const uint64_t*>(mi + kOffModelInfoHash64);
            if (h64 == 0x6B13B6B43F959856ull) return GENDER_FEMALE; // Lucia
            if (h64 == 0xFBF1DAE41545B75Dull) return GENDER_MALE;   // Jason
            if (h64 != 0)
            {
                using GetMpTypeFn = uint8_t(__fastcall*)(uint64_t);
                auto getType = reinterpret_cast<GetMpTypeFn>(base + kRvaGetMetapedType);
                uint8_t mt = getType(h64);
                return (mt == 1u) ? GENDER_FEMALE : GENDER_MALE;
            }
        }
        __except (EXCEPTION_EXECUTE_HANDLER)
        {
            return -1;
        }
        return -1;
    }

    // POD-only SEH: Tek bir MetaPed parcasinin handle'ini olusturup stream/apply baslatir.
    // Donus: 1 = hemen giydirildi, 2 = stream baslatildi (outActive dolu), 0 = basarisiz
    inline int BeginItemApplySeh(uint64_t base, size_t imgSize, Ped me, uint32_t itemHash, ActiveStream* outActive)
    {
        if (!base || imgSize < 0x0B000000ull || itemHash == 0 || !outActive) return 0;
        __try
        {
            uint64_t ped = ResolvePlayerPedSeh(base, imgSize, me);
            if (!IsPtrOk(ped)) return 0;

            uint32_t entId = *reinterpret_cast<const uint32_t*>(ped + kOffPedEntityId);
            if (entId == 0) return 0;

            using GetMpDataFn = uint64_t(__fastcall*)(uint32_t);
            auto getMpData = reinterpret_cast<GetMpDataFn>(base + kRvaGetPedMetapedData);
            if (!IsPtrOk(getMpData(entId))) return 0;

            uint64_t mi = *reinterpret_cast<const uint64_t*>(ped + kOffPedModelInfo);
            if (!IsPtrOk(mi)) return 0;
            uint64_t h64 = *reinterpret_cast<const uint64_t*>(mi + kOffModelInfoHash64);
            if (h64 == 0) return 0;

            using GetMpTypeFn = uint8_t(__fastcall*)(uint64_t);
            auto getType = reinterpret_cast<GetMpTypeFn>(base + kRvaGetMetapedType);
            uint8_t mpType = getType(h64);

            // Katalog dogrulama (once pedin kendi katalogu, sonra simetrik fallback)
            using LookupItemFn = uint64_t(__fastcall*)(uint8_t, uint32_t);
            auto lookupItem = reinterpret_cast<LookupItemFn>(base + kRvaMetapedLookupItem);
            uint8_t cands[3] = { mpType, (uint8_t)(mpType == 0u ? 1u : 0u), 2u };
            uint8_t effMpType = mpType;
            bool found = false;
            for (int ci = 0; ci < 3; ++ci)
            {
                if (IsPtrOk(lookupItem(cands[ci], itemHash)))
                {
                    effMpType = cands[ci];
                    found = true;
                    break;
                }
            }
            if (!found) return 0;

            // Varyasyon secimi: once native get_variations + raw info tablosu, sonra validate
            uint32_t vars[64] = {};
            int varCount = 0;
            {
                uint32_t tmpStorage[64] = {};
                MetaPedVarBuf vbuf = { 64u, 0u, tmpStorage };
                using GetVarsFn = uint8_t(__fastcall*)(uint32_t, uint32_t, MetaPedVarBuf*);
                auto getVars = reinterpret_cast<GetVarsFn>(base + kRvaMetapedGetVariations);
                if (getVars((uint32_t)effMpType, itemHash, &vbuf) != 0 && vbuf.count > 0)
                {
                    uint32_t n = vbuf.count < 64u ? vbuf.count : 64u;
                    for (uint32_t i = 0; i < n; ++i)
                    {
                        uint32_t vh = tmpStorage[i];
                        if (vh != 0 && vh != kHiddenWearVarHash && varCount < 64)
                            vars[varCount++] = vh;
                    }
                }

                // Raw info + parent chain fallback (eksik varyasyonlari yakalar)
                uint32_t curHash = itemHash;
                for (int depth = 0; depth < 6 && varCount < 64; ++depth)
                {
                    uint64_t info = lookupItem(effMpType, curHash);
                    if (!IsPtrOk(info)) break;
                    int32_t rawCnt = *reinterpret_cast<const int32_t*>(info + kOffMpItemVarCount);
                    uint64_t rawPtr = *reinterpret_cast<const uint64_t*>(info + kOffMpItemVarPtr);
                    if (rawCnt > 0 && rawCnt <= 256 && IsPtrOk(rawPtr))
                    {
                        for (int32_t ri = 0; ri < rawCnt && varCount < 64; ++ri)
                        {
                            uint32_t vh = *reinterpret_cast<const uint32_t*>(rawPtr + (uint64_t)ri * kMpItemVarStride);
                            if (vh != 0 && vh != kHiddenWearVarHash)
                            {
                                bool dup = false;
                                for (int j = 0; j < varCount; ++j) { if (vars[j] == vh) { dup = true; break; } }
                                if (!dup) vars[varCount++] = vh;
                            }
                        }
                    }
                    uint32_t parent = *reinterpret_cast<const uint32_t*>(info + kOffMpItemParentHash);
                    if (parent == 0 || parent == curHash) break;
                    curHash = parent;
                }
            }

            using ValidateVarFn = uint8_t(__fastcall*)(uint8_t, uint32_t, uint32_t);
            auto validateVar = reinterpret_cast<ValidateVarFn>(base + kRvaMetapedValidateItemVar);
            uint32_t chosenVar = 0;
            bool varOk = false;
            for (int i = 0; i < varCount; ++i)
            {
                if (validateVar(effMpType, itemHash, vars[i]) != 0)
                {
                    chosenVar = vars[i];
                    varOk = true;
                    break;
                }
            }
            if (!varOk && validateVar(effMpType, itemHash, kDefaultVarHash) != 0)
            {
                chosenVar = kDefaultVarHash;
                varOk = true;
            }
            if (!varOk && validateVar(effMpType, itemHash, 0u) != 0)
            {
                chosenVar = 0u;
                varOk = true;
            }
            if (!varOk) return 0;

            // 12-byte handle olustur
            uint8_t h12[12] = {};
            using BuildHandleFn = uint8_t*(__fastcall*)(uint8_t*, uint32_t, uint8_t, uint32_t);
            auto buildHandle = reinterpret_cast<BuildHandleFn>(base + kRvaBuildItemHandle12b);
            buildHandle(h12, itemHash, effMpType, chosenVar);
            uint32_t h0 = 0;
            std::memcpy(&h0, h12, 4);
            if (h0 == 0) return 0;

            // Pedin MetaPed bileseninden dogru LOD maskesini ayarla
            bool lodSet = false;
            using GetMpCompFn = uint64_t(__fastcall*)(uint32_t);
            auto getComp = reinterpret_cast<GetMpCompFn>(base + kRvaGetPedMetapedComp);
            uint64_t comp = getComp(entId);
            if (IsPtrOk(comp))
            {
                uint32_t lodCnt = *reinterpret_cast<const uint32_t*>(comp + 0x154ull);
                uint64_t lodArr = *reinterpret_cast<const uint64_t*>(comp + 0x300ull);
                if (IsPtrOk(lodArr))
                {
                    using SetLodFn = void(__fastcall*)(uint32_t, uint64_t, uint8_t*);
                    auto setLod = reinterpret_cast<SetLodFn>(base + kRvaSetHandleLodMask);
                    setLod(lodCnt, lodArr, h12);
                    lodSet = (h12[0x0A] != 0);
                }
            }
            if (!lodSet) h12[0x0A] = 0x03u;

            using IsLoadedFn = uint8_t(__fastcall*)(const uint8_t*);
            auto isLoaded = reinterpret_cast<IsLoadedFn>(base + kRvaIsHandleLoaded);
            if (isLoaded(h12) != 0)
            {
                using PinFn = void(__fastcall*)(const uint8_t*);
                auto pinFn = reinterpret_cast<PinFn>(base + kRvaPinOutfitRecord);
                pinFn(h12);

                Zero32 z32 = {};
                using ApplyFn = uint8_t(__fastcall*)(uint64_t, const uint8_t*, uint8_t, const uint8_t*, const Zero32*, const Zero32*);
                auto applyFn = reinterpret_cast<ApplyFn>(base + kRvaApplyItemDirect);
                // mode_flag = 1 (MERGE / STACK): mevcut vucudu/saci/diger katmanlari asla silmez!
                return (applyFn(ped, h12, 1u, nullptr, &z32, &z32) != 0) ? 1 : 0;
            }

            // Stream istegi baslat ve arka planda bekle
            uint8_t reqOut[32] = {};
            uint8_t zero16[16] = {};
            Zero32 z32 = {};
            using ReqStreamFn = void(__fastcall*)(uint8_t*, const uint8_t*, uint8_t, const uint8_t*, const Zero32*, const Zero32*);
            auto reqStream = reinterpret_cast<ReqStreamFn>(base + kRvaRequestHandleStream);
            reqStream(reqOut, h12, 0x1Du, zero16, &z32, &z32);

            outActive->active = true;
            outActive->ped = ped;
            outActive->itemHash = itemHash;
            std::memcpy(outActive->handle12b, h12, 12);
            outActive->ticksLeft = 90;
            return 2;
        }
        __except (EXCEPTION_EXECUTE_HANDLER)
        {
            return 0;
        }
    }

    // POD-only SEH: Aktif stream'i yoklar, hazirsa giydirir, degilse LOD dusurup tekrar ister.
    // Donus: 1 = giydirildi (bitti), 2 = hala yukleniyor, 0 = zaman asimi/hata (bitti)
    inline int PollActiveStreamSeh(uint64_t base, size_t imgSize, Ped me, ActiveStream* act)
    {
        if (!base || imgSize < 0x0B000000ull || !act || !act->active) return 0;
        __try
        {
            uint64_t curPed = ResolvePlayerPedSeh(base, imgSize, me);
            if (!IsPtrOk(curPed) || curPed != act->ped)
            {
                act->active = false;
                return 0;
            }

            using IsLoadedFn = uint8_t(__fastcall*)(const uint8_t*);
            auto isLoaded = reinterpret_cast<IsLoadedFn>(base + kRvaIsHandleLoaded);
            if (isLoaded(act->handle12b) != 0)
            {
                using PinFn = void(__fastcall*)(const uint8_t*);
                auto pinFn = reinterpret_cast<PinFn>(base + kRvaPinOutfitRecord);
                pinFn(act->handle12b);

                Zero32 z32 = {};
                using ApplyFn = uint8_t(__fastcall*)(uint64_t, const uint8_t*, uint8_t, const uint8_t*, const Zero32*, const Zero32*);
                auto applyFn = reinterpret_cast<ApplyFn>(base + kRvaApplyItemDirect);
                uint8_t ok = applyFn(act->ped, act->handle12b, 1u, nullptr, &z32, &z32);
                act->active = false;
                return (ok != 0) ? 1 : 0;
            }

            if (act->ticksLeft > 1)
            {
                act->ticksLeft--;
                if (act->ticksLeft == 66 || act->ticksLeft == 42 || act->ticksLeft == 18)
                {
                    uint8_t lowerLod = NextLodFallback(act->handle12b[0x0A]);
                    if (lowerLod != 0)
                    {
                        act->handle12b[0x0A] = lowerLod;
                        uint8_t reqOut[32] = {};
                        uint8_t zero16[16] = {};
                        Zero32 z32 = {};
                        using ReqStreamFn = void(__fastcall*)(uint8_t*, const uint8_t*, uint8_t, const uint8_t*, const Zero32*, const Zero32*);
                        auto reqStream = reinterpret_cast<ReqStreamFn>(base + kRvaRequestHandleStream);
                        reqStream(reqOut, act->handle12b, 0x1Du, zero16, &z32, &z32);
                    }
                }
                return 2;
            }

            act->active = false;
            return 0;
        }
        __except (EXCEPTION_EXECUTE_HANDLER)
        {
            if (act) act->active = false;
            return 0;
        }
    }

    // POD-only SEH: Ceket/Blazer kategorisini cikarir (ceket gerektirmeyen gece/dekolte elbisesi giyerken)
    inline void RemoveJacketCategorySeh(uint64_t base, size_t imgSize, Ped me)
    {
        if (!base || imgSize < 0x0B000000ull) return;
        __try
        {
            uint64_t ped = ResolvePlayerPedSeh(base, imgSize, me);
            if (!IsPtrOk(ped)) return;
            uint32_t entId = *reinterpret_cast<const uint32_t*>(ped + kOffPedEntityId);
            if (entId == 0) return;
            using GetMpDataFn = uint64_t(__fastcall*)(uint32_t);
            if (!IsPtrOk(reinterpret_cast<GetMpDataFn>(base + kRvaGetPedMetapedData)(entId)))
                return;

            struct CatSlice16
            {
                const uint32_t* ptr;
                uint32_t count;
                uint32_t pad;
            };
            uint32_t cat = kCatJackets;
            CatSlice16 slice = { &cat, 1u, 0u };
            using RemoveCatsFn = void(__fastcall*)(uint64_t, const CatSlice16*, uint8_t*, uint8_t);
            reinterpret_cast<RemoveCatsFn>(base + kRvaRemoveCategories)(ped, &slice, nullptr, 0x1Du);
        }
        __except (EXCEPTION_EXECUTE_HANDLER)
        {
        }
    }

    // POD-only SEH: Karakteri varsayilan hikaye kiyafetine dondurur (default_outfit_hash = 0x2F6863DD)
    inline bool ResetDefaultOutfitSeh(uint64_t base, size_t imgSize, Ped me)
    {
        if (!base || imgSize < 0x0B000000ull) return false;
        __try
        {
            uint64_t ped = ResolvePlayerPedSeh(base, imgSize, me);
            if (!IsPtrOk(ped)) return false;
            uint64_t mi = *reinterpret_cast<const uint64_t*>(ped + kOffPedModelInfo);
            if (!IsPtrOk(mi)) return false;
            uint32_t modelId = *reinterpret_cast<const uint32_t*>(mi + kOffModelInfoId);
            if (modelId == 0) return false;

            MetaPedOutfitHandle oh = {};
            using LookupOutfitFn = MetaPedOutfitHandle*(__fastcall*)(MetaPedOutfitHandle*, uint32_t, uint32_t);
            auto lookupOutfit = reinterpret_cast<LookupOutfitFn>(base + kRvaLookupMetapedOutfit);
            lookupOutfit(&oh, modelId, kDefaultOutfitHash);
            if (oh.outfitHash == 0) return false;

            // HD LOD0..LOD3 aktif et
            oh.flags = (oh.flags & ~0x00FF0000u) | 0x000F0000u;

            uint32_t outToken[4] = {};
            Zero32 zFilter = {};
            using StreamApplyOutfitFn = void(__fastcall*)(uint32_t*, uint64_t, uint8_t, const MetaPedOutfitHandle*, uint8_t, const Zero32*);
            auto streamApply = reinterpret_cast<StreamApplyOutfitFn>(base + kRvaStreamApplyOutfit);
            streamApply(outToken, ped, 2u, &oh, 2u, &zFilter);
            return true;
        }
        __except (EXCEPTION_EXECUTE_HANDLER)
        {
            return false;
        }
    }

    class Engine
    {
    public:
        void QueueItem(uint32_t itemHash)
        {
            if (itemHash == 0) return;
            if (m_queue.size() >= 32) m_queue.clear();
            m_queue.push_back(itemHash);
        }

        void QueueCombo(const SuitComboDef& combo)
        {
            // Temiz giyinme sirasi: (ceket yoksa eski ceketi cikar) -> Pantolon -> Ayakkabi -> Gomlek/Elbise -> Ceket
            m_queue.clear();
            m_active.active = false;
            m_cooldownTicks = 0;
            m_pendingStripJacket = (combo.jacketHash == 0);
            if (combo.pantsHash  != 0) m_queue.push_back(combo.pantsHash);
            if (combo.shoesHash  != 0) m_queue.push_back(combo.shoesHash);
            if (combo.shirtHash  != 0) m_queue.push_back(combo.shirtHash);
            if (combo.jacketHash != 0) m_queue.push_back(combo.jacketHash);
        }

        void RequestReset()
        {
            m_queue.clear();
            m_active.active = false;
            m_cooldownTicks = 0;
            m_pendingStripJacket = false;
            m_pendingReset = true;
        }

        bool HasWork() const
        {
            return m_pendingReset || m_pendingStripJacket || m_active.active || !m_queue.empty();
        }

        // Her karede cagirilir; is yoksa 0 maliyetle doner.
        // Donus: >0 yeni parca giydirildi, 0 beklemede/bosta, -1 reset uygulandi
        int Tick(uint64_t base, size_t imgSize, Ped me)
        {
            if (!HasWork()) return 0;

            if (m_pendingReset)
            {
                m_pendingReset = false;
                return ResetDefaultOutfitSeh(base, imgSize, me) ? -1 : 0;
            }

            if (m_pendingStripJacket)
            {
                m_pendingStripJacket = false;
                RemoveJacketCategorySeh(base, imgSize, me);
                m_cooldownTicks = 3;
                return 0;
            }

            if (m_cooldownTicks > 0)
            {
                --m_cooldownTicks;
                return 0;
            }

            if (m_active.active)
            {
                int r = PollActiveStreamSeh(base, imgSize, me, &m_active);
                if (r == 1)
                {
                    m_cooldownTicks = 4;
                    return 1;
                }
                return 0;
            }

            if (!m_queue.empty())
            {
                uint32_t nextHash = m_queue.front();
                m_queue.pop_front();
                int r = BeginItemApplySeh(base, imgSize, me, nextHash, &m_active);
                if (r == 1)
                {
                    m_cooldownTicks = 4;
                    return 1;
                }
            }
            return 0;
        }

    private:
        std::deque<uint32_t> m_queue;
        ActiveStream m_active = {};
        int m_cooldownTicks = 0;
        bool m_pendingReset = false;
        bool m_pendingStripJacket = false;
    };
}
