#pragma once
#include <cstdint>

// GTA 6 Build 1.0.2.1 (1794606036) Dogrulanmis 106 Silah Katalogu
// Kategoriler:
// 0=Tabancalar, 1=Altipatlar, 2=Hafif Makineli, 3=Pompali Tufekler,
// 4=Taarruz Tufekleri, 5=Taktik Tufekler, 6=Keskin Nisanci, 7=Makineli Tufekler,
// 8=Roketatarlar, 9=Patlayicilar, 10=Ozel Silahlar, 11=Yakin Dovus,
// 12=Spor, 13=Ekipman

struct Gta6WeaponEntry
{
    uint32_t hash;
    const char* name;
    uint8_t category;
};

static constexpr int kGta6WeaponCategoryCount = 14;

static inline const char* Gta6WeaponCategoryNameTr(int cat)
{
    switch (cat)
    {
    case 0:  return "Tabancalar";
    case 1:  return "Altıpatlar";
    case 2:  return "Hafif Makineli";
    case 3:  return "Pompalı Tüfekler";
    case 4:  return "Taarruz Tüfekleri";
    case 5:  return "Taktik Tüfekler";
    case 6:  return "Keskin Nişancı";
    case 7:  return "Makineli Tüfekler";
    case 8:  return "Roketatarlar";
    case 9:  return "Patlayıcılar";
    case 10: return "Özel Silahlar";
    case 11: return "Yakın Dövüş";
    case 12: return "Spor";
    case 13: return "Ekipman";
    default: return "Diğer";
    }
}

static constexpr Gta6WeaponEntry kGta6Weapons[] = {
    { 0x63701876u, "Duke 1922", 0 },
    { 0x29EB8AE0u, "Fairview Kalinga .50", 0 },
    { 0xB46F4EFEu, "Girardi ES18", 0 },
    { 0x362C337Eu, "Girardi ES9", 0 },
    { 0x5875B5DCu, "Klose K17", 0 },
    { 0x58A6DAA2u, "Klose K17 MCD", 0 },
    { 0x9FCAD864u, "Schlamm DRX", 0 },
    { 0xA0F6D6A7u, "Scorpio Nipper .38", 0 },
    { 0x63900E61u, "Duke Mustang .357", 1 },
    { 0xB0942FB7u, "Hawk & Little .38", 1 },
    { 0x796A1F2Au, "Hawk & Little Morgan", 1 },
    { 0xA96D4140u, "Scorpio Akulus", 1 },
    { 0x40C2BFB8u, "Wortham WCR1", 1 },
    { 0x78F78BADu, "AdB PD-90", 2 },
    { 0x5EA6E528u, "BZI Vatra", 2 },
    { 0x3B209582u, "Deever Tech DSG", 2 },
    { 0x42A2194Au, "Schlamm DW-9", 2 },
    { 0x9B877501u, "Vom Feuer VF5", 2 },
    { 0xEDDA1BF8u, "Vom Feuer VF5C", 2 },
    { 0x241C85A2u, "Wortham W-10", 2 },
    { 0x817F229Bu, "Zhang Wu Type 9", 2 },
    { 0x73C0E6BDu, "Fortune & Son Gorse 425", 3 },
    { 0xF238661Cu, "Fortune & Son Moreland 850", 3 },
    { 0x2E40179Cu, "Girardi AZ1200", 3 },
    { 0xA4C51AAEu, "Girardi Super400", 3 },
    { 0x218CBD7Du, "Girardi Verro", 3 },
    { 0x8A47693Cu, "Goodwin Comshot 12", 3 },
    { 0x62315124u, "Kozlov KVGA-12", 3 },
    { 0x6EE185ACu, "Mason & Keen Longshot", 3 },
    { 0xDD26FA33u, "Mason & Keen Shortstraw", 3 },
    { 0x3A7F4DE1u, "Shrewsbury Drifter", 3 },
    { 0xF6A49C8Cu, "Shrewsbury Hobo", 3 },
    { 0xD20C3144u, "AdB FRA", 4 },
    { 0x298D4E30u, "Duke 556", 4 },
    { 0x1CDD313Eu, "Hillinger Heathen", 4 },
    { 0x01B42DD9u, "Kozlov Hind", 4 },
    { 0x5DD5E66Du, "Kozlov KZ-59", 4 },
    { 0xB371B958u, "Vom Feuer VF-G1", 4 },
    { 0xE685E32Fu, "Hawk & Little Mediator", 5 },
    { 0xACBF3E81u, "Hillinger M306", 5 },
    { 0xCF339C0Du, "Hillinger M306 TMR", 5 },
    { 0x77080F3Eu, "Wortham W-14", 5 },
    { 0x5694B416u, "Wortham W-22", 5 },
    { 0xF6F083A9u, "Fairview FF-50", 6 },
    { 0x2F824957u, "Fairview FF-SR", 6 },
    { 0x13A8DC79u, "Fortune & Son Laird 350", 6 },
    { 0x3DB03763u, "Shrewsbury SM-69", 6 },
    { 0xC4E9D4EDu, "Shrewsbury SMS-01", 6 },
    { 0xD1882243u, "AdB M350", 7 },
    { 0xF2FB85F4u, "Goodwin LMG 6", 7 },
    { 0x9C7767FEu, "Arras Bullhead", 8 },
    { 0x7115D13Au, "Deever Tech GLR40", 8 },
    { 0x1FEF3CBDu, "Hauners H-AT", 8 },
    { 0x9A605B86u, "Hillinger Boomer", 8 },
    { 0x82ACE2D4u, "Flash Grenade (Ses Bombası)", 9 },
    { 0xC24E18BFu, "Frag Grenade (El Bombası)", 9 },
    { 0x517AB3F0u, "Molotov Kokteyli", 9 },
    { 0x25EAE03Cu, "Sticky Bomb (Yapışkan Bomba)", 9 },
    { 0xCECD88ABu, "Arras Flasher", 10 },
    { 0xF591E1D5u, "Coil Shocker (Elektroşok)", 10 },
    { 0xA856495Au, "Aluminum Bat (Alüminyum Sopa)", 11 },
    { 0x29E48687u, "Baseball Bat (Beyzbol Sopası)", 11 },
    { 0x304358EDu, "Baton (Cop)", 11 },
    { 0xE9578D10u, "Brass Knuckles (Muşta)", 11 },
    { 0x8D6185FCu, "Bushcraft Knife", 11 },
    { 0x98E79C22u, "Chef's Knife (Şef Bıçağı)", 11 },
    { 0xF59F9D17u, "Claw Hammer (Çekiç)", 11 },
    { 0xD5B28DE0u, "Cleaver (Satır)", 11 },
    { 0x92B24A47u, "Club Hammer", 11 },
    { 0x4969611Cu, "Combat Knife (Komando Bıçağı)", 11 },
    { 0xD39BACD9u, "Crowbar (Levye)", 11 },
    { 0xEC26DA4Au, "Diving Knife (Dalgıç Bıçağı)", 11 },
    { 0xBB98E9A9u, "EDC Knife", 11 },
    { 0x1F1A340Cu, "Fillet Knife", 11 },
    { 0x6B992EEEu, "Hunting Knife (Av Bıçağı)", 11 },
    { 0xED6E6008u, "Machete (Pala)", 11 },
    { 0x72E7B75Cu, "Mallet (Tokmak)", 11 },
    { 0x2EDAFB4Bu, "Pipe (Boru)", 11 },
    { 0xDC972F17u, "Pipe Wrench (Boru Anahtarı)", 11 },
    { 0x25DCBACCu, "Pool Cue (Bilardo Istakası)", 11 },
    { 0xFB1F3128u, "Shovel (Kürek)", 11 },
    { 0x027DF103u, "Sledgehammer (Balyoz)", 11 },
    { 0x44B3E022u, "Spade", 11 },
    { 0xA17B7528u, "Survival Knife", 11 },
    { 0x3DEF9F33u, "Switchblade (Sustalı)", 11 },
    { 0xC64CC482u, "Torque Wrench", 11 },
    { 0x8A545EC9u, "Vegetable Knife", 11 },
    { 0x6531E559u, "Wrench (İngiliz Anahtarı)", 11 },
    { 0x665A20B5u, "Basketball (Basketbol Topu)", 12 },
    { 0x0208AC5Fu, "Golf Driver", 12 },
    { 0xB77A8708u, "Easter Egg", 12 },
    { 0x300AEA9Fu, "Football (Amerikan Futbolu)", 12 },
    { 0x2B14D923u, "Golf Iron", 12 },
    { 0x9BFBEA47u, "Mini Football", 12 },
    { 0x74FBF8D2u, "Mini Putter", 12 },
    { 0x1D1EABBBu, "Golf Putter", 12 },
    { 0x7B806ACEu, "Tennis Racket (Tenis Raketi)", 12 },
    { 0xC35C9BF1u, "Volleyball (Voleybol Topu)", 12 },
    { 0x6D3C24F6u, "Golf Wedge", 12 },
    { 0x48281305u, "Wheee Disc (Frizbi)", 12 },
    { 0x9B1C613Cu, "Binoculars (Dürbün)", 13 },
    { 0xA6023444u, "Camera (Kamera)", 13 },
    { 0xCCCA787Du, "Fishing Rod (Olta)", 13 },
    { 0xEBA4BBDEu, "Flashlight (El Feneri)", 13 },
    { 0xA2FB1CAEu, "Gas Can (Benzin Bidonu)", 13 },
    { 0xD17E2826u, "Metal Detector (Metal Dedektörü)", 13 },
};
static constexpr int kGta6WeaponCount = static_cast<int>(sizeof(kGta6Weapons) / sizeof(kGta6Weapons[0]));
