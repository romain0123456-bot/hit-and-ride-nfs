// Sat-Nav radar minimap and full-screen interactive open-world city map with 2D GPS routing.
#include "hud_common.h"
#include "niceways.h"
#include "nicemap.h"

// ================================================================ MINIMAP (Connected Azuria Bay + Autoroute A8 + Drag 1000m + Route 99 + Bayview Village + Live GPS!)
struct CityMapRect {
    float x0, y0, sc, ox, oy;
    static CityMapRect fit(float rx, float ry, float rw, float rh, int sheet = 0) {          // 1 = the window moves east, from the port to Cap Ferrat; 2 = north, to Cimiez and the Observatory
        const bool real = cityGrid().real;
        const bool coast = sheet == 1, high = sheet == 2;
        const float wx0 = high ? -700.f : coast ? 1060.f : real ? -2130.f : -1290.f, wx1 = high ? 3910.f : coast ? 5460.f : real ? 2480.f : 2860.f, wz0 = high ? 740.f : coast ? -1560.f : real ? -1290.f : -645.f, wz1 = high ? 3590.f : coast ? 1240.f : real ? 1560.f : 740.f;
        const float sc = std::min(rw / (wx1 - wx0), rh / (wz1 - wz0));
        const float usedW = (wx1 - wx0) * sc, usedH = (wz1 - wz0) * sc;
        return {wx0, wz1, sc, rx + (rw - usedW) * .5f, ry + (rh - usedH) * .5f};
    }
    float2 pt(float wx, float wz) const { return simd_make_float2(ox + (wx - x0) * sc, oy + (y0 - wz) * sc); }
};

// Radar rim: double glowing cyan ring with four ticks.
static void radarRim(UI&u,float cx,float cy,float r){
    for(int g=0;g<5;g++) u.arc(cx,cy,r+8.f+g*3.f,0,6.2832f,5.f,UG_CYAN(.17f-.032f*g));
    u.arc(cx,cy,r+8,0,6.2832f,3.8f,rgb(0x6FE6FF,.96f));
    u.arc(cx,cy,r-2,0,6.2832f,2.4f,UG_CYAN(.80f));
    for(int k=0;k<4;k++){ const float2 d=simd_make_float2(sinf(k*1.5708f),-cosf(k*1.5708f)), c=simd_make_float2(cx,cy); u.line({c+d*(r-11),c+d*(r+8)},4.f,rgb(0xC8F6FF,.95f)); }
}

// The real town has thousands of streets: the ones worth seeing on a map this small, with no more points than it can show.
struct MapStreet { std::vector<float2> pts; int rank; };
static const std::vector<MapStreet>& mapStreets(const CityGrid& G){
    static const std::vector<MapStreet> L=[&]{
        std::vector<MapStreet> out;
        for(const auto& e:G.edges){
            const int rank=e.seafront||(e.isMain&&e.halfW>=5.f)?2:e.isMain||e.halfW>=3.4f?1:0; if(!rank&&(e.pedestrian||e.halfW<2.4f||e.len<60.f)) continue;
            MapStreet m; m.rank=rank; std::vector<char> keep(e.pts.size(),0); keep.front()=keep.back()=1; std::vector<std::pair<size_t,size_t>> todo{{0,e.pts.size()-1}};
            while(!todo.empty()){ const auto [a,b]=todo.back(); todo.pop_back(); const float2 d=e.pts[b]-e.pts[a]; const float l=std::max(1e-3f,simd_length(d)); float far=3.5f; size_t at=0; for(size_t i=a+1;i<b;i++){ const float2 q=e.pts[i]-e.pts[a]; const float h=fabsf(q.x*d.y-q.y*d.x)/l; if(h>far){ far=h; at=i; } } if(at){ keep[at]=1; todo.push_back({a,at}); todo.push_back({at,b}); } }
            for(size_t i=0;i<e.pts.size();i++) if(keep[i]) m.pts.push_back(e.pts[i]); out.push_back(std::move(m));
        }
        if(const NiceWays*F=G.real?niceWays():nullptr) for(const auto& w:F->ways){ MapStreet m; m.rank=w.ramp||w.turn?1:3; const size_t N=w.at.size(); for(size_t i=0;i<N;i+=5) m.pts.push_back(simd_make_float2(w.at[i].p.x,w.at[i].p.z)); m.pts.push_back(simd_make_float2(w.at[N-1].p.x,w.at[N-1].p.z)); out.push_back(std::move(m)); }
        std::stable_sort(out.begin(),out.end(),[](const MapStreet&a,const MapStreet&b){ return a.rank<b.rank; }); return out;
    }();
    return L;
}

void Game::drawMap(UI&u,float cx,float cy,float r){
    const bool isCity=(R.w&&R.w->trk.def.biome==CITY&&!race.b.empty());
    if(isCity){
        const CityGrid& G=cityGrid();
        const Body&me=race.b[0];
        const auto&PL=cityPoiList();
        // Crisp zoomed-in local Sat-Nav GPS radar centered on the player (~680 m span so every street & GPS turn is crystal clear!)
        // A round window that turns with the bike: what is up on the map is ahead on the road.
        const float rad0=r, in=rad0-5.f, cenX=cx, cenY=cy; const float cs=cosf(me.yaw), sn=sinf(me.yaw);
        u.box(cx-rad0-8,cy-rad0-8,rad0*2+16,rad0*2+16,rgb(0x0A2C3A,.76f),rad0+8);

        const float spanW=720.f;
        const float sc=rad0*2.f/spanW;
        auto inBox=[&](float2 p){ return simd_distance(p,simd_make_float2(cenX,cenY))<in-4.f; };
        auto clampPt=[&](float2 p){ const float2 c=simd_make_float2(cenX,cenY),d=p-c; const float l=simd_length(d); return l>in-9.f?c+d*((in-9.f)/l):p; };
        auto toRadar=[&](float wx, float wz){
            const float dx=wx-me.x, dz=wz-me.z;
            return simd_make_float2(cenX+(dx*cs-dz*sn)*sc, cenY-(dx*sn+dz*cs)*sc);
        };
        auto clipSeg=[&](float2 a, float2 b, float2& oa, float2& ob) -> bool {          // what of a line lies inside the circle
            const float2 c=simd_make_float2(cenX,cenY), d=b-a, o=a-c; const float A=simd_dot(d,d), B=simd_dot(o,d), C=simd_dot(o,o)-in*in;
            if(A<1e-6f) return false; const float q=B*B-A*C; if(q<=0.f) return false;
            const float w=sqrtf(q), t0=std::max(0.f,(-B-w)/A), t1=std::min(1.f,(-B+w)/A); if(t0>=t1) return false;
            oa=a+d*t0; ob=a+d*t1; return true;
        };

        // the sea, in strips that run from the shore to the south; along the corniche there is water on both sides of the capes
        if(G.real&&me.x>2150){
            const int SLICES=30; const float dx=spanW/float(SLICES),step=12.f,reach=spanW*.5f;
            for(int s=0;s<SLICES;s++){ const float x=me.x-reach+(s+.5f)*dx; float from=1e9f; for(float z=me.z-reach;z<=me.z+reach+step;z+=step){ const bool wet=z<=me.z+reach&&G.real->height(x,z)<0; if(wet&&from>1e8f) from=z; if(!wet&&from<1e8f){ float2 ca,cb; if(clipSeg(toRadar(x,from-step*.5f),toRadar(x,z-step*.5f),ca,cb)) u.line({ca,cb},dx*sc+.8f,rgb(0x0A4468,.80f)); from=1e9f; } } }
        } else {
            const int SLICES=30;
            const float wx0=me.x-spanW*.5f, dx=spanW/float(SLICES);
            for(int s=0;s<SLICES;s++){
                const float xa=wx0+float(s)*dx, xb=xa+dx, xm=.5f*(xa+xb), sz=G.shoreZ(xm); float2 ca, cb;
                if(sz>me.z-spanW&&clipSeg(toRadar(xm,std::min(sz,me.z+spanW)),toRadar(xm,me.z-spanW),ca,cb)) u.line({ca,cb},dx*sc+.8f,rgb(0x0A4468,.80f));
                if(clipSeg(toRadar(xa,G.shoreZ(xa)),toRadar(xb,G.shoreZ(xb)),ca,cb)) u.line({ca,cb},2.0f,rgb(0x1EC8E0,.68f));
            }
        }
        // Local roads clipped cleanly inside radar frame
        for(int ei=0;ei<int(G.edges.size());ei++){
            const auto& e=G.edges[size_t(ei)];
            if(e.pts.size()<2||e.maxX<me.x-spanW*.6f||e.minX>me.x+spanW*.6f||e.maxZ<me.z-spanW*.6f||e.minZ>me.z+spanW*.6f) continue;
            const bool isDrag=(ei==G.dragEdgeIdx);
            float4 col=isDrag?rgb(0xFF4252,.92f):(e.zone==3)?rgb(0x36F0A0,.88f):(e.zone==1)?CYAN(.86f):(e.zone==2)?GOLD(e.isMain?.88f:.72f):(e.seafront?rgb(0xD4F4FC,.88f):rgb(0x9AD6E4,e.isMain?.76f:e.pedestrian?.22f:.48f));
            float lw=(e.zone==1||e.zone==3||isDrag)?5.2f:(e.isMain?4.2f:2.8f);
            for(size_t k=0;k+1<e.pts.size();k++){
                float2 a=toRadar(e.pts[k].x,e.pts[k].y), b=toRadar(e.pts[k+1].x,e.pts[k+1].y), ca, cb;
                if(clipSeg(a,b,ca,cb)) u.line({ca,cb},lw,col);
            }
        }
        // the fast roads over the town, in orange
        if(const NiceWays*F=G.real?niceWays():nullptr) for(const auto& w:F->ways) for(size_t k=0;k+1<w.at.size();k+=3){
            const auto& p=w.at[k].p; const auto& q=w.at[std::min(k+3,w.at.size()-1)].p; if(fabsf(p.x-me.x)>spanW*.6f||fabsf(p.z-me.z)>spanW*.6f) continue; float2 ca,cb;
            if(clipSeg(toRadar(p.x,p.z),toRadar(q.x,q.z),ca,cb)) u.line({ca,cb},w.ramp?3.4f:5.f,rgb(0xFF9A30,.92f));
        }
        // Bold glowing Dijkstra GPS Route Path straight from player to destination!
        if(race.mode==MODE_ROAM&&gpsPoi>=0&&gpsPoi<int(PL.size())){
            const CityPoi& gp=PL[size_t(gpsPoi)];
            const auto& gr=gpsRoutes.to(gpsPoi,me.x,me.z,me.yaw);
            if(gr.pts.size()>=2){
                for(size_t k=0;k+1<gr.pts.size();k++){
                    float2 a=toRadar(gr.pts[k].x,gr.pts[k].y), b=toRadar(gr.pts[k+1].x,gr.pts[k+1].y), ca, cb;
                    if(clipSeg(a,b,ca,cb)){
                        u.line({ca,cb},13.f,UG_CYAN(.30f));
                        u.line({ca,cb},7.f,rgb(0x4FE3FF,.98f));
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
        // Rivals: red dots with a dark outline. Player: a cyan arrow head.
        for(int k=int(race.b.size())-1;k>0;k--){
            if(race.b[k].state==AWAY) continue;
            const bool pol=race.b[k].who==COP(), orv=(k==race.outrunRival);
            const float2 m=toRadar(race.b[k].x,race.b[k].z);
            if(!inBox(m)) continue;
            const float q=orv?8.f:6.5f;
            u.box(m.x-q-2.4f,m.y-q-2.4f,q*2+4.8f,q*2+4.8f,rgb(0x08121A,.95f),q+2.4f);
            u.box(m.x-q,m.y-q,q*2,q*2,orv?GOLD():pol&&sinf(t*16)>0?BLUE():rgb(0xFF3B30),q);
        }
        {
            const float2 c=simd_make_float2(cenX,cenY), tip=c+simd_make_float2(0,-19), lf=c+simd_make_float2(-13,14), rg=c+simd_make_float2(13,14), notch=c+simd_make_float2(0,6);
            u.line({tip,lf,notch,rg},5.f,rgb(0x08121A,.9f),true);
            for(int k=0;k<=8;k++){ const float f=k/8.f; u.line({tip,lf+(notch-lf)*f},2.6f,rgb(0x4FE3FF)); u.line({tip,notch+(rg-notch)*f},2.6f,rgb(0x4FE3FF)); }
            u.line({tip,lf,notch,rg},1.6f,rgb(0xE6FCFF),true);
        }
        radarRim(u,cx,cy,rad0);
        return;
    }

    int i=std::max(0,loaded); auto&s=shapeOf(i); std::vector<float2> p; for(auto&q:s.p) p.push_back(simd_make_float2(cx+q.x*r,cy-q.y*r));
    u.box(cx-r-8,cy-r-8,r*2+16,r*2+16,rgb(0x0A2C3A,.76f),r+8); radarRim(u,cx,cy,r); for(auto&q:p) q=simd_make_float2(cx,cy)+(q-simd_make_float2(cx,cy))*.78f;
    u.line(p,10,rgb(0,.35f),true); u.line(p,5,rgb(0xD4F4FC,.92f),true); float2 a=p[0],d=simd_normalize(p[1]-a),n=simd_make_float2(-d.y,d.x); u.line({a-n*10,a+n*10},4,W());
    for(int k=int(race.b.size())-1;k>=0;k--){
        if(race.b[k].state==AWAY) continue; bool pol=race.b[k].who==COP(); bool orv=(k==race.outrunRival);
        float f=race.b[k].s/R.w->trk.len*p.size(); int j=int(f); float2 m=p[j%p.size()]+(p[(j+1)%p.size()]-p[j%p.size()])*(f-j);
        float q=k?(orv?9:7):9;
        u.box(m.x-q-2.5f,m.y-q-2.5f,q*2+5,q*2+5,k?rgb(0x08121A,.95f):W(),q+2.5f);
        u.box(m.x-q,m.y-q,q*2,q*2,orv?GOLD():pol&&sinf(t*16)>0?BLUE():k?rgb(0xFF3B30):rgb(0x4FE3FF),q);
    }
}


// ================================================================ FULL-SCREEN INTERACTIVE OPEN-WORLD CITY MAP & 2D GPS ROUTING
void Game::drawWorldMap(UI&u){
    const float M=64; u.fade(0,0,u.W,u.H,UG_DARK(.94f),UG_DARK(.94f));
    ugLogo(u,M,20,340,1);
    u.box(M,154,68,5,UG_CYAN(),2);
    u.text(cityGrid().real?"AZURA BAY  ·  CÔTE D'AZUR  ·  ÉCHELLE 1:1":"RIVIERA CLASSIC  +  AUTOROUTE A8  +  DRAG 1000M  +  BAYVIEW VILLAGE",M+82,163,20,W(.94f),BOLD_I,0,2.2f);
    const int stage=storyStage();
    ugFrame(u,u.W-M-540,32,540,58,1,10,GOLD(.85f),UG_BG(1));
    const std::string status=freeBike?"MODE LIBRE  ·  GPS SEUL":std::string(storyChapterTitle(stage))+"  ·  "+moneyText(cash());
    u.text(status,u.W-M-270,68,19.f*std::min(1.f,504.f/u.width(status,19,BLACK_I)),GOLD(),BLACK_I,1);

    const CityGrid& G=cityGrid();
    const auto&PL=cityPoiList();
    const int N=int(PL.size());
    const bool inCity=(R.w&&R.w->trk.def.biome==CITY&&!race.b.empty()&&page==RIDE);
    float px=120.f, pz=-430.f, pyaw=1.5708f;
    if(inCity){ px=race.b[0].x; pz=race.b[0].z; pyaw=race.b[0].yaw; } else if(G.real) G.startPose(px,pz,pyaw);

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

        const char* tag=!found?"?":(isShop?"SHOP":isPub?"BAR":isGas?"GAZ":isMeet?"MEET":p.kind==POI_PLACE?"LIEU":"COURSE");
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
    auto sheetOf=[](float x,float z){ return z>1500.f?2:x>2480.f?1:0; };
    const int spot=!G.real?0:mapSel>=0&&mapSel<N&&sheetOf(PL[size_t(mapSel)].wx,PL[size_t(mapSel)].wz)?sheetOf(PL[size_t(mapSel)].wx,PL[size_t(mapSel)].wz):inCity?sheetOf(px,pz):0;
    const bool coastMap=spot==1,highMap=spot==2;
    const CityMapRect MR=CityMapRect::fit(mx+32,my+54,mw-64,mh-106,spot);
    auto onSheet=[&](float2 p){ return p.x>mx+8&&p.x<mx+mw-8&&p.y>my+8&&p.y<my+mh-8; };

    // Curved Mediterranean Baie des Anges sea + pebble beach shoreline across the entire southern coast
    if(coastMap){
        const int SLICES=110; const float dx=4400.f/SLICES,step=20.f; for(int s=0;s<SLICES;s++){ const float x=MR.x0+(s+.5f)*dx; float from=1e9f; for(float z=-1560.f;z<=1240.f+step;z+=step){ const bool wet=z<=1240.f&&G.real->height(x,z)<0; if(wet&&from>1e8f) from=z; if(!wet&&from<1e8f){ const float2 p0=MR.pt(x-dx*.5f,z),p1=MR.pt(x+dx*.5f,from); u.box(p0.x,p0.y,p1.x-p0.x+1.f,p1.y-p0.y,rgb(0x093B5E,.88f),0); from=1e9f; } } }
        const float2 wl=MR.pt(4150.f,-1180.f); u.text("MER MÉDITERRANÉE",wl.x,wl.y,15,CYAN(.62f),BOLD_I,1,3);
    } else if(!highMap){
        const int SLICES=80;
        const float wx0=MR.x0, wx1=MR.x0+(G.real?4610.f:4150.f), wzBot=G.real?-1290.f:-640.f, dx=(wx1-wx0)/float(SLICES);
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
        float2 wl=G.real?MR.pt(-500.f,-1000.f):MR.pt(-120.f,-582.f);
        u.text(G.real?"MER MÉDITERRANÉE  —  BAIE D'AZURA":"MER MÉDITERRANÉE  —  BAIE RIVIERA",wl.x,wl.y,15,CYAN(.62f),BOLD_I,1,3);
    }

    // Azuria Bay Landmarks: Vieille Ville Terracotta, Jardin Albert 1er, Promenade du Paillon + Miroir d'Eau, Colline du Château, Place Masséna
    if(!G.real){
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
    if(!G.real) for(int row=0;row<CityGrid::VZ-1;row++) for(int col=0;col<CityGrid::VX-1;col++){
        float bx0,bx1,bz0,bz1; G.villageBlockBounds(col,row,bx0,bx1,bz0,bz1,0.f);
        float2 tl=MR.pt(bx0,bz1), br=MR.pt(bx1,bz0);
        u.box(tl.x,tl.y,std::max(4.f,br.x-tl.x),std::max(4.f,br.y-tl.y),rgb(0x253B24,.80f),4);
        u.box(tl.x,tl.y,std::max(4.f,br.x-tl.x),std::max(4.f,br.y-tl.y),GOLD(.18f),4,0,1.2f);
    }

    // Full Organic Polyline Road Network: Azuria Bay + Drag 1000m (Crimson) + Autoroute Nord A8 (Emerald) + Basse Corniche (Cyan) + Bayview Village (Gold)
    if(G.real) for(const auto& way:mapStreets(G)){
        auto away=[&](float2 q){ return q.x<MR.x0||q.y>MR.y0||(highMap?q.x>3910.f||q.y<740.f:!coastMap&&q.x>2480.f); };
        if(away(way.pts.front())||away(way.pts.back())) continue;
        std::vector<float2> line; line.reserve(way.pts.size()); for(const auto& q:way.pts) line.push_back(MR.pt(q.x,q.y));
        u.line(line,way.rank>1?5.0f:way.rank?3.0f:1.6f,way.rank>2?rgb(0xFF9A30,.96f):way.rank>1?rgb(0xE8FAFF,.94f):W(way.rank?.74f:.34f));
    } else for(int ei=0;ei<int(G.edges.size());ei++){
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
            {"RIVIERA CLASSIC (MAP 1)",         -120.f,  725.f, GOLD(.92f),           17.5f},
            {"AUTOROUTE NORD · A8",              960.f,  660.f, rgb(0x3CF89A,.92f),   14.f},
            {"LIGNE DROITE · DRAG 1000M",       -710.f,  445.f, rgb(0xFF6478,.94f),   13.5f},
            {"AV. JEAN-MÉDECIN",                 150.f,  150.f, W(.48f),              12.5f},
            {"GAMBETTA · MUSICIENS",            -560.f,   80.f, W(.48f),              12.5f},
            {"JARDIN ALBERT 1ER",                -20.f, -315.f, rgb(0x7CF8A4,.74f),   11.5f},
            {"PLACE MASSÉNA · PAILLON",          215.f, -248.f, W(.56f),              12.5f},
            {"VIEILLE VILLE · PONCHETTES",       465.f, -185.f, W(.50f),              12.f},
            {"COLLINE DU CHÂTEAU",               745.f, -355.f, W(.48f),              12.f},
            {"PORT RIVIERA · BIKE MEET",        1120.f, -490.f, rgb(0xFF98F0,.82f),   12.5f},
            {"LACETS MONT BORON",               1320.f,  235.f, W(.48f),              12.f},
            {"TUNNEL CORNICHE · ROUTE 99",      1620.f, -400.f, CYAN(.62f),           12.5f},
            {"BAYVIEW VILLAGE (MAP 2)",         2460.f,  115.f, GOLD(.92f),           17.f}
        };
        static const DLabel nice[12]={
            {"PROMENADE DES ANGLAIS", -900.f, -820.f, rgb(0xE8FAFF,.80f), 13.5f},
            {"MAGNAN",               -1620.f, -560.f, W(.50f), 12.5f},
            {"GAMBETTA",              -830.f,  -20.f, W(.50f), 12.5f},
            {"LES MUSICIENS",         -500.f,  220.f, W(.50f), 12.5f},
            {"JEAN-MÉDECIN",           150.f,  330.f, W(.50f), 12.5f},
            {"LIBÉRATION",            -350.f, 1230.f, W(.50f), 12.5f},
            {"CARABACEL",              760.f,  560.f, W(.50f), 12.5f},
            {"ACROPOLIS",             1420.f,  860.f, W(.50f), 12.5f},
            {"RIQUIER",               1900.f,  560.f, W(.50f), 12.5f},
            {"VIEILLE VILLE",          850.f, -170.f, GOLD(.70f), 12.5f},
            {"COLLINE DU CHÂTEAU",    1200.f, -420.f, rgb(0x7CF8A4,.74f), 12.f},
            {"PORT LYMPIA",           1700.f, -330.f, W(.50f), 12.5f}
        };
        static const DLabel corniche[6]={{"PORT LYMPIA",1700.f,-330.f,W(.50f),12.5f},{"CAP D'AZURA",2700.f,-1180.f,W(.50f),12.5f},{"MONT BORON",2560.f,-560.f,W(.50f),12.5f},{"VILLEFRANCHE-SUR-MER",3560.f,930.f,W(.50f),12.5f},{"RADE DE VILLEFRANCHE",3980.f,-360.f,CYAN(.62f),12.5f},{"SAINT-JEAN-CAP-FERRAT",5060.f,-760.f,GOLD(.70f),12.5f}};
        static const DLabel heights[7]={{"LIBÉRATION",-350.f,1230.f,W(.50f),12.5f},{"CIMIEZ",640.f,2480.f,GOLD(.70f),12.5f},{"ACROPOLIS",1420.f,960.f,W(.50f),12.5f},{"RIQUIER",1950.f,800.f,W(.50f),12.5f},{"GRANDE CORNICHE",3060.f,1900.f,rgb(0xE8FAFF,.80f),12.5f},{"OBSERVATOIRE",2060.f,3060.f,GOLD(.70f),12.5f},{"VILLEFRANCHE-SUR-MER",3560.f,930.f,W(.50f),12.5f}};
        if(highMap) for(const auto& d:heights){ const float2 p=MR.pt(d.wx,d.wz); u.text(d.name,p.x,p.y,d.sz,d.col,BLACK_I,1,1.4f); }
        else if(coastMap) for(const auto& d:corniche){ const float2 p=MR.pt(d.wx,d.wz); u.text(d.name,p.x,p.y,d.sz,d.col,BLACK_I,1,1.4f); }
        else if(G.real) for(const auto& d:nice){ float2 p=MR.pt(d.wx,d.wz); u.text(d.name,p.x,p.y,d.sz,d.col,BLACK_I,1,1.4f); }
        else for(const auto& d:dl){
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
            auto stroke=[&]{ if(rp.size()>1){ u.line(rp,14.f,rgb(fnd?tp.hex:0x00E5FFu,.42f)); u.line(rp,6.5f,GOLD(.98f)); } rp.clear(); };
            for(const auto& q:gr.pts){ const float2 on=MR.pt(q.x,q.y); if(onSheet(on)) rp.push_back(on); else stroke(); }
            stroke();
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
        float2 pos=MR.pt(p.wx,p.wz); if(!onSheet(pos)) continue;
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
        if(p.kind==POI_PLACE&&!sel&&!isGps){ }
        else if(sel||isGps){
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
            float2 rp=MR.pt(race.b[k].x,race.b[k].z); if(!onSheet(rp)) continue;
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
            {cityGrid().real?0x70C8FFu:0x28F068u,cityGrid().real?"LIEUX":"AUTOROUTE A8",!cityGrid().real},
            {0xFF3850,"DRAG 1000M",true},
            {0xFF8C1A,"BARS GANGS",false},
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

