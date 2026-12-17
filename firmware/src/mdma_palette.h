/* SPDX-License-Identifier: GPL-3.0-only */
/* Palette IDs follow city_pattern_bank(), never the movable save slots.
 * An override belongs to the current session, shared by both skins. */
typedef struct {
    const char *name;
    uint16_t accent,row;
} CityPalette;
#define PALETTE(name,r,g,b) {name,RGB(r,g,b),RGB(20+r/28,20+g/28,20+b/28)}
static const CityPalette palettes[]={
    PALETTE("MINT",     64,252,168), /* Buzios */
    PALETTE("GUAVA",   255,136,166), /* Rio */
    PALETTE("LILAC",   210,171,255), /* Ibiza */
    PALETTE("HONEY",   255,199, 86), /* Ratanaba */
    PALETTE("LAGOON",   74,226,255), /* Atlantis */
    PALETTE("ORCHID",  243,151,255), /* Babilonia */
    PALETTE("APRICOT", 255,167,103), /* Pompeii */
    PALETTE("ICE",     160,210,255), /* Tartaria */
    PALETTE("JADE",     80,233,202), /* Agartha */
    PALETTE("LIME",    185,255,111), /* Zion */
    PALETTE("PEACH",   255,182,162), /* Sodoma */
    PALETTE("ROSE",    255,149,210), /* Gomorra */
    PALETTE("SAND",    255,220,159), /* Canudos */
    PALETTE("SUN",     255,237, 89), /* Troia */
    PALETTE("ACID",    225,255,154), /* Chornobil */
    PALETTE("BLUE",    135,176,255), /* Kosovo */
    PALETTE("SEAFOAM", 153,255,225), /* Pangeia */
    PALETTE("IRIS",    172,164,255), /* Leopoldina */
    PALETTE("SILVER",  212,224,245), /* Sao Paulo */
};
#undef PALETTE
enum { PALETTE_COUNT=sizeof palettes/sizeof palettes[0] };
_Static_assert(PALETTE_COUNT==FACTORY_COUNT+RECIPE_COUNT,"assign a palette to each city");
static uint8_t palette_override[PALETTE_COUNT];
static const CityPalette *display_palette=palettes;
static const CityPalette *city_palette(unsigned city)
{
    const unsigned bank=city_pattern_bank(city);
    const unsigned choice=palette_override[bank];
    return palettes+(choice?choice-1:bank);
}
