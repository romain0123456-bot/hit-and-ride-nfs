// Unified Open-World 2D Road Network:
// - Zone 0: NICE — CÔTE D'AZUR (organic non-square Mediterranean seafront city inspired by real Nice:
//           curved Baie des Anges & Promenade des Anglais, Place Masséna open checkerboard plaza,
//           angled Avenue Jean-Médecin & Promenade du Paillon / Félix Faure, Vieille Ville,
//           Colline du Château limestone headland, Port de Nice, and curved northern Voie Mathis!)
// - Zone 1: BASSE CORNICHE / ROUTE 99 (1.2 km scenic Mediterranean coastal road linking Port de Nice <-> Bayview Village)
// - Zone 2: BAYVIEW VILLAGE (American small-town 3x3 street grid — gas station, motel, diner, zero skyscrapers)
// Smooth polyline collision, live street/district lookup & Dijkstra turn-by-turn GPS routing across the full map!
#pragma once
#include "shared.h"
#include <string>
#include <vector>

struct CityGrid {
    static constexpr float WALK = 4.2f;       // sidewalk / shoulder width between curb and building frontages
    static constexpr float HWY_Z = -480.f;    // Basse Corniche / Route 99 coastal connector Z reference
    static constexpr float HWY_X0 = 980.f;    // Port de Nice East exit
    static constexpr float HWY_X1 = 2160.f;   // Bayview Village West entrance
    static constexpr float HWY_HALF = 8.0f;   // Coastal road tarmac half-width

    // Bayview Village 3x3 grid constants (preserved for Map 2)
    static constexpr int VX = 3;
    static constexpr int VZ = 3;
    float vxAt[VX]   = {2160.f, 2460.f, 2760.f};
    float vzAt[VZ]   = {-480.f, -240.f, 0.f};
    float vxHalf[VX] = {6.8f, 7.0f, 6.8f};
    float vzHalf[VZ] = {8.0f, 6.6f, 6.6f};

    // Place Masséna open drivable Mediterranean checkerboard plaza (center + half-extents)
    static constexpr float MASSENA_X  = 120.f;
    static constexpr float MASSENA_Z  = -305.f;
    static constexpr float MASSENA_HX = 42.f;
    static constexpr float MASSENA_HZ = 28.f;

    // Colline du Château headland center
    static constexpr float CHATEAU_X = 745.f;
    static constexpr float CHATEAU_Z = -355.f;

    struct RoadNode {
        float x = 0.f, z = 0.f;
        int zone = 0;       // 0 = Nice, 2 = Bayview Village
        float radius = 8.5f;
        std::vector<int> adj; // indices into edges
    };

    struct RoadEdge {
        int a = 0, b = 0;
        int zone = 0;       // 0 = Nice, 1 = Basse Corniche / Route 99, 2 = Bayview Village
        float halfW = 7.4f;
        bool seafront = false;      // south/right side opens onto sea promenade
        bool raisedCurb = true;
        bool isMain = false;
        const char* name = "";
        std::vector<float2> pts;    // polyline from node a -> node b (2+ points; curved streets have 5..14 points)
        std::vector<float> cumLen;  // cumulative arc-length along pts
        float len = 0.f;
    };

    std::vector<RoadNode> nodes;
    std::vector<RoadEdge> edges;
    int niceNodeCount = 0;
    int hwyEdgeIdx = -1;

    CityGrid();

    // Curved Mediterranean Baie des Anges shoreline Z(x) (water lies South of shoreZ(x))
    float shoreZ(float x) const;

    // Smooth Mediterranean coastal city + Colline du Château + Cimiez hills + Corniche + Bayview Village terrain
    float elevation(float x, float z) const;

    // Zone helpers
    bool inVillage(float x, float z) const { (void)z; return x >= vxAt[0] - 35.f; }
    bool onHighway(float x, float z) const { (void)z; return x > HWY_X0 + 18.f && x < HWY_X1 - 18.f; }
    bool inMassena(float x, float z, float pad = 0.f) const {
        return fabsf(x - MASSENA_X) <= MASSENA_HX + pad && fabsf(z - MASSENA_Z) <= MASSENA_HZ + pad;
    }
    // Tunnel acoustic trigger: Basse Corniche Tunnel (x=1360..1780) & Voie Mathis underpass (x=-220..120, z=525..620)
    bool inTunnel(float x, float z) const {
        const bool cornicheTun = (x >= 1360.f && x <= 1780.f && fabsf(z - (-458.f)) < 38.f);
        const bool mathisTun   = (x >= -220.f && x <= 120.f && z >= 525.f && z <= 620.f);
        return cornicheTun || mathisTun;
    }

    // Closest point & distance to the nearest road centerline across Nice + Basse Corniche + Bayview Village
    float distToStreet(float x, float z, float* outHalf = nullptr, int* outEdge = nullptr, int* outZone = nullptr, float2* outClosest = nullptr) const;

    // Distance past the asphalt edge (<= 0 when on asphalt or Place Masséna plaza, 0..WALK on sidewalk, > WALK off-road)
    float distFromAsphalt(float x, float z) const;

    // Village block bounds (Map 2 American village)
    void villageBlockBounds(int col, int row, float& x0, float& x1, float& z0, float& z1, float extraInset = 0.f) const;

    // Smooth collision keeping bikes on Nice streets, Place Masséna, Basse Corniche & Bayview Village
    bool collide(float& x, float& z, float radius, float2& outNormal, float& outPen) const;

    // Keep chase/crash camera outside buildings & cliffs
    void clampCamera(float& x, float& z) const;

    // Sample position & yaw along any road edge (dir = +1 from a->b, -1 from b->a)
    void edgePose(int edgeIdx, float sAlong, int dir, float lane, float& outX, float& outZ, float& outYaw) const;

    // Live 2D district & street name across Nice, Basse Corniche / Route 99, and Bayview Village
    int districtId(float x, float z) const;
    const char* districtName(float x, float z) const;
    std::string streetName(float x, float z) const;

    int nearestNode(float x, float z) const;
    float2 nodePos(int id) const { return simd_make_float2(nodes[size_t(id)].x, nodes[size_t(id)].z); }

    // Shortest-path 2D GPS route along the complete Nice + Route 99 + Bayview Village road network
    struct GpsRoute {
        std::vector<float2> pts;
        float distance = 0.f;
        std::string nextCue;
        bool turnAround = false;
    };
    GpsRoute route(float x0, float z0, float yaw, float x1, float z1) const;
};

struct GridRoadChunk { float4 bound; int offset, count; };
void buildCityRoadMesh(float shaderHalf, std::vector<Vtx>& verts, std::vector<uint32_t>& idx, std::vector<GridRoadChunk>& chunks);

const CityGrid& cityGrid();
