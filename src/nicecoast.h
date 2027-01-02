// The coast road beyond the town, as far as Cap Ferrat: the stone walls, parapets and railings along it, the boats at anchor in the two bays,
// the wooded slopes, the land beyond the map, and the Villa Ephrussi with its garden. Included by nicecity.h, inside namespace nicetown.
#pragma once

namespace coast {
static const u8x4 RUBBLE={0,222,0,156},ROUGH={0,222,0,0},SATIN={90,140,0,0};          // 156 = a wall of rough stones (c_objects)
static const u8x4 GREY={140,131,116,255},COPE={176,167,150,255},IRONC={34,38,42,255};
static u8x4 mixed(u8x4 a,u8x4 b,float k){ auto q=[&](int x,int y){ return uint8_t(std::clamp(x+(y-x)*k,0.f,255.f)); }; return {q(a.x,b.x),q(a.y,b.y),q(a.z,b.z),255}; }

// ---------------------------------------------------------------- along the road: a station every three metres or so, on the edge of where one can ride
struct Station { float2 p,out; float y,rise; bool open; };             // rise = how much higher the land behind the edge is than the road
enum Side { PARAPET, RAILING, RETAINING, GARDEN_, BALUSTER };
static bool byTheGarden(float2 p){ return simd_distance(p,simd_make_float2(cape::X,cape::Z))<27.f||simd_distance(p,simd_make_float2(1014.f,2343.f))<24.f; }          // or before the monastery of Cimiez
static std::vector<std::vector<Station>> stations(const NiceMap&M){
    std::vector<std::vector<Station>> runs; std::vector<float2> line;
    auto flush=[&]{ if(line.size()<2){ line.clear(); return; }
        std::vector<float2> even; float left=0; for(size_t i=0;i+1<line.size();i++){ const float l=simd_distance(line[i],line[i+1]); float s=left; for(;s<l;s+=3.f) even.push_back(line[i]+(line[i+1]-line[i])*(s/l)); left=s-l; } even.push_back(line.back()); line.clear();
        std::vector<Station> r; const int n=int(even.size()); if(n<2) return;
        for(int i=0;i<n;i++){ const float2 t=simd_normalize(even[size_t(std::min(n-1,i+1))]-even[size_t(std::max(0,i-1))]),o=simd_make_float2(t.y,-t.x),p=even[size_t(i)]; Station s; s.p=p; s.out=o; s.y=M.height(p.x-o.x*.6f,p.y-o.y*.6f)+.02f;
            s.rise=(M.height(p.x+o.x*3.5f,p.y+o.y*3.5f)+M.height(p.x+o.x*7,p.y+o.y*7))*.5f-s.y; s.open=!M.inHouse(p.x+o.x*.45f,p.y+o.y*.45f); r.push_back(s); }
        std::vector<float> q(r.size()); for(int k=0;k<2;k++){ for(int i=0;i<n;i++){ float a=0; for(int j=-2;j<=2;j++) a+=r[size_t(std::clamp(i+j,0,n-1))].rise; q[size_t(i)]=a/5; } for(int i=0;i<n;i++) r[size_t(i)].rise=q[size_t(i)]; }
        runs.push_back(std::move(r)); };
    for(const auto&s:M.brim){ const float2 m=(s.first+s.second)*.5f; if(!M.onCoast(m.x,m.y)){ flush(); continue; } if(line.empty()||simd_distance(line.back(),s.first)>.01f){ flush(); line.push_back(s.first); } line.push_back(s.second); }
    flush(); return runs;
}
static void roadside(const CityGrid&G,CityGeo&O){
    const NiceMap&M=*G.real; const float3 up=v3(0,1,0); int walls=0;
    static const u8x4 PLASTER[5]={{236,222,190,255},{232,196,146,255},{226,172,128,255},{240,232,212,255},{214,170,140,255}}; const u8x4 tile={188,98,62,255},hedge={62,86,42,255};
    Grown pink; for(int l=0;l<3;l++){ static const int N[3]={60,24,8}; static const float S[3]={.42f,.66f,1.15f}; for(int k=0;k<4;k++) sprays(pink.leaf[l],v3((k-1.5f)*.72f,(k&1)*.28f,0),.72f,.55f,N[l],S[l],k&1?u8x4{206,44,118,255}:u8x4{226,66,140,255},k*17+3,v3(0,-.3f,0)); blob(pink.lod[l],v3(0,-.1f,0),.9f,.34f,6,3,{70,92,44,255},5); } pink.upto[0]=26; pink.upto[1]=90; pink.upto[2]=320;
    for(const auto&run:stations(M)){
        float gate=20,flower=10,post=0;
        for(size_t i=0;i+1<run.size();i++){
            const Station&a=run[i],&b=run[i+1]; const float len=simd_distance(a.p,b.p); gate+=len; flower+=len; if(len<.05f||!a.open||!b.open) continue;
            const float2 m=(a.p+b.p)*.5f; const float rise=(a.rise+b.rise)*.5f; const int lot=int(floorf(m.x/46))*31+int(floorf(m.y/46))*17;
            const bool villefranche=m.x>3040&&m.x<3345&&m.y<335; Side kind=byTheGarden(m)?BALUSTER:rise>1.1f?RETAINING:rise<-.7f?(villefranche?RAILING:PARAPET):GARDEN_;
            Geo&F=O.bPlain[size_t(farBlock(m))],&D=O.bPlain[size_t(nearBlock(m))]; const float3 n=v3((a.out.x+b.out.x)*.5f,0,(a.out.y+b.out.y)*.5f),t=v3((b.p.x-a.p.x)/len,0,(b.p.y-a.p.y)/len); const float yaw=yawOf(t);
            auto A=[&](float o,float y){ return v3(a.p.x+a.out.x*o,y,a.p.y+a.out.y*o); }; auto B=[&](float o,float y){ return v3(b.p.x+b.out.x*o,y,b.p.y+b.out.y*o); };
            // a wall from the road side to o1 behind it, ya and yb high at the two ends
            auto wallOf=[&](Geo&g,float o0,float o1,float ya,float yb,float foot,float back,u8x4 col,u8x4 mr,u8x4 top,float over,float thick){
                port::face(g,A(o0,a.y-foot),B(o0,b.y-foot),A(o0,ya),B(o0,yb),n*-1,col,mr); if(back>0) port::face(g,A(o1,ya-back),B(o1,yb-back),A(o1,ya),B(o1,yb),n,col,mr);
                port::face(g,A(o0-over,ya),B(o0-over,yb),A(o0-over,ya+thick),B(o0-over,yb+thick),n*-1,top,ROUGH); port::face(g,A(o0-over,ya+thick),B(o0-over,yb+thick),A(o1+over,ya+thick),B(o1+over,yb+thick),up,top,ROUGH); if(back>0) port::face(g,A(o1+over,ya),B(o1+over,yb),A(o1+over,ya+thick),B(o1+over,yb+thick),n,top,ROUGH); };
            walls++;
            if(kind==RETAINING){ auto high=[&](const Station&s){ return s.y+std::clamp(s.rise+.55f,1.5f,6.2f); }; wallOf(F,.02f,.6f,high(a),high(b),.4f,0,GREY,RUBBLE,COPE,.05f,.13f);
                if(flower>46&&h01(lot,5)<.55f){ flower=0; pink.at.push_back({simd_make_float4(m.x+n.x*.1f,(high(a)+high(b))*.5f-.1f,m.y+n.z*.1f,1.1f+.5f*h01(lot,6)),simd_make_float4(yaw,0,0,h01(lot,7))}); } }
            else if(kind==PARAPET){ const float drop=std::min(4.f,-rise+.6f); wallOf(F,.02f,.46f,a.y+.74f,b.y+.74f,.3f,.74f+drop,GREY,RUBBLE,COPE,.04f,.12f); }
            else if(kind==RAILING){ const float drop=std::min(5.f,-rise+.6f); wallOf(F,.02f,.50f,a.y+.50f,b.y+.50f,.3f,.50f+drop,GREY,RUBBLE,COPE,.04f,.10f);          // the wrought iron above the roadstead of Villefranche
                const float3 p=A(.26f,a.y+.6f),q=B(.26f,b.y+.6f); auto rail=[&](float h,float w){ both(D,p+up*h,q+up*h,p+up*(h+w),q+up*(h+w),IRONC,DM); port::face(D,p+up*(h+w)-n*.02f,q+up*(h+w)-n*.02f,p+up*(h+w)+n*.02f,q+up*(h+w)+n*.02f,up,IRONC,DM); }; rail(.10f,.045f); rail(.86f,.045f);
                const int bars=std::max(1,int(len/.17f+.5f)); for(int k=0;k<bars;k++){ const float3 o=p+(q-p)*((k+.5f)/bars); both(D,o-t*.012f,o+t*.012f,o-t*.012f+up*1.02f,o+t*.012f+up*1.02f,IRONC,DM); both(D,o-t*.035f+up*1.02f,o+t*.035f+up*1.02f,o+up*1.16f,o+up*1.16f,IRONC,DM); }
                for(post+=len;post>2.9f;post-=2.9f) box(D,p+up*.55f,v3(.07f,1.1f,.07f),yaw,IRONC,DM); }
            else if(kind==BALUSTER){ const u8x4 white={240,232,216,255},mr=mon::STONE(8); const float3 p=A(.2f,a.y),q=B(.2f,b.y),mid=(p+q)*.5f; box(F,mid+up*.12f,v3(len+.1f,.26f,.40f),yaw,white,mr); box(F,mid+up*.98f,v3(len+.1f,.15f,.38f),yaw,white,mr);
                const int k=std::max(1,int(len/.42f)); for(int j=0;j<k;j++){ const float3 o=p+(q-p)*((j+.5f)/k); tube(D,{o+up*.24f,o+up*.44f,o+up*.68f,o+up*.92f},.085f,.05f,6,white,mr); } if(i%3==0) box(F,p+up*.62f,v3(.46f,1.24f,.46f),yaw,white,mr); }
            else { const float r=h01(lot,9); const u8x4 wallCol=PLASTER[int(h01(lot,10)*4.99f)];
                if(r<.34f) wallOf(F,.02f,.42f,a.y+1.15f,b.y+1.15f,.4f,1.3f,GREY,RUBBLE,COPE,.05f,.12f);
                else if(r<.78f) wallOf(F,.02f,.34f,a.y+1.75f,b.y+1.75f,.4f,1.9f,wallCol,ROUGH,tile,.07f,.09f);
                else wallOf(F,.02f,.40f,a.y+.55f,b.y+.55f,.4f,.7f,GREY,RUBBLE,COPE,.05f,.10f);
                if(r>=.78f||(r<.34f&&h01(lot,11)<.6f)){ const float y0=r<.34f?1.2f:.6f,y1=r<.34f?2.1f:1.9f; for(float o=0;o<len;o+=1.1f){ const float3 c=(A(.35f,a.y)+(B(.35f,b.y)-A(.35f,a.y))*(o/len))+up*((y0+y1)*.5f); blob(D,c,.78f,(y1-y0)*.62f,7,4,dim(hedge,.9f+.3f*h01(int(c.x*3),int(c.z*3))),int(c.x*7+c.z*3)); } port::face(F,A(.05f,a.y+y0),B(.05f,b.y+y0),A(.12f,a.y+y1-.2f),B(.12f,b.y+y1-.2f),n*-1,hedge,ROUGH); }
                else if(flower>30&&h01(lot,12)<.7f){ flower=0; pink.at.push_back({simd_make_float4(m.x+n.x*.15f,(a.y+b.y)*.5f+1.7f,m.y+n.z*.15f,1.2f+.6f*h01(lot,6)),simd_make_float4(yaw,0,0,h01(lot,7))}); }
                if(gate>58&&h01(lot,13)<.8f&&i>1&&i+2<run.size()){ gate=0; const float3 c=(A(0,a.y)+B(0,b.y))*.5f; for(float k:{-1.55f,1.55f}){ box(F,c+t*k+up*1.15f-n*.02f,v3(.56f,2.3f,.56f),yaw,wallCol,ROUGH); box(F,c+t*k+up*2.36f-n*.02f,v3(.72f,.14f,.72f),yaw,COPE,ROUGH); blob(D,c+t*k+up*2.62f-n*.02f,.2f,.2f,8,5,COPE,2); }
                    const u8x4 green={30,66,52,255}; box(D,c+up*.95f-n*.04f,v3(2.56f,1.9f,.10f),yaw,green,SM); for(float k=-1.15f;k<=1.2f;k+=.23f) tube(D,{c+t*k-n*.12f+up*.1f,c+t*k-n*.12f+up*(2.05f+.25f*cosf(k*1.3f))},.018f,.018f,4,IRONC,DM); }
            }
        }
    }
    printf("nice: %d pieces of wall along the coast road, %zu bougainvilleas\n",walls,pink.at.size()); O.grown.push_back(std::move(pink));
}

// ---------------------------------------------------------------- the woods of the cape and the corniches, seen from across the bay: the dark heart of every crown, which its leaves hide from nearby
static void canopy(const CityGrid&G,CityGeo&O){
    const NiceMap&M=*G.real; int n=0;
    for(size_t i=0;i<M.trees.size();i++){ const auto&t=M.trees[i]; if(t.kind<0||t.kind==2||t.kind>3||!M.onCoast(t.x,t.z)) continue; const float r=h01(int(i),71),s=t.kind==3?.82f+.3f*r:.62f+.72f*r; const bool pine=t.kind==1,alone=M.street(t.x,t.z,nullptr,nullptr)<150; const bool thin=t.z>1562&&!alone; if(thin&&(i&1)) continue;          // behind the town one crown stands for two
        const float R=(pine?2.5f:2.1f)*s*(alone?1.f:thin?2.7f:2.1f),H=(pine?.85f:1.6f)*s*(alone?1.f:1.5f),y=G.elevation(t.x,t.z)+(pine?7.5f:4.9f)*s*(alone?1.f:.85f); Geo&g=O.bPlain[size_t(farBlock(simd_make_float2(t.x,t.z)))]; const u8x4 top=pine?u8x4{74,96,52,255}:u8x4{92,112,60,255},low=dim(top,.58f);
        const uint32_t k=uint32_t(g.v.size()); auto add=[&](float3 q,float3 nn,u8x4 c){ Vtx v={}; v.p={q.x,q.y,q.z}; nn=normalize(nn); v.n={nn.x,nn.y,nn.z}; v.col=c; v.mr={0,226,0,0}; g.v.push_back(v); }; const float3 c=v3(t.x,y,t.z);
        const bool high=heights::above(t.x,t.z);          // seen from the heights a crown is its upper half only and a trunk; both stay inside the tree drawn close to
        add(c+v3(0,H,0),v3(0,1,0),top); if(!high) add(c-v3(0,H*.8f,0),v3(0,-.3f,1),low);
        const uint32_t first=high?k+1:k+2;
        for(int j=0;j<5;j++){ const float a=j*1.2566f+r*6,w=R*(.82f+.36f*h01(int(i),j)); const float3 d=v3(cosf(a),0,sinf(a)); add(c+d*w,d+v3(0,.35f,0),mixed(low,top,.55f)); }
        for(uint32_t j=0;j<5;j++){ const uint32_t p=first+j,q=first+(j+1)%5; for(uint32_t e:{k,p,q}) g.i.push_back(e); if(!high) for(uint32_t e:{k+1,q,p}) g.i.push_back(e); }
        if(high){ const float ground=y-(pine?7.5f:4.9f)*s*(alone?1.f:.85f),half=(alone?.16f:.45f)*s;          // two crossed blades, wider where no street comes near
            for(const float3 d:{v3(1,0,0),v3(0,0,1)}){ const uint32_t b=uint32_t(g.v.size()); const float3 foot=v3(c.x,ground,c.z); add(foot-d*half,v3(d.z,.3f,d.x),{88,72,56,255}); add(foot+d*half,v3(d.z,.3f,d.x),{88,72,56,255}); add(c+v3(0,H*.5f,0),v3(d.z,.3f,d.x),{88,72,56,255}); for(uint32_t e:{b,b+1,b+2}) g.i.push_back(e); } } n++; }
    printf("nice: %d crowns on the slopes of the coast\n",n);
}

// ---------------------------------------------------------------- the land beyond the height map: hills behind the town, the cliffs of Beaulieu and Èze
static void beyond(const CityGrid&G,CityGeo&O){
    const NiceMap&M=*G.real; const float X0=Track::ORG+Track::EAST,X1=X0+Track::SIZE,Z0=Track::ORG,Z1=Z0+Track::SIZE; size_t tris=0;
    auto sheet=[&](float xa,float xb,float za,float zb,float step){
        const int nx=int((xb-xa)/step),nz=int((zb-za)/step),B=16;
        for(int bz=0;bz<nz;bz+=B) for(int bx=0;bx<nx;bx+=B){ const int w=std::min(B,nx-bx),h=std::min(B,nz-bz); Geo&g=O.bPlain[size_t(farBlock(simd_make_float2(xa+(bx+w*.5f)*step,za+(bz+h*.5f)*step)))]; const uint32_t k=uint32_t(g.v.size()); std::vector<float> y(size_t((w+1)*(h+1)));
            bool any=false; for(int j=0;j<=h;j++) for(int i=0;i<=w;i++){ const float x=xa+(bx+i)*step,z=za+(bz+j)*step; any|=(y[size_t(j*(w+1)+i)]=M.height(x,z))>-.5f; } if(!any) continue;
            for(int j=0;j<=h;j++) for(int i=0;i<=w;i++){ const float x=xa+(bx+i)*step,z=za+(bz+j)*step; const bool in=x>X0&&x<X1&&z>Z0&&z<Z1; const float H=y[size_t(j*(w+1)+i)]-(in?.6f:0.f); const float e=step*.5f; const float3 n=normalize(v3(M.height(x-e,z)-M.height(x+e,z),2*e,M.height(x,z-e)-M.height(x,z+e)));
                const float f=h01(int(floorf(x/step)),int(floorf(z/step))),f2=h01(int(floorf(x/170)),int(floorf(z/170))+5),rock=sstep(.84f,.70f,n.y+.07f*(f-.5f)); const u8x4 wood=mixed({58,74,42,255},{96,100,62,255},.55f*f+.35f*f2); Vtx v={}; v.p={x,H,z}; v.n={n.x,n.y,n.z}; v.col=mixed(wood,{166,158,142,255},rock*.85f); v.mr={0,228,0,0}; g.v.push_back(v); }
            for(int j=0;j<h;j++) for(int i=0;i<w;i++){ const uint32_t a=uint32_t(j*(w+1)+i),b=a+1,c=a+uint32_t(w)+1,d=c+1; if(std::max({y[a],y[b],y[c],y[d]})<-.5f) continue; for(uint32_t q:{a,c,b,b,c,d}) g.i.push_back(k+q); tris+=2; } }
    };
    sheet(X0-512,X0+128,-1500,Z1-16,16); sheet(-4096,X0-512,-1500,Z1-16,64);          // west
    sheet(X1-128,X1+480,-400,2992,16); sheet(X1+480,8176,-400,2992,32); sheet(X1-128,8176,2992,Z1-16,64);          // east
    sheet(-4096,8176,Z1-128,8176,64);          // north
    printf("nice: %zu k triangles of hills beyond the map\n",tris/1000);
}

// ---------------------------------------------------------------- boats at anchor, all turned the way the wind turns them
static void anchorages(const CityGrid&G,CityGeo&O){
    using namespace port; const NiceMap&M=*G.real; std::vector<float3> taken; int n=0;
    struct Bay { float x0,x1,z0,z1,wind; int count; }; static const Bay BAYS[3]={{3420,4560,-1050,560,2.55f,64},{5180,6250,-900,980,2.2f,46},{2500,3900,-2100,-1500,2.4f,9}};
    for(int q=0;q<3;q++){ const Bay&b=BAYS[q]; for(int k=0,made=0;k<b.count*12&&made<b.count;k++){
        const int seed=q*1000+k; const float x=lerpf(b.x0,b.x1,h01(seed,201)),z=lerpf(b.z0,b.z1,h01(seed,203)),r=h01(seed,205),c=h01(seed,207); const float L=c<.14f?4.8f+r*2:c<.66f?9.5f+r*7:c<.95f?16+r*16:44+r*26;
        bool ok=M.height(x,z)<-2.2f; for(int a=0;a<8&&ok;a++) ok=M.height(x+cosf(a*.785f)*(L+14),z+sinf(a*.785f)*(L+14))<-.8f; for(const auto&t:taken) ok&=hypotf(t.x-x,t.y-z)>t.z+L*.8f+10; if(!ok) continue;
        taken.push_back(v3(x,z,L*.8f)); made++; n++; const float w=b.wind+.34f*(h01(seed,209)-.5f); const float3 f=v3(sinf(w),0,cosf(w)),o=v3(x,0,z)-f*(L*.5f); const float2 at=simd_make_float2(x,z); Geo&H=O.bPlain[size_t(farBlock(at))],&D=O.bPlain[size_t(nearBlock(at))]; const int s=k*7+int(r*97);
        if(c<.14f) pointu(H,D,o,f,L,s); else if(c<.66f) sailer(H,D,o,f,L,s); else yacht(H,D,o,f,L,s);
        O.lamps.push_back({make_float4(o+f*(L*.5f)+v3(0,4,0),14),make_float4(v3(1,.8f,.55f)*50,0),make_float4(0,1,0,-1)}); } }
    printf("nice: %d boats at anchor along the coast\n",n);
}

// ---------------------------------------------------------------- the villa: a rose-coloured palace with white stone, its garden and the little temple
static void villa(const CityGrid&G,CityGeo&O){
    using namespace mon; const NiceMap&M=*G.real; const float3 up=v3(0,1,0); const u8x4 rose={232,158,146,255},white={246,238,222,255},tile={190,104,70,255},gravel={226,206,184,255},lawn={92,120,52,255},box_={54,82,40,255};
    const NiceMap::House*h=houseAt(M,cape::PALACE_X,cape::PALACE_Z); if(!h) for(const auto&q:M.houses) if(hypotf(q.c.x-cape::PALACE_X,q.c.y-cape::PALACE_Z)<14&&(!h||q.sides>h->sides)) h=&q;
    if(h){ const float base=std::max(h->lo,57.4f),top=std::max(h->top,base+11.5f); Pen P(O,h->c,base); const float H=top-base,floor1=H*.47f;
        shell(P.F,M,*h,std::min(h->lo,base)-2.5f,top,base,rose,STONE(12),tile); ring(P.F,M,*h,base,-.1f,.9f,.22f,white,8); ring(P.F,M,*h,base,floor1-.2f,.42f,.34f,white,10); ring(P.F,M,*h,base,H-.55f,.62f,.62f,white,12);
        for(int i=0;i<h->sides;i++){ const auto&w=M.sides[size_t(h->side0+i)]; const float len=simd_distance(w.a,w.b); if(w.hidden||len<1.6f) continue; const Face f(w.a,w.b,base);
            slab(P.F,f,-.05f,len+.05f,H+.06f,H+.24f,.4f,white,STONE(12),-.2f); slab(P.F,f,-.05f,len+.05f,H+.98f,H+1.14f,.4f,white,STONE(12),-.2f); for(float u=.25f;u<len;u+=.5f){ const float3 o=f.P(u,H+.24f,0); tube(P.D,{o,o+up*.2f,o+up*.45f,o+up*.74f},.085f,.05f,6,white,STONE(12)); }          // the balustrade round the roof
            for(float u:{.25f,len-.25f}) slab(P.F,f,u-.28f,u+.28f,.0f,H-.4f,.16f,white,STONE(12)); if(len<2.6f) continue;
            const int bays=std::max(1,int(len/3.5f)); const float bay=len/bays; for(int k=0;k<bays;k++){ const float u=(k+.5f)*bay,wide=std::min(1.75f,bay*.52f);
                window(P.D,f,u,.35f,wide,floor1-1.35f,.05f,white,WARM,26); window(P.D,f,u,floor1+.75f,wide*.84f,H-floor1-2.1f,.05f,white,WARM,20); rect(P.F,f,u-wide*.46f,u+wide*.46f,.45f,floor1-1.5f,.03f,{96,110,122,255},GLOW(14)); rect(P.F,f,u-wide*.38f,u+wide*.38f,floor1+.8f,H-1.7f,.03f,{96,110,122,255},GLOW(12));
                if(k){ slab(P.D,f,k*bay-.16f,k*bay+.16f,floor1+.3f,H-.5f,.12f,white,STONE(12)); column(P.D,f.P(k*bay,.0f,.42f),floor1-.15f,.17f,white,STONE(10)); } }
            const float3 c=f.P(len*.5f,.6f,3.2f); O.lamps.push_back({make_float4(c,13),make_float4(v3(1.f,.62f,.46f)*120,0),make_float4(0,1,0,-1)}); }
    } else printf("nice: the villa is missing\n");
    // the round between the palace and the garden: pale gravel, a star of stone in the middle
    { Geo&P=O.bPlain[size_t(nearBlock(simd_make_float2(cape::X,cape::Z)))]; auto at=[&](float a,float r,float lift){ const float x=cape::X+sinf(a)*r,z=cape::Z+cosf(a)*r; return v3(x,std::max(G.elevation(x,z),cape::H-.05f)+lift,z); };
        for(int i=0;i<48;i++){ const float a=TAU*i/48,b=TAU*(i+1)/48; for(int k=0;k<3;k++){ const float r0=k*4.f,r1=r0+4; quad(P,at(a,r0,.055f),at(a,r1,.055f),at(b,r0,.055f),at(b,r1,.055f),k==2&&(i&1)?dim(gravel,.93f):gravel,ROUGH); } quad(P,at(a,11.9f,.065f),at(a,12.5f,.065f),at(b,11.9f,.065f),at(b,12.5f,.065f),white,SATIN); }
        for(int i=0;i<8;i++){ const float a=TAU*i/8,l=i&1?3.2f:5.2f; quad(P,at(0,0,.08f),at(a-.28f,1.3f,.08f),at(a+.28f,1.3f,.08f),at(a,l,.08f),i&1?u8x4{206,150,128,255}:white,SATIN); } }
    // the French garden runs south from it to the temple: a long basin, lawns with box borders, palms and cypresses
    const float gx=5052.f,y=58.62f; auto flat=[&](float x0,float x1,float z0,float z1,float lift,u8x4 col,u8x4 mr){ Geo&g=O.bPlain[size_t(farBlock(simd_make_float2(gx,(z0+z1)*.5f)))]; const int k=std::max(1,int((z1-z0)/6)); for(int i=0;i<k;i++){ const float a=lerpf(z0,z1,i/float(k)),b=lerpf(z0,z1,(i+1)/float(k)); quad(g,v3(x0,y+lift,a),v3(x0,y+lift,b),v3(x1,y+lift,a),v3(x1,y+lift,b),col,mr); } };
    flat(gx-21,gx+21,-371,-330,.05f,gravel,ROUGH); flat(gx-4.2f,gx+4.2f,-364,-336,.20f,{40,112,118,255},WATER);
    for(float s:{-1.f,1.f}){ const float xa=gx+s*7.2f,xb=gx+s*17.5f; flat(std::min(xa,xb),std::max(xa,xb),-365,-335,.10f,lawn,ROUGH); }
    Geo&F=O.bPlain[size_t(farBlock(simd_make_float2(gx,-350)))],&D=O.bPlain[size_t(nearBlock(simd_make_float2(gx,-350)))];
    auto edge=[&](float x0,float x1,float z0,float z1,float w,float hh,u8x4 col,u8x4 mr){ box(F,v3((x0+x1)*.5f,y+hh*.5f,z0),v3(x1-x0+w,hh,w),0,col,mr); box(F,v3((x0+x1)*.5f,y+hh*.5f,z1),v3(x1-x0+w,hh,w),0,col,mr); box(F,v3(x0,y+hh*.5f,(z0+z1)*.5f),v3(w,hh,z1-z0),0,col,mr); box(F,v3(x1,y+hh*.5f,(z0+z1)*.5f),v3(w,hh,z1-z0),0,col,mr); };
    edge(gx-4.4f,gx+4.4f,-364.2f,-335.8f,.6f,.42f,white,STONE(8)); for(float s:{-1.f,1.f}){ const float xa=gx+s*7.2f,xb=gx+s*17.5f; edge(std::min(xa,xb),std::max(xa,xb),-365,-335,.55f,.62f,box_,ROUGH); }
    for(int k=0;k<5;k++) for(float s:{-1.f,1.f}){ const float3 p=v3(gx+s*2.2f,y+.2f,-361.f+k*5.6f); const size_t from=D.v.size(); tube(D,{p,p+up*1.5f-v3(s*.35f,0,0),p+up*2.1f-v3(s*.9f,0,0),p+up*1.3f-v3(s*1.6f,0,0),p-v3(s*2.0f,0,0)},.035f,.05f,5,{226,240,250,255},{0,40,18,157}); for(size_t q=from;q<D.v.size();q++) D.v[q].uv={0,float(k)}; }          // the jets, crossing over the basin
    { Grown palms; for(int l=0;l<3;l++) palmTree(palms.lod[l],l); palms.upto[0]=70; palms.upto[1]=220; palms.upto[2]=900; int k=0; for(float z:{-337.f,-350.f,-363.f}) for(float s:{-1.f,1.f}){ palms.at.push_back({simd_make_float4(gx+s*19.4f,y,z,.86f+.1f*(k%3)),simd_make_float4(k*1.7f,0,0,.4f)}); k++; O.lamps.push_back({make_float4(v3(gx+s*18,y+1.2f,z),10),make_float4(v3(1.f,.5f,.62f)*60,0),make_float4(0,1,0,-1)}); } for(float a:{-.5f,3.9f}) palms.at.push_back({simd_make_float4(cape::X+sinf(a)*16.f,y-.1f,cape::Z+cosf(a)*16.f,1.f),simd_make_float4(a,0,0,.4f)}); O.grown.push_back(std::move(palms)); }
    for(float s:{-1.f,1.f}) for(float z:{-334.f,-366.f}){ const float3 p=v3(gx+s*5.9f,y,z); box(F,p+up*.45f,v3(.8f,.9f,.8f),0,white,STONE(10)); lathe(D,p+up*.9f,{simd_make_float2(.18f,0),simd_make_float2(.34f,.25f),simd_make_float2(.52f,.62f),simd_make_float2(.60f,.72f),simd_make_float2(.02f,.66f)},12,[&](int){ return white; },STONE(10)); blob(D,p+up*1.75f,.5f,.34f,8,5,{214,70,120,255},int(z)); }
    { const float x=5066,z=-415; const float3 c=v3(x,G.elevation(x,z)+.2f,z); Pen P(O,simd_make_float2(x,z),c.y); lathe(P.F,c-up*1.4f,{simd_make_float2(4.6f,0),simd_make_float2(4.6f,1.5f),simd_make_float2(4.1f,1.52f),simd_make_float2(4.1f,1.85f),simd_make_float2(3.6f,1.87f),simd_make_float2(3.6f,2.2f),simd_make_float2(0,2.2f)},24,[&](int){ return white; },STONE(12));          // the Temple of Love at the end of the axis
        for(int i=0;i<8;i++){ const float a=TAU*i/8; column(P.F,c+v3(sinf(a)*2.9f,.8f,cosf(a)*2.9f),4.2f,.26f,white,STONE(14),10); } lathe(P.F,c+up*5.f,{simd_make_float2(2.5f,0),simd_make_float2(3.4f,0),simd_make_float2(3.4f,.6f),simd_make_float2(3.6f,.75f),simd_make_float2(2.9f,.8f)},24,[&](int){ return white; },STONE(14)); dome(P.F,c+up*5.8f,2.9f,1.9f,24,white,dim(white,.96f),STONE(14)); figure(P.D,c+up*.8f,2.1f,0,white,STONE(18)); O.lamps.push_back({make_float4(c+up*2.4f,11),make_float4(v3(1,.74f,.5f)*130,0),make_float4(0,1,0,-1)}); }
    // the lighthouse at the end of the cape, seen from all round the bay
    { const float x=4894,z=-2666; const float3 c=v3(x,G.elevation(x,z),z); Pen P(O,simd_make_float2(x,z),c.y); drum(P.F,c-up*2,3.3f,31,8,.39f,white,10,nullptr); lathe(P.F,c+up*29,{simd_make_float2(3.4f,0),simd_make_float2(4.3f,.5f),simd_make_float2(4.3f,1.5f),simd_make_float2(2.1f,1.5f),simd_make_float2(2.1f,4.4f),simd_make_float2(.05f,6.2f)},16,[&](int i){ return i>3?u8x4{64,104,84,255}:white; },STONE(10)); box(P.F,c+up*32.2f,v3(3.2f,1.6f,3.2f),.4f,{255,240,200,255},LAMP(200)); }
}
}
