// City Shops (Garage / Shed), live Dyno tuning preview, and Underground Magazine Cover overlay.
#include "hud_common.h"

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
        std::vector<int> mine; for(int i=0;i<int(P.size());i++) if(paintUnlocked(i)||i==now) mine.push_back(i);          // a gang's paint shows once earned
        const float step=std::min(53.f,640.f/float(mine.size()));
        u.text("TEINTE DE BASE ("+std::to_string(mine.size())+" COULEURS)  ·  "+std::string(P[size_t(now)].name),tx+18,532,18,shopAccent,BOLD_I,0,1.5f);
        for(int k=0;k<int(mine.size());k++){
            const int i=mine[size_t(k)];
            float px=tx+20+k*step, py=568, s=(i==now?38:30)*step/53.f;
            float3 c=P[size_t(i)].paint; float m=std::max(c.x,std::max(c.y,c.z)); c*=std::max(1.f,.055f/m);
            if(over(px-4,py-22,step-7,44)&&click&&wipe<0){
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

