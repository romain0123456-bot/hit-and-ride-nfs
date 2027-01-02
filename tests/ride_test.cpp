#include "race.h"
#include "ride.h"
#include "bike_pose.h"
#include "citygrid.h"
#include "nicemap.h"
#include "niceheights.h"
#include "nicestairs.h"
#include "niceways.h"
#include "tram.h"
#include "promenade.h"
#include "person.h"
#include "save.h"
#include "gps_routes.h"
#include "ride_weather.h"
#include "ride_view.h"
#include "sound.h"
#include "stunt.h"
#include "nametags.h"
#include <cstdlib>
#include <unistd.h>
#define CHECK(x) do { if(!(x)){ std::fprintf(stderr,"FAILED line %d: %s\n",__LINE__,#x); std::exit(1); } } while(0)

static Track road(){
    // Flat straight for repeatable throttle/brake tests. City runs still use
    // the real road network, elevations, contacts and asphalt boundaries.
    Track t;
    t.def=trackList()[0]; t.n=4096; t.len=float(t.n);
    for(int i=0;i<t.n;++i) t.p.push_back(simd_make_float2(i-2048.f,CityGrid::DRAG_Z));
    t.t.assign(t.n,simd_make_float2(1,0));
    t.y.assign(t.n,10); t.bank.assign(t.n,0); t.curv.assign(t.n,0);
    t.line.assign(t.n,0); t.vmax.assign(t.n,75); t.brk.assign(t.n,0); t.rail.assign(t.n,0);
    return t;
}
static void saveTest(){
    namespace fs=std::filesystem;
    auto dir=fs::temp_directory_path()/("ride-test-"+std::to_string(getpid()));
    CHECK(fs::create_directory(dir));
    auto path=(dir/"save.txt").string();
    std::ofstream(path)<<"cash 1400\n$name TEST PILOTE\nfuel 0\n";
    Save s; s.load(path);
    CHECK(s.get("cash")==1400&&s.s["name"]=="TEST PILOTE");
    s.n["cash"]=1600; CHECK(s.store());
    s.n["cash"]=2100; CHECK(s.store());
    std::ofstream(path)<<"#underground 1\ncash 3\n";
    s.load(path); CHECK(s.get("cash")==1600&&s.get("fuel",1)==0);
    CHECK(s.store());
    fs::create_directory(path+".tmp");
    s.n["cash"]=0; CHECK(!s.store());
    s.load(path); CHECK(s.get("cash")==1600);
    std::ofstream(path)<<"#underground 2\nextra 5\n";
    s.load(path); CHECK(!s.store());
    fs::remove_all(dir);
}
// What the bike has hit is found from where it stands: the ear hears stone, metal or wood
static void matterTest(){
    enterCity("nice"); const CityGrid&G=cityGrid(); const NiceMap*m=G.real; CHECK(m!=nullptr);
    auto share=[&](int want,const std::vector<float2>&spots){ int n=0; for(const auto&p:spots) n+=G.matter(p.x,p.y,G.elevation(p.x,p.y))==want; return float(n)/std::max<size_t>(spots.size(),1); };
    std::vector<float2> tree,rail,wall;
    for(size_t i=0;i<m->trees.size()&&tree.size()<200;i+=7){ const float x=m->trees[i].x+.9f,z=m->trees[i].z; if(m->tarmac(x,z)>4.f) continue; float a=x,b=z,pen; float2 n; int what=MATTER_STONE; if(m->collide(a,b,.95f,n,pen,&what)&&pen<.35f&&what==MATTER_WOOD) tree.push_back(simd_make_float2(x,z)); }          // trees a wheel can reach: beside a street, nothing else against them
    for(size_t i=0;i<m->rails.size()&&rail.size()<200;i+=7){ const auto&s=m->rails[i]; const float2 d=simd_normalize(s.second-s.first); rail.push_back((s.first+s.second)*.5f+simd_make_float2(-d.y,d.x)*.7f); }
    for(size_t i=0;i<m->sides.size()&&wall.size()<300;i+=211){ const float2 a=m->sides[i].a,b=m->sides[i].b,d=b-a; if(simd_length(d)<4) continue; const float2 o=simd_normalize(simd_make_float2(-d.y,d.x))*.65f; for(float k:{1.f,-1.f}){ const float2 p=(a+b)*.5f+o*k; if(!m->inHouse(p.x,p.y)){ wall.push_back(p); break; } } }
    const float wood=share(MATTER_WOOD,tree), metal=share(MATTER_METAL,rail), stone=share(MATTER_STONE,wall);
    std::printf("matter: trees %.2f wood (%zu), railing %.2f metal (%zu), walls %.2f stone (%zu)\n",wood,tree.size(),metal,rail.size(),stone,wall.size());
    CHECK(tree.size()>50&&wood>.85f); CHECK(rail.size()>20&&metal>.85f); CHECK(wall.size()>100&&stone>.85f);
}
static void weatherTest(){
    RideWeather state;
    for(int i=0;i<120;++i) state.advance(1.f/60,52,.88f,true,1,false);
    CHECK(state.glass>.85f&&state.wind>.98f&&state.detail>.99f);
    const float phase=state.travel;
    state.advance(1.f/60,0,0,true,.60f,false);
    CHECK(state.travel>phase&&state.travel-phase<.024f&&state.glass>.75f);
    for(int i=0;i<180;++i) state.advance(1.f/60,45,0,true,.60f,false);
    CHECK(state.glass<.01f&&state.detail<.05f);
    state.advance(.05f,45,1,false,1,true);
    CHECK(state.glass==0&&state.detail<.10f);
    for(int i=0;i<1440;++i){
        const auto weights=reliefWeights(float(i)/60.f);
        CHECK(weights.x>=0&&weights.y>=0&&weights.z>=0&&weights.w==0);
        CHECK(fabsf(weights.x+weights.y+weights.z-1)<.00001f);
    }
    CHECK(reliefWeights(-1).w==1&&reliefWeights(13).y==1);
    CHECK(!cityShelter(-191,mathisZ(-191))&&!cityShelter(141,mathisZ(141)));
    for(float x:{-190.f,-120.f,0.f,75.f,140.f}){
        CHECK(cityShelter(x,mathisZ(x)+8.6f)&&cityShelter(x,mathisZ(x)-8.6f));
        CHECK(!cityShelter(x,mathisZ(x)+19.f)&&!cityShelter(x,mathisZ(x)-19.f));
    }
    CHECK(cityShelter(1550,-482)&&cityShelter(0,200)&&!cityShelter(350,200));
    float high=0;
    for(int z=1050;z<3700;z+=40) for(int x=-3600;x<3600;x+=40){
        float y=cityGrid().elevation(float(x),float(z));
        CHECK(std::isfinite(y)&&y>0&&y<490);
        high=std::max(high,y);
    }
    CHECK(high>350);
    // Progressive weather: smooth dry -> rain -> drying transitions without visual jumps,
    // synchronized with visor, haze, wetness lag during drying, and dry tunnels.
    ProgressiveWeather pw;
    RideWeather visor;
    float maxRainStep=0, maxWetStep=0, maxHazeStep=0;
    float dryHaze=pw.haze, peakRain=0, peakWet=0, peakHaze=0, peakVisor=0;
    // Drive full 330 s dynamic cycle at 60 Hz plus 55 s of post-shower drying.
    bool sawDryingLag=false;
    for(int i=0;i<385*60;++i){
        const float r0=pw.rain, w0=pw.wetness, h0=pw.haze;
        pw.advance(1.f/60.f,1);
        maxRainStep=std::max(maxRainStep,fabsf(pw.rain-r0));
        maxWetStep=std::max(maxWetStep,fabsf(pw.wetness-w0));
        maxHazeStep=std::max(maxHazeStep,fabsf(pw.haze-h0));
        visor.advance(1.f/60.f,30.f,pw.visibleRain(false),true,1.f,false);
        peakRain=std::max(peakRain,pw.rain);
        peakWet=std::max(peakWet,pw.wetness);
        peakHaze=std::max(peakHaze,pw.haze);
        peakVisor=std::max(peakVisor,visor.glass);
        if(i>296*60&&pw.rain<.05f&&pw.wetness>.35f) sawDryingLag=true;
    }
    CHECK(maxRainStep<.002f&&maxWetStep<.002f&&maxHazeStep<.002f);
    CHECK(peakRain>.85f&&peakWet>.88f&&peakHaze>dryHaze+0.4f&&peakVisor>.80f);
    CHECK(sawDryingLag);
    CHECK(pw.rain<.01f&&pw.wetness<.05f);
    // Sheltered tunnels stay dry even during peak rain.
    pw.advance(0.f,2,true);
    CHECK(pw.visibleRain(false)>.85f&&pw.visibleRain(true)==0.f);
    CHECK(pw.surfaceWet(false)>.85f&&pw.surfaceWet(true)==0.f);
}

static void trafficTest(){
    Track t=road();
    const auto& grid=cityGrid();
    Race r;
    r.startMode(t,MODE_ROAM,1,0,1,21);
    CHECK(r.car.size()==1);
    auto& car=r.car[0];
    auto& nav=r.carNav[0];
    for(int dir:{-1,1}){
        nav={2,dir,dir>0?grid.edges[2].len-12.f:12.f,2.8f};
        grid.edgePose(2,nav.pos,dir,nav.lane,car.x,car.z,car.yaw);
        car.v=car.want=10; car.stop=0;
        // Put the rider well behind the car but inside its active radius.
        float x,z,yaw;
        grid.edgePose(2,nav.pos-80.f*dir,dir,2.8f,x,z,yaw);
        r.placeAt(r.b[0],x,z,yaw,0);
        r.step({});
        CHECK(nav.segment>0);
        car.stop=1; car.v=0;
        float ax=car.x,az=car.z;
        for(int i=0;i<30;++i) r.step({});
        CHECK(hypotf(car.x-ax,car.z-az)<.001f);
        car.v=10; car.stop=0;
        for(int i=0;i<800 && nav.segment;i++){
            ax=car.x; az=car.z;
            r.step({});
            CHECK(hypotf(car.x-ax,car.z-az)<.11f);
        }
        CHECK(nav.segment==0&&nav.edge!=2);
    }
    const int motorway=grid.a8Edges[0];
    float x,z,yaw;
    grid.edgePose(motorway,700,1,7,x,z,yaw);
    r.placeAt(r.b[0],x,z,yaw,0);
    r.car.resize(32); r.carNav.clear();
    r.step({});
    unsigned lanes=0;
    for(size_t i=0;i<r.car.size();i++){
        const auto& g=r.carNav[i];
        if(g.edge!=motorway) continue;
        CHECK(hypotf(r.car[i].x-x,r.car[i].z-z)>60.f);
        lanes|=1u<<((g.dir>0?2:0)+(g.lane>4.f?1:0));
    }
    CHECK(lanes==15);
    r.car.resize(2); r.carNav.resize(2);
    for(int i=0;i<2;++i){
        auto& c=r.car[i];
        r.carNav[i]={motorway,1,800.f+i*4.8f,7.f};
        grid.edgePose(motorway,r.carNav[i].pos,1,7,c.x,c.z,c.yaw);
        c.model=0; c.stop=i?5.f:0.f; c.v=c.want=i?0.f:33.f; c.hint=0;
    }
    for(int i=0;i<120;++i) r.step({});
    CHECK(r.car[0].v<.05f&&r.car[0].brake>.9f);
    CHECK(r.carNav[1].pos-r.carNav[0].pos>=carList()[0].len);
    // A queue on the A8 should close up smoothly, then move off together.
    r.carNav[0].pos=800; r.carNav[1].pos=852;
    for(int i=0;i<2;++i){
        auto& c=r.car[i];
        grid.edgePose(motorway,r.carNav[i].pos,1,7,c.x,c.z,c.yaw);
        c.v=i?0.f:23.f; c.want=23.f; c.stop=i?12.f:0.f;
    }
    for(int i=0;i<960;++i) r.step({});
    const float gap=r.carNav[1].pos-r.carNav[0].pos-carList()[0].len;
    CHECK(gap>1.f&&gap<5.f&&r.car[0].v<.3f);
    r.car[1].stop=0;
    for(int i=0;i<360;++i) r.step({});
    CHECK(r.car[0].v>2.f&&r.carNav[1].pos-r.carNav[0].pos>carList()[0].len);
}

static void roadblockTest(){
    Track t=road();
    const auto& grid=cityGrid();
    Race r;
    Input in; in.manual=true;
    const int first=COP()+Pursuit::units;
    for(int dir:{-1,1}){
        const int road=grid.a8Edges[0];
        auto put=[&](int i,float s,float lane){
            float x,z,yaw;
            grid.edgePose(road,s,dir,lane,x,z,yaw);
            r.placeAt(r.b[i],x,z,yaw,45);
        };
        r.startMode(t,MODE_ROAM,1,0,0,9);
        r.enablePatrol();
        r.pursuit.heat=2; r.copT=35; r.pursuit.nextUnit=100;
        put(0,700,7); put(COP(),700-dir*40,7);
        r.step(in);
        CHECK(!r.pursuit.blockUntil);
        r.pursuit.heat=3;
        r.step(in);
        CHECK(r.pursuit.blockGap>150&&r.pursuit.blockGap<175);
        for(int j=first;j<first+2;++j){
            CHECK(r.b[j].state==RIDING&&r.b[j].speed==0&&r.b[j].who==COP());
            CHECK(r.relativeToPlayer(r.b[j]).x>150);
        }
        // Even right beside a barricade, only moving patrols count for arrest.
        const float at=701.f+dir*162.f;
        put(0,at,2.55f);
        put(COP(),at-dir*30,2.55f);
        r.step(in);
        CHECK(!r.pursuit.struck&&r.closestPatrol()==COP()&&r.b[0].speed>44);
        const auto block=r.b[first];
        r.placeAt(r.b[0],block.x,block.z,r.pursuit.blockYaw,45);
        r.step(in);
        CHECK(r.pursuit.struck&&r.b[0].speed<32&&r.b[0].speed>28);
        r.step(in);
        CHECK(r.b[0].speed>28);
        put(0,at+dir*65,2.55f);
        r.step(in);
        CHECK(!r.pursuit.blockUntil&&r.pursuit.nextBlock>r.clock+20);
        CHECK(r.b[first].state==AWAY&&r.b[first+1].state==AWAY);
        // No placement across a junction on another edge.
        const float end=dir>0?grid.edges[road].len-80.f:80.f;
        put(0,end,7); put(COP(),end-dir*35,7);
        r.pursuit.nextBlock=0; r.pursuit.escape=0;
        r.step(in);
        CHECK(!r.pursuit.blockUntil);
    }
}

static void pursuitTest(){
    Track t=road();
    const auto& grid=cityGrid();
    Race r;
    r.startMode(t,MODE_ROAM,1,0,0,77);
    r.enablePatrol();
    CHECK(r.fieldSize()==1&&r.b.size()==size_t(COP()+Pursuit::units+Pursuit::blockers));
    const int roadId=grid.a8Edges[0];
    Input in; in.manual=true;
    auto put=[&](int i,float s,float speed){
        float x,z,yaw;
        grid.edgePose(roadId,s,1,6.f,x,z,yaw);
        r.placeAt(r.b[i],x,z,yaw,speed);
        r.b[i].safe=0;
    };
    float along=360.f;
    for(int i=0;i<480;i++){
        put(0,along,22); r.step(in); along+=22*DT;
    }
    CHECK(r.pursuit.heat==0&&r.closestPatrol()<0);
    for(int i=0;i<390;++i){
        put(0,along,52); r.step(in); along+=52*DT;
    }
    CHECK(r.pursuit.heat==1&&r.closestPatrol()==COP());
    CHECK(r.nearRival==-1&&!r.challengeOutrun(COP()));
    CHECK(r.b[COP()].x<r.b[0].x-45.f);
    for(int level=2;level<=3;level++){
        r.copT=(level-1)*14.f;
        r.pursuit.nextUnit=0;
        for(int j=0;j<level-1;++j) put(COP()+j,along-20.f-j*15.f,45);
        put(0,along,50);
        r.step(in);
        CHECK(r.pursuit.heat==level);
        CHECK(r.b[COP()+level-1].who==COP()&&r.b[COP()+level-1].state==RIDING);
    }
    // S3.20: Heat-3 slot 2 deploys as a fast sportbike Interceptor distinct from standard patrols,
    // sustaining higher highway chase pace and flanking right while preserving the left escape lane.
    CHECK(r.b[COP()].bike==BIKES()&&r.isInterceptor(COP()+2)&&r.b[COP()+2].bike==1);
    {
        auto placeMid=[&](int i,float s,float spd){
            float x,z,yaw; grid.edgePose(roadId,s,1,4.5f,x,z,yaw);
            r.placeAt(r.b[i],x,z,yaw,spd);
        };
        const Body saved0=r.b[0], savedP0=r.b[COP()], savedP1=r.b[COP()+1], savedP2=r.b[COP()+2];
        r.b[COP()+1].state=AWAY;
        placeMid(0,along,60.f);
        placeMid(COP(),along-24.f,58.f);
        r.b[COP()+2].state=AWAY;
        const Input stdIn=r.rival(COP());
        r.b[COP()].state=AWAY;
        r.b[COP()+2].state=RIDING;
        placeMid(COP()+2,along-24.f,58.f);
        const Input intIn=r.rival(COP()+2);
        CHECK(intIn.throttle>stdIn.throttle+.5f&&intIn.steer>stdIn.steer+.05f);
        r.b[0]=saved0; r.b[COP()]=savedP0; r.b[COP()+1]=savedP1; r.b[COP()+2]=savedP2;
    }
    CHECK(r.fieldSize()==1&&r.nearRival<0);
    // The remaining units still count when the first bike is gone.
    r.b[COP()].state=AWAY;
    CHECK(r.closestPatrol()==COP()+1);
    put(0,along+350.f,0);
    for(int i=0;i<180;i++) r.step(in);
    CHECK(r.pursuit.escape>.2f&&r.pursuit.escape<.5f);
    put(COP()+1,along+330.f,0);
    for(int i=0;i<80;i++) r.step(in);
    CHECK(r.pursuit.escape==0);
    r.events.clear();
    put(0,along+710.f,0);
    for(int i=0;i<620;i++) r.step(in);
    CHECK(!r.busted&&r.pursuit.heat==0&&r.closestPatrol()<0&&r.copAt>r.clock);
    CHECK(std::count_if(r.events.begin(),r.events.end(),[](auto e){return e.kind==ESCAPED;})==1);
    // A stop in free roam releases the player. A sprint arrest ends the race.
    for(int mode:{MODE_ROAM,MODE_SPRINT}){
        r.startMode(t,mode,1,0,0,3,2000,1100); r.enablePatrol();
        r.pursuit.heat=1; r.copAt=0;
        for(int i=0;i<345 && r.pursuit.heat && !r.busted;++i){
            if(mode==MODE_ROAM){ put(0,500,0); put(COP(),496,0); }
            else { r.place(r.b[0],1100,0,0); r.place(r.b[COP()],1096,0,0); }
            r.b[0].safe=0; r.step(in);
            if(i==120) CHECK(r.arrestProgress()>.3f&&r.arrestProgress()<.5f);
        }
        CHECK(r.busted==(mode==MODE_SPRINT));
        CHECK(std::count_if(r.events.begin(),r.events.end(),[](auto e){return e.kind==BUSTED;})==1);
    }
    // Downed rider: patrol proximity must track the rider's body (focus), not the slid bike.
    r.startMode(t,MODE_ROAM,1,0,0,77);
    r.enablePatrol();
    r.pursuit.heat=1;
    put(0,500,0);
    r.b[0].state=LIE;
    r.doll[0].p[0]=v3(r.b[0].x-50.f,r.b[0].y+.45f,r.b[0].z);
    r.placeAt(r.b[COP()],r.doll[0].p[0].x-6.f,r.doll[0].p[0].z,0,0);
    r.placeAt(r.b[COP()+1],r.b[0].x+10.f,r.b[0].z,0,0);
    CHECK(r.closestPatrol()==COP());

    // Line-of-sight vs distance: a patrol on a nearby parallel city street (< 135 m)
    // separated by city blocks loses sight and advances escape until visual contact returns.
    r.startMode(t,MODE_ROAM,1,0,0,77);
    r.enablePatrol();
    r.pursuit.heat=1;
    const float tx=-120.f, tz=mathisZ(tx);
    float cx=0, cz=0, cyaw=0;
    bool foundStreet=false;
    for(int ei=0;ei<int(grid.edges.size())&&!foundStreet;++ei){
        const auto& ed=grid.edges[ei];
        if(ed.len<40.f) continue;
        for(float s=20.f;s<ed.len-20.f;s+=20.f){
            float ux,uz,uy;
            grid.edgePose(ei,s,1,2.5f,ux,uz,uy);
            const float dist=hypotf(ux-tx,uz-tz);
            if(dist>55.f&&dist<115.f&&!cityShelter(ux,uz)){
                cx=ux; cz=uz; cyaw=uy; foundStreet=true; break;
            }
        }
    }
    CHECK(foundStreet);
    r.placeAt(r.b[0],tx,tz,1.5707963f,0);
    r.placeAt(r.b[COP()],cx,cz,cyaw,0);
    CHECK(!r.patrolSeesPlayer(COP()));
    for(int i=0;i<180;++i){
        r.placeAt(r.b[0],tx,tz,1.5707963f,0);
        r.placeAt(r.b[COP()],cx,cz,cyaw,0);
        r.step(in);
    }
    CHECK(r.pursuit.sightLost&&r.pursuit.escape>.18f&&r.pursuit.escape<.35f);
    // Patrol enters direct line of sight -> contact regained, escape gauge drains.
    const float prevEsc=r.pursuit.escape;
    for(int i=0;i<30;++i){
        r.placeAt(r.b[0],tx,tz,1.5707963f,0);
        r.placeAt(r.b[COP()],tx-25.f,tz,1.5707963f,0);
        r.step(in);
    }
    CHECK(r.patrolSeesPlayer(COP())&&!r.pursuit.sightLost&&r.pursuit.escape<prevEsc-.08f);

    // A bike 20 m ahead only requires braking here if it is coming towards us.
    r.startMode(t,MODE_ROAM,2,0,0,77);
    r.enablePatrol();
    r.placeAt(r.b[0],0,70,0,35);
    r.placeAt(r.b[COP()],0,0,0,30);
    r.placeAt(r.b[1],0,20,0,30);
    CHECK(r.rival(COP()).throttle>.9f);
    r.b[1].yaw=3.14159265f;
    CHECK(r.rival(COP()).brake>.9f);
    r.b[1].x=4;
    CHECK(r.rival(COP()).throttle>.9f);
    for(int mode:{MODE_DRAG,MODE_DRIFT}){
        r.startMode(t,mode,1,0,0,9); r.enablePatrol();
        CHECK(r.b.size()==1&&r.pursuit.heat==0);
    }
}

// Riders side by side keep trading places: the names over their heads must not blink or jump for it.
static void nameTagTest(){
    NameTags tags;
    auto rider=[](int i,float far,float x){ return NameTags::In{i,far,x,400,120,40,0,true}; };
    int changes=0; size_t was=0; float y1=0;
    for(int f=0;f<240;f++){          // four of them, the two nearest swapping places and the last pushing in and out of the third slot
        const float w=f%2?.3f:-.3f;
        auto out=tags.layout({rider(1,20+w,900),rider(2,20-w,1030+w*10),rider(3,40+w,1400),rider(4,40-w,600)},f/60.f,false);
        if(f&&out.size()!=was) changes++; was=out.size();
        for(auto&q:out) if(q.i==2){ if(f) CHECK(std::fabs(q.y-y1)<1); y1=q.y; }
    }
    CHECK(changes==0&&was==3);
    for(int f=240;f<360;f++){          // one leaves for a single picture: nothing changes; for good: it fades out
        std::vector<NameTags::In> in={rider(1,20,900)}; NameTags::In q=rider(2,30,1300); q.room=f!=260&&f<300; in.push_back(q);
        float a=0; for(auto&o:tags.layout(in,f/60.f,false)) if(o.i==2) a=o.a;
        if(f>=250&&f<300) CHECK(a==1); if(f==325) CHECK(a>0&&a<1); if(f==359) CHECK(a==0);
    }
}

static void rivalTest(){
    Track t=road();
    Race r;
    r.playerTune.level[UP_NOS]=3;
    r.startMode(t,MODE_SPRINT,4,0,0,8,2400,220);
    r.prepareRivals(0);
    CHECK(!r.rivalSetup(1)&&r.b[1].tanks==1&&r.b[0].tanks==4);
    r.startMode(t,missionList()[size_t(missionIndex("m20"))].mode,8,0,0,8);
    r.prepareRivals(missionIndex("m20"));
    r.enablePatrol();
    CHECK(!r.rivalSetup(0)&&!r.rivalSetup(COP()));
    CHECK(r.rivalSetup(1)&&r.rivalSetup(4)&&r.b[1].tanks==3);
    CHECK(r.rivalSetup(1)->bike.power>bikeList()[r.b[1].bike].power);
    CHECK(r.rivalSetup(3)->bike.pull>bikeList()[r.b[3].bike].pull);
    CHECK(r.rivalSetup(4)->bike.agile>bikeList()[r.b[4].bike].agile);
    CHECK(r.b[0].tanks==4&&r.playerTune.level[UP_NOS]==3);
    r.startMode(t,MODE_DRAG,2,0,0,8);
    CHECK(!r.preparation&&r.b[1].tanks==1);
    r.prepareRivals(missionIndex("m07"));
    CHECK(r.b[1].tanks==2);
    r.clock=5;
    Body& diesel=r.b[1];
    diesel.speed=42;
    CHECK(r.rival(1).nitro);
    Car van{};
    van.x=diesel.x+25; van.z=diesel.z;
    r.car.push_back(van);
    CHECK(!r.rival(1).nitro);
    // A car 90 m ahead is outside the old NOS check but closes in 1.3 s.
    auto& traffic=r.car.front();
    traffic.x=diesel.x+90; traffic.v=28; traffic.yaw=-diesel.yaw;
    CHECK(!r.rival(1).nitro);
    traffic.z+=5;
    CHECK(r.rival(1).nitro);
    traffic.z=diesel.z; traffic.yaw=diesel.yaw;
    CHECK(r.rival(1).nitro);
    r.car.clear();
    r.step({});
    CHECK(diesel.tanks==1&&diesel.nitro>NITRO_T);
    diesel.nitro=0;
    CHECK(!r.rival(1).nitro);
    r.clock+=6;
    CHECK(r.rival(1).nitro);
    r.startMode(t,MODE_ROAM,2,0,0,8);
    r.prepareRivals(missionIndex("m20"));
    CHECK(!r.preparation&&!r.rival(1).nitro);
    const int edge=cityGrid().a8Edges.front();
    float x,z,yaw;
    cityGrid().edgePose(edge,410,1,7,x,z,yaw);
    r.placeAt(r.b[0],x-12,z,yaw,29);
    r.placeAt(r.b[1],x,z,yaw,30);
    r.rivalNav[1]={edge,1,410,7};
    r.clock=8;
    CHECK(!r.rival(1).nitro);
    r.b[1].tanks=0;
    CHECK(r.challengeOutrun(1)&&r.b[1].tanks==1);
    CHECK(r.rival(1).nitro);
}

static void signalTest(){
    const auto& grid=cityGrid();
    int junctions=0;
    for(size_t n=0;n<grid.nodes.size();++n){
        int axis[2]={-1,-1};
        for(int edge:grid.nodes[n].adj){
            const auto& e=grid.edges[edge];
            const int group=e.signalFor(e.b==int(n)?1:-1);
            if(group<0) continue;
            CHECK(e.zone==0&&group<8);
            axis[group%2]=group;
        }
        if(axis[0]<0&&axis[1]<0) continue;
        ++junctions;
        CHECK(axis[0]>=0&&axis[1]==axis[0]+1);
        int green=0,amber=0,clearance=0;
        for(int sec=0;sec<28;++sec){
            const int a=trafficLens(sec,axis[0]),b=trafficLens(sec,axis[1]);
            CHECK(a==0||b==0);
            green+=a==2; amber+=a==1; clearance+=a==0&&b==0;
        }
        CHECK(green==10&&amber==3&&clearance==2);
    }
    CHECK(junctions==9);
    CHECK(trafficLens(-1.f,0)==1&&trafficLens(-1.5f,0)==-1);
    Track t=road();
    Race r; r.startMode(t,MODE_ROAM,1,0,1,73);
    const auto& edge=grid.edges[2];
    auto& c=r.car[0];
    auto& nav=r.carNav[0];
    nav={2,1,edge.len-54.f,3.f};
    grid.edgePose(2,nav.pos,1,3,c.x,c.z,c.yaw);
    c.v=c.want=12; c.model=0;
    float x,z,yaw;
    grid.edgePose(2,20,1,3,x,z,yaw);
    r.placeAt(r.b[0],x,z,yaw,0);
    Input park; park.manual=true;
    const int group=edge.signalFor(1);
    CHECK(group>=0);
    r.t=float((42-7*(group/2)-14*(group%2))%28);
    CHECK(trafficLens(r.t,group)==0);
    for(int k=0;k<960;k++) r.step(park);
    const float gap=edge.len-nav.pos-carList()[0].len*.5f-SIGNAL_STOP;
    CHECK(gap>=0.f&&gap<1.6f&&c.v<.1f&&c.brake>.8f);
    r.t+=6.1f;
    CHECK(trafficLens(r.t,group)==2);
    for(int k=0;k<240;k++) r.step(park);
    CHECK(c.v>2.f&&nav.pos>edge.len-SIGNAL_STOP);
}

static void motorTest(){
    Track t=road();
    struct Sample { float blip, roll, coast, lean, first, sprint; };
    std::vector<Sample> samples(BIKES());
    for(int i=0;i<BIKES();++i){
        auto& m=samples[i];
        const auto& spec=bikeList()[i];
        const auto& e=engineSpec(spec.engine);
        CHECK(bikeRpm(i,0)==e.idle&&bikeRpm(i,1)==e.redline);
        Race r;
        auto reset=[&](float speed,int gear){
            r.mine=i;
            r.manualGear=gear!=1;
            r.startMode(t,MODE_ROAM,1,0,0,13);
            r.placeAt(r.b[0],CityGrid::DRAG_X0+100.f,CityGrid::DRAG_Z,1.5707963f,speed);
            r.b[0].gear=gear;
        };
        Input gas; gas.manual=true; gas.throttle=1;
        Input coast; coast.manual=true;
        Input clutch=gas; clutch.clutch=1;
        reset(0,1);
        int limitTick=0;
        float most=0;
        for(int j=1;j<=96;++j){
            r.step(clutch);
            if(j==12) m.blip=bikeRpm(i,r.b[0].rpm);
            if(!limitTick && r.b[0].rpm>=1.f) limitTick=j;
            most=std::max(most,bikeRpm(i,r.b[0].rpm));
        }
        // The needle climbs, it does not jump: a good third of a second from idle, then it trembles against the limiter.
        CHECK(limitTick>=24 && limitTick<=78 && m.blip<.80f*e.redline);
        CHECK(most>=e.redline && most<=1.016f*e.redline && r.b[0].rpm>.93f && fabsf(r.b[0].speed)<.1f);
        printf("Clutch %s limiter %.1f ms\n",spec.name.c_str(),1000.f*limitTick*DT);
        reset(0,1);
        Input partial=clutch;
        partial.throttle=0;
        for(int j=0;j<20;j++) r.step(partial);
        CHECK(fabsf(bikeRpm(i,r.b[0].rpm)-e.idle)<1);
        partial.throttle=.45f;
        for(int j=0;j<60;j++) r.step(partial);
        CHECK(r.b[0].rpm>.3f && r.b[0].rpm<.65f);
        reset(17,3);
        for(int j=0;j<96;j++) r.step(clutch);
        CHECK(r.b[0].rpm>=.93f && r.b[0].speed<=17.01f);
        for(int j=0;j<36;j++) r.step(gas);
        CHECK(r.b[0].rpm<.95f);
        reset(17,3);          // pulled without gas the engine does not race: it falls to its idle
        partial.throttle=0;
        const float pulled=r.b[0].rpm;
        for(int j=0;j<90;j++){ r.step(partial); CHECK(r.b[0].rpm<=std::max(pulled,.25f)); }
        CHECK(fabsf(bikeRpm(i,r.b[0].rpm)-e.idle)<60);
        reset(0,1);
        for(int j=1;j<=720;++j){
            r.step(gas);
            const float kmh=r.b[0].speed*3.6f;
            if(r.b[0].gear>1&&!m.first) m.first=kmh;
            if(kmh>=100&&!m.sprint) m.sprint=j*DT;
            if(m.sprint&&m.first) break;
        }
        CHECK(m.sprint>0&&m.first>0);
        const float v=80.f/3.6f;
        reset(v,3);
        for(int j=0;j<120;++j) r.step(gas);
        CHECK(r.b[0].gear==3);
        m.roll=(r.b[0].speed-v)*3.6f;
        reset(v,3);
        for(int j=0;j<120;++j) r.step(coast);
        m.coast=(v-r.b[0].speed)*3.6f;
        reset(v,3);
        Input turn=coast; turn.steer=1; turn.stick=true;
        for(int j=0;j<24;++j) r.step(turn);
        m.lean=fabsf(r.b[0].lean)*57.29578f;
        printf("MOTO %s | blip100ms %.0f rpm | auto 1-2 %.1f km/h | 0-100 %.2f s | 80 G3 +%.1f / -%.1f km/h in 1s | lean200ms %.1f deg\n",
               spec.name.c_str(),m.blip,m.first,m.sprint,m.roll,m.coast,m.lean);
    }
    const auto& sport=samples[1]; const auto& cruiser=samples[2];
    CHECK(sport.blip>2*cruiser.blip&&sport.first>1.5f*cruiser.first);
    CHECK(cruiser.roll>sport.roll&&cruiser.coast>sport.coast);
    CHECK(samples[4].lean>1.3f*cruiser.lean);
    CHECK(motorFeel(1).pullAt(.9f)>motorFeel(2).pullAt(.9f));
}

static void handlingTest(){
    Track t=road();
    for(int id=0;id<BIKES();id++){
        Race r; r.mine=id;
        const auto& spec=bikeList()[id];
        const auto& motor=motorFeel(spec.engine);
        auto reset=[&](float v,int gear){
            r.startMode(t,MODE_ROAM,1,0,0,13);
            r.placeAt(r.b[0],CityGrid::DRAG_X0+170.f,CityGrid::DRAG_Z,1.5707963f,v);
            r.b[0].gear=gear;
        };
        Input stick; stick.stick=stick.manual=true; stick.steer=1;
        Input neutral; neutral.manual=true;
        r.manualGear=true; reset(80.f/3.6f,3);
        for(int j=0;j<24;++j) r.step(stick);
        float entry=r.b[0].lean;
        Race counter=r;
        for(int j=0;j<18;++j) r.step(neutral);
        float exit=r.b[0].lean;
        stick.steer=-1;
        int n=0;
        while(counter.b[0].lean>0&&n<60){counter.step(stick);++n;}
        reset(50,5); stick.steer=.22f;
        for(int j=0;j<30;++j) r.step(stick);
        float fine=r.b[0].lean;
        r.manualGear=false;
        float start=spec.speedScale()*transmission(spec.engine).gear[2]*(motor.cruiseShift+.06f);
        reset(start,2);
        Input gas=neutral; gas.throttle=1;
        int shifts=0;
        for(int j=0;j<48;++j){
            int gear=r.b[0].gear;
            r.step(gas);
            if(r.b[0].gear!=gear) ++shifts;
        }
        // A 200 ms turn at 80 km/h, neutral for 150 ms or immediate
        // reversal, then fine lane correction at 180 km/h.
        CHECK(entry>.13f&&exit>=0&&exit<entry*.47f);
        CHECK(n<=19&&fine>.025f&&fine<.077f);
        CHECK(!shifts&&r.b[0].gear==2&&r.b[0].speed>start+1.6f);
        const float gain=(r.b[0].speed-start)*3.6f;
        const int tanks=r.b[0].tanks;
        Input stop=neutral; stop.frontBrake=1; stop.nitro=true;
        r.step(stop);
        CHECK(tanks>0&&r.b[0].tanks==tanks&&r.b[0].nitro==0);
        printf("%s | lean %.2f exit %.2f reverse %.0fms fine %.2f roll +%.2f km/h shifts %d\n",spec.name.c_str(),entry*57.3,exit*57.3,n*1000*DT,fine*57.3,gain,shifts);
    }
}

static void viewTest(){
    Body b{}; b.speed=35; b.lean=.35f; b.yaw=.20f;
    const float forward=chaseHeading(b,.20f,0.f);
    CHECK(forward>0&&forward<.10f);
    b.lean=-b.lean; b.yaw=-b.yaw;
    CHECK(fabsf(chaseHeading(b,-.20f,0.f)+forward)<.0001f);
    for(bool helmet:{false,true}){
        b.speed=0; b.nitro=0;
        const float slow=rideFov(b,helmet);
        b.speed=55;
        const float fast=rideFov(b,helmet);
        b.nitro=.1f;
        const float fade=rideFov(b,helmet);
        b.nitro=2;
        CHECK(slow<fast&&fast<fade&&fade<rideFov(b,helmet));
        b.speed=150;
        CHECK(rideFov(b,helmet)<100.f);
    }
    // S1.12: 3-speed FOV progression (50 / 140 / 240 km/h) & 1st-person horizon lift at speed.
    {
        const float spds[3]={50.f/3.6f, 140.f/3.6f, 240.f/3.6f};
        float chaseFov[3]{}, helmFov[3]{}, gaze[3]{};
        for(int k=0;k<3;++k){
            Body q{}; q.speed=spds[k]; q.throttle=.8f;
            chaseFov[k]=rideFov(q,false);
            helmFov[k]=rideFov(q,true);
            gaze[k]=eyesGazeDrop(q.speed);
        }
        CHECK(chaseFov[0]<chaseFov[1]&&chaseFov[1]<chaseFov[2]);
        CHECK(helmFov[0]<helmFov[1]&&helmFov[1]<helmFov[2]);
        CHECK(gaze[0]>gaze[1]&&gaze[1]>gaze[2]&&gaze[2]>=2.20f&&gaze[0]<=2.43f);
    }
    // S1.13: Rider posture IK (hands on grips, feet on pegs) & wheel contact on slopes / wheelie / stoppie across all bikes.
    for(int id=0;id<BIKES();++id){
        const Seat& st=bikeList()[id].seat;
        float3 J[15]{};
        seatJoints(st,J);
        for(int k=0;k<15;++k) CHECK(std::isfinite(J[k].x)&&std::isfinite(J[k].y)&&std::isfinite(J[k].z));
        // Hands stay locked to handlebar grips (within ~7 cm wrist offset); feet sit directly on pegs.
        for(int side=0;side<2;++side){
            const float sg=side?1.f:-1.f;
            const float3 grip=v3(sg*st.grip.x,st.grip.y,st.grip.z)*.01f;
            const float3 peg=v3(sg*st.peg.x,st.peg.y,st.peg.z)*.01f;
            CHECK(simd_distance(J[7+side],grip)<.08f);
            CHECK(simd_distance(J[13+side],peg)<.005f);
        }
    }
    // Wheel ground contact on flat, +10% uphill, and -10% downhill slopes, plus wheelie & stoppie pivot fidelity.
    const float fZ=0.72f, rZ=-0.72f, rad=0.31f;
    for(float grade:{0.f, .10f, -.10f}){
        Body q{}; q.speed=25.f; q.grade=grade; q.y=10.f;
        const BikePose bp=bikePose(q,true,false,rZ,rad,fZ,rad,0.f,0);
        const float4 fPatch=matrix_multiply(bp.stand,simd_make_float4(0,0,fZ,1));
        const float4 rPatch=matrix_multiply(bp.stand,simd_make_float4(0,0,rZ,1));
        const float fRoadY=10.f+fPatch.z*tanf(grade);
        const float rRoadY=10.f+rPatch.z*tanf(grade);
        CHECK(fabsf(fPatch.y-fRoadY)<.015f&&fabsf(rPatch.y-rRoadY)<.015f);
    }
    {
        // Wheelie: rear wheel contact stays planted on ground while front lifts cleanly.
        Body q{}; q.speed=25.f; q.pitch=-.35f; q.y=10.f;
        const BikePose bp=bikePose(q,true,false,rZ,rad,fZ,rad,0.f,0);
        const float4 fPatch=matrix_multiply(bp.body,simd_make_float4(0,0,fZ,1));
        const float4 rPatch=matrix_multiply(bp.body,simd_make_float4(0,0,rZ,1));
        CHECK(simd_distance(bp.front.columns[3],bp.stand.columns[3])>.05f&&simd_distance(bp.rear.columns[3],bp.stand.columns[3])==0&&fabsf(rPatch.y-10.f)<.025f&&fPatch.y>10.40f);
    }
    {
        // Stoppie: front wheel contact stays planted on ground while rear lifts cleanly.
        Body q{}; q.speed=18.f; q.pitch=.25f; q.y=10.f;
        const BikePose bp=bikePose(q,true,false,rZ,rad,fZ,rad,0.f,0);
        const float4 fPatch=matrix_multiply(bp.body,simd_make_float4(0,0,fZ,1));
        const float4 rPatch=matrix_multiply(bp.body,simd_make_float4(0,0,rZ,1));
        CHECK(simd_distance(bp.rear.columns[3],bp.stand.columns[3])>.02f&&simd_distance(bp.front.columns[3],bp.stand.columns[3])==0&&fabsf(fPatch.y-10.f)<.025f&&rPatch.y>10.25f);
    }
}

static void lookAroundTest(){
    LookAround a; for(int i=0;i<30;i++) a.step(1,-1,0,false,1/60.f);
    CHECK(a.yaw>1.3f&&a.yaw<1.5f&&a.lift>.7f);                                   // right stick: round to the right; pulled down: camera up
    const float kept=a.yaw; for(int i=0;i<300;i++) a.step(0,0,0,false,1/60.f);
    CHECK(a.yaw==kept);                                                          // standing still it stays where it was put
    for(int i=0;i<30;i++) a.step(0,0,20,false,1/60.f);
    CHECK(a.yaw==kept);                                                          // not at once when riding
    for(int i=0;i<240;i++) a.step(0,0,20,false,1/60.f);
    CHECK(a.yaw==0&&a.lift==0);                                                  // then home
    for(int i=0;i<600;i++) a.step(1,0,20,false,1/60.f);
    CHECK(fabsf(a.yaw)<=3.1416f);                                                // all the way round, as often as one likes
    for(int i=0;i<90;i++) a.step(1,0,20,true,1/60.f);
    CHECK(a.yaw==0&&a.head>1.6f&&a.head<1.8f);                                   // in the helmet only the head turns
    for(int i=0;i<90;i++) a.step(0,0,20,true,1/60.f);
    CHECK(fabsf(a.head)<.001f);
}
static void slipstreamTest(){
    Track t=road();
    Input coast; coast.manual=true;
    for(bool bike:{false,true}) for(float speed:{0.f,2.f,25.f}){
        Race r;
        r.startMode(t,MODE_DRAG,bike?2:1,0,0,13);
        auto& me=r.b[0];
        me.x=CityGrid::DRAG_X0+120.f; me.speed=35; me.gear=4; me.tanks=0;
        if(bike) r.placeAt(r.b[1],me.x+15,me.z,me.yaw,speed);
        else {
            auto& c=r.car.emplace_back();
            c.x=me.x+15; c.z=me.z; c.yaw=me.yaw; c.way=1; c.v=c.want=speed;
        }
        r.step(coast);
        CHECK((r.slipT>0)==(speed==25.f));
        CHECK((r.nosCharge>0)==(speed==25.f));
    }
}

static void passTest(){
    Track t=road();
    Race r;
    r.startMode(t,MODE_DRAG,1,0,0,13);
    Body& me=r.b[0];
    me.x=CityGrid::DRAG_X0+120.f;
    me.gear=4;
    me.tanks=0;
    Input coast; coast.manual=true;
    auto drive=[&](int steps){
        for(int i=0;i<steps;i++){
            me.speed=40.f;
            r.step(coast);
        }
    };
    auto traffic=[&](float side,int way=1){
        r.car.push_back({});
        Car& c=r.car.back();
        c.model=0;
        c.way=way;
        c.yaw=way*1.5707963f;
        c.x=me.x+5.f;
        c.z=me.z+side;
        c.v=c.want=6.f;
    };
    const float close=carList()[0].wid*.5f+1.f;
    traffic(close);
    drive(15);
    CHECK(r.nearMisses==0); // still alongside
    drive(25);
    CHECK(r.nearMisses==1&&r.passChain==1&&r.nosMultiplier()==1);
    const float first=r.nosCharge;
    CHECK(first>=24&&first<25);
    traffic(-close,-1);
    drive(40);
    CHECK(r.passChain==2&&r.nosMultiplier()==1.25f&&r.nosCharge>=first+42.49f);
    for(int i=0;i<4;i++){ traffic(close); drive(40); }
    CHECK(r.nearMisses==6&&r.passChain==6&&r.nosMultiplier()==2);
    CHECK(me.tanks==1&&r.nosCharge<=100.f);
    // Max turbo and crew bonuses can take a full gauge above 200%.
    r.playerCrew=CREW_APEX;
    r.playerTune.level[UP_NOS]=3;
    me.tanks=3; r.nosCharge=99.8f;
    traffic(-close,-1);
    drive(40);
    CHECK(me.tanks==4&&r.nosCharge==100.f);
    drive(365);
    CHECK(r.passChain==0&&r.passTime==0&&r.nearMisses==7);
    traffic(close+4);
    drive(40);
    CHECK(r.nearMisses==7);
    traffic(close);
    drive(40);
    CHECK(r.passChain==1);
    traffic(close);
    drive(12);
    r.car.back().z=me.z;
    drive(1);
    CHECK(!r.passChain&&r.nearMisses==8&&r.car.back().hurt>0);
    r.startMode(t,MODE_DRAG,1,0,0,13);
    CHECK(!r.nearMisses&&!r.passChain&&!r.passTime);
}

// On the keyboard the throttle is flat out or shut. Holding it through a bend
// must not swing the tail out: fast and leaned over it creeps out by a hair. The rear brake and the drift contests still slide.
static void gripTest(){
    Track t=road();
    t.def=trackList()[1]; t.def.half=200; t.def.wet=0;
    for(int id=0;id<BIKES();++id){
        auto slip=[&](int mode,float kmh,bool rearBrake){
            Race r; r.mine=id;
            r.startMode(t,mode,1,0,0,13,10000,1600);
            r.place(r.b[0],1600,0,kmh/3.6f);
            r.b[0].gear=kmh>150?5:kmh>90?4:3;
            Input in; in.manual=true; in.steer=1;
            if(rearBrake) in.rearBrake=1; else in.throttle=1;
            float most=0;
            for(int j=0;j<100;++j){ r.step(in); most=std::max(most,fabsf(r.driftAngle)*57.2958f); }
            CHECK(r.b[0].state==RIDING&&r.b[0].off==0&&(mode==MODE_DRIFT||rearBrake||kmh<100||(r.driftChain==0&&!r.sliding())));
            return most;
        };
        const float town=slip(MODE_ROAM,60,false), quick=slip(MODE_ROAM,120,false), fast=slip(MODE_ROAM,180,false);
        const float brake=slip(MODE_ROAM,80,true), contest=slip(MODE_DRIFT,80,false);
        printf("GRIP %s | gas in a bend: 60 km/h %.1f deg, 120 %.1f, 180 %.1f | rear brake %.1f | drift contest %.1f\n",
               bikeList()[id].name.c_str(),town,quick,fast,brake,contest);
        CHECK(town<6.5f&&quick>2.f&&quick<4.8f&&fast>2.f&&fast<4.8f);
        CHECK(brake>8.f&&contest>8.f);
    }
}

// Full gas only makes the front of an ordinary bike light; the supermoto comes up in the first three gears when it is snapped open, now and then and never high, and stops at 200.
// The clutch is what makes a wheelie, on every bike.
static void wheelieTest(){
    Track t=road();
    t.def=trackList()[1]; t.def.half=60; t.def.wet=0;
    auto& slot=const_cast<BikeSpec&>(bikeList()[4]); const BikeSpec stock=slot;      // tried in the place of a bike of the list
    auto launch=[&](int id,float kmh,float&most){
        Race r; r.mine=id; r.startMode(t,MODE_ROAM,1,0,0,13);
        r.place(r.b[0],500,0,kmh/3.6f); r.b[0].gear=kmh>40?2:1;
        Input gas; gas.manual=true; float peak=0;
        for(int j=0;j<30;++j) r.step(gas);
        gas.throttle=1;
        for(int j=0;j<120*30;++j){ r.step(gas); peak=std::max(peak,r.wheelie*57.2958f); most=std::max(most,r.b[0].speed*3.6f); CHECK(r.b[0].state==RIDING); }
        return peak;
    };
    float v=0;
    for(int id=0;id<BIKES();++id){
        const float start=launch(id,0,v), roll=launch(id,50,v);
        printf("WHEELIE %s | full gas from rest %.1f deg, from 50 km/h %.1f deg\n",bikeList()[id].name.c_str(),start,roll);
        if(bikeList()[id].pop<=0) CHECK(start<9.f&&roll<9.f);
        // Pulled with the gas open, the clutch lets the engine climb to its limiter; let go, even after two tenths of a second, the front comes up. Without gas nothing happens.
        auto kick=[&](float kmh,int gear,int ticks,float gas){
            Race r; r.mine=id; r.startMode(t,MODE_ROAM,1,0,0,13); r.manualGear=true; r.place(r.b[0],500,0,kmh/3.6f); r.b[0].gear=gear;
            Input in; in.manual=true; in.throttle=gas; for(int j=0;j<20;++j) r.step(in);
            const float before=r.b[0].rpm; in.clutch=1; for(int j=0;j<ticks;++j) r.step(in);
            if(gas<=0) CHECK(r.b[0].rpm<=before+.01f); else CHECK(r.b[0].rpm>(ticks<30?before+.08f:.94f));
            in.clutch=0; float peak=0; for(int j=0;j<240;++j){ r.step(in); peak=std::max(peak,r.wheelie*57.2958f); } return peak;
        };
        const float tap=kick(50,2,24,1), full=kick(60,2,48,1), alone=kick(50,2,25,0), fourth=kick(110,4,40,1);
        printf("CLUTCH %s | short tap %.0f deg, held %.0f, without gas %.0f, in fourth %.0f\n",bikeList()[id].name.c_str(),tap,full,alone,fourth);
        CHECK(tap>((bikeList()[id].model==2||bikeList()[id].model==6)?6:20)&&full>15&&full<38&&alone==0&&fourth>2&&fourth<full);
        Race r; r.mine=id; r.startMode(t,MODE_ROAM,1,0,0,13); r.place(r.b[0],500,0,12); r.b[0].tanks=1; Input in; in.manual=true; in.throttle=1; in.nitro=true;
        for(int j=0;j<300;++j){ r.step(in); CHECK(r.wheelie<(bikeList()[id].pop>0?.34f:.18f)); }
    }
    BikeSpec moto=supermotoRide(); moto.id=stock.id; moto.name=stock.name; moto.seat=stock.seat; slot=moto;
    float top=0, tuned=0; const float start=launch(4,0,top), roll=launch(4,50,top), quick=launch(4,80,top);
    { Race r; r.mine=4; for(int p=0;p<UP_COUNT;p++) r.playerTune.level[p]=3; r.playerTune.gearRatio=1; r.startMode(t,MODE_ROAM,1,0,0,13); r.place(r.b[0],500,0,40);
      Input gas; gas.manual=true; gas.throttle=1; for(int j=0;j<120*25;++j){ r.step(gas); tuned=std::max(tuned,r.b[0].speed*3.6f); } }
    int lifts=0;
    { // gas on and off for half a minute: not one long wheelie
      Race r; r.mine=4; r.startMode(t,MODE_ROAM,1,0,0,13); r.place(r.b[0],500,0,50/3.6f); r.b[0].gear=2;
      Input in; in.manual=true; bool up=false; float time=0;
      for(int j=0;j<120*30;++j){ in.throttle=j%240>=120; r.b[0].speed=std::min(r.b[0].speed,60/3.6f); r.step(in); const bool now=r.wheelie>.2f; lifts+=now&&!up; up=now; time+=now*DT; }
      printf("SUPERMOTO gas on and off 15 times in town: %d wheelies, wheel up %.1f s of 30\n",lifts,time); CHECK(lifts>=2&&lifts<=6&&time<11); }
    const BikeBench n=benchBike(4,Tuning{});
    printf("SUPERMOTO | from rest %.1f deg, 50 km/h %.1f, 80 km/h %.1f | top %.0f km/h, card %.0f, fully tuned %.0f | 0-100 %.2f s\n",start,roll,quick,top,n.topKmh,tuned,n.sprint0100);
    slot=stock;
    CHECK(start>10&&start<20&&roll>12&&roll<20&&quick>12&&quick<20);
    CHECK(top>165&&top<=200.5f&&tuned>190&&tuned<=200.5f&&fabsf(n.topKmh-top)<4);
}

static void countersteerTest(){
    Track t=road();
    t.def=trackList()[1]; t.def.half=60; t.def.wet=0;
    for(int id=0;id<BIKES();++id) for(float side:{1.f,-1.f}){
        Race r; r.mine=id; r.manualGear=true;
        r.startMode(t,MODE_DRIFT,1,0,0,13,10000,1600);
        r.place(r.b[0],1600,0,28);
        r.b[0].gear=3;
        Input turn; turn.stick=turn.manual=true; turn.steer=.96f*side; turn.rearBrake=1;
        auto ride=[](Race& x,Input input,int frames){
            for(int j=0;j<frames;++j) x.step(input);
        };
        ride(r,turn,48);
        CHECK(side*r.driftAngle>.15f&&!r.controlledDrift());
        Race full=r, keys=r, neutral=r;
        Input exit; exit.stick=exit.manual=true; exit.throttle=.72f;
        ride(neutral,exit,36);
        exit.steer=-side;
        ride(full,exit,36);
        CHECK(side*full.b[0].lean<0&&!full.controlledDrift());
        turn.stick=false; turn.steer=-side;
        ride(keys,turn,30);
        CHECK(keys.controlledDrift()&&side*keys.driftAngle>.1f);
        exit.steer=-.36f*side;
        ride(r,exit,36);
        CHECK(side*r.driftAngle>.08f&&r.controlledDrift());
        CHECK(r.driftChain>neutral.driftChain&&r.driftChain>full.driftChain);
        ride(r,exit,84);
        CHECK(r.controlledDrift()&&side*r.b[0].lean>.15f);
        CHECK(r.driftAngle*side>.08f&&fabsf(r.driftAngle)<.30f);
        printf("DRIFT %s side %.0f: %.1f deg slip, %.1f deg lean, %.0f points\n",
               bikeList()[id].name.c_str(),side,r.driftAngle*57.3f,r.b[0].lean*57.3f,r.driftChain);
        Race reset=r;
        exit.reset=true; reset.step(exit);
        CHECK(!reset.controlledDrift()&&reset.driftChain==0&&reset.driftAngle==0);
        exit.reset=false; exit.steer=exit.throttle=0;
        ride(r,exit,220);
        CHECK(!r.controlledDrift()&&r.driftChain==0&&r.driftScore>0);
    }
}

static void stuntTest(){
    Track t=road();
    t.def=trackList()[1]; t.def.wet=0;
    std::vector<float> peaks(BIKES());
    for(int id=0;id<BIKES();++id){
        Race r; r.mine=id; r.manualGear=true;
        auto reset=[&](float v,int gear){
            r.startMode(t,MODE_SPRINT,1,0,0,13,2200,1600);
            r.place(r.b[0],1600,0,v);
            r.b[0].gear=gear;
        };
        auto step=[&](Input input){
            const float prev=r.b[0].pitch;
            r.step(input);
            CHECK(std::isfinite(r.b[0].pitch)&&fabsf(r.b[0].pitch-prev)<.04f);
            CHECK(r.wheelie>=0&&r.wheelie<=Race::frontLift.limit);
            CHECK(r.stoppie>=0&&r.stoppie<=(input.weight>0?Race::noseZone.limit:Race::rearLift.limit));
        };
        auto kick=[&](){
            reset(16,2);
            float peak=0;
            Input gas; gas.manual=true; gas.throttle=1;
            for(int j=0;j<140;++j){
                gas.clutch=j>=20&&j<56?1.f:0.f;
                step(gas);
                peak=std::max(peak,r.wheelie);
            }
            return peak;
        };
        const float peak=kick();
        CHECK(peak>(bikeList()[id].model==6?.27f:.34f)&&peak<.62f);
        peaks[id]=peak;
        Race release=r;
        Input rear; rear.manual=true; rear.rearBrake=1;
        Input neutral; neutral.manual=true;
        for(int j=0;j<30;++j){ step(rear); release.step(neutral); }
        CHECK(r.wheelie<release.wheelie-.035f);
        for(int j=0;j<72;++j) step(rear);
        CHECK(!r.balanced()&&r.wheelie==0);
        CHECK(std::any_of(r.events.begin(),r.events.end(),[](const Event& ev){ return ev.kind==LAND&&ev.rider==0; }));
        r.playerTune.swingarm=2;
        const float extended=kick();
        CHECK(extended<peak-.03f);
        r.playerTune.swingarm=0;
        reset(40,4);
        Input brake=neutral; brake.frontBrake=1;
        float stop=0;
        bool held=false;
        for(int j=0;j<170;++j){
            if(j==78) brake.frontBrake=.86f; // ease pressure once the rear rises
            const float previousStyle=r.styleScore, previousNos=r.nosCharge;
            step(brake);
            if(r.balanced()){
                CHECK(fabsf(r.styleScore-previousStyle-63.f*DT)<.001f);
                CHECK(fabsf(r.nosCharge-previousNos-11.25f*DT)<.001f);
            }
            stop=std::max(stop,r.stoppie);
            held|=r.balanced();
        }
        printf("STUNT %s peak %.1f extended %.1f stop %.1f steady %d\n",bikeList()[id].name.c_str(),peak*57.3,extended*57.3,stop*57.3,int(held));
        // Seated, the front brake only makes the rear light, and the long heavy ones keep it down. With his weight over the bars it comes right up.
        const bool heavy=bikeList()[id].model==2||bikeList()[id].model==6;
        CHECK(stop<.30f&&(heavy||stop>.10f));
        auto brakeAt=[&](float weight){
            reset(30,3); Input in; in.manual=true; in.weight=weight; for(int j=0;j<50;++j) step(in);
            in.frontBrake=1; float most=0; for(int j=0;j<220;++j){ step(in); most=std::max(most,r.stoppie); held|=r.balanced(); } return most;
        };
        const float onNose=brakeAt(1), onTail=brakeAt(-1);
        printf("  front brake: weight forward %.1f, back %.1f\n",onNose*57.3,onTail*57.3);
        CHECK(onNose>.5f&&onNose<Race::noseZone.limit+.001f&&held&&onTail<.07f);
        for(int j=0;j<100;++j) step(neutral);
        CHECK(!r.balanced()&&r.stoppie==0&&fabsf(r.b[0].pitch)<.02f);
        reset(40,4);
        brake.frontBrake=brake.rearBrake=1;
        for(int j=0;j<60;++j) step(brake);
        CHECK(r.stoppie==0&&!r.balanced());
    }
    CHECK(peaks[1]>peaks[2]+.04f);
}

// Slow riding: each figure comes only when its controls are held, can be steered, and lets go by itself.
static void slowStuntTest(){
    Track t=road(); t.def=trackList()[1]; t.def.wet=0; t.def.half=45;
    for(int id=0;id<BIKES();++id){
        Race r; r.mine=id; float turned=0;
        auto reset=[&](float v,int gear){ r.startMode(t,MODE_ROAM,1,0,0,13,2200,1600); r.place(r.b[0],1600,0,v); r.b[0].gear=gear; r.clock=5; turned=0; };
        auto ride=[&](float secs,Input in,bool smooth=true){
            in.manual=true;
            for(int j=0;j<int(secs*120);++j){
                const float yaw=r.b[0].yaw, pitch=r.b[0].pitch;
                r.events.clear(); r.step(in); turned+=remainderf(r.b[0].yaw-yaw,6.2831853f);
                CHECK(r.b[0].state==RIDING&&std::isfinite(r.b[0].speed));
                if(smooth) CHECK(fabsf(r.b[0].pitch-pitch)<.04f);
            }
        };
        Input gas; gas.throttle=1; Input none;
        Input kick=gas; kick.clutch=1;

        // The rear brake holds a wheelie at walking pace: higher than it ever goes by itself, slow, and turning.
        reset(8,1); ride(.15f,gas); ride(.35f,kick); ride(.55f,gas);
        CHECK(r.trick()==TRICK_WHEELIE&&r.slowLift==0);
        Input hold=gas; hold.rearBrake=1; ride(4,hold);
        CHECK(r.trick()==TRICK_SLOW_WHEELIE&&r.balanced()&&r.wheelie>.72f&&r.wheelie<Race::slowZone.warning);
        CHECK(r.b[0].speed>4.5f&&r.b[0].speed<7.5f);
        const float high=r.wheelie;
        Input half=hold; half.throttle=.45f; ride(1.5f,half);
        CHECK(r.wheelie<high-.08f&&r.trick()==TRICK_SLOW_WHEELIE);          // less gas, a lower wheel
        turned=0; Input bend=hold; bend.steer=1; ride(4,bend);
        CHECK(turned>3.1f&&r.trick()==TRICK_SLOW_WHEELIE);
        ride(1.6f,none); CHECK(r.wheelie==0&&r.trick()==TRICK_NONE);
        reset(8,1); ride(2,hold); CHECK(r.wheelie<.05f&&r.slowLift==0);          // without the clutch kick it stays a rear brake

        // Front brake with the clutch in: the rear rises and stays up while the bike rolls, and the bars swing it round.
        reset(13,2); Input nose; nose.frontBrake=1; nose.clutch=1; ride(1.6f,nose);
        CHECK(r.trick()==TRICK_STOPPIE&&r.balanced()&&r.stoppie>.56f&&r.stoppie<Race::noseZone.warning&&r.b[0].speed>4.5f);
        const float x=r.b[0].x, z=r.b[0].z; ride(1,nose);
        CHECK(hypotf(r.b[0].x-x,r.b[0].z-z)>3.5f&&r.stoppie>.55f);
        turned=0; Input swing=nose; swing.steer=-1; ride(3,swing);
        CHECK(turned<-1.f&&r.b[0].speed>=0); ride(1.5f,nose);
        CHECK(r.stoppie==0&&fabsf(r.b[0].speed)<.1f);
        reset(13,2); Input brake; brake.frontBrake=1; ride(1.5f,brake); CHECK(r.noseLift==0&&r.stoppie<=Race::rearLift.limit);

        // A burnout with the bars turned goes round its front wheel without leaving the spot.
        reset(0,1); Input burn=gas; burn.frontBrake=1; burn.clutch=1; ride(.6f,burn); burn.clutch=0; ride(1,burn);
        CHECK(r.trick()==TRICK_BURNOUT&&fabsf(turned)<.01f);
        burn.steer=1; const float bx=r.b[0].x, bz=r.b[0].z; ride(4,burn);
        CHECK(r.trick()==TRICK_SPIN&&r.spin>2&&turned>7&&hypotf(r.b[0].x-bx,r.b[0].z-bz)<1.6f);
        Input away=gas; away.steer=1; ride(1.5f,away); CHECK(r.trick()==TRICK_CIRCLE);

        // A clutch kick while leaned into a slow bend: the rear slides round for as long as gas and bars ask for it, both ways.
        reset(8,1); Input lean=gas; lean.steer=-1; ride(.3f,lean); CHECK(r.circle==0);
        Input loose=lean; loose.clutch=1; ride(.3f,loose); ride(1,lean); turned=0; ride(4,lean);
        CHECK(r.trick()==TRICK_CIRCLE&&turned<-5.5f&&r.driftAngle<-.45f&&r.b[0].speed<9&&r.wheelie<.1f&&r.driftChain==0);
        Input other=gas; other.steer=1; ride(1.2f,other); CHECK(r.trick()==TRICK_CIRCLE&&r.driftAngle>.4f);
        ride(1,none); CHECK(r.trick()==TRICK_NONE&&fabsf(r.driftAngle)<.05f);

        // An ordinary bend under power starts none of it.
        reset(20,3); Input hard=gas; hard.steer=1; ride(1.5f,hard); CHECK(r.circle==0&&r.spin==0&&r.slowLift==0&&r.noseLift==0);
        printf("SLOW %s wheelie %.0f deg\n",bikeList()[id].name.c_str(),high*57.3f);
    }
}

// The rider's weight and the springs: what he does with his body decides which wheel comes up, and the bike settles under every load.
static void riderWeightTest(){
    Track t=road(); t.def=trackList()[1]; t.def.half=60; t.def.wet=0;
    for(int id=0;id<BIKES();++id){
        const bool heavy=bikeList()[id].model==2||bikeList()[id].model==6;
        Race r; r.mine=id; float up=0, nose=0, slip=0, dive=0, squat=0, rise=0;
        auto reset=[&](float kmh,int gear){ r.manualGear=true; r.startMode(t,MODE_ROAM,1,0,0,13,2200,1600); r.place(r.b[0],1600,0,kmh/3.6f); r.b[0].gear=gear; r.clock=5; };
        auto go=[&](float secs,Input in){ in.manual=true; up=nose=slip=dive=squat=rise=0;
            for(int j=0;j<int(secs*120);++j){ r.events.clear(); r.step(in); CHECK(r.b[0].state==RIDING&&std::isfinite(r.fork)&&std::isfinite(r.shock)&&fabsf(r.shift)<=1);
                up=std::max(up,r.wheelie); nose=std::max(nose,r.stoppie); slip=std::max(slip,fabsf(r.driftAngle)); dive=std::max(dive,r.fork); squat=std::max(squat,r.shock); rise=std::min(rise,r.fork); } };
        Input none, gas; gas.throttle=1; Input back=gas; back.weight=-1; Input fwd=gas; fwd.weight=1;

        // He needs a moment to move, and goes back to his seat by himself. Without gas his weight lifts nothing.
        reset(40,1); Input lean; lean.weight=-1; go(.05f,lean); CHECK(r.shift<-.02f&&r.shift>-.5f); go(1,lean); CHECK(r.shift<-.97f&&up<.03f); go(1,none); CHECK(fabsf(r.shift)<.03f);
        // First gear, full gas: seated the front wheel gets light, back over the tail it comes up and stays up, forward it stays on the road.
        reset(40,1); go(3,gas); const float seated=up; reset(heavy?10:40,1); go(3,back); const float hung=up; reset(40,1); go(.4f,lean=Input{}); Input ahead; ahead.weight=1; go(.5f,ahead); go(3,fwd); const float over=up;
        CHECK(over<.03f&&hung>2*seated&&hung>(heavy?.20f:.55f));
        // A wheelie comes down when he goes forward, sooner than when he only stays.
        if(!heavy){ reset(40,1); go(1.2f,back); CHECK(r.wheelie>.3f); Race stays=r; Input sit=gas; sit.manual=true; fwd.manual=true; for(int j=0;j<84;++j){ r.step(fwd); stays.step(sit); } CHECK(r.wheelie<stays.wheelie-.05f); }

        // On the front wheel until the bike stands, the lever still held: the rear comes down before anything else, and the bike never goes over.
        for(float kmh:{24.f,30.f,45.f,60.f,100.f}){ reset(kmh,3); ahead.frontBrake=1; go(.1f,ahead); float top=nose; for(int j=0;j<20*120;++j){ ahead.manual=true; r.step(ahead); top=std::max(top,r.stoppie); CHECK(r.stoppie<.1f||r.b[0].speed>-.3f); }
            CHECK(top<Race::noseZone.limit&&r.stoppie==0); if(kmh>35) CHECK(top>.5f); }

        // Springs: the front sinks under the brake and comes back without bouncing for long; the back sinks under the gas.
        reset(90,3); go(1,none); Input stop; stop.frontBrake=.8f; go(.8f,stop); const float sunk=dive; go(.4f,stop); CHECK(sunk>.030f&&r.loadF>1.3f&&r.loadR<.7f);
        go(1.5f,none); CHECK(fabsf(r.fork)<.012f&&fabsf(r.shock)<.012f);
        reset(30,1); go(1,gas); CHECK(squat>.008f&&rise<-.008f&&r.loadR>1.1f);

        // Burnout: the brake let go, the tyre spins on and pushes the bike, the tail looks for its line, then it grips and the bike runs straight.
        reset(0,1); Input burn=gas; burn.frontBrake=1; burn.clutch=1; go(.7f,burn); burn.clutch=0; go(1.8f,burn); CHECK(r.burnout>.6f&&fabsf(r.b[0].speed)<1);
        go(1,gas); CHECK(r.burnout>.25f&&r.b[0].speed>3&&r.b[0].speed<8&&up<.05f); const float early=slip; go(3,gas); CHECK(r.burnout==0&&std::max(slip,early)>.07f&&std::max(slip,early)<.30f); go(1,gas); CHECK(fabsf(r.driftAngle)<.03f);

        // The pedal locks the rear wheel in a bend: the tail comes round, and comes back in its own time.
        reset(60,3); Input skid; skid.rearBrake=1; skid.steer=1; go(1,skid); const float far=slip; CHECK(far>.25f&&far<.55f);
        Input out; out.steer=.5f; go(.2f,out); CHECK(fabsf(r.driftAngle)>.06f); go(1.6f,out); CHECK(fabsf(r.driftAngle)<.08f);
        printf("WEIGHT %s | wheel up seated %.0f, back %.0f, forward %.0f deg | fork sinks %.0f mm | slide with the pedal %.0f deg\n",bikeList()[id].name.c_str(),seated*57.3f,hung*57.3f,over*57.3f,sunk*1000,far*57.3f);
    }
}

static void tireTest(){
    // Deterministic flat pad derived from road() so cornering stays strictly on
    // asphalt (off == 0) while keeping rider, gear, speed, steer, tire temp and
    // all other parts constant across tire levels 0..3 on dry and wet surfaces.
    constexpr float temp=65.f, entryV=25.f, brakeV=100.f/3.6f;
    struct Sample { float lean, radius, stop, drift; };
    Sample res[2][7][4]{};
    const float wets[2]={0.f, .90f};
    for(int w=0;w<2;++w){
        Track pad=road();
        pad.def=trackList()[1]; pad.def.half=200.f; pad.def.wet=wets[w];
        Track straight=road();
        straight.def.wet=wets[w];
        Track driftPad=road();
        driftPad.def=trackList()[1]; driftPad.def.half=60.f; driftPad.def.wet=wets[w];
        for(int id=0;id<BIKES();++id){
            for(int lv=0;lv<4;++lv){
                // 1. Steady-state cornering: lean angle and turning radius at 90 km/h
                Race r; r.mine=id; r.manualGear=true;
                r.playerTune.level[UP_TIRES]=lv;
                r.startMode(pad,MODE_ROAM,1,0,0,13);
                r.place(r.b[0],1600,0,entryV);
                r.b[0].gear=3;
                Input turn; turn.manual=true; turn.stick=true; turn.steer=1.f;
                float yawRate=0;
                for(int j=0;j<120;++j){
                    r.b[0].speed=entryV;
                    r.tireTemp=temp;
                    const float prevYaw=r.b[0].yaw;
                    r.step(turn);
                    CHECK(r.b[0].off==0.f);
                    yawRate=fabsf(remainderf(r.b[0].yaw-prevYaw,6.2831853f))/DT;
                }
                res[w][id][lv].lean=fabsf(r.b[0].lean)*57.29578f;
                res[w][id][lv].radius=entryV/std::max(yawRate,1e-4f);

                // 2. Straight-line 100 -> 0 km/h braking distance
                Race br; br.mine=id; br.manualGear=true;
                br.playerTune.level[UP_TIRES]=lv;
                br.startMode(straight,MODE_ROAM,1,0,0,13);
                const float x0=CityGrid::DRAG_X0+170.f;
                br.placeAt(br.b[0],x0,CityGrid::DRAG_Z,1.5707963f,brakeV);
                br.b[0].gear=3;
                Input stopIn; stopIn.manual=true; stopIn.brake=1.f;
                for(int j=0;j<1200&&br.b[0].speed>.01f;++j){
                    br.tireTemp=temp;
                    br.step(stopIn);
                }
                CHECK(br.b[0].speed<=.01f);
                res[w][id][lv].stop=br.b[0].x-x0;

                // 3. Controlled drift check: no free drift score from stickier tires
                Race dr; dr.mine=id; dr.manualGear=true;
                dr.playerTune.level[UP_TIRES]=lv;
                dr.startMode(driftPad,MODE_DRIFT,1,0,0,13,10000,1600);
                dr.place(dr.b[0],1600,0,28.f);
                dr.b[0].gear=3;
                Input entry; entry.stick=entry.manual=true; entry.steer=.96f; entry.rearBrake=1.f;
                for(int j=0;j<48;++j){ dr.tireTemp=temp; dr.step(entry); }
                Input hold; hold.stick=hold.manual=true; hold.throttle=.72f; hold.steer=-.36f;
                for(int j=0;j<120;++j){ dr.tireTemp=temp; dr.step(hold); }
                CHECK(dr.controlledDrift()&&dr.driftAngle>.08f&&dr.driftChain>500.f);
                res[w][id][lv].drift=dr.driftChain;
            }
            printf("TIRES %-3s %-13s | L0 %4.1fd %4.1fm %4.2fm %4.0fpt | L1 %4.1fd %4.1fm %4.2fm %4.0fpt | L2 %4.1fd %4.1fm %4.2fm %4.0fpt | L3 %4.1fd %4.1fm %4.2fm %4.0fpt\n",
                   w?"WET":"DRY",bikeList()[id].name.c_str(),
                   res[w][id][0].lean,res[w][id][0].radius,res[w][id][0].stop,res[w][id][0].drift,
                   res[w][id][1].lean,res[w][id][1].radius,res[w][id][1].stop,res[w][id][1].drift,
                   res[w][id][2].lean,res[w][id][2].radius,res[w][id][2].stop,res[w][id][2].drift,
                   res[w][id][3].lean,res[w][id][3].radius,res[w][id][3].stop,res[w][id][3].drift);
        }
    }
    for(int w=0;w<2;++w){
        for(int id=0;id<BIKES();++id){
            for(int lv=1;lv<4;++lv){
                // Every tire stage must add perceptible cornering grip and braking traction.
                CHECK(res[w][id][lv].lean>res[w][id][lv-1].lean+1.4f);
                CHECK(res[w][id][lv].radius<res[w][id][lv-1].radius*.94f);
                CHECK(res[w][id][lv].stop<res[w][id][lv-1].stop-.45f);
                // Stickier tires must not award free Drift points.
                CHECK(res[w][id][lv].drift<=res[w][id][0].drift*1.01f);
            }
        }
        // Preserve per-bike handling & braking hierarchy at every tire stage.
        for(int lv=0;lv<4;++lv){
            CHECK(res[w][4][lv].radius<res[w][1][lv].radius&&
                  res[w][1][lv].radius<res[w][0][lv].radius&&
                  res[w][0][lv].radius<res[w][3][lv].radius&&
                  res[w][3][lv].radius<res[w][2][lv].radius);
            CHECK(res[w][1][lv].stop<res[w][0][lv].stop&&
                  res[w][0][lv].stop<res[w][2][lv].stop);
        }
    }
    // Wet surface must visibly reduce both cornering grip and braking deceleration.
    for(int id=0;id<BIKES();++id) for(int lv=0;lv<4;++lv){
        CHECK(res[1][id][lv].lean<res[0][id][lv].lean-2.5f);
        CHECK(res[1][id][lv].radius>res[0][id][lv].radius*1.15f);
        CHECK(res[1][id][lv].stop>res[0][id][lv].stop+3.0f);
    }
    // Even on the highest-lean bike (Nineteen 500) with maximum suspension
    // stiffness, the 1.18 rad cap must not merge tire stages 2 and 3.
    {
        Track pad=road(); pad.def=trackList()[1]; pad.def.half=200.f; pad.def.wet=0.f;
        float r2=0, r3=0;
        for(int lv:{2,3}){
            Race r; r.mine=4; r.manualGear=true;
            r.playerTune.level[UP_TIRES]=lv; r.playerTune.suspStiff=1.f;
            r.startMode(pad,MODE_ROAM,1,0,0,13);
            r.place(r.b[0],1600,0,entryV); r.b[0].gear=3;
            Input turn; turn.manual=true; turn.stick=true; turn.steer=1.f;
            float yawRate=0;
            for(int j=0;j<120;++j){
                r.b[0].speed=entryV; r.tireTemp=temp;
                const float prevYaw=r.b[0].yaw;
                r.step(turn);
                yawRate=fabsf(remainderf(r.b[0].yaw-prevYaw,6.2831853f))/DT;
            }
            (lv==2?r2:r3)=entryV/std::max(yawRate,1e-4f);
        }
        CHECK(r3<r2*.92f);
    }
    // Brakes stage 3 must still out-brake Tires stage 3 alone.
    {
        Track straight=road(); straight.def.wet=0.f;
        Race br; br.mine=0; br.manualGear=true;
        br.playerTune.level[UP_BRAKES]=3;
        br.startMode(straight,MODE_ROAM,1,0,0,13);
        const float x0=CityGrid::DRAG_X0+170.f;
        br.placeAt(br.b[0],x0,CityGrid::DRAG_Z,1.5707963f,brakeV);
        br.b[0].gear=3;
        Input stopIn; stopIn.manual=true; stopIn.brake=1.f;
        for(int j=0;j<1200&&br.b[0].speed>.01f;++j){ br.tireTemp=temp; br.step(stopIn); }
        CHECK(br.b[0].x-x0 < res[0][0][3].stop-1.5f);
    }
    // Live rain mode (rainWet) must apply wet grip outdoors and stay dry under tunnels.
    {
        Track straight=road(); straight.def.wet=0.f;
        Race openRain; openRain.mine=0; openRain.manualGear=true; openRain.rainWet=.90f;
        openRain.startMode(straight,MODE_ROAM,1,0,0,13);
        const float x0=CityGrid::DRAG_X0+170.f;
        openRain.placeAt(openRain.b[0],x0,CityGrid::DRAG_Z,1.5707963f,brakeV);
        openRain.b[0].gear=3;
        Input stopIn; stopIn.manual=true; stopIn.brake=1.f;
        for(int j=0;j<1200&&openRain.b[0].speed>.01f;++j){ openRain.tireTemp=temp; openRain.step(stopIn); }
        CHECK(fabsf((openRain.b[0].x-x0)-res[1][0][0].stop)<.05f);

        Race tunRain; tunRain.mine=0; tunRain.manualGear=true; tunRain.rainWet=.90f;
        tunRain.startMode(straight,MODE_ROAM,1,0,0,13);
        const float tx0=-140.f, tz0=mathisZ(tx0);
        CHECK(cityShelter(tx0,tz0));
        tunRain.placeAt(tunRain.b[0],tx0,tz0,1.5707963f,brakeV);
        tunRain.b[0].gear=3;
        for(int j=0;j<1200&&tunRain.b[0].speed>.01f;++j){ tunRain.tireTemp=temp; tunRain.step(stopIn); }
        const float tunDist=hypotf(tunRain.b[0].x-tx0,tunRain.b[0].z-tz0);
        CHECK(tunDist<res[1][0][0].stop-2.5f);
    }
}

static void overtakeTest(){
    Track t=road();
    const auto& grid=cityGrid();
    const int motorway=grid.a8Edges[0];
    const auto& edge=grid.edges[motorway];
    const float rightLane=edge.halfW*.72f, leftLane=edge.halfW*.25f;
    auto setup=[&](Race& r,float bikePos,float bikeLane,float bikeSpeed){
        r.startMode(t,MODE_ROAM,1,0,0,31);
        float x,z,yaw;
        grid.edgePose(motorway,bikePos,1,bikeLane,x,z,yaw);
        r.placeAt(r.b[0],x,z,yaw,bikeSpeed);
        r.b[0].gear=4;
        r.car.assign(2,{}); r.carNav.assign(2,{});
        for(int i=0;i<2;++i){
            r.carNav[i]={motorway,1,i?435.f:400.f,rightLane};
            grid.edgePose(motorway,r.carNav[i].pos,1,rightLane,r.car[i].x,r.car[i].z,r.car[i].yaw);
            r.car[i].model=0; r.car[i].hint=0;
            r.car[i].v=r.car[i].want=i?15.f:29.f;
        }
    };

    // 1. Free left lane on A8: car blinks left before moving, overtakes, then signals right and merges back.
    {
        Race r; setup(r,550.f,-rightLane,0.f);
        Input park; park.manual=true;
        bool blinkedBeforeMove=false, passed=false, signaledRight=false;
        for(int k=0;k<1200;++k){
            r.step(park);
            const auto& g0=r.carNav[0];
            if(g0.signalDir==-1&&g0.signalT>.3f&&fabsf(g0.lane-rightLane)<.05f) blinkedBeforeMove=true;
            if(g0.pos>r.carNav[1].pos+10.f&&g0.lane<(rightLane+leftLane)*.5f) passed=true;
            if(passed&&g0.signalDir==1) signaledRight=true;
        }
        CHECK(blinkedBeforeMove&&passed&&signaledRight);
        CHECK(r.carNav[0].lane>rightLane-.25f&&r.carNav[0].signalDir==0&&r.car[0].v>24.f);
    }

    // 2. Fast motorcycle approaching in the passing lane during the blinker warning cancels the overtake.
    {
        Race r; setup(r,550.f,-rightLane,0.f);
        Input hold; hold.manual=true;
        for(int k=0;k<36;++k) r.step(hold);
        CHECK(r.carNav[0].signalDir==-1&&r.carNav[0].signalT>0.f&&fabsf(r.carNav[0].lane-rightLane)<.05f);
        // Place a fast bike closing from behind in the passing lane.
        float bx,bz,byaw;
        grid.edgePose(motorway,r.carNav[0].pos-55.f,1,leftLane,bx,bz,byaw);
        r.placeAt(r.b[0],bx,bz,byaw,48.f);
        r.step(hold);
        CHECK(r.carNav[0].signalDir==0&&fabsf(r.carNav[0].lane-rightLane)<.05f);
        for(int k=0;k<180;++k){
            r.b[0].speed=48.f;
            r.step(hold);
            CHECK(r.carNav[0].lane>rightLane-.35f);
        }
    }
}

static void gearAndOutrunTest(){
    // 1. Final drive ratio (-1 short/drag, 0 stock, +1 long/highway) across all bikes:
    // short gives faster launch/roll-on & lower Vmax; long trades launch for genuinely higher Vmax.
    Track flat=road();
    flat.def=trackList()[1]; flat.def.half=60.f; flat.def.wet=0.f;
    for(int id=0;id<BIKES();++id){
        float t100[3]{}, roll[3]{}, vmax[3]{}, drag970[3]{};
        const float ratios[3]={-1.f, 0.f, 1.f};
        for(int k=0;k<3;++k){
            Race r; r.mine=id; r.playerTune.gearRatio=ratios[k];
            r.startMode(flat,MODE_ROAM,1,0,0,13);
            r.place(r.b[0],500,0,0);
            Input gas; gas.manual=true; gas.throttle=1.f;
            float dist=0;
            for(int step=1;step<=4200;++step){
                r.step(gas);
                dist+=r.b[0].speed*DT;
                const float kmh=r.b[0].speed*3.6f;
                vmax[k]=std::max(vmax[k],kmh);
                if(!t100[k]&&kmh>=100.f) t100[k]=step*DT;
                if(!drag970[k]&&dist>=970.f) drag970[k]=step*DT;
            }
            Race ro; ro.mine=id; ro.manualGear=true; ro.playerTune.gearRatio=ratios[k];
            ro.startMode(flat,MODE_ROAM,1,0,0,13);
            ro.place(ro.b[0],500,0,80.f/3.6f);
            ro.b[0].gear=3;
            for(int step=0;step<120;++step) ro.step(gas);
            roll[k]=(ro.b[0].speed-80.f/3.6f)*3.6f;
        }
        printf("GEAR %-13s | short 0-100 %.2fs 970m %.2fs roll +%.1f vmax %.1f | stock %.2fs %.2fs +%.1f %.1f | long %.2fs %.2fs +%.1f %.1f\n",
               bikeList()[id].name.c_str(),
               t100[0],drag970[0],roll[0],vmax[0],
               t100[1],drag970[1],roll[1],vmax[1],
               t100[2],drag970[2],roll[2],vmax[2]);
        CHECK(t100[0]<t100[1]&&t100[1]<t100[2]);
        CHECK(roll[0]>roll[1]&&roll[1]>roll[2]);
        CHECK(drag970[0]<drag970[2]);
        const float roof=bikeList()[id].most>0?bikeList()[id].most*3.6f:999.f;      // a limited bike gains speed only up to its limit
        CHECK(vmax[0]<vmax[1]&&vmax[2]>std::min(vmax[1]+8.f,roof-3.f));

        // S4.25: Verify benchBike() matches real simulation and reflects every upgrade axis cleanly.
        const BikeBench stock=benchBike(id,Tuning{});
        CHECK(fabsf(stock.sprint0100-t100[1])<.35f);
        CHECK(fabsf(stock.roll80-roll[1])<2.5f);
        CHECK(fabsf(stock.topKmh-vmax[1])<2.5f);
        Tuning eng3; eng3.level[UP_ENGINE]=3;
        Tuning brk3; brk3.level[UP_BRAKES]=3;
        Tuning tir3; tir3.level[UP_TIRES]=3;
        Tuning wgt3; wgt3.level[UP_WEIGHT]=3;
        Tuning shortG; shortG.gearRatio=-1.f;
        Tuning longG;  longG.gearRatio=+1.f;
        const BikeBench bEng=benchBike(id,eng3), bBrk=benchBike(id,brk3), bTir=benchBike(id,tir3), bWgt=benchBike(id,wgt3);
        const BikeBench bShort=benchBike(id,shortG), bLong=benchBike(id,longG);
        CHECK(bEng.topKmh>std::min(stock.topKmh+15.f,roof-3.f));
        CHECK(bBrk.stop100<stock.stop100-4.f);
        CHECK(bTir.cornerR<stock.cornerR-4.f&&bTir.stop100<stock.stop100-1.5f);
        CHECK(bWgt.sprint0100<stock.sprint0100-.25f);
        CHECK(bShort.sprint0100<stock.sprint0100&&bShort.roll80>stock.roll80&&bLong.topKmh>std::min(stock.topKmh+8.f,roof-3.f));
        Tuning full; for(int p=0;p<UP_COUNT;++p) full.level[p]=3;
        const BikeBench bFull=benchBike(id,full);
        printf("BENCH %-12s | stock %5.1f km/h %4.2fs R80 +%4.1f stop %4.1fm R100 %4.1fm | full3 %5.1f km/h %4.2fs +%4.1f %4.1fm %4.1fm\n",
               bikeList()[id].name.c_str(),
               stock.topKmh,stock.sprint0100,stock.roll80,stock.stop100,stock.cornerR,
               bFull.topKmh,bFull.sprint0100,bFull.roll80,bFull.stop100,bFull.cornerR);
    }

    // 2. Outrun in open city: a 90-degree turn onto a cross street cannot create a fake lead;
    // resuming parallel heading restores the true gap and awards OUTRUN_WIN at target distance.
    Track city=road();
    Race r;
    r.startMode(city,MODE_ROAM,2,0,0,19);
    const int edge=cityGrid().a8Edges.front();
    float x,z,yaw;
    cityGrid().edgePose(edge,450,1,7,x,z,yaw);
    r.placeAt(r.b[0],x,z,yaw,30.f);
    r.placeAt(r.b[1],x-15.f,z,yaw,30.f);
    r.clock=2.f;
    CHECK(r.challengeOutrun(1,200.f));
    Input hold; hold.manual=true;
    // Turn 90 degrees perpendicular to the rival, 120 m off to the side -> gap must stay 0.
    r.placeAt(r.b[1],x,z,1.5707963f,25.f);
    r.placeAt(r.b[0],x,z+120.f,0.f,25.f);
    r.step(hold);
    CHECK(fabsf(r.outrunGap)<1.f&&r.outrunRival==1);
    // Resume parallel heading 120 m ahead -> gap immediately reflects ~120 m.
    r.placeAt(r.b[1],x,z,1.5707963f,25.f);
    r.placeAt(r.b[0],x+120.f,z,1.5707963f,25.f);
    r.step(hold);
    CHECK(r.outrunGap>115.f&&r.outrunGap<125.f&&r.outrunRival==1);
    // Push past 200 m parallel lead -> clean OUTRUN_WIN.
    r.events.clear();
    r.placeAt(r.b[1],x,z,1.5707963f,25.f);
    r.placeAt(r.b[0],x+215.f,z,1.5707963f,25.f);
    r.step(hold);
    CHECK(r.outrunRival==-1&&std::any_of(r.events.begin(),r.events.end(),[](const Event& e){ return e.kind==OUTRUN_WIN; }));
}

static void rivalStyleTest(){
    // S6.31: Two rivals from distinct gangs on the exact same bike & winding road exhibit measurably
    // different trajectories (sweeping vs defensive inside line) and NOS timing, without crashing.
    Track windy=road();
    windy.def=trackList()[1]; windy.def.half=6.0f; windy.def.wet=0.f;
    for(int i=0;i<windy.n;++i){
        const float ph=float(i)/120.f*6.2831853f;
        const float cv=(i>120&&i<960)?(.011f*sinf(ph)):0.f;
        windy.curv[i]=cv;
        windy.line[i]=std::clamp(-cv*260.f,-4.2f,4.2f);
        windy.vmax[i]=fabsf(cv)>.004f?34.f:56.f;
    }
    auto runGang=[&](int whoIdx, float& rmsLine, float& bendSpeed, float& firstNitroT, int& falls){
        Race r;
        r.startMode(windy,MODE_CIRCUIT,2,0.f,0,41);
        r.b[1].who=whoIdx;
        r.b[1].bike=0; // identical Backtalk 900 for fair style comparison
        r.b[1].tanks=2;
        r.mind[1].habit=0.f; r.mind[1].late=0.f; r.mind[1].boostReady=0.f;
        r.place(r.b[0],200.f,0.f,28.f); r.b[0].prog=200.f;
        r.place(r.b[1],200.f,0.f,28.f); r.b[1].prog=200.f;
        r.clock=6.f;
        double sumD2=0, sumBendV=0; int nD=0, nBend=0;
        firstNitroT=999.f;
        for(int step=0;step<1800;++step){
            Input hold=r.autopilot(0,0.f,28.f,.9f);
            r.step(hold);
            // Keep player neck-and-neck so rubber-band dp stays neutral for both gangs.
            r.b[0].prog=r.b[1].prog;
            if(r.b[1].nitro>0.f&&firstNitroT>900.f) firstNitroT=step*DT;
            const float cv=fabsf(windy.val(windy.curv,r.b[1].s));
            if(cv>.005f){
                sumD2+=double(r.b[1].d)*double(r.b[1].d); nD++;
                sumBendV+=double(r.b[1].speed); nBend++;
            }
        }
        rmsLine=nD?sqrtf(float(sumD2/nD)):0.f;
        bendSpeed=nBend?float(sumBendV/nBend)*3.6f:0.f;
        falls=r.b[1].falls;
    };
    float rmsPh=0, vPh=0, nosPh=0, rmsJk=0, vJk=0, nosJk=0, rmsRl=0, vRl=0, nosRl=0, rmsAp=0, vAp=0, nosAp=0;
    int fPh=0, fJk=0, fRl=0, fAp=0;
    runGang(4,rmsPh,vPh,nosPh,fPh);
    runGang(3,rmsJk,vJk,nosJk,fJk);
    runGang(2,rmsRl,vRl,nosRl,fRl);
    runGang(1,rmsAp,vAp,nosAp,fAp);
    printf("GANGS | PHANTOMS rms=%.2fm bend=%.1f nos=%.2fs | JACKALS rms=%.2fm bend=%.1f nos=%.2fs | REDLINE nos=%.2fs | APEX rms=%.2fm bend=%.1f\n",
           rmsPh,vPh,nosPh,rmsJk,vJk,nosJk,nosRl,rmsAp,vAp);
    CHECK(fPh==0&&fJk==0&&fRl==0&&fAp==0);
    CHECK(rmsPh>rmsJk+.6f&&vPh>vJk+2.5f);
    CHECK(nosRl<nosJk);
}

static void roadworkTest(){
    // S2.18: Deterministic seeded city roadwork zone on A8 — reproducible per seed,
    // never spawns on player or inside a tunnel, leaves passing lane open, and diverts traffic cleanly.
    Track city=road();
    const auto& grid=cityGrid();
    Race r1, r2;
    r1.startMode(city,MODE_ROAM,1,0,0,73);
    r2.startMode(city,MODE_ROAM,1,0,0,73);
    CHECK(r1.roadwork.active&&r2.roadwork.active);
    CHECK(r1.roadwork.edge==r2.roadwork.edge&&r1.roadwork.dir==r2.roadwork.dir&&fabsf(r1.roadwork.pos-r2.roadwork.pos)<.01f);
    CHECK(hypotf(r1.roadwork.x0-r1.b[0].x,r1.roadwork.z0-r1.b[0].z)>=180.f);
    CHECK(!cityShelter(r1.roadwork.x0,r1.roadwork.z0)&&!cityShelter(r1.roadwork.x1,r1.roadwork.z1));
    // Verify passing lane stays open asphalt along the entire work zone.
    for(int k=0;k<=4;++k){
        float xo,zo,yo;
        grid.edgePose(r1.roadwork.edge,r1.roadwork.pos+float(r1.roadwork.dir)*r1.roadwork.len*(float(k)/4.f),
                      r1.roadwork.dir,r1.roadwork.openLane,xo,zo,yo);
        CHECK(grid.distFromAsphalt(xo,zo)<=0.f);
    }
    // Verify HUD approach detection when player approaches in the same direction.
    float ax,az,ay;
    grid.edgePose(r1.roadwork.edge,r1.roadwork.pos-float(r1.roadwork.dir)*90.f,r1.roadwork.dir,r1.roadwork.openLane,ax,az,ay);
    r1.placeAt(r1.b[0],ax,az,ay,28.f);
    const float ahead=r1.roadworkAhead();
    CHECK(ahead>75.f&&ahead<105.f);
    // Place an approaching traffic car on the closed right lane 105 m before roadwork ->
    // it must signal left, merge into the open passing lane before the cones, and clear the work zone.
    r1.car.resize(1); r1.carNav.resize(1);
    Car& c=r1.car[0]; GridNav& g=r1.carNav[0];
    c={}; c.model=0; c.hint=0; c.v=c.want=25.f; c.way=r1.roadwork.dir;
    g={}; g.edge=r1.roadwork.edge; g.dir=r1.roadwork.dir;
    g.pos=r1.roadwork.pos-float(r1.roadwork.dir)*105.f;
    g.lane=r1.roadwork.closedLane;
    grid.edgePose(g.edge,g.pos,g.dir,g.lane,c.x,c.z,c.yaw);
    // Park player on opposite carriageway so car doesn't yield to player or respawn.
    float ox,oz,oy;
    grid.edgePose(r1.roadwork.edge,r1.roadwork.pos,r1.roadwork.dir,-r1.roadwork.closedLane,ox,oz,oy);
    r1.placeAt(r1.b[0],ox,oz,oy+3.14159265f,0.f);
    Input hold; hold.manual=true;
    bool signaled=false, clearedInOpen=false;
    for(int step=0;step<1400;++step){
        r1.step(hold);
        if(r1.carNav[0].signalDir==-1) signaled=true;
        const float rel=(g.dir>0)?(r1.carNav[0].pos-r1.roadwork.pos):(r1.roadwork.pos-r1.carNav[0].pos);
        if(rel>10.f&&rel<r1.roadwork.len-10.f&&fabsf(r1.carNav[0].lane-r1.roadwork.openLane)<.6f) clearedInOpen=true;
        if(rel>r1.roadwork.len+15.f) break;
    }
    CHECK(signaled&&clearedInOpen&&r1.car[0].v>10.f);
}

static void chronoTest(){
    // S6.32: Replayable Checkpoint Time-Trial (MODE_CHRONO) — 4 sectors, 3 SPLIT events + FINISH,
    // deterministic Gold/Silver/Bronze medal grading, solo with traffic and zero police.
    Track tr=road();
    tr.def=trackList()[1]; // coast
    // Verify traffic budget (capped at 10) and solo / no-police setup.
    {
        Race rt; rt.startMode(tr,MODE_CHRONO,1,0.f,16,42,1600.f,0.f);
        CHECK(rt.car.size()==10&&rt.b.size()==1);
    }
    Race r;
    r.mine=1; // ICEPICK 1000
    r.startMode(tr,MODE_CHRONO,1,0.f,0,42,1600.f,100.f);
    CHECK(r.mode==MODE_CHRONO&&!r.roam&&r.b.size()==1&&r.car.empty());
    CHECK(r.targetDist==1600.f&&r.chronoGold>0&&r.chronoSilver>r.chronoGold&&r.chronoBronze>r.chronoSilver);
    const ChronoTargets ct{r.targetDist,r.chronoGold,r.chronoSilver,r.chronoBronze};
    CHECK(chronoMedalFor(r.chronoGold-.5f,ct)==3);
    CHECK(chronoMedalFor((r.chronoGold+r.chronoSilver)*.5f,ct)==2);
    CHECK(chronoMedalFor((r.chronoSilver+r.chronoBronze)*.5f,ct)==1);
    CHECK(chronoMedalFor(r.chronoBronze+5.f,ct)==0);
    // Run the bike via autopilot through all 4 checkpoints to the finish.
    int splits=0, finishes=0;
    for(int step=0;step<8000&&!r.b[0].done;++step){
        r.events.clear();
        Input in=r.autopilot(0,99,70.f,1.f);
        r.step(in);
        for(const auto& e:r.events){
            if(e.kind==SPLIT&&e.rider==0) splits++;
            if(e.kind==FINISH&&e.rider==0) finishes++;
        }
    }
    CHECK(splits==Race::CHRONO_SECTORS-1&&finishes==1);
    CHECK(r.chronoSector==Race::CHRONO_SECTORS&&r.b[0].done>0.f);
    CHECK(r.chronoMedalNow()==chronoMedalFor(r.b[0].done,ct));
}

static void trafficContextAndDeadlockTest(){
    // S2.15 (part 2): Contextual time-of-day & district traffic density/mix within pool budget,
    // plus car-car intersection broadside yield & anti-deadlock verification.
    CHECK(trafficDensity(2.f)<.60f&&trafficDensity(13.f)==1.f&&trafficDensity(7.f)>trafficDensity(2.f));
    Track city=road();
    const auto& G=cityGrid();

    // 1. Night density stays strictly lower than midday without ever growing car.size().
    Race rDay, rNight;
    rDay.trafficHour=13.f;
    rNight.trafficHour=2.f;
    rDay.startMode(city,MODE_ROAM,1,0,36,91);
    rNight.startMode(city,MODE_ROAM,1,0,36,91);
    CHECK(rDay.car.size()==36&&rNight.car.size()==36);
    int activeDay=0, activeNight=0;
    for(const auto& c:rDay.car) if(c.hint>=0) activeDay++;
    for(const auto& c:rNight.car) if(c.hint>=0) activeNight++;
    CHECK(activeDay>=30&&activeNight>=16&&activeNight<activeDay-8);

    // 2. Night A8 mix excludes daytime-only icecream/schoolbus; Village spawns rural/coastal vehicles.
    {
        int a8Edge=-1, vilEdge=-1;
        for(int i=0;i<int(G.edges.size());++i){
            if(a8Edge<0&&G.edges[i].zone==3&&G.edges[i].len>300.f) a8Edge=i;
            if(vilEdge<0&&G.edges[i].zone==2&&G.edges[i].len>120.f) vilEdge=i;
        }
        CHECK(a8Edge>=0&&vilEdge>=0);
        auto countNear=[&](int edge,float hour,int& forbidden,int& villageFlavor){
            Race r; r.trafficHour=hour;
            r.startMode(city,MODE_ROAM,1,0,36,117);
            float sx,sz,sy; G.edgePose(edge,G.edges[edge].len*.5f,1,0,sx,sz,sy);
            r.placeAt(r.b[0],sx,sz,sy,0.f);
            for(size_t i=0;i<r.car.size();++i) r.car[i].hint=-1;
            Input hold; hold.manual=true;
            r.step(hold);
            forbidden=0; villageFlavor=0;
            for(size_t i=0;i<r.car.size();++i){
                if(r.car[i].hint<0) continue;
                const std::string& id=carList()[r.car[i].model].id;
                if(id=="icecream"||id=="schoolbus") forbidden++;
                if(id=="offroad"||id=="ute"||id=="lifted"||id=="motorhome") villageFlavor++;
            }
        };
        int forbNightA8=0, vilA8=0, forbVil=0, vilCount=0;
        countNear(a8Edge,2.f,forbNightA8,vilA8);
        countNear(vilEdge,13.f,forbVil,vilCount);
        CHECK(forbNightA8==0&&vilCount>vilA8);
    }

    // 3. Intersection broadside conflict & anti-deadlock on a real perpendicular city junction.
    int jNode=-1, e1=-1, e2=-1;
    for(int ni=0;ni<int(G.nodes.size())&&jNode<0;++ni){
        const auto& adj=G.nodes[ni].adj;
        if(adj.size()<4) continue;
        for(size_t a=0;a<adj.size()&&jNode<0;++a){
            const auto& ea=G.edges[adj[a]];
            if(ea.len<60.f||ea.signalFor(ea.b==ni?1:-1)>=0) continue; // unsignalized junction for pure car-car yield
            float2 da=(ea.b==ni)?(ea.pts.back()-ea.pts[ea.pts.size()-2]):(ea.pts[0]-ea.pts[1]);
            da/=std::max(1e-4f,simd_length(da));
            for(size_t b=a+1;b<adj.size();++b){
                const auto& eb=G.edges[adj[b]];
                if(eb.len<60.f||eb.signalFor(eb.b==ni?1:-1)>=0) continue;
                float2 db=(eb.b==ni)?(eb.pts.back()-eb.pts[eb.pts.size()-2]):(eb.pts[0]-eb.pts[1]);
                db/=std::max(1e-4f,simd_length(db));
                if(fabsf(simd_dot(da,db))<.25f){ jNode=ni; e1=adj[a]; e2=adj[b]; break; }
            }
        }
    }
    CHECK(jNode>=0&&e1>=0&&e2>=0);
    Race r;
    r.trafficHour=13.f;
    r.startMode(city,MODE_ROAM,1,0,0,55);
    // Park player 90 m away from junction so player doesn't interfere or trigger respawn.
    r.placeAt(r.b[0],G.nodes[jNode].x+95.f,G.nodes[jNode].z+95.f,0.f,0.f);
    r.car.resize(2); r.carNav.resize(2);
    auto placeIncoming=[&](int idx,int eid,float distToNode,float speed){
        const auto& e=G.edges[eid];
        const int dir=(e.b==jNode)?1:-1;
        GridNav& g=r.carNav[idx]; g={};
        g.edge=eid; g.dir=dir;
        g.pos=(dir>0)?(e.len-distToNode):distToNode;
        g.lane=std::min(3.1f,e.halfW*.42f);
        Car& c=r.car[idx]; c={}; c.model=0; c.hint=0; c.way=dir; c.v=speed; c.want=13.f;
        G.edgePose(g.edge,g.pos,g.dir,g.lane,c.x,c.z,c.yaw);
    };
    // Both cars approach the perpendicular junction at the same distance & speed -> must yield & clear without deadlock!
    placeIncoming(0,e1,24.f,12.f);
    placeIncoming(1,e2,24.f,12.f);
    Input hold; hold.manual=true;
    float minSep=1e9f;
    for(int step=0;step<1400;++step){
        r.step(hold);
        minSep=std::min(minSep,hypotf(r.car[0].x-r.car[1].x,r.car[0].z-r.car[1].z));
    }
    const float d0=hypotf(r.car[0].x-G.nodes[jNode].x,r.car[0].z-G.nodes[jNode].z);
    const float d1=hypotf(r.car[1].x-G.nodes[jNode].x,r.car[1].z-G.nodes[jNode].z);
    CHECK(minSep>3.2f&&d0>20.f&&d1>20.f&&r.car[0].v>5.f&&r.car[1].v>5.f);

    // Deadlock recovery: both cars start nearly stopped face-to-side right at the junction entrance -> both must resolve & clear!
    placeIncoming(0,e1,14.f,0.2f);
    placeIncoming(1,e2,14.f,0.2f);
    for(int step=0;step<1800;++step) r.step(hold);
    const float d0b=hypotf(r.car[0].x-G.nodes[jNode].x,r.car[0].z-G.nodes[jNode].z);
    const float d1b=hypotf(r.car[1].x-G.nodes[jNode].x,r.car[1].z-G.nodes[jNode].z);
    CHECK(d0b>20.f&&d1b>20.f&&r.car[0].v>5.f&&r.car[1].v>5.f);
}

static void incidentAndSpontaneousDuelTest(){
    // S2.18 (part 2): Deterministic seeded roadside breakdown with hazard lights (reusing pooled car slot)
    // + spontaneous roaming rival invitation accepted in one press.
    Track city=road();
    const auto& G=cityGrid();
    Race r1, r2;
    r1.startMode(city,MODE_ROAM,5,0,20,109);
    r2.startMode(city,MODE_ROAM,5,0,20,109);
    CHECK(r1.incident.active&&r2.incident.active);
    CHECK(r1.incident.edge==r2.incident.edge&&r1.incident.dir==r2.incident.dir);
    CHECK(r1.incident.edge!=r1.roadwork.edge);
    CHECK(!cityShelter(r1.incident.x,r1.incident.z));
    CHECK(hypotf(r1.incident.x-r1.b[0].x,r1.incident.z-r1.b[0].z)>=180.f);
    // Uses existing car pool slot with hazard blinkers (signalDir == 2) and stays stationary.
    CHECK(r1.car.size()==20&&r1.incident.carIdx==19);
    CHECK(r1.carNav[19].signalDir==2&&r1.car[19].v==0.f&&r1.car[19].brake>.9f);
    // Approach detection reports accurate distance when riding toward the breakdown.
    float ax,az,ay;
    G.edgePose(r1.incident.edge,r1.incident.pos-float(r1.incident.dir)*80.f,r1.incident.dir,r1.incident.lane,ax,az,ay);
    r1.placeAt(r1.b[0],ax,az,ay,24.f);
    const float gapInc=r1.incidentAhead();
    CHECK(gapInc>65.f&&gapInc<95.f);

    // Spontaneous roaming rival encounter: place rival 1 32 m ahead after clock > 4 s -> triggers invite, accepted in 1 press.
    r1.clock=6.f;
    float rx,rz,ry;
    G.edgePose(r1.incident.edge,r1.incident.pos-float(r1.incident.dir)*48.f,r1.incident.dir,r1.incident.lane-2.5f,rx,rz,ry);
    r1.placeAt(r1.b[1],rx,rz,ry,22.f);
    Input hold; hold.manual=true; hold.throttle=.4f;
    r1.step(hold);
    CHECK(r1.carNav[19].signalDir==2&&r1.car[19].v==0.f);
    CHECK(r1.nearRival==1&&r1.rivalInvite==1&&r1.rivalInviteT>5.f);
    CHECK(r1.challengeOutrun(r1.rivalInvite,250.f));
    CHECK(r1.outrunRival==1&&r1.rivalInvite==-1);
}

static void collideParityTest(){
    // Phase 5.1: Verify exact parity of spatially accelerated CityGrid::collide()
    // across road corridors, plazas, static landmarks, runtime OBBs, and out-of-grid points.
    const auto& G=cityGrid();
    std::vector<CityGrid::SolidBox> runtime;
    for(int i=0;i<160;++i){
        float rx=-900.f+float((i*211)%3200), rz=-460.f+float((i*137)%960);
        if(G.distFromAsphalt(rx,rz)>8.f) runtime.push_back(CityGrid::makeSolid(rx,rz,7.f,5.f,float(i)*.21f));
    }
    G.setRuntimeSolids(runtime);
    uint32_t s=9876543u;
    auto rnd=[&](){ s^=s<<13; s^=s>>17; s^=s<<5; return float(s>>8)/16777216.f; };
    int hitCount=0;
    for(int i=0;i<400;++i){
        const auto& e=G.edges[size_t(i)%G.edges.size()];
        float qx,qz,qy;
        G.edgePose(int(size_t(i)%G.edges.size()),rnd()*e.len,1,(rnd()*2.f-1.f)*(e.halfW+6.5f),qx,qz,qy);
        float x1=qx, z1=qz, pen1=0.f; float2 n1{};
        const bool h1=G.collide(x1,z1,.65f,n1,pen1);
        CHECK(std::isfinite(x1)&&std::isfinite(z1)&&std::isfinite(pen1));
        if(h1){
            hitCount++;
            CHECK(pen1>0.f&&hypotf(n1.x,n1.y)>.99f);
            // Pushing out once must never leave the point deeply embedded inside a static or runtime OBB.
            float x2=x1, z2=z1, pen2=0.f; float2 n2{};
            G.collide(x2,z2,.65f,n2,pen2);
            CHECK(pen2<.05f);
        }
    }
    CHECK(hitCount>30);
    // Out-of-grid and large-radius fallback still resolves cleanly.
    float ox=3500.f, oz=1200.f, openPen=0.f; float2 on{};
    CHECK(G.collide(ox,oz,3.5f,on,openPen)&&openPen>0.f);
    G.setRuntimeSolids({});
}

static void replayCodecTest(){
    // Phase 5.3: Versioned Replay Codec V2 (KM06) round-trip, seek across 60-frame chunks,
    // cross-platform RAW codec, incompatible codec rejection, and KM05/KM04 backwards-compatibility.
    static_assert(sizeof(RideHead)==40,"RideHead size");
    static_assert(sizeof(RideMetaV2)==184,"RideMetaV2 size");
    static_assert(sizeof(RideFrameExtV2)==72,"RideFrameExtV2 size");
    Track t=road();
    Race src;
    src.mine=1;
    src.playerCrew=CREW_PHANTOMS;
    src.playerTune.level[UP_ENGINE]=3;
    src.playerTune.level[UP_TURBO]=2;
    src.playerTune.level[UP_TIRES]=3;
    src.playerTune.level[UP_NOS]=1; src.playerTune.level[UP_EXHAUST]=3;
    src.playerTune.neon=4;
    src.playerTune.vinyl=3;
    src.playerTune.gearRatio=.35f;
    src.playerTune.suspStiff=-.40f;
    src.playerTune.boostMap=2;
    src.playerTune.exhaustMode=2;
    src.startMode(t,MODE_ROAM,2,0,10,77,0,0);
    src.roadwork.active=true; src.roadwork.edge=4; src.roadwork.dir=-1; src.roadwork.pos=120.f; src.roadwork.x0=10.f; src.roadwork.z0=20.f;
    src.incident.active=true; src.incident.edge=7; src.incident.dir=1; src.incident.carIdx=9; src.incident.pos=240.f; src.incident.x=30.f; src.incident.z=-15.f;
    if(src.carNav.size()<src.car.size()) src.carNav.resize(src.car.size());

    const uint32_t expectedSeed=src.seed;
    // 1. KM06 native compressed round-trip + multi-chunk seek + interpolation.
    for(uint8_t codecMode : {nativeRideCodec(), uint8_t(RIDE_CODEC_RAW)}){
        char* buf=nullptr; size_t len=0;
        {
            RideWriter w;
            CHECK(w.open(open_memstream(&buf,&len),src,5,codecMode));
            for(int f=0;f<75;++f){
                src.t=float(f)/60.f;
                src.clock=10.f+src.t;
                src.b[0].x=100.f+float(f)*1.5f;
                src.b[0].speed=25.f+float(f)*.1f;
                src.rainWet=std::min(1.f,float(f)/80.f);
                src.trafficHour=22.f+float(f)*.01f;
                src.pursuit.heat=(f>=40)?3:1;
                src.pursuit.escape=float(f)/100.f;
                src.wheelie=.12f+float(f%15)*.02f;
                src.stoppie=.05f;
                src.shift=-1.f+float(f)*.02f; src.fork=.03f; src.shock=-.01f;
                src.driftAngle=-.24f;
                src.burnout=.45f;
                src.popFlash=(f%10==0)?.9f:0.f;
                src.driftScore=float(f*50);
                src.outrunGap=12.5f+float(f)*.5f;
                src.fuel=1.f-float(f)*.005f;
                src.chronoSector=f/25;
                src.outrunRival=1;
                if(src.carNav.size()>=10){
                    src.carNav[0].signalDir=-1;
                    src.carNav[1].signalDir=1;
                    src.carNav[9].signalDir=2; // roadside breakdown bilateral hazards
                }
                std::vector<Event> ev;
                if(f==0) ev.push_back({GO,0,1.f,-1});
                if(f==65) ev.push_back({NEAR_MISS,0,.8f,-1});
                w.add(src,ev);
            }
            w.close();
        }
        CHECK(buf&&len>sizeof(RideHead)+sizeof(RideMetaV2));
        RideReader rd;
        CHECK(rd.open(fmemopen(buf,len,"rb")));
        CHECK(!rd.old&&rd.version==6&&rd.items&&rd.codec==codecMode);
        CHECK(rd.h.paint==6&&rd.h.seed==expectedSeed&&std::string(rd.h.track)==t.def.id);
        CHECK(rd.dataOffset==long(sizeof(RideHead)+sizeof(RideMetaV2)));
        CHECK(rd.tuning().level[UP_ENGINE]==3&&rd.tuning().neon==4&&fabsf(rd.tuning().gearRatio-.35f)<1e-5f);
        Race frame;
        int count=0; float frame0x=0;
        while(rd.next(frame)){
            if(count==0){
                frame0x=frame.b[0].x;
                CHECK(frame.mode==MODE_ROAM&&frame.roam&&frame.playerCrew==CREW_PHANTOMS);
                CHECK(frame.playerTune.level[UP_TURBO]==2&&frame.playerTune.exhaustMode==2);
                CHECK(frame.playerTune.level[UP_NOS]==1&&frame.playerTune.level[UP_EXHAUST]==3);
                CHECK(frame.roadwork.active&&frame.roadwork.edge==4&&fabsf(frame.roadwork.pos-120.f)<1e-4f);
                CHECK(frame.incident.active&&frame.incident.edge==7&&frame.incident.carIdx==9);
                CHECK(frame.events.size()==1&&frame.events[0].kind==GO);
            }
            if(count==65){
                CHECK(fabsf(frame.b[0].x-(100.f+65.f*1.5f))<1e-3f);
                CHECK(fabsf(frame.rainWet-65.f/80.f)<1e-4f);
                CHECK(fabsf(frame.trafficHour-(22.f+.65f))<1e-4f);
                CHECK(frame.pursuit.heat==3&&fabsf(frame.pursuit.escape-.65f)<1e-4f);
                CHECK(fabsf(frame.shift-.30f)<1e-4f&&fabsf(frame.fork-.03f)<1e-5f&&fabsf(frame.shock+.01f)<1e-5f);
                CHECK(frame.chronoSector==2&&frame.outrunRival==1);
                CHECK(frame.carNav.size()>=10&&frame.carNav[0].signalDir==-1&&frame.carNav[1].signalDir==1&&frame.carNav[9].signalDir==2);
                CHECK(frame.events.size()==1&&frame.events[0].kind==NEAR_MISS);
            }
            count++;
        }
        CHECK(count==75);
        // Seek across the 60-frame chunk boundary and verify exact restoration.
        Race f65, f66, mid;
        CHECK(rd.seek(65)&&rd.next(f65)&&rd.next(f66));
        CHECK(fabsf(f65.b[0].x-(100.f+65.f*1.5f))<1e-3f&&f65.pursuit.heat==3&&f65.carNav[9].signalDir==2);
        CHECK(fabsf(f66.b[0].x-(100.f+66.f*1.5f))<1e-3f);
        between(f65,f66,.5f,mid);
        CHECK(fabsf(mid.rainWet-.5f*(f65.rainWet+f66.rainWet))<1e-4f);
        CHECK(fabsf(mid.pursuit.escape-.5f*(f65.pursuit.escape+f66.pursuit.escape))<1e-4f);
        // Incompatible codec tag must be cleanly rejected at open().
        if(codecMode==RIDE_CODEC_RAW){
            std::vector<uint8_t> bad((uint8_t*)buf,(uint8_t*)buf+len);
            auto* m=reinterpret_cast<RideMetaV2*>(bad.data()+sizeof(RideHead));
            m->codec=(nativeRideCodec()==RIDE_CODEC_LZFSE)?RIDE_CODEC_ZSTD:RIDE_CODEC_LZFSE;
            RideReader badRd;
            CHECK(!badRd.open(fmemopen(bad.data(),bad.size(),"rb")));
            // A ride saved when turbo and bottles were one part is eight bytes shorter, and still plays.
            std::vector<uint8_t> older((uint8_t*)buf,(uint8_t*)buf+len);
            reinterpret_cast<RideMetaV2*>(older.data()+sizeof(RideHead))->metaSize=RideMetaV2::OLD;
            older.erase(older.begin()+sizeof(RideHead)+RideMetaV2::OLD,older.begin()+sizeof(RideHead)+sizeof(RideMetaV2));
            RideReader oldRd; Race was;
            CHECK(oldRd.open(fmemopen(older.data(),older.size(),"rb"))&&oldRd.next(was));
            CHECK(was.playerTune.level[UP_TURBO]==2&&was.playerTune.level[UP_NOS]==2&&was.playerTune.level[UP_EXHAUST]==0);
            CHECK(was.events.size()==1&&fabsf(was.b[0].x-frame0x)<1e-3f);
        }
        free(buf);
    }

    // 2. Backwards compatibility: legacy KM05 stream (44-byte header only, v5 frames).
    {
        char* buf=nullptr; size_t len=0;
        FILE* f=open_memstream(&buf,&len);
        RideHead h5; memcpy(h5.magic,"KM05",4);
        strncpy(h5.track,t.def.id.c_str(),18); h5.paint=3; h5.laps=2; h5.seed=55;
        fwrite(&h5,sizeof h5,1,f);
        for(int chunk=0;chunk<2;++chunk){
            char* cm=nullptr; size_t cl=0;
            FILE* mf=open_memstream(&cm,&cl);
            const int frames=chunk==0?60:5;
            for(int k=0;k<frames;++k){
                const int idx=chunk*60+k;
                src.t=float(idx)/60.f; src.b[0].x=50.f+float(idx);
                std::vector<Event> ev; if(idx==62) ev.push_back({LAP,0,1.f,-1});
                src.write(mf,ev,5);
            }
            fclose(mf);
            std::vector<uint8_t> out(cl+4096);
            const size_t enc=compression_encode_buffer(out.data(),out.size(),(const uint8_t*)cm,cl,nullptr,COMPRESSION_LZFSE);
            CHECK(enc>0);
            uint32_t zh[2]={uint32_t(cl),uint32_t(enc)};
            fwrite(zh,8,1,f); fwrite(out.data(),1,enc,f);
            free(cm);
        }
        fclose(f);
        RideReader r5;
        CHECK(r5.open(fmemopen(buf,len,"rb")));
        CHECK(!r5.old&&r5.version==5&&r5.items&&r5.dataOffset==long(sizeof(RideHead)));
        Race out; int n=0;
        while(r5.next(out)) n++;
        CHECK(n==65);
        CHECK(r5.seek(62)&&r5.next(out)&&fabsf(out.b[0].x-112.f)<1e-3f&&out.events.size()==1&&out.events[0].kind==LAP);
        free(buf);
    }

    // 3. Backwards compatibility: legacy KM04 stream (no items count in frame header).
    {
        char* buf=nullptr; size_t len=0;
        FILE* f=open_memstream(&buf,&len);
        RideHead h4; memcpy(h4.magic,"KM04",4);
        strncpy(h4.track,t.def.id.c_str(),18); h4.paint=1; h4.laps=1; h4.seed=44;
        fwrite(&h4,sizeof h4,1,f);
        char* cm=nullptr; size_t cl=0;
        FILE* mf=open_memstream(&cm,&cl);
        src.t=1.f; src.clock=1.f; src.b[0].x=77.f;
        float fh[4]={src.t,src.clock,0.f,0.f};
        int32_t fc[3]={int32_t(src.b.size()),int32_t(src.car.size()),0};
        fwrite(fh,sizeof fh,1,mf); fwrite(fc,12,1,mf);
        fwrite(src.b.data(),sizeof(Body),src.b.size(),mf);
        fwrite(src.car.data(),sizeof(Car),src.car.size(),mf);
        fclose(mf);
        std::vector<uint8_t> out(cl+4096);
        const size_t enc=compression_encode_buffer(out.data(),out.size(),(const uint8_t*)cm,cl,nullptr,COMPRESSION_LZFSE);
        CHECK(enc>0);
        uint32_t zh[2]={uint32_t(cl),uint32_t(enc)};
        fwrite(zh,8,1,f); fwrite(out.data(),1,enc,f);
        free(cm);
        fclose(f);
        RideReader r4;
        CHECK(r4.open(fmemopen(buf,len,"rb")));
        CHECK(!r4.old&&r4.version==4&&!r4.items);
        Race fr;
        CHECK(r4.next(fr)&&fabsf(fr.b[0].x-77.f)<1e-3f&&fr.item.empty());
        free(buf);
    }
}

static void tramTest(){
    const auto& grid=cityGrid();
    for(int line=0;line<2;++line){
        const auto run=niceTram(line);
        auto pos=[&](float t){return run.position(t-run.phase);};
        CHECK(length(pos(0)-pos(1))<.001f);
        CHECK(length(pos(0)-pos(58))<.001f);
        CHECK(length(pos(29)-pos(0))>115);
        for(int i=0;i<580;++i){
            auto p=pos(i*.1f);
            CHECK(length(pos((i+1)*.1f)-p)<.83f);
            CHECK(length(p-run.start)>=18.99f && length(p-run.end)>=18.99f);
        }
        // Both outer edges of the reservation must stay outside the riding corridor.
        const auto m=run.at(run.start);
        for(int i=0;i<=100;++i) for(float side:{-2.3f,4.9f}){
            auto p=simd_mul(m,simd_make_float4(length(run.end-run.start)*i/100,0,side,1));
            CHECK(grid.distFromAsphalt(p.x,p.z)>CityGrid::WALK);
        }
    }
}

static void niceStreetsTest(){
    const auto& grid=cityGrid();
    int segments=0;
    for(const auto& road:grid.edges){
        if(std::string(road.name)!="COURS SALEYA") continue;
        ++segments;
        const auto d=road.pts.back()-road.pts.front();
        CHECK(d.x>140 && fabsf(d.y)<.15f*d.x);
        CHECK(!road.isMain && road.halfW<6.f);
    }
    CHECK(segments==2);
    // Inside the port apron by less than a bike radius, off the through road.
    float px=939.007f, pz=-478.04f, pen=0;
    float2 normal{};
    CHECK(grid.collide(px,pz,.65f,normal,pen) && pen>.5f);
    CHECK(grid.distFromOpenZone(px,pz)<-.64f);
    // The market should be reachable in both directions from the quay.
    for(float x:{80.f,655.f}){
        float z=x<100?-425.f:-458.f;
        const auto route=grid.route(x,z,0,350,-375);
        CHECK(route.pts.size()>=3 && route.distance>270 && route.distance<520);
    }
    for(const auto& node:grid.nodes){
        if(node.zone!=0) continue;
        float x=node.x,z=node.z;
        float2 normal; float penetration;
        CHECK(!grid.collide(x,z,.55f,normal,penetration));
    }
}

static void promenadeTest(){
    Stroll w{v3(100,6,-450),v3(.8f,0,.6f),v3(1,1,1),1.4f,0};
    auto prev=w.sample(-.01f);
    bool seen[Stroll::walk]={};
    for(int i=0;i<3200;i++){
        auto p=w.sample(i*.01f);
        CHECK(p.frame>=0 && p.frame<Stroll::walk);
        seen[p.frame]=true;
        auto at=p.model.columns[3].xyz;
        auto step=at-prev.model.columns[3].xyz;
        CHECK(fabsf(length(step)-.014f)<.0001f);
        CHECK(dot(step,p.model.columns[2].xyz)>.0139f);
        CHECK(fabsf(dot(at-w.center,w.axis))<9.63f);
        CHECK(fabsf(dot(at-w.center,cross(v3(0,1,0),w.axis)))<.63f);
        CHECK(at.y==w.center.y);
        prev=p;
    }
    for(bool active:seen) CHECK(active);
    for(int style=0;style<Stroll::styles;style++){
        w.style=style;
        CHECK(w.sample(4.f).frame/Stroll::poses==style);
    }
    // Standing and seated people stay where they are, and a passing bike moves only those on their feet.
    for(int pose=1;pose<=2;pose++){
        w.pose=pose; w.speed=0; w.style=3;
        auto p=w.sample(9.f);
        CHECK(p.frame==3*Stroll::poses+Stroll::walk+pose-1 && p.seated==(pose==2));
        CHECK(length(p.model.columns[3].xyz-w.center)<.0001f);
        Stroll::dodge(p,w.center+v3(1,0,0));
        CHECK((length(p.model.columns[3].xyz-w.center)<.0001f)==(pose==2));
    }
}

static void motorcycleAudio(){
    Race r;
    Body b;
    b.speed=38; r.frontBrakeNow=1;
    auto straight=tyreMix(r,b);
    CHECK(straight.pad>.9f && straight.load>.9f && straight.slip==0);
    r.rearSlide=.7f;
    CHECK(tyreMix(r,b).slip>.6f);
    r.stoppie=.15f;
    CHECK(tyreMix(r,b).slip==0);
    b.air=1;
    CHECK(tyreMix(r,b).pad==0 && tyreMix(r,b).load==0);
    b.air=0; b.speed=0; r.stoppie=0;
    CHECK(tyreMix(r,b).pad==0 && tyreMix(r,b).slip==0);
    r.burnout=.8f;
    CHECK(tyreMix(r,b).slip>.7f);
    b.state=FALL;
    CHECK(tyreMix(r,b).slip==0);

    using moto::Cue;
    for(auto cue:{Cue::ShiftUp,Cue::ShiftDown,Cue::Pop,Cue::Valve,Cue::Injection}){
        for(int i=0;i<5;i++){
            moto::Transient f;
            f.set(cue,engineSpec(i).depth,.9f,i%3,37+i);
            CHECK(f.tick(0)==0);
            float peak=0,prev=0;
            for(int k=1;k<=int(f.duration()*snd::SR)+1;k++){
                float x=f.tick(k/snd::SR);
                CHECK(std::isfinite(x) && fabsf(x-prev)<.25f);
                peak=std::max(peak,fabsf(x));
                prev=x;
            }
            CHECK(peak>.005f && peak<.85f && prev==0);
        }
    }
}

// The measured town: real places where they belong, streets that can be ridden, traffic that obeys the signs.
// how somebody gets about in the real town: on the tarmac, on the right, with the one-way signs, on two wheels
struct Manners {
    int n=0, off=0, against=0, left=0, still=0, down=0; float way=0;
    void look(const CityGrid& G,float x,float z,float yaw,float v,bool up){
        n++; if(!up){ down++; return; } way+=v; still+=v<1; off+=G.distFromAsphalt(x,z)>.3f;
        for(const auto& j:G.nodes) if(hypotf(j.x-x,j.z-z)<12) return;          // turning at a junction
        const float2 p=simd_make_float2(x,z), f=simd_make_float2(sinf(yaw),cosf(yaw)); bool on=false,ok=false,right=false;
        for(const auto& e:G.edges) if(!e.pedestrian&&x>e.minX-12&&x<e.maxX+12&&z>e.minZ-12&&z<e.maxZ+12) for(size_t k=1;k<e.pts.size();k++){
            const float2 a=e.pts[k-1], ab=e.pts[k]-a; const float l=simd_length(ab); if(l<1e-3f) continue; const float u=simd_dot(p-a,ab)/(l*l); if(u<-.02f||u>1.02f) continue;
            const float2 d=ab/l, o=p-a-ab*u; const float c=simd_dot(f,d); if(simd_length(o)>e.halfW+.5f||fabsf(c)<.8f) continue;
            on=true; if(e.oneway){ if(c>0) ok=right=true; } else { ok=true; right|=o.x*f.y-o.y*f.x>-.3f; } }
        against+=on&&!ok; left+=on&&ok&&!right;
    }
    void say(const char* who) const { std::printf("%s: %d looks, %.1f m/s, %d off the tarmac, %d against the traffic, %d on the left half, %d standing, %d fallen\n",who,n,way/std::max(1,n),off,against,left,still,down); }
};
// the bikers and the cars of the real town, in free roam, in a duel and in the races of the career
static void niceRidersTest(Track& c){
    const CityGrid& G=cityGrid(); Input still{}; still.manual=true;
    // IGN's signs hold to the edge of the map, where the Promenade leaves it as two roads
    for(const auto& e:G.edges) if(std::string(e.name)=="PROMENADE DES ANGLAIS"&&e.traffic) CHECK(e.oneway);
    {   // put back on the street: on the tarmac, on the right, with the signs, whatever way one looked
        Manners m; for(size_t i=0;i<G.edges.size();i+=7) if(G.edges[i].traffic&&G.edges[i].len>30) for(float turn:{0.f,2.f,4.f}){ float x,z,yaw; G.edgePose(int(i),G.edges[i].len*.5f,1,G.edges[i].halfW+4,x,z,yaw); yaw+=turn; G.backOnStreet(x,z,yaw); m.look(G,x,z,yaw,9,true); }
        m.say("back on the street"); CHECK(m.n>500&&m.off<m.n/50&&m.against==0&&m.left==0);
    }
    const double spots[][2]={{43.69425,7.2570},{43.69835,7.28448}}; Manners roam,duel;
    for(int q=0;q<2;q++){
        Race r; r.trafficHour=18; r.startMode(c,MODE_ROAM,7,0,38,11+q); const float2 p=G.placeAt(spots[q][0],spots[q][1]); r.placeAt(r.b[0],p.x,p.y,0,0);
        for(int i=0;i<120*80;i++){ r.step(still); r.events.clear(); if(i<1200||i%30) continue; for(int k=1;k<r.fieldSize();k++) roam.look(G,r.b[k].x,r.b[k].z,r.b[k].yaw,r.b[k].speed,r.b[k].state==RIDING); }
        for(int i=0;i<120*40;i++){          // and one of them flees from us
            const Body& o=r.b[1]; if(i%60==0){ if(r.outrunRival!=1) r.challengeOutrun(1,250); if(o.state==RIDING) r.placeAt(r.b[0],o.x-sinf(o.yaw)*30,o.z-cosf(o.yaw)*30,o.yaw,0); }
            r.step(still); r.events.clear(); if(i>120&&i%15==0) duel.look(G,o.x,o.z,o.yaw,o.speed,o.state==RIDING); }
    }
    roam.say("bikers in town"); CHECK(roam.n>2500&&roam.way/roam.n>9&&roam.off*50<roam.n&&roam.against*200<roam.n&&roam.left*100<roam.n&&roam.down*30<roam.n);
    duel.say("bikers in a duel"); CHECK(duel.way/duel.n>11&&duel.off*25<duel.n&&duel.against*50<duel.n&&duel.down*5<duel.n);
    Manners race,cars; for(int i:{missionIndex("m01"),missionIndex("m02"),missionIndex("m06"),missionIndex("m17")}){
        const auto& m=missionList()[size_t(i)]; c.reroute(m.route); Race r; Person person; r.trafficHour=18; r.startMode(c,m.mode,m.rivals+1,3,38,uint32_t(7+i),m.distOrLaps,m.startS); r.prepareRivals(i);
        for(int q=0;q<120*100&&!r.b[0].done;q++){ r.step(person.press(r)); r.events.clear(); if(q%30||r.clock<2) continue;
            for(int k=1;k<r.fieldSize();k++) if(!r.b[k].done) race.look(G,r.b[k].x,r.b[k].z,r.b[k].yaw,r.b[k].speed,r.b[k].state==RIDING);
            if(q%120==0) for(const auto& o:r.car) if(fabsf(o.x)<1e5f) cars.look(G,o.x,o.z,o.yaw,o.v,true); }
    }
    race.say("bikers in the races"); CHECK(race.n>1500&&race.way/race.n>20&&race.off*40<race.n&&race.against*100<race.n&&race.down*12<race.n&&race.still*40<race.n);          // nobody left behind a car in a narrow street
    cars.say("cars in the races"); CHECK(cars.n>2000&&cars.off*100<cars.n&&cars.against*200<cars.n&&cars.left*100<cars.n&&cars.still*5<cars.n);
}
// one mission on each of the four original circuits: ranked between the town missions, on a road long enough, and raced to the end
static void circuitMissionsTest(){
    const char* tracks[4]={"coast","desert","alpine","city"}; const char* after[4]={"m07","m11","m15","m19"};
    CHECK(missionList().size()==24&&std::string(missionList().back().id)=="m20");
    for(int q=0;q<4;q++){
        const std::string id="c0"+std::to_string(q+1); const int i=missionIndex(id.c_str()); CHECK(i>0&&i==missionIndex(after[q])+1); if(i<0) continue;
        const auto& m=missionList()[size_t(i)]; CHECK(std::string(m.trackId)==tracks[q]&&!*m.route);
        Track t; for(const auto& d:trackList()) if(d.id==m.trackId) t.build(trackAtTime(d,m.tod),"",nullptr);
        Race r; Person person; person.fights=false; r.trafficHour=todToHour(m.tod); r.startMode(t,m.mode,m.rivals+1,3,38,uint32_t(11+q),m.distOrLaps,m.startS); r.prepareRivals(i);
        int falls=0; for(int k=0;k<120*400&&!r.b[0].done;k++){ Input flat{}; flat.throttle=1; r.step(r.openDrag()?flat:person.press(r));          // the drag strip of the old town is a straight of its own: throttle open
            for(const auto& e:r.events) falls+=e.kind==FELL&&e.rider==0; r.events.clear(); }
        std::printf("%s on %s: %.0f s, place %d, %d falls, %.0f m of road\n",m.id,m.trackId,r.b[0].done,r.b[0].place,falls,t.len);
        CHECK(r.b[0].done>0);
    }
}
// the stunt show of mission 8: on Place Masséna, figures score there and nowhere else, different ones multiply, and the clock ends it
static void stuntShowTest(Track& c){
    const auto& m=missionList()[size_t(missionIndex("m08"))]; CHECK(m.mode==MODE_STUNT&&m.distOrLaps>0);
    c.reroute(m.route); Race r; r.startMode(c,m.mode,m.rivals+1,0,38,8,m.distOrLaps,m.startS);
    CHECK(r.fieldSize()==1&&r.car.empty()&&r.openCity()&&r.driftTarget==m.distOrLaps&&stunt::outside(r.b[0].x,r.b[0].z)<0);
    r.clock=1; r.b[0].speed=4; r.wheelie=.3f; r.slowLift=1; for(int i=0;i<120;i++) r.stuntStep();
    CHECK(r.stuntFigure==stunt::SLOW_WHEELIE&&fabsf(r.driftChain-stunt::PTS[stunt::SLOW_WHEELIE])<5&&r.driftMul==1);
    r.wheelie=0; r.slowLift=0; r.stoppie=.2f; r.stuntStep(); CHECK(r.stuntFigure==stunt::STOPPIE&&r.driftMul==1.5f);
    r.stoppie=0; for(int i=0;i<int((Race::driftWindow+.1f)/DT);i++) r.stuntStep(); CHECK(r.driftChain==0&&r.driftScore>600&&r.stuntSeen==0);
    const float x=r.b[0].x, banked=r.driftScore; r.b[0].x=x+200; r.wheelie=.3f; for(int i=0;i<60;i++) r.stuntStep(); CHECK(r.stuntFigure==0&&r.driftScore==banked&&r.driftChain==0);
    r.b[0].x=x; r.wheelie=0; r.driftScore=r.driftTarget; r.clock=stunt::TIME; r.stuntStep(); CHECK(r.b[0].done>0); Input quiet; quiet.manual=true; r.step(quiet); CHECK(r.b[0].place==1);
    // the square is free for the bikes: no wall, and a paving which grips
    const CityGrid& G=cityGrid(); int walls=0,looks=0; for(float z=-260;z<-100;z+=2) for(float px=270;px<390;px+=2) if(stunt::outside(px,z)<-3){ float a=px,b=z,pen; float2 n; looks++; walls+=G.real->inHouse(px,z)||(G.collide(a,b,.65f,n,pen)); }
    std::printf("stunt show: %d of %d spots of the square are taken\n",walls,looks); CHECK(looks>1000&&walls*50<looks);
    // holding one figure pays less and less, changing it gives it back
    { Race q; q.startMode(c,m.mode,1,0,38,8,m.distOrLaps,m.startS); q.clock=1; q.b[0].speed=6;
      auto hold=[&](float wheel,float nose,float secs){ q.wheelie=wheel; q.stoppie=nose; const float was=q.driftChain; for(int i=0;i<int(secs/DT);i++) q.stuntStep(); return q.driftChain-was; };
      const float fresh=hold(.3f,0,2); hold(.3f,0,10); const float worn=hold(.3f,0,2); hold(0,.2f,16); const float back=hold(.3f,0,2);
      CHECK(worn<fresh*.2f&&back>fresh*.9f); }
    // with the real controls: a burnout where the show starts, then the bars turned, and both figures pay
    Race p; p.startMode(c,m.mode,1,0,38,8,m.distOrLaps,m.startS); p.clock=1; unsigned seen=0;
    Input burn; burn.manual=true; burn.throttle=1; burn.frontBrake=1; burn.clutch=1;
    for(int i=0;i<int(5.6f/DT);i++){ if(i==int(.6f/DT)) burn.clutch=0; if(i==int(1.6f/DT)) burn.steer=1; p.events.clear(); p.step(burn); if(p.stuntFigure) seen|=1u<<p.stuntFigure; }
    std::printf("stunt show: %.0f points in five seconds of burnout and spin\n",p.driftScore+p.driftChain*p.driftMul);
    CHECK((seen>>stunt::BURNOUT&1)&&(seen>>stunt::SPIN&1)&&p.driftMul>=1.5f&&stunt::outside(p.b[0].x,p.b[0].z)<=0);
}
static void realNiceTest(){
    const CityGrid& G=cityGridOf("nice"); CHECK(G.real&&G.edges.size()>2000);
    {   // the middle of the tarmac is never taken for pavement: the ground would come up through the road there
        const NiceMap& M=*G.real; int road=0,wrong=0;
        for(float z=-1400;z<2200;z+=2) for(float x=-2400;x<2600;x+=2) if(M.carriageway(x,z)){ road++; if(M.tarmac(x,z)>.5f){ wrong++; if(wrong<9) printf("pavement in the road at %.0f %.0f: %.2f m\n",x,z,M.tarmac(x,z)); } }
        printf("tarmac: %d points, %d taken for pavement\n",road,wrong); CHECK(road>100000&&wrong<=1);
    }
    const NiceMap& M=*G.real;
    enterCity("nice"); CHECK(&cityGrid()==&G);
    // Landmarks from IGN's list of places (BD TOPO, another layer than the houses and the streets).
    struct Mark { const char* name; double lat,lon; };
    const Mark inside[]={{"Sainte-Réparate",43.69715,7.27561},{"MAMAC",43.70138,7.27821},{"Notre-Dame",43.70322,7.26568},
        {"Palais Lascaris",43.69766,7.27715},{"Musée Masséna",43.69519,7.25899},{"Palais de la Méditerranée",43.69525,7.2631},{"Gare du Sud",43.70943,7.26168},{"Notre-Dame du Port",43.6989,7.2852}};
    for(const auto& k:inside){ // a wall or the inside of a house within 10 m
        const float2 p=G.placeAt(k.lat,k.lon); bool found=M.inHouse(p.x,p.y);
        for(int i=0;i<64&&!found;i++) found=M.inHouse(p.x+sinf(i*.0982f)*(i%4+1)*2.4f,p.y+cosf(i*.0982f)*(i%4+1)*2.4f);
        if(!found) std::fprintf(stderr,"%s has no house\n",k.name);
        CHECK(found);
    }
    const Mark stops[]={{"JEAN MÉDECIN",43.69834,7.26945},{"JEAN MÉDECIN",43.70551,7.26489},{"RÉPUBLIQUE",43.70155,7.28053},{"PLACE GARIBALDI",43.70031,7.28051},{"JEAN JAURÈS",43.6973,7.27301},
        {"QUAI NAPOLÉON",43.69835,7.28448},{"MALAUSSÉNA",43.70907,7.26265},{"RUE DE FRANCE",43.693,7.24946},{"CALIFORNIE",43.68942,7.24103}};
    for(const auto& k:stops){ // the real tram stops, within 10 m of the tarmac or paving of the street they stand on
        const float2 p=G.placeAt(k.lat,k.lon); float best=1e9f;
        for(const auto& e:G.edges) if(std::string(e.name).find(k.name)!=std::string::npos) for(size_t i=1;i<e.pts.size();i++){
            const float2 a=e.pts[i-1],d=e.pts[i]-a; const float u=std::clamp(simd_dot(p-a,d)/std::max(1e-6f,simd_dot(d,d)),0.f,1.f); best=std::min(best,simd_distance(p,a+d*u)-e.halfW); }
        if(best>10) std::fprintf(stderr,"%s is %.0f m away\n",k.name,best);
        CHECK(best<10);
    }
    // No invisible walls: on every street, on the big squares and across the Promenade.
    float2 n; float pen; int blocked=0,asked=0;
    for(size_t ei=0;ei<G.edges.size();ei++){
        const auto& e=G.edges[ei]; if(!e.traffic) continue;
        for(float s=3;s<e.len-3;s+=6) for(float lane:{-.6f,0.f,.6f}){
            float x,z,yaw; G.edgePose(int(ei),s,1,lane*std::max(0.f,e.halfW-.9f),x,z,yaw); const float x0=x,z0=z; asked++;
            bool gate=false; for(const auto& b:G.staticSolids) gate|=hypotf(b.cx-x,b.cz-z)<b.boundR+4; if(!gate&&G.collide(x,z,.7f,n,pen)&&hypotf(x-x0,z-z0)>.05f){ if(!blocked++) std::fprintf(stderr,"wall on %s at %.0f %.0f\n",e.name,x0,z0); }
        }
    }
    std::printf("real Nice: %d of %d points of the streets blocked\n",blocked,asked); CHECK(blocked==0);
    // The stairs of the Colline du Château: a bike gets up the strip beside them, from end to end, and they are all there.
    { int ways=0,stuck=0,steps=0; for(size_t ei=0;ei<G.edges.size();ei++){ const auto& e=G.edges[ei]; if(!stairs::are(e.name)) continue; ways++; CHECK(e.pedestrian&&!e.traffic);
          for(float s=.5f;s<e.len-.5f;s+=1.f){ float x,z,yaw; G.edgePose(int(ei),s,1,0,x,z,yaw); float3 f={sinf(yaw),0,cosf(yaw)}; const float east=e.pts.back().x>=e.pts.front().x?1.f:-1.f;          // steps lie on the left of the climb, the strip on its right
              x+=f.z*east*.5f; z-=f.x*east*.5f; const float x0=x,z0=z; steps++; if(G.collide(x,z,.45f,n,pen)&&hypotf(x-x0,z-z0)>.05f){ if(!stuck++) std::fprintf(stderr,"stairs: a bike is stopped on %s at %.0f %.0f\n",e.name,x0,z0); } } }
      std::printf("real Nice: %d stair ways, %d of %d points of their strips blocked\n",ways,stuck,steps); CHECK(ways>=5&&stuck==0); }
    // The paving never stands through what is laid on those stairs: the strip for the bikes lies stairs::LIFT above the ground.
    { int through=0,looked=0; float worst=0; for(const auto& e:G.edges){ if(!stairs::are(e.name)) continue;
          for(const auto& q:stairs::walk(e.pts,.25f)) for(float d=-(e.halfW-.25f);d<e.halfW-.1f;d+=.2f){ const float2 p=q.p+q.n*d; float paving=-1e9f;
              for(const auto& T:M.tiles){ if(p.x<T.x-8||p.x>T.x+136||p.y<T.z-8||p.y>T.z+136) continue;
                  for(size_t i=0;i+2<T.near.size();i+=3){ float2 v[3]; float y[3]; for(int k=0;k<3;k++){ const auto& r=T.v[T.near[i+k]]; v[k]={T.x+r.x*.01f,T.z+r.z*.01f}; y[k]=r.kind==NiceMap::WALK?.186f:.200f; }
                      if(p.x<std::min({v[0].x,v[1].x,v[2].x})||p.x>std::max({v[0].x,v[1].x,v[2].x})||p.y<std::min({v[0].y,v[1].y,v[2].y})||p.y>std::max({v[0].y,v[1].y,v[2].y})) continue;
                      const float2 ab=v[1]-v[0],ac=v[2]-v[0],ap=p-v[0]; const float det=ab.x*ac.y-ab.y*ac.x; if(fabsf(det)<1e-6f) continue;
                      const float s=(ap.x*ac.y-ap.y*ac.x)/det,u=(ab.x*ap.y-ab.y*ap.x)/det; if(s<-1e-4f||u<-1e-4f||s+u>1.0001f) continue;
                      float h[3]; for(int k=0;k<3;k++) h[k]=M.height(v[k].x,v[k].y)+y[k]; paving=std::max(paving,h[0]+(h[1]-h[0])*s+(h[2]-h[0])*u); } }
              if(paving<-1e8f) continue; looked++; const float over=paving-(G.elevation(p.x,p.y)+G.kerb(p.x,p.y)+stairs::LIFT); worst=std::max(worst,over); through+=over>.01f; } }
      std::printf("real Nice: %d of %d points of the stairs with the paving standing through, %.1f cm above at most\n",through,looked,worst*100); CHECK(looked>3000&&through==0); }
    { const float2 p=G.placeAt(43.69708,7.27027); for(int i=0;i<200;i++){ float x=p.x+sinf(i*2.4f)*sqrtf(float(i))*1.6f,z=p.y+cosf(i*2.4f)*sqrtf(float(i))*1.6f; const float x0=x,z0=z; bool tree=false; for(const auto& t:M.trees) tree|=hypotf(t.x-x0,t.z-z0)<1.2f; CHECK(tree||!G.collide(x,z,.7f,n,pen)); } }
    // Every tree stops a rider, those of the parks too.
    { int stopped=0,seen=0; for(size_t i=0;i<M.trees.size();i+=7){ const auto& t=M.trees[i]; if(t.kind<0||G.edges.empty()) continue; float x=t.x+.2f,z=t.z; seen++; stopped+=G.collide(x,z,.5f,n,pen)&&hypotf(x-t.x,z-t.z)>.6f; } std::printf("real Nice: %d of %d trees stop a rider\n",stopped,seen); CHECK(seen>5000&&stopped*100>seen*97); }
    // The ground never jumps by more than a kerb, but for the retaining walls of a few hillside streets.
    { int crossings=0,steep=0,rough=0; for(size_t ei=0;ei<G.edges.size();ei+=3){ const auto& e=G.edges[ei]; if(!e.traffic) continue; for(float s=6;s<e.len-6;s+=23){ float last=0,worst=0,worstRoad=0; bool on=false; for(int k=0;k<=60;k++){ const float off=(k/60.f*2-1)*(e.halfW+1.5f); float x,z,yaw; G.edgePose(int(ei),s,1,off,x,z,yaw); const float y=G.elevation(x,z)+G.kerb(x,z),d=k?fabsf(y-last):0; worst=std::max(worst,d); const bool was=on; on=M.tarmac(x,z)<0; if(on&&was) worstRoad=std::max(worstRoad,d); last=y; }
        crossings++; steep+=worst>.30f; rough+=worstRoad>.10f; if(worstRoad>.25f) std::fprintf(stderr,"step of %.2f m in the middle of %s\n",worstRoad,e.name); CHECK(worstRoad<=.25f); } }
      std::printf("real Nice: %d of %d cuts across the streets with a step above 30 cm\n",steep,crossings); CHECK(steep*200<crossings&&rough*100<crossings); }
    // Every place on the map can be reached, and the way there obeys the one-way signs.
    float x,z,yaw; G.startPose(x,z,yaw); CHECK(G.distFromAsphalt(x,z)<=0&&std::string(G.streetName(x,z)).find("ANGLAIS")!=std::string::npos);
    for(const auto& p:cityPoiList()){ const auto r=G.route(x,z,yaw,p.wx,p.wz); const float far=M.onCoast(p.wx,p.wz)?13000.f:9000.f; if(r.pts.size()<2||r.distance>far) std::fprintf(stderr,"no way to %s\n",p.name); CHECK(r.pts.size()>=2&&r.distance>0&&r.distance<far); CHECK(!M.inHouse(p.wx,p.wz)); }
    // Two minutes of traffic around the rider.
    Track t; t.def={}; for(const auto& d:trackList()) if(d.id=="nice") t.outline(d); CHECK(t.nice()&&t.n>4000);
    t.y.assign(size_t(t.n),0); t.bank.assign(size_t(t.n),0); t.curv.assign(size_t(t.n),0); t.line.assign(size_t(t.n),0); t.vmax.assign(size_t(t.n),40); t.brk.assign(size_t(t.n),0); t.rail.assign(size_t(t.n),0);
    Race r; r.trafficHour=18; r.startMode(t,MODE_ROAM,5,0,30,11); CHECK(r.openCity()&&!r.openDrag());
    int seen=0,off=0,against=0; float way=0; Input still{}; still.manual=true;
    for(int i=0;i<120*120;i++){
        r.step(still); if(i%60) continue;
        for(size_t c=0;c<r.car.size();c++){ if(r.car[c].hint<0||int(c)==r.incident.carIdx) continue; seen++; off+=G.distFromAsphalt(r.car[c].x,r.car[c].z)>.6f; way+=r.car[c].v; const auto& g=r.carNav[c]; against+=G.edges[size_t(g.edge)].oneway&&g.dir<0; }
    }
    std::printf("real Nice: %d cars looked at, %.1f m/s, %d off the tarmac, %d against the traffic\n",seen,way/std::max(1,seen),off,against);
    CHECK(seen>1500&&way/seen>3.f&&off<seen/100&&against==0);
    // Every mission of the career is in town, on a loop of real streets that closes and that the bikes can get through.
    Track c; for(const auto& d:trackList()) if(d.id=="nice") c.outline(d);
    const float lap=c.len;
    for(const auto& m:missionList()){
        if(m.id[0]=='c') continue;          // the four on the original circuits: circuitMissionsTest
        CHECK(std::string(m.trackId)=="nice");
        c.reroute(m.route);
        int tight=0; for(int i=0;i<c.n;i++) tight+=!c.roomL.empty()&&c.roomL[size_t(i)]+c.roomR[size_t(i)]<1.f;
        const std::string way=m.route; const float least=way=="gare"?250.f:way=="saleya"||way=="garibaldi"?400.f:1500.f;          // the station forecourt, the market and Place Garibaldi are short loops on purpose
        const float most=way=="ephrussi"?18000.f:way=="observatoire"?19500.f:way=="alban"?9500.f:lap;          // as far as Cap Ferrat, the Observatory or the fort of Mont Alban, and back
        if(!(c.len>least&&c.len<most)||tight) std::fprintf(stderr,"%s: route '%s' of %.0f m, %d tight places\n",m.id,m.route,c.len,tight);
        CHECK(c.len>least&&c.len<most&&tight==0&&m.startS<c.len);
        int wrong=0; if(m.mode!=MODE_CIRCUIT) for(float s=m.startS;s<std::min(m.startS+m.distOrLaps,c.len);s+=4){          // and no race is laid against the one-way signs, not even those of the lanes
            const int i=c.wrap(int(s/c.ds)); const float2 p=c.p[size_t(i)], d=c.t[size_t(i)]; bool against=false,ok=false;
            for(const auto& j:G.nodes) ok|=hypotf(j.x-p.x,j.z-p.y)<8;
            for(const auto& e:G.edges) if(!ok&&p.x>e.minX-9&&p.x<e.maxX+9&&p.y>e.minZ-9&&p.y<e.maxZ+9) for(size_t k=1;k<e.pts.size();k++){
                const float2 a=e.pts[k-1], ab=e.pts[k]-a; const float l=simd_length(ab); if(l<1e-3f) continue; const float u=simd_dot(p-a,ab)/(l*l), along=simd_dot(d,ab/l);
                if(u<-.02f||u>1.02f||simd_length(p-a-ab*u)>e.halfW+.5f||fabsf(along)<.8f) continue; if(!e.oneway||along>0) ok=true; else against=true; }
            if(against&&!ok&&!wrong++) std::fprintf(stderr,"%s: against the sign of %s at %.0f m\n",m.id,G.streetName(p.x,p.y).c_str(),s); }
        CHECK(wrong==0);
        if(std::string(m.route)=="sommet"){                          // the finish of the first mission is where the road reaches the terrace
            const float at=c.project(1113,-391,-1).s; std::printf("summit at %.0f m of %.0f\n",at,c.len);
            CHECK(fabsf(m.startS+m.distOrLaps-at)<40.f&&G.elevation(1113,-391)>80.f);
            CHECK(c.carsTo>1500.f&&c.carsTo<at-150.f); }
        if(std::string(m.route)=="ephrussi"){                        // the first leg of the seventeenth ends by the garden of the villa on Cap Ferrat, the second at the port
            const float end=c.turnBack+70+m.back; const float3 v=c.at(c.turnBack,0); std::printf("villa at %.0f m of %.0f, %.0f %.0f, %.1f m up\n",c.turnBack,c.len,v.x,v.z,G.elevation(v.x,v.z));
            CHECK(m.back>0&&m.startS+m.distOrLaps<c.turnBack-20.f&&m.startS+m.distOrLaps>c.turnBack-140.f&&end<c.len-40.f&&end>c.len-500.f&&hypotf(v.x-5046.f,v.z+307.f)<9.f&&G.elevation(v.x,v.z)>57.f&&G.streetName(5110,-389)=="VILLA EPHRUSSI"); }
        if(const auto*W=heights::wayOf(m.route)){                    // the three heights: where each of those races starts and ends, and how far up it is there
            const float from=m.startS,to=m.startS+m.distOrLaps; const float3 p=c.at(from,0),q=c.at(to,0); const float up=G.elevation(p.x,p.z),down=G.elevation(q.x,q.z); std::printf("%s: %s from %.0f m up at %.0f %.0f to %.0f m up at %.0f %.0f, %.0f m round\n",m.id,m.route,up,p.x,p.z,down,q.x,q.z,c.len);
            CHECK(to<c.len-40.f&&(W->round>0)==(c.turnBack>0));
            if(!strcmp(m.route,"alban")) CHECK(up<60&&fabsf(down-heights::FORT_H)<8&&to<c.turnBack-20&&to>c.turnBack-90&&hypotf(q.x-heights::FORT_X,q.z-heights::FORT_Z)<80);
            else if(!strcmp(m.route,"cimiez")) CHECK(up>105&&down<15&&hypotf(p.x-heights::ABBEY_X,p.z-heights::ABBEY_Z)<60&&hypotf(q.x-290.f,q.z+190.f)<150);          // from the monastery to Place Masséna
            else CHECK(up>360&&down<12&&from>c.turnBack&&hypotf(p.x-heights::DOME_X,p.z-heights::DOME_Z)<80&&G.streetName(q.x,q.z)=="PROMENADE DES ANGLAIS"); }
        if(std::string(m.route)=="vieux"){                           // the second one stays on the big roads and ends beside the old town, near the cathedral
            const float3 q=c.at(m.startS+m.distOrLaps,0); std::printf("%s ends at %.0f %.0f of %.0f m, on %s\n",m.id,q.x,q.z,c.len,G.streetName(q.x,q.z).c_str());
            CHECK(hypotf(q.x-814.8f,q.z+205.5f)<160.f&&G.streetName(q.x,q.z)=="BOULEVARD JEAN JAURÈS"); }
        // no race goes along a pedestrian street: crossing the mouth of one is all it may do. The market, the station forecourt and Avenue Jean
        // Médecin are closed to cars on purpose, and the viaduct of the voie Mathis runs over whatever lies below
        if(way!="saleya"&&way!="medecin"&&way!="gare"&&way!="mathis"&&m.mode!=MODE_STUNT){
            const bool laps=m.mode==MODE_CIRCUIT||m.mode==MODE_OUTRUN; float run=0,most=0;          // circuits and duels go all the way round
            for(float s=laps?0:m.startS;s<(laps?c.len:std::min(m.startS+m.distOrLaps,c.len));s+=4){
                const float2 p=c.p[size_t(c.wrap(int(s/c.ds)))]; float ped=1e9f,open=1e9f;
                for(const auto& e:G.edges){ if(p.x<e.minX-15||p.x>e.maxX+15||p.y<e.minZ-15||p.y>e.maxZ+15) continue;
                    for(size_t k=1;k<e.pts.size();k++){ const float2 ab=e.pts[k]-e.pts[k-1]; const float u=std::clamp(simd_dot(p-e.pts[k-1],ab)/std::max(1e-6f,simd_dot(ab,ab)),0.f,1.f), d=simd_distance(p,e.pts[k-1]+ab*u)-e.halfW; float& to=e.pedestrian?ped:open; to=std::min(to,d); } }
                run=ped<.5f&&open>3.f?run+4:0; most=std::max(most,run); }
            if(most>24) std::fprintf(stderr,"%s: %.0f m along a pedestrian street\n",m.id,most);
            CHECK(most<=24); }
    }
    c.reroute(""); CHECK(fabsf(c.len-lap)<1.f);
    niceRidersTest(c); stuntShowTest(c);
    enterCity("city");
}

// the fast roads of the real Nice: from the street up the ramps, over the town, through the tunnel, and under all of it
static void testFastRoads(){
    const NiceWays* F=niceWays(); CHECK(F!=nullptr); if(!F) return;
    enterCity("nice"); const CityGrid& G=cityGrid(); float2 n; float pen; int steps=0,stuck=0,lost=0,holes=0; float worst=0;
    for(const auto& w:F->ways) for(int way:{1,-1}){
        const size_t N=w.at.size(); const auto& start=way>0?w.at[0]:w.at[N-1]; float y=(way>0?w.openA:w.openB)?G.elevation(start.p.x,start.p.z):start.p.y;
        for(size_t k=0;k+1<N;k++) for(float u=0;u<1;u+=.1f){
            const size_t i=way>0?k:N-1-k; const float3 p=w.at[i].p+(w.at[way>0?i+1:i-1].p-w.at[i].p)*u; const float next=G.surface(p.x,p.z,y); steps++;
            worst=std::max(worst,fabsf(next-y)); lost+=fabsf(next-p.y)>.6f; y=next; float x=p.x,z=p.z; const bool hit=G.collide(x,z,y,.65f,n,pen); stuck+=hit&&pen>.05f;
        }
    }
    // the parapets and the tunnel walls hold, and whoever rides under the viaduct stays on the street
    int walls=0,below=0,drop=0;
    for(const auto& w:F->ways) for(size_t i=1;i+1<w.at.size();i++){
        const auto&q=w.at[i]; const float2 d=simd_normalize(simd_make_float2(w.at[i+1].p.x-w.at[i-1].p.x,w.at[i+1].p.z-w.at[i-1].p.z));
        for(float s:{-1.f,1.f}) if(F->parapet(w,i,s)){ float x=q.p.x,z=q.p.z,y=q.p.y; walls++; bool kept=true; for(int k=0;k<60&&kept;k++){ x+=d.y*s*.12f; z-=d.x*s*.12f; G.collide(x,z,y,.65f,n,pen); kept=F->on(x,z,y); y=G.surface(x,z,y); } holes+=!kept&&q.p.y-q.ground>2.5f; }          // ride straight at it
        NiceWays::Hit low; if(q.p.y-q.ground>4.5f&&!F->find(q.p.x,q.p.z,q.ground,2,2,low)){ below++; drop+=fabsf(G.surface(q.p.x,q.p.z,q.ground)-G.elevation(q.p.x,q.p.z))>.3f; }
    }
    printf("fast roads: %d steps, biggest step %.2f m, %d lost, %d stuck, %d of %d walls with a hole, %d of %d places below wrong\n",steps,worst,lost,stuck,holes,walls,drop,below);
    CHECK(steps>50000); CHECK(worst<.3f); CHECK(lost==0); CHECK(stuck==0);
    CHECK(holes==0); CHECK(below>500); CHECK(drop==0);
}

// Each preparation does one clear thing: no fire without another exhaust, one line of exhausts per bike, a turbo one feels.
static void preparationTest(){
    Track t=road();
    struct Run{ int bangs=0; float flash=0, pull=0, top=0; };
    auto ride=[&](int bike,int turbo,int exhaust,int mode,float seconds){
        Race g; g.mine=bike; g.playerTune.level[UP_TURBO]=turbo; g.playerTune.level[UP_EXHAUST]=exhaust; g.playerTune.exhaustMode=mode;
        g.start(t,1,0,0,1); g.clock=5; g.b[0].gear=1; g.place(g.b[0],100,0,2);
        Run r; float from=0;
        for(int i=0;i<int(seconds/DT);++i){
            const float now=i*DT; Input in; in.manual=true; in.throttle=seconds<12&&now>8.5f&&now<10?0:1;
            g.events.clear(); g.step(in);
            for(auto&e:g.events) r.bangs+=e.kind==BACKFIRE;
            const float kmh=g.b[0].speed*3.6f; r.flash=std::max(r.flash,g.popFlash); r.top=std::max(r.top,kmh);
            if(!from&&kmh>=60) from=now; if(!r.pull&&kmh>=140) r.pull=now-from;
            if(g.b[0].s>3800) g.b[0].s-=3600;
        }
        return r;
    };
    for(int b=0;b<BIKES();++b){
        for(int mode=0;mode<3;++mode){ const Run stock=ride(b,0,0,mode,11); CHECK(stock.bangs==0&&stock.flash==0); }
        const Run stock=ride(b,0,0,1,11), loud=ride(b,0,1,1,11), one=ride(b,1,0,1,11), three=ride(b,3,0,1,11);
        CHECK(loud.bangs>=2&&loud.flash>.5f);
        CHECK(fabsf(loud.pull-stock.pull)<.03f);          // noise is not power
        CHECK(stock.pull>0&&one.pull<stock.pull*.88f&&three.pull<stock.pull*.72f);
        const ExhaustKit& k=exhaustKit(bikeList()[b].model);
        for(int o=0;o<b;++o){ const ExhaustKit& q=exhaustKit(bikeList()[o].model);
            CHECK(std::string(k.stage[0])!=q.stage[0]&&std::string(k.voice)!=q.voice&&std::string(k.flame.name)!=q.flame.name&&k.bang!=q.bang&&k.bark!=q.bark&&length(k.flame.outer-q.flame.outer)>.08f); }
        using moto::Cue;          // a bang starts hard but stays within the scale, and dies away
        for(int stage=1;stage<4;++stage){ moto::Transient f; f.set(Cue::Pop,.5f,.9f,stage,37+b,&k); float peak=0,last=0;
            for(int i=0;i<=int(f.duration()*snd::SR)+1;++i){ const float x=f.tick(i/snd::SR); CHECK(std::isfinite(x)); peak=std::max(peak,fabsf(x)); last=x; }
            CHECK(peak>.3f&&peak<1&&fabsf(last)<.01f); }
    }
    for(int b=0;b<BIKES();++b) if(bikeList()[b].id=="supermoto") CHECK(ride(b,3,3,1,40).top<=201.f);
}
int main(){
    motorcycleAudio();
    preparationTest();
    realNiceTest(); testFastRoads(); matterTest(); enterCity("city");
    circuitMissionsTest();
    promenadeTest();
    niceStreetsTest();
    tramTest();
    replayCodecTest();
    collideParityTest();
    incidentAndSpontaneousDuelTest();
    trafficContextAndDeadlockTest();
    chronoTest();
    gearAndOutrunTest();
    rivalStyleTest();
    roadworkTest();
    overtakeTest();
    tireTest();
    stuntTest();
    slowStuntTest();
    riderWeightTest();
    gripTest();
    wheelieTest();
    countersteerTest();
    slipstreamTest();
    passTest();
    handlingTest();
    viewTest();
    lookAroundTest();
    motorTest();
    signalTest();
    nameTagTest(); rivalTest();
    pursuitTest();
    roadblockTest();
    trafficTest();
    saveTest();
    weatherTest();
    const auto& grid=cityGrid();
    GpsRoutes gps;
    const auto& p=cityPoiList().front();
    const auto& arrival=gps.to(0,p.wx,p.wz,0);
    CHECK(arrival.turnDir==3&&arrival.distance==0);
    CHECK(&gps.to(0,p.wx,p.wz,0)==&arrival);
    CHECK(&gps.to(1,p.wx,p.wz,0)!=&arrival);
    for(float yaw:{0.f,3.14f}){
        const auto& route=gps.to(0,p.wx+110.f,p.wz,yaw);
        const auto direct=grid.route(p.wx+110.f,p.wz,yaw,p.wx,p.wz);
        CHECK(route.distance==direct.distance&&route.turnDir==direct.turnDir&&route.nextCue==direct.nextCue);
    }
    CHECK(gps.to(0,p.wx+45.f,p.wz,0).turnDir==3);
    // S7.36: GPS route same-frame cache hit & tunnel routing coherence (Voie Mathis -> Bayview Village).
    {
        const float mx=-120.f, mz=mathisZ(mx);
        const auto& r0=gps.to(14,mx,mz,1.5707963f);
        const float dist0=r0.distance;
        CHECK(r0.pts.size()>=4&&dist0>1800.f&&dist0<5000.f);
        // Same pose across minimap + guidance card reuses cached route directly.
        const auto& rSame=gps.to(14,mx,mz,1.5707963f);
        CHECK(&rSame==&r0&&rSame.distance==dist0);
        // Advancing east through the Voie Mathis tunnel reduces routed distance cleanly.
        const auto& rMoved=gps.to(14,mx+180.f,mathisZ(mx+180.f),1.5707963f);
        CHECK(rMoved.distance<dist0-100.f);
    }
    for(int tile=0;tile<120;++tile){
        float buf[16*20]={};
        const float x0=float((tile*811)%7700-3850), z0=float((tile*73)%1800-900);
        grid.streetDistances(x0,z0,2,16,buf,20);
        for(int z=0;z<16;++z) for(int x=0;x<16;++x)
            CHECK(fabsf(buf[z*20+x]-grid.distToStreet(x0+2*x,z0+2*z))<.001f);
    }
    // Phase 5: Exact parity of spatial CityGrid::distToStreet against exhaustive edge scan.
    {
        auto brute=[&](float x,float z,int& outEdge){
            float best=1e9f; outEdge=0;
            const float2 p=simd_make_float2(x,z);
            for(int ei=0;ei<int(grid.edges.size());++ei){
                const auto& e=grid.edges[size_t(ei)];
                for(size_t k=0;k+1<e.pts.size();++k){
                    const float2 ab=e.pts[k+1]-e.pts[k];
                    const float l2=simd_dot(ab,ab);
                    const float u=l2>1e-8f?std::clamp(simd_dot(p-e.pts[k],ab)/l2,0.f,1.f):0.f;
                    const float d=simd_distance(p,e.pts[k]+ab*u);
                    if(d<best){ best=d; outEdge=ei; }
                }
            }
            return best;
        };
        uint32_t s=987654321u;
        auto rn=[&]{ s^=s<<13; s^=s>>17; s^=s<<5; return float(s>>8)/16777216.f; };
        for(int q=0;q<1500;++q){
            float x,z;
            if(q<1000){
                const int ei=q%int(grid.edges.size());
                float yaw; grid.edgePose(ei,grid.edges[size_t(ei)].len*rn(),1,(rn()-.5f)*85.f,x,z,yaw);
            } else {
                x=-1700.f+rn()*5000.f; z=-950.f+rn()*2050.f;
            }
            int eFast=-1, eRef=-1;
            const float dFast=grid.distToStreet(x,z,nullptr,&eFast);
            const float dRef=brute(x,z,eRef);
            CHECK(fabsf(dFast-dRef)<1e-4f&&eFast==eRef);
        }
    }
    Body body; body.speed=25; body.grade=.12f; body.lean=.45f;
    auto tip=make_float4(exhaustSocket(1).tip,1);
    auto nozzle=[&](float rear){
        return matrix_multiply(bikePose(body,true,false,rear,.31f,.70f,.3f,1,0).body,tip);
    };
    CHECK(simd_distance(nozzle(-.7f),nozzle(-.98f))<.0001f);
    body.pitch=-.4f;
    CHECK(simd_distance(nozzle(-.7f),nozzle(-.98f))>.05f);
    Track t=road();
    Input gas; gas.manual=true; gas.throttle=1;
    Race r;
    for(int bike=0;bike<BIKES();++bike){
        CHECK(bikeRedline(bike)==engineSpec(bikeList()[bike].engine).redline);
        r.mine=bike;
        r.startMode(t,MODE_DRAG,1,0,0,13);
        float lift=0;
        for(int i=0;i<240;i++){ r.step(gas); lift=std::max(lift,r.wheelie); }
        CHECK(lift>.035f);
        CHECK(r.b[0].speed>10);
    }
    r.mine=STARTER_BIKE;
    r.startMode(t,MODE_DRAG,2,0,0,2);
    CHECK(!r.manualGear&&r.usesManualGears());
    CHECK(riderList()[r.b[1].who].name=="DIESEL"&&r.b[1].tanks==1);
    auto& me=r.b[0];
    const auto& spec=bikeList()[me.bike];
    me.speed=spec.top()*transmission(spec.engine).gear[1]*.88f;
    Input up=gas,down=gas; up.shiftUp=true; down.shiftDown=true;
    r.step(up); CHECK(r.perfectShifts==1&&me.gear==2);
    r.step(down); CHECK(me.gear==2);
    for(int i=0;i<10;i++){
        for(int j=0;j<16;j++) r.step(gas);
        me.speed=spec.top()*transmission(spec.engine).gear[1]*.88f;
        r.step(down);
        for(int j=0;j<16;j++) r.step(gas);
        me.speed=spec.top()*transmission(spec.engine).gear[1]*.88f;
        r.step(up);
    }
    CHECK(r.perfectShifts==1&&r.shiftBoost==0);
    me.prog=310; r.resetDrag(0,20);
    r.fall(0,-1,v3(1,2,0));
    for(int i=0;i<170;i++) r.step(gas);
    CHECK(me.state==RIDING&&fabsf(me.z-CityGrid::DRAG_Z)<3&&fabsf(me.prog-310)<12);
    me.prog=969; r.resetDrag(0,56);
    for(int i=0;i<360;i++) r.step(gas);
    CHECK(me.done>0&&me.speed==0&&me.x<CityGrid::DRAG_X1&&fabsf(me.z-CityGrid::DRAG_Z)<3);
    r.fuelEnabled=true; r.fuel=0;
    r.startMode(t,MODE_DRAG,1,0,0,71);
    r.b[0].speed=15;
    for(int i=0;i<120;i++){ Input p=gas; p.clutch=(i/12)%2; p.nitro=true; r.step(p); }
    CHECK(r.b[0].speed<=15&&r.b[0].nitro==0&&r.wheelie==0);
    r.fuelEnabled=false;
    t.def=trackList()[1];
    r.startMode(t,MODE_DRIFT,1,0,0,1,10000,1000);
    Input lock=gas; lock.throttle=0; lock.rearBrake=1;
    r.b[0].speed=29;
    for(int i=0;i<120;i++) r.step(lock);
    CHECK(r.driftChain==0&&r.driftScore==0&&r.fuel==0&&r.styleScore==0);
    r.driftChain=800; r.driftMul=2; r.driftHoldT=1.65f;
    r.b[0].speed=0;
    Input coast; coast.manual=true;
    for(int i=0;i<220;i++) r.step(coast);
    CHECK(r.driftChain==0&&r.driftScore==1600);
    CHECK(!r.usesManualGears()&&r.b[0].place==2);
    r.driftChain=4200; r.driftMul=2; r.driftHoldT=1;
    r.b[0].speed=15; r.b[0].prog=r.targetDist-.05f;
    const float priorStyle=r.styleScore;
    r.step(coast);
    CHECK(r.b[0].done>0&&r.b[0].place==1&&r.driftScore==10000&&r.driftChain==0);
    CHECK(fabsf(r.styleScore-priorStyle-1050.f)<.01f);
    r.step(coast);
    CHECK(r.driftScore==10000&&r.b[0].place==1);
    r.startMode(t,MODE_SPRINT,4,0,0,4,2400,1000);
    r.enablePatrol();
    CHECK(r.fieldSize()==4&&r.b[COP()].state==AWAY);
    r.copAt=0; r.b[0].speed=25;
    r.step(gas);
    CHECK(r.b[COP()].state==RIDING&&r.b[0].place==4);
    CHECK(r.b[4].state==AWAY);
    std::puts("OK: persistence, drivetrain, stunts, drag, drift, fuel and patrol");
}
