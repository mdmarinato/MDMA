/* SPDX-License-Identifier: GPL-3.0-only */
/* Palette IDs follow city_pattern_bank(), never the movable save slots.
 * An override belongs to the current session, shared by all three skins. */
typedef struct {
    const char *name;
    uint16_t accent,row;
} CityPalette;
#define PALETTE(name,r,g,b) {name,RGB(r,g,b),RGB(18+r/28,12+g/28,34+b/28)}
/* Light tints of the splash lettering, red banner, violet ink and white
 * outline. Pure poster ink is reserved for backgrounds and shadows. */
static const CityPalette palettes[]={
    PALETTE("LEMON",   255,244, 74), /* Buzios */
    PALETTE("CORAL",   255,125,125), /* Rio */
    PALETTE("VIOLET",  186,147,255), /* Ibiza */
    PALETTE("HONEY",   255,199, 86), /* Ratanaba */
    PALETTE("IRIS",    166,157,255), /* Atlantis */
    PALETTE("ORCHID",  241,151,255), /* Babilonia */
    PALETTE("APRICOT", 255,167,103), /* Pompeii */
    PALETTE("PEARL",   243,236,255), /* Tartaria */
    PALETTE("MAUVE",   235,172,244), /* Agartha */
    PALETTE("AMBER",   255,181, 73), /* Zion */
    PALETTE("PEACH",   255,182,162), /* Sodoma */
    PALETTE("ROSE",    255,149,210), /* Gomorra */
    PALETTE("SAND",    255,220,159), /* Canudos */
    PALETTE("SUN",     255,237, 89), /* Troia */
    PALETTE("BUTTER",  255,248,162), /* Chornobil */
    PALETTE("LILAC",   212,179,255), /* Kosovo */
    PALETTE("CHERRY",  255,111,147), /* Pangeia */
    PALETTE("PLUM",    220,139,255), /* Leopoldina */
    PALETTE("SILVER",  212,219,245), /* Sao Paulo */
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
