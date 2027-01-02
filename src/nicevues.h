// Missions with a view: each starts at a fine spot of the town, at its best hour, which holds while one rides. During the first
// seconds of the countdown the camera shows the place, then it comes back behind the bike.
#pragma once
#include <cstring>

namespace vue {
struct Vue { const char* mission; float hour; float x,z,h; float tx,tz,th; float fov; const char* place; float rain; float until; };    // until: the hour at the finish, when the light changes on the way (0 = it holds); rain: 0 = the weather of the game, -1 = no shower during this mission; camera and what it looks at: x east, z north, heights above the ground under the camera
static const Vue ALL[]={
    {"m03", 8.5f, 1215,-668,8.0f,  900,-560,0,  62, "QUAI RAUBA-CAPEU  ·  LA BAIE DES ANGES"},
    {"m04",23.0f, -504,-526,4.5f, -660,-470,11, 60, "PROMENADE DES ANGLAIS  ·  LE NEGRESCO"},
    {"m05",17.6f,  345,-446,5.5f,  800,-476,16, 62, "QUAI DES ÉTATS-UNIS  ·  CÔTÉ OPÉRA"},
    {"m06",19.9f, 1410,-524,10.f, 1540,-330,1,  64, "PORT LYMPIA  ·  L'HEURE BLEUE"},
    {"m07", 7.5f,   45,-455,15.f,  150,-385,3,  64, "JARDIN ALBERT-IER  ·  L'AUBE"},
    {"m08",22.5f,  292,-100,13.f,  356,-240,3,  62, "PLACE MASSÉNA  ·  LE SHOW"},
    {"m09",18.2f,  385,-226,9.0f,  500,-180,1,  62, "PROMENADE DU PAILLON  ·  LE MIROIR D'EAU"},
    {"m10",21.5f, 1165,173,7.0f,  1122,205,5,  64, "PLACE GARIBALDI"},
    {"m11",23.5f,  975,165,34.f,  1035,350,10, 66, "PROMENADE DES ARTS  ·  LE MUSÉE SOUS LA PLUIE", .88f},
    {"m12", 9.0f,  648,-358,10.f,  760,-382,1,  62, "COURS SALEYA  ·  LE MARCHÉ"},
    {"m13",23.0f,  214,60,6.0f,   140,222,3,  62, "AVENUE JEAN MÉDECIN  ·  LES ARCHES DE LUMIÈRE"},
    {"m14",16.5f, -992,470,3.5f, -976,539,9,  62, "CATHÉDRALE RUSSE  ·  L'ALLÉE DES CYPRÈS"},
    {"m15",23.0f,-1120,168,17.f, -930,290,16, 66, "VOIE MATHIS  ·  AU-DESSUS DES TOITS", .9f},
    {"m16",19.2f, -345,550,11.f, -280,600,2,  62, "GARE THIERS  ·  LE PARVIS"},
    {"m17",15.5f, 1632,-118,11.f,  1560,-420,0,  66, "PORT LYMPIA  ·  DÉPART POUR LE CAP-FERRAT", -1},
    {"m17b",17.9f,5072,-326,4.5f, 5026,-270,7,  64, "VILLA EPHRUSSI  ·  LE RETOUR À AZURA BAY", -1},          // the second leg
    {"m18", 6.4f, 2776,200,5.0f, 2970,160,-12, 66, "MONT ALBAN  ·  L'AUBE SUR LA RADE", -1},
    {"m19",23.0f,  1068,2262,5.0f, 1089,2164,1.6f, 62, "CIMIEZ  ·  LES LUMIÈRES DE LA VILLE"},
    {"m20",20.1f, 2652,3108,4.0f, 2610,3017,-6.3f, 62, "L'OBSERVATOIRE  ·  LA VILLE S'ALLUME", -1, 21.1f},
};
inline const Vue* of(const char* mission){ for(const auto&v:ALL) if(!strcmp(v.mission,mission)) return &v; return nullptr; }
constexpr float WAIT=7.4f, LOOK=-3.2f;          // the countdown of such a mission, and the moment on it when the camera returns to the rider
}
