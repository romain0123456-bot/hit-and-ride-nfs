// City Shops: the workshop menu over the photograph of the room, and the Underground magazine cover.
#include "hud_common.h"
#include "exhaust.h"

// riding in, seen from the street: nothing but two black bars and the name of the place
void Game::drawFront(UI&u){
    const float a=smooth01(frontT/.35f);
    u.box(0,0,u.W,92*a,K(1),0); u.box(0,u.H-92*a,u.W,92*a,K(1),0);
    u.text(frontName,u.W/2,u.H-36,34,rgb(0x7FF3FF,a),BLACK_I,1,3);
    u.text(PAD?"A : PASSER":"ENTRÉE : PASSER",u.W-72,u.H-36,20,W(.7f*a),BOLD_I,2,1);
}

// ================================================================ THE WORKSHOP — seven headings, one submenu each
void Game::drawShed(UI&u){
    if(panel==MAGAZINE){ drawMagazine(u); return; }
    const float ride=shedStreet?GARAGE_ARRIVAL:GARAGE_SHORT;
    // the menus slide in when the bike stands on the lift
    const float in=shedStreet?smooth01((shedT-ride+.15f)/.45f):smooth01((pageT-.15f)/.4f), sl=(1-in)*-70;
    if(shedStreet&&shedT<ride){
        const float a=smooth01(shedT/.4f)*(1-in);
        u.box(0,0,u.W,86,K(.92f*(1-in)),0); u.box(0,u.H-86,u.W,86,K(.92f*(1-in)),0);
        u.text("RIVIERA MOTO TUNING  ·  AZURA BAY",u.W/2,56,30,rgb(0x7FF3FF,a),BLACK_I,1,3);
        u.text(PAD?"A : PASSER":"ENTRÉE : PASSER",u.W-72,u.H-34,20,W(.7f*a),BOLD_I,2,1);
    }
    if(in<=0) return;
    const bool hasDraft=styleDraftOn&&styleDraftBike==bike;
    const Tuning tu=hasDraft?styleDraftTune:tuningOf(bike);
    const int paintIdx=hasDraft?styleDraftPaint:paintNow(bike);
    const bool owned=ownsBike(bike);
    const GarageCat&C=garageCat(garageTab);
    const float4 NEON=rgb(0x35E6FF,in);
    auto press=[&](int key){ Keys kk; kk.pressed={key}; shedPage(kk,0,false); };
    auto hover=[&](float x,float y,float w,float h){ return over(x,y,w,h); };

    // ---- the title in its slanted neon frame, three strokes behind it
    { const char* title="ATELIER DE CUSTOMISATION - AZURA BAY"; const float x=80+sl,y=64,h=68, w=u.width(title,34,BLACK_I)+46;
      u.box(x-5,y-5,w+10,h+10,make_float4(NEON.x,NEON.y,NEON.z,.28f*in),10,16,0,-.24f);
      u.box(x,y,w,h,rgb(0x06101C,.90f*in),6,0,0,-.24f); u.box(x,y,w,h,NEON,6,0,3.f,-.24f);
      u.text(title,x+w/2,y+47,34,W(in),BLACK_I,1);
      for(int i=0;i<3;i++){ const float sx=x+w+16+i*17; u.line({simd_make_float2(sx,y+h),simd_make_float2(sx+16,y)},5.f,NEON); } }
    if(shopKind<0) u.text("APERÇU  ·  LES ACHATS SE FONT DANS UN GARAGE EN VILLE",96+sl,166,19,GOLD(.95f*in),BOLD_I,0,1.5f);

    const float lx=80+sl; const float first=192, pitch=61, rh=53;
    if(!garageOpen){
        for(int i=0;i<GARAGE_CATS;i++){
            const float y=first+i*pitch; const bool on=i==garageTab, ov=hover(lx,y,412,rh);
            if(ov&&click&&wipe<0){ garageTab=i; press(K_ENTER); return; }
            if(on){ u.box(lx-6,y-6,424,rh+12,make_float4(NEON.x,NEON.y,NEON.z,.34f*in),13,16); u.box(lx,y,412,rh,rgb(0x0A2A3A,.93f*in),9); u.box(lx,y,412,rh,NEON,9,0,3.f); }
            else { u.box(lx,y,412,rh,rgb(0x0A0D12,(ov?.90f:.76f)*in),9); u.box(lx,y,412,rh,W(.20f*in),9,0,1.5f); }
            u.text(std::string("[ ")+garageCat(i).name+" ]",lx+20,y+36,25,W((on?1.f:.90f)*in),BOLD,0,.5f);
        }
    } else {
        const float w=560;
        u.box(lx,first,w,rh,rgb(0x0A2A3A,.94f*in),9); u.box(lx,first,w,rh,NEON,9,0,3.f);
        u.text(std::string("< ")+C.name,lx+20,first+36,26,NEON,BLACK_I,0,1);
        if(hover(lx,first,w,rh)&&click&&wipe<0){ press(K_ESC); return; }
        const auto&P=paintList(); const auto&AC=accentList();
        int hintRow=-1;
        for(int r=0;r<C.n;r++){
            const int item=C.item[r]; const float y=first+(r+1)*pitch; const bool on=r==garageRow, ov=hover(lx,y,w,rh);
            if(on){ u.box(lx-5,y-5,w+10,rh+10,make_float4(NEON.x,NEON.y,NEON.z,.28f*in),12,14); u.box(lx,y,w,rh,rgb(0x0A2A3A,.93f*in),9); u.box(lx,y,w,rh,NEON,9,0,2.5f); }
            else { u.box(lx,y,w,rh,rgb(0x0A0D12,(ov?.90f:.78f)*in),9); u.box(lx,y,w,rh,W(.20f*in),9,0,1.5f); }
            std::string name, val; uint32_t hex=0; int part=-1, price=0; bool arrows=true;
            switch(item){
                case G_PAINT: name="COULEUR"; val=P[size_t(paintIdx)].name; price=styleCost(0,0); break;
                case G_FINISH: name="FINITION"; val=finishName(tu.finish); price=styleCost(0,1); break;
                case G_VINYL: name="VINYLE"; val=vinylName(tu.vinyl); price=styleCost(0,2); break;
                case G_VINYLCOL: name="COULEUR VINYLE"; val=AC[size_t(tu.vinylCol)].name; hex=AC[size_t(tu.vinylCol)].hex; price=styleCost(0,3); break;
                case G_RIMCOL: name="JANTES"; val=tu.rimCol==0?"ORIGINE":AC[size_t(tu.rimCol)].name; hex=tu.rimCol==0?0x708090u:AC[size_t(tu.rimCol)].hex; price=styleCost(0,4); break;
                case G_SWING: name="BRAS OSCILLANT"; val=swingarmName(tu.swingarm); price=styleCost(0,5); break;
                case G_NEON: name="NÉON CHÂSSIS"; val=neonList()[size_t(tu.neon)].name; hex=neonList()[size_t(tu.neon)].hex; price=styleCost(2,0); break;
                case G_NEONSYNC: name="SYNCHRO NÉON"; val=neonModeName(tu.neonMode); price=styleCost(2,1); break;
                case G_RIMNEON: name="NÉONS DE JANTES"; val=tu.rimNeon?"ACTIF":"ÉTEINT"; price=styleCost(2,2); break;
                case G_FLAME: name=garageTab==6?"FLAMME NOS":"COULEUR FLAMME"; val=flameOf(tu.flame,bikeList()[size_t(bike)].model).name; hex=flameOf(tu.flame,bikeList()[size_t(bike)].model).hex; price=styleCost(2,3); break;
                case G_MAP: name="MODE MOTEUR"; val=boostMapName(tu.boostMap); break;
                case G_GEAR: name="RAPPORTS"; break;
                case G_SUSP: name="SUSPENSIONS"; break;
                case G_POPS: name="PÉTARADES"; val=exhaustModeName(tu.exhaustMode); break;
                case G_ENGINE: case G_WEIGHT: case G_BRAKES: case G_TIRES: case G_TURBO: case G_NOS: case G_EXHAUST: part=garagePart(item); break;
                default: name="COUVERTURE MAGAZINE"; val="VOIR"; arrows=false; break;
            }
            if(part>=0){
                const int lv=tu.level[part], cost=partCost(part,lv+1);
                u.text(partName(part),lx+18,y+34,21,W(in),BLACK_I);
                for(int s=0;s<3;s++) u.box(lx+270+s*26,y+19,20,15,s<lv?GREEN(in):W(.18f*in),3);
                u.text(lv>=3?"MAX":moneyText(cost),lx+w-18,y+35,22,lv>=3?GREEN(in):(cash()>=cost?GOLD(in):RED(in)),BLACK_I,2);
            } else {
                u.text(name,lx+18,y+34,21,W(in),BLACK_I);
                if(item==G_GEAR||item==G_SUSP){
                    const float v=item==G_GEAR?tu.gearRatio:tu.suspStiff, sx=lx+318, sw=150;
                    u.text(item==G_GEAR?"ACCÉL.":"SOUPLE",sx-10,y+33,15,W(.7f*in),BOLD,2); u.text(item==G_GEAR?"VITESSE":"FERME",sx+sw+10,y+33,15,W(.7f*in),BOLD);
                    u.box(sx,y+22,sw,9,W(.20f*in),4); u.box(sx+sw/2-1,y+18,2,17,W(.5f*in),1); u.box(sx+(v+1)*.5f*sw-7,y+15,14,23,NEON,4);
                } else {
                    const std::string shown=arrows?"<  "+val+"  >":val;
                    const float vs=std::min(21.f,21.f*(w-300)/std::max(1.f,u.width(shown,21,BOLD_I)));
                    u.text(shown,lx+w-18,y+35,vs,NEON,BOLD_I,2);
                    if(hex) u.box(lx+w-30-u.width(shown,vs,BOLD_I)-24,y+17,19,19,rgb(hex,in),4);
                    if(price&&on) u.text(moneyText(price),lx+w+16,y+35,21,GOLD(in),BLACK_I);
                }
            }
            if(on) hintRow=part>=0?part:item==G_GEAR?UP_COUNT:item==G_SUSP?UP_COUNT+1:item==G_MAP?UP_COUNT+2:item==G_POPS?UP_COUNT+3:-1;
            if(ov&&click&&wipe<0){ garageRow=r; if((item==G_GEAR||item==G_SUSP)&&mouse.x<lx+393){ garageChange(item,-1,false); } else press(K_ENTER); return; }
        }
        if(hintRow>=0){          // what the part does to the ride, on two lines at most
            const float y=first+(C.n+1)*pitch+6; std::string hint=dynoRowHint(hintRow,tu);
            if(hintRow==UP_EXHAUST){ const ExhaustKit& kit=exhaustKit(bikeList()[size_t(bike)].model); const int lv=tu.level[UP_EXHAUST]; hint=(lv>0?std::string("MONTÉ : ")+kit.stage[lv-1]:std::string("D'ORIGINE, SANS FLAMME"))+(lv<3?std::string(" · SUIVANT : ")+kit.stage[lv]:std::string())+". "+kit.voice+"."; }
            else if(hintRow==UP_COUNT+3&&tu.level[UP_EXHAUST]<=0) hint="PÉTARADES : il faut d'abord changer l'échappement. Celui d'origine ne crache ni flamme ni détonation.";
            const size_t cutAt=hint.size()>58?hint.rfind(' ',58):std::string::npos;
            const std::string l1=cutAt==std::string::npos?hint:hint.substr(0,cutAt), l2=cutAt==std::string::npos?"":hint.substr(cutAt+1);
            const float size=std::min(18.f,18.f*(w-32)/std::max(1.f,std::max(u.width(l1,18,MEDIUM),u.width(l2,18,MEDIUM))));
            u.box(lx,y,w,l2.empty()?42:66,rgb(0x0A0D12,.76f*in),9);
            u.text(l1,lx+16,y+28,size,W(.92f*in),MEDIUM); if(!l2.empty()) u.text(l2,lx+16,y+52,size,W(.85f*in),MEDIUM);
        }
    }

    // ---- what the bike can do, as it would be with what is shown on it
    {
        const float x=80+sl, y=792, w=412, h=172;
        u.box(x,y,w,h,rgb(0x0A0D12,.80f*in),10); u.box(x,y,w,h,W(.18f*in),10,0,1.5f);
        Tuning next=tu; if(garageOpen){ const int item=C.item[std::clamp(garageRow,0,C.n-1)]; const int part=garagePart(item); if(part>=0&&next.level[part]<3) next.level[part]++; }
        const BikeBench F=benchBike(bike,tu,crew), N=benchBike(bike,next,crew);
        const char*const label[4]={"ACCÉLÉRATION","VITESSE MAX","MANIABILITÉ","NITRO"};
        auto level=[](const BikeBench&b,int i){ return std::clamp(i==0?(4.6f-b.sprint0100)/2.4f:i==1?(b.topKmh-160)/180:i==2?(44.f-b.cornerR)/26.f:b.nosBottles/4.f,.06f,1.f); };
        char value[4][16]; snprintf(value[0],16,"%.2f s",F.sprint0100); snprintf(value[1],16,"%.0f",F.topKmh); snprintf(value[2],16,"%.1f m",F.cornerR); snprintf(value[3],16,"%d",int(F.nosBottles));
        for(int i=0;i<4;i++){
            const float by=y+38+i*36; bar[i]+=(level(F,i)-bar[i])*.18f; const float more=level(N,i);
            u.text(label[i],x+18,by,20,W(.94f*in),MEDIUM);
            u.box(x+178,by-11,160,10,W(.18f*in),2);
            if(more>bar[i]+.005f) u.box(x+178,by-11,160*more,10,GREEN(.9f*in),2);
            u.box(x+178,by-11,160*bar[i],10,W(.92f*in),2);
            u.text(value[i],x+w-14,by,17,W(.75f*in),BOLD_I,2);
        }
        const std::string money=moneyText(cash()); const float mw=u.width(money,30,BLACK_I)+40;
        u.box(x,978,mw,52,rgb(0x08120C,.90f*in),10); u.box(x,978,mw,52,W(.22f*in),10,0,1.5f);
        u.text(money,x+mw/2,1015,30,rgb(0x8BE04A,in),BLACK_I,1);
    }

    // ---- which bike stands on the lift
    {
        const std::string name=bikeList()[size_t(bike)].name; const float nw=std::max(260.f,u.width(name,34,BLACK_I)+150), x=(u.W-nw)/2, y=954;
        u.box(x,y,nw,76,rgb(0x0A0D12,.72f*in),12); u.box(x,y,nw,76,W(.16f*in),12,0,1.5f);
        u.text(name,u.W/2,y+39,34,W(in),BLACK_I,1);
        u.text(owned?"POSSÉDÉE":"À VENDRE  ·  "+moneyText(bikePrice(bike)),u.W/2,y+65,17,owned?rgb(0x8BE04A,in):GOLD(in),BOLD_I,1,1.5f);
        if(!garageOpen){
            for(int d:{-1,1}){ const float ax=d<0?x+8:x+nw-52; const bool ov=hover(ax,y+14,44,48); u.text(d<0?"<":">",ax+22,y+51,36,ov?NEON:W(.8f*in),BLACK_I,1); if(ov&&click&&wipe<0){ press(d<0?K_LEFT:K_RIGHT); return; } }
        }
    }

    // ---- buy what is shown
    const bool dirty=hasDraft&&(styleDirty()||dynoDirty());
    if(!owned||dirty){
        const int cost=!owned?bikePrice(bike):styleBasketCost();
        const std::string what=!owned?"ACHETER LA MOTO  "+moneyText(cost):cost>0?"ACHETER  "+moneyText(cost):"APPLIQUER";
        const bool can=shopKind>=0&&garageUnlocked()&&cash()>=cost;
        const char*key=PAD?(PAD>1?"OPTIONS":"MENU"):"B"; const float kw=u.width(key,20,BOLD)+22, w=u.width(what,26,BLACK_I)+kw+60, x=u.W-76-w, y=872;
        const bool ov=hover(x,y,w,60);
        u.box(x,y,w,60,rgb(can?(ov?0x146B40u:0x0F4D30u):0x2A1210u,.94f*in),10); u.box(x,y,w,60,can?rgb(0x8BE04A,in):RED(.8f*in),10,0,2.f);
        u.box(x+16,y+13,kw,34,W(.94f*in),7); u.text(key,x+16+kw/2,y+37,20,K(in),BOLD,1);
        u.text(what,x+kw+34,y+40,26,W(in),BLACK_I);
        if(ov&&click&&wipe<0){ press(K_B); return; }
    }

    // ---- the buttons, bottom right: A select, B back, X test ride
    {
        struct Hint { const char*pad; const char*ps; const char*key; const char*label; uint32_t hex; int code; };
        const Hint H[3]={{"A","#x","ENTRÉE",garageOpen?"CHOISIR":"SÉLECTIONNER",0x7FE04A,K_ENTER},{"B","#o","ÉCHAP","RETOUR",0xFF4A3D,K_ESC},{"X","#s","R","ESSAI ROUTIER",0x3FB4FF,K_R}};
        float wide[3], total=24; for(int i=0;i<3;i++){ const float kw=PAD?38:u.width(H[i].key,19,BOLD)+22; wide[i]=kw+12+u.width(H[i].label,22,BOLD,.5f)+30; total+=wide[i]; }
        float x=u.W-76-total+24; const float y=978;
        u.box(x-24,y,total,52,rgb(0x0A0D12,.84f*in),10); u.box(x-24,y,total,52,W(.18f*in),10,0,1.5f);
        for(int i=0;i<3;i++){
            const float kw=PAD?38:u.width(H[i].key,19,BOLD)+22; const bool ov=hover(x,y,wide[i]-12,52);
            if(PAD){ u.arc(x+19,y+26,17,0,6.2832f,3.f,rgb(H[i].hex,in)); if(PAD>1) capText(u,H[i].ps,x+19,y+34,22,in); else u.text(H[i].pad,x+19,y+34,22,rgb(H[i].hex,in),BLACK_I,1); }
            else { u.box(x,y+10,kw,32,W(.94f*in),7); u.text(H[i].key,x+kw/2,y+33,19,K(in),BOLD,1); }
            u.text(H[i].label,x+kw+12,y+34,22,ov?NEON:W(.95f*in),BOLD,0,.5f);
            if(ov&&click&&wipe<0){ press(H[i].code); return; }
            x+=wide[i];
        }
        u.text(PAD?"Y : RETOURNER LA MOTO   ·   GÂCHETTES : ZOOM":"C : RETOURNER LA MOTO   ·   T : LUMIÈRE",u.W-76,y-14,16,W(.62f*in),BOLD_I,2,1);
    }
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

