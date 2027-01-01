#include "game.h"
#include <cstdlib>
#include <cstdio>

#define CHECK(x) do { if(!(x)){ std::fprintf(stderr,"FAILED line %d: %s\n",__LINE__,#x); std::exit(1); } } while(0)

// The tests exercise the production game state without an audio or video device.
void Sound::stop(){}
void Sound::play(int,float,float){}

struct CareerTest {
    static void run(){
        Renderer renderer{};
        renderer.w=std::make_shared<World>();
        std::vector<uint16_t> cells(24,65535);
        cells[12]=7;
        renderer.w->indexLights(cells);
        CHECK(!renderer.w->lightsNear(Track::ORG+2,Track::ORG+2));
        CHECK(!renderer.w->lightsNear(Track::ORG-1,Track::ORG+2));
        auto nearby=renderer.w->lightsNear(Track::ORG+18,Track::ORG+2);
        CHECK(nearby&&nearby->ids[0]==7&&nearby->ids[1]==65535);
        renderer.w->indexLights({});
        CHECK(!renderer.w->lightsNear(Track::ORG+18,Track::ORG+2));
        renderer.w->trk.def=trackList()[0];
        Game g(renderer,"");
        g.bike=STARTER_BIKE;
        g.crew=CREW_APEX;
        g.save.n["fueled_once"]=1;
        g.save.n["visited_meet"]=1;
        g.save.n["cash"]=5000;
        for(int i=0;i<6;++i){
            CHECK(g.nextMission()==i);
            const auto& m=missionList()[i];
            g.runningMission=g.activeMission=i;
            g.race.mode=m.mode;
            g.race.styleScore=i==0?1000000.f:100.f;
            g.freeBike=true;
            const int before=g.cash(), rep=g.totalRep();
            g.autoSetGps();
            CHECK(g.gpsPoi==-1);
            g.grantRewards(true,1,false);
            CHECK(g.cash()==before&&g.totalRep()==rep&&!g.missionDone(i));
            g.freeBike=false;
            g.grantRewards(true,1,false);
            const int bonus=i==0?int(.15f*m.rep):5;
            CHECK(g.totalRep()==rep+m.rep+bonus&&g.cash()==before+m.cash+5*bonus);
            CHECK(g.missionDone(i)&&g.activeMission==i+1);
            CHECK(g.storyStage()==(i<2?3:i<5?4:5));
        }
        g.autoSetGps();
        CHECK(g.gpsPoi>=0);
        g.shopKind=-1;
        CHECK(!g.unlockStyle(0,0));
        g.shopKind=0;
        int before=g.cash();
        CHECK(g.unlockStyle(0,0)&&g.cash()==before-150);
        CHECK(g.unlockStyle(0,0)&&g.cash()==before-150);
        g.bike=1;
        CHECK(!g.unlockStyle(0,0));
        for(int i=0;i<12;i++){
            CHECK(g.pauseRow(simd_make_float2(960,210+60*i))==i);
            CHECK(g.pauseRow(simd_make_float2(960,261+60*i))==-1);
        }
        // Garage 3D: controller orbit/zoom and dual day/night lighting preview without purchase or save mutation.
        g.dayTime=19.1f; g.tod=TOD_SUNSET;
        const int cashBefore=g.cash();
        g.shedLight=0; g.shedYaw=g.shedPitch=g.shedZoom=0.f;
        CHECK(fabsf(g.shedPreviewHour()-19.1f)<.01f);
        g.shedLight=1; CHECK(fabsf(g.shedPreviewHour()-13.0f)<.01f);
        g.shedLight=2; CHECK(fabsf(g.shedPreviewHour()-23.2f)<.01f);
        CHECK(g.cash()==cashBefore&&g.tod==TOD_SUNSET&&fabsf(g.dayTime-19.1f)<.01f);
        // Verify shedCamera orbit & zoom respond cleanly and stay above ground.
        Track flat; flat.def=trackList()[1]; flat.n=256; flat.len=256;
        for(int i=0;i<flat.n;++i) flat.p.push_back(simd_make_float2(float(i),0));
        flat.t.assign(flat.n,simd_make_float2(1,0)); flat.y.assign(flat.n,10);
        flat.bank.assign(flat.n,0); flat.curv.assign(flat.n,0); flat.line.assign(flat.n,0);
        flat.vmax.assign(flat.n,50); flat.brk.assign(flat.n,0); flat.rail.assign(flat.n,0);
        const float3 bikePos=v3(100,10,0);
        const Camera c0=shedCamera(flat,bikePos,0,0,0,0,0);
        const Camera cZoom=shedCamera(flat,bikePos,0,0,0,0,1.f);
        const Camera cOrb=shedCamera(flat,bikePos,0,0,1.57f,0,0);
        CHECK(simd_distance(cZoom.eye,bikePos)<simd_distance(c0.eye,bikePos)-1.0f);
        CHECK(cZoom.fov<c0.fov-4.f);
        CHECK(simd_distance(cOrb.eye,c0.eye)>2.f);
        CHECK(c0.eye.y>=10.3f&&cZoom.eye.y>=10.3f&&cOrb.eye.y>=10.3f);
    }
};
int main(){
    CareerTest::run();
    std::puts("OK: career, style, exhibition, GPS, garage and pause");
}
