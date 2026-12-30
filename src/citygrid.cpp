// Unified Open-World Road Network:
// - Zone 0: NICE — CÔTE D'AZUR (curved Baie des Anges / Promenade des Anglais, Place Masséna, Vieille Ville,
//           Colline du Château, Avenue Jean-Médecin, Promenade du Paillon, Port de Nice & curved Voie Mathis)
// - Zone 1: BASSE CORNICHE / ROUTE 99 (scenic Mediterranean coastal link from Port de Nice to Bayview Village)
// - Zone 2: BAYVIEW VILLAGE (3x3 American village grid — gas station, motel, diner, zero skyscrapers)
#include "citygrid.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <mutex>

static std::mutex gRuntimeSolidsMu;
static std::vector<CityGrid::SolidBox> gRuntimeSolids;

const CityGrid& cityGrid() {
    static const CityGrid G;
    return G;
}

void CityGrid::setRuntimeSolids(std::vector<SolidBox> solids) const {
    std::lock_guard<std::mutex> lk(gRuntimeSolidsMu);
    gRuntimeSolids = std::move(solids);
}

static float2 f2(float x, float z) { return simd_make_float2(x, z); }

// Smooth distance from point p to segment (a, b), returning closest point too
static float segDist(float2 p, float2 a, float2 b, float2& outClosest) {
    float2 ab = b - a;
    float l2 = simd_dot(ab, ab);
    float t = (l2 > 1e-6f) ? std::clamp(simd_dot(p - a, ab) / l2, 0.f, 1.f) : 0.f;
    outClosest = a + ab * t;
    return simd_distance(p, outClosest);
}

CityGrid::CityGrid() {
    nodes.clear();
    edges.clear();

    auto addNode = [&](float x, float z, int zone, float radius = 8.6f) -> int {
        RoadNode n; n.x = x; n.z = z; n.zone = zone; n.radius = radius;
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

    // ==================== ZONE 0: NICE — CÔTE D'AZUR (IGN-calibrated real Nice street plan & arterial hierarchy!) ====================
    // 1. Curved Baie des Anges seafront: Fabron -> Magnan -> Negresco -> Palais de la Méditerranée -> Jardin Albert 1er / Opéra -> Quai des États-Unis -> Cap Rauba-Capeù -> Port Lympia -> Cap de Nice
    const int nFabronSea  = addNode(-1120.f, -630.f, 0, 9.2f); // 0  (Carras / Fabron West — SW->ENE bay sweep!)
    const int nMagnanSea  = addNode( -750.f, -528.f, 0, 9.2f); // 1  (Magnan / Bd Gambetta Sud)
    const int nNegresco   = addNode( -395.f, -468.f, 0, 9.2f); // 2  (Hôtel Negresco)
    const int nPalaisMed  = addNode( -145.f, -440.f, 0, 9.2f); // 3  (Palais de la Méditerranée)
    const int nOperaSea   = addNode(   80.f, -425.f, 0, 9.6f); // 4  (Jardin Albert 1er / Opéra de Nice)
    const int nSaleyaSea  = addNode(  415.f, -432.f, 0, 9.2f); // 5  (Quai des États-Unis / Cours Saleya)
    const int nQuaiUS     = addNode(  655.f, -458.f, 0, 9.0f); // 6  (Les Ponchettes / Est Quai des États-Unis)
    const int nRaubaCapeu = addNode(  805.f, -545.f, 0, 9.2f); // 7  (#ILoveNICE cape tightly hugging Colline du Château)
    const int nPortNice   = addNode(  955.f, -485.f, 0, 9.6f); // 8  (Port Lympia Sud / Quai Lunel & Bike Meet)
    const int nCapNice    = addNode( 1135.f, -515.f, 0, 9.4f); // 9  (Cap de Nice / Bd Franck Pilatte -> Basse Corniche M6098!)

    // 2. First inland parallel: Av. de la Californie -> Rue de France -> Rue de la Liberté -> Place Masséna + Vieux-Nice triangle
    const int nMassena    = addNode(  120.f, -305.f, 0, 12.f); // 10 (Place Masséna checkerboard plaza!)
    const int nPalaisMedN = addNode( -165.f, -295.f, 0, 8.6f); // 11 (Rue de la Liberté / Rue Macé)
    const int nFrance     = addNode( -410.f, -315.f, 0, 8.6f); // 12 (Rue de France / Rue du Congrès)
    const int nGambettaS  = addNode( -730.f, -355.f, 0, 8.6f); // 13 (Bd Gambetta / Rue de France)
    const int nCalifornie = addNode(-1045.f, -445.f, 0, 8.6f); // 14 (Av. de la Californie / Fabron)
    const int nVieuxNice  = addNode(  445.f, -315.f, 0, 8.2f); // 15 (Cours Saleya / Cathédrale Sainte-Réparate)
    const int nGaribaldiS = addNode(  595.f, -215.f, 0, 8.4f); // 16 (Rue Pairolière / Vieux-Nice Est)

    // 3. Second inland parallel: Av. des Fleurs / Bd Victor Hugo / Av. Jean-Médecin / Promenade du Paillon / Place Garibaldi / Port Lympia U-Basin
    const int nFleursW    = addNode( -985.f, -230.f, 0, 8.8f); // 17 (Av. des Fleurs / Voie Mathis Ouest)
    const int nGambettaM  = addNode( -675.f, -110.f, 0, 8.6f); // 18 (Bd Gambetta / Bd Victor Hugo)
    const int nVictorHugo = addNode( -270.f,  -85.f, 0, 8.6f); // 19 (Carré d'Or / Quartier des Musiciens)
    const int nJeanMedM   = addNode(   55.f,  -80.f, 0, 9.2f); // 20 (Avenue Jean-Médecin — authentic NNW alignment!)
    const int nPaillon    = addNode(  395.f, -165.f, 0, 8.8f); // 21 (Promenade du Paillon / Miroir d'Eau)
    const int nGaribaldi  = addNode(  645.f,  -25.f, 0, 9.4f); // 22 (Place Garibaldi)
    const int nPortNord   = addNode(  970.f, -155.f, 0, 9.0f); // 23 (Place de l'Île-de-Beauté / Notre-Dame-du-Port)
    const int nPortEast   = addNode( 1095.f, -365.f, 0, 8.8f); // 24 (Quai des Deux-Emmanuel — East quay of Port Lympia!)

    // 4. Third inland arterial: Signature IGN SW->ENE Voie Pierre Mathis (Baumettes / Parc Impérial -> Gare de Nice-Ville -> Carabacel -> Acropolis / Paillon -> Riquier!)
    const int nParcImp    = addNode( -605.f,   95.f, 0, 8.8f); // 25 (Parc Impérial / Voie Mathis Ouest)
    const int nGareNice   = addNode( -245.f,  165.f, 0, 9.2f); // 26 (Gare de Nice-Ville / Avenue Thiers — right on Voie Mathis!)
    const int nThiersJean = addNode(    0.f,  185.f, 0, 9.0f); // 27 (Carrefour Jean-Médecin / Voie Mathis)
    const int nCarabacel  = addNode(  370.f,  210.f, 0, 8.8f); // 28 (Bd Raimbaldi / Carabacel / Voie Mathis)
    const int nAcropolis  = addNode(  735.f,  225.f, 0, 9.2f); // 29 (Acropolis — Voie Mathis merges straight into Pénétrante du Paillon!)
    const int nRiquier    = addNode(  975.f,  155.f, 0, 8.8f); // 30 (Quartier Riquier — foot of Mont Boron)

    // 5. Northern Foothills & Vallée du Paillon: Valrose / Libération (Gare du Sud) / Colline de Cimiez / Pasteur (Paillon Nord)
    const int nValrose    = addNode( -210.f,  405.f, 0, 9.0f); // 31 (Valrose — East end of 1000m Drag Strip)
    const int nLiberation = addNode(  -35.f,  425.f, 0, 9.0f); // 32 (Place de la Libération / Gare du Sud)
    const int nCimiez     = addNode(  310.f,  475.f, 0, 9.2f); // 33 (Colline de Cimiez / Boulevard de Cimiez)
    const int nPasteur    = addNode(  815.f,  455.f, 0, 9.0f); // 34 (Pénétrante du Paillon / Pasteur — straight NNE river valley!)

    // ---- Promenade des Anglais -> Quai des États-Unis -> Cap Rauba-Capeù -> Port Lympia -> Cap de Nice (dead-flat Baie des Anges arc!)
    const int eSea0 = addEdge(nFabronSea,  nMagnanSea,  0, 8.8f, "PROMENADE DES ANGLAIS", true,  true, true,  -10.f, 8);
    const int eSea1 = addEdge(nMagnanSea,  nNegresco,   0, 8.8f, "PROMENADE DES ANGLAIS", true,  true, true,   -8.f, 8);
    const int eSea2 = addEdge(nNegresco,   nPalaisMed,  0, 8.8f, "PROMENADE DES ANGLAIS", true,  true, true,   -5.f, 6);
    const int eSea3 = addEdge(nPalaisMed,  nOperaSea,   0, 8.8f, "PROMENADE DES ANGLAIS", true,  true, true,   -4.f, 6);
    const int eSea4 = addEdge(nOperaSea,   nSaleyaSea,  0, 8.6f, "QUAI DES ÉTATS-UNIS",   true,  true, true,   -3.f, 6);
    const int eSea5 = addEdge(nSaleyaSea,  nQuaiUS,     0, 8.4f, "QUAI DES ÉTATS-UNIS",   true,  true, true,   -3.f, 6);
    const int eSea6 = addEdge(nQuaiUS,     nRaubaCapeu, 0, 8.2f, "QUAI RAUBA-CAPEÙ",      true,  true, true,   14.f, 8);
    const int eSea7 = addEdge(nRaubaCapeu, nPortNice,   0, 8.2f, "QUAI LUNEL · PORT",     true,  true, true,   12.f, 8);
    const int eSea8 = addEdge(nPortNice,   nCapNice,    0, 8.2f, "QUAI DU PORT · CAP NICE",true, true, true,   10.f, 6);

    // ---- Avenue Jean-Médecin (true NNW Nice spine: Sea -> Place Masséna -> Jean-Médecin -> Thiers -> Malausséna -> Libération)
    addEdge(nOperaSea,   nMassena,    0, 8.6f, "AVENUE DE VERDUN",      false, true, true,    0.f, 4);
    addEdge(nMassena,    nJeanMedM,   0, 8.6f, "AVENUE JEAN-MÉDECIN",   false, true, true,    0.f, 5);
    addEdge(nJeanMedM,   nThiersJean, 0, 8.6f, "AVENUE JEAN-MÉDECIN",   false, true, true,    0.f, 5);
    addEdge(nThiersJean, nLiberation, 0, 8.4f, "AVENUE MALAUSSÉNA",     false, true, true,    0.f, 5);

    // ---- Signature IGN NNE Paillon Corridor (Place Masséna -> Félix Faure -> Promenade du Paillon -> Place Garibaldi -> Acropolis -> Pasteur!)
    addEdge(nMassena,    nPaillon,    0, 8.4f, "AVENUE FÉLIX FAURE",    false, true, true,   -6.f, 6);
    addEdge(nPaillon,    nGaribaldi,  0, 8.2f, "PROMENADE DU PAILLON",  false, true, true,   -5.f, 6);
    addEdge(nGaribaldi,  nAcropolis,  0, 8.4f, "PÉNÉTRANTE DU PAILLON", false, true, true,    0.f, 5);
    addEdge(nAcropolis,  nPasteur,    0, 8.4f, "PÉNÉTRANTE DU PAILLON", false, true, true,    0.f, 5);

    // ---- Vieux-Nice Triangle (between Quai des États-Unis, Colline du Château & Promenade du Paillon)
    addEdge(nSaleyaSea,  nVieuxNice,  0, 6.8f, "COURS SALEYA",          false, true, false,   0.f, 4);
    addEdge(nVieuxNice,  nPaillon,    0, 6.8f, "RUE DE LA PRÉFECTURE",  false, true, false,   0.f, 4);
    addEdge(nVieuxNice,  nGaribaldiS, 0, 6.8f, "RUE PAIROLIÈRE",        false, true, false,   0.f, 4);
    addEdge(nGaribaldiS, nGaribaldi,  0, 7.0f, "PLACE GARIBALDI",       false, true, false,   0.f, 4);

    // ---- Authentic U-Shaped Port Lympia Basin (Quai Lunel West, Notre-Dame-du-Port North, Quai des Deux-Emmanuel & Bd Franck Pilatte East!)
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

    // ---- Signature IGN SW->ENE Voie Pierre Mathis (Fabron -> Baumettes -> Gare de Nice-Ville -> Carabacel -> Acropolis / Paillon!)
    addEdge(nCalifornie, nFleursW,    0, 8.4f, "VOIE PIERRE MATHIS",    false, true, true,   -8.f, 6);
    addEdge(nFleursW,    nParcImp,    0, 8.6f, "VOIE PIERRE MATHIS",    false, true, true,   -8.f, 7);
    addEdge(nParcImp,    nGareNice,   0, 8.6f, "VOIE MATHIS · THIERS",  false, true, true,    0.f, 6);
    addEdge(nGareNice,   nThiersJean, 0, 8.6f, "VOIE MATHIS · GARE",    false, true, true,    0.f, 5);
    addEdge(nThiersJean, nCarabacel,  0, 8.6f, "VOIE MATHIS · RAIMBALDI",false,true, true,    0.f, 6);
    addEdge(nCarabacel,  nAcropolis,  0, 8.6f, "VOIE MATHIS · ACROPOLIS",false,true, true,    0.f, 6);
    addEdge(nAcropolis,  nRiquier,    0, 7.8f, "RUE BARLA · RIQUIER",   false, true, true,    0.f, 5);

    // ---- Colline de Cimiez, Libération & Northern Foothill Links
    addEdge(nParcImp,    nValrose,    0, 7.8f, "AV. SAINT-LAMBERT",     false, true, true,   -6.f, 6);
    addEdge(nValrose,    nLiberation, 0, 8.2f, "BD JOSEPH GARNIER",     false, true, true,    0.f, 4);
    addEdge(nCarabacel,  nCimiez,     0, 8.0f, "BOULEVARD DE CIMIEZ",   false, true, true,    6.f, 6);
    addEdge(nLiberation, nCimiez,     0, 8.0f, "AV. DES ARÈNES · CIMIEZ",false,true, true,   -8.f, 6);
    addEdge(nCimiez,     nPasteur,    0, 8.0f, "DESCENTE DE CIMIEZ",    false, true, true,   -8.f, 7);
    addEdge(nPasteur,    nRiquier,    0, 8.0f, "BD DE RIQUIER · EST",   false, true, true,  -12.f, 6);

    // ---- ZONE INDUSTRIELLE / DOCKS DU PORT (East of Port Lympia & foot of Mont Boron)
    const int nDocksW    = addNode( 1235.f, -310.f, 0, 9.6f);
    const int nDocksE    = addNode( 1385.f, -185.f, 0, 9.6f);
    const int nDocksN    = addNode( 1220.f,   15.f, 0, 9.4f);
    addEdge(nPortEast,   nDocksW,     0, 8.8f, "QUAI INDUSTRIEL · DOCKS",  false, true, true,  -10.f, 6);
    addEdge(nDocksW,     nDocksE,     0, 9.2f, "CIRCUIT DES DOCKS · DRIFT",false, true, true,   22.f, 8);
    addEdge(nDocksE,     nDocksN,     0, 9.0f, "BOUCLE DES ENTREPÔTS",     false, true, true,   18.f, 8);
    addEdge(nDocksN,     nPortNord,   0, 8.2f, "AVENUE DU PORT EST",       false, true, true,   -8.f, 6);

    // ---- MOYENNE CORNICHE (M6007) & LACETS DU MONT BORON (Real climb up Mont Boron / Fort du Mont Alban ridge!)
    const int nBoronMid  = addNode( 1210.f,  235.f, 0, 8.6f);
    const int nBoronPeak = addNode( 1430.f,  155.f, 0, 8.6f);
    const int nBoronEast = addNode( 1515.f,  -55.f, 0, 8.6f);
    addEdge(nRiquier,    nBoronMid,   0, 7.6f, "MOYENNE CORNICHE · M6007", false, true, true,  -20.f, 8);
    addEdge(nBoronMid,   nBoronPeak,  0, 7.4f, "BELVÉDÈRE MONT ALBAN",     false, true, true,   26.f, 8);
    addEdge(nBoronPeak,  nBoronEast,  0, 7.4f, "LACETS DU MONT BORON",     false, true, true,  -22.f, 8);
    addEdge(nBoronEast,  nDocksE,     0, 7.8f, "DESCENTE MONT BORON",      false, true, true,   14.f, 7);

    // ---- DEDICATED 1000 M STRAIGHT DRAG STRIP (Azuria Bay Nord-Ouest: exact 1000.0 m dead-straight boulevard!)
    const int nDragW = addNode(DRAG_X0, DRAG_Z, 0, 10.2f);
    dragEdgeIdx = addEdge(nDragW, nValrose, 0, 9.6f, "LIGNE DROITE · DRAG 1000M", false, true, true, 0.f, 10);
    addEdge(nFleursW, nDragW, 0, 8.0f, "AVENUE DE FABRON · OUEST", false, true, true, 16.f, 8);
    niceNodeCount = int(nodes.size());

    // ==================== ZONE 2: BAYVIEW VILLAGE (3x3 American roadside village) ====================
    int vNodes[VZ][VX];
    for (int r = 0; r < VZ; r++) {
        for (int c = 0; c < VX; c++) {
            vNodes[r][c] = addNode(vxAt[c], vzAt[r], 2, 8.0f);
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

    // ==================== ZONE 1: BASSE CORNICHE (M6098) / ROUTE 99 (Cap de Nice <-> Bayview Village) ====================
    hwyEdgeIdx = addEdge(nCapNice, vNodes[0][0], 1, HWY_HALF, "BASSE CORNICHE · M6098", true, false, true, -14.f, 16);

    // Cache exact monotonic seafront centerline polyline so shoreZ(x) & elevation(x,z) stay 100% FLAT (0.0 deg camber!)
    shorePts.clear();
    const int seaChain[10] = {eSea0, eSea1, eSea2, eSea3, eSea4, eSea5, eSea6, eSea7, eSea8, hwyEdgeIdx};
    for (int ci = 0; ci < 10; ci++) {
        const auto& pts = edges[size_t(seaChain[ci])].pts;
        for (size_t k = 0; k + 1 < pts.size(); k++) shorePts.push_back(pts[k]);
    }
    shorePts.push_back(edges[size_t(hwyEdgeIdx)].pts.back());

    // ==================== ZONE 3: AUTOROUTE NORD A8 (Azuria Bay Nord <-> Bayview Village Nord!) ====================
    const int nA8West    = addNode(-1210.f, 595.f, 3, 10.8f);
    const int nA8Center  = addNode(  310.f, 650.f, 3, 10.8f);
    const int nA8Pasteur = addNode(  875.f, 620.f, 3, 10.8f);
    const int nA8Aire    = addNode( 1460.f, 520.f, 3, 11.2f); // Aire Autoroute A8 · Gas Station
    const int nA8TunnelE = addNode( 2020.f, 260.f, 3, 10.8f); // East portal of Tunnel A8 -> descends into Bayview Village North
    a8Edges.clear();
    a8Edges.push_back(addEdge(nA8West,    nA8Center,    3, 10.2f, "AUTOROUTE A8 · AZURIA NORD", false, false, true, -12.f, 14));
    a8Edges.push_back(addEdge(nA8Center,  nA8Pasteur,   3, 10.2f, "AUTOROUTE A8 · CIMIEZ",      false, false, true,  -6.f,  8));
    a8Edges.push_back(addEdge(nA8Pasteur, nA8Aire,      3, 10.2f, "AUTOROUTE A8 · VIADUC EST",  false, false, true, -10.f, 10));
    a8Edges.push_back(addEdge(nA8Aire,    nA8TunnelE,   3, 10.2f, "AUTOROUTE A8 · TUNNEL NORD", false, false, true,   0.f, 10));
    a8Edges.push_back(addEdge(nA8TunnelE, vNodes[2][1], 3,  9.6f, "SORTIE A8 · BAYVIEW NORD",   false, false, true, -14.f,  8));
    // 3 Azuria Bay Motorway Interchanges (West Drag/Fabron, North Cimiez, East Vallée du Paillon)
    addEdge(nDragW,   nA8West,    3, 8.4f, "BRETELLE A8 · OUEST",   false, true, true,  0.f, 4);
    addEdge(nCimiez,  nA8Center,  3, 8.4f, "BRETELLE A8 · CIMIEZ",  false, true, true,  0.f, 4);
    addEdge(nPasteur, nA8Pasteur, 3, 8.4f, "BRETELLE A8 · PAILLON", false, true, true,  0.f, 4);

    // ==================== DETERMINISTIC SOLID 2D OBBs FOR LANDMARKS, GAS STATIONS & VILLAGE BUILDINGS ====================
    staticSolids.clear();
    auto addBox = [&](float cx, float cz, float hx, float hz, float yaw = 0.f) {
        staticSolids.push_back(makeSolid(cx, cz, hx, hz, yaw));
    };
    // 1. Place Masséna 7 Jaume Plensa tall statue masts (solid pillars — plaza remains 100% open around them!)
    {
        const float mx = MASSENA_X, mz = MASSENA_Z;
        static const float PLENSA[7][2] = {
            {mx - 26.f, mz - 14.f}, {mx - 12.f, mz - 18.f}, {mx + 14.f, mz - 18.f},
            {mx + 28.f, mz - 12.f}, {mx + 26.f, mz + 14.f}, {mx - 26.f, mz + 14.f}, {mx, mz + 20.f}
        };
        for (int k = 0; k < 7; k++) addBox(PLENSA[k][0], PLENSA[k][1], 0.65f, 0.65f, 0.f);
    }
    // 2. Iconic Nice Monuments: Fontaine du Soleil, Grande Roue base, Arc de Venet, Sainte-Réparate & Tour Saint-François
    addBox(152.f, -346.f, 5.8f, 5.8f, 0.f);    // Fontaine du Soleil (Apollo statue basin)
    addBox(  8.f, -365.f, 4.5f, 9.5f, 0.f);    // Grande Roue Ferris Wheel base
    addBox( 62.f, -408.f, 2.2f, 2.2f, 0.f);    // Arc de Venet 115.5° pedestal
    addBox(495.f, -335.f, 11.f, 13.f, 0.f);    // Cathédrale Sainte-Réparate (Vieux-Nice)
    addBox(525.f, -245.f,  4.8f, 4.8f, 0.f);   // Tour Saint-François belfry
    // 3. Azuria Bay 2 Gas Stations (boutique building + 2 fuel pump islands; forecourt lane remains drivable!)
    auto addGasSolids = [&](float gx, float gz, float yw) {
        float rtx = cosf(yw), rtz = -sinf(yw), fwx = sinf(yw), fwz = cosf(yw);
        addBox(gx + fwx * 8.2f, gz + fwz * 8.2f, 10.2f, 4.0f, yw);
        for (float isl : {-3.8f, 3.8f})
            addBox(gx - fwx * 2.0f + rtx * isl, gz - fwz * 2.0f + rtz * isl, 0.95f, 3.5f, yw);
    };
    addGasSolids(-568.f, -464.f, -0.165f);     // Station Promenade · Ouest (Magnan)
    addGasSolids(1460.f,  496.f,  3.14159f);   // Aire Autoroute A8 · Nord
    // 4. Docks Industrial Warehouses (3 solid corrugated halls)
    addBox(1290.f, -105.f, 17.2f, 10.2f,  0.20f);
    addBox(1140.f, -185.f, 17.2f, 10.2f, -0.10f);
    addBox(1330.f, -315.f, 17.2f, 10.2f,  0.35f);
    // 5. Bayview Village Landmark Buildings (Route 99 Gas & Garage, Bayview Motel & L-Wing, Route 99 Diner)
    addBox(2290.f, -443.5f, 12.2f, 5.0f, 0.f);
    for (float isl : {-4.2f, 4.2f}) addBox(2290.f + isl, -456.5f, 1.0f, 3.7f, 0.f);
    addBox(2595.f, -442.5f, 18.2f, 4.8f, 0.f);
    addBox(2608.5f, -457.5f, 4.8f, 10.2f, 0.f);
    addBox(2395.f, -445.0f,  9.7f,  4.5f, 0.f);
}

static float smoothstep_clamp(float t) { t = std::clamp(t, 0.f, 1.f); return t * t * (3.f - 2.f * t); }

// Curved Mediterranean Baie des Anges sea-wall edge Z(x): exactly 22 m south of the Promenade des Anglais / Quai des États-Unis / Cap de Nice / Basse Corniche centerline!
// North of shoreZ(x) is the 100% flat Promenade pedestrian esplanade + roadway; South of shoreZ(x) is the stone sea-wall, pebble beach & turquoise sea!
float CityGrid::shoreZ(float x) const {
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

float CityGrid::elevation(float x, float z) const {
    const float sh = shoreZ(x);
    const float inland = z - sh;
    // 1. Mediterranean Sea floor -> gentle pebble beach (plage de galets) -> vertical stone sea-wall -> 100% FLAT Promenade terrace (5.8 m)!
    if (inland < -44.f) return -9.5f;
    if (inland < -22.f) return lerpf(-9.5f, -0.2f, smoothstep_clamp((inland + 44.f) / 22.f));
    if (inland < -4.5f) return lerpf(-0.2f,  1.5f, smoothstep_clamp((inland + 22.f) / 17.5f));
    if (inland <  0.0f) return lerpf( 1.5f,  5.8f, smoothstep_clamp((inland + 4.5f) / 4.5f));

    // Keep entire Baie des Anges seafront roadway (Promenade des Anglais -> Quai des États-Unis -> Rauba-Capeù -> Port -> Cap de Nice -> Basse Corniche) 100% FLAT (0.0 deg camber)!
    const float seaFlat = sstep(42.f, 135.f, inland);

    // 2. Vallée du Paillon natural lowland trough (Masséna -> Garibaldi -> Acropolis -> Pasteur -> A8 Paillon)
    //    Cuts a true river valley separating Colline de Cimiez (West) from Mont Boron & Mont Gros (East)!
    float2 pt = f2(x, z), cl;
    static const float2 PAILLON[5] = {
        {120.f, -305.f}, {645.f, -25.f}, {735.f, 225.f}, {815.f, 455.f}, {910.f, 760.f}
    };
    float dPaillon = 1e9f;
    for (int k = 0; k < 4; k++) dPaillon = std::min(dPaillon, segDist(pt, PAILLON[k], PAILLON[k + 1], cl));
    const float paillonCut = sstep(80.f, 240.f, dPaillon);

    // 3. Keep 1000 m Straight Drag Strip & Autoroute Nord A8 main trunk smoothly cut & graded for 300+ km/h!
    const float dDrag = segDist(pt, f2(DRAG_X0, DRAG_Z), f2(DRAG_X1, DRAG_Z), cl);
    static const float2 A8P[6] = {
        {-1210.f, 595.f}, {310.f, 650.f}, {875.f, 620.f}, {1460.f, 520.f}, {2020.f, 260.f}, {2460.f, 0.f}
    };
    float dA8 = 1e9f;
    for (int k = 0; k < 5; k++) dA8 = std::min(dA8, segDist(pt, A8P[k], A8P[k + 1], cl));
    const float roadCut = sstep(42.f, 155.f, dA8) * sstep(38.f, 128.f, dDrag);

    // 4. Flat alluvial Plaine de Nice (Promenade, Carré d'Or, Masséna, Jean-Médecin, Vieux-Nice, Port Lympia)
    //    Very gentle natural inland rise (+6..+10 m) from seafront up through Gare Thiers & Libération
    const float plainSlope = 9.5f * sstep(-140.f, 520.f, z) * sstep(1620.f, 1260.f, fabsf(x));

    // 5. Colline du Château (IGN 92 m -> ~66 m steep flat-topped limestone rock spur between Vieux-Nice & Port Lympia!)
    //    Strictly masked south of z=-452 & east of x=890 so Quai des États-Unis, Rauba-Capeù & Quai Lunel stay 100% flat!
    const float chx = (x - CHATEAU_X) / 78.f, chz = (z - CHATEAU_Z) / 68.f;
    const float chR2 = chx * chx + chz * chz;
    const float chateau = 60.f * expf(-chR2 * chR2 * 1.15f - chR2 * 0.72f) * sstep(-452.f, -410.f, z) * sstep(890.f, 830.f, x);

    // 6. Mont Boron & Mont Alban Coastal Ridge (IGN 192–222 m -> ~105–128 m wooded headland immediately East of Port Lympia!)
    //    Juts south toward Cap de Nice, rising steeply East of Port Lympia/Riquier and climbed by Moyenne Corniche M6007!
    const float mbSpineX = 1410.f + 0.16f * std::clamp(z, -350.f, 450.f);
    const float mbx = (x - mbSpineX) / 260.f;
    const float mbz = (z - 55.f) / 365.f;
    const float mbMask = sstep(1060.f, 1265.f, x) * sstep(2080.f, 1680.f, x) * seaFlat * paillonCut;
    const float montBoron = (98.f + 26.f * ridge(x * .0024f + 1.3f, z * .0024f - 0.8f, 4))
                          * expf(-(mbx * mbx * 1.10f + mbz * mbz * 0.82f)) * mbMask * sstep(42.f, 155.f, dA8);

    // 7. Colline de Cimiez (IGN 110–135 m -> ~58–68 m rounded residential hill North of Carabacel & West of Vallée du Paillon!)
    //    Boulevard de Cimiez climbs up its southern flank directly toward the Cimiez crest & A8 interchange!
    const float cmx = (x - 315.f) / 265.f, cmz = (z - 495.f) / 185.f;
    const float cimiez = 54.f * expf(-(cmx * cmx + cmz * cmz) * 0.88f) * sstep(185.f, 395.f, z) * paillonCut * sstep(18.f, 95.f, dA8) * sstep(35.f, 120.f, dDrag);

    // 8. Western Terraced Hills (IGN Fabron / La Lanterne / Baumettes / La Madeleine / Saint-Philippe, 80–180 m!)
    //    Rise immediately NW behind West Promenade des Anglais with a natural Vallon de Magnan valley crease around x = -740!
    const float magnanCrease = 1.f - 0.42f * expf(-((x + 740.f) * (x + 740.f)) / (115.f * 115.f));
    const float westRise = sstep(-590.f, -1040.f, x) * sstep(70.f, 260.f, inland) * roadCut * magnanCrease;
    const float westHills = westRise * (56.f + 68.f * ridge((x + 420.f) * .0020f, (z + 180.f) * .0020f, 5));

    // 9. Northern Pre-Alps Amphitheater (IGN Mont Gros 372 m, Rimiez, Mont Chauve) framing Nice & Route 99 from the North!
    const float northBackdrop = sstep(520.f, 1280.f, z) * sstep(18.f, 140.f, inland) * roadCut
                              * (68.f + 165.f * ridge((x + 1053.6f) * .0013f, (z - 570.4f) * .0013f, 6));
    // Eastern Mont Gros / Villefranche coastal hills behind Basse Corniche (x = 1520..2150)
    const float eastBackdrop = sstep(1450.f, 1850.f, x) * sstep(2250.f, 1950.f, x) * sstep(70.f, 260.f, inland) * roadCut
                             * (46.f + 95.f * ridge(x * .0018f, z * .0018f, 5));

    // 10. Bayview Village (Map 2) gentle coastal plateau + northern pine hills behind it
    const float vx = (x - 2460.f) / 520.f, vz = (z + 180.f) / 420.f;
    const float vHill = 4.0f * expf(-(vx * vx + vz * vz) * .90f) * sstep(-440.f, -340.f, z);
    const float vilNorth = sstep(2050.f, 2320.f, x) * sstep(95.f, 560.f, z) * sstep(44.f, 155.f, dA8)
                         * (32.f + 110.f * ridge(x * .0015f, z * .0015f, 5));

    // 11. Smooth elevated hillside bench (~18 m above plain) along Autoroute Nord A8 (descending smoothly into Bayview Village!)
    const float a8Bench = 18.f * (1.f - sstep(28.f, 145.f, dA8)) * sstep(2180.f, 1680.f, x) * sstep(-1280.f, -950.f, x);

    return 5.8f + plainSlope + chateau + montBoron + cimiez + westHills + northBackdrop + eastBackdrop + vHill + vilNorth + a8Bench;
}

float CityGrid::distToStreet(float x, float z, float* outHalf, int* outEdge, int* outZone, float2* outClosest) const {
    const float2 p = f2(x, z);
    float best = 1e9f;
    float bHalf = 7.8f;
    int bEdge = 0;
    int bZone = 0;
    float2 bClosest = p;

    for (int ei = 0; ei < int(edges.size()); ei++) {
        const RoadEdge& e = edges[size_t(ei)];
        for (size_t k = 0; k + 1 < e.pts.size(); k++) {
            float2 cl;
            float d = segDist(p, e.pts[k], e.pts[k + 1], cl);
            if (d < best) {
                best = d; bHalf = e.halfW; bEdge = ei; bZone = e.zone; bClosest = cl;
            }
        }
    }
    if (outHalf) *outHalf = bHalf;
    if (outEdge) *outEdge = bEdge;
    if (outZone) *outZone = bZone;
    if (outClosest) *outClosest = bClosest;
    return best;
}

float CityGrid::distFromAsphalt(float x, float z) const {
    // Open drivable Place Masséna checkerboard plaza!
    float mx = fabsf(x - MASSENA_X) - MASSENA_HX;
    float mz = fabsf(z - MASSENA_Z) - MASSENA_HZ;
    float dMassena = (mx <= 0.f && mz <= 0.f) ? std::max(mx, mz) : hypotf(std::max(mx, 0.f), std::max(mz, 0.f));
    if (dMassena <= 0.f) return dMassena;

    const float2 p = f2(x, z);
    float best = dMassena;
    for (const auto& e : edges) {
        for (size_t k = 0; k + 1 < e.pts.size(); k++) {
            float2 cl;
            float d = segDist(p, e.pts[k], e.pts[k + 1], cl) - e.halfW;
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
    const float lx = dx * s.cs - dz * s.sn; // along local right (+X)
    const float lz = dx * s.sn + dz * s.cs; // along local forward (+Z)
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
    outNormal = f2(0.f, 0.f);
    outPen = 0.f;
    bool hit = false;

    // A. Street corridor + Place Masséna plaza containment (tightened to WALK - 0.35 so frontages at WALK never clip!)
    const float mx = fabsf(x - MASSENA_X) - (MASSENA_HX - radius);
    const float mz = fabsf(z - MASSENA_Z) - (MASSENA_HZ - radius);
    if (!(mx <= 0.f && mz <= 0.f)) {
        const float2 p = f2(x, z);
        float bestExcess = 1e9f;
        float2 bestAnchor = p;
        float bestLimit = 0.f;
        const float walkLim = WALK - 0.35f;

        // 1. Place Masséna plaza boundary
        {
            float cx = std::clamp(x, MASSENA_X - MASSENA_HX, MASSENA_X + MASSENA_HX);
            float cz = std::clamp(z, MASSENA_Z - MASSENA_HZ, MASSENA_Z + MASSENA_HZ);
            float2 cl = f2(cx, cz);
            float d = simd_distance(p, cl);
            float excess = d + radius;
            if (excess < bestExcess) { bestExcess = excess; bestAnchor = cl; bestLimit = 0.f; }
        }

        // 2. All road edges (Azuria Bay, Basse Corniche, Bayview Village & Autoroute Nord A8)
        for (const auto& e : edges) {
            const float corridor = e.halfW + walkLim;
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
        }

        // 3. Intersection round plazas (slightly tighter than building corners so turns stay smooth without entering corner walls)
        for (const auto& n : nodes) {
            float2 np = f2(n.x, n.z);
            float d = simd_distance(p, np);
            float corridor = n.radius + (walkLim - 0.45f);
            float excess = d - (corridor - radius);
            if (excess < bestExcess) {
                bestExcess = excess;
                bestAnchor = np;
                bestLimit = corridor - radius;
            }
        }

        if (bestExcess > 0.f) {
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

    // B. Exact 2D OBB solid collision against all static landmarks, gas stations, monuments AND runtime 3D buildings!
    auto testList = [&](const std::vector<SolidBox>& list) {
        for (const auto& s : list) {
            float2 bn; float pen = 0.f;
            if (resolveObb(x, z, radius, s, bn, pen)) {
                if (!hit || pen > outPen) { outNormal = bn; outPen = pen; }
                hit = true;
            }
        }
    };
    for (int pass = 0; pass < 2; pass++) {
        bool anyBefore = hit;
        testList(staticSolids);
        {
            std::lock_guard<std::mutex> lk(gRuntimeSolidsMu);
            testList(gRuntimeSolids);
        }
        if (!hit && !anyBefore) break;
    }

    return hit;
}

void CityGrid::clampCamera(float& x, float& z) const {
    float2 n; float pen;
    collide(x, z, 0.65f, n, pen);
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

int CityGrid::districtId(float x, float z) const {
    if (x >= vxAt[0] - 35.f) return 7;                       // BAYVIEW VILLAGE (Map 2)
    // Autoroute Nord A8 corridor (North of Nice & viaduct/tunnel to Bayview Village North)
    if (z >= 490.f && x >= -1260.f && x <= 2120.f) return 10;
    if (x >= 1480.f && x < vxAt[0] - 35.f && z >= 120.f) return 10;
    // Dedicated 1000 m Straight Drag Strip (Azuria Bay Nord-Ouest)
    if (x >= DRAG_X0 - 35.f && x <= DRAG_X1 + 20.f && fabsf(z - DRAG_Z) <= 44.f) return 11;
    if (x >= 1005.f && x <= 1520.f && z > 80.f) return 9;    // LACETS DU MONT BORON
    if (x >= 1005.f && x <= 1410.f && z >= -360.f && z <= 80.f) return 8; // DOCKS INDUSTRIELS · DRIFT
    if (x > HWY_X0 + 18.f)   return 6;                       // BASSE CORNICHE · TUNNEL ROUTE 99
    if (inMassena(x, z, 36.f)) return 2;                     // PLACE MASSÉNA
    if (z < shoreZ(x) + 62.f && x < 710.f) return 0;         // PROMENADE DES ANGLAIS
    if (x > 640.f && z < -110.f) return 4;                   // PORT D'AZURIA & CHÂTEAU
    if (x > 260.f && x <= 680.f && z < -110.f) return 1;     // VIEILLE VILLE
    if (z > 280.f) return 5;                                 // CIMIEZ · VOIE MATHIS
    return 3;                                                // JEAN-MÉDECIN · CARRÉ D'OR
}

const char* CityGrid::districtName(float x, float z) const {
    static const char* const D[12] = {
        "PROMENADE DES ANGLAIS", "VIEILLE VILLE", "PLACE MASSÉNA",
        "JEAN-MÉDECIN · CARRÉ D'OR", "PORT D'AZURIA & CHÂTEAU", "CIMIEZ · VOIE MATHIS",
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
    if (direct < 55.f) {
        res.pts = {f2(x0, z0), f2(x1, z1)};
        res.distance = direct;
        res.nextCue = "ARRIVÉE — ENTRER";
        return res;
    }

    int e0 = 0, e1 = 0; float2 p0, p1;
    distToStreet(x0, z0, nullptr, &e0, nullptr, &p0);
    distToStreet(x1, z1, nullptr, &e1, nullptr, &p1);
    const RoadEdge& se = edges[size_t(e0)];
    const RoadEdge& ge = edges[size_t(e1)];

    if (e0 == e1) {
        res.pts = {f2(x0, z0), f2(x1, z1)};
        res.distance = direct;
    } else {
        const int N = int(nodes.size());
        std::vector<float> dist(size_t(N), 1e9f);
        std::vector<int> prev(size_t(N), -1);
        std::vector<int> prevEdge(size_t(N), -1);
        std::vector<uint8_t> vis(size_t(N), 0);

        dist[size_t(se.a)] = simd_distance(p0, nodePos(se.a));
        dist[size_t(se.b)] = simd_distance(p0, nodePos(se.b));

        for (int it = 0; it < N; it++) {
            int u = -1; float best = 1e9f;
            for (int i = 0; i < N; i++) if (!vis[size_t(i)] && dist[size_t(i)] < best) { best = dist[size_t(i)]; u = i; }
            if (u < 0) break;
            vis[size_t(u)] = 1;
            for (int eid : nodes[size_t(u)].adj) {
                const RoadEdge& ed = edges[size_t(eid)];
                int v = (ed.a == u) ? ed.b : ed.a;
                if (!vis[size_t(v)] && dist[size_t(u)] + ed.len < dist[size_t(v)]) {
                    dist[size_t(v)] = dist[size_t(u)] + ed.len;
                    prev[size_t(v)] = u;
                    prevEdge[size_t(v)] = eid;
                }
            }
        }

        float toA = dist[size_t(ge.a)] + simd_distance(nodePos(ge.a), p1);
        float toB = dist[size_t(ge.b)] + simd_distance(nodePos(ge.b), p1);
        int endNode = (toA <= toB) ? ge.a : ge.b;

        std::vector<int> pathNodes, pathEdges;
        for (int cur = endNode; cur >= 0; cur = prev[size_t(cur)]) {
            pathNodes.push_back(cur);
            if (prevEdge[size_t(cur)] >= 0) pathEdges.push_back(prevEdge[size_t(cur)]);
        }
        std::reverse(pathNodes.begin(), pathNodes.end());
        std::reverse(pathEdges.begin(), pathEdges.end());

        res.pts.push_back(f2(x0, z0));
        if (!pathNodes.empty()) {
            float2 firstN = nodePos(pathNodes[0]);
            if (simd_distance(res.pts.back(), firstN) > 8.f) res.pts.push_back(firstN);
        }
        for (size_t i = 0; i < pathEdges.size(); i++) {
            const RoadEdge& ed = edges[size_t(pathEdges[i])];
            const bool forward = (ed.a == pathNodes[i]);
            if (forward) {
                for (size_t k = 1; k < ed.pts.size(); k++)
                    if (simd_distance(res.pts.back(), ed.pts[k]) > 6.f) res.pts.push_back(ed.pts[k]);
            } else {
                for (int k = int(ed.pts.size()) - 2; k >= 0; k--)
                    if (simd_distance(res.pts.back(), ed.pts[size_t(k)]) > 6.f) res.pts.push_back(ed.pts[size_t(k)]);
            }
        }
        if (simd_distance(res.pts.back(), p1) > 6.f) res.pts.push_back(p1);
        if (simd_distance(res.pts.back(), f2(x1, z1)) > 3.f) res.pts.push_back(f2(x1, z1));

        res.distance = 0.f;
        for (size_t i = 1; i < res.pts.size(); i++) res.distance += simd_distance(res.pts[i - 1], res.pts[i]);
    }

    // Turn-by-turn guidance cue from current heading
    const float2 fwd = f2(sinf(yaw), cosf(yaw));
    const float2 rt  = f2(cosf(yaw), -sinf(yaw));
    if (res.pts.size() >= 2) {
        float2 seg0 = res.pts[1] - res.pts[0];
        float len0 = simd_length(seg0);
        if (len0 > 1e-3f) seg0 /= len0;
        const float dot0 = simd_dot(fwd, seg0);
        if (dot0 < -0.35f) {
            res.turnAround = true;
            res.nextCue = "<<< DEMI-TOUR";
            return res;
        }
        // Look ahead along polyline for first significant turn (>32 deg)
        float accum = len0;
        for (size_t i = 1; i + 1 < res.pts.size() && accum < 240.f; i++) {
            float2 a = res.pts[i] - res.pts[i - 1], b = res.pts[i + 1] - res.pts[i];
            float la = simd_length(a), lb = simd_length(b);
            if (la > 1.f && lb > 1.f) {
                a /= la; b /= lb;
                float turnSide = a.x * b.y - a.y * b.x;
                if (fabsf(turnSide) > 0.52f) {
                    const std::string nextSt = streetName((res.pts[i].x + res.pts[i + 1].x) * .5f, (res.pts[i].y + res.pts[i + 1].y) * .5f);
                    char buf[96];
                    snprintf(buf, sizeof buf, "%s DANS %.0f M -> %s", turnSide < 0 ? "À DROITE" : "À GAUCHE", accum, nextSt.c_str());
                    res.nextCue = buf;
                    return res;
                }
            }
            accum += lb;
        }
        float side0 = simd_dot(rt, seg0);
        if (dot0 < 0.55f) res.nextCue = (side0 > 0 ? "À DROITE >>>" : "<<< À GAUCHE");
        else res.nextCue = "TOUT DROIT >>>";
    }
    return res;
}

void buildCityRoadMesh(float shaderHalf, std::vector<Vtx>& verts, std::vector<uint32_t>& idx, std::vector<GridRoadChunk>& chunks) {
    verts.clear(); idx.clear(); chunks.clear();
    const CityGrid& G = cityGrid();
    auto elev = [&](float x, float z) { return G.elevation(x, z); };
    auto normAt = [&](float x, float z) {
        float l = elev(x - 1.f, z), r = elev(x + 1.f, z), d = elev(x, z - 1.f), u = elev(x, z + 1.f);
        return simd_normalize(simd_make_float3((l - r) * .5f, 1.f, (d - u) * .5f));
    };

    // Extrude any curved or straight RoadEdge polyline into a smooth frustum-culled road mesh chunk
    auto addEdgeMesh = [&](const CityGrid::RoadEdge& e) {
        if (e.len < 4.f || e.pts.size() < 2) return;
        const float halfW = e.halfW, F = halfW + VERGE;
        const float a1[8] = {F + 3.4f, F + 3.2f, halfW + .66f, halfW + .61f, halfW + .30f, halfW, halfW * .66f, halfW * .33f};
        float at[17];
        for (int j = 0; j < 8; j++) { at[j] = -a1[j]; at[16 - j] = a1[j]; }
        at[8] = 0.f;

        const int X = 17;
        const float uvScale = shaderHalf / std::max(1.f, halfW);
        const int numSub = (e.zone == 1 || e.zone == 3 || e.len > 650.f) ? 4 : 1; // split long Corniche, A8 & 1000m Drag into 4 frustum-culled chunks
        for (int sub = 0; sub < numSub; sub++) {
            float s0 = e.len * (float(sub) / float(numSub));
            float s1 = e.len * (float(sub + 1) / float(numSub));
            int steps = std::max(4, int(ceilf((s1 - s0) / 9.f)));
            const uint32_t baseV = uint32_t(verts.size());
            const int offI = int(idx.size());
            float2 minP = f2(1e9f, 1e9f), maxP = f2(-1e9f, -1e9f);

            const float rA = G.nodes[size_t(e.a)].radius;
            const float rB = G.nodes[size_t(e.b)].radius;

            for (int i = 0; i <= steps; i++) {
                float s = lerpf(s0, s1, float(i) / float(steps));
                float cx, cz, cyaw;
                G.edgePose(int(&e - G.edges.data()), s, 1, 0.f, cx, cz, cyaw);
                float2 center = f2(cx, cz);
                float2 fwd = f2(sinf(cyaw), cosf(cyaw));
                float2 rt  = f2(fwd.y, -fwd.x);
                minP = simd_min(minP, center);
                maxP = simd_max(maxP, center);

                // Smoothly taper raised curbs and dip road tips underneath the unified intersection disc!
                const float dStart = s;
                const float dEnd   = e.len - s;
                const float curbFade = sstep(rA + 1.5f, rA + 11.f, dStart) * sstep(rB + 1.5f, rB + 11.f, dEnd);
                const float tipFade  = sstep(rA * 0.45f, rA + 3.5f, dStart) * sstep(rB * 0.45f, rB + 3.5f, dEnd);
                const float endDip   = -0.014f * (1.f - tipFade);

                for (int j = 0; j < X; j++) {
                    float d = at[j];
                    // Near intersection corners, pull outer sidewalk skirt inward slightly so adjacent roads never protrude across corners
                    float dEff = d;
                    if (fabsf(d) > halfW + 0.5f) {
                        float over = fabsf(d) - halfW;
                        dEff = (d < 0.f ? -1.f : 1.f) * (halfW + over * lerpf(0.35f, 1.0f, curbFade));
                    }
                    float2 q = center + rt * dEff;
                    float y = elev(q.x, q.y) + 0.032f + endDip;
                    if (j == 0 || j == X - 1) y -= lerpf(0.35f, 1.8f, curbFade);
                    else if (fabsf(d) > halfW + .64f) y += (e.raisedCurb ? .15f : .04f) * curbFade;
                    else y += .014f * (1.f - std::min(1.f, fabsf(d) / std::max(1.f, F))) * tipFade;
                    float3 nn = normAt(q.x, q.y);
                    Vtx v{};
                    v.p = {q.x, y, q.y};
                    v.n = {nn.x, nn.y, nn.z};
                    v.uv = {s + 12.f, d * uvScale};
                    v.col = {0, 128, 0, 0};
                    v.jn = {uint8_t((fwd.x + 1.f) * 127.5f), uint8_t((fwd.y + 1.f) * 127.5f), 0, 0};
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

    // Smooth unified paved intersection apron at every node (handles 3-way, 4-way & angled Nice junctions with zero curb bleed or Z-fighting!)
    auto addNodeDisc = [&](const CityGrid::RoadNode& nd) {
        const int RINGS = 3, SEGS = 24;
        const float R = nd.radius + 2.6f;
        const uint32_t baseV = uint32_t(verts.size());
        const int offI = int(idx.size());
        // Center vertex
        {
            float3 nn = normAt(nd.x, nd.z);
            Vtx v{};
            v.p = {nd.x, elev(nd.x, nd.z) + 0.044f, nd.z};
            v.n = {nn.x, nn.y, nn.z};
            v.uv = {nd.x + 1200.f, 3.0f};
            v.col = {0, 128, 0, 0};
            v.jn = {255, 128, 0, 0};
            verts.push_back(v);
        }
        static const float rFrac[3] = {0.42f, 0.78f, 1.00f};
        static const float rLift[3] = {0.044f, 0.040f, 0.028f};
        for (int r = 1; r <= RINGS; r++) {
            float rad = R * rFrac[r - 1];
            for (int k = 0; k < SEGS; k++) {
                float a = float(k) * 6.2831853f / float(SEGS);
                float x = nd.x + cosf(a) * rad, z = nd.z + sinf(a) * rad;
                float3 nn = normAt(x, z);
                Vtx v{};
                v.p = {x, elev(x, z) + rLift[r - 1], z};
                v.n = {nn.x, nn.y, nn.z};
                v.uv = {x + 1200.f, 3.0f};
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

    for (const auto& e : G.edges) addEdgeMesh(e);
    for (const auto& n : G.nodes) addNodeDisc(n);
}
