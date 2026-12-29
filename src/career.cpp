// Underground Moto career data: modes, day/night lighting profiles, crews, garage upgrades, missions, city districts, and FM radio stations.
#include "career.h"
#include "math.h"

const char* modeName(int mode){
    static const char* const N[MODE_COUNT]={"FREE ROAM","CIRCUIT","SPRINT","DRAG","OUTRUN","STREET X · DRIFT"};
    return N[std::clamp(mode,0,MODE_COUNT-1)];
}
const char* modeDesc(int mode){
    static const char* const D[MODE_COUNT]={
        "Explore Nice Côte d'Azur & Bayview Village, visite les shops & pubs, défie des rivaux.",
        "Course multi-tours contre les gangs rivaux à travers la circulation.",
        "Sprint point-à-point rapide entre quartiers. Le premier à la ligne gagne.",
        "Drag 1 km sur la Promenade : passages manuels dans la zone verte & trafic à esquiver !",
        "Duel 1v1 en ville (appel de phares H) : prends 250 m d'avance pour gagner.",
        "Street X / Drift : enchaîne les glisses contrôlées & frôlements de murs pour scorer !"
    };
    return D[std::clamp(mode,0,MODE_COUNT-1)];
}

const char* todName(int tod){
    static const char* const N[TOD_COUNT]={"NUIT","SOIR","JOUR","MATIN"};
    return N[std::clamp(tod,0,TOD_COUNT-1)];
}

float todToHour(int tod){
    switch(std::clamp(tod,0,TOD_COUNT-1)){
        case TOD_NIGHT:   return 23.2f;
        case TOD_SUNSET:  return 19.1f;
        case TOD_MORNING: return 6.6f;
        default:          return 13.0f;
    }
}

const char* dayPhaseName(float hour){
    hour -= floorf(hour / 24.f) * 24.f;
    if(hour >= 5.5f && hour < 9.5f)  return "MATIN";
    if(hour >= 9.5f && hour < 17.5f) return "JOUR";
    if(hour >= 17.5f && hour < 21.2f) return "SOIR";
    return "NUIT";
}

DayLight evalDayCycle(float hour, int biome){
    hour -= floorf(hour / 24.f) * 24.f;
    const bool city = (biome == CITY);
    struct Key {
        float h;
        float3 sunCol, skyZ, skyH;
        float skyMix, star, night, wet, haze, exp, key, fill, skyCol, fillCol;
        float4 grade;
    };
    static const Key K[] = {
        // 00:00 — Deep Mediterranean cobalt night (moonlight + Place Masséna / promenade lights)
        { 0.0f, {0.34f,0.42f,0.62f}, {0.015f,0.032f,0.088f}, {0.065f,0.095f,0.185f}, 0.96f, 0.95f, 1.00f, 0.52f, 1.85f, 1.48f, 0.088f, 0.42f, 0.65f, 0.85f, {0.92f,0.96f,1.08f,0.28f}},
        // 04:45 — Pre-dawn twilight
        { 4.75f,{0.45f,0.44f,0.60f}, {0.035f,0.055f,0.145f}, {0.22f, 0.16f, 0.24f }, 0.94f, 0.65f, 0.88f, 0.34f, 1.65f, 1.38f, 0.105f, 0.52f, 0.72f, 0.85f, {0.96f,0.94f,1.04f,0.34f}},
        // 06:30 — Matin / Riviera sunrise (apricot-rose sky over Baie des Anges)
        { 6.5f, {8.6f, 5.4f, 3.2f }, {0.16f, 0.36f, 0.68f }, {0.98f, 0.54f, 0.32f }, 0.84f, 0.05f, 0.28f, 0.18f, 1.25f, 1.08f, 0.195f, 0.95f, 0.78f, 0.85f, {1.12f,0.94f,0.80f,0.88f}},
        // 08:30 — Bright crisp Mediterranean morning
        { 8.5f, {9.4f, 8.2f, 6.4f }, {0.14f, 0.44f, 0.86f }, {0.72f, 0.82f, 0.94f }, 0.46f, 0.00f, 0.04f, 0.08f, 0.96f, 0.98f, 0.26f,  1.15f, 0.80f, 0.86f, {1.04f,1.00f,0.95f,1.45f}},
        // 13:00 — Sunny Côte d'Azur midday (vivid azure zenith, warm golden sunlight)
        {13.0f, {10.2f,9.4f, 8.1f }, {0.09f, 0.39f, 0.88f }, {0.58f, 0.78f, 0.96f }, 0.28f, 0.00f, 0.00f, 0.05f, 0.82f, 0.94f, 0.29f,  1.25f, 0.82f, 0.88f, {1.02f,1.00f,0.97f,1.80f}},
        // 16:45 — Late afternoon Riviera golden light
        {16.75f,{9.8f, 7.6f, 4.9f }, {0.14f, 0.40f, 0.80f }, {0.92f, 0.72f, 0.50f }, 0.54f, 0.00f, 0.06f, 0.10f, 1.05f, 1.00f, 0.24f,  1.15f, 0.80f, 0.85f, {1.08f,0.96f,0.84f,1.32f}},
        // 19:05 — Soir / Golden-amber sunset over Baie des Anges (lamps & Place Masséna start glowing)
        {19.08f,{9.6f, 4.8f, 2.2f }, {0.15f, 0.19f, 0.46f }, {1.05f, 0.42f, 0.22f }, 0.88f, 0.08f, 0.46f, 0.28f, 1.38f, 1.12f, 0.18f,  0.90f, 0.76f, 0.84f, {1.18f,0.84f,0.58f,0.62f}},
        // 20:40 — Blue hour / dusk (electric cobalt horizon, glowing ochre Nice & Plensa statues!)
        {20.65f,{1.8f, 1.1f, 1.2f }, {0.045f,0.075f,0.22f }, {0.34f, 0.18f, 0.30f }, 0.94f, 0.55f, 0.82f, 0.44f, 1.68f, 1.36f, 0.115f, 0.56f, 0.70f, 0.84f, {0.98f,0.92f,1.04f,0.36f}},
        // 22:15 — Mediterranean night
        {22.25f,{0.36f,0.44f,0.64f}, {0.016f,0.034f,0.092f}, {0.070f,0.100f,0.192f}, 0.96f, 0.92f, 1.00f, 0.54f, 1.85f, 1.48f, 0.088f, 0.42f, 0.65f, 0.85f, {0.92f,0.96f,1.08f,0.28f}},
        // 24:00 — wraps cleanly to 00:00
        {24.0f, {0.34f,0.42f,0.62f}, {0.015f,0.032f,0.088f}, {0.065f,0.095f,0.185f}, 0.96f, 0.95f, 1.00f, 0.52f, 1.85f, 1.48f, 0.088f, 0.42f, 0.65f, 0.85f, {0.92f,0.96f,1.08f,0.28f}},
    };
    const int NK = int(sizeof(K) / sizeof(K[0]));
    int i = 0;
    while (i + 2 < NK && K[i + 1].h <= hour) i++;
    const Key& a = K[i];
    const Key& b = K[i + 1];
    float t = std::clamp((hour - a.h) / std::max(0.01f, b.h - a.h), 0.f, 1.f);
    t = t * t * (3.f - 2.f * t);

    auto m3 = [&](float3 u, float3 v) { return u + (v - u) * t; };
    auto m4 = [&](float4 u, float4 v) { return u + (v - u) * t; };
    auto mf = [&](float u, float v) { return u + (v - u) * t; };

    DayLight dl{};
    dl.sunCol     = m3(a.sunCol, b.sunCol);
    dl.skyZenith  = m3(a.skyZ, b.skyZ);
    dl.skyHorizon = m3(a.skyH, b.skyH);
    dl.skyMix     = mf(a.skyMix, b.skyMix);
    dl.starAmt    = mf(a.star, b.star);
    dl.night      = mf(a.night, b.night);
    dl.wet        = mf(a.wet, b.wet) * (city ? 1.0f : 0.72f);
    dl.haze       = mf(a.haze, b.haze) * (city ? 1.0f : 0.88f);
    dl.exposure   = mf(a.exp, b.exp);
    dl.key        = mf(a.key, b.key);
    dl.fill       = mf(a.fill, b.fill);
    dl.skyCol     = mf(a.skyCol, b.skyCol);
    dl.fillCol    = mf(a.fillCol, b.fillCol);
    dl.grade      = m4(a.grade, b.grade);

    // Sun arcs East (+X) at 06:00 -> High South (-Z, illuminating Nice seafront!) at 13:00 -> West (-X) at 19:30
    // At night, smoothly switch to cool high moonlight from South-East
    float dayT = std::clamp((hour - 5.5f) / 14.5f, 0.f, 1.f);
    float sunEl = sinf(dayT * 3.1415926f) * 0.92f + 0.08f; // ~5 deg at horizon -> ~57 deg at noon
    float sunAz = lerpf(1.38f, -1.38f, dayT);              // +X (East) -> -Z (South) -> -X (West)
    float3 sunV = simd_normalize(v3(sinf(sunAz) * cosf(sunEl), sinf(sunEl), -cosf(sunAz) * cosf(sunEl)));
    float3 moonV = simd_normalize(v3(0.42f, 0.56f, -0.71f));
    float moonBlend = sstep(0.68f, 0.95f, dl.night);
    dl.sunDir = simd_normalize(sunV * (1.f - moonBlend) + moonV * moonBlend);
    return dl;
}

TrackDef trackAtTime(const TrackDef& base, int tod){
    TrackDef d = base;
    tod = std::clamp(tod, 0, TOD_COUNT-1);
    const DayLight dl = evalDayCycle(todToHour(tod), d.biome);
    if(tod == TOD_NIGHT)        d.sky = "qwantani_moon_noon_puresky";
    else if(tod == TOD_SUNSET)  d.sky = "kloppenheim_06_puresky";
    else if(tod == TOD_MORNING) d.sky = "kloppenheim_06_puresky";
    else                        d.sky = (d.biome == ALPINE || d.biome == CITY) ? "table_mountain_1_puresky" : "kloofendal_48d_partly_cloudy_puresky";
    d.sunAz = atan2f(dl.sunDir.x, dl.sunDir.z);
    d.minEl = std::max(9.f, asinf(std::clamp(dl.sunDir.y, -1.f, 1.f)) * 57.29578f);
    d.sun = dl.sunCol;
    d.exposure = dl.exposure;
    d.haze = dl.haze;
    d.wet = dl.wet;
    d.night = dl.night;
    d.grade = dl.grade;
    d.fill = dl.fill;
    d.skyCol = dl.skyCol;
    d.fillCol = dl.fillCol;
    d.key = dl.key;
    d.env = (tod == TOD_NIGHT) ? .24f : (tod == TOD_DAY ? 2.15f : 1.15f);
    d.mist = (tod == TOD_DAY) ? .15f : .42f;
    return d;
}

const char* cityDistrictName(float frac){
    frac -= floorf(frac);
    if(frac < .22f) return "PROMENADE DES ANGLAIS";
    if(frac < .38f) return "PORT & CHÂTEAU";
    if(frac < .54f) return "VIEILLE VILLE";
    if(frac < .72f) return "PLACE MASSÉNA";
    if(frac < .86f) return "CIMIEZ · VOIE MATHIS";
    return "JEAN-MÉDECIN";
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

const char* finishName(int f){
    static const char* const N[FINISH_COUNT]={"BRILLANT","MAT SATIN","MÉTALLISÉ","NACRÉ CAMÉLÉON","CHROME MIROIR"};
    return N[std::clamp(f,0,FINISH_COUNT-1)];
}
const char* vinylName(int v){
    static const char* const N[VINYL_COUNT]={"AUCUN","BANDES RACING","FLAMMES STREET","TRIBAL 2000s","DAMIER COURSE","TRAME CARBONE"};
    return N[std::clamp(v,0,VINYL_COUNT-1)];
}
const char* neonModeName(int m){
    static const char* const N[NEON_MODE_COUNT]={"FIXE","SYNC BPM RADIO","SYNC RPM MOTEUR"};
    return N[std::clamp(m,0,NEON_MODE_COUNT-1)];
}
const char* swingarmName(int s){
    static const char* const N[SWINGARM_COUNT]={"ORIGINE","DRAG +16 CM","PRO DRAG +28 CM"};
    return N[std::clamp(s,0,SWINGARM_COUNT-1)];
}
const char* boostMapName(int m){
    static const char* const N[BOOST_MAP_COUNT]={"ÉCO · COUPLE","STREET · ÉQUILIBRÉ","RACE · HIGH BOOST"};
    return N[std::clamp(m,0,BOOST_MAP_COUNT-1)];
}
const char* exhaustModeName(int m){
    static const char* const N[EXHAUST_MODE_COUNT]={"STOCK (SOBRE)","POPS & BANGS","ANTI-LAG (RAFALE)"};
    return N[std::clamp(m,0,EXHAUST_MODE_COUNT-1)];
}
const std::vector<AccentSpec>& accentList(){
    static const std::vector<AccentSpec> L={
        {"BLANC PUR",    v3(.92f,.94f,.98f), 0xEDF4FF},
        {"CYAN NÉON",    v3(.04f,.88f,1.0f), 0x00E5FF},
        {"OR ANODISÉ",   v3(.98f,.74f,.10f), 0xFFC01A},
        {"ROUGE RACING", v3(.95f,.08f,.06f), 0xFF1E18},
        {"MAGENTA POP",  v3(.98f,.12f,.64f), 0xFF20A4},
        {"VERT ACIDE",   v3(.20f,.98f,.18f), 0x38FF2E},
        {"ORANGE FLAME", v3(1.0f,.46f,.04f), 0xFF780A},
        {"NOIR CARBONE", v3(.06f,.07f,.09f), 0x1E2228},
    };
    return L;
}
float starRatingOf(const Tuning& t, int paintIdx){
    float s = 0.50f;                                          // base bike presence
    if(paintIdx > 0) s += 0.35f;                              // custom colour
    if(t.finish > 0) s += (t.finish >= 3 ? 0.80f : 0.45f);    // Matte/Metallic vs Pearlescent/Chrome
    if(t.vinyl > 0)  s += 0.70f;                              // body vinyl / carbon weave
    if(t.rimCol > 0) s += 0.45f;                              // anodized custom rims
    if(t.swingarm > 0) s += 0.35f * float(std::clamp(t.swingarm,0,2)); // extended drag swingarm
    if(t.neon > 0)   s += 0.65f + (t.neonMode > 0 ? 0.25f : 0.f);
    if(t.rimNeon > 0) s += 0.55f;                             // wheel-rim neon kits
    if(t.flame > 0)  s += 0.25f;                              // custom NOS exhaust flame
    s += std::min(0.60f, float(t.totalLevel()) * 0.045f);     // visible performance street cred
    return std::clamp(s, 0.5f, 5.0f);
}
int starTierOf(float stars){ return std::clamp(int(floorf(stars + 0.02f)), 0, 5); }
const std::vector<MagCover>& magCovers(){
    static const std::vector<MagCover> L={
        {2, "STREET MOTO MAG",   "NOUVEAU VISAGE SUR LA PROMENADE",    1500,  250},
        {3, "NITRO UNDERGROUND", "REINE DES NÉONS À NICE",             3000,  450},
        {4, "TURBO CUSTOM 2000", "MONSTRE DE DRAG & CHROME",           5000,  750},
        {5, "APEX LEGEND COVER", "LÉGENDE ABSOLUE DE LA CÔTE D'AZUR", 10000, 1500},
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
        {"m15","CREW BOSS OUTRUN",      "city",   MODE_OUTRUN,  TOD_SUNSET, CREW_APEX,     6500,1000,  300.f, 3400.f, 1, "Duel de boss au coucher du soleil : prends 300 m d'avance !"},
        {"m16","UNDERGROUND KING",      "city",   MODE_CIRCUIT, TOD_NIGHT,  CREW_APEX,    10000,1500,    3.f,    0.f, 7, "Championnat nocturne de Nice en 3 tours sous les néons."},
        {"m17","DOCKS DRIFT SESSION",   "city",   MODE_DRIFT,   TOD_NIGHT,  CREW_PHANTOMS, 3800, 620, 10000.f, 450.f, 1, "Street X / Drift : score 10 000 pts en frôlant les quais !"},
        {"m18","MONT BORON TOUGE DRIFT","alpine", MODE_DRIFT,   TOD_SUNSET, CREW_REDLINE,  5500, 900, 15000.f, 200.f, 1, "Enchaîne les épingles en glisse contrôlée : objectif 15 000 pts."}
    };
    return L;
}

const std::vector<RadioStation>& radioList(){
    static const std::vector<RadioStation> L={
        {"101.9 FM", "UNDERGROUND BREAKS", "Breakbeat · Électro", "underground"},
        {"95.7 FM",  "STREET CYPHER",      "Hip-Hop Underground", "hiphop"},
        {"107.7 FM", "OVERDRIVE ROCK",     "Rock · Nu-Metal",     "desert"},
        {"98.5 FM",  "SYNTHWAVE NIGHTS",   "Neon Synthwave",      "city"},
        {"104.3 FM", "LIQUID DNB",         "Drum & Bass",         "alpine"},
        {"92.1 FM",  "CÔTE D'AZUR DRIVE",  "Indie · Surf Rock",   "coast"},
        {"OFF",      "RADIO OFF",          "Moteur seul",         ""}
    };
    return L;
}

const std::vector<CityPoi>& cityPoiList(){
    static const std::vector<CityPoi> L={
        // 3 Primary & Hidden Customisation Shops across Nice (customising bikes is ONLY possible inside shops!)
        {"shop_paint", "ATELIER MASSÉNA PAINT",  "PLACE MASSÉNA",          "Peintures, finitions, vinyles, jantes & bras Drag",      POI_SHOP_PAINT, 0, 0.095f,  1,  154.f, -305.f, 0x00E5FF, v3(.05f,.88f,1.f), false},
        {"shop_tune",  "GARAGE JEAN-MÉDECIN",    "JEAN-MÉDECIN · CARRÉ D'OR","Moteur/ECU, Turbo/NOS, Freins, Pneus & Banc Dyno",       POI_SHOP_TUNE,  1, 0.440f, -1,  160.f,  -75.f, 0x28F068, v3(.15f,1.f,.38f), false},
        {"shop_neon",  "NEON & CUSTOM CIMIEZ",   "CIMIEZ · VOIE MATHIS",   "Néons BPM/RPM, néons de jantes & couvertures Magazine",  POI_SHOP_NEON,  2, 0.640f,  1,  235.f,  460.f, 0xFF28B8, v3(1.f,.14f,.72f), true},
        {"shop_docks", "DOCKS SECRET GARAGE",    "DOCKS INDUSTRIELS · DRIFT","Atelier clandestin des Docks : Dyno, Turbo & Drift !",   POI_SHOP_TUNE,  1, 0.250f,  1, 1335.f, -200.f, 0x00FF98, v3(.06f,1.f,.60f), true},
        // 4 Biker Gang Pubs across Vieille Ville, Place Garibaldi, Gambetta & Port de Nice (ride here & enter to join a gang!)
        {"pub_redline","REDLINE PUB · SALEYA",   "VIEILLE VILLE",          "Rejoindre REDLINE SYNDICATE (+15% Cash & débloque shops)",POI_PUB, CREW_REDLINE,  0.220f,  1,  435.f, -285.f, 0xFF2820, v3(1.f,.16f,.12f), false},
        {"pub_apex",   "APEX LOUNGE · GARIBALDI","VIEILLE VILLE",          "Rejoindre MIDNIGHT APEX (+15% NOS & débloque shops)",     POI_PUB, CREW_APEX,     0.360f, -1,  605.f,  -15.f, 0x00B8FF, v3(.08f,.74f,1.f), false},
        {"pub_phantom","PHANTOM CLUB · GAMBETTA","JEAN-MÉDECIN · CARRÉ D'OR","Rejoindre NEON PHANTOMS (+20% REP & débloque shops)",   POI_PUB, CREW_PHANTOMS, 0.570f, -1, -685.f, -310.f, 0xD828FF, v3(.84f,.18f,1.f), false},
        {"pub_jackals","JACKALS BAR · PORT NICE","PORT & CHÂTEAU",         "Rejoindre IRON JACKALS (+12% Départ & débloque shops)",   POI_PUB, CREW_JACKALS,  0.775f,  1,  978.f, -320.f, 0xFFB000, v3(1.f,.68f,.05f), false},
        // Story Mission street meetup spot on Promenade des Anglais (near Opéra / Place Masséna)
        {"mis_spot",   "RENDEZ-VOUS PROMENADE",  "PROMENADE DES ANGLAIS",  "Lancer la mission en cours du Mode Histoire",             POI_MISSION, 0,         0.020f, -1,   80.f, -425.f, 0xFFE030, v3(1.f,.88f,.18f), false},
        // Bayview Village (Map 2 — linked East via Tunnel de la Corniche / Route 99): American Gas Station & Roadside Motel
        {"vil_gas",    "ROUTE 99 GAS & GARAGE",  "BAYVIEW VILLAGE",        "Station-service américaine & Atelier caché (Carte 2)",    POI_SHOP_TUNE, 1,       0.140f,  1, 2290.f, -470.f, 0xFF9E1A, v3(1.f,.62f,.10f), true},
        {"vil_motel",  "BAYVIEW MOTEL & BAR",    "BAYVIEW VILLAGE",        "Motel américain classique & Pub Roadhouse (Carte 2)",     POI_PUB, CREW_REDLINE,  0.160f,  1, 2595.f, -470.f, 0x2CE6D8, v3(.16f,.92f,.86f), false},
    };
    return L;
}
const char* cycleModeName(int mode){
    static const char* const N[3]={"FIXE","ACCÉLÉRÉ (24H)","NUIT NÉON PLUVIEUSE"};
    return N[std::clamp(mode,0,2)];
}
