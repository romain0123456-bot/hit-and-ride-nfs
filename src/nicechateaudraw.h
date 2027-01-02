// What one sees on top of the Colline du Château, and what it sees: included by nicecity.h, inside namespace nicetown.
#pragma once
#include "nicechateau.h"

// a lamp seen from across the bay: a small glowing stone. mesh_vs (metal 77 on a lamp) shrinks it to nothing by day and from nearby, where the lamp itself is there to see:
// for that every corner knows the way from the middle (its normal) and how far that is (uv.x)
static void spark(Geo&g,float3 c,float r,u8x4 col,uint8_t glow){
    const u8x4 mr={77,60,glow,255}; const size_t from=g.v.size(); const float3 U=v3(0,r,0),E=v3(r,0,0),N=v3(0,0,r); const float3 ring[4]={c+E,c+N,c-E,c-N};
    for(int i=0;i<4;i++){ const float3 a=ring[i],b=ring[(i+1)&3]; quad(g,a,b,c+U,c+U,col,mr); quad(g,b,a,c-U,c-U,col,mr); }
    for(size_t i=from;i<g.v.size();i++){ Vtx&v=g.v[i]; const float3 n=(v3(v.p.x,v.p.y,v.p.z)-c)/r; v.n={n.x,n.y,n.z}; v.uv={r,0}; }
}
static void hillTop(const CityGrid& G,CityGeo& O){
    using namespace chateau;
    // (a roughness of 206 would do for stone, but the light shader takes that number for a leaf and lets the sun through it)
    const u8x4 stone={192,187,178,255},pale={213,210,204,255},dark={150,134,110,255},terra={176,108,78,255},rough={0,204,0,0},smooth={0,130,0,0};
    const float3 up=v3(0,1,0); auto at=[&](float2 p,float y){ return v3(p.x,y,p.y); };
    // the paving: a compass rose of stone over the tarmac, its long point towards the sunset
    const float y=H+.03f; const float3 c=v3(X,y+.004f,Z); Geo&P=O.bPlain[size_t(nearBlock(simd_make_float2(X,Z)))],&F=O.bPlain[size_t(farBlock(simd_make_float2(X,Z)))];
    for(int i=0;i<48;i++){ const float a=i*7.5f,b=a+7.5f; const u8x4 col=(i&1)?stone:pale; quad(P,at(rim(a,7.6f),y),at(rim(b,7.6f),y),at(rim(a,10.4f),y),at(rim(b,10.4f),y),col,smooth); quad(P,at(rim(a,10.4f),y),at(rim(b,10.4f),y),at(rim(a,10.9f),y),at(rim(b,10.9f),y),terra,smooth); }
    for(int i=0;i<8;i++){ const float a=237.f+i*45.f; const float len=i==0?9.4f:(i&1)?4.2f:6.8f; quad(P,c,at(rim(a-14.f,1.6f),y+.006f),at(rim(a+14.f,1.6f),y+.006f),at(rim(a,len),y+.006f),(i&1)?dark:i?pale:terra,smooth); }
    // the balustrade of white stone all around, open where the road comes in: a rail over turned balusters, with a pier every fifteen degrees
    for(int i=0;i<120;i++){
        const float a=i*3.f,b=a+3.f; if(gate(a+1.5f)) continue; const float3 p=at(rim(a),H+.12f),q=at(rim(b),H+.12f),m=(p+q)*.5f; const float len=length(q-p),yw=yawOf((q-p)/len);
        box(F,m+up*1.03f,v3(len+.02f,.11f,.34f),yw,pale,rough); box(P,m+up*.945f,v3(len+.02f,.06f,.24f),yw,stone,rough); box(F,m+up*.10f,v3(len+.02f,.20f,.36f),yw,stone,rough);
        for(int k=0;k<4;k++){ const float3 s=p+(q-p)*((k+.5f)/4); if(i%5==0&&k==0) continue; tube(P,{s+up*.19f,s+up*.30f},.062f,.062f,8,pale,rough); tube(P,{s+up*.30f,s+up*.46f},.050f,.088f,8,pale,rough); tube(P,{s+up*.46f,s+up*.80f},.088f,.042f,8,pale,rough); tube(P,{s+up*.80f,s+up*.92f},.062f,.062f,8,pale,rough); }
        for(const float3 e:{p,q}) if(e.x==p.x&&e.z==p.z?i%5==0:gate(b+1.5f)){ box(F,e+up*.58f,v3(.40f,1.16f,.40f),yw,stone,rough); box(F,e+up*1.19f,v3(.50f,.09f,.50f),yw,pale,rough); }          // and one at each end, by the road
    }
    // the rock below it is walled up, as the old fortress was
    for(int i=0;i<72;i++){
        const float a=i*5.f,b=a+5.f; if(gate(a+2.5f)) continue; const float2 p=rim(a,RIM+1.1f),q=rim(b,RIM+1.1f),o=rim(a,RIM+6.f),r=rim(b,RIM+6.f);
        // where the grass comes up to the terrace there is no wall to cap: only the foot of the balustrade, down into the ground
        if(std::max(G.elevation(p.x,p.y),G.elevation(q.x,q.y))>H-.8f){ const float2 u=rim(a,RIM+.17f),w=rim(b,RIM+.17f); quad(F,at(u,std::min(H-.3f,G.elevation(p.x,p.y)-.7f)),at(w,std::min(H-.3f,G.elevation(q.x,q.y)-.7f)),at(u,H+.16f),at(w,H+.16f),stone,rough); continue; }
        const float yp=std::min(H-3.f,G.elevation(o.x,o.y)-1.f),yq=std::min(H-3.f,G.elevation(r.x,r.y)-1.f);
        quad(F,at(p,std::max(yp,H-15.f)),at(q,std::max(yq,H-15.f)),at(p,H+.12f),at(q,H+.12f),(i&1)?dim(stone,.82f):dim(stone,.74f),rough);
        quad(F,at(rim(a),H+.13f),at(rim(b),H+.13f),at(p,H+.12f),at(q,H+.12f),stone,rough);
    }
    // lamps with three globes, benches that face the sea, and a table that names what one sees
    for(float a:{20.f,65.f,145.f,190.f,335.f}){ const float3 p=at(rim(a,RIM-1.6f),H+.12f); Grown post; for(int l=0;l<3;l++){ globeLamp(post.lod[l],l); post.upto[l]=l==0?40.f:l==1?110.f:600.f; } post.at.push_back({simd_make_float4(p.x,p.y,p.z,.52f),simd_make_float4(a*.01745f,0,0,.5f)}); O.grown.push_back(std::move(post)); O.lamps.push_back({make_float4(p+up*4.4f,17),make_float4(v3(1,.76f,.48f)*150,0),make_float4(0,-1,0,-1)}); }
    for(float a:{214.f,262.f,286.f}){ const float3 p=at(rim(a,RIM-2.6f),H+.12f),out=normalize(p-v3(X,p.y,Z)),along=v3(out.z,0,-out.x); const float yw=yawOf(along);
        box(P,p+up*.46f,v3(2.0f,.09f,.52f),yw,{112,78,50,255},rough); box(P,p+up*.84f-out*.27f,v3(2.0f,.42f,.07f),yw,{112,78,50,255},rough); for(float s:{-.82f,.82f}) box(P,p+along*s+up*.22f,v3(.09f,.44f,.46f),yw,{44,50,56,255},SM); }
    { const float3 p=at(rim(240.f,RIM-1.5f),H+.12f); const float yw=yawOf(normalize(p-v3(X,p.y,Z))); box(P,p+up*.5f,v3(.4f,1.0f,.5f),yw,stone,rough); box(P,p+up*1.06f,v3(.8f,.10f,1.5f),yw,{84,122,150,255},smooth); }
    // palms at the back of the terrace
    { Grown palms; for(int l=0;l<3;l++){ palmTree(palms.lod[l],l); } palms.upto[0]=70; palms.upto[1]=220; palms.upto[2]=900;
        int k=0; for(float a:{2.f,48.f,160.f,322.f}){ const float2 p=rim(a,RIM-3.2f); palms.at.push_back({simd_make_float4(p.x,H+.1f,p.y,.78f+.08f*(k&1)),simd_make_float4(k*1.7f,0,0,.4f)}); k++; O.lamps.push_back({make_float4(v3(p.x,H+4.6f,p.y),9),make_float4(v3(.22f,1.f,.55f)*70,0),make_float4(0,1,0,-1)}); }
        O.grown.push_back(std::move(palms)); }
    // the Tour Bellanda at the south-west foot: its crown of merlons and the floodlights under it
    for(const auto& h:G.real->houses){
        if(hypotf(h.c.x-1088.f,h.c.y+525.f)>9.f) continue; Geo&T=O.bPlain[size_t(farBlock(h.c))]; const float top=h.top+h.rise;
        for(int i=0;i<h.sides;i++){ const auto&w=G.real->sides[size_t(h.side0+i)]; const float len=simd_distance(w.a,w.b); const int n=std::max(1,int(len/1.7f)); const float3 a=v3(w.a.x,top,w.a.y),b=v3(w.b.x,top,w.b.y); const float yw=yawOf(normalize(b-a+v3(1e-4f,0,0)));
            for(int k=0;k<n;k++){ const float3 p=a+(b-a)*((k+.5f)/n); box(T,p+up*.65f,v3(len/n*.55f,1.3f,.5f),yw,pale,rough); } box(T,(a+b)*.5f-up*.25f,v3(len+.2f,.45f,.75f),yw,stone,rough); }
        for(int k=0;k<8;k++){ const float a=k*.7853982f; const float3 p=v3(h.c.x+cosf(a)*9.5f,h.top-6.f,h.c.y+sinf(a)*9.5f); O.lamps.push_back({make_float4(p,11),make_float4(v3(1.f,.66f,.32f)*120,0),make_float4(0,1,0,-1)}); }
    }
    // the town and the bay as seen from here: every street lamp to the west shows as a point of light, however far
    const size_t n=O.lamps.size(); int sparks=0;
    for(size_t i=0;i<n;i++){
        const auto&l=O.lamps[i]; const float3 p=v3(l.posR.x,l.posR.y,l.posR.z); const float power=std::max({l.col.x,l.col.y,l.col.z});
        if(power<200||p.x>X-60||hypotf(p.x-X,p.z-Z)>3600||p.y<3) continue; const float q=255.f/power;
        spark(O.bPlain[size_t(farBlock(simd_make_float2(p.x,p.z)))],p+up*.22f,.24f+.00075f*hypotf(p.x-X,p.z-Z),{uint8_t(l.col.x*q),uint8_t(l.col.y*q),uint8_t(l.col.z*q),255},255); sparks++;
    }
    float run=0;                                                         // and the necklace of the Promenade along the water
    for(const auto&r:G.real->rails){ run+=simd_distance(r.first,r.second); if(run<17||r.first.x>X-60) continue; run=0; const float3 p=v3(r.first.x,G.real->height(r.first.x,r.first.y)+7.2f,r.first.y+2.5f);
        spark(O.bPlain[size_t(farBlock(r.first))],p,.20f+.0006f*hypotf(p.x-X,p.z-Z),{255,214,160,255},255); sparks++; }
    printf("nice: the hill top, %d lamps in view across the bay\n",sparks);
}
