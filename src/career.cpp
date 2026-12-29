// Underground Moto career data: modes, day/night lighting profiles, crews, garage upgrades, missions, city districts, and FM radio stations.
#include "career.h"
#include "math.h"

const char* modeName(int mode){
    static const char* const N[MODE_COUNT]={"FREE ROAM","CIRCUIT","SPRINT","DRAG","OUTRUN"};
    return N[std::clamp(mode,0,MODE_COUNT-1)];
}
const char* modeDesc(int mode){
    static const char* const D[MODE_COUNT]={
        "Explore the full city, tune your bike, and challenge roaming crew riders to Outrun duels.",
        "Multi-lap street race against rival biker crews through traffic and corners.",
        "Point-to-point street sprint across city districts. First across the line wins.",
        "1 km boulevard quarter-mile. Manual shifting: hit the green zone for Perfect Shifts.",
        "1v1 underground duel in traffic. Pull 200 m ahead of your rival to take the win."
    };
    return D[std::clamp(mode,0,MODE_COUNT-1)];
}

const char* todName(int tod){
    static const char* const N[TOD_COUNT]={"NIGHT","SUNSET","DAY"};
    return N[std::clamp(tod,0,TOD_COUNT-1)];
}

TrackDef trackAtTime(const TrackDef& base, int tod){
    TrackDef d = base;
    tod = std::clamp(tod, 0, TOD_COUNT-1);
    const bool city = d.biome == CITY;
    if(tod == TOD_NIGHT){
        d.sky = "qwantani_moon_noon_puresky";
        d.sunAz = .60f; d.minEl = 30.f;
        d.sun = {.30f,.36f,.50f};
        d.exposure = city ? 1.55f : 1.45f;
        d.haze = city ? 2.55f : 1.85f;
        d.wet = city ? 1.0f : .48f;
        d.night = 1.0f;
        d.grade = {1.f,1.f,1.f,.22f};
        d.mist = .30f; d.fill = 1.0f; d.skyCol = 1.0f; d.fillCol = .85f; d.env = .22f;
        d.key = .078f;
    } else if(tod == TOD_SUNSET){
        d.sky = "kloppenheim_06_puresky";
        d.sunAz = 3.93f; d.minEl = 10.5f;
        d.sun = {10.2f,5.8f,2.6f};
        d.exposure = city ? 1.06f : 1.12f;
        d.haze = city ? 1.35f : 1.15f;
        d.wet = city ? .42f : .35f;
        d.night = city ? .54f : .15f;          // in the city, sunset lights up the neon & windows alongside golden sunlight
        d.grade = {1.20f,.80f,.46f,.48f};
        d.mist = .55f; d.fill = 1.30f; d.skyCol = .76f; d.fillCol = .82f; d.env = 1.0f;
        d.key = city ? .19f : .21f;
    } else {
        // TOD_DAY: crisp bright daylight across the full city and surrounding roads
        d.sky = (d.biome == ALPINE || city) ? "table_mountain_1_puresky" : "kloofendal_48d_partly_cloudy_puresky";
        d.sunAz = city ? 2.45f : (d.biome == ALPINE ? 3.95f : 2.30f);
        d.minEl = city ? 36.f : (d.biome == ALPINE ? 24.f : 38.f);
        d.sun = city ? float3{9.7f,8.9f,7.5f} : float3{9.8f,8.8f,7.2f};
        d.exposure = city ? .96f : .94f;
        d.haze = city ? .90f : .95f;
        d.wet = .06f;
        d.night = 0.0f;
        d.grade = city ? float4{1.f,1.f,1.f,1.85f} : (d.biome == ALPINE ? float4{1.f,1.f,1.f,2.30f} : float4{1.f,1.f,1.f,1.18f});
        d.mist = city ? .16f : (d.biome == ALPINE ? .70f : .12f);
        d.fill = 1.18f; d.skyCol = .78f; d.fillCol = .85f;
        d.env = (d.biome == ALPINE || city) ? 2.15f : 1.35f;
        d.key = city ? .28f : (d.biome == ALPINE ? .23f : .35f);
    }
    return d;
}

const char* cityDistrictName(float frac){
    frac -= floorf(frac);
    if(frac < .16f) return "HARBOUR BOULEVARD";
    if(frac < .34f) return "OLD TOWN";
    if(frac < .54f) return "DOWNTOWN CORE";
    if(frac < .72f) return "NEON MARKET";
    if(frac < .86f) return "PORT DOCKS";
    return "EL-WAY EXPRESS";
}

const char* partName(int part){
    static const char* const N[UP_COUNT]={"ENGINE / ECU","TURBO / NOS","BRAKES","TIRES & SUSP.","WEIGHT RED."};
    return N[std::clamp(part,0,UP_COUNT-1)];
}
const char* partDesc(int part){
    static const char* const D[UP_COUNT]={
        "Higher horsepower, sharper throttle and higher top speed",
        "Extra NOS bottles (up to 4), stronger boost and faster style recharge",
        "Carbon-ceramic rotors for harder braking and tighter corner entry",
        "Slick compound & tuned forks for higher lean grip and agility",
        "Carbon bodywork for faster 0-100 launch and drag acceleration"
    };
    return D[std::clamp(part,0,UP_COUNT-1)];
}
const char* stageName(int lvl){
    static const char* const S[4]={"STOCK","STREET","PRO","EXTREME"};
    return S[std::clamp(lvl,0,3)];
}
int partCost(int part, int nextLevel){
    static const int BASE[UP_COUNT]={900,850,650,750,700};
    static const float MUL[4]={0.f,1.0f,2.25f,4.6f};
    if(nextLevel<1||nextLevel>3) return 0;
    return int(roundf(BASE[std::clamp(part,0,UP_COUNT-1)] * MUL[nextLevel] / 50.f)) * 50;
}
int bikePrice(int bikeIdx){
    static const int P[5]={6500,12000,8500,4500,0};          // nineteen 500 = smallest free Story starter; scrambler 4.5k, naked 6.5k, cruiser 8.5k, superbike 12k
    return (bikeIdx>=0&&bikeIdx<5) ? P[bikeIdx] : 0;
}

const std::vector<NeonSpec>& neonList(){
    static const std::vector<NeonSpec> L={
        {"OFF",          v3(0.f,0.f,0.f),       0x404448},
        {"CYBER CYAN",   v3(.04f,.85f,1.f),     0x00E5FF},
        {"HOT MAGENTA",  v3(1.f,.08f,.58f),     0xFF1E96},
        {"TOXIC LIME",   v3(.18f,1.f,.10f),     0x35FF24},
        {"SUNSET AMBER", v3(1.f,.44f,.03f),     0xFF7B00},
        {"REDLINE RED",  v3(1.f,.06f,.04f),     0xFF1F18},
        {"ULTRAVIOLET",  v3(.48f,.12f,1.f),     0x8F3DFF},
        {"ICE WHITE",    v3(.85f,.94f,1.f),     0xE4F4FF},
        {"SOLAR GOLD",   v3(1.f,.76f,.10f),     0xFFC824},
    };
    return L;
}

const std::vector<FlameSpec>& flameList(){
    static const std::vector<FlameSpec> L={
        {"NITRO BLUE",    v3(.35f,.68f,1.f),   v3(1.f,.38f,.06f), 0x38A8FF},
        {"PLASMA VIOLET", v3(.72f,.30f,1.f),   v3(1.f,.12f,.62f), 0xB84DFF},
        {"ACID GREEN",    v3(.30f,1.f,.35f),   v3(.05f,.85f,.50f),0x30FF68},
        {"SOLAR ORANGE",  v3(1.f,.85f,.30f),   v3(1.f,.24f,.02f), 0xFF6A10},
    };
    return L;
}

const std::vector<CrewSpec>& crewList(){
    static const std::vector<CrewSpec> L={
        {"apex",     "MIDNIGHT APEX",     "Downtown Core",        "KAIRO",   "+15% NOS recharge & Sprint speed",  "Own the midnight skyline.",     0x00E5FF, v3(.02f,.68f,.95f), 1},
        {"redline",  "REDLINE SYNDICATE", "Harbour & Bay Coast",  "SPARROW", "+15% Cash on every race & mission", "Fast bikes, bigger stakes.",    0xFF2820, v3(.82f,.06f,.04f), 0},
        {"jackals",  "IRON JACKALS",      "Port Docks & Canyon",  "DIESEL",  "+12% Launch pull & Drag shifting",  "Raw torque, zero mercy.",       0xFFB000, v3(.88f,.54f,.04f), 2},
        {"phantoms", "NEON PHANTOMS",     "Neon Market & Touge",  "MAUD",    "+20% REP gain & Outrun payouts",    "Blink and we are gone.",        0xFF2E9A, v3(.88f,.08f,.48f), 4},
    };
    return L;
}

int crewRankLevel(float crewRep){
    static const float TH[6]={0,300,800,1600,2800,4500};
    int r=0; for(int i=1;i<6;i++) if(crewRep>=TH[i]) r=i; return r;
}
const char* crewRankName(float crewRep){
    static const char* const R[6]={"ROOKIE","RUNNER","STREET","ENFORCER","CAPTAIN","KINGPIN"};
    return R[crewRankLevel(crewRep)];
}

int storyStageOf(int missionsDone, int crewId){
    if(crewId < 0) return missionsDone >= 1 ? 1 : 0;
    if(missionsDone < 5) return 2;
    if(missionsDone < 12) return 3;
    return 4;
}
const char* storyChapterTitle(int stage){
    static const char* const T[5]={
        "CH.1  ·  PROLOGUE: STREET NEWCOMER",
        "CH.2  ·  THE INVITATION: JOIN A GANG",
        "CH.3  ·  GARAGE OPEN: BUILD YOUR RIDE",
        "CH.4  ·  UNDERGROUND RISING",
        "CH.5  ·  NEON BAY KINGPIN"
    };
    return T[std::clamp(stage,0,4)];
}
const char* storyObjectiveText(int stage){
    static const char* const O[5]={
        "Start on your Nineteen 500 & finish Mission 1 so the 4 gangs notice you.",
        "Mission 1 done! Join a Biker Gang to unlock the Garage & Customisation.",
        "Workshop unlocked! Customise & tune your bike, then complete 5 missions.",
        "Step up to faster bikes & dominate 12+ Night, Sunset and Day missions.",
        "You own Neon Bay City! Clear all 16 missions & reach Kingpin rank."
    };
    return O[std::clamp(stage,0,4)];
}

const std::vector<MissionSpec>& missionList(){
    static const std::vector<MissionSpec> L={
        {"m01","PROLOGUE: HARBOUR RUN", "city",   MODE_SPRINT,  TOD_NIGHT,  CREW_APEX,     1500, 250, 2600.f,  100.f, 3, "Prove yourself on your Nineteen 500 to get noticed by the gangs."},
        {"m02","HARBOUR QUARTER MILE",  "city",   MODE_DRAG,    TOD_NIGHT,  CREW_JACKALS,  1800, 300, 1000.f,  120.f, 1, "1 km Drag on Harbour Blvd. Manual shifts only!"},
        {"m03","DAWN PATROL",           "city",   MODE_CIRCUIT, TOD_DAY,    CREW_REDLINE,  2200, 350,    2.f,    0.f, 6, "Daylight street circuit through Neon Bay City."},
        {"m04","DOWNTOWN OUTRUN",       "city",   MODE_OUTRUN,  TOD_NIGHT,  CREW_PHANTOMS, 2400, 400,  200.f, 2600.f, 1, "1v1 duel in Downtown traffic. Pull 200 m ahead."},
        {"m05","GOLDEN HOUR RUN",       "city",   MODE_SPRINT,  TOD_SUNSET, CREW_REDLINE,  2600, 420, 4200.f, 1600.f, 6, "Sunset sprint from Old Town to Port Docks."},
        {"m06","COASTAL EXPRESS",       "coast",  MODE_SPRINT,  TOD_SUNSET, CREW_REDLINE,  2800, 450, 3800.f,  200.f, 6, "High-speed sunset sprint along Bayview Coast."},
        {"m07","DOCKS DRAG SHOWDOWN",   "city",   MODE_DRAG,    TOD_DAY,    CREW_JACKALS,  3000, 480, 1100.f,  100.f, 1, "Daytime 1.1 km drag duel against Iron Jackals."},
        {"m08","NEON MARKET CIRCUIT",   "city",   MODE_CIRCUIT, TOD_NIGHT,  CREW_PHANTOMS, 3400, 520,    2.f,    0.f, 7, "Two wet neon laps through Market & El-Way."},
        {"m09","RED MESA OUTRUN",       "desert", MODE_OUTRUN,  TOD_DAY,    CREW_JACKALS,  3600, 560,  220.f,  400.f, 1, "Midday canyon outrun against Diesel's crew."},
        {"m10","SUNSET BAY CIRCUIT",    "coast",  MODE_CIRCUIT, TOD_SUNSET, CREW_REDLINE,  4000, 620,    2.f,    0.f, 7, "Full coastal circuit for Redline Syndicate rep."},
        {"m11","MIDNIGHT TOUGE SPRINT", "alpine", MODE_SPRINT,  TOD_NIGHT,  CREW_PHANTOMS, 4400, 680, 3600.f,  300.f, 6, "Night mountain hairpins. Precision wins."},
        {"m12","GLACIER DAYLIGHT",      "alpine", MODE_CIRCUIT, TOD_DAY,    CREW_APEX,     4800, 740,    2.f,    0.f, 7, "Crisp morning mountain pass showdown."},
        {"m13","EL-WAY DRAG KING",      "city",   MODE_DRAG,    TOD_NIGHT,  CREW_JACKALS,  5200, 800, 1200.f,  100.f, 1, "1.2 km midnight drag battle for the strip."},
        {"m14","CANYON NIGHT SPRINT",   "desert", MODE_SPRINT,  TOD_NIGHT,  CREW_APEX,     5600, 860, 4200.f,  600.f, 7, "Headlights only through Red Mesa at night."},
        {"m15","CREW BOSS OUTRUN",      "city",   MODE_OUTRUN,  TOD_SUNSET, CREW_APEX,     6500,1000,  250.f, 3400.f, 1, "Sunset boss duel across Neon Bay. 250 m gap."},
        {"m16","UNDERGROUND KING",      "city",   MODE_CIRCUIT, TOD_NIGHT,  CREW_APEX,    10000,1500,    3.f,    0.f, 7, "The 3-lap Neon Bay midnight championship."}
    };
    return L;
}

const std::vector<RadioStation>& radioList(){
    static const std::vector<RadioStation> L={
        {"98.5 FM",  "SYNTHWAVE NIGHTS",  "Synthwave",         "city"},
        {"101.9 FM", "UNDERGROUND BEATS", "Electro Breakbeat", "underground"},
        {"104.3 FM", "LIQUID DNB",        "Drum & Bass",       "alpine"},
        {"92.1 FM",  "SUNSET DRIVE",      "Indie Drive",       "coast"},
        {"107.7 FM", "CANYON ROCK",       "Desert Rock",       "desert"},
        {"OFF",      "RADIO OFF",         "Engine Only",       ""}
    };
    return L;
}

const std::vector<CityPoi>& cityPoiList(){
    static const std::vector<CityPoi> L={
        // 3 Customisation Shops across Harbour Blvd, Downtown Core & Neon Market (customising bikes is ONLY possible inside these city shops!)
        {"shop_paint", "BODY & PAINT SHOP",     "HARBOUR BOULEVARD", "12 Underground paint finishes & motorcycle dealership", POI_SHOP_PAINT, 0, 0.095f,  1,  480.f, -469.f, 0x00E5FF, v3(.05f,.88f,1.f)},
        {"shop_tune",  "APEX PERFORMANCE SHOP", "DOWNTOWN CORE",     "Engine/ECU, Turbo/NOS, Brakes, Tires & Weight tuning", POI_SHOP_TUNE,  1, 0.440f, -1,  160.f,  251.f, 0x28F068, v3(.15f,1.f,.38f)},
        {"shop_neon",  "NEON & VISUALS SHOP",   "NEON MARKET",       "3D Underglow Neon kits & custom NOS exhaust flames",   POI_SHOP_NEON,  2, 0.640f,  1, -160.f,  491.f, 0xFF28B8, v3(1.f,.14f,.72f)},
        // 4 Biker Gang Pubs across Old Town, Downtown Core, Neon Market & Port Docks (ride here & enter to join a biker gang!)
        {"pub_redline","REDLINE TAVERN (PUB)",  "OLD TOWN",          "Join REDLINE SYNDICATE (+15% Cash & unlocks shops)",    POI_PUB, CREW_REDLINE,  0.220f,  1, -480.f, -229.f, 0xFF2820, v3(1.f,.16f,.12f)},
        {"pub_apex",   "APEX LOUNGE (PUB)",     "DOWNTOWN CORE",     "Join MIDNIGHT APEX (+15% NOS & unlocks shops)",         POI_PUB, CREW_APEX,     0.360f, -1,  -11.f,  120.f, 0x00B8FF, v3(.08f,.74f,1.f)},
        {"pub_phantom","PHANTOM CLUB (PUB)",    "NEON MARKET",       "Join NEON PHANTOMS (+20% REP & unlocks shops)",         POI_PUB, CREW_PHANTOMS, 0.570f, -1, -480.f,  469.f, 0xD828FF, v3(.84f,.18f,1.f)},
        {"pub_jackals","JACKALS BAR (PUB)",     "PORT DOCKS",        "Join IRON JACKALS (+12% Launch/Drag & unlocks shops)",  POI_PUB, CREW_JACKALS,  0.775f,  1, -949.f,  120.f, 0xFFB000, v3(1.f,.68f,.05f)},
        // Story Mission street meetup spot on Harbour Boulevard
        {"mis_spot",   "STORY MISSION MEETUP",  "HARBOUR BOULEVARD", "Launch your current Underground Story Mission",         POI_MISSION, 0,         0.020f, -1,  160.f, -469.f, 0xFFE030, v3(1.f,.88f,.18f)},
        // Bayview Village (Map 2 — linked East via Route 99 Coastal Highway): American Gas Station & Roadside Motel
        {"vil_gas",    "ROUTE 99 GAS & GARAGE", "BAYVIEW VILLAGE",   "American roadside Gas Station & Tuning Bay (Map 2)",    POI_SHOP_TUNE, 1,       0.140f,  1, 2290.f, -470.f, 0xFF9E1A, v3(1.f,.62f,.10f)},
        {"vil_motel",  "BAYVIEW MOTEL & BAR",   "BAYVIEW VILLAGE",   "Classic American Motel & Roadhouse Pub (Map 2)",        POI_PUB, CREW_REDLINE,  0.160f,  1, 2595.f, -470.f, 0x2CE6D8, v3(.16f,.92f,.86f)},
    };
    return L;
}
