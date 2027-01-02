// In-ride HUD: rider tags, GPS guidance, mode banners, helmet dash, analog tachometer & speedometer.
#include "hud_common.h"

// ================================================================ WHILE RIDING (PURE NFSU2 HUD — ANALOG GAUGES, GPS, FUEL, SHOPS, GAS & BIKE MEET)
static float4 ICE(float a=1){ return rgb(0x6FE6FF,a); } static float4 GLASS(float a=1){ return rgb(0x07121C,.76f*a); }
// A thin glowing cyan line that goes from colour strength a to strength b.
static void glowLine(UI&u,float x,float y,float w,float a,float b){ u.fade(x,y-4,w,8,UG_CYAN(.14f*a),UG_CYAN(.14f*b)); u.fade(x,y-1.2f,w,2.4f,UG_CYAN(.95f*a),UG_CYAN(.95f*b)); }
// Top-left band that fades out to the right: cyan label, white value.
static void sideBand(UI&u,float y,float h,const char*label,const std::string&value,float a){
    const float w=390, m=w*.52f;
    u.fade(0,y,m,h,GLASS(a),GLASS(a)); u.fade(m,y,w-m,h,GLASS(a),GLASS(0));
    for(float yy:{y,y+h}){ glowLine(u,0,yy,m,a,.85f*a); glowLine(u,m,yy,w-m,.85f*a,0); }
    const float size=h*.80f, base=y+h*.5f+size*.35f;
    shade(u,value,64+u.width(label,size,BLACK_I)+14,base,size,W(a)); shade(u,label,64,base,size,ICE(a));
}
// Band fading at both ends, for the name of the street.
static void streetBand(UI&u,const std::string&name,float a){
    const float size=36*std::min(1.f,760/std::max(1.f,u.width(name,36,BOLD_I,.5f))), w=std::max(700.f,u.width(name,size,BOLD_I,.5f)+230), e=w*.24f, x=u.W/2-w/2, y=46, h=50;
    u.fade(x,y,e,h,GLASS(0),GLASS(a)); u.fade(x+e,y,w-2*e,h,GLASS(a),GLASS(a)); u.fade(x+w-e,y,e,h,GLASS(a),GLASS(0));
    for(float yy:{y,y+h}){ glowLine(u,x,yy,e,0,a); glowLine(u,x+e,yy,w-2*e,a,a); glowLine(u,x+w-e,yy,e,a,0); }
    shade(u,name,u.W/2,y+h*.5f+size*.35f,size,W(a),BOLD_I,1,.5f);
}
// Gold two-line badge left of the cockpit dial, tied to it by a thin cyan line.
static void comboBadge(UI&u,float right,float y,float join,const std::string&big,const std::string&label,float4 c,float meter=-1,float4 mc=UG_CYAN(1)){
    const float w=std::max({210.f,u.width(big,46,BLACK_I)+60,u.width(label,23,BOLD_I)+60}), x=right-w;
    u.fade(x,y,w*.45f,80,GLASS(0),GLASS(c.w)); u.fade(x+w*.45f,y,w*.55f,80,GLASS(c.w),GLASS(c.w));
    for(float yy:{y,y+80}){ glowLine(u,x,yy,w*.6f,0,.8f*c.w); glowLine(u,x+w*.6f,yy,w*.4f,.8f*c.w,.8f*c.w); }
    glowLine(u,right,y+80,std::max(0.f,join-right),.8f*c.w,.8f*c.w);
    shade(u,big,right-14,y+44,46,c,BLACK_I,2); shade(u,label,right-14,y+70,23,W(c.w),BOLD_I,2);
    if(meter>=0){ u.box(x+w*.35f,y+88,w*.65f-14,5,W(.22f),2); u.box(x+w*.35f,y+88,(w*.65f-14)*std::min(1.f,meter),5,mc,2); }
}
static std::string points(float v){ const int n=int(v); char b[24]; if(n>=1000) snprintf(b,sizeof b,"+%d %03d",n/1000,n%1000); else snprintf(b,sizeof b,"+%d",n); return b; }

void Game::drawTags(UI&u){
    struct Tag{ float far; int i; float2 at; float w=0,s=0; }; std::vector<Tag> v, put;
    for(int i=1;i<int(view.b.size());i++){ const Body&b=view.b[i]; if(b.state==AWAY) continue; float3 p=view.focus(i); p.y+=b.state==RIDING?1.95f-.35f*fabsf(b.lean):1.5f; Tag q; q.i=i; if(onScreen(p,u.W,q.at,q.far)&&q.far<140) v.push_back(q); }
    std::sort(v.begin(),v.end(),[](auto&a,auto&b){ return a.far<b.far; });
    for(auto q:v){          // nearest first: a tag that would cover another one moves up, twice at most; a far pack shows only its first names
        q.s=std::clamp(32-q.far*.20f,20.f,28.f); q.w=u.width(riderList()[size_t(view.b[q.i].who)].name,q.s,BOLD_I)+24;
        float x=q.at.x, y=std::max(150.f,q.at.y); const float h=q.s*1.25f+14;          // y = point of the chevron
        if(shown==EYES && (x<q.w/2+4 || x>u.W-q.w/2-4 || y>u.H*.65f)) continue; // keep tags clear of the cockpit
        if(fabsf(x-u.W/2)<360+q.w/2) y=std::max(y,190+h);          // and under the top bands
        if(shown==EYES){ if(x<390+q.w/2) y=std::max(y,252+h); } else if(race.mode!=MODE_ROAM && x<350+q.w/2 && y<490+h) continue;          // or clear of the ranking list
        bool hit=true; for(int again=0;again<3&&hit;again++){ hit=false; for(const auto&o:put) if(fabsf(o.at.x-x)<(o.w+q.w)/2+4 && fabsf(o.at.y-y)<h){ y=o.at.y-h; hit=true; } }
        if(hit||put.size()>=3) continue;
        q.at=simd_make_float2(x,y); put.push_back(q);
    }
    for(auto it=put.rbegin();it!=put.rend();++it){
        const Tag&q=*it; const Body&b=view.b[q.i]; const bool pol=b.who==COP(), orv=(q.i==race.outrunRival), nearC=(q.i==race.nearRival);
        const float a=std::clamp((140-q.far)/45,0.f,1.f)*(q.far<14?1:.90f), x=q.at.x, y=q.at.y, h=q.s*1.25f, top=y-13-h;
        u.box(x-q.w/2,top,q.w,h,rgb(0x0A1018,.80f*a),7);
        if(orv||nearC||pol) u.box(x-q.w/2,top,q.w,h,pol?(sinf(t*16)>0?BLUE(a):RED(a)):orv?GOLD(a):ICE(a),7,0,2);
        u.text(riderList()[size_t(b.who)].name,x,top+h*.5f+q.s*.34f,q.s,W(a),BOLD_I,1);
        u.line({simd_make_float2(x-11,y-9),simd_make_float2(x,y),simd_make_float2(x+11,y-9)},4,W(a));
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
        if(st==3||(st==4&&visitedMeet())||(st==5&&dragWon())||st==6){
            ob=activeMission>=0&&activeMission<int(missionList().size())
                ? std::string("Prochaine course · ")+missionList()[size_t(activeMission)].title
                : "Toutes les courses sont terminées !";
        }
        const float bw=std::min(540.f, std::max(u.width(ch,17,BLACK_I), u.width(ob,15,SEMI))+36.f), top=shown==EYES?204.f:24.f;
        u.box(34,top,bw,54,K(.72f*a),7,0,0,-.08f);
        u.box(34,top,bw,54,GOLD(.55f*a),7,0,1.5f,-.08f);
        u.text(ch,50,top+21,17,GOLD(.95f*a),BLACK_I);
        float obs=15.f; if(u.width(ob,obs,SEMI)>bw-28.f) obs*=(bw-28.f)/u.width(ob,obs,SEMI);
        u.text(ob,50,top+43,obs,W(.88f*a),SEMI);
    }
    // Bottom-left above local GPS radar: TAB World Map & GPS shortcut chip
    if(shown!=EYES){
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

        const float twTop=u.width(topLine,19,BLACK_I,0.8f);
        const float twSub=u.width(subLine,14,BOLD_I,0.8f);
        const float maxGw=std::min(620.f, std::max(320.f, u.W - 880.f));
        const float gw=std::clamp(std::max(twTop,twSub)+76.f, std::min(360.f,maxGw), maxGw);
        const float gh=48.f, gx=u.W/2-gw/2, gy=130.f;
        const float4 acc=gr.turnAround?GOLD(a):rgb(p.hex,a);

        u.box(gx,gy,gw,gh,rgb(0x06101B,.72f*a),9);
        u.box(gx,gy,gw,gh,make_float4(acc.x,acc.y,acc.z,.70f*acc.w),9,0,1.5f);
        const float acx=gx+29.f, acy=gy+gh*.5f;
        const float4 arCol=gr.turnAround?GOLD(a):UG_CYAN(a);
        auto arrow=[&](std::initializer_list<float2> pts,float4 c){ std::vector<float2> q; for(float2 d:pts) q.push_back(simd_make_float2(acx+d.x*.72f,acy+d.y*.72f)); u.line(q,3.6f,c); };
        auto P=[](float x,float y){ return simd_make_float2(x,y); };
        if(gr.turnDir==1){ // Turn RIGHT arrow
            arrow({P(-10,16),P(-10,-4),P(13,-4)},arCol); arrow({P(5,-13),P(15,-4),P(5,5)},arCol);
        } else if(gr.turnDir==-1){ // Turn LEFT arrow
            arrow({P(10,16),P(10,-4),P(-13,-4)},arCol); arrow({P(-5,-13),P(-15,-4),P(-5,5)},arCol);
        } else if(gr.turnDir==2){ // U-Turn arrow
            arrow({P(9,15),P(9,-9),P(-9,-9),P(-9,12)},GOLD(a)); arrow({P(-16,4),P(-9,14),P(-2,4)},GOLD(a));
        } else if(gr.turnDir==3){ // Arrived target bullseye
            u.box(acx-10,acy-10,20,20,GREEN(a),10,0,2.6f);
            u.box(acx-4,acy-4,8,8,GREEN(a),4);
        } else { // Straight UP arrow
            arrow({P(0,17),P(0,-15)},arCol); arrow({P(-10,-5),P(0,-16),P(10,-5)},arCol);
        }
        float topSz=19.f; if(twTop>gw-70.f) topSz*=(gw-70.f)/twTop;
        float subSz=14.f; if(twSub>gw-70.f) subSz*=(gw-70.f)/twSub;
        u.text(topLine, gx+56.f, gy+23.f, topSz, gr.turnAround?GOLD(a):W(a), BLACK_I, 0, 0.8f);
        u.text(subLine, gx+56.f, gy+40.f, subSz, acc, BOLD_I, 0, 0.8f);

        // Clean 3D-projected HUD Waypoint Pin over the active GPS destination (zero light/bloom artifacts!)
        float2 pinAt; float pinFar=0.f;
        const float3 pinW=v3(p.wx, G.elevation(p.wx,p.wz)+4.2f, p.wz);
        if(onScreen(pinW, u.W, pinAt, pinFar) && pinFar>18.f && pinFar<1800.f){
            const float px_=std::clamp(pinAt.x, 90.f, u.W-90.f);
            const float py_=std::clamp(pinAt.y, 210.f, u.H-150.f);
            const float dSz=10.f+1.8f*sinf(t*5.5f);
            u.line({simd_make_float2(px_,py_-dSz), simd_make_float2(px_+dSz,py_), simd_make_float2(px_,py_+dSz), simd_make_float2(px_-dSz,py_), simd_make_float2(px_,py_-dSz)}, 2.8f, acc);
            u.box(px_-3.5f, py_-3.5f, 7.f, 7.f, W(a), 3.5f);
            const float lw=u.width(totBuf,15,BLACK_I)+16.f;
            u.box(px_-lw/2, py_+dSz+4.f, lw, 22.f, K(.80f*a), 4);
            u.text(totBuf, px_, py_+dSz+20.f, 15.f, acc, BLACK_I, 1);
        }
    }
    // Prominent Shop / Biker Pub / Gas Station / Port Bike Meet / Mission Entry Prompt when within 46 m
    if(nearPoi>=0&&nearPoi<int(PL.size())&&PL[size_t(nearPoi)].kind!=POI_PLACE){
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
            action="ENTRER  "+std::string(p.name)+"  (BAR DE GANG)";
        } else {
            action="LANCER  "+std::string(p.name);
        }
        const float pw=keyWidth(u,"H",action,27);
        const float bw=std::max(pw+48,locked?540.f:0.f), bh=locked?88.f:64.f;
        const float bx=u.W/2-bw/2, by=shown==EYES?142.f:u.H-168;
        u.box(bx,by,bw,bh,K(.86f*a),9,0,0,-.12f);
        u.box(bx,by,bw,bh,locked?RED(.90f*a):rgb(p.hex,.95f*a),9,0,2.5f,-.12f);
        keyCap(u,"H",action,u.W/2-pw/2,by+43,a,27);
        if(locked) u.text("BLOQUÉ — ROULE JUSQU'À UN BAR POUR REJOINDRE UN GANG !",u.W/2,by+74,19,GOLD(a),BOLD_I,1);
    }
}

// Mode-specific NFSU2 HUD: Live Street + District badge, Outrun gap tug-of-war, Free Roam challenge prompt, Drag Shift RPM meter!
// the gang job under way, under the GPS card: what is left to do and the time left to do it
void Game::drawContract(UI&u,float a){
    if(!job.on()||race.mode!=MODE_ROAM||page!=RIDE) return;
    const ContractSpec&c=contractList()[size_t(job.id)]; const CrewSpec&cr=crewList()[size_t(c.crew)];
    char what[96], left[24];
    if(c.kind==JOB_WHEELIE) snprintf(what,sizeof what,"%.0f / %.0f M SUR LA ROUE ARRIÈRE",std::min(job.done,c.goal),c.goal);
    else if(c.kind==JOB_PASSES) snprintf(what,sizeof what,"%.0f / %.0f FRÔLEMENTS",job.done,c.goal);
    else if(c.kind==JOB_ESCAPE) snprintf(what,sizeof what,job.chased?"SÈME LA POLICE !":"LA POLICE ARRIVE…");
    else { int stops=0; while(stops<int(std::size(c.stops))&&c.stops[stops]) stops++; if(stops>1) snprintf(what,sizeof what,"ÉTAPE %d / %d%s",job.stop+1,stops,c.noFall?"  ·  SANS CHUTER":""); else snprintf(what,sizeof what,c.noHit?"NI CHUTE, NI CHOC":c.noFall?"SANS CHUTER":"SUIS LE GPS"); }
    const int secs=std::max(0,int(ceilf(job.limit-(race.clock-job.from)))); snprintf(left,sizeof left,"%d:%02d",secs/60,secs%60);
    const float w=520, h=64, x=u.W/2-w/2, y=188;
    u.box(x,y,w,h,rgb(0x06101B,.72f*a),9);
    u.box(x,y,w,h,rgb(cr.hex,.75f*a),9,0,1.5f);
    u.text(std::string("CONTRAT  ·  ")+c.title,x+18,y+26,18,rgb(cr.hex,a),BLACK_I);
    u.text(what,x+18,y+50,17,W(.92f*a),SEMI);
    u.text(left,x+w-18,y+43,30,secs<=15?RED(a):W(a),BLACK_I,2);
}

void Game::drawModeHud(UI&u,float a){
    const Body&me=race.b[0];
    const bool city=(R.w->trk.def.biome==CITY);
    const std::string street=city?(cityGrid().onFastRoad(me.x,me.z,me.y)?std::string("VOIE PIERRE MATHIS"):cityGrid().streetName(me.x,me.z)):"", quarter=city?cityGrid().districtName(me.x,me.z):"";
    const std::string place=city?(street.empty()?quarter:street):R.w->trk.def.name;
    streetBand(u,place+(R.w->trk.def.id=="nice"?" - AZURA BAY":""),a);
    const std::string under=race.mode==MODE_ROAM?dayClockText():std::string(modeName(race.mode))+"  ·  "+dayClockText(); const float uw=u.width(under,18,BOLD_I,1)+28;
    u.box(u.W/2-uw/2,101,uw,23,GLASS(.75f*a),6); u.text(under,u.W/2,118,18,W(.90f*a),BOLD_I,1,1);

    drawGpsHud(u,a);
    drawContract(u,a);

    // Sprint / Drag / Street X Drift / Chrono Progress bar (below top pill)
    if((race.mode==MODE_SPRINT||race.mode==MODE_DRAG||race.mode==MODE_DRIFT||race.mode==MODE_CHRONO)&&race.targetDist>0){
        const float pct=std::clamp(me.prog/race.targetDist,0.f,1.f), bw=360, bx=u.W/2-bw/2, by=134;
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
        u.box(u.W/2-pw/2,182,pw,40,K(.76f*a),7,0,0,-.12f);
        u.box(u.W/2-pw/2,182,pw,40,col,7,0,2.f,-.12f);
        u.text(cb,u.W/2,211,26,col,BLACK_I,1);
    }

    // Keep the combo by the instruments in roam so it never covers the GPS.
    if(race.mode==MODE_DRIFT){
        char sb[72]; snprintf(sb,sizeof sb,"DRIFT  %.0f  /  %.0f PTS",race.driftScore,race.driftTarget);
        const bool met=race.driftScore>=race.driftTarget;
        const float pw=u.width(sb,30,BLACK_I)+44;
        u.box(u.W/2-pw/2,182,pw,44,K(.74f*a),7,0,0,-.12f);
        u.box(u.W/2-pw/2,182,pw,44,met?GREEN(.9f*a):rgb(0xFF4FBF,.9f*a),7,0,2.f,-.12f);
        u.text(sb,u.W/2,214,30,met?GREEN(a):W(a),BLACK_I,1);
    }
    if(race.driftChain>40.f&&shown!=EYES){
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
        const float bw=460, bx=u.W/2-bw/2, by=138;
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
            const float by=shown==EYES?142.f:u.H-152;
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
    // FM radio: full tuner under the GPS when switching; small chip above the map (in the cockpit only while switching)
    const bool navigating=race.mode==MODE_ROAM&&R.w->trk.def.biome==CITY&&gpsPoi>=0;
    const bool bar=race.targetDist>0&&(race.mode==MODE_SPRINT||race.mode==MODE_DRAG||race.mode==MODE_DRIFT||race.mode==MODE_CHRONO);
    if(radioToastT>0&&!navigating&&!bar&&!job.on()) drawRadio(u,u.W/2,206,std::min(1.f,radioToastT*2.2f)*a,false);
    else if(shown!=EYES) drawRadio(u,178,u.H-330,a*.85f,true);
    else if(radioToastT>0) drawRadio(u,194,u.H-346,std::min(1.f,radioToastT*2.2f)*a,true);
}

void Game::drawAhead(UI&u){
    const Body&me=race.b[0]; if(bendT>.01f&&page!=RESULT){ float a=bendT*(hard?.72f+.28f*sinf(t*20):.90f), x=u.W/2+bend*std::min(430.f,u.W*.22f), y=u.H*.285f; chevrons(u,x+bend*8*sinf(t*7),y,86,bend,hard?3:2,hard?RED(a):W(a),K(.40f*bendT)); if(hard) shade(u,"FREINE",x,y+98,46,RED(a),BLACK_I,1,1); }
    if(cop&&me.state!=AWAY&&!race.busted){
        // Below the race timer & combo bar, leaving the GPS, Outrun and horizon clear even on narrow screens.
        const float x=u.W-408, y=shown==EYES?52.f:race.passChain>0?214.f:206.f, w=332;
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
        const float x=u.W-408, y=shown==EYES?52.f:206.f, w=332;
        char warning[64];
        if(rwGap>5.f) snprintf(warning,sizeof warning,"CHANTIER %.0f M  ·  VOIE GAUCHE",rwGap);
        else snprintf(warning,sizeof warning,"CHANTIER EN COURS  ·  VOIE GAUCHE");
        u.box(x,y,w,38,K(.84f),6);
        u.box(x,y,w,38,GOLD(.82f),6,0,1.5f);
        u.text(warning,x+w*.5f,y+26,16.5f,GOLD(1),BLACK_I,1);
    } else if(const float incGap=race.incidentAhead(); incGap>=0.f&&me.state==RIDING){
        const float x=u.W-408, y=shown==EYES?52.f:206.f, w=332;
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
    const Kk row[8]={{"UP","GAZ"},{"DOWN","FREIN"},{"SPACE","FREIN AR."},{"SHIFT","WHEELING"},{"N","NOS"},{"TAB","CARTE"},{man?"X":"C",man?"MONTER":"CAMÉRA"},{man?"Z":"J/K",man?"DESCENDRE":"RADIO"}};
    // Between the map and the dial, at the very bottom: never on the road.
    const float left=350, right=u.W-(shown==EYES?390:540), y=u.H-22;
    auto width=[&](float size){ float w=-size*1.3f; for(const auto&q:row) w+=keyWidth(u,q.k,q.n,size)+size*1.3f; return w; };
    const float size=std::min(17.f,17.f*(right-left-20)/width(17)), w=width(size);
    float x=(left+right-w)*.5f;
    u.box(x-14,y-size*1.35f,w+28,size*2.05f,K(.55f*a),8);
    for(const auto&q:row) x+=keyCap(u,q.k,q.n,x,y,a,size);
}

static void rideDial(UI& u,const Race& race,float cx,float cy,float R,float t,bool eyes);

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
    if(postcard()){                                  // nothing over the view but its name along the bottom
        const float in=smooth01((race.clock+vue::WAIT-.4f)*1.6f)*smooth01((vue::LOOK-race.clock)*3);
        u.box(0,u.H-150,u.W,150,UG_DARK(.55f*in),0);
        u.text(viewOf()->place,72,u.H-88,44,W(in),BLACK_I,0,1.5f);
        u.text(std::string(missionList()[size_t(runningMission)].title)+"   ·   "+dayClockText(),74,u.H-40,26,UG_CYAN(in),BOLD_I);
        return;
    }
    const Body&me=race.b[0]; const float hud=smooth01((race.clock+3.0f)*2);
    drawKeys(u,smooth01((race.clock+5.2f)*2)*smooth01((4-(race.clock-(race.roam?3:0)))*2));          // gone after 4 s of riding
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
    const bool helmet=shown==EYES;
    if(helmet) drawMap(u,196,u.H-182,134); else drawMap(u,178,u.H-172,126);
    if(!helmet) drawList(u,hud);
    drawModeHud(u,hud);
    const std::string now=race.clock<=0?std::string("0:00.00"):clockText(std::max(.001f,race.clock-me.lapT0));
    if(helmet){          // cockpit: two bands top left, and a slim third one for the time on laps
        const int n=field(); const std::string pos=std::to_string(me.place)+" / "+std::to_string(n);
        if(race.mode==MODE_ROAM){ sideBand(u,52,62,"CASH:",moneyText(cash()),hud); sideBand(u,126,62,"TEMPS:",now,hud); }
        else if(race.mode==MODE_CIRCUIT){ sideBand(u,52,62,"POS:",pos,hud); sideBand(u,126,62,"TOUR:",std::to_string(std::min(me.lap+1,race.laps))+" / "+std::to_string(race.laps),hud); sideBand(u,200,40,"TEMPS:",now,hud); }
        else if(n>1){ sideBand(u,52,62,"POS:",pos,hud); sideBand(u,126,62,"TEMPS:",now,hud); }
        else { sideBand(u,52,62,"TEMPS:",now,hud); sideBand(u,126,62,"RECORD:",clockText(best0),hud); }
        if(!cop&&deltaT>0&&haveDelta){ char d[24]; snprintf(d,sizeof d,"%+.2f",delta); const float a=std::min(1.f,deltaT*2); shade(u,d,64,292,42,delta<=0?ICE(a):GOLD(a),BLACK_I); }
    }
    // Top-right clock + Cash/Style
    else { float rx=u.W-76; u.fade(u.W-560,0,560,250,K(0),K(.30f*hud));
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
    const float R=helmet?132.f:148.f, cx=u.W-(helmet?208.f:212.f), cy=u.H-(helmet?190.f:206.f);
    const float gx=cx-R-164, gw=108;
    if(!helmet) u.fade(u.W-560,u.H-420,560,420,K(0),K(.42f));

    // Live badge: burnout, wheelie, stoppie, slides, drift points, clean passes
    if(helmet){
        const float right=cx-R-48, y=cy-92, join=cx-R-30; char big[48];
        if(race.burnout>.04f){ snprintf(big,sizeof big,"%.0f %%",race.burnout*100.f); snprintf(s,sizeof s,"BURNOUT · %.0f°C",race.tireTemp); comboBadge(u,right,y,join,big,s,UG_FIRE()); }
        else if(race.burnArm>.25f&&race.clutchSlip>.5f) comboBadge(u,right,y,join,"PRÊT BURN","LÂCHE L’EMBRAYAGE",GOLD());
        else if(race.wheelie>.08f||race.stoppie>.08f){
            const bool frontUp=race.wheelie>race.stoppie;
            const float angle=frontUp?race.wheelie:race.stoppie;
            const auto& zone=frontUp?Race::frontLift:Race::rearLift;
            const char* cue=race.highLift()?(frontUp?" · FREIN AR.":" · RELÂCHE"):race.balanced()?" · NOS ×1,5":"";
            snprintf(big,sizeof big,"%.0f°",angle*57.2958f);
            comboBadge(u,right,y,join,big,std::string(frontUp?"WHEELIE":"STOPPIE")+cue,race.highLift()?RED():race.balanced()?GREEN():GOLD(),angle/zone.limit,race.balanced()?GREEN():race.highLift()?RED():UG_CYAN(1));
        }
        else if(race.driftChain>40.f){ snprintf(s,sizeof s,"DRIFT ×%.1f%s",race.driftMul,race.controlledDrift()?" · MAÎTRISE":race.driftWallBonus?" · BORD":""); comboBadge(u,right,y,join,points(race.driftChain),s,GOLD(),race.driftHoldT/Race::driftWindow); }
        else if(race.powerSlide>.18f||race.rearSlide>.18f){ snprintf(big,sizeof big,"%.0f°",fabsf(race.driftAngle)*57.2958f); comboBadge(u,right,y,join,big,race.powerSlide>=race.rearSlide?"DRIFT PUISSANCE":"GLISSE ARRIÈRE",GOLD()); }
        else if(race.passChain>0){ snprintf(big,sizeof big,"SÉRIE %d",race.passChain); snprintf(s,sizeof s,"SPEED COMBO · NOS ×%.2f",race.nosMultiplier()); comboBadge(u,right,y,join,big,s,GOLD(),race.passTime/Race::passWindow); }
    } else {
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
    }
    // Compact Fuel Gauge (in the cockpit only when low) + Rear Tire Temperature pill (left of tachometer)
    if(race.fuelEnabled&&(!helmet||race.lowFuel||race.outOfFuel)){
        const float f01=std::clamp(race.fuel,0.f,1.f);
        const bool blink=(race.lowFuel && sinf(t*12.f)>0.f);
        const float4 fc=race.outOfFuel?RED(.98f):(race.lowFuel?(blink?RED(.98f):GOLD(.95f)):GREEN(.92f));
        const float fw=116, fh=36, fxP=helmet?cx-R-48-fw:cx-R-fw-18, fyP=helmet?cy+20:cy+R-82;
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
    if(helmet){
        u.dashBegin=u.mark();
        helmetDash(u,race);          // the bike's own display, part of the 3D handlebar
        u.dashEnd=u.mark();
        rideDial(u,race,cx,cy,R,t,true);
        return;
    }
    {
        char tb[28]; snprintf(tb,sizeof tb,"PNEU %.0f°C",race.tireTemp);
        const float4 tc=(race.tireTemp>112.f)?RED(.95f):(race.tireTemp>=62.f?GREEN(.95f):CYAN(.85f));
        const float tw=116, th=28, txP=gx-4, tyP=cy+R-18;
        u.box(txP,tyP,tw,th,K(.76f),5,0,0,-.14f);
        u.box(txP,tyP,tw,th,tc,5,0,1.4f,-.14f);
        u.text(tb,txP+tw/2,tyP+20,16,tc,BLACK_I,1);
    }
    rideDial(u,race,cx,cy,R,t,false);
    // NOS bottles above Gear box
    {
        const int capT=race.playerTune.maxTanks();
        const float ty=cy-132;
        for(int i=0;i<capT;i++){ const bool full=i<b.tanks; tank(u,gx+gw-14-i*28,ty,34,full?CYAN():W(.22f)); }
        if(b.nitro>0) shade(u,"NOS!",gx-72,ty+10,24,CYAN(.85f+.15f*sinf(t*28)),BLACK_I);
        else if(b.tanks>0) keyCap(u,"N","NOS",gx-84,ty+8,.85f*hud,16);
    }
    // Gear Indicator + Transmission Mode Pill
    {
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

// The one round dial of both views: tachometer with a double glowing ring, speed, and the curved NOS gauge on its left.
static void rideDial(UI& u,const Race& race,float cx,float cy,float R,float t,bool eyes){
    const Body& b=race.b[0]; char s[64];
    const float k=R/132;
    auto P=[&](float ang,float r){ return simd_make_float2(cx+sinf(ang)*r,cy-cosf(ang)*r); };
    u.box(cx-R-8,cy-R-8,(R+8)*2,(R+8)*2,rgb(0x06141E,.74f),R+8);
    for(int g=0;g<4;g++) u.arc(cx,cy,R+8+g*3.f,0,6.2832f,5.f,UG_CYAN(.17f-.04f*g));
    u.arc(cx,cy,R+8,0,6.2832f,3.6f,ICE(.96f));
    u.arc(cx,cy,R-1,0,6.2832f,1.6f,UG_CYAN(.55f));

    // Nitro along the left of the dial: what is in the bottle, or how far the next one is filled
    {
        const float n0=-2.50f, n1=-.62f, r=R+26*k, f=b.nitro>0?std::min(1.f,b.nitro/3.4f):b.tanks>0?1.f:std::clamp(race.nosCharge/100.f,0.f,1.f), q=b.nitro>0?.80f+.20f*sinf(t*30):.94f;
        u.arc(cx,cy,r,n0,n1,14*k,rgb(0x06141E,.66f)); u.arc(cx,cy,r+9*k,n0,n1,2.f,UG_CYAN(.75f));
        if(f>.01f){ const float4 c=b.nitro>0||b.tanks>0?UG_CYAN(q):GOLD(.92f); u.arc(cx,cy,r,n0,n0+(n1-n0)*f,11*k,c); u.arc(cx,cy,r,n0,n0+(n1-n0)*f,20*k,simd_make_float4(c.x,c.y,c.z,.20f*c.w)); }
        const float lx=cx-R*.84f, ly=cy+R+20*k;
        shade(u,"NOS",lx,ly,32*k,b.nitro>0?UG_CYAN(.8f+.2f*sinf(t*28)):W(),BLACK_I,2);
        if(eyes) for(int i=0;i<race.playerTune.maxTanks();i++){ const float x=lx-u.width("NOS",32*k,BLACK_I)-16-i*15; u.box(x,ly-16*k,10,10,i<b.tanks?UG_CYAN(1):W(.25f),5); }
        // outer arc on the right, red at the bottom
        u.arc(cx,cy,r,.70f,1.55f,2.f,UG_CYAN(.60f)); u.arc(cx,cy,r,1.65f,2.45f,8*k,RED(.80f));
    }

    // Scale: one number per thousand turns (one in two on very high revving engines), red near the limit
    const float a0=-2.44f, span=4.62f;
    const float redline=bikeRedline(b.bike);
    const int maxK=std::max(8,int(ceilf(redline/1000.f))), step=maxK>12?2:1;
    const float rpmNorm=std::clamp(b.rpm,0.f,1.03f), fNow=std::clamp(bikeRpm(b.bike,b.rpm)/(maxK*1000.f),0.f,1.f);
    const float aNow=a0+span*fNow, aRed=a0+span*std::clamp((redline*.86f)/(maxK*1000.f),0.f,1.f);
    u.arc(cx,cy,R-6,aRed,a0+span,7*k,RED(.85f));
    if(race.mode==MODE_DRAG) u.arc(cx,cy,R-6,a0+span*.78f,a0+span*.94f,7*k,GREEN(.75f));
    if(fNow>.01f) u.arc(cx,cy,R-6,a0,std::min(aNow,aRed),3.f,ICE(.85f));
    for(int i=0;i<=maxK*4;i++){
        const float f=float(i)/(maxK*4), ang=a0+span*f; const bool major=i%4==0, red=ang>=aRed-.01f;
        u.line({P(ang,R-(major?22:16)*k),P(ang,R-10*k)},major?3.f:1.4f,red?RED(.95f):W(major?.95f:.55f));
        if(major&&(i/4)%step==0){ const float2 q=P(ang,R-36*k); snprintf(s,sizeof s,"%d",i/4); u.text(s,q.x,q.y+8*k,22*k,red?RED():W(.94f),BOLD_I,1); }
    }

    // Hub rings, red needle, shift light
    u.arc(cx,cy,38*k,0,6.2832f,6*k,UG_CYAN(.18f)); u.arc(cx,cy,38*k,0,6.2832f,2.6f,ICE(.90f));
    u.arc(cx,cy,23*k,0,6.2832f,2.f,UG_CYAN(.80f));
    const float2 tip=P(aNow,R-18*k), foot=P(aNow,12*k);
    u.line({foot,tip},9*k,RED(.28f)); u.line({foot,tip},4.6f*k,RED()); u.line({P(aNow,40*k),tip},1.4f,rgb(0xFFB0A0,.9f));
    u.box(cx-8*k,cy-8*k,16*k,16*k,ICE(.95f),8*k);
    if(rpmNorm>.88f&&(sinf(t*28)>0||rpmNorm>.95f)) u.box(cx-6,cy-62*k,12,12,rpmNorm>.95f?RED():UG_CYAN(1),6);

    // Gear (behind the bike it has its own box), then the speed
    if(eyes){ snprintf(s,sizeof s,"%d",b.gear); shade(u,b.speed<-.05f?"R":s,cx+62*k,cy+12*k,38*k,rgb(0x8FD4E4),BLACK_I,1); }
    snprintf(s,sizeof s,"%.0f",fabsf(b.speed)*3.6f);
    shade(u,s,cx,cy+94*k,74*k,W(),BLACK_I,1,-1);
    u.text("km/h",cx,cy+117*k,23*k,ICE(.92f),BOLD_I,1,1);
}
