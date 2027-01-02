// Underground Moto game loop: Home, Garage Tuning Shop, Crews, Missions, Riding (Free Roam / Circuit / Sprint / Drag / Outrun), Pause, Result & FM Radio.
#pragma once
#include "nicevues.h"
#include "camera.h"
#include "garage.h"          // after camera.h: they bring in `using namespace simd`, which Apple's headers cannot take
#include "garagespot.h"
#include "exhaust.h"
#include "tv.h"
#include "sound.h"
#include "feel.h"
#include "effects.h"
#include "person.h"
#include <atomic>
#include <mutex>
#include <set>
#include "name.h"
#include "contracts.h"
#include "nametags.h"
struct Keys { std::set<int> down; std::vector<int> pressed; float2 mouse=simd_make_float2(-1,-1); bool click=false; std::string typed; float steer=0, gas=0, brake=0, rearBrake=0, clutch=0, weight=0, camX=0, camY=0, camZoom=0; int pad=0; };
enum { K_LEFT=123, K_RIGHT=124, K_DOWN=125, K_UP=126, K_ENTER=36, K_ESC=53, K_SPACE=49, K_R=15, K_C=8, K_M=46, K_X=7, K_J=38, K_K=40, K_V=9, K_N=45, K_Z=6, K_Q=12, K_E=14, K_T=17, K_TAB=48, K_B=11, K_H=4, K_SHIFT=56 };
#include "save.h"
#include "gps_routes.h"
#include <future>
std::map<std::string,float> countRides(const std::string&folder); std::map<std::string,float> countRides(const std::vector<std::string>&files);

inline int townTrack(){ const auto&T=trackList(); for(size_t i=0;i<T.size();i++) if(T[i].id=="nice") return int(i); return 0; }     // the town of the career
struct Game {
    enum Page { LOADING, HOME, SHED, RIDE, PAUSED, RESULT }; enum { ME, COMPUTER, PERSON };
    Renderer&R; std::string root, home; float keepRides=1; bool wait=false, quit=false; int demo=ME;
    Page page=LOADING; Race race; Save save; Sound sound; std::function<void(const std::vector<Event>&)> onStep;
    float spot=-1; bool spotBack=false;
    std::function<bool(Race&)> replay;
    Reel tv; bool tvFull=false; bool reel(const std::string&file,int most);
    bool taping() const { return page==RIDE||page==PAUSED||tail>0; }
    bool plain=false;
    Hands feel(float dt); std::vector<Thump> thumps; float shifted=9;
    float shake[2]={0,0}; int pad=0;
    enum Panel { NOTHING, SETTINGS, STATS, LEAVE, CREWS, MISSIONS, WORLDMAP, PUB, FREERIDE, MAGAZINE, MEET }; int panel=NOTHING;
    bool typing=false, roam=false; std::string myName="PLAYER", myNumber="07";
    ~Game(){ finishJobs(true); }
    void close(); float setting(const char*k,float d) const { return save.get(k,d); }
    int cam=CHASE, shown=CHASE, first=-1, bike=-1, colour=-1; float t=0, pageT=0; uint32_t seed=0;
    // Underground Moto Story Mode, City Shops, Biker Pubs, Gas Stations, Port Bike Meet, GPS & Live 24h Day/Night Cycle
    int gameMode=MODE_ROAM, tod=TOD_DAY, loadedTod=-1, askedTod=-1;
    float dayTime=11.5f;                      // continuous 0..24h accelerated Mediterranean cycle
    bool autoCycle=true;                      // true when cycleMode==1 (live Matin -> Jour -> Soir -> Nuit)
    int  cycleMode=1;                         // 0=FIXE, 1=ACCÉLÉRÉ (24H), 2=NUIT NÉON PLUVIEUSE
    ProgressiveWeather weatherCycle;          // smooth dry -> rain -> drying synchronization
    bool rainHeld=false;                      // a mission with a view has made it rain (see nicevues.h)
    int crew=-1, radioIdx=0, loadedRadio=-1, activeMission=-1, runningMission=-1;
    int homeRow=0, lastOwnedBike=STARTER_BIKE, freeRow=0, freeBikeIdx=STARTER_BIKE, magTier=0;
    bool manualGear=false, freeBike=false, freeIsRace=false, lowFuelWarned=false;
    int shopKind=-1;                          // 0=Paint&Dealer Shop, 1=Tuning Shop, 2=Neon Shop (-1=view-only)
    int pubCrew=-1;                           // which gang pub the player entered (0..3)
    GpsRoutes gpsRoutes;
    int gpsPoi=-1, nearPoi=-1, mapSel=0;      // active GPS destination POI, nearby POI while riding, selected POI on full map
    float returnS=-1.f;                       // resume position in Azuria Bay when exiting a Shop/Pub/Meet
    float returnX=0.f, returnZ=0.f, returnYaw=1.5708f; bool hasReturnPos=false; std::string returnTown="city";
    int garageTab=0, garageRow=0, shedLight=0, missionScroll=0, lastCashGain=0, lastRepGain=0, lastStyleRep=0;
    int lastChronoMedal=0; bool lastChronoNewBest=false; float lastChronoPrevBest=0.f;
    bool styleDraftOn=false;
    int styleDraftBike=-1, styleDraftPaint=0;
    Tuning styleDraftTune{};
    float shedYaw=0.f, shedPitch=0.f, shedZoom=0.f;
    bool garageOpen=false, shedFlip=false, shedStreet=false, shedRiding=false; float shedT=9.f; Studio shedStudio;          // the workshop: submenu open, bike turned round, riding in
    float frontT=-1.f, frontSide=1.f; int frontTab=0; bool frontGone=false; GarageFront front{}; std::string frontName;          // riding into a garage, seen from the street
    float shedPreviewHour() const { return shedLight==1?13.0f:(shedLight==2?23.2f:dayTime); }
    bool lastMissionWon=false; std::string lastRankUp, lastDistrict;
    float radioToastT=0, flashT=0;
    // the menus: the emblem pointed at in the gang line, the evening on the Château behind the home screen,
    // and the workshop where the bike being chosen for a ride or a race stands
    int gangPick=0; bool terrace=false, wasStaged=false; static constexpr float TERRACE_HOUR=16.86f;
    Race stage; const World* stageWorld=nullptr; std::vector<Look> stageLooks; Studio stageStudio;
    static int gangSlot(int s){ static const char*const ID[4]={"apex","phantoms","redline","jackals"}; for(int i=0;i<CREW_COUNT;i++) if(std::string(crewList()[size_t(i)].id)==ID[s&3]) return i; return 0; }          // the order of the emblems
    bool staged() const { return page==HOME&&panel==FREERIDE&&!stage.b.empty(); }
    Game(Renderer&r,const std::string&rt):R(r),root(rt),home(rt){}
    void start(); void jump(float s); void showRide(std::function<bool(Race&)> f,int laps,int paint){ ride(); replay=f; race.laps=laps?laps:race.laps; const Paint&p=paintList()[std::clamp(paint,0,int(paintList().size())-1)]; looks[0]={p.paint,p.suit,p.trim}; }
    void resume(){ cut=true; }
    int paintNow(int b) const;
    Tuning tuningOf(int b) const;
    Look lookFor(int b, const Tuning& tu, int paintIdx) const;
    Look lookOf(int b) const;
    bool styleDirty() const;
    int styleBasketCost() const;
    bool dynoDirty() const;
    void styleBeginDraft();
    void styleCancelDraft();
    bool styleBuyDraft();
    bool dynoApplyDraft();
    void checkMagazineCover();
    int nextMission() const;
    bool unlockStyle(int tab,int option);
    int styleCost(int tab,int option) const;
    int pauseRow(float2 pos) const;
    bool poiFound(int idx) const;
    bool ownsBike(int b) const;
    bool garageUnlocked() const { return crew>=0||demo!=ME||wait; }
    int missionsDoneCount() const;
    bool fueledOnce() const { return save.get("fueled_once",0.f)>.5f; }
    bool visitedMeet() const { return save.get("visited_meet",0.f)>.5f; }
    bool dragWon() const { return save.get("drag_won",0.f)>.5f; }
    bool visitedVillage() const { return save.get("visited_village",0.f)>.5f; }
    int storyStage() const { return storyStageOf(missionsDoneCount(), crew, fueledOnce(), visitedMeet(), dragWon()); }
    int cash() const { return int(save.get("cash",500)); }
    int totalRep() const { return int(save.get("rep",0)); }
    float crewRep(int c) const { return c>=0?save.get("crew_rep_"+std::to_string(c),0):0; }
    bool missionDone(int idx) const;
    void joinCrew(int idx);
    int gangMission(int c) const;             // the gang's next race: the first it sponsors that is not won yet, else the first one again
    ContractRun job; bool pubJobs=false;      // the gang job under way, and whether the bar shows its list of jobs
    bool startContract(int i); void dropContract(const char* why); void stepContract(); void contractEvent(const Event&e); void payContract();
    bool paintUnlocked(int i) const; std::string gangGifts(int c,float had,float now);     // what the ranks crossed from had to now bring; hands over the bike
    void refuelAtStation(bool roadside=false);
    void saveGame(bool announce=true);
    void setRadio(int idx, bool announce=true);
    void setAudioVolume(bool isMusic, int dir);
    void setTod(int t_);
    void setAutoCycle(bool on);
    void setCycleMode(int m);
    std::string dayClockText() const;
    void setManualGear(bool on);
    bool freeRideNav(const Keys&k);
    void enterPoi(int poiIdx);
    void autoSetGps();
    float poiS(int poiIdx) const;
    void update(float dt,const Keys&k); void draw(id<MTLTexture> out,id<MTLCommandBuffer> cb);
private:
    friend struct CareerTest;
    NameTags tags;          // which rider names are up
    Race was, view; std::shared_ptr<Tape> tape; int tail=0; float tvT=9;
    bool vista() const; bool onSquare() const; int onHeights() const; bool wasVista=false; bool twoLegs() const; int leg=0, firstPlace=0; float firstTime=0; bool halfway=false;   // the first or second mission is over: the view of the place fills the screen
    const vue::Vue* viewOf() const; bool postcard() const; bool wasCard=false;      // a mission with a view (nicevues.h); the countdown is showing it
    bool onTv() const { return page==RESULT&&tv.k>=0; } const Race& seen() const { return onTv()?tv.view:page==SHED?race:view; }
    CamRig rig; Camera shot; std::vector<Look> looks; bool cut=true; float acc=0, wipe=-1, dim=1, slowT=0; int pick=0, loaded=-1, asked=-1, item=0, lastShot=-1, steps=0;
    std::vector<Event> unsaved; bool wantReset=false, wantNitro=false, wantShiftUp=false, wantShiftDown=false, wantChallenge=false;
    float toastT=0, toastLen=1, deltaT=0, delta=0, split[2]={0,0}, best0=0; bool haveDelta=false, record=false, loud=false;
    std::string toast; std::vector<float> lapList; std::vector<Sprite> glow; Show show; std::vector<Light> lamps; std::function<void()> then; float2 mouse; bool click=false, hot=false; Person person;
    int want=0; float rolled=0, revs=0, blip=0, since=9, bar[6]={}; std::vector<Look> shedLooks;
    std::shared_ptr<World> next; std::mutex nextMu; int nextTrack=-1, nextTod=-1; std::atomic<bool> ready{false}; std::atomic<float> prog{0}; std::atomic<const char*> step{""};
    void background(std::function<void()> job);
    void finishJobs(bool waitAll);
    std::future<std::map<std::string,float>> rideStats;
    std::vector<std::future<void>> workers;
    std::atomic<int> radioJob{0}, worldJob{0};
    float bustAt=0, placeT=9, lostT=0, wrongT=0, bendT=0, copGap=999; int bend=0, cop=0, placeWas=0; bool hard=false;
    void ask(int track,int timeOfDay,bool models=false); void go(std::function<void()> f); void attract(float from=-1); void ride(); void launchMission(int idx); void launchChrono(int trackIdx, bool freeMode=false);
    void homePage(const Keys&k,float dt); void terraceScene(); void stageBike(); void homeAction(int r,int dir=0); void launchFreeRide(); void shed(int kind=-1); void shedPage(const Keys&k,float dt,bool busy); void shedPose(); void arrive(const GarageFront&f,int tab,const std::string&name); void frontPage(const Keys&k,float dt); void drawFront(UI&u); void garageChange(int item,int dir,bool enter); void exhaustDemo(int stage); int demoStage=1, demoShots=0; float demoT=0, demoWait=0; void splitParts(); void garageBuy(); void dress();
    void happened(const Event&e); void hear(const Race&g,const Event&e); void watch(float dt); void startLamps(const Race&g); void poiBeacons(); void grantRewards(bool won,int place,bool isOutrun);
    bool over(float x,float y,float w,float h); void setHelp(bool on); void setCam(int c); int vehicles() const; void open(int p); void panelKeys(const Keys&k); void menuBar(int n);
    void change(int row,int dir); void rename(); void spell(const Keys&k); void tally(const char*k,float v=1); void gone();
    struct Option{ const char*name; std::string value; const char*note; }; std::vector<Option> options() const;
    void drawBar(UI&u,float in); void drawSettings(UI&u); void drawStats(UI&u); void drawCrews(UI&u); void drawMissions(UI&u); void drawWorldMap(UI&u); void drawPub(UI&u); void drawContract(UI&u,float a); void drawMeet(UI&u); void drawFreeRide(UI&u); void drawLeave(UI&u); void drawMagazine(UI&u);
    bool top=false, behind=false, closed=false, launchPending=false; int nav=0, row=0, gearWas=1; std::vector<float> carWas; std::string draft; int caret=0;
    void say(const std::string&s,float secs=2.4f,bool big=false){ toast=s; toastT=toastLen=secs; loud=big; } bool ours() const { return page==RIDE||page==PAUSED; } int field() const { return race.fieldSize(); }
    bool onScreen(float3 p,float W,float2&at,float&far) const;
    void drawHome(UI&u); void drawShed(UI&u); void drawLoading(UI&u); void drawHud(UI&u); void drawTags(UI&u); void drawList(UI&u,float a); void drawModeHud(UI&u,float a); void drawGpsHud(UI&u,float a); void drawAhead(UI&u); void drawKeys(UI&u,float a); void drawPause(UI&u); void drawWipe(UI&u); void drawRadio(UI&u,float x,float y,float a,bool compact=false); void drawResult(UI&u); void drawTv(UI&u); void drawMap(UI&u,float cx,float cy,float r); void drawToast(UI&u);
};
