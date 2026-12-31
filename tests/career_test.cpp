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
    }
};
int main(){
    CareerTest::run();
    std::puts("OK: career, style, exhibition, GPS, garage and pause");
}
