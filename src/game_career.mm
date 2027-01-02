// Underground Moto career progression: garage tuning/style/Dyno drafts, economy, fuel, crews, GPS POIs, day clock & rewards.
#include "game.h"
#include <cmath>

// Until 2027 the turbo and the bottles were one part. Whoever had bought it owns both now, stage for stage.
void Game::splitParts(){
    if(save.get("parts")>=2) return;
    bool any=false;
    for(int b=0;b<BIKES();b++){ const std::string id="up_"+bikeList()[size_t(b)].id+"_"; const float had=save.get(id+std::to_string(UP_TURBO)); if(had>0&&save.get(id+std::to_string(UP_NOS))<had){ save.n[id+std::to_string(UP_NOS)]=had; any=true; } }
    save.n["parts"]=2; if(any) save.store();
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
    // a member who has made RUNNER rides in the gang's jacket
    const bool jacket=crew>=0&&crew<CREW_COUNT&&crewRankLevel(crewRep(crew))>=GIFT_JACKET;
    return {p.paint,jacket?gangStyle(crew).suit:p.suit,jacket?gangStyle(crew).trim:p.trim,neonList()[size_t(tu.neon)].col,tu.flame,tu.finish,tu.vinyl,tu.vinylCol,tu.rimCol,tu.swingarm,tu.neonMode,tu.rimNeon,sound.songBpm.load(),tu.level[UP_EXHAUST]};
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
    if(!garageUnlocked()||!ownsBike(bike)||shopKind<0){
        sound.play(Sound::CLUNK,.8f);
        say("MOTO POSSÉDÉE ET GARAGE EN VILLE REQUIS",2.2f);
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
    if(!garageUnlocked()||!ownsBike(bike)||shopKind<0){
        sound.play(Sound::CLUNK,.8f);
        say("MOTO POSSÉDÉE ET ATELIER EN VILLE REQUIS",2.2f);
        return false;
    }
    const Tuning s=tuningOf(bike);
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
    if(b==STARTER_BIKE||demo!=ME||wait) return true;          // a career starts on the smallest bike alone; every other one is earned, even one not yet given a price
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
int Game::gangMission(int c) const {
    const auto&L=missionList(); int first=-1;
    for(int i=0;i<int(L.size());i++) if(L[size_t(i)].crew==c){ if(!missionDone(i)) return i; if(first<0) first=i; }
    return first;
}
// ---------------------------------------------------------------- what rank brings
bool Game::paintUnlocked(int i) const { return i<GANG_PAINT||crewRankLevel(crewRep(i-GANG_PAINT))>=GIFT_PAINT; }
std::string Game::gangGifts(int c,float had,float now){
    const int from=crewRankLevel(had), to=crewRankLevel(now); std::string got;
    auto crossed=[&](int level){ return from<level&&to>=level; };
    if(crossed(GIFT_JACKET)) got+="  ·  BLOUSON DU GANG";
    if(crossed(GIFT_PAINT)) got+="  ·  PEINTURE DU GANG AU GARAGE";
    const std::string flag="gift_"+std::to_string(c);
    if(to>=GIFT_BIKE&&save.get(flag)<.5f){
        const std::string id=bikeList()[size_t(gangStyle(c).bike)].id;
        save.n[flag]=1; save.n["own_"+id]=1; save.n["paint_"+id]=float(GANG_PAINT+c);
        got+="  ·  MOTO DU GANG AU GARAGE";
    }
    return got;
}

// ---------------------------------------------------------------- the gang's jobs
static int poiNamed(const char* id){ const auto&P=cityPoiList(); for(int i=0;i<int(P.size());i++) if(std::string(P[size_t(i)].id)==id) return i; return -1; }

bool Game::startContract(int i){
    if(i<0||i>=int(contractList().size())) return false;
    const ContractSpec&c=contractList()[size_t(i)];
    auto no=[&](const char* why){ sound.play(Sound::CLUNK,.85f); say(why,2.6f); return false; };
    if(crew!=c.crew) return no("CE CONTRAT EST RÉSERVÉ AUX MEMBRES DU GANG");
    if(freeBike||!race.openCity()||race.b.empty()) return no("REPRENDS TA MOTO DE CARRIÈRE EN VILLE");
    if(c.kind==JOB_PASSES&&vehicles()<=0) return no("ACTIVE LE TRAFIC DANS LES RÉGLAGES");
    if(c.kind==JOB_ESCAPE&&(int(race.b.size())<=COP()||race.pursuit.heat>0)) return no("PAS DE CAVALE POSSIBLE POUR L'INSTANT");
    job={}; job.id=i; job.from=job.last=race.clock; job.passes0=race.nearMisses; job.limit=c.seconds;
    gpsPoi=-1;
    if(c.kind==JOB_STOPS){
        // the time allowed comes from the streets to ride, at an easy town pace
        float x=race.b[0].x, z=race.b[0].z, yaw=race.b[0].yaw, metres=0;
        for(const char* s:c.stops){ if(!s) break; const int p=poiNamed(s); if(p<0) continue; const CityPoi&q=cityPoiList()[size_t(p)]; const float straight=hypotf(q.wx-x,q.wz-z); metres+=std::max(straight,cityGrid().route(x,z,yaw,q.wx,q.wz).distance); x=q.wx; z=q.wz; }
        job.limit=30.f+metres/11.f;
        gpsPoi=poiNamed(c.stops[0]);
    }
    if(gpsPoi<0&&c.kind!=JOB_STOPS) autoSetGps();
    sound.play(Sound::CHIME,.9f); say(std::string("CONTRAT ACCEPTÉ · ")+c.title,3.f,true);
    return true;
}
void Game::dropContract(const char* why){
    if(!job.on()) return;
    job={}; gpsPoi=-1; autoSetGps();
    if(why){ sound.play(Sound::CLUNK,.85f); say(std::string("CONTRAT PERDU · ")+why,3.f); }
}
void Game::payContract(){
    Game&g=*this;
    const ContractSpec&c=contractList()[size_t(g.job.id)];
    int pay=c.cash, rep=c.rep;
    if(g.crew==CREW_REDLINE) pay=int(roundf(pay*1.15f));
    if(g.crew==CREW_PHANTOMS) rep=int(roundf(rep*1.20f));
    const float had=g.crewRep(c.crew);
    g.save.n["cash"]=float(g.cash()+pay);
    g.save.n["rep"]=float(g.totalRep()+rep);
    g.save.n["crew_rep_"+std::to_string(c.crew)]=had+float(rep);
    g.save.n[std::string("job_")+c.id]=g.save.get(std::string("job_")+c.id)+1;
    g.save.store();
    std::string line="CONTRAT RÉUSSI  ·  +$"+std::to_string(pay)+"  +"+std::to_string(rep)+" REP";
    if(crewRankLevel(had+float(rep))>crewRankLevel(had)) line+=std::string("  ·  RANG ")+crewRankName(had+float(rep));
    line+=g.gangGifts(c.crew,had,had+float(rep));
    g.save.store(); if(!g.looks.empty()) g.looks[0]=g.lookOf(g.bike);
    g.job={}; g.gpsPoi=-1; g.autoSetGps();
    g.sound.play(Sound::CHIME,1.f); g.say(line,4.f,true);
}
void Game::stepContract(){
    if(!job.on()) return;
    if(!race.openCity()||race.b.empty()){ dropContract(nullptr); return; }
    const ContractSpec&c=contractList()[size_t(job.id)]; const Body&b=race.b[0];
    const float dt=std::max(0.f,race.clock-job.last); job.last=race.clock;
    if(race.clock-job.from>job.limit){ dropContract("TEMPS ÉCOULÉ"); return; }
    if(c.kind==JOB_STOPS){
        const int p=poiNamed(c.stops[job.stop]);
        if(p<0){ dropContract("DESTINATION INTROUVABLE"); return; }
        if(gpsPoi<0) gpsPoi=p;
        const CityPoi&q=cityPoiList()[size_t(p)];
        if(b.state!=RIDING||hypotf(b.x-q.wx,b.z-q.wz)>=46.f) return;
        const int next=job.stop+1;
        if(next>=int(std::size(c.stops))||!c.stops[next]){ payContract(); return; }
        job.stop=next; gpsPoi=poiNamed(c.stops[next]);
        sound.play(Sound::CHIME,.75f); say("ÉTAPE "+std::to_string(next)+" FAITE",2.f,true);
    } else if(c.kind==JOB_WHEELIE){
        if(b.state==RIDING&&race.wheelie>.12f&&b.speed>3.f) job.done+=b.speed*dt;
        if(job.done>=c.goal) payContract();
    } else if(c.kind==JOB_PASSES){
        job.done=float(race.nearMisses-job.passes0);
        if(job.done>=c.goal) payContract();
    } else if(c.kind==JOB_ESCAPE){
        if(race.pursuit.heat>0) job.chased=true;
        else if(!job.chased){ race.copAt=0; race.pursuit.offence=10.f; }          // somebody reported us: a patrol is sent without waiting for us to speed
    }
}
void Game::contractEvent(const Event&e){
    if(!job.on()) return;
    const ContractSpec&c=contractList()[size_t(job.id)];
    if(e.kind==BUSTED) dropContract("INTERPELLÉ");
    else if(e.kind==ESCAPED){ if(c.kind==JOB_ESCAPE&&job.chased) payContract(); }
    else if(e.rider!=0) return;
    else if(e.kind==FELL&&c.noFall) dropContract("TU ES TOMBÉ");
    else if((e.kind==HIT_CAR||(e.kind==HIT_RAIL&&e.power>.25f))&&c.noHit) dropContract("UN CHOC DE TROP");
}

void Game::joinCrew(int idx){
    idx=std::clamp(idx,0,CREW_COUNT-1);
    if(job.on()&&contractList()[size_t(job.id)].crew!=idx) job={};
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
    else if(st==5) gpsPoi=!dragWon()?findId("mis_drag"):findId("mis_spot");       // Ch.6: Drag 1000m, puis les courses
    else           gpsPoi=findId("mis_massena");                               // Ch.7: Roi d'Azura Bay Finale
}
void Game::enterPoi(int poiIdx){
    const auto&P=cityPoiList();
    if(poiIdx<0||poiIdx>=int(P.size())) return;
    const CityPoi&p=P[size_t(poiIdx)];
    if(freeBike){ say("LIEU DISPONIBLE EN CARRIÈRE",2.f); return; }
    if(page==RIDE&&R.w&&R.w->trk.def.biome==CITY&&!race.b.empty()){
        returnS=race.b[0].s; returnX=race.b[0].x; returnZ=race.b[0].z; returnYaw=race.b[0].yaw; hasReturnPos=true; returnTown=R.w->trk.def.id;
    }
    if(gpsPoi==poiIdx) gpsPoi=-1;
    if(p.kind==POI_PLACE) return;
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
            say("REJOINS UN GANG DANS UN BAR POUR UTILISER LES ATELIERS !",3.0f,true);
            return;
        }
        const int tab=p.param;
        sound.play(Sound::CHIME,.75f);
        // in the real town the bike first rides in through the door of the garage, seen from across the street
        const GarageFront*g=nullptr; if(cityGrid().real) for(const auto&f:garageFronts()) if(!strcmp(f.id,p.id)) g=&f;
        if(g&&page==RIDE&&!race.b.empty()) arrive(*g,tab,p.name);
        else go([this,tab]{ shed(tab); });
    } else if(p.kind==POI_PUB){
        pubCrew=std::clamp(p.param,0,CREW_COUNT-1); pubJobs=false;
        go([this]{ open(PUB); });
    } else if(p.kind==POI_MISSION){
        if(p.param==1){ launchMission(storyStage()==4?nextMission():(missionsDoneCount()>=int(missionList().size())-4?(nextMission()<0?int(missionList().size())-1:nextMission()):missionIndex("m04"))); }        // Départ Place Masséna (m04 / Finale m20)
        else if(p.param==2){ launchMission(6); }                              // Drag 1000m Ligne Droite (m07)
        else if(storyStage()==3){ launchMission(nextMission()); }                         // Ch.4 Soirée sur la Promenade (m02)
        else if(activeMission>=0&&activeMission<int(missionList().size())) launchMission(activeMission);
        else open(MISSIONS);
    }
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
                    lastRankUp=std::string(crewList()[size_t(crew)].name)+" -> "+crewRankName(prevCrewRep+float(baseRep))+gangGifts(crew,prevCrewRep,prevCrewRep+float(baseRep));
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
                    lastRankUp="ROI D'AZURA BAY · FINALE ACCOMPLIE !";
                }
            } else {
                // Replay / rematch of a cleared mission: reduced rematch purse, never duplicating one-time story rewards.
                const int rCash=missionRematchCash(m), rRep=missionRematchRep(m);
                lastStyleRep=int(std::clamp(race.styleScore/40.f,0.f,.10f*rRep));
                baseCash=rCash+5*lastStyleRep; baseRep=rRep+lastStyleRep;
                lastRankUp="REVANCHE GAGNÉE · PRIME DE REMATCH";
            }
            // Auto-select next incomplete mission (-1 once every mission is complete)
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
        if(newRank>prevRank) lastRankUp=std::string(crewList()[size_t(crew)].name)+" -> "+crewRankName(prevCrewRep+float(baseRep))+gangGifts(crew,prevCrewRep,prevCrewRep+float(baseRep));
    }
    lastCashGain=baseCash; lastRepGain=baseRep;
    save.n["fuel"]=race.fuel;
    save.store();
}

