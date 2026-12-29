// Street racing rivals (no Road Rash combat), Free Roam crew cruisers, traffic with Near-Miss detection, and police patrols.
#include "race.h"
#include "citygrid.h"
static float mix(float a,float b,float k){ return a+(b-a)*k; }
static float ease(float rate){ return 1-expf(-DT*rate); }

static void gridPose(const GridNav& g, float& x, float& z, float& yaw) {
    const CityGrid& G = cityGrid();
    if (g.zone == 1) {
        // Route 99 Coastal Highway (East-West along HWY_Z)
        x = std::clamp(g.pos, CityGrid::HWY_X0, CityGrid::HWY_X1);
        z = CityGrid::HWY_Z + (g.dir > 0 ? -g.lane : g.lane);
        yaw = g.dir > 0 ? 1.5707963f : -1.5707963f;
    } else if (g.zone == 2) {
        // Bayview Village (3x3 American village grid)
        if (g.axis == 0) {
            x = g.pos;
            z = G.vzAt[std::clamp(g.line, 0, CityGrid::VZ - 1)] + (g.dir > 0 ? -g.lane : g.lane);
            yaw = g.dir > 0 ? 1.5707963f : -1.5707963f;
        } else {
            x = G.vxAt[std::clamp(g.line, 0, CityGrid::VX - 1)] + (g.dir > 0 ? g.lane : -g.lane);
            z = g.pos;
            yaw = g.dir > 0 ? 0.f : 3.1415926f;
        }
    } else {
        if (g.axis == 0) {
            x = g.pos;
            z = G.zAt[std::clamp(g.line, 0, CityGrid::NZ - 1)] + (g.dir > 0 ? -g.lane : g.lane);
            yaw = g.dir > 0 ? 1.5707963f : -1.5707963f;
        } else {
            x = G.xAt[std::clamp(g.line, 0, CityGrid::NX - 1)] + (g.dir > 0 ? g.lane : -g.lane);
            z = g.pos;
            yaw = g.dir > 0 ? 0.f : 3.1415926f;
        }
    }
}

void Race::spawnGridCar(size_t idx, float minDist, float maxDist) {
    if (idx >= car.size()) return;
    if (carNav.size() != car.size()) carNav.resize(car.size());
    const CityGrid& G = cityGrid();
    Car& c = car[idx];
    GridNav& g = carNav[idx];
    const float px = b.empty() ? -140.f : b[0].x;
    const float pz = b.empty() ? -480.f : b[0].z;
    const int pZone = G.inVillage(px, pz) ? 2 : (G.onHighway(px, pz) ? 1 : 0);

    for (int tries = 0; tries < 28; tries++) {
        // Spawn in player's zone (plus Route 99 Highway nearby when on East Harbour or Village)
        if (pZone == 1) g.zone = (rnd() < .72f) ? 1 : ((px < 1560.f) ? 0 : 2);
        else if (pZone == 2) g.zone = (rnd() < .74f) ? 2 : 1;
        else g.zone = (px > 600.f && pz < -220.f && rnd() < .25f) ? 1 : 0;

        g.dir  = (rnd() < .5f) ? 1 : -1;
        g.lane = 3.1f;
        if (g.zone == 1) {
            g.axis = 0; g.line = 0;
            g.pos  = CityGrid::HWY_X0 + 30.f + rnd() * (CityGrid::HWY_X1 - CityGrid::HWY_X0 - 60.f);
        } else if (g.zone == 2) {
            g.axis = (rnd() < .55f) ? 0 : 1;
            if (g.axis == 0) {
                g.line = std::clamp(int(rnd() * CityGrid::VZ), 0, CityGrid::VZ - 1);
                g.pos  = G.vxAt[0] + 22.f + rnd() * (G.vxAt[CityGrid::VX - 1] - G.vxAt[0] - 44.f);
            } else {
                g.line = std::clamp(int(rnd() * CityGrid::VX), 0, CityGrid::VX - 1);
                g.pos  = G.vzAt[0] + 22.f + rnd() * (G.vzAt[CityGrid::VZ - 1] - G.vzAt[0] - 44.f);
            }
        } else {
            g.axis = (rnd() < .52f) ? 0 : 1;
            if (g.axis == 0) {
                g.line = std::clamp(int(rnd() * CityGrid::NZ), 0, CityGrid::NZ - 1);
                g.pos  = G.xAt[0] + 24.f + rnd() * (G.xAt[CityGrid::NX - 1] - G.xAt[0] - 48.f);
            } else {
                g.line = std::clamp(int(rnd() * CityGrid::NX), 0, CityGrid::NX - 1);
                g.pos  = G.zAt[0] + 24.f + rnd() * (G.zAt[CityGrid::NZ - 1] - G.zAt[0] - 48.f);
            }
        }
        float x, z, yaw;
        gridPose(g, x, z, yaw);
        float d = hypotf(x - px, z - pz);
        if ((d < minDist || d > maxDist) && tries < 22) continue;
        bool overlap = false;
        for (size_t j = 0; j < car.size(); j++) {
            if (j == idx) continue;
            if (hypotf(car[j].x - x, car[j].z - z) < 16.f) { overlap = true; break; }
        }
        if (overlap && tries < 25) continue;
        c.x = x; c.z = z; c.yaw = yaw;
        c.y = G.elevation(x, z) + 0.036f;
        c.v = c.want = (g.zone == 1 ? 18.f : 11.f) + 6.5f * rnd();
        c.brake = c.stop = c.hurt = c.grade = c.roll = 0.f;
        c.way = g.dir;
        c.s = 0.f; c.d = 0.f; c.hint = 0;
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
    for (int tries = 0; tries < 24; tries++) {
        g.zone = (pZone == 1) ? 1 : (pZone == 2 ? ((rnd() < .75f) ? 2 : 1) : 0);
        g.axis = (g.zone == 1) ? 0 : ((idx + tries) & 1);
        g.dir  = (rnd() < .5f) ? 1 : -1;
        g.lane = 2.6f;
        if (g.zone == 1) {
            g.line = 0;
            g.pos  = CityGrid::HWY_X0 + 60.f + rnd() * (CityGrid::HWY_X1 - CityGrid::HWY_X0 - 120.f);
        } else if (g.zone == 2) {
            if (g.axis == 0) {
                g.line = std::clamp(int(rnd() * CityGrid::VZ), 0, CityGrid::VZ - 1);
                g.pos  = G.vxAt[0] + 40.f + rnd() * (G.vxAt[CityGrid::VX - 1] - G.vxAt[0] - 80.f);
            } else {
                g.line = std::clamp(int(rnd() * CityGrid::VX), 0, CityGrid::VX - 1);
                g.pos  = G.vzAt[0] + 40.f + rnd() * (G.vzAt[CityGrid::VZ - 1] - G.vzAt[0] - 80.f);
            }
        } else {
            if (g.axis == 0) {
                g.line = std::clamp(int(rnd() * CityGrid::NZ), 0, CityGrid::NZ - 1);
                g.pos  = G.xAt[0] + 50.f + rnd() * (G.xAt[CityGrid::NX - 1] - G.xAt[0] - 100.f);
            } else {
                g.line = std::clamp(int(rnd() * CityGrid::NX), 0, CityGrid::NX - 1);
                g.pos  = G.zAt[0] + 50.f + rnd() * (G.zAt[CityGrid::NZ - 1] - G.zAt[0] - 100.f);
            }
        }
        float x, z, yaw;
        gridPose(g, x, z, yaw);
        float d = hypotf(x - px, z - pz);
        if ((d < 100.f || d > 540.f) && tries < 20) continue;
        placeAt(b[idx], x, z, yaw, 22.f);
        b[idx].gear = 3;
        return;
    }
}

Input Race::rival(int i){
    Body&k=b[i]; Mind&m=mind[i]; const Who&w=riderList()[k.who]; const Track&T=*trk; const float H=T.def.half, v=k.speed; const bool cop=i==COP();
    if(clock<m.late&&!cop) return {};

    // Open-world roaming crew bikers: cruise Neon Bay City, Route 99 Coastal Highway & Bayview Village!
    if(openCity()&&!cop){
        if(rivalNav.size()!=b.size()) rivalNav.resize(b.size());
        GridNav& g=rivalNav[i];
        const CityGrid& G=cityGrid();
        if(i!=outrunRival && hypotf(k.x-b[0].x,k.z-b[0].z)>740.f){ spawnGridRival(i); return {}; }

        float distToInt=999.f;
        if(g.zone==1){
            // Route 99 Highway: smoothly enter Bayview Village at x=2160 or Neon Bay City at x=960
            distToInt=(g.dir>0)?std::max(0.f,CityGrid::HWY_X1-k.x):std::max(0.f,k.x-CityGrid::HWY_X0);
            if(distToInt<22.f){
                if(g.dir>0){ g.zone=2; g.axis=0; g.line=0; g.dir=1; }
                else { g.zone=0; g.axis=0; g.line=0; g.dir=-1; }
            }
        } else {
            const int nCols=(g.zone==2)?CityGrid::VX:CityGrid::NX;
            const int nRows=(g.zone==2)?CityGrid::VZ:CityGrid::NZ;
            const float* xs=(g.zone==2)?G.vxAt:G.xAt;
            const float* zs=(g.zone==2)?G.vzAt:G.zAt;
            float curCoord=(g.axis==0)?k.x:k.z;
            int nextIdx=-1; float bestD=1e9f;
            if(g.axis==0){
                for(int c=0;c<nCols;c++){ float d=(xs[c]-curCoord)*g.dir; if(d>-8.f&&d<bestD){ bestD=d; nextIdx=c; } }
                if(nextIdx<0) nextIdx=(g.dir>0)?nCols-1:0;
            } else {
                for(int r=0;r<nRows;r++){ float d=(zs[r]-curCoord)*g.dir; if(d>-8.f&&d<bestD){ bestD=d; nextIdx=r; } }
                if(nextIdx<0) nextIdx=(g.dir>0)?nRows-1:0;
            }
            distToInt=std::max(0.f,bestD);
            if(distToInt<20.f){
                struct Opt { int zn, ax, ln, dr; };
                Opt opts[4]; int nOpt=0;
                if(g.axis==0){
                    int c=nextIdx;
                    if(c+g.dir>=0&&c+g.dir<nCols) opts[nOpt++]={g.zone,0,g.line,g.dir};
                    if(g.line+1<nRows) opts[nOpt++]={g.zone,1,c, 1};
                    if(g.line-1>=0)    opts[nOpt++]={g.zone,1,c,-1};
                    // Highway portal links!
                    if(g.zone==0&&g.line==0&&c==CityGrid::NX-1&&g.dir>0) opts[nOpt++]={1,0,0, 1};
                    if(g.zone==2&&g.line==0&&c==0&&g.dir<0)              opts[nOpt++]={1,0,0,-1};
                } else {
                    int r=nextIdx;
                    if(r+g.dir>=0&&r+g.dir<nRows) opts[nOpt++]={g.zone,1,g.line,g.dir};
                    if(g.line+1<nCols) opts[nOpt++]={g.zone,0,r, 1};
                    if(g.line-1>=0)    opts[nOpt++]={g.zone,0,r,-1};
                    if(g.zone==0&&r==0&&g.line==CityGrid::NX-1) opts[nOpt++]={1,0,0, 1};
                    if(g.zone==2&&r==0&&g.line==0)              opts[nOpt++]={1,0,0,-1};
                }
                if(nOpt>0){
                    int pick=int(rnd()*nOpt);
                    if(i==outrunRival) pick=0;
                    else if(opts[0].ax==g.axis&&rnd()<.48f) pick=0;
                    g.zone=opts[pick].zn; g.axis=opts[pick].ax; g.line=opts[pick].ln; g.dir=opts[pick].dr;
                }
            }
        }

        g.pos = ((g.axis==0||g.zone==1)?k.x:k.z) + g.dir * 28.f;
        float tx, tz, tyaw;
        gridPose(g, tx, tz, tyaw);
        const float wantYaw=atan2f(tx-k.x,tz-k.z);
        const float err=remainderf(wantYaw-k.yaw,6.2831853f);
        Input in{};
        in.steer=std::clamp(err*2.1f,-1.f,1.f);
        const float cruise = (i==outrunRival) ? (46.f+12.f*w.skill) : ((g.zone==1?36.f:26.f)+10.f*w.skill);
        const float cap = (fabsf(err)>.38f || distToInt<42.f) ? std::min(cruise, 18.f) : cruise;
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
        return in;
    }

    // Drag mode rival: clean straight-line launch & high-speed acceleration
    if(mode==MODE_DRAG&&!cop){
        Input in=autopilot(i,m.lane,99.f,1.02f);
        in.throttle=1.f; in.brake=0.f;
        if(k.tanks>0&&k.nitro<=0&&clock>3.5f&&v>40.f) in.nitro=true;
        return in;
    }
    // Ten times a second: pick the cleanest, fastest open lane through traffic
    if((tick+i*5)%12==0){
        float want=std::clamp(T.val(T.line,k.s+8+v*.50f)*.88f+m.habit*.8f,-H+.8f,H-.8f), best=1e9f, pick=k.d; m.gap=9;
        for(int c=0;c<=12;c++){
            float d=-H+.75f+(2*H-1.5f)*c/12, cost=fabsf(d-want)*.30f+fabsf(d-k.d)*.20f, block=9;
            for(int j=0;j<int(b.size());j++) if(j!=i&&b[j].state!=AWAY){
                const Body&o=b[j]; float g=gap(o.s,k.s); if(g<.8f||g>70) continue; bool down=o.state!=RIDING;
                float c_=v-(down?0:o.speed), near=down?1.7f:1.25f; if(!down&&g>5+c_*2.2f) continue;
                float q=fabsf(d-o.d); if(q<near) cost+=(near-q)*(down?9:5)*(1-g/80);
                if(down){ float q2=fabsf(d-T.project(doll[j].p[0].x,doll[j].p[0].z,o.hint).d); if(q2<near) cost+=(near-q2)*9*(1-g/80); }
            }
            for(auto&o:car){
                float g=gap(o.s,k.s), rel=v-o.way*o.v; if(g<-5||rel<=0) continue; float tt=std::max(0.f,g-4)/rel; if(tt>3.6f) continue;
                float q=fabsf(d-o.d); if(q<2.5f){ cost+=(2.8f-q)*11*(1-tt/3.9f); if(q<1.6f) block=std::min(block,tt); }
            }
            if(cost<best){ best=cost; pick=d; m.gap=block; }
        }
        m.lane=pick;
    }
    // Pace: cruising in Free Roam unless challenged to an Outrun; competitive street racing in races & Outruns
    const bool roamingCruiser=(mode==MODE_ROAM&&i!=outrunRival&&i!=0&&!cop);
    float dp=b[0].prog-k.prog;
    float f=PACK.base+.11f*w.skill+PACK.ahead*std::clamp(dp/200,0.f,1.f)+.09f*std::clamp((dp-250)/500,0.f,1.f)-PACK.near*std::clamp((-dp-4)/115,0.f,1.f)-PACK.far*std::clamp((-dp-119)/420,0.f,1.f);
    float cap=99.f, lane=m.lane;
    if(roamingCruiser){ cap=32.f+12.f*w.skill; f=.86f; }
    else if(i==outrunRival){ f=std::clamp(.88f+.12f*w.skill+.08f*std::clamp(dp/140.f,-.5f,1.f),.82f,1.06f); }
    if(b[0].done&&mode!=MODE_ROAM) f=.93f;
    if(cop) f=1.02f;

    auto meet=[&](float d){ float t_=9; for(auto&o:car){ float g=gap(o.s,k.s), rel=v-o.way*o.v; if(g<0||rel<=.5f||fabsf(d-o.d)>1.65f) continue; t_=std::min(t_,std::max(0.f,g-4)/rel); } return t_; };
    Input in=autopilot(i,lane,cap,f);
    // Clean strategic NOS use on open straights when racing
    if(!roamingCruiser&&k.tanks>0&&k.nitro<=0&&m.gap>3&&k.throttle>.8f&&clock>5){
        float free=99; for(float q=10;q<190;q+=20) free=std::min(free,T.val(T.vmax,k.s+q));
        for(int j=0;j<int(b.size());j++) if(j!=i&&b[j].state!=AWAY){ const float g=gap(b[j].s,k.s); if(g>-1&&g<30&&fabsf(b[j].d-k.d)<1.6f) free=0; }
        in.nitro=free>v*1.22f;
    }
    float hit=std::min(m.gap,meet(k.d)+(fabsf(lane-k.d)>.5f?.35f:0));
    if(hit<1.1f){ in.brake=std::max(in.brake,.9f*(1.1f-hit)+.25f); in.throttle=0; }
    return in;
}

// ================================================================ cars: traffic + NFSU2 Near-Miss NOS recharge
bool Race::enter(Car&c,float from,float to){
    const float me=b.empty()?0:b[0].s; for(int k=0;k<12;k++){ const float s=trk->wrapS(me+from+(to-from)*rnd()); bool free=true; for(auto&o:car) if(&o!=&c&&o.s>=0&&o.way==c.way&&fabsf(gap(o.s,s))<12+(carList()[o.model].len+carList()[c.model].len)*.5f) free=false; if(free||k==11){ c.s=s; c.d=c.way*trk->def.half*LANE; c.v=c.want; c.stop=c.brake=c.hurt=0; c.hint=-1; c.yaw=0; return free; } } return false; }
void Race::traffic(){
    const Track&T=*trk;

    // Open-world Neon Bay City 2D Street-Grid Traffic (drives all 6 E-W avenues & 7 N-S streets + 2D Near-Miss & collisions!)
    if(openCity()){
        const CityGrid& G=cityGrid();
        if(carNav.size()!=car.size()){ carNav.resize(car.size()); for(size_t i=0;i<car.size();i++) spawnGridCar(i,65.f,380.f); }
        const float px=b.empty()?-140.f:b[0].x, pz=b.empty()?-480.f:b[0].z;
        for(size_t ci=0;ci<car.size();ci++){
            Car& c=car[ci]; GridNav& g=carNav[ci];
            const CarSpec& S=carList()[c.model];
            if(hypotf(c.x-px,c.z-pz)>460.f){ spawnGridCar(ci,100.f,340.f); continue; }
            c.stop=std::max(0.f,c.stop-DT); c.hurt=std::max(0.f,c.hurt-DT);
            float want=c.stop>0?0.f:c.want;
            // Follow distance behind cars on the same street
            for(size_t j=0;j<car.size();j++) if(j!=ci){
                float dx=car[j].x-c.x, dz=car[j].z-c.z;
                float fwd=dx*sinf(c.yaw)+dz*cosf(c.yaw), side=dx*cosf(c.yaw)-dz*sinf(c.yaw);
                if(fwd>0.f&&fwd<18.f+S.len&&fabsf(side)<2.2f) want=std::min(want,fwd<S.len+3.f?0.f:car[j].v*.9f);
            }
            float a=std::clamp((want-c.v)*1.8f,-8.f,2.2f);
            c.v=std::max(0.f,c.v+a*DT);
            c.brake=mix(c.brake,a<-.8f||c.stop>0?1.f:0.f,ease(12));
            const float prevPos=g.pos;
            g.pos+=g.dir*c.v*DT;

            // Check intersection crossings & Highway portals between City, Route 99 Highway & Bayview Village
            if(g.zone==1){
                if(g.dir>0&&g.pos>=CityGrid::HWY_X1){ g.zone=2; g.axis=0; g.line=0; g.pos=CityGrid::HWY_X1; }
                else if(g.dir<0&&g.pos<=CityGrid::HWY_X0){ g.zone=0; g.axis=0; g.line=0; g.pos=CityGrid::HWY_X0; }
            } else {
                const int nCols=(g.zone==2)?CityGrid::VX:CityGrid::NX;
                const int nRows=(g.zone==2)?CityGrid::VZ:CityGrid::NZ;
                const float* xs=(g.zone==2)?G.vxAt:G.xAt;
                const float* zs=(g.zone==2)?G.vzAt:G.zAt;
                if(g.axis==0){
                    for(int k=0;k<nCols;k++){
                        float cx=xs[k];
                        bool crossed=(g.dir>0)?(prevPos<cx&&g.pos>=cx):(prevPos>cx&&g.pos<=cx);
                        if(crossed){
                            struct Opt{int zn,ax,ln,dr;}; Opt o[4]; int no=0;
                            if(k+g.dir>=0&&k+g.dir<nCols) o[no++]={g.zone,0,g.line,g.dir};
                            if(g.line+1<nRows) o[no++]={g.zone,1,k, 1};
                            if(g.line-1>=0)    o[no++]={g.zone,1,k,-1};
                            if(g.zone==0&&g.line==0&&k==CityGrid::NX-1&&g.dir>0) o[no++]={1,0,0, 1};
                            if(g.zone==2&&g.line==0&&k==0&&g.dir<0)              o[no++]={1,0,0,-1};
                            if(no>0){
                                int pick=(o[0].ax==0&&rnd()<.52f)?0:int(rnd()*no);
                                if(o[pick].ax!=0){ g.pos=zs[g.line]; }
                                g.zone=o[pick].zn; g.axis=o[pick].ax; g.line=o[pick].ln; g.dir=o[pick].dr;
                            }
                            break;
                        }
                    }
                } else {
                    for(int k=0;k<nRows;k++){
                        float cz=zs[k];
                        bool crossed=(g.dir>0)?(prevPos<cz&&g.pos>=cz):(prevPos>cz&&g.pos<=cz);
                        if(crossed){
                            struct Opt{int zn,ax,ln,dr;}; Opt o[4]; int no=0;
                            if(k+g.dir>=0&&k+g.dir<nRows) o[no++]={g.zone,1,g.line,g.dir};
                            if(g.line+1<nCols) o[no++]={g.zone,0,k, 1};
                            if(g.line-1>=0)    o[no++]={g.zone,0,k,-1};
                            if(g.zone==0&&k==0&&g.line==CityGrid::NX-1) o[no++]={1,0,0, 1};
                            if(g.zone==2&&k==0&&g.line==0)              o[no++]={1,0,0,-1};
                            if(no>0){
                                int pick=(o[0].ax==1&&rnd()<.52f)?0:int(rnd()*no);
                                if(o[pick].ax!=1){ g.pos=xs[g.line]; }
                                g.zone=o[pick].zn; g.axis=o[pick].ax; g.line=o[pick].ln; g.dir=o[pick].dr;
                            }
                            break;
                        }
                    }
                }
            }

            float tx, tz, tyaw;
            gridPose(g, tx, tz, tyaw);
            c.x=tx; c.z=tz;
            c.yaw=remainderf(c.yaw+remainderf(tyaw-c.yaw,6.2831853f)*ease(10),6.2831853f);
            float hl=S.len*.30f, fx=sinf(c.yaw)*hl, fz=cosf(c.yaw)*hl;
            float yf=G.elevation(c.x+fx,c.z+fz)+.036f, yr=G.elevation(c.x-fx,c.z-fz)+.036f;
            c.y=(yf+yr)*.5f; c.grade=atan2f(yf-yr,2.f*hl); c.roll=0.f;
            c.wheel=fmodf(c.wheel+c.v*DT/.33f,6.2831853f);
        }

        // True 2D bike-vs-car Near-Miss & collision check
        if(clock>0) for(int i=0;i<int(b.size());i++){
            Body& k=b[i]; if(k.state!=RIDING) continue;
            for(auto& c:car){
                float dx=k.x-c.x, dz=k.z-c.z;
                if(fabsf(dx)>10.f||fabsf(dz)>10.f) continue;
                const CarSpec& S=carList()[c.model];
                const float cs=sinf(c.yaw), cc=cosf(c.yaw);
                const float al=dx*cs+dz*cc;            // along car forward
                const float ac=dx*cc-dz*cs;            // right of car
                const float hl=S.len*.5f+.85f, hw=S.wid*.5f+(i?.34f:.22f);
                // Relative speed vector
                const float rvx=sinf(k.yaw)*k.speed-cs*c.v, rvz=cosf(k.yaw)*k.speed-cc*c.v;
                const float relSp=hypotf(rvx,rvz);
                if(i==0&&!k.done&&c.hurt<=0&&fabsf(al)<hl+1.2f&&fabsf(ac)>=hw&&fabsf(ac)<hw+1.65f&&relSp>18.f&&k.speed>22.f){
                    c.hurt=2.8f; nearMisses++;
                    const bool oncoming=(sinf(k.yaw)*cs+cosf(k.yaw)*cc)<0.f;
                    const float bonus=(oncoming?34.f:24.f)*(playerCrew==CREW_APEX?1.15f:1.f)*(1.f+playerTune.level[UP_TURBO]*.10f);
                    nosCharge+=bonus; styleScore+=oncoming?250.f:150.f;
                    events.push_back({NEAR_MISS,0,relSp});
                    const int capT=playerTune.maxTanks();
                    if(nosCharge>=100.f){ if(k.tanks<capT){ nosCharge-=100.f; k.tanks++; events.push_back({NOS_REFILL,0,float(k.tanks)}); } else nosCharge=100.f; }
                }
                if(fabsf(al)>=hl||fabsf(ac)>=hw) continue;
                const float pa=hl-fabsf(al), pc=hw-fabsf(ac);
                if(pc<pa*.6f||relSp<5.f){
                    float sg=ac>=0?1.f:-1.f;
                    k.x+=cc*sg*pc; k.z-=cs*sg*pc;
                    k.wob=std::min(1.f,k.wob+.25f); k.speed*=.92f;
                    if(tick%20==0) events.push_back({CLIP,i,.5f});
                } else {
                    float sg=al>=0?1.f:-1.f;
                    k.x+=cs*sg*pa; k.z+=cc*sg*pa;
                    if(relSp>(i?9.f:12.5f)&&k.safe<=0&&!k.done){
                        events.push_back({HIT_CAR,i,std::min(1.f,relSp/30)}); c.stop=5;
                        fall(i,-1,v3(cs*sg*3.f,3.0f+std::min(4.f,relSp*.07f),cc*sg*3.f),.18f,.36f);
                        break;
                    }
                    k.speed=std::max(0.f,k.speed*.35f);
                }
            }
        }
        return;
    }

    if(car.size()&&b.size()){ bool any=false; for(auto&c:car){ const float g=gap(c.s,b[0].s); any|=g>-BEHIND-60&&g<AHEAD+150; } if(!any){ for(auto&c:car) c.s=-1; for(auto&c:car){ const bool back=rnd()<.22f; enter(c,back?-BEHIND:70,back?-70:AHEAD); } }
        else for(auto&c:car) if(c.stop<1e5f){ const float g=gap(c.s,b[0].s); if(g<-BEHIND) enter(c,AHEAD-260,AHEAD); else if(g>AHEAD+120){ if(c.way>0&&b[0].speed<14) enter(c,-BEHIND+20,-BEHIND+130); else enter(c,AHEAD-120,AHEAD+40); } } }
    for(auto&c:car){ const CarSpec&S=carList()[c.model]; c.stop=std::max(0.f,c.stop-DT); float want=c.stop>0?0:c.want, room=8+c.v*c.v/9; int i0=T.wrap(int(c.s/T.ds)); want=std::min(want,1.02f*sqrtf(3.6f/std::max(fabsf(T.curv[i0]),1e-4f)));
        for(auto&o:car) if(&o!=&c&&o.way==c.way){ float g=gap(o.s,c.s)*c.way; if(g>0&&g<room+S.len) want=std::min(want,g<S.len+3?0:o.v); }
        const float lane=c.way*T.def.half*LANE, edge=std::max(T.def.half*LANE,T.def.half-S.wid/2+.30f); float side=lane, rush=.8f; for(size_t j=0;j<b.size();j++){ const Body&o=b[j]; if(o.state!=RIDING) continue; const float g=gap(o.s,c.s), rel=o.speed-c.way*c.v; if(g*rel>=0||fabsf(rel)<4||fabsf(g)>S.len/2+4+fabsf(rel)*2.4f||fabsf(g)<S.len*.3f||fabsf(o.d-c.d)>S.wid/2+1.5f) continue; const float away=c.d>=o.d?1:-1; side=std::clamp(o.d+away*(S.wid/2+1.55f),std::min(c.way*1.5f,c.way*edge),std::max(c.way*1.5f,c.way*edge)); rush=2.6f; if(j==0&&c.way<0) want=std::min(want,c.want*.55f); }
        for(size_t j=0;j<b.size();j++){ const Body&o=b[j]; if(o.state==AWAY) continue; float g=gap(o.s,c.s)*c.way; if(g>0&&g<room+4&&fabsf(o.d-c.d)<1.7f&&(o.state!=RIDING||o.speed<c.v-3)) want=std::min(want,g<8?0:std::max(0.f,(g-8)*.5f)); if(o.state!=RIDING&&!doll.empty()){ auto q=T.project(doll[j].p[0].x,doll[j].p[0].z,o.hint); float g2=gap(q.s,c.s)*c.way; if(g2>0&&g2<room+4&&fabsf(q.d-c.d)<1.7f) want=std::min(want,g2<7?0:std::max(0.f,(g2-7)*.5f)); } }
        float a=std::clamp((want-c.v)*1.6f,-8.f,2.2f); c.v=std::max(0.f,c.v+a*DT); c.brake=mix(c.brake,a<-.8f||c.stop>0?1:0,ease(12)); c.s=T.wrapS(c.s+c.way*c.v*DT); const float d0=c.d; if(c.v>.5f) c.d+=std::clamp(side-c.d,-1.7f*DT,1.7f*DT)*std::min(1.f,fabsf(side-c.d)*rush); c.hurt=std::max(0.f,c.hurt-DT);
        int i=T.wrap(int(c.s/T.ds)); c.hint=i; float3 p=T.at(c.s,c.d); c.x=p.x; c.y=p.y; c.z=p.z; { const float to=T.dir(i)+(c.way<0?float(M_PI):0)+atanf((c.d-d0)/DT*c.way/std::max(c.v,4.f)); c.yaw=c.yaw==0?remainderf(to,6.2831853f):remainderf(c.yaw+remainderf(to-c.yaw,6.2831853f)*ease(9),6.2831853f); } float hl=S.len*.30f, yf=T.at(c.s+hl*c.way,c.d).y, yr=T.at(c.s-hl*c.way,c.d).y; c.y=(yf+yr)/2; c.grade=atan2f(yf-yr,2*hl); c.roll=atan2f(T.at(c.s,c.d+.8f*c.way).y-T.at(c.s,c.d-.8f*c.way).y,1.6f); c.wheel=fmodf(c.wheel+c.v*DT/.33f,6.2831853f); }
    // riders against cars + Near-Miss style bonus
    if(clock>0) for(int i=0;i<int(b.size());i++){ Body&k=b[i]; if(k.state!=RIDING) continue; for(auto&c:car){ float g=gap(k.s,c.s); const CarSpec&S=carList()[c.model];
        if(fabsf(g)>7){ float far=-g; if(i==0&&c.way<0&&far>0&&far<34+k.speed*.5f&&fabsf(k.d-c.d)<1.9f&&c.hurt<=0){ c.hurt=3; events.push_back({HORN,i,1}); } continue; }
        float al=g*c.way, ac=(k.d-c.d), hl=S.len/2+.85f, hw=S.wid/2+(i?.34f:.20f);
        // Near-Miss check for player (clean high-speed close pass without touching!)
        if(i==0&&!k.done&&c.hurt<=0&&fabsf(al)<hl+1.2f&&fabsf(ac)>=hw&&fabsf(ac)<hw+1.55f){
            float rel=fabsf(k.speed-c.way*c.v);
            if(rel>18.f&&k.speed>22.f){
                c.hurt=2.8f; nearMisses++;
                const float bonus=(c.way<0?34.f:24.f)*(playerCrew==CREW_APEX?1.15f:1.f)*(1.f+playerTune.level[UP_TURBO]*.10f);
                nosCharge+=bonus; styleScore+=c.way<0?250.f:150.f;
                events.push_back({NEAR_MISS,0,rel});
                const int capT=playerTune.maxTanks();
                if(nosCharge>=100.f){ if(k.tanks<capT){ nosCharge-=100.f; k.tanks++; events.push_back({NOS_REFILL,0,float(k.tanks)}); } else nosCharge=100.f; }
            }
        }
        if(fabsf(al)>=hl||fabsf(ac)>=hw) continue;
        float pa=hl-fabsf(al), pc=hw-fabsf(ac), rel=k.speed-c.way*c.v; float2 rt=simd_make_float2(T.t[k.hint].y,-T.t[k.hint].x);
        if(pc<pa*.55f||fabsf(rel)<4){ float sg=ac>=0?1:-1, in_=std::max(0.f,-sg*k.lat); k.x+=rt.x*sg*pc; k.z+=rt.y*sg*pc; k.d+=sg*pc; if(in_>8.5f&&k.safe<=0&&!k.done){ events.push_back({HIT_CAR,i,.8f}); fall(i,-1,v3(rt.x*sg*3,2.4f,rt.y*sg*3),.7f,.85f); break; } if(in_>.4f||k.shove*sg<0){ k.shove=sg*std::max(1.2f,in_*.5f); k.wob=std::min(1.1f,k.wob+.20f+in_*.06f); k.speed*=.965f; if(in_>1.6f||tick%24==0) events.push_back({CLIP,i,std::min(1.f,.3f+in_/7)}); } if(pa<.5f&&fabsf(rel)<4) k.speed=std::max(0.f,std::min(k.speed,c.v-.5f)); }
        else { float hit=fabsf(rel); if(hit>(i?8.f:11.5f)&&k.safe<=0&&!k.done){ events.push_back({HIT_CAR,i,std::min(1.f,hit/30)}); c.stop=5; float3 f=v3(sinf(k.yaw),0,cosf(k.yaw)); float back=(g>0?1:-1); fall(i,-1,v3(0,3.0f+std::min(4.f,hit*.075f),0)+f*(c.way*c.v*.25f),.16f,.36f); k.x+=sinf(T.dir(k.hint))*back*pa; k.z+=cosf(T.dir(k.hint))*back*pa; break; } float back=g>0?1:-1; k.x+=sinf(T.dir(k.hint))*back*pa; k.z+=cosf(T.dir(k.hint))*back*pa; k.speed=std::max(0.f,std::min(k.speed,c.way*c.v)); } } }
}

// ================================================================ police patrols (pursuit without combat weapons)
void Race::police(){
    const int i=COP(); Body&c=b[i]; Body&me=b[0]; if(clock<copAt||busted) return; if(me.done){ if(c.state==RIDING) c.state=AWAY; return; }
    if(c.state==AWAY){ if(copT<0||me.state!=RIDING||me.speed<18) return; int fl=c.falls; place(c,me.s-95,0,me.speed+6); c.falls=fl; c.weapon=FIST; c.hp=1.f; c.prog=me.prog-95; c.state=RIDING; copT=0; mind[i]={}; mind[i].rest=1.5f; events.push_back({SIREN,i,1}); return; }
    copT+=DT; float g=gap(me.s,c.s), far=fabsf(g); if(c.falls>0&&c.state!=RIDING&&c.stateT>3){ c.state=AWAY; copT=-1; copAt=1e9f; return; }
    if(far>420||copT>PACK.chase){ c.state=AWAY; copT=0; copAt=clock+PACK.every+35*rnd(); return; }
    float3 p=focus(0); float d=hypotf(p.x-c.x,p.z-c.z); if(c.state==RIDING&&me.state!=RIDING&&me.state!=AWAY){ if(g>-12){ float most=sqrtf(2*8.5f*std::max(0.f,g-3)); if(c.speed>most) c.speed=std::max(most,c.speed-17*DT); } if(d<13&&c.speed<9){ caught+=DT; if(caught>PACK.arrest){ busted=true; events.push_back({BUSTED,0,1}); } } else caught=std::max(0.f,caught-DT); }
    if(c.state==RIDING&&me.state==RIDING&&fabsf(me.speed)<3&&d<8&&me.safe<=0){ caught+=DT; if(caught>2.8f){ busted=true; events.push_back({BUSTED,0,1}); } } else if(me.state==RIDING) caught=0; }
