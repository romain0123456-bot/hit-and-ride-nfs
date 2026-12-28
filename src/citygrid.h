// Neon Bay City true open-world 2D street grid: 6 parallel E-W avenues x 7 parallel N-S streets (42 intersections, 30 city blocks, ~20 km of interconnected streets), O(1) block collision, live street/district lookup & Dijkstra turn-by-turn GPS routing.
#pragma once
#include "shared.h"
#include <string>
#include <vector>

struct CityGrid {
    static constexpr int NX = 7;              // 7 parallel North-South streets (x = -960 .. +960, 320 m spacing)
    static constexpr int NZ = 6;              // 6 parallel East-West avenues  (z = -480 .. +720, 240 m spacing)
    static constexpr float WALK = 4.2f;       // sidewalk width between curb and building storefronts

    float xAt[NX]  = {-960.f, -640.f, -320.f, 0.f, 320.f, 640.f, 960.f};
    float zAt[NZ]  = {-480.f, -240.f, 0.f, 240.f, 480.f, 720.f};
    float xHalf[NX]= {7.8f, 7.2f, 7.4f, 8.4f, 7.4f, 7.2f, 7.8f};
    float zHalf[NZ]= {8.4f, 7.4f, 7.8f, 8.4f, 7.4f, 8.4f};

    const char* xName[NX] = {
        "WEST DOCKS WAY", "JACKALS STREET", "MARKET WEST AVE",
        "CENTRAL PLAZA BLVD", "APEX TOWER ST", "OLD QUAY ROAD", "EAST BAYSIDE BLVD"
    };
    const char* zName[NZ] = {
        "HARBOUR BOULEVARD", "OLD TOWN AVENUE", "MIDTOWN BOULEVARD",
        "DOWNTOWN GRAND AVE", "NEON MARKET ST", "NORTH RING EXPWY"
    };

    // World bounds of the drivable street network
    float minX() const { return xAt[0] - xHalf[0] - WALK; }
    float maxX() const { return xAt[NX-1] + xHalf[NX-1] + WALK; }
    float minZ() const { return zAt[0] - zHalf[0] - WALK; }
    float maxZ() const { return zAt[NZ-1] + zHalf[NZ-1] + WALK; }

    // Smooth urban terrain elevation matching Track::base for CITY
    float elevation(float x, float z) const;

    // Exact signed/unsigned distance to the nearest street centerline of the 6x7 grid (returns half-width of that street too)
    float distToStreet(float x, float z, float* outHalf = nullptr, bool* outIsEW = nullptr, int* outIdx = nullptr) const;

    // Distance past the asphalt edge (<= 0 when on asphalt, 0..WALK on sidewalk, > WALK inside building block)
    float distFromAsphalt(float x, float z) const;

    // True 2D block rectangle for block (col in 0..NX-2, row in 0..NZ-2) — solid building footprint inside sidewalks
    void blockBounds(int col, int row, float& x0, float& x1, float& z0, float& z1, float extraInset = 0.f) const;

    // O(1) collision against all 30 solid city building blocks & outer city perimeter/harbour quay
    bool collide(float& x, float& z, float radius, float2& outNormal, float& outPen) const;

    // Keep chase/crash camera outside building blocks & waterfront edge
    void clampCamera(float& x, float& z) const;

    // Live 2D district & street name at any world coordinate (x, z)
    int districtId(float x, float z) const;
    const char* districtName(float x, float z) const;
    std::string streetName(float x, float z) const;

    // Find nearest intersection node (0 .. NX*NZ-1)
    int nearestNode(float x, float z) const;
    float2 nodePos(int id) const { return simd_make_float2(xAt[id % NX], zAt[id / NX]); }

    // Shortest-path 2D GPS route along the 42-intersection street network (Dijkstra)
    struct GpsRoute {
        std::vector<float2> pts;              // (x, z) polyline from start -> intersections -> target
        float distance = 0.f;                 // exact road distance in metres
        std::string nextCue;                  // "AHEAD", "TURN LEFT ON ...", "TURN RIGHT ON ...", "U-TURN", "ARRIVED!"
        bool turnAround = false;
    };
    GpsRoute route(float x0, float z0, float yaw, float x1, float z1) const;
};

struct GridRoadChunk { float4 bound; int offset, count; };
void buildCityRoadMesh(float shaderHalf, std::vector<Vtx>& verts, std::vector<uint32_t>& idx, std::vector<GridRoadChunk>& chunks);

const CityGrid& cityGrid();
