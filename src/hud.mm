// Underground Moto HUD & menus: Home, Garage Tuning Shop, Crews, Missions, Riding (Free Roam/Circuit/Sprint/Drag/Outrun), FM Radio Tuner, Pause & Results.
#include "game.h"
static std::string clockText(float s){ if(s<=0) return "--:--.--"; char b[32]; int m=int(s/60); snprintf(b,sizeof b,"%d:%05.2f",m,s-m*60); return b; }
static std::string moneyText(int v){ char b[32]; if(v>=1000) snprintf(b,sizeof b,"$%d,%03d",v/1000,v%1000); else snprintf(b,sizeof b,"$%d",v); return b; }
static float smooth01(float x){ x=std::clamp(x,0.f,1.f); return x*x*(3-2*x); }
static float4 W(float a=1){ return rgb(PAPER,a); } static float4 O(float a=1){ return rgb(ACCENT,a); } static float4 K(float a=1){ return rgb(INK,a); }
static float4 RED(float a=1){ return rgb(0xFF2416,a); } static float4 BLUE(float a=1){ return rgb(0x2A6BFF,a); } static float4 CYAN(float a=1){ return rgb(0x00E5FF,a); } static float4 GREEN(float a=1){ return rgb(0x28F068,a); } static float4 GOLD(float a=1){ return rgb(0xFFC424,a); }
static const char*const TH[9]={"","ST","ND","RD","TH","TH","TH","TH","TH"};
static float4 colourOf(int who,float a=1){ float3 c=riderList()[size_t(std::clamp(who,0,int(riderList().size())-1))].paint; float m=std::max(c.x,std::max(c.y,c.z)); c*=std::max(1.f,.42f/std::max(m,.01f)); return make_float4(c,a); }
static void shade(UI&u,const std::string&s,float x,float y,float size,float4 c,Font f=BLACK_I,int al=0,float track=0){ float d=std::max(2.f,size*.028f); u.text(s,x+d,y+d*1.3f,size,rgb(0,.45f*c.w),f,al,track); u.text(s,x,y,size,c,f,al,track); }

static int PAD=0; static Game::Page PAGE=Game::LOADING;
static const char* named(const char*k){
    if(!PAD) return k; const bool ps=PAD>1, ride=PAGE==Game::RIDE; auto is=[&](const char*q){ return !strcmp(k,q); };
    if(is("ENTER")) return ps?"#x":"A"; if(is("ESC")) return ps?"#o":"B"; if(is("BACKSPACE")) return ps?"#s":"X";
    if(is("< >")) return ride?"LEFT STICK":"D-PAD"; if(is("UP DOWN")) return "D-PAD"; if(is("UP")) return !ride?"D-PAD UP":ps?"R2":"RT";
    if(is("DOWN")) return ps?"L2":"LT"; if(is("SPACE")||is("B")) return ps?"#o":"B"; if(is("SHIFT")) return ps?"L1":"LB";
    if(is("X")) return ps?"R1":"RB"; if(is("Z")) return ps?"#s":"X"; if(is("H")) return "D-PAD UP";
    if(is("N")) return ps?"#x":"A"; if(is("C")||is("V")) return ps?"#t":"Y"; if(is("R")) return PAD==3?"CREATE":ps?"SHARE":"VIEW";
    if(is("J/K")||is("Q/E")) return "D-PAD L/R"; if(is("TAB")) return PAD==3?"TOUCHPAD":ps?"SHARE":"VIEW"; return k;
}
static float capWidth(UI&u,const char*k,float s){ return *k=='#'?s*.86f:u.width(k,s,BOLD); }
static void capText(UI&u,const char*k,float cx,float y,float s,float a){
    if(*k!='#'){ u.text(k,cx,y,s,K(a),BOLD,1); return; } const float r=s*.36f, w=s*.13f, cy=y-s*.36f; auto P=[&](float x,float z){ return simd_make_float2(cx+x*r,cy+z*r); }; const float4 c[4]={rgb(0x3E6FD8,a),rgb(0xD8364A,a),rgb(0xB8509E,a),rgb(0x1F9E7E,a)};
    if(k[1]=='x'){ u.line({P(-.8f,-.8f),P(.8f,.8f)},w,c[0]); u.line({P(-.8f,.8f),P(.8f,-.8f)},w,c[0]); } else if(k[1]=='o') u.arc(cx,cy,r*.92f,0,6.2832f,w,c[1]); else if(k[1]=='s') u.line({P(-.82f,-.82f),P(.82f,-.82f),P(.82f,.82f),P(-.82f,.82f)},w,c[2],true); else u.line({P(0,-.95f),P(.95f,.72f),P(-.95f,.72f)},w,c[3],true);
}
static float keyCap(UI&u,const char*k,const std::string&n,float x,float y,float a,float s=28){ k=named(k); float kw=std::max(capWidth(u,k,s*.86f)+s*.9f,s*1.45f); u.box(x,y-s*1.02f,kw,s*1.40f,W(.94f*a),7); capText(u,k,x+kw/2,y,s*.86f,a); return kw+12+u.text(n,x+kw+12,y,s,W(.92f*a),SEMI)+s*1.3f; }
static float keyWidth(UI&u,const char*k,const std::string&n,float s=28){ return std::max(capWidth(u,named(k),s*.86f)+s*.9f,s*1.45f)+12+u.width(n,s,SEMI); }
static void tank(UI&u,float x,float y,float s,float4 c){ u.box(x-s*.24f,y-s*.26f,s*.48f,s*.74f,c,s*.15f); u.box(x-s*.09f,y-s*.42f,s*.18f,s*.20f,c,s*.03f); u.box(x-s*.17f,y-s*.50f,s*.34f,s*.10f,c,s*.03f); }
static void chevrons(UI&u,float x,float y,float s,int dir,int n,float4 c,float4 dark){ for(int pass=0;pass<2;pass++) for(int i=0;i<n;i++){ float cx=x+dir*(i-(n-1)*.5f)*s*.62f; u.line({simd_make_float2(cx-dir*s*.20f,y-s*.5f),simd_make_float2(cx+dir*s*.20f,y),simd_make_float2(cx-dir*s*.20f,y+s*.5f)},s*(pass?.17f:.30f),pass?c:dark); } }

bool Game::onScreen(float3 p,float Wd,float2&at,float&far) const { float4x4 V=lookAt(shot.eye,shot.at,shot.roll), P=perspective(shot.fov,Wd/1080.f,.1f); float4 h=simd_mul(P,simd_mul(V,make_float4(p,1))); far=h.w; if(h.w<.5f) return false; at=simd_make_float2((h.x/h.w*.5f+.5f)*Wd,(.5f-.5f*h.y/h.w)*1080); return at.x>-80&&at.x<Wd+80&&at.y>-40&&at.y<1120; }

// ================================================================ master draw
void Game::draw(id<MTLTexture> out,id<MTLCommandBuffer> cb){
    UI&u=R.ui; PAD=pad; PAGE=page; u.begin(R.OW,R.OH); if(page==LOADING||!R.w){ drawLoading(u); drawWipe(u); R.blank(out,cb); return; }
    const bool rideOverlay=(page==RIDE&&(panel==WORLDMAP||panel==PUB));
    if(plain) {}
    else if(page==HOME) drawHome(u);
    else if(page==SHED) drawShed(u);
    else {
        if(page==RIDE){
            if(panel==WORLDMAP) drawWorldMap(u);
            else if(panel==PUB) drawPub(u);
            else drawHud(u);
        }
        if(page==PAUSED) drawPause(u);
        if(page==RESULT) drawResult(u);
    }
    if(!plain) drawToast(u); drawWipe(u);
    View v; v.race=&seen(); v.looks=page==SHED?&shedLooks:&looks; v.bare=page==SHED; v.who=page==SHED?bike:0; v.sprites=&glow; v.lights=&lamps; v.cam=shot; v.eyes=ours()&&shown==EYES; v.t=t; v.rain=show.rain; v.cut=cut; v.black=page==HOME?dim:0; v.blur=(page==PAUSED||rideOverlay)?.80f:page==RESULT&&!onTv()?.45f*smooth01((pageT-.3f)*1.5f):0; cut=false; R.render(v,out,cb);
}
static float title(UI&u,float x,float y,float w,float a=1){ return u.logo(x,y,w,W(a),CYAN(a)); }
static std::string upper(std::string s){ for(char&c:s) c=char(toupper(c)); return s; }
static float hints(UI&u,std::initializer_list<std::pair<const char*,const char*>> keys,float a){
    const float y=u.H-96, h=54; float x=u.W-96; for(auto i=keys.end();i!=keys.begin();){ --i; const char*k=named(i->first); const float kw=capWidth(u,k,24)+26, lw=u.width(i->second,26,SEMI_I,1), w=kw+lw+42; x-=w; u.box(x,y,w,h,K(.62f*a),9); u.box(x,y,w,h,W(.10f*a),9,0,1.5f); u.box(x+10,y+9,kw,h-18,W(.95f*a),6); capText(u,k,x+10+kw/2,y+36,24,a); u.text(i->second,x+kw+23,y+36,26,W(.92f*a),SEMI_I,0,1); x-=14; } return x;
}
static void motto(UI&u,float x,float a){ const float y=u.H-60; for(int i=0;i<2;i++) u.box(x+i*13,y-21,6,24,CYAN(a),0,0,0,-.42f); x+=42; const char*w[3]={"TUNE","RACE","OWN THE CITY"}; for(int i=0;i<3;i++){ x+=u.text(w[i],x,y,24,W((i<2?.88f:.60f)*a),SEMI_I,0,5)+16; if(i<2){ u.box(x,y-11,6,6,CYAN(.8f*a),3); x+=20; } } }

void Game::drawToast(UI&u){
    if(toastT<=0||page==RESULT) return;
    float a=std::min(1.f,toastT*3), in=smooth01((toastLen-toastT)/.16f), z=1+.22f*(1-in), s=(loud?52:42)*z, w=u.width(toast,s,BLACK_I)+80, y=page==HOME?150:220, h=s*1.72f; a*=in;
    bool pol=toast.find("POLICE")!=std::string::npos;
    float4 c=pol?(sinf(t*22)>0?BLUE(.95f*a):RED(.95f*a)):loud?rgb(0x00A8D6,.94f*a):K(.76f*a);
    u.box(u.W/2-w/2,y+40-h/2,w,h,c,7,0,0,-.18f); u.text(toast,u.W/2,y+40+s*.36f,s,W(a),BLACK_I,1);
}
void Game::drawLoading(UI&u){ float cx=u.W/2, w=900; const float y=110; u.pic(11,cx-232,y+30,464,290); title(u,cx-w/2,y+310,w); float p=prog; u.box(cx-w/2,y+600,w,8,W(.16f),4); if(p>.01f) u.box(cx-w/2,y+600,w*p,8,CYAN(),4); u.text(step.load(),cx-w/2,y+653,30,W(.65f),SEMI,0,1); }
static void trackLine(UI&u,int i,float cx,float cy,float r,float4 c,float w,float mark=-1){
    if(i==0||i==1){
        const CityGrid& G=cityGrid();
        const float mw=r*3.0f, mh=r*1.65f;
        const float wx0=-1020.f, wx1=2840.f, wz0=-540.f, wz1=760.f;
        const float sc=std::min(mw/(wx1-wx0),mh/(wz1-wz0));
        const float ox=cx-(wx0+wx1)*.5f*sc, oy=cy+(wz0+wz1)*.5f*sc;
        auto pt=[&](float wx,float wz){ return simd_make_float2(ox+wx*sc,oy-wz*sc); };
        float4 cCity=(i==0)?c:W(c.w*.42f);
        float4 cVil=(i==1)?GOLD(c.w):GOLD(c.w*.85f);
        // City 6x7 grid
        for(int row=0;row<CityGrid::NZ;row++) u.line({pt(G.xAt[0],G.zAt[row]),pt(G.xAt[CityGrid::NX-1],G.zAt[row])},w*.46f,cCity);
        for(int col=0;col<CityGrid::NX;col++) u.line({pt(G.xAt[col],G.zAt[0]),pt(G.xAt[col],G.zAt[CityGrid::NZ-1])},w*.42f,cCity);
        // Route 99 Coastal Highway connector
        u.line({pt(CityGrid::HWY_X0,CityGrid::HWY_Z),pt(CityGrid::HWY_X1,CityGrid::HWY_Z)},w*.68f,CYAN(c.w*.92f));
        // Bayview Village 3x3 grid
        for(int row=0;row<CityGrid::VZ;row++) u.line({pt(G.vxAt[0],G.vzAt[row]),pt(G.vxAt[CityGrid::VX-1],G.vzAt[row])},w*.54f,cVil);
        for(int col=0;col<CityGrid::VX;col++) u.line({pt(G.vxAt[col],G.vzAt[0]),pt(G.vxAt[col],G.vzAt[CityGrid::VZ-1])},w*.50f,cVil);
        for(const auto& p:cityPoiList()){ float2 q=pt(p.wx,p.wz); u.box(q.x-3.5f,q.y-3.5f,7,7,rgb(p.hex,c.w),p.kind<=POI_SHOP_NEON?1.8f:3.5f); }
        return;
    }
    auto&s=shapeOf(i); std::vector<float2> p; for(auto&q:s.p) p.push_back(simd_make_float2(cx+q.x*r,cy-q.y*r)); u.line(p,w+7,rgb(0,.35f),true); u.line(p,w,c,true); float2 a=p[0],b=p[1],d=simd_normalize(b-a),n=simd_make_float2(-d.y,d.x); u.line({a-n*13,a+n*13},6,W()); if(mark>=0){ float2 m=p[int(mark*p.size())%p.size()]; u.box(m.x-11,m.y-11,22,22,CYAN(),11); u.box(m.x-11,m.y-11,22,22,W(),11,0,3); }
}

// ================================================================ FM Radio Tuner Widget
void Game::drawRadio(UI&u,float x,float y,float a,bool compact){
    if(a<=0) return;
    const RadioStation&st=radioList()[size_t(radioIdx)];
    const bool playing=(radioIdx!=RADIO_OFF_IDX()&&sound.musicOn>.5f);
    const std::string track=playing?songName(st.songId):"SILENT";
    if(compact){
        std::string txt=std::string(st.freq)+"  "+st.name;
        float w=u.width(txt,20,BOLD_I)+52; float x0=x-w/2;
        u.box(x0-10,y-26,w+20,34,K(.58f*a),6,0,0,-.12f);
        float b=sound.beat;
        for(int i=0;i<4;i++){ float h=playing?(4+12*fabsf(sinf(3.1416f*(b*.5f+i*.37f)))):3; u.box(x0+i*6,y-h,4,h,CYAN(a),1); }
        u.text(txt,x0+32,y-2,20,W(.92f*a),BOLD_I);
        return;
    }
    std::string line1=std::string(st.freq)+"   "+st.name;
    std::string line2=playing?(track+"  ·  "+st.genre):"PRESS J / K TO TUNE FM RADIO";
    float w=std::max(u.width(line1,28,BLACK_I),u.width(line2,20,SEMI))+96;
    float bx=x-w/2, by=y-56;
    u.box(bx,by,w,74,K(.82f*a),8,0,0,-.12f);
    u.box(bx,by,w,74,CYAN(.55f*a),8,0,2,-.12f);
    float b=sound.beat;
    for(int i=0;i<4;i++){ float h=playing?(6+24*fabsf(sinf(3.1416f*(b*.5f+i*.37f)))):4; u.box(bx+20+i*9,by+50-h,6,h,CYAN(a),1); }
    u.text(line1,bx+68,by+34,28,W(a),BLACK_I,0,1);
    u.text(line2,bx+68,by+58,20,CYAN(.90f*a),SEMI);
}

// ================================================================ HOME SCREEN (Story Mode + Free Ride + World Map — Zero Overlap)
void Game::drawHome(UI&u){
    if(panel==SETTINGS){ drawSettings(u); return; } if(panel==STATS){ drawStats(u); return; }
    if(panel==CREWS){ drawCrews(u); return; } if(panel==MISSIONS){ drawMissions(u); return; }
    if(panel==WORLDMAP){ drawWorldMap(u); return; } if(panel==PUB){ drawPub(u); return; }
    const float in=smooth01(pageT/.6f), sl=(1-in)*-60, M=72;
    u.fade(0,0,u.W*.52f,u.H,K(.92f*in),K(0)); u.fade(0,u.H*.58f,u.W,u.H*.42f,K(0),K(.92f*in),true); u.fade(u.W-580,0,580,u.H*.74f,K(0),K(.68f*in));

    // ---- Top Header: Logo (Left) + Career Strip, Save/Stats & FM Radio (Right)
    title(u,M-14+sl,26,400,in);
    const bool hasCrew=(crew>=0&&crew<CREW_COUNT);
    const CrewSpec* cr=hasCrew?&crewList()[size_t(crew)]:nullptr;
    {
        float rx=u.W-M, ry=32, rh=42;
        std::string ctxt=hasCrew?(std::string(cr->name)+"  ·  "+crewRankName(crewRep(crew))):"SOLO RIDER  ·  NO GANG";
        float cw=u.width(ctxt,21,BLACK_I)+32; rx-=cw;
        u.box(rx,ry,cw,rh,hasCrew?rgb(cr->hex,.88f*in):K(.78f*in),6,0,0,-.12f);
        if(!hasCrew) u.box(rx,ry,cw,rh,GOLD(.55f*in),6,0,1.5f,-.12f);
        u.text(ctxt,rx+cw/2,ry+29,21,hasCrew?W(in):GOLD(in),BLACK_I,1); rx-=12;
        std::string rtxt=std::to_string(totalRep())+" REP";
        float rw=u.width(rtxt,24,BLACK_I)+28; rx-=rw;
        u.box(rx,ry,rw,rh,K(.78f*in),6,0,0,-.12f); u.text(rtxt,rx+rw/2,ry+30,24,GOLD(in),BLACK_I,1); rx-=12;
        std::string mtxt=moneyText(cash());
        float mw=u.width(mtxt,26,BLACK_I)+32; rx-=mw;
        u.box(rx,ry,mw,rh,K(.78f*in),6,0,0,-.12f); u.text(mtxt,rx+mw/2,ry+31,26,GREEN(in),BLACK_I,1);

        // Second row top-right: FM Radio pill + clickable STATS & SAVE pills
        const RadioStation&rs=radioList()[size_t(radioIdx)];
        std::string radTxt=std::string(rs.freq)+"  "+rs.name+"  [J/K]";
        float radW=u.width(radTxt,19,BOLD_I)+50, radX=u.W-M-radW, radY=84;
        bool radOv=!panel&&over(radX,radY,radW,36);
        if(radOv&&click) setRadio(radioIdx+1,true);
        u.box(radX,radY,radW,36,K((radOv?.88f:.66f)*in),6,0,0,-.12f);
        u.box(radX,radY,radW,36,CYAN((radOv?.75f:.25f)*in),6,0,1.5f,-.12f);
        const bool playing=(radioIdx!=RADIO_OFF_IDX()&&sound.musicOn>.5f);
        for(int i=0;i<4;i++){ float h=playing?(4+13*fabsf(sinf(3.1416f*(sound.beat*.5f+i*.37f)))):3; u.box(radX+12+i*6,radY+27-h,4,h,CYAN(in),1); }
        u.text(radTxt,radX+42,radY+25,19,W(.92f*in),BOLD_I);

        float svW=98, svX=radX-10-svW;
        bool svOv=!panel&&over(svX,radY,svW,36); if(svOv&&click) saveGame(true);
        u.box(svX,radY,svW,36,K((svOv?.88f:.66f)*in),6,0,0,-.12f);
        u.box(svX,radY,svW,36,GREEN((svOv?.85f:.35f)*in),6,0,1.5f,-.12f);
        u.text("SAVE",svX+svW/2,radY+25,19,GREEN(in),BLACK_I,1);

        float stW=112, stX=svX-10-stW;
        bool stOv=!panel&&over(stX,radY,stW,36); if(stOv&&click) open(STATS);
        u.box(stX,radY,stW,36,K((stOv?.88f:.66f)*in),6,0,0,-.12f);
        u.box(stX,radY,stW,36,W((stOv?.75f:.20f)*in),6,0,1.5f,-.12f);
        u.text("STATS [V]",stX+stW/2,radY+25,19,W(.92f*in),BOLD_I,1);
    }

    // ---- Left Column: Clean 8-Row Story + Free Ride + Map Main Menu (y = 166 .. 706)
    const int doneM=missionsDoneCount();
    const int stage=storyStage();
    const int ownIdx=ownsBike(bike)?bike:(ownsBike(lastOwnedBike)?lastOwnedBike:STARTER_BIKE);
    const std::string bikeNm=bikeList()[size_t(ownIdx)].name;
    auto&L=trackList(); auto&d=L[size_t(pick)]; auto&s=shapeOf(pick);
    struct MRow { const char* label; std::string val; bool arrows; };
    const MRow rows[8]={
        {doneM>0?"CONTINUE STORY":"PLAY STORY MODE", std::string(storyChapterTitle(stage))+"  ·  "+bikeNm, false},
        {"FREE RIDE  —  EXPLORE", d.name, true},
        {"QUICK RACE MODE",       modeName(gameMode), true},
        {"TIME OF DAY",           todName(tod), true},
        {"WORLD MAP & SHOPS",     garageUnlocked()?"GPS · 3 SHOPS · 4 PUBS":"GPS · FIND A BIKER PUB", false},
        {"STORY MISSIONS",        std::to_string(doneM)+" / "+std::to_string(missionList().size()), false},
        {"BIKER GANGS",           hasCrew?cr->name:"JOIN AT A PUB", false},
        {"SETTINGS & GEARBOX",    manualGear?"MANUAL  ·  SAVE":"AUTO  ·  SAVE", false}
    };
    const float mx=M+sl, mw=530;
    for(int i=0;i<8;i++){
        const float rh=(i==0)?70.f:56.f;
        const float ry=(i==0)?166.f:(248.f+(i-1)*65.f);
        bool ov=!panel&&over(mx,ry,mw,rh);
        if(ov){ if(homeRow!=i){ homeRow=i; } if(click&&wipe<0) homeAction(i,0); }
        const bool sel=(homeRow==i);
        if(i==0){
            float4 bg=sel?CYAN(.96f*in):rgb(0x00A8CC,.82f*in);
            u.box(mx,ry,mw,rh,bg,8,0,0,-.12f);
            if(sel) u.box(mx-3,ry-3,mw+6,rh+6,W(.92f*in),10,0,3,-.12f);
            u.text(rows[0].label,mx+24,ry+37,31,K(in),BLACK_I,0,1);
            u.text(rows[0].val,mx+24,ry+59,18,K(.82f*in),BOLD_I);
            u.text(">",mx+mw-24,ry+47,38,K(in),BLACK_I,2);
        } else {
            float4 bg=sel?CYAN(.92f*in):K((ov?.82f:.66f)*in);
            u.box(mx,ry,mw,rh,bg,7,0,0,-.10f);
            if(!sel) u.box(mx,ry,mw,rh,W(.14f*in),7,0,1.5f,-.10f);
            u.text(rows[i].label,mx+22,ry+38,24,sel?K(in):W(.92f*in),BLACK_I);
            std::string rv=rows[i].arrows?("<  "+rows[i].val+"  >"):rows[i].val;
            u.text(rv,mx+mw-20,ry+37,20,sel?K(.90f*in):CYAN(.92f*in),BOLD_I,2);
        }
    }

    // ---- Right Showcase Panel (x = u.W - M - 470 .. u.W - M, center 3D view completely clear!)
    const float pw=470, px=u.W-M-pw;
    trackLine(u,pick,px+pw-130,256,88,W(in),5.5f,race.b.empty()||loaded!=pick?-1:race.b[0].s/R.w->trk.len);
    // Selected City & Story Objective Card (y = 376 .. 564)
    {
        const float cy=376, ch=188;
        u.box(px,cy,pw,ch,K(.74f*in),8,0,0,-.08f);
        u.box(px,cy,pw,ch,W(.14f*in),8,0,1.5f,-.08f);
        u.box(px,cy,6,ch,CYAN(in),2);
        u.text(upper(d.place)+"  ·  "+todName(tod),px+22,cy+28,19,CYAN(in),BOLD_I,0,2);
        u.text(d.name,px+22,cy+74,44,W(in),BLACK_I);
        char stBuf[96];
        if(pick==0) snprintf(stBuf,sizeof stBuf,"OPEN WORLD  ·  CITY + ROUTE 99 + BAYVIEW VILLAGE");
        else if(pick==1) snprintf(stBuf,sizeof stBuf,"AMERICAN VILLAGE  ·  GAS STATION · MOTEL · LINKED TO CITY");
        else snprintf(stBuf,sizeof stBuf,"%.1f KM  ·  %d BENDS  ·  BEST %s",s.km,s.corners,clockText(save.get("best_"+d.id)).c_str());
        u.text(stBuf,px+22,cy+106,18,W(.82f*in),BOLD_I);
        u.box(px+20,cy+122,pw-40,1.5f,W(.14f*in));
        u.text(storyChapterTitle(stage),px+22,cy+148,18,GOLD(in),BLACK_I,0,1);
        std::string obj=storyObjectiveText(stage);
        float os=17.f; if(u.width(obj,os,MEDIUM)>pw-42) os*=(pw-42)/u.width(obj,os,MEDIUM);
        u.text(obj,px+22,cy+174,os,W(.84f*in),MEDIUM);
    }
    // Next Action / Mission Quick-Launch Card (y = 582 .. 694)
    {
        const float my=582, mh=112;
        bool on=!panel&&over(px,my,pw,mh);
        u.box(px,my,pw,mh,K((on?.88f:.72f)*in),8,0,0,-.08f);
        u.box(px,my,pw,mh,on?CYAN(.95f*in):W(.14f*in),8,0,on?2.5f:1.5f,-.08f);
        u.box(px,my,6,mh,stage==1?CYAN(in):GOLD(in),2);
        if(stage==1){
            if(on&&click&&wipe<0) homeAction(0,0);
            u.text("STORY OBJECTIVE",px+22,my+28,18,CYAN(in),BOLD_I,0,2);
            u.text("SET GPS >",px+pw-20,my+28,20,on?CYAN(in):W(.82f*in),BLACK_I,2);
            u.text("RIDE TO A BIKER PUB",px+22,my+64,28,W(in),BLACK_I);
            u.text("Join a gang to unlock Paint, Tuning & Neon Shops (+$1,500)",px+22,my+94,17,W(.82f*in),SEMI);
        } else if(activeMission>=0&&activeMission<int(missionList().size())){
            const MissionSpec&ms=missionList()[size_t(activeMission)];
            if(on&&click&&wipe<0) launchMission(activeMission);
            u.text("NEXT STORY MISSION",px+22,my+28,18,GOLD(in),BOLD_I,0,2);
            u.text("LAUNCH >",px+pw-20,my+28,20,on?CYAN(in):W(.82f*in),BLACK_I,2);
            u.text(ms.title,px+22,my+64,28,W(in),BLACK_I);
            u.text(std::string(modeName(ms.mode))+" ("+todName(ms.tod)+")  ·  "+moneyText(ms.cash)+"  ·  +"+std::to_string(ms.rep)+" REP",px+22,my+94,19,CYAN(.92f*in),SEMI);
        }
    }

    // ---- Bottom Strip: 4 Region Cards (y = 744 .. 912)
    const int N=std::max(4,int(L.size())); const float gap=22, cw=(u.W-2*M-(N-1)*gap)/N, ch=168, y=744;
    for(int i=0;i<N;i++){
        const bool have=i<int(L.size()), sel=i==pick;
        const float a=in*smooth01((pageT-.06f*i)/.45f), x=M+i*(cw+gap), up=(1-smooth01((pageT-.06f*i)/.45f))*36, Y=y+up;
        bool on=false;
        if(have&&!panel&&over(x,Y,cw,ch)){
            on=true;
            if(click&&wipe<0){
                if(sel&&loaded==pick&&loadedTod==tod) homeAction(1,0);
                else { pick=i; sound.play(Sound::CLICK); }
            }
        }
        if(!have) continue;
        if(sel){ const float glow_=.45f+.08f*sinf(t*2.6f); u.box(x-14,Y-14,cw+28,ch+28,CYAN(glow_*a),20,24); }
        u.pic(i,x,Y,cw,ch,8,simd_make_float4(1,1,1,a)); u.box(x,Y,cw,ch,K((sel?.06f:on?.30f:.52f)*a),8);
        u.text(L[size_t(i)].name,x+18,Y+ch-18,28,W((sel?1:.76f)*a),BOLD_I);
        if(sel){
            u.box(x-2,Y-2,cw+4,ch+4,CYAN(a),9,0,4);
            if(loaded!=pick||loadedTod!=tod){ u.box(x+14,Y+ch-8,cw-28,4,W(.22f*a),2); u.box(x+14,Y+ch-8,(cw-28)*std::max(.02f,float(prog)),4,CYAN(a),2); }
        } else u.box(x,Y,cw,ch,W((on?.6f:.24f)*a),8,0,2);
    }
    if(loaded!=pick||loadedTod!=tod) u.text(upper(step.load()),M+pick*(cw+gap)+18,y+32,20,W(.92f*in),SEMI_I,0,2);

    motto(u,M,in);
    hints(u,{{"ENTER","SELECT"},{"TAB","WORLD MAP"},{"UP DOWN","MENU"},{"< >","CHANGE"},{"J/K","RADIO"}},in);
    if(panel==LEAVE) drawLeave(u);
}

// ================================================================ CITY SHOPS (SHED) — Shop-Only Paint / Tuning / Neon Bays
struct Facts { float top,sprint,stop,turn,nos; };
static Facts factsOf(int i, const Tuning& t, int crew){
    const BikeSpec B=tunedBike(i,t,crew);
    float s=0,tm=0; const float to=100/3.6f; while(s<to&&tm<20){ s+=(std::min(B.pull,B.power/std::max(s,1.f))-B.drag*s*s)*.005f; tm+=.005f; }
    return {B.top()*3.6f, tm, to*to/2/B.brake, B.agile, float(t.maxTanks())};
}
void Game::drawShed(UI&u){
    const float in=smooth01(pageT/.6f), sl=(1-in)*-60, f=smooth01(since/.28f);
    const BikeSpec&B=bikeList()[size_t(bike)]; const Tuning tu=tuningOf(bike);
    const Facts F=factsOf(bike,tu,crew);
    Tuning previewT=tu; if(garageTab==1&&tu.level[garageRow]<3) previewT.level[garageRow]++;
    const Facts FP=factsOf(bike,previewT,crew);
    u.fade(0,0,u.W*.64f,u.H,K(.94f*in),K(0)); u.fade(0,u.H*.68f,u.W,u.H*.32f,K(0),K(.90f*in),true);
    const char* shopBanner=shopKind==0?"BODY & PAINT SHOP  ·  HARBOUR BLVD":shopKind==1?"APEX PERFORMANCE SHOP  ·  DOWNTOWN":shopKind==2?"NEON & VISUALS SHOP  ·  NEON MARKET":"UNDERGROUND GARAGE";
    const float4 shopAccent=shopKind==0?rgb(0xFF4FBF,in):shopKind==1?CYAN(in):shopKind==2?rgb(0x9D4CFF,in):CYAN(in);
    { const float lh=title(u,84+sl,28,390,in); u.box(96+sl,28+lh+2,70,6,shopAccent,0,0,0,-.5f); u.text(shopBanner,180+sl,28+lh+12,24,W(.90f*in),BOLD_I,0,4); }
    // Top right: Cash + Shop Bay Indicator
    { const float y=40; float rx=u.W-96;
      static const char*const TABS[3]={"PAINT & DEALER","PERFORMANCE","NEON & VISUALS"};
      for(int i=2;i>=0;i--){
          const bool lockedBay=(shopKind>=0&&i!=shopKind);
          const float w=u.width(TABS[i],22,BOLD_I,1)+32; rx-=w;
          const bool on=garageTab==i, ov=!lockedBay&&over(rx,y,w,46);
          if(ov&&click){ garageTab=i; garageRow=0; sound.play(Sound::CLICK); }
          u.box(rx,y,w,46,on?shopAccent:K((lockedBay?.36f:ov?.82f:.62f)*in),7,0,0,-.12f);
          u.text(TABS[i],rx+w/2,y+31,22,on?K(in):W((lockedBay?.32f:1.f)*in),BLACK_I,1);
          rx-=10;
      }
      const std::string cstr=moneyText(cash()); float cw=u.width(cstr,30,BLACK_I)+36; rx-=cw+16;
      u.box(rx,y,cw,46,K(.78f*in),7,0,0,-.12f); u.text(cstr,rx+cw/2,y+34,30,GREEN(in),BLACK_I,1); }

    const float tx=96+sl; float y=206;
    const bool owned=ownsBike(bike);
    u.text(upper(B.kind)+(owned?"  ·  OWNED":"  ·  DEALERSHIP ("+moneyText(bikePrice(bike))+")"),tx,y,24,owned?CYAN(in*f):GOLD(in*f),BOLD_I,0,3);
    u.text(B.name,tx-3-(1-f)*46,y+78,88,W(in*f),BLACK_I);
    u.text(B.line,tx,y+116,25,W(.82f*in*f),MEDIUM_I);

    // Live tuned performance bars (with green upgrade preview!)
    char b[4][28]; snprintf(b[0],28,"%.0f KM/H",F.top); snprintf(b[1],28,"%.1f S",F.sprint); snprintf(b[2],28,"%.0f M",F.stop); snprintf(b[3],28,"%d BOTTLES",int(F.nos));
    const char*const sn[5]={"TOP SPEED","0 TO 100","100 TO 0","HANDLING","NOS TANKS"};
    const float to[5]={(F.top-150)/190,(5.4f-F.sprint)/3.2f,(52-F.stop)/26,(F.turn-.55f)/1.05f,F.nos/4.f};
    const float tp[5]={(FP.top-150)/190,(5.4f-FP.sprint)/3.2f,(52-FP.stop)/26,(FP.turn-.55f)/1.05f,FP.nos/4.f};
    y=372;
    for(int i=0;i<5;i++,y+=38){
        bar[i]+=(std::clamp(to[i],.06f,1.f)-bar[i])*.18f;
        float pv=std::clamp(tp[i],.06f,1.f);
        u.text(sn[i],tx,y,21,W(.68f*in),BOLD,0,1.5f);
        u.box(tx+170,y-14,310,12,W(.15f*in),0,0,0,-.35f);
        if(garageTab==1&&pv>bar[i]+.005f) u.box(tx+170,y-14,310*pv,12,GREEN(.75f*in),0,0,0,-.35f);
        u.box(tx+170,y-14,310*bar[i],12,CYAN(in),0,0,0,-.35f);
        if(i<3) u.text(b[i],tx+498,y+1,25,W(.94f*in*f),BOLD_I);
        else if(i==4) u.text(b[3],tx+498,y+1,25,CYAN(.95f*in*f),BOLD_I);
    }

    // Active Shop Content (y = 580 .. 870)
    if(garageTab==0){
        const auto&P=paintList(); const int now=paintNow(bike); y=624;
        u.text("PAINT FINISH (12 UNDERGROUND COLOURS)",tx,y-22,22,shopAccent,BOLD_I,0,2);
        for(int i=0;i<int(P.size());i++){
            float px=tx+(i%6)*58, py=y+16+(i/6)*54, s=i==now?42:34;
            float3 c=P[size_t(i)].paint; float m=std::max(c.x,std::max(c.y,c.z)); c*=std::max(1.f,.055f/m);
            if(over(px-6,py-26,52,50)&&click&&wipe<0){
                if(!garageUnlocked()){ sound.play(Sound::CLUNK,.8f); say("JOIN A GANG AT A PUB FIRST",2.0f); }
                else { save.n["paint_"+B.id]=float(i); save.store(); sound.play(Sound::CLICK); }
            }
            if(i==now) u.box(px-5,py-s/2-5,s+10,s+10,W(in),4,0,0,-.16f);
            u.box(px,py-s/2,s,s,make_float4(c,in),3,0,0,-.16f);
            if(i!=now) u.box(px,py-s/2,s,s,W(.32f*in),3,0,1.5f,-.16f);
        }
        u.text(P[size_t(now)].name,tx+370,y+32,34,W(.96f*in),BLACK_I);
        u.text("Neon: "+std::string(neonList()[size_t(tu.neon)].name)+"  ·  NOS Flame: "+flameList()[size_t(tu.flame)].name,tx+370,y+68,22,CYAN(.85f*in),SEMI);
        u.text("Visit Apex Performance Shop for Upgrades & Neon Shop for Underglow",tx,y+122,21,W(.74f*in),SEMI);
    } else if(garageTab==1){
        y=576; const float pw=670, ph=52;
        for(int i=0;i<UP_COUNT;i++){
            const float py=y+i*58; bool on=i==garageRow, ov=over(tx,py,pw,ph);
            if(ov&&click&&wipe<0){ garageRow=i; Keys kk; kk.pressed={K_ENTER}; shedPage(kk,0,false); }
            int lv=tu.level[i], cost=partCost(i,lv+1);
            u.box(tx,py,pw,ph,on?CYAN(.88f*in):K((ov?.80f:.62f)*in),6,0,0,-.10f);
            u.text(partName(i),tx+20,py+32,26,on?K(in):W(in),BLACK_I);
            for(int s=0;s<3;s++) u.box(tx+240+s*28,py+17,22,16,s<lv?(on?K(in):GREEN(in)):W(.18f*in),2,0,0,-.2f);
            u.text(stageName(lv),tx+340,py+32,22,on?K(.85f*in):W(.78f*in),BOLD_I);
            std::string right=lv>=3?"MAXED":(moneyText(cost)+"  [UPGRADE]");
            u.text(right,tx+pw-18,py+33,24,lv>=3?(on?K(in):GREEN(in)):(cash()>=cost?(on?K(in):GOLD(in)):RED(in)),BLACK_I,2);
        }
        u.text(partDesc(garageRow),tx,y+UP_COUNT*58+16,21,W(.82f*in),MEDIUM);
    } else {
        y=592; const float vw=670, vh=66;
        struct VRow { const char* name; std::string val; uint32_t hex; };
        const VRow vr[3]={
            {"3D UNDERGLOW NEON", neonList()[size_t(tu.neon)].name, neonList()[size_t(tu.neon)].hex},
            {"NOS EXHAUST FLAME", flameList()[size_t(tu.flame)].name, flameList()[size_t(tu.flame)].hex},
            {"CITY TIME OF DAY",  todName(tod), tod==TOD_NIGHT?0x1A6BFFu:tod==TOD_SUNSET?0xFF7B20u:0x44C8FFu}
        };
        for(int i=0;i<3;i++){
            const float py=y+i*76; bool on=i==garageRow, ov=over(tx,py,vw,vh);
            if(ov&&click&&wipe<0){ garageRow=i; Keys kk; kk.pressed={K_ENTER}; shedPage(kk,0,false); }
            u.box(tx,py,vw,vh,on?shopAccent:K((ov?.80f:.62f)*in),6,0,0,-.10f);
            u.box(tx+18,py+16,32,32,rgb(vr[i].hex,in),5);
            u.text(vr[i].name,tx+66,py+42,27,on?K(in):W(in),BLACK_I);
            u.text("<  "+vr[i].val+"  >",tx+vw-20,py+42,27,on?K(in):W(in),BOLD_I,2);
        }
    }

    // Bottom bike selector strip + Back To Street / Buy button
    float x=96; y=u.H-178;
    for(int i=0;i<BIKES();i++){
        const bool ownI=ownsBike(i), sel=i==bike;
        const std::string tag=ownI?"OWNED":moneyText(bikePrice(i));
        const float w=std::max(u.width(bikeList()[size_t(i)].name,23,BOLD_I),u.width(tag,16,BOLD))+34;
        const bool o=over(x,y,w,56);
        if(o&&click&&wipe<0){
            if(sel&&ownI){ lastOwnedBike=bike; save.n["bike"]=float(bike); save.store(); go([&]{ ride(); }); }
            else { int d=i-bike; const int nb=BIKES(); if(d>nb/2) d-=nb; if(d<-nb/2) d+=nb; want+=d; bike=i; if(ownI) lastOwnedBike=bike; since=0; blip=0; sound.play(Sound::CLICK); }
        }
        u.box(x,y,w,56,sel?CYAN(in):K((o?.82f:.62f)*in),6,0,0,-.14f);
        u.box(x,y,w,4,ownI?GREEN(in):GOLD(.75f*in),2);
        u.text(bikeList()[size_t(i)].name,x+w/2,y+29,23,sel?K(in):W((ownI?.92f:.60f)*in),BOLD_I,1);
        u.text(tag,x+w/2,y+49,15,sel?K(.85f*in):(ownI?GREEN(.90f*in):GOLD(.85f*in)),BOLD,1);
        x+=w+10;
    }
    {
        const float rw=260, rx=u.W-96-rw; bool on=over(rx,y,rw,56);
        if(owned||shopKind!=0){
            if(on&&click&&wipe<0){ if(!ownsBike(bike)) bike=ownsBike(lastOwnedBike)?lastOwnedBike:STARTER_BIKE; lastOwnedBike=bike; save.n["bike"]=float(bike); save.store(); go([&]{ ride(); }); }
            u.box(rx,y,rw,56,on?GREEN(in):O(.95f*in),6,0,0,-.14f);
            u.text(returnS>=0.f?"BACK TO STREET >":"RIDE OUT >",rx+rw/2,y+39,28,W(in),BLACK_I,1);
        } else {
            const int price=bikePrice(bike); const bool afford=cash()>=price&&garageUnlocked();
            if(on&&click&&wipe<0){ Keys kk; kk.pressed={K_ENTER}; shedPage(kk,0,false); }
            u.box(rx,y,rw,56,afford?(on?GREEN(in):GOLD(.95f*in)):K(.78f*in),6,0,0,-.14f);
            if(!afford) u.box(rx,y,rw,56,GOLD(.55f*in),6,0,2,-.14f);
            u.text("BUY  "+moneyText(price),rx+rw/2,y+39,26,afford?K(in):GOLD(in),BLACK_I,1);
        }
    }
    motto(u,96,in);
    if(garageTab==0) hints(u,{{"ENTER",owned?"BACK TO STREET":"BUY BIKE"},{"UP DOWN","PAINT"},{"< >","BIKE"},{"ESC","EXIT SHOP"}},in);
    else if(garageTab==1) hints(u,{{"ENTER","BUY UPGRADE"},{"UP DOWN","PART"},{"< >","BIKE"},{"ESC","BACK TO STREET"}},in);
    else hints(u,{{"ENTER","CHANGE"},{"UP DOWN","ITEM"},{"< >","BIKE"},{"ESC","BACK TO STREET"}},in);
}

// ================================================================ MINIMAP (Connected Neon Bay City + Route 99 Highway + Bayview Village + Live 51-Node GPS!)
struct CityMapRect {
    float x0, y0, sc, ox, oy;
    static CityMapRect fit(float rx, float ry, float rw, float rh) {
        const float wx0 = -1040.f, wx1 = 2860.f, wz0 = -560.f, wz1 = 780.f;
        const float sc = std::min(rw / (wx1 - wx0), rh / (wz1 - wz0));
        const float usedW = (wx1 - wx0) * sc, usedH = (wz1 - wz0) * sc;
        return {wx0, wz1, sc, rx + (rw - usedW) * .5f, ry + (rh - usedH) * .5f};
    }
    float2 pt(float wx, float wz) const { return simd_make_float2(ox + (wx - x0) * sc, oy + (y0 - wz) * sc); }
};

void Game::drawMap(UI&u,float cx,float cy,float r){
    const bool isCity=(R.w&&R.w->trk.def.biome==CITY&&!race.b.empty());
    if(isCity){
        const CityGrid& G=cityGrid();
        const float mw=r*2.95f, mh=r*1.45f, mx=std::max(34.f,cx-mw*.42f), my=cy-mh*.42f;
        u.box(mx-6,my-6,mw+12,mh+12,K(.80f),10);
        u.box(mx-6,my-6,mw+12,mh+12,CYAN(.38f),10,0,1.5f);
        const CityMapRect M=CityMapRect::fit(mx+6,my+6,mw-12,mh-12);
        // Southern Bay water strip spanning beneath City, Route 99 Highway & Bayview Village
        float2 w0=M.pt(-1040.f,-494.f), w1=M.pt(2860.f,-560.f);
        u.box(w0.x,w0.y,w1.x-w0.x,std::max(2.f,w1.y-w0.y),rgb(0x0B2D48,.78f),3);
        // 30 shaded Neon Bay City blocks
        for(int row=0;row<CityGrid::NZ-1;row++) for(int col=0;col<CityGrid::NX-1;col++){
            float bx0,bx1,bz0,bz1; G.blockBounds(col,row,bx0,bx1,bz0,bz1,0.f);
            float2 tl=M.pt(bx0,bz1), br=M.pt(bx1,bz0);
            int dt=G.districtId((bx0+bx1)*.5f,(bz0+bz1)*.5f);
            float4 bc=(dt==2)?rgb(0x193545,.68f):(dt==3)?rgb(0x361A3A,.64f):rgb(0x1B2028,.68f);
            u.box(tl.x,tl.y,std::max(1.f,br.x-tl.x),std::max(1.f,br.y-tl.y),bc,1.5f);
        }
        // 4 warm green/amber Bayview Village blocks
        for(int row=0;row<CityGrid::VZ-1;row++) for(int col=0;col<CityGrid::VX-1;col++){
            float bx0,bx1,bz0,bz1; G.villageBlockBounds(col,row,bx0,bx1,bz0,bz1,0.f);
            float2 tl=M.pt(bx0,bz1), br=M.pt(bx1,bz0);
            u.box(tl.x,tl.y,std::max(1.f,br.x-tl.x),std::max(1.f,br.y-tl.y),rgb(0x283824,.76f),2.f);
        }
        // Neon Bay City 6x7 street grid
        for(int row=0;row<CityGrid::NZ;row++){
            float2 a=M.pt(G.xAt[0],G.zAt[row]), b=M.pt(G.xAt[CityGrid::NX-1],G.zAt[row]);
            u.line({a,b},row==0||row==3||row==5?2.8f:2.0f,W(.74f));
        }
        for(int col=0;col<CityGrid::NX;col++){
            float2 a=M.pt(G.xAt[col],G.zAt[0]), b=M.pt(G.xAt[col],G.zAt[CityGrid::NZ-1]);
            u.line({a,b},col==3?2.8f:2.0f,W(.68f));
        }
        // Route 99 Coastal Highway linking City <-> Village
        u.line({M.pt(CityGrid::HWY_X0,CityGrid::HWY_Z),M.pt(CityGrid::HWY_X1,CityGrid::HWY_Z)},3.6f,CYAN(.88f));
        // Bayview Village 3x3 street grid
        for(int row=0;row<CityGrid::VZ;row++){
            float2 a=M.pt(G.vxAt[0],G.vzAt[row]), b=M.pt(G.vxAt[CityGrid::VX-1],G.vzAt[row]);
            u.line({a,b},row==0?3.0f:2.2f,GOLD(.82f));
        }
        for(int col=0;col<CityGrid::VX;col++){
            float2 a=M.pt(G.vxAt[col],G.vzAt[0]), b=M.pt(G.vxAt[col],G.vzAt[CityGrid::VZ-1]);
            u.line({a,b},2.2f,GOLD(.76f));
        }
        // Highlighted 51-node Dijkstra GPS route across City, Route 99 & Village
        const auto&PL=cityPoiList();
        const Body&me=race.b[0];
        if(race.mode==MODE_ROAM&&gpsPoi>=0&&gpsPoi<int(PL.size())){
            auto gr=G.route(me.x,me.z,me.yaw,PL[size_t(gpsPoi)].wx,PL[size_t(gpsPoi)].wz);
            if(gr.pts.size()>=2){
                std::vector<float2> rp; rp.reserve(gr.pts.size());
                for(const auto& q:gr.pts) rp.push_back(M.pt(q.x,q.y));
                u.line(rp,6.5f,rgb(PL[size_t(gpsPoi)].hex,.45f));
                u.line(rp,3.2f,GOLD(.98f));
            }
        }
        // All 10 Shops, Pubs, Mission & Bayview Village Gas/Motel markers
        if(race.mode==MODE_ROAM){
            for(int k=0;k<int(PL.size());k++){
                const CityPoi&poi=PL[size_t(k)];
                float2 m=M.pt(poi.wx,poi.wz);
                const bool isGps=(k==gpsPoi), isShop=(poi.kind<=POI_SHOP_NEON);
                float sz=isGps?(6.8f+1.5f*sinf(t*6)):4.4f;
                float rad=isShop?1.8f:sz;
                if(isGps) u.box(m.x-sz-3,m.y-sz-3,(sz+3)*2,(sz+3)*2,W(.92f),rad+3,0,2.f);
                u.box(m.x-sz-1.1f,m.y-sz-1.1f,(sz+1.1f)*2,(sz+1.1f)*2,K(.90f),rad+1.1f);
                u.box(m.x-sz,m.y-sz,sz*2,sz*2,rgb(poi.hex,1),rad);
            }
        }
        // Roaming rivals & Player heading dot
        for(int k=int(race.b.size())-1;k>=0;k--){
            if(race.b[k].state==AWAY) continue;
            bool pol=race.b[k].who==COP(); bool orv=(k==race.outrunRival);
            float2 m=M.pt(race.b[k].x,race.b[k].z);
            float q=k?(orv?7.f:pol?6.5f:4.8f):7.5f;
            if(k==0){
                float2 tip=m+simd_make_float2(sinf(me.yaw),-cosf(me.yaw))*14.f;
                u.line({m,tip},3.0f,W(.95f));
            }
            u.box(m.x-q-1.8f,m.y-q-1.8f,q*2+3.6f,q*2+3.6f,k?K(.85f):W(),q+1.8f);
            u.box(m.x-q,m.y-q,q*2,q*2,orv?GOLD():pol?(sinf(t*16)>0?BLUE():RED()):k?colourOf(race.b[k].who):CYAN(),q);
        }
        return;
    }

    int i=std::max(0,loaded); auto&s=shapeOf(i); std::vector<float2> p; for(auto&q:s.p) p.push_back(simd_make_float2(cx+q.x*r,cy-q.y*r));
    u.line(p,10,rgb(0,.35f),true); u.line(p,5,W(.92f),true); float2 a=p[0],d=simd_normalize(p[1]-a),n=simd_make_float2(-d.y,d.x); u.line({a-n*10,a+n*10},4,W());
    for(int k=int(race.b.size())-1;k>=0;k--){
        if(race.b[k].state==AWAY) continue; bool pol=race.b[k].who==COP(); bool orv=(k==race.outrunRival);
        float f=race.b[k].s/R.w->trk.len*p.size(); int j=int(f); float2 m=p[j%p.size()]+(p[(j+1)%p.size()]-p[j%p.size()])*(f-j);
        float q=k?(orv?11:pol?9:7):12;
        u.box(m.x-q-2.5f,m.y-q-2.5f,q*2+5,q*2+5,k?K(.85f):W(),q+2.5f);
        u.box(m.x-q,m.y-q,q*2,q*2,orv?GOLD():pol?(sinf(t*16)>0?BLUE():RED()):k?colourOf(race.b[k].who):CYAN(),q);
    }
}

// ================================================================ WHILE RIDING (PURE NFSU2 HUD — ANALOG GAUGES, GPS, SHOPS & PUBS)
void Game::drawTags(UI&u){
    struct Tag{ float far; int i; float2 at; }; std::vector<Tag> v;
    for(int i=1;i<int(view.b.size());i++){ const Body&b=view.b[i]; if(b.state==AWAY) continue; float3 p=view.focus(i); p.y+=b.state==RIDING?1.95f-.35f*fabsf(b.lean):1.5f; Tag q; q.i=i; if(onScreen(p,u.W,q.at,q.far)&&q.far<140) v.push_back(q); }
    std::sort(v.begin(),v.end(),[](auto&a,auto&b){ return a.far<b.far; });
    for(auto&q:v){
        const Body&b=view.b[q.i]; bool pol=b.who==COP(), orv=(q.i==race.outrunRival), nearC=(q.i==race.nearRival);
        float a=std::clamp((140-q.far)/45,0.f,1.f)*(q.far<14?1:.82f), s=std::clamp(32-q.far*.20f,19.f,28.f);
        const std::string&n=riderList()[size_t(b.who)].name; float w=u.width(n,s,BOLD_I), x=q.at.x, y=std::max(72.f,q.at.y);
        if(orv||nearC){
            float4 bg=orv?GOLD(.92f*a):CYAN(.90f*a);
            u.box(x-w/2-12,y-s*.94f,w+24,s*1.24f,bg,5,0,0,-.14f); u.text(n,x,y,s,K(a),BLACK_I,1);
        } else {
            float4 c=pol?(sinf(t*16)>0?rgb(0x7FB0FF,a):rgb(0xFF9A8E,a)):W(a);
            u.text(n,x+1.5f,y+2,s,rgb(0,.55f*a),BOLD_I,1); u.text(n,x,y,s,c,BOLD_I,1);
            u.box(x-w/2-14,y-s*.62f,7,s*.62f,colourOf(b.who,a),2,0,0,-.2f);
        }
    }
}

void Game::drawList(UI&u,float a){
    const int n=field(); const Body&me=race.b[0]; if(n<2||race.mode==MODE_ROAM) return;
    float x=70, pop=std::max(0.f,1-placeT/.7f), z=1+.30f*pop*pop; u.fade(0,0,520,480,K(.42f*a),K(0));
    std::string p=std::to_string(me.place); float s=148*z, w=u.width(p,s,BLACK_I,-2);
    shade(u,p,x,152+18*(z-1),s,pop>0?CYAN(a):W(a),BLACK_I,0,-2); shade(u,TH[std::clamp(me.place,1,8)],x+w+12,92,46,pop>0?CYAN(a):W(a)); u.text("/ "+std::to_string(n),x+w+14,146,38,W(.62f*a),BOLD_I);
    std::vector<int> o; for(int i=0;i<n;i++) o.push_back(i); std::sort(o.begin(),o.end(),[&](int a,int b){ return race.b[a].place<race.b[b].place; });
    float y=206; for(int i:o){ const Body&b=race.b[i]; if(!i) u.box(x-10,y-27,264,36,CYAN(.88f*a),4,0,0,-.14f); u.text(std::to_string(b.place),x+24,y,25,(!i?K(a):W(.76f*a)),BOLD_I,2); u.box(x+36,y-20,8,22,i?colourOf(b.who,a):K(a),2,0,0,-.2f); u.text(riderList()[size_t(b.who)].name,x+54,y,26,(!i?K(a):W(.95f*a)),BOLD_I); y+=38; }
}

// Live GPS Direction Bar + Nearby Shop / Biker Pub Entry Prompt + TAB Map Hint
void Game::drawGpsHud(UI&u,float a){
    if(!R.w||R.w->trk.def.biome!=CITY||race.mode!=MODE_ROAM||race.b.empty()) return;
    const Body&me=race.b[0]; const auto&PL=cityPoiList();
    // Bottom-left above minimap: TAB World Map & GPS shortcut chip
    {
        const float kw=keyWidth(u,"TAB","WORLD MAP & GPS",20);
        u.box(178-kw/2-12,u.H-376,kw+24,36,K(.66f*a),6,0,0,-.10f);
        u.box(178-kw/2-12,u.H-376,kw+24,36,CYAN(.42f*a),6,0,1.5f,-.10f);
        keyCap(u,"TAB","WORLD MAP & GPS",178-kw/2,u.H-348,a,20);
    }
    // Top-center live 2D Dijkstra turn-by-turn GPS guidance bar
    if(gpsPoi>=0&&gpsPoi<int(PL.size())&&race.outrunRival<=0){
        const CityPoi&p=PL[size_t(gpsPoi)];
        const auto gr=cityGrid().route(me.x,me.z,me.yaw,p.wx,p.wz);
        char dbuf[48];
        if(gr.distance<46.f) snprintf(dbuf,sizeof dbuf,"ARRIVED!");
        else if(gr.distance>=1000.f) snprintf(dbuf,sizeof dbuf,"%.2f KM",gr.distance/1000.f);
        else snprintf(dbuf,sizeof dbuf,"%.0f M",gr.distance);
        const std::string gtxt="GPS  ->  "+std::string(p.name)+"   ·   "+dbuf+"   ·   "+gr.nextCue;
        const float gw=u.width(gtxt,21,BOLD_I,1)+64, gx=u.W/2-gw/2, gy=74;
        u.box(gx,gy,gw,40,K(.80f*a),6,0,0,-.12f);
        u.box(gx,gy,gw,40,rgb(p.hex,.88f*a),6,0,2,-.12f);
        u.box(gx+14,gy+12,16,16,rgb(p.hex,a),p.kind<=POI_SHOP_NEON?3:8);
        u.text(gtxt,gx+42,gy+28,21,gr.turnAround?GOLD(a):W(a),BOLD_I,0,1);
    }
    // Prominent Shop / Biker Pub / Mission Entry Prompt when within 46 m
    if(nearPoi>=0&&nearPoi<int(PL.size())){
        const CityPoi&p=PL[size_t(nearPoi)];
        const bool isShop=(p.kind<=POI_SHOP_NEON);
        const bool locked=(isShop&&!garageUnlocked());
        std::string action=isShop?("ENTER "+std::string(p.name)):(p.kind==POI_PUB?("ENTER "+std::string(p.name)+"  (BIKER PUB)"):("START "+std::string(p.name)));
        const float pw=keyWidth(u,"ENTER",action,28);
        const float bw=std::max(pw+48,locked?540.f:0.f), bh=locked?88.f:64.f;
        const float bx=u.W/2-bw/2, by=u.H-168;
        u.box(bx,by,bw,bh,K(.86f*a),9,0,0,-.12f);
        u.box(bx,by,bw,bh,locked?RED(.90f*a):rgb(p.hex,.95f*a),9,0,2.5f,-.12f);
        keyCap(u,"ENTER",action,u.W/2-pw/2,by+43,a,28);
        if(locked) u.text("LOCKED — RIDE TO A BIKER PUB & JOIN A GANG FIRST!",u.W/2,by+74,19,GOLD(a),BOLD_I,1);
    }
}

// Mode-specific NFSU2 HUD: Live Street + District badge, Outrun gap tug-of-war, Free Roam challenge prompt, Drag Shift RPM meter!
void Game::drawModeHud(UI&u,float a){
    const Body&me=race.b[0];
    const bool city=(R.w->trk.def.biome==CITY);
    const std::string distTxt=city?(cityGrid().streetName(me.x,me.z)+"  ·  "+cityGrid().districtName(me.x,me.z)):R.w->trk.def.name;
    const std::string topTxt=std::string(modeName(race.mode))+"  ·  "+distTxt+"  ·  "+todName(tod);
    const float tw=u.width(topTxt,23,BOLD_I,1)+44;
    u.box(u.W/2-tw/2,24,tw,42,K(.68f*a),6,0,0,-.12f);
    u.text(topTxt,u.W/2,53,23,CYAN(a),BOLD_I,1,1);

    drawGpsHud(u,a);

    // Sprint / Drag Progress bar (below top pill)
    if((race.mode==MODE_SPRINT||race.mode==MODE_DRAG)&&race.targetDist>0){
        const float pct=std::clamp(me.prog/race.targetDist,0.f,1.f), bw=360, bx=u.W/2-bw/2, by=76;
        char rem[48]; snprintf(rem,sizeof rem,"%.0f M TO FINISH",std::max(0.f,race.targetDist-me.prog));
        u.box(bx,by,bw,12,K(.62f*a),3); u.box(bx,by,bw*pct,12,CYAN(a),3);
        shade(u,rem,u.W/2,by+36,24,W(.94f*a),BOLD_I,1);
    }

    // Outrun Duel tug-of-war gap meter (dedicated Outrun OR seamless Free Roam duel!)
    if(race.outrunRival>0&&race.outrunRival<int(race.b.size())){
        const float bw=460, bx=u.W/2-bw/2, by=80;
        const float norm=std::clamp(race.outrunGap/std::max(1.f,race.outrunTarget),-1.f,1.f);
        u.box(bx-6,by-6,bw+12,32,K(.78f*a),6,0,0,-.12f);
        u.box(u.W/2-2,by-6,4,32,W(.65f*a),1);
        if(norm>=0) u.box(u.W/2,by,bw*.5f*norm,20,CYAN(a),2);
        else u.box(u.W/2+bw*.5f*norm,by,-bw*.5f*norm,20,RED(a),2);
        char gbuf[64]; snprintf(gbuf,sizeof gbuf,"%s  %+.0f M  /  %.0f M",norm>=0?"LEADING":"CHASING",race.outrunGap,race.outrunTarget);
        shade(u,gbuf,u.W/2,by+52,28,norm>=0?CYAN(a):RED(a),BLACK_I,1);
    }
    // Free Roam Outrun challenge prompt when near a roaming gang rider (if not at a Shop/Pub)
    else if(race.mode==MODE_ROAM&&nearPoi<0&&race.nearRival>0&&race.nearRival<int(race.b.size())){
        const std::string rname=riderList()[size_t(race.b[race.nearRival].who)].name;
        const std::string prompt="CHALLENGE "+rname+" TO OUTRUN  ($1,200)";
        const float pw=keyWidth(u,"H",prompt,28);
        u.box(u.W/2-pw/2-22,u.H-152,pw+44,62,K(.78f*a),8,0,0,-.12f);
        u.box(u.W/2-pw/2-22,u.H-152,pw+44,62,CYAN(.80f*a),8,0,2,-.12f);
        keyCap(u,"H",prompt,u.W/2-pw/2,u.H-109,a,28);
    }

    // Drag Mode Manual Shift RPM Bar & Perfect Shift callout
    if(race.mode==MODE_DRAG){
        const float bw=480, bh=28, bx=u.W/2-bw/2, by=u.H-122;
        u.box(bx-6,by-6,bw+12,bh+12,K(.78f*a),6,0,0,-.18f);
        u.box(bx+bw*.80f,by,bw*.16f,bh,GREEN(.42f*a),2,0,0,-.18f);
        u.box(bx+bw*.96f,by,bw*.04f,bh,RED(.55f*a),2,0,0,-.18f);
        float fill=std::clamp(me.rpm,0.f,1.f);
        float4 col=(fill>=.80f&&fill<=.965f)?GREEN(a):(fill>.965f?RED(a):CYAN(a));
        u.box(bx,by,bw*fill,bh,col,2,0,0,-.18f);
        shade(u,race.clock<0?"HOLD LAUNCH RPM IN GREEN ZONE":"DRAG MANUAL SHIFT  —  X / R1 UP  ·  Z / SQUARE DOWN",u.W/2,by-14,22,W(.92f*a),BOLD_I,1);
        if(race.shiftMsgT>0){
            const char* sm=race.shiftQuality==2?"PERFECT SHIFT!":race.shiftQuality==1?"GOOD SHIFT":race.shiftQuality==-2?"OVERREV!":"EARLY SHIFT";
            float4 sc=race.shiftQuality==2?GREEN(a):race.shiftQuality==1?CYAN(a):RED(a);
            shade(u,sm,u.W/2,by-50,42,sc,BLACK_I,1);
        }
    }
    // Persistent compact FM Radio indicator bottom-left above minimap, or full Radio Tuner when switching stations
    if(radioToastT>0) drawRadio(u,u.W/2,172,std::min(1.f,radioToastT*2.2f)*a,false);
    else drawRadio(u,178,u.H-330,a*.85f,true);
}

void Game::drawAhead(UI&u){
    const Body&me=race.b[0]; if(bendT>.01f&&page!=RESULT){ float a=bendT*(hard?.72f+.28f*sinf(t*20):.90f), x=u.W/2+bend*430, y=u.H*.285f; chevrons(u,x+bend*8*sinf(t*7),y,86,bend,hard?3:2,hard?RED(a):W(a),K(.40f*bendT)); if(hard) shade(u,"BRAKE",x,y+98,46,RED(a),BLACK_I,1,1); }
    if(cop&&me.state!=AWAY&&!race.busted){ float x=u.W/2, y=132, d=fabsf(copGap); bool f=sinf(t*17)>0; char b[64]; snprintf(b,sizeof b,"POLICE  %.0f M %s",d,copGap>=0?"BEHIND":"AHEAD"); float w=u.width(b,34,BLACK_I)+56; u.box(x-w/2,y-2,w,52,K(.72f),5,0,0,-.16f); u.box(x-w/2-32,y-2,26,52,f?BLUE():BLUE(.25f),4,0,0,-.16f); u.box(x+w/2+6,y-2,26,52,f?RED(.25f):RED(),4,0,0,-.16f); u.text(b,x,y+38,34,W(),BLACK_I,1); }
    if(wrongT>.7f){ float w=u.width("WRONG WAY",70,BLACK_I)+90; u.box(u.W/2-w/2,u.H*.40f,w,108,O(.95f),7,0,0,-.18f); u.text("WRONG WAY",u.W/2,u.H*.40f+80,70,W(),BLACK_I,1); }
    if(lostT>1.1f||wrongT>2.5f){ float w=keyWidth(u,"R","BACK ON THE ROAD",36); u.box(u.W/2-w/2-28,u.H*.60f-50,w+56,78,K(.70f),7); keyCap(u,"R","BACK ON THE ROAD",u.W/2-w/2,u.H*.60f,1,36); }
}

void Game::drawKeys(UI&u,float a){
    if(a<=0) return; struct Kk{ const char*k,*n; };
    const bool man=(race.manualGear||race.mode==MODE_DRAG);
    const Kk row[2][6]={
        {{"UP","THROTTLE"},{"DOWN","FRONT BRAKE"},{"SPACE","REAR BRAKE"},{"SHIFT","CLUTCH / WHEELIE"},{nullptr,nullptr}},
        {{man?"X":"N",man?"SHIFT UP (Z DOWN)":"NITRO (NOS)"},{"TAB","GPS MAP"},{"J/K","FM RADIO"},{"C","CAMERA"},{nullptr,nullptr}}
    };
    float y=u.H-310; u.fade(0,y-74,u.W,82,K(0),K(.62f*a),true); u.fade(0,y+8,u.W,62,K(.62f*a),K(.62f*a)); u.fade(0,y+70,u.W,60,K(.62f*a),K(0),true);
    for(auto&r:row){ float w=-24*1.3f; for(auto&q:r){ if(!q.k) break; w+=keyWidth(u,q.k,q.n,24)+24*1.3f; } float x=u.W/2-w/2; for(auto&q:r){ if(!q.k) break; x+=keyCap(u,q.k,q.n,x,y,a,24); } y+=58; }
}

void Game::drawHud(UI&u){
    const Body&me=race.b[0]; const float hud=smooth01((race.clock+3.0f)*2);
    if(race.clock<0) drawKeys(u,smooth01((race.clock+5.2f)*2)*smooth01(-race.clock*2));
    else if(race.roam&&pageT<6.5f) drawKeys(u,smooth01(pageT*2)*smooth01((6.5f-pageT)*2));
    if(hud<=0){
        shade(u,R.w->trk.def.name,96,150,88,W(smooth01((race.clock+5.4f)*3)));
        u.text(std::string(modeName(race.mode))+"  ·  "+todName(tod),100,200,36,CYAN(smooth01((race.clock+5.2f)*3)),BOLD_I,0,2);
        return;
    }
    if(page==RIDE&&race.clock>1.1f) drawTags(u);
    drawMap(u,178,u.H-190,118); drawList(u,hud); drawModeHud(u,hud);
    // Top-right clock + Cash/Style
    { float rx=u.W-76; u.fade(u.W-560,0,560,250,K(0),K(.30f*hud));
      std::string now=clockText(std::max(.001f,race.clock<=0?.001f:race.clock-me.lapT0)); if(race.clock<=0) now="0:00.00";
      std::string hdr=race.mode==MODE_ROAM?"FREE ROAM   "+moneyText(cash()):race.mode==MODE_SPRINT?"SPRINT":race.mode==MODE_DRAG?"DRAG 1 KM":race.mode==MODE_OUTRUN?"OUTRUN 1V1":"LAP "+std::to_string(std::min(me.lap+1,race.laps))+"/"+std::to_string(race.laps);
      u.text(hdr,rx,72,32,CYAN(.92f*hud),BOLD_I,2,2); u.text(now,rx+2,144,76,rgb(0,.4f*hud),BLACK_I,2); u.text(now,rx,140,76,W(hud),BLACK_I,2);
      if(race.nearMisses>0) u.text("NEAR MISSES  "+std::to_string(race.nearMisses),rx,184,26,GOLD(.90f*hud),BOLD_I,2,1);
      else u.text("BEST  "+clockText(best0),rx,184,28,W(.75f*hud),BOLD_I,2,1);
      if(deltaT>0&&haveDelta){ char d[24]; snprintf(d,sizeof d,"%+.2f",delta); float a=std::min(1.f,deltaT*2), w=u.width(d,42,BLACK_I)+40; bool good=delta<=0; u.box(rx-w,206,w,58,good?CYAN(a):K(.75f*a),6,0,0,-.14f); u.text(d,rx-w/2,248,42,good?K(a):W(a),BLACK_I,1); } }
    // Countdown 3-2-1-GO
    if(race.clock<0&&race.clock>-3){ int c=int(-race.clock)+1; float f=-race.clock-int(-race.clock), z=1+.5f*powf(f,6), a=smooth01(f*5); std::string s=std::to_string(c); u.text(s,u.W/2+6,u.H*.46f+8,300*z,rgb(0,.35f*a),BLACK_I,1); u.text(s,u.W/2,u.H*.46f,300*z,c==1?CYAN(a):W(a),BLACK_I,1); }
    else if(race.clock>=0&&race.clock<1.1f&&!race.roam){ float a=1-smooth01((race.clock-.5f)/.6f), z=1+race.clock*.22f; u.text("GO!",u.W/2+6,u.H*.46f+8,320*z,rgb(0,.3f*a),BLACK_I,1); u.text("GO!",u.W/2,u.H*.46f,320*z,CYAN(a),BLACK_I,1); }
    if(race.clock>0) drawAhead(u);

    // ================================================================ MOTORCYCLE ANALOG + DIGITAL TACHOMETER & SPEEDOMETER CLUSTER
    const Body&b=race.b[0]; char s[32];
    const float cx=u.W-212, cy=u.H-206, R=148;
    u.fade(u.W-560,u.H-420,560,420,K(0),K(.42f));

    // Wheelie / Power-Slide / Rear-Brake Slide live badge right above the tachometer
    if(race.wheelie>.08f){
        const float deg=race.wheelie*57.2958f;
        snprintf(s,sizeof s,"WHEELIE  %.0f°  +NOS",deg);
        const float ww=u.width(s,24,BLACK_I)+32;
        u.box(cx-ww/2,cy-R-58,ww,38,GOLD(.95f),7,0,0,-.14f);
        u.text(s,cx,cy-R-31,24,K(),BLACK_I,1);
    } else if(race.powerSlide>.18f||race.rearSlide>.18f){
        const bool pwr=(race.powerSlide>=race.rearSlide);
        snprintf(s,sizeof s,"%s  %.0f°",pwr?"POWER DRIFT":"REAR SLIDE",fabsf(race.driftAngle)*57.2958f);
        const float ww=u.width(s,24,BLACK_I)+32;
        u.box(cx-ww/2,cy-R-58,ww,38,pwr?CYAN(.94f):rgb(0xFF7B00,.94f),7,0,0,-.14f);
        u.text(s,cx,cy-R-31,24,K(),BLACK_I,1);
    }

    // Circular Dial Housing
    u.box(cx-R-14,cy-R-14,(R+14)*2,(R+14)*2,K(.82f),R+14);
    u.arc(cx,cy,R+10,0,6.2832f,3.f,W(.18f));

    // Sweeping Tachometer Arc (-2.35 rad bottom-left -> +2.05 rad lower-right)
    const float a0=-2.35f, a1=2.05f, span=a1-a0;
    const float redline=bikeRedline(b.bike);
    const int maxK=std::max(8,int(ceilf(redline/1000.f)));
    const float rpmNorm=std::clamp(b.rpm,0.f,1.02f);
    const float realRpm=900.f+(redline-900.f)*rpmNorm;
    const float aNow=a0+span*std::clamp(realRpm/(float(maxK)*1000.f),0.f,1.f);
    const float aRed=a0+span*std::clamp((redline*.86f)/(float(maxK)*1000.f),0.f,1.f);

    // Base track + Redline zone + Drag green shift zone + Active RPM sweep
    u.arc(cx,cy,R-14,a0,a1,13,W(.14f));
    u.arc(cx,cy,R-14,aRed,a1,13,RED(.42f));
    if(race.mode==MODE_DRAG){
        const float aG0=a0+span*.78f, aG1=a0+span*.94f;
        u.arc(cx,cy,R-14,aG0,aG1,13,GREEN(.48f));
    }
    const bool inRed=(rpmNorm>.86f);
    const bool inDragGreen=(race.mode==MODE_DRAG&&rpmNorm>=.80f&&rpmNorm<=.965f);
    if(aNow>a0+.02f) u.arc(cx,cy,R-14,a0,aNow,13,inRed?RED():inDragGreen?GREEN():CYAN());

    // Numbered RPM ticks around dial (every 1k tick, label every 2k)
    for(int k=0;k<=maxK;k++){
        const float f=float(k)/float(maxK), ang=a0+span*f;
        const bool major=(k%2==0||k==maxK), redT=(float(k)*1000.f>=redline*.86f);
        const float rOut=R-4, rIn=major?R-25:R-19;
        u.line({simd_make_float2(cx+sinf(ang)*rIn,cy-cosf(ang)*rIn),simd_make_float2(cx+sinf(ang)*rOut,cy-cosf(ang)*rOut)},major?3.5f:2.f,redT?RED(.92f):W(major?.88f:.45f));
        if(major){
            const float rTxt=R-41;
            snprintf(s,sizeof s,"%d",k);
            u.text(s,cx+sinf(ang)*rTxt,cy-cosf(ang)*rTxt+7,19,redT?RED(.95f):W(.82f),BOLD_I,1);
        }
    }

    // Shift Light LED at top of dial
    const bool shiftFlash=(rpmNorm>.88f)&&(sinf(t*28)>0||rpmNorm>.95f);
    u.box(cx-7,cy-R+34,14,14,shiftFlash?(rpmNorm>.95f?RED():CYAN()):W(.15f),7);

    // Sweeping Analog Needle + Center Hub
    {
        float2 tip=simd_make_float2(cx+sinf(aNow)*(R-20),cy-cosf(aNow)*(R-20));
        float2 tail=simd_make_float2(cx-sinf(aNow)*18,cy+cosf(aNow)*18);
        u.line({tail,tip},5.5f,RED(.95f));
        u.line({tail,tip},2.2f,W(.95f));
        u.box(cx-10,cy-10,20,20,K(.95f),10);
        u.box(cx-6,cy-6,12,12,W(.90f),6);
    }

    // Digital RPM readout (upper center inside dial) + Big Digital KM/H (lower center)
    snprintf(s,sizeof s,"%d RPM",int(roundf(realRpm/50.f))*50);
    u.text(s,cx,cy-34,22,inRed?RED():CYAN(.92f),BOLD_I,1);
    snprintf(s,sizeof s,"%.0f",fabsf(b.speed)*3.6f);
    u.text(s,cx+2,cy+60,86,rgb(0,.45f),BLACK_I,1,-2);
    u.text(s,cx,cy+57,86,W(),BLACK_I,1,-2);
    u.text("KM/H",cx,cy+84,21,W(.74f),BOLD_I,1,2);

    // NOS active / Style recharge strip tucked cleanly at bottom of dial
    {
        const float nbw=148, nbx=cx-nbw/2, nby=cy+102;
        u.box(nbx,nby,nbw,8,W(.16f),3);
        if(b.nitro>0){
            const float k=std::min(1.f,b.nitro/3.4f), q=.75f+.25f*sinf(t*30);
            u.box(nbx,nby,nbw*k,8,CYAN(q),3);
        } else {
            u.box(nbx,nby,nbw*std::clamp(race.nosCharge/100.f,0.f,1.f),8,GOLD(.92f),3);
        }
    }

    // Left of Dial: Gear + MANUAL/AUTO Badge + Live Front/Rear Brake & Clutch Telemetry + NOS Bottles
    const float gx=cx-R-134, gw=108;
    // NOS bottles above Gear box
    {
        const int capT=race.playerTune.maxTanks();
        const float ty=cy-132;
        for(int i=0;i<capT;i++){ const bool full=i<b.tanks; tank(u,gx+gw-14-i*28,ty,34,full?CYAN():W(.22f)); }
        if(b.nitro>0) shade(u,"NOS!",gx,ty+10,24,CYAN(.85f+.15f*sinf(t*28)),BLACK_I);
        else if(b.tanks>0) u.text("N: NOS",gx,ty+8,17,W(.75f),BOLD_I);
    }
    // Gear Indicator + Transmission Mode Pill
    {
        const float gy=cy-96, gh=104;
        u.box(gx,gy,gw,gh,K(.82f),8,0,0,-.08f);
        u.box(gx,gy,gw,gh,race.manualGear?GOLD(.70f):CYAN(.55f),8,0,2,-.08f);
        snprintf(s,sizeof s,"%d",b.gear); if(b.speed<-.05f) snprintf(s,sizeof s,"R");
        u.text("GEAR",gx+gw/2,gy+22,16,W(.60f),BOLD,1,2);
        u.text(s,gx+gw/2,gy+76,60,W(),BLACK_I,1);
        u.text(race.manualGear?"MANUAL":"AUTO",gx+gw/2,gy+96,15,race.manualGear?GOLD():CYAN(),BLACK_I,1,1.5f);
    }
    // Live Front Brake / Rear Brake / Clutch Micro-Bars
    {
        struct Tel { const char* lbl; float val; float4 col; };
        const Tel tel[3]={
            {"F-BRK", race.frontBrakeNow, RED(.95f)},
            {"R-BRK", race.rearBrakeNow,  GOLD(.95f)},
            {"CLUTCH",race.clutchSlip,    rgb(0xB84CFF,.95f)}
        };
        for(int i=0;i<3;i++){
            const float ty=cy+22+i*36;
            u.box(gx,ty,gw,28,K(.76f),5);
            u.text(tel[i].lbl,gx+8,ty+19,15,W(.78f),BOLD_I);
            const float bx=gx+52, bw=gw-58;
            u.box(bx,ty+9,bw,10,W(.15f),2);
            if(tel[i].val>.02f) u.box(bx,ty+9,bw*std::clamp(tel[i].val,0.f,1.f),10,tel[i].col,2);
        }
    }
}

void Game::drawPause(UI&u){
    u.fade(0,0,u.W,u.H,K(.66f),K(.66f)); const int N=11; const float x=u.W/2-320,y=204,h=54,st=60;
    title(u,x-18,54,520);
    const RadioStation&rs=radioList()[size_t(radioIdx)];
    const std::string n[N]={"RESUME RIDE","WORLD MAP & GPS","RESTART EVENT","TIME OF DAY","FM RADIO","TRANSMISSION","CAMERA","BRAKE ASSIST","SAVE CAREER","HOME","QUIT"};
    for(int i=0;i<N;i++){
        const float yy=y+i*st; if(!panel&&over(x,yy,640,h)) item=i; const bool on=i==item;
        u.box(x,yy,640,h,on?CYAN():W(.10f),6,0,0,-.10f);
        u.text(n[i],x+28,yy+38,29,on?K():W(.88f),BLACK_I);
        std::string val;
        if(i==1) val=gpsPoi>=0?cityPoiList()[size_t(gpsPoi)].name:"SET ROUTE";
        else if(i==3) val=todName(tod);
        else if(i==4) val=std::string(rs.freq)+" "+rs.name;
        else if(i==5) val=manualGear?"MANUAL (X/Z)":"AUTOMATIC";
        else if(i==6) val=cam==EYES?"FIRST PERSON":"THIRD PERSON";
        else if(i==7) val=race.help?"ON":"OFF";
        else if(i==8) val="SAVE NOW";
        if(val.size()) u.text(val,x+612,yy+37,23,on?K():(i==8?GREEN():CYAN()),BOLD_I,2);
    }
    hints(u,{{"ENTER","SELECT"},{"UP DOWN","CHOOSE"},{"< >","CHANGE"},{"ESC","RESUME"}},1);
    if(panel==LEAVE) drawLeave(u);
}

// ================================================================ FULL-SCREEN INTERACTIVE OPEN-WORLD CITY MAP & 2D GPS ROUTING
void Game::drawWorldMap(UI&u){
    const float M=72; u.fade(0,0,u.W,u.H,K(.94f),K(.94f));
    title(u,M-14,24,360);
    u.box(M,128,68,5,CYAN(),0,0,0,-.5f);
    u.text("NEON BAY CITY  +  ROUTE 99  +  BAYVIEW VILLAGE",M+84,137,25,W(.92f),BOLD_I,0,4);
    const int stage=storyStage();
    u.text(std::string(storyChapterTitle(stage))+"   ·   "+moneyText(cash()),u.W-M,136,24,GOLD(),BLACK_I,2);

    const CityGrid& G=cityGrid();
    const auto&PL=cityPoiList();
    const bool inCity=(R.w&&R.w->trk.def.biome==CITY&&!race.b.empty()&&page==RIDE);
    const float px=inCity?race.b[0].x:-140.f;
    const float pz=inCity?race.b[0].z:-480.f;
    const float pyaw=inCity?race.b[0].yaw:1.5708f;

    // Left Column: Selectable POI Directory (City Shops, Pubs, Mission + Bayview Village Gas Station & Motel)
    const float lx=M, lw=520, ly0=172, rowH=68, rowSt=74;
    for(int i=0;i<int(PL.size());i++){
        const CityPoi&p=PL[size_t(i)];
        const float ry=ly0+i*rowSt;
        const bool sel=(i==mapSel), isGps=(i==gpsPoi), ov=over(lx,ry,lw,rowH);
        const bool isShop=(p.kind<=POI_SHOP_NEON), isPub=(p.kind==POI_PUB);
        const bool locked=(isShop&&!garageUnlocked());
        if(ov){
            mapSel=i;
            if(click&&wipe<0){ Keys kk; kk.pressed={K_ENTER}; panelKeys(kk); return; }
        }
        u.box(lx,ry,lw,rowH,sel?rgb(p.hex,.92f):K((ov?.82f:.66f)),7,0,0,-.08f);
        u.box(lx,ry,10,rowH,rgb(p.hex,1),2);
        if(!sel) u.box(lx,ry,lw,rowH,isGps?GOLD(.85f):W(.14f),7,0,isGps?2.5f:1.5f,-.08f);

        const char* tag=isShop?"SHOP":isPub?"PUB":"RACE";
        u.box(lx+18,ry+10,58,22,sel?K(.85f):rgb(p.hex,.88f),4);
        u.text(tag,lx+47,ry+27,15,sel?W():K(),BLACK_I,1);
        u.text(p.name,lx+86,ry+28,23,sel?K():W(),BLACK_I);
        std::string sub=std::string(p.district)+"  ·  "+p.desc;
        float ss=16.f; if(u.width(sub,ss,MEDIUM)>lw-34) ss*=(lw-34)/u.width(sub,ss,MEDIUM);
        u.text(sub,lx+18,ry+54,ss,sel?K(.85f):W(.72f),MEDIUM);

        std::string rtag;
        if(isGps) rtag="GPS ACTIVE";
        else if(locked) rtag="LOCKED";
        else if(isPub&&crew==p.param) rtag="YOUR GANG";
        else {
            float d=G.route(px,pz,pyaw,p.wx,p.wz).distance;
            char b[32]; if(d>=1000.f) snprintf(b,sizeof b,"%.1f KM",d/1000.f); else snprintf(b,sizeof b,"%.0f M",d);
            rtag=b;
        }
        if(rtag.size()) u.text(rtag,lx+lw-16,ry+28,18,sel?K():(isGps?GOLD():locked?RED():GREEN()),BLACK_I,2);
    }

    // Right Canvas: Full Connected Open-World (Neon Bay City 6x7 + Route 99 Highway + Bayview Village 3x3)
    const float mx=lx+lw+34, my=172, mw=u.W-M-mx, mh=u.H-my-122;
    u.box(mx,my,mw,mh,K(.76f),12);
    u.box(mx,my,mw,mh,CYAN(.36f),12,0,2);
    const CityMapRect MR=CityMapRect::fit(mx+32,my+54,mw-64,mh-106);

    // Southern Bay Water Strip spanning beneath Neon Bay City, Route 99 Highway & Bayview Village
    {
        float2 w0=MR.pt(-1040.f,-494.f), w1=MR.pt(2860.f,-560.f);
        u.box(w0.x,w0.y,w1.x-w0.x,std::max(14.f,w1.y-w0.y),rgb(0x0A2E4C,.85f),6);
        u.text("NEON BAY  —  COASTAL WATERFRONT",mx+mw*.5f,w0.y+(w1.y-w0.y)*.68f,15,CYAN(.55f),BOLD_I,1,3);
    }

    // 30 Shaded Neon Bay City Blocks tinted by District
    for(int row=0;row<CityGrid::NZ-1;row++) for(int col=0;col<CityGrid::NX-1;col++){
        float bx0,bx1,bz0,bz1; G.blockBounds(col,row,bx0,bx1,bz0,bz1,0.f);
        float2 tl=MR.pt(bx0,bz1), br=MR.pt(bx1,bz0);
        int dt=G.districtId((bx0+bx1)*.5f,(bz0+bz1)*.5f);
        float4 fill=(dt==2)?rgb(0x16384A,.78f):(dt==3)?rgb(0x3A1940,.72f):(dt==4)?rgb(0x2E2419,.72f):(dt==1)?rgb(0x282321,.74f):rgb(0x182534,.74f);
        u.box(tl.x,tl.y,std::max(4.f,br.x-tl.x),std::max(4.f,br.y-tl.y),fill,3);
        u.box(tl.x,tl.y,std::max(4.f,br.x-tl.x),std::max(4.f,br.y-tl.y),W(.08f),3,0,1.f);
    }

    // 4 Shaded Bayview Village Blocks (warm American countryside pine-green tint)
    for(int row=0;row<CityGrid::VZ-1;row++) for(int col=0;col<CityGrid::VX-1;col++){
        float bx0,bx1,bz0,bz1; G.villageBlockBounds(col,row,bx0,bx1,bz0,bz1,0.f);
        float2 tl=MR.pt(bx0,bz1), br=MR.pt(bx1,bz0);
        u.box(tl.x,tl.y,std::max(4.f,br.x-tl.x),std::max(4.f,br.y-tl.y),rgb(0x253B24,.80f),4);
        u.box(tl.x,tl.y,std::max(4.f,br.x-tl.x),std::max(4.f,br.y-tl.y),GOLD(.18f),4,0,1.2f);
    }

    // Neon Bay City: 6 East-West Avenues & 7 North-South Cross-Streets
    for(int row=0;row<CityGrid::NZ;row++){
        float2 a=MR.pt(G.xAt[0],G.zAt[row]), b=MR.pt(G.xAt[CityGrid::NX-1],G.zAt[row]);
        const bool major=(row==0||row==3||row==5);
        u.line({a,b},major?10.f:7.f,rgb(0,.55f));
        u.line({a,b},major?5.2f:3.5f,W(major?.88f:.68f));
        if(major) u.text(G.zName[row],a.x+8,a.y-7,12,W(.52f),BOLD_I,0,1);
    }
    for(int col=0;col<CityGrid::NX;col++){
        float2 a=MR.pt(G.xAt[col],G.zAt[0]), b=MR.pt(G.xAt[col],G.zAt[CityGrid::NZ-1]);
        const bool major=(col==0||col==3||col==6);
        u.line({a,b},major?10.f:7.f,rgb(0,.55f));
        u.line({a,b},major?5.2f:3.5f,W(major?.88f:.68f));
    }

    // Route 99 Coastal Highway linking Neon Bay City <-> Bayview Village!
    {
        float2 ha=MR.pt(CityGrid::HWY_X0,CityGrid::HWY_Z), hb=MR.pt(CityGrid::HWY_X1,CityGrid::HWY_Z);
        u.line({ha,hb},13.f,rgb(0,.60f));
        u.line({ha,hb},6.5f,CYAN(.92f));
        u.text("ROUTE 99 COASTAL HIGHWAY  (1.2 KM)",(ha.x+hb.x)*.5f,ha.y-14,14,CYAN(.92f),BLACK_I,1,1);
    }

    // Bayview Village (Map 2): 3 East-West & 3 North-South American village streets
    for(int row=0;row<CityGrid::VZ;row++){
        float2 a=MR.pt(G.vxAt[0],G.vzAt[row]), b=MR.pt(G.vxAt[CityGrid::VX-1],G.vzAt[row]);
        u.line({a,b},row==0?10.f:7.f,rgb(0,.55f));
        u.line({a,b},row==0?5.2f:3.6f,GOLD(row==0?.94f:.76f));
    }
    for(int col=0;col<CityGrid::VX;col++){
        float2 a=MR.pt(G.vxAt[col],G.vzAt[0]), b=MR.pt(G.vxAt[col],G.vzAt[CityGrid::VZ-1]);
        u.line({a,b},7.f,rgb(0,.55f));
        u.line({a,b},3.6f,GOLD(.76f));
    }

    // Region & District Watermark Labels
    {
        struct DLabel { const char* name; float wx, wz; bool hi; };
        const DLabel dl[7]={
            {"NEON BAY CITY (MAP 1)",   0.f,  790.f, true},
            {"DOWNTOWN CORE",         160.f,  260.f, false},
            {"NEON MARKET",          -320.f,  520.f, false},
            {"OLD TOWN",             -480.f, -120.f, false},
            {"PORT DOCKS",           -800.f,  240.f, false},
            {"BAYVIEW VILLAGE (MAP 2)",2460.f, 70.f, true},
            {"GAS · MOTEL · DINER",  2460.f, -160.f, false}
        };
        for(const auto& d:dl){
            float2 p=MR.pt(d.wx,d.wz);
            u.text(d.name,p.x,p.y,d.hi?19:15,d.hi?GOLD(.88f):W(.30f),BLACK_I,1,2);
        }
    }

    // Live 2D Dijkstra Shortest-Path GPS Route Preview to selected / active POI
    const int routeIdx=(mapSel>=0&&mapSel<int(PL.size()))?mapSel:gpsPoi;
    if(routeIdx>=0&&routeIdx<int(PL.size())){
        const CityPoi& tp=PL[size_t(routeIdx)];
        auto gr=G.route(px,pz,pyaw,tp.wx,tp.wz);
        if(gr.pts.size()>=2){
            std::vector<float2> rp; rp.reserve(gr.pts.size());
            for(const auto& q:gr.pts) rp.push_back(MR.pt(q.x,q.y));
            u.line(rp,14.f,rgb(tp.hex,.42f));
            u.line(rp,6.5f,GOLD(.98f));
        }
        char rbuf[96];
        if(gr.distance>=1000.f) snprintf(rbuf,sizeof rbuf,"GPS ROUTE: %s  ·  %.2f KM",tp.name,gr.distance/1000.f);
        else snprintf(rbuf,sizeof rbuf,"GPS ROUTE: %s  ·  %.0f M",tp.name,gr.distance);
        u.text(rbuf,mx+24,my+30,19,GOLD(.95f),BLACK_I);
        u.text(gr.nextCue,mx+mw-24,my+30,18,CYAN(.92f),BOLD_I,2);
    }

    // Draw all 8 clickable Shops, Biker Pubs & Mission Meetup icons at their real 2D street addresses
    for(int i=0;i<int(PL.size());i++){
        const CityPoi&p=PL[size_t(i)];
        float2 pos=MR.pt(p.wx,p.wz);
        const bool sel=(i==mapSel), isGps=(i==gpsPoi), isShop=(p.kind<=POI_SHOP_NEON);
        float sz=sel?15.f:isGps?13.f:10.5f;
        float rad=isShop?4.f:sz;
        if(over(pos.x-22,pos.y-22,44,44)){
            mapSel=i;
            if(click&&wipe<0){ Keys kk; kk.pressed={K_ENTER}; panelKeys(kk); return; }
        }
        if(sel||isGps) u.box(pos.x-sz-6,pos.y-sz-6,(sz+6)*2,(sz+6)*2,W(.92f),rad+6,0,2.5f);
        u.box(pos.x-sz-2,pos.y-sz-2,(sz+2)*2,(sz+2)*2,K(.92f),rad+2);
        u.box(pos.x-sz,pos.y-sz,sz*2,sz*2,rgb(p.hex,1),rad);
        const char* shortLbl=isShop?(p.kind==POI_SHOP_PAINT?"PAINT SHOP":p.kind==POI_SHOP_TUNE?"TUNING SHOP":"NEON SHOP"):p.name;
        if(sel||isGps){
            float lw2=u.width(shortLbl,18,BLACK_I)+20;
            u.box(pos.x-lw2/2,pos.y-sz-32,lw2,25,K(.90f),5);
            u.box(pos.x-lw2/2,pos.y-sz-32,lw2,25,rgb(p.hex,.95f),5,0,1.5f);
            u.text(shortLbl,pos.x,pos.y-sz-14,18,W(),BLACK_I,1);
        } else {
            u.text(shortLbl,pos.x,pos.y+sz+18,15,W(.82f),BOLD_I,1);
        }
    }

    // Live Roaming Gang Bikers on the Big Map
    if(inCity){
        for(int k=1;k<int(race.b.size());k++){
            if(race.b[k].state==AWAY||race.b[k].who==COP()) continue;
            float2 rp=MR.pt(race.b[k].x,race.b[k].z);
            u.box(rp.x-6.5f,rp.y-6.5f,13,13,K(.9f),6.5f);
            u.box(rp.x-5,rp.y-5,10,10,colourOf(race.b[k].who),5);
        }
    }

    // Live Player Position + Heading Arrow
    {
        float2 pos=MR.pt(px,pz);
        float2 tip=pos+simd_make_float2(sinf(pyaw),-cosf(pyaw))*24.f;
        u.line({pos,tip},4.5f,W(.96f));
        float pulse=12.f+2.5f*sinf(t*5.5f);
        u.box(pos.x-pulse-3,pos.y-pulse-3,(pulse+3)*2,(pulse+3)*2,W(.95f),pulse+3);
        u.box(pos.x-pulse,pos.y-pulse,pulse*2,pulse*2,CYAN(),pulse);
        u.text(inCity?"YOU":"START",pos.x,pos.y+pulse+21,18,CYAN(),BLACK_I,1);
    }

    // Legend strip bottom of map canvas
    {
        const float ly=my+mh-18; float lx2=mx+24;
        struct Leg { uint32_t hex; const char* lbl; bool sq; };
        const Leg legs[5]={{0x00E5FF,"PAINT & DEALER",true},{0x28F068,"TUNING SHOP",true},{0xFF28B8,"NEON SHOP",true},{0xFF8C1A,"BIKER PUBS (JOIN GANG)",false},{0xFFE030,"STORY MISSION",false}};
        for(int k=0;k<5;k++){
            u.box(lx2,ly-13,14,14,rgb(legs[k].hex,1),legs[k].sq?3:7);
            lx2+=20+u.text(legs[k].lbl,lx2+20,ly,16,W(.82f),BOLD_I)+22;
        }
    }

    hints(u,{{"ENTER",page==HOME?"SET GPS & RIDE":"SET GPS ROUTE"},{"UP DOWN","SELECT POI"},{"C","CLEAR GPS"},{"TAB","CLOSE"}},1);
}

// ================================================================ BIKER PUB INTERIOR OVERLAY (JOIN A GANG & UNLOCK SHOPS)
void Game::drawPub(UI&u){
    u.fade(0,0,u.W,u.H,K(.78f),K(.78f));
    const int cid=std::clamp(pubCrew,0,CREW_COUNT-1);
    const CrewSpec&c=crewList()[size_t(cid)];
    const auto&PL=cityPoiList();
    std::string pubName=std::string(c.name)+" PUB";
    for(auto&p:PL) if(p.kind==POI_PUB&&p.param==cid){ pubName=p.name; break; }

    const float w=980, h=640, x=u.W/2-w/2, y=u.H/2-h/2;
    u.box(x,y,w,h,K(.96f),14);
    u.box(x,y,w,12,rgb(c.hex,1),4);
    u.box(x,y,w,h,rgb(c.hex,.85f),14,0,3);

    u.text("BIKER GANG PUB  ·  "+std::string(c.district),x+46,y+58,22,rgb(c.hex,1),BOLD_I,0,3);
    u.text(pubName,x+46,y+126,64,W(),BLACK_I);
    u.text("HEADQUARTERS OF  "+std::string(c.name)+"   ·   LEADER: "+c.leader,x+46,y+168,26,CYAN(.92f),BOLD_I);
    u.text("\""+std::string(c.motto)+"\"",x+46,y+210,24,W(.80f),MEDIUM_I);

    // Gang Perk & Rank Info Boxes
    u.box(x+46,y+244,w-92,106,W(.06f),8);
    u.box(x+46,y+244,8,106,GREEN(),2);
    u.text("GANG PASSIVE PERK",x+74,y+278,19,W(.58f),BOLD,0,2);
    u.text(c.perk,x+74,y+318,32,GREEN(.95f),BLACK_I);

    const float rep=crewRep(cid);
    u.box(x+46,y+370,w-92,92,W(.05f),8);
    u.text("YOUR STANDING",x+74,y+402,19,W(.58f),BOLD,0,2);
    u.text(std::string(crewRankName(rep))+"   ("+std::to_string(int(rep))+" CREW REP)",x+74,y+440,30,rgb(c.hex,1),BLACK_I);

    const bool needM1=(crew<0&&missionsDoneCount()<1&&demo==ME&&!wait);
    const bool already=(crew==cid);
    std::string note=needM1?"COMPLETE STORY MISSION 1 (PROLOGUE) FIRST TO PROVE YOURSELF!":already?"YOU ALREADY RIDE FOR THIS GANG — ALL 3 CITY SHOPS ARE UNLOCKED!":(crew<0?"JOINING UNLOCKS ALL 3 CITY SHOPS (PAINT, TUNING & NEON) + $1,500 BONUS!":"SWITCH ALLEGIANCE TO THIS GANG AND ACTIVATE THEIR PERK");
    u.text(note,u.W/2,y+504,22,needM1?RED():GOLD(),BOLD_I,1);

    // Action Buttons
    const float bw=410, bh=66, by=y+h-96;
    const float bx1=u.W/2-bw-16, bx2=u.W/2+16;
    bool ov1=over(bx1,by,bw,bh);
    bool ov2=over(bx2,by,bw,bh);
    if(ov1&&click){ click=false; joinCrew(cid); }
    if(ov2&&click){ click=false; panel=NOTHING; sound.play(Sound::CLICK); }
    u.box(bx1,by,bw,bh,needM1?W(.12f):rgb(c.hex,ov1?1.f:.90f),8,0,0,-.10f);
    u.text(already?"KEEP RIDING FOR GANG":("JOIN "+std::string(c.name)),bx1+bw/2,by+44,26,needM1?W(.45f):K(),BLACK_I,1);
    u.box(bx2,by,bw,bh,ov2?CYAN():W(.12f),8,0,0,-.10f);
    u.text("BACK TO STREET",bx2+bw/2,by+44,26,ov2?K():W(.90f),BLACK_I,1);

    hints(u,{{"ENTER","JOIN GANG"},{"ESC","BACK TO STREET"}},1);
}

// ================================================================ TOP BAR & CAREER PANELS (CREWS, MISSIONS, SETTINGS, STATS)
void Game::drawBar(UI&u,float in){
    static const char*const N[9]={"ROAM","CIRCUIT","SPRINT","DRAG","OUTRUN","MISSIONS","CREWS","STATS","SETTINGS"};
    const float s=22, h=46, y=38; float x=u.W-96;
    for(int i=8;i>=0;i--){
        const float w=u.width(N[i],s,BOLD_I,1)+26; x-=w;
        const bool on=(i<MODE_COUNT&&i==gameMode), at=top&&nav==i&&!panel, mouse_=!panel&&over(x,y,w,h);
        if(mouse_&&click) menuBar(i);
        u.box(x,y,w,h,on?CYAN(.95f*in):K((mouse_||at?.82f:.58f)*in),7,0,0,-.12f);
        if(at||mouse_) u.box(x-3,y-3,w+6,h+6,W(.95f*in),9,0,3,-.12f);
        else if(!on) u.box(x,y,w,h,W(.16f*in),7,0,1.5f,-.12f);
        u.text(N[i],x+w/2,y+31,s,on?K(in):W((at||mouse_?1:.84f)*in),BOLD_I,1,1);
        x-=(i==5)?24:8;
    }
}

void Game::drawCrews(UI&u){
    const float M=96, W2=u.W-2*M; u.fade(0,0,u.W,u.H,K(.92f),K(.92f));
    title(u,M-14,34,400); u.box(M,34+116,70,6,CYAN(),0,0,0,-.5f); u.text("BIKER CREWS & GANGS",M+86,34+126,27,W(.88f),BOLD_I,0,5);
    u.text("RIDE TO A GANG'S BIKER PUB IN NEON BAY CITY TO JOIN & UNLOCK SHOPS",u.W-M,126,22,CYAN(.88f),SEMI,2);
    const auto&CL=crewList(); const auto&PL=cityPoiList();
    const float gap=24, cw=(W2-3*gap)/4, ch=640, y0=220;
    for(int i=0;i<CREW_COUNT;i++){
        const CrewSpec&c=CL[size_t(i)]; const float x=M+i*(cw+gap);
        const bool sel=i==row, active=i==crew, ov=over(x,y0,cw,ch);
        std::string pubName="BIKER PUB";
        for(auto&p:PL) if(p.kind==POI_PUB&&p.param==i){ pubName=p.name; break; }
        if(ov&&click){ row=i; Keys kk; kk.pressed={K_ENTER}; panelKeys(kk); return; }
        u.box(x,y0,cw,ch,K(.86f),10); u.box(x,y0,cw,14,rgb(c.hex,1),4);
        u.box(x,y0,cw,ch,sel?rgb(c.hex,1):W(.18f),10,0,sel?4:1.5f);
        if(active){ u.box(x+cw-124,y0+28,104,34,rgb(c.hex,.95f),5,0,0,-.12f); u.text("ACTIVE",x+cw-72,y0+53,22,K(),BLACK_I,1); }
        auto fit=[&](const std::string& s,float sz,Font fn){ float w=u.width(s,sz,fn); return w>cw-44?sz*(cw-44)/w:sz; };
        u.text(c.name,x+22,y0+104,fit(c.name,32,BLACK_I),W(),BLACK_I);
        std::string mot="\""+std::string(c.motto)+"\"";
        u.text(mot,x+22,y0+142,fit(mot,20,MEDIUM_I),rgb(c.hex,.95f),MEDIUM_I);
        u.text("BIKER PUB",x+22,y0+204,18,W(.55f),BOLD,0,1.5f); u.text(pubName+" ("+c.district+")",x+22,y0+236,fit(pubName+" ("+c.district+")",23,BOLD_I),W(.94f),BOLD_I);
        u.text("CREW LEADER",x+22,y0+286,18,W(.55f),BOLD,0,1.5f); u.text(c.leader,x+22,y0+318,26,W(.94f),BOLD_I);
        u.text("CREW PERK",x+22,y0+370,18,W(.55f),BOLD,0,1.5f); u.text(c.perk,x+22,y0+402,fit(c.perk,20,BOLD),GREEN(.95f),BOLD);
        const float rep=crewRep(i);
        u.text("YOUR RANK",x+24,y0+468,18,W(.55f),BOLD,0,1.5f); u.text(crewRankName(rep),x+24,y0+508,38,rgb(c.hex,1),BLACK_I);
        u.text(std::to_string(int(rep))+" CREW REP",x+24,y0+544,22,W(.75f),SEMI);
        u.box(x+24,y0+ch-72,cw-48,48,sel?rgb(c.hex,1):W(.12f),6,0,0,-.10f);
        u.text(active?"GPS TO PUB (ACTIVE)":"SET GPS TO PUB >",x+cw/2,y0+ch-39,23,sel?K():W(),BLACK_I,1);
    }
    hints(u,{{"ENTER","SET GPS TO BIKER PUB"},{"< >","SELECT"},{"ESC","BACK"}},1);
}

void Game::drawMissions(UI&u){
    const float M=96, W2=u.W-2*M; u.fade(0,0,u.W,u.H,K(.93f),K(.93f));
    title(u,M-14,34,400); u.box(M,34+116,70,6,CYAN(),0,0,0,-.5f); u.text("UNDERGROUND MISSIONS",M+86,34+126,27,W(.88f),BOLD_I,0,5);
    const auto&ML=missionList(); int doneN=0; for(int i=0;i<int(ML.size());i++) if(missionDone(i)) doneN++;
    u.text(std::to_string(doneN)+" / "+std::to_string(ML.size())+" COMPLETED  ·  "+moneyText(cash()),u.W-M,126,28,GREEN(),BLACK_I,2);
    const float y0=206, st=82, h=72;
    for(int v=0;v<8&&missionScroll+v<int(ML.size());v++){
        const int i=missionScroll+v; const MissionSpec&m=ML[size_t(i)];
        const float y=y0+v*st; const bool on=i==row, done=missionDone(i), ov=over(M,y,W2,h);
        if(ov&&click){ row=i; launchMission(i); return; }
        const CrewSpec&cr=crewList()[size_t(m.crew)];
        u.box(M,y,W2,h,on?CYAN(.90f):K(.68f),6,0,0,-.08f);
        u.box(M,y,10,h,rgb(cr.hex,1),2);
        if(!on) u.box(M,y,W2,h,W(.14f),6,0,1.5f,-.08f);
        u.text(std::to_string(i+1)+".  "+m.title+(done?"   [DONE]":""),M+28,y+32,28,on?K():(done?GREEN():W()),BLACK_I);
        u.text(std::string(m.brief),M+28,y+58,20,on?K(.85f):W(.70f),MEDIUM);
        u.text(std::string(modeName(m.mode))+"  ·  "+todName(m.tod)+"  ·  "+cr.name,M+W2-310,y+34,22,on?K():CYAN(),BOLD_I,2);
        u.text(moneyText(m.cash)+"   +"+std::to_string(m.rep)+" REP",M+W2-24,y+46,28,on?K():GOLD(),BLACK_I,2);
    }
    hints(u,{{"ENTER","LAUNCH MISSION"},{"UP DOWN","SCROLL (16 MISSIONS)"},{"ESC","BACK"}},1);
}

void Game::drawSettings(UI&u){
    const float M=96, w=std::min(960.f,u.W*.54f); u.fade(0,0,u.W*.74f,u.H,K(.96f),K(0)); u.fade(0,u.H-190,u.W,190,K(0),K(.80f),true);
    title(u,M-14,26,380); u.box(M,136,70,5,CYAN(),0,0,0,-.5f); u.text("SETTINGS & GEARBOX",M+86,145,25,W(.88f),MEDIUM_I,0,5);
    const auto L=options(); const float y0=176, st=68, h=59;
    for(int i=0;i<int(L.size());i++){
        const float y=y0+i*st; if(!typing&&over(M,y,w,h)){ if(click){ row=i; change(i,1); } } const bool on=i==row, write=on&&typing;
        u.box(M,y,w,h,on?CYAN():K(.62f),6,0,0,-.10f); if(!on) u.box(M,y,w,h,W(.12f),6,0,1.5f,-.10f);
        u.text(L[size_t(i)].name,M+28,y+28,25,on?K():W(.90f),BOLD_I,0,1); u.text(L[size_t(i)].note,M+28,y+50,18,on?K(.85f):W(.66f),MEDIUM);
        if(!write) u.text((i>1&&i<10&&on?"<  ":"")+L[size_t(i)].value+(i>1&&i<10&&on?"  >":""),M+w-28,y+40,26,on?K():(i==10?GREEN():W(.92f)),BOLD_I,2,1);
        else { const std::string&d=draft; const float tw=std::max(60.f,u.width(d,34,BOLD_I,1)), x=M+w-40-tw; u.box(x-16,y+7,tw+36,h-14,K(.55f),5); u.text(d,x,y+42,34,W(),BOLD_I,0,1); const float cx=x+u.width(d.substr(0,size_t(caret)),34,BOLD_I,1)+(caret?1:0); if(sinf(t*7)>-.35f) u.box(cx,y+12,4,h-24,W(),1); }
    }
    if(typing) hints(u,{{"ENTER","DONE"},{"UP DOWN","LETTER"},{"< >","MOVE"},{"BACKSPACE","DELETE"},{"ESC","CANCEL"}},1); else hints(u,{{"ENTER",row<2?"WRITE":"CHANGE"},{"UP DOWN","CHOOSE"},{"ESC","BACK"}},1);
}

void Game::drawStats(UI&u){
    auto g=[&](const char*k){ return save.get(std::string("st_")+k); }; auto num=[](float v,const char*f="%.0f"){ char b[40]; snprintf(b,sizeof b,f,v); return std::string(b); };
    const float M=96, W2=u.W-2*M; u.fade(0,0,u.W,u.H,K(.92f),K(.92f));
    title(u,M-14,34,400); u.box(M,34+118,70,6,CYAN(),0,0,0,-.5f); u.text("UNDERGROUND PROFILE",M+86,34+128,27,W(.84f),MEDIUM_I,0,6);
    const std::string crewLine=(crew>=0&&crew<CREW_COUNT)?(std::string(crewList()[size_t(crew)].name)+"  ·  "+crewRankName(crewRep(crew))):"SOLO RIDER  ·  NO GANG YET";
    u.text(myName,u.W-M,112,72,W(),BLACK_I,2); u.text(crewLine,u.W-M,152,26,CYAN(),BOLD_I,2,2);
    const float races=g("races"), ended=g("ended"), sec=g("s"), m=g("m");
    struct Big{ const char*n; std::string v; bool hi; };
    const Big B[6]={{"CASH",moneyText(cash()),true},{"TOTAL REP",std::to_string(totalRep()),false},{"WINS",num(g("p1")),false},{"OUTRUNS WON",num(g("outruns")),false},{"NEAR MISSES",num(g("nearmiss")),false},{"TOP SPEED",num(g("top"))+" KM/H",false}};
    const float gap=18, cw=(W2-5*gap)/6;
    for(int i=0;i<6;i++){ const float x=M+i*(cw+gap); u.box(x,206,cw,150,B[i].hi?CYAN(.92f):W(.08f),8); float s=58; const float w=u.width(B[i].v,s,BLACK_I); if(w>cw-30) s*=(cw-30)/w; u.text(B[i].v,x+cw/2,290,s,B[i].hi?K():W(),BLACK_I,1); u.text(B[i].n,x+cw/2,334,21,B[i].hi?K(.85f):W(.62f),BOLD,1,1.5f); }
    char hm[32]; snprintf(hm,sizeof hm,"%d:%02d H",int(sec/3600),int(sec/60)%60);
    int doneM=missionsDoneCount();
    struct Line{ const char*n; std::string v; };
    const Line L[2][7]={
        {{"RACES STARTED",num(races)},{"RACES FINISHED",num(ended)},{"MISSIONS DONE",std::to_string(doneM)+" / "+std::to_string(missionList().size())},{"PERFECT SHIFTS",num(g("pshifts"))},{"NEAR MISSES",num(g("nearmiss"))},{"OUTRUN WINS",num(g("outruns"))},{"BUSTED",num(g("busted"))}},
        {{"DISTANCE",num(m/1000,"%.1f")+" KM"},{"FREE ROAM DIST",num(g("free_m")/1000,"%.1f")+" KM"},{"TIME RIDING",hm},{"AVG SPEED",sec>1?num(m/sec*3.6f)+" KM/H":"-"},{"NOS BOOSTS",num(g("boosts"))},{"CRASHES",num(g("falls"))},{"TRAFFIC HITS",num(g("cars"))}}
    };
    const float lw=(W2-60)/2; for(int c=0;c<2;c++) for(int i=0;i<7;i++){ const float x=M+c*(lw+60), y=396+i*52; u.box(x,y,lw,44,W(i&1?.035f:.075f),4); u.text(L[c][i].n,x+20,y+32,25,W(.74f),SEMI,0,.5f); u.text(L[c][i].v,x+lw-20,y+33,28,W(),BOLD_I,2); }
    const auto&T=trackList(); const float bw=(W2-3*gap)/4; for(int i=0;i<4&&i<int(T.size());i++){ const float x=M+i*(bw+gap), y=822; u.box(x,y,bw,104,W(.06f),8); u.text(T[size_t(i)].name,x+22,y+38,24,W(.72f),BOLD_I); u.text(clockText(save.get("best_"+T[size_t(i)].id)),x+22,y+84,40,W(),BLACK_I); u.text("BEST LAP",x+bw-22,y+80,19,W(.45f),BOLD,2,1); }
    hints(u,{{"ESC","BACK"}},1);
}

void Game::drawLeave(UI&u){
    u.fade(0,0,u.W,u.H,K(.66f),K(.66f)); const float w=760,h=300,x=u.W/2-w/2,y=u.H/2-h/2; u.box(x,y,w,h,K(.96f),12); u.box(x,y,w,h,W(.20f),12,0,2); u.box(x,y,w,8,CYAN(),4); u.text("QUIT UNDERGROUND MOTO?",u.W/2,y+92,52,W(),BLACK_I,1); u.text("Your cash, garage tuning, crew rank and missions are saved.",u.W/2,y+136,24,W(.75f),SEMI,1);
    for(int i=0;i<2;i++){ const float bw=310, bx=u.W/2+(i?12:-12-bw), by=y+184; if(over(bx,by,bw,76)){ row=i; if(click){ if(i){ close(); quit=true; } else { panel=NOTHING; click=false; } } } const bool on=row==i; u.box(bx,by,bw,76,on?CYAN():W(.10f),7,0,0,-.10f); u.text(i?"QUIT":"STAY",bx+bw/2,by+53,38,on?K():W(.8f),BLACK_I,1); }
}

void Game::drawTv(UI&u){
    const float bar=74, gone=tv.left(), w=gone<.20f?.5f*(1-gone/.20f):tvT<.26f?.5f+.5f*tvT/.26f:-1;
    if(tvFull){ const Take&q=tv.takes[tv.k]; u.box(0,0,u.W,bar,K(),0); u.box(0,u.H-bar,u.W,bar,K(),0); const float a=smooth01((tvT-.25f)/.3f), x=96; u.box(x,bar+34,206,50,CYAN(.95f),6,0,0,-.16f); if(sinf(t*6)>-.4f) u.box(x+22,bar+52,15,15,K(),8); u.text("REPLAY",x+52,bar+72,33,K(),BLACK_I);
        const float y=u.H-bar-46, s=64; u.fade(0,u.H-bar-230,u.W,230,K(0),K(.62f*a),true); u.box(x-(1-a)*60,y-52,12,62,CYAN(a),0,0,0,-.16f); u.text(q.m.text,x+34-(1-a)*60,y,s,W(a),BLACK_I); char c[48]; int m=int(q.m.clock/60); snprintf(c,sizeof c,"%d:%02d",m,int(q.m.clock)%60); if(q.m.kind!=GO) u.text(c,u.W-x,y,44,W(.85f*a),BOLD_I,2);
        u.text(PAD?PAD>1?"CIRCLE  RESULT":"B  RESULT":"ESC  RESULT",x,u.H-26,24,W(.7f),SEMI_I,0,2); u.text(std::to_string(tv.k+1)+" / "+std::to_string(tv.takes.size()),u.W-x,u.H-26,24,W(.7f),SEMI_I,2,2); }
    if(w>=0){ const float L=u.W*1.35f, e=smooth01(w)*2-1; for(int i=0;i<2;i++) u.box((e*1.25f+(i?0:(w<.5f?.07f:-.07f)))*(u.W*1.1f)-L/2+u.W/2,-20,L,u.H+40,i?K():CYAN(),0,0,0,-.28f); }
}

void Game::drawResult(UI&u){
    if(onTv()) drawTv(u); if(tvFull) return;
    float in=smooth01((pageT-.4f)/.6f), x=120-(1-in)*80; auto&T=R.w->trk; const Body&b=race.b[0]; u.fade(0,0,u.W*.76f,u.H,K(.90f*in),K(0)); if(in<=0) return; const int n=field(); bool bust=race.busted;
    u.text(T.def.name+"  ·  "+modeName(race.mode)+"  ·  "+todName(tod),x,140,34,CYAN(in),BOLD_I,0,2);
    if(bust){ bool f=sinf(t*15)>0; u.box(x,172,26,110,f?BLUE(in):BLUE(.25f*in),4,0,0,-.16f); u.text("BUSTED",x+48,268,128,W(in),BLACK_I); u.text("Caught by patrol after "+clockText(bustAt),x+4,324,32,W(.85f*in),SEMI); }
    else {
        std::string p=std::to_string(b.place); float w=u.text(p,x-6,292,188,b.place<=3?CYAN(in):W(in),BLACK_I,0,-3);
        u.text(TH[std::clamp(b.place,1,8)],x+w+4,218,68,b.place<=3?CYAN(in):W(in),BLACK_I);
        std::string headline=lastMissionWon?"MISSION COMPLETE!":(race.mode==MODE_OUTRUN?(race.outrunResult==1?"OUTRUN VICTORY":"OUTRUN LOST"):(b.place==1?"STREET VICTORY":b.place<=3?"PODIUM FINISH":"FINISHED"));
        u.text(headline,x+w+116,288,78,W(in),BLACK_I);
    }
    // Cash & REP Payout Box
    if(lastCashGain>0||lastRepGain>0){
        u.box(x,326,860,64,K(.78f*in),6,0,0,-.10f); u.box(x,326,8,64,GREEN(in),2);
        u.text("+"+moneyText(lastCashGain)+"   CASH",x+28,370,34,GREEN(in),BLACK_I);
        u.text("+"+std::to_string(lastRepGain)+"   REP",x+310,370,34,GOLD(in),BLACK_I);
        if(lastRankUp.size()) u.text("RANK UP: "+lastRankUp,x+840,368,26,CYAN(in),BLACK_I,2);
        else u.text("NEAR MISSES: "+std::to_string(race.nearMisses)+"  ·  PERFECT SHIFTS: "+std::to_string(race.perfectShifts),x+840,368,22,W(.80f*in),SEMI,2);
    }
    std::vector<int> o; for(int i=0;i<n;i++) o.push_back(i); std::sort(o.begin(),o.end(),[&](int a,int b){ return race.b[a].place<race.b[b].place; });
    float y=444, first=race.b[o[0]].done; u.text("TIME",x+620,y-30,20,W(.5f*in),BOLD,2,2); u.text("CREW",x+836,y-30,20,W(.5f*in),BOLD,2,2);
    for(int k=0;k<int(o.size());k++){
        int i=o[k]; const Body&q=race.b[i]; float a=in*smooth01((pageT-.7f-.07f*k)/.35f), xx=x-(1-smooth01((pageT-.7f-.07f*k)/.35f))*50;
        u.box(xx,y-14,860,48,!i?CYAN(.92f*a):W(.08f*a),5,0,0,-.12f);
        u.text(std::to_string(k+1),xx+48,y+22,32,!i?K(a):W(a),BLACK_I,2);
        u.box(xx+68,y-3,10,28,i?colourOf(q.who,a):K(a),2,0,0,-.2f);
        u.text(riderList()[size_t(q.who)].name,xx+96,y+22,32,!i?K(a):W(a),BOLD_I);
        char s[32]; std::string tm=!i&&bust?"BUSTED":q.done<=0?"RACING":clockText(q.done); if(k&&q.done>0&&first>0){ snprintf(s,sizeof s,"+%.2f",q.done-first); tm=s; }
        u.text(tm,xx+620,y+22,q.done>0?30:24,!i?K(a):W(a*(q.done>0?1:.55f)),BOLD_I,2);
        int cid=(i==0)?crew:riderList()[size_t(q.who)].crew;
        if(cid>=0&&cid<CREW_COUNT) u.text(crewList()[size_t(cid)].name,xx+840,y+21,21,!i?K(.85f*a):W(.72f*a),BOLD_I,2);
        y+=56;
    }
    float rx=u.W-110, ry=196; if(lapList.size()&&!bust){ float bst=1e9f; for(float l:lapList) bst=std::min(bst,l); u.fade(u.W-560,0,560,150+90*float(lapList.size()+2),K(0),K(.45f*in)); u.text("YOUR LAPS",rx,ry-50,28,W(.6f*in),BOLD,2,2); for(size_t i=0;i<lapList.size();i++){ bool top=lapList[i]==bst; u.text(std::to_string(i+1),rx-300,ry+14,34,W(.6f*in),BOLD_I); u.text(clockText(lapList[i]),rx,ry+16,56,top?CYAN(in):W(in),BLACK_I,2); ry+=70; } u.text("BEST EVER",rx-300,ry+16,26,W(.6f*in),BOLD); u.text(clockText(best0),rx,ry+18,40,record?CYAN(in):W(in),BLACK_I,2); }
    motto(u,x,in);
    if(tv.state==2) hints(u,{{"ENTER","RACE AGAIN"},{"V","REPLAY"},{"ESC","HOME"}},in);
    else hints(u,{{"ENTER","RACE AGAIN"},{"ESC","HOME"}},in);
}

void Game::drawWipe(UI&u){ if(wipe<0) return; float w=u.W*1.5f, e=smooth01(wipe)*2-1; for(int i=0;i<2;i++){ float x=(e*1.25f+(i?-.0f:(wipe<.5f?.10f:-.10f)))*(u.W*1.15f)-w/2+u.W/2; u.box(x,-20,w,u.H+40,i?K():CYAN(),0,0,0,-.28f); } }
