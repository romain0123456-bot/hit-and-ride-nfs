// Implementation of Neon Bay City's true open-world 6x7 street grid, O(1) block collision, and 42-node Dijkstra GPS router.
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
    float hx = (x - 160.f) / 560.f;
    float hz = (z - 320.f) / 480.f;
    float hill = 19.f * expf(-(hx * hx + hz * hz) * .85f);
    float far = sstep(1550.f, 3200.f, sqrtf(x * x + (z - 220.f) * (z - 220.f)));
    return 6.8f + hill + far * (30.f + 220.f * ridge((x + 1053.6f) * .0011f, (z - 570.4f) * .0011f, 7));
}

float CityGrid::distToStreet(float x, float z, float* outHalf, bool* outIsEW, int* outIdx) const {
    float best = 1e9f;
    float bHalf = 7.8f;
    bool bEW = true;
    int bIdx = 0;

    // 6 East-West avenues (x clamped to [xAt[0], xAt[NX-1]])
    const float cx = std::clamp(x, xAt[0], xAt[NX - 1]);
    const float dxCap = x - cx;
    for (int r = 0; r < NZ; r++) {
        const float dz = z - zAt[r];
        const float d = hypotf(dxCap, dz);
        if (d < best) { best = d; bHalf = zHalf[r]; bEW = true; bIdx = r; }
    }

    // 7 North-South streets (z clamped to [zAt[0], zAt[NZ-1]])
    const float cz = std::clamp(z, zAt[0], zAt[NZ - 1]);
    const float dzCap = z - cz;
    for (int c = 0; c < NX; c++) {
        const float dx = x - xAt[c];
        const float d = hypotf(dx, dzCap);
        if (d < best) { best = d; bHalf = xHalf[c]; bEW = false; bIdx = c; }
    }

    if (outHalf) *outHalf = bHalf;
    if (outIsEW) *outIsEW = bEW;
    if (outIdx)  *outIdx  = bIdx;
    return best;
}

float CityGrid::distFromAsphalt(float x, float z) const {
    float best = 1e9f;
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
    return best;
}

void CityGrid::blockBounds(int col, int row, float& x0, float& x1, float& z0, float& z1, float extraInset) const {
    x0 = xAt[col]     + xHalf[col]     + WALK + extraInset;
    x1 = xAt[col + 1] - xHalf[col + 1] - WALK - extraInset;
    z0 = zAt[row]     + zHalf[row]     + WALK + extraInset;
    z1 = zAt[row + 1] - zHalf[row + 1] - WALK - extraInset;
}

bool CityGrid::collide(float& x, float& z, float radius, float2& outNormal, float& outPen) const {
    bool hit = false;
    outNormal = simd_make_float2(0.f, 0.f);
    outPen = 0.f;

    // 1. Outer city boundaries & southern Harbour waterfront quay
    const float loX = minX() + radius, hiX = maxX() - radius;
    const float loZ = minZ() + radius, hiZ = maxZ() - radius;
    if (x < loX) { float p = loX - x; x = loX; if (p > outPen) { outPen = p; outNormal = simd_make_float2(1.f, 0.f); } hit = true; }
    if (x > hiX) { float p = x - hiX; x = hiX; if (p > outPen) { outPen = p; outNormal = simd_make_float2(-1.f, 0.f); } hit = true; }
    if (z < loZ) { float p = loZ - z; z = loZ; if (p > outPen) { outPen = p; outNormal = simd_make_float2(0.f, 1.f); } hit = true; }
    if (z > hiZ) { float p = z - hiZ; z = hiZ; if (p > outPen) { outPen = p; outNormal = simd_make_float2(0.f, -1.f); } hit = true; }

    // 2. O(1) lookup of enclosing city block cell (col in 0..NX-2, row in 0..NZ-2)
    int col = -1, row = -1;
    for (int c = 0; c < NX - 1; c++) if (x >= xAt[c] && x <= xAt[c + 1]) { col = c; break; }
    for (int r = 0; r < NZ - 1; r++) if (z >= zAt[r] && z <= zAt[r + 1]) { row = r; break; }
    if (col < 0 || row < 0) return hit;

    float x0, x1, z0, z1;
    blockBounds(col, row, x0, x1, z0, z1, -0.4f); // allow grazing right up to the building facades on the sidewalk
    const float bx0 = x0 - radius, bx1 = x1 + radius;
    const float bz0 = z0 - radius, bz1 = z1 + radius;
    if (x > bx0 && x < bx1 && z > bz0 && z < bz1) {
        const float dL = x - bx0, dR = bx1 - x, dB = z - bz0, dT = bz1 - z;
        const float m = std::min({dL, dR, dB, dT});
        if (m == dL)      { x = bx0; outNormal = simd_make_float2(-1.f, 0.f); }
        else if (m == dR) { x = bx1; outNormal = simd_make_float2(1.f, 0.f); }
        else if (m == dB) { z = bz0; outNormal = simd_make_float2(0.f, -1.f); }
        else              { z = bz1; outNormal = simd_make_float2(0.f, 1.f); }
        outPen = std::max(outPen, m);
        hit = true;
    }
    return hit;
}

void CityGrid::clampCamera(float& x, float& z) const {
    float2 n; float pen;
    collide(x, z, 0.65f, n, pen);
}

int CityGrid::districtId(float x, float z) const {
    if (z < -360.f) return 0;                 // HARBOUR BOULEVARD (Waterfront)
    if (x < -480.f && z < 340.f) return 4;    // PORT DOCKS (West industrial)
    if (z > 590.f) return 5;                  // NORTH RING EXPRESSWAY
    if (x >= -180.f && x <= 480.f && z >= 80.f && z <= 420.f) return 2; // DOWNTOWN CORE
    if (z > 320.f) return 3;                  // NEON MARKET
    return 1;                                 // OLD TOWN
}

const char* CityGrid::districtName(float x, float z) const {
    static const char* const D[6] = {
        "HARBOURFRONT", "OLD TOWN", "DOWNTOWN CORE",
        "NEON MARKET", "PORT DOCKS", "NORTH RING"
    };
    return D[std::clamp(districtId(x, z), 0, 5)];
}

std::string CityGrid::streetName(float x, float z) const {
    bool isEW = true; int idx = 0;
    distToStreet(x, z, nullptr, &isEW, &idx);
    return isEW ? zName[std::clamp(idx, 0, NZ - 1)] : xName[std::clamp(idx, 0, NX - 1)];
}

int CityGrid::nearestNode(float x, float z) const {
    int bc = 0, br = 0;
    float bdX = 1e9f, bdZ = 1e9f;
    for (int c = 0; c < NX; c++) { float d = fabsf(x - xAt[c]); if (d < bdX) { bdX = d; bc = c; } }
    for (int r = 0; r < NZ; r++) { float d = fabsf(z - zAt[r]); if (d < bdZ) { bdZ = d; br = r; } }
    return br * NX + bc;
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

    // Snap start & goal onto their nearest street edges, then run 42-node Dijkstra!
    const int V = NX * NZ;
    auto snap = [&](float x, float z, int& nA, int& nB, float2& proj) {
        bool ew = true; int idx = 0;
        distToStreet(x, z, nullptr, &ew, &idx);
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
    };

    int sA, sB, gA, gB; float2 sProj, gProj;
    snap(x0, z0, sA, sB, sProj);
    snap(x1, z1, gA, gB, gProj);

    // Same street segment: go straight there!
    if ((sA == gA && sB == gB) || (sA == gB && sB == gA)) {
        res.pts = {simd_make_float2(x0, z0), simd_make_float2(x1, z1)};
        res.distance = direct;
    } else {
        // Dijkstra from virtual start (connecting to sA and sB) to virtual goal (from gA and gB)
        float dist[NX * NZ];
        int prev[NX * NZ];
        bool vis[NX * NZ] = {};
        for (int i = 0; i < V; i++) { dist[i] = 1e9f; prev[i] = -1; }

        dist[sA] = simd_distance(sProj, nodePos(sA));
        dist[sB] = simd_distance(sProj, nodePos(sB));

        for (int it = 0; it < V; it++) {
            int u = -1; float best = 1e9f;
            for (int i = 0; i < V; i++) if (!vis[i] && dist[i] < best) { best = dist[i]; u = i; }
            if (u < 0) break;
            vis[u] = true;
            const int uc = u % NX, ur = u / NX;
            auto relax = [&](int v, float w) {
                if (!vis[v] && dist[u] + w < dist[v]) { dist[v] = dist[u] + w; prev[v] = u; }
            };
            if (uc > 0)      relax(ur * NX + (uc - 1), xAt[uc] - xAt[uc - 1]);
            if (uc + 1 < NX) relax(ur * NX + (uc + 1), xAt[uc + 1] - xAt[uc]);
            if (ur > 0)      relax((ur - 1) * NX + uc, zAt[ur] - zAt[ur - 1]);
            if (ur + 1 < NZ) relax((ur + 1) * NX + uc, zAt[ur + 1] - zAt[ur]);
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
        // Look ahead to the upcoming intersection turn if within 180 m
        if (res.pts.size() >= 3 && len0 < 180.f) {
            float2 seg1 = res.pts[2] - res.pts[1];
            float len1 = simd_length(seg1);
            if (len1 > 1e-3f) {
                seg1 /= len1;
                float turnSide = seg0.x * seg1.y - seg0.y * seg1.x; // > 0 left, < 0 right in XZ (+X right, +Z forward)
                // Wait: fwd=(sin,cos), rt=(cos,-sin); cross(fwd, v) = fwd.x*v.y - fwd.y*v.x; with +X right & +Z fwd:
                // turning right from +Z (0,1) to +X (1,0): seg0.x*seg1.y - seg0.y*seg1.x = 0*0 - 1*1 = -1 -> RIGHT!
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

    // Helper: emit one straight street ribbon from A to B with asphalt, curbs & raised sidewalks (zero intersection overlap)
    auto addStreetSeg = [&](float2 A, float2 B, float halfW) {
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
                else if (fabsf(d) > halfW + .64f) y += .15f;
                else y += .014f * (1.f - std::min(1.f, fabsf(d) / std::max(1.f, F)));
                float3 nn = normAt(q.x, q.y);
                Vtx v{};
                v.p = {q.x, y, q.y};
                v.n = {nn.x, nn.y, nn.z};
                v.uv = {s + 12.f, d * uvScale}; // +12 avoids checkered start line at s=0 in road_fs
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

    // 1. 30 East-West street segments (between consecutive N-S intersections)
    for (int r = 0; r < CityGrid::NZ; r++) {
        const float z = G.zAt[r], h = G.zHalf[r];
        for (int c = 0; c < CityGrid::NX - 1; c++) {
            float x0 = G.xAt[c] + G.xHalf[c] + .55f;
            float x1 = G.xAt[c + 1] - G.xHalf[c + 1] - .55f;
            addStreetSeg(simd_make_float2(x0, z), simd_make_float2(x1, z), h);
        }
    }

    // 2. 35 North-South street segments (between consecutive E-W intersections)
    for (int c = 0; c < CityGrid::NX; c++) {
        const float x = G.xAt[c], h = G.xHalf[c];
        for (int r = 0; r < CityGrid::NZ - 1; r++) {
            float z0 = G.zAt[r] + G.zHalf[r] + .55f;
            float z1 = G.zAt[r + 1] - G.zHalf[r + 1] - .55f;
            addStreetSeg(simd_make_float2(x, z0), simd_make_float2(x, z1), h);
        }
    }

    // 3. 42 crisp flat asphalt Intersection Plazas (clean open asphalt, zero Z-fighting!)
    for (int r = 0; r < CityGrid::NZ; r++) {
        for (int c = 0; c < CityGrid::NX; c++) {
            const float cx = G.xAt[c], cz = G.zAt[r];
            const float hx = G.xHalf[c] + .62f, hz = G.zHalf[r] + .62f;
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
                    // uv.y = 3.0f stays in pure dark wet asphalt (no dashed centerline or edge line across the intersection box)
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
        }
    }
}

