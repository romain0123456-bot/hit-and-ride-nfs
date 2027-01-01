// Underground Moto HUD & menus: Home, Garage Tuning Shop, Crews, Missions, Riding (Free Roam/Circuit/Sprint/Drag/Outrun), FM Radio Tuner, Pause & Results.
#include "game.h"
static std::string clockText(float s){ if(s<=0) return "--:--.--"; char b[32]; int m=int(s/60); snprintf(b,sizeof b,"%d:%05.2f",m,s-m*60); return b; }
static std::string moneyText(int v){ char b[32]; if(v>=1000) snprintf(b,sizeof b,"$%d,%03d",v/1000,v%1000); else snprintf(b,sizeof b,"$%d",v); return b; }
static float smooth01(float x){ x=std::clamp(x,0.f,1.f); return x*x*(3-2*x); }
static float4 W(float a=1){ return rgb(PAPER,a); } static float4 O(float a=1){ return rgb(ACCENT,a); } static float4 K(float a=1){ return rgb(INK,a); }
static float4 RED(float a=1){ return rgb(0xFF2416,a); } static float4 BLUE(float a=1){ return rgb(0x2A6BFF,a); } static float4 CYAN(float a=1){ return rgb(0x00E5FF,a); } static float4 GREEN(float a=1){ return rgb(0x28F068,a); } static float4 GOLD(float a=1){ return rgb(0xFFC424,a); }
static const char*const TH[9]={"","ER","E","E","E","E","E","E","E"};
static float4 colourOf(int who,float a=1){ float3 c=riderList()[size_t(std::clamp(who,0,int(riderList().size())-1))].paint; float m=std::max(c.x,std::max(c.y,c.z)); c*=std::max(1.f,.42f/std::max(m,.01f)); return make_float4(c,a); }
static void shade(UI&u,const std::string&s,float x,float y,float size,float4 c,Font f=BLACK_I,int al=0,float track=0){ float d=std::max(2.f,size*.028f); u.text(s,x+d,y+d*1.3f,size,rgb(0,.45f*c.w),f,al,track); u.text(s,x,y,size,c,f,al,track); }

static int PAD=0; static Game::Page PAGE=Game::LOADING; static int PANEL=Game::NOTHING;
static const char* named(const char*k){
    auto is=[&](const char*q){ return !strcmp(k,q); };
    if(!PAD){
        if(is("ENTER")) return "ENTRÉE"; if(is("ESC")) return "ÉCHAP"; if(is("BACKSPACE")) return "RETOUR";
        if(is("SPACE")) return "ESPACE"; if(is("UP")) return "HAUT"; if(is("DOWN")) return "BAS";
        if(is("UP DOWN")) return "HAUT/BAS";
        return k;
    }
    const bool ps=PAD>1, ride=PAGE==Game::RIDE&&PANEL==Game::NOTHING;
    if(is("ENTER")) return ps?"#x":"A"; if(is("ESC")) return ps?"#o":"B"; if(is("BACKSPACE")) return ps?"#s":"X";
    if(is("< >")) return ride?"STICK G":"CROIX"; if(is("UP DOWN")) return "CROIX"; if(is("UP")) return !ride?"CROIX HAUT":ps?"R2":"RT";
    if(is("DOWN")) return ps?"L2":"LT";
    if(is("B")&&PAGE==Game::SHED) return ps?"OPTIONS":"MENU";
    if(is("B")&&PAGE==Game::HOME&&PANEL==Game::NOTHING) return ps?"#s":"X";
    if(is("SPACE")&&PANEL==Game::FREERIDE) return ps?"OPTIONS":"MENU";
    if(is("SPACE")||is("B")) return ps?"#o":"B";
    if(is("SHIFT")) return ps?"L1":"LB";
    if(is("X")) return ps?"R1":"RB"; if(is("Z")) return ps?"#s":"X"; if(is("H")) return "CROIX HAUT";
    if(is("N")) return ps?"#x":"A";
    if(is("C")&&PANEL==Game::WORLDMAP) return ps?"#s":"X";
    if(is("C")||is("V")) return ps?"#t":"Y"; if(is("R")) return ride?"CROIX BAS":ps?"#t":"Y";
    if(is("T")&&PAGE==Game::SHED) return PAD==3?"CREATE":ps?"SHARE":"VIEW";
    if(is("J/K")||is("Q/E")) return ride?"CROIX G/D":ps?"L1/R1":"LB/RB";
    if(is("TAB")) return PAGE==Game::SHED?(ps?"#s":"X"):PAD==3?"CREATE":ps?"SHARE":"VIEW";
    return k;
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
    UI&u=R.ui; PAD=pad; PAGE=page; PANEL=panel; u.begin(R.OW,R.OH); if(page==LOADING||!R.w){ drawLoading(u); drawWipe(u); R.blank(out,cb); return; }
    const bool rideOverlay=(page==RIDE&&(panel==WORLDMAP||panel==PUB||panel==MEET));
    if(plain) {}
    else if(page==HOME) drawHome(u);
    else if(page==SHED) drawShed(u);
    else {
        if(page==RIDE){
            if(panel==WORLDMAP) drawWorldMap(u);
            else if(panel==PUB) drawPub(u);
            else if(panel==MEET) drawMeet(u);
            else drawHud(u);
        }
        if(page==PAUSED) drawPause(u);
        if(page==RESULT) drawResult(u);
    }
    if(!plain) drawToast(u); drawWipe(u);
    View v; v.race=&seen(); v.looks=page==SHED?&shedLooks:&looks; v.bare=page==SHED; v.who=page==SHED?bike:0; v.sprites=&glow; v.lights=&lamps; v.cam=shot; v.eyes=ours()&&shown==EYES; v.t=t; v.rain=show.rain; v.storm=std::max(weatherCycle.wetness,show.rain); v.dayHour=page==SHED?shedPreviewHour():dayTime; v.cut=cut; v.black=page==HOME?dim:0; v.blur=(page==PAUSED||rideOverlay)?.80f:page==RESULT&&!onTv()?.45f*smooth01((pageT-.3f)*1.5f):0; cut=false; R.render(v,out,cb);
}
static float4 UG_BG(float a=1){ return rgb(0x091320,.84f*a); }
static float4 UG_DARK(float a=1){ return rgb(0x050B14,.92f*a); }
static float4 UG_SEL(float a=1){ return rgb(0x0D5B90,.95f*a); }
static float4 UG_CYAN(float a=1){ return rgb(0x00DCFF,a); }
static float4 UG_STEEL(float a=1){ return rgb(0x3A74A0,.45f*a); }
static float4 UG_FIRE(float a=1){ return rgb(0xFF8C1A,a); }
static std::string upper(std::string s){ for(char&c:s) c=char(toupper(c)); return s; }

static void ugFrame(UI&u,float x,float y,float w,float h,float a=1,float r=12,float4 border=rgb(0x00DCFF,1),float4 bg=rgb(0x091320,.84f)){
    border.w*=a; bg.w*=a;
    u.box(x-4,y-4,w+8,h+8,make_float4(border.x,border.y,border.z,.20f*a),r+4,14);
    u.box(x,y,w,h,bg,r);
    u.box(x,y,w,h,make_float4(border.x,border.y,border.z,.62f*a),r,0,2.f);
    const float L=std::min(22.f,std::min(w,h)*.22f), tk=3.2f;
    auto P=[&](float px,float py){ return simd_make_float2(px,py); };
    u.line({P(x+L,y),P(x,y),P(x,y+L)},tk,border);
    u.line({P(x+w-L,y),P(x+w,y),P(x+w,y+L)},tk,border);
    u.line({P(x,y+h-L),P(x,y+h),P(x+L,y+h)},tk,border);
    u.line({P(x+w-L,y+h),P(x+w,y+h),P(x+w,y+h-L)},tk,border);
}

static void ugSegBar(UI&u,float x,float y,float w,float h,float val01,float4 col,float a=1,int segs=10){
    const float gap=4.f, sw=(w-(segs-1)*gap)/segs;
    const int lit=std::clamp(int(roundf(std::clamp(val01,0.f,1.f)*segs)),1,segs);
    for(int i=0;i<segs;i++){
        const bool on=(i<lit);
        u.box(x+i*(sw+gap),y,sw,h,on?make_float4(col.x,col.y,col.z,a):W(.14f*a),2);
    }
}

static void ugStars(UI&u,float x,float y,float sz,int lit,int total,float a=1){
    for(int i=0;i<total;i++){
        const float cx=x+i*(sz+6);
        u.box(cx,y-sz*.82f,sz,sz*.82f,(i<lit)?GOLD(a):W(.18f*a),3,0,0,-.18f);
        if(i<lit) u.box(cx+sz*.22f,y-sz*.60f,sz*.56f,sz*.38f,W(.45f*a),2,0,0,-.18f);
    }
}

static float ugLogo(UI&u,float x,float y,float w,float a=1){
    const float sc=w/540.f;
    // Top metallic ice-blue "MOTO"
    u.text("MOTO",x+5*sc,y+88*sc,108*sc,rgb(0,.60f*a),BLACK_I,0,3*sc);
    u.text("MOTO",x+2*sc,y+84*sc,108*sc,CYAN(.55f*a),BLACK_I,0,3*sc);
    u.text("MOTO",x,y+82*sc,108*sc,rgb(0xE8F6FF,a),BLACK_I,0,3*sc);
    // Fiery orange-gold "UNDERGROUND"
    u.text("UNDERGROUND",x+4*sc,y+154*sc,78*sc,rgb(0,.70f*a),BLACK_I,0,2*sc);
    u.text("UNDERGROUND",x+1*sc,y+151*sc,78*sc,RED(.55f*a),BLACK_I,0,2*sc);
    u.text("UNDERGROUND",x,y+149*sc,78*sc,UG_FIRE(a),BLACK_I,0,2*sc);
    // Angled dark sub-banner "TUNING & STREET RACING"
    const float bx=x+18*sc, by=y+162*sc, bw=390*sc, bh=32*sc;
    u.box(bx,by,bw,bh,UG_DARK(.94f*a),4,0,0,-.32f);
    u.box(bx,by,bw,bh,UG_CYAN(.75f*a),4,0,1.6f,-.32f);
    u.text("TUNING & STREET RACING",bx+bw*.5f,by+23*sc,20*sc,W(.94f*a),BOLD_I,1,3*sc);
    return 202*sc;
}
static float title(UI&u,float x,float y,float w,float a=1){ return ugLogo(u,x,y,w,a); }

static float hints(UI&u,std::initializer_list<std::pair<const char*,const char*>> keys,float a){
    const float y=u.H-56, h=44; float x=u.W-56;
    for(auto i=keys.end();i!=keys.begin();){
        --i; const char*k=named(i->first); const float kw=capWidth(u,k,20)+24, lw=u.width(i->second,21,SEMI_I,1), w=kw+lw+36;
        x-=w;
        u.box(x,y,w,h,UG_DARK(.85f*a),7);
        u.box(x,y,w,h,UG_CYAN(.35f*a),7,0,1.2f);
        u.box(x+8,y+7,kw,h-14,W(.94f*a),5);
        capText(u,k,x+8+kw/2,y+29,20,a);
        u.text(i->second,x+kw+18,y+30,21,W(.92f*a),SEMI_I,0,1);
        x-=12;
    }
    return x;
}
static void motto(UI&u,float x,float a){ (void)u; (void)x; (void)a; }

static void ugFooter(UI&u,std::initializer_list<std::pair<const char*,const char*>> keys,const RadioStation&rs,bool playing,float bpm,float a,bool*radioClicked=nullptr,bool canClick=false,float2 mouse={-1,-1},bool click=false){
    const float bh=62, y0=u.H-bh;
    u.box(0,y0,u.W,bh,UG_DARK(.90f*a),0);
    u.box(0,y0,u.W,2,UG_CYAN(.42f*a),0);
    float x=56;
    for(const auto&kp:keys){
        const char*k=named(kp.first);
        const float kw=capWidth(u,k,20)+22, kh=34;
        const float cy=y0+(bh-kh)*.5f;
        float4 capBg=W(.94f*a);
        if(!strcmp(kp.first,"ENTER")) capBg=GREEN(.92f*a);
        else if(!strcmp(kp.first,"ESC")) capBg=RED(.90f*a);
        else if(!strcmp(kp.first,"TAB")) capBg=UG_CYAN(.92f*a);
        else if(!strcmp(kp.first,"J/K")||!strcmp(kp.first,"T")) capBg=GOLD(.92f*a);
        u.box(x,cy,kw,kh,capBg,6);
        capText(u,k,x+kw*.5f,cy+24,20,a);
        x+=kw+10+u.text(kp.second,x+kw+10,y0+40,21,W(.92f*a),BOLD_I,0,1)+26;
    }
    // Right side: Now Playing song + BPM (clickable to switch FM station)
    char rbuf[128];
    if(playing) snprintf(rbuf,sizeof rbuf,"EN LECTURE : '%s' - %.0f BPM",upper(songName(rs.songId)).c_str(),bpm);
    else snprintf(rbuf,sizeof rbuf,"RADIO COUPÉE  [%s]",PAD?(PAD>1?"L1 / R1":"LB / RB"):"J / K");
    const float rw=u.width(rbuf,20,BOLD_I,1)+56, rx=u.W-56-rw;
    const bool ov=canClick&&mouse.x>=rx&&mouse.x<=rx+rw&&mouse.y>=y0+8&&mouse.y<=y0+bh-8;
    if(ov&&click&&radioClicked) *radioClicked=true;
    u.box(rx,y0+10,rw,bh-20,ov?UG_SEL(.85f*a):K(.45f*a),7);
    u.box(rx,y0+10,rw,bh-20,UG_CYAN((ov?.85f:.28f)*a),7,0,1.2f);
    for(int i=0;i<3;i++){ float h=playing?(6+12*fabsf(sinf(float(i)*1.1f+bpm*.05f))):4; u.box(rx+14+i*6,y0+39-h,4,h,UG_CYAN(a),1); }
    u.text(rbuf,rx+40,y0+39,20,W(.92f*a),BOLD_I,0,1);
}

static void ugBikeCard(UI&u,float px,float py,float pw,int bikeIdx,const Tuning&tu,int crewId,float a){
    const float ph=204;
    ugFrame(u,px,py,pw,ph,a,12,UG_CYAN(1),UG_BG(1));
    const BikeSpec&B=bikeList()[size_t(std::clamp(bikeIdx,0,BIKES()-1))];
    const BikeBench F=benchBike(bikeIdx,tu,crewId);
    u.text("MOTO :",px+22,py+38,24,UG_CYAN(a),BLACK_I,0,1);
    u.text(B.name,px+104,py+38,24,W(a),BLACK_I,0,1);
    u.box(px+18,py+50,pw-36,1.5f,UG_STEEL(a));
    char sp[32]; snprintf(sp,sizeof sp,"%.0f KM/H",F.topKmh);
    u.text("VITESSE MAX :",px+22,py+82,19,W(.74f*a),BOLD_I,0,1);
    u.text(sp,px+pw-22,py+82,21,W(a),BLACK_I,2,1);
    u.text("ACCÉLÉRATION",px+22,py+114,19,W(.74f*a),BOLD_I,0,1);
    ugSegBar(u,px+182,py+99,pw-204,14,std::clamp((4.6f-F.sprint0100)/2.4f,.10f,1.f),UG_CYAN(1),a,10);
    u.text("MANIABILITÉ",px+22,py+146,19,W(.74f*a),BOLD_I,0,1);
    ugSegBar(u,px+182,py+131,pw-204,14,std::clamp((44.f-F.cornerR)/26.f,.10f,1.f),UG_CYAN(1),a,10);
    const int nosLv=std::clamp(tu.level[UP_TURBO],0,3);
    char nbuf[32]; if(nosLv>0) snprintf(nbuf,sizeof nbuf,"STAGE %d (%d BOUT.)",nosLv,tu.maxTanks()); else snprintf(nbuf,sizeof nbuf,"ORIGINE (%d BOUT.)",tu.maxTanks());
    u.text("NITRO :",px+22,py+180,19,W(.74f*a),BOLD_I,0,1);
    u.text(nbuf,px+pw-22,py+180,19,nosLv>0?UG_CYAN(a):W(.88f*a),BLACK_I,2,1);
}

void Game::drawToast(UI&u){
    if(toastT<=0||page==RESULT) return;
    float a=std::min(1.f,toastT*3), in=smooth01((toastLen-toastT)/.16f), z=1+.22f*(1-in), s=(loud?46:38)*z, w=u.width(toast,s,BLACK_I)+84, y=page==HOME?142:216, h=s*1.70f; a*=in;
    bool pol=toast.find("POLICE")!=std::string::npos;
    float4 c=pol?(sinf(t*22)>0?BLUE(.95f*a):RED(.95f*a)):UG_DARK(.94f*a);
    float4 bd=pol?RED(a):loud?UG_CYAN(a):GOLD(.85f*a);
    ugFrame(u,u.W/2-w/2,y+40-h/2,w,h,a,9,bd,c);
    u.text(toast,u.W/2,y+40+s*.36f,s,W(a),BLACK_I,1);
}
void Game::drawLoading(UI&u){
    float cx=u.W/2, w=720; const float y=140;
    u.pic(11,cx-220,y,440,275);
    ugLogo(u,cx-270,y+290,540,1);
    float p=prog;
    ugFrame(u,cx-w/2,y+550,w,16,1,6,UG_CYAN(1),UG_DARK(1));
    if(p>.01f) u.box(cx-w/2+3,y+553,(w-6)*p,10,UG_CYAN(1),4);
    u.text(step.load(),cx,y+602,26,W(.75f),SEMI,1,1);
}
static void trackLine(UI&u,int i,float cx,float cy,float r,float4 c,float w,float mark=-1){
    if(i==0||i==1){
        const CityGrid& G=cityGrid();
        const float mw=r*3.0f, mh=r*1.65f;
        const float wx0=-1040.f, wx1=2860.f, wz0=-640.f, wz1=740.f;
        const float sc=std::min(mw/(wx1-wx0),mh/(wz1-wz0));
        const float ox=cx-(wx0+wx1)*.5f*sc, oy=cy+(wz0+wz1)*.5f*sc;
        auto pt=[&](float wx,float wz){ return simd_make_float2(ox+wx*sc,oy-wz*sc); };
        float4 cCity=(i==0)?c:W(c.w*.42f);
        float4 cVil=(i==1)?GOLD(c.w):GOLD(c.w*.85f);
        for(const auto& e:G.edges){
            if(e.pts.size()<2) continue;
            std::vector<float2> line; line.reserve(e.pts.size());
            for(const auto& q:e.pts) line.push_back(pt(q.x,q.y));
            float4 col=(e.zone==1)?CYAN(c.w*.92f):(e.zone==2)?cVil:cCity;
            float lw=(e.zone==1)?w*.68f:(e.isMain?w*.52f:w*.36f);
            u.line(line,lw,col);
        }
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
    const std::string track=playing?songName(st.songId):"RADIO COUPÉE";
    if(compact){
        std::string txt=std::string(st.freq)+"  "+st.name;
        float w=u.width(txt,20,BOLD_I)+52; float x0=x-w/2;
        u.box(x0-10,y-26,w+20,34,UG_DARK(.78f*a),6);
        u.box(x0-10,y-26,w+20,34,UG_CYAN(.35f*a),6,0,1.2f);
        float b=sound.beat;
        for(int i=0;i<4;i++){ float h=playing?(4+12*fabsf(sinf(3.1416f*(b*.5f+i*.37f)))):3; u.box(x0+i*6,y-h,4,h,UG_CYAN(a),1); }
        u.text(txt,x0+32,y-2,20,W(.92f*a),BOLD_I);
        return;
    }
    std::string line1=std::string(st.freq)+"   "+st.name;
    std::string line2=playing?(track+"  ·  "+st.genre):"J / K POUR CHANGER DE STATION FM";
    float w=std::max(u.width(line1,28,BLACK_I),u.width(line2,20,SEMI))+96;
    float bx=x-w/2, by=y-56;
    ugFrame(u,bx,by,w,74,a,8,UG_CYAN(1),UG_DARK(1));
    float b=sound.beat;
    for(int i=0;i<4;i++){ float h=playing?(6+24*fabsf(sinf(3.1416f*(b*.5f+i*.37f)))):4; u.box(bx+20+i*9,by+50-h,6,h,UG_CYAN(a),1); }
    u.text(line1,bx+68,by+34,28,W(a),BLACK_I,0,1);
    u.text(line2,bx+68,by+58,20,UG_CYAN(.90f*a),SEMI);
}

// ================================================================ HOME SCREEN (Inspired by Moto Underground Concept)
void Game::drawHome(UI&u){
    if(panel==SETTINGS){ drawSettings(u); return; } if(panel==STATS){ drawStats(u); return; }
    if(panel==CREWS){ drawCrews(u); return; } if(panel==MISSIONS){ drawMissions(u); return; }
    if(panel==WORLDMAP){ drawWorldMap(u); return; } if(panel==PUB){ drawPub(u); return; }
    if(panel==FREERIDE){ drawFreeRide(u); return; }

    const float in=smooth01(pageT/.6f), sl=(1-in)*-60, M=64;
    u.fade(0,0,u.W*.42f,u.H,K(.78f*in),K(0));
    u.fade(0,u.H*.74f,u.W,u.H*.26f,K(0),K(.86f*in),true);

    // ---- Top-Left: MOTO UNDERGROUND — TUNING & STREET RACING
    ugLogo(u,M+sl,26,530,in);

    // ---- Top-Right: Pilot Profile Card (PILOTE, REP Stars, NIVEAU, CRÉDITS)
    const int ownIdx=ownsBike(bike)?bike:(ownsBike(lastOwnedBike)?lastOwnedBike:STARTER_BIKE);
    const bool hasCrew=(crew>=0&&crew<CREW_COUNT);
    const CrewSpec* cr=hasCrew?&crewList()[size_t(crew)]:nullptr;
    {
        const float cw=450, ch=114, cx=u.W-M-cw, cy=28;
        const bool ov=!panel&&over(cx,cy,cw,ch);
        if(ov&&click) open(STATS);
        ugFrame(u,cx,cy,cw,ch,in,12,ov?GOLD(1):UG_CYAN(1),UG_BG(1));
        const int lvl=1+totalRep()/300;
        const int stars=std::clamp(1+totalRep()/500,1,5);
        u.text("PILOTE : "+myName,cx+22,cy+36,24,W(in),BLACK_I,0,1);
        u.text("REP :",cx+22,cy+68,20,W(.78f*in),BOLD_I,0,1);
        ugStars(u,cx+80,cy+68,16,stars,5,in);
        u.text("NIVEAU "+std::to_string(lvl),cx+208,cy+68,20,W(.94f*in),BOLD_I,0,1);
        u.text("CRÉDITS : "+moneyText(cash()),cx+22,cy+98,22,GREEN(in),BLACK_I,0,1);
        // Helmet / Pilot Avatar Badge
        const float ax=cx+cw-96, ay=cy+15, as=82;
        u.box(ax,ay,as,as,UG_DARK(.95f*in),10);
        u.box(ax,ay,as,as,UG_CYAN(.75f*in),10,0,2);
        u.box(ax+18,ay+14,46,42,W(.85f*in),18);
        u.box(ax+24,ay+24,34,16,UG_DARK(.95f*in),6);
        u.box(ax+14,ay+56,54,18,hasCrew?rgb(cr->hex,.95f*in):UG_CYAN(.85f*in),6);
        // Live 24h Riviera Day/Night Clock pill right below Pilot Profile Card (click or press T to jump phase)
        const float ty=cy+ch+12, th=40;
        const bool tov=!panel&&over(cx,ty,cw,th);
        if(tov&&click){ setTod(tod+1); sound.play(Sound::CLICK); say(dayClockText(),1.8f); }
        ugFrame(u,cx,ty,cw,th,in,8,tov?GOLD(1):UG_CYAN(.72f),UG_DARK(.90f));
        u.text(dayClockText(),cx+18,ty+27,20,GOLD(in),BLACK_I,0,1);
        u.text(cycleModeName(cycleMode),cx+cw-18,ty+27,15,tov?W(in):UG_CYAN(.88f*in),BOLD_I,2,1);
    }

    // ---- Left Navigation Panel (9 rows inside glowing cyan Underground frame)
    const int doneM=missionsDoneCount();
    const auto&L=trackList();
    struct MRow { const char* label; std::string val; };
    const MRow rows[9]={
        {"MODE CARRIÈRE",            doneM>=int(missionList().size())?"ROI D'AZURIA · 20/20 · REVANCHE":doneM>0?("NIV. "+std::to_string(1+totalRep()/300)+" · SAUVEGARDÉ"):("DÉBUTER · NINETEEN 500")},
        {"BALADE LIBRE",             "CHOISIR CIRCUIT & MOTO"},
        {"COURSE RAPIDE",            std::string("< ")+modeName(gameMode)+" >"},
        {"GARAGE & PERSONNALISATION","APERÇU MOTOS"},
        {"CARTE DU MONDE & GPS",     "AZURIA BAY + A8 + VILLAGE"},
        {"MISSIONS CARRIÈRE",        std::to_string(doneM)+" / "+std::to_string(missionList().size())},
        {"GANGS DE MOTARDS",         hasCrew?cr->name:"AUCUN GANG"},
        {"OPTIONS & RÉGLAGES",       cycleModeName(cycleMode)},
        {"QUITTER",                  ""}
    };
    const float fx=M+sl, fy=254, fw=500, fh=568;
    ugFrame(u,fx,fy,fw,fh,in,12,UG_CYAN(1),UG_BG(1));
    const float rx=fx+18, rw=fw-36, ry0=fy+18, rh=52, rstep=60;
    for(int i=0;i<9;i++){
        const float ry=ry0+i*rstep;
        const bool ov=!panel&&over(rx,ry,rw,rh);
        if(ov){ if(homeRow!=i) homeRow=i; if(click&&wipe<0) homeAction(i,0); }
        const bool sel=(homeRow==i);
        if(sel){
            u.box(rx-2,ry-2,rw+4,rh+4,UG_CYAN(.26f*in),9,10);
            u.box(rx,ry,rw,rh,UG_SEL(in),7);
            u.box(rx,ry,rw,rh,UG_CYAN(in),7,0,2.2f);
            u.box(rx,ry+8,5,rh-16,UG_CYAN(in),2);
        } else {
            u.box(rx,ry,rw,rh,UG_DARK((ov?.85f:.66f)*in),7);
            u.box(rx,ry,rw,rh,UG_STEEL(in),7,0,1.2f);
        }
        u.text(rows[i].label,rx+18,ry+34,24,W((sel?1.f:.90f)*in),BLACK_I,0,.5f);
        if(i==0&&sel) u.text(">",rx+rw-18,ry+36,30,UG_CYAN(in),BLACK_I,2);
        else if(rows[i].val.size()){
            float vs=16.5f;
            if(u.width(rows[i].val,vs,BOLD_I)>210) vs*=210/u.width(rows[i].val,vs,BOLD_I);
            u.text(rows[i].val,rx+rw-16,ry+33,vs,sel?UG_CYAN(in):W(.58f*in),BOLD_I,2);
        }
    }

    // ---- Bottom-Right: Bike Stats Card (MOTO : ..., VITESSE MAX, ACCÉLÉRATION, MANIABILITÉ, NITRO)
    ugBikeCard(u,u.W-M-408,u.H-62-22-204,408,ownIdx,tuningOf(ownIdx),crew,in);

    // ---- Bottom Footer Bar (Controls + Now Playing Song & BPM)
    const RadioStation&rs=radioList()[size_t(radioIdx)];
    const bool playing=(radioIdx!=RADIO_OFF_IDX()&&sound.musicOn>.5f);
    bool radClick=false;
    ugFooter(u,{{"ENTER","SÉLECTIONNER"},{"B","GARAGE"},{"TAB","CARTE GPS"},{"J/K","RADIO"}},rs,playing,sound.songBpm.load(),in,&radClick,!panel,mouse,click);
    if(radClick) setRadio(radioIdx+1,true);

    if(panel==LEAVE) drawLeave(u);
}

// ================================================================ BALADE LIBRE & COURSE RAPIDE (CHOISIR CIRCUIT, MODE & MOTO)
void Game::drawFreeRide(UI&u){
    const float M=72, in=1.f;
    u.fade(0,0,u.W,u.H,UG_DARK(.88f),UG_DARK(.88f));
    ugLogo(u,M,24,420,in);
    ugFrame(u,u.W-M-460,34,460,66,in,10,UG_CYAN(1),UG_BG(1));
    u.text(freeIsRace?"COURSE RAPIDE  ·  CIRCUIT & MOTO":"BALADE LIBRE  ·  MODE EXPLORATION",u.W-M-230,75,22,UG_CYAN(in),BLACK_I,1,1.5f);

    const auto&L=trackList();
    const int rMode=freeIsRace?1:-1, rTod=freeIsRace?2:1, rBike=freeIsRace?3:2, rGo=freeIsRace?4:3;
    // Section 1: Circuit, Mode (if Course Rapide) & Heure du jour
    const float sx=M, sy=222, sw=u.W-2*M, sh=332;
    ugFrame(u,sx,sy,sw,sh,in,12,freeRow<=rTod?UG_CYAN(1):UG_STEEL(1),UG_BG(1));
    u.text(freeIsRace?"1. CIRCUIT, MODE & HEURE":"1. CHOISIR LE CIRCUIT & L'HEURE",sx+26,sy+38,24,freeRow<=rTod?UG_CYAN(in):W(.85f),BLACK_I,0,1.5f);

    if(freeIsRace){
        const float mx=sx+sw-720, my=sy+14, mw=320, mh=40;
        const bool ov=over(mx,my,mw,mh), sel=(freeRow==rMode);
        if(ov){ freeRow=rMode; if(click){ gameMode=(gameMode+1)%MODE_COUNT; if(gameMode==MODE_ROAM) gameMode=MODE_CIRCUIT; sound.play(Sound::CLICK); } }
        ugFrame(u,mx,my,mw,mh,in,8,sel?GOLD(1):UG_CYAN(.75f),sel?UG_SEL(1):UG_DARK(1));
        u.text("MODE : <  "+std::string(modeName(gameMode))+"  >",mx+mw/2,my+27,20,sel?W(in):GOLD(in),BLACK_I,1,1);
    }

    // Time of Day pill top-right inside Section 1
    {
        const float tx=sx+sw-380, ty=sy+14, tw=356, th=40;
        const bool ov=over(tx,ty,tw,th), sel=(freeRow==rTod);
        if(ov){ freeRow=rTod; if(click){ setTod(tod+1); sound.play(Sound::CLICK); } }
        ugFrame(u,tx,ty,tw,th,in,8,sel?GOLD(1):UG_CYAN(.7f),sel?UG_SEL(1):UG_DARK(1));
        u.text("<  "+dayClockText()+"  >",tx+tw/2,ty+27,20,sel?GOLD(in):W(in),BLACK_I,1,1);
    }

    const int N=int(L.size()); const float gap=20, cw=(sw-52-(N-1)*gap)/N, ch=228, cy=sy+66;
    for(int i=0;i<N;i++){
        const bool sel=(i==pick); const float cx=sx+26+i*(cw+gap);
        const bool ov=over(cx,cy,cw,ch);
        if(ov&&click){ freeRow=0; pick=i; sound.play(Sound::CLICK); }
        u.pic(i,cx,cy,cw,ch,9,simd_make_float4(1,1,1,sel?1.f:.62f));
        u.box(cx,cy,cw,ch,UG_DARK(sel?.25f:.62f),9);
        if(sel) ugFrame(u,cx-2,cy-2,cw+4,ch+4,in,10,freeRow==0?GOLD(1):UG_CYAN(1),make_float4(0,0,0,0));
        else u.box(cx,cy,cw,ch,UG_STEEL(in),9,0,1.5f);
        u.box(cx,cy+ch-66,cw,66,UG_DARK(.86f),6);
        u.text(L[size_t(i)].name,cx+16,cy+ch-34,24,sel?UG_CYAN(in):W(.92f),BLACK_I);
        const char*sub=(i==0)?"AZURIA BAY + A8 + DRAG 1000M":(i==1)?"VILLAGE AMÉRICAIN":(i==2)?"CANYON DÉSERT":"MONTAGNE TOUGE";
        u.text(sub,cx+16,cy+ch-12,16,W(.78f),BOLD_I);
    }

    // Section 2: Choisir sa Moto (toutes débloquées en Balade Libre / Course Rapide!)
    const float by=sy+sh+22, bh=340;
    ugFrame(u,sx,by,sw,bh,in,12,freeRow==rBike?UG_CYAN(1):UG_STEEL(1),UG_BG(1));
    u.text("2. CHOISIR SA MOTO (TOUTES DISPONIBLES)",sx+26,by+38,24,freeRow==rBike?UG_CYAN(in):W(.85f),BLACK_I,0,1.5f);

    const int NB=BIKES(); const float bgap=16, bw=(sw-52-440-(NB-1)*bgap)/NB, bcy=by+64, bch=180;
    for(int i=0;i<NB;i++){
        const BikeSpec&B=bikeList()[size_t(i)];
        const bool sel=(i==freeBikeIdx); const float bx=sx+26+i*(bw+bgap);
        const bool ov=over(bx,bcy,bw,bch);
        if(ov&&click){ freeRow=rBike; freeBikeIdx=i; sound.play(Sound::CLICK); }
        if(sel) ugFrame(u,bx,bcy,bw,bch,in,10,freeRow==rBike?GOLD(1):UG_CYAN(1),UG_SEL(.92f));
        else { u.box(bx,bcy,bw,bch,UG_DARK(.82f),10); u.box(bx,bcy,bw,bch,UG_STEEL(in),10,0,1.5f); }
        u.text(B.name,bx+bw/2,bcy+46,23,sel?W(in):UG_CYAN(in),BLACK_I,1);
        u.text(upper(B.kind),bx+bw/2,bcy+74,16,W(.72f),BOLD_I,1);
        const BikeBench F=benchBike(i,tuningOf(i),crew);
        char sp[24]; snprintf(sp,sizeof sp,"%.0f KM/H",F.topKmh);
        u.text(sp,bx+bw/2,bcy+118,26,W(in),BLACK_I,1);
        ugSegBar(u,bx+16,bcy+136,bw-32,10,std::clamp((F.topKmh-170)/160,.15f,1.f),sel?W(1):UG_CYAN(1),in,8);
    }

    // Live Bike Stats Card on right side of Section 2
    ugBikeCard(u,sx+sw-436,by+52,410,freeBikeIdx,tuningOf(freeBikeIdx),crew,in);

    // Launch CTA Button
    {
        const float lw=380, lh=58, lx=sx+26, ly=by+bh-76;
        const bool ov=over(lx,ly,lw,lh), sel=(freeRow==rGo||ov);
        if(ov&&click&&wipe<0){ launchFreeRide(); return; }
        ugFrame(u,lx,ly,lw,lh,in,10,sel?GREEN(1):UG_CYAN(1),sel?rgb(0x12784A,.95f):UG_SEL(1));
        u.text(freeIsRace?"LANCER LA COURSE >":"LANCER LA BALADE >",lx+lw/2,ly+38,26,W(in),BLACK_I,1,1);
    }

    const RadioStation&rs=radioList()[size_t(radioIdx)];
    const bool playing=(radioIdx!=RADIO_OFF_IDX()&&sound.musicOn>.5f);
    bool radClick=false;
    ugFooter(u,{{"ENTER","CONFIRMER"},{"SPACE","LANCER"},{"UP DOWN","SECTION"},{"< >","CHANGER"},{"ESC","RETOUR"}},rs,playing,sound.songBpm.load(),in,&radClick,true,mouse,click);
    if(radClick) setRadio(radioIdx+1,true);
}

// ================================================================ CITY SHOPS (SHED) — Paint/Look, Performance+Dyno, Neon+Magazine
void Game::drawShed(UI&u){
    if(panel==MAGAZINE){ drawMagazine(u); return; }
    const float in=smooth01(pageT/.6f), sl=(1-in)*-60, f=smooth01(since/.28f);
    const BikeSpec&B=bikeList()[size_t(bike)];
    const bool hasDraft=(styleDraftOn&&styleDraftBike==bike);
    const Tuning tu=hasDraft?styleDraftTune:tuningOf(bike);
    const int curPaint=hasDraft?styleDraftPaint:paintNow(bike);
    const BikeBench B0=benchBike(bike,Tuning{},crew);
    const BikeBench F=benchBike(bike,tu,crew);
    Tuning previewT=tu; if(garageTab==1&&garageRow<UP_COUNT&&tu.level[garageRow]<3) previewT.level[garageRow]++;
    const BikeBench FP=benchBike(bike,previewT,crew);
    const float stars=starRatingOf(tu, curPaint);
    u.fade(0,0,u.W*.64f,u.H,UG_DARK(.90f*in),K(0)); u.fade(0,u.H*.68f,u.W,u.H*.32f,K(0),UG_DARK(.90f*in),true);
    const char* shopBanner=shopKind==0?"ATELIER MASSÉNA  ·  PEINTURE, VINYLES & LOOK":shopKind==1?"GARAGE JEAN-MÉDECIN  ·  PERFORMANCE & BANC DYNO":shopKind==2?"NEON & CUSTOM CIMIEZ  ·  NÉONS, JANTES & MAG":"APERÇU · ACHATS DANS LES ATELIERS EN VILLE";
    const float4 shopAccent=shopKind==0?rgb(0xFF4FBF,in):shopKind==1?UG_CYAN(in):shopKind==2?rgb(0x9D4CFF,in):UG_CYAN(in);
    { const float lh=ugLogo(u,72+sl,20,340,in); u.box(72+sl,20+lh+8,62,5,shopAccent,2); u.text(shopBanner,148+sl,20+lh+16,21,W(.92f*in),BOLD_I,0,2.5f); }
    // Top right: Cash + Visual Star Rating + Shop Bay Indicator
    { const float y=34; float rx=u.W-72;
      static const char*const TABS[3]={"PEINTURE & LOOK","PERF & DYNO","NÉON & MAG"};
      for(int i=2;i>=0;i--){
          const bool lockedBay=(shopKind>=0&&i!=shopKind);
          const float w=u.width(TABS[i],19,BOLD_I,1)+28; rx-=w;
          const bool on=garageTab==i, ov=!lockedBay&&over(rx,y,w,44);
          if(ov&&click){ garageTab=i; garageRow=0; sound.play(Sound::CLICK); }
          ugFrame(u,rx,y,w,44,in,8,on?shopAccent:(lockedBay?UG_STEEL(.4f):UG_STEEL(1)),on?UG_SEL(1):UG_DARK(lockedBay?.45f:.85f));
          u.text(TABS[i],rx+w/2,y+29,19,on?W(in):W((lockedBay?.32f:.88f)*in),BLACK_I,1);
          rx-=10;
      }
      // Visual Star Rating pill (0.5★..5.0★)
      char stStr[32]; snprintf(stStr,sizeof stStr,"★ %.1f / 5.0",stars);
      float sw=u.width(stStr,24,BLACK_I)+30; rx-=sw+10;
      ugFrame(u,rx,y,sw,44,in,8,GOLD(1),UG_DARK(1)); u.text(stStr,rx+sw/2,y+30,24,GOLD(in),BLACK_I,1);
      const std::string cstr=moneyText(cash()); float cw=u.width(cstr,26,BLACK_I)+32; rx-=cw+10;
      ugFrame(u,rx,y,cw,44,in,8,GREEN(1),UG_DARK(1)); u.text(cstr,rx+cw/2,y+30,26,GREEN(in),BLACK_I,1); }

    const float tx=72+sl; float y=184;
    const bool owned=ownsBike(bike);
    u.text(upper(B.kind)+(owned?"  ·  POSSÉDÉE":"  ·  CONCESSION ("+moneyText(bikePrice(bike))+")"),tx,y,21,owned?UG_CYAN(in*f):GOLD(in*f),BOLD_I,0,2.5f);
    u.text(B.name,tx-3-(1-f)*46,y+66,76,W(in*f),BLACK_I);
    u.text(B.line,tx,y+98,21,W(.82f*in*f),MEDIUM_I);

    // Live tuned performance bars + Stock vs Prepared deltas inside Underground glass card
    ugFrame(u,tx,300,670,194,in,11,UG_CYAN(.7f),UG_BG(1));
    char b[5][28], dlt[5][24];
    snprintf(b[0],28,"%.0f KM/H",F.topKmh);
    snprintf(b[1],28,"%.2f S",F.sprint0100);
    snprintf(b[2],28,"%.1f M",F.stop100);
    snprintf(b[3],28,"%.1f M",F.cornerR);
    snprintf(b[4],28,"%d BOUT.",int(F.nosBottles));
    const float diff[5]={F.topKmh-B0.topKmh, F.sprint0100-B0.sprint0100, F.stop100-B0.stop100, F.cornerR-B0.cornerR, F.nosBottles-B0.nosBottles};
    const bool better[5]={diff[0]>.4f, diff[1]<-.02f, diff[2]<-.15f, diff[3]<-.15f, diff[4]>.5f};
    const bool worse[5]={diff[0]<-.4f, diff[1]>.02f, diff[2]>.15f, diff[3]>.15f, false};
    snprintf(dlt[0],24,"%+.0f",diff[0]);
    snprintf(dlt[1],24,"%+.2f",diff[1]);
    snprintf(dlt[2],24,"%+.1f",diff[2]);
    snprintf(dlt[3],24,"%+.1f",diff[3]);
    snprintf(dlt[4],24,"%+.0f",diff[4]);
    const char*const sn[5]={"VITESSE MAX","0 À 100","100 À 0","COURBE 100","NITRO"};
    const float to[5]={(F.topKmh-160)/180,(4.6f-F.sprint0100)/2.4f,(36.f-F.stop100)/20.f,(44.f-F.cornerR)/26.f,F.nosBottles/4.f};
    const float tp[5]={(FP.topKmh-160)/180,(4.6f-FP.sprint0100)/2.4f,(36.f-FP.stop100)/20.f,(44.f-FP.cornerR)/26.f,FP.nosBottles/4.f};
    y=334;
    for(int i=0;i<5;i++,y+=34){
        bar[i]+=(std::clamp(to[i],.06f,1.f)-bar[i])*.18f;
        float pv=std::clamp(tp[i],.06f,1.f);
        u.text(sn[i],tx+18,y,19,W(.78f*in),BOLD_I,0,1);
        u.box(tx+168,y-13,276,11,W(.14f*in),3);
        if(garageTab==1&&pv>bar[i]+.005f) u.box(tx+168,y-13,276*pv,11,GREEN(.75f*in),3);
        u.box(tx+168,y-13,276*bar[i],11,UG_CYAN(in),3);
        u.text(b[i],tx+460,y+1,20,i==4?UG_CYAN(.95f*in*f):W(.94f*in*f),BOLD_I);
        if(better[i]||worse[i]) u.text(dlt[i],tx+654,y+1,18,better[i]?GREEN(.95f*in):GOLD(.92f*in),BLACK_I,2);
    }

    // Active Shop Content (y = 508 .. 895)
    if(garageTab==0){
        const auto&P=paintList(); const auto&AC=accentList(); const int now=curPaint;
        // Quick paint swatches strip + 6 customisation rows (Paint, Finish, Vinyl, Accent, Rims, Drag Swingarm)
        ugFrame(u,tx,508,670,96,in,10,shopAccent,UG_BG(1));
        u.text("TEINTE DE BASE (12 COULEURS)  ·  "+std::string(P[size_t(now)].name),tx+18,532,18,shopAccent,BOLD_I,0,1.5f);
        for(int i=0;i<int(P.size());i++){
            float px=tx+20+i*53, py=568, s=i==now?38:30;
            float3 c=P[size_t(i)].paint; float m=std::max(c.x,std::max(c.y,c.z)); c*=std::max(1.f,.055f/m);
            if(over(px-4,py-22,46,44)&&click&&wipe<0){
                if(!styleDraftOn||styleDraftBike!=bike) styleBeginDraft();
                styleDraftPaint=i; sound.play(Sound::CLICK);
            }
            if(i==now) u.box(px-4,py-s/2-4,s+8,s+8,W(in),4);
            u.box(px,py-s/2,s,s,make_float4(c,in),3);
            if(i!=now) u.box(px,py-s/2,s,s,W(.32f*in),3,0,1.2f);
        }
        struct PRow { const char* name; std::string val; uint32_t hex; };
        const PRow pr[6]={
            {"COULEUR CARROSSERIE",  P[size_t(now)].name,                      0xFF4FBF},
            {"FINITION PEINTURE",    finishName(tu.finish),                    tu.finish>=3?0x00E5FFu:0xDCE6F2u},
            {"VINYLE / DÉCAL 2000s", vinylName(tu.vinyl),                      AC[size_t(tu.vinylCol)].hex},
            {"COULEUR VINYLE / NACRE",AC[size_t(tu.vinylCol)].name,            AC[size_t(tu.vinylCol)].hex},
            {"JANTES ANODISÉES",     tu.rimCol==0?"ORIGINE":AC[size_t(tu.rimCol)].name, tu.rimCol==0?0x708090u:AC[size_t(tu.rimCol)].hex},
            {"BRAS OSCILLANT DRAG",  swingarmName(tu.swingarm),                tu.swingarm>0?0xFF8C1Au:0x607080u},
        };
        y=614; const float rw=670, rh=42;
        for(int i=0;i<6;i++){
            const float py=y+i*46; bool on=i==garageRow, ov=over(tx,py,rw,rh);
            if(ov&&click&&wipe<0){ garageRow=i; Keys kk; kk.pressed={K_ENTER}; shedPage(kk,0,false); }
            if(on) ugFrame(u,tx,py,rw,rh,in,7,shopAccent,UG_SEL(1));
            else { u.box(tx,py,rw,rh,UG_DARK((ov?.85f:.72f)*in),7); u.box(tx,py,rw,rh,UG_STEEL(in),7,0,1.1f); }
            u.box(tx+14,py+10,22,22,rgb(pr[i].hex,in),4);
            const int cost=styleCost(0,i);
            u.text(pr[i].name+(cost?"  "+moneyText(cost):""),tx+48,py+28,18,W(in),BLACK_I);
            u.text("<  "+pr[i].val+"  >",tx+rw-16,py+28,20,UG_CYAN(in),BOLD_I,2);
        }
    } else if(garageTab==1){
        y=504; const float pw=670, ph=39, step=42;
        for(int i=0;i<UP_COUNT;i++){
            const float py=y+i*step; bool on=i==garageRow, ov=over(tx,py,pw,ph);
            if(ov&&click&&wipe<0){ garageRow=i; Keys kk; kk.pressed={K_ENTER}; shedPage(kk,0,false); }
            int lv=tu.level[i], cost=partCost(i,lv+1);
            if(on) ugFrame(u,tx,py,pw,ph,in,7,UG_CYAN(1),UG_SEL(1));
            else { u.box(tx,py,pw,ph,UG_DARK((ov?.85f:.72f)*in),7); u.box(tx,py,pw,ph,UG_STEEL(in),7,0,1.1f); }
            u.text(partName(i),tx+16,py+26,20,W(in),BLACK_I);
            for(int s=0;s<3;s++) u.box(tx+226+s*24,py+12,18,14,s<lv?GREEN(in):W(.18f*in),2);
            u.text(stageName(lv),tx+316,py+26,17,W(.82f*in),BOLD_I);
            std::string right=lv>=3?"MAX":(moneyText(cost)+"  [AMÉLIORER]");
            u.text(right,tx+pw-14,py+26,19,lv>=3?GREEN(in):(cash()>=cost?GOLD(in):RED(in)),BLACK_I,2);
        }
        // Dyno Sliders (Rows 5 & 6): Gear Ratio & Suspension
        const char* const dNames[2]={"DYNO · RAPPORTS BOÎTE","DYNO · SUSPENSIONS"};
        const char* const dLo[2]={"ACCÉL / DRAG","SOUPLE / STUNT"};
        const char* const dHi[2]={"V.MAX / ROUTE","FERME / PISTE"};
        const float dVal[2]={tu.gearRatio, tu.suspStiff};
        for(int k=0;k<2;k++){
            const int rowIdx=UP_COUNT+k; const float py=y+rowIdx*step+3;
            bool on=rowIdx==garageRow, ov=over(tx,py,pw,ph);
            if(ov&&click&&wipe<0){ garageRow=rowIdx; Keys kk; kk.pressed={K_ENTER}; shedPage(kk,0,false); }
            if(on) ugFrame(u,tx,py,pw,ph,in,7,GOLD(1),UG_SEL(1));
            else { u.box(tx,py,pw,ph,UG_DARK((ov?.85f:.72f)*in),7); u.box(tx,py,pw,ph,UG_STEEL(in),7,0,1.1f); }
            u.text(dNames[k],tx+16,py+26,18,GOLD(in),BLACK_I);
            const float sx0=tx+330, sw=200, mid=sx0+sw*.5f;
            u.text(dLo[k],sx0-8,py+25,13,W(.68f*in),BOLD,2);
            u.box(sx0,py+15,sw,10,W(.18f*in),5);
            u.box(mid-1,py+11,2,18,W(.45f*in),1);
            const float kn=sx0+((dVal[k]+1.f)*.5f)*sw;
            u.box(kn-7,py+9,14,22,UG_CYAN(in),4);
            u.text(dHi[k],sx0+sw+8,py+25,13,W(.68f*in),BOLD);
        }
        // Dyno ECU Boost Map (Row 7) & Exhaust Pops/Anti-Lag Mode (Row 8)
        const char* const eNames[2]={"DYNO · CARTO TURBO","ÉCHAPPEMENT · FLAMMES"};
        const std::string eVals[2]={boostMapName(tu.boostMap), exhaustModeName(tu.exhaustMode)};
        const uint32_t eHex[2]={tu.boostMap==2?0xFF5A1Fu:(tu.boostMap==0?0x28F068u:0x00E5FFu), tu.exhaustMode==2?0xFF2860u:(tu.exhaustMode==1?0xFFB020u:0x708090u)};
        for(int k=0;k<2;k++){
            const int rowIdx=UP_COUNT+2+k; const float py=y+rowIdx*step+6;
            bool on=rowIdx==garageRow, ov=over(tx,py,pw,ph);
            if(ov&&click&&wipe<0){ garageRow=rowIdx; Keys kk; kk.pressed={K_ENTER}; shedPage(kk,0,false); }
            if(on) ugFrame(u,tx,py,pw,ph,in,7,rgb(eHex[k],1),UG_SEL(1));
            else { u.box(tx,py,pw,ph,UG_DARK((ov?.85f:.72f)*in),7); u.box(tx,py,pw,ph,UG_STEEL(in),7,0,1.1f); }
            u.box(tx+14,py+10,20,20,rgb(eHex[k],in),4);
            u.text(eNames[k],tx+44,py+26,18,W(in),BLACK_I);
            u.text("<  "+eVals[k]+"  >",tx+pw-14,py+26,18,rgb(eHex[k],in),BOLD_I,2);
        }
        // Live Dyno Test Bench Graph (Right side panel showing Stock vs Prepared/Preview HP & Torque curves + Tradeoff hint)
        const float dx=u.W-530, dy=452, dw=458, dh=418;
        const bool dDirty=dynoDirty();
        ugFrame(u,dx,dy,dw,dh,in,11,dDirty?GOLD(.95f):UG_CYAN(.9f),UG_DARK(.92f));
        const BikeSpec BS=tunedBike(bike,Tuning{},crew);
        const BikeSpec BT=tunedBike(bike,tu,crew);
        const float pScale=std::clamp(BT.power/std::max(1.f,BS.power),.85f,1.45f);
        char dynoHdr[96];
        snprintf(dynoHdr,sizeof dynoHdr,"%s  ·  %.0f / %d TR/MIN",dDirty?"APERÇU DYNO":"BANC DYNO",bikeRpm(bike,revs),bikeRedline(bike));
        u.text(dynoHdr,dx+18,dy+30,20,dDirty?GOLD(in):UG_CYAN(in),BLACK_I,0,1);
        const float gx=dx+24, gy=dy+48, gw=dw-48, gh=160;
        u.box(gx,gy,gw,gh,rgb(0x030810,.95f),6);
        for(int g=1;g<=4;g++){
            u.line({simd_make_float2(gx,gy+gh*g/5.f),simd_make_float2(gx+gw,gy+gh*g/5.f)},1.f,W(.10f*in));
            u.line({simd_make_float2(gx+gw*g/5.f,gy),simd_make_float2(gx+gw*g/5.f,gy+gh)},1.f,W(.10f*in));
        }
        std::vector<float2> hp0Pts, hpPts, tqPts;
        const auto& motor=motorFeel(BT.engine);
        for(int s=0;s<=40;s++){
            const float uR=float(s)/40.f;
            const float tq0=motor.pullAt(uR)*.56f;
            const float hp0=tq0*uR;
            const float tqN=tq0*pScale, hpN=hp0*pScale;
            hp0Pts.push_back(simd_make_float2(gx+uR*gw, gy+gh-std::clamp(hp0,.05f,.96f)*gh));
            hpPts.push_back(simd_make_float2(gx+uR*gw, gy+gh-std::clamp(hpN,.05f,.96f)*gh));
            tqPts.push_back(simd_make_float2(gx+uR*gw, gy+gh-std::clamp(tqN,.05f,.96f)*gh));
        }
        if(fabsf(pScale-1.f)>.015f) u.line(hp0Pts,2.0f,W(.30f*in));
        u.line(tqPts,3.0f,GOLD(.90f*in));
        u.line(hpPts,3.6f,dDirty?GREEN(.98f*in):UG_CYAN(.98f*in));
        const float revX=gx+std::clamp(revs,0.f,1.f)*gw;
        u.line({simd_make_float2(revX,gy),simd_make_float2(revX,gy+gh)},2.2f,RED(.85f*in));
        u.text("PUISSANCE",dx+24,dy+230,15,dDirty?GREEN(in):UG_CYAN(in),BOLD);
        u.text("COUPLE",dx+126,dy+230,15,GOLD(in),BOLD);
        if(fabsf(pScale-1.f)>.015f) u.text("ORIGINE",dx+208,dy+230,15,W(.50f*in),BOLD);
        u.text(exhaustModeName(tu.exhaustMode),dx+dw-24,dy+230,14.5f,rgb(eHex[1],in),BOLD_I,2);
        // Stock vs Prepared / Preview deterministic bench comparison readout
        u.box(dx+18,dy+242,dw-36,78,rgb(0x050C17,.88f),6);
        u.box(dx+18,dy+242,dw-36,78,dDirty?GOLD(.85f*in):UG_STEEL(.75f*in),6,0,1.f);
        u.text(dDirty?"ORIGINE  ->  APERÇU DYNO (NON SAUVÉ)":"COMPARATIF ORIGINE  ->  PRÉPA",dx+28,dy+263,14.5f,GOLD(.95f*in),BLACK_I,0,1);
        char cmp1[96], cmp2[96];
        snprintf(cmp1,sizeof cmp1,"0-100 : %.2fs -> %.2fs   ·   R80 : +%.0f -> +%.0f",B0.sprint0100,F.sprint0100,B0.roll80,F.roll80);
        snprintf(cmp2,sizeof cmp2,"100-0 : %.1fm -> %.1fm   ·   R100 : %.1fm -> %.1fm",B0.stop100,F.stop100,B0.cornerR,F.cornerR);
        u.text(cmp1,dx+28,dy+287,15.5f,W(.92f*in),BOLD_I);
        u.text(cmp2,dx+28,dy+310,15.5f,UG_CYAN(.92f*in),BOLD_I);
        // Clear mechanical tradeoff hint for the focused row
        u.box(dx+18,dy+328,dw-36,76,rgb(0x071222,.92f),6);
        u.box(dx+18,dy+328,dw-36,76,UG_CYAN(.45f*in),6,0,1.f);
        u.text("EFFET MÉCANIQUE",dx+28,dy+348,13.5f,UG_CYAN(.95f*in),BLACK_I,0,1.5f);
        const std::string hint=dynoRowHint(garageRow,tu);
        const size_t cutAt=hint.size()>46?hint.rfind(' ',46):std::string::npos;
        if(cutAt!=std::string::npos){
            const std::string l1=hint.substr(0,cutAt), l2=hint.substr(cutAt+1);
            const float f1=14.5f*std::min(1.f,(dw-56.f)/std::max(1.f,u.width(l1,14.5f,MEDIUM)));
            const float f2=14.5f*std::min(1.f,(dw-56.f)/std::max(1.f,u.width(l2,14.5f,MEDIUM)));
            u.text(l1,dx+28,dy+371,f1,W(.92f*in),MEDIUM);
            u.text(l2,dx+28,dy+393,f2,W(.85f*in),MEDIUM);
        } else {
            const float f1=14.5f*std::min(1.f,(dw-56.f)/std::max(1.f,u.width(hint,14.5f,MEDIUM)));
            u.text(hint,dx+28,dy+376,f1,W(.92f*in),MEDIUM);
        }
    } else {
        y=516; const float vw=670, vh=54;
        struct VRow { const char* name; std::string val; uint32_t hex; };
        const VRow vr[5]={
            {"NÉON SOUS CHÂSSIS 3D",  neonList()[size_t(tu.neon)].name,           neonList()[size_t(tu.neon)].hex},
            {"SYNCHRO NÉON",          neonModeName(tu.neonMode),                  tu.neonMode==1?0xFF28B8u:tu.neonMode==2?0xFF8C1Au:0x00E5FFu},
            {"NÉONS DE JANTES 3D",    tu.rimNeon?"ACTIF (AV + AR)":"DÉSACTIVÉ",   tu.rimNeon?neonList()[size_t(std::max(1,tu.neon))].hex:0x404854u},
            {"FLAMME ÉCHAPPEMENT NOS",flameList()[size_t(tu.flame)].name,         flameList()[size_t(tu.flame)].hex},
            {"HEURE DE LA VILLE",     dayClockText(),                             tod==TOD_NIGHT?0x1A6BFFu:tod==TOD_SUNSET?0xFF7B20u:tod==TOD_MORNING?0xFFA854u:0x44C8FFu}
        };
        for(int i=0;i<5;i++){
            const float py=y+i*62; bool on=i==garageRow, ov=over(tx,py,vw,vh);
            if(ov&&click&&wipe<0){ garageRow=i; Keys kk; kk.pressed={K_ENTER}; shedPage(kk,0,false); }
            if(on) ugFrame(u,tx,py,vw,vh,in,9,shopAccent,UG_SEL(1));
            else { u.box(tx,py,vw,vh,UG_DARK((ov?.85f:.72f)*in),9); u.box(tx,py,vw,vh,UG_STEEL(in),9,0,1.2f); }
            u.box(tx+16,py+12,30,30,rgb(vr[i].hex,in),5);
            const int cost=styleCost(2,i);
            u.text(vr[i].name+(cost?"  "+moneyText(cost):""),tx+60,py+34,19,W(in),BLACK_I);
            u.text("<  "+vr[i].val+"  >",tx+vw-18,py+34,22,UG_CYAN(in),BOLD_I,2);
        }
        // Magazine Cover Showcase card on right
        const int stT=starTierOf(stars);
        const float mx=u.W-500, my=540, mw=428, mh=220;
        ugFrame(u,mx,my,mw,mh,in,11,GOLD(.9f),UG_DARK(.90f));
        u.text("NOTE VISUELLE & MAGAZINES",mx+20,my+34,21,GOLD(in),BLACK_I,0,1.5f);
        std::string starIcons; for(int k=1;k<=5;k++) starIcons+=(k<=stT?"★ ":"☆ ");
        u.text(starIcons,mx+20,my+76,34,GOLD(in),BLACK_I);
        char nxt[96];
        int earned=0;
        while(earned<int(magCovers().size())&&save.get("mag_"+std::to_string(magCovers()[earned].stars))>0) ++earned;
        if(earned<int(magCovers().size())) snprintf(nxt,sizeof nxt,"Objectif · %d★ et %d missions terminées",earned+2,coverRequirement(earned));
        else if(stT<5) snprintf(nxt,sizeof nxt,"Prochaine couverture : %d★ (actuel %.1f★)",std::max(2,stT+1),stars);
        else snprintf(nxt,sizeof nxt,"5.0★ LÉGENDE ! Toutes les couvertures débloquées !");
        u.text(nxt,mx+20,my+114,18,W(.88f*in),MEDIUM);
        if(earned>0){
            const float bx=mx+20, by=my+144, bw=mw-40, bh=50;
            const bool hov=over(bx,by,bw,bh), sel=(garageRow==5||hov);
            if(hov&&click&&wipe<0){ magTier=earned-1; panel=MAGAZINE; sound.play(Sound::CHIME,.8f); }
            ugFrame(u,bx,by,bw,bh,in,8,sel?W(1):GOLD(1),sel?rgb(0x9C6B08,.95f):UG_SEL(1));
            u.text("VOIR COUVERTURE MAGAZINE ★",bx+bw/2,by+33,21,W(in),BLACK_I,1);
        } else {
            u.text("Ajoute peinture, vinyle, néons ou jantes pour atteindre 2★",mx+20,my+158,17,UG_CYAN(.85f*in),SEMI);
        }
    }

    // Bottom bike selector strip + Back To Street / Buy button
    float x=72; y=u.H-146;
    for(int i=0;i<BIKES();i++){
        const bool ownI=ownsBike(i), sel=i==bike;
        const std::string tag=ownI?"POSSÉDÉE":moneyText(bikePrice(i));
        const float w=std::max(u.width(bikeList()[size_t(i)].name,22,BOLD_I),u.width(tag,16,BOLD))+34;
        const bool o=over(x,y,w,56);
        if(o&&click&&wipe<0){
            if(sel&&ownI){ lastOwnedBike=bike; save.n["bike"]=float(bike); save.store(); go([&]{ ride(); }); }
            else { int d=i-bike; const int nb=BIKES(); if(d>nb/2) d-=nb; if(d<-nb/2) d+=nb; want+=d; bike=i; if(ownI) lastOwnedBike=bike; since=0; blip=0; sound.play(Sound::CLICK); }
        }
        if(sel) ugFrame(u,x,y,w,56,in,8,UG_CYAN(1),UG_SEL(1));
        else { u.box(x,y,w,56,UG_DARK((o?.85f:.72f)*in),8); u.box(x,y,w,56,UG_STEEL(in),8,0,1.2f); }
        u.box(x+6,y+4,w-12,3,ownI?GREEN(in):GOLD(.80f*in),2);
        u.text(bikeList()[size_t(i)].name,x+w/2,y+30,22,W((sel||ownI?.96f:.62f)*in),BOLD_I,1);
        u.text(tag,x+w/2,y+49,15,ownI?GREEN(.95f*in):GOLD(.90f*in),BOLD,1);
        x+=w+10;
    }
    {
        const float rw=290, rx=u.W-72-rw; bool on=over(rx,y,rw,56);
        const bool dirty=styleDirty(), dDirty=dynoDirty();
        const int basket=styleBasketCost();
        if(dirty&&owned&&(shopKind==0||shopKind==2)&&shopKind==garageTab){
            const bool afford=cash()>=basket&&garageUnlocked();
            if(on&&click&&wipe<0) styleBuyDraft();
            ugFrame(u,rx,y,rw,56,in,9,afford?GREEN(1):RED(.75f),afford?(on?rgb(0x12784A,.95f):UG_SEL(1)):UG_DARK(1));
            std::string lbl=basket>0?("ACHETER  "+moneyText(basket)):"APPLIQUER (GRATUIT)";
            u.text(lbl,rx+rw/2,y+38,22,afford?W(in):GOLD(in),BLACK_I,1);
        } else if(dDirty&&owned&&shopKind==1&&garageTab==1){
            const bool ok=garageUnlocked();
            if(on&&click&&wipe<0) dynoApplyDraft();
            ugFrame(u,rx,y,rw,56,in,9,ok?GREEN(1):RED(.75f),ok?(on?rgb(0x12784A,.95f):UG_SEL(1)):UG_DARK(1));
            u.text("APPLIQUER DYNO",rx+rw/2,y+38,22,ok?W(in):GOLD(in),BLACK_I,1);
        } else if(owned||shopKind!=0){
            if(on&&click&&wipe<0){ styleCancelDraft(); if(!ownsBike(bike)) bike=ownsBike(lastOwnedBike)?lastOwnedBike:STARTER_BIKE; lastOwnedBike=bike; save.n["bike"]=float(bike); save.store(); go([&]{ ride(); }); }
            ugFrame(u,rx,y,rw,56,in,9,on?GREEN(1):UG_CYAN(1),on?rgb(0x12784A,.95f):UG_SEL(1));
            u.text(returnS>=0.f?"RETOUR EN VILLE >":"ROULER >",rx+rw/2,y+38,26,W(in),BLACK_I,1);
        } else {
            const int price=bikePrice(bike); const bool afford=cash()>=price&&garageUnlocked();
            if(on&&click&&wipe<0){ Keys kk; kk.pressed={K_ENTER}; shedPage(kk,0,false); }
            ugFrame(u,rx,y,rw,56,in,9,afford?GOLD(1):RED(.7f),afford?(on?rgb(0x12784A,.95f):UG_SEL(1)):UG_DARK(1));
            u.text("ACHETER  "+moneyText(price),rx+rw/2,y+38,24,afford?W(in):GOLD(in),BLACK_I,1);
        }
    }
    const RadioStation&rs=radioList()[size_t(radioIdx)];
    const bool playing=(radioIdx!=RADIO_OFF_IDX()&&sound.musicOn>.5f);
    bool radClick=false;
    const char* lightTag=shedLight==1?"JOUR":shedLight==2?"NUIT":"LUMIÈRE";
    const bool dirtyF=styleDirty()||dynoDirty();
    if(shopKind<0) ugFooter(u,{{"TAB","ONGLET"},{"ENTER","APERÇU"},{"< >","MOTO"},{"T",lightTag},{"ESC",dirtyF?"ANNULER":"SORTIR"}},rs,playing,sound.songBpm.load(),in,&radClick,true,mouse,click);
    else if(garageTab==0||garageTab==2) ugFooter(u,{{"ENTER",owned?"APERÇU":"ACHETER"},{"B",styleDirty()?"ACHETER":"PANIER"},{"T",lightTag},{"R","ROULER"},{"ESC",dirtyF?"ANNULER":"SORTIR"}},rs,playing,sound.songBpm.load(),in,&radClick,true,mouse,click);
    else ugFooter(u,{{"ENTER","MODIFIER"},{"B",dynoDirty()?"APPLIQUER":"DYNO"},{"< >","MOTO"},{"T",lightTag},{"ESC",dirtyF?"ANNULER":"SORTIR"}},rs,playing,sound.songBpm.load(),in,&radClick,true,mouse,click);
    if(radClick) setRadio(radioIdx+1,true);
}

// ================================================================ 2000s UNDERGROUND MAGAZINE COVER PHOTO OVERLAY
void Game::drawMagazine(UI&u){
    const auto& MC=magCovers();
    const MagCover& mc=MC[size_t(std::clamp(magTier,0,int(MC.size())-1))];
    const BikeSpec& B=bikeList()[size_t(bike)];
    const Tuning tu=tuningOf(bike);
    const float sr=starRatingOf(tu, paintNow(bike));
    // Magazine border framing the live 3D custom bike in the center!
    const float fw=740, fh=960, fx=(u.W-fw)*.5f, fy=(u.H-fh)*.5f;
    u.box(0,0,fx,u.H,K(.78f)); u.box(fx+fw,0,u.W-(fx+fw),u.H,K(.78f));
    u.box(fx,0,fw,fy,K(.78f)); u.box(fx,fy+fh,fw,u.H-(fy+fh),K(.78f));
    u.box(fx,fy,fw,148,UG_DARK(.82f));
    u.box(fx,fy+fh-165,fw,165,UG_DARK(.82f));
    u.box(fx,fy,fw,fh,GOLD(.95f),4,0,6.f);
    // Magazine Masthead
    u.text("ÉDITION SPÉCIALE CÔTE D'AZUR  ·  NUMÉRO COLLECTOR",fx+fw/2,fy+34,18,GOLD(.95f),BOLD_I,1,3);
    u.text(mc.magazine,fx+fw/2,fy+108,72,W(1),BLACK_I,1);
    u.box(fx+26,fy+122,fw-52,4,UG_CYAN(1),2);
    // Side callouts (2000s tuning mag cover style)
    u.text("EXCLUSIF !",fx+30,fy+210,32,GOLD(1),BLACK_I);
    u.text(B.name,fx+30,fy+248,30,W(1),BLACK_I);
    u.text(finishName(tu.finish),fx+30,fy+278,20,UG_CYAN(1),BOLD_I);
    if(tu.vinyl>0) u.text(vinylName(tu.vinyl),fx+30,fy+304,19,rgb(0xFF4FBF,1),BOLD_I);
    if(tu.swingarm>0) u.text(swingarmName(tu.swingarm),fx+30,fy+330,19,UG_FIRE(1),BOLD_I);
    // Star badge top-right inside cover
    char stBuf[24]; snprintf(stBuf,sizeof stBuf,"%.1f★",sr);
    u.box(fx+fw-156,fy+164,126,64,GOLD(.96f),8,0,0,-.12f);
    u.text(stBuf,fx+fw-93,fy+210,42,K(1),BLACK_I,1);
    // Bottom cover headline + reward stamp
    u.text(mc.headline,fx+fw/2,fy+fh-108,32,W(1),BLACK_I,1);
    std::string rew="BONUS COUVERTURE :  +"+moneyText(mc.cashBonus)+"   ·   +"+std::to_string(mc.repBonus)+" REP";
    u.text(rew,fx+fw/2,fy+fh-68,22,GREEN(1),BLACK_I,1);
    u.text("PILOTE : "+myName+" #"+myNumber+"   ·   [ENTER / CLIC] CONTINUER",fx+fw/2,fy+fh-28,18,W(.78f),BOLD_I,1);
    if(click){ panel=NOTHING; sound.play(Sound::CLICK); }
}

// ================================================================ MINIMAP (Connected Azuria Bay + Autoroute A8 + Drag 1000m + Route 99 + Bayview Village + Live GPS!)
struct CityMapRect {
    float x0, y0, sc, ox, oy;
    static CityMapRect fit(float rx, float ry, float rw, float rh) {
        const float wx0 = -1290.f, wx1 = 2860.f, wz0 = -645.f, wz1 = 740.f;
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
        const Body&me=race.b[0];
        const auto&PL=cityPoiList();
        // Crisp zoomed-in local Sat-Nav GPS radar centered on the player (~680 m span so every street & GPS turn is crystal clear!)
        const float mw=r*2.75f, mh=r*1.85f, mx=std::max(34.f,cx-mw*.42f), my=cy-mh*.52f;
        u.box(mx-6,my-6,mw+12,mh+12,rgb(0x06101B,.88f),12);
        u.box(mx-6,my-6,mw+12,mh+12,UG_CYAN(.58f),12,0,1.8f);

        const float spanW=920.f;
        const float sc=mw/spanW;
        const float cenX=mx+mw*.5f, cenY=my+mh*.56f;
        auto inBox=[&](float2 p){ return p.x>=mx+2.f&&p.x<=mx+mw-2.f&&p.y>=my+2.f&&p.y<=my+mh-2.f; };
        auto clampPt=[&](float2 p){ return simd_make_float2(std::clamp(p.x,mx+4.f,mx+mw-4.f), std::clamp(p.y,my+4.f,my+mh-4.f)); };
        auto toRadar=[&](float wx, float wz){
            return simd_make_float2(cenX+(wx-me.x)*sc, cenY-(wz-me.z)*sc);
        };
        auto clipSeg=[&](float2 a, float2 b, float2& oa, float2& ob) -> bool {
            const float x0=mx+3.f, x1=mx+mw-3.f, y0=my+3.f, y1=my+mh-3.f;
            float t0=0.f, t1=1.f, dx=b.x-a.x, dy=b.y-a.y;
            auto clip=[&](float p, float q) -> bool {
                if(fabsf(p)<1e-6f) return q>=0.f;
                float r_=q/p;
                if(p<0.f){ if(r_>t1) return false; if(r_>t0) t0=r_; }
                else     { if(r_<t0) return false; if(r_<t1) t1=r_; }
                return true;
            };
            if(!clip(-dx, a.x-x0)||!clip(dx, x1-a.x)||!clip(-dy, a.y-y0)||!clip(dy, y1-a.y)) return false;
            oa=a+simd_make_float2(dx,dy)*t0;
            ob=a+simd_make_float2(dx,dy)*t1;
            return true;
        };

        // Mediterranean Sea fill South of shoreZ(x) inside radar window
        {
            const int SLICES=24;
            const float wx0=me.x-spanW*.5f, dx=spanW/float(SLICES);
            std::vector<float2> coast;
            for(int s=0;s<SLICES;s++){
                float xa=wx0+float(s)*dx, xb=xa+dx, xm=.5f*(xa+xb);
                float sz=G.shoreZ(xm);
                float2 p0=toRadar(xa,sz), p1=toRadar(xb,me.z-spanW);
                float ry0=std::clamp(p0.y,my+2.f,my+mh-2.f), ry1=my+mh-2.f;
                if(ry1>ry0+1.f)
                    u.box(std::clamp(p0.x,mx+2.f,mx+mw-2.f), ry0, std::max(1.f,p1.x-p0.x+1.f), ry1-ry0, rgb(0x093B5E,.82f), 0);
                float2 c0=toRadar(xa,G.shoreZ(xa)), c1=toRadar(xb,G.shoreZ(xb)), ca, cb;
                if(clipSeg(c0,c1,ca,cb)) u.line({ca,cb},2.0f,rgb(0x1EC8E0,.68f));
            }
        }
        // Local roads clipped cleanly inside radar frame
        for(int ei=0;ei<int(G.edges.size());ei++){
            const auto& e=G.edges[size_t(ei)];
            if(e.pts.size()<2) continue;
            const bool isDrag=(ei==G.dragEdgeIdx);
            float4 col=isDrag?rgb(0xFF4252,.92f):(e.zone==3)?rgb(0x36F0A0,.88f):(e.zone==1)?CYAN(.86f):(e.zone==2)?GOLD(e.isMain?.88f:.72f):(e.seafront?rgb(0xE8F8FF,.90f):W(e.isMain?.76f:.52f));
            float lw=(e.zone==1||e.zone==3||isDrag)?5.2f:(e.isMain?4.2f:2.8f);
            for(size_t k=0;k+1<e.pts.size();k++){
                float2 a=toRadar(e.pts[k].x,e.pts[k].y), b=toRadar(e.pts[k+1].x,e.pts[k+1].y), ca, cb;
                if(clipSeg(a,b,ca,cb)) u.line({ca,cb},lw,col);
            }
        }
        // Bold glowing Dijkstra GPS Route Path straight from player to destination!
        if(race.mode==MODE_ROAM&&gpsPoi>=0&&gpsPoi<int(PL.size())){
            const CityPoi& gp=PL[size_t(gpsPoi)];
            const auto& gr=gpsRoutes.to(gpsPoi,me.x,me.z,me.yaw);
            if(gr.pts.size()>=2){
                for(size_t k=0;k+1<gr.pts.size();k++){
                    float2 a=toRadar(gr.pts[k].x,gr.pts[k].y), b=toRadar(gr.pts[k+1].x,gr.pts[k+1].y), ca, cb;
                    if(clipSeg(a,b,ca,cb)){
                        u.line({ca,cb},9.5f,rgb(gp.hex,.42f));
                        u.line({ca,cb},4.8f,GOLD(.98f));
                    }
                }
            }
        }
        // POI icons (in-frame POIs + edge-clamped active GPS pin so you always know which direction it lies!)
        if(race.mode==MODE_ROAM){
            for(int k=0;k<int(PL.size());k++){
                const CityPoi&poi=PL[size_t(k)];
                float2 m=toRadar(poi.wx,poi.wz);
                const bool isGps=(k==gpsPoi), isShop=(poi.kind<=POI_SHOP_NEON||poi.kind==POI_GAS);
                if(!inBox(m)){
                    if(!isGps) continue;
                    m=clampPt(m);
                }
                float sz=isGps?(7.5f+1.5f*sinf(t*6)):4.8f;
                float rad=isShop?2.0f:sz;
                if(isGps) u.box(m.x-sz-3,m.y-sz-3,(sz+3)*2,(sz+3)*2,W(.95f),rad+3,0,2.2f);
                u.box(m.x-sz-1.2f,m.y-sz-1.2f,(sz+1.2f)*2,(sz+1.2f)*2,K(.92f),rad+1.2f);
                u.box(m.x-sz,m.y-sz,sz*2,sz*2,rgb(poi.hex,1),rad);
            }
        }
        // Roaming rivals & Player heading triangle
        for(int k=int(race.b.size())-1;k>=0;k--){
            if(race.b[k].state==AWAY) continue;
            bool pol=race.b[k].who==COP(); bool orv=(k==race.outrunRival);
            float2 m=toRadar(race.b[k].x,race.b[k].z);
            if(k&&!inBox(m)) continue;
            float q=k?(orv?7.f:pol?6.5f:4.8f):7.5f;
            if(k==0){
                float2 fw=simd_make_float2(sinf(me.yaw),-cosf(me.yaw));
                float2 rt_=simd_make_float2(-fw.y,fw.x);
                u.line({m-fw*6.f-rt_*7.f, m+fw*14.f, m-fw*6.f+rt_*7.f}, 3.2f, W(.98f));
            }
            u.box(m.x-q-1.8f,m.y-q-1.8f,q*2+3.6f,q*2+3.6f,k?K(.85f):W(),q+1.8f);
            u.box(m.x-q,m.y-q,q*2,q*2,orv?GOLD():pol?(sinf(t*16)>0?BLUE():RED()):k?colourOf(race.b[k].who):CYAN(),q);
        }
        // North compass pill + current street label at bottom of radar
        u.text("N",mx+mw-14,my+18,13,W(.65f),BLACK_I,1);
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

// ================================================================ WHILE RIDING (PURE NFSU2 HUD — ANALOG GAUGES, GPS, FUEL, SHOPS, GAS & BIKE MEET)
void Game::drawTags(UI&u){
    struct Tag{ float far; int i; float2 at; }; std::vector<Tag> v;
    for(int i=1;i<int(view.b.size());i++){ const Body&b=view.b[i]; if(b.state==AWAY) continue; float3 p=view.focus(i); p.y+=b.state==RIDING?1.95f-.35f*fabsf(b.lean):1.5f; Tag q; q.i=i; if(onScreen(p,u.W,q.at,q.far)&&q.far<140) v.push_back(q); }
    std::sort(v.begin(),v.end(),[](auto&a,auto&b){ return a.far<b.far; });
    for(auto&q:v){
        const Body&b=view.b[q.i]; bool pol=b.who==COP(), orv=(q.i==race.outrunRival), nearC=(q.i==race.nearRival);
        float a=std::clamp((140-q.far)/45,0.f,1.f)*(q.far<14?1:.82f), s=std::clamp(32-q.far*.20f,19.f,28.f);
        const std::string&n=riderList()[size_t(b.who)].name; float w=u.width(n,s,BOLD_I), x=q.at.x, y=std::max(72.f,q.at.y);
        if(shown==EYES && (x<w/2+16 || x>u.W-w/2-16 || y>u.H*.65f)) continue; // keep tags clear of the cockpit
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

// Live Sat-Nav Turn-by-Turn GPS Card + 3D HUD Waypoint Pin + Career Chapter Banner + Nearby POI Entry Prompt
void Game::drawGpsHud(UI&u,float a){
    if(!R.w||R.w->trk.def.biome!=CITY||race.mode!=MODE_ROAM||race.b.empty()) return;
    const Body&me=race.b[0]; const auto&PL=cityPoiList();
    // Top-left compact Career Objective chip in Story Mode
    if(!freeBike&&demo==ME&&!wait){
        const int st=storyStage();
        const std::string ch=storyChapterTitle(st);
        std::string ob=storyObjectiveText(st);
        if(st==5&&dragWon()&&!visitedVillage()) ob="Prends l’autoroute A8 jusqu’à Bayview Village.";
        else if(st==3||(st==4&&visitedMeet())||(st==5&&dragWon()&&visitedVillage())||st==6){
            ob=activeMission>=0&&activeMission<int(missionList().size())
                ? std::string("Prochaine course · ")+missionList()[size_t(activeMission)].title
                : "Toutes les courses sont terminées !";
        }
        const float bw=std::min(540.f, std::max(u.width(ch,17,BLACK_I), u.width(ob,15,SEMI))+36.f);
        u.box(34,24,bw,54,K(.72f*a),7,0,0,-.08f);
        u.box(34,24,bw,54,GOLD(.55f*a),7,0,1.5f,-.08f);
        u.text(ch,50,45,17,GOLD(.95f*a),BLACK_I);
        float obs=15.f; if(u.width(ob,obs,SEMI)>bw-28.f) obs*=(bw-28.f)/u.width(ob,obs,SEMI);
        u.text(ob,50,67,obs,W(.88f*a),SEMI);
    }
    // Bottom-left above local GPS radar: TAB World Map & GPS shortcut chip
    {
        const float kw=keyWidth(u,"TAB","CARTE & GPS",20);
        u.box(178-kw/2-12,u.H-438,kw+24,36,K(.66f*a),6,0,0,-.10f);
        u.box(178-kw/2-12,u.H-438,kw+24,36,CYAN(.42f*a),6,0,1.5f,-.10f);
        keyCap(u,"TAB","CARTE & GPS",178-kw/2,u.H-410,a,20);
    }
    // Top-center True Sat-Nav Turn-by-Turn GPS Card (vector directional arrow + next turn distance + next street + destination!)
    if(gpsPoi>=0&&gpsPoi<int(PL.size())&&race.outrunRival<=0){
        const CityPoi&p=PL[size_t(gpsPoi)];
        const CityGrid& G=cityGrid();
        const auto& gr=gpsRoutes.to(gpsPoi,me.x,me.z,me.yaw);
        char totBuf[32], turnBuf[32];
        if(gr.distance<46.f) snprintf(totBuf,sizeof totBuf,"ARRIVÉ !");
        else if(gr.distance>=1000.f) snprintf(totBuf,sizeof totBuf,"%.2f KM",gr.distance/1000.f);
        else snprintf(totBuf,sizeof totBuf,"%.0f M",gr.distance);

        if(gr.turnDir==3) snprintf(turnBuf,sizeof turnBuf,"ARRIVÉE");
        else if(gr.turnDir==2) snprintf(turnBuf,sizeof turnBuf,"DEMI-TOUR");
        else if(gr.turnDist>=1000.f) snprintf(turnBuf,sizeof turnBuf,"DANS %.1f KM",gr.turnDist/1000.f);
        else snprintf(turnBuf,sizeof turnBuf,"DANS %.0f M",std::max(10.f,roundf(gr.turnDist/10.f)*10.f));

        const std::string topLine=(gr.turnDir==3) ? (freeBike?"DESTINATION ATTEINTE":"DESTINATION ATTEINTE — ENTRER")
                                 :(gr.turnDir==2) ? "FAITES DEMI-TOUR  ->  "+gr.nextStreet
                                 :(gr.turnDir==1) ? ("TOURNER À DROITE  ·  "+std::string(turnBuf)+"  ->  "+gr.nextStreet)
                                 :(gr.turnDir==-1)? ("TOURNER À GAUCHE  ·  "+std::string(turnBuf)+"  ->  "+gr.nextStreet)
                                 : ("TOUT DROIT  ·  "+std::string(turnBuf)+"  ->  "+gr.nextStreet);
        const std::string subLine="GPS  ·  "+std::string(p.name)+"   ·   RESTE "+totBuf;

        const float twTop=u.width(topLine,22,BLACK_I,0.8f);
        const float twSub=u.width(subLine,16,BOLD_I,0.8f);
        // Fit cleanly between top-left rank/story and top-right clock/pursuit even in 4:3 or narrow windows.
        const float maxGw=std::min(760.f, std::max(320.f, u.W - 880.f));
        const float gw=std::clamp(std::max(twTop,twSub)+118.f, std::min(430.f,maxGw), maxGw);
        const float gh=72.f, gx=u.W/2-gw/2, gy=76.f;
        const float4 acc=gr.turnAround?GOLD(a):rgb(p.hex,a);

        u.box(gx,gy,gw,gh,rgb(0x06101B,.86f*a),9,0,0,-.08f);
        u.box(gx,gy,gw,gh,acc,9,0,2.2f,-.08f);
        // Left vector icon box (crisp high-contrast Sat-Nav directional arrow!)
        const float ix=gx+12.f, iy=gy+10.f, iw=56.f, ih=52.f;
        u.box(ix,iy,iw,ih,rgb(0x0B1D30,.95f*a),7);
        u.box(ix,iy,iw,ih,acc,7,0,1.4f);
        const float acx=ix+iw*.5f, acy=iy+ih*.5f;
        const float4 arCol=gr.turnAround?GOLD(a):UG_CYAN(a);
        if(gr.turnDir==1){ // Turn RIGHT arrow
            u.line({simd_make_float2(acx-10,acy+16), simd_make_float2(acx-10,acy-4), simd_make_float2(acx+13,acy-4)}, 4.5f, arCol);
            u.line({simd_make_float2(acx+5,acy-13),  simd_make_float2(acx+15,acy-4), simd_make_float2(acx+5,acy+5)},  4.5f, arCol);
        } else if(gr.turnDir==-1){ // Turn LEFT arrow
            u.line({simd_make_float2(acx+10,acy+16), simd_make_float2(acx+10,acy-4), simd_make_float2(acx-13,acy-4)}, 4.5f, arCol);
            u.line({simd_make_float2(acx-5,acy-13),  simd_make_float2(acx-15,acy-4), simd_make_float2(acx-5,acy+5)},  4.5f, arCol);
        } else if(gr.turnDir==2){ // U-Turn arrow
            u.line({simd_make_float2(acx+9,acy+15), simd_make_float2(acx+9,acy-9), simd_make_float2(acx-9,acy-9), simd_make_float2(acx-9,acy+12)}, 4.2f, GOLD(a));
            u.line({simd_make_float2(acx-16,acy+4), simd_make_float2(acx-9,acy+14), simd_make_float2(acx-2,acy+4)}, 4.2f, GOLD(a));
        } else if(gr.turnDir==3){ // Arrived target bullseye
            u.box(acx-12,acy-12,24,24,GREEN(a),12,0,3.2f);
            u.box(acx-5,acy-5,10,10,GREEN(a),5);
        } else { // Straight UP arrow
            u.line({simd_make_float2(acx,acy+17), simd_make_float2(acx,acy-15)}, 4.5f, arCol);
            u.line({simd_make_float2(acx-10,acy-5), simd_make_float2(acx,acy-16), simd_make_float2(acx+10,acy-5)}, 4.5f, arCol);
        }
        float topSz=22.f; if(twTop>gw-104.f) topSz*=(gw-104.f)/twTop;
        float subSz=16.f; if(twSub>gw-104.f) subSz*=(gw-104.f)/twSub;
        u.text(topLine, gx+84.f, gy+34.f, topSz, gr.turnAround?GOLD(a):W(a), BLACK_I, 0, 0.8f);
        u.text(subLine, gx+84.f, gy+58.f, subSz, acc, BOLD_I, 0, 0.8f);

        // Clean 3D-projected HUD Waypoint Pin over the active GPS destination (zero light/bloom artifacts!)
        float2 pinAt; float pinFar=0.f;
        const float3 pinW=v3(p.wx, G.elevation(p.wx,p.wz)+4.2f, p.wz);
        if(onScreen(pinW, u.W, pinAt, pinFar) && pinFar>18.f && pinFar<1800.f){
            const float px_=std::clamp(pinAt.x, 90.f, u.W-90.f);
            const float py_=std::clamp(pinAt.y, 165.f, u.H-150.f);
            const float dSz=10.f+1.8f*sinf(t*5.5f);
            u.line({simd_make_float2(px_,py_-dSz), simd_make_float2(px_+dSz,py_), simd_make_float2(px_,py_+dSz), simd_make_float2(px_-dSz,py_), simd_make_float2(px_,py_-dSz)}, 2.8f, acc);
            u.box(px_-3.5f, py_-3.5f, 7.f, 7.f, W(a), 3.5f);
            const float lw=u.width(totBuf,15,BLACK_I)+16.f;
            u.box(px_-lw/2, py_+dSz+4.f, lw, 22.f, K(.80f*a), 4);
            u.text(totBuf, px_, py_+dSz+20.f, 15.f, acc, BLACK_I, 1);
        }
    }
    // Prominent Shop / Biker Pub / Gas Station / Port Bike Meet / Mission Entry Prompt when within 46 m
    if(nearPoi>=0&&nearPoi<int(PL.size())){
        const CityPoi&p=PL[size_t(nearPoi)];
        const bool isShop=(p.kind<=POI_SHOP_NEON);
        const bool isGas=(p.kind==POI_GAS);
        const bool isMeet=(p.kind==POI_MEET);
        const bool locked=(isShop&&!garageUnlocked()&&std::string(p.id)!="vil_gas");
        std::string action;
        if(isGas){
            const int cost=std::max(10,int(roundf((1.f-std::clamp(race.fuel,0.f,1.f))*60.f)));
            action="FAIRE LE PLEIN  ·  "+std::string(p.name)+"  ($"+std::to_string(cost)+")";
        } else if(isMeet){
            action="ENTRER  ·  "+std::string(p.name);
        } else if(isShop){
            action="ENTRER  "+std::string(p.name);
        } else if(p.kind==POI_PUB){
            action="ENTRER  "+std::string(p.name)+"  (PUB DE GANG)";
        } else {
            action="LANCER  "+std::string(p.name);
        }
        const float pw=keyWidth(u,"H",action,27);
        const float bw=std::max(pw+48,locked?540.f:0.f), bh=locked?88.f:64.f;
        const float bx=u.W/2-bw/2, by=u.H-(shown==EYES?460:168);
        u.box(bx,by,bw,bh,K(.86f*a),9,0,0,-.12f);
        u.box(bx,by,bw,bh,locked?RED(.90f*a):rgb(p.hex,.95f*a),9,0,2.5f,-.12f);
        keyCap(u,"H",action,u.W/2-pw/2,by+43,a,27);
        if(locked) u.text("BLOQUÉ — ROULE JUSQU'À UN PUB POUR REJOINDRE UN GANG !",u.W/2,by+74,19,GOLD(a),BOLD_I,1);
    }
}

// Mode-specific NFSU2 HUD: Live Street + District badge, Outrun gap tug-of-war, Free Roam challenge prompt, Drag Shift RPM meter!
void Game::drawModeHud(UI&u,float a){
    const Body&me=race.b[0];
    const bool city=(R.w->trk.def.biome==CITY);
    const std::string distTxt=city?(cityGrid().streetName(me.x,me.z)+"  ·  "+cityGrid().districtName(me.x,me.z)):R.w->trk.def.name;
    const std::string topTxt=std::string(modeName(race.mode))+"  ·  "+distTxt+"  ·  "+dayClockText();
    const float tw=u.width(topTxt,22,BOLD_I,1)+48;
    u.box(u.W/2-tw/2,24,tw,42,K(.70f*a),6,0,0,-.12f);
    u.text(topTxt,u.W/2,53,22,CYAN(a),BOLD_I,1,1);

    drawGpsHud(u,a);

    // Sprint / Drag / Street X Drift / Chrono Progress bar (below top pill)
    if((race.mode==MODE_SPRINT||race.mode==MODE_DRAG||race.mode==MODE_DRIFT||race.mode==MODE_CHRONO)&&race.targetDist>0){
        const float pct=std::clamp(me.prog/race.targetDist,0.f,1.f), bw=360, bx=u.W/2-bw/2, by=76;
        char rem[72];
        if(race.mode==MODE_CHRONO) snprintf(rem,sizeof rem,"CHECKPOINT %d/%d  ·  %.0f M",std::min(race.chronoSector+1,Race::CHRONO_SECTORS),Race::CHRONO_SECTORS,std::max(0.f,race.targetDist-me.prog));
        else snprintf(rem,sizeof rem,"%.0f M RESTANTS",std::max(0.f,race.targetDist-me.prog));
        u.box(bx,by,bw,12,K(.62f*a),3);
        const float4 barCol=race.mode==MODE_DRIFT?rgb(0xFF4FBF,a):race.mode==MODE_CHRONO?GOLD(a):CYAN(a);
        u.box(bx,by,bw*pct,12,barCol,3);
        if(race.mode==MODE_CHRONO){
            for(int k=1;k<Race::CHRONO_SECTORS;++k) u.box(bx+bw*float(k)/float(Race::CHRONO_SECTORS)-1.f,by-2,2,16,W(.85f*a),1);
        }
        shade(u,rem,u.W/2,by+36,23,W(.94f*a),BOLD_I,1);
    }

    // Live Chrono target medal badge & sector delta
    if(race.mode==MODE_CHRONO){
        const float curT=std::max(0.f,race.clock);
        const int liveM=chronoMedalFor(curT>0.f?curT:0.01f,{race.targetDist,race.chronoGold,race.chronoSilver,race.chronoBronze});
        const float nextLim=liveM>=3?race.chronoGold:liveM==2?race.chronoSilver:race.chronoBronze;
        const char* nextNm=liveM>=3?"OR":liveM==2?"ARGENT":"BRONZE";
        const float4 col=liveM>=3?GOLD(a):liveM==2?W(a):liveM==1?rgb(0xE08A3C,a):RED(a);
        char cb[88];
        snprintf(cb,sizeof cb,"%s < %s   ·   TEMPS %s",nextNm,clockText(nextLim).c_str(),clockText(curT).c_str());
        const float pw=u.width(cb,26,BLACK_I)+44;
        u.box(u.W/2-pw/2,126,pw,40,K(.76f*a),7,0,0,-.12f);
        u.box(u.W/2-pw/2,126,pw,40,col,7,0,2.f,-.12f);
        u.text(cb,u.W/2,155,26,col,BLACK_I,1);
    }

    // Keep the combo by the instruments in roam so it never covers the GPS.
    if(race.mode==MODE_DRIFT){
        char sb[72]; snprintf(sb,sizeof sb,"DRIFT  %.0f  /  %.0f PTS",race.driftScore,race.driftTarget);
        const bool met=race.driftScore>=race.driftTarget;
        const float pw=u.width(sb,30,BLACK_I)+44;
        u.box(u.W/2-pw/2,130,pw,44,K(.74f*a),7,0,0,-.12f);
        u.box(u.W/2-pw/2,130,pw,44,met?GREEN(.9f*a):rgb(0xFF4FBF,.9f*a),7,0,2.f,-.12f);
        u.text(sb,u.W/2,162,30,met?GREEN(a):W(a),BLACK_I,1);
    }
    if(race.driftChain>40.f){
        char cb[96];
        snprintf(cb,sizeof cb,"+%.0f PTS   ×%.1f%s%s",race.driftChain,race.driftMul,
                 race.controlledDrift()?"   MAÎTRISE ×1,25":"",race.driftWallBonus?"   BORD ×1,5":"");
        const float y=u.H-458, right=u.W-46;
        const float w=u.width(cb,21,BLACK_I)+28;
        const auto color=race.controlledDrift()?GREEN(a):race.driftWallBonus?GOLD(a):CYAN(a);
        u.box(right-w,y,w,42,K(.8f*a),6);
        u.text(cb,right-14,y+26,21,color,BLACK_I,2);
        u.box(right-w+10,y+33,(w-20)*std::clamp(race.driftHoldT/Race::driftWindow,0.f,1.f),4,color,2);
    }

    // Outrun Duel tug-of-war gap meter (dedicated Outrun OR seamless Free Roam duel!)
    if(race.outrunRival>0&&race.outrunRival<int(race.b.size())){
        const float bw=460, bx=u.W/2-bw/2, by=80;
        const float norm=std::clamp(race.outrunGap/std::max(1.f,race.outrunTarget),-1.f,1.f);
        u.box(bx-6,by-6,bw+12,32,K(.78f*a),6,0,0,-.12f);
        u.box(u.W/2-2,by-6,4,32,W(.65f*a),1);
        if(norm>=0) u.box(u.W/2,by,bw*.5f*norm,20,CYAN(a),2);
        else u.box(u.W/2+bw*.5f*norm,by,-bw*.5f*norm,20,RED(a),2);
        char gbuf[64]; snprintf(gbuf,sizeof gbuf,"%s  %+.0f M  /  %.0f M",norm>=0?"EN TÊTE":"POURSUITE",race.outrunGap,race.outrunTarget);
        shade(u,gbuf,u.W/2,by+52,28,norm>=0?CYAN(a):RED(a),BLACK_I,1);
    }
    // Free Roam Outrun challenge prompt when near a roaming gang rider (or active spontaneous invite!)
    else if(race.mode==MODE_ROAM&&nearPoi<0){
        const int cand=race.nearRival>0?race.nearRival:race.rivalInvite;
        if(cand>0&&cand<int(race.b.size())){
            const Who& rw=riderList()[size_t(race.b[cand].who)];
            const std::string gang=crewList()[size_t(std::clamp(rw.crew,0,CREW_COUNT-1))].name;
            const bool inv=(race.rivalInvite==cand&&race.rivalInviteT>0.f);
            const std::string prompt=(inv?"DÉFI SPONTANÉ · ":"DÉFIER ")+rw.name+" ("+gang+")  ·  $1,200";
            const float pw=keyWidth(u,"H",prompt,24);
            const float by=u.H-(shown==EYES?440:152);
            u.box(u.W/2-pw/2-22,by,pw+44,62,K(.82f*a),8,0,0,-.12f);
            u.box(u.W/2-pw/2-22,by,pw+44,62,inv?GOLD(.90f*a):CYAN(.80f*a),8,0,2,-.12f);
            keyCap(u,"H",prompt,u.W/2-pw/2,by+43,a,24);
        }
    }

    // Drag Mode Manual Shift RPM Bar & Perfect Shift callout
    if(race.mode==MODE_DRAG){
        // Leave room for the original right-hand instruments when switching back in 4:3.
        const bool compact=shown!=EYES&&u.W<1600;
        const float mid=u.W/2-(compact?64.f:0.f), bw=compact?406.f:480.f;
        const float bh=28, bx=mid-bw/2, by=u.H-(shown==EYES?524:122);
        u.box(bx-6,by-6,bw+12,bh+12,K(.78f*a),6,0,0,-.18f);
        u.box(bx+bw*.80f,by,bw*.16f,bh,GREEN(.42f*a),2,0,0,-.18f);
        u.box(bx+bw*.96f,by,bw*.04f,bh,RED(.55f*a),2,0,0,-.18f);
        float fill=std::clamp(me.rpm,0.f,1.f);
        float4 col=(fill>=.80f&&fill<=.965f)?GREEN(a):(fill>.965f?RED(a):CYAN(a));
        u.box(bx,by,bw*fill,bh,col,2,0,0,-.18f);
        const bool ps=(PAD>1);
        const char* hint=race.clock<0
            ?(PAD?(ps?"DÉPART ZONE VERTE  ·  (L2 + L1 + R2 PUIS LÂCHE L1 = BURN PNEU)":"DÉPART ZONE VERTE  ·  (LT + LB + RT PUIS LÂCHE LB = BURN PNEU)"):"DÉPART ZONE VERTE  ·  (FREIN AV + SHIFT + GAZ PUIS LÂCHE SHIFT = BURN PNEU)")
            :(PAD?(ps?"DRAG 1000M BOÎTE MANUELLE  —  R1 MONTER  ·  CARRÉ DESCENDRE":"DRAG 1000M BOÎTE MANUELLE  —  RB MONTER  ·  X DESCENDRE"):"DRAG 1000M BOÎTE MANUELLE  —  X / R1 MONTER  ·  Z / CARRÉ DESCENDRE");
        if(compact) hint=race.clock<0
            ?(PAD?(ps?"BURN · L2 + L1 + R2 PUIS LÂCHE L1":"BURN · LT + LB + RT PUIS LÂCHE LB"):"BURN · FREIN AV + SHIFT + GAZ PUIS LÂCHE SHIFT")
            :(PAD?(ps?"R1 MONTER  ·  CARRÉ DESCENDRE":"RB MONTER  ·  X DESCENDRE"):"X / R1 MONTER  ·  Z / CARRÉ DESCENDRE");
        shade(u,hint,mid,by-14,20,W(.92f*a),BOLD_I,1);
        if(race.shiftMsgT>0){
            const char* sm=race.shiftQuality==2?"PASSAGE PARFAIT !":race.shiftQuality==1?"BON PASSAGE":race.shiftQuality==-2?"SURRÉGIME !":"TROP TÔT";
            float4 sc=race.shiftQuality==2?GREEN(a):race.shiftQuality==1?CYAN(a):RED(a);
            shade(u,sm,mid,by-50,42,sc,BLACK_I,1);
        }
    }
    // Persistent compact FM Radio indicator bottom-left above minimap, or full Radio Tuner when switching stations
    const bool navigating=race.mode==MODE_ROAM&&R.w->trk.def.biome==CITY&&gpsPoi>=0;
    if(radioToastT>0&&!navigating&&race.mode!=MODE_DRIFT&&race.mode!=MODE_CHRONO) drawRadio(u,u.W/2,172,std::min(1.f,radioToastT*2.2f)*a,false);
    else drawRadio(u,178,u.H-330,a*.85f,true);
}

void Game::drawAhead(UI&u){
    const Body&me=race.b[0]; if(bendT>.01f&&page!=RESULT){ float a=bendT*(hard?.72f+.28f*sinf(t*20):.90f), x=u.W/2+bend*std::min(430.f,u.W*.22f), y=u.H*.285f; chevrons(u,x+bend*8*sinf(t*7),y,86,bend,hard?3:2,hard?RED(a):W(a),K(.40f*bendT)); if(hard) shade(u,"FREINE",x,y+98,46,RED(a),BLACK_I,1,1); }
    if(cop&&me.state!=AWAY&&!race.busted){
        // Below the race timer & combo bar, leaving the GPS, Outrun and horizon clear even on narrow screens.
        const float x=u.W-408, y=race.passChain>0?214.f:206.f, w=332;
        const int heat=std::max(1,race.pursuit.heat);
        const float arrest=race.arrestProgress(), escape=race.pursuit.escape;
        u.box(x,y,w,82,K(.80f),6);
        for(int i=0;i<3;i++)
            u.box(x+16+32*i,y+15,26,12,i<heat?(i==0?BLUE():RED()):W(.18f),2);
        const bool interActive=COP()+2<int(race.b.size())&&race.b[COP()+2].state==RIDING;
        u.text(interActive?"INTERCEPTEUR":"POLICE",x+123,y+31,interActive?20:24,W(),BLACK_I);
        if(copGap<999){
            char dist[24]; snprintf(dist,sizeof dist,"%.0f M",copGap);
            u.text(dist,x+w-14,y+31,22,W(.9f),BOLD_I,2);
        }
        if(race.pursuit.blockGap>0&&arrest<=0&&escape<=0){
            char warning[64];
            snprintf(warning,sizeof warning,"BARRAGE %.0f M  ·  PASSE À GAUCHE",race.pursuit.blockGap);
            u.box(x,y+86,w,34,K(.86f),5);
            u.text(warning,x+w*.5f,y+110,16,GOLD(1),BLACK_I,1);
        }
        const float fill=arrest>0?arrest:escape;
        const bool hidden=escape>0&&race.pursuit.sightLost&&copGap<120.f+15.f*heat;
        u.text(arrest>0?"INTERPELLATION":hidden?"HORS DE VUE":escape>0?"ÉVASION":"POURSUITE",x+16,y+60,18,
               arrest>0?RED():escape>0?CYAN():W(.82f),BOLD_I);
        u.box(x+16,y+67,w-32,6,W(.22f),2);
        if(fill>0) u.box(x+16,y+67,(w-32)*fill,6,arrest>0?RED():CYAN(),2);
    } else if(const float rwGap=race.roadworkAhead(); rwGap>=0.f&&me.state==RIDING){
        const float x=u.W-408, y=206, w=332;
        char warning[64];
        if(rwGap>5.f) snprintf(warning,sizeof warning,"CHANTIER %.0f M  ·  VOIE GAUCHE",rwGap);
        else snprintf(warning,sizeof warning,"CHANTIER EN COURS  ·  VOIE GAUCHE");
        u.box(x,y,w,38,K(.84f),6);
        u.box(x,y,w,38,GOLD(.82f),6,0,1.5f);
        u.text(warning,x+w*.5f,y+26,16.5f,GOLD(1),BLACK_I,1);
    } else if(const float incGap=race.incidentAhead(); incGap>=0.f&&me.state==RIDING){
        const float x=u.W-408, y=206, w=332;
        char warning[64];
        if(incGap>5.f) snprintf(warning,sizeof warning,"PANNE %.0f M  ·  DÉPASSE À GAUCHE",incGap);
        else snprintf(warning,sizeof warning,"VÉHICULE EN PANNE  ·  VOIE DROITE");
        u.box(x,y,w,38,K(.84f),6);
        u.box(x,y,w,38,UG_FIRE(.86f),6,0,1.5f);
        u.text(warning,x+w*.5f,y+26,16.5f,UG_FIRE(1),BLACK_I,1);
    }
    if(wrongT>.7f){ float w=u.width("CONTRESENS",70,BLACK_I)+90; u.box(u.W/2-w/2,u.H*.40f,w,108,O(.95f),7,0,0,-.18f); u.text("CONTRESENS",u.W/2,u.H*.40f+80,70,W(),BLACK_I,1); }
    if(lostT>1.1f||wrongT>2.5f){ float w=keyWidth(u,"R","REMISE EN PISTE",36); u.box(u.W/2-w/2-28,u.H*.60f-50,w+56,78,K(.70f),7); keyCap(u,"R","REMISE EN PISTE",u.W/2-w/2,u.H*.60f,1,36); }
}

void Game::drawKeys(UI&u,float a){
    if(a<=0) return; struct Kk{ const char*k,*n; };
    const bool man=race.usesManualGears();
    const Kk row[2][6]={
        {{"UP","ACCÉLÉRER"},{"DOWN","FREIN AVANT"},{"SPACE","FREIN ARRIÈRE"},{"SHIFT","EMBRAYAGE / WHEELING"},{nullptr,nullptr}},
        {{"N","NOS"},{"TAB","CARTE GPS"}, {man?"X":"C",man?"MONTER":"CAMÉRA"}, {man?"Z":"J/K",man?"DESCENDRE":"RADIO FM"},{nullptr,nullptr}}
    };
    float y=u.H-(shown==EYES?410:310); u.fade(0,y-74,u.W,82,K(0),K(.62f*a),true); u.fade(0,y+8,u.W,62,K(.62f*a),K(.62f*a)); u.fade(0,y+70,u.W,60,K(.62f*a),K(0),true);
    for(const auto& r:row){
        auto width=[&](float size){
            float w=-size*1.3f;
            for(const auto& q:r){ if(!q.k) break; w+=keyWidth(u,q.k,q.n,size)+size*1.3f; }
            return w;
        };
        // Leave the map and instruments visible on both sides.
        const float space=std::max(480.f,u.W-1000.f);
        const float size=std::clamp(24.f*space/width(24),16.f,24.f);
        float x=(u.W-width(size))*.5f;
        for(const auto& q:r){ if(!q.k) break; x+=keyCap(u,q.k,q.n,x,y,a,size); }
        y+=58;
    }
}

static void chaseDial(UI& u,const Race& race,float cx,float cy,float R,float t);

// The helmet instruments follow the bike being ridden, including loaners and replays.
static void helmetDash(UI& u,const Race& race){
    const Body& b=race.b[0];
    const auto& spec=bikeList()[b.bike];
    const bool sport=spec.id=="sport", cruiser=spec.id=="cruiser";
    const bool rally=spec.id=="scrambler", single=spec.id=="nineteen";
    const bool analog=cruiser||single;
    const float x=0, y=0; // local coordinates on the handlebar display
    const float rpm=bikeRpm(b.bike,b.rpm), limit=bikeRedline(b.bike);
    const int scale=int(ceilf(limit/1000.f));
    const float fill=std::min(1.f,rpm/(1000*scale));
    const bool shift=race.mode==MODE_DRAG&&b.rpm>=.80f&&b.rpm<=.965f&&b.gear<6;
    const float4 accent=rgb(sport?0xFF493A:cruiser?0xFEC784:rally?0xFFB63D:single?0x8DF3CA:0x35E4FF);
    const float4 light=shift?GREEN():rpm>=limit*.94f?RED():accent;
    const float4 ink=rgb(0x080D13), face=rally?rgb(0xFFCB66):rgb(0x101923);
    const float4 digits=rally?ink:cruiser?rgb(0xFFEAC1):W();
    const float corner=sport?12:rally?7:32;
    const float half=analog?242:224;
    // Raised rim, recessed glass and a pair of mounting screws.
    u.box(x-half-7,y-88,2*half+14,186,ink,corner+7);
    u.box(x-half,y-82,2*half,174,rgb(cruiser?0x938776:0x38434D),corner);
    u.box(x-half+3,y-79,2*half-6,168,ink,corner);
    u.box(x-half+11,y-71,2*half-22,152,face,corner*.7f);
    for(int dir:{-1,1}){
        const float sx=x+dir*(half-6);
        u.box(sx-4,y,8,8,rgb(0x87909A),4);
        u.box(sx-2,y+3,4,2,ink);
    }
    char text[32];
    if(analog){
        // Enamel V-twin dial or a dark, illuminated single-cylinder dial.
        const float dx=x-145, dy=y+3;
        const float4 marks=cruiser?ink:accent;
        u.box(dx-94,dy-94,188,188,ink,94);
        u.box(dx-88,dy-88,176,176,cruiser?rgb(0xF4E4C0):face,88);
        u.arc(dx,dy,89,0,6.284f,4,cruiser?rgb(0xC5B59C):rgb(0x51616B));
        auto angle=[](float f){ return -2.32f+4.64f*f; };
        if(single) u.arc(dx,dy,81,angle(0),angle(fill),4,accent);
        u.arc(dx,dy,79,angle(.94f*limit/(scale*1000)),angle(1),7,RED());
        for(int i=0;i<=scale*2;i++){
            const float a=angle(float(i)/(2*scale)),sn=sinf(a),cs=cosf(a);
            const bool major=i%2==0;
            const float dot=major?5.f:3.f;
            u.box(dx+sn*73-dot/2,dy-cs*73-dot/2,dot,dot,marks,dot/2);
            if(major&&(cruiser||i%4==0)){
                snprintf(text,sizeof text,"%d",i/2);
                u.text(text,dx+sn*60,dy-cs*60+7,20,marks,BOLD,1);
            }
        }
        const float a=angle(fill);
        u.line({simd_make_float2(dx-9*sinf(a),dy+9*cosf(a)),simd_make_float2(dx+49*sinf(a),dy-49*cosf(a))},4,RED());
        u.box(dx-8,dy-8,16,16,marks,8);
        u.text("×1000",dx,dy+33,16,marks,BOLD,1);
    } else {
        // Superbike shift LEDs, amber rally LCD or rising street-triple bars.
        const int n=sport?40:rally?24:32;
        const float step=388.f/n;
        for(int i=0;i<n;++i){
            const float f=float(i)/n, h=sport?13:rally?21:10+22*f;
            const bool hot=f*scale*1000>=limit*.94f;
            const auto off=rally?rgb(0xD59740):hot?rgb(0x852D30):W(.17f);
            const auto on=rally?ink:hot?RED():sport?W():accent;
            u.box(x-194+step*i,y-31-h,step-3,h,fill>f?on:off,sport?3:1,0,0,sport?.22f:0);
        }
        if(sport) for(int i=0;i<12;i++)
            u.box(x-95+16*i,y-63,12,10,b.rpm>.55f+i*.038f?(i<6?GREEN():i<9?GOLD():RED()):W(.12f),4);
    }
    const float sx=x+(analog?42:8), gx=x+(analog?178:156), gy=y+(analog?4:25);
    u.text(spec.name,analog?x-24:x-194,y+(analog?-36:-4),21,rally?ink:accent,BOLD_I);
    snprintf(text,sizeof text,"%.0f",fabsf(b.speed)*3.6f);
    u.text(text,sx,gy+35,analog?90:96,digits,sport?BLACK_I:BLACK,1,1);
    u.text("KM/H",analog?sx:x-194,analog?gy+61:y+31,19,digits,BOLD,analog?1:0,1);
    snprintf(text,sizeof text,"%d TR/MIN",int(roundf(rpm/50))*50);
    u.text(text,analog?gx:x-194,analog?y+66:y+60,18,rally?ink:light,BOLD,analog?1:0);
    const bool darkGear=rally&&!shift&&rpm<limit*.94f;
    const float4 gearColor=darkGear?ink:light;
    u.box(gx-36,gy-45,72,86,gearColor,8);
    snprintf(text,sizeof text,"%d",b.gear);
    u.text(b.speed<-.05f?"R":text,gx,gy+13,60,darkGear?face:ink,BLACK,1);
    u.text(race.usesManualGears()?"MANUEL":"AUTO",gx,gy+34,15,darkGear?face:ink,BOLD,1);
}

void Game::drawHud(UI&u){
    const Body&me=race.b[0]; const float hud=smooth01((race.clock+3.0f)*2);
    if(race.clock<0) drawKeys(u,smooth01((race.clock+5.2f)*2)*smooth01(-race.clock*2));
    else if(race.roam&&pageT<6.5f){
        const float visible=1.f-sstep(5.f,15.f,me.speed);
        drawKeys(u,visible*smooth01(pageT*2)*smooth01((6.5f-pageT)*2));
    }
    if(hud<=0){
        shade(u,R.w->trk.def.name,96,150,88,W(smooth01((race.clock+5.4f)*3)));
        u.text(std::string(modeName(race.mode))+"  ·  "+dayClockText(),100,200,36,CYAN(smooth01((race.clock+5.2f)*3)),BOLD_I,0,2);
        return;
    }
    if(page==RIDE&&race.clock>1.1f) drawTags(u);
    // Radial translucent HUD Speed Lines under NOS or extreme speed (> 210 km/h)
    {
        const float spdKmh=fabsf(me.speed)*3.6f;
        const float sAmt=std::clamp(std::max((spdKmh-205.f)/105.f, me.nitro>0.f?std::min(1.f,me.nitro*2.5f)*.95f:0.f),0.f,1.f);
        if(sAmt>.04f&&me.state==RIDING){
            const float cxS=u.W*.5f, cyS=u.H*.48f;
            const int N=22;
            const float4 col=me.nitro>0.f?CYAN(.34f*sAmt):W(.22f*sAmt);
            for(int k=0;k<N;k++){
                const float ang=(float(k)/float(N))*6.2831853f+sinf(float(k)*3.1f)*.12f;
                const float pulse=fmodf(t*4.8f+float(k)*.37f,1.f);
                const float rIn=std::min(u.W,u.H)*(.42f+.14f*(1.f-sAmt)+.06f*pulse);
                const float rOut=std::max(u.W,u.H)*.72f;
                u.line({simd_make_float2(cxS+cosf(ang)*rIn,cyS+sinf(ang)*rIn),simd_make_float2(cxS+cosf(ang)*rOut,cyS+sinf(ang)*rOut)},2.f+2.5f*sAmt,col);
            }
        }
    }
    drawMap(u,178,u.H-190,118); drawList(u,hud); drawModeHud(u,hud);
    // Top-right clock + Cash/Style
    { float rx=u.W-76; u.fade(u.W-560,0,560,250,K(0),K(.30f*hud));
      std::string now=clockText(std::max(.001f,race.clock<=0?.001f:race.clock-me.lapT0)); if(race.clock<=0) now="0:00.00";
      std::string hdr=race.mode==MODE_ROAM?"BALADE LIBRE   "+moneyText(cash()):race.mode==MODE_SPRINT?"SPRINT":race.mode==MODE_DRAG?"DRAG 1000M":race.mode==MODE_OUTRUN?"OUTRUN 1V1":race.mode==MODE_DRIFT?"STREET X DRIFT":race.mode==MODE_CHRONO?"CHRONO":"TOUR "+std::to_string(std::min(me.lap+1,race.laps))+"/"+std::to_string(race.laps);
      u.text(hdr,rx,72,32,CYAN(.92f*hud),BOLD_I,2,2); u.text(now,rx+2,144,76,rgb(0,.4f*hud),BLACK_I,2); u.text(now,rx,140,76,W(hud),BLACK_I,2);
      if(race.passChain>0){
          char label[80];
          snprintf(label,sizeof label,"SÉRIE %d   ·   NOS ×%.2f",race.passChain,race.nosMultiplier());
          shade(u,label,rx,184,26,GOLD(hud),BLACK_I,2);
          u.box(rx-260,193,260,5,K(.75f*hud),2);
          u.box(rx-260,193,260*std::clamp(race.passTime/Race::passWindow,0.f,1.f),5,CYAN(hud),2);
      } else if(race.nearMisses>0) u.text("FRÔLEMENTS  "+std::to_string(race.nearMisses),rx,184,26,GOLD(.90f*hud),BOLD_I,2,1);
      else u.text("MEILLEUR  "+clockText(best0),rx,184,28,W(.75f*hud),BOLD_I,2,1);
      if(!cop&&deltaT>0&&haveDelta){ char d[24]; snprintf(d,sizeof d,"%+.2f",delta); float a=std::min(1.f,deltaT*2), w=u.width(d,42,BLACK_I)+40; bool good=delta<=0; u.box(rx-w,206,w,58,good?CYAN(a):K(.75f*a),6,0,0,-.14f); u.text(d,rx-w/2,248,42,good?K(a):W(a),BLACK_I,1); } }
    // Countdown 3-2-1-GO
    if(race.clock<0&&race.clock>-3){ int c=int(-race.clock)+1; float f=-race.clock-int(-race.clock), z=1+.5f*powf(f,6), a=smooth01(f*5); std::string s=std::to_string(c); u.text(s,u.W/2+6,u.H*.46f+8,300*z,rgb(0,.35f*a),BLACK_I,1); u.text(s,u.W/2,u.H*.46f,300*z,c==1?CYAN(a):W(a),BLACK_I,1); }
    else if(race.clock>=0&&race.clock<1.1f&&!race.roam){ float a=1-smooth01((race.clock-.5f)/.6f), z=1+race.clock*.22f; u.text("GO!",u.W/2+6,u.H*.46f+8,320*z,rgb(0,.3f*a),BLACK_I,1); u.text("GO!",u.W/2,u.H*.46f,320*z,CYAN(a),BLACK_I,1); }
    if(race.clock>0) drawAhead(u);

    // ================================================================ MOTORCYCLE ANALOG + DIGITAL TACHOMETER & SPEEDOMETER CLUSTER
    const Body&b=race.b[0]; char s[64];
    const bool helmet=shown==EYES;
    const float cx=u.W-212, cy=u.H-206, R=148;
    const float gx=helmet?u.W-170:cx-R-134, gw=108;
    u.fade(u.W-560,u.H-420,560,420,K(0),K(.42f));

    // Burnout / Wheelie / Stoppie / Power-Slide / Rear-Brake Slide live badge right above the tachometer
    if(race.burnout>.04f){
        snprintf(s,sizeof s,"BURNOUT  %.0f%%  ·  %.0f°C",race.burnout*100.f,race.tireTemp);
        const float ww=u.width(s,24,BLACK_I)+32;
        u.box(cx-ww/2,cy-R-58,ww,38,rgb(0xFF5A10,.96f),7,0,0,-.14f);
        u.text(s,cx,cy-R-31,24,W(),BLACK_I,1);
    } else if(race.burnArm>.25f&&race.clutchSlip>.5f){
        snprintf(s,sizeof s,"PRÊT BURN  ·  LÂCHE EMBRAYAGE");
        const float ww=u.width(s,21,BLACK_I)+28;
        u.box(cx-ww/2,cy-R-58,ww,36,GOLD(.95f),7,0,0,-.14f);
        u.text(s,cx,cy-R-33,21,K(),BLACK_I,1);
    } else if(race.wheelie>.08f||race.stoppie>.08f){
        const bool frontUp=race.wheelie>race.stoppie;
        const float angle=frontUp?race.wheelie:race.stoppie;
        const auto& zone=frontUp?Race::frontLift:Race::rearLift;
        const float lo=zone.low/zone.limit, hi=zone.high/zone.limit;
        const float4 accent=race.highLift()?RED():race.balanced()?GREEN():frontUp?GOLD():CYAN();
        const char* cue=race.highLift()?(frontUp?"FREIN AR.":"RELÂCHE"):race.balanced()?"NOS ×1,5":"";
        snprintf(s,sizeof s,"%s  %.0f°  %s",frontUp?"WHEELIE":"STOPPIE",angle*57.2958f,cue);
        const float x=cx-148,y=cy-R-59;
        u.box(x,y,296,49,K(.85f),7);
        u.text(s,cx,y+23,21,accent,BLACK_I,1);
        u.box(x+12,y+33,272,5,W(.25f),2);
        u.box(x+12+lo*272,y+33,(hi-lo)*272,5,GREEN(.95f),2);
        u.box(x+10+272*std::clamp(angle/zone.limit,0.f,1.f),y+28,4,15,accent,2);
    } else if(race.powerSlide>.18f||race.rearSlide>.18f){
        const bool pwr=(race.powerSlide>=race.rearSlide);
        snprintf(s,sizeof s,"%s  %.0f°",pwr?"DRIFT PUISSANCE":"GLISSE ARRIÈRE",fabsf(race.driftAngle)*57.2958f);
        const float ww=u.width(s,24,BLACK_I)+32;
        u.box(cx-ww/2,cy-R-58,ww,38,pwr?CYAN(.94f):rgb(0xFF7B00,.94f),7,0,0,-.14f);
        u.text(s,cx,cy-R-31,24,K(),BLACK_I,1);
    }
    // Compact Fuel Gauge (when fuelEnabled) + Rear Tire Temperature pill (left of tachometer)
    if(race.fuelEnabled){
        const float f01=std::clamp(race.fuel,0.f,1.f);
        const bool blink=(race.lowFuel && sinf(t*12.f)>0.f);
        const float4 fc=race.outOfFuel?RED(.98f):(race.lowFuel?(blink?RED(.98f):GOLD(.95f)):GREEN(.92f));
        const float fw=116, fh=36, fxP=helmet?gx-132:cx-R-fw-18, fyP=cy+R-82;
        u.box(fxP,fyP,fw,fh,K(.82f),5,0,0,-.14f);
        u.box(fxP,fyP,fw,fh,fc,5,0,1.5f,-.14f);
        char fb[36];
        if(race.outOfFuel) snprintf(fb,sizeof fb,"PANNE [R]");
        else if(race.lowFuel) snprintf(fb,sizeof fb,"RÉSERVE %.0f%%",f01*100.f);
        else snprintf(fb,sizeof fb,"ESSENCE %.0f%%",f01*100.f);
        u.text(fb,fxP+fw/2,fyP+17,14.5f,fc,BLACK_I,1);
        u.box(fxP+10,fyP+23,fw-20,7,W(.16f),2);
        if(f01>.005f) u.box(fxP+10,fyP+23,(fw-20)*f01,7,fc,2);
    }
    {
        char tb[28]; snprintf(tb,sizeof tb,"PNEU %.0f°C",race.tireTemp);
        const float4 tc=(race.tireTemp>112.f)?RED(.95f):(race.tireTemp>=62.f?GREEN(.95f):CYAN(.85f));
        const float tw=116, th=28, txP=helmet?gx-132:cx-R-tw-18, tyP=cy+R-40;
        u.box(txP,tyP,tw,th,K(.76f),5,0,0,-.14f);
        u.box(txP,tyP,tw,th,tc,5,0,1.4f,-.14f);
        u.text(tb,txP+tw/2,tyP+20,16,tc,BLACK_I,1);
    }

    if(helmet){
        u.dashBegin=u.mark();
        helmetDash(u,race);
        u.dashEnd=u.mark();
        const float charge=b.nitro>0?b.nitro/NITRO_T:race.nosCharge/100.f;
        u.box(gx-132,cy-8,240,9,K(.8f),3);
        if(charge>0) u.box(gx-132,cy-8,240*std::min(1.f,charge),9,b.nitro>0?CYAN():GOLD(),3);
    } else {
        chaseDial(u,race,cx,cy,R,t);
    }
    // NOS bottles above Gear box
    {
        const int capT=race.playerTune.maxTanks();
        const float ty=cy-(helmet?40:132);
        for(int i=0;i<capT;i++){ const bool full=i<b.tanks; tank(u,gx+gw-14-i*28,ty,34,full?CYAN():W(.22f)); }
        if(b.nitro>0) shade(u,"NOS!",gx-72,ty+10,24,CYAN(.85f+.15f*sinf(t*28)),BLACK_I);
        else if(b.tanks>0) keyCap(u,"N","NOS",gx-84,ty+8,.85f*hud,16);
        else if(helmet) u.text("NOS",gx-72,ty+8,20,W(.82f),BOLD_I);
    }
    // Gear Indicator + Transmission Mode Pill
    if(!helmet){
        const float gy=cy-96, gh=104;
        u.box(gx,gy,gw,gh,K(.82f),8,0,0,-.08f);
        u.box(gx,gy,gw,gh,race.usesManualGears()?GOLD(.70f):CYAN(.55f),8,0,2,-.08f);
        snprintf(s,sizeof s,"%d",b.gear); if(b.speed<-.05f) snprintf(s,sizeof s,"R");
        u.text("RAPPORT",gx+gw/2,gy+22,16,W(.60f),BOLD,1,2);
        u.text(s,gx+gw/2,gy+76,60,W(),BLACK_I,1);
        u.text(race.usesManualGears()?"MANUEL":"AUTO",gx+gw/2,gy+96,15,race.usesManualGears()?GOLD():CYAN(),BLACK_I,1,1.5f);
    }
    // Live Front Brake / Rear Brake / Clutch Micro-Bars
    {
        struct Tel { const char* lbl; float val; float4 col; };
        const Tel tel[3]={
            {"F.AV", race.frontBrakeNow, RED(.95f)},
            {"F.AR", race.rearBrakeNow,  GOLD(.95f)},
            {"EMB.",race.clutchSlip,    rgb(0xB84CFF,.95f)}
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

static void chaseDial(UI& u,const Race& race,float cx,float cy,float R,float t){
    const Body& b=race.b[0]; char s[64];
    // Circular Dial Housing
    u.box(cx-R-14,cy-R-14,(R+14)*2,(R+14)*2,K(.82f),R+14);
    u.arc(cx,cy,R+10,0,6.2832f,3.f,W(.18f));

    // Sweeping Tachometer Arc (-2.35 rad bottom-left -> +2.05 rad lower-right)
    const float a0=-2.35f, a1=2.05f, span=a1-a0;
    const float redline=bikeRedline(b.bike);
    const int maxK=std::max(8,int(ceilf(redline/1000.f)));
    const float rpmNorm=std::clamp(b.rpm,0.f,1.03f);
    const float realRpm=bikeRpm(b.bike,b.rpm);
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
}

void Game::drawPause(UI&u){
    u.fade(0,0,u.W,u.H,UG_DARK(.74f),UG_DARK(.74f));
    const int N=12; const float fw=700, fh=766, fx=u.W/2-fw/2, fy=186;
    ugLogo(u,u.W/2-200,20,400,1);
    ugFrame(u,fx,fy,fw,fh,1,14,UG_CYAN(1),UG_BG(1));
    const float x=fx+24, y=fy+20, w=fw-48, h=49, st=60;
    const RadioStation&rs=radioList()[size_t(radioIdx)];
    const std::string n[N]={"REPRENDRE","CARTE DU MONDE & GPS","RECOMMENCER","HEURE DU JOUR","CYCLE JOUR / NUIT","RADIO FM","BOÎTE DE VITESSES","CAMÉRA","AIDE AU FREINAGE","SAUVEGARDER","MENU PRINCIPAL","QUITTER"};
    for(int i=0;i<N;i++){
        const float yy=y+i*st; if(!panel&&pauseRow(mouse)==i) item=i; const bool on=i==item;
        if(on) ugFrame(u,x,yy,w,h,1,8,UG_CYAN(1),UG_SEL(1));
        else { u.box(x,yy,w,h,UG_DARK(.78f),8); u.box(x,yy,w,h,UG_STEEL(1),8,0,1.2f); }
        u.text(n[i],x+22,yy+33,24,W(on?1:.90f),BLACK_I);
        std::string val;
        if(i==1) val=gpsPoi>=0?cityPoiList()[size_t(gpsPoi)].name:"CHOISIR";
        else if(i==3) val=dayClockText();
        else if(i==4) val=cycleModeName(cycleMode);
        else if(i==5) val=std::string(rs.freq)+" "+rs.name;
        else if(i==6) val=race.mode==MODE_DRAG?"MANUELLE · DRAG":manualGear?(PAD?(PAD>1?"MANUELLE (R1/CARRÉ)":"MANUELLE (RB/X)"):"MANUELLE (X/Z)"):"AUTOMATIQUE";
        else if(i==7) val=cam==EYES?"1ÈRE PERSONNE":"3ÈME PERSONNE";
        else if(i==8) val=race.help?"ACTIVÉE":"DÉSACTIVÉE";
        else if(i==9) val="SAUVER";
        if(val.size()) u.text(val,x+w-22,yy+32,20,on?W():(i==9?GREEN():i==3?GOLD():UG_CYAN()),BOLD_I,2);
    }
    const bool playing=(radioIdx!=RADIO_OFF_IDX()&&sound.musicOn>.5f);
    ugFooter(u,{{"ENTER","SÉLECTIONNER"},{"UP DOWN","CHOISIR"},{"< >","CHANGER"},{"ESC","REPRENDRE"}},rs,playing,sound.songBpm.load(),1);
    if(panel==LEAVE) drawLeave(u);
}

// ================================================================ FULL-SCREEN INTERACTIVE OPEN-WORLD CITY MAP & 2D GPS ROUTING
void Game::drawWorldMap(UI&u){
    const float M=64; u.fade(0,0,u.W,u.H,UG_DARK(.94f),UG_DARK(.94f));
    ugLogo(u,M,20,340,1);
    u.box(M,154,68,5,UG_CYAN(),2);
    u.text("AZURIA BAY  +  AUTOROUTE A8  +  DRAG 1000M  +  BAYVIEW VILLAGE",M+82,163,20,W(.94f),BOLD_I,0,2.2f);
    const int stage=storyStage();
    ugFrame(u,u.W-M-540,32,540,58,1,10,GOLD(.85f),UG_BG(1));
    const std::string status=freeBike?"MODE LIBRE  ·  GPS SEUL":std::string(storyChapterTitle(stage))+"  ·  "+moneyText(cash());
    u.text(status,u.W-M-270,68,19.f*std::min(1.f,504.f/u.width(status,19,BLACK_I)),GOLD(),BLACK_I,1);

    const CityGrid& G=cityGrid();
    const auto&PL=cityPoiList();
    const int N=int(PL.size());
    const bool inCity=(R.w&&R.w->trk.def.biome==CITY&&!race.b.empty()&&page==RIDE);
    const float px=inCity?race.b[0].x:120.f;
    const float pz=inCity?race.b[0].z:-430.f;
    const float pyaw=inCity?race.b[0].yaw:1.5708f;

    // Left Column: Scrollable 12-row POI Directory (16 POIs: Shops, Pubs, Stations Essence, Bike Meet & Courses)
    const float lx=M, lw=520, ly0=186, rowH=54, rowSt=59;
    const int vis=12;
    const int maxScroll=std::max(0,N-vis);
    const int scroll=std::clamp(mapSel-5,0,maxScroll);
    for(int v=0;v<vis&&scroll+v<N;v++){
        const int i=scroll+v;
        const CityPoi&p=PL[size_t(i)];
        const bool found=poiFound(i);
        const float ry=ly0+v*rowSt;
        const bool sel=(i==mapSel), isGps=(i==gpsPoi), ov=over(lx,ry,lw,rowH);
        const bool isShop=(p.kind<=POI_SHOP_NEON), isPub=(p.kind==POI_PUB);
        const bool isGas=(p.kind==POI_GAS), isMeet=(p.kind==POI_MEET);
        const bool locked=(isShop&&!garageUnlocked());
        if(ov){
            mapSel=i;
            if(click&&wipe<0){ Keys kk; kk.pressed={K_ENTER}; panelKeys(kk); return; }
        }
        const uint32_t colHex=found?p.hex:0x8898B0u;
        if(sel) ugFrame(u,lx,ry,lw,rowH,1,8,rgb(colHex,1),UG_SEL(1));
        else { u.box(lx,ry,lw,rowH,UG_DARK((ov?.85f:.74f)),8); u.box(lx,ry,lw,rowH,isGps?GOLD(.85f):UG_STEEL(1),8,0,isGps?2.2f:1.2f); }
        u.box(lx+2,ry+6,8,rowH-12,rgb(colHex,1),2);

        const char* tag=!found?"?":(isShop?"SHOP":isPub?"PUB":isGas?"GAZ":isMeet?"MEET":"COURSE");
        u.box(lx+18,ry+6,64,20,rgb(colHex,.90f),4);
        u.text(tag,lx+50,ry+21,13.5f,K(),BLACK_I,1);
        u.text(found?p.name:"SHOP CACHÉ (?)",lx+92,ry+23,19.5f,found?W():W(.76f),BLACK_I);
        std::string sub=found?(std::string(p.district)+"  ·  "+p.desc):(std::string(p.district)+"  ·  Roule près des néons pour découvrir (+$500)");
        float ss=14.f; if(u.width(sub,ss,MEDIUM)>lw-34) ss*=(lw-34)/u.width(sub,ss,MEDIUM);
        u.text(sub,lx+18,ry+45,ss,W(.74f),MEDIUM);

        std::string rtag;
        if(isGps) rtag="GPS ACTIF";
        else if(!found) rtag="INCONNU";
        else if(locked) rtag="BLOQUÉ";
        else if(isPub&&crew==p.param) rtag="TON GANG";
        else {
            float d=gpsRoutes.to(i,px,pz,pyaw).distance;
            char b[32]; if(d>=1000.f) snprintf(b,sizeof b,"%.1f KM",d/1000.f); else snprintf(b,sizeof b,"%.0f M",d);
            rtag=b;
        }
        if(rtag.size()) u.text(rtag,lx+lw-16,ry+23,15.5f,isGps?GOLD():!found?CYAN():locked?RED():GREEN(),BLACK_I,2);
    }
    if(maxScroll>0){
        char scb[40]; snprintf(scb,sizeof scb,"LIEUX %d–%d / %d  (HAUT / BAS)",scroll+1,std::min(N,scroll+vis),N);
        u.text(scb,lx+lw/2,ly0+vis*rowSt+12,14.5f,W(.55f),BOLD_I,1);
    }

    // Right Canvas: Full Connected Open-World (Azuria Bay + Autoroute Nord A8 + Drag 1000m + Tunnel 99 + Bayview Village)
    const float mx=lx+lw+32, my=186, mw=u.W-M-mx, mh=u.H-my-94;
    ugFrame(u,mx,my,mw,mh,1,12,UG_CYAN(1),UG_BG(1));
    const CityMapRect MR=CityMapRect::fit(mx+32,my+54,mw-64,mh-106);

    // Curved Mediterranean Baie des Anges sea + pebble beach shoreline across the entire southern coast
    {
        const int SLICES=80;
        const float wx0=-1260.f, wx1=2860.f, wzBot=-640.f, dx=(wx1-wx0)/float(SLICES);
        std::vector<float2> surf; surf.reserve(SLICES+1);
        for(int s=0;s<SLICES;s++){
            float xa=wx0+float(s)*dx, xb=xa+dx, xm=.5f*(xa+xb);
            float sz=G.shoreZ(xm);
            float2 p0=MR.pt(xa,sz), p1=MR.pt(xb,wzBot);
            u.box(p0.x,p0.y,std::max(2.f,p1.x-p0.x+1.f),std::max(10.f,p1.y-p0.y),rgb(0x093B5E,.88f),0);
            surf.push_back(MR.pt(xa,G.shoreZ(xa)));
        }
        surf.push_back(MR.pt(wx1,G.shoreZ(wx1)));
        u.line(surf,3.5f,rgb(0x28D4EC,.72f));
        float2 wl=MR.pt(-120.f,-582.f);
        u.text("MER MÉDITERRANÉE  —  BAIE D'AZURIA",wl.x,wl.y,15,CYAN(.62f),BOLD_I,1,3);
    }

    // Azuria Bay Landmarks: Vieille Ville Terracotta, Jardin Albert 1er, Promenade du Paillon + Miroir d'Eau, Colline du Château, Place Masséna
    {
        // Vieille Ville warm terracotta footprint
        float2 vv0=MR.pt(230.f,-80.f), vv1=MR.pt(630.f,-395.f);
        u.box(vv0.x,vv0.y,vv1.x-vv0.x,vv1.y-vv0.y,rgb(0x4A261E,.48f),14);
        // Jardin Albert 1er green park (Grande Roue & Arc de Venet)
        float2 ja0=MR.pt(-24.f,-346.f), ja1=MR.pt(102.f,-432.f);
        u.box(ja0.x,ja0.y,std::max(6.f,ja1.x-ja0.x),std::max(6.f,ja1.y-ja0.y),rgb(0x226C3C,.82f),6);
        u.box(ja0.x,ja0.y,std::max(6.f,ja1.x-ja0.x),std::max(6.f,ja1.y-ja0.y),GREEN(.45f),6,0,1.2f);
        // Promenade du Paillon & Miroir d'Eau turquoise pool
        float2 pa0=MR.pt(186.f,-292.f), pa1=MR.pt(345.f,-366.f);
        u.box(pa0.x,pa0.y,std::max(6.f,pa1.x-pa0.x),std::max(6.f,pa1.y-pa0.y),rgb(0x226C3C,.78f),6);
        float2 me0=MR.pt(212.f,-318.f), me1=MR.pt(318.f,-340.f);
        u.box(me0.x,me0.y,std::max(4.f,me1.x-me0.x),std::max(4.f,me1.y-me0.y),rgb(0x36D8F4,.76f),3);
        // Colline du Château parkland headland
        float2 ch=MR.pt(CityGrid::CHATEAU_X,CityGrid::CHATEAU_Z);
        float cr=96.f*MR.sc;
        u.box(ch.x-cr,ch.y-cr*.84f,cr*2.f,cr*1.68f,rgb(0x265834,.85f),cr*.78f);
        u.box(ch.x-cr,ch.y-cr*.84f,cr*2.f,cr*1.68f,GREEN(.35f),cr*.78f,0,1.6f);
        // Place Masséna red ochre border + white/grey checkerboard plaza
        float2 m0=MR.pt(CityGrid::MASSENA_X-CityGrid::MASSENA_HX,CityGrid::MASSENA_Z+CityGrid::MASSENA_HZ);
        float2 m1=MR.pt(CityGrid::MASSENA_X+CityGrid::MASSENA_HX,CityGrid::MASSENA_Z-CityGrid::MASSENA_HZ);
        u.box(m0.x-3,m0.y-3,(m1.x-m0.x)+6,(m1.y-m0.y)+6,rgb(0xB8422C,.92f),4);
        u.box(m0.x,m0.y,std::max(6.f,m1.x-m0.x),std::max(6.f,m1.y-m0.y),rgb(0xE8E2D4,.78f),2);
    }

    // 4 Shaded Bayview Village Blocks (warm American countryside pine-green tint)
    for(int row=0;row<CityGrid::VZ-1;row++) for(int col=0;col<CityGrid::VX-1;col++){
        float bx0,bx1,bz0,bz1; G.villageBlockBounds(col,row,bx0,bx1,bz0,bz1,0.f);
        float2 tl=MR.pt(bx0,bz1), br=MR.pt(bx1,bz0);
        u.box(tl.x,tl.y,std::max(4.f,br.x-tl.x),std::max(4.f,br.y-tl.y),rgb(0x253B24,.80f),4);
        u.box(tl.x,tl.y,std::max(4.f,br.x-tl.x),std::max(4.f,br.y-tl.y),GOLD(.18f),4,0,1.2f);
    }

    // Full Organic Polyline Road Network: Azuria Bay + Drag 1000m (Crimson) + Autoroute Nord A8 (Emerald) + Basse Corniche (Cyan) + Bayview Village (Gold)
    for(int ei=0;ei<int(G.edges.size());ei++){
        const auto& e=G.edges[size_t(ei)];
        if(e.pts.size()<2) continue;
        std::vector<float2> line; line.reserve(e.pts.size());
        for(const auto& q:e.pts) line.push_back(MR.pt(q.x,q.y));
        const bool isDrag=(ei==G.dragEdgeIdx);
        const bool isA8=(e.zone==3);
        const float bgW=(isDrag||isA8)?13.2f:(e.zone==1)?12.0f:(e.isMain?9.2f:6.2f);
        const float fgW=(isDrag||isA8)?6.6f:(e.zone==1)?5.8f:(e.isMain?4.8f:3.0f);
        float4 fg=isDrag?rgb(0xFF3850,.98f)
                 :isA8?rgb(0x2CF08A,.95f)
                 :(e.zone==1)?CYAN(.92f)
                 :(e.zone==2)?GOLD(e.isMain?.94f:.76f)
                 :(e.seafront?rgb(0xE8FAFF,.94f):W(e.isMain?.88f:.64f));
        u.line(line,bgW,rgb(0,.58f));
        u.line(line,fgW,fg);
    }

    // Region & Azuria Bay District Watermark Labels
    {
        struct DLabel { const char* name; float wx, wz; float4 col; float sz; };
        const DLabel dl[13]={
            {"AZURIA BAY (MAP 1)",              -120.f,  725.f, GOLD(.92f),           17.5f},
            {"AUTOROUTE NORD · A8",              960.f,  660.f, rgb(0x3CF89A,.92f),   14.f},
            {"LIGNE DROITE · DRAG 1000M",       -710.f,  445.f, rgb(0xFF6478,.94f),   13.5f},
            {"AV. JEAN-MÉDECIN",                 150.f,  150.f, W(.48f),              12.5f},
            {"GAMBETTA · MUSICIENS",            -560.f,   80.f, W(.48f),              12.5f},
            {"JARDIN ALBERT 1ER",                -20.f, -315.f, rgb(0x7CF8A4,.74f),   11.5f},
            {"PLACE MASSÉNA · PAILLON",          215.f, -248.f, W(.56f),              12.5f},
            {"VIEILLE VILLE · PONCHETTES",       465.f, -185.f, W(.50f),              12.f},
            {"COLLINE DU CHÂTEAU",               745.f, -355.f, W(.48f),              12.f},
            {"PORT D'AZURIA · BIKE MEET",       1120.f, -490.f, rgb(0xFF98F0,.82f),   12.5f},
            {"LACETS MONT BORON",               1320.f,  235.f, W(.48f),              12.f},
            {"TUNNEL CORNICHE · ROUTE 99",      1620.f, -400.f, CYAN(.62f),           12.5f},
            {"BAYVIEW VILLAGE (MAP 2)",         2460.f,  115.f, GOLD(.92f),           17.f}
        };
        for(const auto& d:dl){
            float2 p=MR.pt(d.wx,d.wz);
            u.text(d.name,p.x,p.y,d.sz,d.col,BLACK_I,1,1.4f);
        }
    }

    // Live 2D Dijkstra Shortest-Path GPS Route Preview to selected / active POI
    const int routeIdx=(mapSel>=0&&mapSel<N)?mapSel:gpsPoi;
    if(routeIdx>=0&&routeIdx<N){
        const CityPoi& tp=PL[size_t(routeIdx)];
        const bool fnd=poiFound(routeIdx);
        const auto& gr=gpsRoutes.to(routeIdx,px,pz,pyaw);
        if(gr.pts.size()>=2){
            std::vector<float2> rp; rp.reserve(gr.pts.size());
            for(const auto& q:gr.pts) rp.push_back(MR.pt(q.x,q.y));
            u.line(rp,14.f,rgb(fnd?tp.hex:0x00E5FFu,.42f));
            u.line(rp,6.5f,GOLD(.98f));
        }
        char rbuf[96];
        const char* nm=fnd?tp.name:"SHOP CACHÉ (?)";
        if(gr.distance>=1000.f) snprintf(rbuf,sizeof rbuf,"GPS ROUTE : %s  ·  %.2f KM",nm,gr.distance/1000.f);
        else snprintf(rbuf,sizeof rbuf,"GPS ROUTE : %s  ·  %.0f M",nm,gr.distance);
        u.text(rbuf,mx+24,my+30,19,GOLD(.95f),BLACK_I);
        const std::string cue=freeBike&&gr.turnDir==3?"ARRIVÉE":gr.nextCue;
        const float space=std::max(1.f,mw-72.f-u.width(rbuf,19,BLACK_I));
        const float fs=18.f*std::min(1.f,space/std::max(1.f,u.width(cue,18,BOLD_I)));
        u.text(cue,mx+mw-24,my+30,fs,CYAN(.92f),BOLD_I,2);
    }

    // Draw all clickable Shops, Biker Pubs, Gas Stations, Port Bike Meet & Mission icons
    for(int i=0;i<N;i++){
        const CityPoi&p=PL[size_t(i)];
        const bool found=poiFound(i);
        float2 pos=MR.pt(p.wx,p.wz);
        const bool sel=(i==mapSel), isGps=(i==gpsPoi);
        const bool isShop=(p.kind<=POI_SHOP_NEON), isGas=(p.kind==POI_GAS), isMeet=(p.kind==POI_MEET);
        float sz=sel?14.5f:isGps?12.5f:9.5f;
        float rad=isShop?3.5f:(isGas?2.5f:sz);
        if(over(pos.x-20,pos.y-20,40,40)){
            mapSel=i;
            if(click&&wipe<0){ Keys kk; kk.pressed={K_ENTER}; panelKeys(kk); return; }
        }
        const uint32_t colHex=found?p.hex:0x8898B0u;
        if(sel||isGps) u.box(pos.x-sz-6,pos.y-sz-6,(sz+6)*2,(sz+6)*2,W(.92f),rad+6,0,2.5f);
        u.box(pos.x-sz-2,pos.y-sz-2,(sz+2)*2,(sz+2)*2,K(.92f),rad+2);
        u.box(pos.x-sz,pos.y-sz,sz*2,sz*2,rgb(colHex,1),rad);
        if(!found) u.text("?",pos.x,pos.y+6,16,K(),BLACK_I,1);
        else if(isGas) u.text("F",pos.x,pos.y+5,14,K(),BLACK_I,1);
        else if(isMeet) u.text("M",pos.x,pos.y+5,14,K(),BLACK_I,1);
        const char* shortLbl=!found?"SHOP CACHÉ ?"
                            :isShop?(p.kind==POI_SHOP_PAINT?"PAINT SHOP":p.kind==POI_SHOP_TUNE?"TUNING SHOP":"NEON SHOP")
                            :isGas?"STATION ESSENCE"
                            :isMeet?"BIKE MEET PORT"
                            :p.name;
        if(sel||isGps){
            float lw2=u.width(shortLbl,17,BLACK_I)+20;
            u.box(pos.x-lw2/2,pos.y-sz-31,lw2,24,K(.92f),5);
            u.box(pos.x-lw2/2,pos.y-sz-31,lw2,24,rgb(colHex,.95f),5,0,1.5f);
            u.text(shortLbl,pos.x,pos.y-sz-14,17,W(),BLACK_I,1);
        } else {
            u.text(shortLbl,pos.x,pos.y+sz+16,13.f,W(.78f),BOLD_I,1);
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
        u.text(inCity?"VOUS":"DÉPART",pos.x,pos.y+pulse+21,18,CYAN(),BLACK_I,1);
    }

    // Legend strip bottom of map canvas
    {
        const float ly=my+mh-18; float lx2=mx+20;
        struct Leg { uint32_t hex; const char* lbl; bool sq; };
        const Leg legs[6]={
            {0x00E5FF,"SHOPS",true},
            {0x28F068,"AUTOROUTE A8",true},
            {0xFF3850,"DRAG 1000M",true},
            {0xFF8C1A,"PUBS GANGS",false},
            {0xFFCC28,"STATIONS",true},
            {0xFF42E8,"BIKE MEET",false}
        };
        for(int k=0;k<6;k++){
            u.box(lx2,ly-12,13,13,rgb(legs[k].hex,1),legs[k].sq?3:6.5f);
            lx2+=18+u.text(legs[k].lbl,lx2+18,ly,14.5f,W(.84f),BOLD_I)+18;
        }
    }

    const RadioStation&rs=radioList()[size_t(radioIdx)];
    const bool playing=(radioIdx!=RADIO_OFF_IDX()&&sound.musicOn>.5f);
    ugFooter(u,{{"ENTER",page==HOME?"GPS & ROULER":"DÉFINIR GPS"},{"UP DOWN","CHOISIR UN LIEU"},{"C","EFFACER GPS"},{"TAB","FERMER"}},rs,playing,sound.songBpm.load(),1);
}

// ================================================================ BIKER PUB INTERIOR OVERLAY (JOIN A GANG & UNLOCK SHOPS)
void Game::drawPub(UI&u){
    u.fade(0,0,u.W,u.H,UG_DARK(.82f),UG_DARK(.82f));
    const int cid=std::clamp(pubCrew,0,CREW_COUNT-1);
    const CrewSpec&c=crewList()[size_t(cid)];
    const auto&PL=cityPoiList();
    std::string pubName=std::string(c.name)+" PUB";
    for(auto&p:PL) if(p.kind==POI_PUB&&p.param==cid){ pubName=p.name; break; }

    const float w=980, h=640, x=u.W/2-w/2, y=u.H/2-h/2;
    ugFrame(u,x,y,w,h,1,14,rgb(c.hex,1),UG_BG(1));
    u.box(x+12,y+4,w-24,6,rgb(c.hex,1),3);

    u.text("PUB DE GANG  ·  "+std::string(c.district),x+46,y+58,21,rgb(c.hex,1),BOLD_I,0,3);
    u.text(pubName,x+46,y+126,62,W(),BLACK_I);
    u.text("QG DE  "+std::string(c.name)+"   ·   CHEF : "+c.leader,x+46,y+168,25,UG_CYAN(.92f),BOLD_I);
    u.text("\""+std::string(c.motto)+"\"",x+46,y+210,23,W(.80f),MEDIUM_I);

    // Gang Perk & Rank Info Boxes
    ugFrame(u,x+46,y+244,w-92,106,1,9,GREEN(.7f),UG_DARK(.85f));
    u.box(x+48,y+250,6,94,GREEN(),2);
    u.text("BONUS PASSIF DU GANG",x+74,y+278,18,W(.62f),BOLD,0,2);
    u.text(c.perk,x+74,y+318,30,GREEN(.95f),BLACK_I);

    const float rep=crewRep(cid);
    ugFrame(u,x+46,y+370,w-92,92,1,9,rgb(c.hex,.7f),UG_DARK(.85f));
    u.text("TON RANG",x+74,y+402,18,W(.62f),BOLD,0,2);
    u.text(std::string(crewRankName(rep))+"   ("+std::to_string(int(rep))+" REP DE GANG)",x+74,y+440,28,rgb(c.hex,1),BLACK_I);

    const bool needM1=(crew<0&&missionsDoneCount()<1&&demo==ME&&!wait);
    const bool already=(crew==cid);
    std::string note=needM1?"TERMINE LA MISSION 1 (PROLOGUE) POUR PROUVER TA VALEUR !":already?"TU ROULES DÉJÀ POUR CE GANG — SHOPS DÉBLOQUÉS !":(crew<0?"REJOINDRE DÉBLOQUE LES 3 SHOPS (PEINTURE, TUNING & NÉON) + $1,500 !":"CHANGER DE GANG ET ACTIVER LEUR BONUS");
    u.text(note,u.W/2,y+504,21,needM1?RED():GOLD(),BOLD_I,1);

    // Action Buttons
    const float bw=410, bh=64, by=y+h-96;
    const float bx1=u.W/2-bw-16, bx2=u.W/2+16;
    bool ov1=over(bx1,by,bw,bh);
    bool ov2=over(bx2,by,bw,bh);
    if(ov1&&click){ click=false; joinCrew(cid); }
    if(ov2&&click){ click=false; panel=NOTHING; sound.play(Sound::CLICK); }
    ugFrame(u,bx1,by,bw,bh,1,9,needM1?UG_STEEL(.5f):rgb(c.hex,1),needM1?UG_DARK(.7f):(ov1?rgb(c.hex,.95f):UG_SEL(1)));
    u.text(already?"CONTINUER AVEC CE GANG":("REJOINDRE "+std::string(c.name)),bx1+bw/2,by+42,23,needM1?W(.45f):W(),BLACK_I,1);
    ugFrame(u,bx2,by,bw,bh,1,9,ov2?UG_CYAN(1):UG_STEEL(1),ov2?UG_SEL(1):UG_DARK(1));
    u.text("RETOUR EN VILLE",bx2+bw/2,by+42,23,W(.92f),BLACK_I,1);

    const RadioStation&rs=radioList()[size_t(radioIdx)];
    const bool playing=(radioIdx!=RADIO_OFF_IDX()&&sound.musicOn>.5f);
    ugFooter(u,{{"ENTER","REJOINDRE"},{"ESC","RETOUR EN VILLE"}},rs,playing,sound.songBpm.load(),1);
}

// ================================================================ PORT D'AZURIA BIKE MEET OVERLAY (RASSEMBLEMENT DES MOTARDS)
void Game::drawMeet(UI&u){
    u.fade(0,0,u.W,u.H,UG_DARK(.84f),UG_DARK(.84f));
    static const int MEET_MIS[4]={4, 3, 1, 6}; // Duel du Port (m05), Départ Place Masséna (m04), Soirée Promenade (m02), Drag 1000m (m07)
    static const char* MEET_TAGS[4]={"PORT · OUTRUN","PLACE MASSÉNA","PROMENADE · SOIR","LIGNE DROITE · 1000M"};
    const auto&ML=missionList();

    const float w=1040, h=764, x=u.W/2-w/2, y=u.H/2-h/2-10;
    ugFrame(u,x,y,w,h,1,14,rgb(0xFF42E8,1),UG_BG(1));
    u.box(x+12,y+4,w-24,6,rgb(0xFF42E8,1),3);

    u.text("PORT D'AZURIA  ·  QUAI DES YACHTS  ·  RASSEMBLEMENT UNDERGROUND",x+44,y+52,19,rgb(0xFF70F0,1),BOLD_I,0,2.5f);
    u.text("BIKE MEET DU PORT",x+44,y+112,56,W(),BLACK_I);
    u.text("5 MOTOS CUSTOM SOUS LES NÉONS  ·  CHOISIS UN DÉFI ET LANCE LE DÉPART",x+44,y+148,20,UG_CYAN(.92f),BOLD_I);

    const float rx=x+44, rw=w-88, ry0=y+178, rh=86, rst=96;
    for(int i=0;i<4;i++){
        const int mi=MEET_MIS[i];
        if(mi<0||mi>=int(ML.size())) continue;
        const MissionSpec&m=ML[size_t(mi)];
        const CrewSpec&cr=crewList()[size_t(m.crew)];
        const float ry=ry0+i*rst;
        const bool sel=(row==i), done=missionDone(mi), ov=over(rx,ry,rw,rh);
        if(ov){
            row=i;
            if(click&&wipe<0){ click=false; sound.play(Sound::CHIME,.9f); launchMission(mi); return; }
        }
        if(sel) ugFrame(u,rx,ry,rw,rh,1,10,rgb(cr.hex,1),UG_SEL(1));
        else { u.box(rx,ry,rw,rh,UG_DARK(.80f),10); u.box(rx,ry,rw,rh,UG_STEEL(1),10,0,1.2f); }
        u.box(rx+2,ry+8,8,rh-16,rgb(cr.hex,1),2);

        u.box(rx+22,ry+10,172,22,rgb(cr.hex,.92f),4);
        u.text(MEET_TAGS[i],rx+108,ry+26,13.5f,K(),BLACK_I,1);
        u.text(std::string(m.title)+(done?"   [TERMINÉE]":""),rx+208,ry+30,25,done?GREEN():W(),BLACK_I);
        u.text(m.brief,rx+22,ry+60,18,W(.78f),MEDIUM);

        u.text(std::string(modeName(m.mode))+"  ·  "+todName(m.tod),rx+rw-24,ry+32,18,UG_CYAN(.92f),BOLD_I,2);
        const int rewCash=done?missionRematchCash(m):m.cash, rewRep=done?missionRematchRep(m):m.rep;
        u.text((done?"REVANCHE  ":"")+moneyText(rewCash)+"   +"+std::to_string(rewRep)+" REP",rx+rw-24,ry+64,21,done?UG_CYAN():GOLD(),BLACK_I,2);
    }
    // 5th replayable challenge: Chrono Checkpoints (Azuria Bay -> A8)
    {
        const float ry=ry0+4*rst;
        const bool sel=(row==4), ov=over(rx,ry,rw,rh);
        if(ov){
            row=4;
            if(click&&wipe<0){ click=false; sound.play(Sound::CHIME,.9f); launchChrono(0,false); return; }
        }
        if(sel) ugFrame(u,rx,ry,rw,rh,1,10,GOLD(1),UG_SEL(1));
        else { u.box(rx,ry,rw,rh,UG_DARK(.80f),10); u.box(rx,ry,rw,rh,UG_STEEL(1),10,0,1.2f); }
        u.box(rx+2,ry+8,8,rh-16,GOLD(1),2);
        u.box(rx+22,ry+10,172,22,GOLD(.95f),4);
        u.text("CHRONO · 4 SECT.",rx+108,ry+26,13.5f,K(),BLACK_I,1);
        const int bestM=std::clamp(int(save.get("chrono_medal_city",0.f)),0,3);
        const float pb=save.get("chrono_best_city",0.f);
        u.text(std::string("CHRONO EXPRESS · AZURIA BAY")+(bestM>0?"   ["+std::string(chronoMedalName(bestM))+"]":""),rx+208,ry+30,25,bestM>=3?GOLD():W(),BLACK_I);
        u.text("Contre-la-montre 3 600 m à checkpoints : vise Or / Argent / Bronze & bats ton record !",rx+22,ry+60,18,W(.78f),MEDIUM);
        u.text(pb>0.f?("RECORD  "+clockText(pb)):"AUCUN RECORD",rx+rw-24,ry+32,18,UG_CYAN(.92f),BOLD_I,2);
        u.text(bestM>=3?"PRIME RECORD / REVANCHE":"JUSQU'À $3,000   +500 REP",rx+rw-24,ry+64,21,GOLD(),BLACK_I,2);
    }

    // Bottom buttons
    const float bw=340, bh=54, by=y+h-72;
    const float bx1=u.W/2-bw-14, bx2=u.W/2+14;
    bool ov1=over(bx1,by,bw,bh), ov2=over(bx2,by,bw,bh);
    if(ov1&&click){ click=false; sound.play(Sound::CHIME,.9f); if(row==4) launchChrono(0,false); else launchMission(MEET_MIS[std::clamp(row,0,3)]); return; }
    if(ov2&&click){ click=false; panel=NOTHING; sound.play(Sound::CLICK); return; }
    ugFrame(u,bx1,by,bw,bh,1,9,rgb(0xFF42E8,1),ov1?rgb(0xFF42E8,.90f):UG_SEL(1));
    u.text("LANCER CE DÉFI",bx1+bw/2,by+36,22,W(),BLACK_I,1);
    ugFrame(u,bx2,by,bw,bh,1,9,ov2?UG_CYAN(1):UG_STEEL(1),ov2?UG_SEL(1):UG_DARK(1));
    u.text("RETOUR EN VILLE",bx2+bw/2,by+36,22,W(.92f),BLACK_I,1);

    const RadioStation&rs=radioList()[size_t(radioIdx)];
    const bool playing=(radioIdx!=RADIO_OFF_IDX()&&sound.musicOn>.5f);
    ugFooter(u,{{"ENTER","LANCER LE DÉFI"},{"UP DOWN","CHOISIR"},{"ESC","RETOUR EN VILLE"}},rs,playing,sound.songBpm.load(),1);
}

// ================================================================ TOP BAR & CAREER PANELS (CREWS, MISSIONS, SETTINGS, STATS)
void Game::drawBar(UI&u,float in){ (void)u; (void)in; }

void Game::drawCrews(UI&u){
    const float M=72, W2=u.W-2*M; u.fade(0,0,u.W,u.H,UG_DARK(.93f),UG_DARK(.93f));
    ugLogo(u,M,22,360,1); u.box(M,160,64,5,UG_CYAN(),2); u.text("GANGS DE MOTARDS",M+78,169,25,W(.92f),BOLD_I,0,4);
    u.text("ROULE JUSQU'AU PUB D'UN GANG EN VILLE POUR LE REJOINDRE",u.W-M,168,20,UG_CYAN(.90f),SEMI,2);
    const auto&CL=crewList(); const auto&PL=cityPoiList();
    const float gap=22, cw=(W2-3*gap)/4, ch=640, y0=214;
    for(int i=0;i<CREW_COUNT;i++){
        const CrewSpec&c=CL[size_t(i)]; const float x=M+i*(cw+gap);
        const bool sel=i==row, active=i==crew, ov=over(x,y0,cw,ch);
        std::string pubName="BIKER PUB";
        for(auto&p:PL) if(p.kind==POI_PUB&&p.param==i){ pubName=p.name; break; }
        if(ov&&click){ row=i; Keys kk; kk.pressed={K_ENTER}; panelKeys(kk); return; }
        ugFrame(u,x,y0,cw,ch,1,12,sel?rgb(c.hex,1):UG_STEEL(1),sel?UG_BG(1):UG_DARK(.86f));
        u.box(x+10,y0+4,cw-20,6,rgb(c.hex,1),3);
        if(active){ u.box(x+cw-118,y0+24,98,32,rgb(c.hex,.95f),5); u.text("ACTIF",x+cw-69,y0+47,20,K(),BLACK_I,1); }
        auto fit=[&](const std::string& s,float sz,Font fn){ float w=u.width(s,sz,fn); return w>cw-44?sz*(cw-44)/w:sz; };
        u.text(c.name,x+22,y0+96,fit(c.name,30,BLACK_I),W(),BLACK_I);
        std::string mot="\""+std::string(c.motto)+"\"";
        u.text(mot,x+22,y0+134,fit(mot,19,MEDIUM_I),rgb(c.hex,.95f),MEDIUM_I);
        u.text("PUB DU GANG",x+22,y0+196,17,W(.55f),BOLD,0,1.5f); u.text(pubName+" ("+c.district+")",x+22,y0+228,fit(pubName+" ("+c.district+")",22,BOLD_I),W(.94f),BOLD_I);
        u.text("CHEF DU GANG",x+22,y0+280,17,W(.55f),BOLD,0,1.5f); u.text(c.leader,x+22,y0+312,25,W(.94f),BOLD_I);
        u.text("BONUS DU GANG",x+22,y0+364,17,W(.55f),BOLD,0,1.5f); u.text(c.perk,x+22,y0+396,fit(c.perk,19,BOLD),GREEN(.95f),BOLD);
        const float rep=crewRep(i);
        u.text("TON RANG",x+24,y0+462,17,W(.55f),BOLD,0,1.5f); u.text(crewRankName(rep),x+24,y0+502,36,rgb(c.hex,1),BLACK_I);
        u.text(std::to_string(int(rep))+" REP DE GANG",x+24,y0+538,21,W(.75f),SEMI);
        ugFrame(u,x+22,y0+ch-72,cw-44,48,1,8,sel?rgb(c.hex,1):UG_STEEL(1),sel?UG_SEL(1):UG_DARK(1));
        u.text(active?"GPS VERS PUB (ACTIF)":"GPS VERS LE PUB >",x+cw/2,y0+ch-41,20,W(),BLACK_I,1);
    }
    const RadioStation&rs=radioList()[size_t(radioIdx)];
    const bool playing=(radioIdx!=RADIO_OFF_IDX()&&sound.musicOn>.5f);
    ugFooter(u,{{"ENTER","GPS VERS LE PUB"},{"< >","CHOISIR"},{"ESC","RETOUR"}},rs,playing,sound.songBpm.load(),1);
}

void Game::drawMissions(UI&u){
    const float M=72, W2=u.W-2*M; u.fade(0,0,u.W,u.H,UG_DARK(.93f),UG_DARK(.93f));
    ugLogo(u,M,22,360,1); u.box(M,160,64,5,UG_CYAN(),2); u.text("MISSIONS CARRIÈRE",M+78,169,25,W(.92f),BOLD_I,0,4);
    const auto&ML=missionList(); int doneN=0; for(int i=0;i<int(ML.size());i++) if(missionDone(i)) doneN++;
    ugFrame(u,u.W-M-420,34,420,58,1,10,GREEN(1),UG_BG(1));
    u.text(std::to_string(doneN)+" / "+std::to_string(ML.size())+" TERMINÉES  ·  "+moneyText(cash()),u.W-M-210,70,22,GREEN(),BLACK_I,1);
    const float y0=206, st=82, h=72;
    for(int v=0;v<8&&missionScroll+v<int(ML.size());v++){
        const int i=missionScroll+v; const MissionSpec&m=ML[size_t(i)];
        const float y=y0+v*st; const bool on=i==row, done=missionDone(i), ov=over(M,y,W2,h);
        if(ov&&click){ row=i; launchMission(i); return; }
        const CrewSpec&cr=crewList()[size_t(m.crew)];
        if(on) ugFrame(u,M,y,W2,h,1,9,UG_CYAN(1),UG_SEL(1));
        else { u.box(M,y,W2,h,UG_DARK(.78f),9); u.box(M,y,W2,h,UG_STEEL(1),9,0,1.2f); }
        u.box(M+2,y+6,8,h-12,rgb(cr.hex,1),2);
        u.text(std::to_string(i+1)+".  "+m.title+(done?"   [TERMINÉE]":""),M+28,y+32,26,done?GREEN():W(),BLACK_I);
        u.text(std::string(m.brief),M+28,y+58,19,W(.74f),MEDIUM);
        u.text(std::string(modeName(m.mode))+"  ·  "+todName(m.tod)+"  ·  "+cr.name,M+W2-340,y+34,20,UG_CYAN(),BOLD_I,2);
        const int rewCash=done?missionRematchCash(m):m.cash, rewRep=done?missionRematchRep(m):m.rep;
        u.text((done?"REVANCHE  ":"")+moneyText(rewCash)+"   +"+std::to_string(rewRep)+" REP",M+W2-24,y+46,done?22:26,done?UG_CYAN():GOLD(),BLACK_I,2);
    }
    const RadioStation&rs=radioList()[size_t(radioIdx)];
    const bool playing=(radioIdx!=RADIO_OFF_IDX()&&sound.musicOn>.5f);
    ugFooter(u,{{"ENTER","LANCER LA MISSION"},{"UP DOWN","DÉFILER (20)"},{"ESC","RETOUR"}},rs,playing,sound.songBpm.load(),1);
}

void Game::drawSettings(UI&u){
    const float M=72, w=std::min(960.f,u.W*.58f); u.fade(0,0,u.W*.74f,u.H,UG_DARK(.94f),K(0)); u.fade(0,u.H-190,u.W,190,K(0),UG_DARK(.85f),true);
    ugLogo(u,M,20,340,1); u.box(M,154,64,5,UG_CYAN(),2); u.text("OPTIONS · CYCLE 24H & BOÎTE DE VITESSES",M+78,163,22,W(.92f),BOLD_I,0,2.5f);
    const auto L=options(); const int N=int(L.size()); const float y0=180, st=54, h=47;
    ugFrame(u,M-14,y0-10,w+28,N*st+14,1,12,UG_CYAN(.7f),UG_BG(.7f));
    for(int i=0;i<N;i++){
        const float y=y0+i*st; if(!typing&&over(M,y,w,h)){ if(click){ row=i; change(i,1); } } const bool on=i==row, write=on&&typing;
        if(on) ugFrame(u,M,y,w,h,1,8,UG_CYAN(1),UG_SEL(1));
        else { u.box(M,y,w,h,UG_DARK(.78f),8); u.box(M,y,w,h,UG_STEEL(1),8,0,1.2f); }
        u.text(L[size_t(i)].name,M+24,y+22,20,W(.95f),BLACK_I,0,1); u.text(L[size_t(i)].note,M+24,y+40,15,W(.70f),MEDIUM);
        if(!write) u.text((i>1&&i<N-1&&on?"<  ":"")+L[size_t(i)].value+(i>1&&i<N-1&&on?"  >":""),M+w-24,y+31,21,i==N-1?GREEN():i==2?GOLD():(on?W():UG_CYAN()),BOLD_I,2,1);
        else { const std::string&d=draft; const float tw=std::max(60.f,u.width(d,28,BOLD_I,1)), x=M+w-36-tw; u.box(x-16,y+5,tw+36,h-10,UG_DARK(.9f),5); u.text(d,x,y+34,28,W(),BOLD_I,0,1); const float cx=x+u.width(d.substr(0,size_t(caret)),28,BOLD_I,1)+(caret?1:0); if(sinf(t*7)>-.35f) u.box(cx,y+9,4,h-18,UG_CYAN(),1); }
    }
    const RadioStation&rs=radioList()[size_t(radioIdx)];
    const bool playing=(radioIdx!=RADIO_OFF_IDX()&&sound.musicOn>.5f);
    if(typing) ugFooter(u,{{"ENTER","VALIDER"},{"UP DOWN","LETTRE"},{"< >","CURSEUR"},{"BACKSPACE","EFFACER"},{"ESC","ANNULER"}},rs,playing,sound.songBpm.load(),1);
    else ugFooter(u,{{"ENTER",row<2?"ÉDITER":"CHANGER"},{"UP DOWN","CHOISIR"},{"ESC","RETOUR"}},rs,playing,sound.songBpm.load(),1);
}

void Game::drawStats(UI&u){
    auto g=[&](const char*k){ return save.get(std::string("st_")+k); }; auto num=[](float v,const char*f="%.0f"){ char b[40]; snprintf(b,sizeof b,f,v); return std::string(b); };
    const float M=72, W2=u.W-2*M; u.fade(0,0,u.W,u.H,UG_DARK(.93f),UG_DARK(.93f));
    ugLogo(u,M,22,360,1); u.box(M,160,64,5,UG_CYAN(),2); u.text("PROFIL PILOTE UNDERGROUND",M+78,169,25,W(.92f),BOLD_I,0,4);
    const std::string crewLine=(crew>=0&&crew<CREW_COUNT)?(std::string(crewList()[size_t(crew)].name)+"  ·  "+crewRankName(crewRep(crew))):"PILOTE SOLO  ·  AUCUN GANG";
    ugFrame(u,u.W-M-460,30,460,118,1,12,UG_CYAN(1),UG_BG(1));
    u.text(myName,u.W-M-24,96,62,W(),BLACK_I,2); u.text(crewLine,u.W-M-24,132,22,UG_CYAN(),BOLD_I,2,1.5f);
    const float races=g("races"), ended=g("ended"), sec=g("s"), m=g("m");
    struct Big{ const char*n; std::string v; bool hi; };
    const Big B[6]={{"CRÉDITS",moneyText(cash()),true},{"REP TOTALE",std::to_string(totalRep()),false},{"VICTOIRES",num(g("p1")),false},{"DUELS GAGNÉS",num(g("outruns")),false},{"FRÔLEMENTS",num(g("nearmiss")),false},{"VITESSE MAX",num(g("top"))+" KM/H",false}};
    const float gap=18, cw=(W2-5*gap)/6;
    for(int i=0;i<6;i++){ const float x=M+i*(cw+gap); ugFrame(u,x,206,cw,146,1,10,B[i].hi?UG_CYAN(1):UG_STEEL(1),B[i].hi?UG_SEL(1):UG_BG(1)); float s=54; const float w=u.width(B[i].v,s,BLACK_I); if(w>cw-30) s*=(cw-30)/w; u.text(B[i].v,x+cw/2,286,s,W(),BLACK_I,1); u.text(B[i].n,x+cw/2,330,19,B[i].hi?UG_CYAN():W(.68f),BOLD,1,1.5f); }
    char hm[32]; snprintf(hm,sizeof hm,"%d:%02d H",int(sec/3600),int(sec/60)%60);
    int doneM=missionsDoneCount();
    struct Line{ const char*n; std::string v; };
    const Line L[2][7]={
        {{"COURSES LANCÉES",num(races)},{"COURSES TERMINÉES",num(ended)},{"MISSIONS",std::to_string(doneM)+" / "+std::to_string(missionList().size())},{"PASSAGES PARFAITS",num(g("pshifts"))},{"FRÔLEMENTS",num(g("nearmiss"))},{"DUELS GAGNÉS",num(g("outruns"))},{"ARRESTATIONS",num(g("busted"))}},
        {{"DISTANCE",num(m/1000,"%.1f")+" KM"},{"BALADE LIBRE",num(g("free_m")/1000,"%.1f")+" KM"},{"TEMPS DE JEU",hm},{"VITESSE MOY.",sec>1?num(m/sec*3.6f)+" KM/H":"-"},{"BOOSTS NOS",num(g("boosts"))},{"CHUTES",num(g("falls"))},{"COLLISIONS",num(g("cars"))}}
    };
    const float lw=(W2-40)/2;
    for(int c=0;c<2;c++){
        ugFrame(u,M+c*(lw+40),378,lw,7*52+18,1,10,UG_STEEL(1),UG_BG(.85f));
        for(int i=0;i<7;i++){ const float x=M+c*(lw+40)+12, y=390+i*52; u.box(x,y,lw-24,44,UG_DARK(i&1?.55f:.80f),5); u.text(L[c][i].n,x+18,y+30,22,W(.78f),SEMI,0,.5f); u.text(L[c][i].v,x+lw-42,y+31,26,UG_CYAN(),BOLD_I,2); }
    }
    const auto&T=trackList(); const float bw=(W2-3*gap)/4; for(int i=0;i<4&&i<int(T.size());i++){ const float x=M+i*(bw+gap), y=800; ugFrame(u,x,y,bw,102,1,10,UG_STEEL(1),UG_BG(1)); u.text(T[size_t(i)].name,x+22,y+36,22,UG_CYAN(.92f),BOLD_I); u.text(clockText(save.get("best_"+T[size_t(i)].id)),x+22,y+80,38,W(),BLACK_I); u.text("RECORD",x+bw-22,y+76,18,W(.50f),BOLD,2,1); }
    const RadioStation&rs=radioList()[size_t(radioIdx)];
    const bool playing=(radioIdx!=RADIO_OFF_IDX()&&sound.musicOn>.5f);
    ugFooter(u,{{"ESC","RETOUR"}},rs,playing,sound.songBpm.load(),1);
}

void Game::drawLeave(UI&u){
    u.fade(0,0,u.W,u.H,UG_DARK(.78f),UG_DARK(.78f)); const float w=760,h=300,x=u.W/2-w/2,y=u.H/2-h/2;
    ugFrame(u,x,y,w,h,1,14,UG_CYAN(1),UG_BG(1));
    u.text("QUITTER MOTO UNDERGROUND ?",u.W/2,y+92,46,W(),BLACK_I,1); u.text("Crédits, garage, gang et missions sont sauvegardés.",u.W/2,y+136,23,W(.78f),SEMI,1);
    for(int i=0;i<2;i++){ const float bw=310, bx=u.W/2+(i?12:-12-bw), by=y+184; if(over(bx,by,bw,74)){ row=i; if(click){ if(i){ close(); quit=true; } else { panel=NOTHING; click=false; } } } const bool on=row==i; if(on) ugFrame(u,bx,by,bw,74,1,9,i?RED(1):UG_CYAN(1),UG_SEL(1)); else { u.box(bx,by,bw,74,UG_DARK(.82f),9); u.box(bx,by,bw,74,UG_STEEL(1),9,0,1.2f); } u.text(i?"QUITTER":"RESTER",bx+bw/2,by+50,34,W(on?1:.8f),BLACK_I,1); }
}

void Game::drawTv(UI&u){
    const float bar=74, gone=tv.left(), w=gone<.20f?.5f*(1-gone/.20f):tvT<.26f?.5f+.5f*tvT/.26f:-1;
    if(tvFull){ const Take&q=tv.takes[tv.k]; u.box(0,0,u.W,bar,K(),0); u.box(0,u.H-bar,u.W,bar,K(),0); const float a=smooth01((tvT-.25f)/.3f), x=96; u.box(x,bar+34,206,50,UG_CYAN(.95f),6,0,0,-.16f); if(sinf(t*6)>-.4f) u.box(x+22,bar+52,15,15,K(),8); u.text("REPLAY",x+52,bar+72,33,K(),BLACK_I);
        const float y=u.H-bar-46, s=64; u.fade(0,u.H-bar-230,u.W,230,K(0),K(.62f*a),true); u.box(x-(1-a)*60,y-52,12,62,UG_CYAN(a),0,0,0,-.16f); u.text(q.m.text,x+34-(1-a)*60,y,s,W(a),BLACK_I); char c[48]; int m=int(q.m.clock/60); snprintf(c,sizeof c,"%d:%02d",m,int(q.m.clock)%60); if(q.m.kind!=GO) u.text(c,u.W-x,y,44,W(.85f*a),BOLD_I,2);
        u.text(PAD?PAD>1?"ROND  RÉSULTAT":"B  RÉSULTAT":"ÉCHAP  RÉSULTAT",x,u.H-26,24,W(.7f),SEMI_I,0,2); u.text(std::to_string(tv.k+1)+" / "+std::to_string(tv.takes.size()),u.W-x,u.H-26,24,W(.7f),SEMI_I,2,2); }
    if(w>=0){ const float L=u.W*1.35f, e=smooth01(w)*2-1; for(int i=0;i<2;i++) u.box((e*1.25f+(i?0:(w<.5f?.07f:-.07f)))*(u.W*1.1f)-L/2+u.W/2,-20,L,u.H+40,i?K():UG_CYAN(),0,0,0,-.28f); }
}

void Game::drawResult(UI&u){
    if(onTv()) drawTv(u); if(tvFull) return;
    float in=smooth01((pageT-.4f)/.6f), x=96-(1-in)*80; auto&T=R.w->trk; const Body&b=race.b[0]; u.fade(0,0,u.W*.76f,u.H,UG_DARK(.90f*in),K(0)); if(in<=0) return; const int n=field(); bool bust=race.busted;
    u.text(T.def.name+"  ·  "+modeName(race.mode)+"  ·  "+todName(tod),x,126,32,UG_CYAN(in),BOLD_I,0,2);
    if(bust){ bool f=sinf(t*15)>0; u.box(x,156,26,110,f?BLUE(in):BLUE(.25f*in),4); u.text("ARRÊTÉ",x+48,252,120,W(in),BLACK_I); u.text("Intercepté après "+clockText(bustAt),x+4,308,30,W(.85f*in),SEMI); }
    else if(race.mode==MODE_DRIFT){
        const bool passed=race.driftScore>=race.driftTarget;
        u.text(passed?"DRIFT RÉUSSI !":"DRIFT MANQUÉ",x,238,76,passed?UG_CYAN(in):W(in),BLACK_I);
        char score[80];
        snprintf(score,sizeof score,"%.0f / %.0f POINTS",race.driftScore,race.driftTarget);
        u.text(score,x+4,286,32,W(in),BOLD_I);
    } else if(race.mode==MODE_CHRONO){
        const int m=lastChronoMedal;
        const float4 mCol=m>=3?GOLD(in):m==2?W(in):m==1?rgb(0xE08A3C,in):RED(in);
        const std::string title=m>=3?"MÉDAILLE D'OR !":m==2?"MÉDAILLE D'ARGENT !":m==1?"MÉDAILLE DE BRONZE !":"HORS TEMPS";
        u.text(title,x,234,74,mCol,BLACK_I);
        std::string line="TEMPS  "+clockText(b.done);
        if(lastChronoNewBest) line+="   ·   NOUVEAU RECORD !";
        u.text(line,x+4,284,32,lastChronoNewBest?UG_CYAN(in):W(in),BOLD_I);
        const float cx=u.W-520, cy=136;
        ugFrame(u,cx,cy,450,280,in,12,mCol,UG_BG(.88f));
        u.text("BARÈME CHRONO",cx+28,cy+44,24,UG_CYAN(in),BLACK_I,0,1.5f);
        u.text("OR",cx+28,cy+96,26,GOLD(in),BLACK_I); u.text(clockText(race.chronoGold),cx+422,cy+96,28,GOLD(in),BLACK_I,2);
        u.text("ARGENT",cx+28,cy+142,26,W(in),BLACK_I); u.text(clockText(race.chronoSilver),cx+422,cy+142,28,W(in),BLACK_I,2);
        u.text("BRONZE",cx+28,cy+188,26,rgb(0xE08A3C,in),BLACK_I); u.text(clockText(race.chronoBronze),cx+422,cy+188,28,rgb(0xE08A3C,in),BLACK_I,2);
        const float pb=save.get("chrono_best_"+T.def.id,0.f);
        u.text("RECORD PERSO",cx+28,cy+244,22,UG_CYAN(in),BOLD_I); u.text(pb>0.f?clockText(pb):"--:--.--",cx+422,cy+244,26,UG_CYAN(in),BLACK_I,2);
    } else {
        const std::string p=std::to_string(b.place);
        float w=u.text(p,x-6,276,176,b.place<=3?UG_CYAN(in):W(in),BLACK_I,0,-3);
        u.text(TH[std::clamp(b.place,1,8)],x+w+4,204,64,b.place<=3?UG_CYAN(in):W(in),BLACK_I);
        const std::string headline=lastMissionWon?"MISSION ACCOMPLIE !":race.mode==MODE_OUTRUN?
            (race.outrunResult==1?"DUEL GAGNÉ":"DUEL PERDU"):(b.place==1?"VICTOIRE !":b.place<=3?"PODIUM !":"TERMINÉ");
        const float fs=72.f*std::min(1.f,(u.W-x-w-204.f)/u.width(headline,72,BLACK_I));
        u.text(headline,x+w+110,272,fs,W(in),BLACK_I);
    }
    if(lastCashGain>0||lastRepGain>0){
        ugFrame(u,x,310,860,64,in,9,GREEN(1),UG_BG(1)); u.box(x+2,314,8,56,GREEN(in),2);
        u.text("+"+moneyText(lastCashGain),x+28,354,32,GREEN(in),BLACK_I);
        u.text("+"+std::to_string(lastRepGain)+" REP",x+212,354,30,GOLD(in),BLACK_I);
        std::string detail="FRÔLEMENTS "+std::to_string(race.nearMisses)+"  ·  PASSAGES "+std::to_string(race.perfectShifts);
        if(lastStyleRep) detail="DONT STYLE  +"+moneyText(5*lastStyleRep)+"  ·  +"+std::to_string(lastStyleRep)+" REP";
        if(!lastRankUp.empty()) detail=lastRankUp;
        const float fs=21.f*std::min(1.f,420.f/u.width(detail,21,BOLD_I));
        u.text(detail,x+836,352,fs,UG_CYAN(in),BOLD_I,2);
    }
    std::vector<int> o; for(int i=0;i<n;i++) o.push_back(i); std::sort(o.begin(),o.end(),[&](int a,int b){ return race.b[a].place<race.b[b].place; });
    float y=428, first=race.b[o[0]].done; u.text("TEMPS",x+620,y-28,19,W(.55f*in),BOLD,2,2); u.text("GANG",x+836,y-28,19,W(.55f*in),BOLD,2,2);
    for(int k=0;k<int(o.size());k++){
        int i=o[k]; const Body&q=race.b[i]; float a=in*smooth01((pageT-.7f-.07f*k)/.35f), xx=x-(1-smooth01((pageT-.7f-.07f*k)/.35f))*50;
        if(!i) ugFrame(u,xx,y-14,860,48,a,7,UG_CYAN(1),UG_SEL(1));
        else { u.box(xx,y-14,860,48,UG_DARK(.78f*a),7); u.box(xx,y-14,860,48,UG_STEEL(a),7,0,1.f); }
        u.text(std::to_string(k+1),xx+48,y+22,30,W(a),BLACK_I,2);
        u.box(xx+68,y-3,10,28,i?colourOf(q.who,a):UG_CYAN(a),2);
        u.text(riderList()[size_t(q.who)].name,xx+96,y+22,30,W(a),BOLD_I);
        char s[32]; std::string tm=!i&&bust?"ARRÊTÉ":q.done<=0?"EN COURSE":clockText(q.done); if(k&&q.done>0&&first>0){ snprintf(s,sizeof s,"+%.2f",q.done-first); tm=s; }
        u.text(tm,xx+620,y+22,q.done>0?28:22,W(a*(q.done>0?1:.55f)),BOLD_I,2);
        int cid=(i==0)?crew:riderList()[size_t(q.who)].crew;
        if(cid>=0&&cid<CREW_COUNT) u.text(crewList()[size_t(cid)].name,xx+840,y+21,20,UG_CYAN(.90f*a),BOLD_I,2);
        y+=56;
    }
    float rx=u.W-96, ry=196; if(lapList.size()&&!bust){ float bst=1e9f; for(float l:lapList) bst=std::min(bst,l); ugFrame(u,u.W-520,130,450,70+70*float(lapList.size()+1),in,12,UG_CYAN(.7f),UG_BG(.85f)); u.text("TES TOURS",rx,ry-40,26,UG_CYAN(in),BOLD,2,2); for(size_t i=0;i<lapList.size();i++){ bool top=lapList[i]==bst; u.text(std::to_string(i+1),rx-300,ry+14,32,W(.65f*in),BOLD_I); u.text(clockText(lapList[i]),rx,ry+16,52,top?UG_CYAN(in):W(in),BLACK_I,2); ry+=70; } u.text("MEILLEUR",rx-300,ry+16,24,W(.65f*in),BOLD); u.text(clockText(best0),rx,ry+18,38,record?UG_CYAN(in):W(in),BLACK_I,2); }
    const RadioStation&rs=radioList()[size_t(radioIdx)];
    const bool playing=(radioIdx!=RADIO_OFF_IDX()&&sound.musicOn>.5f);
    if(tv.state==2) ugFooter(u,{{"ENTER","REJOUER"},{"V","REPLAY"},{"ESC","MENU"}},rs,playing,sound.songBpm.load(),in);
    else ugFooter(u,{{"ENTER","REJOUER"},{"ESC","MENU"}},rs,playing,sound.songBpm.load(),in);
}

void Game::drawWipe(UI&u){ if(wipe<0) return; float w=u.W*1.5f, e=smooth01(wipe)*2-1; for(int i=0;i<2;i++){ float x=(e*1.25f+(i?-.0f:(wipe<.5f?.10f:-.10f)))*(u.W*1.15f)-w/2+u.W/2; u.box(x,-20,w,u.H+40,i?K():CYAN(),0,0,0,-.28f); } }
