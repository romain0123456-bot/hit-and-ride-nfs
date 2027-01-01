// Underground Moto game loop: Home, Garage Tuning Shop, Crews, Missions, Riding (Free Roam/Circuit/Sprint/Drag/Outrun), Pause, Result & Persistent FM Radio.
#include "game.h"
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

// ================================================================ career helpers (Garage tuning, ownership, missions, FM Radio)
int Game::paintNow(int b) const { return std::clamp(int(save.get("paint_"+bikeList()[std::clamp(b,0,BIKES()-1)].id,float(paintOf(b)))),0,int(paintList().size())-1); }
Tuning Game::tuningOf(int b) const {
    Tuning t; const std::string& id=bikeList()[std::clamp(b,0,BIKES()-1)].id;
    for(int k=0;k<UP_COUNT;k++) t.level[k]=std::clamp(int(save.get("up_"+id+"_"+std::to_string(k),0)),0,3);
    t.neon=std::clamp(int(save.get("neon_"+id, b==0?1.f:0.f)),0,int(neonList().size())-1);
    t.flame=std::clamp(int(save.get("flame_"+id,0)),0,int(flameList().size())-1);
    t.finish=std::clamp(int(save.get("fin_"+id,0)),0,FINISH_COUNT-1);
    t.vinyl=std::clamp(int(save.get("vin_"+id,0)),0,VINYL_COUNT-1);
    t.vinylCol=std::clamp(int(save.get("vcol_"+id,1)),0,int(accentList().size())-1);
    t.rimCol=std::clamp(int(save.get("rcol_"+id,0)),0,int(accentList().size())-1);
    t.swingarm=std::clamp(int(save.get("swg_"+id,0)),0,SWINGARM_COUNT-1);
    t.neonMode=std::clamp(int(save.get("nmod_"+id,0)),0,NEON_MODE_COUNT-1);
    t.rimNeon=std::clamp(int(save.get("rneo_"+id,0)),0,1);
    t.gearRatio=std::clamp(save.get("gear_"+id,0.f),-1.f,1.f);
    t.suspStiff=std::clamp(save.get("susp_"+id,0.f),-1.f,1.f);
    t.boostMap=std::clamp(int(save.get("bmap_"+id,1.f)),0,BOOST_MAP_COUNT-1);
    t.exhaustMode=std::clamp(int(save.get("exh_"+id,1.f)),0,EXHAUST_MODE_COUNT-1);
    return t;
}
Look Game::lookFor(int b, const Tuning& tu, int paintIdx) const {
    const Paint& p=paintList()[size_t(std::clamp(paintIdx,0,int(paintList().size())-1))];
    (void)b;
    return {p.paint,p.suit,p.trim,neonList()[size_t(tu.neon)].col,tu.flame,tu.finish,tu.vinyl,tu.vinylCol,tu.rimCol,tu.swingarm,tu.neonMode,tu.rimNeon,sound.songBpm.load()};
}
Look Game::lookOf(int b) const {
    return lookFor(b, tuningOf(b), paintNow(b));
}
void Game::styleBeginDraft(){
    styleDraftBike=std::clamp(bike,0,BIKES()-1);
    styleDraftPaint=paintNow(styleDraftBike);
    styleDraftTune=tuningOf(styleDraftBike);
    styleDraftOn=true;
}
void Game::styleCancelDraft(){
    if(styleDraftBike>=0&&styleDraftBike<BIKES()){
        styleDraftPaint=paintNow(styleDraftBike);
        styleDraftTune=tuningOf(styleDraftBike);
    }
    styleDraftOn=false;
}
bool Game::styleDirty() const {
    if(!styleDraftOn||styleDraftBike!=bike) return false;
    const Tuning s=tuningOf(bike);
    return styleDraftPaint!=paintNow(bike)||styleDraftTune.finish!=s.finish||styleDraftTune.vinyl!=s.vinyl||
           styleDraftTune.vinylCol!=s.vinylCol||styleDraftTune.rimCol!=s.rimCol||styleDraftTune.swingarm!=s.swingarm||
           styleDraftTune.neon!=s.neon||styleDraftTune.neonMode!=s.neonMode||styleDraftTune.rimNeon!=s.rimNeon||
           styleDraftTune.flame!=s.flame;
}
bool Game::dynoDirty() const {
    if(!styleDraftOn||styleDraftBike!=bike) return false;
    const Tuning s=tuningOf(bike);
    return fabsf(styleDraftTune.gearRatio-s.gearRatio)>.01f||fabsf(styleDraftTune.suspStiff-s.suspStiff)>.01f||
           styleDraftTune.boostMap!=s.boostMap||styleDraftTune.exhaustMode!=s.exhaustMode;
}
bool Game::dynoApplyDraft(){
    if(!dynoDirty()) return false;
    if(!garageUnlocked()||!ownsBike(bike)||shopKind!=1){
        sound.play(Sound::CLUNK,.8f);
        say("MOTO POSSÉDÉE ET GARAGE PERFORMANCE REQUIS",2.2f);
        return false;
    }
    const std::string& bid=bikeList()[size_t(bike)].id;
    save.n["gear_"+bid]=roundf(std::clamp(styleDraftTune.gearRatio,-1.f,1.f)*4.f)/4.f;
    save.n["susp_"+bid]=roundf(std::clamp(styleDraftTune.suspStiff,-1.f,1.f)*4.f)/4.f;
    save.n["bmap_"+bid]=float(std::clamp(styleDraftTune.boostMap,0,BOOST_MAP_COUNT-1));
    save.n["exh_"+bid]=float(std::clamp(styleDraftTune.exhaustMode,0,EXHAUST_MODE_COUNT-1));
    save.store();
    styleBeginDraft();
    blip=1.1f;
    sound.play(Sound::CHIME,.9f);
    say("RÉGLAGES BANC DYNO APPLIQUÉS",2.0f,true);
    return true;
}
int Game::styleBasketCost() const {
    if(!styleDirty()) return 0;
    const Tuning s=tuningOf(bike);
    int total=0;
    if(styleDraftPaint!=paintNow(bike))     total+=styleCost(0,0);
    if(styleDraftTune.finish!=s.finish)     total+=styleCost(0,1);
    if(styleDraftTune.vinyl!=s.vinyl)       total+=styleCost(0,2);
    if(styleDraftTune.vinylCol!=s.vinylCol) total+=styleCost(0,3);
    if(styleDraftTune.rimCol!=s.rimCol)     total+=styleCost(0,4);
    if(styleDraftTune.swingarm!=s.swingarm) total+=styleCost(0,5);
    if(styleDraftTune.neon!=s.neon)         total+=styleCost(2,0);
    if(styleDraftTune.neonMode!=s.neonMode) total+=styleCost(2,1);
    if(styleDraftTune.rimNeon!=s.rimNeon)   total+=styleCost(2,2);
    if(styleDraftTune.flame!=s.flame)       total+=styleCost(2,3);
    return total;
}
bool Game::styleBuyDraft(){
    if(!styleDirty()) return false;
    if(!garageUnlocked()||!ownsBike(bike)||(shopKind!=0&&shopKind!=2)){
        sound.play(Sound::CLUNK,.8f);
        say("MOTO POSSÉDÉE ET ATELIER EN VILLE REQUIS",2.2f);
        return false;
    }
    const Tuning s=tuningOf(bike);
    const bool hasTab0=(styleDraftPaint!=paintNow(bike)||styleDraftTune.finish!=s.finish||styleDraftTune.vinyl!=s.vinyl||
                        styleDraftTune.vinylCol!=s.vinylCol||styleDraftTune.rimCol!=s.rimCol||styleDraftTune.swingarm!=s.swingarm);
    const bool hasTab2=(styleDraftTune.neon!=s.neon||styleDraftTune.neonMode!=s.neonMode||
                        styleDraftTune.rimNeon!=s.rimNeon||styleDraftTune.flame!=s.flame);
    if((shopKind==0&&hasTab2)||(shopKind==2&&hasTab0)){
        sound.play(Sound::CLUNK,.8f);
        say("PIÈCES D'UN AUTRE ATELIER DANS L'APERÇU",2.2f);
        return false;
    }
    const int total=styleBasketCost();
    if(total>cash()){
        sound.play(Sound::CLUNK,.85f);
        say("SOLDE INSUFFISANT · $"+std::to_string(total),2.2f);
        return false;
    }
    const std::string& bid=bikeList()[size_t(bike)].id;
    auto markKit=[&](int tab,int opt){
        save.n["kit_"+bid+"_"+std::to_string(tab)+"_"+std::to_string(opt)]=1.f;
    };
    if(total>0) save.n["cash"]=float(cash()-total);
    if(styleDraftPaint!=paintNow(bike)){ save.n["paint_"+bid]=float(styleDraftPaint); markKit(0,0); }
    if(styleDraftTune.finish!=s.finish){ save.n["fin_"+bid]=float(styleDraftTune.finish); markKit(0,1); }
    if(styleDraftTune.vinyl!=s.vinyl){ save.n["vin_"+bid]=float(styleDraftTune.vinyl); markKit(0,2); }
    if(styleDraftTune.vinylCol!=s.vinylCol){ save.n["vcol_"+bid]=float(styleDraftTune.vinylCol); markKit(0,3); }
    if(styleDraftTune.rimCol!=s.rimCol){ save.n["rcol_"+bid]=float(styleDraftTune.rimCol); markKit(0,4); }
    if(styleDraftTune.swingarm!=s.swingarm){ save.n["swg_"+bid]=float(styleDraftTune.swingarm); markKit(0,5); }
    if(styleDraftTune.neon!=s.neon){ save.n["neon_"+bid]=float(styleDraftTune.neon); markKit(2,0); }
    if(styleDraftTune.neonMode!=s.neonMode){ save.n["nmod_"+bid]=float(styleDraftTune.neonMode); markKit(2,1); }
    if(styleDraftTune.rimNeon!=s.rimNeon){ save.n["rneo_"+bid]=float(styleDraftTune.rimNeon); markKit(2,2); }
    if(styleDraftTune.flame!=s.flame){ save.n["flame_"+bid]=float(styleDraftTune.flame); markKit(2,3); }
    save.store();
    styleBeginDraft();
    sound.play(Sound::CHIME,.9f);
    say(total>0?("PERSONNALISATION ACHETÉE (-$"+std::to_string(total)+")"):"PERSONNALISATION APPLIQUÉE",2.2f,true);
    checkMagazineCover();
    return true;
}
// One purchase per bike and category. Changing colour within a kit stays free.
int Game::styleCost(int tab,int option) const {
    static const int prices[3][6]={{150,500,450,150,500,1200},{},{650,200,600,300}};
    const auto key="kit_"+bikeList()[bike].id+"_"+std::to_string(tab)+"_"+std::to_string(option);
    return save.get(key)>0 ? 0 : prices[tab][option];
}
bool Game::unlockStyle(int tab,int option){
    if(shopKind!=tab||!garageUnlocked()||!ownsBike(bike)){
        say("MOTO POSSÉDÉE ET ATELIER EN VILLE REQUIS",2.f);
        return false;
    }
    const int price=styleCost(tab,option);
    if(price>cash()){ say("SOLDE INSUFFISANT · $"+std::to_string(price),2.f); return false; }
    if(price){
        save.n["cash"]=float(cash()-price);
        save.n["kit_"+bikeList()[bike].id+"_"+std::to_string(tab)+"_"+std::to_string(option)]=1;
    }
    return true;
}
void Game::checkMagazineCover(){
    if(!ownsBike(bike)||demo!=ME||wait) return;
    const float sr=starRatingOf(tuningOf(bike), paintNow(bike));
    const int tier=starTierOf(sr);
    const auto& MC=magCovers();
    for(int i=0;i<int(MC.size());i++){
        const std::string key="mag_"+std::to_string(MC[size_t(i)].stars);
        if(missionsDoneCount()>=coverRequirement(i) && tier>=MC[size_t(i)].stars && !save.n.count(key)){
            save.n[key]=1.f;
            save.n["cash"]=float(cash()+MC[size_t(i)].cashBonus);
            save.n["rep"]=float(totalRep()+MC[size_t(i)].repBonus);
            if(crew>=0) save.n["crew_rep_"+std::to_string(crew)]=crewRep(crew)+float(MC[size_t(i)].repBonus);
            save.store();
            magTier=i;
            panel=MAGAZINE;
            sound.play(Sound::CHIME,1.f);
            say("COUVERTURE MAGAZINE "+std::to_string(MC[size_t(i)].stars)+"★ DÉBLOQUÉE !",3.0f,true);
            return;
        }
    }
}
bool Game::ownsBike(int b) const {
    if(bikePrice(b)<=0||demo!=ME||wait) return true;
    return save.get("own_"+bikeList()[std::clamp(b,0,BIKES()-1)].id,0)>.5f;
}
bool Game::missionDone(int idx) const {
    const auto&M=missionList(); if(idx<0||idx>=int(M.size())) return false;
    return save.get(std::string("mis_")+M[size_t(idx)].id,0)>.5f;
}
int Game::nextMission() const {
    for(int i=0;i<int(missionList().size());i++) if(!missionDone(i)) return i;
    return -1;
}
int Game::missionsDoneCount() const {
    int n=0; for(int i=0;i<int(missionList().size());i++) if(missionDone(i)) n++; return n;
}
void Game::saveGame(bool announce){
    save.n["bike"]=float(ownsBike(bike)?bike:lastOwnedBike);
    save.n["crew"]=float(crew);
    save.n["mode"]=float(gameMode);
    save.n["tod"]=float(tod);
    save.n["hour"]=dayTime;
    save.n["cycle"]=float(cycleMode);
    save.n["manual_gear"]=manualGear?1.f:0.f;
    save.n["radio"]=float(radioIdx);
    save.n["fuel"]=race.fuel;
    if(!save.store()){ if(announce) say("ÉCHEC DE LA SAUVEGARDE",2.f,true); return; }
    if(announce){ sound.play(Sound::CHIME,.7f); say("CARRIÈRE SAUVEGARDÉE !",2.0f,true); }
}
void Game::refuelAtStation(bool roadside){
    if(roadside){
        const int cost=std::min(cash(), 150);
        if(cost>0) save.n["cash"]=float(cash()-cost);
        race.fuel=std::max(race.fuel, 0.35f);
        race.lowFuel=false; race.outOfFuel=false; lowFuelWarned=false;
        save.n["fuel"]=race.fuel; save.store();
        sound.play(Sound::CHIME,.85f);
        say("DÉPANNAGE ESSENCE +35% (-$"+std::to_string(cost)+") · FILE À UNE STATION !",3.0f,true);
        return;
    }
    const int cost=std::max(10, int(roundf((1.f-std::clamp(race.fuel,0.f,1.f))*60.f)));
    const int paid=(cash()>=cost)?cost:cash();
    if(paid>0) save.n["cash"]=float(cash()-paid);
    const bool firstFill=!fueledOnce();
    race.fuel=1.0f; race.lowFuel=false; race.outOfFuel=false; lowFuelWarned=false;
    save.n["fuel"]=1.0f;
    save.n["fueled_once"]=1.f;
    save.store();
    sound.play(Sound::CHIME,.95f); sound.play(Sound::PICK,.8f);
    if(firstFill){
        gpsPoi=-1; autoSetGps();
        say("PLEIN FAIT (100% · -$"+std::to_string(paid)+") !  CH.4 -> SOIRÉE SUR LA PROMENADE",3.4f,true);
    } else {
        say("PLEIN D'ESSENCE TERMINÉ !  (100% · -$"+std::to_string(paid)+")",2.4f,true);
    }
}
void Game::joinCrew(int idx){
    idx=std::clamp(idx,0,CREW_COUNT-1);
    const bool firstGang=(crew<0);
    if(firstGang&&missionsDoneCount()<1&&demo==ME&&!wait){
        sound.play(Sound::CLUNK,.85f);
        say("TERMINE LA MISSION 1 D'ABORD POUR REJOINDRE UN GANG !",2.6f);
        return;
    }
    crew=idx; save.n["crew"]=float(crew);
    if(firstGang&&!save.n.count("gang_bonus")){
        save.n["gang_bonus"]=1;
        save.n["cash"]=float(cash()+1500);
        // Trigger Chapter 3 (Le Plein Avant la Nuit): drop fuel to reserve (15%) and route GPS to Gas Station!
        if(!fueledOnce()){
            race.fuel=std::min(race.fuel, 0.15f);
            race.lowFuel=true; lowFuelWarned=true;
            save.n["fuel"]=race.fuel;
        }
        gpsPoi=-1; autoSetGps();
        say("GANG REJOINT : "+std::string(crewList()[size_t(crew)].name)+" (+$1,500) · RÉSERVE ESSENCE -> STATION !",3.8f,true);
    } else {
        say("GANG REJOINT : "+std::string(crewList()[size_t(crew)].name),2.4f,true);
    }
    save.store();
    sound.play(Sound::CHIME,.95f);
    panel=NOTHING;
}
void Game::setManualGear(bool on){
    manualGear=on; race.manualGear=on;
    save.n["manual_gear"]=on?1.f:0.f; save.store();
}
float Game::poiS(int poiIdx) const {
    const auto&P=cityPoiList();
    if(poiIdx<0||poiIdx>=int(P.size())||!R.w) return 0.f;
    return P[size_t(poiIdx)].frac*R.w->trk.len;
}
void Game::autoSetGps(){
    if(freeBike||!R.w||R.w->trk.def.biome!=CITY||gpsPoi>=0) return;
    const auto&P=cityPoiList();
    auto findId=[&](const char* id){ for(int i=0;i<int(P.size());i++) if(std::string(P[size_t(i)].id)==id) return i; return -1; };
    auto findKind=[&](int k){ for(int i=0;i<int(P.size());i++) if(P[size_t(i)].kind==k&&!P[size_t(i)].hidden) return i; return -1; };
    const int st=storyStage();
    if(st==0)      gpsPoi=findId("mis_spot");                                  // Ch.1: Promenade Mission 1
    else if(st==1) gpsPoi=findKind(POI_PUB);                                   // Ch.2: Biker Gang Pub
    else if(st==2) gpsPoi=findId("gas_prom");                                  // Ch.3: Station-Service Promenade
    else if(st==3) gpsPoi=findId("mis_spot");                                  // Ch.4: Soirée sur la Promenade
    else if(st==4) gpsPoi=!visitedMeet()?findId("meet_port"):findId("mis_massena"); // Ch.5: Port Bike Meet -> Place Masséna
    else if(st==5) gpsPoi=!dragWon()?findId("mis_drag"):(!visitedVillage()?findId("vil_gas"):findId("mis_spot")); // Ch.6: Drag 1000m -> A8 -> Village
    else           gpsPoi=findId("mis_massena");                               // Ch.7: Roi d'Azuria Bay Finale
}
void Game::enterPoi(int poiIdx){
    const auto&P=cityPoiList();
    if(poiIdx<0||poiIdx>=int(P.size())) return;
    const CityPoi&p=P[size_t(poiIdx)];
    if(freeBike){ say("LIEU DISPONIBLE EN CARRIÈRE",2.f); return; }
    if(page==RIDE&&R.w&&R.w->trk.def.biome==CITY&&!race.b.empty()){
        returnS=race.b[0].s; returnX=race.b[0].x; returnZ=race.b[0].z; returnYaw=race.b[0].yaw; hasReturnPos=true;
    }
    if(gpsPoi==poiIdx) gpsPoi=-1;
    if(p.kind==POI_GAS){
        refuelAtStation(false);
        return;
    }
    if(p.kind==POI_MEET){
        if(!visitedMeet()){
            save.n["visited_meet"]=1.f; save.n["rep"]=float(totalRep()+200); save.store();
            say("BIKE MEET DU PORT REJOINT !  (+200 REP)",2.8f,true);
        }
        open(MEET);
        return;
    }
    if(p.kind==POI_SHOP_PAINT||p.kind==POI_SHOP_TUNE||p.kind==POI_SHOP_NEON){
        // Bayview Village Route 99 Gas & Garage automatically refuels your bike on arrival!
        if(std::string(p.id)=="vil_gas" && race.fuel < 0.99f){
            refuelAtStation(false);
        }
        if(!garageUnlocked()){
            sound.play(Sound::CLUNK,.85f);
            say("REJOINS UN GANG DANS UN PUB POUR UTILISER LES ATELIERS !",3.0f,true);
            return;
        }
        const int tab=p.param;
        sound.play(Sound::CHIME,.75f);
        go([this,tab]{ shed(tab); });
    } else if(p.kind==POI_PUB){
        pubCrew=std::clamp(p.param,0,CREW_COUNT-1);
        open(PUB);
    } else if(p.kind==POI_MISSION){
        if(p.param==1){ launchMission(storyStage()==4?nextMission():(missionsDoneCount()>=16?19:3)); }        // Départ Place Masséna (m04 / Finale m20)
        else if(p.param==2){ launchMission(6); }                              // Drag 1000m Ligne Droite (m07)
        else if(storyStage()==3){ launchMission(nextMission()); }                         // Ch.4 Soirée sur la Promenade (m02)
        else if(activeMission>=0&&activeMission<int(missionList().size())) launchMission(activeMission);
        else open(MISSIONS);
    }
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

std::string Game::dayClockText() const {
    float h = fmodf(fmodf(dayTime, 24.f) + 24.f, 24.f);
    int hh = int(h);
    int mm = int((h - float(hh)) * 60.f);
    char b[48];
    snprintf(b, sizeof b, "%02d:%02d · %s", hh, mm, dayPhaseName(h));
    return b;
}

void Game::setTod(int t_){
    tod=((t_%TOD_COUNT)+TOD_COUNT)%TOD_COUNT;
    dayTime=todToHour(tod);
    loadedTod=tod;
    if(cycleMode==2){ cycleMode=0; autoCycle=false; save.n["cycle"]=0.f; }
    save.n["tod"]=float(tod); save.n["hour"]=dayTime; save.store();
}

void Game::setCycleMode(int m){
    cycleMode=((m%3)+3)%3;
    autoCycle=(cycleMode==1);
    if(cycleMode==2){ dayTime=23.25f; tod=TOD_NIGHT; }
    save.n["cycle"]=float(cycleMode); save.n["hour"]=dayTime; save.n["tod"]=float(tod); save.store();
}
void Game::setAutoCycle(bool on){ setCycleMode(on?1:0); }

bool Game::poiFound(int idx) const {
    const auto&PL=cityPoiList();
    if(idx<0||idx>=int(PL.size())) return false;
    const CityPoi&p=PL[size_t(idx)];
    if(!p.hidden||freeBike||demo!=ME||wait) return true;
    return save.get(std::string("found_")+p.id,0.f)>.5f;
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
    save.load(home+"/underground_save.txt");
    if(!save.s.count("name")&&!wait){
        Save legacy; legacy.load(home+"/save.txt");
        if(legacy.s.count("name")) save.s["name"]=legacy.s["name"];
        if(legacy.s.count("number")) save.s["number"]=legacy.s["number"];
    }
    R.ui.setPic(11,root+"/assets/cards/logo.png"); if(wait) save.file="";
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
    if(!wait) sound.start();
    looks.clear();
    for(size_t i=0;i<riderList().size();i++){
        const auto&w=riderList()[i];
        float3 nc=(w.crew>=0&&w.crew<CREW_COUNT)?crewList()[size_t(w.crew)].colour*.55f:v3(0,0,0);
        looks.push_back({w.paint,w.suit,w.trim,nc,0});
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
    if(save.n.count("track")) pick=std::clamp(int(save.n["track"]),0,int(trackList().size())-1);
    if(first>=0) pick=first;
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
void Game::attract(float from){
    page=HOME; pageT=0; homeRow=0; freeBike=false; runningMission=-1; activeMission=nextMission(); if(!ownsBike(bike)) bike=ownsBike(lastOwnedBike)?lastOwnedBike:STARTER_BIKE;
    race.roam=false; tape=nullptr; tail=0; tv.clear(); tvFull=false; dress();
    uint32_t sd=seed?seed:uint32_t(arc4random()|1);
    race.startMode(R.w->trk,MODE_CIRCUIT,COP(),0,vehicles(),sd,0,0); race.laps=0; race.clock=5;
    float s=from>=0?from:BEST[std::clamp(R.w->trk.def.biome,0,3)];
    for(int i=0;i<int(race.b.size());i++){ Body&b=race.b[i]; float q=s+(i?6+i*7.5f:0); b.gear=4; b.prog=q; race.place(b,q,i?(i%2?1.9f:-1.9f):.9f,33); b.hp=1; b.safe=i?1:1e9f; race.mind[i].rest=1+i*.7f; }
    was=race; view=race;
    cam=POSTER; rig={}; lastShot=-1; slowT=0; cut=true;
}

void Game::launchMission(int idx){
    const auto&ML=missionList(); if(idx<0||idx>=int(ML.size())) return;
    freeBike=false; runningMission=activeMission=idx; const MissionSpec&m=ML[size_t(idx)];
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
    if(!freeBike){
        if(!ownsBike(bike)) bike=ownsBike(lastOwnedBike)?lastOwnedBike:STARTER_BIKE;
        lastOwnedBike=bike;
    }
    page=RIDE; pageT=0; panel=NOTHING; nearPoi=-1; launchPending=false; dress();
    lastCashGain=0; lastRepGain=lastStyleRep=0; lastMissionWon=false; lastRankUp.clear(); lastDistrict.clear();
    lastChronoMedal=0; lastChronoNewBest=false; lastChronoPrevBest=0.f;
    int useMode=gameMode; float distOrLaps=0, atS=0; int nRiders=int(riderList().size());
    if(runningMission>=0&&runningMission<int(missionList().size())){
        const MissionSpec&m=missionList()[size_t(runningMission)];
        if(m.trackId==R.w->trk.def.id&&m.mode==useMode){ distOrLaps=m.distOrLaps; atS=m.startS; nRiders=std::min(COP(),m.rivals+1); }
    }
    if(useMode==MODE_ROAM){
        nRiders=5;                                       // player + 4 roaming crew riders around the city!
        if(returnS>=0.f&&R.w->trk.def.biome==CITY&&!hasReturnPos){ atS=returnS; returnS=-1.f; }
    } else if(useMode==MODE_DRAG||useMode==MODE_OUTRUN){ nRiders=2; }
    else if(useMode==MODE_DRIFT||useMode==MODE_CHRONO){ nRiders=1; }
    const float waitT=(useMode==MODE_ROAM||useMode==MODE_OUTRUN)?0.f:((useMode==MODE_DRAG||useMode==MODE_DRIFT||useMode==MODE_CHRONO)?4.2f:5.4f);
    race.manualGear=manualGear;
    race.fuelEnabled=(demo==ME&&!wait&&!freeBike);
    race.trafficHour=dayTime;
    // The tank stays untouched in exhibition modes. Race::move gates consumption.
    race.startMode(R.w->trk,useMode,nRiders,waitT,vehicles(),seed?seed:uint32_t(arc4random()|1),distOrLaps,atS);
    if(runningMission>=0) race.prepareRivals(runningMission);
    if((runningMission>=0&&(useMode==MODE_CIRCUIT||useMode==MODE_SPRINT))||
       (race.openCity()&&!freeBike&&demo==ME&&!wait)) race.enablePatrol();
    if(race.openDrag()) looks[1]=looks[race.b[1].who];
    if(useMode==MODE_ROAM&&R.w->trk.def.biome==CITY&&hasReturnPos&&!race.b.empty()){
        race.placeAt(race.b[0],returnX,returnZ,returnYaw,0.f);
        hasReturnPos=false; returnS=-1.f;
    }
    roam=race.roam;
    if(useMode==MODE_ROAM){ race.clock=race.b[0].lapT0=3; tally("free"); autoSetGps(); }
    else if(useMode==MODE_OUTRUN){ race.clock=race.b[0].lapT0=1; }
    race.help=save.get("help")>.5f; person={}; person.fights=false;
    lapList.clear(); record=haveDelta=false; deltaT=toastT=slowT=lostT=wrongT=0; placeWas=0; placeT=9;
    auto&id=R.w->trk.def.id; best0=roam?0:save.get("best_"+id); for(int k=0;k<2;k++) split[k]=0;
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

void Game::grantRewards(bool won, int place, bool isOutrun){
    lastCashGain=0; lastRepGain=0; lastStyleRep=0; lastMissionWon=false; lastRankUp.clear();
    lastChronoMedal=0; lastChronoNewBest=false; lastChronoPrevBest=0.f;
    if(race.mode==MODE_CHRONO&&!race.b.empty()){
        const float fin=race.b[0].done;
        lastChronoMedal=chronoMedalFor(fin,{race.targetDist,race.chronoGold,race.chronoSilver,race.chronoBronze});
    }
    if(freeBike||replay||demo!=ME) return;
    if(race.mode==MODE_CHRONO){
        if(race.b.empty()||race.b[0].done<=0.f) return;
        const std::string id=R.w->trk.def.id;
        const float fin=race.b[0].done;
        const std::string bestKey="chrono_best_"+id, medKey="chrono_medal_"+id;
        const float prevBest=save.get(bestKey,0.f);
        lastChronoPrevBest=prevBest;
        if(prevBest<=0.f||fin<prevBest){
            save.n[bestKey]=fin;
            lastChronoNewBest=true;
        }
        const int prevMedal=std::clamp(int(save.get(medKey,0.f)),0,3);
        int baseCash=0, baseRep=0;
        if(lastChronoMedal>prevMedal){
            for(int t=prevMedal+1;t<=lastChronoMedal;++t){
                baseCash+=chronoTierCash(t);
                baseRep+=chronoTierRep(t);
            }
            save.n[medKey]=float(lastChronoMedal);
            lastRankUp=std::string("MÉDAILLE ")+chronoMedalName(lastChronoMedal)+" DÉBLOQUÉE !";
        } else if(lastChronoMedal>=1){
            baseCash=250+(lastChronoNewBest?150:0);
            baseRep=40+(lastChronoNewBest?25:0);
            if(lastChronoNewBest) lastRankUp="NOUVEAU RECORD PERSONNEL !";
        }
        baseCash+=race.nearMisses*45;
        if(crew==CREW_REDLINE) baseCash=int(roundf(baseCash*1.15f));
        if(crew==CREW_PHANTOMS) baseRep=int(roundf(baseRep*1.20f));
        if(baseCash>0) save.n["cash"]=float(cash()+baseCash);
        if(baseRep>0){
            save.n["rep"]=float(totalRep()+baseRep);
            if(crew>=0&&crew<CREW_COUNT){
                const float prevCrewRep=crewRep(crew);
                const int prevRank=crewRankLevel(prevCrewRep);
                save.n["crew_rep_"+std::to_string(crew)]=prevCrewRep+float(baseRep);
                if(crewRankLevel(prevCrewRep+float(baseRep))>prevRank)
                    lastRankUp=std::string(crewList()[size_t(crew)].name)+" -> "+crewRankName(prevCrewRep+float(baseRep));
            }
        }
        lastCashGain=baseCash; lastRepGain=baseRep;
        save.n["fuel"]=race.fuel;
        save.store();
        return;
    }
    int baseCash=0, baseRep=0;
    bool missionMatch=false;
    if(race.mode==MODE_DRAG&&won) save.n["drag_won"]=1.f;
    if(runningMission>=0&&runningMission<int(missionList().size())){
        const MissionSpec&m=missionList()[size_t(runningMission)];
        if(m.trackId==R.w->trk.def.id&&m.mode==race.mode) missionMatch=true;
        // Prologue Mission 1 clears on podium (top 3) so a starter Nineteen 500 rider progresses cleanly; later missions require 1st
        const bool cleared=(runningMission==0)?(place<=3):won;
        if(missionMatch&&cleared){
            if(!missionDone(runningMission)){
                // First clear: pay one-time mission purse + style bonus capped at 15% of base REP.
                lastStyleRep=int(std::clamp(race.styleScore/20.f,0.f,.15f*m.rep));
                baseCash=m.cash+5*lastStyleRep; baseRep=m.rep+lastStyleRep;
                save.n[std::string("mis_")+m.id]=1; lastMissionWon=true;
                if(crew<0) lastRankUp="CHAPITRE 2 : REJOINS UN GANG POUR DÉBLOQUER LES ATELIERS !";
                else if(nextMission()<0){
                    save.n["career_complete"]=1.f;
                    lastRankUp="ROI D'AZURIA BAY · FINALE ACCOMPLIE !";
                }
            } else {
                // Replay / rematch of a cleared mission: reduced rematch purse, never duplicating one-time story rewards.
                const int rCash=missionRematchCash(m), rRep=missionRematchRep(m);
                lastStyleRep=int(std::clamp(race.styleScore/40.f,0.f,.10f*rRep));
                baseCash=rCash+5*lastStyleRep; baseRep=rRep+lastStyleRep;
                lastRankUp="REVANCHE GAGNÉE · PRIME DE REMATCH";
            }
            // Auto-select next incomplete mission (-1 once all 20 missions are complete)
            activeMission=nextMission();
        }
    }
    if(baseCash==0){
        if(isOutrun){ baseCash=won?1200:200; baseRep=won?220:40; }
        else if(place==1){ baseCash=1800; baseRep=300; }
        else if(place==2){ baseCash=1100; baseRep=190; }
        else if(place==3){ baseCash=700; baseRep=120; }
        else { baseCash=350; baseRep=60; }
    }
    const int styleBonus=race.nearMisses*45+race.perfectShifts*65;
    baseCash+=styleBonus;
    if(crew==CREW_REDLINE) baseCash=int(roundf(baseCash*1.15f));
    if(crew==CREW_PHANTOMS) baseRep=int(roundf(baseRep*1.20f));
    save.n["cash"]=float(cash()+baseCash);
    save.n["rep"]=float(totalRep()+baseRep);
    if(crew>=0&&crew<CREW_COUNT){
        const float prevCrewRep=crewRep(crew);
        const int prevRank=crewRankLevel(prevCrewRep);
        save.n["crew_rep_"+std::to_string(crew)]=prevCrewRep+float(baseRep);
        const int newRank=crewRankLevel(prevCrewRep+float(baseRep));
        if(newRank>prevRank) lastRankUp=std::string(crewList()[size_t(crew)].name)+" -> "+crewRankName(prevCrewRep+float(baseRep));
    }
    lastCashGain=baseCash; lastRepGain=baseRep;
    save.n["fuel"]=race.fuel;
    save.store();
}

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
    struct Ear{ Game&g; float dt; bool soft; ~Ear(){ const bool turb=(g.tuningOf(g.bike).level[UP_TURBO]>=1||g.bike>=5); const bool inTun=(g.R.w&&g.R.w->trk.def.biome==CITY&&!g.seen().b.empty()&&cityGrid().inTunnel(g.seen().b[0].x,g.seen().b[0].z)); const bool rainOn=(g.weatherCycle.rain>.15f); if(g.page==SHED) g.sound.listen(g.race,g.shot.eye,g.shot.at,dt,1,.12f,.68f,g.cut,g.bike,turb,false,false); else if(!g.seen().b.empty()) g.sound.listen(g.seen(),g.shot.eye,g.shot.at,dt,g.page==HOME?.32f:(g.page==PAUSED||soft)?0:1,g.page==HOME?.35f:(g.page==PAUSED||soft)?.70f:g.slowT>.2f||(g.onTv()&&g.tv.pace()<.6f)?.35f:0,(g.page==PAUSED||soft)?.65f:1,g.cut,-1,turb,inTun,rainOn); } } ear{*this,dt,rideOverlay};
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
    if(cycleMode==2){ dayTime=23.25f; tod=TOD_NIGHT; }
    else if(autoCycle&&!busy&&!rideOverlay&&(page==RIDE||page==HOME||page==SHED)){
        const float speedH=(page==RIDE)?(24.f/144.f):(24.f/180.f);
        dayTime=fmodf(dayTime+dt*speedH,24.f);
        tod=hourToTod(dayTime);
    }
    if(!busy&&!rideOverlay&&(page==RIDE||page==HOME||page==SHED)) weatherCycle.advance(dt,cycleMode);
    show.fx.models=&R.models; show.fx.renderTime=t; show.fx.hour=dayTime;
    if(page==HOME&&!busy) homePage(k,dt);
    if(page==SHED){ shedPage(k,dt,busy); return; }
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
    for(auto&e:race.events){ if(!onTv()) hear(race,e); if(e.kind==RESET&&e.rider==0&&!onTv()){ cut=true; rig.fresh=true; } if(page==RIDE) happened(e); }
    if(page==RIDE&&demo==ME&&!replay) score(save.n,race,dt*pace);
    if(page==RIDE){ watch(dt*pace); const Body&b=race.b[0]; if(b.state==RIDING&&(race.clock>0||race.burnout>.05f)){ const float slip=std::max(race.rearSlide,race.powerSlide); shake[1]=std::max(shake[1],std::min(.40f,b.off*fabsf(b.speed)*.014f+slip*.16f+race.burnout*.32f)); if(b.nitro>0) shake[0]=std::max(shake[0],.28f); } }
    if(page==HOME){ static const int plan[3]={POSTER,LOW,POSTER}; static const float end[3]={15,21,33}; if(pageT>=end[2]&&loaded==pick){ attract(); dim=1; } int s=0; while(s<2&&pageT>=end[s]) s++; if(s!=lastShot){ lastShot=s; cam=plan[s]; rig.fresh=true; cut=true; } }
    int mode=cam; if(page==RIDE&&race.clock<-3.1f){ mode=race.clock<-4.5f?GRID:LOW; if(mode!=lastShot){ rig.fresh=true; cut=true; } lastShot=mode; } else if(page==RIDE&&lastShot>=0){ rig.fresh=true; cut=true; lastShot=-1; }
    if(page==RESULT){ static const int plan[4]={ROADSIDE,DRONE,LOW,ROADSIDE}; int s=int(pageT/6); if(!onTv()&&s!=lastShot){ lastShot=s; cam=plan[s%4]; rig.fresh=true; cut=true; } mode=cam;
        if(pageT>1&&!busy){ if(tvFull){ if(hit(K_ESC,K_V)||hit(K_ENTER,K_SPACE)){ tvFull=false; sound.play(Sound::CLICK); } if(onTv()&&hit(K_RIGHT,2)) tv.show(tv.k+1); if(onTv()&&hit(K_LEFT,0)) tv.show(tv.k-1); } else if(hit(K_V)&&tv.state==2){ tvFull=true; tv.show(0); sound.play(Sound::CLICK); } else if(hit(K_ENTER,K_SPACE)) go([&]{ ride(); }); else if(hit(K_ESC)) go([&]{ attract(); }); }
        if(page==RESULT&&tv.state==2){ std::vector<Event> ev; if(tv.step(dt,ev)||tv.fresh){ tv.fresh=false; cut=true; tvT=0; } tvT+=dt; tv.view.events=ev; const float slow=dt*tv.pace(); shot=tv.camera(dt); show.step(tv.view,*R.w,slow,shot,cut,cycleMode==2); for(auto&e:ev) hear(tv.view,e); startLamps(tv.view); glow.insert(glow.end(),show.spr.begin(),show.spr.end()); return; } }
    if(race.b[0].state!=RIDING&&page!=HOME) mode=CRASH;
    if((page==HOME&&panel==SETTINGS)!=behind){ behind=!behind; rig.fresh=true; cut=true; } if(behind) mode=BACKVIEW;
    const float u=std::clamp(replay&&page==RIDE?(steps%2+acc/DT)*.5f:acc/DT,0.f,1.f); if(cut||was.b.size()!=race.b.size()) view=race; else { between(was,race,u,view); view.events=race.events; }
    const bool inTunNow=!view.b.empty()&&(R.w->trk.def.biome==CITY?
        cityGrid().inTunnel(view.b[0].x,view.b[0].z):R.w->trk.roofed(view.b[0].s));
    const float visRain=weatherCycle.visibleRain(inTunNow);
    shown=mode; shot=cameraFor(view,0,mode,rig,dt*pace,t); show.step(view,*R.w,dt*pace,shot,cut,visRain>.15f); show.rain=cut?visRain:show.rain+(visRain-show.rain)*(1.f-expf(-dt*5.f)); startLamps(race); poiBeacons(); glow.insert(glow.end(),show.spr.begin(),show.spr.end());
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
        case PERFECT_SHIFT: sound.play(Sound::CHIME,.55f,0); sound.play(Sound::BLAST,.35f,0); break;
        case BAD_SHIFT: sound.play(Sound::CLUNK,.85f,0); break;
        case NOS_REFILL: sound.play(Sound::PICK,.95f,0); break;
        case BACKFIRE: sound.play(Sound::BACKFIRE,std::clamp(e.power,.5f,1.f)*g,pan); break;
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
    f.bike=bike; f.on=b.state==RIDING&&!replay; f.revs=bikeRpm(b.bike,b.rpm); f.gas=b.throttle; f.speed=fabsf(b.speed); f.rough=b.off; f.brake=race.frontBrakeNow; f.abs=race.frontBrakeNow>.82f&&f.speed>9&&b.off<.3f?1:0; f.nitro=std::min(1.f,b.nitro*3); f.wobble=std::min(1.f,b.wob); f.limit=b.rpm>.985f&&b.throttle>.6f?1:0; f.rain=(show.rain>.4f&&!(R.w->trk.def.biome==CITY?cityShelter(b.x,b.z):R.w->trk.roofed(b.s)))?1:0;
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
    if(cop&&fabsf(copGap)<160) f.light=sinf(t*14)>0?0xFF0A00:0x0A20FF; else if(b.nitro>0) f.light=flameList()[size_t(tu.flame)].hex; return f;
}

void Game::happened(const Event&e){
    if(demo==ME&&!replay) score(save.n,race,e);
    if(e.kind==COUNT) sound.play(Sound::BEEP); if(e.kind==GO) sound.play(Sound::GO);
    if(e.kind==SIREN) say(race.isBlocker(e.rider)?"BARRAGE SUR L’A8":race.isInterceptor(e.rider)?"INTERCEPTEUR POLICE DÉPLOYÉ":e.power>1?"RENFORTS DE POLICE":"PATROUILLE EN APPROCHE",1.8f);
    if(e.kind==ESCAPED) say("POLICE SEMÉE",2.2f,true);
    if(e.kind==BUSTED&&race.openCity()){
        say("INTERPELLÉ  ·  FIN DE POURSUITE",2.6f,true);
        return;
    }
    if(e.rider!=0) return; auto&id=R.w->trk.def.id;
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
    if(e.kind==FINISH){
        const bool won=(race.mode==MODE_OUTRUN)?(race.outrunResult==1):(race.mode==MODE_DRIFT)?(race.driftScore>=race.driftTarget):(race.mode==MODE_CHRONO)?(race.chronoMedalNow()>=1):(race.b[0].place==1);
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
    lostT=open?(b.state==RIDING&&cityGrid().distFromAsphalt(b.x,b.z)>6.5f&&fabsf(v)<4.f?lostT+dt:0.f):(b.state==RIDING&&fabsf(b.d)>T.def.half+2.5f&&fabsf(v)<7?lostT+dt:0);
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
            pick=0; returnX=2230.f; returnZ=-480.f; returnYaw=1.5708f; hasReturnPos=true;
            say("BAYVIEW VILLAGE  ·  AUTOROUTE A8 & CORNICHE -> AZURIA BAY",3.2f,true);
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
    const int nTracks=int(trackList().size());
    if(r==0){
        // MODE CARRIÈRE (7 chapitres guidés, sauvegarde automatique, moto de départ NINETEEN 500)
        if(dir!=0){ pick=(pick+nTracks+dir)%nTracks; sound.play(Sound::CLICK); return; }
        freeBike=false;
        if(!ownsBike(bike)) bike=ownsBike(lastOwnedBike)?lastOwnedBike:STARTER_BIKE;
        if(wait||demo!=ME){
            if(loaded==pick) go([&]{ ride(); });
            else { launchPending=true; ask(pick,tod,false); }
            return;
        }
        auto findPoi=[&](const char* id){ const auto&P=cityPoiList(); for(int i=0;i<int(P.size());i++) if(std::string(P[size_t(i)].id)==id) return i; return 0; };
        auto launchCityRoam=[&](int targetPoi, const std::string& msg){
            pick=0; gameMode=MODE_ROAM; roam=true; gpsPoi=targetPoi; returnS=-1.f; hasReturnPos=false;
            save.n["mode"]=float(MODE_ROAM); save.n["roam"]=1.f; save.store();
            say(msg,3.4f,true);
            if(loaded==pick) go([&]{ ride(); });
            else { launchPending=true; ask(pick,tod,false); }
        };
        const int st=storyStage();
        if(st==0){
            launchMission(0);                                                       // Ch.1 Premier Tour Promenade
        } else if(st==1){
            launchCityRoam(findPoi("pub_redline"), "CH.2 · GPS -> REDLINE PUB · REJOINS UN GANG !");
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
            else if(!visitedVillage()) launchCityRoam(findPoi("vil_gas"), "CH.6 · PRENDS L'AUTOROUTE NORD A8 -> BAYVIEW VILLAGE !");
            else if(activeMission>=0&&activeMission<int(missionList().size())) launchMission(activeMission);
            else launchCityRoam(findPoi("mis_massena"), "AZURIA BAY · EXPLORATION LIBRE");
        } else if(activeMission>=0&&activeMission<int(missionList().size())&&!missionDone(activeMission)){
            launchMission(activeMission);
        } else {
            launchCityRoam(findPoi("mis_massena"), "ROI D'AZURIA BAY · REVANCHE FINALE À PLACE MASSÉNA");
        }
    } else if(r==1){
        // BALADE LIBRE — choisir circuit & moto
        if(dir==0){ freeIsRace=false; open(FREERIDE); }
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
        if(dir==0) open(CREWS);
    } else if(r==7){
        if(dir==0) open(SETTINGS);
    } else if(r==8){
        if(dir==0) open(LEAVE);
    }
}

void Game::homePage(const Keys&k,float dt){
    const int ROWS=9;
    auto hit=[&](int a,int b=-1){ for(int p:k.pressed) if(p==a||p==b) return true; return false; };
    if(panel){ panelKeys(k); return; }
    if(hit(K_TAB)){ open(WORLDMAP); return; }
    if(hit(K_B)){ freeBike=false; go([&]{ shed(-1); }); return; }
    if(hit(K_V)){ open(STATS); return; }
    if(hit(K_T)){ setTod(tod+1); sound.play(Sound::CLICK); say(dayClockText(),2.0f); return; }
    if(hit(K_UP,13)){ homeRow=(homeRow+ROWS-1)%ROWS; sound.play(Sound::CLICK); }
    if(hit(K_DOWN,1)){ homeRow=(homeRow+1)%ROWS; sound.play(Sound::CLICK); }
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
        else if(freeRow==rMode){ gameMode=(gameMode+MODE_COUNT-1)%MODE_COUNT; if(gameMode==MODE_ROAM) gameMode=MODE_CHRONO; }
        else if(freeRow==rTod) setTod(tod+TOD_COUNT-1);
        else if(freeRow==rBike) freeBikeIdx=(freeBikeIdx+nBikes-1)%nBikes;
        sound.play(Sound::CLICK);
    }
    if(hit(K_RIGHT,2)){
        if(freeRow==0) pick=(pick+1)%nTracks;
        else if(freeRow==rMode){ gameMode=(gameMode+1)%MODE_COUNT; if(gameMode==MODE_ROAM) gameMode=MODE_CIRCUIT; }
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
        if(hit(K_ESC,K_TAB)){ panel=NOTHING; sound.play(Sound::CLICK); return; }
        if(hit(K_UP,13)||hit(K_LEFT,0)){ mapSel=(mapSel+N-1)%N; sound.play(Sound::CLICK); }
        if(hit(K_DOWN,1)||hit(K_RIGHT,2)){ mapSel=(mapSel+1)%N; sound.play(Sound::CLICK); }
        if(hit(K_C)){ gpsPoi=-1; sound.play(Sound::CLICK); say("GPS ROUTE EFFACÉE",1.6f); return; }
        if(hit(K_ENTER,K_SPACE)){
            gpsPoi=mapSel; const CityPoi&p=PL[size_t(gpsPoi)];
            panel=NOTHING; sound.play(Sound::CHIME,.8f);
            say("GPS -> "+std::string(p.name)+" ("+p.district+")",2.6f,true);
            if(page==HOME){
                pick=0; gameMode=MODE_ROAM; roam=true; returnS=-1.f; hasReturnPos=false;
                save.n["mode"]=float(MODE_ROAM); save.n["roam"]=1.f; save.store();
                if(loaded==pick) go([&]{ ride(); });
                else { launchPending=true; ask(pick,tod,false); }
            }
        }
        return;
    }
    if(panel==PUB){
        if(hit(K_ESC)){ panel=NOTHING; sound.play(Sound::CLICK); return; }
        if(hit(K_ENTER,K_SPACE)){ joinCrew(pubCrew); }
        return;
    }
    if(panel==MEET){
        static const int MEET_MIS[4]={4, 3, 1, 6}; // Duel du Port (m05), Départ Place Masséna (m04), Soirée Promenade (m02), Drag 1000m (m07)
        if(hit(K_ESC)){ panel=NOTHING; sound.play(Sound::CLICK); return; }
        if(hit(K_UP,13)){ row=(row+4)%5; sound.play(Sound::CLICK); }
        if(hit(K_DOWN,1)){ row=(row+1)%5; sound.play(Sound::CLICK); }
        if(hit(K_ENTER,K_SPACE)){
            sound.play(Sound::CHIME,.9f);
            if(row==4) launchChrono(0,false);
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
            // Point GPS to this gang's Biker Pub in Nice Côte d'Azur and ride there to join!
            const auto&PL=cityPoiList();
            for(int i=0;i<int(PL.size());i++) if(PL[size_t(i)].kind==POI_PUB&&PL[size_t(i)].param==row){ gpsPoi=i; break; }
            panel=NOTHING; sound.play(Sound::CHIME,.8f);
            if(gpsPoi>=0) say("GPS -> "+std::string(PL[size_t(gpsPoi)].name)+" · ROULE JUSQU'AU PUB !",3.0f,true);
            pick=0; gameMode=MODE_ROAM; roam=true; returnS=-1.f;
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
struct Spot { float s,d; bool back; float3 key,rim; };
static const Spot SPOT[4]={ {2442,2.4f,false,v3(1,.86f,.70f),v3(1,.55f,.25f)}, {5028,-2.4f,true,v3(1,.95f,.88f),v3(1,.80f,.55f)}, {1980,2.2f,false,v3(1,.96f,.92f),v3(.75f,.88f,1)}, {380,-2.4f,false,v3(.94f,.92f,1.f),v3(.08f,.80f,1.f)} };
void Game::dress(){
    race.mine=bike; race.playerTune=tuningOf(bike); race.playerCrew=crew;
    looks[0]=lookOf(bike);
    const auto& w=riderList()[1];
    looks[1]={w.paint,w.suit,w.trim,crewList()[w.crew].colour*.55f,0};
}
void Game::shed(int kind){
    runningMission=-1; page=SHED; pageT=0; race.roam=false; shopKind=kind; panel=NOTHING;
    garageTab=(kind>=0&&kind<=2)?kind:0; garageRow=0; shedLight=0; shedYaw=shedPitch=shedZoom=0.f;
    race.startMode(R.w->trk,MODE_ROAM,BIKES(),0,0,1,0,0); race.laps=0; race.clock=1;
    for(int i=0;i<BIKES();i++) race.b[i].bike=i;
    was=race; view=race;
    want=bike; rolled=want-.55f; since=0; blip=0; revs=idleRatio(bikeList()[bike].engine); for(float&x:bar) x=0; toastT=0; cut=true;
    styleBeginDraft();
}
void Game::shedPage(const Keys&k,float dt,bool busy){
    const int n=BIKES(); auto hit=[&](int a,int b=-1){ for(int p:k.pressed) if(p==a||p==b) return true; return false; }; const int was=want; since+=dt;
    const std::string& bid=bikeList()[size_t(bike)].id;
    if(!styleDraftOn||styleDraftBike!=bike) styleBeginDraft();
    auto exitShop=[&](bool forceRide){
        styleCancelDraft();
        if(!ownsBike(bike)) bike=ownsBike(lastOwnedBike)?lastOwnedBike:STARTER_BIKE;
        lastOwnedBike=bike; save.n["bike"]=float(bike); save.store();
        if(forceRide||returnS>=0.f){ blip=1.2f; go([&]{ ride(); }); }
        else go([&]{ attract(); });
    };
    if(!busy){
        if(panel==MAGAZINE){
            if(hit(K_ENTER,K_SPACE)||hit(K_ESC)){ panel=NOTHING; sound.play(Sound::CLICK); }
        } else {
            // Shop-only customisation: each physical City Shop specializes in its own bay (Paint/Look, Performance/Dyno, or Neon/Visuals)
            if(shopKind<0){
                if(hit(K_TAB)){ garageTab=(garageTab+1)%3; garageRow=0; sound.play(Sound::CLICK); }
                if(hit(K_Q)){ garageTab=(garageTab+2)%3; garageRow=0; sound.play(Sound::CLICK); }
                if(hit(K_E)){ garageTab=(garageTab+1)%3; garageRow=0; sound.play(Sound::CLICK); }
            } else if(hit(K_TAB)){
                sound.play(Sound::CLUNK,.6f);
                say(shopKind==0?"VISITE LE GARAGE PERFORMANCE OU LE SHOP NÉON SUR LA CARTE":shopKind==1?"VISITE L'ATELIER PEINTURE OU LE SHOP NÉON SUR LA CARTE":"VISITE L'ATELIER PEINTURE OU PERFORMANCE SUR LA CARTE",2.4f);
            }
            if(hit(K_LEFT,0)) want--;
            if(hit(K_RIGHT,2)) want++;
            if(garageTab==0){
                // BODY, PAINT & LOOK SHOP (6 rows: Paint, Finish, Vinyl, Vinyl Accent, Anodized Rims, Drag Swingarm)
                const int PROWS=6;
                if(hit(K_UP,13)){ garageRow=(garageRow+PROWS-1)%PROWS; sound.play(Sound::CLICK); }
                if(hit(K_DOWN,1)){ garageRow=(garageRow+1)%PROWS; sound.play(Sound::CLICK); }
                if(hit(K_ENTER,K_SPACE)){
                    if(shopKind==0&&!ownsBike(bike)){
                        int price=bikePrice(bike);
                        if(!garageUnlocked()){ sound.play(Sound::CLUNK,.8f); say("REJOINS UN GANG DANS UN PUB POUR ACHETER",2.2f); }
                        else if(cash()>=price){ save.n["cash"]=float(cash()-price); save.n["own_"+bid]=1; save.n["bike"]=float(bike); lastOwnedBike=bike; save.store(); styleBeginDraft(); blip=1.5f; sound.play(Sound::CHIME,.9f); say("MOTO ACHETÉE : "+bikeList()[size_t(bike)].name+" !",2.2f,true); }
                        else { sound.play(Sound::CLUNK,.8f); say("IL FAUT $"+std::to_string(price)+" POUR CETTE MOTO",2.0f); }
                    } else {
                        // Free live 3D preview before buying; confirm with B / Acheter button or cancel with ESC.
                        if(garageRow==0) styleDraftPaint=(styleDraftPaint+1)%int(paintList().size());
                        else if(garageRow==1) styleDraftTune.finish=(styleDraftTune.finish+1)%FINISH_COUNT;
                        else if(garageRow==2) styleDraftTune.vinyl=(styleDraftTune.vinyl+1)%VINYL_COUNT;
                        else if(garageRow==3) styleDraftTune.vinylCol=(styleDraftTune.vinylCol+1)%int(accentList().size());
                        else if(garageRow==4) styleDraftTune.rimCol=(styleDraftTune.rimCol+1)%int(accentList().size());
                        else if(garageRow==5){ styleDraftTune.swingarm=(styleDraftTune.swingarm+1)%SWINGARM_COUNT; blip=.8f; }
                        sound.play(Sound::CLICK);
                    }
                }
            } else if(garageTab==1){
                // APEX PERFORMANCE & DYNO BENCH (5 upgrade stages + Gear Ratio + Suspension + Boost Map + Exhaust/Anti-Lag)
                const int TROWS=UP_COUNT+4;
                if(hit(K_UP,13)){ garageRow=(garageRow+TROWS-1)%TROWS; sound.play(Sound::CLICK); }
                if(hit(K_DOWN,1)){ garageRow=(garageRow+1)%TROWS; sound.play(Sound::CLICK); }
                if(hit(K_ENTER,K_SPACE)){
                    if(garageRow<UP_COUNT){
                        if(shopKind<0){ say("APERÇU · REJOINS LE GARAGE PERFORMANCE EN VILLE",2.f); sound.play(Sound::CLUNK,.6f); }
                        else if(!garageUnlocked()){ sound.play(Sound::CLUNK,.8f); say("REJOINS UN GANG DANS UN PUB D'ABORD",2.0f); }
                        else if(!ownsBike(bike)){ sound.play(Sound::CLUNK,.8f); say("ACHÈTE CETTE MOTO À L'ATELIER PEINTURE",2.0f); }
                        else {
                            Tuning t0=tuningOf(bike); int cur=t0.level[garageRow];
                            if(cur>=3){ sound.play(Sound::CLICK); say("STAGE MAXIMUM INSTALLÉ",1.5f); }
                            else {
                                int cost=partCost(garageRow,cur+1);
                                if(cash()>=cost){ save.n["cash"]=float(cash()-cost); save.n["up_"+bid+"_"+std::to_string(garageRow)]=float(cur+1); save.store(); styleBeginDraft(); blip=1.2f; sound.play(Sound::CHIME,.85f); say(std::string(partName(garageRow))+" -> "+stageName(cur+1),2.0f,true); checkMagazineCover(); }
                                else { sound.play(Sound::CLUNK,.8f); say("IL FAUT $"+std::to_string(cost),1.8f); }
                            }
                        }
                    } else if(garageRow==UP_COUNT){
                        float g=styleDraftTune.gearRatio+.25f; if(g>1.05f) g=-1.f;
                        styleDraftTune.gearRatio=roundf(g*4.f)/4.f; blip=.75f; sound.play(Sound::CLICK);
                    } else if(garageRow==UP_COUNT+1){
                        float s0=styleDraftTune.suspStiff+.25f; if(s0>1.05f) s0=-1.f;
                        styleDraftTune.suspStiff=roundf(s0*4.f)/4.f; blip=.75f; sound.play(Sound::CLICK);
                    } else if(garageRow==UP_COUNT+2){
                        styleDraftTune.boostMap=(styleDraftTune.boostMap+1)%BOOST_MAP_COUNT;
                        blip=1.05f; sound.play(Sound::CLICK);
                    } else {
                        styleDraftTune.exhaustMode=(styleDraftTune.exhaustMode+1)%EXHAUST_MODE_COUNT;
                        blip=1.15f;
                        if(styleDraftTune.exhaustMode>=1) sound.play(Sound::BACKFIRE, styleDraftTune.exhaustMode==2?1.0f:.75f); else sound.play(Sound::CLICK);
                    }
                }
            } else {
                // NEON, RIM LIGHTS, NOS FLAMES & MAGAZINE SHOWCASE (5 rows + Magazine cover row when unlocked)
                int earned=0;
                while(earned<int(magCovers().size())&&save.get("mag_"+std::to_string(magCovers()[earned].stars))>0) ++earned;
                const int VROWS=earned>0?6:5;
                if(garageRow>=VROWS) garageRow=VROWS-1;
                if(hit(K_UP,13)){ garageRow=(garageRow+VROWS-1)%VROWS; sound.play(Sound::CLICK); }
                if(hit(K_DOWN,1)){ garageRow=(garageRow+1)%VROWS; sound.play(Sound::CLICK); }
                if(hit(K_ENTER,K_SPACE)){
                    if(garageRow==0) styleDraftTune.neon=(styleDraftTune.neon+1)%int(neonList().size());
                    else if(garageRow==1) styleDraftTune.neonMode=(styleDraftTune.neonMode+1)%NEON_MODE_COUNT;
                    else if(garageRow==2) styleDraftTune.rimNeon=1-styleDraftTune.rimNeon;
                    else if(garageRow==3){ styleDraftTune.flame=(styleDraftTune.flame+1)%int(flameList().size()); blip=1.0f; }
                    else if(garageRow==4){ setTod(tod+1); }
                    else if(earned>0){ magTier=earned-1; panel=MAGAZINE; sound.play(Sound::CHIME,.8f); return; }
                    sound.play(Sound::CLICK);
                }
            }
            if(hit(K_B)){ if(styleDirty()) styleBuyDraft(); else if(dynoDirty()) dynoApplyDraft(); }
            if(hit(K_T)){ shedLight=(shedLight+1)%3; sound.play(Sound::CLICK); }
            if(hit(K_R)) exitShop(true);
            if(hit(K_ESC)){
                if(styleDirty()||dynoDirty()){ styleCancelDraft(); styleBeginDraft(); sound.play(Sound::CLICK); say("APERÇU ANNULÉ",1.6f); }
                else exitShop(false);
            }
        }
    }
    shedYaw=remainderf(shedYaw+k.camX*2.1f*dt,6.2831853f);
    shedPitch=std::clamp(shedPitch+k.camY*1.1f*dt,-.22f,.45f);
    shedZoom=std::clamp(shedZoom+k.camZoom*1.6f*dt,-.35f,1.f);
    if(want!=was){ bike=((want%n)+n)%n; if(ownsBike(bike)) lastOwnedBike=bike; styleBeginDraft(); since=0; blip=0; sound.play(Sound::CLICK); }
    const float b0=since-.42f; if(b0>0&&b0-dt<=0) sound.play(Sound::CLUNK,.5f); const bool gas=blip>0?blip>.55f:(b0>.05f&&b0<.27f)||(b0>.62f&&b0<.95f); blip=std::max(0.f,blip-dt); revs=freeRev(bikeList()[bike].engine,revs,gas?1.f:0.f,dt);
    Spot P=SPOT[std::clamp(R.w->trk.def.biome,0,3)]; if(spot>=0){ P.s=spot; P.back=spotBack; P.d=P.back?-2.4f:2.4f; } const Track&T=R.w->trk; const float gap=2.95f; rolled+=(want-rolled)*(1-expf(-dt*5.5f)); float3 at=T.at(P.s,P.d); float yaw=T.dir(T.wrap(int(P.s/T.ds)))+(P.back?float(M_PI):0);
    shedLooks.resize(n);
    for(int i=0;i<n;i++){
        Body&b=race.b[i]; float q=remainderf(i-rolled-(n*.5f-1.35f),float(n))+(n*.5f-1.35f); if(q<0) q*=2.6f;
        const float s=P.s-(P.back?-1:1)*q*gap, go_=(P.back?-1:1)*race.gap(s,b.s), w=b.wheel+(fabsf(go_)<4?go_/.31f:0);
        race.place(b,s,P.d,0); if(P.back){ b.yaw+=float(M_PI); b.grade=-b.grade; }
        b.wheel=w; b.weapon=FIST; b.lean=-.17f; b.steer=-3.6f*smooth01(1-fabsf(q)*.8f)-.6f; b.rpm=i==bike&&since>.42f?revs:idleRatio(bikeList()[i].engine); b.throttle=i==bike&&gas?1:0; b.shake=i==bike?revs*.10f:0;
        shedLooks[i]=(i==bike&&styleDraftOn&&styleDraftBike==bike)?lookFor(i,styleDraftTune,styleDraftPaint):lookOf(i);
    }
    glow.clear(); lamps.clear(); shedLamps(at,yaw); shot=shedCamera(T,at,yaw,pageT,shedYaw,shedPitch,shedZoom); show.step(race,*R.w,dt,shot,cut); glow.insert(glow.end(),show.spr.begin(),show.spr.end());
}

void Game::shedLamps(float3 at,float yaw){
    const Track&T=R.w->trk; const Spot&P=SPOT[std::clamp(T.def.biome,0,3)]; const bool night=evalDayCycle(shedPreviewHour(),T.def.biome).night>.3f;
    float3 f=v3(sinf(yaw),0,cosf(yaw)), r=v3(cosf(yaw),0,-sinf(yaw));
    auto lamp=[&](float3 p,float reach,float3 c){ lamps.push_back({make_float4(at+p,reach),make_float4(c,0),simd_make_float4(0,0,0,-1)}); };
    lamp(f*1.9f-r*2.5f+v3(0,2.3f,0),9,P.key*(night?32.f:34.f));
    lamp(f*-.6f+r*2.3f+v3(0,2.0f,0),8,P.rim*(night?24.f:16.f));
}
