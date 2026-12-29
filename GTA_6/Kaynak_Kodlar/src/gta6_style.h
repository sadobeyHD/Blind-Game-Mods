#pragma once
#include <windows.h>
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include "gta6_suits.h"

// GTA 6 Build 1.0.2.1 (1794606036) Stil & Sac Motoru (Lucia & Jason)
// - Kisa / Orta / Uzun Sac Stilleri (Lucia & Jason)
// - Canli Sac Rengi (Dogal + Boyali ozel renkler — shader draw_comp anlik boyama)
// - Sakal & Biyik (Jason) + Temiz Tiras
// - Gunes Gozlukleri, Luks Saatler & Sapkalar + Aksesuar Cikar
namespace sado_style
{
    enum StyleCategory : uint8_t
    {
        SCAT_HAIR_SHORT  = 0, // Kisa Saclar
        SCAT_HAIR_MEDIUM = 1, // Orta Saclar
        SCAT_HAIR_LONG   = 2, // Uzun Saclar
        SCAT_HAIR_COLOR  = 3, // Sac Renkleri (Canli Boyama)
        SCAT_BEARD       = 4, // Sakal & Biyik (Jason)
        SCAT_SHADES      = 5, // Gunes Gozlukleri
        SCAT_ACCESSORY   = 6, // Saatler & Sapkalar
        SCAT_COUNT       = 7
    };

    struct StyleItemDef
    {
        const char* trName;
        const char* trDesc;
        uint8_t gender;   // 0=Jason, 1=Lucia, 2=Ikisi (Unisex)
        uint8_t category; // StyleCategory
        uint32_t itemHash;
    };

    constexpr StyleItemDef kStyleItems[] = {
        // ==================== KISA SACLAR (LUCIA) ====================
        { "Kısa Pixie #01",              "Modern çok kısa pixie kesim saç.",                 1, SCAT_HAIR_SHORT,  0x05A97B43u },
        { "Kısa Pixie #02",              "Alternatif kısa pixie kesim saç.",                 1, SCAT_HAIR_SHORT,  0x359A836Eu },
        { "Klasik Pixie #01",            "Şık kısa pixie saç stili.",                        1, SCAT_HAIR_SHORT,  0xDB36E947u },
        { "Klasik Pixie #02",            "Zarif kısa pixie saç stili #02.",                  1, SCAT_HAIR_SHORT,  0xEE1DDF10u },
        { "Kısa Küt (Short Bob) #01",    "Çene hizasında modern kısa küt kesim.",            1, SCAT_HAIR_SHORT,  0xBE48A387u },
        { "Kısa Küt (Short Bob) #02",    "Alternatif kısa küt kesim #02.",                   1, SCAT_HAIR_SHORT,  0xC3BF63D0u },
        { "Kısa At Kuyruğu #01",         "Derli toplu kısa at kuyruğu.",                     1, SCAT_HAIR_SHORT,  0x04548650u },
        { "Kısa At Kuyruğu #02",         "Alternatif kısa at kuyruğu #02.",                  1, SCAT_HAIR_SHORT,  0x95EB2E34u },
        { "Kısa Topuz #01",              "Şık kısa topuz saç modeli.",                       1, SCAT_HAIR_SHORT,  0x069B1DCBu },
        { "Kısa Topuz #02",              "Alternatif kısa topuz #02.",                       1, SCAT_HAIR_SHORT,  0x133D5FD1u },
        { "Asker Kesimi (Buzzcut) #01",  "Çok kısa tıraşlı cesur kesim.",                    1, SCAT_HAIR_SHORT,  0x2BA65CE3u },
        { "Asker Kesimi (Buzzcut) #02",  "Alternatif çok kısa kesim #02.",                   1, SCAT_HAIR_SHORT,  0x4D8422AFu },

        // ==================== KISA SACLAR (JASON) ====================
        { "Kısa Klasik #01",             "Temiz ve klasik kısa erkek kesimi.",               0, SCAT_HAIR_SHORT,  0x05645E02u },
        { "Kısa Klasik #02",             "Modern kısa erkek saç kesimi #02.",                0, SCAT_HAIR_SHORT,  0x1B3D1E4Fu },
        { "Çok Kısa Buzzcut #01",        "Asker tıraşı kısa buzzcut.",                       0, SCAT_HAIR_SHORT,  0xE0946339u },
        { "Çok Kısa Buzzcut #02",        "Alternatif kısa buzzcut #02.",                     0, SCAT_HAIR_SHORT,  0xE944084Eu },
        { "Klasik Buzzcut #04",          "Dengeli kısa buzzcut modeli.",                     0, SCAT_HAIR_SHORT,  0x08DB0540u },
        { "Kısa Dikenli (Spiky) #01",    "Hafif dik modern kısa saç.",                       0, SCAT_HAIR_SHORT,  0x2BA0383Fu },
        { "Kısa Dikenli (Spiky) #02",    "Alternatif kısa dikenli saç #02.",                 0, SCAT_HAIR_SHORT,  0x2D23FA68u },
        { "Kısa Quiff #01",              "Önü kalkık şık kısa erkek modeli.",                0, SCAT_HAIR_SHORT,  0x4856009Du },
        { "Kısa Quiff #02",              "Alternatif kısa quiff #02.",                       0, SCAT_HAIR_SHORT,  0xB8D27589u },
        { "Kısa Pompadour",              "Klasik şık kısa pompadour kesim.",                 0, SCAT_HAIR_SHORT,  0x8EB4F9C4u },
        { "Kısa Bob Erkek",              "Kısa bob erkek kesimi.",                           0, SCAT_HAIR_SHORT,  0x081460FBu },
        { "Kısa Mohawk",                 "Kısa asi mohawk kesim.",                           0, SCAT_HAIR_SHORT,  0x4BFA7563u },

        // ==================== ORTA SACLAR (LUCIA) ====================
        { "Orta Boy Doğal #01",          "Omuz hizasında doğal orta boy saç.",               1, SCAT_HAIR_MEDIUM, 0x05085AC3u },
        { "Orta Boy Doğal #02",          "Alternatif omuz hizası orta saç #02.",             1, SCAT_HAIR_MEDIUM, 0x0C59358Cu },
        { "Orta Küt (Medium Bob) #01",   "Şık omuz üstü orta küt kesim.",                    1, SCAT_HAIR_MEDIUM, 0xA238D55Du },
        { "Orta Küt (Medium Bob) #02",   "Alternatif orta küt kesim #02.",                   1, SCAT_HAIR_MEDIUM, 0xBDD667CDu },
        { "Klasik Küt (Bob) #01",        "Klasik bob saç modeli.",                           1, SCAT_HAIR_MEDIUM, 0x050C999Fu },
        { "Klasik Küt (Bob) #02",        "Alternatif klasik bob #02.",                       1, SCAT_HAIR_MEDIUM, 0x182CE289u },
        { "Orta At Kuyruğu",             "Orta uzunlukta şık at kuyruğu.",                   1, SCAT_HAIR_MEDIUM, 0xD4ACD6DBu },
        { "Orta Topuz",                  "Orta hacimli klasik topuz.",                       1, SCAT_HAIR_MEDIUM, 0xC97A8416u },
        { "Orta Tepe Topuz (Top Knot)",  "Modern yüksek tepe topuzu.",                       1, SCAT_HAIR_MEDIUM, 0xA726D028u },
        { "Orta Rasta (Dreadlocks)",     "Orta boy rasta saç modeli.",                       1, SCAT_HAIR_MEDIUM, 0xAD4A1229u },
        { "Orta İkili Örgü / Pigtails",  "Orta boy ikili toplanmış saç.",                    1, SCAT_HAIR_MEDIUM, 0x8224530Fu },

        // ==================== ORTA SACLAR (JASON) ====================
        { "Orta Boy Doğal #06",          "Doğal dağınık orta boy erkek saçı.",               0, SCAT_HAIR_MEDIUM, 0x0ED7BB50u },
        { "Orta Boy Doğal #07",          "Alternatif orta boy erkek saçı #07.",              0, SCAT_HAIR_MEDIUM, 0x262EB537u },
        { "Orta Bob Erkek",              "Orta uzunlukta bob kesim.",                        0, SCAT_HAIR_MEDIUM, 0x76F5FA46u },
        { "Orta Mullet #01",             "Vice City stili orta boy mullet.",                 0, SCAT_HAIR_MEDIUM, 0x113628DFu },
        { "Orta Mullet #02",             "Alternatif orta boy mullet #02.",                  0, SCAT_HAIR_MEDIUM, 0x31619AC0u },
        { "Orta Örgü (Cornrows) #01",    "Sıkı örgü cornrows orta boy.",                     0, SCAT_HAIR_MEDIUM, 0x3D380D25u },
        { "Orta At Kuyruğu Erkek",       "Arkadan toplu orta boy erkek saçı.",               0, SCAT_HAIR_MEDIUM, 0x6F4D8E0Fu },
        { "Dikenli (Spiky) #01",         "Orta boy belirgin dikenli saç.",                   0, SCAT_HAIR_MEDIUM, 0x5B9603EAu },
        { "Klasik Mohawk",               "Belirgin orta boy mohawk.",                        0, SCAT_HAIR_MEDIUM, 0x0304CF53u },

        // ==================== UZUN SACLAR (LUCIA) ====================
        { "Uzun Dalgalı #01",            "Omuzlardan dökülen uzun şık saç #01.",             1, SCAT_HAIR_LONG,   0x017AE5F6u },
        { "Uzun Dalgalı #02",            "Alternatif uzun açık saç #02.",                    1, SCAT_HAIR_LONG,   0x09F4EF4Fu },
        { "Uzun Küt (Long Bob)",         "Uzun şık lob/bob kesim.",                          1, SCAT_HAIR_LONG,   0xA6A9A0ACu },
        { "Uzun At Kuyruğu #01",         "Uzun sportif ve şık at kuyruğu.",                  1, SCAT_HAIR_LONG,   0x01818E56u },
        { "Uzun At Kuyruğu #02",         "Alternatif uzun at kuyruğu #02.",                  1, SCAT_HAIR_LONG,   0x0799433Cu },
        { "Uzun Topuz",                  "Dolgun uzun saç topuzu.",                          1, SCAT_HAIR_LONG,   0xA27D6925u },
        { "Uzun Tepe Topuz #01",         "Yüksek dolgun tepe topuzu #01.",                   1, SCAT_HAIR_LONG,   0x03D869F2u },
        { "Uzun Tepe Topuz #02",         "Alternatif yüksek tepe topuzu #02.",               1, SCAT_HAIR_LONG,   0x4CE44D58u },
        { "Uzun Rasta (Dreadlocks) #01", "Uzun dökümlü rasta saç modeli.",                   1, SCAT_HAIR_LONG,   0x3AE311A7u },
        { "Uzun Rasta (Dreadlocks) #02", "Alternatif uzun rasta #02.",                       1, SCAT_HAIR_LONG,   0x4F9870FCu },
        { "Uzun Örgü (Cornrows) #01",    "Uzun sıkı örgü cornrows modeli.",                  1, SCAT_HAIR_LONG,   0x48046A85u },
        { "Uzun Afro #01",               "Dolgun uzun afro saç modeli.",                     1, SCAT_HAIR_LONG,   0x4B5F8F53u },
        { "Uzun İkili Örgü / Pigtails",  "Uzun ikili saç modeli.",                           1, SCAT_HAIR_LONG,   0x79E20F87u },
        { "Uzun Mullet #01",             "Retro uzun mullet kesim.",                         1, SCAT_HAIR_LONG,   0x7E9D63B6u },

        // ==================== UZUN SACLAR (JASON) ====================
        { "Uzun Açık Erkek #31",         "Omuz hizasında uzun erkek saçı.",                  0, SCAT_HAIR_LONG,   0x3AC3F0BCu },
        { "Uzun Açık Erkek #32",         "Alternatif uzun erkek saçı #32.",                  0, SCAT_HAIR_LONG,   0x840D4B5Au },
        { "Uzun Bob Erkek #02",          "Uzun düz bob erkek saçı.",                         0, SCAT_HAIR_LONG,   0x4B7B8CDDu },
        { "Uzun Mullet Erkek #03",       "Uzun arkadan dökümlü mullet.",                     0, SCAT_HAIR_LONG,   0x62D9EEF5u },
        { "Uzun Rasta Erkek #04",        "Uzun rasta (dreadlocks) erkek saçı.",              0, SCAT_HAIR_LONG,   0x2C319F0Fu },
        { "Uzun Örgü Erkek #05",         "Uzun cornrows örgü erkek saçı.",                   0, SCAT_HAIR_LONG,   0xF63B3EF6u },

        // ==================== CANLI SAC RENKLERI (UNISEX — LUCIA & JASON) ====================
        { "Simsiyah (Doğal #01)",        "Derin simsiyah doğal saç rengi.",                  2, SCAT_HAIR_COLOR,  0x09002D44u },
        { "Gece Siyahı (#02)",           "Parlak gece siyahı saç tonu.",                     2, SCAT_HAIR_COLOR,  0x1DACD69Du },
        { "Koyu Kömür Siyahı (#03)",     "Mat koyu siyah saç rengi.",                        2, SCAT_HAIR_COLOR,  0x20D64A62u },
        { "Koyu Kahverengi (#01)",       "Doğal kestane / koyu kahverengi.",                 2, SCAT_HAIR_COLOR,  0x02851771u },
        { "Çikolata Kahve (#02)",        "Sıcak çikolata kahverengi tonu.",                  2, SCAT_HAIR_COLOR,  0x02F45B60u },
        { "Fındık Kahve (#03)",          "Açık fındık kahverengi tonu.",                     2, SCAT_HAIR_COLOR,  0x055EC27Au },
        { "Altın Sarısı (#01)",          "Parlak doğal altın sarısı saç.",                   2, SCAT_HAIR_COLOR,  0x06042FD3u },
        { "Bal Sarısı (#02)",            "Sıcak bal sarısı saç tonu.",                       2, SCAT_HAIR_COLOR,  0x088F6611u },
        { "Küllü Sarı (#03)",            "Modern küllü sarı saç rengi.",                     2, SCAT_HAIR_COLOR,  0x0983B540u },
        { "Açık Kumral (#01)",           "Doğal açık kumral saç tonu.",                      2, SCAT_HAIR_COLOR,  0x00186F21u },
        { "Sıcak Kumral (#02)",          "Güneş ışıltılı kumral ton.",                       2, SCAT_HAIR_COLOR,  0x18B347EBu },
        { "Kızıl / Bakır (#01)",         "Canlı doğal kızıl / bakır saç.",                   2, SCAT_HAIR_COLOR,  0x2A730BA6u },
        { "Koyu Kızıl (#02)",            "Derin şarap kızılı saç tonu.",                     2, SCAT_HAIR_COLOR,  0x40818345u },
        { "Alev Kızılı (#03)",           "Parlak bakır alev kızılı.",                        2, SCAT_HAIR_COLOR,  0x504B5756u },
        { "Gümüş Gri (#01)",             "Şık gümüş / kır gri saç tonu.",                    2, SCAT_HAIR_COLOR,  0x1DE4717Eu },
        { "Koyu Çelik Grisi (#02)",      "Dumanlı çelik grisi saç.",                         2, SCAT_HAIR_COLOR,  0x1F5B805Cu },
        { "Platin Sarı / Beyaz (#01)",   "Çok açık platin sarısı / açılmış saç.",            2, SCAT_HAIR_COLOR,  0x183B23A7u },
        { "Buz Platin (#02)",            "Buz beyazı platin saç tonu.",                      2, SCAT_HAIR_COLOR,  0x302259C5u },
        { "Özel Boya Tonu #01",          "Canlı renkli özel kuaför boyası #01.",             2, SCAT_HAIR_COLOR,  0x0106D882u },
        { "Özel Boya Tonu #02",          "Canlı renkli özel kuaför boyası #02.",             2, SCAT_HAIR_COLOR,  0x07D15372u },
        { "Özel Boya Tonu #03",          "Canlı renkli özel kuaför boyası #03.",             2, SCAT_HAIR_COLOR,  0x1261CDEAu },
        { "Özel Boya Tonu #04",          "Canlı renkli özel kuaför boyası #04.",             2, SCAT_HAIR_COLOR,  0x2E1280D4u },
        { "Özel Boya Tonu #05",          "Canlı renkli özel kuaför boyası #05.",             2, SCAT_HAIR_COLOR,  0x366B30A5u },
        { "Özel Boya Tonu #06",          "Canlı renkli özel kuaför boyası #06.",             2, SCAT_HAIR_COLOR,  0x40B4C934u },
        { "Özel Boya Tonu #07",          "Canlı renkli özel kuaför boyası #07.",             2, SCAT_HAIR_COLOR,  0x5A9576B6u },
        { "Özel Boya Tonu #08",          "Canlı renkli özel kuaför boyası #08.",             2, SCAT_HAIR_COLOR,  0x6C08814Au },
        { "Özel Boya Tonu #09",          "Canlı renkli özel kuaför boyası #09.",             2, SCAT_HAIR_COLOR,  0x813526DCu },
        { "Özel Boya Tonu #10",          "Canlı renkli özel kuaför boyası #10.",             2, SCAT_HAIR_COLOR,  0x9AE53CC2u },

        // ==================== SAKAL & BIYIK (JASON) ====================
        { "Tam Sakal (Gür) #01",         "Gür ve dolu tam sakal #01.",                       0, SCAT_BEARD,       0x0F973A16u },
        { "Tam Sakal (Orta) #02",        "Orta uzunlukta tam sakal #02.",                    0, SCAT_BEARD,       0x11E6DA7Cu },
        { "Tam Sakal (Uzun) #03",        "Uzun yoğun tam sakal #03.",                        0, SCAT_BEARD,       0x2BAEF245u },
        { "Keçi Sakalı #01",             "Klasik keçi sakalı #01.",                          0, SCAT_BEARD,       0x0C9BAB14u },
        { "Keçi Sakalı #02",             "Alternatif keçi sakalı #02.",                      0, SCAT_BEARD,       0x18C57D8Eu },
        { "Keçi Sakalı #03",             "Şık kesimli keçi sakalı #03.",                     0, SCAT_BEARD,       0x223F669Eu },
        { "İnce Çizgi Sakal #01",        "İnce şık çizgi sakal #01.",                        0, SCAT_BEARD,       0x2EA52C8Fu },
        { "İnce Çizgi Sakal #02",        "Alternatif ince sakal #02.",                       0, SCAT_BEARD,       0x622A36FBu },
        { "Kısa Kirli Sakal #01",        "Kısa bakımlı kirli sakal #01.",                    0, SCAT_BEARD,       0x060EFD26u },
        { "Kısa Kirli Sakal #02",        "Alternatif kısa sakal #02.",                       0, SCAT_BEARD,       0x021DA23Cu },
        { "Kısa Kirli Sakal #03",        "Hafif kısa sakal #03.",                            0, SCAT_BEARD,       0x046EB6DAu },

        // ==================== GUNES GOZLUKLERI (LUCIA & JASON) ====================
        { "Siyah Klasik Gözlük",         "Şık siyah klasik güneş gözlüğü.",                  1, SCAT_SHADES,      0x001FB041u },
        { "Siyah Yuvarlak Gözlük",       "Retro siyah yuvarlak güneş gözlüğü.",              1, SCAT_SHADES,      0x2B1BD311u },
        { "Siyah Kare Gözlük",           "Modern siyah kare güneş gözlüğü.",                 1, SCAT_SHADES,      0x01392584u },
        { "Siyah Spor Gözlük",           "Sportif siyah güneş gözlüğü.",                     1, SCAT_SHADES,      0x263F0272u },
        { "Siyah Wrap Gözlük",           "Yüzü saran siyah güneş gözlüğü.",                  1, SCAT_SHADES,      0x1DA47004u },
        { "Kahverengi Yuvarlak Gözlük",  "Sıcak kahverengi şık güneş gözlüğü.",              1, SCAT_SHADES,      0x17EB2CB0u },
        { "Mavi Şık Gözlük",             "Vice City mavi güneş gözlüğü.",                    1, SCAT_SHADES,      0x0CA4079Au },
        { "Siyah Klasik Gözlük (Erkek)", "Klasik siyah güneş gözlüğü.",                      0, SCAT_SHADES,      0x41542866u },
        { "Siyah Kare Gözlük (Erkek)",   "Modern kare siyah güneş gözlüğü.",                 0, SCAT_SHADES,      0x06E4C838u },
        { "Siyah Yuvarlak Gözlük (Erkek)","Yuvarlak çerçeveli siyah gözlük.",                0, SCAT_SHADES,      0x3AB3994Du },
        { "Siyah Wrap Gözlük (Erkek)",   "Sportif siyah wrap güneş gözlüğü.",                0, SCAT_SHADES,      0x1EB93494u },
        { "Kahverengi Gözlük (Erkek)",   "Klasik kahverengi güneş gözlüğü.",                 0, SCAT_SHADES,      0x08615CE6u },
        { "Mavi Kare Gözlük (Erkek)",    "Mavi camlı kare güneş gözlüğü.",                   0, SCAT_SHADES,      0x31C3A7B4u },

        // ==================== SAATLER & SAPKALAR (LUCIA & JASON) ====================
        { "Lüks Klasik Saat",            "Takım elbise ve gece kıyafetine uygun klasik saat.",1, SCAT_ACCESSORY,  0x06CDA1E6u },
        { "Günlük Şık Saat",             "Şık günlük kol saati.",                            1, SCAT_ACCESSORY,   0x075FABCAu },
        { "Mor Tasarım Saat",            "Özel mor kordonlu şık saat.",                      1, SCAT_ACCESSORY,   0xBC212D39u },
        { "Siyah Fedora Şapka",          "Klasik şık siyah fedora şapka.",                   1, SCAT_ACCESSORY,   0x27F6DD09u },
        { "Siyah Kovboy Şapkası",        "Tarz siyah kovboy şapkası.",                       1, SCAT_ACCESSORY,   0x097046AEu },
        { "Siyah Şapka (Cap)",           "Siyah spor şapka.",                                1, SCAT_ACCESSORY,   0x88F3DC47u },
        { "Siyah Balıkçı Şapka",         "Siyah bucket şapka.",                              1, SCAT_ACCESSORY,   0x3DF62253u },
        { "Siyah Bere",                  "Klasik siyah bere.",                               1, SCAT_ACCESSORY,   0x6091BFD3u },
        { "Lüks Klasik Saat (Erkek)",    "Takım elbiseye uygun klasik erkek saati.",         0, SCAT_ACCESSORY,   0x264ACF3Fu },
        { "Günlük Saat (Erkek)",         "Modern günlük erkek kol saati.",                   0, SCAT_ACCESSORY,   0x0E9A1195u },
        { "Siyah Fedora Şapka (Erkek)",  "Klasik siyah erkek fedora şapkası.",               0, SCAT_ACCESSORY,   0xCF3398B7u },
        { "Siyah Kovboy Şapkası (Erkek)","Siyah erkek kovboy şapkası.",                      0, SCAT_ACCESSORY,   0xAB91E761u },
        { "Siyah Balıkçı Şapka (Erkek)", "Siyah bucket şapka.",                              0, SCAT_ACCESSORY,   0x33EC9B8Eu },
        { "Siyah Bere (Erkek)",          "Siyah klasik erkek beresi.",                       0, SCAT_ACCESSORY,   0x8FC917C1u },
    };

    constexpr int kStyleItemCount = (int)(sizeof(kStyleItems) / sizeof(kStyleItems[0]));

    // ---- Build 1.0.2.1 Canli Sac Rengi RVA & Sabitleri ----
    constexpr uint64_t kRvaHairColorPresetsLookup = 0x00874610ull;
    constexpr uint64_t kRvaQuerySingleHashTag     = 0x00874560ull;
    constexpr uint64_t kRvaResolveDrawComp        = 0x04E4F780ull;
    constexpr uint64_t kRvaApplyHairColorDrawComp = 0x0053DCE0ull;

    constexpr uint32_t kTagHairColorMap           = 0xB28C2B3Fu;
    constexpr uint32_t kTagHairColorSingle        = 0x3938F375u;
    constexpr uint32_t kTagHairColorSecondary     = 0x86A7E2F6u;

    constexpr uint32_t kCatBeard                  = 0x44D2709Fu;
    constexpr uint32_t kCatShades                 = 0xD49A5421u;
    constexpr uint32_t kCatHats                   = 0x9925C067u;
    constexpr uint32_t kCatWatches                = 0x7FE84E9Eu;
    constexpr uint64_t kRvaPickRandomOutfit       = 0x0075F0E0ull;

    constexpr uint32_t kHairTargetCats[5] = {
        0x864B03AEu, // hair
        0x44D2709Fu, // beard
        0x7C50AD43u, // mustache
        0xA228CC57u, // eyebrows
        0x83A664E7u, // stubble
    };

    struct HairMaterialState
    {
        uint32_t primary_preset;
        uint32_t secondary_preset;
        uint32_t cat_or_slot;
        uint32_t tint_override;
        uint8_t flag_10;
        uint8_t flag_11;
        uint8_t pad[2];
    };

    inline bool IsHairTargetCat(uint32_t cat)
    {
        for (uint32_t c : kHairTargetCats)
            if (c == cat) return true;
        return false;
    }

    // POD-only SEH: Herhangi bir MetaPed kategorisini cikarir (orn. Sakal/Tiras, Gozluk, Sapka)
    inline void RemoveCategorySeh(uint64_t base, size_t imgSize, Ped me, uint32_t catHash)
    {
        if (!base || imgSize < 0x0B000000ull || catHash == 0) return;
        __try
        {
            uint64_t ped = sado_suits::ResolvePlayerPedSeh(base, imgSize, me);
            if (!sado_suits::IsPtrOk(ped)) return;
            uint32_t entId = *reinterpret_cast<const uint32_t*>(ped + sado_suits::kOffPedEntityId);
            if (entId == 0) return;
            using GetMpDataFn = uint64_t(__fastcall*)(uint32_t);
            if (!sado_suits::IsPtrOk(reinterpret_cast<GetMpDataFn>(base + sado_suits::kRvaGetPedMetapedData)(entId)))
                return;

            struct CatSlice16
            {
                const uint32_t* ptr;
                uint32_t count;
                uint32_t pad;
            };
            CatSlice16 slice = { &catHash, 1u, 0u };
            using RemoveCatsFn = void(__fastcall*)(uint64_t, const CatSlice16*, uint8_t*, uint8_t);
            reinterpret_cast<RemoveCatsFn>(base + sado_suits::kRvaRemoveCategories)(ped, &slice, nullptr, 0x1Du);
        }
        __except (EXCEPTION_EXECUTE_HANDLER)
        {
        }
    }

    // POD-only SEH: Canli sac rengi (haircolor item hash -> preset cozumleme + draw_comp anlik boyama)
    // Donus: boyanan bilesen sayisi (>0 basarili)
    inline int ApplyHairColorSeh(uint64_t base, size_t imgSize, Ped me, uint32_t colorItemHash)
    {
        if (!base || imgSize < 0x0B000000ull || colorItemHash == 0) return 0;
        __try
        {
            uint64_t ped = sado_suits::ResolvePlayerPedSeh(base, imgSize, me);
            if (!sado_suits::IsPtrOk(ped)) return 0;

            uint64_t mi = *reinterpret_cast<const uint64_t*>(ped + sado_suits::kOffPedModelInfo);
            if (!sado_suits::IsPtrOk(mi)) return 0;
            uint64_t h64 = *reinterpret_cast<const uint64_t*>(mi + sado_suits::kOffModelInfoHash64);
            if (h64 == 0) return 0;

            using GetMpTypeFn = uint8_t(__fastcall*)(uint64_t);
            uint8_t mpType = reinterpret_cast<GetMpTypeFn>(base + sado_suits::kRvaGetMetapedType)(h64);

            using LookupPresetFn = uint64_t(__fastcall*)(uint32_t);
            auto lookupPreset = reinterpret_cast<LookupPresetFn>(base + kRvaHairColorPresetsLookup);
            auto isValidPreset = [&](uint32_t h) -> bool {
                return h != 0 && sado_suits::IsPtrOk(lookupPreset(h));
            };

            uint32_t pri = isValidPreset(colorItemHash) ? colorItemHash : 0u;
            uint32_t sec = 0u;

            uint8_t types[3] = { mpType, 1u, 0u };
            int typeLen = 0;
            {
                uint8_t uniq[3] = {};
                for (int ti = 0; ti < 3; ++ti)
                {
                    bool dup = false;
                    for (int tj = 0; tj < typeLen; ++tj) if (uniq[tj] == types[ti]) { dup = true; break; }
                    if (!dup) uniq[typeLen++] = types[ti];
                }
                for (int ti = 0; ti < typeLen; ++ti) types[ti] = uniq[ti];
            }

            auto scanTagMap = [&](uint64_t data, uint16_t cnt) {
                if (!sado_suits::IsPtrOk(data) || cnt == 0) return;
                uint16_t n = (cnt > 256u) ? 256u : cnt;
                uint32_t fallbackPri = 0u;
                for (uint16_t i = 0; i < n; ++i)
                {
                    uint64_t entry = data + static_cast<uint64_t>(i) * 0x18ull;
                    uint32_t key = *reinterpret_cast<const uint32_t*>(entry);
                    uint32_t len = *reinterpret_cast<const uint32_t*>(entry + 0x0Cull);
                    uint64_t ptr = *reinterpret_cast<const uint64_t*>(entry + 0x10ull);
                    if (key == 0 || len == 0 || len > 64u || !sado_suits::IsPtrOk(ptr)) continue;

                    if (sec == 0 && key == kTagHairColorSecondary)
                    {
                        uint32_t v0 = *reinterpret_cast<const uint32_t*>(ptr);
                        if (v0 != 0) sec = v0;
                    }
                    if (pri == 0)
                    {
                        uint32_t found = 0u;
                        for (uint32_t k = 1; k < len; k += 2)
                        {
                            uint32_t v = *reinterpret_cast<const uint32_t*>(ptr + static_cast<uint64_t>(k) * 4ull);
                            if (isValidPreset(v)) { found = v; break; }
                        }
                        if (found == 0u)
                        {
                            for (uint32_t k = 0; k < len; ++k)
                            {
                                uint32_t v = *reinterpret_cast<const uint32_t*>(ptr + static_cast<uint64_t>(k) * 4ull);
                                if (isValidPreset(v)) { found = v; break; }
                            }
                        }
                        if (found != 0u)
                        {
                            if (key == kTagHairColorMap || key == kTagHairColorSingle)
                                pri = found;
                            else if (fallbackPri == 0u)
                                fallbackPri = found;
                        }
                    }
                }
                if (pri == 0u && fallbackPri != 0u) pri = fallbackPri;
            };

            // 1) Item + variation hash-tag haritalarini tara
            using LookupItemFn = uint64_t(__fastcall*)(uint8_t, uint32_t);
            auto lookupItem = reinterpret_cast<LookupItemFn>(base + sado_suits::kRvaMetapedLookupItem);
            for (int ti = 0; ti < typeLen && (pri == 0u || sec == 0u); ++ti)
            {
                uint32_t curH = colorItemHash;
                for (int hop = 0; hop < 8 && curH != 0; ++hop)
                {
                    uint64_t info = lookupItem(types[ti], curH);
                    if (!sado_suits::IsPtrOk(info)) break;
                    uint64_t idata = *reinterpret_cast<const uint64_t*>(info + 0x30ull);
                    uint16_t icnt  = *reinterpret_cast<const uint16_t*>(info + 0x38ull);
                    scanTagMap(idata, icnt);

                    int32_t varCnt = *reinterpret_cast<const int32_t*>(info + 0x0Cull);
                    uint64_t varArr = *reinterpret_cast<const uint64_t*>(info + 0x10ull);
                    if (varCnt > 0 && varCnt <= 32 && sado_suits::IsPtrOk(varArr))
                    {
                        for (int32_t vi = 0; vi < varCnt && (pri == 0u || sec == 0u); ++vi)
                        {
                            uint64_t vEntry = varArr + static_cast<uint64_t>(vi) * 0xB8ull;
                            if (pri == 0u)
                            {
                                uint32_t vh = *reinterpret_cast<const uint32_t*>(vEntry);
                                if (isValidPreset(vh)) pri = vh;
                            }
                            uint64_t vdata = *reinterpret_cast<const uint64_t*>(vEntry + 0xA8ull);
                            uint16_t vcnt  = *reinterpret_cast<const uint16_t*>(vEntry + 0xB0ull);
                            scanTagMap(vdata, vcnt);
                        }
                    }
                    if (pri != 0u && sec != 0u) break;
                    uint32_t parentH = *reinterpret_cast<const uint32_t*>(info + 0x04ull);
                    if (parentH == 0u || parentH == curH) break;
                    curH = parentH;
                }
            }

            // 2) Single hash tag fallback
            if (pri == 0u)
            {
                using QuerySingleFn = uint8_t(__fastcall*)(uint32_t*, uint32_t, uint32_t, uint32_t);
                auto querySingle = reinterpret_cast<QuerySingleFn>(base + kRvaQuerySingleHashTag);
                for (int ti = 0; ti < typeLen && pri == 0u; ++ti)
                {
                    if (sec == 0u)
                    {
                        uint32_t sh = 0u;
                        querySingle(&sh, types[ti], colorItemHash, kTagHairColorSecondary);
                        if (sh != 0u) sec = sh;
                    }
                    uint32_t tags[2] = { kTagHairColorSingle, kTagHairColorMap };
                    for (int k = 0; k < 2; ++k)
                    {
                        uint32_t oh = 0u;
                        querySingle(&oh, types[ti], colorItemHash, tags[k]);
                        if (isValidPreset(oh)) { pri = oh; break; }
                    }
                }
            }

            if (pri == 0u) return 0;

            // 3) Pedin aktif sac/sakal/biyik/kas draw bilesenlerine anlik uygula
            uint64_t drawHandler = *reinterpret_cast<const uint64_t*>(ped + 0x28ull);
            if (!sado_suits::IsPtrOk(drawHandler)) return 0;
            uint64_t vt = *reinterpret_cast<const uint64_t*>(drawHandler);
            if (!sado_suits::IsPtrOk(vt)) return 0;
            uint64_t getRdiAddr = *reinterpret_cast<const uint64_t*>(vt + 0x118ull);
            if (!sado_suits::IsPtrOk(getRdiAddr)) return 0;
            using GetRdiFn = uint64_t(__fastcall*)(uint64_t);
            uint64_t rdi = reinterpret_cast<GetRdiFn>(getRdiAddr)(drawHandler);
            if (!sado_suits::IsPtrOk(rdi)) return 0;

            uint32_t count = *reinterpret_cast<const uint32_t*>(rdi + 0x1Cull);
            if (count > 128u) count = 128u;
            uint64_t entries = *reinterpret_cast<const uint64_t*>(rdi + 0x20ull);
            uint64_t handlesArr = *reinterpret_cast<const uint64_t*>(rdi + 0xE0ull);
            if (count == 0u || !sado_suits::IsPtrOk(entries) || !sado_suits::IsPtrOk(handlesArr))
                return 0;

            using ResolveDcFn = uint64_t(__fastcall*)(uint32_t);
            using ApplyDcFn   = void(__fastcall*)(uint64_t, const HairMaterialState*, const uint32_t*);
            auto resolveDc = reinterpret_cast<ResolveDcFn>(base + kRvaResolveDrawComp);
            auto applyDc   = reinterpret_cast<ApplyDcFn>(base + kRvaApplyHairColorDrawComp);

            int recolored = 0;
            for (uint32_t idx = 0; idx < count; ++idx)
            {
                uint8_t bitByte = *reinterpret_cast<const uint8_t*>(rdi + 0x384ull + (idx >> 3));
                if ((bitByte & (1u << (idx & 7u))) == 0) continue;

                uint32_t cat = *reinterpret_cast<const uint32_t*>(entries + static_cast<uint64_t>(idx) * 0x110ull + 0x1Cull);
                if (!IsHairTargetCat(cat)) continue;

                uint64_t hSlot = handlesArr + static_cast<uint64_t>(idx) * 0x10ull;
                uint64_t hPtr = *reinterpret_cast<const uint64_t*>(hSlot);
                uint16_t hCnt = *reinterpret_cast<const uint16_t*>(hSlot + 0x08ull);
                if (hCnt > 16u) hCnt = 16u;
                if (!sado_suits::IsPtrOk(hPtr) || hCnt == 0u) continue;

                for (uint16_t j = 0; j < hCnt; ++j)
                {
                    uint32_t handle = *reinterpret_cast<const uint32_t*>(hPtr + static_cast<uint64_t>(j) * 4ull);
                    if (handle == 0xFFFFFFFFu) continue;
                    uint64_t dc = resolveDc(handle);
                    if (!sado_suits::IsPtrOk(dc)) continue;

                    uint32_t existingSec = *reinterpret_cast<const uint32_t*>(dc + 0x1F4ull);
                    uint32_t effSec = (sec != 0u) ? sec : existingSec;
                    uint32_t tintVec[4] = {
                        *reinterpret_cast<const uint32_t*>(dc + 0x1D8ull),
                        *reinterpret_cast<const uint32_t*>(dc + 0x1DCull),
                        *reinterpret_cast<const uint32_t*>(dc + 0x1E0ull),
                        *reinterpret_cast<const uint32_t*>(dc + 0x1E4ull)
                    };
                    uint8_t existing213 = *reinterpret_cast<const uint8_t*>(dc + 0x213ull);
                    uint32_t catSlot = (cat == 0xA228CC57u || cat == 0x83A664E7u || cat == 0x7C50AD43u || cat == 0x44D2709Fu) ? cat : 0u;
                    HairMaterialState st = {
                        pri,
                        effSec,
                        catSlot,
                        0u,
                        static_cast<uint8_t>((existing213 & 0x80u) ? 0u : 0xFFu),
                        0u,
                        { 0u, 0u }
                    };
                    applyDc(dc, &st, tintVec);
                    ++recolored;
                }
            }
            return recolored;
        }
        __except (EXCEPTION_EXECUTE_HANDLER)
        {
            return 0;
        }
    }

    // POD-only SEH: Yeni spawn edilen MetaPed korumanin kiyafetini kesinlikle gorunur yukler
    inline void EnsureSpawnedPedOutfitSeh(uint64_t base, size_t imgSize, Ped targetPed)
    {
        if (!base || imgSize < 0x0B000000ull || !targetPed.valid()) return;
        __try
        {
            alignas(16) const Ped ref = targetPed;
            using PedFromRefFn = uint64_t(__fastcall*)(const Ped*);
            uint64_t ped = reinterpret_cast<PedFromRefFn>(base + sado_suits::kRvaPedFromRef)(&ref);
            if (!sado_suits::IsPtrOk(ped)) return;
            uint64_t mi = *reinterpret_cast<const uint64_t*>(ped + sado_suits::kOffPedModelInfo);
            if (!sado_suits::IsPtrOk(mi)) return;
            uint32_t modelId = *reinterpret_cast<const uint32_t*>(mi + sado_suits::kOffModelInfoId);
            if (modelId == 0) return;

            sado_suits::MetaPedOutfitHandle oh = {};
            using PickFn = sado_suits::MetaPedOutfitHandle*(__fastcall*)(sado_suits::MetaPedOutfitHandle*, uint32_t, const uint8_t*);
            reinterpret_cast<PickFn>(base + kRvaPickRandomOutfit)(&oh, modelId, nullptr);
            if (oh.outfitHash == 0) return;
            oh.flags = (oh.flags & ~0x00FF0000u) | 0x000F0000u;

            uint32_t outTok[4] = {};
            sado_suits::Zero32 zFilter = {};
            using StreamApplyFn = void(__fastcall*)(uint32_t*, uint64_t, uint8_t, const sado_suits::MetaPedOutfitHandle*, uint8_t, const sado_suits::Zero32*);
            reinterpret_cast<StreamApplyFn>(base + sado_suits::kRvaStreamApplyOutfit)(outTok, ped, 2u, &oh, 2u, &zFilter);
        }
        __except (EXCEPTION_EXECUTE_HANDLER)
        {
        }
    }
} // namespace sado_style
