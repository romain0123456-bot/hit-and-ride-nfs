// Underground Moto career data: modes, day/night lighting profiles, crews, garage upgrades, missions, city districts, and FM radio stations.
#include "career.h"
#include "exhaust.h"
#include "winter.h"
#include "citygrid.h"
#include "garagespot.h"
#include "math.h"

const char* modeName(int mode){
    static const char* const N[MODE_COUNT]={"BALADE LIBRE","CIRCUIT","SPRINT","DRAG","OUTRUN","STREET X · DRIFT","CHRONO","STUNT"};
    return N[std::clamp(mode,0,MODE_COUNT-1)];
}
const char* modeDesc(int mode){
    static const char* const D[MODE_COUNT]={
        "Explore la ville à ton rythme : stations, Bike Meet, shops & bars.",
        "Course multi-tours contre les gangs rivaux à travers la circulation.",
        "Sprint point-à-point rapide entre quartiers. Le premier à la ligne gagne.",
        "Drag 1000 m en duel : boîte manuelle & trafic !",
        "Duel 1v1 en ville (appel de phares H) : prends 250 m d'avance pour gagner.",
        "Street X / Drift : enchaîne les glisses contrôlées & frôlements de murs pour scorer !",
        "Contre-la-montre à checkpoints : enchaîne les 4 secteurs et vise la médaille d'Or !",
        "Figures sur la place : wheelings, stoppies, burnouts et rotations. Enchaîne pour multiplier."
    };
    return D[std::clamp(mode,0,MODE_COUNT-1)];
}

ChronoTargets chronoTargetsFor(const std::string& trackId, float distOverride){
    float dist=3600.f, goldSpeedMs=46.f; // ~165 km/h average for Gold on fast coastal/city corridors
    if(trackId=="coast"){ dist=3600.f; goldSpeedMs=47.f; }
    else if(trackId=="desert"){ dist=3600.f; goldSpeedMs=44.f; }
    else if(trackId=="alpine"){ dist=3200.f; goldSpeedMs=41.f; }
    if(distOverride>400.f) dist=distOverride;
    const float gold=roundf((dist/goldSpeedMs)*10.f)/10.f;
    const float silver=roundf((gold*1.12f)*10.f)/10.f;
    const float bronze=roundf((gold*1.26f)*10.f)/10.f;
    return {dist,gold,silver,bronze};
}
int chronoMedalFor(float finishTime, const ChronoTargets& ct){
    if(finishTime<=0.f) return 0;
    if(finishTime<=ct.gold) return 3;
    if(finishTime<=ct.silver) return 2;
    if(finishTime<=ct.bronze) return 1;
    return 0;
}
const char* chronoMedalName(int medal){
    static const char* const N[4]={"HORS TEMPS","BRONZE","ARGENT","OR"};
    return N[std::clamp(medal,0,3)];
}
int chronoTierCash(int medal){
    static const int C[4]={0,600,900,1500};
    return C[std::clamp(medal,0,3)];
}
int chronoTierRep(int medal){
    static const int R[4]={0,100,150,250};
    return R[std::clamp(medal,0,3)];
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

float trafficDensity(float hour){
    hour -= floorf(hour / 24.f) * 24.f;
    if(hour >= 9.5f && hour <= 18.5f) return 1.0f;
    if(hour >= 5.0f && hour < 9.5f) return lerpf(0.55f, 1.0f, (hour - 5.0f) / 4.5f);
    if(hour > 18.5f && hour <= 23.0f) return lerpf(1.0f, 0.55f, (hour - 18.5f) / 4.5f);
    return 0.55f;
}

DayLight evalDayCycle(float hour, int biome){
    hour -= floorf(hour / 24.f) * 24.f;
    const bool cold = winter::on(); const float clock = hour; if(cold) hour = winter::light(hour);          // the winter evening of the first mission
    const bool city = (biome == CITY);
    struct Key {
        float h;
        float3 sunCol, skyZ, skyH;
        float skyMix, star, night, wet, haze, exp, key, fill, skyCol, fillCol;
        float4 grade;
    };
    static const Key K[] = {
        // 00:00 — Deep midnight indigo Mediterranean night (dramatic Promenade contrast)
        { 0.0f, {0.26f,0.34f,0.54f}, {0.004f,0.009f,0.026f}, {0.018f,0.030f,0.062f}, 0.98f, 0.95f, 1.00f, 0.52f, 1.55f, 1.32f, 0.078f, 0.34f, 0.62f, 0.85f, {0.92f,0.96f,1.08f,0.22f}},
        // 04:45 — Pre-dawn twilight
        { 4.75f,{0.45f,0.44f,0.60f}, {0.024f,0.042f,0.115f}, {0.18f, 0.14f, 0.22f }, 0.94f, 0.65f, 0.88f, 0.34f, 1.55f, 1.30f, 0.098f, 0.48f, 0.72f, 0.85f, {0.96f,0.94f,1.04f,0.32f}},
        // 06:30 — Matin / Riviera sunrise (apricot-rose sky over Baie des Anges)
        { 6.5f, {8.8f, 5.6f, 3.3f }, {0.14f, 0.35f, 0.70f }, {0.98f, 0.56f, 0.34f }, 0.84f, 0.05f, 0.28f, 0.18f, 1.15f, 1.06f, 0.195f, 0.95f, 0.78f, 0.85f, {1.12f,0.94f,0.80f,0.90f}},
        // 08:30 — Bright crisp Mediterranean morning
        { 8.5f, {10.0f,8.8f, 6.8f }, {0.10f, 0.42f, 0.90f }, {0.64f, 0.82f, 0.98f }, 0.60f, 0.00f, 0.04f, 0.08f, 0.86f, 0.98f, 0.26f,  1.15f, 0.84f, 0.88f, {1.04f,1.00f,0.95f,1.50f}},
        // 13:00 — Sunny Côte d'Azur midday (vivid Riviera azure zenith, warm Mediterranean sunlight)
        {13.0f, {11.2f,10.2f,8.5f }, {0.06f, 0.37f, 0.92f }, {0.50f, 0.78f, 0.99f }, 0.64f, 0.00f, 0.00f, 0.05f, 0.72f, 0.94f, 0.29f,  1.22f, 0.86f, 0.90f, {1.03f,1.00f,0.96f,1.85f}},
        // 16:45 — Late afternoon Riviera golden light
        {16.75f,{10.2f,7.8f, 5.0f }, {0.11f, 0.39f, 0.84f }, {0.90f, 0.74f, 0.54f }, 0.62f, 0.00f, 0.06f, 0.10f, 0.96f, 1.00f, 0.24f,  1.15f, 0.82f, 0.86f, {1.08f,0.96f,0.84f,1.35f}},
        // 19:05 — Soir / Golden-amber sunset over Baie des Anges (lamps & Place Masséna start glowing)
        {19.08f,{9.6f, 4.8f, 2.2f }, {0.13f, 0.17f, 0.44f }, {1.05f, 0.42f, 0.22f }, 0.88f, 0.08f, 0.46f, 0.28f, 1.32f, 1.12f, 0.18f,  0.90f, 0.76f, 0.84f, {1.18f,0.84f,0.58f,0.62f}},
        // 20:40 — Blue hour / dusk (electric cobalt horizon, glowing ochre Nice & Plensa statues!)
        {20.65f,{1.6f, 1.0f, 1.1f }, {0.025f,0.048f,0.15f }, {0.22f, 0.13f, 0.24f }, 0.95f, 0.55f, 0.82f, 0.44f, 1.52f, 1.30f, 0.102f, 0.48f, 0.68f, 0.84f, {0.98f,0.92f,1.04f,0.32f}},
        // 22:15 — Deep Mediterranean night
        {22.25f,{0.28f,0.36f,0.56f}, {0.005f,0.011f,0.030f}, {0.020f,0.034f,0.068f}, 0.98f, 0.92f, 1.00f, 0.54f, 1.55f, 1.32f, 0.078f, 0.34f, 0.62f, 0.85f, {0.92f,0.96f,1.08f,0.22f}},
        // 24:00 — wraps cleanly to 00:00
        {24.0f, {0.26f,0.34f,0.54f}, {0.004f,0.009f,0.026f}, {0.018f,0.030f,0.062f}, 0.98f, 0.95f, 1.00f, 0.52f, 1.55f, 1.32f, 0.078f, 0.34f, 0.62f, 0.85f, {0.92f,0.96f,1.08f,0.22f}},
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
    if(cold){                                  // the winter sun is already at the edge of the sea, but the sky still lights the streets: fades as one reaches the top
        const float k = 1.f - sstep(16.74f, 16.92f, clock);
        dl.fill *= 1.f + 1.5f * k; dl.key *= 1.f + .45f * k; dl.fillCol *= 1.f - .25f * k; dl.haze *= 1.f - .15f * k;
    }

    // Sun arcs East (+X) at 06:00 -> High South (-Z, illuminating Nice seafront!) at 13:00 -> West (-X) at 19:30
    // At night, smoothly switch to cool high moonlight from South-East
    float dayT = std::clamp((hour - 5.5f) / 14.5f, 0.f, 1.f);
    float sunEl = sinf(dayT * 3.1415926f) * (city ? 0.74f : 0.92f) + 0.08f; // ~5 deg at horizon -> ~57 deg at noon
    float sunAz = lerpf(1.38f, -1.38f, dayT);              // +X (East) -> -Z (South) -> -X (West)
    float3 sunV = cold ? simd_normalize(winter::sun(clock)) : simd_normalize(v3(sinf(sunAz) * cosf(sunEl), sinf(sunEl), -cosf(sunAz) * cosf(sunEl)));
    float3 moonV = simd_normalize(v3(0.42f, 0.56f, -0.71f));
    float moonBlend = sstep(0.68f, 0.95f, dl.night);
    dl.sunDir = simd_normalize(sunV * (1.f - moonBlend) + moonV * moonBlend);
    return dl;
}

void openDay(DayLight& dl, int biome){
    const float k = 1.f - sstep(.05f, .30f, dl.night), noon = k * sstep(.42f, .78f, dl.sunDir.y);
    dl.skyMix = lerpf(dl.skyMix, biome == DESERT ? .16f : .98f, k);          // the desert has a photo of a bright midday; the others were taken at sunset or under grey cloud
    if(biome != DESERT){ dl.skyZenith += (v3(.055f, .430f, 1.08f) - dl.skyZenith) * noon; dl.skyHorizon += (v3(.80f, 1.16f, 1.50f) - dl.skyHorizon) * (noon * .7f); }
}

void niceDay(DayLight& dl){
    const float k = sstep(0.34f, 0.62f, dl.sunDir.y) * (1.f - sstep(0.05f, 0.30f, dl.night));
    auto to = [&](auto& v, auto w, float how = 1.f) { v = v + (w - v) * (k * how); };
    to(dl.sunCol, v3(15.2f, 13.5f, 11.5f));
    to(dl.skyZenith, v3(0.020f, 0.400f, 1.32f));
    to(dl.skyHorizon, v3(0.86f, 1.14f, 1.42f));
    to(dl.skyMix, 0.98f);
    to(dl.fill, 1.42f);
    to(dl.fillCol, 0.95f);
    to(dl.exposure, 1.05f);
    to(dl.key, 0.43f);
    to(dl.haze, 0.36f);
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
    static const char* const N[UP_COUNT]={"CARTOGRAPHIE","TURBO","FREINS","PNEUS & SUSP.","ALLÈGEMENT","RÉSERVE NOS","ÉCHAPPEMENT"};
    return N[std::clamp(part,0,UP_COUNT-1)];
}
const char* partDesc(int part){
    static const char* const D[UP_COUNT]={
        "Puissance accrue, accélération plus vive et vitesse de pointe en hausse",
        "Beaucoup plus de couple dès que la pression monte, avec le sifflement et la décharge",
        "Disques carbone-céramique pour un freinage plus mordant et des entrées serrées",
        "Gomme slick et fourche préparée pour plus d'adhérence, d'angle et d'agilité",
        "Carénage carbone pour des départs 0-100 et reprises Drag plus explosifs",
        "Bouteilles NOS supplémentaires (jusqu'à 4), boost renforcé et recharge plus rapide",
        "Une ligne propre à cette moto : son timbre, ses détonations et ses flammes"
    };
    return D[std::clamp(part,0,UP_COUNT-1)];
}
const char* stageName(int lvl){
    static const char* const S[4]={"ORIGINE","STREET","PRO","EXTRÊME"};
    return S[std::clamp(lvl,0,3)];
}
int partCost(int part, int nextLevel){
    static const int BASE[UP_COUNT]={900,1100,650,750,700,600,800};
    static const float MUL[4]={0.f,1.0f,2.25f,4.6f};
    if(nextLevel<1||nextLevel>3) return 0;
    return int(roundf(BASE[std::clamp(part,0,UP_COUNT-1)] * MUL[nextLevel] / 50.f)) * 50;
}
int bikePrice(int bikeIdx){
    static const int P[7]={6500,12000,8500,4500,0,7500,14500};          // nineteen 500 = smallest free Story starter; scrambler 4.5k, naked 6.5k, cruiser 8.5k, superbike 12k, supermoto 7.5k, bagger 14.5k
    return (bikeIdx>=0&&bikeIdx<7) ? P[bikeIdx] : 0;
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
        {"D'ORIGINE",      v3(1.f,.80f,.42f),   v3(1.f,.34f,.05f), 0xFF8A2A},          // shown as the flame of the bike's own exhaust: flameOf()
        {"PLASMA VIOLET", v3(.72f,.30f,1.f),   v3(1.f,.12f,.62f), 0xB84DFF},
        {"ACID GREEN",    v3(.30f,1.f,.35f),   v3(.05f,.85f,.50f),0x30FF68},
        {"SOLAR ORANGE",  v3(1.f,.85f,.30f),   v3(1.f,.24f,.02f), 0xFF6A10},
        {"NITRO BLUE",    v3(.35f,.68f,1.f),   v3(.06f,.24f,1.f), 0x38A8FF},
    };
    return L;
}

FlameSpec flameOf(int flame,int model){ return flame<=0||flame>=int(flameList().size())?exhaustKit(model).flame:flameList()[size_t(flame)]; }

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
    static const char* const N[EXHAUST_MODE_COUNT]={"SOBRE","POPS & BANGS","ANTI-LAG (RAFALE)"};
    return N[std::clamp(m,0,EXHAUST_MODE_COUNT-1)];
}
const char* dynoRowHint(int row, const Tuning& t){
    if(row==UP_ENGINE) return "CARTOGRAPHIE : reprogrammation de l'injection, +puissance à haut régime & V.Max en hausse.";
    if(row==UP_TURBO)  return "TURBO : gros gain de couple quand la pression monte, sifflement & décharge à chaque lâcher de gaz.";
    if(row==UP_BRAKES) return "FREINS : distance 100->0 raccourcie sur sec & pluie, freinages plus tardifs.";
    if(row==UP_TIRES)  return "PNEUS : +angle en courbe, freinage sec/pluie amélioré (tunnels toujours secs).";
    if(row==UP_WEIGHT) return "ALLÈGEMENT : 0-100 & reprises plus vifs, changements d'angle plus rapides.";
    if(row==UP_NOS)    return "RÉSERVE NOS : +1 bouteille (max 4), boost plus long, plus fort & recharge accélérée.";
    if(row==UP_EXHAUST) return "ÉCHAPPEMENT : une ligne propre à cette moto, avec son timbre, ses détonations et ses flammes.";
    if(row==UP_COUNT){
        if(t.gearRatio<-.15f) return "BOÎTE COURTE : 0-100 & reprises +vives (Drag/Ville) · V.Max autoroute réduite.";
        if(t.gearRatio>.15f)  return "BOÎTE LONGUE : V.Max Autoroute A8 en hausse · accélérations plus progressives.";
        return "BOÎTE ÉQUILIBRÉE : compromis polyvalent Ville, Promenade & Autoroute A8.";
    }
    if(row==UP_COUNT+1){
        if(t.suspStiff<-.15f) return "SUSP. SOUPLE : wheelings & bosses plus faciles · stabilité haute vitesse réduite.";
        if(t.suspStiff>.15f)  return "SUSP. FERME : précision en courbe rapide & freinage · wheelings moins vifs.";
        return "SUSP. STREET : compromis confort urbain et tenue en virage rapide.";
    }
    if(row==UP_COUNT+2){
        if(t.boostMap==0) return "CARTO ÉCO / COUPLE : motricité douce sous la pluie & sorties de virages propres.";
        if(t.boostMap==2) return "CARTO RACE : souffle turbo & pointe max — plus exigeant sur chaussée mouillée.";
        return "CARTO STREET : équilibre relances rapides et contrôle sur sec comme sous pluie.";
    }
    if(t.exhaustMode==0) return "PÉTARADES SOBRES : une flamme aux passages de rapport à haut régime, rien à la décélération.";
    if(t.exhaustMode==2) return "ANTI-LAG : avec un turbo, garde la pression au lâcher de gaz & rafales à l'échappement.";
    return "POPS & BANGS : détonations et flammes à la décélération et aux changements de rapport.";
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
        {2, "STREET MOTO MAG",   "NOUVEAU VISAGE À AZURA BAY",        1500,  250},
        {3, "NITRO UNDERGROUND", "REINE DES NÉONS · PROMENADE",        3000,  450},
        {4, "TURBO CUSTOM 2000", "MONSTRE DU DRAG 1000M & CHROME",     5000,  750},
        {5, "APEX LEGEND COVER", "LÉGENDE ABSOLUE D'AZURA BAY",      10000, 1500},
    };
    return L;
}

const std::vector<CrewSpec>& crewList(){
    static const std::vector<CrewSpec> L={
        {"apex",     "AZURA BAY MC",      "Vieille Ville & Garibaldi",  "KAIRO",   "+15% recharge NOS & V.Max Sprint",  "French Riviera, briques et whisky.", 0x00E5FF, v3(.02f,.68f,.95f), 1},
        {"redline",  "RIVIERA KINGS",     "Port Lympia · Quai des yachts","SPARROW","+15% Cash sur chaque course",     "Royal Motorcycle Syndicate.",        0xE0AC45, v3(.86f,.54f,.08f), 0},
        {"jackals",  "ASPHALT RATZ",      "Riquier · Entrepôts",        "DIESEL",  "+12% Départ & passages Drag",       "Dirt & Asphalt, zéro pitié.",        0xFF7A14, v3(.98f,.30f,.02f), 2},
        {"phantoms", "VIPER SYNDICATE",   "Port de commerce",           "MAUD",    "+20% REP & gains Outrun",           "Night Vipers, street clan.",         0x39FF5A, v3(.08f,.95f,.16f), 4},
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

int storyStageOf(int missionsDone, int crewId, bool fueledOnce, bool visitedMeet, bool dragWon){
    if(missionsDone < 1) return 0;                                       // Ch.1 Premiers Tours de Roue
    if(crewId < 0) return 1;                                             // Ch.2 Rejoindre un Gang
    if(!fueledOnce) return 2;                                            // Ch.3 Le Plein Avant la Nuit
    if(missionsDone < 3) return 3;                                       // Ch.4 Soirée sur la Promenade
    if(!visitedMeet || missionsDone < 6) return 4;                       // Ch.5 Rassemblement au Port & Place Masséna
    if(!dragWon || missionsDone < 12) return 5;       // Ch.6 Drag 1000 m & Autoroute Nord A8 -> Village
    return 6;                                                            // Ch.7 Roi d'Azuria Bay
}
const char* storyChapterTitle(int stage){
    static const char* const T[7]={
        "CH.1  ·  PREMIERS TOURS DE ROUE",
        "CH.2  ·  REJOINDRE UN GANG DE MOTARDS",
        "CH.3  ·  LE PLEIN AVANT LA NUIT",
        "CH.4  ·  SOIRÉE SUR LA PROMENADE",
        "CH.5  ·  RASSEMBLEMENT PORT & NUIT DU NEGRESCO",
        "CH.6  ·  DRAG 1000M & LIBÉRATION",
        "CH.7  ·  ROI D'AZURA BAY"
    };
    return T[std::clamp(stage,0,6)];
}
const char* storyObjectiveText(int stage){
    static const char* const O[7]={
        "Démarre sur ta Nineteen 500 et monte au sommet de la colline du Château avant le coucher du soleil.",
        "Mission 1 réussie ! File au bar d'un gang (GPS) pour l'intégrer et débloquer les Ateliers.",
        "Réservoir sur la réserve ! Suis le GPS vers une Station-Service pour faire le plein.",
        "Course du soir : de la Promenade au Vieux-Azura par les grands boulevards, au coucher du soleil !",
        "Passe au Rassemblement de Motards du Port Lympia puis gagne la course de nuit devant le Negresco.",
        "Remporte le Drag 1000 m sur la Promenade, puis enchaîne les courses dans le centre et la vieille ville !",
        "Domine les drifts et les duels, puis les hauteurs : mont Alban, Cimiez et la finale de l'Observatoire !"
    };
    return O[std::clamp(stage,0,6)];
}

const std::vector<MissionSpec>& missionList(){
    // the m.. missions are driven in the town: their route (see niceRoutes in nicegrid.h) and how far along it the start line is.
    // The c.. missions leave town, one on each of the four original circuits. A save keeps them by id, never by rank.
    static const std::vector<MissionSpec> L={
        // Ch.1 — Premiers Tours de Roue
        {"m01","PREMIER TOUR · LA COLLINE",         "nice",   MODE_SPRINT,  TOD_SUNSET,  CREW_APEX,     1500, 250, 2300.f,  100.f, 3, "1er janvier, 16 h 24 : grimpe au sommet de la colline du Château et regarde le soleil tomber dans la baie.", "sommet"},
        // Ch.3/4 — Soirée sur la Promenade & premiers runs
        {"m02","SOIRÉE PLACE ROSSETTI",         "nice",   MODE_SPRINT,  TOD_SUNSET,  CREW_REDLINE,  2000, 320, 3900.f,  220.f, 5, "Au coucher du soleil : la Promenade, les quais, le port, Garibaldi, puis le boulevard Jean-Jaurès au pied du Vieux-Azura.", "vieux"},
        {"m03","MATIN SUR LA BAIE",             "nice",   MODE_CIRCUIT, TOD_MORNING, CREW_REDLINE,  2300, 360,    1.f,  760.f, 6, "Départ au quai Rauba-Capeu face à la baie, puis un tour du Château et du port.", "chateau"},
        // Ch.5 — Rassemblement au Port & Nuit du Negresco
        {"m04","NUIT DEVANT LE NEGRESCO",       "nice",   MODE_CIRCUIT, TOD_NIGHT,   CREW_APEX,     2800, 440,    2.f, 1890.f, 6, "Palmiers et néons : départ devant le Negresco, deux tours par la Promenade et le boulevard Victor Hugo.", "carre"},
        {"m05","DUEL DU QUAI DES ÉTATS-UNIS",   "nice",   MODE_OUTRUN,  TOD_SUNSET,  CREW_JACKALS,  2600, 420,  200.f, 2330.f, 1, "Défi 1v1 en fin d'après-midi, entre la mer et les façades : prends 200 m d'avance !", "mer"},
        {"m06","L'HEURE BLEUE DU PORT",         "nice",   MODE_SPRINT,  TOD_SUNSET,  CREW_PHANTOMS, 2900, 460, 4100.f, 1100.f, 6, "Un grand tour qui part et finit au port Lympia, entre les bateaux et les façades ocre.", "chateau"},
        // Ch.6 — Drag sur la Promenade, puis le centre et la vieille ville : un lieu avec sa vue par course (voir nicevues.h)
        {"m07","DRAG À L'AUBE · ALBERT-IER",    "nice",   MODE_DRAG,    TOD_MORNING, CREW_JACKALS,  3200, 520,  970.f, 1900.f, 1, "1000 m à fond le long du jardin Albert-Ier, entre les palmiers et la mer, au lever du jour. Boîte manuelle.", "mer"},
        {"c01","SPRINT DE LA CORNICHE · BAYVIEW",  "coast",  MODE_SPRINT,  TOD_SUNSET,  CREW_REDLINE,  3300, 530, 3800.f,  200.f, 6, "Hors d'Azura Bay : la route côtière de Bayview Village au soleil couchant, du motel à la station Route 99."},
        {"m08","STUNT DE NUIT · MASSÉNA",       "nice",   MODE_STUNT,   TOD_NIGHT,   CREW_JACKALS,  3400, 540,15000.f,    0.f, 0, "La place est à toi 90 secondes : wheelings, stoppies, burnouts, tours sur place. Varie les figures : les répéter paie de moins en moins.", "chateau"},
        {"m09","COUCHER SUR LE PAILLON",        "nice",   MODE_SPRINT,  TOD_SUNSET,  CREW_REDLINE,  3600, 580, 3500.f, 2750.f, 6, "Départ le long du miroir d'eau au soleil couchant, puis le port et la vieille ville.", "chateau"},
        {"m10","NUIT PLACE GARIBALDI",          "nice",   MODE_CIRCUIT, TOD_NIGHT,   CREW_REDLINE,  4000, 640,    3.f, 1350.f, 7, "3 tours sous les arcades : la place Garibaldi, la rue Ségurane et le haut du port.", "garibaldi"},
        {"m11","DUEL SOUS LA PLUIE · MAMAC",    "nice",   MODE_OUTRUN,  TOD_NIGHT,   CREW_PHANTOMS, 4200, 660,  240.f, 2050.f, 1, "Duel 1v1 au pied des tours de marbre du musée, sur chaussée mouillée. Prends 240 m !", "chateau"},
        {"c02","PLEIN GAZ À MIDI · RED MESA",      "desert", MODE_SPRINT,  TOD_DAY,     CREW_JACKALS,  4300, 680, 4200.f,  600.f, 6, "Longues lignes droites et virages aveugles dans le canyon, sous le soleil de midi."},
        {"m12","GLISSES AU MARCHÉ · SALEYA",    "nice",   MODE_DRIFT,   TOD_MORNING, CREW_PHANTOMS, 4400, 700, 6000.f,   20.f, 0, "Le marché du cours Saleya est à toi : tourne autour des étals et enchaîne les glisses.", "saleya"},
        // Ch.7 — Roi d'Azura Bay
        {"m13","DRAG DE NUIT · JEAN-MÉDECIN",   "nice",   MODE_DRAG,    TOD_NIGHT,   CREW_JACKALS,  5000, 780,  750.f,  110.f, 1, "750 m tout droit de la place Masséna vers la gare, entre les rails du tramway et sous les néons.", "medecin"},
        {"m14","OUTRUN DE LA CATHÉDRALE RUSSE", "nice",   MODE_OUTRUN,  TOD_DAY,     CREW_JACKALS,  4800, 740,  220.f,   20.f, 1, "Duel 1v1 autour des bulbes verts de la cathédrale russe : prends 220 m !", "russe"},
        {"m15","SPRINT SOUS LA PLUIE · MATHIS", "nice",   MODE_SPRINT,  TOD_NIGHT,   CREW_PHANTOMS, 5200, 800, 2400.f,  150.f, 6, "Pleine vitesse sur la voie Mathis, au-dessus des toits et sous la pluie. Aucune voiture : que toi et eux.", "mathis"},
        {"c03","DUEL DES ÉPINGLES · GLACIER",      "alpine", MODE_OUTRUN,  TOD_MORNING, CREW_PHANTOMS, 5400, 840,  200.f,  300.f, 1, "Duel 1v1 au petit matin sur le col de Glacier Touge : prends 200 m dans les épingles !"},
        {"m16","DRIFT DEVANT LA GARE",          "nice",   MODE_DRIFT,   TOD_SUNSET,  CREW_REDLINE,  5600, 880, 11000.f,  20.f, 1, "Le parvis de la gare Thiers est à toi : enchaîne les glisses, objectif 11 000 pts.", "gare"},
        // the basse corniche along the sea, a halt in the garden of the villa, then the race home
        {"m17","CAP SUR SAINT-JEAN-CAP-FERRAT", "nice",   MODE_SPRINT,  TOD_DAY,     CREW_APEX,     5800, 900, 7840.f,  400.f, 5, "Du port Lympia à la villa Ephrussi par la route du bord de mer. Deux manches : l'aller, une pause sur la vue, puis le retour à gagner.", "ephrussi", 7650.f},
        // the three heights above the town (niceheights.h): daybreak by the fort, the night of Cimiez, and down from the Observatory to the sea
        {"m18","L'AUBE SUR LE MONT ALBAN",      "nice",   MODE_SPRINT,  TOD_MORNING, CREW_APEX,     6400, 980, 3730.f, 1150.f, 5, "Les lacets du mont Boron au lever du jour, jusqu'au fort du mont Alban et sa vue sur la rade de Villefranche.", "alban"},
        {"m19","LA NUIT DE CIMIEZ",             "nice",   MODE_SPRINT,  TOD_NIGHT,   CREW_APEX,     7200,1150, 3880.f, 3860.f, 6, "Départ au monastère, puis les arènes, le Régina illuminé et la descente des palaces jusqu'à la place Masséna.", "cimiez"},
        {"c04","DRAG DE NUIT · RIVIERA CLASSIC",   "city",   MODE_DRAG,    TOD_NIGHT,   CREW_APEX,     7800,1250,  970.f,  100.f, 1, "Retour aux origines : 1000 m tout droit de nuit sur Riviera Classic, juste avant la finale. Boîte manuelle."},
        {"m20","ROI D'AZURA BAY · FINALE",      "nice",   MODE_SPRINT,  TOD_SUNSET,  CREW_APEX,    12000,1800, 9050.f, 9030.f, 1, "Le dernier duel : de la coupole de l'Observatoire à la Promenade, par la Grande Corniche, pendant que la ville s'allume.", "observatoire"}
    };
    return L;
}

int missionIndex(const char* id){
    const auto&L=missionList(); for(int i=0;i<int(L.size());i++) if(!strcmp(L[size_t(i)].id,id)) return i;
    return -1;
}
int missionRematchCash(const MissionSpec& m){
    return std::min(1800, std::max(450, int(roundf(m.cash * .35f / 50.f)) * 50));
}
int missionRematchRep(const MissionSpec& m){
    return std::min(300, std::max(80, int(roundf(m.rep * .35f / 10.f)) * 10));
}

const std::vector<RadioStation>& radioList(){
    static const std::vector<RadioStation> L={
        {"101.9 FM", "UNDERGROUND BREAKS", "Breakbeat · Électro", "underground"},
        {"95.7 FM",  "STREET CYPHER",      "Hip-Hop Underground", "hiphop"},
        {"107.7 FM", "OVERDRIVE ROCK",     "Rock · Nu-Metal",     "desert"},
        {"98.5 FM",  "SYNTHWAVE NIGHTS",   "Neon Synthwave",      "city"},
        {"104.3 FM", "LIQUID DNB",         "Drum & Bass",         "alpine"},
        {"92.1 FM",  "AZURA BAY DRIVE",   "Indie · Surf Rock",   "coast"},
        {"OFF",      "RADIO OFF",          "Moteur seul",         ""}
    };
    return L;
}

static const std::vector<CityPoi>& bayPois(){
    static const std::vector<CityPoi> L={
        // 4 Customisation Shops across Azuria Bay (customising bikes is ONLY possible inside shops!)
        {"shop_paint", "ATELIER MASSÉNA PAINT",     "PLACE MASSÉNA",            "Peintures, finitions, vinyles, jantes & bras Drag",      POI_SHOP_PAINT, 0, 0.095f,  1,  154.f, -305.f, 0x00E5FF, v3(.05f,.88f,1.f), false},
        {"shop_tune",  "GARAGE JEAN-MÉDECIN",       "JEAN-MÉDECIN · CARRÉ D'OR","Moteur/ECU, Turbo/NOS, Freins, Pneus & Banc Dyno",       POI_SHOP_TUNE,  1, 0.440f, -1,   60.f,  -80.f, 0x28F068, v3(.15f,1.f,.38f), false},
        {"shop_neon",  "NEON & CUSTOM CIMIEZ",      "CIMIEZ · VOIE MATHIS",     "Néons BPM/RPM, néons de jantes & couvertures Magazine",  POI_SHOP_NEON,  2, 0.640f,  1,  310.f,  475.f, 0xFF28B8, v3(1.f,.14f,.72f), true},
        {"shop_docks", "DOCKS SECRET GARAGE",       "DOCKS INDUSTRIELS · DRIFT","Atelier clandestin des Docks : Dyno, Turbo & Drift !",   POI_SHOP_TUNE,  1, 0.250f,  1, 1385.f, -185.f, 0x00FF98, v3(.06f,1.f,.60f), true},
        // 4 Biker Gang Pubs across Azuria Bay (ride here & enter to join a gang!)
        {"pub_redline","RIVIERA KINGS · PORT",      "VIEILLE VILLE",            "Rejoindre RIVIERA KINGS (+15% Cash & débloque shops)",POI_PUB, CREW_REDLINE,  0.220f,  1,  445.f, -315.f, 0xE0AC45, v3(1.f,.66f,.16f), false},
        {"pub_apex",   "AZURA BAY MC · GARIBALDI",   "VIEILLE VILLE",            "Rejoindre AZURA BAY MC (+15% NOS & débloque shops)",     POI_PUB, CREW_APEX,     0.360f, -1,  645.f,  -25.f, 0x00B8FF, v3(.08f,.74f,1.f), false},
        {"pub_phantom","VIPER SYNDICATE · QUAI",   "JEAN-MÉDECIN · CARRÉ D'OR","Rejoindre VIPER SYNDICATE (+20% REP & débloque shops)",   POI_PUB, CREW_PHANTOMS, 0.570f, -1, -730.f, -355.f, 0x39FF5A, v3(.16f,1.f,.30f), false},
        {"pub_jackals","ASPHALT RATZ · ENTREPÔT", "PORT D'AZURIA & CHÂTEAU",  "Rejoindre ASPHALT RATZ (+12% Départ & débloque shops)",   POI_PUB, CREW_JACKALS,  0.775f,  1,  962.f, -320.f, 0xFF7A14, v3(1.f,.42f,.04f), false},
        // 3 Interactive Landmark Mission & Drag Starts
        {"mis_spot",   "RENDEZ-VOUS PROMENADE",     "PROMENADE DES ANGLAIS",    "Lancer la mission en cours / Course du soir Promenade",   POI_MISSION, 0,         0.020f, -1,   80.f, -425.f, 0xFFE030, v3(1.f,.88f,.18f), false},
        {"mis_massena","DÉPART PLACE MASSÉNA",      "PLACE MASSÉNA",            "Grand départ course de nuit depuis Place Masséna",        POI_MISSION, 1,         0.190f,  1,  120.f, -305.f, 0xFF8C24, v3(1.f,.56f,.14f), false},
        {"mis_drag",   "DRAG 1000M · LIGNE DROITE", "LIGNE DROITE · DRAG 1000M","Départ officiel 1000 m en ligne droite (boîte manuelle)", POI_MISSION, 2,         0.720f,  1,-1190.f,  405.f, 0xFF3850, v3(1.f,.22f,.30f), false},
        // 2 Azuria Bay Interactive Gas Stations (plus Bayview Village Route 99 Gas & Garage below!)
        {"gas_prom",   "STATION PROMENADE · OUEST", "PROMENADE DES ANGLAIS",    "Station-service 24/7 — Faire le plein d'essence",         POI_GAS, 0,             0.050f,  1, -568.f, -468.f, 0xFFAA18, v3(1.f,.68f,.10f), false},
        {"gas_a8",     "AIRE AUTOROUTE A8 · NORD",  "AUTOROUTE NORD · A8",      "Aire d'autoroute A8 vers Bayview Village — Plein 24/7",   POI_GAS, 1,             0.550f,  1, 1460.f,  500.f, 0xFFAA18, v3(1.f,.68f,.10f), false},
        // Port Bike Meet (Rassemblement de Motards au Port d'Azuria!)
        {"meet_port",  "BIKE MEET · PORT RIVIERA", "PORT RIVIERA & CHÂTEAU",  "Rassemblement de motards au Port : défis, Outrun & GP",   POI_MEET, 0,            0.380f,  1,  940.f, -494.f, 0xFF38C8, v3(1.f,.22f,.78f), false},
        // Bayview Village (Map 2 — linked East via Autoroute Nord A8 & Basse Corniche / Route 99)
        {"vil_gas",    "ROUTE 99 GAS & GARAGE",     "BAYVIEW VILLAGE",          "Station-service & Atelier Route 99 (Plein + Tuning)",     POI_SHOP_TUNE, 1,       0.140f,  1, 2290.f, -458.f, 0xFF9E1A, v3(1.f,.62f,.10f), false},
        {"vil_motel",  "BAYVIEW MOTEL & BAR",       "BAYVIEW VILLAGE",          "Motel américain classique & Pub Roadhouse (Carte 2)",     POI_PUB, CREW_REDLINE,  0.160f,  1, 2595.f, -470.f, 0x2CE6D8, v3(.16f,.92f,.86f), false},
    };
    return L;
}
// The same doors in the real town, at real addresses, and the sights to steer for. Places from IGN BD TOPO.
static const std::vector<CityPoi>& nicePois(const CityGrid& G){
    static const std::vector<CityPoi> L=[&]{
        struct Spot { double lat,lon; CityPoi p; };
        const float3 SKY=v3(.35f,.80f,1.f);
        const Spot S[]={
            {43.6967,7.2693,{"shop_paint","ATELIER MASSÉNA PAINT","","Peintures, finitions, vinyles, jantes & bras Drag",POI_SHOP_PAINT,0,0,1,0,0,0x00E5FF,v3(.05f,.88f,1.f),false}},
            {43.7015,7.2683,{"shop_tune","GARAGE JEAN-MÉDECIN","","Moteur/ECU, Turbo/NOS, Freins, Pneus & Banc Dyno",POI_SHOP_TUNE,1,0,1,0,0,0x28F068,v3(.15f,1.f,.38f),false}},
            {43.7092,7.2632,{"shop_neon","NEON & CUSTOM LIBÉRATION","","Néons BPM/RPM, néons de jantes & couvertures Magazine",POI_SHOP_NEON,2,0,1,0,0,0xFF28B8,v3(1.f,.14f,.72f),true}},
            {43.7045,7.2850,{"shop_docks","SECRET GARAGE RIQUIER","","Atelier clandestin : Dyno, Turbo & Drift !",POI_SHOP_TUNE,1,0,1,0,0,0x00FF98,v3(.06f,1.f,.60f),true}},
            {43.696340,7.283462,{"pub_redline","RIVIERA KINGS · PORT","","Rejoindre RIVIERA KINGS (+15% Cash & débloque shops)",POI_PUB,CREW_REDLINE,0,1,0,0,0xE0AC45,v3(1.f,.66f,.16f),false}},
            {43.700027,7.278851,{"pub_apex","AZURA BAY MC · GARIBALDI","","Rejoindre AZURA BAY MC (+15% NOS & débloque shops)",POI_PUB,CREW_APEX,0,1,0,0,0x00B8FF,v3(.08f,.74f,1.f),false}},
            {43.697184,7.286374,{"pub_phantom","VIPER SYNDICATE · QUAI","","Rejoindre VIPER SYNDICATE (+20% REP & débloque shops)",POI_PUB,CREW_PHANTOMS,0,1,0,0,0x39FF5A,v3(.16f,1.f,.30f),false}},
            {43.705484,7.290140,{"pub_jackals","ASPHALT RATZ · RIQUIER","","Rejoindre ASPHALT RATZ (+12% Départ & débloque shops)",POI_PUB,CREW_JACKALS,0,1,0,0,0xFF7A14,v3(1.f,.42f,.04f),false}},
            {43.6951,7.2655,{"mis_spot","RENDEZ-VOUS PROMENADE","","Lancer la mission en cours / Course du soir Promenade",POI_MISSION,0,0,1,0,0,0xFFE030,v3(1.f,.88f,.18f),false}},
            {43.6975,7.2712,{"mis_massena","DÉPART PLACE MASSÉNA","","Les courses de nuit, puis les dernières missions",POI_MISSION,1,0,1,0,0,0xFF8C24,v3(1.f,.56f,.14f),false}},
            {43.6906,7.2470,{"mis_drag","DRAG 1000M · PROMENADE","","Départ officiel 1000 m en ligne droite (boîte manuelle)",POI_MISSION,2,0,1,0,0,0xFF3850,v3(1.f,.22f,.30f),false}},
            {43.6935,7.2535,{"gas_prom","STATION PROMENADE · OUEST","","Station-service 24/7 — Faire le plein d'essence",POI_GAS,0,0,1,0,0,0xFFAA18,v3(1.f,.68f,.10f),false}},
            {43.7062,7.2885,{"gas_a8","STATION RIQUIER · EST","","Station-service 24/7 — Faire le plein d'essence",POI_GAS,1,0,1,0,0,0xFFAA18,v3(1.f,.68f,.10f),false}},
            {43.6958,7.2838,{"meet_port","BIKE MEET · PORT LYMPIA","","Rassemblement de motards au Port : défis, Outrun & GP",POI_MEET,0,0,1,0,0,0xFF38C8,v3(1.f,.22f,.78f),false}},
            {43.6947,7.2579,{"see_negresco","HÔTEL NEGRESCO","","Le dôme rose de la Promenade des Anglais",POI_PLACE,0,0,1,0,0,0x70C8FF,SKY,false}},
            {43.6961,7.2686,{"see_albert","JARDIN ALBERT 1ER","","Entre la mer et la place Masséna",POI_PLACE,0,0,1,0,0,0x70C8FF,SKY,false}},
            {43.6932,7.2800,{"see_rauba","RAUBA-CAPEÙ","","La pointe sous le Château, entre la baie et le port",POI_PLACE,0,0,1,0,0,0x70C8FF,SKY,false}},
            {43.69715,7.27561,{"see_reparate","CATHÉDRALE SAINTE-RÉPARATE","","Au coeur des ruelles de la Vieille Ville",POI_PLACE,0,0,1,0,0,0x70C8FF,SKY,false}},
            {43.70076,7.2801,{"see_garibaldi","PLACE GARIBALDI","","La grande place à arcades",POI_PLACE,0,0,1,0,0,0x70C8FF,SKY,false}},
            {43.70138,7.27821,{"see_mamac","MAMAC · THÉÂTRE","","Musée d'art moderne, sur le Paillon",POI_PLACE,0,0,1,0,0,0x70C8FF,SKY,false}},
            {43.70322,7.26568,{"see_basilique","BASILIQUE NOTRE-DAME","","Avenue Jean-Médecin",POI_PLACE,0,0,1,0,0,0x70C8FF,SKY,false}},
            {43.70457,7.26246,{"see_gare","GARE D'AZURA BAY · THIERS","","La gare et l'avenue Thiers",POI_PLACE,0,0,1,0,0,0x70C8FF,SKY,false}},
            {43.70943,7.26168,{"see_sud","GARE DU SUD · LIBÉRATION","","La halle et le marché de la Libération",POI_PLACE,0,0,1,0,0,0x70C8FF,SKY,false}},
            {43.70826,7.28275,{"see_acropolis","ACROPOLIS · EXPOSITIONS","","Le long du Paillon, vers l'est",POI_PLACE,0,0,1,0,0,0x70C8FF,SKY,false}},
            {43.69624,7.32868,{"see_ephrussi","VILLA EPHRUSSI · CAP-FERRAT","","Au bout de la corniche, la vue sur la baie de Beaulieu",POI_PLACE,0,0,1,0,0,0x70C8FF,SKY,false}},
            {43.70097,7.30044,{"see_alban","FORT DU MONT ALBAN","","La vue sur la baie et la rade de Villefranche",POI_PLACE,0,0,1,0,0,0x70C8FF,SKY,false}},
            {43.72060,7.27850,{"see_cimiez","MONASTÈRE DE CIMIEZ","","Les jardins, les arènes et les palaces de la colline",POI_PLACE,0,0,1,0,0,0x70C8FF,SKY,false}},
            {43.72688,7.29907,{"see_dome","OBSERVATOIRE · GRANDE CORNICHE","","La grande coupole au-dessus de toute la ville",POI_PLACE,0,0,1,0,0,0x70C8FF,SKY,false}},
        };
        std::vector<CityPoi> all;
        for(auto s:S){                       // the door is at the kerb of the street it stands on
            const float2 at=G.placeAt(s.lat,s.lon); float half=0; float2 on=at; G.distToStreet(at.x,at.y,&half,nullptr,nullptr,&on);
            const float d=simd_distance(at,on); const float2 mid=on,way=d>1e-3f?(at-on)/d:simd_make_float2(0,0);
            for(float off=std::min(d,half+1.2f);;off-=.5f){ float2 n; float pen; on=mid+way*std::max(0.f,off); float x=on.x,z=on.y; if(off<=0||!G.collide(x,z,.5f,n,pen)) break; }
            GarageFront g; if((s.p.kind==POI_SHOP_PAINT||s.p.kind==POI_SHOP_TUNE||s.p.kind==POI_SHOP_NEON)&&findGarageFront(G,at,g)){ g.id=s.p.id; g.kind=s.p.param; g.col=s.p.colour; on=g.stand; garageFronts().push_back(g); }          // a garage: one pulls up in front of its door
            s.p.wx=on.x; s.p.wz=on.y; s.p.district=G.districtName(on.x,on.y); all.push_back(s.p);
        }
        return all;
    }();
    return L;
}
const std::vector<CityPoi>& cityPoisOf(const std::string& track){ const CityGrid& G=cityGridOf(track); return G.real?nicePois(G):bayPois(); }
const std::vector<CityPoi>& cityPoiList(){ const CityGrid& G=cityGrid(); return G.real?nicePois(G):bayPois(); }
const char* cycleModeName(int mode){
    static const char* const N[3]={"FIXE","ACCÉLÉRÉ (24H)","NUIT NÉON PLUVIEUSE"};
    return N[std::clamp(mode,0,2)];
}
