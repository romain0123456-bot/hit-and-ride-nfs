// Unified Open-World Road Network & Road-Carved IGN Topography:
// - Zone 0: AZURIA BAY / NICE — CÔTE D'AZUR (IGN-calibrated Promenade des Anglais, Place Masséna, Vieille Ville,
//           Colline du Château, Avenue Jean-Médecin, Promenade & Pénétrante du Paillon, U-shaped Port Lympia,
//           SW->ENE Voie Pierre Mathis, Colline de Cimiez, Mont Boron M6007 & 1000 m Straight Drag Strip)
// - Zone 1: BASSE CORNICHE (M6098) / ROUTE 99 (scenic Mediterranean coastal link Cap de Nice <-> Bayview Village)
// - Zone 2: BAYVIEW VILLAGE (3x3 American village grid — gas station, motel, diner, zero skyscrapers)
// - Zone 3: AUTOROUTE NORD A8 (elevated 2x2 northern expressway linking Azuria Bay <-> Bayview Village North)
#include "citygrid.h"
#define NICEMAP_CODE
#include "nicemap.h"
#include "niceways.h"
#include <algorithm>
#include <atomic>
#include <cmath>
#include <limits>
#include <mutex>
#include <queue>

static std::mutex gRuntimeSolidsMu;
static std::vector<CityGrid::SolidBox> gRuntimeSolids;
static std::vector<int> gRuntimeSolidCells[CityGrid::GRID_X * CityGrid::GRID_Z];

static const CityGrid& azuria() {
    static const CityGrid G;
    return G;
}
static std::atomic<const CityGrid*> gActive{nullptr};
const CityGrid& cityGrid() {
    const CityGrid* g = gActive.load(std::memory_order_acquire);
    return g ? *g : azuria();
}
const CityGrid& cityGridOf(const std::string& track) {
    if (track != "nice" || !niceMap()) return azuria();
    static const CityGrid G(*niceMap());
    return G;
}
void enterCity(const std::string& track) { gActive.store(&cityGridOf(track), std::memory_order_release); }

void CityGrid::setRuntimeSolids(std::vector<SolidBox> solids) const {
    std::lock_guard<std::mutex> lk(gRuntimeSolidsMu);
    gRuntimeSolids = std::move(solids);
    for (int i = 0; i < GRID_X * GRID_Z; ++i) gRuntimeSolidCells[i].clear();
    const float cellW = (GRID_X1 - GRID_X0) / float(GRID_X);
    const float cellH = (GRID_Z1 - GRID_Z0) / float(GRID_Z);
    for (int si = 0; si < int(gRuntimeSolids.size()); ++si) {
        const auto& s = gRuntimeSolids[size_t(si)];
        const float pad = s.boundR + SOLID_CELL_PAD;
        const int ix0 = std::clamp(int(floorf((s.cx - pad - GRID_X0) / cellW)), 0, GRID_X - 1);
        const int ix1 = std::clamp(int(floorf((s.cx + pad - GRID_X0) / cellW)), 0, GRID_X - 1);
        const int iz0 = std::clamp(int(floorf((s.cz - pad - GRID_Z0) / cellH)), 0, GRID_Z - 1);
        const int iz1 = std::clamp(int(floorf((s.cz + pad - GRID_Z0) / cellH)), 0, GRID_Z - 1);
        for (int iz = iz0; iz <= iz1; ++iz)
            for (int ix = ix0; ix <= ix1; ++ix)
                gRuntimeSolidCells[iz * GRID_X + ix].push_back(si);
    }
}

static float2 f2(float x, float z) { return simd_make_float2(x, z); }

static bool resolveObb(float& x, float& z, float radius, const CityGrid::SolidBox& s, float2& outN, float& outP);
// Fast squared distance from point p to segment (a, b) with parameter t in [0,1] (zero sqrtf in hot loops!)
static inline float segDist2T(float2 p, float2 a, float2 b, float& outT) {
    const float abx = b.x - a.x, abz = b.y - a.y;
    const float l2 = abx * abx + abz * abz;
    const float t = (l2 > 1e-6f) ? std::clamp(((p.x - a.x) * abx + (p.y - a.y) * abz) / l2, 0.f, 1.f) : 0.f;
    outT = t;
    const float dx = p.x - (a.x + abx * t), dz = p.y - (a.y + abz * t);
    return dx * dx + dz * dz;
}

// Smooth distance from point p to segment (a, b), returning closest point & parameter t in [0,1]
static float segDistT(float2 p, float2 a, float2 b, float2& outClosest, float& outT) {
    float2 ab = b - a;
    float l2 = simd_dot(ab, ab);
    outT = (l2 > 1e-6f) ? std::clamp(simd_dot(p - a, ab) / l2, 0.f, 1.f) : 0.f;
    outClosest = a + ab * outT;
    return simd_distance(p, outClosest);
}
static float segDist(float2 p, float2 a, float2 b, float2& outClosest) {
    float t;
    return segDistT(p, a, b, outClosest, t);
}

// Signed distance outside an oriented OpenZone rectangle (<= 0 inside, > 0 outside)
static float openZoneDist(float x, float z, const CityGrid::OpenZone& oz, float2* outClosest = nullptr) {
    const float dx = x - oz.cx, dz = z - oz.cz;
    const float lx = dx * oz.cs - dz * oz.sn;
    const float lz = dx * oz.sn + dz * oz.cs;
    const float rx = fabsf(lx) - oz.hx;
    const float rz = fabsf(lz) - oz.hz;
    if (outClosest) {
        const float clx = std::clamp(lx, -oz.hx, oz.hx);
        const float clz = std::clamp(lz, -oz.hz, oz.hz);
        *outClosest = f2(oz.cx + clx * oz.cs + clz * oz.sn,
                         oz.cz - clx * oz.sn + clz * oz.cs);
    }
    return (rx <= 0.f && rz <= 0.f) ? std::max(rx, rz) : hypotf(std::max(rx, 0.f), std::max(rz, 0.f));
}

CityGrid::CityGrid() {
    nodes.clear();
    edges.clear();
    openZones.clear();
    for (int i = 0; i < GRID_X * GRID_Z; i++) {
        cellEdges[i].clear();
        cellNodes[i].clear();
        cellStaticSolids[i].clear();
    }

    auto addNode = [&](float x, float z, float y, int zone, float radius = 8.6f) -> int {
        RoadNode n; n.x = x; n.z = z; n.y = y; n.zone = zone; n.radius = radius;
        int id = int(nodes.size());
        nodes.push_back(n);
        return id;
    };

    // Add straight or quadratic-bezier curved street edge between node a and node b
    auto addEdge = [&](int a, int b, int zone, float halfW, const char* name, bool seafront, bool raisedCurb, bool isMain, float bend = 0.f, int sub = 1) -> int {
        RoadEdge e;
        e.a = a; e.b = b; e.zone = zone; e.halfW = halfW; e.name = name;
        e.seafront = seafront; e.raisedCurb = raisedCurb; e.isMain = isMain;
        float2 pa = f2(nodes[size_t(a)].x, nodes[size_t(a)].z);
        float2 pb = f2(nodes[size_t(b)].x, nodes[size_t(b)].z);
        float2 ab = pb - pa;
        float L = std::max(1.f, simd_length(ab));
        float2 rt = f2(ab.y / L, -ab.x / L);
        float2 ctrl = (pa + pb) * .5f + rt * bend;
        int segs = std::max(1, sub);
        e.pts.reserve(size_t(segs + 1));
        e.cumLen.reserve(size_t(segs + 1));
        float acc = 0.f;
        for (int i = 0; i <= segs; i++) {
            float t = float(i) / float(segs);
            float u = 1.f - t;
            float2 pt = pa * (u * u) + ctrl * (2.f * u * t) + pb * (t * t);
            if (i > 0) acc += simd_distance(e.pts.back(), pt);
            e.pts.push_back(pt);
            e.cumLen.push_back(acc);
        }
        e.len = acc;
        int eid = int(edges.size());
        edges.push_back(std::move(e));
        nodes[size_t(a)].adj.push_back(eid);
        nodes[size_t(b)].adj.push_back(eid);
        return eid;
    };

    // ==================== ZONE 0: NICE — CÔTE D'AZUR (IGN-calibrated real Nice street plan & realistic node elevations!) ====================
    // 1. Curved Baie des Anges seafront (100% flat 5.8 m!): Fabron -> Magnan -> Negresco -> Palais Méd. -> Opéra -> Quai US -> Rauba-Capeù -> Port -> Cap de Nice
    const int nFabronSea  = addNode(-1120.f, -630.f,  5.8f, 0, 9.2f); // 0
    const int nMagnanSea  = addNode( -750.f, -528.f,  5.8f, 0, 9.2f); // 1
    const int nNegresco   = addNode( -395.f, -468.f,  5.8f, 0, 9.2f); // 2  (Hôtel Negresco)
    const int nPalaisMed  = addNode( -145.f, -440.f,  5.8f, 0, 9.2f); // 3  (Palais de la Méditerranée)
    const int nOperaSea   = addNode(   80.f, -425.f,  5.8f, 0, 9.6f); // 4  (Jardin Albert 1er / Opéra de Nice)
    const int nSaleyaSea  = addNode(  415.f, -432.f,  5.8f, 0, 9.2f); // 5  (Quai des États-Unis / Cours Saleya)
    const int nQuaiUS     = addNode(  655.f, -458.f,  5.8f, 0, 9.0f); // 6  (Les Ponchettes)
    const int nRaubaCapeu = addNode(  805.f, -545.f,  5.8f, 0, 9.2f); // 7  (#ILoveNICE cape around Colline du Château)
    const int nPortNice   = addNode(  955.f, -485.f,  5.8f, 0, 9.6f); // 8  (Port Lympia Sud / Bike Meet)
    const int nCapNice    = addNode( 1135.f, -515.f,  5.8f, 0, 9.4f); // 9  (Cap de Nice -> Basse Corniche M6098)

    // 2. First inland parallel (flat alluvial centre-ville: 5.8..6.4 m)
    const int nMassena    = addNode(  120.f, -305.f,  5.8f, 0, 12.f); // 10 (Place Masséna checkerboard plaza)
    const int nPalaisMedN = addNode( -165.f, -295.f,  5.9f, 0, 8.6f); // 11 (Rue de la Liberté / Rue Macé)
    const int nFrance     = addNode( -410.f, -315.f,  6.0f, 0, 8.6f); // 12 (Rue de France / Rue du Congrès)
    const int nGambettaS  = addNode( -730.f, -355.f,  6.2f, 0, 8.6f); // 13 (Bd Gambetta / Rue de France)
    const int nCalifornie = addNode(-1045.f, -445.f,  6.4f, 0, 8.6f); // 14 (Av. de la Californie / Fabron)
    const int nVieuxNice  = addNode(  445.f, -315.f,  6.0f, 0, 8.2f); // 15 (Cours Saleya / Sainte-Réparate)
    const int nGaribaldiS = addNode(  595.f, -215.f,  6.4f, 0, 8.4f); // 16 (Rue Pairolière / Vieux-Nice Est)

    // 3. Second inland parallel: Av. des Fleurs / Bd Victor Hugo / Av. Jean-Médecin / Promenade du Paillon / Garibaldi / Port Lympia U-Basin (5.8..8.5 m)
    const int nFleursW    = addNode( -995.f, -185.f,  8.5f, 0, 8.8f); // 17 (Av. des Fleurs / Voie Mathis Ouest — clean >34 deg junction!)
    const int nGambettaM  = addNode( -675.f, -135.f,  7.6f, 0, 8.6f); // 18 (Bd Gambetta / Bd Victor Hugo)
    const int nVictorHugo = addNode( -270.f,  -85.f,  7.4f, 0, 8.6f); // 19 (Carré d'Or / Quartier des Musiciens)
    const int nJeanMedM   = addNode(   55.f,  -80.f,  7.2f, 0, 9.2f); // 20 (Avenue Jean-Médecin)
    const int nPaillon    = addNode(  395.f, -165.f,  6.6f, 0, 8.8f); // 21 (Promenade du Paillon / Miroir d'Eau)
    const int nGaribaldi  = addNode(  645.f,  -25.f,  7.4f, 0, 9.4f); // 22 (Place Garibaldi)
    const int nPortNord   = addNode(  970.f, -155.f,  6.2f, 0, 9.0f); // 23 (Place de l'Île-de-Beauté / Notre-Dame-du-Port)
    const int nPortEast   = addNode( 1095.f, -365.f,  5.8f, 0, 8.8f); // 24 (Quai des Deux-Emmanuel — East quay of Port Lympia!)

    // 4. Third inland arterial: Signature IGN SW->ENE Voie Pierre Mathis (9.5..12.0 m gentle urban arterial!)
    const int nParcImp    = addNode( -595.f,  145.f, 12.0f, 0, 8.8f); // 25 (Parc Impérial / Voie Mathis Ouest — clean >31 deg junction!)
    const int nGareNice   = addNode( -245.f,  165.f, 11.5f, 0, 9.2f); // 26 (Gare de Nice-Ville / Avenue Thiers)
    const int nThiersJean = addNode(    0.f,  185.f, 11.0f, 0, 9.0f); // 27 (Carrefour Jean-Médecin / Voie Mathis)
    const int nCarabacel  = addNode(  370.f,  210.f, 11.5f, 0, 8.8f); // 28 (Bd Raimbaldi / Carabacel)
    const int nAcropolis  = addNode(  735.f,  225.f, 10.0f, 0, 9.2f); // 29 (Acropolis — merges straight into NNE Pénétrante du Paillon!)
    const int nRiquier    = addNode(  975.f,  155.f,  9.5f, 0, 8.8f); // 30 (Quartier Riquier — foot of Mont Boron)

    // 5. Northern Foothills & Vallée du Paillon (Valrose/Drag flat 14.5 m, real Cimiez hill 33 m, low Paillon valley 14.5 m!)
    const int nValrose    = addNode( -210.f,  405.f, 14.5f, 0, 9.0f); // 31 (Valrose — East end of 1000m Drag Strip)
    const int nLiberation = addNode(  -35.f,  425.f, 15.5f, 0, 9.0f); // 32 (Place de la Libération / Gare du Sud)
    const int nCimiez     = addNode(  310.f,  475.f, 33.0f, 0, 9.2f); // 33 (Colline de Cimiez — 7.8% climb up Bd de Cimiez!)
    const int nPasteur    = addNode(  815.f,  455.f, 14.5f, 0, 9.0f); // 34 (Pénétrante du Paillon / Pasteur — flat river valley!)

    // ---- Promenade des Anglais -> Quai des États-Unis -> Cap Rauba-Capeù -> Port Lympia -> Cap de Nice
    const int nOperaRue=addNode(112,-375,5.8f,0,8);
    const int nMarket=addNode(429,-378,5.8f,0,6);
    const int nCathedrale=addNode(424,-254,6.2f,0,7);
    const int eSea0 = addEdge(nFabronSea,  nMagnanSea,  0, 8.8f, "PROMENADE DES ANGLAIS", true,  true, true,  -10.f, 8);
    const int eSea1 = addEdge(nMagnanSea,  nNegresco,   0, 8.8f, "PROMENADE DES ANGLAIS", true,  true, true,   -8.f, 8);
    const int eSea2 = addEdge(nNegresco,   nPalaisMed,  0, 8.8f, "PROMENADE DES ANGLAIS", true,  true, true,   -5.f, 6);
    const int eSea3 = addEdge(nPalaisMed,  nOperaSea,   0, 8.8f, "PROMENADE DES ANGLAIS", true,  true, true,   -4.f, 6);
    const int eSea4 = addEdge(nOperaSea,   nSaleyaSea,  0, 8.6f, "QUAI DES ÉTATS-UNIS",   true,  true, true,   -3.f, 6);
    const int eSea5 = addEdge(nSaleyaSea,  nQuaiUS,     0, 8.4f, "QUAI DES ÉTATS-UNIS",   true,  true, true,   -3.f, 6);
    const int eSea6 = addEdge(nQuaiUS,     nRaubaCapeu, 0, 8.2f, "QUAI RAUBA-CAPEÙ",      true,  true, true,   14.f, 8);
    const int eSea7 = addEdge(nRaubaCapeu, nPortNice,   0, 8.2f, "QUAI LUNEL · PORT",     true,  true, true,   12.f, 8);
    const int eSea8 = addEdge(nPortNice,   nCapNice,    0, 8.2f, "QUAI DU PORT · CAP RIVIERA",true, true, true,   10.f, 6);

    // ---- Avenue Jean-Médecin (true NNW Nice spine)
    addEdge(nOperaSea,   nOperaRue,    0, 8.6f, "AVENUE DE VERDUN",      false, true, true,    0.f, 4);
    addEdge(nMassena,    nJeanMedM,   0, 8.6f, "AVENUE JEAN-MÉDECIN",   false, true, true,    0.f, 5);
    addEdge(nJeanMedM,   nThiersJean, 0, 8.6f, "AVENUE JEAN-MÉDECIN",   false, true, true,    0.f, 5);
    addEdge(nThiersJean, nLiberation, 0, 8.4f, "AVENUE MALAUSSÉNA",     false, true, true,    0.f, 5);

    // ---- Signature IGN NNE Paillon Corridor (Place Masséna -> Félix Faure -> Promenade du Paillon -> Place Garibaldi -> Acropolis -> Pasteur)
    addEdge(nMassena,    nPaillon,    0, 8.4f, "AVENUE FÉLIX FAURE",    false, true, true,   -6.f, 6);
    addEdge(nPaillon,    nGaribaldi,  0, 8.2f, "PROMENADE DU PAILLON",  false, true, true,   -5.f, 6);
    addEdge(nGaribaldi,  nAcropolis,  0, 8.4f, "PÉNÉTRANTE DU PAILLON", false, true, true,    0.f, 5);
    addEdge(nAcropolis,  nPasteur,    0, 8.4f, "PÉNÉTRANTE DU PAILLON", false, true, true,    0.f, 5);

    // ---- Vieux-Nice Triangle
    addEdge(nSaleyaSea,  nMarket,     0, 5.2f, "PASSAGE DU MARCHÉ",          false, true, false,   0.f, 4);
    addEdge(nVieuxNice,  nCathedrale,    0, 6.8f, "RUE DE LA PRÉFECTURE",  false, true, false,   0.f, 4);
    addEdge(nVieuxNice,  nGaribaldiS, 0, 6.8f, "RUE PAIROLIÈRE",        false, true, false,   0.f, 4);
    addEdge(nGaribaldiS, nGaribaldi,  0, 7.0f, "PLACE GARIBALDI",       false, true, false,   0.f, 4);

    // ---- Authentic U-Shaped Port Lympia Basin
    addEdge(nGaribaldi,  nPortNord,   0, 7.6f, "RUE CASSINI · PORT",    false, true, true,    6.f, 6);
    addEdge(nPortNice,   nPortNord,   0, 8.0f, "QUAI LUNEL · PORT",     false, true, true,    6.f, 6);
    addEdge(nPortNord,   nPortEast,   0, 8.0f, "QUAI DES DEUX-EMMANUEL",false, true, true,   -6.f, 6);
    addEdge(nPortEast,   nCapNice,    0, 8.0f, "BD FRANCK PILATTE · CAP",false,true, true,   -4.f, 5);
    addEdge(nRiquier,    nPortNord,   0, 7.8f, "BD STALINGRAD · PORT",  false, true, true,    0.f, 5);

    // ---- Parallel 1 (West / Carré d'Or): Av. de la Californie -> Rue de France -> Rue de la Liberté -> Place Masséna
    addEdge(nFabronSea,  nCalifornie, 0, 7.8f, "AV. DE LA CALIFORNIE",  false, true, true,    0.f, 5);
    addEdge(nCalifornie, nGambettaS,  0, 7.6f, "RUE DE FRANCE",         false, true, true,   -4.f, 5);
    addEdge(nGambettaS,  nFrance,     0, 7.6f, "RUE DE FRANCE",         false, true, true,   -3.f, 5);
    addEdge(nFrance,     nPalaisMedN, 0, 7.8f, "RUE DE LA LIBERTÉ",     false, true, true,    0.f, 5);
    addEdge(nPalaisMedN, nMassena,    0, 8.0f, "RUE DE LA LIBERTÉ",     false, true, true,    0.f, 5);

    // ---- Clean N-S Avenues crossing Carré d'Or & Quartier des Musiciens
    addEdge(nMagnanSea,  nGambettaS,  0, 7.8f, "BOULEVARD GAMBETTA",    false, true, true,    0.f, 4);
    addEdge(nGambettaS,  nGambettaM,  0, 7.8f, "BOULEVARD GAMBETTA",    false, true, true,    0.f, 4);
    addEdge(nGambettaM,  nParcImp,    0, 7.8f, "BOULEVARD GAMBETTA",    false, true, true,    0.f, 4);

    addEdge(nNegresco,   nFrance,     0, 7.4f, "RUE DU CONGRÈS",        false, true, false,   0.f, 4);
    addEdge(nFrance,     nVictorHugo, 0, 7.6f, "RUE DE LA BUFFA",       false, true, false,   0.f, 4);
    addEdge(nVictorHugo, nGareNice,   0, 7.6f, "BD TZAREWITCH · GARE",  false, true, false,   0.f, 4);
    addEdge(nGareNice,   nValrose,    0, 7.4f, "AV. DE VALROSE",        false, true, false,   0.f, 4);
    addEdge(nPalaisMed,  nPalaisMedN, 0, 7.4f, "RUE MACÉ · PALAIS MÉD.",false, true, false,   0.f, 4);

    // ---- Parallel 2: Av. des Fleurs -> Bd Victor Hugo -> Bd Dubouchage
    addEdge(nFleursW,    nGambettaM,  0, 7.6f, "AV. DES FLEURS",        false, true, false,   0.f, 5);
    addEdge(nGambettaM,  nVictorHugo, 0, 7.8f, "BD VICTOR HUGO",        false, true, true,    0.f, 5);
    addEdge(nVictorHugo, nJeanMedM,   0, 8.0f, "BD VICTOR HUGO",        false, true, true,    0.f, 5);
    addEdge(nJeanMedM,   nPaillon,    0, 7.6f, "BD DUBOUCHAGE",         false, true, true,    0.f, 5);

    // ---- Signature IGN SW->ENE Voie Pierre Mathis (clean >=32 deg junction angles everywhere!)
    addEdge(nCalifornie, nFleursW,    0, 8.4f, "VOIE PIERRE MATHIS",    false, true, true,   -6.f, 6);
    addEdge(nFleursW,    nParcImp,    0, 8.6f, "VOIE PIERRE MATHIS",    false, true, true,    0.f, 7);
    addEdge(nParcImp,    nGareNice,   0, 8.6f, "VOIE MATHIS · THIERS",  false, true, true,    0.f, 6);
    addEdge(nGareNice,   nThiersJean, 0, 8.6f, "VOIE MATHIS · GARE",    false, true, true,    0.f, 5);
    addEdge(nThiersJean, nCarabacel,  0, 8.6f, "VOIE MATHIS · RAIMBALDI",false,true, true,    0.f, 6);
    addEdge(nCarabacel,  nAcropolis,  0, 8.6f, "VOIE MATHIS · ACROPOLIS",false,true, true,    0.f, 6);
    addEdge(nAcropolis,  nRiquier,    0, 7.8f, "RUE BARLA · RIQUIER",   false, true, true,    0.f, 5);

    // ---- Colline de Cimiez, Libération & Northern Foothill Links
    addEdge(nParcImp,    nValrose,    0, 7.8f, "AV. SAINT-LAMBERT",     false, true, true,    0.f, 6);
    addEdge(nValrose,    nLiberation, 0, 8.2f, "BD JOSEPH GARNIER",     false, true, true,    0.f, 4);
    addEdge(nCarabacel,  nCimiez,     0, 8.0f, "BOULEVARD DE CIMIEZ",   false, true, true,    6.f, 6);
    addEdge(nLiberation, nCimiez,     0, 8.0f, "AV. DES ARÈNES · CIMIEZ",false,true, true,   -8.f, 6);
    addEdge(nCimiez,     nPasteur,    0, 8.0f, "DESCENTE DE CIMIEZ",    false, true, true,   -8.f, 7);
    addEdge(nPasteur,    nRiquier,    0, 8.0f, "BD DE RIQUIER · EST",   false, true, true,  -12.f, 6);

    // ---- ZONE INDUSTRIELLE / DOCKS DU PORT (flat water-level port industrial drift loop: 5.8..6.5 m!)
    const int nDocksW    = addNode( 1235.f, -310.f,  6.0f, 0, 9.6f);
    const int nDocksE    = addNode( 1385.f, -185.f,  6.5f, 0, 9.6f);
    const int nDocksN    = addNode( 1220.f,   15.f,  6.5f, 0, 9.4f);
    addEdge(nPortEast,   nDocksW,     0, 8.8f, "QUAI INDUSTRIEL · DOCKS",  false, true, true,  -10.f, 6);
    addEdge(nDocksW,     nDocksE,     0, 9.2f, "CIRCUIT DES DOCKS · DRIFT",false, true, true,   22.f, 8);
    addEdge(nDocksE,     nDocksN,     0, 9.0f, "BOUCLE DES ENTREPÔTS",     false, true, true,   18.f, 8);
    addEdge(nDocksN,     nPortNord,   0, 8.2f, "AVENUE DU PORT EST",       false, true, true,   -8.f, 6);

    // ---- MOYENNE CORNICHE (M6007) & LACETS DU MONT BORON (smooth scenic hillside climb: 9.5 -> 24 -> 38 -> 22.5 -> 6.5 m!)
    const int nBoronMid  = addNode( 1210.f,  235.f, 24.0f, 0, 8.6f);
    const int nBoronPeak = addNode( 1430.f,  155.f, 38.0f, 0, 8.6f);
    const int nBoronEast = addNode( 1515.f,  -55.f, 22.5f, 0, 8.6f);
    addEdge(nRiquier,    nBoronMid,   0, 7.6f, "MOYENNE CORNICHE · M6007", false, true, true,  -20.f, 8);
    addEdge(nBoronMid,   nBoronPeak,  0, 7.4f, "BELVÉDÈRE MONT ALBAN",     false, true, true,   26.f, 8);
    addEdge(nBoronPeak,  nBoronEast,  0, 7.4f, "LACETS DU MONT BORON",     false, true, true,  -22.f, 8);
    addEdge(nBoronEast,  nDocksE,     0, 7.8f, "DESCENTE MONT BORON",      false, true, true,   14.f, 7);

    // ---- DEDICATED 1000 M STRAIGHT DRAG STRIP (100% dead-flat 14.5 m across 1000.0 m!)
    const int nDragW = addNode(DRAG_X0, DRAG_Z, 14.5f, 0, 10.2f);
    dragEdgeIdx = addEdge(nDragW, nValrose, 0, 9.6f, "LIGNE DROITE · DRAG 1000M", false, true, true, 0.f, 10);
    addEdge(nFleursW, nDragW, 0, 8.0f, "AVENUE DE FABRON · OUEST", false, true, true, 16.f, 8);
    const int nSaleyaW=addNode(218,-372,5.8f,0,6);
    const int nSaleyaE=addNode(582,-394,5.8f,0,6);
    niceNodeCount = int(nodes.size());

    // ==================== ZONE 2: BAYVIEW VILLAGE (3x3 flat American roadside village: 5.8..7.5 m) ====================
    static const float vRowY[VZ] = {5.8f, 6.8f, 7.5f};
    int vNodes[VZ][VX];
    for (int r = 0; r < VZ; r++) {
        for (int c = 0; c < VX; c++) {
            vNodes[r][c] = addNode(vxAt[c], vzAt[r], vRowY[r], 2, 8.0f);
        }
    }
    static const char* const vzName[VZ] = {"ROUTE 99 MAIN ST", "MOTEL LANE", "PINEWOOD AVENUE"};
    static const char* const vxName[VX] = {"WEST VILLAGE RD", "STATION ROAD", "BAYVIEW EAST RD"};
    for (int r = 0; r < VZ; r++)
        for (int c = 0; c < VX - 1; c++)
            addEdge(vNodes[r][c], vNodes[r][c + 1], 2, vzHalf[r], vzName[r], r == 0, false, r == 0, 0.f, 4);
    for (int c = 0; c < VX; c++)
        for (int r = 0; r < VZ - 1; r++)
            addEdge(vNodes[r][c], vNodes[r + 1][c], 2, vxHalf[c], vxName[c], false, false, c == 1, 0.f, 4);

    // ==================== ZONE 1: BASSE CORNICHE (M6098) / ROUTE 99 (flat 5.8 m seafront link!) ====================
    hwyEdgeIdx = addEdge(nCapNice, vNodes[0][0], 1, HWY_HALF, "BASSE CORNICHE · M6098", true, false, true, -14.f, 16);

    // Cache exact monotonic seafront centerline polyline
    shorePts.clear();
    const int seaChain[10] = {eSea0, eSea1, eSea2, eSea3, eSea4, eSea5, eSea6, eSea7, eSea8, hwyEdgeIdx};
    for (int ci = 0; ci < 10; ci++) {
        const auto& pts = edges[size_t(seaChain[ci])].pts;
        for (size_t k = 0; k + 1 < pts.size(); k++) shorePts.push_back(pts[k]);
    }
    shorePts.push_back(edges[size_t(hwyEdgeIdx)].pts.back());

    // ==================== ZONE 3: AUTOROUTE NORD A8 (smooth 25..34 m elevated hillside motorway, all ramps <= 7.5%!) ====================
    const int nA8West    = addNode(-1210.f, 595.f, 25.0f, 3, 10.8f);
    const int nA8Center  = addNode(  310.f, 650.f, 34.0f, 3, 10.8f);
    const int nA8Pasteur = addNode(  875.f, 620.f, 27.0f, 3, 10.8f);
    const int nA8Aire    = addNode( 1460.f, 520.f, 25.0f, 3, 11.2f); // Aire Autoroute A8 · Gas Station
    const int nA8TunnelE = addNode( 2020.f, 260.f, 17.5f, 3, 10.8f); // East portal of Tunnel A8 -> descends smoothly into Bayview North
    a8Edges.clear();
    a8Edges.push_back(addEdge(nA8West,    nA8Center,    3, 10.2f, "AUTOROUTE A8 · RIVIERA NORD", false, false, true, -12.f, 14));
    a8Edges.push_back(addEdge(nA8Center,  nA8Pasteur,   3, 10.2f, "AUTOROUTE A8 · CIMIEZ",      false, false, true,  -6.f,  8));
    a8Edges.push_back(addEdge(nA8Pasteur, nA8Aire,      3, 10.2f, "AUTOROUTE A8 · VIADUC EST",  false, false, true, -10.f, 10));
    a8Edges.push_back(addEdge(nA8Aire,    nA8TunnelE,   3, 10.2f, "AUTOROUTE A8 · TUNNEL NORD", false, false, true,   0.f, 10));
    a8Edges.push_back(addEdge(nA8TunnelE, vNodes[2][1], 3,  9.6f, "SORTIE A8 · BAYVIEW NORD",   false, false, true, -14.f,  8));
    // Signal selected urban junctions only, away from the drag strip,
    // ramps and covered roads. Group both directions of the same axis.
    int offset=0;
    for(int id:{nMagnanSea,nNegresco,nPalaisMed,nGambettaS,nFrance,nGambettaM,nVictorHugo,nJeanMedM,nGareNice}){
        for(int edge:nodes[id].adj){
            auto& e=edges[edge];
            const float2 delta=e.pts.back()-e.pts.front();
            const int axis=fabsf(delta.x)>fabsf(delta.y)?0:1;
            (e.a==id?e.signalA:e.signalB)=2*offset+axis;
        }
        offset=(offset+1)%4;
    }

    // 3 Smooth Motorway Interchanges
    addEdge(nDragW,   nA8West,    3, 8.4f, "BRETELLE A8 · OUEST",   false, true, true,  0.f, 4);
    addEdge(nCimiez,  nA8Center,  3, 8.4f, "BRETELLE A8 · CIMIEZ",  false, true, true,  0.f, 4);
    addEdge(nPasteur, nA8Pasteur, 3, 8.4f, "BRETELLE A8 · PAILLON", false, true, true,  0.f, 4);

    // Keep established edge IDs for saved runs. Split the three cross streets
    // at real graph junctions, then complete the two sides of the old town.
    addEdge(nOperaRue,nMassena,0,7.2f,"AVENUE DE VERDUN",false,true,true,0,4);
    addEdge(nMarket,nVieuxNice,0,5.1f,"RUE LOUIS GASSIN",false,true,false,0,3);
    addEdge(nCathedrale,nPaillon,0,6.8f,"TRAVERSE DE LA BOURGADE",false,true,false,0,4);
    addEdge(nOperaRue,nSaleyaW,0,5.4f,"RUE SAINT-FRANÇOIS DE PAULE",false,false,false,2,4);
    addEdge(nSaleyaW,nMarket,0,4.8f,"COURS SALEYA",false,false,false,-3,8);
    addEdge(nMarket,nSaleyaE,0,4.8f,"COURS SALEYA",false,false,false,-2,6);
    addEdge(nSaleyaE,nQuaiUS,0,5.2f,"RUE DES PONCHETTES",false,true,false,-3,5);
    addEdge(nMassena,nCathedrale,0,6.3f,"BOULEVARD JEAN JAURÈS",false,true,true,39,10);
    addEdge(nCathedrale,nGaribaldiS,0,6.3f,"BOULEVARD JEAN JAURÈS",false,true,true,-24,6);

    // ==================== DRIVABLE OPEN PLAZAS & GAS STATION FORECOURTS (100% accessible by bike!) ====================
    openZones.push_back(makeOpen(MASSENA_X, MASSENA_Z, MASSENA_HX, MASSENA_HZ, 0.f, 5.8f));   // Place Masséna plaza
    openZones.push_back(makeOpen(-568.f, -474.f, 22.f, 22.f, -0.165f, 5.8f));                 // Station Promenade · Ouest forecourt & driveway!
    openZones.push_back(makeOpen(1460.f,  504.f, 24.f, 20.f,  3.14159f, 25.0f));              // Aire Autoroute A8 · Nord service bay & pumps!
    openZones.push_back(makeOpen(2290.f, -464.f, 22.f, 22.f,  0.f, 5.8f));                    // Route 99 Gas & Garage (Bayview Village) forecourt!
    openZones.push_back(makeOpen( 938.f, -496.f, 22.f, 18.f,  0.12f, 5.8f));                  // Port d'Azuria Bike Meet waterfront pad!

    // ==================== POPULATE O(1) SPATIAL ACCELERATION GRID FOR ROAD-CARVED ELEVATION ====================
    const float cellW = (GRID_X1 - GRID_X0) / float(GRID_X);
    const float cellH = (GRID_Z1 - GRID_Z0) / float(GRID_Z);
    for (int ei = 0; ei < int(edges.size()); ei++) {
        auto& e = edges[size_t(ei)];
        float x0 = 1e9f, x1 = -1e9f, z0 = 1e9f, z1 = -1e9f;
        for (const auto& pt : e.pts) {
            x0 = std::min(x0, pt.x); x1 = std::max(x1, pt.x);
            z0 = std::min(z0, pt.y); z1 = std::max(z1, pt.y);
        }
        e.minX = x0; e.maxX = x1; e.minZ = z0; e.maxZ = z1;
        const float pad = e.halfW + 46.f;
        int ix0 = std::clamp(int(floorf((x0 - pad - GRID_X0) / cellW)), 0, GRID_X - 1);
        int ix1 = std::clamp(int(floorf((x1 + pad - GRID_X0) / cellW)), 0, GRID_X - 1);
        int iz0 = std::clamp(int(floorf((z0 - pad - GRID_Z0) / cellH)), 0, GRID_Z - 1);
        int iz1 = std::clamp(int(floorf((z1 + pad - GRID_Z0) / cellH)), 0, GRID_Z - 1);
        for (int iz = iz0; iz <= iz1; iz++)
            for (int ix = ix0; ix <= ix1; ix++)
                cellEdges[iz * GRID_X + ix].push_back(ei);
    }
    for (int ni = 0; ni < int(nodes.size()); ni++) {
        const auto& n = nodes[size_t(ni)];
        const float pad = n.radius + 46.f;
        int ix0 = std::clamp(int(floorf((n.x - pad - GRID_X0) / cellW)), 0, GRID_X - 1);
        int ix1 = std::clamp(int(floorf((n.x + pad - GRID_X0) / cellW)), 0, GRID_X - 1);
        int iz0 = std::clamp(int(floorf((n.z - pad - GRID_Z0) / cellH)), 0, GRID_Z - 1);
        int iz1 = std::clamp(int(floorf((n.z + pad - GRID_Z0) / cellH)), 0, GRID_Z - 1);
        for (int iz = iz0; iz <= iz1; iz++)
            for (int ix = ix0; ix <= ix1; ix++)
                cellNodes[iz * GRID_X + ix].push_back(ni);
    }

    // ==================== DETERMINISTIC SOLID 2D OBBs FOR LANDMARKS, GAS STATIONS & VILLAGE BUILDINGS ====================
    staticSolids.clear();
    auto addBox = [&](float cx, float cz, float hx, float hz, float yaw = 0.f) {
        staticSolids.push_back(makeSolid(cx, cz, hx, hz, yaw));
    };
    // 1. Place Masséna 7 Jaume Plensa tall statue masts
    {
        const float mx = MASSENA_X, mz = MASSENA_Z;
        static const float PLENSA[7][2] = {
            {mx - 26.f, mz - 14.f}, {mx - 18.f, mz - 18.f}, {mx + 14.f, mz - 18.f},
            {mx + 28.f, mz - 12.f}, {mx + 35.f, mz + 5.f}, {mx - 26.f, mz + 14.f}, {mx + 8.f, mz + 21.f}
        };
        for (int k = 0; k < 7; k++) addBox(PLENSA[k][0], PLENSA[k][1], 0.65f, 0.65f, 0.f);
    }
    // 2. Iconic Nice Monuments: Fontaine du Soleil, Grande Roue base, Arc de Venet, Sainte-Réparate & Tour Saint-François
    addBox(152.f, -346.f, 5.8f, 5.8f, 0.f);
    addBox(  8.f, -365.f, 4.5f, 9.5f, 0.f);
    addBox( 62.f, -408.f, 2.2f, 2.2f, 0.f);
    addBox(495.f, -335.f, 11.f, 13.f, 0.f);
    addBox(525.f, -245.f,  4.8f, 4.8f, 0.f);
    // 3. Azuria Bay 2 Gas Stations (boutique building + 2 pump islands solid; wide 6 m center & side lanes 100% drivable!)
    auto addGasSolids = [&](float gx, float gz, float yw) {
        float rtx = cosf(yw), rtz = -sinf(yw), fwx = sinf(yw), fwz = cosf(yw);
        addBox(gx + fwx * 8.2f, gz + fwz * 8.2f, 10.2f, 4.0f, yw);
        for (float isl : {-3.8f, 3.8f})
            addBox(gx - fwx * 2.0f + rtx * isl, gz - fwz * 2.0f + rtz * isl, 0.85f, 3.2f, yw);
    };
    addGasSolids(-568.f, -464.f, -0.165f);     // Station Promenade · Ouest (Magnan)
    addGasSolids(1460.f,  496.f,  3.14159f);   // Aire Autoroute A8 · Nord
    // 4. Docks Industrial Warehouses (3 solid corrugated halls)
    addBox(1290.f, -105.f, 17.2f, 10.2f,  0.20f);
    addBox(1140.f, -185.f, 17.2f, 10.2f, -0.10f);
    addBox(1330.f, -315.f, 17.2f, 10.2f,  0.35f);
    // 5. Bayview Village Landmark Buildings (Route 99 Gas & Garage, Bayview Motel & L-Wing, Route 99 Diner)
    addBox(2290.f, -443.5f, 12.2f, 5.0f, 0.f);
    for (float isl : {-4.2f, 4.2f}) addBox(2290.f + isl, -456.5f, 0.90f, 3.4f, 0.f);
    addBox(2595.f, -442.5f, 18.2f, 4.8f, 0.f);
    addBox(2608.5f, -457.5f, 4.8f, 10.2f, 0.f);
    addBox(2395.f, -445.0f,  9.7f,  4.5f, 0.f);
    for (int si = 0; si < int(staticSolids.size()); si++) {
        const auto& s = staticSolids[size_t(si)];
        const float pad = s.boundR + SOLID_CELL_PAD;
        int ix0 = std::clamp(int(floorf((s.cx - pad - GRID_X0) / cellW)), 0, GRID_X - 1);
        int ix1 = std::clamp(int(floorf((s.cx + pad - GRID_X0) / cellW)), 0, GRID_X - 1);
        int iz0 = std::clamp(int(floorf((s.cz - pad - GRID_Z0) / cellH)), 0, GRID_Z - 1);
        int iz1 = std::clamp(int(floorf((s.cz + pad - GRID_Z0) / cellH)), 0, GRID_Z - 1);
        for (int iz = iz0; iz <= iz1; iz++)
            for (int ix = ix0; ix <= ix1; ix++)
                cellStaticSolids[iz * GRID_X + ix].push_back(si);
    }
}

static float smoothstep_clamp(float t) { t = std::clamp(t, 0.f, 1.f); return t * t * (3.f - 2.f * t); }

// Curved Mediterranean Baie des Anges sea-wall edge Z(x)
float CityGrid::shoreZ(float x) const {
    if (real) { float z = -1500.f; while (z < 1700.f && real->height(x, z) < 0.f) z += 6.f; return z; }
    if (shorePts.size() < 2) return -480.f;
    if (x <= shorePts.front().x) {
        return shorePts.front().y - 22.0f - 0.28f * (shorePts.front().x - x);
    }
    if (x >= shorePts.back().x) {
        return shorePts.back().y - 22.0f;
    }
    size_t lo = 0, hi = shorePts.size() - 1;
    while (hi - lo > 1) {
        size_t mid = (lo + hi) >> 1;
        if (shorePts[mid].x <= x) lo = mid;
        else hi = mid;
    }
    float x0 = shorePts[lo].x, z0 = shorePts[lo].y;
    float x1 = shorePts[hi].x, z1 = shorePts[hi].y;
    float t = (x - x0) / std::max(1e-4f, x1 - x0);
    return lerpf(z0, z1, t) - 22.0f;
}

float CityGrid::distFromOpenZone(float x, float z, float* outY, float2* outClosest) const {
    if (real) return 1e9f;
    float best = 1e9f;
    float bestY = 5.8f;
    float2 bestCl = f2(x, z);
    for (const auto& oz : openZones) {
        if (fabsf(x - oz.cx) > oz.boundR + best && fabsf(z - oz.cz) > oz.boundR + best) continue;
        float2 cl;
        float d = openZoneDist(x, z, oz, outClosest ? &cl : nullptr);
        if (d < best) {
            best = d;
            bestY = oz.y;
            if (outClosest) bestCl = cl;
        }
    }
    if (outY) *outY = bestY;
    if (outClosest) *outClosest = bestCl;
    return best;
}

float CityGrid::elevation(float x, float z) const {
    if (real) return real->height(x, z);
    const float sh = shoreZ(x);
    const float inland = z - sh;
    // 1. Mediterranean Sea floor -> gentle pebble beach -> stone sea-wall -> flat Promenade terrace (5.8 m)
    if (inland < -44.f) return -9.5f;
    if (inland < -22.f) return lerpf(-9.5f, -0.2f, smoothstep_clamp((inland + 44.f) / 22.f));
    if (inland < -4.5f) return lerpf(-0.2f,  1.5f, smoothstep_clamp((inland + 22.f) / 17.5f));
    if (inland <  0.0f) return lerpf( 1.5f,  5.8f, smoothstep_clamp((inland + 4.5f) / 4.5f));

    // 2. Natural IGN Nice Topographic Hills (Château, Mont Boron/Alban, Cimiez, Fabron/Baumettes, Mont Gros Pre-Alps)
    const float seaFlat = sstep(36.f, 125.f, inland);
    float2 pt = f2(x, z), cl;
    static const float2 PAILLON[5] = {
        {120.f, -305.f}, {645.f, -25.f}, {735.f, 225.f}, {815.f, 455.f}, {910.f, 760.f}
    };
    float dPaillon = 1e9f;
    for (int k = 0; k < 4; k++) dPaillon = std::min(dPaillon, segDist(pt, PAILLON[k], PAILLON[k + 1], cl));
    const float paillonCut = sstep(78.f, 230.f, dPaillon);

    const float plainSlope = 9.5f * sstep(-140.f, 520.f, z) * sstep(1620.f, 1260.f, fabsf(x));

    // Colline du Château (IGN 92 m -> 65.8 m rocky headland between Vieux-Nice & Port Lympia)
    const float chx = (x - CHATEAU_X) / 76.f, chz = (z - CHATEAU_Z) / 66.f;
    const float chR2 = chx * chx + chz * chz;
    const float chateau = 60.f * expf(-chR2 * chR2 * 1.15f - chR2 * 0.72f) * sstep(-448.f, -408.f, z) * sstep(888.f, 828.f, x);

    // Mont Boron & Mont Alban Coastal Ridge (IGN 192–222 m -> ~118 m wooded headland East of Port Lympia!)
    const float mbSpineX = 1410.f + 0.16f * std::clamp(z, -350.f, 450.f);
    const float mbx = (x - mbSpineX) / 260.f;
    const float mbz = (z - 55.f) / 365.f;
    const float mbMask = sstep(1060.f, 1265.f, x) * sstep(2080.f, 1680.f, x) * seaFlat * paillonCut;
    const float montBoron = (98.f + 26.f * ridge(x * .0024f + 1.3f, z * .0024f - 0.8f, 4))
                          * expf(-(mbx * mbx * 1.10f + mbz * mbz * 0.82f)) * mbMask;

    // Colline de Cimiez (IGN 110–135 m -> ~69 m rounded hill North of Carabacel & West of Vallée du Paillon!)
    const float cmx = (x - 315.f) / 265.f, cmz = (z - 505.f) / 185.f;
    const float cimiez = 56.f * expf(-(cmx * cmx + cmz * cmz) * 0.88f) * sstep(185.f, 395.f, z) * paillonCut;

    // Western Terraced Hills (IGN Fabron / La Lanterne / Baumettes / La Madeleine, ~78+ m)
    const float magnanCrease = 1.f - 0.42f * expf(-((x + 740.f) * (x + 740.f)) / (115.f * 115.f));
    const float westRise = sstep(-590.f, -1040.f, x) * sstep(70.f, 260.f, inland) * magnanCrease;
    const float westHills = westRise * (56.f + 68.f * ridge((x + 420.f) * .0020f, (z + 180.f) * .0020f, 5));

    // Northern Pre-Alps Amphitheater (Mont Gros, Rimiez, Mont Chauve) + Eastern Corniche hills + Bayview pine hills
    const float northBackdrop = sstep(520.f, 1280.f, z) * sstep(18.f, 140.f, inland)
                              * (68.f + 165.f * ridge((x + 1053.6f) * .0013f, (z - 570.4f) * .0013f, 6));
    const float eastBackdrop = sstep(1450.f, 1850.f, x) * sstep(2250.f, 1950.f, x) * sstep(70.f, 260.f, inland)
                             * (46.f + 95.f * ridge(x * .0018f, z * .0018f, 5));
    const float vx = (x - 2460.f) / 520.f, vz = (z + 180.f) / 420.f;
    const float vHill = 4.0f * expf(-(vx * vx + vz * vz) * .90f) * sstep(-440.f, -340.f, z);
    const float vilNorth = sstep(2050.f, 2320.f, x) * sstep(95.f, 560.f, z)
                         * (32.f + 110.f * ridge(x * .0015f, z * .0015f, 5));

    float natY = 5.8f + plainSlope + chateau + montBoron + cimiez + westHills + northBackdrop + eastBackdrop + vHill + vilNorth;

    // A second, higher spine beyond the entire road grid. Cut a valley
    // between the two ranges and warp the crest so it breaks up in silhouette.
    if(z>GRID_Z1+50.f){
        const float warp=vnoise(x*.0014f+51.f,z*.0017f)*250.f;
        const float spine=1.f-sstep(140.f,1090.f,fabsf(z-2160.f-warp));
        const float high=ridge((x+warp)*.00165f,(z-x*.25f)*.0023f,5);
        const float fold=ridge(x*.004f,(z+warp)*.0012f,3);
        const float peaks=82.f+spine*(110.f+232.f*high+55.f*fold)+30.f*fold;
        natY=lerpf(natY,std::min(peaks,485.f),sstep(1000.f,1610.f,z));
        return natY;
    }

    // 3. Exact Road-Carved Elevation Blending via O(1) 128x64 Spatial Cell Grid!
    //    GUARANTEES 0.0 deg lateral tilt and <=9% longitudinal slope on EVERY single street, plaza & gas forecourt,
    //    while carving realistic terraced Riviera embankments (10..20 m) right up into the towering IGN Nice hills!
    const float cellW = (GRID_X1 - GRID_X0) / float(GRID_X);
    const float cellH = (GRID_Z1 - GRID_Z0) / float(GRID_Z);
    const int ix = int(floorf((x - GRID_X0) / cellW));
    const int iz = int(floorf((z - GRID_Z0) / cellH));

    float minD = 1e9f;
    float wSum = 0.f, ySum = 0.f;

    // Include open plazas & gas station forecourts
    for (const auto& oz : openZones) {
        if (fabsf(x - oz.cx) > oz.boundR + 40.f || fabsf(z - oz.cz) > oz.boundR + 40.f) continue;
        float d = openZoneDist(x, z, oz);
        if (d < 40.f) {
            minD = std::min(minD, d);
            float dn = std::max(0.f, d);
            float w = 1.f / ((dn + 2.5f) * (dn + 2.5f) * (dn + 2.5f));
            wSum += w;
            ySum += w * oz.y;
        }
    }

    if (ix >= 0 && ix < GRID_X && iz >= 0 && iz < GRID_Z) {
        const auto& list = cellEdges[iz * GRID_X + ix];
        for (int ei : list) {
            const RoadEdge& e = edges[size_t(ei)];
            const float reach = e.halfW + 42.f;
            if (x < e.minX - reach || x > e.maxX + reach || z < e.minZ - reach || z > e.maxZ + reach) continue;
            float bestD2 = reach * reach;
            float bestS = 0.f;
            bool hit = false;
            for (size_t k = 0; k + 1 < e.pts.size(); k++) {
                float tSeg = 0.f;
                float d2 = segDist2T(pt, e.pts[k], e.pts[k + 1], tSeg);
                if (d2 < bestD2) {
                    bestD2 = d2;
                    bestS = lerpf(e.cumLen[k], e.cumLen[k + 1], tSeg);
                    hit = true;
                }
            }
            if (!hit) continue;
            const float dPast = sqrtf(bestD2) - e.halfW;
            if (dPast < 42.f) {
                minD = std::min(minD, dPast);
                const float u = std::clamp(bestS / std::max(1e-3f, e.len), 0.f, 1.f);
                // Smooth cubic ease along road length so vertical grade transitions at nodes stay velvety smooth
                const float su = u * u * (3.f - 2.f * u);
                const float eY = lerpf(nodes[size_t(e.a)].y, nodes[size_t(e.b)].y, lerpf(u, su, 0.35f));
                const float dn = std::max(0.f, dPast);
                const float w = 1.f / ((dn + 2.2f) * (dn + 2.2f) * (dn + 2.2f));
                wSum += w;
                ySum += w * eY;
            }
        }
    }

    if (wSum <= 0.f || minD >= 36.f) return natY;
    const float roadY = ySum / wSum;
    const float flatPad = 4.2f; // full roadway + sidewalk apron stays 100% level (0.0 deg lateral tilt!)
    if (minD <= flatPad) return roadY;
    const float blendW = std::clamp(10.f + 0.16f * fabsf(natY - roadY), 10.f, 20.f);
    const float k = sstep(flatPad, flatPad + blendW, minD);
    return lerpf(roadY, natY, k);
}

// Exact nearest-segment distances for one square of the height map.
// A segment farther than best + 2 * radius at the centre cannot win
// anywhere inside: both distances can change by at most radius.
void CityGrid::streetDistances(float x0,float z0,float step,int size,float* out,int stride) const {
    if(real){                             // distance to the tarmac, shifted so that the shaders find the edge where they expect it
        for(int z=0;z<size;++z) for(int x=0;x<size;++x){
            const float px=x0+step*x, pz=z0+step*z, d=real->tarmac(px,pz);
            out[z*stride+x]=std::max(0.f,d<40.f?4.6f+d:900.f);
        }
        return;
    }
    const float half=(size-1)*step*.5f;
    const float2 centre=f2(x0+half,z0+half);
    const float margin=2.f*sqrtf(2.f)*half+.01f;
    struct Segment { float2 a,b; float distance; };
    std::vector<Segment> nearby;
    float best=1e9f;
    float2 cl;
    for(const auto& e:edges){
        for(size_t k=1;k<e.pts.size();++k){
            const auto a=e.pts[k-1], b=e.pts[k];
            const float d=segDist(centre,a,b,cl);
            best=std::min(best,d);
            if(d<=best+margin) nearby.push_back({a,b,d});
        }
    }
    nearby.erase(std::remove_if(nearby.begin(),nearby.end(),[&](const Segment& s){
        return s.distance>best+margin;
    }),nearby.end());
    for(int z=0;z<size;++z) for(int x=0;x<size;++x){
        const auto point=f2(x0+step*x,z0+step*z);
        float d=1e9f;
        for(const auto& s:nearby) d=std::min(d,segDist(point,s.a,s.b,cl));
        out[z*stride+x]=d;
    }
}

float CityGrid::distToStreet(float x, float z, float* outHalf, int* outEdge, int* outZone, float2* outClosest) const {
    if (real) {
        int e = 0; const float d = real->street(x, z, &e, outClosest);
        if (outHalf) *outHalf = edges[size_t(e)].halfW;
        if (outEdge) *outEdge = e;
        if (outZone) *outZone = edges[size_t(e)].zone;
        return d;
    }
    const float2 p = f2(x, z);
    float best = 1e9f;
    float bHalf = 7.8f;
    int bEdge = 0;
    int bZone = 0;
    float2 bClosest = p;

    auto testEdge = [&](int ei) {
        const RoadEdge& e = edges[size_t(ei)];
        if (x < e.minX - best || x > e.maxX + best || z < e.minZ - best || z > e.maxZ + best) return;
        for (size_t k = 0; k + 1 < e.pts.size(); k++) {
            float2 cl;
            float d = segDist(p, e.pts[k], e.pts[k + 1], cl);
            if (d < best) {
                best = d; bHalf = e.halfW; bEdge = ei; bZone = e.zone; bClosest = cl;
            }
        }
    };

    // Fast exact spatial lookup: every edge within (halfW + 46 m) of any point in this cell
    // is already registered in cellEdges[] in increasing edge-index order.
    const float cellW = (GRID_X1 - GRID_X0) / float(GRID_X);
    const float cellH = (GRID_Z1 - GRID_Z0) / float(GRID_Z);
    const int ix = int(floorf((x - GRID_X0) / cellW));
    const int iz = int(floorf((z - GRID_Z0) / cellH));
    bool exact = false;
    if (ix >= 0 && ix < GRID_X && iz >= 0 && iz < GRID_Z) {
        const auto& list = cellEdges[iz * GRID_X + ix];
        for (int ei : list) testEdge(ei);
        if (best <= 46.f) exact = true;
    }
    if (!exact) {
        best = 1e9f; bHalf = 7.8f; bEdge = 0; bZone = 0; bClosest = p;
        for (int ei = 0; ei < int(edges.size()); ei++) testEdge(ei);
    }
    if (outHalf) *outHalf = bHalf;
    if (outEdge) *outEdge = bEdge;
    if (outZone) *outZone = bZone;
    if (outClosest) *outClosest = bClosest;
    return best;
}

float CityGrid::distFromAsphalt(float x, float z) const {
    if (real) {
        const float d = real->tarmac(x, z);
        if (d <= 0.f || real->ground(x, z) != NiceMap::PAVED) return d;
        int e = 0; const float s = real->street(x, z, &e, nullptr);
        return edges[size_t(e)].pedestrian ? std::min(d, s - edges[size_t(e)].halfW) : d;
    }
    float best = std::min(distFromOpenZone(x, z), 50.f);
    if (best <= 0.f) return best;

    const float2 p = f2(x, z);
    const float cellW = (GRID_X1 - GRID_X0) / float(GRID_X);
    const float cellH = (GRID_Z1 - GRID_Z0) / float(GRID_Z);
    const int ix = int(floorf((x - GRID_X0) / cellW));
    const int iz = int(floorf((z - GRID_Z0) / cellH));
    if (ix < 0 || ix >= GRID_X || iz < 0 || iz >= GRID_Z) return std::min(best, 50.f);
    const auto& list = cellEdges[iz * GRID_X + ix];
    if (list.empty()) return std::min(best, 50.f);

    for (int ei : list) {
        const auto& e = edges[size_t(ei)];
        const float reach = best + e.halfW;
        if (x < e.minX - reach || x > e.maxX + reach || z < e.minZ - reach || z > e.maxZ + reach) continue;
        float bestD2 = reach * reach;
        bool hit = false;
        for (size_t k = 0; k + 1 < e.pts.size(); k++) {
            float tSeg;
            float d2 = segDist2T(p, e.pts[k], e.pts[k + 1], tSeg);
            if (d2 < bestD2) { bestD2 = d2; hit = true; }
        }
        if (hit) {
            float d = sqrtf(bestD2) - e.halfW;
            if (d < best) best = d;
        }
    }
    return best;
}

void CityGrid::villageBlockBounds(int col, int row, float& x0, float& x1, float& z0, float& z1, float extraInset) const {
    x0 = vxAt[col]     + vxHalf[col]     + WALK + extraInset;
    x1 = vxAt[col + 1] - vxHalf[col + 1] - WALK - extraInset;
    z0 = vzAt[row]     + vzHalf[row]     + WALK + extraInset;
    z1 = vzAt[row + 1] - vzHalf[row + 1] - WALK - extraInset;
}

static bool resolveObb(float& x, float& z, float radius, const CityGrid::SolidBox& s, float2& outN, float& outP) {
    const float dx = x - s.cx, dz = z - s.cz;
    const float reach = s.boundR + radius;
    if (fabsf(dx) > reach || fabsf(dz) > reach) return false;
    const float lx = dx * s.cs - dz * s.sn;
    const float lz = dx * s.sn + dz * s.cs;
    const float clx = std::clamp(lx, -s.hx, s.hx);
    const float clz = std::clamp(lz, -s.hz, s.hz);
    const float rx = lx - clx, rz = lz - clz;
    const float d2 = rx * rx + rz * rz;
    if (d2 >= radius * radius) return false;

    float nlx = 0.f, nlz = 0.f, pen = 0.f;
    if (d2 > 1e-8f) {
        float d = sqrtf(d2);
        pen = radius - d;
        nlx = rx / d;
        nlz = rz / d;
    } else {
        float px = s.hx - fabsf(lx);
        float pz = s.hz - fabsf(lz);
        if (px < pz) { pen = px + radius; nlx = (lx >= 0.f) ? 1.f : -1.f; }
        else         { pen = pz + radius; nlz = (lz >= 0.f) ? 1.f : -1.f; }
    }
    const float nx =  nlx * s.cs + nlz * s.sn;
    const float nz = -nlx * s.sn + nlz * s.cs;
    x += nx * pen;
    z += nz * pen;
    outN = f2(nx, nz);
    outP = pen;
    return true;
}

bool CityGrid::collide(float& x, float& z, float radius, float2& outNormal, float& outPen) const {
    if (real) {
        outNormal = f2(0.f, 0.f); outPen = 0.f;
        bool hit = real->collide(x, z, radius, outNormal, outPen);
        for (const auto* list : {&staticSolids, &parapets}) for (const auto& s : *list) {
            float2 n; float pen = 0.f;
            if (resolveObb(x, z, radius, s, n, pen)) { if (!hit || pen > outPen) { outNormal = n; outPen = pen; } hit = true; }
        }
        return hit;
    }
    outNormal = f2(0.f, 0.f);
    outPen = 0.f;
    bool hit = false;
    const float cellW = (GRID_X1 - GRID_X0) / float(GRID_X);
    const float cellH = (GRID_Z1 - GRID_Z0) / float(GRID_Z);

    // A. Street corridor + ALL openZones (Place Masséna, all 3 Gas Station forecourts & Port Bike Meet pad!)
    float2 ozCl;
    const float dOz = distFromOpenZone(x, z, nullptr, &ozCl);
    if (dOz > -radius) {
        const float2 p = f2(x, z);
        float bestExcess = dOz + radius;
        float2 bestAnchor = ozCl;
        float bestLimit = 0.f;
        const float walkLim = WALK - 0.35f;

        auto testEdge = [&](int ei) {
            const auto& e = edges[size_t(ei)];
            const float corridor = e.halfW + walkLim;
            const float reach = bestExcess + corridor - radius;
            if (x < e.minX - reach || x > e.maxX + reach || z < e.minZ - reach || z > e.maxZ + reach) return;
            for (size_t k = 0; k + 1 < e.pts.size(); k++) {
                float2 cl;
                float d = segDist(p, e.pts[k], e.pts[k + 1], cl);
                float excess = d - (corridor - radius);
                if (excess < bestExcess) {
                    bestExcess = excess;
                    bestAnchor = cl;
                    bestLimit = corridor - radius;
                }
            }
        };
        auto testNode = [&](int ni) {
            const auto& n = nodes[size_t(ni)];
            const float corridor = n.radius + (walkLim - 0.45f);
            const float reach = bestExcess + corridor - radius;
            if (fabsf(x - n.x) > reach || fabsf(z - n.z) > reach) return;
            float2 np = f2(n.x, n.z);
            float d = simd_distance(p, np);
            float excess = d - (corridor - radius);
            if (excess < bestExcess) {
                bestExcess = excess;
                bestAnchor = np;
                bestLimit = corridor - radius;
            }
        };

        // Fast exact spatial lookup: every edge within (halfW + 46 m) and every node within (radius + 46 m)
        // is indexed in cellEdges[] / cellNodes[]. When bestExcess <= 40 - radius, no non-cell element can beat it.
        const int ix = int(floorf((x - GRID_X0) / cellW));
        const int iz = int(floorf((z - GRID_Z0) / cellH));
        bool exact = false;
        if (ix >= 0 && ix < GRID_X && iz >= 0 && iz < GRID_Z) {
            const int ci = iz * GRID_X + ix;
            for (int ei : cellEdges[ci]) testEdge(ei);
            for (int ni : cellNodes[ci]) testNode(ni);
            if (bestExcess <= 40.f - radius) exact = true;
        }
        if (!exact) {
            bestExcess = dOz + radius; bestAnchor = ozCl; bestLimit = 0.f;
            for (int ei = 0; ei < int(edges.size()); ei++) testEdge(ei);
            for (int ni = 0; ni < int(nodes.size()); ni++) testNode(ni);
        }

        if (bestExcess > 0.f) {
            // The nearest point in the full plaza may still be the bike's
            // current position. Project its centre into the radius-inset plaza.
            if(bestLimit==0.f){
                float best=1e9f;
                for(auto zone:openZones){
                    zone.hx=std::max(0.f,zone.hx-radius);
                    zone.hz=std::max(0.f,zone.hz-radius);
                    float2 safe;
                    float d=openZoneDist(x,z,zone,&safe);
                    if(d<best){ best=d; bestAnchor=safe; }
                }
                bestExcess=best;
            }
            float2 toCenter = bestAnchor - p;
            float len = simd_length(toCenter);
            float2 nrm = (len > 1e-5f) ? (toCenter / len) : f2(0.f, 1.f);
            x = bestAnchor.x - nrm.x * bestLimit;
            z = bestAnchor.y - nrm.y * bestLimit;
            outNormal = nrm;
            outPen = bestExcess;
            hit = true;
        }
    }

    // B. Exact 2D OBB solid collision against all static landmarks, gas buildings/pumps & runtime 3D buildings!
    auto testBox = [&](const SolidBox& s) {
        float2 bn; float pen = 0.f;
        if (resolveObb(x, z, radius, s, bn, pen)) {
            if (!hit || pen > outPen) { outNormal = bn; outPen = pen; }
            hit = true;
        }
    };
    const bool useGridSolids = (radius <= SOLID_CELL_PAD);
    for (int pass = 0; pass < 2; pass++) {
        bool anyBefore = hit;
        const int ix = int(floorf((x - GRID_X0) / cellW));
        const int iz = int(floorf((z - GRID_Z0) / cellH));
        const bool inGrid = useGridSolids && ix >= 0 && ix < GRID_X && iz >= 0 && iz < GRID_Z;
        if (inGrid) {
            const int ci = iz * GRID_X + ix;
            for (int si : cellStaticSolids[ci]) testBox(staticSolids[size_t(si)]);
            {
                std::lock_guard<std::mutex> lk(gRuntimeSolidsMu);
                for (int si : gRuntimeSolidCells[ci]) testBox(gRuntimeSolids[size_t(si)]);
            }
        } else {
            for (const auto& s : staticSolids) testBox(s);
            {
                std::lock_guard<std::mutex> lk(gRuntimeSolidsMu);
                for (const auto& s : gRuntimeSolids) testBox(s);
            }
        }
        if (!hit && !anyBefore) break;
    }

    return hit;
}

void CityGrid::clampCamera(float& x, float& z) const {
    float2 n; float pen;
    collide(x, z, 0.65f, n, pen);
}

float CityGrid::houseGap(float x, float z) const {
    float2 n; return real ? real->wallAt(x, z, n) : 1e9f;
}

void CityGrid::edgePose(int edgeIdx, float sAlong, int dir, float lane, float& outX, float& outZ, float& outYaw) const {
    const RoadEdge& e = edges[size_t(std::clamp(edgeIdx, 0, int(edges.size()) - 1))];
    float s = std::clamp(sAlong, 0.f, e.len);
    size_t k = 0;
    while (k + 2 < e.pts.size() && e.cumLen[k + 1] < s) k++;
    float segL = std::max(1e-4f, e.cumLen[k + 1] - e.cumLen[k]);
    float u = std::clamp((s - e.cumLen[k]) / segL, 0.f, 1.f);
    float2 pos = e.pts[k] + (e.pts[k + 1] - e.pts[k]) * u;
    float2 fwd = (e.pts[k + 1] - e.pts[k]) / segL;
    if (dir < 0) fwd = -fwd;
    float2 rt = f2(fwd.y, -fwd.x);
    pos += rt * lane;
    outX = pos.x;
    outZ = pos.y;
    outYaw = atan2f(fwd.x, fwd.y);
}

static int niceDistrict(const CityGrid& G, float x, float z);
static const char* niceDistrictName(int id);
int CityGrid::districtId(float x, float z) const {
    if (real) return 20 + niceDistrict(*this, x, z);
    if (x >= vxAt[0] - 35.f) return 7;                       // BAYVIEW VILLAGE (Map 2)
    if (z >= 490.f && x >= -1260.f && x <= 2120.f) return 10;
    if (x >= 1480.f && x < vxAt[0] - 35.f && z >= 120.f) return 10;
    if (x >= DRAG_X0 - 35.f && x <= DRAG_X1 + 20.f && fabsf(z - DRAG_Z) <= 44.f) return 11;
    if (x >= 1005.f && x <= 1560.f && z > 80.f) return 9;    // LACETS DU MONT BORON
    if (x >= 1005.f && x <= 1450.f && z >= -360.f && z <= 80.f) return 8; // DOCKS INDUSTRIELS · DRIFT
    if (x > HWY_X0 + 18.f)   return 6;                       // BASSE CORNICHE · TUNNEL ROUTE 99
    if (inMassena(x, z, 36.f)) return 2;                     // PLACE MASSÉNA
    if (z < shoreZ(x) + 62.f && x < 710.f) return 0;         // PROMENADE DES ANGLAIS
    if (x > 640.f && z < -110.f) return 4;                   // PORT D'AZURIA & CHÂTEAU
    if (x > 260.f && x <= 680.f && z < -110.f) return 1;     // VIEILLE VILLE
    if (z > 280.f) return 5;                                 // CIMIEZ · VOIE MATHIS
    return 3;                                                // JEAN-MÉDECIN · CARRÉ D'OR
}

const char* CityGrid::districtName(float x, float z) const {
    if (real) return niceDistrictName(niceDistrict(*this, x, z));
    static const char* const D[12] = {
        "PROMENADE DES ANGLAIS", "VIEILLE VILLE", "PLACE MASSÉNA",
        "JEAN-MÉDECIN · CARRÉ D'OR", "PORT RIVIERA & CHÂTEAU", "CIMIEZ · VOIE MATHIS",
        "BASSE CORNICHE · TUNNEL 99", "BAYVIEW VILLAGE",
        "DOCKS INDUSTRIELS · DRIFT", "LACETS DU MONT BORON",
        "AUTOROUTE NORD · A8", "LIGNE DROITE · DRAG 1000M"
    };
    return D[std::clamp(districtId(x, z), 0, 11)];
}

std::string CityGrid::streetName(float x, float z) const {
    if (inMassena(x, z, 10.f)) return "PLACE MASSÉNA";
    int eIdx = 0;
    distToStreet(x, z, nullptr, &eIdx, nullptr, nullptr);
    return edges[size_t(std::clamp(eIdx, 0, int(edges.size()) - 1))].name;
}

void CityGrid::backOnStreet(float& x, float& z, float& yaw) const {
    int id = 0; float2 cl = f2(x, z); distToStreet(x, z, nullptr, &id, nullptr, &cl);
    const auto& e = edges[size_t(std::clamp(id, 0, int(edges.size()) - 1))];
    float s = e.len * .5f, best = 1e9f;
    for (size_t k = 0; k + 1 < e.pts.size(); k++) { float u; float2 q; const float d = segDistT(cl, e.pts[k], e.pts[k + 1], q, u); if (d < best) { best = d; s = lerpf(e.cumLen[k], e.cumLen[k + 1], u); } }
    const float lane = real && !e.pedestrian ? e.laneAt(false) : 0.f, was = yaw; edgePose(id, s, 1, lane, x, z, yaw);
    if (!(real && e.oneway) && fabsf(remainderf(yaw - was, 6.2831853f)) > 1.5708f) edgePose(id, s, -1, lane, x, z, yaw);
}
int CityGrid::nearestNode(float x, float z) const {

    int best = 0; float bd = 1e18f;
    for (int i = 0; i < int(nodes.size()); i++) {
        float dx = nodes[size_t(i)].x - x, dz = nodes[size_t(i)].z - z;
        float d = dx * dx + dz * dz;
        if (d < bd) { bd = d; best = i; }
    }
    return best;
}

CityGrid::GpsRoute CityGrid::route(float x0, float z0, float yaw, float x1, float z1) const {
    GpsRoute res;
    const float direct = hypotf(x1 - x0, z1 - z0);
    if (direct < 46.f) {
        res.pts = {f2(x0, z0), f2(x1, z1)};
        res.distance = direct;
        res.turnDist = direct;
        res.turnDir = 3; // arrived!
        res.nextStreet = streetName(x1, z1);
        res.nextCue = "ARRIVÉE — ENTRER";
        return res;
    }

    int e0 = 0, e1 = 0; float2 p0, p1;
    distToStreet(x0, z0, nullptr, &e0, nullptr, &p0);
    distToStreet(x1, z1, nullptr, &e1, nullptr, &p1);
    const RoadEdge& se = edges[size_t(e0)];
    const RoadEdge& ge = edges[size_t(e1)];

    // Helper: project a point onto a road edge polyline -> arc length sAlong in [0, e.len]
    auto edgeArc = [&](const RoadEdge& e, float2 p) -> float {
        float bestD = 1e9f, bestS = 0.f;
        for (size_t k = 0; k + 1 < e.pts.size(); k++) {
            float tSeg = 0.f; float2 cl;
            float d = segDistT(p, e.pts[k], e.pts[k + 1], cl, tSeg);
            if (d < bestD) { bestD = d; bestS = lerpf(e.cumLen[k], e.cumLen[k + 1], tSeg); }
        }
        return bestS;
    };
    auto appendSubEdge = [&](const RoadEdge& e, float sFrom, float sTo) {
        const bool fwd = (sTo >= sFrom);
        if (fwd) {
            for (size_t k = 0; k < e.pts.size(); k++)
                if (e.cumLen[k] > sFrom + 4.f && e.cumLen[k] < sTo - 4.f)
                    if (simd_distance(res.pts.back(), e.pts[k]) > 5.f) res.pts.push_back(e.pts[k]);
        } else {
            for (int k = int(e.pts.size()) - 1; k >= 0; k--)
                if (e.cumLen[size_t(k)] < sFrom - 4.f && e.cumLen[size_t(k)] > sTo + 4.f)
                    if (simd_distance(res.pts.back(), e.pts[size_t(k)]) > 5.f) res.pts.push_back(e.pts[size_t(k)]);
        }
    };

    const float s0 = edgeArc(se, p0);
    const float s1 = edgeArc(ge, p1);

    if (e0 == e1 && (!se.oneway || s1 >= s0)) {
        res.pts.push_back(f2(x0, z0));
        appendSubEdge(se, s0, s1);
        res.pts.push_back(f2(x1, z1));
    } else {
        const int N = int(nodes.size());
        std::vector<float> dist(size_t(N), 1e9f);
        std::vector<int> prev(size_t(N), -1);
        std::vector<int> prevEdge(size_t(N), -1);
        std::vector<uint8_t> vis(size_t(N), 0);

        // Exact distance along start edge to both endpoints (never cut through blocks!)
        using Step = std::pair<float, int>;
        std::priority_queue<Step, std::vector<Step>, std::greater<Step>> open;
        dist[size_t(se.b)] = std::max(0.f, se.len - s0);
        open.push({dist[size_t(se.b)], se.b});
        if (!se.oneway) { dist[size_t(se.a)] = s0; open.push({s0, se.a}); }

        while (!open.empty()) {
            const int u = open.top().second; open.pop();
            if (vis[size_t(u)]) continue;
            vis[size_t(u)] = 1;
            for (int eid : nodes[size_t(u)].adj) {
                const RoadEdge& ed = edges[size_t(eid)];
                if (ed.oneway && ed.a != u) continue;
                int v = (ed.a == u) ? ed.b : ed.a;
                // Prefer boulevards for through trips. The three shared market
                // streets remain accessible. Report actual metres from the polyline.
                const bool market=ed.zone==0 && !ed.raisedCurb && !ed.isMain;
                const float cost=ed.len*(ed.pedestrian?2.5f:market?1.65f:1.f);
                if (!vis[size_t(v)] && dist[size_t(u)] + cost < dist[size_t(v)]) {
                    dist[size_t(v)] = dist[size_t(u)] + cost;
                    prev[size_t(v)] = u;
                    prevEdge[size_t(v)] = eid;
                    open.push({dist[size_t(v)], v});
                }
            }
        }

        const float toA = dist[size_t(ge.a)] + s1;
        const float toB = ge.oneway ? 1e9f : dist[size_t(ge.b)] + std::max(0.f, ge.len - s1);
        const int endNode = (toA <= toB) ? ge.a : ge.b;

        std::vector<int> pathNodes, pathEdges;
        for (int cur = endNode; cur >= 0; cur = prev[size_t(cur)]) {
            pathNodes.push_back(cur);
            if (prevEdge[size_t(cur)] >= 0) pathEdges.push_back(prevEdge[size_t(cur)]);
        }
        std::reverse(pathNodes.begin(), pathNodes.end());
        std::reverse(pathEdges.begin(), pathEdges.end());

        res.pts.push_back(f2(x0, z0));
        if (!pathNodes.empty()) {
            const int startNode = pathNodes[0];
            if (startNode == se.a) appendSubEdge(se, s0, 0.f);
            else if (startNode == se.b) appendSubEdge(se, s0, se.len);
            float2 firstN = nodePos(startNode);
            if (simd_distance(res.pts.back(), firstN) > 5.f) res.pts.push_back(firstN);
        }
        for (size_t i = 0; i < pathEdges.size(); i++) {
            const RoadEdge& ed = edges[size_t(pathEdges[i])];
            const bool forward = (ed.a == pathNodes[i]);
            if (forward) {
                for (size_t k = 1; k < ed.pts.size(); k++)
                    if (simd_distance(res.pts.back(), ed.pts[k]) > 5.f) res.pts.push_back(ed.pts[k]);
            } else {
                for (int k = int(ed.pts.size()) - 2; k >= 0; k--)
                    if (simd_distance(res.pts.back(), ed.pts[size_t(k)]) > 5.f) res.pts.push_back(ed.pts[size_t(k)]);
            }
        }
        // Final partial segment along destination edge to p1 -> (x1, z1)
        if (!pathNodes.empty()) {
            const int lastN = pathNodes.back();
            if (lastN == ge.a) appendSubEdge(ge, 0.f, s1);
            else if (lastN == ge.b) appendSubEdge(ge, ge.len, s1);
        }
        if (simd_distance(res.pts.back(), p1) > 5.f) res.pts.push_back(p1);
        if (simd_distance(res.pts.back(), f2(x1, z1)) > 3.f) res.pts.push_back(f2(x1, z1));
    }

    res.distance = 0.f;
    for (size_t i = 1; i < res.pts.size(); i++) res.distance += simd_distance(res.pts[i - 1], res.pts[i]);

    // Structured Turn-by-Turn Sat-Nav Guidance (detects turns >= 25 deg or street changes up to 500 m ahead!)
    const float2 fwd = f2(sinf(yaw), cosf(yaw));
    const float2 rt  = f2(cosf(yaw), -sinf(yaw));
    res.turnDir = 0;
    res.turnDist = res.distance;
    res.nextStreet = streetName(x1, z1);

    if (res.pts.size() >= 2) {
        // Compute initial heading along route over the next ~14 m (avoids jitter from short first segment)
        float2 seg0 = res.pts[1] - res.pts[0];
        float len0 = simd_length(seg0);
        if (len0 < 8.f && res.pts.size() >= 3) {
            seg0 = res.pts[2] - res.pts[0];
            len0 = simd_length(seg0);
        }
        if (len0 > 1e-3f) seg0 /= len0;
        const float dot0 = simd_dot(fwd, seg0);
        if (dot0 < -0.38f) {
            res.turnAround = true;
            res.turnDir = 2;
            res.turnDist = 0.f;
            res.nextStreet = streetName(res.pts[1].x, res.pts[1].y);
            res.nextCue = "<<< DEMI-TOUR";
            return res;
        }

        // Look ahead along polyline for the first significant turn (>= 25 deg)
        float accum = simd_distance(res.pts[0], res.pts[1]);
        const std::string curSt = streetName(x0, z0);
        for (size_t i = 1; i + 1 < res.pts.size() && accum < 520.f; i++) {
            // Measure chord angle over +/-18 m so smooth bezier bends aren't misread as sharp turns
            size_t iPrev = i - 1;
            while (iPrev > 0 && simd_distance(res.pts[iPrev], res.pts[i]) < 16.f) iPrev--;
            size_t iNext = i + 1;
            while (iNext + 1 < res.pts.size() && simd_distance(res.pts[i], res.pts[iNext]) < 16.f) iNext++;
            float2 a = res.pts[i] - res.pts[iPrev];
            float2 b = res.pts[iNext] - res.pts[i];
            float la = simd_length(a), lb = simd_length(b);
            if (la > 1.f && lb > 1.f) {
                a /= la; b /= lb;
                const float turnSide = a.x * b.y - a.y * b.x; // >0 = left (CCW in XZ), <0 = right (CW)
                const float cosT = simd_dot(a, b);
                if (fabsf(turnSide) > 0.42f || cosT < 0.72f) {
                    const float2 midNext = (res.pts[i] + res.pts[iNext]) * .5f;
                    const std::string nextSt = streetName(midNext.x, midNext.y);
                    const bool goRight = (turnSide < 0.f);
                    res.turnDir = goRight ? 1 : -1;
                    res.turnDist = accum;
                    res.nextStreet = nextSt;
                    char buf[96];
                    snprintf(buf, sizeof buf, "%s DANS %.0f M -> %s", goRight ? "À DROITE" : "À GAUCHE", accum, nextSt.c_str());
                    res.nextCue = buf;
                    return res;
                }
            }
            accum += simd_distance(res.pts[i], res.pts[i + 1]);
        }

        const float side0 = simd_dot(rt, seg0);
        if (dot0 < 0.52f) {
            res.turnDir = (side0 > 0.f) ? 1 : -1;
            res.turnDist = 15.f;
            res.nextStreet = streetName(res.pts[1].x, res.pts[1].y);
            res.nextCue = (side0 > 0.f) ? "À DROITE >>>" : "<<< À GAUCHE";
        } else {
            res.turnDir = 0;
            res.turnDist = res.distance;
            res.nextStreet = curSt;
            res.nextCue = "TOUT DROIT >>>";
        }
    }
    return res;
}

void buildCityRoadMesh(const CityGrid& G, float shaderHalf, std::vector<Vtx>& verts, std::vector<uint32_t>& idx, std::vector<GridRoadChunk>& chunks) {
    verts.clear(); idx.clear(); chunks.clear();
    auto elev = [&](float x, float z) { return G.elevation(x, z); };
    auto normAt = [&](float x, float z) {
        float l = elev(x - 1.f, z), r = elev(x + 1.f, z), d = elev(x, z - 1.f), u = elev(x, z + 1.f);
        return simd_normalize(simd_make_float3((l - r) * .5f, 1.f, (d - u) * .5f));
    };

    // Distance from point (x,z) to any OTHER road edge's asphalt (used to guarantee ZERO curbs/sidewalks cut across any street!)
    auto distToOtherRoadAsphalt = [&](float x, float z, int skipEdge) -> float {
        float best = G.distFromOpenZone(x, z);
        const float2 p = f2(x, z);
        const float cellW = (CityGrid::GRID_X1 - CityGrid::GRID_X0) / float(CityGrid::GRID_X);
        const float cellH = (CityGrid::GRID_Z1 - CityGrid::GRID_Z0) / float(CityGrid::GRID_Z);
        const int ix = std::clamp(int(floorf((x - CityGrid::GRID_X0) / cellW)), 0, CityGrid::GRID_X - 1);
        const int iz = std::clamp(int(floorf((z - CityGrid::GRID_Z0) / cellH)), 0, CityGrid::GRID_Z - 1);
        for (int ei : G.cellEdges[iz * CityGrid::GRID_X + ix]) {
            if (ei == skipEdge) continue;
            const auto& oe = G.edges[size_t(ei)];
            for (size_t k = 0; k + 1 < oe.pts.size(); k++) {
                float2 cl;
                float d = segDist(p, oe.pts[k], oe.pts[k + 1], cl) - oe.halfW;
                if (d < best) best = d;
            }
        }
        return best;
    };

    // Extrude any curved or straight RoadEdge polyline into a smooth frustum-culled road mesh chunk
    auto addEdgeMesh = [&](int ei) {
        const CityGrid::RoadEdge& e = G.edges[size_t(ei)];
        if (e.len < 4.f || e.pts.size() < 2) return;
        const float halfW = e.halfW, F = halfW + VERGE;
        const float a1[8] = {F + 3.4f, F + 3.2f, halfW + .66f, halfW + .61f, halfW + .30f, halfW, halfW * .66f, halfW * .33f};
        float at[17];
        for (int j = 0; j < 8; j++) { at[j] = -a1[j]; at[16 - j] = a1[j]; }
        at[8] = 0.f;

        const int X = 17;
        const float uvScale = shaderHalf / std::max(1.f, halfW);
        const int numSub = (e.zone == 1 || e.zone == 3 || e.len > 650.f) ? 4 : 1;
        const float rA = G.nodes[size_t(e.a)].radius;
        const float rB = G.nodes[size_t(e.b)].radius;

        for (int sub = 0; sub < numSub; sub++) {
            float s0 = e.len * (float(sub) / float(numSub));
            float s1 = e.len * (float(sub + 1) / float(numSub));
            int steps = std::max(4, int(ceilf((s1 - s0) / 8.5f)));
            const uint32_t baseV = uint32_t(verts.size());
            const int offI = int(idx.size());
            float2 minP = f2(1e9f, 1e9f), maxP = f2(-1e9f, -1e9f);

            for (int i = 0; i <= steps; i++) {
                float s = lerpf(s0, s1, float(i) / float(steps));
                float cx, cz, cyaw;
                G.edgePose(ei, s, 1, 0.f, cx, cz, cyaw);
                float2 center = f2(cx, cz);
                float2 fwd = f2(sinf(cyaw), cosf(cyaw));
                float2 rt  = f2(fwd.y, -fwd.x);
                minP = simd_min(minP, center);
                maxP = simd_max(maxP, center);

                const float dStart = s;
                const float dEnd   = e.len - s;
                const float endFade = sstep(rA + 2.5f, rA + 13.f, dStart) * sstep(rB + 2.5f, rB + 13.f, dEnd);
                const float tipFade = sstep(rA * 0.55f, rA + 4.5f, dStart) * sstep(rB * 0.55f, rB + 4.5f, dEnd);
                const float endDip  = -0.018f * (1.f - tipFade);

                for (int j = 0; j < X; j++) {
                    const float d = at[j];
                    const bool isCurbBand = (fabsf(d) > halfW + 0.15f);
                    float curbFade = endFade;
                    float clearOther = 1.f;
                    if (isCurbBand) {
                        float2 qProbe = center + rt * d;
                        float dOther = distToOtherRoadAsphalt(qProbe.x, qProbe.y, ei);
                        clearOther = sstep(0.6f, 5.2f, dOther);
                        curbFade *= clearOther;
                    }

                    // Pull outer sidewalk skirt neatly inside the road edge whenever approaching an intersection, crossing road, or gas driveway!
                    float dEff = d;
                    if (isCurbBand) {
                        float over = fabsf(d) - halfW;
                        dEff = (d < 0.f ? -1.f : 1.f) * (halfW + over * lerpf(0.06f, 1.0f, curbFade));
                    }
                    float2 q = center + rt * dEff;
                    float y = elev(q.x, q.y) + 0.032f + endDip;
                    if (j == 0 || j == X - 1) {
                        y -= lerpf(0.14f, 1.65f, curbFade);
                    } else if (fabsf(d) > halfW + .64f) {
                        // Never raise curb across an intersecting street or gas station driveway; tuck cleanly below crossing tarmac!
                        y += (e.raisedCurb ? .15f : .04f) * curbFade - 0.045f * (1.f - clearOther);
                    } else {
                        y += .014f * (1.f - std::min(1.f, fabsf(d) / std::max(1.f, F))) * tipFade;
                    }

                    // Clamp road UV inward whenever curbFade->0 so road_fs NEVER paints concrete sidewalk stripes across intersections!
                    const float uvD = isCurbBand
                        ? lerpf((d < 0.f ? -halfW * 0.90f : halfW * 0.90f), d, curbFade)
                        : d;

                    float3 nn = normAt(q.x, q.y);
                    Vtx v{};
                    v.p = {q.x, y, q.y};
                    v.n = {nn.x, nn.y, nn.z};
                    v.uv = {s + 12.f, uvD * uvScale};
                    v.col = {0, 128, 0, 0};
                    // Spare vertex bytes store distance to each crossing in quarter metres.
                    auto approach=[](int group,float d){
                        return uint8_t(group<0?255:std::clamp(int(d*4.f+.5f),0,255));
                    };
                    v.jn = {uint8_t((fwd.x + 1.f) * 127.5f), uint8_t((fwd.y + 1.f) * 127.5f),
                            approach(e.signalA,s),approach(e.signalB,e.len-s)};
                    verts.push_back(v);
                }
            }
            for (int i = 0; i < steps; i++) {
                for (int j = 0; j < X - 1; j++) {
                    uint32_t A0 = baseV + uint32_t(i * X + j);
                    uint32_t B0 = baseV + uint32_t((i + 1) * X + j);
                    uint32_t q[6] = {A0, B0, A0 + 1, A0 + 1, B0, B0 + 1};
                    idx.insert(idx.end(), q, q + 6);
                }
            }
            float2 mid = (minP + maxP) * .5f;
            float rad = simd_distance(minP, maxP) * .55f + 26.f;
            chunks.push_back({simd_make_float4(mid.x, elev(mid.x, mid.y), mid.y, rad), offI, int(idx.size()) - offI});
        }
    };

    // Smooth unified paved intersection disc at every node (covers all incoming road tips cleanly with zero curb/line bleed!)
    auto addNodeDisc = [&](const CityGrid::RoadNode& nd) {
        const int RINGS = 3, SEGS = 24;
        float maxW = nd.radius;
        for (int eid : nd.adj) maxW = std::max(maxW, G.edges[size_t(eid)].halfW);
        const float R = maxW + 3.2f;
        const uint32_t baseV = uint32_t(verts.size());
        const int offI = int(idx.size());
        {
            float3 nn = normAt(nd.x, nd.z);
            Vtx v{};
            v.p = {nd.x, elev(nd.x, nd.z) + 0.049f, nd.z};
            v.n = {nn.x, nn.y, nn.z};
            v.uv = {nd.x + 3200.f, 2.0f};
            v.col = {0, 128, 0, 0};
            v.jn = {255, 128, 0, 0};
            verts.push_back(v);
        }
        static const float rFrac[3] = {0.45f, 0.80f, 1.00f};
        static const float rLift[3] = {0.048f, 0.044f, 0.030f};
        for (int r = 1; r <= RINGS; r++) {
            float rad = R * rFrac[r - 1];
            for (int k = 0; k < SEGS; k++) {
                float a = float(k) * 6.2831853f / float(SEGS);
                float x = nd.x + cosf(a) * rad, z = nd.z + sinf(a) * rad;
                float3 nn = normAt(x, z);
                Vtx v{};
                v.p = {x, elev(x, z) + rLift[r - 1], z};
                v.n = {nn.x, nn.y, nn.z};
                v.uv = {x + 3200.f, 2.0f};
                v.col = {0, 128, 0, 0};
                v.jn = {255, 128, 0, 0};
                verts.push_back(v);
            }
        }
        for (int k = 0; k < SEGS; k++) {
            int kn = (k + 1) % SEGS;
            uint32_t t0[3] = {baseV, baseV + 1 + uint32_t(k), baseV + 1 + uint32_t(kn)};
            idx.insert(idx.end(), t0, t0 + 3);
            for (int r = 0; r < RINGS - 1; r++) {
                uint32_t a0 = baseV + 1 + uint32_t(r * SEGS + k);
                uint32_t a1 = baseV + 1 + uint32_t(r * SEGS + kn);
                uint32_t b0 = baseV + 1 + uint32_t((r + 1) * SEGS + k);
                uint32_t b1 = baseV + 1 + uint32_t((r + 1) * SEGS + kn);
                uint32_t q[6] = {a0, b0, a1, a1, b0, b1};
                idx.insert(idx.end(), q, q + 6);
            }
        }
        chunks.push_back({simd_make_float4(nd.x, elev(nd.x, nd.z), nd.z, R + 8.f), offI, int(idx.size()) - offI});
    };

    // Smooth flat asphalt apron patches under Gas Station driveways & Port Bike Meet so you drive onto crisp tarmac!
    auto addOpenApron = [&](const CityGrid::OpenZone& oz) {
        const uint32_t baseV = uint32_t(verts.size());
        const int offI = int(idx.size());
        const int NX = 4, NZ = 4;
        for (int j = 0; j <= NZ; j++) {
            float lz = lerpf(-oz.hz, oz.hz, float(j) / float(NZ));
            for (int i = 0; i <= NX; i++) {
                float lx = lerpf(-oz.hx, oz.hx, float(i) / float(NX));
                float wx = oz.cx + lx * oz.cs + lz * oz.sn;
                float wz = oz.cz - lx * oz.sn + lz * oz.cs;
                float wy = elev(wx, wz) + 0.040f;
                float3 nn = normAt(wx, wz);
                Vtx v{};
                v.p = {wx, wy, wz};
                v.n = {nn.x, nn.y, nn.z};
                v.uv = {wx + 3200.f, 2.0f};
                v.col = {0, 128, 0, 0};
                v.jn = {255, 128, 0, 0};
                verts.push_back(v);
            }
        }
        for (int j = 0; j < NZ; j++) {
            for (int i = 0; i < NX; i++) {
                uint32_t a0 = baseV + uint32_t(j * (NX + 1) + i);
                uint32_t b0 = baseV + uint32_t((j + 1) * (NX + 1) + i);
                uint32_t q[6] = {a0, b0, a0 + 1, a0 + 1, b0, b0 + 1};
                idx.insert(idx.end(), q, q + 6);
            }
        }
        chunks.push_back({simd_make_float4(oz.cx, elev(oz.cx, oz.cz), oz.cz, oz.boundR + 10.f), offI, int(idx.size()) - offI});
    };

    for (int ei = 0; ei < int(G.edges.size()); ei++) addEdgeMesh(ei);
    for (const auto& n : G.nodes) addNodeDisc(n);
    for (size_t oi = 1; oi < G.openZones.size(); oi++) addOpenApron(G.openZones[oi]); // index 0 is Masséna checkerboard
}

#include "nicegrid.h"
