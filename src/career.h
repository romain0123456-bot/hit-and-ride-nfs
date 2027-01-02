// Underground Moto career: NFSU2-style modes, gangs (crews), garage tuning, neon underglow, missions, time of day, city districts, and FM radio.
#pragma once
#include "shared.h"
#include "track.h"
#include <string>
#include <vector>
#include <algorithm>
#include <cmath>

// ---------------------------------------------------------------- game modes (no Road Rash combat)
enum RaceMode { MODE_ROAM=0, MODE_CIRCUIT=1, MODE_SPRINT=2, MODE_DRAG=3, MODE_OUTRUN=4, MODE_DRIFT=5, MODE_CHRONO=6, MODE_STUNT=7, MODE_COUNT=8 };
const char* modeName(int mode);
const char* modeDesc(int mode);

// Replayable Checkpoint Time-Trial (Chrono) targets & medal rewards
struct ChronoTargets { float dist, gold, silver, bronze; };
ChronoTargets chronoTargetsFor(const std::string& trackId, float distOverride=0.f);
int chronoMedalFor(float finishTime, const ChronoTargets& ct); // 3=Or, 2=Argent, 1=Bronze, 0=Hors temps
const char* chronoMedalName(int medal);
int chronoTierCash(int medal); // incremental first-clear cash for tier 1..3
int chronoTierRep(int medal);  // incremental first-clear REP for tier 1..3

// ---------------------------------------------------------------- time of day & live accelerated 24h cycle (morning, day, evening, night)
enum TimeOfDay { TOD_NIGHT=0, TOD_SUNSET=1, TOD_DAY=2, TOD_MORNING=3, TOD_COUNT=4 };
const char* todName(int tod);
float todToHour(int tod);
const char* dayPhaseName(float hour);
float trafficDensity(float hour);             // 0.55 (deep night) .. 1.0 (daytime), never exceeds car pool budget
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
void openDay(DayLight& dl, int biome);        // everywhere else: one sky by day, the photo's or ours, never both with their clouds on top of each other
void niceDay(DayLight& dl);                   // the real Nice round midday: pale blue sky, soft blue shadows, cream walls

// ---------------------------------------------------------------- Nice Côte d'Azur named districts (0..1 around the city loop)
const char* cityDistrictName(float frac);

// ---------------------------------------------------------------- garage tuning & visual customisation per bike
enum TunePart { UP_ENGINE=0, UP_TURBO=1, UP_BRAKES=2, UP_TIRES=3, UP_WEIGHT=4, UP_NOS=5, UP_EXHAUST=6, UP_COUNT=7 };          // the numbers are in the saved games: add at the end
struct Tuning {
    int level[UP_COUNT]={};                   // 0 = Stock, 1 = Street, 2 = Pro, 3 = Extreme
    int neon=0;                               // 0 = Off, 1..N = neon underglow colour
    int flame=0;                              // 0 = the colours of the exhaust fitted to this bike (exhaust.h), 1..4 = a colour of one's own
    int finish=0;                             // 0=Brillant, 1=Mat, 2=Métallisé, 3=Nacré, 4=Chrome
    int vinyl=0;                              // 0=Aucun, 1=Bandes Racing, 2=Flammes, 3=Tribal 2000s, 4=Damier, 5=Carbone
    int vinylCol=0;                           // 0..7 accent colour for vinyls & pearlescent shift
    int rimCol=0;                             // 0=Origine, 1..7 anodized rim colour
    int swingarm=0;                           // 0=Origine, 1=Drag +16cm, 2=Pro Drag +28cm
    int neonMode=0;                           // 0=Fixe, 1=Sync BPM Radio, 2=Sync RPM Moteur
    int rimNeon=0;                            // 0=Off, 1=Néons Jantes ON
    float gearRatio=0.f;                      // -1.0 (Accél / Drag) .. +1.0 (V.Max / Autoroute)
    float suspStiff=0.f;                      // -1.0 (Souple / Stunt) .. +1.0 (Ferme / Piste)
    int boostMap=1;                           // 0=Éco / Couple, 1=Street, 2=Race / High Boost
    int exhaustMode=1;                        // how it bangs, once another exhaust is fitted: 0=quiet, 1=Pops & Bangs, 2=Anti-Lag (with a turbo)
    int totalLevel() const { int s=0; for(int l:level) s+=l; return s; }
    int maxTanks() const { return 1 + std::clamp(level[UP_NOS], 0, 3); }          // 1..4 bottles
};
constexpr int STARTER_BIKE = 4;               // NINETEEN 500 (500cc single-cylinder — smallest bike, free Story starter)
const char* partName(int part);
const char* partDesc(int part);
const char* stageName(int lvl);
int partCost(int part, int nextLevel);        // nextLevel in 1..3
int bikePrice(int bikeIdx);                   // 0 = starter bike (free)

constexpr int FINISH_COUNT = 5;
constexpr int VINYL_COUNT  = 6;
constexpr int NEON_MODE_COUNT = 3;
constexpr int SWINGARM_COUNT  = 3;
constexpr int BOOST_MAP_COUNT = 3;
constexpr int EXHAUST_MODE_COUNT = 3;
const char* finishName(int f);
const char* vinylName(int v);
const char* neonModeName(int m);
const char* swingarmName(int s);
const char* boostMapName(int m);
const char* exhaustModeName(int m);
const char* dynoRowHint(int row, const Tuning& t); // clear French tradeoff explanation for Garage Perf & Dyno rows 0..8

struct AccentSpec { const char* name; float3 col; uint32_t hex; };
const std::vector<AccentSpec>& accentList();

struct NeonSpec { const char* name; float3 col; uint32_t hex; };
const std::vector<NeonSpec>& neonList();

struct FlameSpec { const char* name; float3 core, outer; uint32_t hex; };
const std::vector<FlameSpec>& flameList();

// Visual Star Rating (0.0..5.0★) & Magazine Cover showcases
float starRatingOf(const Tuning& t, int paintIdx);
int   starTierOf(float stars);
struct MagCover { int stars; const char* magazine; const char* headline; int cashBonus; int repBonus; };
const std::vector<MagCover>& magCovers();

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

// ---------------------------------------------------------------- Azuria Bay Story Mode 7-chapter guided progression
int storyStageOf(int missionsDone, int crewId, bool fueledOnce=true, bool visitedMeet=true, bool dragWon=true);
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
    const char* route="";                     // the loop through the town it is driven on (niceRoutes)
    float back=0;                             // a mission in two legs: after a halt at the far end, the metres of the race home (0 = one leg)
};
const std::vector<MissionSpec>& missionList();
int missionIndex(const char* id);          // its rank in the list, -1 if there is none
int missionRematchCash(const MissionSpec& m); // reduced rematch purse when replaying an already-cleared mission
int missionRematchRep(const MissionSpec& m);

// ---------------------------------------------------------------- in-game FM radio stations
struct RadioStation {
    const char* freq;
    const char* name;
    const char* genre;
    const char* songId;                       // empty = RADIO OFF
};
const std::vector<RadioStation>& radioList();
inline int RADIO_OFF_IDX(){ return int(radioList().size())-1; }

// ---------------------------------------------------------------- Azuria Bay & Bayview Village Points of Interest (Shops, Pubs, Missions, Gas Stations, Port Bike Meet)
enum PoiKind { POI_SHOP_PAINT=0, POI_SHOP_TUNE=1, POI_SHOP_NEON=2, POI_PUB=3, POI_MISSION=4, POI_GAS=5, POI_MEET=6, POI_PLACE=7 };
struct CityPoi {
    const char* id;
    const char* name;
    const char* district;
    const char* desc;
    int kind;                                 // PoiKind
    int param;                                // shop tab (0..2), crewId (0..3), or mission landmark preset
    float frac;                               // legacy loop fraction (fallback)
    int side;                                 // -1 = left curb, +1 = right curb
    float wx, wz;                             // true 2D Open-World Azuria Bay / Bayview Village coordinates (metres)
    uint32_t hex;
    float3 colour;
    bool hidden = false;                      // Career discovery: hidden shops show as '?' until player rides near them!
};
const std::vector<CityPoi>& cityPoiList();                                 // of the town being ridden in
const std::vector<CityPoi>& cityPoisOf(const std::string& track);
const char* cycleModeName(int mode);          // 0=FIXE, 1=ACCÉLÉRÉ (24H), 2=NUIT NÉON PLUVIEUSE

inline int coverRequirement(int index){ constexpr int count[]={2,5,10,16}; return count[std::clamp(index,0,3)]; }
