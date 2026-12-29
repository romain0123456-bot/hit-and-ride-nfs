// Implementation of Unified Open-World Road Network: Neon Bay City (6x7 grid) + Route 99 Coastal Highway (1.2 km) + Bayview Village (3x3 American village grid), O(1) collision & 51-node Dijkstra GPS router.
#include "citygrid.h"
#include <algorithm>
#include <cmath>
#include <limits>

const CityGrid& cityGrid() {
    static const CityGrid G;
    return G;
}

float CityGrid::elevation(float x, float z) const {
    float q = z + 545.f;
    if (q < 0.f) return -9.f;
    // Neon Bay City gentle terraced bay hill
    float hx = (x - 160.f) / 560.f;
    float hz = (z - 320.f) / 480.f;
    float hill = 19.f * expf(-(hx * hx + hz * hz) * .85f);
    // Gentle rolling plateau under Bayview Village (x = 2460, z = -240)
    float vx = (x - 2460.f) / 520.f;
    float vz = (z + 180.f) / 420.f;
    float vHill = 4.2f * expf(-(vx * vx + vz * vz) * .90f);
    // Keep mountain ring cleanly outside City, Route 99 Highway, and Bayview Village
    float dCity = sqrtf(x * x + (z - 220.f) * (z - 220.f));
    float dVil  = sqrtf((x - 2460.f) * (x - 2460.f) + (z + 240.f) * (z + 240.f));
    float cxHwy = std::clamp(x, HWY_X0, HWY_X1);
    float dHwy  = hypotf(x - cxHwy, (z - HWY_Z) * 1.4f);
    float dNet  = std::min({dCity, dVil + 420.f, dHwy + 1100.f});
    float far = sstep(1550.f, 3200.f, dNet);
    return 6.8f + hill + vHill + far * (30.f + 220.f * ridge((x + 1053.6f) * .0011f, (z - 570.4f) * .0011f, 7));
}

float CityGrid::distToStreet(float x, float z, float* outHalf, bool* outIsEW, int* outIdx, int* outZone) const {
    float best = 1e9f;
    float bHalf = 7.8f;
    bool bEW = true;
    int bIdx = 0;
    int bZone = 0; // 0 = City, 1 = Route 99 Highway, 2 = Bayview Village

    // 1. Neon Bay City: 6 E-W avenues & 7 N-S streets
    const float cx = std::clamp(x, xAt[0], xAt[NX - 1]);
    const float dxCap = x - cx;
    for (int r = 0; r < NZ; r++) {
        const float d = hypotf(dxCap, z - zAt[r]);
        if (d < best) { best = d; bHalf = zHalf[r]; bEW = true; bIdx = r; bZone = 0; }
    }
    const float cz = std::clamp(z, zAt[0], zAt[NZ - 1]);
    const float dzCap = z - cz;
    for (int c = 0; c < NX; c++) {
        const float d = hypotf(x - xAt[c], dzCap);
        if (d < best) { best = d; bHalf = xHalf[c]; bEW = false; bIdx = c; bZone = 0; }
    }

    // 2. Route 99 Coastal Highway linking City (960, -480) <-> Bayview Village (2160, -480)
    {
        const float hx = std::clamp(x, HWY_X0, HWY_X1);
        const float d = hypotf(x - hx, z - HWY_Z);
        if (d < best) { best = d; bHalf = HWY_HALF; bEW = true; bIdx = 0; bZone = 1; }
    }

    // 3. Bayview Village: 3 E-W streets & 3 N-S streets
    const float vcx = std::clamp(x, vxAt[0], vxAt[VX - 1]);
    const float vdx = x - vcx;
    for (int r = 0; r < VZ; r++) {
        const float d = hypotf(vdx, z - vzAt[r]);
        if (d < best) { best = d; bHalf = vzHalf[r]; bEW = true; bIdx = r; bZone = 2; }
    }
    const float vcz = std::clamp(z, vzAt[0], vzAt[VZ - 1]);
    const float vdz = z - vcz;
    for (int c = 0; c < VX; c++) {
        const float d = hypotf(x - vxAt[c], vdz);
        if (d < best) { best = d; bHalf = vxHalf[c]; bEW = false; bIdx = c; bZone = 2; }
    }

    if (outHalf) *outHalf = bHalf;
    if (outIsEW) *outIsEW = bEW;
    if (outIdx)  *outIdx  = bIdx;
    if (outZone) *outZone = bZone;
    return best;
}

float CityGrid::distFromAsphalt(float x, float z) const {
    float best = 1e9f;
    // City
    const float cx = std::clamp(x, xAt[0], xAt[NX - 1]);
    const float dxCap = x - cx;
    for (int r = 0; r < NZ; r++) {
        float d = hypotf(dxCap, z - zAt[r]) - zHalf[r];
        if (d < best) best = d;
    }
    const float cz = std::clamp(z, zAt[0], zAt[NZ - 1]);
    const float dzCap = z - cz;
    for (int c = 0; c < NX; c++) {
        float d = hypotf(x - xAt[c], dzCap) - xHalf[c];
        if (d < best) best = d;
    }
    // Route 99 Highway
    {
        const float hx = std::clamp(x, HWY_X0, HWY_X1);
        float d = hypotf(x - hx, z - HWY_Z) - HWY_HALF;
        if (d < best) best = d;
    }
    // Bayview Village
    const float vcx = std::clamp(x, vxAt[0], vxAt[VX - 1]);
    const float vdx = x - vcx;
    for (int r = 0; r < VZ; r++) {
        float d = hypotf(vdx, z - vzAt[r]) - vzHalf[r];
        if (d < best) best = d;
    }
    const float vcz = std::clamp(z, vzAt[0], vzAt[VZ - 1]);
    const float vdz = z - vcz;
    for (int c = 0; c < VX; c++) {
        float d = hypotf(x - vxAt[c], vdz) - vxHalf[c];
        if (d < best) best = d;
    }
    return best;
}

void CityGrid::blockBounds(int col, int row, float& x0, float& x1, float& z0, float& z1, float extraInset) const {
    x0 = xAt[col]     + xHalf[col]     + WALK + extraInset;
    x1 = xAt[col + 1] - xHalf[col + 1] - WALK - extraInset;
    z0 = zAt[row]     + zHalf[row]     + WALK + extraInset;
    z1 = zAt[row + 1] - zHalf[row + 1] - WALK - extraInset;
}

void CityGrid::villageBlockBounds(int col, int row, float& x0, float& x1, float& z0, float& z1, float extraInset) const {
    x0 = vxAt[col]     + vxHalf[col]     + WALK + extraInset;
    x1 = vxAt[col + 1] - vxHalf[col + 1] - WALK - extraInset;
    z0 = vzAt[row]     + vzHalf[row]     + WALK + extraInset;
    z1 = vzAt[row + 1] - vzHalf[row + 1] - WALK - extraInset;
}

bool CityGrid::collide(float& x, float& z, float radius, float2& outNormal, float& outPen) const {
    bool hit = false;
    outNormal = simd_make_float2(0.f, 0.f);
    outPen = 0.f;

    auto pushWall = [&](float pen, float nx, float nz) {
        if (pen > outPen) { outPen = pen; outNormal = simd_make_float2(nx, nz); }
        hit = true;
    };

    const float hwyLoZ = HWY_Z - HWY_HALF - WALK + radius;
    const float hwyHiZ = HWY_Z + HWY_HALF + WALK - radius;
    const bool inHwyBand = (z >= hwyLoZ - 0.1f && z <= hwyHiZ + 0.1f);

    // 1. Outer perimeter per zone, with open Highway portals connecting City East <-> Route 99 <-> Village West
    if (x <= maxX() + 0.5f) {
        const float loX = minX() + radius, hiX = maxX() - radius;
        const float loZ = minZ() + radius, hiZ = maxZ() - radius;
        if (x < loX) { float p = loX - x; x = loX; pushWall(p, 1.f, 0.f); }
        if (z < loZ) { float p = loZ - z; z = loZ; pushWall(p, 0.f, 1.f); }
        if (z > hiZ) { float p = z - hiZ; z = hiZ; pushWall(p, 0.f, -1.f); }
        if (x > hiX && !inHwyBand) { float p = x - hiX; x = hiX; pushWall(p, -1.f, 0.f); }
        if (x > hiX && inHwyBand) {
            if (z < hwyLoZ) { float p = hwyLoZ - z; z = hwyLoZ; pushWall(p, 0.f, 1.f); }
            if (z > hwyHiZ) { float p = z - hwyHiZ; z = hwyHiZ; pushWall(p, 0.f, -1.f); }
        }
    } else if (x < vMinX() - 0.5f) {
        // Route 99 Coastal Highway corridor (open East-West, bounded North embankment & South coastal guardrail)
        if (z < hwyLoZ) { float p = hwyLoZ - z; z = hwyLoZ; pushWall(p, 0.f, 1.f); }
        if (z > hwyHiZ) { float p = z - hwyHiZ; z = hwyHiZ; pushWall(p, 0.f, -1.f); }
        return hit;
    } else {
        // Bayview Village outer boundaries (open West portal onto Route 99)
        const float loX = vMinX() + radius, hiX = vMaxX() - radius;
        const float loZ = vMinZ() + radius, hiZ = vMaxZ() - radius;
        if (x > hiX) { float p = x - hiX; x = hiX; pushWall(p, -1.f, 0.f); }
        if (z < loZ) { float p = loZ - z; z = loZ; pushWall(p, 0.f, 1.f); }
        if (z > hiZ) { float p = z - hiZ; z = hiZ; pushWall(p, 0.f, -1.f); }
        if (x < loX && !inHwyBand) { float p = loX - x; x = loX; pushWall(p, 1.f, 0.f); }
        if (x < loX && inHwyBand) {
            if (z < hwyLoZ) { float p = hwyLoZ - z; z = hwyLoZ; pushWall(p, 0.f, 1.f); }
            if (z > hwyHiZ) { float p = z - hwyHiZ; z = hwyHiZ; pushWall(p, 0.f, -1.f); }
        }
    }

    auto collideRect = [&](float x0, float x1, float z0, float z1) {
        const float bx0 = x0 - radius, bx1 = x1 + radius;
        const float bz0 = z0 - radius, bz1 = z1 + radius;
        if (x > bx0 && x < bx1 && z > bz0 && z < bz1) {
            const float dL = x - bx0, dR = bx1 - x, dB = z - bz0, dT = bz1 - z;
            const float m = std::min({dL, dR, dB, dT});
            if (m == dL)      { x = bx0; pushWall(m, -1.f, 0.f); }
            else if (m == dR) { x = bx1; pushWall(m,  1.f, 0.f); }
            else if (m == dB) { z = bz0; pushWall(m,  0.f, -1.f); }
            else              { z = bz1; pushWall(m,  0.f,  1.f); }
        }
    };

    // 2. O(1) collision with enclosing City block (30 blocks)
    if (x <= xAt[NX - 1] + 20.f) {
        int col = -1, row = -1;
        for (int c = 0; c < NX - 1; c++) if (x >= xAt[c] && x <= xAt[c + 1]) { col = c; break; }
        for (int r = 0; r < NZ - 1; r++) if (z >= zAt[r] && z <= zAt[r + 1]) { row = r; break; }
        if (col >= 0 && row >= 0) {
            float x0, x1, z0, z1;
            blockBounds(col, row, x0, x1, z0, z1, -0.4f);
            collideRect(x0, x1, z0, z1);
        }
    }
    // 3. O(1) collision with enclosing Bayview Village block (4 spacious village blocks with small front aprons)
    else if (x >= vxAt[0] - 20.f) {
        int col = -1, row = -1;
        for (int c = 0; c < VX - 1; c++) if (x >= vxAt[c] && x <= vxAt[c + 1]) { col = c; break; }
        for (int r = 0; r < VZ - 1; r++) if (z >= vzAt[r] && z <= vzAt[r + 1]) { row = r; break; }
        if (col >= 0 && row >= 0) {
            float x0, x1, z0, z1;
            villageBlockBounds(col, row, x0, x1, z0, z1, 1.8f); // generous gravel/parking apron in front of gas station & motel!
            collideRect(x0, x1, z0, z1);
        }
    }
    return hit;
}

void CityGrid::clampCamera(float& x, float& z) const {
    float2 n; float pen;
    collide(x, z, 0.65f, n, pen);
}

int CityGrid::districtId(float x, float z) const {
    if (x >= vMinX() - 25.f) return 7;        // BAYVIEW VILLAGE (Map 2 American Village)
    if (x > maxX() + 10.f)   return 6;        // BAYVIEW HIGHWAY (Route 99 Coastal Link)
    if (z < -360.f) return 0;                 // HARBOURFRONT
    if (x < -480.f && z < 340.f) return 4;    // PORT DOCKS
    if (z > 590.f) return 5;                  // NORTH RING
    if (x >= -180.f && x <= 480.f && z >= 80.f && z <= 420.f) return 2; // DOWNTOWN CORE
    if (z > 320.f) return 3;                  // NEON MARKET
    return 1;                                 // OLD TOWN
}

const char* CityGrid::districtName(float x, float z) const {
    static const char* const D[8] = {
        "HARBOURFRONT", "OLD TOWN", "DOWNTOWN CORE",
        "NEON MARKET", "PORT DOCKS", "NORTH RING",
        "ROUTE 99 HIGHWAY", "BAYVIEW VILLAGE"
    };
    return D[std::clamp(districtId(x, z), 0, 7)];
}

std::string CityGrid::streetName(float x, float z) const {
    bool isEW = true; int idx = 0, zone = 0;
    distToStreet(x, z, nullptr, &isEW, &idx, &zone);
    if (zone == 1) return "ROUTE 99 COASTAL HWY";
    if (zone == 2) return isEW ? vzName[std::clamp(idx, 0, VZ - 1)] : vxName[std::clamp(idx, 0, VX - 1)];
    return isEW ? zName[std::clamp(idx, 0, NZ - 1)] : xName[std::clamp(idx, 0, NX - 1)];
}

int CityGrid::nearestNode(float x, float z) const {
    int best = 0; float bd = 1e18f;
    for (int i = 0; i < TOTAL_NODES; i++) {
        float2 p = nodePos(i);
        float d = (p.x - x) * (p.x - x) + (p.y - z) * (p.y - z);
        if (d < bd) { bd = d; best = i; }
    }
    return best;
}

CityGrid::GpsRoute CityGrid::route(float x0, float z0, float yaw, float x1, float z1) const {
    GpsRoute res;
    const float direct = hypotf(x1 - x0, z1 - z0);
    if (direct < 55.f) {
        res.pts = {simd_make_float2(x0, z0), simd_make_float2(x1, z1)};
        res.distance = direct;
        res.nextCue = "ARRIVED — ENTER";
        return res;
    }

    // Snap any coordinate onto its nearest road edge across City (0..41), Route 99 Highway (6 <-> 42), or Village (42..50)
    auto snap = [&](float x, float z, int& nA, int& nB, float2& proj) {
        bool ew = true; int idx = 0, zone = 0;
        distToStreet(x, z, nullptr, &ew, &idx, &zone);
        if (zone == 1) {
            float sx = std::clamp(x, HWY_X0, HWY_X1);
            proj = simd_make_float2(sx, HWY_Z);
            nA = NX - 1;          // City East Harbour (node 6)
            nB = CITY_NODES;      // Village West Entrance (node 42)
        } else if (zone == 2) {
            if (ew) {
                float sx = std::clamp(x, vxAt[0], vxAt[VX - 1]);
                proj = simd_make_float2(sx, vzAt[idx]);
                int c = 0; while (c + 1 < VX - 1 && sx > vxAt[c + 1]) c++;
                nA = CITY_NODES + idx * VX + c;
                nB = CITY_NODES + idx * VX + (c + 1);
            } else {
                float sz = std::clamp(z, vzAt[0], vzAt[VZ - 1]);
                proj = simd_make_float2(vxAt[idx], sz);
                int r = 0; while (r + 1 < VZ - 1 && sz > vzAt[r + 1]) r++;
                nA = CITY_NODES + r * VX + idx;
                nB = CITY_NODES + (r + 1) * VX + idx;
            }
        } else {
            if (ew) {
                float sx = std::clamp(x, xAt[0], xAt[NX - 1]);
                proj = simd_make_float2(sx, zAt[idx]);
                int c = 0; while (c + 1 < NX - 1 && sx > xAt[c + 1]) c++;
                nA = idx * NX + c; nB = idx * NX + (c + 1);
            } else {
                float sz = std::clamp(z, zAt[0], zAt[NZ - 1]);
                proj = simd_make_float2(xAt[idx], sz);
                int r = 0; while (r + 1 < NZ - 1 && sz > zAt[r + 1]) r++;
                nA = r * NX + idx; nB = (r + 1) * NX + idx;
            }
        }
    };

    int sA, sB, gA, gB; float2 sProj, gProj;
    snap(x0, z0, sA, sB, sProj);
    snap(x1, z1, gA, gB, gProj);

    if ((sA == gA && sB == gB) || (sA == gB && sB == gA)) {
        res.pts = {simd_make_float2(x0, z0), simd_make_float2(x1, z1)};
        res.distance = direct;
    } else {
        float dist[TOTAL_NODES];
        int prev[TOTAL_NODES];
        bool vis[TOTAL_NODES] = {};
        for (int i = 0; i < TOTAL_NODES; i++) { dist[i] = 1e9f; prev[i] = -1; }

        dist[sA] = simd_distance(sProj, nodePos(sA));
        dist[sB] = simd_distance(sProj, nodePos(sB));

        for (int it = 0; it < TOTAL_NODES; it++) {
            int u = -1; float best = 1e9f;
            for (int i = 0; i < TOTAL_NODES; i++) if (!vis[i] && dist[i] < best) { best = dist[i]; u = i; }
            if (u < 0) break;
            vis[u] = true;
            auto relax = [&](int v, float w) {
                if (!vis[v] && dist[u] + w < dist[v]) { dist[v] = dist[u] + w; prev[v] = u; }
            };
            if (u < CITY_NODES) {
                const int uc = u % NX, ur = u / NX;
                if (uc > 0)      relax(ur * NX + (uc - 1), xAt[uc] - xAt[uc - 1]);
                if (uc + 1 < NX) relax(ur * NX + (uc + 1), xAt[uc + 1] - xAt[uc]);
                if (ur > 0)      relax((ur - 1) * NX + uc, zAt[ur] - zAt[ur - 1]);
                if (ur + 1 < NZ) relax((ur + 1) * NX + uc, zAt[ur + 1] - zAt[ur]);
                // Route 99 Highway bridge from City East Harbour (node 6) -> Village West Entrance (node 42)
                if (u == NX - 1) relax(CITY_NODES, HWY_X1 - HWY_X0);
            } else {
                const int vu = u - CITY_NODES;
                const int vc = vu % VX, vr = vu / VX;
                if (vc > 0)      relax(CITY_NODES + vr * VX + (vc - 1), vxAt[vc] - vxAt[vc - 1]);
                if (vc + 1 < VX) relax(CITY_NODES + vr * VX + (vc + 1), vxAt[vc + 1] - vxAt[vc]);
                if (vr > 0)      relax(CITY_NODES + (vr - 1) * VX + vc, vzAt[vr] - vzAt[vr - 1]);
                if (vr + 1 < VZ) relax(CITY_NODES + (vr + 1) * VX + vc, vzAt[vr + 1] - vzAt[vr]);
                // Route 99 Highway bridge from Village West Entrance (node 42) -> City East Harbour (node 6)
                if (u == CITY_NODES) relax(NX - 1, HWY_X1 - HWY_X0);
            }
        }

        const float toGA = dist[gA] + simd_distance(nodePos(gA), gProj);
        const float toGB = dist[gB] + simd_distance(nodePos(gB), gProj);
        int endNode = (toGA <= toGB) ? gA : gB;

        std::vector<int> nodes;
        for (int cur = endNode; cur >= 0; cur = prev[cur]) nodes.push_back(cur);
        std::reverse(nodes.begin(), nodes.end());

        res.pts.push_back(simd_make_float2(x0, z0));
        for (int id : nodes) {
            float2 np = nodePos(id);
            if (simd_distance(res.pts.back(), np) > 8.f) res.pts.push_back(np);
        }
        if (simd_distance(res.pts.back(), gProj) > 6.f) res.pts.push_back(gProj);
        if (simd_distance(res.pts.back(), simd_make_float2(x1, z1)) > 3.f) res.pts.push_back(simd_make_float2(x1, z1));

        res.distance = 0.f;
        for (size_t i = 1; i < res.pts.size(); i++) res.distance += simd_distance(res.pts[i - 1], res.pts[i]);
    }

    // Turn-by-turn guidance cue from current heading (sin(yaw), cos(yaw))
    const float2 fwd = simd_make_float2(sinf(yaw), cosf(yaw));
    const float2 rt  = simd_make_float2(cosf(yaw), -sinf(yaw));
    if (res.pts.size() >= 2) {
        float2 seg0 = res.pts[1] - res.pts[0];
        float len0 = simd_length(seg0);
        if (len0 > 1e-3f) seg0 /= len0;
        const float dot0 = simd_dot(fwd, seg0);
        if (dot0 < -0.35f) {
            res.turnAround = true;
            res.nextCue = "<<< TURN AROUND";
            return res;
        }
        if (res.pts.size() >= 3 && len0 < 220.f) {
            float2 seg1 = res.pts[2] - res.pts[1];
            float len1 = simd_length(seg1);
            if (len1 > 1e-3f) {
                seg1 /= len1;
                float turnSide = seg0.x * seg1.y - seg0.y * seg1.x;
                if (fabsf(turnSide) > 0.45f) {
                    const std::string nextSt = streetName((res.pts[1].x + res.pts[2].x) * .5f, (res.pts[1].y + res.pts[2].y) * .5f);
                    char buf[96];
                    snprintf(buf, sizeof buf, "%s IN %.0f M -> %s", turnSide < 0 ? "TURN RIGHT" : "TURN LEFT", len0, nextSt.c_str());
                    res.nextCue = buf;
                    return res;
                }
            }
        }
        float side0 = simd_dot(rt, seg0);
        if (dot0 < 0.55f) res.nextCue = (side0 > 0 ? "TURN RIGHT >>>" : "<<< TURN LEFT");
        else res.nextCue = "STRAIGHT AHEAD >>>";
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

    auto addStreetSeg = [&](float2 A, float2 B, float halfW, bool raisedCurb) {
        const float2 dv = B - A;
        const float len = simd_length(dv);
        if (len < 2.f) return;
        const float2 fwd = dv / len;
        const float2 rt  = simd_make_float2(fwd.y, -fwd.x);
        const float F = halfW + VERGE;
        const float a1[8] = {F + 3.4f, F + 3.2f, halfW + .66f, halfW + .61f, halfW + .30f, halfW, halfW * .66f, halfW * .33f};
        float at[17];
        for (int j = 0; j < 8; j++) { at[j] = -a1[j]; at[16 - j] = a1[j]; }
        at[8] = 0.f;

        const int X = 17;
        const int steps = std::max(2, int(ceilf(len / 8.f)));
        const uint32_t baseV = uint32_t(verts.size());
        const int offI = int(idx.size());
        const float uvScale = shaderHalf / std::max(1.f, halfW);

        for (int i = 0; i <= steps; i++) {
            const float s = len * (float(i) / float(steps));
            const float2 center = A + fwd * s;
            for (int j = 0; j < X; j++) {
                const float d = at[j];
                const float2 q = center + rt * d;
                float y = elev(q.x, q.y) + 0.03f;
                if (j == 0 || j == X - 1) y -= 1.8f;
                else if (fabsf(d) > halfW + .64f) y += raisedCurb ? .15f : .04f;
                else y += .014f * (1.f - std::min(1.f, fabsf(d) / std::max(1.f, F)));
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
        float2 mid = (A + B) * .5f;
        chunks.push_back({simd_make_float4(mid.x, elev(mid.x, mid.y), mid.y, len * .55f + 24.f), offI, int(idx.size()) - offI});
    };

    auto addIntersection = [&](float cx, float cz, float hx, float hz) {
        const int S = 4;
        const uint32_t baseV = uint32_t(verts.size());
        const int offI = int(idx.size());
        for (int iz = 0; iz <= S; iz++) {
            float tz = float(iz) / float(S);
            float z = cz - hz + tz * 2.f * hz;
            for (int ix = 0; ix <= S; ix++) {
                float tx = float(ix) / float(S);
                float x = cx - hx + tx * 2.f * hx;
                float y = elev(x, z) + 0.036f;
                float3 nn = normAt(x, z);
                Vtx v{};
                v.p = {x, y, z};
                v.n = {nn.x, nn.y, nn.z};
                v.uv = {x + 1200.f, 3.0f};
                v.col = {0, 128, 0, 0};
                v.jn = {255, 128, 0, 0};
                verts.push_back(v);
            }
        }
        for (int iz = 0; iz < S; iz++) {
            for (int ix = 0; ix < S; ix++) {
                uint32_t A0 = baseV + uint32_t(iz * (S + 1) + ix);
                uint32_t B0 = baseV + uint32_t((iz + 1) * (S + 1) + ix);
                uint32_t q[6] = {A0, B0, A0 + 1, A0 + 1, B0, B0 + 1};
                idx.insert(idx.end(), q, q + 6);
            }
        }
        chunks.push_back({simd_make_float4(cx, elev(cx, cz), cz, 26.f), offI, int(idx.size()) - offI});
    };

    // 1. Neon Bay City: 36 E-W segments + 35 N-S segments + 42 intersections = 113 chunks
    for (int r = 0; r < CityGrid::NZ; r++) {
        const float z = G.zAt[r], h = G.zHalf[r];
        for (int c = 0; c < CityGrid::NX - 1; c++) {
            float x0 = G.xAt[c] + G.xHalf[c] + .55f;
            float x1 = G.xAt[c + 1] - G.xHalf[c + 1] - .55f;
            addStreetSeg(simd_make_float2(x0, z), simd_make_float2(x1, z), h, true);
        }
    }
    for (int c = 0; c < CityGrid::NX; c++) {
        const float x = G.xAt[c], h = G.xHalf[c];
        for (int r = 0; r < CityGrid::NZ - 1; r++) {
            float z0 = G.zAt[r] + G.zHalf[r] + .55f;
            float z1 = G.zAt[r + 1] - G.zHalf[r + 1] - .55f;
            addStreetSeg(simd_make_float2(x, z0), simd_make_float2(x, z1), h, true);
        }
    }
    for (int r = 0; r < CityGrid::NZ; r++)
        for (int c = 0; c < CityGrid::NX; c++)
            addIntersection(G.xAt[c], G.zAt[r], G.xHalf[c] + .62f, G.zHalf[r] + .62f);

    // 2. Route 99 Coastal Highway: 4 frustum-culled 296 m segments linking City East -> Bayview Village West
    {
        const float xStart = G.xAt[CityGrid::NX - 1] + G.xHalf[CityGrid::NX - 1] + .55f;
        const float xEnd   = G.vxAt[0] - G.vxHalf[0] - .55f;
        const int SEG = 4;
        for (int s = 0; s < SEG; s++) {
            float a = lerpf(xStart, xEnd, float(s) / float(SEG));
            float b = lerpf(xStart, xEnd, float(s + 1) / float(SEG));
            addStreetSeg(simd_make_float2(a, CityGrid::HWY_Z), simd_make_float2(b, CityGrid::HWY_Z), CityGrid::HWY_HALF, false);
        }
    }

    // 3. Bayview Village (Map 2): 6 E-W segments + 6 N-S segments + 9 intersections = 21 chunks
    for (int r = 0; r < CityGrid::VZ; r++) {
        const float z = G.vzAt[r], h = G.vzHalf[r];
        for (int c = 0; c < CityGrid::VX - 1; c++) {
            float x0 = G.vxAt[c] + G.vxHalf[c] + .55f;
            float x1 = G.vxAt[c + 1] - G.vxHalf[c + 1] - .55f;
            addStreetSeg(simd_make_float2(x0, z), simd_make_float2(x1, z), h, false);
        }
    }
    for (int c = 0; c < CityGrid::VX; c++) {
        const float x = G.vxAt[c], h = G.vxHalf[c];
        for (int r = 0; r < CityGrid::VZ - 1; r++) {
            float z0 = G.vzAt[r] + G.vzHalf[r] + .55f;
            float z1 = G.vzAt[r + 1] - G.vzHalf[r + 1] - .55f;
            addStreetSeg(simd_make_float2(x, z0), simd_make_float2(x, z1), h, false);
        }
    }
    for (int r = 0; r < CityGrid::VZ; r++)
        for (int c = 0; c < CityGrid::VX; c++)
            addIntersection(G.vxAt[c], G.vzAt[r], G.vxHalf[c] + .62f, G.vzHalf[r] + .62f);
}
