// Underground Moto career: NFSU2-style modes, gangs (crews), garage tuning, neon underglow, missions, time of day, city districts, and FM radio.
#pragma once
#include "shared.h"
#include "track.h"
#include <string>
#include <vector>
#include <algorithm>
#include <cmath>

// ---------------------------------------------------------------- game modes (no Road Rash combat)
enum RaceMode { MODE_ROAM=0, MODE_CIRCUIT=1, MODE_SPRINT=2, MODE_DRAG=3, MODE_OUTRUN=4, MODE_COUNT=5 };
const char* modeName(int mode);
const char* modeDesc(int mode);

// ---------------------------------------------------------------- time of day & live accelerated 24h cycle (morning, day, evening, night)
enum TimeOfDay { TOD_NIGHT=0, TOD_SUNSET=1, TOD_DAY=2, TOD_MORNING=3, TOD_COUNT=4 };
const char* todName(int tod);
float todToHour(int tod);
const char* dayPhaseName(float hour);
TrackDef trackAtTime(const TrackDef& base, int tod);

struct DayLight {
    float3 sunDir;                            // normalized world direction toward sun / moon
    float3 sunCol;                            // direct sun / moon radiance
    float3 skyZenith;                         // procedural zenith sky colour
    float3 skyHorizon;                        // procedural horizon sky colour
    float  skyMix;                            // 0 = pure HDR skybox, 1 = procedural dynamic sky
    float  starAmt;                           // 0..1 night starfield visibility
    float  night;                             // 0 = bright day, 1 = deep night (drives lamps, emissives, headlights)
    float  wet;                               // 0..1 road dampness / reflection
    float  haze;                              // fog/haze multiplier
    float  exposure;                          // camera exposure
    float  key;                               // auto-exposure key
    float  fill;                              // ambient sky/bounce fill scale
    float  skyCol;                            // sky contribution to ambient
    float  fillCol;                           // diffuse saturation/fill
    float4 grade;                             // colour grade RGB + contrast/lift W
};
DayLight evalDayCycle(float hour, int biome);

// ---------------------------------------------------------------- Nice Côte d'Azur named districts (0..1 around the city loop)
const char* cityDistrictName(float frac);

// ---------------------------------------------------------------- garage tuning & visual customisation per bike
enum TunePart { UP_ENGINE=0, UP_TURBO=1, UP_BRAKES=2, UP_TIRES=3, UP_WEIGHT=4, UP_COUNT=5 };
struct Tuning {
    int level[UP_COUNT]={0,0,0,0,0};          // 0 = Stock, 1 = Street, 2 = Pro, 3 = Extreme
    int neon=0;                               // 0 = Off, 1..N = neon underglow colour
    int flame=0;                              // 0..3 = NOS exhaust flame colour
    int totalLevel() const { int s=0; for(int l:level) s+=l; return s; }
    int maxTanks() const { return 1 + std::clamp(level[UP_TURBO], 0, 3); }          // 1..4 bottles
};
constexpr int STARTER_BIKE = 4;               // NINETEEN 500 (500cc single-cylinder — smallest bike, free Story starter)
const char* partName(int part);
const char* partDesc(int part);
const char* stageName(int lvl);
int partCost(int part, int nextLevel);        // nextLevel in 1..3
int bikePrice(int bikeIdx);                   // 0 = starter bike (free)

struct NeonSpec { const char* name; float3 col; uint32_t hex; };
const std::vector<NeonSpec>& neonList();

struct FlameSpec { const char* name; float3 core, outer; uint32_t hex; };
const std::vector<FlameSpec>& flameList();

// ---------------------------------------------------------------- biker gangs / crews
enum CrewId { CREW_APEX=0, CREW_REDLINE=1, CREW_JACKALS=2, CREW_PHANTOMS=3, CREW_COUNT=4 };
struct CrewSpec {
    const char* id;
    const char* name;
    const char* district;
    const char* leader;
    const char* perk;
    const char* motto;
    uint32_t hex;
    float3 colour;
    int signatureBike;
};
const std::vector<CrewSpec>& crewList();
const char* crewRankName(float crewRep);
int crewRankLevel(float crewRep);

// ---------------------------------------------------------------- Story Mode progression chapters
int storyStageOf(int missionsDone, int crewId);
const char* storyChapterTitle(int stage);
const char* storyObjectiveText(int stage);

// ---------------------------------------------------------------- underground career missions (night, sunset & day)
struct MissionSpec {
    const char* id;
    const char* title;
    const char* trackId;
    int mode;                                 // RaceMode
    int tod;                                  // TimeOfDay
    int crew;                                 // CrewId sponsor / rival
    int cash;                                 // $ reward
    int rep;                                  // REP reward
    float distOrLaps;                         // laps for CIRCUIT, target metres for SPRINT/DRAG, lead gap for OUTRUN
    float startS;                             // starting position along road (metres)
    int rivals;                               // number of opponents (1..7)
    const char* brief;
};
const std::vector<MissionSpec>& missionList();

// ---------------------------------------------------------------- in-game FM radio stations
struct RadioStation {
    const char* freq;
    const char* name;
    const char* genre;
    const char* songId;                       // empty = RADIO OFF
};
const std::vector<RadioStation>& radioList();
inline int RADIO_OFF_IDX(){ return int(radioList().size())-1; }

// ---------------------------------------------------------------- Neon Bay City Points of Interest (Shops, Biker Pubs, Mission Beacon)
enum PoiKind { POI_SHOP_PAINT=0, POI_SHOP_TUNE=1, POI_SHOP_NEON=2, POI_PUB=3, POI_MISSION=4 };
struct CityPoi {
    const char* id;
    const char* name;
    const char* district;
    const char* desc;
    int kind;                                 // PoiKind
    int param;                                // shop tab (0..2) or crewId (0..3)
    float frac;                               // legacy loop fraction (fallback)
    int side;                                 // -1 = left curb, +1 = right curb
    float wx, wz;                             // true 2D Open-World Neon Bay City street coordinates (metres)
    uint32_t hex;
    float3 colour;
};
const std::vector<CityPoi>& cityPoiList();
