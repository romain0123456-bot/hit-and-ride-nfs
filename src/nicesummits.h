// What stands on the three heights of missions 18 to 20 (see niceheights.h): the fort of Mont Alban above the roadstead, the Roman arena, the monastery and
// the palaces of Cimiez, the domes of the Observatory. Footprints from IGN, shapes ours. Included by nicecity.h, inside namespace nicetown.
#pragma once

namespace summits {
using namespace mon;
static const u8x4 RUBBLE={0,222,0,156},ROUGH={0,222,0,0};
static void light(CityGeo&O,float3 p,float reach,float3 col,float power){ O.lamps.push_back({make_float4(p,reach),make_float4(col*power,0),make_float4(0,1,0,-1)}); }

// ---------------------------------------------------------------- the fort: a star of four bastions, each with a watch turret under a cap of glazed tiles
static void fort(const CityGrid&G,CityGeo&O){
    const NiceMap&M=*G.real; const auto*h=houseAt(M,2752.69f,259.45f); if(!h){ printf("nice: the fort is missing\n"); return; }
    const float base=219.2f,H=13.6f; const float3 up=v3(0,1,0); Pen P(O,h->c,base); const u8x4 stone={204,184,150,255},pale={226,210,178,255},dark={44,40,36,255},green={58,128,104,255},ochre={214,160,62,255};
    shell(P.F,M,*h,base-9,base+H,base,stone,RUBBLE,{150,142,122,255}); ring(P.F,M,*h,base,H-3.1f,.42f,.34f,pale,6);          // the cordon under the parapet
    for(int i=0;i<h->sides;i++){ const auto&w=M.sides[size_t(h->side0+i)]; const Face f(w.a,w.b,base); if(f.len<2.5f) continue;
        for(int k=0,n=std::max(1,int(f.len/4.6f));k<n;k++){ const float a=f.len*k/n,b=f.len*(k+1)/n,gap=n>1?.55f:.05f; slab(P.F,f,a+(k?gap:0),b-(k+1<n?gap:0),H-.05f,H+1.35f,1.5f,stone,RUBBLE,-1.5f); }          // the parapet, open where a gun looked out
        if(f.len>11&&f.n.z<-.9f&&fabsf((w.a.x+w.b.x)*.5f-2750)<4){                     // the gate in the curtain which looks to the sea
            const float u=f.len*.5f; slab(P.F,f,u-2.5f,u+2.5f,-1,6.2f,.5f,pale,STONE(8)); arch(P.D,f,u,.1f,2.5f,4.2f,.52f,dark,{0,160,0,0}); archRing(P.D,f,u,3.05f,1.3f,.42f,.56f,stone,STONE(10)); slab(P.D,f,u-.8f,u+.8f,4.9f,6.0f,.72f,pale,STONE(12)); light(O,f.P(u,3.f,3.f),15,v3(1.f,.66f,.36f),150); }
        else if(f.len>9) for(int k=0;k<2;k++) slab(P.D,f,f.len*(.3f+.4f*k)-.12f,f.len*(.3f+.4f*k)+.12f,5.2f,6.9f,.06f,dark,MATT); }
    for(float2 tip:{simd_make_float2(2777.1f,276.8f),simd_make_float2(2737.3f,284.7f),simd_make_float2(2728.6f,243.f),simd_make_float2(2767.9f,234.5f)}){
        const float2 out=simd_normalize(tip-h->c); const float3 c=v3(tip.x+out.x*.15f,base,tip.y+out.y*.15f); const float a=atan2f(out.x,out.y);
        lathe(P.F,c+up*(H-5.2f),{simd_make_float2(.05f,0),simd_make_float2(.7f,1.2f),simd_make_float2(1.05f,2.3f),simd_make_float2(1.65f,3.4f),simd_make_float2(1.85f,3.6f),simd_make_float2(1.85f,4.f)},12,[&](int){ return pale; },STONE(8));
        drum(P.F,c+up*(H-1.2f),1.62f,3.3f,8,a/TAU*8,stone,8,[&](const Face&f,int){ slab(P.D,f,f.len*.5f-.1f,f.len*.5f+.1f,1.35f,2.45f,.05f,dark,MATT); });
        lathe(P.F,c+up*(H+2.1f),{simd_make_float2(1.9f,0),simd_make_float2(1.9f,.25f),simd_make_float2(1.62f,.32f)},12,[&](int){ return pale; },STONE(10)); dome(P.F,c+up*(H+2.35f),1.62f,1.9f,12,green,ochre,TILE); tube(P.D,{c+up*(H+4.1f),c+up*(H+5.1f)},.14f,.03f,6,pale,STONE(10));
        light(O,c+v3(out.x*6,1.5f,out.y*6),17,v3(1.f,.64f,.34f),170); }
    const float3 c=v3(h->c.x,base+H,h->c.y); box(P.F,c+up*1.5f,v3(13,3,13),.21f,pale,STONE(8)); box(P.F,c+up*3.1f,v3(13.8f,.3f,13.8f),.21f,stone,STONE(8)); tube(P.D,{c+up*3,c+up*12.5f},.09f,.05f,6,{230,230,226,255},MATT);
    for(int k=0;k<6;k++){ auto at=[&](int i,float y){ return c+v3(.1f+i*.55f,y+.10f*sinf(i*1.1f),.16f*sinf(i*1.3f)); }; both(P.D,at(k,10.2f),at(k+1,10.2f),at(k,12.2f),at(k+1,12.2f),k<2?u8x4{34,92,190,255}:k<4?u8x4{240,240,236,255}:u8x4{206,40,44,255},MATT); }
}

// ---------------------------------------------------------------- the Observatory: Garnier's square house of white stone, and on it the great white dome, open on the sky over the town
static void openDome(Geo&F,Geo&D,float3 c,float r,float slit,float way){           // way = where the slit looks
    const u8x4 a={236,238,236,255},b={222,226,226,255}; lathe(F,c-v3(0,1.1f,0),{simd_make_float2(r+.35f,0),simd_make_float2(r+.5f,.35f),simd_make_float2(r+.5f,.9f),simd_make_float2(r,1.1f)},40,[&](int){ return b; },STONE(16)); dome(F,c,r,r*.98f,40,a,b,{0,205,8,159});          // painted metal, and lit by projectors
    const float3 f=v3(sinf(way),0,cosf(way)),s=v3(f.z,0,-f.x); const int K=14; auto at=[&](int i,float side,float lift){ const float q=.20f+1.62f*i/K; const float w=sqrtf(std::max(0.f,r*r-slit*slit*side*side)); return c+f*(cosf(q)*(w+lift))+v3(0,sinf(q)*(w+lift)*.98f,0)+s*(side*slit); };
    for(int i=0;i<K;i++){ quad(F,at(i,1,.07f),at(i+1,1,.07f),at(i,-1,.07f),at(i+1,-1,.07f),{255,206,132,255},GLOW(26)); for(float e:{-1.f,1.f}){ const float o=e*.14f; both(F,at(i,e-o,.30f),at(i+1,e-o,.30f),at(i,e+o,.30f),at(i+1,e+o,.30f),b,DIAL(10)); } }
    (void)D;
}
static void observatory(const CityGrid&G,CityGeo&O){
    const NiceMap&M=*G.real; const float3 up=v3(0,1,0); const u8x4 white={240,234,218,255},trim={250,246,234,255},gold={255,206,96,255};
    if(const auto*h=houseAt(M,2664.99f,3158.43f)){ const float base=369.2f,H=9.4f; Pen P(O,h->c,base); shell(P.F,M,*h,base-12,base+H,base,white,STONE(13),{214,210,198,255}); ring(P.F,M,*h,base,-.2f,1.1f,.4f,trim,10); ring(P.F,M,*h,base,H-1.5f,.5f,.45f,trim,16); ring(P.F,M,*h,base,H-.35f,.7f,.9f,trim,18);
        for(int i=0;i<h->sides;i++){ const auto&w=M.sides[size_t(h->side0+i)]; const Face f(w.a,w.b,base); if(f.len<20) continue; const bool door=f.n.z<-.7f;
            for(float u:{1.2f,f.len-1.2f}) slab(P.F,f,u-1.2f,u+1.2f,0,H-1.4f,.55f,white,STONE(15)); for(int k=0;k<6;k++) if(!door||k<1||k>4){ const float u=f.len*(k+.5f)/6; window(P.D,f,u,2.f,1.7f,4.6f,.08f,trim,WARM,20); }
            if(door){ const float u=f.len*.5f; slab(P.F,f,u-6.2f,u+6.2f,-3,H+1.2f,1.5f,white,STONE(16)); slab(P.F,f,u-6.9f,u+6.9f,H+1.2f,H+2.2f,2.1f,trim,STONE(20)); arch(P.D,f,u,.2f,3.6f,6.f,1.56f,{92,60,36,255},GLOW(30)); archRing(P.D,f,u,4.4f,1.85f,.6f,1.6f,trim,STONE(22));          // the door, its two pairs of columns, and the sun over it
                for(float k:{-4.9f,-3.3f,3.3f,4.9f}) column(P.F,f.P(u+k,0,2.3f),7.4f,.46f,trim,STONE(18),12); slab(P.F,f,u-5.8f,u+5.8f,7.4f,8.5f,2.9f,trim,STONE(20)); slab(P.F,f,u-6.6f,u+6.6f,-3.f,.05f,3.9f,white,STONE(10));
                const float3 s=f.P(u,H-.05f,1.45f); tube(P.D,{s,s+f.n*.2f,s+f.n*.3f},.8f,.02f,20,gold,GILT);
                light(O,f.P(u,3.f,7.f),22,v3(1.f,.74f,.46f),260); } }
        const float3 c=v3(h->c.x,base+H,h->c.y); drum(P.F,c,12.1f,2.2f,40,0,white,16,nullptr); openDome(P.F,P.D,c+up*2.6f,12.f,1.5f,3.55f); } else printf("nice: the dome is missing\n");
    for(int k=0;k<2;k++){ const auto*h=k?houseAt(M,2732.6f,2975.21f):houseAt(M,2770.48f,2852.93f); if(!h) continue; const float base=h->lo+(k?.6f:.4f),H=k?7.2f:5.4f; Pen P(O,h->c,base); const float3 c=k?v3(2732.3f,base+H,2975.6f):v3(2768.1f,base+H,2852.9f); const float r=k?3.5f:6.5f;          // the two smaller ones by the road
        shell(P.F,M,*h,base-5,base+H,base,white,STONE(12),{214,210,198,255}); ring(P.F,M,*h,base,H-.5f,.55f,.4f,trim,16); for(int i=0;i<h->sides;i++){ const auto&w=M.sides[size_t(h->side0+i)]; const Face f(w.a,w.b,base); if(f.len>1.9f&&!(i&1)) window(P.D,f,f.len*.5f,1.5f,std::min(1.2f,f.len*.5f),2.7f,.08f,trim,WARM,22); } openDome(P.F,P.D,c+up*1.1f,r,k?.5f:.8f,3.7f); light(O,c+v3(-r-3,1,-3),14,v3(1.f,.74f,.46f),140); }
}

// ---------------------------------------------------------------- the arena of Cimiez: what is left of the oval wall with its arches, and the banks where people sat
static void arena(const CityGrid&G,CityGeo&O){
    const float cx=749.3f,cz=2330.5f,A=27.3f,B=33.f,base=111.f; Pen P(O,simd_make_float2(cx,cz),base); const u8x4 stone={206,184,146,255},worn={180,160,126,255},grass={104,116,66,255},sand={204,184,140,255},dark={40,34,28,255}; const int K=44;
    auto tall=[&](int i){ i=(i+K)%K; const float a=TAU*i/K; if(fabsf(sinf(a))<.16f) return 0.f; const float q=.5f+.5f*sinf(a*3+1.2f); return 3.2f+6.2f*q*q+1.5f*h01(i,811); };          // no wall at the two ways in
    auto at=[&](int i,float r,float y){ const float a=TAU*i/K; return simd_make_float3(cx+sinf(a)*A*r,base+y,cz+cosf(a)*B*r); };
    for(int i=0;i<K;i++){ const float h=std::min(tall(i),tall(i+1)); const float3 a0=at(i,1,0),b0=at(i+1,1,0),a1=at(i,.945f,0),b1=at(i+1,.945f,0); quad(P.F,at(i,.70f,.07f),at(i,0,.07f),at(i+1,.70f,.07f),at(i+1,0,.07f),sand,STONE(16)); if(h<.5f) continue;
        const Face f(simd_make_float2(b0.x,b0.z),simd_make_float2(a0.x,a0.z),base),g(simd_make_float2(a1.x,a1.z),simd_make_float2(b1.x,b1.z),base); const float h0=h*(.84f+.16f*h01(i,813)),h1=h*(.84f+.16f*h01(i,815));
        for(const Face*w:{&f,&g}){ const float ya=w==&f?h1:h0,yb=w==&f?h0:h1; quad(P.F,w->P(0,-3),w->P(w->len,-3),w->P(0,ya),w->P(w->len,yb),i%3?stone:worn,STONE(30)); } quad(P.F,f.P(0,h1),f.P(f.len,h0),g.P(g.len,h1),g.P(0,h0),worn,STONE(20));
        for(const Face&e:{Face(simd_make_float2(a0.x,a0.z),simd_make_float2(a1.x,a1.z),base),Face(simd_make_float2(b1.x,b1.z),simd_make_float2(b0.x,b0.z),base)}) rect(P.F,e,0,e.len,-3,e.o.x==a0.x?h0:h1,0,worn,STONE(20));
        if(h>4.4f){ arch(P.D,f,f.len*.5f,.05f,2.1f,3.7f,.05f,dark,MATT); archRing(P.D,f,f.len*.5f,2.7f,1.05f,.42f,.12f,stone,STONE(34)); } if(h>8.2f){ arch(P.D,f,f.len*.5f,5.f,1.5f,2.3f,.05f,dark,MATT); archRing(P.D,f,f.len*.5f,6.55f,.75f,.3f,.1f,stone,STONE(34)); }
        for(int k=0;k<4;k++){ const float r0=.945f-.055f*k,r1=r0-.055f,y=std::min(h*.55f,3.f)*(1-k*.26f); quad(P.F,at(i,r0,y),at(i,r1,y),at(i+1,r0,y),at(i+1,r1,y),k&1?grass:worn,STONE(14)); quad(P.F,at(i,r1,y-.9f),at(i+1,r1,y-.9f),at(i,r1,y),at(i+1,r1,y),stone,STONE(24)); } }
    for(int k=0;k<6;k++){ const float a=TAU*(k+.5f)/6; light(O,v3(cx+sinf(a)*(A+3.5f),base+1.2f,cz+cosf(a)*(B+3.5f)),14,v3(1.f,.60f,.28f),150); }
    for(float z:{-11.f,11.f}) light(O,v3(cx,base+5,cz+z),26,v3(1.f,.70f,.42f),330);
}

// ---------------------------------------------------------------- the monastery: the Gothic front of the church with its porch, the marble cross before it, the rose garden and its belvedere over the town
static void abbey(const CityGrid&G,CityGeo&O){
    const float3 up=v3(0,1,0); const float base=115.3f; const u8x4 pink={232,196,164,255},white={246,238,220,255},dark={52,36,28,255};
    { Pen P(O,simd_make_float2(1030.f,2343.f),base); const Face f(simd_make_float2(1029.9f,2354.7f),simd_make_float2(1029.9f,2332.f),base); const float m=f.len*.5f;
        slab(P.F,f,2.6f,f.len-2.6f,-2,12.4f,1.1f,pink,STONE(34)); { const float3 a=f.P(2.6f,12.4f,1.06f),b=f.P(f.len-2.6f,12.4f,1.06f),c=f.P(m,20.2f,1.06f),q=f.n*-1.1f; tri(P.F,a,b,c,pink,STONE(34)); tri(P.F,b+q,a+q,c+q,pink,STONE(10)); quad(P.F,a+q,a,c+q,c,white,STONE(30)); quad(P.F,b,b+q,c,c+q,white,STONE(30)); }
        slab(P.F,f,2.4f,f.len-2.4f,7.3f,7.7f,.5f,white,STONE(40),1.1f); mon::rose(P.D,f,m,11.6f,1.9f,1.14f,white,60); for(float u:{m-4.9f,m+4.9f}) window(P.D,f,u,9.f,1.2f,3.4f,1.14f,white,AMBER,46,true); arch(P.D,f,m,15.4f,1.1f,2.4f,1.14f,dark,GLOW(20),true);
        for(float u:{m-5.4f,m,m+5.4f}){ slab(P.F,f,u-2.5f,u-1.9f,-2,5.9f,3.6f,white,STONE(30),1.1f); slab(P.F,f,u+1.9f,u+2.5f,-2,5.9f,3.6f,white,STONE(30),1.1f); arch(P.D,f,u,.1f,3.f,4.9f,1.16f,{120,72,40,255},GLOW(34),true); archRing(P.D,f,u,2.9f,1.7f,.5f,4.72f,white,STONE(44),true); } slab(P.F,f,2.9f,f.len-2.9f,5.9f,6.9f,3.9f,white,STONE(36),1.1f);          // the porch of three arches
        for(float u:{2.3f,f.len-2.3f}){ const float3 c=f.P(u,0,1.1f); drum(P.F,c-up*2,1.25f,17.5f,8,.39f,white,30,nullptr); lathe(P.F,c+up*15.3f,{simd_make_float2(1.5f,0),simd_make_float2(1.5f,.5f),simd_make_float2(.9f,.8f),simd_make_float2(.05f,5.4f)},8,[&](int){ return white; },STONE(40)); }
        for(float u:{6.f,f.len-6.f}){ const float3 c=f.P(u,14.8f,.6f); lathe(P.D,c,{simd_make_float2(.55f,0),simd_make_float2(.5f,1.9f),simd_make_float2(.04f,4.2f)},8,[&](int){ return white; },STONE(40)); } cross3(P.D,f.P(m,20.f,.5f),f.t,2.f); light(O,f.P(m,1.6f,9.f),24,v3(1.f,.70f,.42f),330); light(O,f.P(m,3.f,2.6f),9,v3(1.f,.66f,.36f),110);
        const float3 q=v3(1019.f,G.elevation(1019.f,2343.5f),2343.5f); if(G.real->clear(q.x,q.z,1.2f)){ for(int k=0;k<3;k++) box(P.F,q+up*(.15f+.3f*k),v3(3.f-.8f*k,.32f,3.f-.8f*k),.78f,white,STONE(20)); for(int s=0;s<2;s++){ std::vector<float3> v; for(int k=0;k<=14;k++){ const float a=k*.9f+s*3.1416f; v.push_back(q+v3(cosf(a)*.13f,.9f+k*.4f,sinf(a)*.13f)); } tube(P.D,v,.17f,.13f,6,white,STONE(24)); } cross3(P.D,q+up*6.4f,v3(0,0,1),2.2f); } }
    // the garden: box hedges and roses, and a white balustrade along its edge
    { const float2 mid=simd_make_float2(1062.f,2247.f); Pen P(O,mid,112.f); const u8x4 hedge={54,82,40,255},gravel={222,204,170,255}; auto y=[&](float x,float z){ return G.elevation(x,z); };
        auto patch=[&](float x0,float x1,float z0,float z1,float lift,u8x4 col){ const int nx=std::max(1,int((x1-x0)/3)),nz=std::max(1,int((z1-z0)/3)); for(int i=0;i<nx;i++) for(int j=0;j<nz;j++){ const float xa=lerpf(x0,x1,i/float(nx)),xb=lerpf(x0,x1,(i+1)/float(nx)),za=lerpf(z0,z1,j/float(nz)),zb=lerpf(z0,z1,(j+1)/float(nz)); quad(P.F,v3(xa,y(xa,za)+lift,za),v3(xa,y(xa,zb)+lift,zb),v3(xb,y(xb,za)+lift,za),v3(xb,y(xb,zb)+lift,zb),col,ROUGH); } };
        patch(1040,1074,2218,2278,.06f,gravel); static const u8x4 BLOOM[4]={{206,36,54,255},{236,120,150,255},{244,196,86,255},{240,232,224,255}}; int k=0;
        for(float cz:{2228.f,2248.f,2268.f}) for(float cx:{1047.5f,1064.5f}){ k++; for(int s=0;s<4;s++){ const float2 d=s==0?simd_make_float2(0,1):s==1?simd_make_float2(0,-1):s==2?simd_make_float2(1,0):simd_make_float2(-1,0); for(int j=0;j<4;j++){ const float e=(j-1.5f)*3.3f,x=cx+d.x*6.6f+d.y*e,z=cz+d.y*6.6f+d.x*e; box(P.F,v3(x,y(x,z)+.32f,z),v3(d.x!=0?.7f:3.5f,.8f,d.x!=0?3.5f:.7f),0,hedge,ROUGH); } }
            for(int j=0;j<36;j++){ const float x=cx+(j%6-2.5f)*2.f+.5f*(h01(j,k)-.5f),z=cz+(j/6-2.5f)*2.f+.5f*(h01(k,j)-.5f); if(j==14||j==15||j==20||j==21) continue; blob(P.D,v3(x,y(x,z)+.2f,z),.46f,.3f,7,4,hedge,j+k*36); for(int q=0;q<5;q++){ const float a=q*1.2566f+j; blob(P.D,v3(x+cosf(a)*(q?.28f:0),y(x,z)+(q?.46f:.56f),z+sinf(a)*(q?.28f:0)),.11f,.09f,5,3,BLOOM[(k+j/12)&3],j*5+q); } } box(P.F,v3(cx,y(cx,cz)+1.f,cz),v3(.16f,2.f,.16f),0,{44,52,48,255},MATT); light(O,v3(cx,y(cx,cz)+2.9f,cz),15,v3(1.f,.76f,.50f),110); lathe(P.D,v3(cx,y(cx,cz)+2.f,cz),{simd_make_float2(.08f,0),simd_make_float2(.27f,.2f),simd_make_float2(.22f,.45f),simd_make_float2(.02f,.56f)},10,[&](int){ return u8x4{255,226,176,255}; },LAMP(150)); }
        for(float z=2214;z<2282;z+=3){ const float x=1074.6f,b=y(x,z+1.5f); box(P.F,v3(x,b+.1f,z+1.5f),v3(.42f,1.2f,3.04f),0,white,STONE(12)); box(P.F,v3(x,b+1.52f,z+1.5f),v3(.42f,.15f,3.06f),0,white,STONE(12)); for(int j=0;j<7;j++){ const float3 o=v3(x,b+.7f,z+.2f+j*.43f); tube(P.D,{o,o+up*.2f,o+up*.45f,o+up*.76f},.085f,.05f,6,white,STONE(12)); } if(int(z)%2==0) box(P.F,v3(x,b+.9f,z),v3(.5f,1.6f,.5f),0,white,STONE(12)); } }
}

// ---------------------------------------------------------------- the palaces of the belle époque: white balconies all the way round and slate cupolas at the corners
static void cupola(Geo&F,Geo&D,float3 c,float r,bool crown){ const float3 up=v3(0,1,0); const u8x4 white={246,240,226,255},slate={96,112,128,255},slate2={80,96,114,255},gold={255,206,96,255}; drum(F,c-up*.6f,r,3.4f,8,.39f,white,40,[&](const Face&f,int){ window(D,f,f.len*.5f,.9f,f.len*.42f,2.f,.06f,white,WARM,40); });
    lathe(F,c+up*2.7f,{simd_make_float2(r+.5f,0),simd_make_float2(r+.5f,.45f),simd_make_float2(r-.1f,.6f)},16,[&](int){ return white; },STONE(44)); dome(F,c+up*3.2f,r*.96f,r*1.25f,16,slate,slate2,STONE(18)); const float y=3.2f+r*1.25f; drum(F,c+up*(y-.3f),r*.2f,1.5f,8,.39f,white,50,nullptr); dome(F,c+up*(y+1.2f),r*.24f,r*.3f,8,gold,gold,GILT); tube(D,{c+up*(y+1.3f),c+up*(y+3.6f)},.1f,.02f,5,gold,GILT);
    if(crown) for(int k=0;k<8;k++){ const float a=TAU*k/8; const float3 o=v3(cosf(a),0,sinf(a)); tube(D,{c+o*(r+.35f)+up*3.1f,c+o*(r+.9f)+up*5.f,c+o*(r*.72f)+up*(y-.2f),c+up*(y+1.4f)},.16f,.10f,5,gold,GILT); } }
static void palaces(const CityGrid&G,CityGeo&O){
    const NiceMap&M=*G.real; const float3 up=v3(0,1,0); const u8x4 white={246,240,226,255};
    auto nearest=[&](float x,float z)->const NiceMap::House*{ const NiceMap::House*b=nullptr; float d=4; for(const auto&h:M.houses) if(const float q=hypotf(h.c.x-x,h.c.y-z);q<d){ d=q; b=&h; } return b; };
    if(const auto*h=houseAt(M,591.95f,2366.1f)){ const float base=h->lo+.15f,H=h->top-base; Pen P(O,h->c,base); for(float y:{7.5f,13.6f,19.7f,25.8f,31.9f}) ring(P.F,M,*h,base,y,.24f,1.05f,white,26); ring(P.F,M,*h,base,H-.5f,.9f,1.0f,white,44);          // the Régina, built for a queen
        for(float2 q:{simd_make_float2(512.f,2376.5f),simd_make_float2(628.5f,2344.f),simd_make_float2(659.f,2356.f)}) cupola(P.F,P.D,v3(q.x,base+H,q.y),q.x<520?5.6f:4.4f,q.x<520);
        for(int i=0;i<h->sides;i++){ const auto&w=M.sides[size_t(h->side0+i)]; const Face f(w.a,w.b,base); if(f.len<60) continue; letters(P.F,f,f.len*.5f,H+1.f,4.6f,.3f,"REGINA",{255,214,140,255},LAMP(190)); slab(P.F,f,f.len*.5f-13,f.len*.5f+13,H+.4f,H+.9f,.5f,white,STONE(30)); for(int k=0;k<9;k++) light(O,f.P(f.len*(k+.5f)/9,2.f,5.f),20,v3(1.f,.66f,.36f),210); } }
    else printf("nice: the Regina is missing\n");
    for(float2 at:{simd_make_float2(418,1561),simd_make_float2(405,1744),simd_make_float2(559,1942),simd_make_float2(467,2051),simd_make_float2(505,1711),simd_make_float2(893,1824)}){ const auto*h=nearest(at.x,at.y); if(!h) continue; const float base=h->lo+.15f,H=h->top-base; Pen P(O,h->c,base);
        float2 a=h->c,b=h->c; float far=-1; for(int i=0;i<h->sides;i++) for(int j=0;j<i;j++){ const float2 p=M.sides[size_t(h->side0+i)].a,q=M.sides[size_t(h->side0+j)].a; if(const float d=simd_distance(p,q);d>far){ far=d; a=p; b=q; } }
        for(float2 q:{a,b}){ const float2 in=q+simd_normalize(h->c-q)*4.2f; if(M.inHouse(in.x,in.y)) cupola(P.F,P.D,v3(in.x,base+H,in.y),3.1f,false); } for(float y=7;y<H-4;y+=3.1f) ring(P.F,M,*h,base,y,.18f,.7f,white,22); ring(P.F,M,*h,base,H-.5f,.7f,.7f,white,36); light(O,v3(a.x,base+2,a.y)+normalize(v3(a.x-h->c.x,0,a.y-h->c.y))*5,18,v3(1.f,.66f,.36f),170); light(O,v3(b.x,base+2,b.y)+normalize(v3(b.x-h->c.x,0,b.y-h->c.y))*5,18,v3(1.f,.66f,.36f),170); }
    (void)up;
}
static void build(const CityGrid&G,CityGeo&O){ fort(G,O); observatory(G,O); arena(G,O); abbey(G,O); palaces(G,O); }
}
