// What the player's bike does under the rider's hands and weight, in numbers: clutch, posture, springs, one-wheel figures, burnout and slides.
// balance [bike] [v] : one table for all bikes, or with "v" the course of every figure in steps of a tenth of a second.
#include "../src/race.h"
#include "../src/chassis.h"
#include "../src/citygrid.h"
#include <cstring>
#include <functional>
int main(int n,char**a){
    const int only=n>1&&isdigit(a[1][0])?atoi(a[1]):-1; const bool talk=n>2||(n>1&&a[1][0]=='v');
    static Track t; t.def=trackList()[0]; t.n=4096; t.len=float(t.n); for(int i=0;i<t.n;++i) t.p.push_back(simd_make_float2(i-2048.f,CityGrid::DRAG_Z));          // a flat straight
    t.t.assign(t.n,simd_make_float2(1,0)); t.y.assign(t.n,10); for(auto*q:{&t.bank,&t.curv,&t.line,&t.brk}) q->assign(t.n,0); t.vmax.assign(t.n,75); t.rail.assign(t.n,0); t.def=trackList()[1]; t.def.half=200; t.def.wet=0;
    for(int id=0;id<BIKES();id++){ if(only>=0&&id!=only) continue;
        Race r; r.mine=id; float up=0,nose=0,slip=0,dive=0,squat=0,secs=0; 
        auto reset=[&](float kmh,int gear){ r.manualGear=gear>0; r.startMode(t,MODE_ROAM,1,0,0,13,2200,1600); r.place(r.b[0],1600,0,kmh/3.6f); r.b[0].gear=std::max(1,gear); r.clock=5; up=nose=slip=dive=squat=secs=0; };
        auto go=[&](float s,Input in){ in.manual=true; for(int j=0;j<int(s*120+.5f);j++){ r.events.clear(); r.step(in); secs+=DT; up=std::max(up,r.wheelie*57.3f); nose=std::max(nose,r.stoppie*57.3f); slip=std::max(slip,fabsf(r.driftAngle)*57.3f); dive=std::max(dive,r.fork*1000); squat=std::max(squat,r.shock*1000);
            if(talk&&j%12==0) printf("   %4.1fs %5.1f km/h g%d rpm %.2f plates %.2f | sits %+.2f | wheelie %5.1f stoppie %5.1f | fork %+4.0f shock %+4.0f mm, load %.2f/%.2f | burn %.2f drift %+5.1f rear %.2f power %.2f %s\n",secs,r.b[0].speed*3.6f,r.b[0].gear,r.b[0].rpm,r.plates,r.shift,r.wheelie*57.3f,r.stoppie*57.3f,r.fork*1000,r.shock*1000,r.loadF,r.loadR,r.burnout,r.driftAngle*57.3f,r.rearSlide,r.powerSlide,r.b[0].state==RIDING?"":"FELL"); } };
        auto title=[&](const char*s){ if(talk) printf("  -- %s\n",s); };
        Input none,gas; gas.throttle=1; Input cl=gas; cl.clutch=1; Input pull; pull.clutch=1; Input back=gas; back.weight=-1; Input fwd; fwd.weight=1; fwd.frontBrake=1; Input stop; stop.frontBrake=1; Input rear; rear.rearBrake=1;
        const auto&C=chassis(bikeList()[id].model); auto need=[&](float s){ return Balance(C,s).back/Balance(C,s).high; };
        printf("%s | lifts its front at %.2f g (back %.2f, forward %.2f)\n",bikeList()[id].name.c_str(),need(0),need(-1),need(1));
        title("clutch alone"); reset(50,2); go(.5f,none); const float was=r.b[0].rpm; go(.6f,pull); const float fell=r.b[0].rpm; go(.5f,none); printf("  clutch without gas: revs %.2f to %.2f, lifts %.1f deg\n",was,fell,up);
        title("clutch and gas"); reset(50,2); go(.3f,gas); Input in=cl; in.manual=true; const float from=r.b[0].rpm; float half=0,lim=0; for(int j=0;j<240&&!lim;j++){ r.step(in); if(!half&&r.b[0].rpm>(1+from)/2) half=j*DT; if(r.b[0].rpm>=1) lim=j*DT; } printf("  clutch with gas: %.2f to the limiter in %.0f ms (half way %.0f)",from,lim*1000,half*1000);
        up=secs=0; go(.3f,cl); up=0; go(3,gas); const float held=up; printf(" | released: %.0f deg",held);
        title("short clutch"); reset(50,2); go(.3f,gas); go(.2f,cl); up=0; go(2,gas); printf(", after a short tap %.0f",up); reset(110,4); go(.3f,gas); go(.5f,cl); up=0; go(2,gas); printf(", in fourth at 110 %.0f\n",up);
        title("gas only"); reset(0,0); go(6,gas); const float plain=up; title("gas, leaning back"); reset(0,0); go(8,back); const float b0=up; reset(40,1); go(.3f,none); go(4,back); const float b1=up; reset(60,2); go(3,back); const float b2=up; reset(100,3); go(3,back); printf("  gas alone %.0f deg | leaning back: from rest %.0f, first gear at 40 %.0f, second at 60 %.0f, third at 100 %.0f\n",plain,b0,b1,b2,up);
        title("front brake"); reset(90,3); go(2,stop); const float s0=nose,d0=dive; title("leaning forward, front brake"); reset(60,3); Input lean; lean.weight=1; go(.5f,lean); go(3,fwd); const float s1=nose; float roll=r.b[0].speed*3.6f; title("leaning back, front brake"); reset(90,3); Input bb=stop; bb.weight=-1; go(2,bb); printf("  front brake: %.0f deg, fork %.0f mm | leaning forward %.0f (after 3 s %.0f km/h) | leaning back %.0f\n",s0,d0,s1,roll,nose);
        auto length=[&](float w){ reset(100,4); Input q; q.frontBrake=q.rearBrake=1; q.weight=w; const float z=r.b[0].prog; q.manual=true; int j=0; while(r.b[0].speed>.5f&&j++<1200) r.step(q); return r.b[0].prog-z; }; printf("  100 to 0 km/h: %.1f m, leaning back %.1f, forward %.1f\n",length(0),length(-1),length(1));
        title("burnout, then let go"); reset(0,1); Input burn=cl; burn.frontBrake=1; go(.7f,burn); burn.clutch=0; go(1.8f,burn); const float b=r.burnout; slip=secs=0; float off=0; up=0; for(int j=0;j<50&&!off;j++){ go(.1f,gas); if(r.burnout<=0) off=secs; } const float kmh=r.b[0].speed*3.6f; printf("  burnout %.0f %%, brake let go: spins on for %.1f s to %.0f km/h, tail %.0f deg, front %.0f deg\n",b*100,off,kmh,slip,up); go(1.5f,gas);
        title("rear brake in a bend"); reset(60,3); Input skid=rear; skid.steer=1; go(1.0f,skid); const float angle=slip; float gone=0; Input out; out.steer=.5f; secs=0; for(int j=0;j<40&&!gone;j++){ go(.05f,out); if(fabsf(r.driftAngle)<.05f) gone=secs; } reset(60,3); go(1.0f,skid); Input on=gas; on.steer=.5f; go(.25f,on); secs=.25f; float gone2=0; for(int j=0;j<60&&!gone2;j++){ go(.05f,on); if(r.powerSlide<.10f) gone2=secs; } printf("  rear brake in a bend: %.0f deg, grip back after %.2f s, with the gas open the tyre spins on for %.2f s\n",angle,gone,gone2); }
}
