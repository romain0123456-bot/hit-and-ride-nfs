// Unified Open-World 2D Road Network:
// - Zone 1: NEON BAY CITY (6 parallel E-W avenues x 7 N-S streets, 42 intersections, 30 blocks)
// - Connector: ROUTE 99 / BAYVIEW HIGHWAY (1.2 km scenic coastal highway linking City <-> Village)
// - Zone 2: BAYVIEW VILLAGE (American small-town 3x3 street grid, 9 intersections, 4 blocks — gas station, motel, diner, zero skyscrapers)
// O(1) block collision, live street/district lookup & 51-node Dijkstra turn-by-turn GPS routing across both maps!
#pragma once
#include "shared.h"
#include <string>
#include <vector>

struct CityGrid {
    static constexpr int NX = 7;              // City: 7 parallel North-South streets (x = -960 .. +960, 320 m spacing)
    static constexpr int NZ = 6;              // City: 6 parallel East-West avenues  (z = -480 .. +720, 240 m spacing)
    static constexpr int VX = 3;              // Village: 3 North-South streets      (x = 2160 .. 2760, 300 m spacing)
    static constexpr int VZ = 3;              // Village: 3 East-West streets        (z = -480 .. 0, 240 m spacing)
    static constexpr int CITY_NODES = NX * NZ;           // 42
    static constexpr int VIL_NODES  = VX * VZ;           // 9
    static constexpr int TOTAL_NODES = CITY_NODES + VIL_NODES; // 51

    static constexpr float WALK = 4.2f;       // sidewalk / shoulder width between curb and building frontages
    static constexpr float HWY_Z = -480.f;    // Route 99 Coastal Highway Z centerline
    static constexpr float HWY_X0 = 960.f;    // City East exit (Harbour Blvd x East Bayside)
    static constexpr float HWY_X1 = 2160.f;   // Bayview Village West entrance (Route 99 Main St x West Village Rd)
    static constexpr float HWY_HALF = 8.0f;   // Highway tarmac half-width (2 wide lanes + shoulders)

    float xAt[NX]   = {-960.f, -640.f, -320.f, 0.f, 320.f, 640.f, 960.f};
    float zAt[NZ]   = {-480.f, -240.f, 0.f, 240.f, 480.f, 720.f};
    float xHalf[NX] = {7.8f, 7.2f, 7.4f, 8.4f, 7.4f, 7.2f, 7.8f};
    float zHalf[NZ] = {8.4f, 7.4f, 7.8f, 8.4f, 7.4f, 8.4f};

    float vxAt[VX]   = {2160.f, 2460.f, 2760.f};
    float vzAt[VZ]   = {-480.f, -240.f, 0.f};
    float vxHalf[VX] = {6.8f, 7.0f, 6.8f};
    float vzHalf[VZ] = {8.0f, 6.6f, 6.6f};

    const char* xName[NX] = {
        "WEST DOCKS WAY", "JACKALS STREET", "MARKET WEST AVE",
        "CENTRAL PLAZA BLVD", "APEX TOWER ST", "OLD QUAY ROAD", "EAST BAYSIDE BLVD"
    };
    const char* zName[NZ] = {
        "HARBOUR BOULEVARD", "OLD TOWN AVENUE", "MIDTOWN BOULEVARD",
        "DOWNTOWN GRAND AVE", "NEON MARKET ST", "NORTH RING EXPWY"
    };
    const char* vxName[VX] = {
        "WEST VILLAGE RD", "STATION ROAD", "BAYVIEW EAST RD"
    };
    const char* vzName[VZ] = {
        "ROUTE 99 MAIN ST", "MOTEL LANE", "PINEWOOD AVENUE"
    };

    // City drivable bounds
    float minX() const { return xAt[0] - xHalf[0] - WALK; }
    float maxX() const { return xAt[NX - 1] + xHalf[NX - 1] + WALK; }
    float minZ() const { return zAt[0] - zHalf[0] - WALK; }
    float maxZ() const { return zAt[NZ - 1] + zHalf[NZ - 1] + WALK; }

    // Village drivable bounds
    float vMinX() const { return vxAt[0] - vxHalf[0] - WALK; }
    float vMaxX() const { return vxAt[VX - 1] + vxHalf[VX - 1] + WALK; }
    float vMinZ() const { return vzAt[0] - vzHalf[0] - WALK; }
    float vMaxZ() const { return vzAt[VZ - 1] + vzHalf[VZ - 1] + WALK; }

    // Full connected world bounds (City + Route 99 Highway + Bayview Village)
    float worldMinX() const { return minX(); }
    float worldMaxX() const { return vMaxX(); }
    float worldMinZ() const { return minZ(); }
    float worldMaxZ() const { return maxZ(); }

    bool inVillage(float x, float z) const { (void)z; return x >= vMinX() - 20.f; }
    bool onHighway(float x, float z) const { (void)z; return x > maxX() + 10.f && x < vMinX() - 10.f; }

    // Smooth coastal metropolis + highway + village terrain elevation matching Track::base for CITY
    float elevation(float x, float z) const;

    // Exact distance to the nearest street centerline across City + Highway + Village
    float distToStreet(float x, float z, float* outHalf = nullptr, bool* outIsEW = nullptr, int* outIdx = nullptr, int* outZone = nullptr) const;

    // Distance past the asphalt edge (<= 0 when on asphalt, 0..WALK on sidewalk/shoulder, > WALK inside block)
    float distFromAsphalt(float x, float z) const;

    // Solid building rectangle for City block (col in 0..NX-2, row in 0..NZ-2)
    void blockBounds(int col, int row, float& x0, float& x1, float& z0, float& z1, float extraInset = 0.f) const;

    // Solid building rectangle for Village block (col in 0..VX-2, row in 0..VZ-2)
    void villageBlockBounds(int col, int row, float& x0, float& x1, float& z0, float& z1, float extraInset = 0.f) const;

    // O(1) collision against all 30 city blocks, Route 99 coastal corridor, and 4 village blocks
    bool collide(float& x, float& z, float radius, float2& outNormal, float& outPen) const;

    // Keep chase/crash camera outside building blocks & waterfront edge
    void clampCamera(float& x, float& z) const;

    // Live 2D district & street name across City, Route 99 Highway, and Bayview Village
    int districtId(float x, float z) const;
    const char* districtName(float x, float z) const;
    std::string streetName(float x, float z) const;

    // Intersection nodes (0..41 = City, 42..50 = Village)
    int nearestNode(float x, float z) const;
    float2 nodePos(int id) const {
        if (id < CITY_NODES) return simd_make_float2(xAt[id % NX], zAt[id / NX]);
        int v = id - CITY_NODES;
        return simd_make_float2(vxAt[v % VX], vzAt[v / VX]);
    }

    // Shortest-path 2D GPS route along the 51-node network (City + Route 99 Highway + Bayview Village)
    struct GpsRoute {
        std::vector<float2> pts;              // (x, z) polyline from start -> intersections -> target
        float distance = 0.f;                 // exact road distance in metres
        std::string nextCue;                  // "AHEAD", "TURN LEFT IN ... -> ...", "TURN RIGHT ...", "ARRIVED!"
        bool turnAround = false;
    };
    GpsRoute route(float x0, float z0, float yaw, float x1, float z1) const;
};

struct GridRoadChunk { float4 bound; int offset, count; };
void buildCityRoadMesh(float shaderHalf, std::vector<Vtx>& verts, std::vector<uint32_t>& idx, std::vector<GridRoadChunk>& chunks);

const CityGrid& cityGrid();
