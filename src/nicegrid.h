// The true 1:1 Nice as a CityGrid: streets for traffic and GPS, traffic lights, road mesh. Only included by citygrid.cpp.
#pragma once
#include "nicechateau.h"
#include "nicestairs.h"
#include "nicesaleyaway.h"
#include "nicecape.h"
#include "niceheights.h"
#include "nicefastway.h"

// ---------------------------------------------------------------- streets, lights and barriers
CityGrid::CityGrid(const NiceMap& map) : real(&map) {
    nodes.resize(map.nodes.size());
    for (size_t i = 0; i < nodes.size(); i++) { nodes[i].x = map.nodes[i].x; nodes[i].z = map.nodes[i].z; nodes[i].y = map.height(nodes[i].x, nodes[i].z); nodes[i].zone = 4; nodes[i].radius = 4.f; nodes[i].gate = map.nodes[i].gate; }
    edges.resize(map.edges.size());
    constexpr float ZEBRA = 2.7f, LINE = 6.7f;                          // metres from the end of a street to its crossing and its stop line
    for (size_t i = 0; i < edges.size(); i++) {
        const auto& m = map.edges[i]; RoadEdge& e = edges[i];
        e.a = m.a; e.b = m.b; e.zone = 4; e.halfW = m.half; e.name = map.names[size_t(m.name)].c_str(); e.pts = m.pts;
        e.oneway = m.oneway; e.pedestrian = m.pedestrian; e.raisedCurb = !m.pedestrian; e.isMain = m.importance <= 3; e.lanes = m.lanes;
        e.minX = e.maxX = e.pts[0].x; e.minZ = e.maxZ = e.pts[0].y; e.cumLen = {0.f};
        for (size_t k = 1; k < e.pts.size(); k++) { e.len += simd_distance(e.pts[k-1], e.pts[k]); e.cumLen.push_back(e.len); e.minX = std::min(e.minX, e.pts[k].x); e.maxX = std::max(e.maxX, e.pts[k].x); e.minZ = std::min(e.minZ, e.pts[k].y); e.maxZ = std::max(e.maxZ, e.pts[k].y); }
        e.stopA = m.trimA + LINE; e.stopB = m.trimB + LINE; (void)ZEBRA;
        const float2 mid = e.pts[e.pts.size() / 2]; e.seafront = mid.x < 1000.f && map.height(mid.x, mid.y - 70.f) < 1.5f && map.height(mid.x, mid.y - 110.f) < 0.f;
        nodes[size_t(e.a)].adj.push_back(int(i)); if (e.b != e.a) nodes[size_t(e.b)].adj.push_back(int(i));
        for (int n : {e.a, e.b}) nodes[size_t(n)].radius = std::max(nodes[size_t(n)].radius, e.halfW);
    }
    // cars keep to streets they fit in, and never enter one they could not leave; where the map ends they drive out of the town
    for (auto& e : edges) e.traffic = !e.pedestrian && e.halfW >= (e.oneway ? 1.6f : 2.5f) && !(nodes[size_t(e.a)].adj.size() == 1 && nodes[size_t(e.b)].adj.size() == 1);
    for (bool again = true; again;) {
        again = false;
        for (size_t i = 0; i < edges.size(); i++) {
            auto& e = edges[i]; if (!e.traffic || !e.oneway) continue;
            bool on = nodes[size_t(e.b)].gate; for (int j : nodes[size_t(e.b)].adj) if (size_t(j) != i && edges[size_t(j)].traffic && (!edges[size_t(j)].oneway || edges[size_t(j)].a == e.b)) on = true;
            if (!on) { e.traffic = false; again = true; }
        }
    }
    for (auto& e : edges) if (std::string(e.name) == "MONTÉE DU CHÂTEAU") e.traffic = false;       // the top of the hill is for those who ride up to see it
    for (auto& e : edges) if (std::string(e.name) == "VILLA EPHRUSSI" || std::string(e.name).find("FORT DU MONT ALBAN") != std::string::npos || std::string(e.name) == "ROUTE DE L'OBSERVATOIRE") e.traffic = false;          // and so are the drive of the villa and the roads to the fort and the Observatory
    // the balustrade of the terrace up there
    for (int i = 0; i < 60; i++) {
        const float a = i * 6.f; if (chateau::gate(a + 3.f)) continue; const float2 p = chateau::rim(a), q = chateau::rim(a + 6.f), t = q - p, m = (p + q) * .5f;
        parapets.push_back(makeSolid(m.x, m.y, simd_length(t) * .5f + .1f, .25f, atan2f(-t.y, t.x)));
    }
    // the stairs down to the old town: the handrail beside the strip for bikes, and the bollards that keep wheels off the steps
    for (const auto& e : edges) {
        if (!stairs::are(e.name)) continue;
        const auto line = stairs::walk(e.pts, 1.5f); if (line.empty()) continue;
        for (size_t i = 0; i + 1 < line.size(); i++) { if (!line[i].rail || !line[i+1].rail) continue; const float2 a = line[i].p + line[i].n * stairs::RAIL, b = line[i+1].p + line[i+1].n * stairs::RAIL, t = b - a, m = (a + b) * .5f; parapets.push_back(makeSolid(m.x, m.y, simd_length(t) * .5f, .08f, atan2f(-t.y, t.x))); }
        for (const auto* q : {&line.front(), &line.back()}) for (float d = stairs::RAIL + .75f; d < e.halfW - .1f; d += .8f) { const float2 p = q->p + q->n * d; parapets.push_back(makeSolid(p.x, p.y, .2f, .2f, 0.f)); }
    }
    // lights where big streets meet. Crossings of two carriageways share one controller
    std::vector<int> ctl(nodes.size(), -1); int groups = 0;
    auto big = [&](int n) { int k = 0, inb = 0; float w = 0; for (int j : nodes[size_t(n)].adj) { const auto& e = edges[size_t(j)]; if (e.pedestrian) continue; k++; if (!e.oneway || e.b == n) inb++; if (map.edges[size_t(j)].importance <= 4) w += e.halfW; } return k >= 3 && inb >= 2 && w > 7.f; };
    for (size_t n = 0; n < nodes.size(); n++) {
        if (!big(int(n))) continue;
        for (size_t o = 0; o < n && ctl[n] < 0; o++) if (ctl[o] >= 0 && hypotf(nodes[o].x - nodes[n].x, nodes[o].z - nodes[n].z) < 34.f) ctl[n] = ctl[o];
        if (ctl[n] < 0) ctl[n] = groups++;
    }
    std::vector<float2> axis(size_t(groups), f2(0, 0)); std::vector<float> weight(size_t(groups), 0.f);
    auto inward = [&](const RoadEdge& e, int n) { const size_t k = e.pts.size(); const float2 d = n == e.b ? e.pts[k-1] - e.pts[k-2] : e.pts[0] - e.pts[1]; return d / std::max(1e-4f, simd_length(d)); };
    for (auto& e : edges) for (int n : {e.a, e.b}) if (ctl[size_t(n)] >= 0 && !e.pedestrian && e.halfW * std::min(e.len, 60.f) > weight[size_t(ctl[size_t(n)])]) { weight[size_t(ctl[size_t(n)])] = e.halfW * std::min(e.len, 60.f); axis[size_t(ctl[size_t(n)])] = inward(e, n); }
    for (auto& e : edges) {
        if (e.pedestrian) continue;
        for (int end = 0; end < 2; end++) {
            const int n = end ? e.b : e.a, c = ctl[size_t(n)]; if (c < 0 || (e.oneway && !end) || e.len < e.stopA + e.stopB + 6.f || (ctl[size_t(e.a)] == ctl[size_t(e.b)] && e.len < 45.f)) continue;
            (end ? e.signalB : e.signalA) = (c % 4) * 2 + (fabsf(simd_dot(inward(e, n), axis[size_t(c)])) > .7f ? 0 : 1);
        }
    }
    // the streets that go on beyond the map are closed by a barrier
    for (size_t n = 0; n < nodes.size(); n++) if (map.nodes[n].gate && nodes[n].adj.size() == 1) {
        const auto& e = edges[size_t(nodes[n].adj[0])]; const float2 d = inward(e, int(n)), p = nodePos(int(n)) - d * 1.5f;
        staticSolids.push_back(makeSolid(p.x, p.y, e.halfW + 1.6f, .35f, atan2f(d.x, d.y)));
    }
}

float CityGrid::roughness(float x, float z) const {
    if (!real) return sstep(.45f, 3.f, distFromAsphalt(x, z));
    const float d = real->tarmac(x, z); if (d <= 0.f) return 0.f;
    const int g = real->ground(x, z); const float much = g == NiceMap::PAVED ? .10f : g == NiceMap::GREEN ? .75f : 1.f;
    return much * sstep(.1f, 1.2f, d);
}
float CityGrid::kerb(float x, float z) const {
    if (!real) return distFromAsphalt(x, z) > 0.60f ? (x <= HWY_X0 + 18.f ? 0.15f : 0.04f) * sstep(0.60f, 0.72f, distFromAsphalt(x, z)) : 0.f;
    return .15f * sstep(0.f, .12f, real->tarmac(x, z));
}
float CityGrid::landOffset(float x, float z) const {
    if (!real) { const float fa = distFromAsphalt(x, z); return fa < 4.6f ? -0.32f * (1.f - sstep(2.8f, 4.6f, fa)) : 0.f; }
    const float d = real->tarmac(x, z); float up = .165f;
    if (d > 0.f) up -= .14f * (1.f - sstep(-1.6f, -.3f, real->walkway(x, z)));
    return lerpf(-.35f, up, sstep(1.6f, 3.f, d));
}
// ---------------------------------------------------------------- the fast roads above and below the town
float CityGrid::surface(float x, float z, float y) const { const float land = elevation(x, z) + kerb(x, z); const NiceWays* w = real ? niceWays() : nullptr; return w ? w->stand(x, z, y, land) : land; }
bool CityGrid::onFastRoad(float x, float z, float y) const { const NiceWays* w = real ? niceWays() : nullptr; return w && w->on(x, z, y); }
float CityGrid::roughness(float x, float z, float y) const { return onFastRoad(x, z, y) ? 0.f : roughness(x, z); }
bool CityGrid::collide(float& x, float& z, float y, float radius, float2& n, float& pen) const {
    const NiceWays* w = real ? niceWays() : nullptr; if (!w) return collide(x, z, radius, n, pen);
    bool aloft; float2 m; float p; const bool hit = w->collide(x, z, y, radius, m, p, aloft); if (aloft) { n = m; pen = p; return hit; }
    const bool town = collide(x, z, radius, n, pen); if (hit && (!town || p > pen)) { n = m; pen = p; } return hit || town;
}
// The bike has just been pushed clear of what it struck, so look a little further round than it is wide
int CityGrid::matter(float x, float z, float y) const {
    if (!real) return MATTER_STONE;
    constexpr float R = 1.5f; float2 n; float pen = -1.f; int what = MATTER_STONE;
    if (const NiceWays* w = niceWays()) { float a = x, b = z, p; bool aloft; if (w->collide(a, b, y, R, n, p, aloft)) pen = p; if (aloft) return MATTER_STONE; }          // concrete parapets and tunnel walls
    { float a = x, b = z, p = 0; int m = MATTER_STONE; if (real->collide(a, b, R, n, p, &m) && p > pen) { pen = p; what = m; } }
    for (const auto* list : {&staticSolids, &parapets}) for (const auto& s : *list) { float a = x, b = z, p = 0.f; if (resolveObb(a, b, R, s, n, p) && p > pen) { pen = p; what = list == &parapets && std::min(s.hx, s.hz) <= .21f ? MATTER_METAL : MATTER_STONE; } }          // the thin ones are handrails and bollards
    return what;
}
bool CityGrid::fastRoadPose(float& x, float& z, float y, float& yaw) const {
    const NiceWays* w = real ? niceWays() : nullptr; NiceWays::Hit h; if (!w || !w->on(x, z, y, &h)) return false;
    x -= h.dir.y * h.side; z += h.dir.x * h.side; yaw = atan2f(h.dir.x, h.dir.y); return true;
}
float2 CityGrid::placeAt(double lat, double lon) { return NiceMap::world(lon, lat); }
void CityGrid::startPose(float& x, float& z, float& yaw) const {
    if (!real) { edgePose(2, 160.f, 1, 2.8f, x, z, yaw); return; }
    const float2 p = NiceMap::world(7.2570, 43.69425);                  // on the Promenade, the Negresco ahead on the left
    int best = 0; float d = 1e9f;
    for (size_t i = 0; i < edges.size(); i++) {
        const auto& e = edges[i]; if (!e.oneway || e.lanes < 3 || e.pts.back().x < e.pts[0].x) continue;
        for (const auto& q : e.pts) if (simd_distance(q, p) < d) { d = simd_distance(q, p); best = int(i); }
    }
    const auto& e = edges[size_t(best)]; float s = 0, near = 1e9f;
    for (float t = 0; t < e.len; t += 2.f) { edgePose(best, t, 1, 0, x, z, yaw); const float r = hypotf(x - p.x, z - p.y); if (r < near) { near = r; s = t; } }
    edgePose(best, std::clamp(s, 8.f, std::max(8.f, e.len - 20.f)), 1, 1.6f, x, z, yaw);
}

int CityGrid::streetAlong(float2 p, float2 dir, float out, float& centre) const {
    int at = -1; float best = 1e9f; centre = 0.f;
    for (size_t i = 0; i < edges.size(); i++) {
        const auto& e = edges[i]; const float R = e.halfW + out;
        if (e.pedestrian || p.x < e.minX - R || p.x > e.maxX + R || p.y < e.minZ - R || p.y > e.maxZ + R) continue;
        for (size_t k = 1; k < e.pts.size(); k++) {
            const float2 ab = e.pts[k] - e.pts[k-1]; const float l = simd_length(ab); if (l < 1e-3f) continue;
            const float c = simd_dot(ab, dir) / l; if (e.oneway ? c < .8f : fabsf(c) < .8f) continue;
            const float u = std::clamp(simd_dot(p - e.pts[k-1], ab) / (l * l), 0.f, 1.f); const float2 o = e.pts[k-1] + ab * u - p; const float d = simd_length(o);
            if (d < R && d < best) { best = d; at = int(i); centre = o.x * dir.y - o.y * dir.x; }
        }
    }
    return at;
}

// ---------------------------------------------------------------- loops through the real streets, for the races of the career
// A race loop is a few real places (latitude, longitude); the way from one to the next follows the streets and their one-way signs.
struct NiceRoute { const char* id; std::vector<std::pair<double,double>> via; };
static const std::vector<NiceRoute>& niceRoutes() {
    static const std::vector<NiceRoute> R={
        // Front de mer: Magnan, the whole Promenade, Quai des États-Unis, Rauba-Capeù, the port, and back through the town
        {"mer",{{43.69180,7.24800},{43.69460,7.26400},{43.69530,7.27350},{43.69340,7.28030},{43.69750,7.28360},{43.70100,7.28120},{43.70030,7.26620},{43.69720,7.25600}}},
        // the evening of the second mission ("vieux"), on the big roads only: the Promenade, the quays, the port, place Garibaldi, then avenue Félix
        // Faure and back up boulevard Jean Jaurès, which runs along the old town
        {"vieux",{{43.69403,7.25761},{43.69530,7.27200},{43.69340,7.28030},{43.69750,7.28360},{43.70095,7.27980},{43.69839,7.27419},{43.69837,7.27593},{43.70095,7.27980},{43.69820,7.26500}}},
        // Vieux-Nice and the port: a short loop round the Château
        {"chateau", {{43.69530,7.27200},{43.69340,7.28030},{43.69750,7.28360},{43.70100,7.28120},{43.70120,7.27500}}},
        // Carré d'Or: Promenade, Gambetta, Victor Hugo
        {"carre",{{43.69500,7.26000},{43.69540,7.26600},{43.69820,7.26500},{43.69750,7.25850}}},
        // Place Garibaldi: round the square, down rue Catherine Ségurane and back by the port and rue Cassini
        {"garibaldi",{{43.70091,7.28014},{43.70026,7.27878},{43.70047,7.27989},{43.69986,7.28089},{43.70017,7.28169}}},
        // the Russian cathedral: up boulevard du Parc Impérial, over the top and down avenue Gay to boulevard Tzarewitch
        {"russe",{{43.70274,7.25310},{43.70404,7.25253},{43.70517,7.25265},{43.70485,7.25484},{43.70332,7.25459}}},
        // Libération: the station, the Gare du Sud and the avenues above
        {"liberation",{{43.70457,7.26246},{43.70943,7.26168},{43.71100,7.26420},{43.70800,7.26650},{43.70322,7.26568}}},
    };
    return R;
}
// a point every two metres, then the corners eased the way the long lap of the map is
static std::vector<float2> niceEased(const std::vector<float2>& line) {
    const size_t N = line.size(); std::vector<float> at(N + 1, 0.f);
    for (size_t i = 0; i < N; i++) at[i+1] = at[i] + simd_distance(line[i], line[(i+1) % N]);
    const int n = std::max(8, int(at[N] / 2.f)); std::vector<float2> even(size_t(n), f2(0,0));
    for (int i = 0, j = 0; i < n; i++) { const float s = i * at[N] / n; while (at[size_t(j)+1] < s) j++; even[size_t(i)] = line[size_t(j)] + (line[(size_t(j)+1) % N] - line[size_t(j)]) * ((s - at[size_t(j)]) / std::max(1e-6f, at[size_t(j)+1] - at[size_t(j)])); }
    float g[17]; float sum = 0; for (int q = -8; q <= 8; q++) sum += g[q+8] = expf(-q * q / (2.f * 2.6f * 2.6f));
    std::vector<float2> out(size_t(n), f2(0,0));
    for (int i = 0; i < n; i++) for (int q = -8; q <= 8; q++) out[size_t(i)] += even[size_t(((i + q) % n + n) % n)] * (g[q+8] / sum);
    return out;
}
// ways that lead up to a place and home again, one-way signs obeyed. niceNode = the crossing nearest to a place; niceWay = the streets from one to another, as points a little right of their middle
static int niceNode(const CityGrid& G, float2 p) {
    int at = -1; float best = 1e9f;
    for (size_t i = 0; i < G.nodes.size(); i++) { bool road = false; for (int j : G.nodes[i].adj) road |= !G.edges[size_t(j)].pedestrian && G.edges[size_t(j)].halfW > 2.4f; const float d = hypotf(G.nodes[i].x - p.x, G.nodes[i].z - p.y); if (road && d < best) { best = d; at = int(i); } }
    return at;
}
static std::vector<float2> niceWay(const CityGrid& G, int from, int to) {
    std::vector<float> cost(G.nodes.size(), 1e18f); std::vector<std::pair<int, int>> back(G.nodes.size(), {-1, 0}); using Step = std::pair<float, int>; std::priority_queue<Step, std::vector<Step>, std::greater<Step>> open; cost[size_t(from)] = 0; open.push({0.f, from});
    while (!open.empty()) { const auto [d, n] = open.top(); open.pop(); if (n == to) break; if (d > cost[size_t(n)]) continue;
        for (int j : G.nodes[size_t(n)].adj) { const auto& e = G.edges[size_t(j)]; if (e.pedestrian || (e.oneway && e.a != n)) continue; const int q = e.a == n ? e.b : e.a; const float c = d + e.len * (G.real->edges[size_t(j)].importance > 4 ? 1.3f : 1.f) * (e.halfW <= 2.6f ? 1.5f : 1.f) + 4.f; if (c < cost[size_t(q)]) { cost[size_t(q)] = c; back[size_t(q)] = {j, e.a == n ? 1 : -1}; open.push({c, q}); } } }
    std::vector<std::pair<int, int>> run; for (int n = to; n != from && back[size_t(n)].first >= 0;) { const auto s = back[size_t(n)]; run.push_back(s); const auto& e = G.edges[size_t(s.first)]; n = s.second > 0 ? e.a : e.b; } std::reverse(run.begin(), run.end());
    std::vector<float2> mid; for (const auto& [j, w] : run) { const auto& pts = G.edges[size_t(j)].pts; for (size_t k = 0; k < pts.size(); k++) { const float2 q = pts[w > 0 ? k : pts.size() - 1 - k]; if (mid.empty() || simd_distance(mid.back(), q) > .05f) mid.push_back(q); } }
    std::vector<float2> out; for (size_t k = 0; k < mid.size(); k++) { const float2 t = simd_normalize(mid[std::min(k + 1, mid.size() - 1)] - mid[k ? k - 1 : 0]); out.push_back(mid[k] + f2(t.y, -t.x) * .8f); } return out;
}
// up through some places to the top, round it (R = 0: the streets make the turn themselves), and home through others
static std::vector<float2> niceThereAndBack(const CityGrid& G, const std::vector<float2>& up, float2 c, float R, const std::vector<float2>& down) {
    const int top = niceNode(G, c), foot = niceNode(G, up.front()); if (top < 0 || foot < 0) return {};
    auto run = [&](int from, const std::vector<float2>& by, size_t first, int to) {
        std::vector<float2> line; int here = from;
        for (size_t k = first; k <= by.size(); k++) { const int next = k < by.size() ? niceNode(G, by[k]) : to; if (next == here) continue; const auto leg = niceWay(G, here, next); if (leg.size() < 2) return std::vector<float2>{}; for (const auto& q : leg) if (line.empty() || simd_distance(line.back(), q) > .05f) line.push_back(q); here = next; }
        return line; };
    std::vector<float2> line = run(foot, up, 1, top), home = run(top, down, 0, foot); if (line.size() < 9 || home.size() < 9) return {};
    if (R > 0) {
        while (line.size() > 9 && simd_distance(line.back(), c) < R + 1) line.pop_back(); while (home.size() > 9 && simd_distance(home.front(), c) < R + 1) home.erase(home.begin());
        const float a0 = atan2f(line.back().x - c.x, line.back().y - c.y); for (int k = 1; k < 12; k++) { const float a = a0 - 6.2831853f * k / 12; line.push_back(c + f2(sinf(a), cosf(a)) * R); }
    }
    line.insert(line.end(), home.begin(), home.end()); return line;
}
// the way of the mission on Cap Ferrat ("ephrussi"): from the port along the corniche to the garden of the villa, round it, and home by the same road
static std::vector<float2> niceCape(const CityGrid& G) { return niceThereAndBack(G, {f2(cape::PORT_X, cape::PORT_Z)}, f2(cape::X, cape::Z), 6.f, {}); }
std::vector<float2> CityGrid::raceLoop(const std::string& route) const {
    if (!real) return {};
    if (route == "sommet") return niceEased(chateau::climb());
    if (route == "saleya") return saleya::way();
    if (route == "ephrussi") if (const auto way = niceCape(*this); way.size() > 99) return niceEased(way);
    if (const auto* w = heights::wayOf(route)) if (const auto way = niceThereAndBack(*this, w->up, w->top, w->round, w->home); way.size() > 99) return niceEased(way);
    if (route == "medecin") return medecin::way();
    if (route == "gare") return gare::way();
    if (route == "mathis") return mathis::way();
    const NiceRoute* want = nullptr; for (const auto& r : niceRoutes()) if (route == r.id) want = &r;
    if (!want) return real->lap;
    // the states: a street and a direction (2*street, +1 against the drawing). Dead ends and what only leads into them are no place for a loop
    const size_t E = edges.size();
    std::vector<std::vector<int>> next(E * 2); std::vector<uint8_t> live(E * 2, 0);
    for (size_t s = 0; s < E * 2; s++) {
        const size_t i = s / 2; const auto& e = edges[i]; if (e.pedestrian || (s % 2 && e.oneway)) continue;
        live[s] = 1;
        for (int j : nodes[size_t(s % 2 ? e.a : e.b)].adj) {
            const auto& f = edges[size_t(j)]; if (f.pedestrian || size_t(j) == i) continue;
            const int n = s % 2 ? e.a : e.b;
            if (f.a == n) next[s].push_back(j * 2); else if (!f.oneway) next[s].push_back(j * 2 + 1);
        }
    }
    for (bool again = true; again;) {
        again = false;
        std::vector<uint8_t> entered(E * 2, 0);
        for (size_t s = 0; s < E * 2; s++) if (live[s]) for (int q : next[s]) entered[size_t(q)] = 1;
        for (size_t s = 0; s < E * 2; s++) if (live[s] && (!entered[s] || std::none_of(next[s].begin(), next[s].end(), [&](int q) { return live[size_t(q)] != 0; }))) { live[s] = 0; again = true; }
    }
    // every street that passes by a place, wide enough to race in: whichever way it runs, driving along one of them is being there
    std::vector<std::vector<uint8_t>> by(want->via.size(), std::vector<uint8_t>(E, 0));
    for (size_t v = 0; v < by.size(); v++) {
        const float2 p = NiceMap::world(want->via[v].second, want->via[v].first);
        std::vector<float> d(E, 1e9f); float best = 1e9f;
        for (size_t i = 0; i < E; i++) {
            const auto& e = edges[i]; if ((!live[i*2] && !live[i*2+1]) || !e.traffic || e.halfW <= 2.6f) continue;
            for (size_t k = 1; k < e.pts.size(); k++) {
                const float2 ab = e.pts[k] - e.pts[k-1]; const float u = std::clamp(simd_dot(p - e.pts[k-1], ab) / std::max(1e-6f, simd_dot(ab, ab)), 0.f, 1.f);
                d[i] = std::min(d[i], simd_distance(p, e.pts[k-1] + ab * u));
            }
            best = std::min(best, d[i]);
        }
        for (size_t i = 0; i < E; i++) by[v][i] = d[i] <= best + 22.f;
    }
    // shortest way from a state to the next place; sharp turns and back lanes cost more
    auto drive = [&](int from, const std::vector<uint8_t>& goal, std::vector<int>& out) {
        std::vector<float> cost(E * 2, 1e18f); std::vector<int> back(E * 2, -1);
        using Step = std::pair<float, int>; std::priority_queue<Step, std::vector<Step>, std::greater<Step>> open;
        cost[size_t(from)] = 0; open.push({0.f, from});
        while (!open.empty()) {
            const auto [d, s] = open.top(); open.pop(); if (d > cost[size_t(s)]) continue;
            const int i = s / 2;
            if (goal[size_t(i)] && s != from) { out.clear(); for (int q = s; q != from; q = back[size_t(q)]) out.push_back(q); std::reverse(out.begin(), out.end()); return true; }
            const auto& e = edges[size_t(i)]; const size_t k = e.pts.size();
            const float2 t0 = s % 2 ? e.pts[0] - e.pts[1] : e.pts[k-1] - e.pts[k-2];
            for (int q : next[size_t(s)]) {
                if (!live[size_t(q)]) continue;
                const auto& f = edges[size_t(q / 2)]; const size_t m = f.pts.size(); const float2 t1 = q % 2 ? f.pts[m-2] - f.pts[m-1] : f.pts[1] - f.pts[0];
                const float c = simd_dot(t0, t1) / std::max(1e-6f, simd_length(t0) * simd_length(t1));
                const float to = d + f.len * (real->edges[size_t(q / 2)].importance > 4 ? 1.5f : 1.f) * (f.halfW <= 2.6f ? 2.f : 1.f) + 60.f * (1.f - c);
                if (to < cost[size_t(q)]) { cost[size_t(q)] = to; back[size_t(q)] = s; open.push({to, q}); }
            }
        }
        return false;
    };
    // drive round the places until a round ends in the state it began in: that round is the loop; a place with no way to it is left out
    int here = -1; for (size_t q = 0; q < E * 2 && here < 0; q++) if (live[q] && by[0][q / 2]) here = int(q);
    if (here < 0) return real->lap;
    std::vector<int> states, round, leg; std::vector<int> begun{};
    for (int turn = 0; turn < 6 && states.empty(); turn++) {
        round.clear(); const int from = here;
        for (size_t k = 1; k <= by.size(); k++) { if (!drive(here, by[k % by.size()], leg)) continue; round.insert(round.end(), leg.begin(), leg.end()); here = leg.back(); }
        if (here == from) states = round;
    }
    if (states.size() < 3) return real->lap;
    std::vector<std::pair<int,int>> lap; for (int s : states) lap.push_back({s / 2, s % 2 ? -1 : 1});
    std::vector<float2> line;
    for (const auto& [i, w] : lap) {
        const auto& pts = edges[size_t(i)].pts;
        for (size_t k = 0; k < pts.size(); k++) { const float2 q = pts[w > 0 ? k : pts.size() - 1 - k]; if (line.empty() || simd_distance(line.back(), q) > .01f) line.push_back(q); }
    }
    return niceEased(line);
}

static int niceDistrict(const CityGrid& G, float x, float z) {
    if (z > 1562.f || (z > 1000.f && G.real->onCoast(x, z))) return z > 1562.f && x < 1700.f ? 18 : x < 2860.f && z > 2850.f ? 25 : 24;          // the heights to the north: Cimiez, the Grande Corniche, the Observatory
    if (G.real->onCoast(x, z) && x < (z < 420.f ? 3120.f : 2960.f) && G.real->height(x, z) > 64.f) return z > -360.f ? 26 : 19;          // Mont Alban, Mont Boron
    if (G.real->onCoast(x, z)) return x < 2960.f ? 21 : x < 4560.f || (x < 4760.f && z > 420.f) ? 22 : 23;          // the coast road, beyond the town
    if (x < 1020.f && G.real->height(x, z - 75.f) < 0.f) return 0;
    struct Place { double lon, lat; int id; };
    static const Place P[] = {{7.2625,43.6975,1},{7.2703,43.6975,2},{7.2765,43.6970,3},{7.2750,43.6958,3},{7.2855,43.6990,4},{7.2855,43.6960,4},{7.2800,43.6950,5},{7.2810,43.7012,6},{7.2900,43.7045,7},{7.2855,43.7080,8},{7.2755,43.7035,9},
        {7.2675,43.7010,10},{7.2620,43.7045,11},{7.2615,43.7105,12},{7.2590,43.7005,13},{7.2535,43.6985,14},{7.2505,43.6950,15},{7.2445,43.6920,16},{7.2530,43.7035,17},{7.2745,43.7090,18},{7.2925,43.6965,19},{7.2915,43.7105,20}};
    int id = 1; float best = 1e18f;
    for (const auto& p : P) { const float d = simd_distance_squared(NiceMap::world(p.lon, p.lat), f2(x, z)); if (d < best) { best = d; id = p.id; } }
    return id;
}
static const char* niceDistrictName(int id) {
    static const char* const D[] = {"PROMENADE DES ANGLAIS","CARRÉ D'OR","PLACE MASSÉNA","VIEILLE VILLE","PORT LYMPIA","COLLINE DU CHÂTEAU","PLACE GARIBALDI","RIQUIER","ACROPOLIS","CARABACEL","JEAN-MÉDECIN",
        "GARE · THIERS","LIBÉRATION","LES MUSICIENS","GAMBETTA","LES BAUMETTES","MAGNAN","SAINT-PHILIPPE · TZAREWITCH","CIMIEZ","MONT BORON","SAINT-ROCH","BASSE CORNICHE","VILLEFRANCHE-SUR-MER","SAINT-JEAN-CAP-FERRAT","GRANDE CORNICHE","OBSERVATOIRE","MONT ALBAN"};
    return D[std::clamp(id, 0, 26)];
}

// ---------------------------------------------------------------- tarmac, junctions, paving, pavements and kerbs, tile by tile
// col.r = half the width of the street in 1/16 m, col.b = lanes | one-way 8 | kind 16..48. uv = metres along and across
void buildNiceRoadMesh(const CityGrid& G, std::vector<Vtx>& verts, std::vector<uint32_t>& idx, std::vector<GridRoadChunk>& chunks) {
    const NiceMap& M = *G.real; verts.clear(); idx.clear(); chunks.clear();
    auto B = [](float v) { return uint8_t(std::clamp(v, 0.f, 255.f) + .5f); };
    auto normal = [&](float x, float z) { return simd_normalize(simd_make_float3(M.height(x - 1, z) - M.height(x + 1, z), 2.f, M.height(x, z - 1) - M.height(x, z + 1))); };
    std::vector<std::vector<std::pair<float2, float2>>> kerb(M.tiles.size()); std::vector<int> tileAt(64 * 96, -1);          // 96 tiles of 128 m from west to east, 64 from south to north
    for (size_t t = 0; t < M.tiles.size(); t++) tileAt[size_t((M.tiles[t].z + 4096.f) / 128.f) * 96 + size_t((M.tiles[t].x + 4096.f) / 128.f)] = int(t);
    for (const auto& k : M.kerbs) for (size_t i = 1; i < k.size(); i++) { const float2 m = (k[i] + k[i-1]) * .5f; const int t = tileAt[size_t((m.y + 4096.f) / 128.f) * 96 + size_t((m.x + 4096.f) / 128.f)]; if (t >= 0) kerb[size_t(t)].push_back({k[i-1], k[i]}); }
    for (size_t t = 0; t < M.tiles.size(); t++) {
        const auto& T = M.tiles[t]; const uint32_t base = uint32_t(verts.size()); float lo = 1e9f, hi = -1e9f;
        for (const auto& r : T.v) {
            const float x = T.x + r.x * .01f, z = T.z + r.z * .01f, h = M.height(x, z); const float3 n = normal(x, z); Vtx v{};
            const float lift = r.kind == NiceMap::ROAD ? .036f : r.kind == NiceMap::JUNCTION ? .032f : r.kind == NiceMap::WALK ? .186f : .200f;
            v.p = {x, h + lift, z}; v.n = {n.x, n.y, n.z}; lo = std::min(lo, h); hi = std::max(hi, h);
            float half = 8.4f, s = x + z * .31f + 4096.f, d = r.d * .01f; int code = r.kind << 4; float2 f = f2(0, 1); v.jn = {128, 255, 255, 255};
            if (r.edge < G.edges.size()) {
                const auto& e = G.edges[r.edge]; const auto& m = M.edges[r.edge]; const float at = std::min(r.s * .01f, e.len); float X, Z, yaw; G.edgePose(int(r.edge), at, 1, 0, X, Z, yaw); f = f2(sinf(yaw), cosf(yaw)); half = e.halfW;
                v.jn = {B((f.x + 1) * 127.5f), B((f.y + 1) * 127.5f), 255, 255};
                if (r.kind == NiceMap::ROAD) {
                    s = at + 12.f; code |= std::min(m.lanes, 7) | (m.oneway ? 8 : 0);
                    auto cross = [&](int n, float trim) { int k = 0; for (int j : G.nodes[size_t(n)].adj) k += !G.edges[size_t(j)].pedestrian; return k >= 3 && trim > 1.f && e.len > m.trimA + m.trimB + 18.f; };
                    if (cross(e.a, m.trimA)) v.jn.z = B((at - m.trimA + 13.3f) * 4); if (cross(e.b, m.trimB)) v.jn.w = B((e.len - at - m.trimB + 13.3f) * 4);
                } else if (r.kind == NiceMap::JUNCTION) d = half * .6f;
            }
            v.uv = {s, d}; v.col = {B(half * 16), 128, uint8_t(code), 0}; verts.push_back(v);
        }
        const float4 bound = simd_make_float4(T.x + 64, (lo + hi) * .5f, T.z + 64, 98.f + (hi - lo) * .5f);
        int from = int(idx.size()); for (auto i : T.far) idx.push_back(base + i); if (int(idx.size()) > from) chunks.push_back({bound, from, int(idx.size()) - from, 3000.f});
        from = int(idx.size()); for (auto i : T.near) idx.push_back(base + i);
        for (const auto& k : kerb[t]) {                                 // the stone face, seen from the carriageway on its left
            const float2 d = k.second - k.first; const float l = std::max(1e-4f, simd_length(d)); const uint32_t o = uint32_t(verts.size());
            for (int i = 0; i < 4; i++) { const float2 p = i & 1 ? k.second : k.first; Vtx v{}; v.p = {p.x, M.height(p.x, p.y) + (i & 2 ? .186f : -.02f), p.y}; v.n = {-d.y / l, 0, d.x / l}; v.uv = {p.x + p.y * .31f + 4096.f, 0.f}; v.col = {134, 128, uint8_t(NiceMap::WALK << 4), 0}; v.jn = {B((d.x / l + 1) * 127.5f), B((d.y / l + 1) * 127.5f), 255, 255}; verts.push_back(v); }
            for (uint32_t q : {0u, 1u, 2u, 1u, 3u, 2u}) idx.push_back(o + q);
        }
        if (int(idx.size()) > from) chunks.push_back({bound, from, int(idx.size()) - from, 700.f});
    }
    // the fast roads, each on its own height; a ramp lies a finger lower than the road it leaves
    if (const NiceWays* F = niceWays()) for (const auto& w : F->ways) for (size_t i0 = 0; i0 + 1 < w.at.size(); i0 += 32) {
        const size_t i1 = std::min(w.at.size() - 1, i0 + 32); const uint32_t base = uint32_t(verts.size()); const int from = int(idx.size()); float3 lo = w.at[i0].p, hi = lo;
        for (size_t i = i0; i <= i1; i++) {
            const auto& q = w.at[i]; const float3 t = simd_normalize(w.at[std::min(w.at.size() - 1, i + 1)].p - w.at[i ? i - 1 : 0].p), r = simd_normalize(simd_make_float3(t.z, 0, -t.x)), n = simd_cross(t, r); lo = simd_min(lo, q.p); hi = simd_max(hi, q.p);
            for (float s : {-1.f, 1.f}) { const float3 p = q.p + r * (s * q.half); Vtx v{}; v.p = {p.x, p.y + (w.ramp ? .015f : .036f), p.z}; v.n = {n.x, n.y, n.z}; v.uv = {q.s + 12.f, s * q.half}; v.col = {B(q.half * 16), 128, uint8_t(w.turn ? NiceMap::JUNCTION << 4 : (std::min(w.lanes, 7) | 8)), 0}; v.jn = {B((t.x + 1) * 127.5f), B((t.z + 1) * 127.5f), 255, 255}; verts.push_back(v); }
            if (i < i1) { const uint32_t k = base + uint32_t(i - i0) * 2; for (uint32_t j : {0u, 2u, 1u, 1u, 2u, 3u}) idx.push_back(k + j); }
        }
        const float3 c = (lo + hi) * .5f; chunks.push_back({simd_make_float4(c, simd_distance(lo, hi) * .5f + 8.f), from, int(idx.size()) - from, 3000.f});
    }
}
