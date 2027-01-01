// What makes Nice look like Nice: the Promenade with its blue railing, globe lamps and planted middle strip, real palm trees,
// the Negresco and the glowing figures of Place Masséna. Included by nicecity.h, inside namespace nicetown.
#pragma once

static u8x4 dim(u8x4 c,float q){ return {uint8_t(std::min(255.f,c.x*q)),uint8_t(std::min(255.f,c.y*q)),uint8_t(std::min(255.f,c.z*q)),c.w}; }
static Geo& nearby(CityGeo& O,float3 p){ return O.bPlain[size_t(nearBlock(simd_make_float2(p.x,p.z)))]; }
static void both(Geo&g,float3 a,float3 b,float3 c,float3 d,u8x4 col,u8x4 mr){ quad(g,a,b,c,d,col,mr); }          // a ribbon seen from both sides: nothing is culled, and the shader turns the normal towards the eye

// ---------------------------------------------------------------- the Promenade des Anglais
static void promenade(const CityGrid& G,CityGeo& O){
    const NiceMap& M=*G.real; const u8x4 blue={38,104,178,255},stone={214,204,186,255},rough={0,200,0,0}; const float3 up=v3(0,1,0);
    for(const auto& s:M.rails){                                          // a stone edge above the beach, and the blue railing on it
        const float3 a=v3(s.first.x,M.height(s.first.x,s.first.y)+.06f,s.first.y),b=v3(s.second.x,M.height(s.second.x,s.second.y)+.06f,s.second.y); Geo&g=nearby(O,a); const float3 d=b-a; const float l=length(d); const float3 t=d/l,n=normalize(v3(-t.z,0,t.x));
        const float3 in=n*.34f; both(g,a+in+up*.16f,b+in+up*.16f,a-in+up*.16f,b-in+up*.16f,stone,rough); both(g,a+in-up*.3f,b+in-up*.3f,a+in+up*.16f,b+in+up*.16f,stone,rough); both(g,a-in-up*2.4f,b-in-up*2.4f,a-in+up*.16f,b-in+up*.16f,stone,rough);
        for(float y:{.34f,1.16f}){ const float r=y>1?.032f:.02f; const float3 o=up*y; both(g,a+o-up*r,b+o-up*r,a+o+up*r,b+o+up*r,blue,DM); both(g,a+o+n*r,b+o+n*r,a+o-n*r,b+o-n*r,blue,DM); }
        const int bars=std::max(2,int(l/.17f)); for(int i=0;i<bars;i++){ const float3 p=a+d*((i+.5f)/bars); both(g,p+up*.34f,p+t*.022f+up*.34f,p+up*1.16f,p+t*.022f+up*1.16f,blue,DM); }
        tube(g,{a+up*.1f,a+up*1.26f},.036f,.036f,5,blue,DM);
    }
    // the strip between the two carriageways: beds of low palms, grasses and flowers
    Grown bed; const u8x4 leaf={86,116,58,255},lawn={70,98,44,255};
    for(int l=0;l<2;l++){ auto&g=bed.lod[l]; crown(g,l,v3(0,.22f,0),1.15f,.50f,lawn,5); static const u8x4 BLOOM[3]={{222,58,112,255},{244,178,48,255},{236,232,224,255}}; if(l==0) for(int k=0;k<3;k++) leaves(g,v3(k*.7f-.7f,.55f,k*.4f-.4f),.45f,.22f,26,.13f,BLOOM[k],k*9+2);
        for(int i=0;i<(l?9:22);i++){ const float a=i*2.39996f,h=.9f+.5f*h01(i,61); const float3 d=v3(cosf(a),0,sinf(a)),r=v3(-d.z,0,d.x),p=v3(.3f,.1f,.1f),m=p+d*.45f+up*h*.75f,q=p+d*.95f+up*h*.62f; both(g,p-r*.03f,p+r*.03f,m-r*.05f,m+r*.05f,leaf,{0,210,0,0}); both(g,m-r*.05f,m+r*.05f,q-r*.008f,q+r*.008f,leaf,{0,210,0,0}); } }
    blob(bed.lod[2],v3(0,.25f,0),1.2f,.6f,5,3,lawn,3); bed.upto[0]=18; bed.upto[1]=60; bed.upto[2]=330;
    int beds=0; for(float x=-2090;x<300;x+=1.7f){
        if(fmodf(x+4000.f,46.f)>27.f) continue; const float z0=promKerb(x); float z=z0-6; while(z<z0+8&&M.tarmac(x,z)>0) z+=.25f; while(z<z0+24&&M.tarmac(x,z)<=0) z+=.25f; const float a=z; while(z<a+12&&M.tarmac(x,z)>0) z+=.25f; const float w=z-a; if(w<2.2f||w>10.f) continue;
        for(int k=0,n=w>4.6f?2:1;k<n;k++){ const float zz=a+w*(k+.5f)/n,r=h01(beds,91); float size=std::min(1.15f,w/n*.42f)*(.8f+.3f*r); while(size>.45f&&!M.clear(x,zz,1.3f*size)) size-=.1f; beds++; if(size<=.45f) continue;          // the whole bed stands on the strip, never on the carriageway
            bed.at.push_back({simd_make_float4(x,G.elevation(x,zz)+.12f,zz,size),simd_make_float4(r*6.28f,0,0,r)}); }
    }
    O.grown.push_back(std::move(bed)); printf("nice: %zu stretches of railing, %d beds\n",M.rails.size(),beds);
}
// people out for a walk: on the Promenade by the railing, and in the streets closed to cars
static void strollers(const CityGrid& G,CityGeo& O){
    static const float3 SHIRT[7]={v3(.72f,.70f,.66f),v3(.10f,.22f,.44f),v3(.62f,.10f,.10f),v3(.78f,.56f,.16f),v3(.12f,.36f,.30f),v3(.70f,.34f,.42f),v3(.06f,.06f,.07f)};
    auto walk=[&](float2 at,float2 way,int seed){
        for(float k:{-10.f,-5.f,0.f,5.f,10.f}) for(float s:{-.9f,.9f}){ const float x=at.x+way.x*k-way.y*s,z=at.y+way.y*k+way.x*s; if(G.real->inHouse(x,z)||G.real->tarmac(x,z)<.5f) return; }
        const float2 a=at-way*9,b=at+way*9; const float ya=G.elevation(a.x,a.y),yb=G.elevation(b.x,b.y),ym=G.elevation(at.x,at.y); if(fabsf(ya-yb)>1.6f||fabsf((ya+yb)*.5f-ym)>.06f) return;
        const float3 axis=normalize(v3(way.x*18,yb-ya,way.y*18)); const float speed=1.05f+.45f*h01(seed,3),start=Stroll::lap*h01(seed,7); const int n=h01(seed,8)<.35f?2:1;
        for(int j=0;j<n;j++) O.walkers.push_back({v3(at.x,ym+.02f,at.y),axis,SHIRT[(seed+j*3)%7],speed,start+j*Stroll::half,(seed/5+j)%Stroll::styles});
    };
    int seed=1; for(size_t i=3;i+3<G.real->rails.size();i+=2,seed++){ const auto&r=G.real->rails[i]; const float2 d=simd_normalize(r.second-r.first),in=simd_make_float2(-d.y,d.x)*(d.x>0?1.f:-1.f); if(h01(seed,1)<.62f) walk(r.first+in*(2.4f+5.5f*h01(seed,2)),d,seed); }
    for(size_t k=0;k<G.edges.size();k++){ const auto&e=G.edges[k]; if(!e.pedestrian||e.len<24) continue; for(float s=12;s<e.len-11;s+=13,seed++){ float x,z,yaw; G.edgePose(int(k),s,1,(h01(seed,4)-.5f)*std::max(0.f,e.halfW*2-2.6f),x,z,yaw); walk(simd_make_float2(x,z),simd_make_float2(sinf(yaw),cosf(yaw)),seed); } }
    printf("nice: %zu people out for a walk\n",O.walkers.size());
}
// the lamps of the Promenade: a fluted post, two arms, three globes of glass
static void globeLamp(Geo&P,int l){
    const u8x4 grey={176,182,188,255},glass={255,214,150,255}; const float H=8.2f; const int s=l?5:10; const u8x4 on={0,40,150,255};
    tube(P,{v3(0,-.25f,0),v3(0,.5f,0)},.27f,.24f,s,grey,DM); tube(P,{v3(0,.5f,0),v3(0,1.5f,0)},.17f,.12f,s,grey,DM); tube(P,{v3(0,1.5f,0),v3(0,H+.55f,0)},.085f,.06f,s,grey,DM);
    if(!l) for(float y:{1.5f,H-.7f}) lathe(P,v3(0,y,0),{simd_make_float2(.10f,0),simd_make_float2(.17f,.06f),simd_make_float2(.10f,.14f)},8,[&](int){ return grey; },DM);
    auto globe=[&](float3 c){ std::vector<float2> p; const int n=l?4:7; for(int i=0;i<=n;i++){ const float a=3.14159265f*i/n; p.push_back(simd_make_float2(std::max(.02f,.30f*sinf(a)),.30f-.30f*cosf(a))); } lathe(P,c-v3(0,.30f,0),p,l?6:12,[&](int){ return glass; },on); if(!l) lathe(P,c-v3(0,.42f,0),{simd_make_float2(.07f,0),simd_make_float2(.15f,.13f)},8,[&](int){ return grey; },DM); };
    for(float k:{-1.f,1.f}){ tube(P,{v3(0,H-.75f,0),v3(0,H-.55f,k*.42f),v3(0,H-.12f,k*.72f)},.04f,.032f,l?3:6,grey,DM); globe(v3(0,H+.25f,k*.72f)); } globe(v3(0,H+.95f,0));
}
// ---------------------------------------------------------------- palm trees: a stout trunk and a round head of arching, feathered fronds
static void palmTree(Geo&g,int l){
    const u8x4 bark={124,98,72,255},rough={0,226,0,0},fr={0,206,0,0}; const float H=7.6f; std::vector<float2> t; const int rings=l==0?30:l==1?4:2;
    for(int i=0;i<=rings;i++){ const float q=i/float(rings); t.push_back(simd_make_float2((.36f-.10f*q+.16f*powf(q,9))*(l==0&&i&1?1.05f:1.f),-.4f+q*(H+.4f))); } lathe(g,v3(0,0,0),t,l==0?9:l==1?6:4,[&](int i){ return dim(bark,l==0&&i&1?.88f:1.f); },rough);
    const float3 top=v3(0,H+.05f,0); const int fronds=l==0?44:l==1?24:9,steps=l==0?8:l==1?5:3;
    for(int k=0;k<fronds;k++){
        const float a=k*2.39996f,u=(k+.5f)/fronds,len=(3.5f+.7f*h01(k,19))*(u<.12f?.8f:1.f); float el=1.42f-1.75f*powf(u,.8f); const float bend=(.95f+.5f*u)/steps; const float3 d=v3(cosf(a),0,sinf(a)),r=v3(-d.z,0,d.x);
        const u8x4 col=u>.93f?u8x4{138,112,66,255}:dim(k%3?u8x4{84,108,56,255}:u8x4{102,124,66,255},1.08f-.30f*u); float3 p=top+d*.12f; const float st=len/steps;
        for(int j=0;j<steps;j++){
            const float3 f=d*cosf(el)+v3(0,sinf(el),0),q=p+f*st,up=normalize(cross(r,f)*-1.f); const float v0=j/float(steps),v1=(j+1)/float(steps); auto wide=[](float v){ return .62f*sinf(std::min(1.f,v*1.15f+.16f)*3.0f)+.05f; };
            if(l==0){ both(g,p-r*.028f,p+r*.028f,q-r*.022f,q+r*.022f,dim(col,1.2f),fr);
                for(int m=0;m<3;m++) for(float sd:{-1.f,1.f}){ const float v=lerpf(v0,v1,(m+.5f)/3); const float3 o=p+f*(st*(m+.2f)/3),e=o+f*(st*.30f),w=o+r*(sd*wide(v))+f*(wide(v)*.75f)-up*(wide(v)*(.34f+.25f*h01(k*31+j,m)))-v3(0,.10f*wide(v),0); both(g,o,e,w,w+f*.02f,dim(col,.86f+.28f*h01(k*7+j,m+9)),fr); } }
            else for(float sd:{-1.f,1.f}){ const float w0=wide(v0),w1=wide(v1); both(g,p,q,p+r*(sd*w0)+f*(w0*.6f)-v3(0,w0*.38f,0),q+r*(sd*w1)+f*(w1*.5f)-v3(0,w1*.38f,0),dim(col,j&1?.94f:.80f),fr); }
            p=q; el-=bend;
        }
    }
    if(l==0) leaves(g,top-v3(0,.25f,0),.55f,.45f,40,.5f,{122,98,58,255},7);
}
// ---------------------------------------------------------------- Le Negresco: white walls, pink mansard roof, the dome on the corner of the Rue de Rivoli
static bool isNegresco(const NiceMap::House& h){ return fabsf(h.c.x+640.2f)<5&&fabsf(h.c.y+480.6f)<5; }
static void negrescoRoof(const NiceMap& M,const NiceMap::House& h,CityGeo& O,float eaves){
    Geo&P=O.bPlain[size_t(farBlock(h.c))]; const u8x4 pink={206,118,108,255},pale={226,142,128,255},white={244,238,224,255},green={96,176,152,255},gold={255,206,104,255},tile={0,150,0,0},plaster={0,190,0,0}; const int n=h.sides; const float3 up=v3(0,1,0); const float rise=h.top-eaves+1.2f,in=2.4f;
    std::vector<float3> ring(n),top(n); auto normalOf=[&](int i){ const auto&w=M.sides[size_t(h.side0+(i+n)%n)]; const float2 d=simd_normalize(w.b-w.a); return v3(d.y,0,-d.x); };
    for(int i=0;i<n;i++){ const auto&w=M.sides[size_t(h.side0+i)]; const float3 a=normalOf(i-1),b=normalOf(i),m=normalize(a+b+v3(1e-4f,0,0)); ring[size_t(i)]=v3(w.a.x,eaves,w.a.y); top[size_t(i)]=ring[size_t(i)]-m*(in/std::max(.55f,dot(m,b)))+up*rise; }
    for(int i=0;i<n;i++){ const int j=(i+1)%n; const float3 a=ring[size_t(i)],b=ring[size_t(j)],nn=normalOf(i); const float w=length(b-a); const float3 t=(b-a)/std::max(w,1e-3f);
        both(P,a,b,top[size_t(i)],top[size_t(j)],i&1?pink:dim(pink,.97f),tile); ledge(P,(a+b)*.5f+nn*.25f,t,nn,w+.3f,.5f,.8f,white,plaster); ledge(P,(a+b)*.5f+nn*.16f-up*4.1f,t,nn,w+.2f,.3f,.5f,white,plaster);
        if(w>6){ const int d=int(w/3.6f); const float yw=yawOf(t); for(int k=0;k<d;k++){ const float3 c=a+(b-a)*((k+.5f)/d)-nn*.75f; box(P,c+up*1.55f,v3(1.5f,2.5f,1.5f),yw,white,plaster); box(P,c+up*1.5f+nn*.77f,v3(.95f,1.75f,.05f),yw,{34,42,52,255},{0,20,0,0}); box(P,c+up*2.95f+nn*.1f,v3(1.8f,.35f,1.7f),yw,green,tile); } } }
    for(size_t k=0;k+2<h.tri.size();k+=3){ float3 v[3]; for(int j=0;j<3;j++){ const float2 q=h.roof[h.tri[k+size_t(j)]]; int best=0; float far=1e9f; for(int i=0;i<n;i++){ const float e=simd_distance(q,simd_make_float2(ring[size_t(i)].x,ring[size_t(i)].z)); if(e<far){ far=e; best=i; } } v[j]=top[size_t(best)]; } both(P,v[0],v[1],v[2],v[2],{170,160,150,255},{0,210,0,0}); }
    // the round tower and its dome
    const float3 c=v3(-616.2f,eaves,-495.2f); const float R=7.3f; lathe(P,c,{simd_make_float2(R,-.4f),simd_make_float2(R,2.9f),simd_make_float2(R+.45f,3.05f),simd_make_float2(R+.45f,3.5f),simd_make_float2(R-.1f,3.6f)},36,[&](int){ return white; },plaster);
    std::vector<float2> d; for(int i=0;i<=11;i++){ const float a=1.5f*i/11; d.push_back(simd_make_float2(R*.98f*powf(cosf(a),.72f),3.6f+9.2f*sinf(a))); } lathe(P,c,d,36,[&](int i){ return i%3==0?pale:pink; },tile);
    for(int k=0;k<8;k++){ const float a=k*.7853982f+.39f; const float3 o=v3(cosf(a),0,sinf(a)); box(P,c+o*(R*.93f)+up*6.1f,v3(1.5f,2.1f,1.0f),yawOf(v3(-o.z,0,o.x)),green,tile); box(P,c+o*(R*.93f+.52f)+up*6.0f,v3(.9f,1.3f,.06f),yawOf(v3(-o.z,0,o.x)),{34,42,52,255},{0,20,0,0}); box(P,c+o*(R+.02f)+up*1.5f,v3(1.3f,1.9f,.08f),yawOf(v3(-o.z,0,o.x)),{34,42,52,255},{0,20,0,0}); }
    lathe(P,c,{simd_make_float2(1.9f,12.6f),simd_make_float2(2.0f,13.0f),simd_make_float2(1.35f,13.2f),simd_make_float2(1.25f,14.8f),simd_make_float2(1.7f,15.0f),simd_make_float2(1.1f,16.0f),simd_make_float2(.25f,17.1f),simd_make_float2(.05f,18.4f)},16,[&](int){ return green; },tile);
    tube(P,{c+up*18.f,c+up*24.f},.06f,.04f,5,{230,230,230,255},DM); { const u8x4 F[3]={{30,62,150,255},{240,240,240,255},{206,34,44,255}}; for(int k=0;k<3;k++){ const float3 a=c+up*22.4f+v3(k*.9f,0,k*.25f),b=a+v3(.9f,0,.25f); both(P,a,b,a+up*1.5f,b+up*1.5f,F[k],{0,210,0,0}); } }
    for(int k=0;k<40;k++){ const float a=k*.15708f; lathe(P,c+v3(cosf(a)*(R+.5f),3.5f,sinf(a)*(R+.5f)),{simd_make_float2(.02f,0),simd_make_float2(.13f,.13f),simd_make_float2(.02f,.26f)},5,[&](int){ return gold; },{0,40,90,255}); }          // the string of bulbs under the dome
    // the name, on the sea front and towards the east
    { const float3 a=ring[19],b=ring[20],nn=normalOf(19),t=normalize(b-a); Geo&E=O.bNeon[size_t(nearBlock(h.c))]; const float3 q=(a+b)*.5f+nn*.75f+up*1.45f; plaque(E,q,t*(dot(cross(t,up),nn)>0?-1.f:1.f),11.f,0,70); O.lamps.push_back({make_float4(q+nn*4.f-up*3.f,24),make_float4(v3(1,.45f,.38f)*420,0),make_float4(0,1,0,-1)}); }
    for(float3 q:{c+v3(9,2,-8),c+v3(-6,4,-11)}) O.lamps.push_back({make_float4(q,26),make_float4(v3(1,.50f,.42f)*520,0),make_float4(0,1,0,-1)});
}
// ---------------------------------------------------------------- Place Masséna: seven seated figures on tall masts, each glowing in its own colour
static void figures(const CityGrid& G,CityGeo& O){
    static const double AT[7][2]={{7.26988,43.69792},{7.27042,43.69778},{7.26972,43.69752},{7.27028,43.69738},{7.27080,43.69752},{7.27000,43.69706},{7.27060,43.69700}};
    static const u8x4 TINT[7]={{255,92,170,255},{90,200,255,255},{255,150,40,255},{150,110,255,255},{90,255,170,255},{255,226,120,255},{255,70,70,255}};
    for(int i=0;i<7;i++){ float2 p=NiceMap::world(AT[i][0],AT[i][1]); for(int k=0;k<40&&(G.real->tarmac(p.x,p.y)<1.2f||G.real->inHouse(p.x,p.y));k++){ p.x+=cosf(k*2.4f)*k*.12f; p.y+=sinf(k*2.4f)*k*.12f; }
        const float3 b=v3(p.x,G.elevation(p.x,p.y),p.y),up=v3(0,1,0); Geo&g=nearby(O,b); const float yaw=h01(i,5)*6.28f; const float3 f=v3(sinf(yaw),0,cosf(yaw)),r=v3(f.z,0,-f.x),s=b+up*10.4f; const u8x4 c=TINT[i],on={0,60,26,255}; tube(g,{b-up*.3f,b+up*10.1f},.13f,.11f,8,{206,208,210,255},DM); lathe(g,b+up*10.1f,{simd_make_float2(.1f,0),simd_make_float2(.75f,.12f),simd_make_float2(.75f,.24f),simd_make_float2(.05f,.28f)},14,[&](int){ return u8x4{206,208,210,255}; },DM);
        auto limb=[&](std::initializer_list<float3> q,float r0,float r1){ tube(g,std::vector<float3>(q),r0,r1,8,c,on); };
        limb({s,s+up*.5f+f*.02f,s+up*1.05f+f*.10f},.30f,.24f); limb({s+up*1.05f+f*.1f,s+up*1.2f+f*.14f},.24f,.09f); lathe(g,s+up*1.18f+f*.2f,{simd_make_float2(.03f,0),simd_make_float2(.15f,.10f),simd_make_float2(.17f,.22f),simd_make_float2(.11f,.36f),simd_make_float2(.02f,.41f)},9,[&](int){ return c; },on);
        for(float k:{-1.f,1.f}){ limb({s+r*(k*.16f)+up*.06f,s+r*(k*.24f)+f*.55f+up*.48f},.15f,.11f); limb({s+r*(k*.24f)+f*.55f+up*.48f,s+r*(k*.2f)+f*.50f-up*.02f},.10f,.07f); limb({s+r*(k*.28f)+up*.95f+f*.08f,s+r*(k*.36f)+up*.62f+f*.30f,s+r*(k*.2f)+up*.5f+f*.56f},.085f,.06f); }
        O.lamps.push_back({make_float4(b+up*9.2f,17),make_float4(v3(c.x/255.f*c.x/255.f,c.y/255.f*c.y/255.f,c.z/255.f*c.z/255.f)*300,0),make_float4(0,-1,0,-1)}); }
}
