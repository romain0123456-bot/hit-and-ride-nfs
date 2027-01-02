// Underground Moto game loop: Home, Garage Tuning Shop, Crews, Missions, Riding (Free Roam/Circuit/Sprint/Drag/Outrun), Pause, Result & Persistent FM Radio.
#include "game.h"
#include "winter.h"
#include "nicechateau.h"
#include "stunt.h"
#include "nicecape.h"
#include <filesystem>
#include <fstream>
#include <sstream>
#include <thread>
static std::string clockText(float s){ if(s<=0) return "--:--.--"; char b[32]; int m=int(s/60); snprintf(b,sizeof b,"%d:%05.2f",m,s-m*60); return b; }
static float smooth01(float x){ x=std::clamp(x,0.f,1.f); return x*x*(3-2*x); }

// ================================================================ player career stats
static void score(std::map<std::string,float>&n,const Race&r,const Event&e){
    auto add=[&](const char*k,float v=1){ n[std::string("st_")+k]+=v; };
    if(e.kind==GO) add("races");
    if(e.kind==FELL&&e.rider==0) add("falls");
    if(e.rider!=0) return;
    if(e.kind==HIT_CAR) add("cars");
    if(e.kind==BOOST) add("boosts");
    if(e.kind==NEAR_MISS) add("nearmiss");
    if(e.kind==PERFECT_SHIFT) add("pshifts");
    if(e.kind==OUTRUN_WIN) add("outruns");
    if(e.kind==BUSTED) add("busted");
    if(e.kind==ESCAPED) add("escaped");
    if(e.kind==FINISH){ const int p=r.b[0].place; add("ended"); add("places",float(p)); if(p<4) add(p==1?"p1":p==2?"p2":"p3"); }
}
static void score(std::map<std::string,float>&n,const Race&r,float h){
    const Body&b=r.b[0]; if(r.clock<=0||b.state!=RIDING||b.done||r.busted) return; const float v=fabsf(b.speed); n["st_m"]+=v*h; n["st_s"]+=h; if(r.roam){ n["st_free_m"]+=v*h; n["st_free_s"]+=h; } float&top=n["st_top"]; top=std::max(top,v*3.6f);
}
static std::vector<std::string> ridesIn(const std::string&folder){ std::vector<std::string> v; std::error_code no; for(auto&f:std::filesystem::directory_iterator(folder,no)) if(f.path().extension()==".bin") v.push_back(f.path().string()); return v; }
std::map<std::string,float> countRides(const std::string&folder){ return countRides(ridesIn(folder)); }
std::map<std::string,float> countRides(const std::vector<std::string>&files){
    std::map<std::string,float> n; for(auto&f:files){ RideReader r; if(!r.open(f)||r.old) continue; Race g; int began=0, over=0; while(r.next(g)){ for(auto&e:g.events){ score(n,g,e); began+=e.kind==GO; over+=(e.kind==FINISH||e.kind==BUSTED)&&e.rider==0; } score(n,g,1/60.f); } if(began>over) n["st_left"]+=float(began-over); } return n;
}

// Only the main thread touches save data, even when quitting mid-load.
void Game::background(std::function<void()> job){
    workers.emplace_back(std::async(std::launch::async,[job=std::move(job)]{
#ifdef __APPLE__
        @autoreleasepool { job(); }
#else
        job();
#endif
    }));
}
void Game::finishJobs(bool waitAll){
    auto done=[&](auto& task){
        return waitAll||task.wait_for(std::chrono::seconds(0))==std::future_status::ready;
    };
    for(auto it=workers.begin();it!=workers.end();){
        if(!done(*it)){ ++it; continue; }
        it->get();
        it=workers.erase(it);
    }
    sound.collectSongs();
    if(rideStats.valid()&&done(rideStats)){
        for(const auto& [key,value]:rideStats.get()){
            if(key=="st_top") save.n[key]=std::max(save.n[key],value);
            else save.n[key]+=value;
        }
        save.n["st_from"]=1;
        save.store();
    }
}

void Game::setRadio(int idx, bool announce){
    const auto&RL=radioList(); const int n=int(RL.size());
    radioIdx=((idx%n)+n)%n; save.n["radio"]=float(radioIdx); save.store();
    const RadioStation&st=RL[size_t(radioIdx)];
    if(announce) radioToastT=4.2f;
    if(st.songId[0]=='\0'){
        ++radioJob;
        sound.musicOn=0; save.n["music"]=0; save.store(); loadedRadio=radioIdx;
        if(announce) sound.play(Sound::CLICK,.8f);
        return;
    }
    const float volMusic=std::clamp(save.get("vol_music",4.f),0.f,4.f)*.25f;
    sound.musicOn=volMusic; save.n["music"]=1; save.store();
    if(loadedRadio==radioIdx){ if(announce) sound.play(Sound::CLICK,.8f); return; }
    loadedRadio=radioIdx;
    const int myJob=++radioJob; const std::string sid=st.songId, dir=cacheOf(root), assetsDir=root+"/assets";
    auto load=[this,myJob,sid,dir,assetsDir]{
        if(radioJob.load()!=myJob) return;
        auto tunes=radioTunesFor(sid,assetsDir,dir);
        if(radioJob.load()==myJob&&!tunes.empty()) sound.songs(std::move(tunes));
    };
    if(wait) load();
    else background(load);
    if(announce) sound.play(Sound::CLICK,.8f);
}

static int hourToTod(float h){
    h = fmodf(fmodf(h, 24.f) + 24.f, 24.f);
    if(h >= 5.5f && h < 9.0f) return TOD_MORNING;
    if(h >= 9.0f && h < 17.5f) return TOD_DAY;
    if(h >= 17.5f && h < 20.5f) return TOD_SUNSET;
    return TOD_NIGHT;
}

// ================================================================ worlds build in the background; radio keeps playing uninterrupted
void Game::ask(int i,int timeOfDay,bool models){
    std::unique_lock<std::mutex> lock(nextMu);
    if(asked==i&&!models) return;
    asked=i; askedTod=timeOfDay; ready=false; next.reset(); prog=0;
    const int myJob=++worldJob;
    const TrackDef def=trackList()[size_t(i)];
    lock.unlock();
    auto job=[this,models,myJob,def,i,timeOfDay]{
        if(models){ step="Chargement des motos & du garage"; prog=.05f; R.loadModels(); }
        auto w=R.build(def,[&](float f,const char*s){ if(worldJob.load()==myJob){ prog=.20f+f*.80f; step=s; } });
        if(worldJob.load()==myJob){
            std::lock_guard<std::mutex> lk(nextMu);
            if(worldJob.load()!=myJob) return;
            next=w; nextTrack=i; nextTod=timeOfDay; ready=true;
        }
    };
    if(wait) job(); else background(job);
}

void Game::start(){
    // Dedicated Underground Moto Story Mode save file (never inherits locked bikes from original Hit & Ride)
    save.load(home+"/underground_save.txt"); splitParts();
    if(!save.s.count("name")&&!wait){
        Save legacy; legacy.load(home+"/save.txt");
        if(legacy.s.count("name")) save.s["name"]=legacy.s["name"];
        if(legacy.s.count("number")) save.s["number"]=legacy.s["number"];
    }
    R.ui.setPic(11,root+"/assets/cards/logo.png"); R.ui.setPic(8,root+"/assets/menu/atlas.png"); R.ui.setPic(9,root+"/assets/menu/bikes.jpg"); if(wait) save.file="";
    if(!save.n.count("cash")) save.n["cash"]=500;
    if(save.s.count("name")) myName=save.s["name"]; if(save.s.count("number")) myNumber=save.s["number"]; setMe(myName,myNumber);
    if(wait) for(auto*k:{"roam","cam","traffic","mode","tod","hour","cycle","manual_gear"}) save.n.erase(k);
    gameMode=std::clamp(int(save.get("mode",float(MODE_ROAM))),0,MODE_COUNT-1);
    roam=(gameMode==MODE_ROAM);
    tod=std::clamp(int(save.get("tod",float(TOD_DAY))),0,TOD_COUNT-1);
    dayTime=save.n.count("hour")?fmodf(fmodf(save.get("hour",11.5f),24.f)+24.f,24.f):todToHour(tod);
    tod=hourToTod(dayTime);
    cycleMode=std::clamp(int(roundf(save.get("cycle",1.f))),0,2);
    autoCycle=(cycleMode==1);
    if(cycleMode==2){ dayTime=23.25f; tod=TOD_NIGHT; }
    weatherCycle.advance(0.f,cycleMode,true);
    // Story Mode starts without a gang (-1) until the player completes Mission 1 and joins one
    crew=save.n.count("crew")?std::clamp(int(save.n["crew"]),-1,CREW_COUNT-1):-1;
    manualGear=save.get("manual_gear",0)>.5f;
    race.fuel=std::clamp(save.get("fuel",1.f),0.f,1.f);
    radioIdx=std::clamp(int(save.get("radio",0)),0,int(radioList().size())-1);
    const float volFx=std::clamp(save.get("vol_fx",4.f),0.f,4.f)*.25f;
    const float volMusic=std::clamp(save.get("vol_music",4.f),0.f,4.f)*.25f;
    sound.fxOn=volFx;
    sound.musicOn=(radioIdx!=RADIO_OFF_IDX()&&save.get("music",1)>.5f)?volMusic:0.f;
    loadVoices(root);
    if(!wait) sound.start();
    looks.clear();
    for(size_t i=0;i<riderList().size();i++){
        const auto&w=riderList()[i];
        const bool isCop=(int(i)==COP());
        float3 nc=(!isCop&&w.crew>=0&&w.crew<CREW_COUNT)?crewList()[size_t(w.crew)].colour*.92f:v3(0,0,0);
        Look lk={w.paint,w.suit,w.trim,nc,0};
        if(!isCop&&i>0){
            lk.finish=(i%3==1)?3:2; // metallic & pearlescent rival street bikes
            lk.vinylCol=(w.crew>=0)?((w.crew*2+1)%int(accentList().size())):1;
            lk.rimCol=(i%2==0)?lk.vinylCol:0;
            lk.rimNeon=(i%3==0)?1:0;
        }
        looks.push_back(lk);
    }
    // Reinforcements share the patrol uniform; slot 2 (Heat 3 Interceptor) wears dark-navy stealth livery.
    for(int i=1;i<Pursuit::units+Pursuit::blockers;++i){
        Look pl=looks[COP()];
        if(i==2){ pl.paint=v3(.05f,.09f,.18f); pl.trim=v3(.10f,.72f,1.f); }
        looks.push_back(pl);
    }
    if(wait) for(auto i=save.n.begin();i!=save.n.end();) i=i->first=="bike"||i->first.rfind("paint_",0)==0?save.n.erase(i):std::next(i);
    if(bike<0) bike=std::clamp(int(save.get("bike",float(STARTER_BIKE))),0,BIKES()-1);
    if(!ownsBike(bike)) bike=STARTER_BIKE;
    lastOwnedBike=bike; freeBikeIdx=bike;
    if(colour>=0) save.n["paint_"+bikeList()[size_t(bike)].id]=float(colour);
    pick=save.n.count("track")?std::clamp(int(save.n["track"]),0,int(trackList().size())-1):townTrack();
    if(first>=0) pick=first; else if(!wait&&demo==ME) pick=townTrack();          // the home screen is a terrace above the town
    // Select first uncompleted mission by default for the Story Mission Tracker
    activeMission=nextMission();
    for(size_t i=0;i<trackList().size();i++) R.ui.setPic(int(i),root+"/assets/cards/"+trackList()[i].id+".jpg");
    setRadio(radioIdx,false);
    ask(pick,tod,true);
    if(!wait&&!save.n.count("st_from")){
        rideStats=std::async(std::launch::async,[files=ridesIn(home+"/rides")]{ return countRides(files); });
    }
}

void Game::go(std::function<void()> f){ if(wipe<0){ wipe=0; then=f; sound.play(Sound::WHOOSH,.8f); } }
static const float BEST[4]={580,2780,1780,320};          // Promenade des Anglais coastal showcase for Nice — Côte d'Azur
const vue::Vue* Game::viewOf() const {
    if(runningMission<0||runningMission>=int(missionList().size())||!R.w||!R.w->trk.town||!R.w->trk.town->real) return nullptr;
    const MissionSpec&m=missionList()[size_t(runningMission)]; return m.trackId==R.w->trk.def.id&&m.mode==gameMode?vue::of((std::string(m.id)+(leg&&m.back>0?"b":"")).c_str()):nullptr;
}
bool Game::postcard() const { return (page==RIDE||page==PAUSED)&&viewOf()&&!race.b.empty()&&race.clock<vue::LOOK; }
bool Game::onSquare() const { return runningMission>=0&&R.w&&std::string(R.w->trk.def.route)=="vieux"; }          // the second mission: it ends beside the old town, with the view of Place Rossetti
bool Game::twoLegs() const { return runningMission>=0&&runningMission<int(missionList().size())&&missionList()[size_t(runningMission)].back>0&&R.w&&R.w->trk.turnBack>0&&R.w->trk.def.route==missionList()[size_t(runningMission)].route; }          // there, a halt, and back
int Game::onHeights() const { const std::string way=runningMission>=0&&R.w?R.w->trk.def.route:""; return way=="alban"?1:way=="cimiez"?2:way=="observatoire"?3:0; }          // missions 18 to 20
bool Game::vista() const { return (winter::on()||onSquare()||onHeights()||halfway)&&page==RESULT&&!tvFull&&!race.b.empty()&&race.b[0].done>0; }
void Game::attract(float from){
    leg=0; halfway=false;
    terrace=from<0&&demo==ME&&R.w->trk.town&&R.w->trk.town->real; winter::on()=terrace;          // home: the winter sunset seen from the Château
    if(from<0&&demo==ME&&!wait) pick=townTrack();
    page=HOME; pageT=0; homeRow=0; freeBike=false; runningMission=-1; activeMission=nextMission(); if(!ownsBike(bike)) bike=ownsBike(lastOwnedBike)?lastOwnedBike:STARTER_BIKE;
    race.roam=false; tape=nullptr; tail=0; tv.clear(); tvFull=false; dress();
    uint32_t sd=seed?seed:uint32_t(arc4random()|1);
    race.startMode(R.w->trk,MODE_CIRCUIT,COP(),0,vehicles(),sd,0,0); race.laps=0; race.clock=5;
    float s=from>=0?from:BEST[std::clamp(R.w->trk.def.biome,0,3)];
    for(int i=0;i<int(race.b.size());i++){ Body&b=race.b[i]; float q=s+(i?6+i*7.5f:0); b.gear=4; b.prog=q; race.place(b,q,i?(i%2?1.9f:-1.9f):.9f,33); b.hp=1; b.safe=i?1:1e9f; race.mind[i].rest=1+i*.7f; }
    was=race; view=race;
    cam=POSTER; rig={}; lastShot=-1; slowT=0; cut=true;
}

// behind the home screen: the player's bike on the terrace of the Château, the balustrade, the bay and the sun going down
void Game::terraceScene(){
    if(view.b.empty()) return;
    constexpr float D=float(M_PI)/180;
    const float2 at=chateau::rim(250.f,13.f); Body&b=view.b[0];
    race.placeAt(b,at.x,at.y,120.f*D,0.f,chateau::H+1.f); b.bike=bike; b.who=0; b.state=RIDING; b.lean=b.steer=b.pitch=b.brake=b.nitro=b.throttle=0; b.rpm=.22f; b.air=false;
    for(size_t i=1;i<view.b.size();i++) view.b[i].state=AWAY;
    view.car.clear();
    const float k=cosf(pageT*.22f), c=(251.f-7.f*k)*D, l=(238.f-6.f*k)*D, dist=4.5f+.5f*k;          // the camera swings slowly round the bike
    shot.eye=v3(at.x-sinf(c)*dist,chateau::H+2.5f,at.y-cosf(c)*dist); shot.at=shot.eye+v3(sinf(l)*100,-11.f,cosf(l)*100); shot.fov=52; shot.roll=0;
}
// the bike being chosen for a ride or a race, on the lift of the workshop
void Game::stageBike(){
    if(!R.w) return;
    if(stageWorld!=R.w.get()||stage.b.empty()){ stageWorld=R.w.get(); stage.startMode(R.w->trk,MODE_ROAM,BIKES(),0,0,1,0,0); stage.laps=0; stage.clock=1; for(int i=0;i<BIKES();i++) stage.b[size_t(i)].bike=i; }
    stageLooks.resize(size_t(BIKES())); const GaragePose g=garagePose(9.f,false);
    for(int i=0;i<BIKES();i++){
        Body&b=stage.b[size_t(i)]; b.state=i==freeBikeIdx?RIDING:AWAY; stageLooks[size_t(i)]=lookOf(i);
        if(i!=freeBikeIdx) continue;
        b.x=g.x; b.y=g.y; b.z=g.z; b.yaw=g.yaw+.28f*sinf(t*.35f); b.grade=0; b.lean=g.lean; b.steer=g.steer; b.pitch=0; b.speed=0; b.wheel=0; b.brake=b.nitro=b.throttle=0; b.weapon=FIST; b.who=0; b.air=false; b.rpm=.2f;
    }
    stageStudio.zoom=1.7f; stageStudio.mood=0; stageStudio.flame=0;
}

void Game::launchMission(int idx){
    const auto&ML=missionList(); if(idx<0||idx>=int(ML.size())) return;
    freeBike=false; leg=0; halfway=false; runningMission=activeMission=idx; const MissionSpec&m=ML[size_t(idx)];
    gameMode=m.mode; roam=(gameMode==MODE_ROAM); tod=m.tod; dayTime=todToHour(tod);
    save.n["mode"]=float(gameMode); save.n["tod"]=float(tod); save.n["hour"]=dayTime; save.store();
    for(int i=0;i<int(trackList().size());i++) if(trackList()[size_t(i)].id==m.trackId){ pick=i; break; }
    panel=NOTHING; top=false;
    if(loaded==pick) go([&]{ ride(); });
    else { launchPending=true; ask(pick,tod,false); say("CHARGEMENT : "+std::string(m.title),3.0f); }
}

void Game::launchChrono(int trackIdx, bool freeMode){
    const int nTracks=int(trackList().size());
    pick=std::clamp(trackIdx,0,std::max(0,nTracks-1));
    freeBike=freeMode; runningMission=-1; gpsPoi=-1;
    gameMode=MODE_CHRONO; roam=false; returnS=-1.f; hasReturnPos=false;
    save.n["mode"]=float(MODE_CHRONO); save.n["roam"]=0.f; save.store();
    panel=NOTHING; top=false;
    if(loaded==pick) go([&]{ ride(); });
    else { launchPending=true; ask(pick,tod,false); say("CHARGEMENT : CHRONO "+trackList()[size_t(pick)].name,2.6f); }
}

void Game::ride(){
    if(halfway){ halfway=false; leg=1; } else if(leg&&(runningMission<0||(!race.b.empty()&&race.b[0].done>0&&race.b[0].place==1))) leg=0;          // home after the halt; a lost way home is tried again from the halt
    if(!freeBike){
        if(!ownsBike(bike)) bike=ownsBike(lastOwnedBike)?lastOwnedBike:STARTER_BIKE;
        lastOwnedBike=bike;
    }
    page=RIDE; pageT=0; panel=NOTHING; nearPoi=-1; launchPending=false; job={}; dress();
    winter::on()=runningMission==0&&R.w->trk.town&&R.w->trk.town->real;          // the first mission: a winter evening, up to the top of the Château
    if(winter::on()){ dayTime=winter::START; tod=hourToTod(dayTime); }
    else if(onSquare()&&cycleMode!=2){ dayTime=todToHour(TOD_SUNSET); tod=hourToTod(dayTime); }     // the second mission is an evening: the clock waits for the arrival
    lastCashGain=0; lastRepGain=lastStyleRep=0; lastMissionWon=false; lastRankUp.clear(); lastDistrict.clear();
    lastChronoMedal=0; lastChronoNewBest=false; lastChronoPrevBest=0.f;
    int useMode=gameMode; float distOrLaps=0, atS=0; int nRiders=int(riderList().size());
    {   // the town: a mission is driven on its own loop through the streets, everything else on the long lap
        const MissionSpec*m=runningMission>=0&&runningMission<int(missionList().size())?&missionList()[size_t(runningMission)]:nullptr;
        R.w->trk.reroute(m&&m->trackId==R.w->trk.def.id&&m->mode==useMode?m->route:"");
    }
    if(runningMission>=0&&runningMission<int(missionList().size())){
        const MissionSpec&m=missionList()[size_t(runningMission)];
        if(m.trackId==R.w->trk.def.id&&m.mode==useMode){ distOrLaps=m.distOrLaps; atS=m.startS; nRiders=std::min(COP(),m.rivals+1);
            if(!twoLegs()) leg=0; else if(leg){ atS=R.w->trk.turnBack+70; distOrLaps=m.back; } }
    }
    if(useMode==MODE_ROAM){
        nRiders=5;                                       // player + 4 roaming crew riders around the city!
        if(returnS>=0.f&&R.w->trk.def.biome==CITY&&!hasReturnPos){ atS=returnS; returnS=-1.f; }
    } else if(useMode==MODE_DRAG||useMode==MODE_OUTRUN){ nRiders=2; }
    else if(useMode==MODE_DRIFT||useMode==MODE_CHRONO||useMode==MODE_STUNT){ nRiders=1; }
    const vue::Vue*V=viewOf(); if(V){ dayTime=V->hour; tod=hourToTod(dayTime); }
    const float waitT=V?vue::WAIT:(useMode==MODE_ROAM||useMode==MODE_OUTRUN)?0.f:((useMode==MODE_DRAG||useMode==MODE_DRIFT||useMode==MODE_CHRONO||useMode==MODE_STUNT)?4.2f:5.4f);
    race.manualGear=manualGear;
    race.fuelEnabled=(demo==ME&&!wait&&!freeBike&&!twoLegs()&&onHeights()!=3);          // the long ways to Cap Ferrat and down from the Observatory are ridden on one tank
    race.trafficHour=dayTime;
    // The tank stays untouched in exhibition modes. Race::move gates consumption.
    race.startMode(R.w->trk,useMode,nRiders,waitT,vehicles(),seed?seed:uint32_t(arc4random()|1),distOrLaps,atS);
    if(runningMission>=0) race.prepareRivals(runningMission);
    if((runningMission>0&&(useMode==MODE_CIRCUIT||useMode==MODE_SPRINT))||
       (race.roam&&race.openCity()&&!freeBike&&demo==ME&&!wait)) race.enablePatrol();
    if(race.openDrag()) looks[1]=looks[race.b[1].who];
    if(useMode==MODE_ROAM&&R.w->trk.def.biome==CITY&&hasReturnPos&&returnTown==R.w->trk.def.id&&!race.b.empty()){
        race.placeAt(race.b[0],returnX,returnZ,returnYaw,0.f);
        hasReturnPos=false; returnS=-1.f;
    }
    roam=race.roam;
    if(useMode==MODE_ROAM){ race.clock=race.b[0].lapT0=3; tally("free"); autoSetGps(); }
    else if(useMode==MODE_OUTRUN&&!V){ race.clock=race.b[0].lapT0=1; }
    race.help=save.get("help")>.5f; person={}; person.fights=false;
    lapList.clear(); record=haveDelta=false; deltaT=toastT=slowT=lostT=wrongT=0; placeWas=0; placeT=9;
    const std::string id=R.w->trk.key(); best0=roam?0:save.get("best_"+id); for(int k=0;k<2;k++) split[k]=0;
    cam=save.get("cam")>.5f?EYES:CHASE; rig={}; lastShot=-1; cut=true;
    save.n["track"]=float(pick); save.n["mode"]=float(useMode); save.store();
    tv.clear(); tvFull=false; tail=0; tape=nullptr;
    if(!roam){ tape=std::make_shared<Tape>(); tape->roll(race,paintNow(bike)); }
    was=race; view=race;
    unsaved.clear(); steps=0;
    radioToastT=3.2f;
}

bool Game::reel(const std::string&file,int most){ auto t=std::make_shared<Tape>(); RideReader r; if(!t->load(file)||!r.open(file)||r.old) return false; ride(); tape=nullptr; const int paintIdx=std::clamp(r.h.paint-1,0,int(paintList().size())-1); const Paint&p=paintList()[size_t(paintIdx)]; looks[0]=r.version>=6?lookFor(bike,r.tuning(),paintIdx):Look{p.paint,p.suit,p.trim}; page=RESULT; pageT=9; tvFull=true; tv.cut(t,R.w,most,true); return tv.state==2; }
void Game::jump(float s){ if(page==HOME){ attract(s); return; } race.clock=std::max(race.clock,5.f); for(int i=0;i<field();i++){ Body&b=race.b[i]; float q=s+(i?(i-3)*8.f:0); b.prog=q; b.lap=int(q/R.w->trk.len); b.sect=std::clamp(int((q/R.w->trk.len-b.lap)*3),0,2); b.gear=4; race.place(b,q,i?(i%2?2.f:-2.f):0,i?36:38); b.hp=1; } cut=true; rig={}; lastShot=-1; }
bool Game::over(float x,float y,float w,float h){ bool o=mouse.x>=x&&mouse.x<=x+w&&mouse.y>=y&&mouse.y<=y+h; hot|=o; return o; }
void Game::setCam(int c){ cam=c; rig.fresh=true; cut=true; save.n["cam"]=c==EYES; save.store(); }
void Game::setHelp(bool on){ race.help=on; save.n["help"]=on; save.store(); }

int Game::pauseRow(float2 pos) const {
    const float top=pos.y-206.f;
    if(fabsf(pos.x-R.ui.W*.5f)>326.f || top<0 || top>=720.f || fmodf(top,60.f)>49.f) return -1;
    return int(top/60.f);
}
void Game::update(float dt,const Keys&k){
    finishJobs(false);
    if(thumps.size()>40) thumps.clear(); t+=dt; pageT+=dt; mouse=k.mouse; click=k.click; pad=k.pad;
    for(float&x:shake) x=page==RIDE?std::max(0.f,x*expf(-dt*7)-dt*.15f):0;
    hot=false; auto hit=[&](int a,int b=-1){ for(int p:k.pressed) if(p==a||p==b) return true; return false; };
    const bool busy=wipe>=0;
    if(page!=RIDE&&k.pressed.size()) thumps.push_back({.22f,.22f,130,.035f});
    if(page!=PAUSED){ toastT-=dt; deltaT-=dt; placeT+=dt; slowT=std::max(0.f,slowT-dt); radioToastT=std::max(0.f,radioToastT-dt); }
    // Global live FM Radio controls (J/K always switch radio; Q/E also switch radio outside Manual/Drag riding & Garage)
    if(!typing){
        if(hit(K_M)){
            if(sound.musicOn>.05f){ sound.musicOn=0; save.n["music"]=0; save.store(); say("RADIO COUPÉE",1.6f); }
            else {
                if(save.get("vol_music",4.f)<.5f) save.n["vol_music"]=4.f;
                const float vm=std::clamp(save.get("vol_music",4.f),0.f,4.f)*.25f;
                if(radioIdx==RADIO_OFF_IDX()) setRadio(0,true);
                else { sound.musicOn=vm; save.n["music"]=1; save.store(); radioToastT=3.2f; }
            }
        }
        const bool qeIsShift=(page==RIDE&&race.usesManualGears());
        if(hit(K_J)||hit(K_K)){ setRadio(radioIdx+(hit(K_K)?1:-1),true); }
        else if(page!=SHED&&!qeIsShift&&(hit(K_Q)||hit(K_E))){ setRadio(radioIdx+(hit(K_E)?1:-1),true); }
    }
    const bool rideOverlay=(page==RIDE&&(panel==WORLDMAP||panel==PUB||panel==MEET));
    struct Ear{ Game&g; float dt; bool soft; ~Ear(){ if(g.page==SHED) g.race.playerTune=g.styleDraftOn&&g.styleDraftBike==g.bike?g.styleDraftTune:g.tuningOf(g.bike); const bool turb=g.race.playerTune.level[UP_TURBO]>=1; const bool inTun=(g.R.w&&g.R.w->trk.def.biome==CITY&&!g.seen().b.empty()&&cityGrid().inTunnel(g.seen().b[0].x,g.seen().b[0].z)); const bool rainOn=(g.weatherCycle.rain>.15f); if(g.page==SHED) g.sound.listen(g.race,g.shot.eye,g.shot.at,dt,1,.12f,.68f,g.cut,g.bike,turb,false,false); else if(!g.seen().b.empty()) g.sound.listen(g.seen(),g.shot.eye,g.shot.at,dt,g.page==HOME?.32f:(g.page==PAUSED||soft)?0:1,g.page==HOME?.35f:(g.page==PAUSED||soft)?.70f:g.slowT>.2f||(g.onTv()&&g.tv.pace()<.6f)?.35f:0,(g.page==PAUSED||soft)?.65f:1,g.cut,-1,turb,inTun,rainOn); } } ear{*this,dt,rideOverlay};
    if(ready){
        std::shared_ptr<World> w; int lt=asked, ltod=askedTod;
        { std::lock_guard<std::mutex> lk(nextMu); w=std::move(next); lt=nextTrack; ltod=nextTod; ready=false; }
        if(w){
            if(launchPending){
                launchPending=false;
                // Keep previous World alive until the wipe midpoint so race.trk NEVER dangles!
                auto swapAndRide=[this,w,lt,ltod]{
                    R.w=w; loaded=lt; loadedTod=ltod;
                    ride(); dim=0;
                };
                if(wipe<0) go(swapAndRide);
                else swapAndRide();
            } else if(page==LOADING){
                auto swapAndAttract=[this,w,lt,ltod]{
                    R.w=w; loaded=lt; loadedTod=ltod;
                    attract(); dim=1;
                };
                if(wipe<0) go(swapAndAttract);
                else swapAndAttract();
            } else if(page==SHED){
                R.w=w; loaded=lt; loadedTod=ltod; shed(shopKind); dim=1;
            } else {
                R.w=w; loaded=lt; loadedTod=ltod; attract(); dim=1;
            }
        }
    }
    if(wipe>=0){ float w0=wipe; wipe+=dt/.75f; if(w0<.5f&&wipe>=.5f&&then){ auto f=then; then=nullptr; f(); } if(wipe>=1) wipe=-1; }
    dim+=((page==HOME&&(loaded!=pick)?.85f:0.f)-dim)*(1-expf(-dt*7));
    if(page==LOADING||!R.w) return;
    // Live accelerated 24h Mediterranean cycle or Rainy Neon Night preset
    const vue::Vue*held=page==RIDE||page==PAUSED||page==RESULT?viewOf():nullptr;      // a mission with a view keeps its hour
    const MissionSpec*away=!held&&(page==RIDE||page==PAUSED||page==RESULT)&&runningMission>=0&&runningMission<int(missionList().size())&&R.w?&missionList()[size_t(runningMission)]:nullptr;
    if(away&&(away->id[0]!='c'||R.w->trk.def.id!=away->trackId)) away=nullptr;          // a mission on an original circuit keeps its hour, too
    if(held){ dayTime=held->hour; if(held->until>0&&!race.b.empty()&&race.targetDist>0) dayTime+=(held->until-held->hour)*std::clamp(race.b[0].prog/race.targetDist,0.f,1.f); tod=hourToTod(dayTime); }          // down from the Observatory it goes from dusk to night
    else if(away){ dayTime=todToHour(away->tod); tod=away->tod; }
    else if(cycleMode==2&&!winter::on()){ dayTime=23.25f; tod=TOD_NIGHT; }
    else if(autoCycle&&!winter::on()&&!(onSquare()&&(page==RIDE||page==RESULT))&&!busy&&!rideOverlay&&(page==RIDE||page==HOME||page==SHED)){
        const float speedH=(page==RIDE)?(24.f/144.f):(24.f/180.f);
        dayTime=fmodf(dayTime+dt*speedH,24.f);
        tod=hourToTod(dayTime);
    }
    if(winter::on()&&!race.b.empty()){                   // the sun of the first mission sinks as one climbs, and after the arrival the town lights up
        if(page==RIDE&&race.targetDist>0) dayTime=std::max(dayTime>winter::DARK?winter::START:dayTime,winter::START+(winter::ARRIVE-winter::START)*std::clamp(race.b[0].prog/race.targetDist,0.f,1.f));
        else if(page==RESULT) dayTime=std::min(winter::DARK,dayTime+dt*(dayTime<17.12f?.007f:.025f));
        else if(page==PAUSED) {}
        tod=hourToTod(dayTime);
    }
    if(!busy&&!rideOverlay&&(page==RIDE||page==HOME||page==SHED)) weatherCycle.advance(dt,cycleMode);
    if(held&&held->rain<0&&cycleMode==1){ weatherCycle.rain=weatherCycle.wetness=0; weatherCycle.haze=1; rainHeld=true; } else
    if(held&&held->rain>0){ weatherCycle.rain=held->rain; weatherCycle.wetness=std::min(.92f,held->rain*1.05f); weatherCycle.haze=1.f+.55f*held->rain; rainHeld=true; }          // and its weather
    else if(rainHeld){ weatherCycle.advance(0.f,cycleMode,true); rainHeld=false; }
    show.fx.models=&R.models; show.fx.renderTime=t; show.fx.hour=page==HOME&&terrace?TERRACE_HOUR:dayTime;
    if(page==HOME&&!busy) homePage(k,dt);
    if(page==HOME&&panel==FREERIDE) stageBike();
    if(page==SHED){ shedPage(k,dt,busy); return; }
    if(page==RIDE&&frontT>=0){ frontPage(k,dt); return; }
    if(page==RIDE&&(panel==WORLDMAP||panel==PUB||panel==MEET)){ if(!busy) panelKeys(k); return; }
    if(page==PAUSED&&panel==LEAVE){ if(!busy) panelKeys(k); return; }
    if(page==PAUSED&&!busy){
        const int N=12;
        if(hit(K_UP,13)){ item=(item+N-1)%N; sound.play(Sound::CLICK); }
        if(hit(K_DOWN,1)){ item=(item+1)%N; sound.play(Sound::CLICK); }
        if(hit(K_LEFT,0)&&item==3){ setTod(tod+TOD_COUNT-1); sound.play(Sound::CLICK); }
        if(hit(K_RIGHT,2)&&item==3){ setTod(tod+1); sound.play(Sound::CLICK); }
        if(hit(K_LEFT,0)&&item==4){ setCycleMode(cycleMode+2); sound.play(Sound::CLICK); }
        if(hit(K_RIGHT,2)&&item==4){ setCycleMode(cycleMode+1); sound.play(Sound::CLICK); }
        if(hit(K_LEFT,0)&&item==5){ setRadio(radioIdx-1,true); }
        if(hit(K_RIGHT,2)&&item==5){ setRadio(radioIdx+1,true); }
        if((hit(K_LEFT,0)||hit(K_RIGHT,2))&&item==6&&race.mode!=MODE_DRAG){ setManualGear(!manualGear); sound.play(Sound::CLICK); }
        const int clicked=click?pauseRow(mouse):-1;
        if(clicked>=0) item=clicked;
        if(hit(K_TAB)){ page=RIDE; open(WORLDMAP); return; }
        if(hit(K_ESC)) page=RIDE;
        else if(hit(K_ENTER,K_SPACE)||clicked>=0){
            if(item==0) page=RIDE;
            if(item==1){ page=RIDE; open(WORLDMAP); }
            if(item==2) go([&]{ gone(); ride(); });
            if(item==3){ setTod(tod+1); sound.play(Sound::CLICK); }
            if(item==4){ setCycleMode(cycleMode+1); sound.play(Sound::CLICK); }
            if(item==5) setRadio(radioIdx+1,true);
            if(item==6&&race.mode!=MODE_DRAG){ setManualGear(!manualGear); sound.play(Sound::CLICK); }
            if(item==7) setCam(cam==EYES?CHASE:EYES);
            if(item==8) setHelp(!race.help);
            if(item==9) saveGame(true);
            if(item==10) go([&]{ gone(); attract(); });
            if(item==11) open(LEAVE);
        }
        return;
    }
    if(page==RIDE&&!busy&&hit(K_ESC)){ page=PAUSED; item=0; return; }
    if(page==RIDE&&!busy&&hit(K_TAB)){ open(WORLDMAP); return; }
    if(page==PAUSED||!race.trk||race.b.empty()) return;

    // Driving inputs: Throttle, separated Front/Rear Brakes, Clutch (Wheelie), Manual/Drag Gears, NOS, POI Entry & Outrun Challenge
    auto dn=[&](int a,int b){ return k.down.count(a)||k.down.count(b)?1.f:0.f; };
    Input in; in.manual=true;
    in.throttle=std::max(dn(K_UP,13),k.gas);
    in.frontBrake=std::max(dn(K_DOWN,1),k.brake);
    in.rearBrake=std::max(dn(K_SPACE,K_B),k.rearBrake);
    in.clutch=std::max(dn(K_SHIFT,K_SHIFT),k.clutch);
    in.brake=std::max(in.frontBrake,in.rearBrake*.55f);
    in.steer=std::clamp(dn(K_RIGHT,2)-dn(K_LEFT,0)+k.steer,-1.f,1.f);
    in.stick=k.steer!=0;
    if(page==RIDE&&!busy){
        if(hit(K_R)){
            if(race.outOfFuel&&race.fuelEnabled) refuelAtStation(true);
            else wantReset=true;
        }
        wantNitro|=hit(K_N);
        if(race.usesManualGears()){
            wantShiftUp|=hit(K_X,K_E);
            wantShiftDown|=hit(K_Z,K_Q);
        }
        wantChallenge|=hit(K_H,K_ENTER);
        if(hit(K_H)) flashT=.48f;
        if(hit(K_C)) setCam(cam==EYES?CHASE:EYES);
        if(hit(K_T)){ setTod(tod+1); sound.play(Sound::CLICK); say(dayClockText(),2.2f); }
    }
    flashT=std::max(0.f,flashT-dt);
    if(wantChallenge&&page==RIDE&&race.mode==MODE_ROAM){
        const int targetRival=race.nearRival>0?race.nearRival:race.rivalInvite;
        if(nearPoi>=0&&R.w&&R.w->trk.def.biome==CITY){ enterPoi(nearPoi); wantChallenge=false; return; }
        else if(targetRival>0&&race.challengeOutrun(targetRival,250.f)){ flashT=.55f; say("APPEL DE PHARES ! DUEL OUTRUN 250 M !",2.6f,true); }
    }
    wantChallenge=false;

    const float pace=page==RIDE&&slowT>0?lerpf(1,.28f,smooth01(slowT*2.2f)):1; race.events.clear(); acc=std::min(acc+dt*pace,.1f);
    race.rainWet=weatherCycle.wetness;
    race.trafficHour=dayTime;
    while(acc>=DT*.999f){
        acc-=DT; steps++;
        if(replay&&page==RIDE){ if(steps%2==0) was=race; if(steps%2==0&&!replay(race)){ replay=nullptr; page=RESULT; pageT=0; lastShot=-1; } if(steps%2==0) for(auto&e:race.events){ hear(race,e); happened(e); } if(steps%2==0){ for(size_t i=0;i<race.doll.size()&&i<was.doll.size();i++) for(int j=0;j<15;j++) race.doll[i].q[j]=race.doll[i].p[j]-(race.doll[i].p[j]-was.doll[i].p[j])*.5f; race.events.clear(); } continue; }
        in.reset=wantReset; in.nitro=wantNitro; in.shiftUp=wantShiftUp; in.shiftDown=wantShiftDown;
        wantReset=wantNitro=wantShiftUp=wantShiftDown=false;
        const size_t had=race.events.size(); was=race;
        race.step(page!=RIDE||demo==COMPUTER?race.rival(0):demo==PERSON?person.press(race):in);
        if(page==HOME) race.b[0].safe=1e9f;
        if(tape&&(page==RIDE||tail>0)){ unsaved.insert(unsaved.end(),race.events.begin()+had,race.events.end()); if(steps%2==0){ tape->add(race,unsaved); if(onStep) onStep(unsaved); unsaved.clear(); if(tail>0&&--tail==0){ tape->stop(); tv.cut(tape,R.w,5,wait&&!getenv("PUMP")); } } }
    }
    for(auto&e:race.events){ if(!onTv()) hear(race,e); if(e.kind==RESET&&e.rider==0&&!onTv()){ cut=true; rig.fresh=true; rig.around={}; } if(page==RIDE) happened(e); }
    if(page==RIDE&&demo==ME&&!replay) score(save.n,race,dt*pace);
    if(page==RIDE&&!replay) stepContract();
    if(page==RIDE){ watch(dt*pace); const Body&b=race.b[0]; if(b.state==RIDING&&(race.clock>0||race.burnout>.05f)){ const float slip=std::max(race.rearSlide,race.powerSlide); shake[1]=std::max(shake[1],std::min(.40f,b.off*fabsf(b.speed)*.014f+slip*.16f+race.burnout*.32f)); if(b.nitro>0) shake[0]=std::max(shake[0],.28f); } }
    if(page==HOME&&!terrace){ static const int plan[3]={POSTER,LOW,POSTER}; static const float end[3]={15,21,33}; if(pageT>=end[2]&&loaded==pick){ attract(); dim=1; } int s=0; while(s<2&&pageT>=end[s]) s++; if(s!=lastShot){ lastShot=s; cam=plan[s]; rig.fresh=true; cut=true; } }
    int mode=cam; if(page==RIDE&&race.clock<-3.1f){ mode=race.clock<-4.5f?GRID:LOW; if(mode!=lastShot){ rig.fresh=true; cut=true; } lastShot=mode; } else if(page==RIDE&&lastShot>=0){ rig.fresh=true; cut=true; lastShot=-1; }
    if(page==RESULT){ static const int plan[4]={ROADSIDE,DRONE,LOW,ROADSIDE}; int s=int(pageT/6); if(!onTv()&&s!=lastShot){ lastShot=s; cam=plan[s%4]; rig.fresh=true; cut=true; } mode=cam;
        if(pageT>1&&!busy){ if(tvFull){ if(hit(K_ESC,K_V)||hit(K_ENTER,K_SPACE)){ tvFull=false; sound.play(Sound::CLICK); } if(onTv()&&hit(K_RIGHT,2)) tv.show(tv.k+1); if(onTv()&&hit(K_LEFT,0)) tv.show(tv.k-1); } else if(hit(K_V)&&tv.state==2){ tvFull=true; tv.show(0); sound.play(Sound::CLICK); } else if(hit(K_ENTER,K_SPACE)) go([&]{ ride(); }); else if(hit(K_ESC)) go([&]{ attract(); }); }
        if(page==RESULT&&tv.state==2&&!vista()){ std::vector<Event> ev; if(tv.step(dt,ev)||tv.fresh){ tv.fresh=false; cut=true; tvT=0; } tvT+=dt; tv.view.events=ev; const float slow=dt*tv.pace(); shot=tv.camera(dt); show.step(tv.view,*R.w,slow,shot,cut,cycleMode==2); for(auto&e:ev) hear(tv.view,e); startLamps(tv.view); glow.insert(glow.end(),show.spr.begin(),show.spr.end()); return; } }
    if(race.b[0].state!=RIDING&&page!=HOME) mode=CRASH;
    if((page==HOME&&panel==SETTINGS)!=behind){ behind=!behind; rig.fresh=true; cut=true; } if(behind) mode=BACKVIEW;
    const float u=std::clamp(replay&&page==RIDE?(steps%2+acc/DT)*.5f:acc/DT,0.f,1.f); if(cut||was.b.size()!=race.b.size()) view=race; else { between(was,race,u,view); view.events=race.events; }
    const bool inTunNow=!view.b.empty()&&(R.w->trk.def.biome==CITY?
        cityGrid().inTunnel(view.b[0].x,view.b[0].z):R.w->trk.roofed(view.b[0].s));
    const float visRain=page==HOME&&terrace?0.f:weatherCycle.visibleRain(inTunNow);
    if(page==RIDE){ if(race.b[0].state!=RIDING||race.clock<-3.1f) rig.around={}; else rig.around.step(k.camX,k.camY,race.b[0].speed,cam==EYES,dt); }          // the right stick looks round, in real time even in slow motion
    shown=mode; shot=cameraFor(view,0,mode,rig,dt*pace,t);
    if(vista()&&onSquare()){                               // the second mission has arrived: Place Rossetti, the terraces, the fountain, the cathedral and its bell tower
        const float a=sinf(pageT*.10f); const float ground=cityGrid().elevation(812.f,-208.f); shot.eye=v3(841.5f-1.5f*a,ground+4.6f,-194.5f-1.2f*a); shot.at=v3(812.f,ground+8.5f,-208.5f+2.5f*a); shot.fov=66; shot.roll=0; if(!wasVista) cut=true; }
    else if(vista()&&halfway){                             // from the garden of the villa: the bay of Beaulieu, its cliffs and the boats at anchor
        const float a=(39.f+9.f*sinf(pageT*.16f))*float(M_PI)/180; shot.eye=v3(cape::X+14.f,cape::H+4.4f,cape::Z-1.f); shot.at=shot.eye+v3(sinf(a)*100,-9.f,cosf(a)*100); shot.fov=60; shot.roll=0; if(!wasVista) cut=true; if(pageT>12&&wipe<0&&!busy) go([&]{ ride(); }); }
    else if(vista()&&onHeights()){                         // the arrivals of the three heights: the rade at daybreak, the square by night, the lights of the Promenade
        struct Spot { float x,z,h,tx,tz,th,fov; }; static const Spot AT[3]={{2788,206,4.2f,2990,160,-16,62},{292,-100,13.f,356,-240,3,62},{60,-470,14.f,-420,-500,6,62}}; const Spot&q=AT[onHeights()-1];
        const float a=sinf(pageT*.12f),ground=cityGrid().elevation(q.x,q.z); const float2 d=simd_make_float2(q.tx-q.x,q.tz-q.z); shot.eye=v3(q.x,ground+q.h,q.z); shot.at=v3(q.tx-d.y*.12f*a,ground+q.th,q.tz+d.x*.12f*a); shot.fov=q.fov; shot.roll=0; if(!wasVista) cut=true; }
    else if(vista()){                                      // from the terrace: the bay, the Promenade and the sun, as on a postcard
        const float a=(249.f+9.f*sinf(pageT*.12f))*float(M_PI)/180; shot.eye=v3(chateau::X-20.5f,chateau::H+4.2f,chateau::Z-3.f); shot.at=shot.eye+v3(sinf(a)*100,-17.f,cosf(a)*100); shot.fov=62; shot.roll=0; if(!wasVista) cut=true; }
    if(page==HOME&&terrace) terraceScene();
    wasVista=vista();
    const bool card=postcard();
    if(card){ const vue::Vue&v=*viewOf(); const float base=R.w->trk.town->elevation(v.x,v.z),drift=(race.clock+vue::WAIT)/(vue::WAIT+vue::LOOK);      // the camera creeps in while it looks
        const float3 eye=v3(v.x,base+v.h,v.z),at=v3(v.tx,base+v.th,v.tz); shot.eye=eye+(at-eye)*(.018f*drift); shot.at=at; shot.fov=v.fov; shot.roll=0; }
    if(card!=wasCard) cut=true;
    wasCard=card;
    show.step(view,*R.w,dt*pace,shot,cut,visRain>.15f); show.rain=cut?visRain:show.rain+(visRain-show.rain)*(1.f-expf(-dt*5.f)); startLamps(race); poiBeacons(); glow.insert(glow.end(),show.spr.begin(),show.spr.end());
}

void Game::hear(const Race&race,const Event&e){
    if(page==RIDE&&e.rider==0&&race.b.size()){
        const Body&me=race.b[0];
        auto blow=[&](float l,float r,float hz,float secs){ if(thumps.size()<16) thumps.push_back({l,r,hz,secs}); };
        auto side=[&](float s,float hard,float hz,float secs){ blow(s>0?hard*.28f:hard,s>0?hard:hard*.28f,hz,secs); };
        switch(e.kind){
            case FELL: blow(1.4f,1.4f,44,.60f); break;
            case HIT_CAR: blow(1.6f,1.6f,36,.75f); break;
            case HIT_RAIL: side(me.d,.5f+.9f*e.power,74,.30f); break;
            case CLIP: side(-me.shove,.5f+.6f*e.power,84,.20f); break;
            case BUMP: side(-me.shove,.65f*e.power+.15f,64,.14f); break;
            case LAND: blow(.9f*e.power,.9f*e.power,48,.22f); break;
            case BOOST: blow(1.1f,1.1f,34,.50f); break;
            case PERFECT_SHIFT: blow(.75f,.75f,115,.14f); break;
            case NEAR_MISS: blow(.45f,.45f,155,.08f); break;
            case NOS_REFILL: blow(.55f,.55f,140,.12f); break;
            case BACKFIRE: blow(.28f,.28f,92,.06f); break;
        }
    }
    if(page==RIDE&&e.kind==COUNT) thumps.push_back({.30f,.30f,120,.06f});
    if(page==RIDE&&e.kind==GO) thumps.push_back({.8f,.8f,60,.25f});
    if(page==RIDE&&e.rider==0){
        auto jolt=[&](float big,float small){ shake[0]=std::max(shake[0],big); shake[1]=std::max(shake[1],small); };
        switch(e.kind){ case FELL: jolt(1,1); break; case HIT_CAR: jolt(1,1); break; case HIT_RAIL: jolt(.3f+.6f*e.power,.7f); break; case CLIP: jolt(.35f+.4f*e.power,.6f); break; case BUMP: jolt(.55f*e.power,.45f); break; case LAND: jolt(.6f*e.power,.3f); break; case BOOST: jolt(.8f,.8f); break; case PERFECT_SHIFT: jolt(.45f,.6f); break; case NEAR_MISS: jolt(0,.35f); break; case BACKFIRE: jolt(0,.22f); break; }
    }
    float g=1, pan=0; if(e.rider>=0&&e.rider<int(race.b.size())){ const Body&b=race.b[e.rider]; float3 d=v3(b.x,b.y+.8f,b.z)-shot.eye; float l=length(d); g=1/(1+std::max(0.f,l-3)*.10f); float3 r=normalize(cross(v3(0,1,0),normalize(shot.at-shot.eye))); pan=std::clamp(dot(d,r)/std::max(l,2.f)*std::min(1.f,l/6),-1.f,1.f)*.85f; if(page==HOME) g*=.6f; } if(g<.04f) return;
    switch(e.kind){
        case HIT_RAIL: sound.play(Sound::HIT,e.power*g,pan); break;
        case FELL: sound.play(Sound::THUD,1.2f*g,pan); sound.play(Sound::HIT,.55f*g,pan); break;
        case HIT_CAR: sound.play(Sound::CRASH,g*(.5f+.6f*e.power),pan); break;
        case CLIP: sound.play(Sound::HIT,.6f*e.power*g,pan); break;
        case BUMP: sound.play(Sound::CLUNK,(.4f+.9f*e.power)*g,pan); break;
        case HORN: sound.play(Sound::HORN,.8f,0); break;
        case LAND: sound.play(Sound::THUD,.5f*e.power*g,pan); break;
        case BOOST: sound.play(Sound::BLAST,e.power*g,pan); break;
        case NEAR_MISS: sound.play(Sound::WHOOSH,.85f,pan); sound.play(Sound::PICK,.55f,0); break;
        // The gearbox is heard once in Sound::listen. The HUD reports timing.
        case PERFECT_SHIFT: case BAD_SHIFT: break;
        case NOS_REFILL: sound.play(Sound::PICK,.95f,0); break;
        case BACKFIRE:
            if(e.rider>=0 && e.rider<int(race.b.size())){
                const auto& b=race.b[e.rider];
                sound.play(Sound::BACKFIRE,std::min(e.power,1.2f)*g,pan,
                           bikeList()[b.bike].engine,b.rpm,race.playerTune.level[UP_EXHAUST]);
            }
            break;
        case OUTRUN_WIN: sound.play(Sound::CHIME,1.f,0); break;
        case OUTRUN_LOSE: sound.play(Sound::THUD,.85f,0); break;
    }
}

Hands Game::feel(float dt){
    Hands f; f.strength=std::clamp(save.get("haptic",3),0.f,4.f)*.25f; f.triggers=save.get("triggers",1)>.5f; shifted+=dt;
    auto pack=[](float3 c){ const float m=std::max(.02f,std::max(c.x,std::max(c.y,c.z))); c/=m; auto B=[](float x){ return uint32_t(std::clamp(powf(x,.8f),0.f,1.f)*255); }; return B(c.x)<<16|B(c.y)<<8|B(c.z); };
    const Tuning tu=tuningOf(bike);
    f.light=(tu.neon>0)?neonList()[size_t(tu.neon)].hex:pack(paintList()[size_t(paintNow(bike))].paint);
    if(page!=RIDE||race.b.empty()){ carWas.clear(); return f; }
    const Body&b=race.b[0];
    f.bike=bike; f.on=b.state==RIDING&&!replay; f.revs=bikeRpm(b.bike,b.rpm); f.gas=b.throttle; f.speed=fabsf(b.speed); f.rough=b.off; f.brake=race.frontBrakeNow; f.abs=race.frontBrakeNow>.82f&&f.speed>9&&b.off<.3f?1:0; f.nitro=std::min(1.f,b.nitro*3); f.wobble=std::min(1.f,b.wob); f.limit=b.rpm>.985f&&b.throttle>.6f?1:0; f.rain=(show.rain>.4f&&!(R.w->trk.def.biome==CITY?cityGrid().inTunnel(b.x,b.z):R.w->trk.roofed(b.s)))?1:0;
    if(f.on) f.slide=std::max(race.rearSlide,race.powerSlide)*.45f;
    if(b.state==FALL&&race.doll.size()){ const float3 v=(race.doll[0].p[0]-race.doll[0].q[0])/DT; f.slide=std::min(1.f,length(v)/16); }
    if(b.gear!=gearWas){
        if(f.on&&f.speed>4&&gearWas>0){
            const bool up=b.gear>gearWas;
            const float kick=up?.16f+.20f*f.gas:.23f;
            shake[0]=std::max(shake[0],up?kick*.55f:kick);
            shake[1]=std::max(shake[1],up?kick:kick*.35f);
            thumps.push_back({kick,kick,up?100.f:65.f,.07f});
            shifted=0;
        }
        gearWas=b.gear;
    }
    if(carWas.size()!=race.car.size()) carWas.assign(race.car.size(),0); for(size_t i=0;i<race.car.size();i++){ const Car&c=race.car[i]; const auto delta=race.relativeToPlayer(c); const float g=delta.x, side=delta.y; if(carWas[i]*g<0&&fabsf(g)<9&&fabsf(side)<4.2f&&f.on&&f.speed>8){ const float big=carList()[c.model].len>6?.60f:.36f, k=big*std::clamp((4.6f-fabsf(side))/2.4f,.2f,1.f); thumps.push_back({side<0?k:k*.2f,side<0?k*.2f:k,34,.24f}); } carWas[i]=g; }
    if(cop&&fabsf(copGap)<160) f.light=sinf(t*14)>0?0xFF0A00:0x0A20FF; else if(b.nitro>0) f.light=flameOf(tu.flame,bikeList()[b.bike].model).hex; return f;
}

void Game::happened(const Event&e){
    if(demo==ME&&!replay) score(save.n,race,e);
    if(!replay) contractEvent(e);
    if(e.kind==COUNT) sound.play(Sound::BEEP); if(e.kind==GO) sound.play(Sound::GO);
    if(e.kind==SIREN) say(race.isBlocker(e.rider)?"BARRAGE SUR L’A8":race.isInterceptor(e.rider)?"INTERCEPTEUR POLICE DÉPLOYÉ":e.power>1?"RENFORTS DE POLICE":"PATROUILLE EN APPROCHE",1.8f);
    if(e.kind==ESCAPED) say("POLICE SEMÉE",2.2f,true);
    if(e.kind==BUSTED&&race.openCity()){
        say("INTERPELLÉ  ·  FIN DE POURSUITE",2.6f,true);
        return;
    }
    if(e.rider!=0) return; const std::string id=R.w->trk.key();
    // Close passes keep full speed. Their timer and reward live next to the clock.
    if(e.kind==NOS_REFILL) say("BOUTEILLE DE NOS RECHARGÉE !",1.8f,true);
    if(e.kind==OUTRUN_WIN){
        if(freeBike) say("DUEL GAGNÉ !",2.6f,true);
        else if(race.mode==MODE_ROAM){ grantRewards(true,1,true); say("DUEL GAGNÉ !  +$"+std::to_string(lastCashGain)+"  +"+std::to_string(lastRepGain)+" REP",3.2f,true); }
        else { say("DUEL GAGNÉ !",2.6f,true); }
    }
    if(e.kind==OUTRUN_LOSE&&race.mode==MODE_ROAM){ grantRewards(false,2,true); say("DUEL PERDU · RIVAL ÉCHAPPÉ",2.6f); }
    if(race.roam&&(e.kind==LAP||e.kind==SPLIT)){ if(e.kind==LAP){ best0=best0>0?std::min(best0,e.power):e.power; say("TOUR DE VILLE  "+clockText(e.power),2.6f); save.store(); } return; }
    if(e.kind==FELL){ slowT=.55f; }
    if(e.kind==BUSTED){ save.store(); bustAt=race.clock; page=RESULT; pageT=0; lastShot=-1; slowT=0; toastT=0; if(tape) tail=170; return; }
    if(e.kind==SPLIT){
        if(race.mode==MODE_CHRONO){
            sound.play(Sound::CHIME,.7f);
            char sb[72];
            snprintf(sb,sizeof sb,"CHECKPOINT %d/%d  ·  %+.2f S VS OR",race.chronoSector,Race::CHRONO_SECTORS-1,race.chronoSectorDelta);
            say(sb,2.4f,race.chronoSectorDelta<=0.f);
            return;
        }
        int k=std::clamp(race.b[0].sect-1,0,1); split[k]=e.power; std::string key="s"+std::to_string(k)+"_"+id; if(save.n.count(key)&&best0>0){ delta=e.power-save.n[key]; haveDelta=true; deltaT=3.5f; }
    }
    if(e.kind==LAP){ lapList.push_back(e.power); haveDelta=best0>0; delta=e.power-best0; deltaT=4.5f; if(best0<=0||e.power<best0){ bool first=best0<=0; best0=e.power; record=true; save.n["best_"+id]=e.power; for(int k=0;k<2;k++) save.n["s"+std::to_string(k)+"_"+id]=split[k]; save.store(); say((first?"PREMIER TOUR  ":"RECORD DU TOUR  ")+clockText(e.power),3.2f,!first); sound.play(Sound::CHIME); } else if(race.b[0].lap<race.laps) say(race.b[0].lap==race.laps-1?"DERNIER TOUR":"TOUR "+std::to_string(race.b[0].lap+1)); }
    if(e.kind==FINISH&&twoLegs()&&!leg){          // the far end of the first leg: no prize yet, only the view
        halfway=true; firstPlace=race.b[0].place; firstTime=race.b[0].done; page=RESULT; pageT=0; lastShot=-1; slowT=0; toastT=0; tape=nullptr; tail=0; sound.play(Sound::CHIME); return;
    }
    if(e.kind==FINISH){
        const bool won=(race.mode==MODE_OUTRUN)?(race.outrunResult==1):(race.mode==MODE_DRIFT||race.mode==MODE_STUNT)?(race.driftScore>=race.driftTarget):(race.mode==MODE_CHRONO)?(race.chronoMedalNow()>=1):(race.b[0].place==1);
        if(demo==ME&&!replay) grantRewards(won,race.b[0].place,race.mode==MODE_OUTRUN);
        page=RESULT; pageT=0; lastShot=-1; slowT=0; toastT=0; if(tape) tail=170;
        std::string key="place_"+id; if(!save.n.count(key)||race.b[0].place<save.n[key]) save.n[key]=float(race.b[0].place); save.store();
    }
}

void Game::watch(float dt){
    const Body&b=race.b[0]; const Track&T=R.w->trk; const float v=b.speed;
    const bool open=race.openCity()||race.openDrag();
    if(b.place!=placeWas){ if(placeWas&&race.clock>1) placeT=0; placeWas=b.place; }
    float need=0; int dir=0; bool must=false;
    if(!open&&v>14&&b.state==RIDING&&race.mode!=MODE_DRAG) for(float m=6;m<v*3.4f+20;m+=4){ float lim=T.val(T.vmax,b.s+m), cv=T.val(T.curv,b.s+m); if(fabsf(cv)<.0045f||lim>v*1.02f) continue; float slow=std::max(0.f,v*v-lim*lim)/(2*7.5f), hurry=slow/std::max(m,1.f); if(hurry>need||!dir){ need=std::max(need,hurry); if(!dir) dir=cv>0?1:-1; } must|=slow>m*.80f&&v>lim*1.10f; }
    if(dir){ bend=dir; bendT=std::min(1.f,bendT+dt*7); hard=must; } else bendT=std::max(0.f,bendT-dt*4);
    const float e=remainderf(b.yaw-T.dir(T.wrap(int(b.s/T.ds))),6.2831853f);
    lostT=race.trick()!=TRICK_NONE||(race.mode==MODE_STUNT&&stunt::outside(b.x,b.z)<=0)?0:open?(b.state==RIDING&&cityGrid().distFromAsphalt(b.x,b.z)>6.5f&&fabsf(v)<4.f?lostT+dt:0.f):(b.state==RIDING&&fabsf(b.d)>T.def.half+2.5f&&fabsf(v)<7?lostT+dt:0);
    wrongT=(!race.roam&&!race.openDrag()&&b.state==RIDING&&fabsf(e)>2.1f&&v>3)?wrongT+dt:0;
    // Low fuel alert & automatic Bayview Village arrival discovery via Autoroute A8 / Basse Corniche
    if(race.fuelEnabled&&race.lowFuel&&!lowFuelWarned){
        lowFuelWarned=true; sound.play(Sound::BEEP,.85f);
        say(race.outOfFuel?(pad>0?"PANNE D'ESSENCE !  CROIX BAS (DÉPANNAGE) OU STATION !":"PANNE D'ESSENCE !  APPUIE SUR R (DÉPANNAGE) OU STATION !"):"RÉSERVE D'ESSENCE (<18%) !  FILE À UNE STATION-SERVICE",3.2f,true);
    }
    if(T.def.biome==CITY&&race.mode==MODE_ROAM&&b.state==RIDING&&cityGrid().inVillage(b.x,b.z)&&!visitedVillage()&&!freeBike&&demo==ME&&!wait){
        save.n["visited_village"]=1.f; save.n["cash"]=float(cash()+1000); save.store();
        sound.play(Sound::CHIME,1.f);
        say("BAYVIEW VILLAGE ATTEINT !  (+$1,000 · STATION ROUTE 99 OUVERTE)",3.5f,true);
    }
    // Detect nearby City Shops, Biker Pubs, Gas Stations, Port Bike Meet & Mission Meetups + discover Hidden Shops (?)
    nearPoi=-1;
    if(!freeBike&&T.def.biome==CITY&&race.mode==MODE_ROAM&&b.state==RIDING){
        const auto&PL=cityPoiList(); float bestD=46.f;
        for(int i=0;i<int(PL.size());i++){
            const float d=hypotf(b.x-PL[size_t(i)].wx,b.z-PL[size_t(i)].wz);
            if(d<95.f&&!poiFound(i)){
                save.n[std::string("found_")+PL[size_t(i)].id]=1.f;
                save.n["cash"]=float(cash()+500);
                save.store();
                sound.play(Sound::CHIME,.95f);
                say("NOUVEAU SHOP DÉCOUVERT !  "+std::string(PL[size_t(i)].name)+"  (+$500)",3.2f,true);
            }
            if(d<bestD){ bestD=d; nearPoi=i; }
        }
    }
    if(T.def.biome==CITY&&race.clock>4.f&&toastT<=0.f){
        const std::string dist=cityGrid().districtName(b.x,b.z);
        if(dist!=lastDistrict){
            if(!lastDistrict.empty()) say("QUARTIER  ·  "+dist,2.0f);
            lastDistrict=dist;
        }
    }
    const int unit=race.closestPatrol();
    cop=unit>=0||race.pursuit.heat>0;
    copGap=999;
    if(unit>=0){
        const Body& other=race.b[unit];
        const float3 mePos=race.focus(0);
        copGap=hypotf(mePos.x-other.x,mePos.z-other.z);
    }
}

void Game::startLamps(const Race&race){ glow.clear(); lamps.clear(); if((page!=RIDE&&!onTv())||race.clock>2.5f) return; const Track&T=R.w->trk; float atS=race.startS; int si=T.wrap(int(atS/T.ds)); float th=race.openDrag()?1.5707963f:T.dir(si); float3 rt=v3(cosf(th),0,-sinf(th)),fw=v3(sinf(th),0,cosf(th)),c=T.at(atS,0);
    if(race.openDrag()){
        const float x=CityGrid::DRAG_X0+12.f;
        c=v3(x,cityGrid().elevation(x,CityGrid::DRAG_Z),CityGrid::DRAG_Z);
    }
    bool green=race.clock>=0; int on=green?5:race.clock>=-1?5:race.clock>=-2?3:race.clock>=-3?1:0; static const int order[5]={2,1,3,0,4}; float3 col=green?v3(.10f,1,.25f):v3(1,.06f,.02f); for(int k=0;k<on;k++){ float3 p=c+rt*(-1.6f+order[k]*.8f)+fw*-.46f+v3(0,5.15f,0); glow.push_back({make_float4(p,.95f),make_float4(col*1.5f,1),simd_make_float4(0,1,0,0)}); glow.push_back({make_float4(p,.24f),make_float4(col*9+v3(.6f,.6f,.6f),1),simd_make_float4(0,1,0,0)}); } if(on) lamps.push_back({make_float4(v3(c.x,c.y+4.9f,c.z)-fw*1.2f,17),make_float4(col*(green?16.f:4.f*on),0),simd_make_float4(0,0,0,-1)}); }

static constexpr float SPOT=55.f;
void Game::poiBeacons(){
    if(page!=RIDE||!R.w||race.b.empty()) return;
    // Outrun double headlight flash beam when pressing H!
    if(flashT>0.f&&race.b[0].state==RIDING){
        const float pulse=sinf(flashT*26.f)>-.1f?1.f:.2f;
        const Body& b0=race.b[0];
        const float3 fw=v3(sinf(b0.yaw),0,cosf(b0.yaw));
        const float3 hp=v3(b0.x,b0.y+.95f,b0.z)+fw*1.05f;
        glow.push_back({make_float4(hp,1.25f*pulse),make_float4(v3(1.f,.97f,.88f)*4.2f*pulse,1),simd_make_float4(0,1,0,0)});
        lamps.push_back({make_float4(hp,85.f),make_float4(v3(1.f,.96f,.86f)*1200.f*pulse,0),make_float4(normalize(fw+v3(0,-.06f,0)),.78f)});
    }
    if(race.mode==MODE_STUNT){          // the follow spot of the show: from above and behind, so that the rider is never a black shape
        const Body& b0=race.b[0]; const float3 at=v3(b0.x,b0.y+.8f,b0.z),head=at-v3(sinf(b0.yaw),0,cosf(b0.yaw))*3.2f+v3(0,3.4f,0);
        lamps.push_back({make_float4(head,14.f),make_float4(v3(1.f,.93f,.82f)*SPOT,0),make_float4(normalize(at-head),.55f)});
    }
    if(R.w->trk.def.biome!=CITY||race.mode!=MODE_ROAM) return;
    const CityGrid& G=cityGrid(); const auto&PL=cityPoiList();
    const float px=race.b[0].x, pz=race.b[0].z;
    for(int i=0;i<int(PL.size());i++){
        const CityPoi&p=PL[size_t(i)];
        const float dist=hypotf(p.wx-px,p.wz-pz);
        const bool isGps=(i==gpsPoi), isNear=(i==nearPoi);
        const float maxD=isGps?320.f:180.f;
        if(dist>maxD) continue;
        const float gy=G.elevation(p.wx,p.wz)+.16f;
        const float fade=sstep(maxD, maxD*.55f, dist);
        const float pulse=(.86f+.14f*sinf(t*4.0f+float(i)*1.3f))*fade;
        const float3 col=p.colour*pulse*(isNear?1.35f:isGps?1.15f:.85f);
        // Subtle grounded entrance marker at the shop/pub/meet sidewalk (no towering floating orb columns!)
        const float r=isGps?.72f:.48f;
        glow.push_back({make_float4(v3(p.wx,gy+1.35f,p.wz),r),make_float4(col*1.05f,1),simd_make_float4(0,1,0,0)});
        glow.push_back({make_float4(v3(p.wx,gy+1.35f,p.wz),r*.34f),make_float4(col*2.6f+v3(.25f,.25f,.25f)*fade,1),simd_make_float4(0,1,0,0)});
        if(dist<120.f){
            lamps.push_back({make_float4(v3(p.wx,gy+2.8f,p.wz),isGps?18.f:13.f),make_float4(col*(isGps?11.f:7.f),0),simd_make_float4(0,0,0,-1)});
        }
    }
    // Seeded city roadwork zone: row of alternating flashing amber warning beacons along the closed right lane.
    if(race.roadwork.active){
        const auto& rw=race.roadwork;
        const float mx=.5f*(rw.x0+rw.x1), mz=.5f*(rw.z0+rw.z1);
        const float d=hypotf(mx-px,mz-pz);
        if(d<360.f){
            const float fade=sstep(360.f,240.f,d);
            for(int k=0;k<6;++k){
                const float u=float(k)/5.f;
                const float bx=rw.x0+(rw.x1-rw.x0)*u, bz=rw.z0+(rw.z1-rw.z0)*u;
                const float by=G.elevation(bx,bz)+.92f;
                const float blink=((int(t*4.5f)+k)&1)?.95f:.25f;
                const float3 amb=v3(1.f,.56f,.04f)*blink*fade;
                glow.push_back({make_float4(v3(bx,by,bz),.62f),make_float4(amb*2.2f,1),simd_make_float4(0,1,0,0)});
                glow.push_back({make_float4(v3(bx,by,bz),.22f),make_float4(amb*6.5f+v3(.4f,.25f,.05f)*blink*fade,1),simd_make_float4(0,1,0,0)});
            }
            if(d<220.f){
                const float ly=G.elevation(rw.x0,rw.z0)+2.2f;
                lamps.push_back({make_float4(v3(rw.x0,ly,rw.z0),26.f),make_float4(v3(1.f,.52f,.04f)*14.f*fade,0),simd_make_float4(0,0,0,-1)});
            }
        }
    }
    // Seeded roadside breakdown: warning triangle + flashing hazard amber glow behind the stopped vehicle.
    if(race.incident.active){
        const auto& inc=race.incident;
        const float d=hypotf(inc.x-px,inc.z-pz);
        if(d<320.f){
            const float fade=sstep(320.f,200.f,d);
            const float blink=(fmodf(t,.72f)<.36f)?1.f:.18f;
            const float sn=sinf(inc.yaw), cs=cosf(inc.yaw);
            const float tx=inc.x-sn*8.5f, tz=inc.z-cs*8.5f;
            const float ty=G.elevation(tx,tz)+.55f;
            const float3 amb=v3(1.f,.44f,.04f)*blink*fade;
            glow.push_back({make_float4(v3(tx,ty,tz),.55f),make_float4(amb*2.4f,1),simd_make_float4(0,1,0,0)});
            glow.push_back({make_float4(v3(inc.x,G.elevation(inc.x,inc.z)+.95f,inc.z),.70f),make_float4(amb*1.9f,1),simd_make_float4(0,1,0,0)});
            if(d<160.f) lamps.push_back({make_float4(v3(inc.x,G.elevation(inc.x,inc.z)+1.5f,inc.z),18.f),make_float4(amb*12.f,0),simd_make_float4(0,0,0,-1)});
        }
    }
}

void Game::launchFreeRide(){
    freeBike=true; runningMission=-1; gpsPoi=-1;
    bike=std::clamp(freeBikeIdx,0,BIKES()-1);
    if(!freeIsRace){
        gameMode=MODE_ROAM; roam=true; returnS=-1.f; hasReturnPos=false;
        if(pick==1){
            pick=0; returnX=2230.f; returnZ=-480.f; returnYaw=1.5708f; hasReturnPos=true; returnTown="city";
            say("BAYVIEW VILLAGE  ·  AUTOROUTE A8 & CORNICHE -> RIVIERA CLASSIC",3.2f,true);
        }
    } else {
        if(gameMode==MODE_ROAM) gameMode=MODE_CIRCUIT;
        roam=false; returnS=-1.f; hasReturnPos=false;
    }
    panel=NOTHING;
    if(loaded==pick) go([&]{ ride(); });
    else { launchPending=true; ask(pick,tod,false); say("CHARGEMENT : "+trackList()[size_t(pick)].name,2.4f); }
}

void Game::homeAction(int r, int dir){
    if(r==0){
        // MODE CARRIÈRE (7 chapitres guidés, sauvegarde automatique, moto de départ NINETEEN 500); à droite : la liste des missions
        if(dir!=0){ if(dir>0) open(MISSIONS); return; }
        freeBike=false;
        if(!ownsBike(bike)) bike=ownsBike(lastOwnedBike)?lastOwnedBike:STARTER_BIKE;
        if(wait||demo!=ME){
            if(loaded==pick) go([&]{ ride(); });
            else { launchPending=true; ask(pick,tod,false); }
            return;
        }
        auto findPoi=[&](const char* id){ const auto&P=cityPoisOf("nice"); for(int i=0;i<int(P.size());i++) if(std::string(P[size_t(i)].id)==id) return i; return 0; };
        auto launchCityRoam=[&](int targetPoi, const std::string& msg){
            pick=townTrack(); gameMode=MODE_ROAM; roam=true; gpsPoi=targetPoi; returnS=-1.f; hasReturnPos=false;
            save.n["mode"]=float(MODE_ROAM); save.n["roam"]=1.f; save.store();
            say(msg,3.4f,true);
            if(loaded==pick) go([&]{ ride(); });
            else { launchPending=true; ask(pick,tod,false); }
        };
        const int st=storyStage();
        if(st==0){
            launchMission(0);                                                       // Ch.1 Premier Tour Promenade
        } else if(st==1){
            launchCityRoam(findPoi("pub_apex"), "CH.2 · GPS -> AZURA BAY MC · REJOINS UN GANG !");
        } else if(st==2){
            race.fuel=std::min(race.fuel, 0.16f); save.n["fuel"]=race.fuel;
            launchCityRoam(findPoi("gas_prom"), "CH.3 · RÉSERVE ESSENCE -> STATION PROMENADE (GPS) !");
        } else if(st==3){
            launchMission(nextMission());                                                       // Ch.4 Soirée sur la Promenade (Sunset!)
        } else if(st==4){
            if(!visitedMeet()) launchCityRoam(findPoi("meet_port"), "CH.5 · GPS -> RASSEMBLEMENT MOTARDS AU PORT !");
            else launchMission(nextMission());                                                  // Départ Place Masséna!
        } else if(st==5){
            if(!dragWon()) launchMission(6);                                        // Drag 1000 m Ligne Droite!
            else if(activeMission>=0&&activeMission<int(missionList().size())) launchMission(activeMission);
            else launchCityRoam(findPoi("mis_massena"), "AZURA BAY · EXPLORATION LIBRE");
        } else if(activeMission>=0&&activeMission<int(missionList().size())&&!missionDone(activeMission)){
            launchMission(activeMission);
        } else {
            launchCityRoam(findPoi("mis_massena"), "ROI D'AZURA BAY · REVANCHE FINALE À PLACE MASSÉNA");
        }
    } else if(r==1){
        // BALADE LIBRE — choisir circuit & moto
        if(dir==0){ freeIsRace=false; if(pick==0) for(size_t i=0;i<trackList().size();i++) if(trackList()[i].id=="nice") pick=int(i); open(FREERIDE); }
    } else if(r==2){
        // COURSE RAPIDE — choisir mode, circuit & moto (ou gauche/droite pour changer le mode)
        if(dir!=0){
            gameMode=(gameMode+MODE_COUNT+dir)%MODE_COUNT;
            if(gameMode==MODE_ROAM) gameMode=(dir>0)?MODE_CIRCUIT:MODE_CHRONO;
            roam=false;
            save.n["mode"]=float(gameMode); save.n["roam"]=0.f; save.store();
            sound.play(Sound::CLICK);
        } else {
            if(gameMode==MODE_ROAM) gameMode=MODE_CIRCUIT;
            freeIsRace=true; open(FREERIDE);
        }
    } else if(r==3){
        if(dir==0){ freeBike=false; go([&]{ shed(-1); }); }
    } else if(r==4){
        if(dir==0) open(WORLDMAP);
    } else if(r==5){
        if(dir==0) open(MISSIONS);
    } else if(r==6){
        if(dir!=0){ gangPick=(gangPick+4+dir)%4; sound.play(Sound::CLICK); }
        else { open(CREWS); row=gangSlot(gangPick); }
    } else if(r==7){
        if(dir==0) open(SETTINGS);
    } else if(r==8){
        if(dir==0) open(LEAVE);
    } else if(r==9){
        if(dir==0) open(STATS);
    }
}

void Game::homePage(const Keys&k,float dt){
    static const int ORDER[8]={0,2,1,3,6,7,8,9};          // the lines of the menu from top to bottom; 9 is the pilot's card
    int line=0; for(int i=0;i<8;i++) if(ORDER[i]==homeRow) line=i;
    auto hit=[&](int a,int b=-1){ for(int p:k.pressed) if(p==a||p==b) return true; return false; };
    if(panel){ panelKeys(k); return; }
    if(hit(K_TAB)){ open(WORLDMAP); return; }
    if(hit(K_B)){ freeBike=false; go([&]{ shed(-1); }); return; }
    if(hit(K_V)){ open(CREWS); return; }
    if(hit(K_T)){ setTod(tod+1); sound.play(Sound::CLICK); say(dayClockText(),2.0f); return; }
    if(hit(K_UP,13)){ homeRow=ORDER[(line+7)%8]; sound.play(Sound::CLICK); }
    if(hit(K_DOWN,1)){ homeRow=ORDER[(line+1)%8]; sound.play(Sound::CLICK); }
    if(hit(K_LEFT,0)) homeAction(homeRow,-1);
    if(hit(K_RIGHT,2)) homeAction(homeRow,1);
    if(pick!=loaded&&pick!=asked&&(asked==loaded||ready)) ask(pick,tod);
    if(hit(K_ESC)){ open(LEAVE); return; }
    if(hit(K_ENTER,K_SPACE)) homeAction(homeRow,0);
}

// ================================================================ top navigation bar (Modes, Missions, Crews, Stats, Settings)
int Game::vehicles() const { static const float K_[3]={.38f,.68f,1}; return int(carsOn(R.w->trk.def)*K_[std::clamp(int(save.get("traffic",2)),0,2)]); }
void Game::menuBar(int n){
    sound.play(Sound::CLICK);
    if(n<MODE_COUNT){
        gameMode=n; roam=(gameMode==MODE_ROAM);
        save.n["mode"]=float(gameMode); save.n["roam"]=roam?1.f:0.f; save.store();
        top=false;
    } else if(n==5) open(MISSIONS);
    else if(n==6) open(CREWS);
    else if(n==7) open(STATS);
    else if(n==8) open(SETTINGS);
}
void Game::open(int p){
    panel=p;
    if(p==WORLDMAP&&page==HOME) enterCity("nice");
    row=(p==CREWS)?std::max(0,crew):(p==MISSIONS&&activeMission>=0?activeMission:0);
    if(p==WORLDMAP) mapSel=(gpsPoi>=0&&gpsPoi<int(cityPoiList().size()))?gpsPoi:0;
    if(p==FREERIDE){ freeRow=0; freeBikeIdx=std::clamp(bike,0,BIKES()-1); }
    missionScroll=std::max(0,row-3); typing=false; sound.play(Sound::CLICK);
}
void Game::tally(const char*k,float v){ if(demo==ME&&!replay) save.n[std::string("st_")+k]+=v; }
void Game::gone(){ if(!race.roam&&race.clock>0&&!race.b[0].done&&!race.busted) tally("left"); save.n["hour"]=dayTime; save.n["cycle"]=float(cycleMode); save.n["fuel"]=race.fuel; save.store(); }
void Game::close(){ if(closed) return; closed=true; ++radioJob; ++worldJob; finishJobs(true); if(ours()&&demo==ME) gone(); save.n["hour"]=dayTime; save.n["cycle"]=float(cycleMode); save.n["fuel"]=race.fuel; save.store(); }

std::vector<Game::Option> Game::options() const {
    static const char*const MUCH[3]={"FAIBLE","MOYEN","DENSE"}; static const char*const HOW[5]={"OFF","25 %","50 %","75 %","100 %"}; auto on=[&](const char*k,float d){ return std::string(save.get(k,d)>.5f?"ON":"OFF"); };
    const RadioStation&rs=radioList()[size_t(radioIdx)];
    const bool ps=(pad>1);
    const char* manVal=pad>0?(ps?"MANUELLE (R1/CARRÉ)":"MANUELLE (RB/X)"):"MANUELLE (X/Z)";
    const char* manNote=pad>0?(ps?"Vitesses R1 / Carré · Embrayage L1 pour wheeling":"Vitesses RB / X · Embrayage LB pour wheeling"):"Vitesses X/Z (ou R1/Carré) · Embrayage Shift pour wheeling";
    const char* camNote=pad>0?(ps?"Modifiable en roulant (Triangle)":"Modifiable en roulant (Y)"):"Modifiable aussi en roulant (touche C)";
    const char* radNote=pad>0?(ps?"Changer de station en roulant (Croix G/D) ou menus (L1/R1)":"Changer de station en roulant (Croix G/D) ou menus (LB/RB)"):"Garder la radio en roulant (J / K ou flèches manette)";
    return {
        {"NOM",myName,"Affiché dans le dos, les classements et résultats"},
        {"NUMÉRO",myNumber,"Affiché sur votre combinaison et coque arrière"},
        {"HEURE DU JOUR",dayClockText(),"Sauter instantanément : Matin, Jour, Soir ou Nuit"},
        {"CYCLE & MÉTÉO",cycleModeName(cycleMode),"Fixe · Cycle 24h accéléré · Nuit Néon Pluvieuse (asphalte miroir)"},
        {"RADIO FM",std::string(rs.freq)+" "+rs.name,radNote},
        {"VOLUME MOTEUR",HOW[std::clamp(int(roundf(save.get("vol_fx",4.f))),0,4)],"Volume des moteurs, échappements, trafic et ambiance littorale"},
        {"VOLUME RADIO",HOW[std::clamp(int(roundf(save.get("vol_music",4.f))),0,4)],"Volume indépendant de la radio FM et de la musique"},
        {"BOÎTE DE VITESSES",manualGear?manVal:"AUTOMATIQUE",manNote},
        {"CAMÉRA",save.get("cam")>.5f?"1ÈRE PERSONNE":"3ÈME PERSONNE",camNote},
        {"TRAFIC",MUCH[std::clamp(int(save.get("traffic",2)),0,2)],"Densité de circulation pour frôlements NOS & duels"},
        {"AIDE AU FREINAGE",on("help",0),"Ralentit automatiquement avant les virages serrés"},
        {"VIBRATIONS",HOW[std::clamp(int(save.get("haptic",3)),0,4)],"Retour moteur, route et passages de rapports"},
        {"GÂCHETTES ADAPTATIVES",on("triggers",1),"Retour DualSense R2 accélérateur & L2 frein avant"},
        {"SAUVEGARDER CARRIÈRE","SAUVER","Enregistrer progression, crédits, motos, gang et tuning"}
    };
}
void Game::setAudioVolume(bool isMusic, int dir){
    const char* key=isMusic?"vol_music":"vol_fx";
    const int v=(std::clamp(int(roundf(save.get(key,4.f))),0,4)+(dir<0?4:1))%5;
    save.n[key]=float(v);
    if(isMusic) sound.musicOn=(radioIdx!=RADIO_OFF_IDX()&&save.get("music",1)>.5f)?v*.25f:0.f;
    else sound.fxOn=v*.25f;
    save.store();
}
void Game::change(int r,int dir){
    auto flip=[&](const char*k,float d){ save.n[k]=save.get(k,d)>.5f?0:1; }; sound.play(Sound::CLICK);
    if(r<2){ typing=true; draft=r?myNumber:myName; caret=int(draft.size()); return; }
    if(r==2){ setTod(tod+(dir<0?TOD_COUNT-1:1)); return; }
    if(r==3){ setCycleMode(cycleMode+(dir<0?2:1)); return; }
    if(r==4){ setRadio(radioIdx+(dir<0?-1:1),true); return; }
    if(r==5){ setAudioVolume(false,dir); return; }
    if(r==6){ setAudioVolume(true,dir); return; }
    if(r==7){ setManualGear(!manualGear); return; }
    if(r==8) save.n["cam"]=save.get("cam")>.5f?0:1;
    if(r==9) save.n["traffic"]=float((int(save.get("traffic",2))+(dir<0?2:1))%3);
    if(r==10) flip("help",0);
    if(r==11){ save.n["haptic"]=float((int(save.get("haptic",3))+(dir<0?4:1))%5); shake[0]=.8f; shake[1]=.8f; }
    if(r==12) flip("triggers",1);
    if(r==13){ saveGame(true); return; }
    save.store();
}
void Game::rename(){ setMe(myName,myNumber); save.s["name"]=myName; save.s["number"]=myNumber; save.store(); R.models.names(R.dev,R.q,root); cut=true; }
void Game::spell(const Keys&k){
    const bool num=row==1; const std::string set=num?"0123456789":"ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 -."; const size_t most=num?3:12; auto hit=[&](int a){ for(int p:k.pressed) if(p==a) return true; return false; }; const std::string was=draft;
    for(char c:k.typed){ if(c==8||c==127){ if(caret>0) draft.erase(size_t(--caret),1); continue; } c=char(toupper(c)); if(set.find(c)!=std::string::npos&&draft.size()<most) draft.insert(draft.begin()+caret++,c); }
    if(hit(K_LEFT)) caret=std::max(0,caret-1); if(hit(K_RIGHT)) caret=std::min(int(draft.size()),caret+1); for(int d:{1,-1}) if(hit(d>0?K_UP:K_DOWN)){ if(caret>=int(draft.size())){ if(draft.size()>=most){ caret=int(draft.size())-1; } else { draft+=set[d>0?0:num?9:25]; caret=int(draft.size())-1; continue; } } const size_t i=set.find(draft[size_t(caret)]), n=set.size(); draft[size_t(caret)]=set[(i==std::string::npos?0:i+n+size_t(d))%n]; }
    if(draft!=was) sound.play(Sound::CLICK,.6f); if(hit(K_ESC)){ typing=false; sound.play(Sound::CLICK); } else if(hit(K_ENTER)){ while(draft.size()&&draft.back()==' ') draft.pop_back(); while(draft.size()&&draft[0]==' ') draft.erase(0,1); if(draft.size()) (num?myNumber:myName)=draft; typing=false; rename(); sound.play(Sound::CHIME,.6f); }
}

bool Game::freeRideNav(const Keys&k){
    auto hit=[&](int a,int b=-1){ for(int p:k.pressed) if(p==a||p==b) return true; return false; };
    const int nTracks=int(trackList().size()), nBikes=BIKES();
    const int rows=freeIsRace?5:4;
    const int rMode=freeIsRace?1:-1, rTod=freeIsRace?2:1, rBike=freeIsRace?3:2, rGo=rows-1;
    if(hit(K_ESC)){ panel=NOTHING; sound.play(Sound::CLICK); return false; }
    if(hit(K_UP,13)){ freeRow=(freeRow+rows-1)%rows; sound.play(Sound::CLICK); }
    if(hit(K_DOWN,1)){ freeRow=(freeRow+1)%rows; sound.play(Sound::CLICK); }
    if(hit(K_LEFT,0)){
        if(freeRow==0) pick=(pick+nTracks-1)%nTracks;
        else if(freeRow==rMode){ gameMode=(gameMode+MODE_COUNT-1)%MODE_COUNT; while(gameMode==MODE_ROAM||gameMode==MODE_STUNT) gameMode=(gameMode+MODE_COUNT-1)%MODE_COUNT; }          // the stunt show only comes with its mission
        else if(freeRow==rTod) setTod(tod+TOD_COUNT-1);
        else if(freeRow==rBike) freeBikeIdx=(freeBikeIdx+nBikes-1)%nBikes;
        sound.play(Sound::CLICK);
    }
    if(hit(K_RIGHT,2)){
        if(freeRow==0) pick=(pick+1)%nTracks;
        else if(freeRow==rMode){ gameMode=(gameMode+1)%MODE_COUNT; while(gameMode==MODE_ROAM||gameMode==MODE_STUNT) gameMode=(gameMode+1)%MODE_COUNT; }
        else if(freeRow==rTod) setTod(tod+1);
        else if(freeRow==rBike) freeBikeIdx=(freeBikeIdx+1)%nBikes;
        sound.play(Sound::CLICK);
    }
    if(hit(K_ENTER,K_SPACE)){
        if(freeRow==rGo||hit(K_SPACE)) return true;
        freeRow=(freeRow+1)%rows; sound.play(Sound::CLICK);
    }
    return false;
}

void Game::panelKeys(const Keys&k){
    auto hit=[&](int a,int b=-1){ for(int p:k.pressed) if(p==a||p==b) return true; return false; }; if(typing){ spell(k); return; }
    if(panel==LEAVE){ if(hit(K_LEFT,0)||hit(K_RIGHT,2)||hit(K_UP,13)||hit(K_DOWN,1)){ row=!row; sound.play(Sound::CLICK); } if(hit(K_ESC)){ panel=NOTHING; sound.play(Sound::CLICK); } else if(hit(K_ENTER,K_SPACE)){ if(row){ close(); quit=true; } else { panel=NOTHING; sound.play(Sound::CLICK); } } return; }
    if(panel==FREERIDE){
        if(freeRideNav(k)) launchFreeRide();
        return;
    }
    if(panel==WORLDMAP){
        const auto&PL=cityPoiList(); const int N=int(PL.size());
        if(hit(K_ESC,K_TAB)){ panel=NOTHING; if(page==HOME&&R.w) enterCity(R.w->trk.def.id); sound.play(Sound::CLICK); return; }
        if(hit(K_UP,13)||hit(K_LEFT,0)){ mapSel=(mapSel+N-1)%N; sound.play(Sound::CLICK); }
        if(hit(K_DOWN,1)||hit(K_RIGHT,2)){ mapSel=(mapSel+1)%N; sound.play(Sound::CLICK); }
        if(hit(K_C)){ gpsPoi=-1; sound.play(Sound::CLICK); say("GPS ROUTE EFFACÉE",1.6f); return; }
        if(hit(K_ENTER,K_SPACE)){
            gpsPoi=mapSel; const CityPoi&p=PL[size_t(gpsPoi)];
            panel=NOTHING; sound.play(Sound::CHIME,.8f);
            say("GPS -> "+std::string(p.name)+" ("+p.district+")",2.6f,true);
            if(page==HOME){
                pick=townTrack(); freeBike=false; runningMission=-1; gameMode=MODE_ROAM; roam=true; returnS=-1.f; hasReturnPos=false;
                save.n["mode"]=float(MODE_ROAM); save.n["roam"]=1.f; save.store();
                if(loaded==pick) go([&]{ ride(); });
                else { launchPending=true; ask(pick,tod,false); }
            }
        }
        return;
    }
    if(panel==PUB){
        // a member sees the gang race, its jobs and the way out; anyone else, joining and the way out
        const bool member=crew==pubCrew;
        std::vector<int> jobs; for(int i=0;i<int(contractList().size());i++) if(contractList()[size_t(i)].crew==pubCrew) jobs.push_back(i);
        const int count=pubJobs?int(jobs.size())+(job.on()?2:1):(member?3:2);
        if(hit(K_ESC)){ if(pubJobs){ pubJobs=false; row=1; } else panel=NOTHING; sound.play(Sound::CLICK); return; }
        if(hit(K_UP,13)){ row=(row+count-1)%count; sound.play(Sound::CLICK); }
        if(hit(K_DOWN,1)){ row=(row+1)%count; sound.play(Sound::CLICK); }
        if(hit(K_ENTER,K_SPACE)){
            const int race_=gangMission(pubCrew);
            if(pubJobs){
                if(row<int(jobs.size())){ if(startContract(jobs[size_t(row)])) panel=NOTHING; }
                else if(job.on()&&row==int(jobs.size())){ dropContract(nullptr); sound.play(Sound::CLICK); row=0; }
                else { pubJobs=false; row=1; sound.play(Sound::CLICK); }
            }
            else if(row==count-1){ panel=NOTHING; sound.play(Sound::CLICK); }
            else if(!member) joinCrew(pubCrew);
            else if(row==1){ pubJobs=true; row=0; sound.play(Sound::CLICK); }
            else if(race_>=0){ sound.play(Sound::CHIME,.9f); launchMission(race_); }
        }
        return;
    }
    if(panel==MEET){
        static const int MEET_MIS[4]={4, 3, 1, 6}; // Duel du quai (m05), Nuit du Negresco (m04), Soirée Promenade (m02), Drag 1000m (m07)
        if(hit(K_ESC)){ panel=NOTHING; sound.play(Sound::CLICK); return; }
        if(hit(K_UP,13)){ row=(row+4)%5; sound.play(Sound::CLICK); }
        if(hit(K_DOWN,1)){ row=(row+1)%5; sound.play(Sound::CLICK); }
        if(hit(K_ENTER,K_SPACE)){
            sound.play(Sound::CHIME,.9f);
            if(row==4) launchChrono(townTrack(),false);
            else launchMission(MEET_MIS[std::clamp(row,0,3)]);
        }
        return;
    }
    if(hit(K_ESC)||(panel==STATS&&hit(K_ENTER,K_SPACE))){ panel=NOTHING; sound.play(Sound::CLICK); return; }
    if(panel==CREWS){
        const int N=CREW_COUNT;
        if(hit(K_UP,13)||hit(K_LEFT,0)){ row=(row+N-1)%N; sound.play(Sound::CLICK); }
        if(hit(K_DOWN,1)||hit(K_RIGHT,2)){ row=(row+1)%N; sound.play(Sound::CLICK); }
        if(hit(K_ENTER,K_SPACE)){
            // Point GPS to this gang's Biker Pub in town and ride there to join!
            const auto&PL=cityPoisOf("nice");
            for(int i=0;i<int(PL.size());i++) if(PL[size_t(i)].kind==POI_PUB&&PL[size_t(i)].param==row){ gpsPoi=i; break; }
            panel=NOTHING; sound.play(Sound::CHIME,.8f);
            if(gpsPoi>=0) say("GPS -> "+std::string(PL[size_t(gpsPoi)].name)+" · ROULE JUSQU'AU BAR !",3.0f,true);
            pick=townTrack(); gameMode=MODE_ROAM; roam=true; returnS=-1.f; hasReturnPos=false;
            save.n["mode"]=float(MODE_ROAM); save.n["roam"]=1.f; save.store();
            if(loaded==pick) go([&]{ ride(); });
            else { launchPending=true; ask(pick,tod,false); }
        }
        return;
    }
    if(panel==MISSIONS){
        const int N=int(missionList().size());
        if(hit(K_UP,13)){ row=(row+N-1)%N; sound.play(Sound::CLICK); }
        if(hit(K_DOWN,1)){ row=(row+1)%N; sound.play(Sound::CLICK); }
        if(row<missionScroll) missionScroll=row;
        if(row>=missionScroll+8) missionScroll=row-7;
        if(hit(K_ENTER,K_SPACE)){ sound.play(Sound::CHIME,.8f); launchMission(row); }
        return;
    }
    if(panel==SETTINGS){ const int N=int(options().size()); if(hit(K_UP,13)){ row=(row+N-1)%N; sound.play(Sound::CLICK); } if(hit(K_DOWN,1)){ row=(row+1)%N; sound.play(Sound::CLICK); } if(hit(K_ENTER,K_SPACE)) change(row,1); else if(row>1&&hit(K_LEFT,0)) change(row,-1); else if(row>1&&hit(K_RIGHT,2)) change(row,1); }
}

// ================================================================ CITY SHOPS (SHED): Shop-only customisation (Body&Paint, Performance Tuning, Neon&Visuals)
void Game::dress(){
    race.mine=bike; race.playerTune=tuningOf(bike); race.playerCrew=crew;
    looks[0]=lookOf(bike);
    const auto& w=riderList()[1];
    looks[1]={w.paint,w.suit,w.trim,crewList()[w.crew].colour*.92f,0,2,0,(w.crew*2+1)%int(accentList().size()),(w.crew*2+1)%int(accentList().size()),0,0,1};
}
// ---- riding into a garage of the real town, seen from across the street; then the room takes over
static constexpr float FRONT_RIDE=2.7f;
void Game::arrive(const GarageFront&f,int tab,const std::string&name){
    front=f; frontTab=tab; frontName=name; frontT=0; frontGone=false; panel=NOTHING; toastT=0;
    const Body&b=race.b[0]; frontSide=(b.x-f.door.x)*f.t.x+(b.z-f.door.y)*f.t.y<0?-1.f:1.f;          // from the side the bike came from
    // afterwards one stands on the pavement in front of the door, the garage on the right
    returnX=f.stand.x; returnZ=f.stand.y; returnYaw=atan2f(f.n.y,-f.n.x); hasReturnPos=true;
    for(size_t i=1;i<race.b.size();i++) race.b[i].state=AWAY; race.car.clear();
    Keys none; frontPage(none,0); cut=true;
}
void Game::frontPage(const Keys&k,float dt){
    if(frontGone||race.b.empty()) return;
    for(int key:k.pressed) if(key==K_ENTER||key==K_SPACE||key==K_ESC) frontT=FRONT_RIDE+1;
    frontT+=dt;
    const float2 d=front.door, n=front.n, a=front.t*frontSide;
    const float wide=std::clamp(front.out,4.5f,9.f);
    const float2 p0=d+n*std::min(wide,5.5f)+a*9.f, p1=d+n*3.6f+a*3.2f, p2=d+n*3.8f, p3=d-n*1.5f;          // along the street, round to the door, straight in
    auto at=[&](float u){ const float v=1-u; return p0*(v*v*v)+p1*(3*v*v*u)+p2*(3*v*u*u)+p3*(u*u*u); };
    const float x=std::clamp(frontT/FRONT_RIDE,0.f,1.f), u=x*(1.5f-.5f*x*x);          // brisk at first, slower through the door
    const float2 q=at(u), ahead=at(std::min(1.f,u+.03f)), back=at(std::max(0.f,u-.03f)); const float2 way=simd_length(ahead-back)>1e-3f?simd_normalize(ahead-back):-n;
    float len=0; for(int i=1;i<=16;i++) len+=simd_distance(at(u*i/16),at(u*(i-1)/16));
    const float wall=simd_dot(q-d,n);          // how far from the wall: on the pavement, or still on the street
    Body&b=race.b[0]; const float yaw=atan2f(way.x,way.y); const float speed=x<1?simd_length(way)*(9.f*(1-.75f*x)):0.f;
    b.x=q.x; b.z=q.y; b.y=(cityGrid().real?cityGrid().real->height(q.x,q.y):front.base)+.15f*(1-sstep(front.kerb-.2f,front.kerb+.3f,wall)); b.yaw=yaw; b.grade=0; b.pitch=0; b.lean=std::clamp(remainderf(yaw-atan2f((q-back).x,(q-back).y),6.2831853f)*2.6f,-.30f,.30f); b.steer=0; b.speed=speed; b.wheel=len/.31f; b.state=RIDING; b.brake=x>.55f?1.f:0.f; b.nitro=0; b.throttle=x<.4f?.5f:0.f; b.rpm=.26f+speed*.02f; b.air=false; b.weapon=FIST;
    // the camera stands across the street, on the other side of the door, and comes a little closer
    float out=wide+3.6f-1.0f*x; const float2 side=-a*3.6f; if(cityGrid().real) while(out>4.5f&&cityGrid().real->inHouse(d.x+n.x*out+side.x,d.y+n.y*out+side.y)) out-=.5f;
    const float2 e=d+n*out+side, l=d+n*.6f+(q-d)*.18f;
    shot={v3(e.x,front.base+1.95f,e.y),v3(l.x,front.base+1.9f,l.y),54,0};
    was=race; view=race; view.events.clear(); glow.clear(); lamps.clear(); startLamps(race);          // the road draws `view`
    if(frontT>FRONT_RIDE+.15f){ frontGone=true; const int tab=frontTab; sound.play(Sound::CLUNK,.5f); go([this,tab]{ shed(tab); }); }
}
void Game::shed(int kind){
    terrace=false; winter::on()=false;
    runningMission=-1; frontT=-1; page=SHED; pageT=0; race.roam=false; shopKind=kind; panel=NOTHING;
    // a real shop opens its menu on its own speciality; there the bike rides in from the street
    garageTab=kind==0?4:kind==2?5:0; garageRow=0; garageOpen=false; shedLight=0; shedYaw=shedPitch=shedZoom=0.f; shedFlip=false; shedStreet=kind>=0; shedT=-.25f;
    race.startMode(R.w->trk,MODE_ROAM,BIKES(),0,0,1,0,0); race.laps=0; race.clock=1;
    for(int i=0;i<BIKES();i++) race.b[i].bike=i;
    was=race; view=race;
    want=bike; rolled=float(want); since=0; blip=0; revs=idleRatio(bikeList()[bike].engine); for(float&x:bar) x=0; toastT=0; cut=true;
    styleBeginDraft(); shedPose();
}
// a burst out of the exhaust of this stage, in the rhythm and the voice of this bike
void Game::exhaustDemo(int stage){ demoStage=std::clamp(stage,1,3); const auto& kit=exhaustKit(bikeList()[size_t(bike)].model); demoShots=kit.shots; demoWait=.18f; demoT=.18f+kit.gap*kit.shots+.45f; blip=1.05f; }
// what ENTER (dir 1) or the arrows (dir -1, 1) do to one line of the workshop menu
void Game::garageChange(int item,int dir,bool enter){
    if(!styleDraftOn||styleDraftBike!=bike) styleBeginDraft();
    const std::string& bid=bikeList()[size_t(bike)].id; Tuning&t=styleDraftTune;
    auto turn=[&](int&v,int n){ v=(v+dir+n)%n; sound.play(Sound::CLICK); };
    auto slide=[&](float&v){ float x=v+.25f*dir; if(x>1.05f) x=-1.f; if(x<-1.05f) x=1.f; v=roundf(x*4.f)/4.f; blip=.75f; sound.play(Sound::CLICK); };
    const int part=garagePart(item);
    if(part>=0){          // parts are bought at once, stage by stage
        const int cur=tuningOf(bike).level[part];
        if(!enter){          // the arrows let one hear what the next stage sounds like
            if(part==UP_EXHAUST) exhaustDemo(std::min(cur+1,3)); else if(part==UP_TURBO){ blip=.9f; sound.play(Sound::BOV,.9f,0,bikeList()[bike].engine,.8f,std::min(cur+1,3)); }
            return;
        }
        if(shopKind<0){ sound.play(Sound::CLUNK,.6f); say("APERÇU · LES PIÈCES S'ACHÈTENT DANS UN GARAGE EN VILLE",2.2f); }
        else if(!garageUnlocked()){ sound.play(Sound::CLUNK,.8f); say("REJOINS UN GANG DANS UN BAR D'ABORD",2.0f); }
        else if(!ownsBike(bike)){ sound.play(Sound::CLUNK,.8f); say("ACHÈTE D'ABORD CETTE MOTO",2.0f); }
        else if(cur>=3){ sound.play(Sound::CLICK); say("STAGE MAXIMUM INSTALLÉ",1.5f); }
        else {
            const int cost=partCost(part,cur+1);
            if(cash()>=cost){ save.n["cash"]=float(cash()-cost); save.n["up_"+bid+"_"+std::to_string(part)]=float(cur+1); save.store(); t.level[part]=cur+1; blip=1.2f; if(part==UP_EXHAUST) exhaustDemo(cur+1); else if(part==UP_TURBO) sound.play(Sound::BOV,1.f,0,bikeList()[bike].engine,.8f,cur+1); sound.play(Sound::CHIME,.85f); say(std::string(partName(part))+" -> "+stageName(cur+1),2.0f,true); checkMagazineCover(); }
            else { sound.play(Sound::CLUNK,.8f); say("IL FAUT $"+std::to_string(cost),1.8f); }
        }
        return;
    }
    if(item==G_PAINT) do turn(styleDraftPaint,int(paintList().size())); while(!paintUnlocked(styleDraftPaint));          // a gang's paint shows once earned
    else if(item==G_FINISH) turn(t.finish,FINISH_COUNT);
    else if(item==G_VINYL) turn(t.vinyl,VINYL_COUNT);
    else if(item==G_VINYLCOL) turn(t.vinylCol,int(accentList().size()));
    else if(item==G_RIMCOL) turn(t.rimCol,int(accentList().size()));
    else if(item==G_SWING){ turn(t.swingarm,SWINGARM_COUNT); blip=.8f; }
    else if(item==G_NEON) turn(t.neon,int(neonList().size()));
    else if(item==G_NEONSYNC) turn(t.neonMode,NEON_MODE_COUNT);
    else if(item==G_RIMNEON) turn(t.rimNeon,2);
    else if(item==G_FLAME){ turn(t.flame,int(flameList().size())); blip=1.0f; }
    else if(item==G_MAP){ turn(t.boostMap,BOOST_MAP_COUNT); blip=1.05f; }
    else if(item==G_GEAR) slide(t.gearRatio);
    else if(item==G_SUSP) slide(t.suspStiff);
    else if(item==G_POPS){ turn(t.exhaustMode,EXHAUST_MODE_COUNT); blip=1.15f; if(t.exhaustMode>=1&&t.level[UP_EXHAUST]>0) exhaustDemo(t.level[UP_EXHAUST]); }
    else if(item==G_MAG&&enter){
        int earned=0; while(earned<int(magCovers().size())&&save.get("mag_"+std::to_string(magCovers()[earned].stars))>0) ++earned;
        if(earned>0){ magTier=earned-1; panel=MAGAZINE; sound.play(Sound::CHIME,.8f); }
        else { sound.play(Sound::CLUNK,.6f); say("AUCUNE COUVERTURE POUR L'INSTANT : SOIGNE LE LOOK DE TA MOTO",2.4f); }
    }
}
// B: buy what is shown on the bike, or the bike itself
void Game::garageBuy(){
    if(!ownsBike(bike)){
        const int price=bikePrice(bike);
        if(shopKind<0){ sound.play(Sound::CLUNK,.6f); say("APERÇU · LES MOTOS S'ACHÈTENT DANS UN GARAGE EN VILLE",2.2f); }
        else if(!garageUnlocked()){ sound.play(Sound::CLUNK,.8f); say("REJOINS UN GANG DANS UN BAR POUR ACHETER",2.2f); }
        else if(cash()>=price){ save.n["cash"]=float(cash()-price); save.n["own_"+bikeList()[size_t(bike)].id]=1; save.n["bike"]=float(bike); lastOwnedBike=bike; save.store(); blip=1.5f; sound.play(Sound::CHIME,.9f); say("MOTO ACHETÉE : "+bikeList()[size_t(bike)].name+" !",2.2f,true); }
        else { sound.play(Sound::CLUNK,.8f); say("IL FAUT $"+std::to_string(price)+" POUR CETTE MOTO",2.0f); }
        return;
    }
    if(dynoDirty()){ const Tuning keep=styleDraftTune; const int paint=styleDraftPaint; if(dynoApplyDraft()){ styleDraftTune=keep; std::copy_n(tuningOf(bike).level,UP_COUNT,styleDraftTune.level); styleDraftPaint=paint; } }
    if(styleDirty()) styleBuyDraft();
}
void Game::shedPage(const Keys&k,float dt,bool busy){
    const int n=BIKES(); auto hit=[&](int a,int b=-1){ for(int p:k.pressed) if(p==a||p==b) return true; return false; }; const int was=want; since+=dt;
    if(!styleDraftOn||styleDraftBike!=bike) styleBeginDraft();
    auto exitShop=[&](bool forceRide){
        styleCancelDraft();
        if(!ownsBike(bike)) bike=ownsBike(lastOwnedBike)?lastOwnedBike:STARTER_BIKE;
        lastOwnedBike=bike; save.n["bike"]=float(bike); save.store();
        if(forceRide||returnS>=0.f){ blip=1.2f; go([&]{ ride(); }); }
        else go([&]{ attract(); });
    };
    const float ride=shedStreet?GARAGE_ARRIVAL:GARAGE_SHORT;
    if(!busy){
        if(panel==MAGAZINE){
            if(hit(K_ENTER,K_SPACE)||hit(K_ESC)){ panel=NOTHING; sound.play(Sound::CLICK); }
        } else if(shedT<ride&&(hit(K_ENTER,K_SPACE)||hit(K_ESC))){
            shedT=ride+.2f;          // no patience: the bike is on the lift at once
        } else {
            const GarageCat&C=garageCat(garageTab);
            if(!garageOpen){
                if(hit(K_UP,13)){ garageTab=(garageTab+GARAGE_CATS-1)%GARAGE_CATS; sound.play(Sound::CLICK); }
                if(hit(K_DOWN,1)){ garageTab=(garageTab+1)%GARAGE_CATS; sound.play(Sound::CLICK); }
                if(hit(K_LEFT,0)||hit(K_Q)) want--;
                if(hit(K_RIGHT,2)||hit(K_E)) want++;
                if(hit(K_ENTER,K_SPACE)){ garageOpen=true; garageRow=0; sound.play(Sound::CLICK); }
                else if(hit(K_ESC)){
                    if(styleDirty()||dynoDirty()){ styleCancelDraft(); styleBeginDraft(); sound.play(Sound::CLICK); say("APERÇU ANNULÉ",1.6f); }
                    else exitShop(false);
                }
            } else {
                if(hit(K_UP,13)){ garageRow=(garageRow+C.n-1)%C.n; sound.play(Sound::CLICK); }
                if(hit(K_DOWN,1)){ garageRow=(garageRow+1)%C.n; sound.play(Sound::CLICK); }
                garageRow=std::clamp(garageRow,0,C.n-1);
                if(hit(K_LEFT,0)) garageChange(C.item[garageRow],-1,false);
                if(hit(K_RIGHT,2)) garageChange(C.item[garageRow],1,false);
                if(hit(K_ENTER,K_SPACE)) garageChange(C.item[garageRow],1,true);
                if(hit(K_ESC)){ garageOpen=false; sound.play(Sound::CLICK); }
            }
            if(hit(K_B)) garageBuy();
            if(hit(K_T)){ shedLight=(shedLight+1)%3; sound.play(Sound::CLICK); }
            if(hit(K_C)){ shedFlip=!shedFlip; since=0; sound.play(Sound::CLICK); }
            if(hit(K_R)) exitShop(true);
        }
    }
    if(want!=was){ bike=((want%n)+n)%n; if(ownsBike(bike)) lastOwnedBike=bike; styleBeginDraft(); since=0; blip=0; shedStreet=false; shedT=0; sound.play(Sound::CLICK); }
    shedYaw=std::clamp(shedYaw+k.camX*1.4f*dt,-.38f,.38f);
    shedZoom=std::clamp(shedZoom+k.camZoom*1.2f*dt,0.f,1.f);
    demoT=std::max(0.f,demoT-dt); if(demoShots>0&&(demoWait-=dt)<=0){ demoWait=exhaustKit(bikeList()[size_t(bike)].model).gap; sound.play(Sound::BACKFIRE,.72f+.14f*demoStage,0,bikeList()[size_t(bike)].engine,.8f,demoStage); demoShots--; }
    const float before=shedT; shedT+=dt;
    if(shedStreet&&before<=0&&shedT>0) sound.play(Sound::CLUNK,.35f);
    const float b0=shedT-(shedStreet?GARAGE_ARRIVAL:GARAGE_SHORT)-.35f; if(b0>0&&b0-dt<=0) sound.play(Sound::CLUNK,.5f);          // the side stand
    const bool gas=blip>0?blip>.55f:(b0>.15f&&b0<.37f)||(b0>.72f&&b0<1.05f); blip=std::max(0.f,blip-dt); revs=freeRev(bikeList()[bike].engine,revs,gas?1.f:0.f,dt);
    shedPose();
}
// where the bike is in the photograph of the room this frame
void Game::shedPose(){
    const int n=BIKES(); const GaragePose g=garagePose(shedT,shedStreet); shedRiding=g.riding;
    shedLooks.resize(n);
    for(int i=0;i<n;i++){
        Body&b=race.b[i]; b.state=i==bike?RIDING:AWAY;
        shedLooks[i]=(i==bike&&styleDraftOn&&styleDraftBike==bike)?lookFor(i,styleDraftTune,styleDraftPaint):lookOf(i);
        if(i!=bike) continue;
        const float turn=g.riding?0.f:shedYaw+(shedFlip?float(M_PI):0.f);
        b.x=g.x; b.y=g.y; b.z=g.z; b.yaw=g.yaw+turn; b.grade=g.grade; b.lean=g.lean; b.steer=g.steer; b.pitch=0; b.speed=g.speed; b.wheel=g.travelled/.31f; b.brake=0; b.nitro=0; b.weapon=FIST; b.who=0; b.air=false;
        b.rpm=g.riding?.22f+std::min(g.speed*.07f,.4f):revs; b.throttle=!g.riding&&blip>.55f?1.f:0.f; b.shake=g.riding?0.f:revs*.06f;
    }
    glow.clear(); lamps.clear(); shot={v3(0,1.55f,0),v3(0,1.55f,1),45.93f,0};
    const GarageCat&C=garageCat(garageTab); const int item=C.item[std::clamp(garageRow,0,C.n-1)];
    shedStudio.zoom=1+.8f*shedZoom; shedStudio.mood=shedLight;
    const bool shown=styleDraftOn&&styleDraftBike==bike;          // no fire out of the exhaust the bike came with, unless another one is being tried
    shedStudio.flame=demoT>0?std::min(1.f,.25f+demoT*1.4f):shown&&styleDraftTune.level[UP_EXHAUST]>0?(garageOpen&&(item==G_FLAME||item==G_POPS||item==G_EXHAUST)?1.f:std::clamp(blip-.4f,0.f,.6f)):0.f;
}
