// Unified Open-World 2D Road Network — AZURIA BAY & BAYVIEW VILLAGE:
// - Zone 0: AZURIA BAY (inspired by Nice Côte d'Azur: curved Baie des Anges & Promenade des Anglais,
//           Jardin Albert 1er, Place Masséna, Promenade du Paillon, Vieille Ville & Les Ponchettes,
//           Colline du Château, Port d'Azuria, Voie Mathis & dedicated 1000 m Straight Drag Strip!)
// - Zone 1: BASSE CORNICHE / ROUTE 99 (scenic Mediterranean coastal link Port d'Azuria <-> Bayview Village)
// - Zone 2: BAYVIEW VILLAGE (American small-town 3x3 street grid — gas station, motel, diner, zero skyscrapers)
// - Zone 3: AUTOROUTE NORD A8 (high-speed 2x2 northern motorway linking Azuria Bay West/North <-> Bayview Village North!)
// Smooth polyline collision, live street/district lookup & Dijkstra turn-by-turn GPS routing across the full map!
#pragma once
#include "shared.h"
#include <string>
#include <vector>

struct NiceMap;
enum { MATTER_STONE, MATTER_METAL, MATTER_WOOD };
struct CityGrid {
    const NiceMap* real = nullptr;            // set for the true 1:1 Nice: every question is then answered by the measured map
    static constexpr float WALK = 4.2f;       // sidewalk / shoulder width between curb and building frontages
    static constexpr float HWY_Z = -480.f;    // Basse Corniche / Route 99 coastal connector Z reference
    static constexpr float HWY_X0 = 1135.f;   // Cap de Nice / Port Lympia East exit onto Basse Corniche (M6098)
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

    // Dedicated 1000 m Straight Drag Boulevard (Azuria Bay Nord-Ouest)
    static constexpr float DRAG_X0 = -1210.f;
    static constexpr float DRAG_X1 =  -210.f;
    static constexpr float DRAG_Z  =   405.f;

    struct RoadNode {
        float x = 0.f, z = 0.f, y = 5.8f; // explicit IGN-calibrated smooth road elevation (m)
        int zone = 0;       // 0 = Azuria Bay, 2 = Bayview Village, 3 = Autoroute Nord A8
        float radius = 8.5f;
        bool gate = false;  // real town: the street goes on, the map does not
        std::vector<int> adj; // indices into edges
    };

    struct RoadEdge {
        int a = 0, b = 0;
        int zone = 0;       // 0 = Azuria Bay, 1 = Basse Corniche, 2 = Bayview Village, 3 = Autoroute Nord A8
        float halfW = 7.4f;
        int signalA=-1,signalB=-1;
        int signalFor(int dir) const { return dir>0?signalB:signalA; }
        bool seafront = false;      // south/right side opens onto sea promenade
        bool raisedCurb = true;
        bool isMain = false;
        bool oneway = false;        // only from a to b
        bool pedestrian = false;    // paved, no cars
        bool traffic = true;        // cars may use it
        int lanes = 2;              // on the whole carriageway
        float stopA = 20.f, stopB = 20.f; // metres from the node to the stop line
        float stopFor(int dir) const { return dir>0?stopB:stopA; }
        // The real town: how many lanes run one way, and where the middle of the outer or the next one is, metres right of the centre line
        int lanesPerWay() const { return oneway?std::max(1,lanes):std::max(1,lanes/2); }
        float laneAt(bool passing) const { const int n=lanesPerWay(), all=oneway?n:2*n; return ((all-1)*.5f-(passing&&n>1?1:0))*std::min(3.25f,2.f*halfW/all); }
        const char* name = "";
        std::vector<float2> pts;    // polyline from node a -> node b (2+ points; curved streets have 5..14 points)
        std::vector<float> cumLen;  // cumulative arc-length along pts
        float len = 0.f;
        float minX = 0.f, maxX = 0.f, minZ = 0.f, maxZ = 0.f; // precomputed AABB for O(1) reject
    };

    struct SolidBox {
        float cx = 0.f, cz = 0.f;   // world XZ center
        float hx = 1.f, hz = 1.f;   // half-extents along local right (+X) & forward (+Z)
        float cs = 1.f, sn = 0.f;   // cos(yaw), sin(yaw): fwd=(sn,cs), right=(cs,-sn)
        float boundR = 2.f;         // hypot(hx, hz) for O(1) AABB reject
    };
    static SolidBox makeSolid(float cx, float cz, float hx, float hz, float yaw = 0.f) {
        SolidBox b;
        b.cx = cx; b.cz = cz;
        b.hx = std::max(0.2f, hx); b.hz = std::max(0.2f, hz);
        b.cs = cosf(yaw); b.sn = sinf(yaw);
        b.boundR = hypotf(b.hx, b.hz);
        return b;
    }

    // Oriented flat drivable asphalt aprons (Place Masséna, Gas Station forecourts & Port Bike Meet pad!)
    struct OpenZone {
        float cx = 0.f, cz = 0.f;
        float hx = 10.f, hz = 10.f;
        float cs = 1.f, sn = 0.f;
        float y = 5.8f;             // flat elevation matching the adjoining road
        float boundR = 16.f;
    };
    static OpenZone makeOpen(float cx, float cz, float hx, float hz, float yaw, float y) {
        OpenZone z;
        z.cx = cx; z.cz = cz; z.hx = hx; z.hz = hz;
        z.cs = cosf(yaw); z.sn = sinf(yaw); z.y = y;
        z.boundR = hypotf(hx, hz);
        return z;
    }

    // Fast 2D spatial acceleration grid for O(1) road-carved elevation() & distFromAsphalt() queries
    static constexpr int GRID_X = 128;
    static constexpr int GRID_Z = 64;
    static constexpr float GRID_X0 = -1500.f;
    static constexpr float GRID_X1 =  3100.f;
    static constexpr float GRID_Z0 =  -850.f;
    static constexpr float GRID_Z1 =   950.f;
    static constexpr float SOLID_CELL_PAD = 2.5f;
    std::vector<int> cellEdges[GRID_X * GRID_Z];
    std::vector<int> cellNodes[GRID_X * GRID_Z];
    std::vector<int> cellStaticSolids[GRID_X * GRID_Z];

    std::vector<RoadNode> nodes;
    std::vector<RoadEdge> edges;
    std::vector<SolidBox> staticSolids;
    std::vector<SolidBox> parapets;           // walls of the real town that are drawn by what built them, not as road barriers
    std::vector<OpenZone> openZones;
    std::vector<float2> shorePts; // monotonic X seafront road centerline polyline for flat Promenade terrace
    int niceNodeCount = 0;
    int hwyEdgeIdx = -1;
    int dragEdgeIdx = -1;
    std::vector<int> a8Edges;

    CityGrid();
    explicit CityGrid(const NiceMap& map);

    // Thread-safe runtime building OBB registration populated by city.mm when building the 3D city
    void setRuntimeSolids(std::vector<SolidBox> solids) const;

    // Curved Mediterranean Baie des Anges shoreline Z(x) (water lies South of shoreZ(x))
    float shoreZ(float x) const;

    // Smooth road-carved IGN Nice terrain: 0.0 deg lateral road tilt, realistic <=9.5% grades + towering Château/Mont Boron/Cimiez/Fabron hills!
    float elevation(float x, float z) const;

    // Distance outside nearest openZone (<= 0 when inside Place Masséna, Gas Station forecourt or Port Bike Meet pad)
    float distFromOpenZone(float x, float z, float* outY = nullptr, float2* outClosest = nullptr) const;

    // How much the surface slows a bike and throws up dirt: 0 tarmac and paving .. 1 grass or pebbles
    float roughness(float x, float z) const;
    // Extra height over elevation(): the kerb
    float kerb(float x, float z) const;
    // The same for the land mesh, which has to stay hidden under tarmac and pavements
    float landOffset(float x, float z) const;
    // The real town has roads above and below one another. What carries a wheel at height y, kerbs included; roughness and walls for whoever is at that height
    float surface(float x, float z, float y) const;
    int matter(float x, float z, float y) const;          // what stands next to this spot, for the ear: a MATTER_ value
    float roughness(float x, float z, float y) const;
    bool collide(float& x, float& z, float y, float radius, float2& outNormal, float& outPen) const;
    bool onFastRoad(float x, float z, float y) const;
    bool fastRoadPose(float& x, float& z, float y, float& yaw) const;    // the middle of the fast road one is on
    // Where free roam begins
    void startPose(float& x, float& z, float& yaw) const;
    // The nearest place on a street to go on from, heading as before. In the real town in the right lane, and never against a one-way sign
    void backOnStreet(float& x, float& z, float& yaw) const;
    // The street that runs along dir at p, at most out metres beyond its kerbs: its index, or -1. centre = metres from p to its centre line, to the right of dir
    int streetAlong(float2 p, float2 dir, float out, float& centre) const;
    // Real town only: a closed loop through the real streets, for races. Empty or unknown = the long lap of the map
    std::vector<float2> raceLoop(const std::string& route) const;
    // A place on Earth, for the real town
    static float2 placeAt(double lat, double lon);

    // Zone helpers
    bool inVillage(float x, float z) const { (void)z; return !real && x >= vxAt[0] - 35.f; }
    bool onHighway(float x, float z) const {
        if (real) return false;
        if (z > 475.f && x > -1260.f && x < 2480.f) return true; // Autoroute Nord A8
        return x > HWY_X0 + 18.f && x < HWY_X1 - 18.f;
    }
    bool inMassena(float x, float z, float pad = 0.f) const {
        return !real && fabsf(x - MASSENA_X) <= MASSENA_HX + pad && fabsf(z - MASSENA_Z) <= MASSENA_HZ + pad;
    }
    // Tunnel acoustic trigger: Basse Corniche Tunnel, Voie Mathis underpass & Autoroute A8 Tunnel
    bool inTunnel(float x,float z) const { return !real && cityShelter(x,z); }

    // Closest point & distance to the nearest road centerline across Azuria Bay + A8 + Basse Corniche + Bayview Village
    void streetDistances(float x0,float z0,float step,int size,float* out,int stride) const;
    float distToStreet(float x, float z, float* outHalf = nullptr, int* outEdge = nullptr, int* outZone = nullptr, float2* outClosest = nullptr) const;

    // Distance past the asphalt edge (<= 0 when on asphalt, Place Masséna, or Gas Station forecourt; 0..WALK on sidewalk; > WALK off-road)
    float distFromAsphalt(float x, float z) const;

    // Village block bounds (Map 2 American village)
    void villageBlockBounds(int col, int row, float& x0, float& x1, float& z0, float& z1, float extraInset = 0.f) const;

    // Smooth collision keeping bikes outside ALL buildings, landmarks, gas pump islands, and cliffs while allowing entry into all gas forecourts!
    bool collide(float& x, float& z, float radius, float2& outNormal, float& outPen) const;

    // Keep chase/crash camera outside buildings & cliffs
    void clampCamera(float& x, float& z) const;
    float houseGap(float x, float z) const;          // metres to the nearest house front of the measured map, negative inside; very large = none near

    // Sample position & yaw along any road edge (dir = +1 from a->b, -1 from b->a)
    void edgePose(int edgeIdx, float sAlong, int dir, float lane, float& outX, float& outZ, float& outYaw) const;

    // Live 2D district & street name across Nice, Basse Corniche / Route 99, and Bayview Village
    int districtId(float x, float z) const;
    const char* districtName(float x, float z) const;
    std::string streetName(float x, float z) const;

    int nearestNode(float x, float z) const;
    float2 nodePos(int id) const { return simd_make_float2(nodes[size_t(id)].x, nodes[size_t(id)].z); }

    // Shortest-path 2D GPS route along the complete Nice + A8 + Route 99 + Bayview Village road network
    struct GpsRoute {
        std::vector<float2> pts;
        float distance = 0.f;
        float turnDist = 0.f;       // distance (m) to the upcoming turn or arrival
        int turnDir = 0;            // 0=straight, 1=right, -1=left, 2=u-turn, 3=arrived
        std::string nextStreet;     // upcoming street or destination name
        std::string nextCue;        // formatted turn-by-turn French instruction
        bool turnAround = false;
    };
    GpsRoute route(float x0, float z0, float yaw, float x1, float z1) const;
};

struct GridRoadChunk { float4 bound; int offset, count; float reach = 2600.f; };
void buildNiceRoadMesh(const CityGrid& G, std::vector<Vtx>& verts, std::vector<uint32_t>& idx, std::vector<GridRoadChunk>& chunks);
void buildCityRoadMesh(const CityGrid& G, float shaderHalf, std::vector<Vtx>& verts, std::vector<uint32_t>& idx, std::vector<GridRoadChunk>& chunks);

const CityGrid& cityGrid();                          // the town being ridden in
const CityGrid& cityGridOf(const std::string& track);// the town of a track: "nice" is the real one, everything else Azuria Bay
void setNiceFolder(const std::string& assets);      // where the map of the real town lies; called once, before the first question
void enterCity(const std::string& track);            // makes it the one cityGrid() returns
