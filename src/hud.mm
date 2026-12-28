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
    if(is("DOWN")) return ps?"L2":"LT"; if(is("SPACE")) return ps?"#s":"X"; if(is("X")) return ps?"#o":"B";
    if(is("N")) return ps?"#x":"A"; if(is("C")||is("V")) return ps?"#t":"Y"; if(is("R")) return PAD==3?"CREATE":ps?"SHARE":"VIEW";
    if(is("Q/E")) return ps?"L1/R1":"LB/RB"; if(is("TAB")) return ps?"#s":"X"; return k;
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
    if(plain) {} else if(page==HOME) drawHome(u); else if(page==SHED) drawShed(u); else { if(page==RIDE) drawHud(u); if(page==PAUSED) drawPause(u); if(page==RESULT) drawResult(u); } if(!plain) drawToast(u); drawWipe(u);
    View v; v.race=&seen(); v.looks=page==SHED?&shedLooks:&looks; v.bare=page==SHED; v.who=page==SHED?bike:0; v.sprites=&glow; v.lights=&lamps; v.cam=shot; v.eyes=ours()&&shown==EYES; v.t=t; v.rain=show.rain; v.cut=cut; v.black=page==HOME?dim:0; v.blur=page==PAUSED?.85f:page==RESULT&&!onTv()?.45f*smooth01((pageT-.3f)*1.5f):0; cut=false; R.render(v,out,cb);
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
static void trackLine(UI&u,int i,float cx,float cy,float r,float4 c,float w,float mark=-1){ auto&s=shapeOf(i); std::vector<float2> p; for(auto&q:s.p) p.push_back(simd_make_float2(cx+q.x*r,cy-q.y*r)); u.line(p,w+7,rgb(0,.35f),true); u.line(p,w,c,true); float2 a=p[0],b=p[1],d=simd_normalize(b-a),n=simd_make_float2(-d.y,d.x); u.line({a-n*13,a+n*13},6,W()); if(mark>=0){ float2 m=p[int(mark*p.size())%p.size()]; u.box(m.x-11,m.y-11,22,22,CYAN(),11); u.box(m.x-11,m.y-11,22,22,W(),11,0,3); } }

// ================================================================ FM Radio Tuner Widget
void Game::drawRadio(UI&u,float x,float y,float a,bool compact){
    if(a<=0) return;
    const RadioStation&st=radioList()[size_t(radioIdx)];
    const bool playing=(radioIdx!=RADIO_OFF_IDX()&&sound.musicOn>.5f);
    const std::string track=playing?songName(st.songId):"SILENT";
    if(compact){
        std::string txt=std::string(st.freq)+"  "+st.name;
        float w=u.width(txt,22,BOLD_I)+58; float x0=x-w/2;
        u.box(x0-12,y-28,w+24,38,K(.58f*a),6,0,0,-.12f);
        float b=sound.beat;
        for(int i=0;i<4;i++){ float h=playing?(4+14*fabsf(sinf(3.1416f*(b*.5f+i*.37f)))):3; u.box(x0+i*7,y-h,5,h,CYAN(a),1); }
        u.text(txt,x0+36,y-2,22,W(.92f*a),BOLD_I);
        return;
    }
    std::string line1=std::string(st.freq)+"   "+st.name;
    std::string line2=playing?(track+"  ·  "+st.genre):"PRESS Q / E TO TUNE FM RADIO";
    float w=std::max(u.width(line1,28,BLACK_I),u.width(line2,20,SEMI))+96;
    float bx=x-w/2, by=y-56;
    u.box(bx,by,w,74,K(.82f*a),8,0,0,-.12f);
    u.box(bx,by,w,74,CYAN(.55f*a),8,0,2,-.12f);
    float b=sound.beat;
    for(int i=0;i<4;i++){ float h=playing?(6+24*fabsf(sinf(3.1416f*(b*.5f+i*.37f)))):4; u.box(bx+20+i*9,by+50-h,6,h,CYAN(a),1); }
    u.text(line1,bx+68,by+34,28,W(a),BLACK_I,0,1);
    u.text(line2,bx+68,by+58,20,CYAN(.90f*a),SEMI);
}

// ================================================================ HOME SCREEN (Clean NFSU2 Vertical Main Menu — Zero Overlap)
void Game::drawHome(UI&u){
    if(panel==SETTINGS){ drawSettings(u); return; } if(panel==STATS){ drawStats(u); return; }
    if(panel==CREWS){ drawCrews(u); return; } if(panel==MISSIONS){ drawMissions(u); return; }
    const float in=smooth01(pageT/.6f), sl=(1-in)*-60, M=72;
    u.fade(0,0,u.W*.52f,u.H,K(.92f*in),K(0)); u.fade(0,u.H*.58f,u.W,u.H*.42f,K(0),K(.92f*in),true); u.fade(u.W-580,0,580,u.H*.74f,K(0),K(.68f*in));

    // ---- Top Header: Logo (Left) + Career Strip & FM Radio (Right)
    title(u,M-14+sl,26,400,in);
    const CrewSpec&cr=crewList()[size_t(crew)];
    {
        float rx=u.W-M, ry=32, rh=42;
        std::string ctxt=std::string(cr.name)+"  ·  "+crewRankName(crewRep(crew));
        float cw=u.width(ctxt,21,BLACK_I)+32; rx-=cw;
        u.box(rx,ry,cw,rh,rgb(cr.hex,.88f*in),6,0,0,-.12f); u.text(ctxt,rx+cw/2,ry+29,21,W(in),BLACK_I,1); rx-=12;
        std::string rtxt=std::to_string(totalRep())+" REP";
        float rw=u.width(rtxt,24,BLACK_I)+28; rx-=rw;
        u.box(rx,ry,rw,rh,K(.78f*in),6,0,0,-.12f); u.text(rtxt,rx+rw/2,ry+30,24,GOLD(in),BLACK_I,1); rx-=12;
        std::string mtxt=moneyText(cash());
        float mw=u.width(mtxt,26,BLACK_I)+32; rx-=mw;
        u.box(rx,ry,mw,rh,K(.78f*in),6,0,0,-.12f); u.text(mtxt,rx+mw/2,ry+31,26,GREEN(in),BLACK_I,1);

        // Live FM Radio pill right below career strip (click to switch station!)
        const RadioStation&rs=radioList()[size_t(radioIdx)];
        std::string radTxt=std::string(rs.freq)+"  "+rs.name+"   [Q/E]";
        float radW=u.width(radTxt,20,BOLD_I)+56, radX=u.W-M-radW, radY=84;
        bool radOv=!panel&&over(radX,radY,radW,38);
        if(radOv&&click) setRadio(radioIdx+1,true);
        u.box(radX,radY,radW,38,K((radOv?.88f:.66f)*in),6,0,0,-.12f);
        u.box(radX,radY,radW,38,CYAN((radOv?.75f:.25f)*in),6,0,1.5f,-.12f);
        const bool playing=(radioIdx!=RADIO_OFF_IDX()&&sound.musicOn>.5f);
        for(int i=0;i<4;i++){ float h=playing?(4+14*fabsf(sinf(3.1416f*(sound.beat*.5f+i*.37f)))):3; u.box(radX+14+i*6,radY+29-h,4,h,CYAN(in),1); }
        u.text(radTxt,radX+46,radY+26,20,W(.92f*in),BOLD_I);
    }

    // ---- Left Column: Clean 8-Row NFSU2 Main Menu (y = 166 .. 706)
    int doneM=0; for(int i=0;i<int(missionList().size());i++) if(missionDone(i)) doneM++;
    const int ownIdx=ownsBike(bike)?bike:(ownsBike(lastOwnedBike)?lastOwnedBike:0);
    const std::string bikeNm=bikeList()[size_t(ownIdx)].name;
    struct MRow { const char* label; std::string val; bool arrows; };
    const MRow rows[8]={
        {"PLAY  —  RIDE NOW", bikeNm+"  ·  "+modeName(gameMode), false},
        {"GAME MODE",         modeName(gameMode), true},
        {"TIME OF DAY",       todName(tod), true},
        {"GARAGE & TUNING",   bikeNm, false},
        {"MISSIONS",          std::to_string(doneM)+" / "+std::to_string(missionList().size()), false},
        {"BIKER CREWS",       cr.name, false},
        {"PROFILE & STATS",   "CAREER", false},
        {"SETTINGS",          "OPTIONS", false}
    };
    const float mx=M+sl, mw=520;
    for(int i=0;i<8;i++){
        const float rh=(i==0)?70.f:56.f;
        const float ry=(i==0)?166.f:(248.f+(i-1)*65.f);
        bool ov=!panel&&over(mx,ry,mw,rh);
        if(ov){ if(homeRow!=i){ homeRow=i; } if(click&&wipe<0) homeAction(i,0); }
        const bool sel=(homeRow==i);
        if(i==0){
            // Primary Hero CTA button: launches straight into the city!
            float4 bg=sel?CYAN(.96f*in):rgb(0x00A8CC,.82f*in);
            u.box(mx,ry,mw,rh,bg,8,0,0,-.12f);
            if(sel) u.box(mx-3,ry-3,mw+6,rh+6,W(.92f*in),10,0,3,-.12f);
            u.text(rows[0].label,mx+24,ry+37,32,K(in),BLACK_I,0,1);
            u.text(rows[0].val,mx+24,ry+59,19,K(.80f*in),BOLD_I);
            u.text(">",mx+mw-24,ry+47,38,K(in),BLACK_I,2);
        } else {
            float4 bg=sel?CYAN(.92f*in):K((ov?.82f:.66f)*in);
            u.box(mx,ry,mw,rh,bg,7,0,0,-.10f);
            if(!sel) u.box(mx,ry,mw,rh,W(.14f*in),7,0,1.5f,-.10f);
            u.text(rows[i].label,mx+22,ry+38,25,sel?K(in):W(.92f*in),BLACK_I);
            std::string rv=rows[i].arrows?("<  "+rows[i].val+"  >"):rows[i].val;
            u.text(rv,mx+mw-22,ry+37,22,sel?K(.90f*in):CYAN(.92f*in),BOLD_I,2);
        }
    }

    // ---- Right Showcase Panel (x = u.W - M - 470 .. u.W - M, leaves center 3D view completely clear!)
    auto&L=trackList(); auto&d=L[size_t(pick)]; auto&s=shapeOf(pick);
    const float pw=470, px=u.W-M-pw;
    // Map silhouette
    trackLine(u,pick,px+pw-130,264,92,W(in),5.5f,race.b.empty()||loaded!=pick?-1:race.b[0].s/R.w->trk.len);
    // Selected region & mode card (y = 390 .. 562)
    {
        const float cy=390, ch=172;
        u.box(px,cy,pw,ch,K(.72f*in),8,0,0,-.08f);
        u.box(px,cy,pw,ch,W(.14f*in),8,0,1.5f,-.08f);
        u.box(px,cy,6,ch,CYAN(in),2);
        u.text(upper(d.place)+"  ·  "+todName(tod),px+22,cy+30,20,CYAN(in),BOLD_I,0,2);
        u.text(d.name,px+22,cy+80,46,W(in),BLACK_I);
        char st[96]; snprintf(st,sizeof st,"%.1f KM   ·   %d BENDS   ·   BEST %s",s.km,s.corners,clockText(save.get("best_"+d.id)).c_str());
        u.text(st,px+22,cy+114,19,W(.82f*in),BOLD_I);
        // Compact 1-line mode summary
        static const char* const SHORTD[MODE_COUNT]={
            "Cruise the city & challenge rivals to Outrun duels",
            "Multi-lap street race against rival biker crews",
            "Point-to-point street sprint across city districts",
            "1 km Harbour Blvd quarter-mile · Manual shifting",
            "1v1 underground duel · Pull 200 m ahead to win"
        };
        u.text(SHORTD[std::clamp(gameMode,0,MODE_COUNT-1)],px+22,cy+148,18,W(.70f*in),MEDIUM);
    }
    // Active Mission Quick-Launch Card (y = 580 .. 692)
    if(activeMission>=0&&activeMission<int(missionList().size())){
        const MissionSpec&ms=missionList()[size_t(activeMission)];
        const float my=580, mh=112;
        bool on=!panel&&over(px,my,pw,mh); if(on&&click&&wipe<0) launchMission(activeMission);
        u.box(px,my,pw,mh,K((on?.88f:.72f)*in),8,0,0,-.08f);
        u.box(px,my,pw,mh,on?CYAN(.95f*in):W(.14f*in),8,0,on?2.5f:1.5f,-.08f);
        u.box(px,my,6,mh,GOLD(in),2);
        u.text("NEXT MISSION",px+22,my+28,18,GOLD(in),BOLD_I,0,2);
        u.text("LAUNCH >",px+pw-20,my+28,20,on?CYAN(in):W(.82f*in),BLACK_I,2);
        u.text(ms.title,px+22,my+64,28,W(in),BLACK_I);
        u.text(std::string(modeName(ms.mode))+" ("+todName(ms.tod)+")  ·  "+moneyText(ms.cash)+"  ·  +"+std::to_string(ms.rep)+" REP",px+22,my+94,19,CYAN(.92f*in),SEMI);
    }

    // ---- Bottom Strip: 4 Region Cards (y = 744 .. 912, cleanly separated from menu & footer!)
    const int N=std::max(4,int(L.size())); const float gap=22, cw=(u.W-2*M-(N-1)*gap)/N, ch=168, y=744;
    for(int i=0;i<N;i++){
        const bool have=i<int(L.size()), sel=i==pick;
        const float a=in*smooth01((pageT-.06f*i)/.45f), x=M+i*(cw+gap), up=(1-smooth01((pageT-.06f*i)/.45f))*36, Y=y+up;
        bool on=false;
        if(have&&!panel&&over(x,Y,cw,ch)){
            on=true;
            if(click&&wipe<0){
                if(sel&&loaded==pick&&loadedTod==tod) homeAction(0,0);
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
    hints(u,{{"ENTER","SELECT"},{"UP DOWN","MENU"},{"< >","CHANGE"},{"T","DAY/NIGHT"},{"Q/E","RADIO"}},in);
    if(panel==LEAVE) drawLeave(u);
}

// ================================================================ THE GARAGE (SHED) — Tuning + Visuals + Paint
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
    { const float lh=title(u,84+sl,28,390,in); u.box(96+sl,28+lh+2,70,6,CYAN(in),0,0,0,-.5f); u.text("UNDERGROUND GARAGE",180+sl,28+lh+12,26,W(.88f*in),BOLD_I,0,5); }
    // Top right: Cash + Garage Tabs
    { const float y=40; float rx=u.W-96;
      static const char*const TABS[3]={"PAINT & RIDE","PERFORMANCE","NEON & VISUALS"};
      for(int i=2;i>=0;i--){ const float w=u.width(TABS[i],24,BOLD_I,1)+34; rx-=w; bool on=garageTab==i, ov=over(rx,y,w,48); if(ov&&click){ garageTab=i; garageRow=0; sound.play(Sound::CLICK); } u.box(rx,y,w,48,on?CYAN(.92f*in):K((ov?.82f:.62f)*in),7,0,0,-.12f); u.text(TABS[i],rx+w/2,y+33,24,on?K(in):W(in),BLACK_I,1); rx-=10; }
      const std::string cstr=moneyText(cash()); float cw=u.width(cstr,30,BLACK_I)+36; rx-=cw+16;
      u.box(rx,y,cw,48,K(.78f*in),7,0,0,-.12f); u.text(cstr,rx+cw/2,y+35,30,GREEN(in),BLACK_I,1); }

    const float tx=96+sl; float y=206;
    const bool owned=ownsBike(bike);
    u.text(upper(B.kind)+(owned?"  ·  OWNED":"  ·  LOCKED ("+moneyText(bikePrice(bike))+")"),tx,y,24,owned?CYAN(in*f):GOLD(in*f),BOLD_I,0,3);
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

    // Active Tab Content (y = 580 .. 870)
    if(garageTab==0){
        const auto&P=paintList(); const int now=paintNow(bike); y=624;
        u.text("PAINT FINISH (12 UNDERGROUND COLOURS)",tx,y-22,22,CYAN(.9f*in),BOLD_I,0,2);
        for(int i=0;i<int(P.size());i++){
            float px=tx+(i%6)*58, py=y+16+(i/6)*54, s=i==now?42:34;
            float3 c=P[size_t(i)].paint; float m=std::max(c.x,std::max(c.y,c.z)); c*=std::max(1.f,.055f/m);
            if(over(px-6,py-26,52,50)&&click&&wipe<0){ save.n["paint_"+B.id]=float(i); save.store(); sound.play(Sound::CLICK); }
            if(i==now) u.box(px-5,py-s/2-5,s+10,s+10,W(in),4,0,0,-.16f);
            u.box(px,py-s/2,s,s,make_float4(c,in),3,0,0,-.16f);
            if(i!=now) u.box(px,py-s/2,s,s,W(.32f*in),3,0,1.5f,-.16f);
        }
        u.text(P[size_t(now)].name,tx+370,y+32,34,W(.96f*in),BLACK_I);
        u.text("Neon: "+std::string(neonList()[size_t(tu.neon)].name)+"  ·  NOS Flame: "+flameList()[size_t(tu.flame)].name,tx+370,y+68,22,CYAN(.85f*in),SEMI);
        u.text("Tuning Level: "+std::to_string(tu.totalLevel())+" / 15   (Press TAB for Performance & Neon)",tx,y+122,22,W(.75f*in),SEMI);
    } else if(garageTab==1){
        y=576; const float pw=670, ph=52;
        for(int i=0;i<UP_COUNT;i++){
            const float py=y+i*58; bool on=i==garageRow, ov=over(tx,py,pw,ph);
            if(ov&&click&&wipe<0){ garageRow=i; Keys kk; kk.pressed={K_ENTER}; shedPage(kk,0,false); }
            int lv=tu.level[i], cost=partCost(i,lv+1);
            u.box(tx,py,pw,ph,on?CYAN(.88f*in):K((ov?.80f:.62f)*in),6,0,0,-.10f);
            u.text(partName(i),tx+20,py+32,26,on?K(in):W(in),BLACK_I);
            // Stage pips 1..3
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
            u.box(tx,py,vw,vh,on?CYAN(.88f*in):K((ov?.80f:.62f)*in),6,0,0,-.10f);
            u.box(tx+18,py+16,32,32,rgb(vr[i].hex,in),5);
            u.text(vr[i].name,tx+66,py+42,27,on?K(in):W(in),BLACK_I);
            u.text("<  "+vr[i].val+"  >",tx+vw-20,py+42,27,on?K(in):W(in),BOLD_I,2);
        }
    }

    // Bottom bike selector strip + Ride Out / Buy button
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
        const float rw=240, rx=u.W-96-rw; bool on=over(rx,y,rw,56);
        if(owned){
            if(on&&click&&wipe<0){ lastOwnedBike=bike; save.n["bike"]=float(bike); save.store(); go([&]{ ride(); }); }
            u.box(rx,y,rw,56,on?GREEN(in):O(.95f*in),6,0,0,-.14f);
            u.text("RIDE OUT >",rx+rw/2,y+39,30,W(in),BLACK_I,1);
        } else {
            const int price=bikePrice(bike); const bool afford=cash()>=price;
            if(on&&click&&wipe<0){ garageTab=0; Keys kk; kk.pressed={K_ENTER}; shedPage(kk,0,false); }
            u.box(rx,y,rw,56,afford?(on?GREEN(in):GOLD(.95f*in)):K(.78f*in),6,0,0,-.14f);
            if(!afford) u.box(rx,y,rw,56,GOLD(.55f*in),6,0,2,-.14f);
            u.text("BUY  "+moneyText(price),rx+rw/2,y+39,26,afford?K(in):GOLD(in),BLACK_I,1);
        }
    }
    motto(u,96,in);
    if(garageTab==0) hints(u,{{"ENTER",owned?"RIDE OUT":"BUY BIKE"},{"TAB","TUNE / NEON"},{"< >","BIKE"},{"R","RIDE OWNED"},{"ESC","BACK"}},in);
    else if(garageTab==1) hints(u,{{"ENTER","BUY UPGRADE"},{"R","RIDE OUT"},{"TAB","NEXT TAB"},{"UP DOWN","PART"},{"ESC","BACK"}},in);
    else hints(u,{{"ENTER","CHANGE"},{"R","RIDE OUT"},{"TAB","NEXT TAB"},{"UP DOWN","ITEM"},{"ESC","BACK"}},in);
}

// ================================================================ MINIMAP
void Game::drawMap(UI&u,float cx,float cy,float r){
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

// ================================================================ WHILE RIDING (PURE NFSU2 HUD — ZERO ROAD RASH COMBAT UI)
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

// Mode-specific NFSU2 HUD: District badge, Outrun gap tug-of-war, Free Roam challenge prompt, Drag Shift RPM meter!
void Game::drawModeHud(UI&u,float a){
    const Body&me=race.b[0];
    // Top-left (Free Roam) or Top-center District + Mode pill
    const bool city=(R.w->trk.def.biome==CITY);
    const std::string distTxt=city?cityDistrictName(me.s/R.w->trk.len):R.w->trk.def.name;
    const std::string topTxt=std::string(modeName(race.mode))+"  ·  "+distTxt+"  ·  "+todName(tod);
    const float tw=u.width(topTxt,24,BOLD_I,1)+44;
    u.box(u.W/2-tw/2,24,tw,42,K(.68f*a),6,0,0,-.12f);
    u.text(topTxt,u.W/2,53,24,CYAN(a),BOLD_I,1,1);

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
    // Free Roam Outrun challenge prompt when near a roaming gang rider
    else if(race.mode==MODE_ROAM&&race.nearRival>0&&race.nearRival<int(race.b.size())){
        const std::string rname=riderList()[size_t(race.b[race.nearRival].who)].name;
        const std::string prompt="CHALLENGE "+rname+" TO OUTRUN  ($1,200)";
        const float pw=keyWidth(u,"X",prompt,28);
        u.box(u.W/2-pw/2-22,u.H-152,pw+44,62,K(.78f*a),8,0,0,-.12f);
        u.box(u.W/2-pw/2-22,u.H-152,pw+44,62,CYAN(.80f*a),8,0,2,-.12f);
        keyCap(u,"X",prompt,u.W/2-pw/2,u.H-109,a,28);
    }

    // Drag Mode Manual Shift RPM Bar & Perfect Shift callout
    if(race.mode==MODE_DRAG){
        const float bw=480, bh=28, bx=u.W/2-bw/2, by=u.H-122;
        u.box(bx-6,by-6,bw+12,bh+12,K(.78f*a),6,0,0,-.18f);
        // Green Perfect Shift zone (0.80..0.96) + Red Overrev zone (0.96..1.0)
        u.box(bx+bw*.80f,by,bw*.16f,bh,GREEN(.42f*a),2,0,0,-.18f);
        u.box(bx+bw*.96f,by,bw*.04f,bh,RED(.55f*a),2,0,0,-.18f);
        float fill=std::clamp(me.rpm,0.f,1.f);
        float4 col=(fill>=.80f&&fill<=.965f)?GREEN(a):(fill>.965f?RED(a):CYAN(a));
        u.box(bx,by,bw*fill,bh,col,2,0,0,-.18f);
        shade(u,race.clock<0?"HOLD LAUNCH RPM IN GREEN ZONE":"DRAG MANUAL SHIFT  —  SPACE / R1 UP  ·  X / L1 DOWN",u.W/2,by-14,22,W(.92f*a),BOLD_I,1);
        if(race.shiftMsgT>0){
            const char* sm=race.shiftQuality==2?"PERFECT SHIFT!":race.shiftQuality==1?"GOOD SHIFT":race.shiftQuality==-2?"OVERREV!":"EARLY SHIFT";
            float4 sc=race.shiftQuality==2?GREEN(a):race.shiftQuality==1?CYAN(a):RED(a);
            shade(u,sm,u.W/2,by-50,42,sc,BLACK_I,1);
        }
    }
    // Persistent compact FM Radio indicator bottom-left above minimap, or full Radio Tuner when switching stations
    if(radioToastT>0) drawRadio(u,u.W/2,158,std::min(1.f,radioToastT*2.2f)*a,false);
    else drawRadio(u,178,u.H-334,a*.85f,true);
}

void Game::drawAhead(UI&u){
    const Body&me=race.b[0]; if(bendT>.01f&&page!=RESULT){ float a=bendT*(hard?.72f+.28f*sinf(t*20):.90f), x=u.W/2+bend*430, y=u.H*.285f; chevrons(u,x+bend*8*sinf(t*7),y,86,bend,hard?3:2,hard?RED(a):W(a),K(.40f*bendT)); if(hard) shade(u,"BRAKE",x,y+98,46,RED(a),BLACK_I,1,1); }
    if(cop&&me.state!=AWAY&&!race.busted){ float x=u.W/2, y=132, d=fabsf(copGap); bool f=sinf(t*17)>0; char b[64]; snprintf(b,sizeof b,"POLICE  %.0f M %s",d,copGap>=0?"BEHIND":"AHEAD"); float w=u.width(b,34,BLACK_I)+56; u.box(x-w/2,y-2,w,52,K(.72f),5,0,0,-.16f); u.box(x-w/2-32,y-2,26,52,f?BLUE():BLUE(.25f),4,0,0,-.16f); u.box(x+w/2+6,y-2,26,52,f?RED(.25f):RED(),4,0,0,-.16f); u.text(b,x,y+38,34,W(),BLACK_I,1); }
    if(wrongT>.7f){ float w=u.width("WRONG WAY",70,BLACK_I)+90; u.box(u.W/2-w/2,u.H*.40f,w,108,O(.95f),7,0,0,-.18f); u.text("WRONG WAY",u.W/2,u.H*.40f+80,70,W(),BLACK_I,1); }
    if(lostT>1.1f||wrongT>2.5f){ float w=keyWidth(u,"R","BACK ON THE ROAD",36); u.box(u.W/2-w/2-28,u.H*.60f-50,w+56,78,K(.70f),7); keyCap(u,"R","BACK ON THE ROAD",u.W/2-w/2,u.H*.60f,1,36); }
}

void Game::drawKeys(UI&u,float a){
    if(a<=0) return; struct Kk{ const char*k,*n; };
    const Kk row[2][6]={
        {{"UP","THROTTLE"},{"DOWN","BRAKE / REVERSE"},{"< >","STEER"},{nullptr,nullptr}},
        {{race.mode==MODE_DRAG?"SPACE":"N",race.mode==MODE_DRAG?"SHIFT UP":"NITRO (NOS)"},{"Q/E","FM RADIO"},{"C","CAMERA"},{"R","RESET"},{nullptr,nullptr}}
    };
    float y=u.H-310; u.fade(0,y-74,u.W,82,K(0),K(.62f*a),true); u.fade(0,y+8,u.W,62,K(.62f*a),K(.62f*a)); u.fade(0,y+70,u.W,60,K(.62f*a),K(0),true);
    for(auto&r:row){ float w=-28*1.3f; for(auto&q:r){ if(!q.k) break; w+=keyWidth(u,q.k,q.n)+28*1.3f; } float x=u.W/2-w/2; for(auto&q:r){ if(!q.k) break; x+=keyCap(u,q.k,q.n,x,y,a); } y+=62; }
}

void Game::drawHud(UI&u){
    const Body&me=race.b[0]; const float hud=smooth01((race.clock+3.0f)*2);
    if(race.clock<0) drawKeys(u,smooth01((race.clock+5.2f)*2)*smooth01(-race.clock*2));
    else if(race.roam&&pageT<6.0f) drawKeys(u,smooth01(pageT*2)*smooth01((6.0f-pageT)*2));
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
    // Speedometer + Tachometer + NOS Bottles + NOS Style Recharge Bar
    const Body&b=race.b[0]; char s[32]; u.fade(u.W-640,u.H-340,640,340,K(0),K(.36f));
    snprintf(s,sizeof s,"%.0f",fabsf(b.speed)*3.6f); float x=u.W-76,y=u.H-82;
    u.text(s,x+3,y+4,154,rgb(0,.4f),BLACK_I,2); u.text(s,x,y,154,W(),BLACK_I,2,-2); u.text("KM/H",x-2,y+36,28,W(.75f),BOLD_I,2,2);
    float bw=340, x0=x-bw, yy=y-156;
    for(int i=0;i<24;i++){ bool on=i/24.f<b.rpm, red=i>20, green=(race.mode==MODE_DRAG&&i>=19&&i<=22); u.box(x0+i*bw/24,yy,bw/24-4,20,on?(red?RED():green?GREEN():CYAN()):W(.20f),2,0,0,-.35f); }
    snprintf(s,sizeof s,"%d",b.gear); if(b.speed<-.05f) snprintf(s,sizeof s,"R"); u.text(s,x0-24,yy+27,68,W(),BLACK_I,2);
    // NOS bottles + Style recharge bar
    const int capT=race.playerTune.maxTanks();
    const float ty=yy-48;
    for(int i=0;i<capT;i++){ const bool full=i<b.tanks; tank(u,x-20-i*42,ty,50,full?CYAN():W(.20f)); }
    if(b.nitro>0){ const float k=std::min(1.f,b.nitro/3.4f), q=.75f+.25f*sinf(t*30); u.box(x0,yy+27,bw,9,K(.55f),2,0,0,-.35f); u.box(x0,yy+27,bw*k,9,CYAN(q),2,0,0,-.35f); shade(u,"NOS",x-20-capT*42,ty+14,36,CYAN(q),BLACK_I,2,1); }
    else {
        // Style NOS recharge gauge
        u.box(x0,yy+27,bw,8,K(.55f),2,0,0,-.35f);
        u.box(x0,yy+27,bw*std::clamp(race.nosCharge/100.f,0.f,1.f),8,GOLD(.95f),2,0,0,-.35f);
        if(b.tanks>0){ const float w=keyWidth(u,"N","NOS",22); keyCap(u,"N","NOS",x-28-capT*42-w,ty+10,.9f,22); }
    }
}

void Game::drawPause(UI&u){
    u.fade(0,0,u.W,u.H,K(.66f),K(.66f)); const int N=9; const float x=u.W/2-310,y=252,h=62,st=70;
    title(u,x-18,62,560);
    const RadioStation&rs=radioList()[size_t(radioIdx)];
    const std::string n[N]={"RESUME RIDE","RESTART EVENT","GARAGE & TUNING","TIME OF DAY","FM RADIO","CAMERA","BRAKE ASSIST","HOME","QUIT"};
    for(int i=0;i<N;i++){
        const float yy=y+i*st; if(!panel&&over(x,yy,620,h)) item=i; const bool on=i==item;
        u.box(x,yy,620,h,on?CYAN():W(.10f),6,0,0,-.12f);
        u.text(n[i],x+30,yy+43,32,on?K():W(.88f),BLACK_I);
        std::string val;
        if(i==3) val=todName(tod);
        else if(i==4) val=std::string(rs.freq)+" "+rs.name;
        else if(i==5) val=cam==EYES?"FIRST PERSON":"THIRD PERSON";
        else if(i==6) val=race.help?"ON":"OFF";
        if(val.size()) u.text(val,x+590,yy+43,26,on?K():CYAN(),BOLD_I,2);
    }
    hints(u,{{"ENTER","SELECT"},{"UP DOWN","CHOOSE"},{"< >","CHANGE"},{"ESC","RESUME"}},1);
    if(panel==LEAVE) drawLeave(u);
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
    u.text("JOIN ANY GANG TO UNLOCK THEIR PERKS & CLIMB THEIR RANKS",u.W-M,126,24,CYAN(.85f),SEMI,2);
    const auto&CL=crewList(); const float gap=24, cw=(W2-3*gap)/4, ch=640, y0=220;
    for(int i=0;i<CREW_COUNT;i++){
        const CrewSpec&c=CL[size_t(i)]; const float x=M+i*(cw+gap);
        const bool sel=i==row, active=i==crew, ov=over(x,y0,cw,ch);
        if(ov&&click){ row=i; crew=i; save.n["crew"]=float(crew); save.store(); sound.play(Sound::CHIME,.8f); say("JOINED "+std::string(c.name),2.2f,true); panel=NOTHING; }
        u.box(x,y0,cw,ch,K(.86f),10); u.box(x,y0,cw,14,rgb(c.hex,1),4);
        u.box(x,y0,cw,ch,sel?rgb(c.hex,1):W(.18f),10,0,sel?4:1.5f);
        if(active){ u.box(x+cw-124,y0+28,104,34,rgb(c.hex,.95f),5,0,0,-.12f); u.text("ACTIVE",x+cw-72,y0+53,22,K(),BLACK_I,1); }
        auto fit=[&](const std::string& s,float sz,Font fn){ float w=u.width(s,sz,fn); return w>cw-44?sz*(cw-44)/w:sz; };
        u.text(c.name,x+22,y0+104,fit(c.name,32,BLACK_I),W(),BLACK_I);
        std::string mot="\""+std::string(c.motto)+"\"";
        u.text(mot,x+22,y0+142,fit(mot,20,MEDIUM_I),rgb(c.hex,.95f),MEDIUM_I);
        u.text("TERRITORY",x+22,y0+204,18,W(.55f),BOLD,0,1.5f); u.text(c.district,x+22,y0+236,fit(c.district,25,BOLD_I),W(.94f),BOLD_I);
        u.text("CREW LEADER",x+22,y0+286,18,W(.55f),BOLD,0,1.5f); u.text(c.leader,x+22,y0+318,26,W(.94f),BOLD_I);
        u.text("CREW PERK",x+22,y0+370,18,W(.55f),BOLD,0,1.5f); u.text(c.perk,x+22,y0+402,fit(c.perk,20,BOLD),GREEN(.95f),BOLD);
        const float rep=crewRep(i);
        u.text("YOUR RANK",x+24,y0+468,18,W(.55f),BOLD,0,1.5f); u.text(crewRankName(rep),x+24,y0+508,38,rgb(c.hex,1),BLACK_I);
        u.text(std::to_string(int(rep))+" CREW REP",x+24,y0+544,22,W(.75f),SEMI);
        u.box(x+24,y0+ch-72,cw-48,48,sel?rgb(c.hex,1):W(.12f),6,0,0,-.10f);
        u.text(active?"CURRENT CREW":"JOIN CREW",x+cw/2,y0+ch-39,26,sel?K():W(),BLACK_I,1);
    }
    hints(u,{{"ENTER","JOIN CREW"},{"< >","SELECT"},{"ESC","BACK"}},1);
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
    const float M=96, w=std::min(940.f,u.W*.52f); u.fade(0,0,u.W*.72f,u.H,K(.96f),K(0)); u.fade(0,u.H-190,u.W,190,K(0),K(.80f),true);
    title(u,M-14,34,400); u.box(M,34+118,70,6,CYAN(),0,0,0,-.5f); u.text("SETTINGS",M+86,34+128,27,W(.84f),MEDIUM_I,0,6);
    const auto L=options(); const float y0=216, st=80, h=69;
    for(int i=0;i<int(L.size());i++){
        const float y=y0+i*st; if(!typing&&over(M,y,w,h)){ if(click){ row=i; change(i,1); } } const bool on=i==row, write=on&&typing;
        u.box(M,y,w,h,on?CYAN():K(.62f),6,0,0,-.10f); if(!on) u.box(M,y,w,h,W(.12f),6,0,1.5f,-.10f);
        u.text(L[size_t(i)].name,M+32,y+32,28,on?K():W(.90f),BOLD_I,0,1); u.text(L[size_t(i)].note,M+32,y+56,20,on?K(.85f):W(.66f),MEDIUM);
        if(!write) u.text((i>1&&on?"<  ":"")+L[size_t(i)].value+(i>1&&on?"  >":""),M+w-34,y+46,30,on?K():W(.92f),BOLD_I,2,1);
        else { const std::string&d=draft; const float tw=std::max(60.f,u.width(d,38,BOLD_I,1)), x=M+w-44-tw; u.box(x-18,y+8,tw+40,h-16,K(.55f),5); u.text(d,x,y+48,38,W(),BOLD_I,0,1); const float cx=x+u.width(d.substr(0,size_t(caret)),38,BOLD_I,1)+(caret?1:0); if(sinf(t*7)>-.35f) u.box(cx,y+15,4,h-30,W(),1); }
    }
    if(typing) hints(u,{{"ENTER","DONE"},{"UP DOWN","LETTER"},{"< >","MOVE"},{"BACKSPACE","DELETE"},{"ESC","CANCEL"}},1); else hints(u,{{"ENTER",row<2?"WRITE":"CHANGE"},{"UP DOWN","CHOOSE"},{"ESC","BACK"}},1);
}

void Game::drawStats(UI&u){
    auto g=[&](const char*k){ return save.get(std::string("st_")+k); }; auto num=[](float v,const char*f="%.0f"){ char b[40]; snprintf(b,sizeof b,f,v); return std::string(b); };
    const float M=96, W2=u.W-2*M; u.fade(0,0,u.W,u.H,K(.92f),K(.92f));
    title(u,M-14,34,400); u.box(M,34+118,70,6,CYAN(),0,0,0,-.5f); u.text("UNDERGROUND PROFILE",M+86,34+128,27,W(.84f),MEDIUM_I,0,6);
    u.text(myName,u.W-M,112,72,W(),BLACK_I,2); u.text(std::string(crewList()[size_t(crew)].name)+"  ·  "+crewRankName(crewRep(crew)),u.W-M,152,26,CYAN(),BOLD_I,2,2);
    const float races=g("races"), ended=g("ended"), sec=g("s"), m=g("m");
    struct Big{ const char*n; std::string v; bool hi; };
    const Big B[6]={{"CASH",moneyText(cash()),true},{"TOTAL REP",std::to_string(totalRep()),false},{"WINS",num(g("p1")),false},{"OUTRUNS WON",num(g("outruns")),false},{"NEAR MISSES",num(g("nearmiss")),false},{"TOP SPEED",num(g("top"))+" KM/H",false}};
    const float gap=18, cw=(W2-5*gap)/6;
    for(int i=0;i<6;i++){ const float x=M+i*(cw+gap); u.box(x,206,cw,150,B[i].hi?CYAN(.92f):W(.08f),8); float s=58; const float w=u.width(B[i].v,s,BLACK_I); if(w>cw-30) s*=(cw-30)/w; u.text(B[i].v,x+cw/2,290,s,B[i].hi?K():W(),BLACK_I,1); u.text(B[i].n,x+cw/2,334,21,B[i].hi?K(.85f):W(.62f),BOLD,1,1.5f); }
    char hm[32]; snprintf(hm,sizeof hm,"%d:%02d H",int(sec/3600),int(sec/60)%60);
    int doneM=0; for(int i=0;i<int(missionList().size());i++) if(missionDone(i)) doneM++;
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
