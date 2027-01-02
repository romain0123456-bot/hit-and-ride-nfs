// Missions with a view: each starts at a fine spot of the town, at its best hour, which holds while one rides. During the first
// seconds of the countdown the camera shows the place, then it comes back behind the bike.
#pragma once
#include <cstring>

namespace vue {
struct Vue { const char* mission; float hour; float x,z,h; float tx,tz,th; float fov; const char* place; };    // camera and what it looks at: x east, z north, heights above the ground under the camera
static const Vue ALL[]={
    {"m03", 8.5f, 1215,-668,8.0f,  900,-560,0,  62, "QUAI RAUBA-CAPEU  ·  LA BAIE DES ANGES"},
    {"m04",23.0f, -504,-526,4.5f, -660,-470,11, 60, "PROMENADE DES ANGLAIS  ·  LE NEGRESCO"},
    {"m05",17.6f,  345,-446,5.5f,  800,-476,16, 62, "QUAI DES ÉTATS-UNIS  ·  CÔTÉ OPÉRA"},
    {"m06",19.9f, 1410,-524,10.f, 1540,-330,1,  64, "PORT LYMPIA  ·  L'HEURE BLEUE"},
};
inline const Vue* of(const char* mission){ for(const auto&v:ALL) if(!strcmp(v.mission,mission)) return &v; return nullptr; }
constexpr float WAIT=7.4f, LOOK=-3.2f;          // the countdown of such a mission, and the moment on it when the camera returns to the rider
}
