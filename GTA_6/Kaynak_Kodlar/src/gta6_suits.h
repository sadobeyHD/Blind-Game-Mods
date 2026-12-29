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

    // ---- Dogrulanmis Build 1.0.2.1 Bikini & Plaj Kombinleri (Lucia) ----
    // Giyilmeden once tum dis kiyafetler (ceket, gomlek, tisort, pantolon, etek, elbise, ayakkabi) otomatik cikarilir.
    constexpr SuitComboDef kBikiniCombos[] = {
        { "Siyah Plaj Bikinisi #01",      "Klasik siyah bikini üstü + siyah bikini altı (yalınayak).",  GENDER_FEMALE, 0u, 0x2DB3D228u, 0x22ABFAF8u, 0u },
        { "Siyah Plaj Bikinisi #02",      "Şık siyah bikini üstü #02 + siyah bikini altı #02.",        GENDER_FEMALE, 0u, 0x7C21D194u, 0x270B4A67u, 0u },
        { "Siyah VIP Bikini #03",         "Modern siyah bikini üstü #03 + siyah bikini altı #03.",     GENDER_FEMALE, 0u, 0xC2515ADAu, 0x41FD46FCu, 0u },
        { "Kırmızı Ateş Bikinisi #01",    "Canlı kırmızı bikini üstü + kırmızı bikini altı.",          GENDER_FEMALE, 0u, 0x01338471u, 0x1D866061u, 0u },
        { "Kırmızı Plaj Bikinisi #02",    "Şık kırmızı bikini üstü #02 + kırmızı bikini altı #02.",    GENDER_FEMALE, 0u, 0xD9B707C3u, 0x88F9A13Au, 0u },
        { "Kırmızı VIP Bikini #03",       "Kırmızı bikini üstü #03 + kırmızı bikini altı #03.",        GENDER_FEMALE, 0u, 0xE461DF72u, 0x92F2247Eu, 0u },
        { "Beyaz Vice City Bikinisi #01", "Parlak beyaz bikini üstü + beyaz bikini altı.",             GENDER_FEMALE, 0u, 0x154503DCu, 0x0F85C468u, 0u },
        { "Beyaz Yazlık Bikini #02",      "Zarif beyaz bikini üstü #02 + beyaz bikini altı #02.",      GENDER_FEMALE, 0u, 0xA9ABEA0Bu, 0x15B57712u, 0u },
        { "Pembe Vice Beach Bikinisi #01","Vice City pembe bikini üstü + pembe bikini altı.",          GENDER_FEMALE, 0u, 0x039D5B8Fu, 0x14B725B7u, 0u },
        { "Pembe Şeker Bikini #02",       "Canlı pembe bikini üstü #02 + pembe bikini altı #02.",      GENDER_FEMALE, 0u, 0x4DCEEFF5u, 0x204CCCFEu, 0u },
        { "Mavi Okyanus Bikinisi #01",    "Okyanus mavisi bikini üstü + mavi bikini altı.",            GENDER_FEMALE, 0u, 0x28CD25E2u, 0x1DB460C5u, 0u },
        { "Mavi Tanga Bikini Kombini",    "Mavi bikini üstü #02 + mavi tanga bikini altı.",            GENDER_FEMALE, 0u, 0x508537BBu, 0x28377222u, 0u },
        { "Altın Lüks Yat Bikinisi",      "Gösterişli altın bikini üstü + altın bikini altı.",         GENDER_FEMALE, 0u, 0x32FDCE4Du, 0x8A031FEAu, 0u },
        { "Sarı Tropikal Bikini #01",     "Güneş sarısı bikini üstü + sarı bikini altı.",              GENDER_FEMALE, 0u, 0x070CE5D7u, 0x07110953u, 0u },
        { "Sarı Plaj Bikinisi #02",       "Canlı sarı bikini üstü #02 + sarı bikini altı #02.",        GENDER_FEMALE, 0u, 0x25B04D6Au, 0x4B79235Au, 0u },
        { "Turuncu Gün Batımı Bikinisi",  "Neon turuncu bikini üstü + turuncu bikini altı.",           GENDER_FEMALE, 0u, 0x032EE7FDu, 0x2F146A8Du, 0u },
        { "Zümrüt Yeşili Bikini",         "Zümrüt yeşili bikini üstü + yeşil bikini altı.",            GENDER_FEMALE, 0u, 0x209E9595u, 0x82870046u, 0u },
        { "Mor VIP Plaj Bikinisi",        "Şık mor bikini üstü + mor bikini altı.",                    GENDER_FEMALE, 0u, 0x2ED78308u, 0x3CC685F5u, 0u },
    };

    constexpr int kBikiniComboCount = (int)(sizeof(kBikiniCombos) / sizeof(kBikiniCombos[0]));

    // ---- Dogrulanmis Build 1.0.2.1 Crop & Sort Kombinleri (Lucia) ----
    constexpr SuitComboDef kCropShortCombos[] = {
        { "Beyaz Crop Atlet & Mavi Kot Şort",  "Beyaz crop üst + mavi kot şort + beyaz sneaker.",      GENDER_FEMALE, 0u, 0x1546D86Bu, 0x38BFC3ADu, 0x00A7EFCFu },
        { "Siyah Crop Atlet & Mavi Kot Şort",  "Siyah crop üst + mavi kot şort + siyah sneaker.",      GENDER_FEMALE, 0u, 0x84807AF7u, 0x38BFC3ADu, 0x1A4C2978u },
        { "Kırmızı Crop Atlet & Kot Şort",     "Kırmızı crop üst + kot şort + beyaz sneaker.",         GENDER_FEMALE, 0u, 0x3AFB1023u, 0x91677D2Cu, 0x00A7EFCFu },
        { "Pembe Crop Gömlek & Mavi Kot Şort", "Pembe crop gömlek + mavi kot şort + beyaz sneaker.",   GENDER_FEMALE, 0u, 0x967D4685u, 0x38BFC3ADu, 0x00A7EFCFu },
        { "Beyaz Crop Gömlek & Kot Şort",      "Beyaz crop gömlek + kot şort + beyaz sneaker.",        GENDER_FEMALE, 0u, 0x8E967C99u, 0x91677D2Cu, 0x00A7EFCFu },
        { "Siyah Crop Tişört & Siyah Şort",    "Siyah crop tişört + siyah günlük şort + siyah sneaker.",GENDER_FEMALE, 0u, 0x5DF2CDCAu, 0xDAE69AF9u, 0x1A4C2978u },
        { "Beyaz Crop Atlet & Siyah Şort",     "Beyaz crop atlet #02 + siyah şort + beyaz sneaker.",   GENDER_FEMALE, 0u, 0x49B92D9Fu, 0x49B004D4u, 0x00A7EFCFu },
        { "Kırmızı Crop Atlet & Siyah Şort",   "Kırmızı crop atlet #02 + siyah şort + siyah sneaker.", GENDER_FEMALE, 0u, 0x07A60364u, 0x4EF8A86Cu, 0x1A4C2978u },
        { "Sarı Crop Atlet & Siyah Şort",      "Sarı crop üst + siyah şort + siyah sneaker.",          GENDER_FEMALE, 0u, 0x369E5710u, 0x49B004D4u, 0x1A4C2978u },
        { "Mor Crop Atlet & Siyah Şort",       "Mor crop üst + siyah günlük şort + siyah sneaker.",    GENDER_FEMALE, 0u, 0xF1B9B653u, 0xDAE69AF9u, 0x1A4C2978u },
        { "Pembe Crop Tişört & Beyaz Şort",    "Pembe crop tişört + beyaz şort + beyaz sneaker.",      GENDER_FEMALE, 0u, 0x14B2719Fu, 0x1B72FD10u, 0x00A7EFCFu },
        { "Mavi Crop Atlet & Beyaz Şort",      "Mavi crop atlet + beyaz günlük şort + beyaz sneaker.", GENDER_FEMALE, 0u, 0x8E90803Fu, 0x7A7F5A24u, 0x00A7EFCFu },
        { "Turuncu Crop Atlet & Beyaz Şort",   "Turuncu crop atlet + beyaz şort + beyaz sneaker.",     GENDER_FEMALE, 0u, 0x2532F80Bu, 0x1B72FD10u, 0x00A7EFCFu },
        { "Siyah Crop Atlet & Beyaz Şort",     "Siyah crop atlet #02 + beyaz şort + beyaz sneaker.",   GENDER_FEMALE, 0u, 0x8BCE0286u, 0x4837AD5Bu, 0x00A7EFCFu },
        { "Beyaz Crop Tişört & Kırmızı Şort",  "Beyaz crop tişört + kırmızı şort + beyaz sneaker.",    GENDER_FEMALE, 0u, 0x8EAD5759u, 0x78AB5E5Cu, 0x00A7EFCFu },
        { "Siyah Crop Tişört & Kırmızı Şort",  "Siyah crop tişört #02 + kırmızı şort + siyah sneaker.",GENDER_FEMALE, 0u, 0x8B3649F4u, 0x4451FFB4u, 0x1A4C2978u },
        { "Beyaz Crop Atlet & Pembe Şort",     "Beyaz crop atlet #03 + pembe şort + beyaz sneaker.",   GENDER_FEMALE, 0u, 0x52B09050u, 0x5A6ACBE2u, 0x00A7EFCFu },
        { "Siyah Spor Crop & Siyah Spor Şort", "Siyah spor crop atlet + siyah spor şort + sneaker.",   GENDER_FEMALE, 0u, 0xB336B86Au, 0x5FBE6413u, 0x1A4C2978u },
    };

    constexpr int kCropShortComboCount = (int)(sizeof(kCropShortCombos) / sizeof(kCropShortCombos[0]));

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
        { "Mavi Kot Şort",              "Klasik Vice City mavi kot şort.",              GENDER_FEMALE, SLOT_PANTS, 0x38BFC3ADu },
        { "Kot Şort #01",               "Yazlık kısa kot şort.",                        GENDER_FEMALE, SLOT_PANTS, 0x91677D2Cu },
        { "Siyah Günlük Şort",          "Şık siyah yazlık şort.",                       GENDER_FEMALE, SLOT_PANTS, 0xDAE69AF9u },
        { "Siyah Kısa Şort #05",        "Siyah kısa kesim şort.",                       GENDER_FEMALE, SLOT_PANTS, 0x49B004D4u },
        { "Beyaz Kısa Şort #01",        "Beyaz yazlık şort.",                           GENDER_FEMALE, SLOT_PANTS, 0x1B72FD10u },
        { "Kırmızı Yazlık Şort",        "Canlı kırmızı şort.",                          GENDER_FEMALE, SLOT_PANTS, 0x78AB5E5Cu },
        { "Pembe Yazlık Şort",          "Vice City pembe şort.",                        GENDER_FEMALE, SLOT_PANTS, 0x5A6ACBE2u },
        { "Siyah Spor Şort",            "Sportif siyah koşu/fitness şortu.",            GENDER_FEMALE, SLOT_PANTS, 0x5FBE6413u },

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
        { "Beyaz Sneaker Ayakkabı",     "Crop ve şort kombinleri için beyaz sneaker.",  GENDER_FEMALE, SLOT_SHOES, 0x00A7EFCFu },
        { "Siyah Sneaker Ayakkabı",     "Spor ve günlük kombinler için siyah sneaker.", GENDER_FEMALE, SLOT_SHOES, 0x1A4C2978u },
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
    constexpr uint64_t kRvaIsBaseBodyCat          = 0x011D6060ull;
    constexpr uint64_t kRvaGetBaseSkinTone        = 0x03998B20ull;
    constexpr uint64_t kRvaComposerLock           = 0x07895AB8ull;
    constexpr uint64_t kRvaLockAcquire            = 0x00004B40ull;
    constexpr uint64_t kRvaLockRelease            = 0x04D9DAB0ull;
    constexpr uint64_t kRvaComposerAlloc          = 0x01AD8D40ull;
    constexpr uint64_t kRvaComposerRelease        = 0x01AD8A70ull;
    constexpr uint64_t kRvaComposerClear          = 0x027750B0ull;
    constexpr uint64_t kRvaComposerLookup         = 0x02772490ull;
    constexpr uint64_t kRvaComposerAddItem        = 0x01D8E120ull;
    constexpr uint64_t kRvaComposerFinalize       = 0x027743B0ull;
    constexpr uint64_t kRvaLookupItemTag92F4      = 0x03E49960ull;
    constexpr uint64_t kRvaWhitelistAdd           = 0x02776A40ull;
    constexpr uint64_t kRvaWhitelistRemove        = 0x027745D0ull;
    constexpr uint64_t kRvaLookupOutfitMeta       = 0x006D2A80ull;
    constexpr uint64_t kRvaComposerAddHashTag     = 0x02775240ull;
    constexpr uint64_t kRvaComposerAddIntTag      = 0x027753D0ull;

    constexpr uint32_t kCatJackets                = 0xB82D0DBAu;
    constexpr uint32_t kCatBodyUppers             = 0x3817131Du;
    constexpr uint32_t kCatBodyLowers             = 0x44925BFDu;
    constexpr uint32_t kCatBodyNipples            = 0x560BFB65u;
    constexpr uint32_t kCatBodyGenitals           = 0x2A7A13A4u;
    constexpr uint32_t kCatBodyLowerFDetail       = 0xC8BC4E01u;
    constexpr uint32_t kCatBodyDetailExtra        = 0xB2E7C4A5u;

    constexpr uint32_t kBodyUpperProtagF          = 0x6675A3A8u;
    constexpr uint32_t kBodyUpperRootF            = 0xFA713808u;
    constexpr uint32_t kBodyLowerProtagF          = 0x07D27AF3u;
    constexpr uint32_t kBodyLowerBareF            = 0xDC180DCEu;
    constexpr uint32_t kBodyLowerRootF            = 0xD53A1198u;
    constexpr uint32_t kBodyNipplesF              = 0xC4A50FF5u;
    constexpr uint32_t kBodyDetailF0              = 0x5BA5864Bu;
    constexpr uint32_t kBodyUpperProtagM          = 0xB9BAB173u;
    constexpr uint32_t kBodyUpperRootM            = 0x2DFAD671u;
    constexpr uint32_t kBodyLowerProtagM          = 0x25789079u;
    constexpr uint32_t kBodyLowerBareM            = 0x6D069BF3u;
    constexpr uint32_t kBodyLowerRootM            = 0xE13A2B84u;
    constexpr uint32_t kBodyDetailM0              = 0x7D49E472u;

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
            if (h64 == 0x6B13B6B43F959856ull || h64 == 0x95460BFDB3907738ull) return GENDER_FEMALE; // Lucia & Mandy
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

            // Katalog dogrulama (once pedin kendi katalogu, sonra cinsiyet/simetrik fallback — cs_mandy dahil)
            using LookupItemFn = uint64_t(__fastcall*)(uint8_t, uint32_t);
            auto lookupItem = reinterpret_cast<LookupItemFn>(base + kRvaMetapedLookupItem);
            bool isFemModel = (h64 == 0x6B13B6B43F959856ull || h64 == 0x95460BFDB3907738ull || mpType == 1u);
            uint8_t cands[4] = {
                mpType,
                isFemModel ? static_cast<uint8_t>(1u) : static_cast<uint8_t>(0u),
                isFemModel ? static_cast<uint8_t>(0u) : static_cast<uint8_t>(1u),
                static_cast<uint8_t>(2u)
            };
            uint8_t effMpType = mpType;
            bool found = false;
            for (int ci = 0; ci < 4; ++ci)
            {
                bool seen = false;
                for (int prev = 0; prev < ci; ++prev) { if (cands[prev] == cands[ci]) { seen = true; break; } }
                if (seen) continue;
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

    // POD-only SEH: Secili kiyafet kategorilerini cikarir (ceket, dis kiyafet, elbise vb.)
    inline void RemoveCategoriesListSeh(uint64_t base, size_t imgSize, Ped me, const uint32_t* cats, uint32_t count)
    {
        if (!base || imgSize < 0x0B000000ull || !cats || count == 0) return;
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
            CatSlice16 slice = { cats, count, 0u };
            using RemoveCatsFn = void(__fastcall*)(uint64_t, const CatSlice16*, uint8_t*, uint8_t);
            reinterpret_cast<RemoveCatsFn>(base + kRvaRemoveCategories)(ped, &slice, nullptr, 0x1Du);
        }
        __except (EXCEPTION_EXECUTE_HANDLER)
        {
        }
    }

    inline void RemoveJacketCategorySeh(uint64_t base, size_t imgSize, Ped me)
    {
        static constexpr uint32_t kCats[3] = { 0xB82D0DBAu, 0x485EE834u, 0x70D4BE6Au };
        RemoveCategoriesListSeh(base, imgSize, me, kCats, 3u);
    }

    inline void RemoveOuterwearForBikiniSeh(uint64_t base, size_t imgSize, Ped me)
    {
        static constexpr uint32_t kCats[] = {
            0xB82D0DBAu, 0x485EE834u, 0x70D4BE6Au, // jackets
            0x1B3E549Cu, 0xB7174333u, 0x3F50F104u, 0x690FFEE0u, // shirts, tshirts, tanktops, sweatshirts
            0x596DBAB8u, 0xE067789Fu, // dresses
            0x1D4C528Au, 0x917311A8u, 0xA0E3AB7Fu, // pants, shorts, skirts
            0xD7C6BADDu, 0x777EC6EFu, // shoes (plajda yalinayak)
            0xEABE0032u, // gloves
            0x9EE0C21Au, 0xA0D27180u, 0xCB9390D3u, // bags
        };
        RemoveCategoriesListSeh(base, imgSize, me, kCats, static_cast<uint32_t>(sizeof(kCats) / sizeof(kCats[0])));
    }

    inline void RemoveOuterwearForCropShortSeh(uint64_t base, size_t imgSize, Ped me)
    {
        static constexpr uint32_t kCats[] = {
            0xB82D0DBAu, 0x485EE834u, 0x70D4BE6Au, // jackets
            0x596DBAB8u, 0xE067789Fu, // dresses
            0x1D4C528Au, 0xA0E3AB7Fu, // pants, skirts
            0x1B3E549Cu, 0xB7174333u, 0x3F50F104u, 0x690FFEE0u, // old upper tops
        };
        RemoveCategoriesListSeh(base, imgSize, me, kCats, static_cast<uint32_t>(sizeof(kCats) / sizeof(kCats[0])));
    }

    inline bool IsProtectedBaseBodyCat(uint32_t c)
    {
        return c == 0u || c == kCatBodyUppers || c == kCatBodyLowers ||
               c == kCatBodyNipples || c == kCatBodyGenitals ||
               c == kCatBodyLowerFDetail || c == kCatBodyDetailExtra;
    }

    inline bool IsProtectedGroomingCat(uint32_t c)
    {
        return c == 0x864B03AEu || c == 0x44D2709Fu || c == 0x83BC550Au ||
               c == 0x1A19EE85u || c == 0x129C4311u || c == 0xA228CC57u ||
               c == 0x7C50AD43u || c == 0x83A664E7u;
    }

    inline bool IsKnownRemovableClothingCat(uint32_t c)
    {
        static constexpr uint32_t kRemovable[] = {
            0xB82D0DBAu, 0x485EE834u, 0x70D4BE6Au, // jackets
            0x1B3E549Cu, 0xB7174333u, 0x3F50F104u, 0x690FFEE0u, // shirts, tshirts, tanktops, sweatshirts
            0x596DBAB8u, 0xE067789Fu, // dresses
            0x1D4C528Au, 0x917311A8u, 0xA0E3AB7Fu, // pants, shorts, skirts
            0xD7C6BADDu, 0x777EC6EFu, // shoes
            0xA997270Cu, 0x768BC00Au, // underwear / bikini bra & bottom
            0xEABE0032u, 0x9925C067u, 0xD49A5421u, 0x7505EF42u, 0x7FE84E9Eu, // gloves, hats, shades, masks, watches
            0x9EE0C21Au, 0xA0D27180u, 0xCB9390D3u, // bags
        };
        for (uint32_t r : kRemovable)
            if (r == c) return true;
        return false;
    }

    struct ActiveComposedStrip
    {
        bool active = false;
        uint64_t ped = 0;
        uint32_t state = 0xFFFFu;
        uint32_t prevStateToRelease = 0xFFFFu;
        uint8_t handle12b[12] = {};
        int ticksLeft = 0;
    };

    inline void ReleaseComposerStateSeh(uint64_t base, size_t imgSize, uint32_t state)
    {
        if (!base || imgSize < 0x0B000000ull || (state & 0xFFFFu) == 0xFFFFu) return;
        __try
        {
            using RelFn = void(__fastcall*)(uint32_t);
            reinterpret_cast<RelFn>(base + kRvaComposerRelease)(state);
        }
        __except (EXCEPTION_EXECUTE_HANDLER) {}
    }

    inline uint32_t ResolveValidVarSeh(uint64_t base, uint8_t mpType, uint32_t itemHash)
    {
        if (!base || itemHash == 0u) return 0u;
        __try
        {
            uint32_t tmpStorage[64] = {};
            MetaPedVarBuf vbuf = { 64u, 0u, tmpStorage };
            using GetVarsFn = uint8_t(__fastcall*)(uint32_t, uint32_t, MetaPedVarBuf*);
            using ValFn = uint32_t(__fastcall*)(uint8_t, uint32_t, uint32_t);
            auto getVars = reinterpret_cast<GetVarsFn>(base + kRvaMetapedGetVariations);
            auto valFn   = reinterpret_cast<ValFn>(base + kRvaMetapedValidateItemVar);

            if (getVars(static_cast<uint32_t>(mpType), itemHash, &vbuf) != 0 && vbuf.count > 0)
            {
                uint32_t n = vbuf.count < 64u ? vbuf.count : 64u;
                for (uint32_t i = 0; i < n; ++i)
                {
                    uint32_t vh = tmpStorage[i];
                    if (vh != 0u && vh != kDefaultVarHash && vh != kHiddenWearVarHash)
                    {
                        uint32_t ok = valFn(mpType, itemHash, vh);
                        if (ok != 0u && ok != kHiddenWearVarHash) return ok;
                    }
                }
                for (uint32_t i = 0; i < n; ++i)
                {
                    uint32_t vh = tmpStorage[i];
                    if (vh != 0u && vh != kHiddenWearVarHash)
                    {
                        uint32_t ok = valFn(mpType, itemHash, vh);
                        if (ok != 0u && ok != kHiddenWearVarHash) return ok;
                    }
                }
            }
            uint32_t defOk = valFn(mpType, itemHash, kDefaultVarHash);
            if (defOk != 0u && defOk != kHiddenWearVarHash) return defOk;
        }
        __except (EXCEPTION_EXECUTE_HANDLER) {}
        return 0u;
    }

    // POD-only SEH: Tum kiyafet + ic camasiri/bikiniyi cikarir, sac/sakal/dovme ve ana vucudu koruyarak
    // Build 1.0.2.1 OutfitComposer (kind=3) ile ciplak gorunum olusturur (yedek: RemoveCategories).
    // Donus: 1 = composed stream basladi (PollComposedStripSeh ile tamamlanacak), 2 = fallback direkt uygulandi, 0 = hata
    inline int BeginStripNudeSeh(uint64_t base, size_t imgSize, Ped me, ActiveComposedStrip* outComp, uint32_t* activeStateHolder)
    {
        if (!base || imgSize < 0x0B000000ull || !outComp || !activeStateHolder) return 0;
        __try
        {
            uint64_t ped = ResolvePlayerPedSeh(base, imgSize, me);
            if (!IsPtrOk(ped)) return 0;
            uint32_t entId = *reinterpret_cast<const uint32_t*>(ped + kOffPedEntityId);
            if (entId == 0) return 0;

            uint64_t mi = *reinterpret_cast<const uint64_t*>(ped + kOffPedModelInfo);
            if (!IsPtrOk(mi)) return 0;
            uint64_t h64 = *reinterpret_cast<const uint64_t*>(mi + kOffModelInfoHash64);
            if (h64 == 0) return 0;

            using GetMpTypeFn = uint8_t(__fastcall*)(uint64_t);
            uint8_t mpType = reinterpret_cast<GetMpTypeFn>(base + kRvaGetMetapedType)(h64);
            bool isFemale = (DetectPlayerGenderSeh(base, imgSize, me) == GENDER_FEMALE);

            using GetMpDataFn = uint64_t(__fastcall*)(uint32_t);
            uint64_t mpData = reinterpret_cast<GetMpDataFn>(base + kRvaGetPedMetapedData)(entId);
            if (!IsPtrOk(mpData)) return 0;

            uint32_t count = *reinterpret_cast<const uint32_t*>(mpData + 0x160ull);
            if (count > 256u) count = 256u;
            if (count == 0u) return 0;

            using IsBaseFn = uint8_t(__fastcall*)(uint32_t);
            auto isBaseBody = reinterpret_cast<IsBaseFn>(base + kRvaIsBaseBodyCat);

            uint32_t skinVar = 0u;
            using GetSkinFn = void(__fastcall*)(uint64_t, uint32_t*);
            reinterpret_cast<GetSkinFn>(base + kRvaGetBaseSkinTone)(mpData, &skinVar);

            uint32_t keptItem[96] = {};
            uint32_t keptVar[96] = {};
            uint32_t keptCat[96] = {};
            uint32_t keptCount = 0u;
            uint32_t remCats[48] = {};
            uint32_t remCount = 0u;
            uint32_t bodyUpperHash = 0u, bodyLowerHash = 0u;
            uint32_t bodyUpperVar = 0u, bodyLowerVar = 0u;

            for (uint32_t i = 0; i < count; ++i)
            {
                uint64_t chunk = *reinterpret_cast<const uint64_t*>(mpData + 0x168ull + static_cast<uint64_t>(i / 3u) * 8ull);
                if (!IsPtrOk(chunk)) continue;
                uint64_t entry = chunk + static_cast<uint64_t>(i % 3u) * 0x28ull;
                uint64_t assetPtr = *reinterpret_cast<const uint64_t*>(entry);
                if (!IsPtrOk(assetPtr)) continue;

                uint32_t ih = *reinterpret_cast<const uint32_t*>(assetPtr + 0x50ull);
                uint32_t av = *reinterpret_cast<const uint32_t*>(assetPtr + 0x3Cull);
                uint32_t ch = *reinterpret_cast<const uint32_t*>(assetPtr + 0x54ull);
                if (ch == 0u) continue;

                if (ch == kCatBodyUppers) { bodyUpperHash = ih; bodyUpperVar = av; }
                if (ch == kCatBodyLowers) { bodyLowerHash = ih; bodyLowerVar = av; }

                bool keep = (isBaseBody(ch) != 0) || IsProtectedBaseBodyCat(ch) || IsProtectedGroomingCat(ch);
                // Dovmeler gibi bilinmeyen cilt kaplamalarini da koru (sadece kiyafet/ic camasirini kaldir)
                if (!keep && !IsKnownRemovableClothingCat(ch))
                {
                    // Eger bilinen bir giysi kategorisi degilse ama isBaseBody == 0 ise yine de kiyafet olabilir;
                    // tum giysi/ic camasirini remCats'a ekle
                    bool dup = false;
                    for (uint32_t k = 0; k < remCount; ++k) if (remCats[k] == ch) { dup = true; break; }
                    if (!dup && remCount < 48u) remCats[remCount++] = ch;
                }
                else if (!keep)
                {
                    bool dup = false;
                    for (uint32_t k = 0; k < remCount; ++k) if (remCats[k] == ch) { dup = true; break; }
                    if (!dup && remCount < 48u) remCats[remCount++] = ch;
                }
                else if (ih != 0u && keptCount < 90u)
                {
                    uint64_t slotMeta = *reinterpret_cast<const uint64_t*>(entry + 0x08ull);
                    uint32_t dv = IsPtrOk(slotMeta) ? *reinterpret_cast<const uint32_t*>(slotMeta + 0x04ull) : 0u;
                    if (dv == kHiddenWearVarHash) dv = 0u;
                    uint32_t cleanAv = (av == kHiddenWearVarHash) ? 0u : av;

                    uint32_t pickVar = (dv != 0u) ? dv : ((cleanAv != 0u) ? cleanAv : ((skinVar != 0u) ? skinVar : kDefaultVarHash));
                    uint32_t validV = 0u;
                    using ValFn = uint32_t(__fastcall*)(uint8_t, uint32_t, uint32_t);
                    auto valFn = reinterpret_cast<ValFn>(base + kRvaMetapedValidateItemVar);
                    validV = valFn(mpType, ih, pickVar);
                    if (validV == 0u || validV == kHiddenWearVarHash) validV = valFn(mpType, ih, skinVar != 0u ? skinVar : kDefaultVarHash);
                    if (validV == 0u || validV == kHiddenWearVarHash) validV = valFn(mpType, ih, kDefaultVarHash);
                    if (validV == 0u || validV == kHiddenWearVarHash) validV = ResolveValidVarSeh(base, mpType, ih);
                    if (validV == 0u || validV == kHiddenWearVarHash) validV = kDefaultVarHash;

                    bool exists = false;
                    for (uint32_t k = 0; k < keptCount; ++k) if (keptItem[k] == ih) { exists = true; break; }
                    if (!exists)
                    {
                        keptItem[keptCount] = ih;
                        keptVar[keptCount]  = validV;
                        keptCat[keptCount]  = ch;
                        ++keptCount;
                    }
                }
            }

            if (skinVar == 0u)
                skinVar = (bodyUpperVar != 0u && bodyUpperVar != kHiddenWearVarHash) ? bodyUpperVar :
                          ((bodyLowerVar != 0u && bodyLowerVar != kHiddenWearVarHash) ? bodyLowerVar : kDefaultVarHash);

            // Ana vucut (bodyuppers & bodylowers) kesinlikle korunsun
            bool hasUpper = false, hasLower = false;
            for (uint32_t k = 0; k < keptCount; ++k)
            {
                if (keptCat[k] == kCatBodyUppers) hasUpper = true;
                if (keptCat[k] == kCatBodyLowers) hasLower = true;
            }
            if (!hasUpper && keptCount < 92u)
            {
                uint32_t uh = (bodyUpperHash != 0u) ? bodyUpperHash : (isFemale ? kBodyUpperProtagF : kBodyUpperProtagM);
                uint32_t uv = ResolveValidVarSeh(base, mpType, uh);
                keptItem[keptCount] = uh;
                keptVar[keptCount]  = (uv != 0u && uv != kHiddenWearVarHash) ? uv : (skinVar != 0u ? skinVar : kDefaultVarHash);
                keptCat[keptCount]  = kCatBodyUppers;
                ++keptCount;
                hasUpper = true;
            }
            if (!hasLower && keptCount < 92u)
            {
                uint32_t lh = (bodyLowerHash != 0u) ? bodyLowerHash : (isFemale ? kBodyLowerProtagF : kBodyLowerProtagM);
                uint32_t lv = ResolveValidVarSeh(base, mpType, lh);
                keptItem[keptCount] = lh;
                keptVar[keptCount]  = (lv != 0u && lv != kHiddenWearVarHash) ? lv : (skinVar != 0u ? skinVar : kDefaultVarHash);
                keptCat[keptCount]  = kCatBodyLowers;
                ++keptCount;
                hasLower = true;
            }

            // Somut ciplak detay ogelerini ekle (Lucia: 0xC4A50FF5 + 0x5BA5864B; Jason: 0x7D49E472)
            uint32_t reqDetails[2] = { isFemale ? kBodyNipplesF : kBodyDetailM0, isFemale ? kBodyDetailF0 : 0u };
            using LookupItemFn = uint64_t(__fastcall*)(uint8_t, uint32_t);
            auto lookupItem = reinterpret_cast<LookupItemFn>(base + kRvaMetapedLookupItem);
            for (int di = 0; di < 2; ++di)
            {
                uint32_t dh = reqDetails[di];
                if (dh == 0u || keptCount >= 95u) continue;
                bool already = false;
                for (uint32_t k = 0; k < keptCount; ++k) if (keptItem[k] == dh) { already = true; break; }
                if (already) continue;

                uint64_t info = lookupItem(0u, dh);
                uint32_t dCat = IsPtrOk(info) ? *reinterpret_cast<const uint32_t*>(info + 0x18ull) : 0u;
                uint32_t dv = ResolveValidVarSeh(base, mpType, dh);
                if (dv == 0u || dv == kHiddenWearVarHash) dv = ResolveValidVarSeh(base, isFemale ? 1u : 0u, dh);
                if (dv == 0u || dv == kHiddenWearVarHash) dv = ResolveValidVarSeh(base, 0u, dh);
                if (dv == 0u || dv == kHiddenWearVarHash) dv = (skinVar != 0u ? skinVar : kDefaultVarHash);

                // Ayni detay kategorisindeki eski gizli ogeyi degistir (bodyuppers/bodylowers haric!)
                if (dCat != 0u && dCat != kCatBodyUppers && dCat != kCatBodyLowers)
                {
                    for (uint32_t k = 0; k < keptCount; )
                    {
                        if (keptCat[k] == dCat)
                        {
                            keptItem[k] = keptItem[keptCount - 1];
                            keptVar[k]  = keptVar[keptCount - 1];
                            keptCat[k]  = keptCat[keptCount - 1];
                            --keptCount;
                        }
                        else ++k;
                    }
                }
                keptItem[keptCount] = dh;
                keptVar[keptCount]  = dv;
                keptCat[keptCount]  = dCat;
                ++keptCount;
            }

            // Aktif outfit hashlerini oku (cilt tonu & yuz/vucut taglerini korumak icin)
            uint32_t activeOutfitHashes[16] = {};
            uint32_t activeOutfitCount = 0u;
            uint32_t ohCnt = *reinterpret_cast<const uint32_t*>(mpData + 0x2C4ull);
            uint64_t ohArr = *reinterpret_cast<const uint64_t*>(mpData + 0x2C8ull);
            if (ohCnt > 16u) ohCnt = 16u;
            if (IsPtrOk(ohArr))
            {
                for (uint32_t i = 0; i < ohCnt; ++i)
                {
                    uint64_t p = *reinterpret_cast<const uint64_t*>(ohArr + static_cast<uint64_t>(i) * 8ull);
                    if (!IsPtrOk(p)) continue;
                    uint32_t oh = *reinterpret_cast<const uint32_t*>(p);
                    if (oh != 0u && activeOutfitCount < 16u)
                        activeOutfitHashes[activeOutfitCount++] = oh;
                }
            }

            // OutfitComposer (kind=3) ile yeni ciplak gorunumu olustur
            if (hasUpper && hasLower && keptCount > 0u)
            {
                void* lockPtr = reinterpret_cast<void*>(base + kRvaComposerLock);
                using LockFn = void(__fastcall*)(void*);
                auto lockAcq = reinterpret_cast<LockFn>(base + kRvaLockAcquire);
                auto lockRel = reinterpret_cast<LockFn>(base + kRvaLockRelease);

                lockAcq(lockPtr);

                uint32_t state = 0xFFFFu;
                uint8_t reused = 0u;
                using AllocFn = void(__fastcall*)(uint32_t*, uint8_t*, uint8_t);
                reinterpret_cast<AllocFn>(base + kRvaComposerAlloc)(&state, &reused, 0u);
                if ((state & 0xFFFFu) != 0xFFFFu)
                {
                    using ClearFn = void(__fastcall*)(uint32_t);
                    reinterpret_cast<ClearFn>(base + kRvaComposerClear)(state);

                    // Cilt tonu ve dovme opaklik taglerini kopyala
                    using LookupMetaFn = uint64_t(__fastcall*)(uint8_t, uint32_t);
                    using AddTagFn = void(__fastcall*)(uint32_t, uint64_t, uint32_t);
                    auto lookupMeta = reinterpret_cast<LookupMetaFn>(base + kRvaLookupOutfitMeta);
                    auto addHashTag = reinterpret_cast<AddTagFn>(base + kRvaComposerAddHashTag);
                    auto addIntTag  = reinterpret_cast<AddTagFn>(base + kRvaComposerAddIntTag);
                    uint32_t seenHash[64] = {}; uint32_t seenHashCnt = 0u;
                    uint32_t seenInt[64] = {};  uint32_t seenIntCnt = 0u;

                    for (uint32_t oi = 0; oi < activeOutfitCount; ++oi)
                    {
                        uint32_t curOh = activeOutfitHashes[oi];
                        for (int hop = 0; hop < 6 && curOh != 0u; ++hop)
                        {
                            uint64_t meta = lookupMeta(mpType, curOh);
                            if (!IsPtrOk(meta) && mpType != 0u) meta = lookupMeta(0u, curOh);
                            if (!IsPtrOk(meta)) break;

                            uint64_t hData = *reinterpret_cast<const uint64_t*>(meta + 0x10ull);
                            uint16_t hCnt  = *reinterpret_cast<const uint16_t*>(meta + 0x18ull);
                            if (hCnt > 128u) hCnt = 128u;
                            if (IsPtrOk(hData))
                            {
                                for (uint16_t k = 0; k < hCnt; ++k)
                                {
                                    uint64_t e = hData + static_cast<uint64_t>(k) * 0x18ull;
                                    uint32_t key = *reinterpret_cast<const uint32_t*>(e);
                                    uint32_t cap = *reinterpret_cast<const uint32_t*>(e + 0x08ull);
                                    uint32_t len = *reinterpret_cast<const uint32_t*>(e + 0x0Cull);
                                    uint64_t ptr = *reinterpret_cast<const uint64_t*>(e + 0x10ull);
                                    if (key == 0u || len == 0u || len > cap || cap > 256u || !IsPtrOk(ptr)) continue;
                                    bool dup = false;
                                    for (uint32_t s = 0; s < seenHashCnt; ++s) if (seenHash[s] == key) { dup = true; break; }
                                    if (!dup && seenHashCnt < 64u)
                                    {
                                        addHashTag(key, e + 0x08ull, state);
                                        seenHash[seenHashCnt++] = key;
                                    }
                                }
                            }

                            uint64_t iData = *reinterpret_cast<const uint64_t*>(meta + 0x28ull);
                            uint16_t iCnt  = *reinterpret_cast<const uint16_t*>(meta + 0x30ull);
                            if (iCnt > 128u) iCnt = 128u;
                            if (IsPtrOk(iData))
                            {
                                for (uint16_t k = 0; k < iCnt; ++k)
                                {
                                    uint64_t e = iData + static_cast<uint64_t>(k) * 0x18ull;
                                    uint32_t key = *reinterpret_cast<const uint32_t*>(e);
                                    uint32_t cap = *reinterpret_cast<const uint32_t*>(e + 0x08ull);
                                    uint32_t len = *reinterpret_cast<const uint32_t*>(e + 0x0Cull);
                                    uint64_t ptr = *reinterpret_cast<const uint64_t*>(e + 0x10ull);
                                    if (key == 0u || len == 0u || len > cap || cap > 256u || !IsPtrOk(ptr)) continue;
                                    bool dup = false;
                                    for (uint32_t s = 0; s < seenIntCnt; ++s) if (seenInt[s] == key) { dup = true; break; }
                                    if (!dup && seenIntCnt < 64u)
                                    {
                                        addIntTag(key, e + 0x08ull, state);
                                        seenInt[seenIntCnt++] = key;
                                    }
                                }
                            }

                            uint32_t parentOh = *reinterpret_cast<const uint32_t*>(meta + 0x04ull);
                            if (parentOh == curOh) break;
                            curOh = parentOh;
                        }
                    }

                    // 0x92F4B557 anatomi etiketlerini gecici beyaz listeye ekle
                    uint64_t addedTokens[32] = {};
                    uint32_t addedTokCount = 0u;
                    using LookupTagFn = uint64_t(__fastcall*)(uint32_t, uint32_t, uint8_t);
                    using WlFn = void(__fastcall*)(uint64_t);
                    auto lookupTag = reinterpret_cast<LookupTagFn>(base + kRvaLookupItemTag92F4);
                    auto wlAdd = reinterpret_cast<WlFn>(base + kRvaWhitelistAdd);
                    auto wlRem = reinterpret_cast<WlFn>(base + kRvaWhitelistRemove);

                    for (uint32_t k = 0; k < keptCount; ++k)
                    {
                        uint64_t tp = lookupTag(keptItem[k], keptVar[k], 0u);
                        if (IsPtrOk(tp))
                        {
                            uint64_t tok = *reinterpret_cast<const uint64_t*>(tp + 8ull);
                            if (tok != 0ull && addedTokCount < 32u)
                            {
                                bool dup = false;
                                for (uint32_t t = 0; t < addedTokCount; ++t) if (addedTokens[t] == tok) { dup = true; break; }
                                if (!dup) { wlAdd(tok); addedTokens[addedTokCount++] = tok; }
                            }
                        }
                    }

                    using AddItemFn = uint8_t(__fastcall*)(const uint32_t*, uint32_t, uint8_t, uint8_t);
                    auto addItem = reinterpret_cast<AddItemFn>(base + kRvaComposerAddItem);
                    uint32_t okCnt = 0u;
                    for (uint32_t k = 0; k < keptCount; ++k)
                    {
                        if (keptItem[k] == 0x91A0AA3Bu && keptVar[k] == 0u) continue;
                        uint32_t pair[2] = { keptItem[k], keptVar[k] };
                        if (addItem(pair, state, 0u, 0u) != 0)
                            ++okCnt;
                        else if (keptVar[k] != kDefaultVarHash)
                        {
                            uint32_t fbPair[2] = { keptItem[k], kDefaultVarHash };
                            if (addItem(fbPair, state, 0u, 0u) != 0) ++okCnt;
                        }
                    }

                    using LookupStateFn = uint64_t(__fastcall*)(uint32_t);
                    using FinalizeFn = uint8_t(__fastcall*)(uint64_t);
                    uint64_t stEntry = reinterpret_cast<LookupStateFn>(base + kRvaComposerLookup)(state);
                    bool finOk = false;
                    uint8_t h12[12] = {};
                    if (IsPtrOk(stEntry) && okCnt > 0u)
                    {
                        finOk = (reinterpret_cast<FinalizeFn>(base + kRvaComposerFinalize)(stEntry) != 0);
                        if (finOk)
                        {
                            std::memcpy(h12, reinterpret_cast<const void*>(stEntry), 12);
                            h12[0x0A] = 0x0Fu;
                            uint8_t reqOut[32] = {};
                            uint8_t zero16[16] = {};
                            Zero32 z32 = {};
                            using ReqStreamFn = void(__fastcall*)(uint8_t*, const uint8_t*, uint8_t, const uint8_t*, const Zero32*, const Zero32*);
                            reinterpret_cast<ReqStreamFn>(base + kRvaRequestHandleStream)(reqOut, h12, 1u, zero16, &z32, &z32);
                            *reinterpret_cast<uint8_t*>(stEntry + 0x7Dull) = 1u;
                        }
                    }

                    for (uint32_t t = 0; t < addedTokCount; ++t)
                        wlRem(addedTokens[t]);

                    if (!finOk)
                    {
                        using RelFn = void(__fastcall*)(uint32_t);
                        reinterpret_cast<RelFn>(base + kRvaComposerRelease)(state);
                    }
                    lockRel(lockPtr);

                    uint32_t h0 = 0u;
                    std::memcpy(&h0, h12, 4);
                    if (finOk && h0 != 0u)
                    {
                        outComp->active = true;
                        outComp->ped = ped;
                        outComp->state = state;
                        outComp->prevStateToRelease = *activeStateHolder;
                        *activeStateHolder = 0xFFFFu;
                        std::memcpy(outComp->handle12b, h12, 12);
                        outComp->ticksLeft = 96;
                        return 1;
                    }
                }
                else
                {
                    lockRel(lockPtr);
                }
            }

            // Yedek yol: dogrudan tum kiyafet/ic camasiri kategorilerini kaldir
            if (remCount > 0u)
            {
                RemoveCategoriesListSeh(base, imgSize, me, remCats, remCount);
                return 2;
            }
            return 0;
        }
        __except (EXCEPTION_EXECUTE_HANDLER)
        {
            return 0;
        }
    }

    // Donus: 1 = uygulandi, 2 = yukleniyor, 0 = hata/iptal
    inline int PollComposedStripSeh(uint64_t base, size_t imgSize, Ped me, ActiveComposedStrip* comp, uint32_t* activeStateHolder)
    {
        if (!base || imgSize < 0x0B000000ull || !comp || !comp->active || !activeStateHolder) return 0;
        __try
        {
            uint64_t curPed = ResolvePlayerPedSeh(base, imgSize, me);
            if (!IsPtrOk(curPed) || curPed != comp->ped)
            {
                ReleaseComposerStateSeh(base, imgSize, comp->state);
                if (comp->prevStateToRelease != 0xFFFFu)
                    *activeStateHolder = comp->prevStateToRelease;
                comp->active = false;
                return 0;
            }

            using IsLoadedFn = uint8_t(__fastcall*)(const uint8_t*);
            if (reinterpret_cast<IsLoadedFn>(base + kRvaIsHandleLoaded)(comp->handle12b) != 0)
            {
                Zero32 z32 = {};
                using ApplyFn = uint8_t(__fastcall*)(uint64_t, const uint8_t*, uint8_t, const uint8_t*, const Zero32*, const Zero32*);
                uint8_t ok = reinterpret_cast<ApplyFn>(base + kRvaApplyItemDirect)(comp->ped, comp->handle12b, 2u, nullptr, &z32, &z32);
                if (ok != 0)
                {
                    if (comp->prevStateToRelease != 0xFFFFu)
                        ReleaseComposerStateSeh(base, imgSize, comp->prevStateToRelease);
                    *activeStateHolder = comp->state;
                    comp->active = false;
                    return 1;
                }
            }

            if (comp->ticksLeft > 1)
            {
                comp->ticksLeft--;
                if (comp->ticksLeft == 66 || comp->ticksLeft == 42 || comp->ticksLeft == 18)
                {
                    uint8_t lowerLod = NextLodFallback(comp->handle12b[0x0A]);
                    if (lowerLod != 0u)
                    {
                        comp->handle12b[0x0A] = lowerLod;
                        uint8_t reqOut[32] = {};
                        uint8_t zero16[16] = {};
                        Zero32 z32 = {};
                        using ReqStreamFn = void(__fastcall*)(uint8_t*, const uint8_t*, uint8_t, const uint8_t*, const Zero32*, const Zero32*);
                        reinterpret_cast<ReqStreamFn>(base + kRvaRequestHandleStream)(reqOut, comp->handle12b, 1u, zero16, &z32, &z32);
                    }
                }
                return 2;
            }

            ReleaseComposerStateSeh(base, imgSize, comp->state);
            if (comp->prevStateToRelease != 0xFFFFu)
                *activeStateHolder = comp->prevStateToRelease;
            comp->active = false;
            return 0;
        }
        __except (EXCEPTION_EXECUTE_HANDLER)
        {
            if (comp) comp->active = false;
            return 0;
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
            if (oh.outfitHash == 0)
            {
                // NPC / cutscene modelleri (cs_mandy vb.) icin kendi varsayilan kiyafetini sec
                using PickFn = MetaPedOutfitHandle*(__fastcall*)(MetaPedOutfitHandle*, uint32_t, const uint8_t*);
                reinterpret_cast<PickFn>(base + 0x019D6A90ull)(&oh, modelId, nullptr);
            }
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

        // stripMode: 0=Yok, 1=Sadece Ceket Cikar, 2=Bikini Icin Tum Dis Kiyafetleri Cikar, 3=Crop+Sort Icin Ceket/Elbise/Eski Ust Cikar
        void QueueCombo(const SuitComboDef& combo, int stripMode = -1)
        {
            m_queue.clear();
            m_active.active = false;
            m_pendingStripNude = false;
            m_cooldownTicks = 0;
            if (stripMode >= 0)
                m_pendingStripMode = stripMode;
            else
                m_pendingStripMode = (combo.jacketHash == 0) ? 1 : 0;

            if (combo.pantsHash  != 0) m_queue.push_back(combo.pantsHash);
            if (combo.shoesHash  != 0) m_queue.push_back(combo.shoesHash);
            if (combo.shirtHash  != 0) m_queue.push_back(combo.shirtHash);
            if (combo.jacketHash != 0) m_queue.push_back(combo.jacketHash);
        }

        void RequestStripNude()
        {
            m_queue.clear();
            m_active.active = false;
            m_cooldownTicks = 0;
            m_pendingStripMode = 0;
            m_pendingReset = false;
            m_pendingStripNude = true;
        }

        void RequestReset()
        {
            m_queue.clear();
            m_active.active = false;
            m_cooldownTicks = 0;
            m_pendingStripMode = 0;
            m_pendingStripNude = false;
            m_pendingReset = true;
        }

        bool HasWork() const
        {
            return m_pendingReset || m_pendingStripNude || m_composedStrip.active ||
                   m_pendingStripMode > 0 || m_active.active || !m_queue.empty();
        }

        // Her karede cagirilir; is yoksa 0 maliyetle doner.
        // Donus: 1 = yeni parca/ciplak uygulandi, 0 = beklemede/bosta, -1 = reset uygulandi, 2 = ciplak tamamlandi
        int Tick(uint64_t base, size_t imgSize, Ped me)
        {
            if (!HasWork()) return 0;

            if (m_pendingReset)
            {
                m_pendingReset = false;
                if (m_composedStrip.active)
                {
                    ReleaseComposerStateSeh(base, imgSize, m_composedStrip.state);
                    m_composedStrip.active = false;
                }
                if (m_activeStripState != 0xFFFFu)
                {
                    ReleaseComposerStateSeh(base, imgSize, m_activeStripState);
                    m_activeStripState = 0xFFFFu;
                }
                return ResetDefaultOutfitSeh(base, imgSize, me) ? -1 : 0;
            }

            if (m_pendingStripNude)
            {
                m_pendingStripNude = false;
                if (m_composedStrip.active)
                {
                    ReleaseComposerStateSeh(base, imgSize, m_composedStrip.state);
                    m_composedStrip.active = false;
                }
                int sr = BeginStripNudeSeh(base, imgSize, me, &m_composedStrip, &m_activeStripState);
                if (sr == 2) return 2;
                return 0;
            }

            if (m_composedStrip.active)
            {
                int pr = PollComposedStripSeh(base, imgSize, me, &m_composedStrip, &m_activeStripState);
                if (pr == 1) return 2;
                return 0;
            }

            if (m_pendingStripMode > 0)
            {
                int mode = m_pendingStripMode;
                m_pendingStripMode = 0;
                if (mode == 1)      RemoveJacketCategorySeh(base, imgSize, me);
                else if (mode == 2) RemoveOuterwearForBikiniSeh(base, imgSize, me);
                else if (mode == 3) RemoveOuterwearForCropShortSeh(base, imgSize, me);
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
        ActiveComposedStrip m_composedStrip = {};
        uint32_t m_activeStripState = 0xFFFFu;
        int m_cooldownTicks = 0;
        bool m_pendingReset = false;
        bool m_pendingStripNude = false;
        int m_pendingStripMode = 0;
    };
}
