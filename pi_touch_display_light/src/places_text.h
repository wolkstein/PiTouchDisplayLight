/* The texts places_fetch.c makes for the places widget: the kinds of places and what a place offers. Included only
 * by places_fetch.c. */
#ifndef PTDL_PLACES_TEXT_H
#define PTDL_PLACES_TEXT_H

#include "ptdl.h"

/* The kinds come first, numbered as in ptdl_place_t.kind: the demo data of places.c names them by number */
enum {
    KIND_CASTLE, KIND_MONUMENT, KIND_RUINS, KIND_ARCHAEOLOGICAL_SITE, KIND_FORT, KIND_CITY_GATE,
    KIND_MONASTERY, KIND_ATTRACTION, KIND_MUSEUM, KIND_VIEWPOINT, KIND_GALLERY, KIND_ZOO, KIND_THEME_PARK,
    KIND_AQUARIUM, KIND_RESTAURANT, KIND_CAFE, KIND_PUB, KIND_BIERGARTEN, KIND_FAST_FOOD, KIND_ICE_CREAM,
    KIND_CARAVAN_SITE, KIND_CAMP_SITE, KIND_SANITARY_DUMP_STATION, KIND_WATER_POINT, KIND_SUPERMARKET,
    KIND_BAKERY, KIND_CONVENIENCE, KIND_BUTCHER, KIND_FARM, KIND_GAS, KIND_LAUNDRY, KIND_FUEL, KIND_PHARMACY,
    KIND_MARKETPLACE, KIND_THEATRE, KIND_CINEMA, KIND_ARTS_CENTRE, KIND_MUSIC_VENUE, KIND_PLANETARIUM,
    KIND_HOSPITAL, KIND_CLINIC, KIND_DOCTORS, KIND_DOCTOR, KIND_DENTIST, KIND_VETERINARY, KIND_DOITYOURSELF,
    KIND_HARDWARE, KIND_CAR_REPAIR, KIND_CAR_PARTS, KIND_TYRES, KIND_CARAVAN, KIND_OUTDOOR, KIND_CAMPING,
    KIND_BOAT, KIND_SHIP_CHANDLER, KIND_TRADE, KIND_TOOL_HIRE, PL_NKINDS,
};

enum {
    INFO_NOT_PUBLIC = PL_NKINDS, INFO_NO_MOTORHOMES, INFO_DUMP_STATION, INFO_WATER, INFO_POWER, INFO_TOILETS, INFO_SHOWER,
    INFO_FEE, INFO_FREE, INFO_LPG, INFO_EMERGENCY,
};

/* The columns: English, German (the order of PTDL_LANG_* in ptdl.h) */
static const ptdl_text_t places_text[] = {
    [KIND_CASTLE] = {"Castle", "Burg / Schloss"},
    [KIND_MONUMENT] = {"Monument", "Denkmal"},
    [KIND_RUINS] = {"Ruins", "Ruine"},
    [KIND_ARCHAEOLOGICAL_SITE] = {"Archaeological site", "Ausgrabungsstätte"},
    [KIND_FORT] = {"Fort", "Festung"},
    [KIND_CITY_GATE] = {"City gate", "Stadttor"},
    [KIND_MONASTERY] = {"Monastery", "Kloster"},
    [KIND_ATTRACTION] = {"Attraction", "Sehenswürdigkeit"},
    [KIND_MUSEUM] = {"Museum", "Museum"},
    [KIND_VIEWPOINT] = {"Viewpoint", "Aussichtspunkt"},
    [KIND_GALLERY] = {"Gallery", "Galerie"},
    [KIND_ZOO] = {"Zoo", "Zoo"},
    [KIND_THEME_PARK] = {"Theme park", "Freizeitpark"},
    [KIND_AQUARIUM] = {"Aquarium", "Aquarium"},
    [KIND_RESTAURANT] = {"Restaurant", "Restaurant"},
    [KIND_CAFE] = {"Café", "Café"},
    [KIND_PUB] = {"Pub", "Kneipe"},
    [KIND_BIERGARTEN] = {"Beer garden", "Biergarten"},
    [KIND_FAST_FOOD] = {"Fast food", "Imbiss"},
    [KIND_ICE_CREAM] = {"Ice cream", "Eisdiele"},
    [KIND_CARAVAN_SITE] = {"Motorhome site", "Stellplatz"},
    [KIND_CAMP_SITE] = {"Campsite", "Campingplatz"},
    [KIND_SANITARY_DUMP_STATION] = {"Dump station", "Entsorgungsstation"},
    [KIND_WATER_POINT] = {"Water point", "Wasserstelle"},
    [KIND_SUPERMARKET] = {"Supermarket", "Supermarkt"},
    [KIND_BAKERY] = {"Bakery", "Bäckerei"},
    [KIND_CONVENIENCE] = {"Convenience store", "Laden"},
    [KIND_BUTCHER] = {"Butcher", "Metzgerei"},
    [KIND_FARM] = {"Farm shop", "Hofladen"},
    [KIND_GAS] = {"Gas bottles", "Gasflaschen"},
    [KIND_LAUNDRY] = {"Laundry", "Waschsalon"},
    [KIND_FUEL] = {"Fuel station", "Tankstelle"},
    [KIND_PHARMACY] = {"Pharmacy", "Apotheke"},
    [KIND_MARKETPLACE] = {"Market", "Markt"},
    [KIND_THEATRE] = {"Theatre", "Theater"},
    [KIND_CINEMA] = {"Cinema", "Kino"},
    [KIND_ARTS_CENTRE] = {"Arts centre", "Kulturzentrum"},
    [KIND_MUSIC_VENUE] = {"Music venue", "Konzertort"},
    [KIND_PLANETARIUM] = {"Planetarium", "Planetarium"},
    [KIND_HOSPITAL] = {"Hospital", "Krankenhaus"},
    [KIND_CLINIC] = {"Clinic", "Klinik"},
    [KIND_DOCTORS] = {"Doctor", "Arztpraxis"},
    [KIND_DOCTOR] = {"Doctor", "Arztpraxis"},
    [KIND_DENTIST] = {"Dentist", "Zahnarzt"},
    [KIND_VETERINARY] = {"Vet", "Tierarzt"},
    [KIND_DOITYOURSELF] = {"DIY store", "Baumarkt"},
    [KIND_HARDWARE] = {"Hardware store", "Eisenwaren"},
    [KIND_CAR_REPAIR] = {"Garage", "Werkstatt"},
    [KIND_CAR_PARTS] = {"Car parts", "Autoteile"},
    [KIND_TYRES] = {"Tyres", "Reifen"},
    [KIND_CARAVAN] = {"Motorhome dealer", "Wohnmobilhandel"},
    [KIND_OUTDOOR] = {"Outdoor shop", "Outdoor / Camping"},
    [KIND_CAMPING] = {"Camping shop", "Campingbedarf"},
    [KIND_BOAT] = {"Boat shop", "Bootsbedarf"},
    [KIND_SHIP_CHANDLER] = {"Ship chandler", "Bootsbedarf"},
    [KIND_TRADE] = {"Building supplies", "Baustoffe"},
    [KIND_TOOL_HIRE] = {"Tool hire", "Werkzeugverleih"},
    /* what a place offers */
    [INFO_NOT_PUBLIC] = {"not public", "nicht öffentlich"},
    [INFO_NO_MOTORHOMES] = {"no motorhomes", "keine Wohnmobile"},
    [INFO_DUMP_STATION] = {"dump station", "Entsorgung"},
    [INFO_WATER] = {"water", "Wasser"},
    [INFO_POWER] = {"power", "Strom"},
    [INFO_TOILETS] = {"WC", "WC"},
    [INFO_SHOWER] = {"shower", "Dusche"},
    [INFO_FEE] = {"fee", "kostenpflichtig"},
    [INFO_FREE] = {"free", "kostenlos"},
    [INFO_LPG] = {"LPG", "LPG"},
    [INFO_EMERGENCY] = {"emergency department", "Notaufnahme"},
};

#endif
