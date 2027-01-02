// Street racing rivals (no Road Rash combat), Free Roam crew cruisers, traffic with Near-Miss detection, and police patrols.
#include "race.h"
#include "citygrid.h"
static float mix(float a,float b,float k){ return a+(b-a)*k; }
static float ease(float rate){ return 1-expf(-DT*rate); }

static int pickNextEdge(const CityGrid& G, int nodeId, int prevEdge, float3 preferDir, bool preferStraight, float r01) {
    const auto& adj = G.nodes[size_t(std::clamp(nodeId, 0, int(G.nodes.size()) - 1))].adj;
    if (adj.empty()) return std::max(0, prevEdge);
    int opts[8]; int nOpt = 0;
    int bestStraight = -1; float bestDot = -2.f;
    for (int eid : adj) {
        if (eid == prevEdge && adj.size() > 1) continue;
        const auto& e = G.edges[size_t(eid)];
        if (!e.traffic || (e.oneway && e.a != nodeId)) continue;
        if (nOpt < 8) opts[nOpt++] = eid;
        float2 d = (e.a == nodeId) ? (e.pts[1] - e.pts[0]) : (e.pts[e.pts.size() - 2] - e.pts.back());
        float l = std::max(1e-4f, simd_length(d));
        float dp = (d.x / l) * preferDir.x + (d.y / l) * preferDir.z;
        if (dp > bestDot) { bestDot = dp; bestStraight = eid; }
    }
    if (nOpt == 0) return G.real ? std::max(0, prevEdge) : adj[0];
    if (preferStraight && bestStraight >= 0 && bestDot > 0.35f) return bestStraight;
    return opts[std::clamp(int(r01 * nOpt), 0, nOpt - 1)];
}

static void advanceNavEdge(const CityGrid& G, GridNav& g, int arrivedNode, float curYaw, bool preferStraight, float r01) {
    float3 fwd = v3(sinf(curYaw), 0.f, cosf(curYaw));
    int ne = pickNextEdge(G, arrivedNode, g.edge, fwd, preferStraight, r01);
    const auto& e = G.edges[size_t(ne)];
    g.edge = ne;
    if (e.a == arrivedNode) { g.dir = 1; g.pos = 0.f; }
    else                    { g.dir = -1; g.pos = e.len; }
}

// How fast people really drive there, m/s
static float townPace(const CityGrid::RoadEdge& e,float who){ return (e.seafront?15.5f:e.isMain?12.5f:e.halfW<2.6f?7.f:9.5f)+3.5f*who; }

static void gridPose(const GridNav& g, float& x, float& z, float& yaw) {
    const CityGrid& G = cityGrid();
    G.edgePose(g.edge, g.pos, g.dir, g.lane + g.laneShift, x, z, yaw);
}

// The streets of the real town (zone 4) know their lanes.
static bool divided(const CityGrid::RoadEdge& e){ return e.zone==4 ? e.lanesPerWay()>=2 : e.zone==3 && e.halfW>=9.5f; }

static float laneFor(const CityGrid::RoadEdge& e,bool passing){
    if(e.zone==4) return e.laneAt(passing);
    return divided(e) ? e.halfW*(passing?.25f:.72f) : std::min(3.1f,e.halfW*.42f);
}

// A central tangent prevents the lane offset jumping across polyline seams.
static float2 trafficPose(const CityGrid& G,const GridNav& g,float& yaw){
    float x,z,ax,az,bx,bz;
    G.edgePose(g.edge,g.pos,g.dir,0,x,z,yaw);
    G.edgePose(g.edge,g.pos-5*g.dir,g.dir,0,ax,az,yaw);
    G.edgePose(g.edge,g.pos+5*g.dir,g.dir,0,bx,bz,yaw);
    yaw=atan2f(bx-ax,bz-az);
    return simd_make_float2(x,z)+simd_make_float2(cosf(yaw),-sinf(yaw))*(g.lane+g.laneShift);
}

static float2 waypoint(const GridNav& g){
    const float t=g.segment/16.f, u=1.f-t;
    return g.curve[0]*(u*u*u)+g.curve[1]*(3*u*u*t)+g.curve[2]*(3*t*t*u)+g.curve[3]*(t*t*t);
}

// Bridge the actual lane endpoints. Consume metres, not a fixed parameter
// step, so braking in the middle of a bend also stops progress on the curve.
static void joinRoad(const CityGrid& G,GridNav& g,const Car& c,int node,bool straight,float pick){
    const bool passing=divided(G.edges[g.edge])&&g.lane<4.f;
    advanceNavEdge(G,g,node,c.yaw,straight,pick);
    const auto& exit=G.edges[g.edge];
    g.lane=laneFor(exit,passing);
    g.laneShift=0;
    g.signalDir=0; g.signalT=0; g.targetLane=0;
    const float trim=std::min(13.f,exit.len*.31f);
    g.pos+=g.dir*trim;
    float yaw;
    g.curve[0]=simd_make_float2(c.x,c.z);
    g.curve[3]=trafficPose(G,g,yaw);
    const float alignment=cosf(yaw-c.yaw);
    const float arm=alignment<-.65f?trim*.84f:std::min(trim*.78f,simd_distance(g.curve[0],g.curve[3])*.39f);
    g.curve[1]=g.curve[0]+simd_make_float2(sinf(c.yaw),cosf(c.yaw))*arm;
    g.curve[2]=g.curve[3]-simd_make_float2(sinf(yaw),cosf(yaw))*arm;
    g.turnLimit=alignment>.92f?40.f:(alignment<-.65f?5.f:8.f);
    g.committed=false;
    g.segment=1;
    g.waypoint=waypoint(g);
}

static void driveCar(const CityGrid& G,GridNav& g,Car& c,float metres,float latVel=0.f){
    float yaw=c.yaw;
    float2 pos=simd_make_float2(c.x,c.z);
    while(g.segment){
        const float2 delta=g.waypoint-pos;
        const float len=simd_length(delta);
        if(len>.0001f) yaw=atan2f(delta.x,delta.y);
        if(len>metres && len>.0001f){
            pos+=delta*(metres/len);
            break;
        }
        pos=g.waypoint;
        metres=std::max(0.f,metres-len);
        if(++g.segment>16){ g.segment=0; break; }
        g.waypoint=waypoint(g);
    }
    if(!g.segment){
        g.pos+=g.dir*metres;
        pos=trafficPose(G,g,yaw);
        if(fabsf(latVel)>.05f&&c.v>2.f) yaw=remainderf(yaw+atan2f(latVel,std::max(c.v,6.f)),6.2831853f);
    }
    c.x=pos.x; c.z=pos.y; c.way=g.dir;
    c.yaw=remainderf(c.yaw+remainderf(yaw-c.yaw,6.2831853f)*ease(15),6.2831853f);
}

static float alongRoad(const CityGrid::RoadEdge& local,float2 player){
    float closest=0,best=1e20f;
    for(size_t k=1;k<local.pts.size();++k){
        const float2 d=local.pts[k]-local.pts[k-1],v=player-local.pts[k-1];
        const float u=std::clamp(simd_dot(v,d)/std::max(.0001f,simd_dot(d,d)),0.f,1.f);
        const float err=simd_dot(v-d*u,v-d*u);
        if(err<best){ best=err; closest=mix(local.cumLen[k-1],local.cumLen[k],u); }
    }
    return closest;
}

#include "cruise.h"

static int pickCityCarModel(bool french, int zone, bool seafront, float hour, float r01){
    hour -= floorf(hour / 24.f) * 24.f;
    const bool night = (hour < 6.0f || hour >= 22.0f);
    const bool warmDay = (hour >= 11.0f && hour <= 19.0f);
    const auto& CL = carList();
    float w[64]{};
    float sum = 0.f;
    const size_t n = std::min(CL.size(), size_t(64));
    for(size_t i = 0; i < n; ++i){
        const auto& c = CL[i];
        float wt = float(french ? c.town : (c.where >> CITY) & 1 ? c.share : 0);
        // Village (zone 2) admits rural/coastal American vehicles as well.
        if(!french && zone == 2 && wt <= 0.f && ((c.where >> 0) & 1)) wt = float(c.share) * .85f;
        if(wt <= 0.f) continue;
        if(c.id == "icecream")       wt = (!night && warmDay && (seafront || zone == 1)) ? 2.2f : 0.f;
        else if(c.id == "schoolbus") wt = (!night && zone == 2 && hour >= 7.f && hour <= 17.f) ? 1.5f : 0.f;
        else if(c.id == "townbus")   wt *= (zone == 3) ? 0.25f : (night ? 0.20f : 1.0f);
        else if(c.id == "taxi" || c.id == "taxifr") wt *= (zone == 3) ? 0.55f : (night ? 2.2f : (seafront ? 1.3f : 1.0f));
        else if(c.id == "sport" || c.id == "coupe" || c.id == "fastback" || c.id == "r205")
                                     wt *= (night || seafront || zone == 3) ? 1.65f : 1.0f;
        else if(c.id == "lorry" || c.id == "van" || c.id == "camion" || c.id == "hvan")
                                     wt *= (zone == 3) ? 1.85f : (seafront ? 0.35f : 0.9f);
        else if(c.id == "offroad" || c.id == "ute" || c.id == "lifted" || c.id == "motorhome")
                                     wt *= (zone == 2) ? 2.6f : (zone == 3 ? 0.45f : 0.35f);
        else if(c.id == "mini" || c.id == "smart" || c.id == "deuche") wt *= (zone == 3) ? 0.f : (seafront ? 1.4f : 1.0f);
        else if(c.id == "limo")      wt *= night ? 1.8f : 0.7f;
        w[i] = wt;
        sum += wt;
    }
    if(sum <= 1e-4f) return 0;
    float pick = std::clamp(r01, 0.f, .99999f) * sum;
    for(size_t i = 0; i < n; ++i){
        if(pick < w[i]) return int(i);
        pick -= w[i];
    }
    return 0;
}

void Race::spawnGridCar(size_t idx, float minDist, float maxDist) {
    if(idx>=car.size()) return;
    if(carNav.size()!=car.size()) carNav.resize(car.size());
    const CityGrid& G=cityGrid();
    const float px=b[0].x,pz=b[0].z;
    int nearEdge;
    G.distToStreet(px,pz,nullptr,&nearEdge);
    const auto& local=G.edges[nearEdge];
    const auto player=simd_make_float2(px,pz);
    const float closest=alongRoad(local,player);
    // Sample the street under the player first, including the eastern A8
    // tunnel below z=475. Do not mutate a live car until a safe slot exists.
    for(int tries=0;tries<64;++tries){
        GridNav g{};
        const bool nearby=tries<(local.zone==3||local.zone==1?24:5);
        float2 spot=player;
        if(G.real){ // a town this large is mostly out of sight: pick the street under a point near the player
            const float turn=6.2831853f*rnd(), far=mix(minDist,maxDist,sqrtf(rnd()));
            spot+=simd_make_float2(sinf(turn),cosf(turn))*far; G.distToStreet(spot.x,spot.y,nullptr,&g.edge);
        } else g.edge=nearby?nearEdge:std::min(int(rnd()*G.edges.size()),int(G.edges.size())-1);
        const auto& e=G.edges[g.edge];
        if(e.len<30.f||!e.traffic) continue;
        g.pos=G.real?alongRoad(e,spot):nearby?closest+((tries&1)?1.f:-1.f)*mix(minDist,maxDist,rnd()):14.f+rnd()*(e.len-28.f);
        if(g.pos<14.f||g.pos>e.len-14.f) continue;
        g.dir=e.oneway||rnd()<.5f?1:-1;
        const bool passing=divided(e)&&rnd()<.4f;
        g.lane=laneFor(e,passing);
        if(roadwork.active&&g.edge==roadwork.edge&&g.dir==roadwork.dir&&fabsf(g.lane-roadwork.closedLane)<2.2f){
            const float rel=(g.dir>0)?(g.pos-roadwork.pos):(roadwork.pos-g.pos);
            if(rel>-35.f&&rel<roadwork.len+25.f) continue;
        }
        float yaw;
        const auto pos=trafficPose(G,g,yaw);
        if(incident.active&&hypotf(pos.x-incident.x,pos.y-incident.z)<26.f) continue;
        const float d=simd_distance(pos,player);
        if(d<minDist||d>(tries<48?maxDist:440.f)) continue;
        bool overlap=false;
        for(size_t j=0;j<car.size();++j){
            if(j==idx||car[j].hint<0) continue;
            const float dx=car[j].x-pos.x,dz=car[j].z-pos.y;
            if(dx*dx+dz*dz<14*14 && fabsf(dx*cosf(yaw)-dz*sinf(yaw))<3.2f){ overlap=true; break; }
        }
        for(const auto& rider:b) if(rider.state!=AWAY&&hypotf(rider.x-pos.x,rider.z-pos.y)<12.f) overlap=true;
        if(overlap) continue;
        carNav[idx]=g;
        Car& c=car[idx];
        c.model=pickCityCarModel(G.real, e.zone,e.seafront,trafficHour,rnd());
        const bool night=(trafficHour<6.f||trafficHour>=22.f);
        c.x=pos.x; c.z=pos.y; c.yaw=yaw; c.y=G.elevation(c.x,c.z)+.036f;
        const float baseV=divided(e)?(passing?29.f:22.f):e.zone==1?19.f:11.f;
        c.v=c.want=e.zone==4?townPace(e,rnd()):(baseV+6.5f*rnd())*(night&&(divided(e)||e.isMain)?1.10f:1.0f);
        c.brake=c.stop=c.hurt=c.grade=c.roll=0;
        c.way=g.dir; c.s=0; c.d=0; c.hint=0;
        return;
    }
}

void Race::spawnGridRival(int idx) {
    if (idx <= 0 || idx >= int(b.size())) return;
    if (rivalNav.size() != b.size()) rivalNav.resize(b.size());
    const CityGrid& G = cityGrid();
    GridNav& g = rivalNav[idx];
    const float px = b[0].x, pz = b[0].z;
    const int pZone = G.inVillage(px, pz) ? 2 : (G.onHighway(px, pz) ? 1 : 0);
    const int nEdges = int(G.edges.size());
    for (int tries = 0; tries < 32; tries++) {
        int ei = std::clamp(int(rnd() * nEdges), 0, nEdges - 1);
        if (G.real) { const float turn = 6.2831853f * rnd(), far = 95.f + 445.f * sqrtf(rnd()); G.distToStreet(px + sinf(turn) * far, pz + cosf(turn) * far, nullptr, &ei); }
        if (tries < 22) {
            if (pZone == 1 && G.hwyEdgeIdx >= 0 && rnd() < .65f) ei = pz>475.f&&!G.a8Edges.empty()
                ? G.a8Edges[std::min(size_t(rnd()*G.a8Edges.size()),G.a8Edges.size()-1)] : G.hwyEdgeIdx;
            else if (pZone == 2 && G.edges[size_t(ei)].zone == 0) continue;
            else if (pZone == 0 && G.edges[size_t(ei)].zone == 2) continue;
        }
        const auto& e = G.edges[size_t(ei)];
        if (e.len < 40.f || !e.traffic) continue;
        g.edge = ei;
        g.dir  = (e.oneway || rnd() < .5f) ? 1 : -1;
        g.lane = G.real ? laneFor(e, false) : std::min(2.6f, e.halfW * .36f);
        g.pos  = 20.f + rnd() * std::max(1.f, e.len - 40.f);
        float x, z, yaw;
        gridPose(g, x, z, yaw);
        float d = hypotf(x - px, z - pz);
        if ((d < 95.f || d > 540.f) && tries < 26) continue;
        if (G.real && tries < 30) { bool taken = false; for (const auto& c : car) taken |= hypotf(c.x - x, c.z - z) < 16.f; for (const auto& o : b) taken |= &o != &b[idx] && hypotf(o.x - x, o.z - z) < 9.f; if (taken) continue; }
        placeAt(b[idx], x, z, yaw, G.real ? 10.f : 22.f);
        if (size_t(idx) < cruise.size()) cruise[size_t(idx)] = {};
        b[idx].gear = 3;
        return;
    }
}

void Race::initRoadwork(){
    roadwork={};
    if(!openCity()||b.empty()) return;
    const CityGrid& G=cityGrid();
    const auto& PL=cityPoiList();
    struct Cand { int edge, dir; float pos; };
    std::vector<Cand> cands;
    for(int ei:G.a8Edges){
        if(ei<0||ei>=int(G.edges.size())) continue;
        const auto& e=G.edges[size_t(ei)];
        if(!divided(e)||e.len<260.f) continue;
        for(int dir:{1,-1}){
            const float p0=(dir>0)?(e.len*.42f):(e.len*.58f);
            const float len=75.f;
            const float closedL=laneFor(e,false), openL=laneFor(e,true);
            bool ok=true;
            for(int k=0;k<=4&&ok;++k){
                const float s=p0+float(dir)*len*(float(k)/4.f);
                float xc,zc,yc, xo,zo,yo;
                G.edgePose(ei,s,dir,closedL,xc,zc,yc);
                G.edgePose(ei,s,dir,openL,xo,zo,yo);
                if(cityGrid().inTunnel(xc,zc)||cityGrid().inTunnel(xo,zo)||G.distFromAsphalt(xo,zo)>0.f){ ok=false; break; }
                if(hypotf(xc-b[0].x,zc-b[0].z)<180.f){ ok=false; break; }
                for(const auto& poi:PL) if(hypotf(xc-poi.wx,zc-poi.wz)<65.f){ ok=false; break; }
            }
            if(ok) cands.push_back({ei,dir,p0});
        }
    }
    if(cands.empty()) return;
    uint32_t h=seed^0x9E3779B9u; h^=h>>16; h*=0x7FEB352Du; h^=h>>15;
    const Cand& pick=cands[h%cands.size()];
    const auto& e=G.edges[size_t(pick.edge)];
    roadwork.active=true;
    roadwork.edge=pick.edge;
    roadwork.dir=pick.dir;
    roadwork.pos=pick.pos;
    roadwork.len=75.f;
    roadwork.closedLane=laneFor(e,false);
    roadwork.openLane=laneFor(e,true);
    G.edgePose(pick.edge,pick.pos,pick.dir,roadwork.closedLane,roadwork.x0,roadwork.z0,roadwork.yaw);
    float y1=0;
    G.edgePose(pick.edge,pick.pos+float(pick.dir)*roadwork.len,pick.dir,roadwork.closedLane,roadwork.x1,roadwork.z1,y1);
}

float Race::roadworkAhead() const {
    if(!roadwork.active||!openCity()||b.empty()) return -1.f;
    const Body& me=b[0];
    if(cosf(me.yaw-roadwork.yaw)<.72f) return -1.f;
    const float sn=sinf(roadwork.yaw), cs=cosf(roadwork.yaw);
    const float dx=roadwork.x0-me.x, dz=roadwork.z0-me.z;
    const float ahead=dx*sn+dz*cs;
    const float side=fabsf(dx*cs-dz*sn);
    if(side>15.f||ahead<-roadwork.len||ahead>240.f) return -1.f;
    return std::max(0.f,ahead);
}

void Race::initIncident(){
    incident={};
    if(!openCity()||b.empty()) return;
    const CityGrid& G=cityGrid();
    const auto& PL=cityPoiList();
    struct Cand { int edge, dir; float pos, lane; };
    std::vector<Cand> cands;
    for(int ei=0;ei<int(G.edges.size());++ei){
        if(roadwork.active&&ei==roadwork.edge) continue;
        const auto& e=G.edges[size_t(ei)];
        if(e.len<130.f||e.halfW<(e.zone==4?4.5f:6.8f)||!e.traffic) continue;
        for(int dir:{1,-1}){
            if(e.oneway&&dir<0) continue;
            const float pos=e.len*.5f;
            const float lane=divided(e)?laneFor(e,false):std::min(e.halfW-1.55f,laneFor(e,false)+1.2f);
            float ix,iz,iyaw, px,pz,pyaw;
            G.edgePose(ei,pos,dir,lane,ix,iz,iyaw);
            G.edgePose(ei,pos,dir,std::max(-e.halfW+2.2f,lane-3.4f),px,pz,pyaw);
            if(cityGrid().inTunnel(ix,iz)||G.distFromAsphalt(ix,iz)>0.f||G.distFromAsphalt(px,pz)>0.f) continue;
            if(hypotf(ix-b[0].x,iz-b[0].z)<180.f) continue;
            bool clear=true;
            for(const auto& poi:PL) if(hypotf(ix-poi.wx,iz-poi.wz)<65.f){ clear=false; break; }
            if(clear) cands.push_back({ei,dir,pos,lane});
        }
    }
    if(cands.empty()) return;
    uint32_t h=(seed^0x85EBCA6Bu)*0xC2B2AE35u; h^=h>>16;
    const Cand& pick=cands[h%cands.size()];
    incident.active=true;
    incident.edge=pick.edge;
    incident.dir=pick.dir;
    incident.pos=pick.pos;
    incident.lane=pick.lane;
    G.edgePose(pick.edge,pick.pos,pick.dir,pick.lane,incident.x,incident.z,incident.yaw);
    if(car.size()>=8){
        // Reuse the last pooled car slot so the breakdown adds zero extra vehicle budget or draw calls.
        const int idx=int(car.size())-1;
        incident.carIdx=idx;
        Car& c=car[size_t(idx)];
        GridNav& g=carNav[size_t(idx)];
        g={}; g.edge=pick.edge; g.dir=pick.dir; g.pos=pick.pos; g.lane=pick.lane; g.signalDir=2;
        c={}; c.model=int(h%std::min<size_t>(carList().size(),6)); c.tint=int((h>>8)%97);
        c.x=incident.x; c.z=incident.z; c.yaw=incident.yaw; c.y=G.elevation(c.x,c.z)+.042f;
        c.way=pick.dir; c.v=0.f; c.want=0.f; c.brake=1.f; c.stop=1e6f; c.hint=0;
    }
}

float Race::incidentAhead() const {
    if(!incident.active||!openCity()||b.empty()) return -1.f;
    const Body& me=b[0];
    if(cosf(me.yaw-incident.yaw)<.70f) return -1.f;
    const float sn=sinf(incident.yaw), cs=cosf(incident.yaw);
    const float dx=incident.x-me.x, dz=incident.z-me.z;
    const float ahead=dx*sn+dz*cs;
    const float side=fabsf(dx*cs-dz*sn);
    if(side>13.f||ahead<-14.f||ahead>210.f) return -1.f;
    return std::max(0.f,ahead);
}

void Race::prepareRivals(int mission){
    const auto& missions=missionList();
    if(mission<0||mission>=int(missions.size())||missions[mission].mode!=mode||
       mode==MODE_ROAM||mode==MODE_DRIFT||mode==MODE_CHRONO||fieldSize()<2) return;
    // Match the mission groups in career.cpp, not the current save. Replaying
    // the opening race should never pit a stock bike against the final grid.
    const int tier=mission>=missionIndex("m13")?3:mission>=missionIndex("m07")?2:mission>=1?1:0;
    if(tier==0) return;
    auto builds=std::make_shared<std::vector<RivalSetup>>();
    const int count=fieldSize();
    builds->reserve(count-1);
    for(int i=1;i<count;++i){
        Body& rider=b[i];
        const Who& who=riderList()[rider.who];
        Tuning tune;
        tune.level[UP_ENGINE]=tier-1+(who.crew==CREW_APEX||who.crew==CREW_REDLINE);
        tune.level[UP_WEIGHT]=tier-1+(who.crew==CREW_JACKALS);
        tune.level[UP_BRAKES]=tier;
        tune.level[UP_TIRES]=tier-1+(who.crew==CREW_PHANTOMS);
        tune.level[UP_NOS]=tier-1;
        tune.gearRatio=who.crew==CREW_REDLINE?.32f:who.crew==CREW_JACKALS?-.24f:0.f;
        tune.suspStiff=who.crew==CREW_PHANTOMS?.55f:0.f;
        builds->push_back({tunedBike(rider.bike,tune,who.crew),tune.level[UP_NOS]});
        rider.tanks=tune.maxTanks();
    }
    preparation=builds;
}

struct CrewStyle {
    float lineGain;       // racing-line amplitude multiplier
    float habitScale;     // personal lateral drift around ideal line
    float insideBias;     // defensive inside-corner bias (m along curvature sign)
    float laneSwitchCost; // inertia against weaving between lanes
    float carMargin;      // traffic clearance multiplier
    float bikeRepel;      // lateral clearance from rival bikes
    float cornerKeen;     // extra pace carried through bends
    float brakeHit;       // TTC threshold (s) for emergency braking behind traffic
    float nitroRatio;     // free-ahead vmax / v threshold for firing NOS
    float nitroMinV;      // minimum speed (m/s) to fire NOS
};
static CrewStyle crewStyle(int crew){
    switch(crew){
        case CREW_APEX:     return {1.06f, .35f,  .00f, .18f, 1.12f, 1.05f, +.025f, 1.15f, 1.14f, 20.f}; // surgical line, disciplined traffic, exit NOS
        case CREW_REDLINE:  return {.78f,  .75f,  .00f, .16f, .86f,  .95f,  .000f, .92f,  1.06f, 16.f}; // aggressive straights & early NOS, closer traffic passes
        case CREW_JACKALS:  return {.50f,  .60f, +.85f, .28f, .95f,  .72f, -.025f, 1.18f, 1.26f, 24.f}; // defensive inside line, physical, patient NOS
        case CREW_PHANTOMS: return {1.22f, .45f, -.35f, .10f, 1.02f, 1.00f, +.045f, 1.05f, 1.18f, 20.f}; // sweeping wide-entry apex line, nimble weaving, fast bends
        default:            return {.88f,  .80f,  .00f, .20f, 1.00f, 1.00f,  .000f, 1.10f, 1.22f, 20.f};
    }
}

// Free roam in the real town. What lies ahead along the way sets the speed: bends, queues, crossing cars and red lights
Input Race::cruiseCity(int i){
    Body& k=b[i]; constexpr float G0=::G; const CityGrid& G=cityGrid(); if(cruise.size()!=b.size()) cruise.resize(b.size()); Cruise& w=cruise[size_t(i)];
    const bool racing=i==outrunRival; const float v=k.speed, skill=riderList()[k.who].skill; const float2 at=simd_make_float2(k.x,k.z), me=simd_make_float2(b[0].x,b[0].z);
    auto P=[&](int j){ return w.p[(w.first+std::clamp(j,0,w.count-1))%Cruise::N]; };
    if(w.count){ int near=0; float d=1e9f; for(int j=0;j<std::min(10,w.count);j++){ const float q=simd_distance(P(j),at); if(q<d){ d=q; near=j; } } w.first=(w.first+near)%Cruise::N; w.count-=near; if(d>7.f) w.count=0; }
    if(!w.count&&!cruiseBegin(G,w,k,i)){ spawnGridRival(i); return {}; }
    const float2 away=me-at; const float far=simd_length(away);
    if(w.count<Cruise::N-18){ float seed=rnd(); if(!cruiseExtend(G,w,far>160.f&&!racing?away/far:simd_make_float2(0,0),racing,seed)&&w.count<4){ spawnGridRival(i); return {}; } }
    rivalNav[size_t(i)].edge=w.edge; rivalNav[size_t(i)].dir=w.dir; rivalNav[size_t(i)].pos=w.pos;
    const auto& road=G.edges[size_t(w.edge)];
    const float grip=racing?8.5f:5.f, brake=racing?6.5f:4.5f, cruiseV=racing?40.f+12.f*skill:townPace(road,skill)*1.3f;
    float cap=cruiseV;
    const float reach=12.f+v*3.2f; const int seen=std::min(w.count-1,int(reach/Cruise::STEP));
    bool red=false;
    for(int j=1;j<w.count-2;j++){
        const float dist=j*Cruise::STEP;
        const float2 a=P(j)-P(j-2), c=P(j+2)-P(j); const float la=simd_length(a), lc=simd_length(c);
        if(la>.5f&&lc>.5f){ const float turn=fabsf(atan2f(a.x*c.y-a.y*c.x,simd_dot(a,c)))/((la+lc)*.5f); const float vb=std::max(4.5f,sqrtf(grip/std::max(turn,1e-4f))); cap=std::min(cap,sqrtf(vb*vb+2*brake*std::max(0.f,dist-3.f))); }
        const int group=w.light[(w.first+j)%Cruise::N];
        if(!racing&&group>=0&&trafficLens(t,group)!=2&&v*v<2*8.5f*dist){ const float stop=sqrtf(2*brake*std::max(0.f,dist-1.5f)); if(stop<cap){ cap=stop; red=dist<12.f; } }
    }
    // the others: for each place in the street, how fast we could go there
    const int fore=std::min(w.count-1,2+int(v*.5f)); float lo=w.lo[w.first%Cruise::N],hi=w.hi[w.first%Cruise::N]; for(int j=1;j<=fore;j++){ lo=std::max(lo,w.lo[(w.first+j)%Cruise::N]); hi=std::min(hi,w.hi[(w.first+j)%Cruise::N]); }
    const float places[6]={0.f,lo,hi,std::max(lo,-1.8f),std::min(hi,1.8f),w.step}; float pace[6]; bool queue[6]={}; for(float& q:pace) q=cap;          // the last one: where we are
    auto meet=[&](float ox,float oz,float oyaw,float ov,float halfLen,float halfWid){
        const float2 o=simd_make_float2(ox,oz), ovel=simd_make_float2(sinf(oyaw),cosf(oyaw)); if(simd_distance(o,at)>reach+halfLen) return;
        const float2 ahead=simd_normalize(P(std::min(3,w.count-1))-P(0)+simd_make_float2(sinf(k.yaw),cosf(k.yaw))*.1f); const float front=simd_dot(o-at,ahead); if(front<-1.f&&simd_distance(o,at)<20.f) return;
        int jn=0; float dn=1e9f; for(int j=0;j<=seen;j++){ const float q=simd_distance(P(j),o); if(q<dn){ dn=q; jn=j; } } if(!jn&&front<-1.f) return;          // behind us
        float2 dir=P(jn+1)-P(std::max(0,jn-1)); const float dl=simd_length(dir); if(dl<.1f) return; dir/=dl; float along=simd_dot(ovel,dir); float2 off=o-P(jn); float s=jn*Cruise::STEP;
        float half=halfWid, len=halfLen, vo=ov*along;
        if(fabsf(along)<.6f){ half=halfLen; len=halfWid; if(ov>1.f){ off+=ovel*(ov*std::min(2.5f,s/std::max(v,4.f))); vo=0; } }          // it crosses: where will it be when we get there
        if(front<len+.2f&&simd_distance(o,at)<len+4.f) return;          // beside us: it waits for us to ride on
        if(jn==seen&&simd_dot(o-P(jn),dir)>len+2.f) return;
        if(racing&&along<-.6f) s*=v/std::max(1.f,v+ov);          // it comes towards us: we meet halfway
        const float side=off.x*dir.y-off.y*dir.x, gap=s-len-1.1f;
        for(int q=0;q<6;q++) if(fabsf(side-places[q])<half+.7f){ const float room=gap-1.6f-.25f*v; const float u=sqrtf(std::max(0.f,vo)*std::max(0.f,vo)+2*brake*std::max(0.f,room))*(room<0?.6f:1.f); if(u<pace[q]){ pace[q]=u; queue[q]=along>.6f; } }
    };
    for(const auto& c:car) if(c.hint>=0||fabsf(c.x)<1e5f) meet(c.x,c.z,c.yaw,c.v,carList()[c.model].len*.5f,carList()[c.model].wid*.5f);
    for(int j=0;j<int(b.size());j++) if(j!=i&&b[j].state!=AWAY){ const bool up=b[j].state==RIDING; const float2 o=up||size_t(j)>=doll.size()?simd_make_float2(b[j].x,b[j].z):simd_make_float2(doll[size_t(j)].p[0].x,doll[size_t(j)].p[0].z); meet(o.x,o.y,b[j].yaw,up?b[j].speed:0.f,1.f,.45f); if(!up) meet(b[j].x,b[j].z,b[j].yaw,0.f,1.f,.8f); }
    const float middle=racing&&!road.oneway?.55f-road.laneAt(false):-9.f;          // in a duel the left half will do to get past a car
    int pick=0; float best=-1e9f; for(int q=0;q<5;q++){ const float score=pace[q]-fabsf(places[q])*.35f-fabsf(places[q]-w.step)*.9f-std::max(0.f,middle-places[q])*1.2f; if(score>best){ best=score; pick=q; } }
    const float aside=(racing?4.5f:2.4f)*DT; w.step+=std::clamp(places[pick]-w.step,-aside,aside)*std::clamp(v/5.f,w.wait>20.f?.4f:0.f,1.f); w.step=std::clamp(w.step,std::min(lo,0.f),std::max(hi,0.f));
    cap=std::min(pace[pick],pace[5]<1.5f&&v<4.f?pace[5]:pace[5]+2.5f);          // no swinging out from a standstill behind a bumper
    const bool line=red||(queue[5]&&w.wait<20.f); if(w.wait>6.f&&!line) cap=std::max(cap,2.5f);          // everybody waits for everybody: squeeze past
    w.wait=v<1.5f&&(cap<1.5f||(w.wait>6.f&&!line))?w.wait+DT:0.f;
    // steer for a point ahead on the way
    const int aim=std::max(2,int(std::clamp(3.f+.42f*v,4.f,22.f)/Cruise::STEP+.5f)); const float2 tangent=P(aim+1)-P(aim-1); const float tl=std::max(.1f,simd_length(tangent));
    const float2 goal=P(aim)+simd_make_float2(tangent.y,-tangent.x)/tl*w.step, d=goal-at; const float L=std::max(1.5f,simd_length(d)), err=remainderf(atan2f(d.x,d.y)-k.yaw,6.2831853f);
    const float most=atanf(tanf(bikeList()[k.bike].lean)/SHARP)*std::min(1.f,v/6.f), lock=G0*SHARP*tanf(most)/std::max(v,4.5f)+(v<11.f?1.15f*(1.f-v/11.f):0.f);
    Input in{}; in.steer=std::clamp(2.f*sinf(std::clamp(err,-1.5f,1.5f))*std::max(v,2.f)/L/std::max(.2f,lock),-1.f,1.f);
    if(fabsf(err)>.9f) cap=std::min(cap,5.f);
    in.throttle=v<cap-.2f?std::clamp((cap-v)*.25f,.12f,1.f):0.f; in.brake=v>cap+.4f?std::clamp((v-cap)*.22f,0.f,1.f):0.f; if(cap<.6f) in.brake=std::max(in.brake,.4f);
    if(racing&&v>25.f&&cap>v*1.15f&&fabsf(err)<.10f&&k.tanks>0&&k.nitro<=0&&clock>=mind[size_t(i)].boostReady&&!k.air) in.nitro=true;
    return in;
}

Input Race::rival(int i){
    Body&k=b[i]; Mind&m=mind[i]; const Who&w=riderList()[k.who]; const Track&T=*trk; const float H=T.def.half, v=k.speed; const bool cop=i>=COP();
    const CrewStyle cs=cop?CrewStyle{.88f,.80f,0.f,.20f,1.f,1.f,0.f,1.10f,1.22f,20.f}:crewStyle(w.crew);
    if(clock<m.late&&!cop) return {};
    if(openCity()&&cop) return pursueCity(i);
    // Look down the actual heading in the city, where s/d can belong to
    // another street. Do this only when a boost is otherwise possible.
    auto boostClear=[&](const Input& in){
        if(cop||k.tanks<=0||k.nitro>0||clock<m.boostReady||k.done||k.air||
           k.off>.25f||in.throttle<.75f||in.brake>.05f||fabsf(in.steer)>.32f) return false;
        constexpr float horizon=1.65f;
        const float reach=std::max(32.f,v*horizon);
        const float sn=sinf(k.yaw),cs=cosf(k.yaw);
        auto blocks=[&](const auto& other,float width,float speed=0.f){
            float along=gap(other.s,k.s),side=other.d-k.d;
            if(openCity()||openDrag()){
                const float dx=other.x-k.x,dz=other.z-k.z;
                along=dx*sn+dz*cs; side=dx*cs-dz*sn;
            }
            if(along<=0.f||fabsf(side)>=width) return false;
            if(along<reach) return true;
            // Keep the 1.65 s margin when traffic approaches head-on.
            if(speed<=0.f||along>=(v+speed)*horizon) return false;
            const float closing=v-speed*cosf(other.yaw-k.yaw);
            return along<closing*horizon;
        };
        for(const auto& a:car) if(blocks(a,carList()[a.model].wid*.5f+1.4f,a.v)) return false;
        for(const auto& r:b) if(&r!=&k&&r.state!=AWAY&&blocks(r,1.65f)) return false;
        return true;
    };

    // Open-world roaming crew bikers: cruise Nice Côte d'Azur, Basse Corniche / Route 99 & Bayview Village!
    if(openCity()&&!cop){
        if(rivalNav.size()!=b.size()) rivalNav.resize(b.size());
        GridNav& g=rivalNav[i];
        const CityGrid& G=cityGrid();
        if(i!=outrunRival && hypotf(k.x-b[0].x,k.z-b[0].z)>740.f){ spawnGridRival(i); return {}; }
        if(G.real) return cruiseCity(i);
        if(g.edge<0||g.edge>=int(G.edges.size())) g.edge=0;
        const auto& e=G.edges[size_t(g.edge)];

        // Project biker's current position along the active polyline edge
        float bestS=g.pos, bestD=1e9f;
        float2 kp=simd_make_float2(k.x,k.z);
        for(size_t s=0;s+1<e.pts.size();s++){
            float2 ab=e.pts[s+1]-e.pts[s]; float l2=simd_dot(ab,ab);
            float u=l2>1e-6f?std::clamp(simd_dot(kp-e.pts[s],ab)/l2,0.f,1.f):0.f;
            float d=simd_distance(kp,e.pts[s]+ab*u);
            if(d<bestD){ bestD=d; bestS=e.cumLen[s]+u*(e.cumLen[s+1]-e.cumLen[s]); }
        }
        g.pos=bestS;
        const float distToNode=(g.dir>0)?std::max(0.f,e.len-g.pos):std::max(0.f,g.pos);
        if(distToNode<20.f){
            int arrived=(g.dir>0)?e.b:e.a;
            advanceNavEdge(G, g, arrived, k.yaw, (i==outrunRival)||rnd()<.52f, rnd());
            g.lane=std::min(2.6f,G.edges[size_t(g.edge)].halfW*.36f);          // as wide as this street allows, not the last one
        }

        const auto& ce=G.edges[size_t(g.edge)];
        const float lookS=std::clamp(g.pos+g.dir*28.f,0.f,ce.len);
        float tx, tz, tyaw;
        G.edgePose(g.edge, lookS, g.dir, g.lane, tx, tz, tyaw);
        const float wantYaw=atan2f(tx-k.x,tz-k.z);
        const float err=remainderf(wantYaw-k.yaw,6.2831853f);
        Input in{};
        in.steer=std::clamp(err*2.1f,-1.f,1.f);
        const float cruise = (i==outrunRival) ? (46.f+12.f*w.skill) : ((ce.zone==1?36.f:26.f)+10.f*w.skill);
        const float cap = (fabsf(err)>.36f || distToNode<38.f) ? std::min(cruise, 18.f) : cruise;
        in.throttle = (v < cap) ? std::clamp((cap-v)*.22f, .2f, 1.f) : 0.f;
        in.brake    = (v > cap + 5.f) ? std::clamp((v-cap)*.08f, 0.f, .85f) : 0.f;
        for(const auto& c:car){
            float dx=c.x-k.x, dz=c.z-k.z, d=hypotf(dx,dz);
            if(d<22.f){
                float fwd=dx*sinf(k.yaw)+dz*cosf(k.yaw);
                float side=dx*cosf(k.yaw)-dz*sinf(k.yaw);
                if(fwd>1.f&&fwd<20.f&&fabsf(side)<2.6f){
                    in.steer=std::clamp(in.steer+(side>0?-.7f:.7f),-1.f,1.f);
                    if(fwd<10.f){ in.throttle=0; in.brake=.7f; }
                }
            }
        }
        if(i==outrunRival&&v>25.f&&fabsf(err)<.10f&&distToNode>v*2.2f)
            in.nitro=boostClear(in);
        return in;
    }

    // Drag mode rival: clean straight-line launch & high-speed acceleration
    if(mode==MODE_DRAG&&!cop){
        if(openDrag()){
            float tz=CityGrid::DRAG_Z+m.lane;
            for(const auto& c:car){
                const float ahead=c.x-k.x;
                if(ahead>0&&ahead<35.f+v&&fabsf(c.z-tz)<carList()[c.model].wid*.5f+1.6f){
                    tz=CityGrid::DRAG_Z+(c.z>CityGrid::DRAG_Z?-1.f:1.f);
                    break;
                }
            }
            const float wantYaw=atan2f(42.f, tz-k.z);
            const float err=remainderf(wantYaw-k.yaw, 6.2831853f);
            Input in{};
            in.steer=std::clamp(err*2.4f,-1.f,1.f);
            in.throttle=1.f; in.brake=0.f;
            if(clock>3.5f&&v>38.f) in.nitro=boostClear(in);
            return in;
        }
        Input in=autopilot(i,m.lane,99.f,1.02f);
        in.throttle=1.f; in.brake=0.f;
        if(clock>3.5f&&v>40.f) in.nitro=boostClear(in);
        return in;
    }
    // Ten times a second: pick the cleanest, fastest open lane through traffic (shaped by gang riding style)
    if((tick+i*5)%12==0){
        const float bendCv=T.val(T.curv,k.s+12.f+v*.35f);
        const float bendSign=fabsf(bendCv)>.0035f?(bendCv>0.f?1.f:-1.f):0.f;
        // In town the tarmac is as wide as it is, and the left half belongs to those who come towards us: it is only for getting past a car, and the pavement only where a street is too narrow for that
        const float ahead=k.s+6+v*.50f; const bool town=!T.own.empty(); float lo=-H+.75f, hi=H-.75f, own=lo, kerbL=lo, kerbR=hi;
        if(town){ lo=-T.val(T.roomL,ahead); hi=std::max(lo+.1f,T.val(T.roomR,ahead)); kerbL=std::clamp(-T.val(T.kerbL,ahead),lo,hi); kerbR=std::clamp(T.val(T.kerbR,ahead),kerbL,hi); own=std::clamp(T.val(T.own,ahead),kerbL,kerbR); }
        float want=std::clamp(T.val(T.line,k.s+8+v*.50f)*cs.lineGain+m.habit*cs.habitScale+bendSign*cs.insideBias,own+(town?0.f:.05f),std::max(own+(town?0.f:.05f),kerbR-(town?0.f:.05f))), best=1e9f, pick=k.d; m.gap=9; const float soon=town?2.5f:3.6f;
        for(int c=0;c<=12;c++){
            float d=lo+(hi-lo)*c/12, cost=fabsf(d-want)*.30f+fabsf(d-k.d)*cs.laneSwitchCost+(d<own?.8f+(own-d)*1.1f:0.f)+(d<kerbL-.1f||d>kerbR+.1f?4.f+1.5f*std::max(kerbL-d,d-kerbR):0.f), block=9;
            for(int j=0;j<int(b.size());j++) if(j!=i&&b[j].state!=AWAY){
                const Body&o=b[j]; float g=gap(o.s,k.s); if(g<.8f||g>70) continue; bool down=o.state!=RIDING;
                float c_=v-(down?0:o.speed), near=(down?1.7f:1.25f)*cs.bikeRepel; if(!down&&g>5+c_*2.2f) continue;
                float q=fabsf(d-o.d); if(q<near) cost+=(near-q)*(down?9:5)*(1-g/80);
                if(down){ float q2=fabsf(d-T.project(doll[j].p[0].x,doll[j].p[0].z,o.hint).d); if(q2<near) cost+=(near-q2)*9*(1-g/80); }
            }
            for(auto&o:car){
                float g=gap(o.s,k.s), rel=v-o.way*o.v; if(g<-5||rel<=0) continue; float tt=std::max(0.f,g-4)/rel; if(tt>soon) continue;
                float q=fabsf(d-o.d), safeW=2.5f*cs.carMargin; if(q<safeW){ cost+=(safeW+.3f-q)*11*(1-tt/(soon+.3f)); if(g>1.f&&q<1.6f*cs.carMargin) block=std::min(block,tt); }
            }
            if(cost<best){ best=cost; pick=d; m.gap=block; }
        }
        m.lane=pick;
    }
    // Pace: cruising in Free Roam unless challenged to an Outrun; competitive street racing in races & Outruns
    const bool roamingCruiser=(mode==MODE_ROAM&&i!=outrunRival&&i!=0&&!cop);
    float dp=b[0].prog-k.prog;
    float f=PACK.base+.11f*w.skill+PACK.ahead*std::clamp(dp/200,0.f,1.f)+.09f*std::clamp((dp-250)/500,0.f,1.f)-PACK.near*std::clamp((-dp-4)/115,0.f,1.f)-PACK.far*std::clamp((-dp-119)/420,0.f,1.f);
    if(!roamingCruiser&&!cop&&fabsf(T.val(T.curv,k.s+14.f))>.0045f) f+=cs.cornerKeen;
    float cap=99.f, lane=m.lane;
    if(roamingCruiser){ cap=32.f+12.f*w.skill; f=.86f; }
    else if(i==outrunRival){ f=std::clamp(.88f+.12f*w.skill+.08f*std::clamp(dp/140.f,-.5f,1.f),.82f,1.06f); }
    if(b[0].done&&mode!=MODE_ROAM) f=.93f;
    if(cop){
        const bool inter=isInterceptor(i);
        f=(inter?1.04f:.98f)+.02f*pursuit.heat;
        const float gapToBike=gap(b[0].s,k.s);
        if(gapToBike<0 && gapToBike>-110.f) cap=std::max(5.f,b[0].speed*(inter?.76f:.65f));
        if(gapToBike>=0 && gapToBike<60.f){
            cap=std::max(0.f,b[0].speed+std::clamp((gapToBike-4.f)*(inter?.85f:.72f),-5.f,inter?16.f:12.f));
            // Interceptor flanks on the right while leaving the opposite lane open for escape.
            const float sideOff=inter?2.1f:((i-COP())%2?1.7f:-1.7f);
            lane=std::clamp(b[0].d+sideOff,-H+.9f,H-.9f);
        }
    }

    auto meet=[&](float d){ float t_=9; for(auto&o:car){ float g=gap(o.s,k.s), rel=v-o.way*o.v; if(g<0||rel<=.5f||fabsf(d-o.d)>1.65f) continue; t_=std::min(t_,std::max(0.f,g-4)/rel); } return t_; };
    Input in=autopilot(i,lane,cap,f);
    float hit=std::min(m.gap,meet(k.d)+(fabsf(lane-k.d)>.5f?.35f:0));
    if(hit<cs.brakeHit){ in.brake=std::max(in.brake,.9f*(cs.brakeHit-hit)+.25f); in.throttle=0; }
    if(!roamingCruiser&&hit>3.f&&k.throttle>.8f&&v>cs.nitroMinV&&clock>5.f&&boostClear(in)){
        float free=99;
        for(float q=10;q<190;q+=20) free=std::min(free,T.val(T.vmax,k.s+q));
        in.nitro=free>v*cs.nitroRatio;
    }
    return in;
}

// ================================================================ cars: traffic + NFSU2 Near-Miss NOS recharge
bool Race::enter(Car&c,float from,float to){
    const float me=b.empty()?0:b[0].s, last=trk->lastCar(me);
    for(int k=0;k<12;k++){ float s=trk->wrapS(me+from+(to-from)*rnd()); bool free=true;
        if(k<11&&trk->inNarrow(s,20)) continue;
        if(s>last){ if(k<11) continue; if(me>BEHIND) s=rnd()*(me-BEHIND); }          // beyond the last street for cars: lanes too narrow for them, or the way back of a dead-end run. Then it waits its turn far behind us
        for(auto&o:car) if(&o!=&c&&o.s>=0&&o.way==c.way&&fabsf(gap(o.s,s))<12+(carList()[o.model].len+carList()[c.model].len)*.5f) free=false; if(free||k==11){ c.s=s; c.d=trk->lane.empty()?c.way*trk->def.half*LANE:trk->val(trk->lane,s); c.v=c.want; c.stop=c.brake=c.hurt=0; c.hint=-1; c.yaw=0; return free; } } return false; }
void Race::traffic(){
    const Track&T=*trk;

    // Open-world Azuria Bay 2D Road-Network Traffic (+ 1000 m Drag Strip outer-lane cars!)
    if(openCity()||openDrag()){
        const CityGrid& G=cityGrid();
        if(!openDrag()&&carNav.size()!=car.size()){ carNav.resize(car.size()); for(size_t i=0;i<car.size();i++) spawnGridCar(i,65.f,380.f); }
        const float px=b.empty()?-140.f:b[0].x, pz=b.empty()?-480.f:b[0].z;
        for(size_t ci=0;ci<car.size();ci++){
            Car& c=car[ci];
            const CarSpec& S=carList()[c.model];
            c.stop=std::max(0.f,c.stop-DT); c.hurt=std::max(0.f,c.hurt-DT);
            if(openDrag()){
                float want=c.stop>0?0.f:c.want;
                bool hardBrk=false;
                const float cs=sinf(c.yaw), cc=cosf(c.yaw);
                for(size_t j=0;j<b.size();j++){
                    const Body& o=b[j]; if(o.state==AWAY) continue;
                    const float dx=o.x-c.x, dz=o.z-c.z;
                    const float fwdD=dx*cs+dz*cc, sideD=dx*cc-dz*cs;
                    if(fwdD>0.f&&fwdD<28.f+S.len*.5f&&fabsf(sideD)<S.wid*.5f+1.15f){
                        want=std::min(want,fwdD<S.len*.5f+5.f?0.f:std::max(0.f,(fwdD-S.len*.5f-5.f)*.7f));
                        hardBrk=true;
                    }
                }
                float a=std::clamp((want-c.v)*(hardBrk?3.2f:1.8f),hardBrk?-14.f:-8.f,2.2f);
                c.v=std::max(0.f,c.v+a*DT);
                c.brake=mix(c.brake,(a<-.7f||hardBrk||c.stop>0)?1.f:0.f,ease(15));
                c.x+=float(c.way)*c.v*DT;
                if(c.x<CityGrid::DRAG_X0+45.f) c.x=CityGrid::DRAG_X1-45.f;
                if(c.x>CityGrid::DRAG_X1-45.f) c.x=CityGrid::DRAG_X0+45.f;
                c.y=G.elevation(c.x,c.z)+.036f;
                c.wheel=fmodf(c.wheel+c.v*DT/.33f,6.2831853f);
                continue;
            }
            GridNav& g=carNav[ci];
            g.hornCd=std::max(0.f,g.hornCd-DT);
            if(incident.active&&int(ci)==incident.carIdx){
                c.x=incident.x; c.z=incident.z; c.yaw=incident.yaw; c.v=0.f; c.brake=1.f; c.stop=1e6f; c.hint=0;
                g.signalDir=2; g.stuckT=0.f;
                continue;
            }
            const size_t activeCars=car.empty()?0:std::clamp<size_t>(size_t(roundf(float(car.size())*trafficDensity(trafficHour))),1,car.size());
            if(ci>=activeCars){
                if(c.hint<0) continue;
                if(hypotf(c.x-px,c.z-pz)>300.f){ c.hint=-1; c.x=1e6f; c.z=1e6f; c.v=0.f; g.stuckT=0.f; continue; }
            } else if(c.hint<0||hypotf(c.x-px,c.z-pz)>460.f||(G.real&&g.stuckT>35.f&&hypotf(c.x-px,c.z-pz)>90.f)){          // one that got stuck for good is taken away where nobody looks
                spawnGridCar(ci,100.f,340.f);
                if(c.hint<0){ c.x=1e6f; c.z=1e6f; c.v=0.f; }
                continue;
            }
            const auto& road=G.edges[g.edge];
            if(!g.segment && (g.dir>0?road.len-g.pos:g.pos)<=std::min(13.f,road.len*.31f)){
                const int node=g.dir>0?road.b:road.a;
                if(G.nodes[size_t(node)].gate&&(road.oneway||hypotf(c.x-px,c.z-pz)>110.f)){ c.hint=-1; c.x=1e6f; c.z=1e6f; c.v=0.f; continue; }          // out of the map; another one comes in elsewhere
                const bool straight=rnd()<(divided(road)?.94f:.58f);
                joinRoad(G,g,c,g.dir>0?road.b:road.a,straight,rnd());
                if(G.real) c.want=townPace(G.edges[g.edge],rnd());
            }

            float want=c.stop>0?0.f:c.want;
            if(g.segment) want=std::min(want,g.turnLimit);
            float travelCap=1e6f;
            bool hardBrake=false, hornPlayer=false, redLightHold=false;
            float wantShift=0.f;
            const float cs=sinf(c.yaw), cc=cosf(c.yaw);
            const float halfL=S.len*.5f, halfW=S.wid*.5f;
            const float stopDist=7.5f+c.v*c.v/13.f+halfL;

            // Stop the front bumper short of the painted line. Once inside
            // the junction, clear it even if the opposing phase begins.
            const int group=road.signalFor(g.dir);
            if(!g.segment && group>=0){
                const float left=(g.dir>0?road.len-g.pos:g.pos)-road.stopFor(g.dir)-halfL;
                const int lens=trafficLens(t,group);
                if(left<0 || (lens==1 && left<c.v*c.v/14.f+.18f*c.v)) g.committed=true;
                if(lens!=2 && !g.committed && left<stopDist+12.f){
                    const float space=std::max(0.f,left-.65f);
                    want=std::min(want,std::min(sqrtf(10.f*space),1.6f*space));
                    travelCap=std::min(travelCap,space);
                    if(c.v*c.v>12.f*space) hardBrake=true;
                    if(space<4.f) redLightHold=true;
                }
            }

            // 1. Follow distance & intersection yield for other cars
            bool slowAhead=false;
            for(size_t j=0;j<car.size();j++) if(j!=ci&&car[j].hint>=0){
                const float dx=car[j].x-c.x, dz=car[j].z-c.z;
                if(fabsf(dx)>stopDist+18.f||fabsf(dz)>stopDist+18.f) continue;
                const float fwd=dx*cs+dz*cc, side=dx*cc-dz*cs;
                if(ci<j&&g.segment&&g.stuckT>9.f&&carNav[j].stuckT>9.f&&fwd<halfL) continue;          // two that turned into the same street side by side: the first one goes
                const CarSpec& OS=carList()[car[j].model];
                const float ocs=sinf(car[j].yaw), occ=cosf(car[j].yaw);
                const float align=cs*ocs+cc*occ;
                // Soft bumper contact in the existing neighbour pass. Only
                // the trailing car yields, preserving the lead car's exit.
                if(align>.72f && fwd>0 && fabsf(side)<halfW+OS.wid*.5f){
                    const float space=fwd-halfL-OS.len*.5f;
                    travelCap=std::min(travelCap,std::max(0.f,space-.12f));
                    if(space<1.f&&c.v>car[j].v){ hardBrake=true; want=0; }
                }
                if(fwd>0.f&&fwd<stopDist+OS.len*.5f+6.f&&fabsf(side)<halfW+OS.wid*.5f+.55f&&align>.25f){
                    // Leave 3.2 m at rest and 1.15 s of headway in motion.
                    // A stopped leader must not freeze the queue at detection range.
                    const float gap_=std::max(0.f,fwd-halfL-OS.len*.5f-3.2f);
                    const float lead=car[j].v*align;
                    const float tgt=std::min(gap_/1.15f,sqrtf(lead*lead+2.f*6.5f*gap_));
                    if(tgt<want){ want=tgt; if(gap_<6.f) hardBrake=true; }
                    if(align>.75f&&fwd<52.f&&lead>=4.f&&lead<c.want-2.5f) slowAhead=true;
                } else if(fwd>0.f&&fwd<stopDist+OS.wid*.5f+4.f&&fabsf(side)<halfW+OS.len*.5f+.65f&&fabsf(align)<=.55f){
                    // Broadside/crossing car already inside our corridor: yield unless breaking a mutual junction deadlock.
                    const bool bothStuck=(g.stuckT>1.6f&&carNav[j].stuckT>1.0f);
                    const bool hasPriority=bothStuck&&(g.segment>carNav[j].segment||(g.segment==carNav[j].segment&&ci<j));
                    if(!hasPriority){
                        const float space=std::max(0.f,fwd-halfL-OS.wid*.5f-1.8f);
                        const float tgt=space<=0.f?0.f:std::min(space/1.1f,sqrtf(10.f*space));
                        want=std::min(want,tgt);
                        travelCap=std::min(travelCap,std::max(0.f,fwd-halfL-OS.wid*.5f-.25f));
                        if(space<6.f) hardBrake=true;
                    }
                } else if(fwd>1.f&&fwd<16.f+c.v*.85f&&fabsf(side)<9.5f&&fabsf(align)<.55f){
                    // Cross-traffic car at intersection: check if it crosses our path soon
                    const float ovSide=(ocs*cc-occ*cs)*car[j].v;
                    if(side*ovSide<-0.6f){
                        const float tc=fabsf(side)/std::max(1.f,fabsf(ovSide));
                        const float tMe=fwd/std::max(1.f,c.v);
                        const bool tieBreak=(fabsf(tc-tMe)<=.18f && j<ci);
                        const bool theyFirst=(tc<tMe-.18f);
                        if(tc<1.8f && (theyFirst || tieBreak)){
                            const float space=std::max(0.f,fwd-halfL-OS.wid*.5f-1.6f);
                            want=std::min(want,fwd<11.f?0.f:std::min(3.5f,sqrtf(8.f*space)));
                            hardBrake=true;
                        }
                    }
                }
            }

            // 2. Smart Motorcycle-Aware Traffic AI: detect, brake, yield, swerve slightly & honk for bikes and downed riders!
            for(size_t j=0;j<b.size();j++){
                const Body& o=b[j]; if(o.state==AWAY) continue;
                float bx=o.x, bz=o.z, bvx=0.f, bvz=0.f;
                if(o.state==RIDING){ bvx=sinf(o.yaw)*o.speed; bvz=cosf(o.yaw)*o.speed; }
                else if(j<doll.size()){ bx=doll[j].p[0].x; bz=doll[j].p[0].z; }
                const float dx=bx-c.x, dz=bz-c.z;
                if(fabsf(dx)>stopDist+30.f||fabsf(dz)>stopDist+30.f) continue;
                const float fwdD=dx*cs+dz*cc, sideD=dx*cc-dz*cs;
                const float bFwd=bvx*cs+bvz*cc, bSide=bvx*cc-bvz*cs;
                const float laneBand=halfW+1.05f;

                if(fwdD>-halfL*.35f&&fwdD<stopDist+16.f&&fabsf(sideD)<laneBand){
                    const float clear=fwdD-(halfL+5.8f);
                    if(bFwd<-3.5f){
                        // Oncoming bike in our lane! Brake firmly, steer gently aside within lane, and honk!
                        const float closing=c.v-bFwd;
                        const float ttc=std::max(0.f,fwdD-halfL)/std::max(1.f,closing);
                        if(ttc<2.4f||fwdD<32.f){
                            want=std::min(want,fwdD<14.f?0.f:std::max(0.f,c.want*.22f));
                            hardBrake=true;
                            wantShift=(sideD>=0.f?-1.10f:1.10f);
                            if(j==0&&fwdD<40.f&&g.hornCd<=0.f) hornPlayer=true;
                        }
                    } else if(o.state!=RIDING||bFwd<c.v-.8f||clear<3.f){
                        // Bike stopped, downed, or riding slower right ahead in our lane -> realistic progressive/emergency braking!
                        const float safeV=(clear<=0.f)?0.f:((bFwd>1.f?bFwd*.85f:0.f)+sqrtf(2.f*7.2f*clear)*.68f);
                        const float capV=(bFwd<=.8f)?(clear<=0.f?0.f:sqrtf(2.f*8.0f*clear)):safeV;
                        if(capV<want){
                            want=std::min(want,capV);
                            if(clear<11.f||c.v-want>5.f){
                                hardBrake=true;
                                if(j==0&&fwdD<26.f&&c.v>4.f&&g.hornCd<=0.f) hornPlayer=true;
                            }
                        }
                        if(clear<8.f&&fabsf(sideD)>.35f) wantShift=(sideD>=0.f?-.75f:.75f);
                    }
                } else if(fwdD>1.f&&fwdD<stopDist+18.f&&fabsf(sideD)>=laneBand&&fabsf(sideD)<13.f){
                    // Bike cutting across our lane (intersection or sharp lane change): predict crossing TTC!
                    if(sideD*bSide<-0.8f){
                        const float tCross=fabsf(sideD)/std::max(1.f,fabsf(bSide));
                        if(tCross<1.9f){
                            const float fwdAt=fwdD+(bFwd-c.v)*tCross;
                            if(fwdAt>-halfL-1.5f&&fwdAt<halfL+7.5f){
                                want=0.f; hardBrake=true;
                                if(j==0&&g.hornCd<=0.f) hornPlayer=true;
                            }
                        }
                    }
                }
            }
            if(hornPlayer){ g.hornCd=2.4f; events.push_back({HORN,0,1}); }

            const float maxDecel=hardBrake?-14.5f:-8.8f;
            const bool rwOnEdge=!g.segment&&divided(road)&&roadwork.active&&g.edge==roadwork.edge&&g.dir==roadwork.dir;
            const float rwAhead=rwOnEdge?(g.dir>0?roadwork.pos-g.pos:g.pos-roadwork.pos):1e6f;
            const bool rwZone=rwOnEdge&&rwAhead<125.f&&rwAhead>-(roadwork.len+18.f);
            if(rwZone){
                if(rwAhead<42.f) want=std::min(want,19.f);
                if(g.lane>(laneFor(road,false)+laneFor(road,true))*.5f&&rwAhead>0.f&&rwAhead<32.f){
                    // Yield before cones if still trapped in the closed right lane.
                    const float space=std::max(0.f,rwAhead-halfL-4.f);
                    want=std::min(want,space<=0.f?0.f:sqrtf(8.f*space));
                    travelCap=std::min(travelCap,space);
                    if(space<6.f) hardBrake=true;
                }
            }
            float a=std::clamp((want-c.v)*(hardBrake?3.4f:1.8f),maxDecel,2.4f);
            c.v=std::max(0.f,c.v+a*DT);
            c.brake=mix(c.brake,(a<-.65f||hardBrake||c.stop>0||(want<.5f&&c.v<1.2f))?1.f:0.f,ease(16));

            float latVel=0.f;
            if(!g.segment&&divided(road)){
                const float leftToEnd=(g.dir>0?road.len-g.pos:g.pos);
                const float fromStart=(g.dir>0?g.pos:road.len-g.pos);
                const float rightLane=laneFor(road,false), leftLane=laneFor(road,true);
                const float midLane=(rightLane+leftLane)*.5f;
                auto slotFree=[&](float candLane,float extraAhead){
                    const float latDelta=candLane-g.lane;
                    for(size_t j=0;j<car.size();++j){
                        if(j==ci||car[j].hint<0) continue;
                        const CarSpec& OS=carList()[car[j].model];
                        const float dx=car[j].x-c.x, dz=car[j].z-c.z;
                        const float fwd=dx*cs+dz*cc, side=dx*cc-dz*cs;
                        if(fabsf(side-latDelta)>=halfW+OS.wid*.5f+1.1f) continue;
                        const float align=cs*sinf(car[j].yaw)+cc*cosf(car[j].yaw);
                        if(align<0.f&&fwd>-20.f&&fwd<80.f) return false;
                        if(fwd>-(halfL+OS.len*.5f+18.f)&&fwd<halfL+OS.len*.5f+24.f+extraAhead) return false;
                        const float relBehind=car[j].v*align-c.v;
                        if(fwd<=0.f&&relBehind>2.f&&(-fwd-halfL-OS.len*.5f)/relBehind<2.6f) return false;
                    }
                    for(size_t j=0;j<b.size();++j){
                        const Body& o=b[j]; if(o.state==AWAY) continue;
                        const float dx=o.x-c.x, dz=o.z-c.z;
                        const float fwdD=dx*cs+dz*cc, sideD=dx*cc-dz*cs;
                        if(fabsf(sideD-latDelta)>=halfW+2.0f) continue;
                        const float bFwd=(o.state==RIDING)?(sinf(o.yaw)*cs+cosf(o.yaw)*cc)*o.speed:0.f;
                        if(fwdD>-20.f&&fwdD<26.f) return false;
                        if(fwdD<=-20.f&&fwdD>-110.f&&bFwd>c.v+2.5f&&(-fwdD-halfL)/(bFwd-c.v)<3.0f) return false;
                        if(fwdD>0.f&&fwdD<90.f&&bFwd<-3.f) return false;
                    }
                    return true;
                };
                if(g.signalDir!=0){
                    const float extra=g.signalDir>0?18.f:0.f;
                    if(leftToEnd<35.f||c.stop>0.f||c.v<4.f){
                        if(g.signalT>0.f||fabsf(g.lane-g.targetLane)>1.8f){ g.signalDir=0; g.signalT=0.f; g.targetLane=0.f; }
                    } else if(g.signalT>0.f){
                        if(!slotFree(g.targetLane,extra)){ g.signalDir=0; g.signalT=0.f; g.targetLane=0.f; }
                        else g.signalT=std::max(0.f,g.signalT-DT);
                    } else if(fabsf(g.lane-g.targetLane)>2.0f&&!slotFree(g.targetLane,0.f)){
                        g.signalDir=0; g.signalT=0.f; g.targetLane=0.f;
                    } else {
                        const float stepMax=2.2f*std::min(1.f,c.v/8.f)*DT;
                        const float diff=g.targetLane-g.lane;
                        const float move=std::clamp(diff,-stepMax,stepMax);
                        g.lane+=move; latVel=move/DT;
                        if(fabsf(g.targetLane-g.lane)<.05f){ g.lane=g.targetLane; g.signalDir=0; g.targetLane=0.f; }
                    }
                } else {
                    const float home=(g.lane>midLane)?rightLane:leftLane;
                    if(fabsf(g.lane-home)>.06f&&c.v>4.f){
                        const float stepMax=2.2f*std::min(1.f,c.v/8.f)*DT;
                        const float move=std::clamp(home-g.lane,-stepMax,stepMax);
                        g.lane+=move; latVel=move/DT;
                    } else if(leftToEnd>60.f&&fromStart>25.f&&c.v>=8.f){
                        if(g.lane>midLane&&(slowAhead||rwZone)&&slotFree(leftLane,0.f)){
                            g.signalDir=-1; g.targetLane=leftLane; g.signalT=rwZone?.45f:.85f;
                        } else if(g.lane<midLane&&!slowAhead&&!rwZone&&slotFree(rightLane,28.f)){
                            g.signalDir=1; g.targetLane=rightLane; g.signalT=.85f;
                        }
                    }
                }
            }
            if(!g.segment){
                const float maxRight=std::max(0.f,road.halfW-halfW-.55f-g.lane);
                const float shifted=std::clamp(wantShift,-1.20f,std::min(1.20f,maxRight));
                g.laneShift=mix(g.laneShift,c.v>.4f?shifted:0.f,ease(fabsf(wantShift)>.05f?5.5f:2.f));
            }
            if(c.v*DT>travelCap){ c.v=travelCap/DT; c.brake=1.f; }
            if(c.v<.8f&&!redLightHold&&c.stop<=0.f) g.stuckT=std::min(60.f,g.stuckT+DT);
            else g.stuckT=0.f;
            driveCar(G,g,c,c.v*DT,latVel);
            float hl=S.len*.30f, fx=sinf(c.yaw)*hl, fz=cosf(c.yaw)*hl;
            float yf=G.elevation(c.x+fx,c.z+fz)+.046f, yr=G.elevation(c.x-fx,c.z-fz)+.046f;
            c.y=(yf+yr)*.5f; c.grade=atan2f(yf-yr,2.f*hl); c.roll=0.f;
            c.wheel=fmodf(c.wheel+c.v*DT/.33f,6.2831853f);
        }
        return;
    }

    // Circuit / Sprint / Drift / Canyon / Touge Traffic AI
    if(car.size()&&b.size()){ bool any=false; for(auto&c:car){ const float g=gap(c.s,b[0].s); any|=g>-BEHIND-60&&g<AHEAD+150; } if(!any){ for(auto&c:car) c.s=-1; for(auto&c:car){ const bool back=rnd()<.22f; enter(c,back?-BEHIND:70,back?-70:AHEAD); } }
        else for(auto&c:car) if(c.stop<1e5f){ const float g=gap(c.s,b[0].s); if(g<-BEHIND||(T.turnBack>0&&c.s>T.lastCar(b[0].s)&&fabsf(g)>90.f)) enter(c,AHEAD-260,AHEAD); else if(g>AHEAD+120){ if(c.way>0&&b[0].speed<14) enter(c,-BEHIND+20,-BEHIND+130); else enter(c,AHEAD-120,AHEAD+40); } } }
    for(auto&c:car){ const CarSpec&S=carList()[c.model]; c.stop=std::max(0.f,c.stop-DT);
        // a car in a lane too narrow to be passed would hold the whole race up: none goes in unless we are close enough to see it, and then it hurries through
        const bool tight=c.stop<1e5f&&!b.empty()&&T.inNarrow(c.s,45,20);
        if(tight&&T.inNarrow(c.s)){ const float g=gap(c.s,b[0].s); if((g>150||g<-60)&&enter(c,AHEAD-260,AHEAD)) continue; }
        float want=c.stop>0?0:tight?std::max(c.want,15.f):c.want, room=9+c.v*c.v/11; int i0=T.wrap(int(c.s/T.ds)); want=std::min(want,1.02f*sqrtf(3.6f/std::max(fabsf(T.curv[i0]),1e-4f)));
        bool hardBrake=false;
        for(auto&o:car) if(&o!=&c&&o.way==c.way){ float g=gap(o.s,c.s)*c.way; if(g>0&&g<room+S.len) want=std::min(want,g<S.len+3.5f?0:o.v); }
        const bool town=!T.lane.empty(); const float lane=town?T.val(T.lane,c.s+4+c.v*.3f):c.way*T.def.half*LANE, edge=std::max(T.def.half*LANE,T.def.half-S.wid/2+.30f); float side=lane, rush=.8f;
        const float inner=town?lane-.4f:std::min(c.way*1.5f,c.way*edge), outer=town?std::max(lane,T.val(T.kerbR,c.s)+.45f-S.wid/2):std::max(c.way*1.5f,c.way*edge);
        for(size_t j=0;j<b.size();j++){ const Body&o=b[j]; if(o.state!=RIDING) continue; const float g=gap(o.s,c.s), rel=o.speed-c.way*c.v; if(g*rel>=0||fabsf(rel)<4||fabsf(g)>S.len/2+6+fabsf(rel)*2.4f||fabsf(g)<S.len*.3f||fabsf(o.d-c.d)>S.wid/2+1.5f) continue; const float away=c.d>=o.d?1:-1; side=std::clamp(o.d+away*(S.wid/2+1.55f),inner,outer); rush=2.8f; if(j==0&&c.way<0){ want=std::min(want,c.want*.35f); hardBrake=true; } }
        for(size_t j=0;j<b.size();j++){ const Body&o=b[j]; if(o.state==AWAY) continue; float g=gap(o.s,c.s)*c.way; const float band=S.wid*.5f+1.15f;
            if(o.state==RIDING&&g<S.len*.5f&&fabsf(o.d-c.d)>S.wid*.5f) continue;          // beside us, not before us: waiting for it would pin it to the wall for good
            if(g>0&&g<room+8&&fabsf(o.d-c.d)<band&&(o.state!=RIDING||o.speed*c.way<c.v-1.2f)){
                const float clear=std::max(0.f,g-(S.len*.5f+4.5f));
                const float capV=(clear<=0.f)?0.f:sqrtf(2.f*8.0f*clear);
                if(capV<want){ want=capV; hardBrake=true; }
            }
            if(o.state!=RIDING&&!doll.empty()){ auto q=T.project(doll[j].p[0].x,doll[j].p[0].z,o.hint); float g2=gap(q.s,c.s)*c.way; if(g2>0&&g2<room+8&&fabsf(q.d-c.d)<band){ const float clear2=std::max(0.f,g2-(S.len*.5f+4.5f)); want=std::min(want,clear2<=0.f?0.f:sqrtf(2.f*8.0f*clear2)); hardBrake=true; } }
        }
        float a=std::clamp((want-c.v)*(hardBrake?3.2f:1.6f),hardBrake?-14.f:-8.5f,2.2f); c.v=std::max(0.f,c.v+a*DT); c.brake=mix(c.brake,(a<-.65f||hardBrake||c.stop>0||(want<.5f&&c.v<1.2f))?1.f:0.f,ease(15)); c.s=T.wrapS(c.s+c.way*c.v*DT); if(c.s>T.carsTo) c.s=fmodf(c.s,T.carsTo); const float d0=c.d; if(c.v>.5f) c.d+=std::clamp(side-c.d,-2.0f*DT,2.0f*DT)*std::min(1.f,fabsf(side-c.d)*rush); c.hurt=std::max(0.f,c.hurt-DT);
        int i=T.wrap(int(c.s/T.ds)); c.hint=i; float3 p=T.at(c.s,c.d); c.x=p.x; c.y=p.y; c.z=p.z; { const float to=T.dir(i)+(c.way<0?float(M_PI):0)+atanf((c.d-d0)/DT*c.way/std::max(c.v,4.f)); c.yaw=c.yaw==0?remainderf(to,6.2831853f):remainderf(c.yaw+remainderf(to-c.yaw,6.2831853f)*ease(9),6.2831853f); } float hl=S.len*.30f, yf=T.at(c.s+hl*c.way,c.d).y, yr=T.at(c.s-hl*c.way,c.d).y; c.y=(yf+yr)/2; c.grade=atan2f(yf-yr,2*hl); c.roll=atan2f(T.at(c.s,c.d+.8f*c.way).y-T.at(c.s,c.d-.8f*c.way).y,1.6f); c.wheel=fmodf(c.wheel+c.v*DT/.33f,6.2831853f); }
}

// Unified solid 2D OBB bike-vs-car collision & Near-Miss resolver (runs AFTER both traffic & bikes move -> zero tunneling!)
void Race::resolveCarCollisions(){
    const Track& T=*trk;
    const bool open=openCity()||openDrag();
    const bool isCity=(T.def.biome==CITY);
    if(b.empty()||car.empty()) return;

    carNav.resize(car.size());
    if(!open){
        for(auto& nav:carNav) nav.hornCd=std::max(0.f,nav.hornCd-DT);
    }
    for(int i=0;i<int(b.size());i++){
        Body& k=b[i]; if(k.state!=RIDING||k.done||isBlocker(i)) continue;
        const float kfx=sinf(k.yaw), kfz=cosf(k.yaw);
        const float kvx=kfx*k.speed, kvz=kfz*k.speed;

        for(auto& c:car){
            if(c.hint<0&&fabsf(c.x)>1e5f) continue;
            const CarSpec& S=carList()[c.model];
            const float reach=S.len*.5f+10.f;
            float dx=k.x-c.x, dz=k.z-c.z;
            if(fabsf(dx)>reach||fabsf(dz)>reach){
                // Oncoming horn cue on non-open tracks
                if(!open&&i==0&&clock>0&&c.way<0&&carNav[&c-car.data()].hornCd<=0){
                    const float far=-gap(k.s,c.s);
                    if(far>7.f&&far<34.f+k.speed*.5f&&fabsf(k.d-c.d)<S.wid*.5f+1.1f){ carNav[&c-car.data()].hornCd=3.f; events.push_back({HORN,0,1}); }
                }
                continue;
            }
            const float cs=sinf(c.yaw), cc=cosf(c.yaw);
            const float hl=S.len*.5f+.92f, hw=S.wid*.5f+(i?.38f:.34f);
            const float rvx=kvx-cs*c.v, rvz=kvz-cc*c.v;
            const float relSp=hypotf(rvx,rvz);

            float al=dx*cs+dz*cc;            // along car forward (+front, -rear)
            float ac=dx*cc-dz*cs;            // right of car

            // Anti-tunneling midpoint check when relative displacement in one tick exceeds 0.30 m
            bool hit=(fabsf(al)<hl&&fabsf(ac)<hw);
            if(!hit&&relSp*DT>0.30f){
                const float mdx=dx-rvx*DT*.5f, mdz=dz-rvz*DT*.5f;
                const float mal=mdx*cs+mdz*cc, mac=mdx*cc-mdz*cs;
                if(fabsf(mal)<hl&&fabsf(mac)<hw){ hit=true; al=mal; ac=mac; }
            }
            if(i==0&&hit){
                // Even a gentle scrape disqualifies this car and ends the run.
                c.hurt=2.8f;
                breakPassChain();
            }
            if(!hit&&i==0&&clock>0&&!busted&&c.hurt<=0&&relSp>18.f&&k.speed>22.f){
                // Award on clearing the far bumper, never on approach. Require
                // actual overlap along the car in the previous physics step.
                auto& nav=carNav[&c-car.data()];
                const float alongSpeed=rvx*cs+rvz*cc;
                const bool close=fabsf(ac)>=hw&&fabsf(ac)<hw+1.65f;
                if(close&&fabsf(al)<hl) nav.alongsideTick=tick;
                else if(close&&nav.alongsideTick&&tick-nav.alongsideTick==1&&al*alongSpeed>0){
                    c.hurt=2.8f;
                    ++nearMisses;
                    ++passChain;
                    passTime=passWindow;
                    const bool oncoming=(kfx*cs+kfz*cc)<0.f;
                    const float bonus=(oncoming?34.f:24.f)*(playerCrew==CREW_APEX?1.15f:1.f)*(1.f+playerTune.level[UP_NOS]*.10f);
                    nosCharge+=bonus*nosMultiplier();
                    styleScore+=oncoming?250.f:150.f;
                    events.push_back({NEAR_MISS,0,relSp});
                    if(nosCharge>=100.f){
                        if(k.tanks<playerTune.maxTanks()){
                            nosCharge=std::min(100.f,nosCharge-100.f);
                            ++k.tanks;
                            events.push_back({NOS_REFILL,0,float(k.tanks)});
                        } else nosCharge=100.f;
                    }
                }
            }
            if(!hit) continue;

            // Exact minimum-penetration 2D OBB push-out (never teleports through the car!)
            const float pa=hl-fabsf(al), pc=hw-fabsf(ac);
            float nx=0.f, nz=0.f, pen=0.f;
            bool sideHit=(pc<pa);
            if(sideHit){
                const float sg=(ac>=0.f)?1.f:-1.f;
                nx=cc*sg; nz=-cs*sg; pen=pc+0.04f;
            } else {
                const float sg=(al>=0.f)?1.f:-1.f;
                nx=cs*sg; nz=cc*sg; pen=pa+0.04f;
            }
            k.x+=nx*pen; k.z+=nz*pen;

            // Relative impact speed INTO the car surface (positive = closing into car)
            const float impactIn=std::max(0.f,-(rvx*nx+rvz*nz));

            // Stop or slow the car immediately on collision so it NEVER drives through the motorcycle!
            if(!sideHit&&al<0.f&&impactIn<5.f){}                      // nudged from behind in a queue: it drives on
            else if((!sideHit||impactIn>4.f)&&!(!openCity()&&trk->inNarrow(c.s,0,20))){ c.stop=std::max(c.stop,3.5f); c.v*=.20f; c.brake=1.f; }
            else if(impactIn>1.f){ c.v*=.72f; c.brake=1.f; }          // a bike that only rubs along its side does not hold it

            // Hard impact -> realistic crash (unless invulnerable safe window or race already finished)
            const float crashThresh=sideHit?(i?9.5f:10.5f):(i?9.0f:12.0f);
            if(clock>0&&impactIn>crashThresh&&k.safe<=0&&!k.done){
                events.push_back({HIT_CAR,i,std::min(1.f,impactIn/28.f)});
                c.stop=!openCity()&&trk->inNarrow(c.s,0,20)?.6f:5.f;
                fall(i,-1,v3(nx*3.2f,2.8f+std::min(4.f,impactIn*.075f),nz*3.2f),.18f,.36f);
                break;
            }

            // Solid velocity deflection: remove inward normal velocity component so the bike slides cleanly outside the bodywork!
            const float nvx=kvx+nx*(impactIn*1.12f+0.6f), nvz=kvz+nz*(impactIn*1.12f+0.6f);
            const float newSpd=hypotf(nvx,nvz);
            if(sideHit){
                if(newSpd>0.8f) k.yaw=remainderf(atan2f(nvx,nvz),6.2831853f);
                k.speed=std::min(k.speed*.90f,newSpd);
                k.wob=std::min(.95f,k.wob+.22f+impactIn*.04f);
                if(clock>0&&(impactIn>1.8f||tick%20==0)) events.push_back({CLIP,i,std::min(1.f,.35f+impactIn/8.f)});
            } else {
                // Front/rear bumper hit below crash threshold: stop forward penetration cleanly
                const float carFwdProj=cs*c.v*kfx+cc*c.v*kfz;
                k.speed=std::max(0.f,std::min(k.speed*.30f,std::max(0.f,carFwdProj)));
                k.wob=std::min(.90f,k.wob+.28f);
                if(clock>0&&tick%16==0) events.push_back({BUMP,i,std::min(1.f,.4f+impactIn/10.f)});
            }

            // Keep bike synchronized with street/building boundaries & track projection after car push-out!
            if(isCity){ float2 bn; float bpen; cityGrid().collide(k.x,k.z,k.y,.65f,bn,bpen); }
            auto np=T.project(k.x,k.z,k.hint);
            k.d=np.d; k.hint=np.i;
            if(!open) k.s=np.s;
        }
    }
}

// ================================================================ police patrols (pursuit without combat weapons)
int Race::closestPatrol() const {
    int nearest=-1;
    float best=1e20f;
    const float3 p=focus(0);
    for(int i=COP();i<int(b.size())&&!isBlocker(i);++i){
        if(b[i].state!=RIDING) continue;
        const float dx=b[i].x-p.x, dz=b[i].z-p.z;
        const float d=dx*dx+dz*dz;
        if(d<best){ best=d; nearest=i; }
    }
    return nearest;
}

bool Race::patrolSeesPlayer(int i) const {
    if(i<COP()||i>=int(b.size())||isBlocker(i)||b[i].state!=RIDING) return false;
    const float3 p=focus(0);
    const Body& c=b[i];
    const float d=hypotf(p.x-c.x,p.z-c.z);
    if(d>120.f+15.f*pursuit.heat) return false;
    if(!openCity()||d<12.f) return true;
    // Different tunnel shelter status breaks visual contact beyond portal range.
    if(cityGrid().inTunnel(p.x,p.z)!=cityGrid().inTunnel(c.x,c.z)&&d>28.f) return false;
    const CityGrid& G=cityGrid();
    const int samples=std::clamp(int(d/10.f),2,14);
    for(int s=1;s<samples;++s){
        const float u=float(s)/float(samples);
        float sx=c.x+(p.x-c.x)*u, sz=c.z+(p.z-c.z)*u, pen=0.f;
        float2 bn;
        if(G.collide(sx,sz,.2f,bn,pen)) return false;
    }
    return true;
}

Input Race::pursueCity(int i){
    const Body& c=b[i];
    const Body& me=b[0];
    const float3 p=focus(0);
    const int slot=i-COP();
    float tx=p.x,tz=p.z;
    int& cursor=pursuit.cursor[slot];
    if(pursuit.written>0&&me.state==RIDING){
        const int end=pursuit.written-1;
        cursor=std::clamp(cursor,std::max(0,pursuit.written-Pursuit::capacity),end);
        auto dist=[&](int n){
            const auto& q=pursuit.at(n);
            return hypotf(q.x-c.x,q.z-c.z);
        };
        // A short forward window keeps parallel streets and hairpins separate.
        while(cursor<end && (dist(cursor)<5.f||dist(cursor+1)<dist(cursor))) ++cursor;
        const int look=std::clamp(int(c.speed*.11f),1,6);
        if(cursor+look<end){
            const auto& aim=pursuit.at(cursor+look);
            tx=aim.x; tz=aim.z;
        }
    }
    const float d=hypotf(p.x-c.x,p.z-c.z);
    const bool inter=isInterceptor(i);
    // High-speed Interceptor flanks to the player's right on wide streets, keeping the left escape lane open.
    if(inter&&me.state==RIDING&&d<36.f&&d>6.f){
        const float rx=cosf(me.yaw), rz=-sinf(me.yaw);
        float fx=tx+rx*2.2f, fz=tz+rz*2.2f;
        if(cityGrid().distFromAsphalt(fx,fz)<=.4f){ tx=fx; tz=fz; }
    }
    const float err=remainderf(atan2f(tx-c.x,tz-c.z)-c.yaw,6.2831853f);
    Input in{};
    in.steer=std::clamp(err*(inter?2.55f:2.35f),-1.f,1.f);
    const float maxCap=inter?(54.f+4.f*pursuit.heat):(43.f+5.f*pursuit.heat);
    const float closing=inter?std::clamp((d-4.f)*.72f,-4.f,18.f):std::clamp((d-4.f)*.55f,-5.f,14.f);
    float cap=std::min(maxCap,me.speed+closing);
    if(fabsf(err)>.22f) cap=std::min(cap,(inter?7.5f:6.f)+(inter?4.1f:3.4f)/fabsf(err));
    if(d>10) cap=std::max(cap,inter?8.f:6.f);
    // Brake for civilian traffic and stagger the units. Let the player
    // change direction rather than ramming a slow or fallen motorcycle.
    const float sn=sinf(c.yaw),cs=cosf(c.yaw);
    auto avoid=[&](const auto& other,float radius,float speed){
        const float dx=other.x-c.x,dz=other.z-c.z;
        const float ahead=dx*sn+dz*cs,side=dx*cs-dz*sn;
        if(ahead<0||ahead>35||fabsf(side)>radius) return;
        in.steer=std::clamp(in.steer+(side>0?-.44f:.44f),-1.f,1.f);
        // Only motion away from the patrol gives it room to accelerate.
        const float forward=std::max(0.f,speed*cosf(other.yaw-c.yaw));
        cap=std::min(cap,forward+std::max(0.f,(ahead-5.f)*.8f));
    };
    for(const Car& a:car) avoid(a,2.1f,a.v);
    for(int j=1;j<int(b.size());j++) if(j!=i&&b[j].state==RIDING) avoid(b[j],1.3f,b[j].speed);
    in.throttle=std::clamp((cap-c.speed)*.26f,0.f,1.f);
    in.brake=std::clamp((c.speed-cap)*.16f,0.f,1.f);
    return in;
}

bool Race::sendPatrol(int slot){
    const int i=COP()+slot;
    const Body& me=b[0];
    if(i>=int(b.size())||me.state!=RIDING) return false;
    for(int attempt=0;attempt<5;++attempt){
        Body unit{};
        unit.who=COP(); unit.bike=(slot==2)?1:riderList()[COP()].bike; // slot 2 = Heat-3 fast Interceptor on sportbike chassis
        unit.gear=3;
        const float speed=std::clamp(me.speed+(slot==2?9.f:5.f),18.f,slot==2?58.f:48.f);
        if(openCity()){
            const int id=pursuit.written-1-(18+slot*3+attempt*3);
            if(id<0) break;
            const auto& point=pursuit.at(id);
            if(hypotf(point.x-me.x,point.z-me.z)<54.f ||
               cityGrid().distFromAsphalt(point.x,point.z)>1.f) continue;
            placeAt(unit,point.x,point.z,point.yaw,speed);
            pursuit.cursor[slot]=id;
        } else {
            const float distance=95.f+slot*14.f+attempt*10.f;
            place(unit,me.s-distance,slot%2?1.8f:-1.8f,speed);
            unit.prog=me.prog-distance;
        }
        bool clear=true;
        for(const Body& other:b) if(other.state!=AWAY&&hypotf(other.x-unit.x,other.z-unit.z)<9.f) clear=false;
        for(const Car& a:car) if(hypotf(a.x-unit.x,a.z-unit.z)<13.f) clear=false;
        if(!clear) continue;
        b[i]=unit; mind[i]={};
        events.push_back({SIREN,i,float(slot+1)});
        return true;
    }
    return false;
}

// A police car is a long, wide box: a bike that reaches it is put back outside and loses what it drove into it with.
bool Race::carBump(int car,int other){
    Body &c=b[car], &k=b[other];
    const CarSpec* S=nullptr; for(const auto& x:carList()) if(x.id=="police") S=&x;
    const float sn=sinf(c.yaw), cs=cosf(c.yaw), dx=k.x-c.x, dz=k.z-c.z, along=dx*sn+dz*cs, across=dx*cs-dz*sn;
    const float L=S->len*.5f+.55f, W=S->wid*.5f+.40f;
    if(fabsf(along)>=L||fabsf(across)>=W||fabsf(k.y-c.y)>2.f) return false;
    const bool end=L-fabsf(along)<W-fabsf(across);                  // out through the nearer face
    const float nx=end?(along<0?-sn:sn):(across<0?-cs:cs), nz=end?(along<0?-cs:cs):(across<0?sn:-sn), depth=end?L-fabsf(along):W-fabsf(across);
    const float into=-(sinf(k.yaw)*nx+cosf(k.yaw)*nz);              // how squarely the bike heads into that face
    k.x+=nx*depth; k.z+=nz*depth;
    if(!openCity()){ const Track&T=*trk; const float side=nx*T.t[k.hint].y-nz*T.t[k.hint].x; k.d+=side*depth; }
    if(into>0&&k.speed>4.f){
        const float was=k.speed; k.speed=std::max(4.f,k.speed*(1.f-.55f*into)); k.wob=std::min(.8f,k.wob+.04f*(was-k.speed)+.05f);
        if(was-k.speed>1.5f) events.push_back({BUMP,other,std::min(1.f,(was-k.speed)/10)});
    }
    return true;
}

// Do not count stationary units for pursuit proximity or arrest. The
// passing lane stays available and the three pursuing riders keep moving.
void Race::roadblock(bool contact){
    auto& p=pursuit;
    const auto& me=b[0];
    const int first=COP()+Pursuit::units;
    if(!openCity()||first+Pursuit::blockers>int(b.size())) return;
    if(p.blockUntil>0){
        const float dx=p.blockX-me.x,dz=p.blockZ-me.z;
        const float along=dx*sinf(p.blockYaw)+dz*cosf(p.blockYaw);
        p.blockGap=std::max(0.f,along);
        if(along< -45.f||hypotf(dx,dz)>390.f||clock>=p.blockUntil){
            for(int j=0;j<Pursuit::blockers;++j) b[first+j].state=AWAY;
            p.blockGap=p.blockUntil=0;
            p.nextBlock=clock+24.f;
        }
        return;
    }
    if(!contact||p.heat<3||copT<33.f||me.state!=RIDING||me.speed<30.f||
       clock<p.nextBlock||outrunRival>=0) return;
    p.nextBlock=clock+1.f;
    const auto& grid=cityGrid();
    int edge=-1;
    const float offset=grid.distToStreet(me.x,me.z,nullptr,&edge);
    if(edge<0) return;
    const auto& road=grid.edges[edge];
    if(!divided(road)||offset>road.halfW||cityGrid().inTunnel(me.x,me.z)) return;
    const float here=alongRoad(road,simd_make_float2(me.x,me.z));
    float x,z,yaw;
    grid.edgePose(edge,here,1,0,x,z,yaw);
    const float facing=cosf(me.yaw-yaw);
    if(fabsf(facing)<.97f) return;
    const int dir=facing>0?1:-1;
    const float lead=std::max(155.f,me.speed*3.6f);
    const float at=here+lead*dir;
    if(at<55.f||at>road.len-55.f) return;
    // No tunnel, junction or blind curve on approach.
    for(int k=1;k<=8;++k){
        grid.edgePose(edge,here+lead*dir*(k/8.f),dir,0,x,z,yaw);
        if(cityGrid().inTunnel(x,z)||cosf(me.yaw-yaw)<.96f) return;
    }
    grid.edgePose(edge,at,dir,laneFor(road,false),x,z,yaw);
    for(const Car& a:car) if(hypotf(a.x-x,a.z-z)<55.f) return;
    for(const Body& a:b) if(a.state!=AWAY&&hypotf(a.x-x,a.z-z)<40.f) return;
    p.blockX=x; p.blockZ=z; p.blockYaw=yaw;
    p.blockUntil=clock+12.f; p.blockGap=lead; p.struck=false;
    for(int j=0;j<Pursuit::blockers;++j){
        Body& bike=b[first+j];
        float side=j?1.12f:-1.12f, past=0;
        if(trk->nice()){ side=j?.7f:0.f; past=j?3.f:0.f; }          // the car alone fills the lane, the bike stands behind it
        placeAt(bike,x+side*cosf(yaw)+past*sinf(yaw),z-side*sinf(yaw)+past*cosf(yaw),yaw+1.5707963f,0);
        bike.brake=1;
    }
    events.push_back({SIREN,first,3.f});
}

void Race::police(){
    Body& me=b[0];
    if(busted||clock<0) return;
    auto clear=[&]{
        for(int i=COP();i<int(b.size());++i) b[i].state=AWAY;
        pursuit={}; copT=caught=0;
        copAt=clock+(openCity()?24.f:PACK.every);
    };
    if(me.done){ if(pursuit.heat) clear(); return; }
    if(openCity()&&me.state==RIDING) pursuit.trace(me);
    if(!pursuit.heat){
        if(clock<copAt||me.state!=RIDING) return;
        if(openCity()){
            const float speedLimit=cityGrid().onHighway(me.x,me.z)?47.f:32.f;
            pursuit.offence=std::clamp(pursuit.offence+DT*(me.speed>speedLimit?1.f:-2.f),0.f,3.f);
            if(pursuit.offence<3.f) return;
        } else if(me.speed<18.f) return;
        if(!sendPatrol(0)){ copAt=clock+.5f; return; }
        pursuit.heat=1; copT=caught=0;
        return;
    }
    copT+=DT;
    for(int i=COP();i<int(b.size());++i){
        Body& c=b[i];
        if(c.state!=RIDING&&c.state!=AWAY&&c.stateT>2.5f) c.state=AWAY;
    }
    const int nearest=closestPatrol();
    const float3 p=focus(0);
    const float d=nearest<0?1e6f:hypotf(p.x-b[nearest].x,p.z-b[nearest].z);
    const bool far=d>120.f+15.f*pursuit.heat;
    bool inSight=false;
    for(int i=COP();i<int(b.size())&&!isBlocker(i);++i)
        if(patrolSeesPlayer(i)){ inSight=true; break; }
    pursuit.sightLost=!inSight;
    const bool lost=far||!inSight;
    const float escRate=far?.2f:(!inSight?.15f:-.55f);
    pursuit.escape=std::clamp(pursuit.escape+DT*escRate,0.f,1.f);
    if(pursuit.escape>=1){
        events.push_back({ESCAPED,0,float(pursuit.heat)});
        clear();
        return;
    }
    if(!lost&&pursuit.escape<=0&&clock>=pursuit.nextUnit&&me.speed>16.f){
        const int target=std::min(Pursuit::units,1+int(copT/14.f));
        for(int slot=0;slot<target&&COP()+slot<int(b.size());++slot){
            if(b[COP()+slot].state!=AWAY) continue;
            const bool sent=sendPatrol(slot);
            if(sent) pursuit.heat=std::max(pursuit.heat,slot+1);
            pursuit.nextUnit=clock+(sent?5.f:1.f);
            break;
        }
    }
    roadblock(!lost&&pursuit.escape<=0);
    const bool down=me.state!=RIDING&&me.state!=AWAY;
    const bool stopped=me.state==RIDING&&fabsf(me.speed)<3.f&&me.safe<=0;
    const bool held=nearest>=0&&b[nearest].speed<9.f&&((down&&d<13.f)||(stopped&&d<8.f));
    caught=held?caught+DT:std::max(0.f,caught-2.f*DT);
    if(held&&arrestProgress()>=1.f){
        events.push_back({BUSTED,0,float(pursuit.heat)});
        if(openCity()){
            outrunRival=-1; nearRival=-1; outrunGap=0;
            clear();
        } else busted=true;
    }
}
