// What makes Nice look like Nice: the Promenade with its blue railing, globe lamps and planted middle strip, real palm trees,
// the Negresco and the glowing figures of Place Masséna. Included by nicecity.h, inside namespace nicetown.
#pragma once

static u8x4 dim(u8x4 c,float q){ return {uint8_t(std::min(255.f,c.x*q)),uint8_t(std::min(255.f,c.y*q)),uint8_t(std::min(255.f,c.z*q)),c.w}; }
static Geo& nearby(CityGeo& O,float3 p){ return O.bPlain[size_t(nearBlock(simd_make_float2(p.x,p.z)))]; }
static void both(Geo&g,float3 a,float3 b,float3 c,float3 d,u8x4 col,u8x4 mr){ quad(g,a,b,c,d,col,mr); }          // a ribbon seen from both sides: nothing is culled, and the shader turns the normal towards the eye

// ---------------------------------------------------------------- small plants: pointed leaves, clipped shrubs, tufts, agaves, flowers
static void spike(Geo&g,float3 a,float3 b,float3 tip,float3 n,u8x4 col,u8x4 end){        // one pointed leaflet, lighter towards the tip
    const uint32_t k=uint32_t(g.v.size()); const float3 p[3]={a,b,tip}; for(int i=0;i<3;i++){ Vtx v={}; v.p={p[i].x,p[i].y,p[i].z}; v.n={n.x,n.y,n.z}; v.col=i==2?end:col; v.mr={0,206,0,0}; g.v.push_back(v); } for(uint32_t j:{0u,1u,2u}) g.i.push_back(k+j);
}
// an arching, feathered palm leaf: from el radians above level, bending down by bend over its length
static void frond(Geo&g,float3 root,float az,float el,float bend,float len,int steps,int pairs,float wide,float leaf,u8x4 col,u8x4 tip,int seed){
    const float3 d=v3(cosf(az),0,sinf(az)),r=v3(-d.z,0,d.x); std::vector<float3> p(size_t(steps)+1),f(size_t(steps)+1); p[0]=root;
    for(int j=0;j<=steps;j++){ const float e=el-bend*j/steps; f[size_t(j)]=d*cosf(e)+v3(0,sinf(e),0); if(j<steps) p[size_t(j)+1]=p[size_t(j)]+f[size_t(j)]*(len/steps); }
    for(int j=0;j<steps;j++){ const float w0=.045f*(1-.8f*j/steps),w1=.045f*(1-.8f*(j+1)/steps); both(g,p[size_t(j)]-r*w0,p[size_t(j)]+r*w0,p[size_t(j)+1]-r*w1,p[size_t(j)+1]+r*w1,dim(col,1.18f),{0,206,0,0}); }
    for(int m=0;m<pairs;m++) for(int sd:{-1,1}){
        const float v=.09f+.91f*(m+.5f+.22f*sd)/pairs,u=std::min(v*steps,steps-.001f); const int j=int(u); const float3 o=p[size_t(j)]+(p[size_t(j)+1]-p[size_t(j)])*(u-j),t=f[size_t(j)],up=cross(r,t);
        const float h=h01(seed*31+m,sd+3),L=leaf*(.40f+.60f*sinf(3.14159265f*std::min(1.f,v*.82f+.14f)))*(.88f+.24f*h),turn=.55f+.55f*v;
        const float3 q=o+(r*(float(sd)*cosf(turn))+t*sinf(turn))*L+up*(L*(.34f*h-.04f))-v3(0,L*(.16f+.22f*h01(seed+m,sd+9)),0); const float k=.86f+.28f*h01(seed*7+m,sd+5);
        spike(g,o-t*(wide*.5f),o+t*(wide*.5f),q,normalize(up+r*(sd*.25f)),dim(col,k),dim(tip,k));
    }
    spike(g,p[size_t(steps)]-r*(wide*.4f),p[size_t(steps)]+r*(wide*.4f),p[size_t(steps)]+f[size_t(steps)]*(leaf*.5f),cross(r,f[size_t(steps)]),col,tip);
}
// a clipped shrub: a dark heart and small leaves all over it
static void shrub(Geo&g,float3 c,float rx,float ry,int n,float size,u8x4 col,int seed,int seg=7,int rows=4){
    blob(g,c,rx*.82f,ry*.82f,seg,rows,dim(col,.62f),seed);
    for(int i=0;i<n;i++){ const float y=1-1.5f*(i+.5f)/n,a=i*2.39996f+seed,q=sqrtf(std::max(0.f,1-y*y)),k=.86f+.28f*h01(seed+i,3); const float3 d=v3(cosf(a)*q,y,sinf(a)*q),p=c+v3(d.x*rx*k,d.y*ry*k,d.z*rx*k),t=normalize(v3(h01(i,seed+5)-.5f,h01(i,seed+6)-.2f,h01(i,seed+7)-.5f)+d*.6f),b=normalize(cross(t,d)+v3(1e-3f,0,0));
        const float L=size*(.75f+.5f*h01(i,seed+9)),light=.80f+.5f*h01(i,seed+10)+.18f*d.y; spike(g,p-b*(L*.45f),p+b*(L*.45f),p+t*L,normalize(d+v3(0,.5f,0)),dim(col,light),dim(col,light*1.2f)); }
}
// blades from one point: fine grass when thin, an agave when broad and stiff
static void tuft(Geo&g,float3 c,int n,float len,float wide,float stiff,u8x4 col,int seed){
    for(int i=0;i<n;i++){ const float a=i*2.39996f+seed,u=(i+.5f)/n,el=1.5f-1.1f*u,L=len*(.75f+.4f*h01(seed+i,11)); const float3 d=v3(cosf(a),0,sinf(a)),r=v3(-d.z,0,d.x),m=c+(d*cosf(el)+v3(0,sinf(el),0))*(L*.6f),q=m+(d*cosf(el-stiff)+v3(0,sinf(el-stiff),0))*(L*.4f),nn=normalize(v3(0,1,0)-d*.4f); const u8x4 cc=dim(col,.82f+.36f*h01(seed,i));
        both(g,c-r*wide,c+r*wide,m-r*(wide*.65f),m+r*(wide*.65f),cc,{0,206,0,0}); spike(g,m-r*(wide*.65f),m+r*(wide*.65f),q,nn,cc,dim(cc,1.3f)); }
}
// one stretch of the planted strip; agave: which of the two kinds
static void flowerBed(Geo&g,int l,int agave){
    const u8x4 lawn={66,92,42,255},box_={62,96,40,255},sage={112,132,84,255},grass={132,148,76,255},palm={62,92,42,255},palmTip={128,152,70,255},blue={104,138,116,255};
    if(l==2){ blob(g,v3(0,.14f,0),1.15f,.36f,5,3,box_,3); for(int i=0;i<6;i++) frond(g,v3(0,.55f,0),i*1.05f,.7f,1.f,1.f,1,0,.4f,.9f,palm,palmTip,i); return; }
    blob(g,v3(0,0,0),1.18f,.17f,l?8:10,3,lawn,5);
    for(int i=0;i<(l?5:6);i++){ const float a=i*1.15f+.4f,q=.55f+.25f*h01(i,63),rx=.22f+.13f*h01(i,64); shrub(g,v3(cosf(a)*q,.17f,sinf(a)*q),rx,rx*(.85f+.4f*h01(i,65)),l?14:150,l?.17f:.075f,i%3==2?sage:box_,i*13+2,l?6:7,l?3:4); }
    for(int i=0;i<(l?5:9);i++){ const float a=i*.72f,q=.30f+.70f*h01(i,66); tuft(g,v3(cosf(a)*q,.10f,sinf(a)*q),l?4:24,.38f+.22f*h01(i,67),l?.035f:.008f,.9f,i%2?grass:dim(grass,.8f),i*7); }
    if(agave) tuft(g,v3(.08f,.16f,0),l?9:26,.85f,l?.09f:.065f,.25f,blue,4);
    else { tube(g,{v3(0,0,0),v3(.04f,.66f,0)},.11f,.085f,l?5:7,{116,94,68,255},{0,226,0,0}); for(int i=0;i<(l?10:15);i++){ const float u=(i+.5f)/(l?10:15); frond(g,v3(.04f,.66f,0),i*2.39996f,1.4f-1.5f*u,.8f+.5f*u,1.05f,l?2:3,l?4:11,l?.10f:.035f,.40f,palm,palmTip,i*3+1); } }
    static const u8x4 BLOOM[3]={{222,70,120,255},{244,184,52,255},{238,234,224,255}};
    if(l==0) for(int i=0;i<26;i++){ const float a=i*2.39996f,q=.25f+.85f*sqrtf(h01(i,68)); const float3 p=v3(cosf(a)*q,.30f+.12f*h01(i,69),sinf(a)*q); for(int k=0;k<3;k++){ const float b=k*2.094f+a; spike(g,p+v3(cosf(b+1.2f),0,sinf(b+1.2f))*.018f,p+v3(cosf(b-1.2f),0,sinf(b-1.2f))*.018f,p+v3(cosf(b)*.05f,.022f,sinf(b)*.05f),v3(0,1,0),BLOOM[(i/5)%3],BLOOM[(i/5)%3]); } }
}
// ---------------------------------------------------------------- the sea side of the Promenade
// the pavement between the seaside carriageway and the railing: no tarmac between there and the beach
static bool seaSide(const NiceMap&M,float x,float z){
    if(x<=-2100||x>=1000) return false; const float k=promKerb(x); if(z>k+2||z<k-30||M.tarmac(x,z)<=0) return false;
    for(float s=1;s<26&&z-s>k-30;s+=1) if(M.tarmac(x,z-s)<=0) return false;
    return true;
}
// where the seaward kerb of the seaside carriageway really runs; 1e9 when there is none
static float seaKerb(const NiceMap&M,float x){ const float k=promKerb(x); float z=k-7; if(M.tarmac(x,z)<=0) return 1e9f; for(;z<k+7;z+=.1f) if(M.tarmac(x,z)<=0) return z; return 1e9f; }
// a low blue hoop along the kerb: two posts and two bars, 1.5 m wide
static void hoop(Geo&g,int l){
    const u8x4 blue={38,104,178,255}; const int s=l==0?7:l==1?4:3;
    for(float k:{-.72f,.72f}) tube(g,{v3(k,-.1f,0),v3(k,.76f,0)},.036f,.032f,s,blue,DM);
    for(float y:{.73f,.46f}) tube(g,{v3(-.72f,y,0),v3(.72f,y,0)},.026f,.026f,s,blue,DM);
}
static void seaFurniture(const CityGrid&G,CityGeo&O){
    const NiceMap&M=*G.real; Grown h; for(int l=0;l<3;l++) hoop(h.lod[l],l); h.upto[0]=35; h.upto[1]=110; h.upto[2]=260;
    for(float x=-2090;x<990;){ const float a=seaKerb(M,x-.75f),b=seaKerb(M,x+.75f),step=3.2f;
        if(a<1e8f&&b<1e8f&&fabsf(b-a)<1.2f){ const float2 t=simd_normalize(simd_make_float2(1.5f,b-a)); const float z=(a+b)*.5f-.5f/t.x; if(M.clear(x,z,.3f)&&M.clear(x-.72f*t.x,z-.72f*t.y,.2f)&&M.clear(x+.72f*t.x,z+.72f*t.y,.2f)) h.at.push_back({simd_make_float4(x,G.elevation(x,z)+.15f,z,1),simd_make_float4(atan2f(-t.y,t.x),0,0,.5f)}); x+=step*t.x; }
        else x+=step; }
    printf("nice: %zu hoops along the sea\n",h.at.size()); O.grown.push_back(std::move(h));
}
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
    // the strip between the two carriageways: beds of clipped shrubs, fine grass, small palms, agaves and flowers
    Grown bed[2]; for(int k=0;k<2;k++){ for(int l=0;l<3;l++) flowerBed(bed[k].lod[l],l,k); bed[k].upto[0]=18; bed[k].upto[1]=60; bed[k].upto[2]=330; }
    int beds=0; for(float x=-2090;x<300;x+=1.7f){
        if(fmodf(x+4000.f,46.f)>27.f) continue; const float z0=promKerb(x); float z=z0-6; while(z<z0+8&&M.tarmac(x,z)>0) z+=.25f; while(z<z0+24&&M.tarmac(x,z)<=0) z+=.25f; const float a=z; while(z<a+12&&M.tarmac(x,z)>0) z+=.25f; const float w=z-a; if(w<2.2f||w>10.f) continue;
        for(int k=0,n=w>4.6f?2:1;k<n;k++){ const float zz=a+w*(k+.5f)/n,r=h01(beds,91); float size=std::min(1.15f,w/n*.42f)*(.8f+.3f*r); while(size>.45f&&!M.clear(x,zz,1.3f*size)) size-=.1f; beds++; if(size<=.45f) continue;          // the whole bed stands on the strip, never on the carriageway
            bed[beds%3==0].at.push_back({simd_make_float4(x,G.elevation(x,zz)+.12f,zz,size),simd_make_float4(r*6.28f,0,0,r)}); }
    }
    for(auto&b:bed) O.grown.push_back(std::move(b));
    seaFurniture(G,O); printf("nice: %zu stretches of railing, %d beds\n",M.rails.size(),beds);
}
// people out for a walk: on the Promenade by the railing, and in the streets closed to cars
static void strollers(const CityGrid& G,CityGeo& O){
    static const float3 SHIRT[7]={v3(.72f,.70f,.66f),v3(.10f,.22f,.44f),v3(.62f,.10f,.10f),v3(.78f,.56f,.16f),v3(.12f,.36f,.30f),v3(.70f,.34f,.42f),v3(.06f,.06f,.07f)};
    auto walk=[&](float2 at,float2 way,int seed){
        for(float k:{-10.f,-5.f,0.f,5.f,10.f}) for(float s:{-.9f,.9f}){ const float x=at.x+way.x*k-way.y*s,z=at.y+way.y*k+way.x*s; if(G.real->inHouse(x,z)||G.real->tarmac(x,z)<.5f) return; }
        const float2 a=at-way*9,b=at+way*9; const float ya=G.elevation(a.x,a.y),yb=G.elevation(b.x,b.y),ym=G.elevation(at.x,at.y); if(fabsf(ya-yb)>1.6f||fabsf((ya+yb)*.5f-ym)>.06f) return;
        const float3 axis=normalize(v3(way.x*18,yb-ya,way.y*18)); const float speed=1.05f+.45f*h01(seed,3),start=Stroll::lap*h01(seed,7); const bool crowd=oldTownAt(at.x,at.y); const int n=h01(seed,8)<(crowd?.75f:.35f)?2:1;          // more of them in the lanes of the old town
        for(int j=0;j<n;j++) O.walkers.push_back({v3(at.x,ym+.02f,at.y),axis,SHIRT[(seed+j*3)%7],speed,start+j*Stroll::half,(seed*7+j*5)%Stroll::styles});
    };
    int seed=1; for(size_t i=3;i+3<G.real->rails.size();i+=2,seed++){ const auto&r=G.real->rails[i]; const float2 d=simd_normalize(r.second-r.first),in=simd_make_float2(-d.y,d.x)*(d.x>0?1.f:-1.f); if(h01(seed,1)<.62f) walk(r.first+in*(2.4f+5.5f*h01(seed,2)),d,seed); }
    for(size_t k=0;k<G.edges.size();k++){ const auto&e=G.edges[k]; if(!e.pedestrian||e.len<24) continue; for(float s=12;s<e.len-11;s+=13,seed++){ float x,z,yaw; G.edgePose(int(k),s,1,(h01(seed,4)-.5f)*std::max(0.f,e.halfW*2-2.6f),x,z,yaw); walk(simd_make_float2(x,z),simd_make_float2(sinf(yaw),cosf(yaw)),seed); } }
    printf("nice: %zu people out for a walk\n",O.walkers.size());
}
// the lamps of the Promenade: a fluted post, two arms, three globes of frosted glass
static void globeLamp(Geo&P,int l){
    const u8x4 grey={188,194,200,255},glass={238,232,218,255}; const float H=8.2f; const int s=l?5:10; const u8x4 on={0,40,150,255};
    tube(P,{v3(0,-.25f,0),v3(0,.5f,0)},.27f,.24f,s,grey,DM); tube(P,{v3(0,.5f,0),v3(0,1.5f,0)},.17f,.12f,s,grey,DM); tube(P,{v3(0,1.5f,0),v3(0,H+.55f,0)},.085f,.06f,s,grey,DM);
    if(!l) for(float y:{1.5f,H-.7f}) lathe(P,v3(0,y,0),{simd_make_float2(.10f,0),simd_make_float2(.17f,.06f),simd_make_float2(.10f,.14f)},8,[&](int){ return grey; },DM);
    auto globe=[&](float3 c){ std::vector<float2> p; const int n=l?4:7; for(int i=0;i<=n;i++){ const float a=3.14159265f*i/n; p.push_back(simd_make_float2(std::max(.02f,.30f*sinf(a)),.30f-.30f*cosf(a))); } lathe(P,c-v3(0,.30f,0),p,l?6:12,[&](int){ return glass; },on); if(!l) lathe(P,c-v3(0,.42f,0),{simd_make_float2(.07f,0),simd_make_float2(.15f,.13f)},8,[&](int){ return grey; },DM); };
    for(float k:{-1.f,1.f}){ tube(P,{v3(0,H-.75f,0),v3(0,H-.55f,k*.42f),v3(0,H-.12f,k*.72f)},.04f,.032f,l?3:6,grey,DM); globe(v3(0,H+.25f,k*.72f)); } globe(v3(0,H+.95f,0));
}
// ---------------------------------------------------------------- palm trees: a slim rough trunk and a full round head of feathered fronds
// from nearby the scars of the old leaves: dark scales in a spiral, each standing off the trunk at its top edge; from further off a smooth dark trunk
static void palmTrunk(Geo&g,float H,int sides,int rings,bool scales){
    auto mid=[&](float y){ const float q=std::max(0.f,y)/H; return .34f*q*q; };
    auto round_=[&](float y){ const float q=std::clamp(y/H,0.f,1.f); return .285f-.055f*q+.10f*expf(-std::max(y,0.f)*2.2f)+.13f*std::max(0.f,1-fabsf(y-H+.2f)/.8f); };
    auto at=[&](float y,float a,float off){ const float r=round_(y)+off; return v3(mid(y)+r*cosf(a),y,r*sinf(a)); };
    auto put=[&](float3 p,float a,float up,u8x4 col){ const float3 n=normalize(v3(cosf(a),up,sinf(a))); Vtx v={}; v.p={p.x,p.y,p.z}; v.n={n.x,n.y,n.z}; v.col=col; v.mr={0,222,0,0}; g.v.push_back(v); return uint32_t(g.v.size()-1); };
    auto face=[&](uint32_t a,uint32_t b,uint32_t c,uint32_t d){ for(uint32_t k:{a,b,c,b,d,c}) g.i.push_back(k); };
    const u8x4 bark={76,60,47,255},crack={30,23,18,255},worn={100,82,64,255}; const float step=(H+.4f)/rings;
    for(int i=0;i<rings;i++){ const float y=-.4f+i*step,spin=scales?i*.5f:0;
        for(int k=0;k<sides;k++){ const float a=(k+spin)*6.2831853f/sides,b=a+6.2831853f/sides;
            if(!scales){ const u8x4 far_=dim(bark,.86f); face(put(at(y,a,0),a,0,far_),put(at(y,b,0),b,0,far_),put(at(y+step,a,0),a,0,far_),put(at(y+step,b,0),b,0,far_)); continue; }
            const float r=h01(i*sides+k,21),out_=.016f+.020f*r,m=(a+b)*.5f; const u8x4 low=dim(bark,.62f+.25f*r),high=dim(r>.8f?worn:bark,.95f+.35f*h01(i*sides+k,22)); const float top=y+step*(1.02f+.14f*r);
            const uint32_t A=put(at(y,a,-.006f),a,-.25f,low),B=put(at(y,b,-.006f),b,-.25f,low),M=put(at(y-step*.35f,m,.002f),m,-.25f,low),C=put(at(top,a+.02f,out_*.55f),a,-.1f,high),D=put(at(top,b-.02f,out_*.55f),b,-.1f,high),E=put(at(top+step*.10f,m,out_),m,-.1f,high);
            for(uint32_t q:{M,B,A, A,B,E, A,E,C, B,D,E}) g.i.push_back(q);
            const uint32_t F=put(at(top,a,-.02f),a,1.2f,crack),G=put(at(top,b,-.02f),b,1.2f,crack); for(uint32_t q:{C,E,F, E,G,F, E,D,G}) g.i.push_back(q); }          // the edge, and the dark gap behind it
    }
}
static void palmTree(Geo&g,int l){
    const float H=8.0f; palmTrunk(g,H,l==0?11:l==1?7:4,l==0?62:l==1?9:3,l==0);
    const float3 top=v3(.34f,H+.05f,0); const u8x4 deep={44,60,32,255},light={92,108,54,255},dry={132,104,62,255},straw={176,148,92,255};
    const int fronds=l==0?52:l==1?26:9;
    for(int k=0;k<fronds;k++){
        const float a=k*2.39996f,u=(k+.5f)/fronds,len=(3.25f+.8f*h01(k,19))*(u<.12f?.78f:1.f),el=1.45f-1.85f*powf(u,.85f),bend=.85f+.75f*u;
        const u8x4 col=dim(k%3?deep:u8x4{56,72,38,255},1.12f-.30f*u),tip=dim(light,1.10f-.22f*u);
        frond(g,top+v3(cosf(a),0,sinf(a))*.16f,a,el,bend,len,l==0?6:l==1?4:2,l==0?66:l==1?25:3,l==0?.085f:l==1?.23f:1.0f,l==0?.74f:l==1?.80f:1.15f,col,tip,k*17+3);
    }
    if(l==0) for(int k=0;k<9;k++) frond(g,top-v3(0,.35f,0),k*.698f+.3f,-.35f-.25f*h01(k,23),1.0f,2.2f+.7f*h01(k,24),5,22,.06f,.5f,dry,straw,k*29+7);
    // dates hang under the crown, on orange stalks
    if(l<2) for(int k=0;k<5;k++){ const float a=k*1.2566f+.5f; const float3 o=v3(cosf(a),0,sinf(a)),b=top+o*.25f-v3(0,.15f,0),e=top+o*(.95f+.2f*h01(k,31))-v3(0,.55f+.3f*h01(k,32),0); const u8x4 stalk={196,118,38,255},date={184,96,30,255},m={0,170,0,0};
        tube(g,{b,(b+e)*.5f+v3(0,.16f,0),e},.022f,.016f,3,stalk,m); for(int j=0;j<(l?4:12);j++){ const float q=j*2.4f; const float3 t=e+v3(cosf(q)*.17f*h01(k*17+j,33),-.25f-.42f*h01(k*17+j,34),sinf(q)*.17f*h01(k*17+j,35)); tube(g,{e,(e+t)*.5f+v3(cosf(q),0,sinf(q))*.05f,t},l?.05f:.022f,l?.05f:.032f,l?3:4,date,m); } }
}
// ---------------------------------------------------------------- Le Negresco: white walls, pink mansard roof, the dome on the corner of the Rue de Rivoli
static bool isNegresco(const NiceMap::House& h){ return fabsf(h.c.x+640.2f)<5&&fabsf(h.c.y+480.6f)<5; }
// one side of the palace: arches on a white ground floor, pilasters between the bays, balconies with iron rails
static void negrescoFront(Geo&P,float3 a,float3 b,float base,float top,const Spec&s,int bays){
    const float3 d=b-a; const float w=length(v3(d.x,0,d.z)); if(w<1.9f) return; const float3 t=v3(d.x/w,0,d.z/w),n=v3(t.z,0,-t.x),up=v3(0,1,0),c=v3((a.x+b.x)*.5f,base,(a.z+b.z)*.5f); const float bay=w/std::max(1,bays);
    const u8x4 white={250,246,234,255},cream={240,232,214,255},glass={38,50,62,255},iron={36,40,44,255},rough={0,190,0,0};
    ledge(P,c+n*.04f+up*(s.gh*.5f-.15f),t,n,w,s.gh-.1f,.08f,cream,rough); ledge(P,c+n*.16f+up*(s.gh-.12f),t,n,w+.2f,.34f,.5f,white,rough);
    for(int i=0;i<bays;i++){                                                             // an arched opening to every bay
        const float r=std::min(1.15f,bay*.33f),spring=std::min(2.9f,s.gh-r-.65f); const float3 o=c+t*((i+.5f)*bay-w*.5f)+n*.11f,m=o+up*spring;
        quad(P,o-t*r,o+t*r,m-t*r,m+t*r,glass,{20,25,0,0});
        float3 last=m+t*r; for(int k=1;k<=8;k++){ const float q=k*.3926991f; const float3 p=m+t*(r*cosf(q))+up*(r*sinf(q)); quad(P,m,m,last,p,glass,{20,25,0,0}); tube(P,{last+n*.05f,p+n*.05f},.11f,.11f,4,white,rough); last=p; }
        for(float k:{-1.f,1.f}) ledge(P,o+t*(k*(r+.07f))+up*(spring*.5f)+n*.03f,t,n,.16f,spring,.14f,white,rough);
        ledge(P,o+up*spring+n*.03f,t,n,2*r,.08f,.08f,white,rough); ledge(P,o+up*(spring*.5f),t,n,.07f,spring,.06f,white,rough); ledge(P,m+up*(r+.08f)+n*.08f,t,n,.28f,.42f,.18f,white,rough);
    }
    for(int i=0;i<=bays;i++){                                                           // pilasters with their capitals
        const float3 o=c+t*(std::clamp(i*bay,.22f,w-.22f)-w*.5f)+n*.10f; const float h=top-base-s.gh-.4f;
        ledge(P,o+up*(s.gh+h*.5f),t,n,.34f,h,.18f,white,rough); ledge(P,o+up*(s.gh+h-.1f)+n*.06f,t,n,.56f,.34f,.22f,white,rough);
    }
    for(int f=0;f<s.nf;f++) for(int i=0;i<bays;i++){
        const float sill=s.gh+(f+s.sill)*s.fh,height=s.fh*s.wh; if(base+sill+height>top-.2f) break; const float win=bay*s.ww; const float3 o=c+t*((i+.5f)*bay-w*.5f)+up*sill;
        ledge(P,o+up*(height+.17f)+n*.10f,t,n,win+.36f,.17f,.22f,white,rough);                                             // a hood over every window
        if(f==1) continue; const float wide=std::min(bay-.40f,win+.75f);
        ledge(P,o+n*.34f-up*.10f,t,n,wide,.14f,.70f,white,rough); const float3 r=o+n*.65f; ledge(P,r+up*.92f,t,n,wide,.08f,.07f,iron,DM);
        const int bars=std::max(3,int(wide/.22f)); for(int j=0;j<=bars;j++){ const float3 q=r+t*((wide-.04f)*(float(j)/bars-.5f)); quad(P,q-t*.018f,q+t*.018f,q-t*.018f+up*.92f,q+t*.018f+up*.92f,iron,DM); }
    }
}
// the letters of the name, drawn with straight strokes in a box 2 wide and 4 high: x0 y0 x1 y1
static const char* strokes(char ch){
    switch(ch){
        case 'L': return "0400 0020";
        case 'E': return "0400 0020 0212 0424";
        case 'N': return "0004 0420 2024";
        case 'G': return "2314 1403 0301 0110 1021 2122 2212";
        case 'R': return "0004 0414 1423 2312 1202 1220";
        case 'S': return "2314 1403 0312 1221 2110 1001";
        case 'C': return "2314 1403 0301 0110 1021";
        case 'O': return "1403 0301 0110 1021 2123 2314";
    }
    return "";
}
// "LE NEGRESCO" standing on the cornice, round the dome, towards the sea
static void negrescoName(Geo&P,float3 c,float R){
    const char*name="LE NEGRESCO"; const float wide=.98f,high=2.2f,gap=.38f,space=.55f,mid=-1.95f; float len=-gap; for(const char*p=name;*p;p++) len+=*p==' '?space:wide+gap;
    auto at=[&](float u,float v,float out_){ const float a=mid+(u-len*.5f)/R; return c+v3(cosf(a)*(R+out_),v,sinf(a)*(R+out_)); };
    float u=0; for(const char*p=name;*p;p++){ if(*p==' '){ u+=space; continue; }
        for(const char*q=strokes(*p);q[0];q+=q[4]?5:4){ const float x0=u+(q[0]-'0')*wide*.5f,y0=(q[1]-'0')*high*.25f,x1=u+(q[2]-'0')*wide*.5f,y1=(q[3]-'0')*high*.25f;
            tube(P,{at(x0,y0,-.16f),at((x0+x1)*.5f,(y0+y1)*.5f,-.16f),at(x1,y1,-.16f)},.21f,.21f,4,{92,58,30,255},{0,120,0,0});
            tube(P,{at(x0,y0,.06f),at((x0+x1)*.5f,(y0+y1)*.5f,.06f),at(x1,y1,.06f)},.14f,.14f,5,{255,206,88,255},{90,70,70,255}); }
        for(float k:{.25f,.75f}) tube(P,{at(u+k*wide,-.5f,-.3f),at(u+k*wide,high*.5f,-.2f)},.04f,.04f,3,{60,50,40,255},DM);
        u+=wide+gap; }
}
static void negrescoRoof(const NiceMap& M,const NiceMap::House& h,CityGeo& O,float eaves){
    Geo&P=O.bPlain[size_t(farBlock(h.c))]; const u8x4 pink={204,132,128,255},pale={222,156,148,255},white={244,238,224,255},green={96,176,152,255},gold={255,206,104,255},tile={0,150,0,0},plaster={0,190,0,0}; const int n=h.sides; const float3 up=v3(0,1,0); const float rise=h.top-eaves+1.2f,in=2.4f;
    std::vector<float3> ring(n),top(n); auto normalOf=[&](int i){ const auto&w=M.sides[size_t(h.side0+(i+n)%n)]; const float2 d=simd_normalize(w.b-w.a); return v3(d.y,0,-d.x); };
    for(int i=0;i<n;i++){ const auto&w=M.sides[size_t(h.side0+i)]; const float3 a=normalOf(i-1),b=normalOf(i),m=normalize(a+b+v3(1e-4f,0,0)); ring[size_t(i)]=v3(w.a.x,eaves,w.a.y); top[size_t(i)]=ring[size_t(i)]-m*(in/std::max(.55f,dot(m,b)))+up*rise; }
    for(int i=0;i<n;i++){ const int j=(i+1)%n; const float3 a=ring[size_t(i)],b=ring[size_t(j)],nn=normalOf(i); const float w=length(b-a); const float3 t=(b-a)/std::max(w,1e-3f);
        both(P,a,b,top[size_t(i)],top[size_t(j)],i&1?pink:dim(pink,.97f),tile); ledge(P,(a+b)*.5f+nn*.25f,t,nn,w+.3f,.5f,.8f,white,plaster); ledge(P,(a+b)*.5f+nn*.16f-up*4.1f,t,nn,w+.2f,.3f,.5f,white,plaster);
        if(w>6){ const int d=int(w/3.6f); const float yw=yawOf(t); for(int k=0;k<d;k++){ const float3 c=a+(b-a)*((k+.5f)/d)-nn*.75f; box(P,c+up*1.55f,v3(1.5f,2.5f,1.5f),yw,white,plaster); box(P,c+up*1.5f+nn*.77f,v3(.95f,1.75f,.05f),yw,{34,42,52,255},{0,20,0,0}); box(P,c+up*2.95f+nn*.1f,v3(1.8f,.35f,1.7f),yw,green,tile); } } }
    for(int i=0;i<n;i++) tube(P,{top[size_t(i)]+up*.05f,top[size_t((i+1)%n)]+up*.05f},.22f,.22f,5,green,tile);          // the green ridge
    for(size_t k=0;k+2<h.tri.size();k+=3){ float3 v[3]; for(int j=0;j<3;j++){ const float2 q=h.roof[h.tri[k+size_t(j)]]; int best=0; float far=1e9f; for(int i=0;i<n;i++){ const float e=simd_distance(q,simd_make_float2(ring[size_t(i)].x,ring[size_t(i)].z)); if(e<far){ far=e; best=i; } } v[j]=top[size_t(best)]; } both(P,v[0],v[1],v[2],v[2],{170,160,150,255},{0,210,0,0}); }
    // the round tower and its dome
    const float3 c=v3(-616.2f,eaves,-495.2f); const float R=7.7f,D=rise+1.f,up_=D-3.6f+1.3f;   // the drum clears the mansard, so the whole dome shows above the roofs
    lathe(P,c,{simd_make_float2(R,-.4f),simd_make_float2(R,D-.7f),simd_make_float2(R+.5f,D-.55f),simd_make_float2(R+.5f,D-.1f),simd_make_float2(R-.1f,D)},36,[&](int){ return white; },plaster);
    std::vector<float2> d; for(int i=0;i<=11;i++){ const float a=1.5f*i/11; d.push_back(simd_make_float2(R*.98f*powf(cosf(a),.72f),D+10.5f*sinf(a))); } lathe(P,c,d,36,[&](int i){ return i%3==0?pale:pink; },tile);
    for(int k=0;k<8;k++){ const float a=k*.7853982f+.39f; const float3 o=v3(cosf(a),0,sinf(a)); box(P,c+o*(R*.93f)+up*(D+2.5f),v3(1.5f,2.1f,1.0f),yawOf(v3(-o.z,0,o.x)),green,tile); box(P,c+o*(R*.93f+.52f)+up*(D+2.4f),v3(.9f,1.3f,.06f),yawOf(v3(-o.z,0,o.x)),{34,42,52,255},{0,20,0,0}); }
    lathe(P,c+up*up_,{simd_make_float2(1.9f,12.6f),simd_make_float2(2.0f,13.0f),simd_make_float2(1.35f,13.2f),simd_make_float2(1.25f,14.8f),simd_make_float2(1.7f,15.0f),simd_make_float2(1.1f,16.0f),simd_make_float2(.25f,17.1f),simd_make_float2(.05f,18.4f)},16,[&](int){ return green; },tile);
    tube(P,{c+up*(18.f+up_),c+up*(24.f+up_)},.06f,.04f,5,{230,230,230,255},DM); { const u8x4 F[3]={{30,62,150,255},{240,240,240,255},{206,34,44,255}}; for(int k=0;k<3;k++){ const float3 a=c+up*(22.4f+up_)+v3(k*.9f,0,k*.25f),b=a+v3(.9f,0,.25f); both(P,a,b,a+up*1.5f,b+up*1.5f,F[k],{0,210,0,0}); } }
    for(int k=0;k<40;k++){ const float a=k*.15708f; lathe(P,c+v3(cosf(a)*(R+.55f),D-.1f,sinf(a)*(R+.55f)),{simd_make_float2(.02f,0),simd_make_float2(.13f,.13f),simd_make_float2(.02f,.26f)},5,[&](int){ return gold; },{0,40,90,255}); }          // the string of bulbs under the dome
    // the name, and warm light on the sea front
    negrescoName(O.bPlain[size_t(farBlock(h.c))],c+up*(D+.6f),R+.9f);
    { const float3 a=ring[19],b=ring[20],nn=normalOf(19); const float3 q=(a+b)*.5f+nn*.75f+up*1.45f; O.lamps.push_back({make_float4(q+nn*4.f-up*3.f,24),make_float4(v3(1,.45f,.38f)*420,0),make_float4(0,1,0,-1)}); }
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
