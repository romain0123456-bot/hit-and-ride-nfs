// Shared internal HUD styling, gamepad/key-cap glyphs, and widget helpers.
#pragma once
#include "game.h"
inline std::string clockText(float s){ if(s<=0) return "--:--.--"; char b[32]; int m=int(s/60); snprintf(b,sizeof b,"%d:%05.2f",m,s-m*60); return b; }
inline std::string moneyText(int v){ char b[32]; if(v>=1000) snprintf(b,sizeof b,"$%d,%03d",v/1000,v%1000); else snprintf(b,sizeof b,"$%d",v); return b; }
inline float smooth01(float x){ x=std::clamp(x,0.f,1.f); return x*x*(3-2*x); }
inline float4 W(float a=1){ return rgb(PAPER,a); } static float4 O(float a=1){ return rgb(ACCENT,a); } static float4 K(float a=1){ return rgb(INK,a); }
inline float4 RED(float a=1){ return rgb(0xFF2416,a); } static float4 BLUE(float a=1){ return rgb(0x2A6BFF,a); } static float4 CYAN(float a=1){ return rgb(0x00E5FF,a); } static float4 GREEN(float a=1){ return rgb(0x28F068,a); } static float4 GOLD(float a=1){ return rgb(0xFFC424,a); }
inline const char*const TH[9]={"","ER","E","E","E","E","E","E","E"};
inline float4 colourOf(int who,float a=1){ float3 c=riderList()[size_t(std::clamp(who,0,int(riderList().size())-1))].paint; float m=std::max(c.x,std::max(c.y,c.z)); c*=std::max(1.f,.42f/std::max(m,.01f)); return make_float4(c,a); }
inline void shade(UI&u,const std::string&s,float x,float y,float size,float4 c,Font f=BLACK_I,int al=0,float track=0){ float d=std::max(2.f,size*.028f); u.text(s,x+d,y+d*1.3f,size,rgb(0,.45f*c.w),f,al,track); u.text(s,x,y,size,c,f,al,track); }

inline int PAD=0; inline Game::Page PAGE=Game::LOADING; inline int PANEL=Game::NOTHING;
inline const char* named(const char*k){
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
    if(is("R")&&PAGE==Game::SHED) return ps?"#s":"X";
    if(is("C")||is("V")) return ps?"#t":"Y"; if(is("R")) return ride?"CROIX BAS":ps?"#t":"Y";
    if(is("T")&&PAGE==Game::SHED) return PAD==3?"CREATE":ps?"SHARE":"VIEW";
    if(is("J/K")||is("Q/E")) return ride?"CROIX G/D":ps?"L1/R1":"LB/RB";
    if(is("TAB")) return PAGE==Game::SHED?(ps?"#s":"X"):PAD==3?"CREATE":ps?"SHARE":"VIEW";
    return k;
}
inline float capWidth(UI&u,const char*k,float s){ return *k=='#'?s*.86f:u.width(k,s,BOLD); }
inline void capText(UI&u,const char*k,float cx,float y,float s,float a){
    if(*k!='#'){ u.text(k,cx,y,s,K(a),BOLD,1); return; } const float r=s*.36f, w=s*.13f, cy=y-s*.36f; auto P=[&](float x,float z){ return simd_make_float2(cx+x*r,cy+z*r); }; const float4 c[4]={rgb(0x3E6FD8,a),rgb(0xD8364A,a),rgb(0xB8509E,a),rgb(0x1F9E7E,a)};
    if(k[1]=='x'){ u.line({P(-.8f,-.8f),P(.8f,.8f)},w,c[0]); u.line({P(-.8f,.8f),P(.8f,-.8f)},w,c[0]); } else if(k[1]=='o') u.arc(cx,cy,r*.92f,0,6.2832f,w,c[1]); else if(k[1]=='s') u.line({P(-.82f,-.82f),P(.82f,-.82f),P(.82f,.82f),P(-.82f,.82f)},w,c[2],true); else u.line({P(0,-.95f),P(.95f,.72f),P(-.95f,.72f)},w,c[3],true);
}
inline float keyCap(UI&u,const char*k,const std::string&n,float x,float y,float a,float s=28){ k=named(k); float kw=std::max(capWidth(u,k,s*.86f)+s*.9f,s*1.45f); u.box(x,y-s*1.02f,kw,s*1.40f,W(.94f*a),7); capText(u,k,x+kw/2,y,s*.86f,a); return kw+12+u.text(n,x+kw+12,y,s,W(.92f*a),SEMI)+s*1.3f; }
inline float keyWidth(UI&u,const char*k,const std::string&n,float s=28){ return std::max(capWidth(u,named(k),s*.86f)+s*.9f,s*1.45f)+12+u.width(n,s,SEMI); }
inline void tank(UI&u,float x,float y,float s,float4 c){ u.box(x-s*.24f,y-s*.26f,s*.48f,s*.74f,c,s*.15f); u.box(x-s*.09f,y-s*.42f,s*.18f,s*.20f,c,s*.03f); u.box(x-s*.17f,y-s*.50f,s*.34f,s*.10f,c,s*.03f); }
inline void chevrons(UI&u,float x,float y,float s,int dir,int n,float4 c,float4 dark){ for(int pass=0;pass<2;pass++) for(int i=0;i<n;i++){ float cx=x+dir*(i-(n-1)*.5f)*s*.62f; u.line({simd_make_float2(cx-dir*s*.20f,y-s*.5f),simd_make_float2(cx+dir*s*.20f,y),simd_make_float2(cx-dir*s*.20f,y+s*.5f)},s*(pass?.17f:.30f),pass?c:dark); } }

// The menus' look: dark slate panels, a soft cyan glow on what is chosen, green chevrons (the mockups of 2027-01-02).
inline float4 UG_BG(float a=1){ return rgb(0x0C141E,.86f*a); }
inline float4 UG_DARK(float a=1){ return rgb(0x070C14,.92f*a); }
inline float4 UG_SEL(float a=1){ return rgb(0x11465A,.95f*a); }
inline float4 UG_CYAN(float a=1){ return rgb(0x55E6FF,a); }
inline float4 UG_STEEL(float a=1){ return rgb(0x96B4BE,.38f*a); }
inline float4 UG_FIRE(float a=1){ return rgb(0xFF8C1A,a); }
inline std::string upper(std::string s){ for(char&c:s) c=char(toupper(c)); return s; }

inline void ugFrame(UI&u,float x,float y,float w,float h,float a=1,float r=10,float4 border=rgb(0x55E6FF,1),float4 bg=rgb(0x0C141E,.86f)){
    border.w*=a; bg.w*=a;
    u.box(x-3,y-3,w+6,h+6,make_float4(border.x,border.y,border.z,.22f*border.w),r+3,16);
    u.box(x,y,w,h,bg,r);
    u.box(x,y,w,h,make_float4(border.x,border.y,border.z,.80f*border.w),r,0,2.f);
}

// A line of a menu: dark and dotted, with a green chevron; chosen, it glows cyan.
inline void ugButton(UI&u,float x,float y,float w,float h,bool sel,float a=1,bool chevron=true){
    if(sel){ u.box(x-2,y-2,w+4,h+4,rgb(0x19CFFF,.50f*a),11,22); u.box(x,y,w,h,rgb(0x113F52,.95f*a),9); }
    else u.box(x,y,w,h,rgb(0x172029,.86f*a),9);
    u.part(8,x+3,y+3,w-6,h-6,0,400,std::min(1024.f,w-6),std::min(160.f,h-6),simd_make_float4(1,1,1,(sel?.11f:.08f)*a));
    u.box(x,y,w,h,sel?UG_CYAN(a):UG_STEEL(a),9,0,2.f);
    if(chevron){ const float cy=y+std::min(h,60.f)/2; u.line({simd_make_float2(x+25,cy-9),simd_make_float2(x+35,cy),simd_make_float2(x+25,cy+9)},7.f,rgb(0x7DEC8A,a)); }
}
// the heading of a screen, in its slanted neon frame
inline float ugPlate(UI&u,const std::string&s,float x,float y,float a=1){
    const float w=u.width(s,44,BLACK_I)+60, h=72;
    u.box(x-4,y-4,w+8,h+8,UG_CYAN(.28f*a),10,18,0,-.24f); u.box(x,y,w,h,rgb(0x06101C,.90f*a),8,0,0,-.24f); u.box(x,y,w,h,UG_CYAN(a),8,0,3.f,-.24f);
    u.text(s,x+w/2,y+52,44,W(a),BLACK_I,1);
    return w;
}
inline float4 DIM(float a=1){ return rgb(0xAEBCC4,a); }

inline void ugSegBar(UI&u,float x,float y,float w,float h,float val01,float4 col,float a=1,int segs=10){
    const float gap=4.f, sw=(w-(segs-1)*gap)/segs;
    const int lit=std::clamp(int(roundf(std::clamp(val01,0.f,1.f)*segs)),1,segs);
    for(int i=0;i<segs;i++){
        const bool on=(i<lit);
        u.box(x+i*(sw+gap),y,sw,h,on?make_float4(col.x,col.y,col.z,a):W(.14f*a),2);
    }
}

inline void ugStars(UI&u,float x,float y,float sz,int lit,int total,float a=1){
    for(int i=0;i<total;i++){
        const float cx=x+i*(sz+6);
        u.box(cx,y-sz*.82f,sz,sz*.82f,(i<lit)?GOLD(a):W(.18f*a),3,0,0,-.18f);
        if(i<lit) u.box(cx+sz*.22f,y-sz*.60f,sz*.56f,sz*.38f,W(.45f*a),2,0,0,-.18f);
    }
}

// the name of the game, cut out of assets/menu/atlas.png (loaded into picture 8)
inline float ugLogo(UI&u,float x,float y,float w,float a=1){ u.part(8,x,y,w,w*.375f,0,0,640,240,simd_make_float4(1,1,1,a)); return w*.375f; }
inline float title(UI&u,float x,float y,float w,float a=1){ return ugLogo(u,x,y,w,a); }

inline float hints(UI&u,std::initializer_list<std::pair<const char*,const char*>> keys,float a){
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
inline void motto(UI&u,float x,float a){ (void)u; (void)x; (void)a; }

// One button to press and what it does. A pad shows its coloured A B X Y in a ring, a keyboard the key itself.
inline uint32_t promptHue(const char*k){ return !strcmp(k,"A")||!strcmp(k,"#x")?0x67E26Bu:!strcmp(k,"B")||!strcmp(k,"#o")?0xFF5A5Au:!strcmp(k,"X")||!strcmp(k,"#s")?0x4FB6FFu:!strcmp(k,"Y")||!strcmp(k,"#t")?0xFFD23Fu:0u; }
inline float promptCap(UI&u,const char*k){ return PAD&&promptHue(k)?40.f:std::max(capWidth(u,k,20)+22,38.f); }
// the dark bar of prompts, its right end at `right`; returns its left end
inline float promptBar(UI&u,std::initializer_list<std::pair<const char*,const char*>> keys,float right,float y,float a){
    const float h=58, gap=30, pad=24; float w=2*pad-gap;
    for(const auto&kp:keys) w+=promptCap(u,named(kp.first))+12+u.width(kp.second,26,BOLD,.5f)+gap;
    const float left=right-w; float x=left+pad, cy=y+h/2;
    u.box(left,y,w,h,rgb(0x060A12,.84f*a),15);
    for(const auto&kp:keys){
        const char*k=named(kp.first); const float kw=promptCap(u,k); const uint32_t hue=promptHue(k);
        if(PAD&&hue){ u.arc(x+kw/2,cy,18,0,6.2832f,3.f,rgb(hue,a)); if(*k=='#') capText(u,k,x+kw/2,cy+8,22,a); else u.text(k,x+kw/2,cy+8.5f,24,rgb(hue,a),BLACK,1); }
        else { u.box(x,cy-17,kw,34,W(.94f*a),7); capText(u,k,x+kw/2,cy+7,20,a); }
        x+=kw+12; x+=u.text(kp.second,x,cy+9,26,W(.95f*a),BOLD,0,.5f)+gap;
    }
    return left;
}
// what the radio plays; a click on it changes the station
inline void radioPill(UI&u,float x,float y,const RadioStation&rs,bool playing,float bpm,float a,bool alignRight,bool*clicked,bool canClick,float2 mouse,bool click){
    char rbuf[128];
    if(playing) snprintf(rbuf,sizeof rbuf,"EN LECTURE : %s - %.0f BPM",upper(songName(rs.songId)).c_str(),bpm);
    else snprintf(rbuf,sizeof rbuf,"RADIO COUPÉE  [%s]",PAD?(PAD>1?"L1 / R1":"LB / RB"):"J / K");
    const float rw=u.width(rbuf,19,BOLD,1)+58, h=42; if(alignRight) x-=rw;
    const bool ov=canClick&&mouse.x>=x&&mouse.x<=x+rw&&mouse.y>=y&&mouse.y<=y+h;
    if(ov&&click&&clicked) *clicked=true;
    u.box(x,y,rw,h,ov?UG_SEL(.90f*a):rgb(0x060A12,.74f*a),11);
    u.box(x,y,rw,h,UG_CYAN((ov?.85f:.22f)*a),11,0,1.4f);
    for(int i=0;i<3;i++){ const float bh=playing?(6+12*fabsf(sinf(float(i)*1.1f+bpm*.05f))):4; u.box(x+16+i*6,y+30-bh,4,bh,UG_CYAN(a),1); }
    u.text(rbuf,x+44,y+28,19,W(.90f*a),BOLD,0,1);
}
inline void ugFooter(UI&u,std::initializer_list<std::pair<const char*,const char*>> keys,const RadioStation&rs,bool playing,float bpm,float a,bool*radioClicked=nullptr,bool canClick=false,float2 mouse={-1,-1},bool click=false){
    const float y=u.H-70;
    u.fade(0,u.H-150,u.W,150,K(0),K(.66f*a),true);
    promptBar(u,keys,u.W-56,y,a);
    radioPill(u,56,y+8,rs,playing,bpm,a,false,radioClicked,canClick,mouse,click);
}

inline void ugBikeCard(UI&u,float px,float py,float pw,int bikeIdx,const Tuning&tu,int crewId,float a){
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

inline void trackLine(UI&u,int i,float cx,float cy,float r,float4 c,float w,float mark=-1){
    if(i==0||i==1){
        const CityGrid& G=cityGridOf("city");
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
        for(const auto& p:cityPoisOf("city")){ float2 q=pt(p.wx,p.wz); u.box(q.x-3.5f,q.y-3.5f,7,7,rgb(p.hex,c.w),p.kind<=POI_SHOP_NEON?1.8f:3.5f); }
        return;
    }
    auto&s=shapeOf(i); std::vector<float2> p; for(auto&q:s.p) p.push_back(simd_make_float2(cx+q.x*r,cy-q.y*r)); u.line(p,w+7,rgb(0,.35f),true); u.line(p,w,c,true); float2 a=p[0],b=p[1],d=simd_normalize(b-a),n=simd_make_float2(-d.y,d.x); u.line({a-n*13,a+n*13},6,W()); if(mark>=0){ float2 m=p[int(mark*p.size())%p.size()]; u.box(m.x-11,m.y-11,22,22,CYAN(),11); u.box(m.x-11,m.y-11,22,22,W(),11,0,3); }
}

