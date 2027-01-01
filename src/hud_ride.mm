// In-ride HUD: rider tags, GPS guidance, mode banners, helmet dash, analog tachometer & speedometer.
#include "hud_common.h"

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
    const std::string street=city?(cityGrid().onFastRoad(me.x,me.z,me.y)?std::string("VOIE PIERRE MATHIS"):cityGrid().streetName(me.x,me.z)):"", quarter=city?cityGrid().districtName(me.x,me.z):"";
    const std::string distTxt=city?(street.empty()||street==quarter?quarter:street+"  ·  "+quarter):R.w->trk.def.name;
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
    drawMap(u,178,u.H-172,126); drawList(u,hud); drawModeHud(u,hud);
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
    const float gx=helmet?u.W-170:cx-R-164, gw=108;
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
        const float tw=116, th=28, txP=helmet?gx-132:gx-4, tyP=helmet?cy+R-40:cy+R-18;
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
    for(int g=0;g<5;g++) u.arc(cx,cy,R+14.f+g*3.2f,0,6.2832f,5.f,UG_CYAN(.18f-.034f*g));
    u.arc(cx,cy,R+12,0,6.2832f,3.2f,UG_CYAN(.92f));
    // Nitro along the left of the dial: what is in the bottle, or how far the next one is filled
    {
        const float n0=-2.45f, n1=-.62f, k=b.nitro>0?std::min(1.f,b.nitro/3.4f):b.tanks>0?1.f:std::clamp(race.nosCharge/100.f,0.f,1.f), q=b.nitro>0?.80f+.20f*sinf(t*30):.92f;
        u.arc(cx,cy,R+30,n0,n1,13,K(.62f)); u.arc(cx,cy,R+30,n0,n1,2.f,UG_CYAN(.45f));
        if(k>.01f){ const float4 c=b.nitro>0||b.tanks>0?UG_CYAN(q):GOLD(.92f); u.arc(cx,cy,R+30,n0,n0+(n1-n0)*k,11,c); u.arc(cx,cy,R+30,n0,n0+(n1-n0)*k,20,simd_make_float4(c.x,c.y,c.z,.20f*c.w)); }
    }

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

