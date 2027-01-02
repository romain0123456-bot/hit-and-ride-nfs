// Underground Moto master HUD dispatcher & menus (Home, Free Ride, Pause, Pub, Meet, Career panels, Results).
#include "hud_common.h"

bool Game::onScreen(float3 p,float Wd,float2&at,float&far) const { float4x4 V=lookAt(shot.eye,shot.at,shot.roll), P=perspective(shot.fov,Wd/1080.f,.1f); float4 h=simd_mul(P,simd_mul(V,make_float4(p,1))); far=h.w; if(h.w<.5f) return false; at=simd_make_float2((h.x/h.w*.5f+.5f)*Wd,(.5f-.5f*h.y/h.w)*1080); return at.x>-80&&at.x<Wd+80&&at.y>-40&&at.y<1120; }

// ================================================================ master draw
void Game::draw(id<MTLTexture> out,id<MTLCommandBuffer> cb){
    UI&u=R.ui; PAD=pad; PAGE=page; PANEL=panel; u.begin(R.OW,R.OH); if(page==LOADING||!R.w){ drawLoading(u); drawWipe(u); R.blank(out,cb); return; }
    const bool rideOverlay=(page==RIDE&&(panel==WORLDMAP||panel==PUB||panel==MEET));
    if(plain) {}
    else if(page==HOME) drawHome(u);
    else if(page==SHED) drawShed(u);
    else if(page==RIDE&&frontT>=0) drawFront(u);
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
    View v; v.race=&seen(); v.looks=page==SHED?&shedLooks:&looks; v.bare=page==SHED&&!shedRiding; v.studio=page==SHED?&shedStudio:nullptr; v.who=page==SHED?bike:0; v.sprites=&glow; v.lights=&lamps; v.cam=shot; v.eyes=ours()&&shown==EYES; v.t=t; v.rain=show.rain; v.storm=std::max(weatherCycle.wetness,show.rain); v.dayHour=page==SHED?shedPreviewHour():dayTime; v.cut=cut; v.black=page==HOME?dim:0; v.blur=(page==PAUSED||rideOverlay)?.80f:page==RESULT&&!onTv()&&!vista()?.45f*smooth01((pageT-.3f)*1.5f):0; cut=false; R.render(v,out,cb);
}
void Game::drawToast(UI&u){
    if(toastT<=0||page==RESULT) return;
    float a=std::min(1.f,toastT*3), in=smooth01((toastLen-toastT)/.16f), z=1+.22f*(1-in), s=(loud?46:38)*z, w=u.width(toast,s,BLACK_I)+84, y=page==HOME?142:race.mode==MODE_ROAM&&shown==EYES?252:216, h=s*1.70f; a*=in;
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
        {"MODE CARRIÈRE",            doneM>=int(missionList().size())?"ROI D'AZURA BAY · "+std::to_string(doneM)+"/"+std::to_string(doneM)+" · REVANCHE":doneM>0?("NIV. "+std::to_string(1+totalRep()/300)+" · SAUVEGARDÉ"):("DÉBUTER · NINETEEN 500")},
        {"BALADE LIBRE",             "AZURA BAY, RUE PAR RUE"},
        {"COURSE RAPIDE",            std::string("< ")+modeName(gameMode)+" >"},
        {"GARAGE & PERSONNALISATION","APERÇU MOTOS"},
        {"CARTE DU MONDE & GPS",     "AZURA BAY"},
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
        if(ov){ freeRow=rMode; if(click){ gameMode=(gameMode+1)%MODE_COUNT; while(gameMode==MODE_ROAM||gameMode==MODE_STUNT) gameMode=(gameMode+1)%MODE_COUNT; sound.play(Sound::CLICK); } }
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
        const char*sub=(i==0)?"CIRCUIT + A8 + DRAG 1000M":(i==1)?"VILLAGE AMÉRICAIN":(i==2)?"CANYON DÉSERT":L[size_t(i)].id=="nice"?"LA VILLE DE LA CARRIÈRE, 1:1":"MONTAGNE TOUGE";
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
        u.text(B.name,bx+bw/2,bcy+46,std::min(23.f,23*(bw-14)/u.width(B.name,23,BLACK_I)),sel?W(in):UG_CYAN(in),BLACK_I,1);          // seven in a row: long names shrink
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

// ================================================================ GANG BAR, SEEN FROM INSIDE (JOIN THE GANG, RIDE ITS RACES)
void Game::drawPub(UI&u){
    const int cid=std::clamp(pubCrew,0,CREW_COUNT-1);
    const CrewSpec&c=crewList()[size_t(cid)];
    u.box(0,0,u.W,u.H,UG_DARK(1));
    // the picture fills the screen, whatever its shape, and drifts very slowly
    const float zoom=1.016f+.012f*sinf(t*.11f), shape=(u.W/u.H)/(16.f/9.f);
    const float su=std::min(1.f,shape)/zoom, sv=std::min(1.f,1.f/shape)/zoom, du=.5f+(1.f-su)*.30f*sinf(t*.07f), dv=.5f-(1.f-sv)*.25f;
    u.photo(root+"/assets/bars/"+c.id+".jpg",0,0,u.W,u.H,du-su*.5f,dv-sv*.5f,du+su*.5f,dv+sv*.5f,W());
    u.fade(0,0,u.W,170,UG_DARK(.86f),UG_DARK(0.f),true);
    u.fade(0,u.H-520,u.W,520,UG_DARK(0.f),UG_DARK(.96f),true);

    const float M=72;
    u.text("BAR DE GANG  ·  "+std::string(c.district),M,78,22,rgb(c.hex,1),BOLD_I,0,3);
    const float base=u.H-96;
    u.box(M,base-286,120,6,rgb(c.hex,1),3);
    u.text(c.name,M,base-206,78,W(),BLACK_I);
    u.text("\""+std::string(c.motto)+"\"   ·   CHEF : "+c.leader,M,base-160,24,W(.86f),MEDIUM_I);
    u.text("BONUS DU GANG",M,base-104,17,W(.60f),BOLD,0,2);
    u.text(c.perk,M,base-68,29,GREEN(.95f),BLACK_I);
    const float rep=crewRep(cid);
    u.text("TON RANG",M,base-26,17,W(.60f),BOLD,0,2);
    u.text(std::string(crewRankName(rep))+"   ("+std::to_string(int(rep))+" REP DE GANG)",M+110,base-26,21,rgb(c.hex,1),BLACK_I);
    const int level=crewRankLevel(rep);
    u.text(level<GIFT_JACKET?"PROCHAIN CADEAU : LE BLOUSON À 300 REP":level<GIFT_PAINT?"PROCHAIN CADEAU : LA PEINTURE À 800 REP":level<GIFT_BIKE?"PROCHAIN CADEAU : LA MOTO À 2800 REP":"BLOUSON, PEINTURE ET MOTO DU GANG OBTENUS",M,base+8,17,W(.80f),BOLD_I);

    const bool needM1=(crew<0&&missionsDoneCount()<1&&demo==ME&&!wait);
    const bool member=(crew==cid);
    const int race_=gangMission(cid);
    // the choices, bottom right: label, and for a job what it asks and what it pays
    struct Choice { std::string label, detail, pay; bool off; };
    std::vector<Choice> list; std::string note; float bw=520;
    if(pubJobs&&member){
        bw=700;
        for(int i=0;i<int(contractList().size());i++){ const ContractSpec&j=contractList()[size_t(i)]; if(j.crew!=cid) continue;
            const int pay=cid==CREW_REDLINE?int(roundf(j.cash*1.15f)):j.cash;
            list.push_back({j.title,job.id==i?"EN COURS":j.brief,"+$"+std::to_string(pay),false}); }
        if(job.on()) list.push_back({"ABANDONNER LE CONTRAT","","",false});
        list.push_back({"RETOUR AU BAR","","",false});
        note="CONTRATS DU GANG  ·  PAYÉS À CHAQUE RÉUSSITE";
    } else {
        list.push_back({member?("COURSE DU GANG"+std::string(race_>=0&&missionDone(race_)?"  (REVANCHE)":"")):("REJOINDRE "+std::string(c.name)),"","",needM1});
        if(member) list.push_back({"CONTRATS  ·  GAGNER DE L'ARGENT","","",false});
        list.push_back({"RETOUR EN VILLE","","",false});
        note=needM1?"TERMINE LA MISSION 1 POUR PROUVER TA VALEUR !":member?(race_>=0?std::string(missionList()[size_t(race_)].title):std::string("TU ROULES POUR CE GANG")):(crew<0?"ADHÉRER DÉBLOQUE LES ATELIERS + $1,500":"TU QUITTERAS "+std::string(crewList()[size_t(crew)].name));
    }
    const float bx=u.W-M-bw;
    float total=0; for(const Choice&o:list) total+=(o.detail.empty()?68.f:96.f)+16.f;
    float by=base-8-total;
    u.text(note,bx+bw,by-24,21,needM1?RED():GOLD(),BOLD_I,2);
    for(int i=0;i<int(list.size());i++){
        const Choice&o=list[size_t(i)]; const float bh=o.detail.empty()?68.f:96.f;
        const bool ov=over(bx,by,bw,bh);
        if(ov) row=i;
        if(ov&&click){ click=false; Keys k; k.pressed={K_ENTER}; panelKeys(k); return; }
        const bool sel=row==i;
        ugFrame(u,bx,by,bw,bh,1,9,o.off?UG_STEEL(.5f):sel?rgb(c.hex,1):UG_STEEL(1),o.off?UG_DARK(.8f):sel?UG_SEL(1):UG_DARK(.9f));
        if(sel&&!o.off) u.box(bx+10,by+12,7,bh-24,rgb(c.hex,1),2);
        if(o.detail.empty()) u.text(o.label,bx+bw/2,by+44,25,o.off?W(.45f):W(),BLACK_I,1);
        else { u.text(o.label,bx+34,by+42,25,W(),BLACK_I); u.text(o.detail,bx+34,by+74,19,W(.78f),MEDIUM_I); u.text(o.pay,bx+bw-26,by+56,30,GREEN(.95f),BLACK_I,2); }
        by+=bh+16;
    }

    const RadioStation&rs=radioList()[size_t(radioIdx)];
    const bool playing=(radioIdx!=RADIO_OFF_IDX()&&sound.musicOn>.5f);
    ugFooter(u,{{"ENTER","VALIDER"},{"UP DOWN","CHOISIR"},{"ESC","RETOUR EN VILLE"}},rs,playing,sound.songBpm.load(),1);
}

// ================================================================ PORT D'AZURIA BIKE MEET OVERLAY (RASSEMBLEMENT DES MOTARDS)
void Game::drawMeet(UI&u){
    u.fade(0,0,u.W,u.H,UG_DARK(.84f),UG_DARK(.84f));
    static const int MEET_MIS[4]={4, 3, 1, 6}; // Duel du quai (m05), Nuit du Negresco (m04), Soirée Promenade (m02), Drag 1000m (m07)
    static const char* MEET_TAGS[4]={"QUAI · OUTRUN","NEGRESCO · NUIT","PROMENADE · SOIR","LIGNE DROITE · 1000M"};
    const auto&ML=missionList();

    const float w=1040, h=764, x=u.W/2-w/2, y=u.H/2-h/2-10;
    ugFrame(u,x,y,w,h,1,14,rgb(0xFF42E8,1),UG_BG(1));
    u.box(x+12,y+4,w-24,6,rgb(0xFF42E8,1),3);

    u.text("PORT LYMPIA  ·  QUAI DES YACHTS  ·  RASSEMBLEMENT UNDERGROUND",x+44,y+52,19,rgb(0xFF70F0,1),BOLD_I,0,2.5f);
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
            if(click&&wipe<0){ click=false; sound.play(Sound::CHIME,.9f); launchChrono(townTrack(),false); return; }
        }
        if(sel) ugFrame(u,rx,ry,rw,rh,1,10,GOLD(1),UG_SEL(1));
        else { u.box(rx,ry,rw,rh,UG_DARK(.80f),10); u.box(rx,ry,rw,rh,UG_STEEL(1),10,0,1.2f); }
        u.box(rx+2,ry+8,8,rh-16,GOLD(1),2);
        u.box(rx+22,ry+10,172,22,GOLD(.95f),4);
        u.text("CHRONO · 4 SECT.",rx+108,ry+26,13.5f,K(),BLACK_I,1);
        const int bestM=std::clamp(int(save.get("chrono_medal_city",0.f)),0,3);
        const float pb=save.get("chrono_best_nice",0.f);
        u.text(std::string("CHRONO EXPRESS · AZURA BAY")+(bestM>0?"   ["+std::string(chronoMedalName(bestM))+"]":""),rx+208,ry+30,25,bestM>=3?GOLD():W(),BLACK_I);
        u.text("Contre-la-montre 3 600 m à checkpoints : vise Or / Argent / Bronze & bats ton record !",rx+22,ry+60,18,W(.78f),MEDIUM);
        u.text(pb>0.f?("RECORD  "+clockText(pb)):"AUCUN RECORD",rx+rw-24,ry+32,18,UG_CYAN(.92f),BOLD_I,2);
        u.text(bestM>=3?"PRIME RECORD / REVANCHE":"JUSQU'À $3,000   +500 REP",rx+rw-24,ry+64,21,GOLD(),BLACK_I,2);
    }

    // Bottom buttons
    const float bw=340, bh=54, by=y+h-72;
    const float bx1=u.W/2-bw-14, bx2=u.W/2+14;
    bool ov1=over(bx1,by,bw,bh), ov2=over(bx2,by,bw,bh);
    if(ov1&&click){ click=false; sound.play(Sound::CHIME,.9f); if(row==4) launchChrono(townTrack(),false); else launchMission(MEET_MIS[std::clamp(row,0,3)]); return; }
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
    u.text("ROULE JUSQU'AU BAR D'UN GANG EN VILLE POUR LE REJOINDRE",u.W-M,168,20,UG_CYAN(.90f),SEMI,2);
    const auto&CL=crewList(); const auto&PL=cityPoiList();
    const float gap=22, cw=(W2-3*gap)/4, ch=640, y0=214;
    for(int i=0;i<CREW_COUNT;i++){
        const CrewSpec&c=CL[size_t(i)]; const float x=M+i*(cw+gap);
        const bool sel=i==row, active=i==crew, ov=over(x,y0,cw,ch);
        std::string pubName="BIKER BAR";
        for(auto&p:PL) if(p.kind==POI_PUB&&p.param==i){ pubName=p.name; break; }
        if(ov&&click){ row=i; Keys kk; kk.pressed={K_ENTER}; panelKeys(kk); return; }
        ugFrame(u,x,y0,cw,ch,1,12,sel?rgb(c.hex,1):UG_STEEL(1),sel?UG_BG(1):UG_DARK(.86f));
        u.box(x+10,y0+4,cw-20,6,rgb(c.hex,1),3);
        if(active){ u.box(x+cw-118,y0+24,98,32,rgb(c.hex,.95f),5); u.text("ACTIF",x+cw-69,y0+47,20,K(),BLACK_I,1); }
        auto fit=[&](const std::string& s,float sz,Font fn){ float w=u.width(s,sz,fn); return w>cw-44?sz*(cw-44)/w:sz; };
        u.text(c.name,x+22,y0+96,fit(c.name,30,BLACK_I),W(),BLACK_I);
        std::string mot="\""+std::string(c.motto)+"\"";
        u.text(mot,x+22,y0+134,fit(mot,19,MEDIUM_I),rgb(c.hex,.95f),MEDIUM_I);
        u.text("BAR DU GANG",x+22,y0+196,17,W(.55f),BOLD,0,1.5f); u.text(pubName,x+22,y0+228,fit(pubName,22,BOLD_I),W(.94f),BOLD_I);
        u.text("CHEF DU GANG",x+22,y0+280,17,W(.55f),BOLD,0,1.5f); u.text(c.leader,x+22,y0+312,25,W(.94f),BOLD_I);
        u.text("BONUS DU GANG",x+22,y0+364,17,W(.55f),BOLD,0,1.5f); u.text(c.perk,x+22,y0+396,fit(c.perk,19,BOLD),GREEN(.95f),BOLD);
        const float rep=crewRep(i);
        u.text("TON RANG",x+24,y0+462,17,W(.55f),BOLD,0,1.5f); u.text(crewRankName(rep),x+24,y0+502,36,rgb(c.hex,1),BLACK_I);
        u.text(std::to_string(int(rep))+" REP DE GANG",x+24,y0+538,21,W(.75f),SEMI);
        ugFrame(u,x+22,y0+ch-72,cw-44,48,1,8,sel?rgb(c.hex,1):UG_STEEL(1),sel?UG_SEL(1):UG_DARK(1));
        u.text(active?"GPS VERS BAR (ACTIF)":"GPS VERS LE BAR >",x+cw/2,y0+ch-41,20,W(),BLACK_I,1);
    }
    const RadioStation&rs=radioList()[size_t(radioIdx)];
    const bool playing=(radioIdx!=RADIO_OFF_IDX()&&sound.musicOn>.5f);
    ugFooter(u,{{"ENTER","GPS VERS LE BAR"},{"< >","CHOISIR"},{"ESC","RETOUR"}},rs,playing,sound.songBpm.load(),1);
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
    const std::string scroll="DÉFILER ("+std::to_string(ML.size())+")";
    ugFooter(u,{{"ENTER","LANCER LA MISSION"},{"UP DOWN",scroll.c_str()},{"ESC","RETOUR"}},rs,playing,sound.songBpm.load(),1);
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
    const auto&T=trackList(); const int nT=int(T.size()); const float bw=(W2-(nT-1)*gap)/nT; for(int i=0;i<nT;i++){ const float x=M+i*(bw+gap), y=800; ugFrame(u,x,y,bw,102,1,10,UG_STEEL(1),UG_BG(1)); u.text(T[size_t(i)].name,x+22,y+36,22,UG_CYAN(.92f),BOLD_I); u.text(clockText(save.get("best_"+T[size_t(i)].id)),x+22,y+80,38,W(),BLACK_I); u.text("RECORD",x+bw-22,y+76,18,W(.50f),BOLD,2,1); }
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
    if(vista()){                                      // nothing over the view but a few words along the bottom
        const float in=smooth01((pageT-1.2f)/1.f); if(in<=0) return; const int place=race.b[0].place;
        if(halfway){ u.box(0,u.H-150,u.W,150,UG_DARK(.55f*in),0); u.text("SAINT-JEAN-CAP-FERRAT  ·  VILLA EPHRUSSI",72,u.H-92,40,W(in),BLACK_I,0,1.5f);
            u.text("ALLER : "+std::to_string(firstPlace)+(firstPlace==1?"ER":"E")+" EN "+clockText(firstTime)+"   ·   TOUT SE JOUE AU RETOUR",74,u.H-44,26,UG_CYAN(in),BOLD_I); u.text("ENTRÉE : REPARTIR VERS AZURA BAY",u.W-72,u.H-44,24,W(.8f*in),BOLD_I,2); return; }
        u.box(0,u.H-150,u.W,150,UG_DARK(.55f*in),0);
        static const char*const HIGH[5]={"","LE MONT ALBAN · LA RADE DE VILLEFRANCHE","PLACE MASSÉNA · AZURA BAY","LA PROMENADE · ROI D'AZURA BAY","LA PROMENADE DES ANGLAIS · AZURA BAY"};
        u.text(onHeights()?HIGH[onHeights()+(onHeights()==3&&place>1)]:onSquare()?"PLACE ROSSETTI · AZURA BAY":"AZURA BAY VUE DE LA COLLINE DU CHÂTEAU",72,u.H-92,40,W(in),BLACK_I,0,1.5f);
        u.text(dayClockText()+"   ·   "+std::to_string(place)+(place==1?"ER":"E")+(lastCashGain>0?"   ·   +$"+std::to_string(lastCashGain)+"   ·   +"+std::to_string(lastRepGain)+" REP":""),74,u.H-44,26,UG_CYAN(in),BOLD_I);
        u.text("ENTRÉE : REJOUER   ·   ÉCHAP : CONTINUER",u.W-72,u.H-44,24,W(.8f*in),BOLD_I,2);
        return;
    }
    float in=smooth01((pageT-.4f)/.6f), x=96-(1-in)*80; auto&T=R.w->trk; const Body&b=race.b[0]; u.fade(0,0,u.W*.76f,u.H,UG_DARK(.90f*in),K(0)); if(in<=0) return; const int n=field(); bool bust=race.busted;
    u.text(T.def.name+"  ·  "+modeName(race.mode)+"  ·  "+todName(tod),x,126,32,UG_CYAN(in),BOLD_I,0,2);
    if(bust){ bool f=sinf(t*15)>0; u.box(x,156,26,110,f?BLUE(in):BLUE(.25f*in),4); u.text("ARRÊTÉ",x+48,252,120,W(in),BLACK_I); u.text("Intercepté après "+clockText(bustAt),x+4,308,30,W(.85f*in),SEMI); }
    else if(race.mode==MODE_DRIFT||race.mode==MODE_STUNT){
        const bool passed=race.driftScore>=race.driftTarget;
        u.text(race.mode==MODE_STUNT?(passed?"SHOW RÉUSSI !":"SHOW MANQUÉ"):passed?"DRIFT RÉUSSI !":"DRIFT MANQUÉ",x,238,76,passed?UG_CYAN(in):W(in),BLACK_I);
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
