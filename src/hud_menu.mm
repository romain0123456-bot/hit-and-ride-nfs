// The main screens of the menus: home (over the Château at sunset), the choice of a bike (in the workshop) and the career.
#include "hud_common.h"

// the kind of a bike, in capitals (toupper leaves accents alone, so they are written out)
static std::string kindName(const std::string&k){
    static const char*const T[][2]={{"Street triple","ROADSTER 3 CYLINDRES"},{"Superbike","SPORTIVE"},{"V-twin cruiser","CRUISER V-TWIN"},{"Scrambler","SCRAMBLER"},{"Single cylinder","MONOCYLINDRE"},{"Supermoto","SUPERMOTARD"},{"Touring V-twin","GRAND TOURISME V-TWIN"}};
    for(const auto&t:T) if(k==t[0]) return t[1];
    return upper(k);
}

// ================================================================ HOME
void Game::drawHome(UI&u){
    if(panel==SETTINGS){ drawSettings(u); return; } if(panel==STATS){ drawStats(u); return; }
    if(panel==CREWS){ drawCrews(u); return; } if(panel==MISSIONS){ drawMissions(u); return; }
    if(panel==WORLDMAP){ drawWorldMap(u); return; } if(panel==PUB){ drawPub(u); return; }
    if(panel==FREERIDE){ drawFreeRide(u); return; }

    const float in=smooth01(pageT/.6f), sl=(1-in)*-60;
    const float4 night=rgb(0x03070E,.88f*in), half=rgb(0x03070E,.62f*in), clear=rgb(0x03070E,0);
    u.fade(0,0,550,u.H,night,half); u.fade(550,0,510,u.H,half,clear);
    u.fade(0,u.H-230,u.W,230,clear,rgb(0x03070E,.82f*in),true);
    ugLogo(u,80+sl,38,640,in);

    const int doneM=missionsDoneCount(), nM=int(missionList().size());
    const bool hasCrew=crew>=0&&crew<CREW_COUNT;
    const float x=101+sl, w=570;
    // point at a line with the mouse, click to take it
    auto pointer=[&](int act,float y,float h){ if(panel||!over(x,y,w,h)) return; homeRow=act; if(click&&wipe<0){ click=false; homeAction(act,0); } };

    struct Line { int act; float y; const char*label; };
    const Line L[7]={{0,292,"CARRIÈRE / UNDERGROUND"},{2,362,"COURSE IMMÉDIATE"},{1,432,"BALADE LIBRE"},{3,502,"MON GARAGE / CUSTOMISATION"},
                     {6,572,"CHOIX DU GANG"},{7,732,"OPTIONS / CONFIGURATION"},{8,802,"QUITTER LE JEU"}};
    for(const Line&l:L){
        const float h=l.act==6?150.f:60.f;
        pointer(l.act,l.y,h);
        const bool sel=homeRow==l.act;
        ugButton(u,x,l.y,w,h,sel,in);
        u.text(l.label,x+64,l.y+41,33,W(in),BOLD,0,.3f);
        if(l.act==0) u.text(sel?"MISSIONS  >":std::to_string(doneM)+" / "+std::to_string(nM),x+w-20,l.y+38,22,sel?UG_CYAN(in):DIM(.8f*in),BOLD_I,2,1);
        if(l.act==2&&sel) u.text(std::string("<  ")+modeName(gameMode==MODE_ROAM?MODE_CIRCUIT:gameMode)+"  >",x+w-20,l.y+38,22,UG_CYAN(in),BOLD_I,2,1);
        if(sel){          // the arrows pointing at the line
            const float cy=l.y+30, b=3*sinf(t*4.f);
            auto arrow=[&](float ax,float4 c){ u.line({simd_make_float2(ax,cy-23),simd_make_float2(ax+19,cy),simd_make_float2(ax,cy+23)},13.f,c); };
            arrow(57+sl-b,UG_CYAN(in)); arrow(x+w+20+b,rgb(0x7DFFB0,in)); arrow(x+w+46+b,UG_CYAN(in));
        }
    }
    // the four gangs: their emblems
    {
        const float y=572+58;
        for(int s=0;s<4;s++){
            const float ex=x+46+s*128; const int c=gangSlot(s); const bool mine=crew==c;
            if(!panel&&over(ex-8,y,100,84)) gangPick=s;
            const bool on=homeRow==6&&gangPick==s;
            if(mine){ u.box(ex-6,y,96,84,rgb(crewList()[size_t(c)].hex,.28f*in),10); u.box(ex-6,y,96,84,rgb(crewList()[size_t(c)].hex,in),10,0,2.f); }
            if(on){ u.box(ex-8,y-2,100,88,UG_CYAN(.30f*in),12,14); u.box(ex-6,y,96,84,UG_CYAN(in),10,0,2.f); }
            u.part(8,ex,y,84,84,s*128.f,256,128,128,simd_make_float4(1,1,1,(hasCrew&&!mine&&!on?.55f:1.f)*in));
        }
    }
    // the pilot
    {
        const float y=893, h=148; pointer(9,y,h);
        const bool sel=homeRow==9;
        if(sel) u.box(x-2,y-2,w+4,h+4,rgb(0x19CFFF,.50f*in),12,22);
        u.box(x,y,w,h,rgb(0x0C141E,.84f*in),10); u.box(x,y,w,h,sel?UG_CYAN(in):UG_STEEL(in),10,0,2.f);
        const std::string lv=std::to_string(1+totalRep()/300);
        const std::pair<const char*,std::string> R_[4]={{"PILOTE : ",myName},{"RÉPUTATION : ","NIVEAU "+lv},{"CRÉDITS : ",moneyText(cash())},{"TERRITOIRE : ","AZURA BAY ("+std::to_string(nM?doneM*100/nM:0)+" %)"}};
        for(int i=0;i<4;i++){ const float by=y+36+i*32, lw=u.text(R_[i].first,x+22,by,27,DIM(in),MEDIUM); u.text(R_[i].second,x+22+lw,by,27,W(in),BLACK); }
        if(sel) u.text("PROFIL  >",x+w-20,y+36,22,UG_CYAN(in),BOLD_I,2,1);
    }

    promptBar(u,{{"ENTER","SÉLECTIONNER"},{"ESC","QUITTER"},{"B","CHOISIR MOTO"},{"V","GANGS"},{"TAB","CARTE"}},u.W-56,u.H-98,in);
    const RadioStation&rs=radioList()[size_t(radioIdx)];
    const bool playing=(radioIdx!=RADIO_OFF_IDX()&&sound.musicOn>.5f);
    bool radClick=false;
    radioPill(u,u.W-56,40,rs,playing,sound.songBpm.load(),in,true,&radClick,!panel,mouse,click);
    if(radClick) setRadio(radioIdx+1,true);

    if(panel==LEAVE) drawLeave(u);
}

// ================================================================ BALADE LIBRE & COURSE IMMÉDIATE: CIRCUIT, MODE, HOUR AND BIKE
// The chosen bike stands in the workshop behind the menu (Game::stageBike).
void Game::drawFreeRide(UI&u){
    const float4 clear=rgb(0x03070E,0);
    u.fade(0,0,720,u.H,rgb(0x03070E,.70f),clear);
    u.fade(0,0,u.W,170,rgb(0x03070E,.70f),clear,true);
    u.fade(0,u.H-420,u.W,420,clear,rgb(0x03070E,.92f),true);
    const auto&L=trackList();
    const int rMode=freeIsRace?1:-1, rTod=freeIsRace?2:1, rBike=freeIsRace?3:2, rGo=freeIsRace?4:3;
    const int bk=std::clamp(freeBikeIdx,0,BIKES()-1);
    const BikeSpec&B=bikeList()[size_t(bk)];

    ugPlate(u,freeIsRace?"COURSE IMMÉDIATE":"BALADE LIBRE",80,48);
    const float ns=std::min(104.f,104.f*620.f/std::max(1.f,u.width(B.name,104,BLACK_I)));
    shade(u,B.name,90,236,ns,W());
    u.text(kindName(B.kind),94,284,30,UG_CYAN(),BOLD,0,4);

    // circuit, mode and hour
    const float x=80, w=520, h=60;
    auto chooser=[&](int r,float y,const char*label,const std::string&value){
        const bool ov=over(x,y,w,h);
        if(ov){ freeRow=r; if(click){ click=false; if(r==0) pick=(pick+1)%int(L.size()); else if(r==rMode){ gameMode=(gameMode+1)%MODE_COUNT; while(gameMode==MODE_ROAM||gameMode==MODE_STUNT) gameMode=(gameMode+1)%MODE_COUNT; } else setTod(tod+1); sound.play(Sound::CLICK); } }
        const bool sel=freeRow==r;
        ugButton(u,x,y,w,h,sel,1,false);
        u.text(label,x+24,y+40,28,sel?UG_CYAN():DIM(),BOLD,0,1);
        const std::string v=sel?"<  "+value+"  >":value;
        const float vs=std::min(28.f,28.f*330.f/std::max(1.f,u.width(v,28,BLACK_I)));
        u.text(v,x+w-22,y+40,vs,W(),BLACK_I,2);
    };
    float y=330;
    chooser(0,y,"CIRCUIT",L[size_t(pick)].name); y+=72;
    if(freeIsRace){ chooser(rMode,y,"MODE",modeName(gameMode)); y+=72; }
    chooser(rTod,y,"HEURE",dayClockText());

    // what the bike can do
    {
        const float px=u.W-544, py=48, pw=484, ph=312;
        u.box(px,py,pw,ph,rgb(0x0C141E,.84f),10); u.box(px,py,pw,ph,UG_STEEL(1),10,0,2.f);
        const BikeBench F=benchBike(bk,tuningOf(bk),crew);
        char v[4][24]; snprintf(v[0],24,"%.0f KM/H",F.topKmh); snprintf(v[1],24,"%.2f S",F.sprint0100); snprintf(v[2],24,"%.1f M",F.cornerR); snprintf(v[3],24,"%d BOUT.",int(F.nosBottles));
        const char*const name[4]={"VITESSE MAX","ACCÉLÉRATION · 0 À 100","MANIABILITÉ","NITRO"};
        const float lv[4]={(F.topKmh-160)/180,(4.6f-F.sprint0100)/2.4f,(44.f-F.cornerR)/26.f,F.nosBottles/4.f};
        for(int i=0;i<4;i++){
            const float sy=py+20+i*72;
            u.text(name[i],px+28,sy+24,27,W(),BOLD); u.text(v[i],px+pw-28,sy+25,29,W(),BLACK_I,2);
            u.box(px+28,sy+38,pw-56,11,W(.17f),3); u.box(px+28,sy+38,(pw-56)*std::clamp(lv[i],.06f,1.f),11,W(),3);
        }
    }

    // the seven bikes
    const int NB=BIKES(); const float cw=242, gap=17, x0=(u.W-(NB*cw+(NB-1)*gap))/2, cy=772, ch=192;
    for(int i=0;i<NB;i++){
        const float cx=x0+i*(cw+gap); const bool sel=i==bk, ov=over(cx,cy,cw,ch);
        if(ov&&click){ click=false; freeRow=rBike; freeBikeIdx=i; sound.play(Sound::CLICK); }
        if(sel){ u.box(cx-3,cy-3,cw+6,ch+6,rgb(0x19CFFF,freeRow==rBike?.65f:.35f),12,22); u.box(cx,cy,cw,ch,rgb(0x113F52,.97f),10); }
        else u.box(cx,cy,cw,ch,rgb(0x0C141E,ov?.97f:.90f),10);
        u.part(9,cx+3,cy+3,cw-6,148,(i%4)*256.f+1,(i/4)*192.f+17,254,158,simd_make_float4(1,1,1,sel||ov?1.f:.72f));
        u.box(cx,cy,cw,ch,sel?UG_CYAN():UG_STEEL(1),10,0,2.f);
        const std::string nm=bikeList()[size_t(i)].name;
        u.text(nm,cx+12,cy+ch-13,std::min(25.f,25.f*(cw-24)/std::max(1.f,u.width(nm,25,BLACK))),W(sel?1.f:.86f),BLACK);
        const bool own=ownsBike(i); const std::string tag=own?"POSSÉDÉE":moneyText(bikePrice(i));
        const float tw=u.width(tag,21,BLACK)+18;
        u.box(cx+cw-tw-8,cy+8,tw,30,rgb(0x04080E,.86f),5); u.text(tag,cx+cw-17,cy+30,21,own?GREEN():GOLD(),BLACK,2);
    }
    for(int d:{-1,1}){
        const float ax=d<0?44.f:u.W-44.f, ay=640;
        const bool ov=over(ax-34,ay-50,68,100);
        u.line({simd_make_float2(ax-d*10,ay-34),simd_make_float2(ax+d*12,ay),simd_make_float2(ax-d*10,ay+34)},13.f,ov?W():UG_CYAN());
        if(ov&&click){ click=false; freeRow=rBike; freeBikeIdx=(bk+NB+d)%NB; sound.play(Sound::CLICK); }
    }

    // go
    {
        const float lw=420, lh=68, lx=u.W-60-lw, ly=676;
        const bool ov=over(lx,ly,lw,lh), sel=freeRow==rGo||ov;
        if(ov&&click&&wipe<0){ click=false; launchFreeRide(); return; }
        if(sel) u.box(lx-3,ly-3,lw+6,lh+6,rgb(0x3BFF9A,.55f),14,22);
        u.box(lx,ly,lw,lh,sel?rgb(0x167A50,.97f):rgb(0x0F3B30,.94f),11); u.box(lx,ly,lw,lh,rgb(0x7DFFB0,1),11,0,2.5f);
        u.text(freeIsRace?"LANCER LA COURSE  >":"LANCER LA BALADE  >",lx+lw/2,ly+45,33,W(),BLACK_I,1);
    }

    const RadioStation&rs=radioList()[size_t(radioIdx)];
    const bool playing=(radioIdx!=RADIO_OFF_IDX()&&sound.musicOn>.5f);
    bool radClick=false;
    ugFooter(u,{{"ENTER","CONFIRMER"},{"SPACE","LANCER"},{"UP DOWN","SECTION"},{"< >","CHANGER"},{"ESC","RETOUR"}},rs,playing,sound.songBpm.load(),1,&radClick,true,mouse,click);
    if(radClick) setRadio(radioIdx+1,true);
}

// ================================================================ THE CAREER: the missions on the left, the chosen one told on the right
void Game::drawMissions(UI&u){
    const float4 clear=rgb(0x03070E,0);
    u.fade(0,0,640,u.H,rgb(0x03070E,.92f),rgb(0x03070E,.72f)); u.fade(640,0,560,u.H,rgb(0x03070E,.72f),clear);
    u.fade(0,u.H-230,u.W,230,clear,rgb(0x03070E,.82f),true);
    const auto&ML=missionList(); const int N=int(ML.size());
    int doneN=0; for(int i=0;i<N;i++) if(missionDone(i)) doneN++;
    ugPlate(u,"CARRIÈRE / UNDERGROUND",80,48);
    u.text(std::to_string(doneN)+" / "+std::to_string(N)+" MISSIONS  ·  "+moneyText(cash()),94,178,30,UG_CYAN(),BOLD,0,3);
    u.box(94,194,700,10,W(.17f),3); u.box(94,194,700*std::max(.01f,float(doneN)/std::max(1,N)),10,rgb(0x38F08A,1),3);
    const float x=94, w=700, y0=222, st=96, h=84;
    for(int v=0;v<8&&missionScroll+v<N;v++){
        const int i=missionScroll+v; const MissionSpec&m=ML[size_t(i)];
        const float y=y0+v*st; const bool on=i==row, done=missionDone(i), ov=over(x,y,w,h);
        if(ov&&click){ click=false; row=i; launchMission(i); return; }
        if(ov) row=i;
        const CrewSpec&cr=crewList()[size_t(m.crew)];
        ugButton(u,x,y,w,h,on,1,false);
        u.box(x+3,y+10,7,h-20,rgb(cr.hex,1),3);
        char num[8]; snprintf(num,sizeof num,"%02d",i+1);
        u.text(num,x+26,y+60,48,on?UG_CYAN():rgb(0x86A5B1,1),BLACK_I);
        const float tw=std::min(33.f,33.f*430.f/std::max(1.f,u.width(m.title,33,BLACK)));
        u.text(m.title,x+106,y+40,tw,W(on?1.f:.86f),BLACK);
        u.text(std::string(modeName(m.mode))+"  ·  "+todName(m.tod),x+106,y+68,22,DIM(.85f),MEDIUM,0,.5f);
        u.text(done?"TERMINÉE":moneyText(m.cash),x+w-20,y+52,done?26:32,done?rgb(0x38F08A,1):GOLD(),BLACK_I,2);
    }
    if(row>=0&&row<N){          // the chosen one
        const MissionSpec&m=ML[size_t(row)]; const bool done=missionDone(row); const CrewSpec&cr=crewList()[size_t(m.crew)];
        const float px=u.W-940, py=718, pw=880, ph=260;
        u.box(px,py,pw,ph,rgb(0x0C141E,.88f),10); u.box(px,py,pw,ph,UG_STEEL(1),10,0,2.f);
        u.box(px+14,py,pw-28,5,rgb(cr.hex,1),2);
        u.text(m.title,px+28,py+58,std::min(46.f,46.f*(pw-56)/std::max(1.f,u.width(m.title,46,BLACK_I))),W(),BLACK_I);
        u.text(std::string(cr.name)+"  ·  "+modeName(m.mode)+"  ·  "+todName(m.tod),px+28,py+96,23,rgb(cr.hex,1),BOLD,0,1.5f);
        // the story, on two or three lines
        std::string rest=m.brief; float ly=py+136;
        for(int line=0;line<3&&!rest.empty();line++,ly+=32){
            std::string part_=rest;
            while(u.width(part_,27,MEDIUM)>pw-56&&part_.find(' ')!=std::string::npos) part_=part_.substr(0,part_.rfind(' '));
            u.text(part_,px+28,ly,27,rgb(0xC7D6DC,1),MEDIUM);
            rest=part_.size()<rest.size()?rest.substr(part_.size()+1):"";
        }
        const int cashR=done?missionRematchCash(m):m.cash, repR=done?missionRematchRep(m):m.rep;
        u.text((done?"REVANCHE  ·  ":"")+moneyText(cashR)+"  ·  +"+std::to_string(repR)+" RÉPUTATION",px+28,py+ph-20,30,GOLD(),BLACK,0,.5f);
    }
    const RadioStation&rs=radioList()[size_t(radioIdx)];
    const bool playing=(radioIdx!=RADIO_OFF_IDX()&&sound.musicOn>.5f);
    ugFooter(u,{{"ENTER","LANCER LA MISSION"},{"UP DOWN","DÉFILER"},{"ESC","RETOUR"}},rs,playing,sound.songBpm.load(),1);
}
