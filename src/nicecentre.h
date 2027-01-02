// The places of missions 7 to 12, in the centre and the old town: the market of the Cours Saleya, the stage of the stunt show on Place
// Masséna, the arcades and the statue of Place Garibaldi, the marble towers of the museum of modern art, the carousel and the open-air
// theatre of the Jardin Albert Ier. Included by nicecity.h, inside namespace nicetown, after the monuments.
#pragma once

namespace centre {
using namespace mon;

// ---------------------------------------------------------------- the market: two rows of stalls back to back under striped awnings
static void stall(Geo&g,Geo&d,float3 o,float3 t,float3 n,int seed){          // o: the middle of the counter on the ground, t along the market, n towards the customers
    const float3 up=v3(0,1,0); const float yaw=atan2f(-t.z,t.x);
    static const u8x4 CLOTH[5]={{206,48,40,255},{30,94,176,255},{34,124,66,255},{232,170,34,255},{214,92,140,255}},WHITE={244,240,228,255},wood={142,102,62,255},post={70,66,60,255};
    static const u8x4 FRUIT[6]={{224,46,30,255},{246,146,20,255},{244,206,40,255},{92,148,44,255},{128,42,96,255},{232,90,130,255}};
    const u8x4 cloth=CLOTH[seed%5]; const u8x4 soft={0,190,0,0};
    box(g,o+up*.48f,v3(2.9f,.9f,1.0f),yaw,wood,{0,200,0,0}); box(d,o+up*.96f,v3(3.0f,.07f,1.15f),yaw,WHITE,soft);
    box(d,o+n*.54f+up*.62f,v3(3.0f,.6f,.04f),yaw,cloth,soft);          // the cloth hanging from the counter
    for(float k:{-1.42f,1.42f}) for(float q:{-.55f,.6f}) tube(d,{o+t*k+n*q,o+t*k+n*q+up*(q>0?2.25f:2.6f)},.03f,.03f,5,post,{90,120,0,0});
    for(int i=0;i<8;i++){ const float u0=-1.55f+i*.3875f,u1=u0+.3875f; const u8x4 c=i&1?WHITE:cloth;          // the awning, striped, sloping down to the customers
        const float3 a=o+t*u0-n*.65f+up*2.66f,b=o+t*u1-n*.65f+up*2.66f,e=o+t*u0+n*1.0f+up*2.2f,f=o+t*u1+n*1.0f+up*2.2f; both(g,a,b,e,f,c,soft); both(d,e,f,e-up*.2f,f-up*.2f,c,soft); }
    for(int c=0;c<5;c++){ const float3 m=o+t*(-1.16f+c*.58f)+up*1.04f; const u8x4 col=FRUIT[(seed+c*5+c*c)%6]; box(d,m,v3(.52f,.1f,.86f),yaw,{120,86,52,255},{0,210,0,0});
        if((seed+c)%4==3){ for(int k=0;k<6;k++){ const float3 p=m+t*(h01(seed*7+k,c)*.36f-.18f)+n*(h01(seed*3+k,c+9)*.6f-.3f)+up*.28f; tube(d,{m+up*.04f,p},.008f,.006f,3,{62,108,40,255},{0,200,0,0}); blob(d,p,.085f,.085f,5,3,FRUIT[(seed+c+k/3)%6],seed+k); } }          // a bucket of flowers
        else for(int k=0;k<7;k++){ const float3 p=m+t*(((k%2)-.5f)*.2f+(k==6?0:0))+n*((k/2-1.5f)*.19f)+up*(.1f+(k==6?.08f:0)); blob(d,p,.095f,.085f,5,3,col,seed+k*3); } }
}
static void market(const CityGrid&G,CityGeo&O){
    int n=0;
    for(float x=668;x<824;x+=3.5f){
        const float gap=fmodf(x-668,42.f); if(gap>35||hypotf(x-676.2f,saleya::axis(x)+365.5f)<7.f) continue;          // and round the stair of the car park          // a way through every dozen stalls
        const float2 p=simd_make_float2(x,saleya::axis(x)),q=simd_make_float2(x+1,saleya::axis(x+1)); const float2 t2=simd_normalize(q-p); const float3 t=v3(t2.x,0,t2.y),side=v3(-t.z,0,t.x);
        const float3 o=v3(p.x,G.elevation(p.x,p.y)+.19f,p.y); Geo&g=O.bPlain[size_t(farBlock(p))],&d=O.bPlain[size_t(nearBlock(p))];
        for(int k:{-1,1}) stall(g,d,o+side*(k*1.15f),t*float(k),side*float(k),int(x*.29f)*3+(k>0)+n); n++;
    }
    printf("nice: %d pairs of stalls on the Cours Saleya\n",n);
}

// ---------------------------------------------------------------- Place Masséna, dressed for the stunt show: a ring of light on the paving and six light towers
static constexpr float FLOOD=1500.f;
static void show(const CityGrid&G,CityGeo&O){
    const NiceMap&M=*G.real; const float3 up=v3(0,1,0);
    const float2 A=simd_make_float2(stunt::AX,stunt::AZ),B=simd_make_float2(stunt::BX,stunt::BZ),t=simd_normalize(B-A),n=simd_make_float2(-t.y,t.x); const float len=simd_distance(A,B),H=stunt::HALF;
    std::vector<float2> ring;          // down one side, round the end, up the other, round the start
    for(float s=0;s<=len;s+=2) ring.push_back(A+t*s+n*H);
    for(int k=1;k<24;k++){ const float a=3.14159265f*k/24; ring.push_back(B+n*(cosf(a)*H)+t*(sinf(a)*H)); }
    for(float s=len;s>=0;s-=2) ring.push_back(A+t*s-n*H);
    for(int k=1;k<24;k++){ const float a=3.14159265f*k/24; ring.push_back(A-n*(cosf(a)*H)-t*(sinf(a)*H)); }
    const u8x4 pink={255,40,150,255},cyan={40,210,255,255};
    for(size_t i=0;i<ring.size();i++){ const float2 a=ring[i],b=ring[(i+1)%ring.size()]; if(M.tarmac(a.x,a.y)<.3f||M.tarmac(b.x,b.y)<.3f||M.inHouse(a.x,a.y)||M.inHouse(b.x,b.y)) continue;          // painted on the paving only
        const float2 e=simd_normalize(b-a),w=simd_make_float2(-e.y,e.x)*.14f; const float ya=G.elevation(a.x,a.y)+.215f,yb=G.elevation(b.x,b.y)+.215f;
        quad(O.bPlain[size_t(nearBlock(a))],v3(a.x-w.x,ya,a.y-w.y),v3(a.x+w.x,ya,a.y+w.y),v3(b.x-w.x,yb,b.y-w.y),v3(b.x+w.x,yb,b.y+w.y),(i/4)&1?pink:cyan,LAMP(70)); }
    for(const float2&p:stunt::TOWERS){ const float3 o=v3(p.x,G.elevation(p.x,p.y)+.18f,p.y); Geo&g=O.bPlain[size_t(farBlock(p))],&d=O.bPlain[size_t(nearBlock(p))]; const u8x4 alu={150,156,166,255}; const bool left=simd_dot(p-A,n)>0;
        box(g,o+up*.12f,v3(1.1f,.24f,1.1f),0,{40,42,48,255},{0,190,0,0});
        for(float a:{.785f,2.356f,3.927f,5.498f}){ const float3 c=v3(cosf(a)*.28f,0,sinf(a)*.28f); tube(g,{o+c,o+c+up*8.f},.045f,.04f,4,alu,{90,100,0,0}); for(float y=.5f;y<8;y+=1.f){ const float b=a+1.571f; tube(d,{o+c+up*y,o+v3(cosf(b)*.28f,y+.9f,sinf(b)*.28f)},.018f,.018f,3,alu,{90,100,0,0}); } }
        const u8x4 col=left?pink:cyan; const float3 to=normalize(v3((A.x+B.x)*.5f-p.x,0,(A.y+B.y)*.5f-p.y)),r=v3(-to.z,0,to.x);
        box(g,o+up*8.1f,v3(1.5f,.14f,.3f),atan2f(-r.z,r.x),{40,42,48,255},{60,90,0,0});
        for(float k:{-.5f,0.f,.5f}) box(d,o+up*8.35f+r*k+to*.12f,v3(.34f,.34f,.22f),atan2f(-r.z,r.x),col,LAMP(150));
        O.lamps.push_back({make_float4(o+up*6.5f+to*3.f,22),make_float4(v3(col.x/255.f,col.y/255.f,col.z/255.f)*240,0),make_float4(0,1,0,-1)});
        // and a floodlight thrown from the top of the tower to the middle of the floor, so that the show is seen
        const float2 under=A+t*std::clamp(simd_dot(p-A,t),6.f,len-6.f); const float3 head=o+up*8.4f+to*.5f,aim=v3(under.x,G.elevation(under.x,under.y)+.2f,under.y);
        const float3 tint=v3(col.x/255.f,col.y/255.f,col.z/255.f)*.4f+v3(.6f,.6f,.6f);
        O.lamps.push_back({make_float4(head,46),make_float4(tint*FLOOD,0),make_float4(normalize(aim-head),.45f)}); }
}

// ---------------------------------------------------------------- Place Garibaldi: the statue in its basin, and arcades on the houses round the square
static void garibaldi(const CityGrid&G,CityGeo&O){
    const NiceMap&M=*G.real; const float base=G.elevation(HEART.x,HEART.y)+.14f; Pen p(O,HEART,base); Geo&F=p.F,&D=p.D; const float3 c=v3(HEART.x,base,HEART.y),up=v3(0,1,0);
    const u8x4 stone={226,212,188,255},marble={240,236,226,255},water={44,126,146,255},bronze={84,132,112,255};
    lathe(F,c,{simd_make_float2(4.4f,-.4f),simd_make_float2(4.4f,.55f),simd_make_float2(4.1f,.75f),simd_make_float2(3.8f,.75f),simd_make_float2(3.75f,.3f)},32,[&](int){ return stone; },STONE(12));
    lathe(F,c,{simd_make_float2(3.75f,.48f),simd_make_float2(2.f,.49f),simd_make_float2(0,.5f)},32,[&](int){ return water; },WATER);
    box(F,c+up*.9f,v3(2.8f,1.2f,2.8f),.4f,stone,STONE(16)); box(F,c+up*2.9f,v3(1.9f,2.8f,1.9f),.4f,marble,STONE(30)); box(F,c+up*4.45f,v3(2.3f,.3f,2.3f),.4f,stone,STONE(18));
    figure(F,c+up*4.6f,3.6f,3.5f,marble,STONE(44));          // Garibaldi, looking down the old road to Turin
    for(int k=0;k<4;k++){ const float a=.4f+1.5707963f*k; const float3 o=c+v3(cosf(a)*1.6f,1.5f,sinf(a)*1.6f); figure(D,o,1.5f,atan2f(cosf(a),sinf(a)),bronze,BRONZE);
        float3 last=o+up*.2f; const float3 d=v3(cosf(a+.5f),0,sinf(a+.5f)); for(int i=1;i<=5;i++){ const float s=i/5.f; const float3 q=c+v3(cosf(a)*1.6f,1.7f+1.0f*s-2.2f*s*s,sinf(a)*1.6f)+d*(1.6f*s); tube(D,{last,q},.03f,.025f,4,{210,240,255,255},LAMP(40)); last=q; } }
    for(float a:{.8f,2.9f,5.f}) O.lamps.push_back({make_float4(c+v3(cosf(a)*5.5f,.9f,sinf(a)*5.5f),14),make_float4(v3(1.f,.66f,.34f)*200,0),make_float4(0,1,0,-1)});
    // the arcades
    const u8x4 white={244,232,206,255},ochre={214,150,56,255}; int arches=0;
    for(const auto&h:M.houses){
        if(simd_distance(h.c,HEART)>95||h.nature!=0) continue;
        for(int i=0;i<h.sides;i++){ const auto&w=M.sides[size_t(h.side0+i)]; const float2 m=(w.a+w.b)*.5f; if(w.hidden||simd_distance(w.a,w.b)<7.f||simd_distance(m,HEART)>68) continue;
            const float y=G.elevation(m.x,m.y)+.05f; const Face f(w.a,w.b,y); const float3 to=normalize(v3(HEART.x-m.x,0,HEART.y-m.y));
            if(dot(f.n,to)<.5f||M.inHouse(m.x+f.n.x*2.2f,m.y+f.n.z*2.2f)||M.tarmac(m.x+f.n.x*1.6f,m.y+f.n.z*1.6f)<.4f) continue;
            Pen q(O,m,y); Geo&E=q.D; const int n=std::max(1,int(f.len/3.6f)); const float step=f.len/n,r=step*.5f-.3f,spring=3.2f;
            for(int k=0;k<=n;k++){ const float u=std::clamp(step*k,.3f,f.len-.3f); slab(E,f,u-.28f,u+.28f,-.3f,spring,.9f,white,STONE(12),.2f); slab(E,f,u-.38f,u+.38f,spring,spring+.24f,1.08f,white,STONE(14),.2f); }
            for(int k=0;k<n;k++){ const float u=step*(k+.5f); const int K=8; for(int j=0;j<K;j++){ const float a=3.14159265f*j/K,b=3.14159265f*(j+1)/K; quad(E,f.P(u-cosf(a)*r,spring+sinf(a)*r,1.05f),f.P(u-cosf(b)*r,spring+sinf(b)*r,1.05f),f.P(u-cosf(a)*r,spring+r+.5f,1.05f),f.P(u-cosf(b)*r,spring+r+.5f,1.05f),ochre,STONE(14)); }
                archRing(E,f,u,spring,r,.2f,1.09f,white,STONE(18)); box(E,f.P(u,spring+r-.45f,.45f),v3(.24f,.38f,.24f),f.yaw(),AMBER,LAMP(130)); arches++; }
            slab(E,f,-.1f,f.len+.1f,spring+r+.45f,spring+r+.85f,1.22f,white,STONE(13));
            O.lamps.push_back({make_float4(f.P(f.len*.5f,2.6f,2.4f),13),make_float4(v3(1.f,.62f,.28f)*120,0),make_float4(0,1,0,-1)}); } }
    printf("nice: %d arches round Place Garibaldi\n",arches);
}

// ---------------------------------------------------------------- the museum of modern art: glass footbridges between its marble towers
static void mamac(const CityGrid&G,CityGeo&O){
    static const float2 TOWER[4]={{982.2f,263.4f},{1017.5f,246.5f},{1032.6f,278.f},{996.3f,294.f}};
    const float3 up=v3(0,1,0); const u8x4 marble={238,236,230,255},glass={120,170,196,255},steel={170,178,190,255};
    const float base=G.elevation(1007.f,270.f);
    for(int i=0;i<4;i++){
        const float2 a=TOWER[i],b=TOWER[(i+1)%4],t=simd_normalize(b-a); const float2 from=a+t*5.5f,to=b-t*5.5f; const float L=simd_distance(from,to);
        const float3 m=v3((from.x+to.x)*.5f,base,(from.y+to.y)*.5f); const float yaw=atan2f(-t.y,t.x); Geo&g=O.bPlain[size_t(farBlock((a+b)*.5f))],&d=O.bPlain[size_t(nearBlock((a+b)*.5f))];
        for(float y:{8.5f,15.f}){          // two bridges on each side: a glass tube with its floor, ribs and a line of light
            box(g,m+up*y,v3(L,.22f,3.0f),yaw,marble,{0,150,0,0}); box(g,m+up*(y+1.45f),v3(L,2.5f,2.6f),yaw,glass,GLOW(26)); box(g,m+up*(y+2.85f),v3(L,.2f,3.0f),yaw,marble,{0,150,0,0});
            for(float u=-L*.5f+1.5f;u<L*.5f;u+=2.4f) box(d,m+v3(t.x,0,t.y)*u+up*(y+1.45f),v3(.12f,2.7f,2.75f),yaw,steel,{220,70,0,0});
            box(d,m+up*(y-.16f),v3(L,.07f,.16f),yaw,{80,200,255,255},LAMP(90)); }
    }
    // white marble over the outer walls, lit from the ground after dusk
    const NiceMap&M=*G.real;
    for(const auto&h:M.houses){
        if(h.nature!=0||h.floors!=0||simd_distance(h.c,simd_make_float2(1008.f,272.f))>42.f) continue;
        bool tower=false; for(const float2&c:TOWER) tower|=simd_distance(c,h.c)<7.f;          // the four towers are stone, what joins them is glass
        for(int i=0;i<h.sides;i++){ const auto&w=M.sides[size_t(h.side0+i)]; const float len=simd_distance(w.a,w.b); if(w.hidden||len<1.f) continue; const float2 mid=(w.a+w.b)*.5f;
            const float y=G.elevation(mid.x,mid.y); const Face f(w.a,w.b,y); const float H=h.top-y; Geo&g=O.bPlain[size_t(farBlock(mid))],&d=O.bPlain[size_t(nearBlock(mid))];
            if(!tower){ rect(g,f,0,f.len,.2f,H,.06f,glass,GLOW(30)); for(float u=0;u<=f.len;u+=2.2f) slab(d,f,u,u+.1f,.2f,H,.14f,steel,{220,70,0,0}); for(float v=4.f;v<H;v+=4.f){ slab(d,f,0,f.len,v,v+.14f,.16f,steel,{220,70,0,0}); rect(d,f,0,f.len,v+.16f,v+.24f,.17f,{80,200,255,255},LAMP(70)); } continue; }
            rect(g,f,0,f.len,.2f,H,.06f,marble,STONE(30));
            for(float v=3.f;v<H-1.f;v+=3.f) slab(d,f,0,f.len,v,v+.05f,.08f,{196,196,196,255},STONE(20));
            slab(g,f,-.1f,f.len+.1f,H,H+.35f,.25f,marble,STONE(34)); } }
    for(const float2&q:{simd_make_float2(985.f,222.f),simd_make_float2(1002.f,232.f)}) O.lamps.push_back({make_float4(v3(q.x,G.elevation(q.x,q.y)+4.f,q.y),20),make_float4(v3(1.f,.74f,.46f)*150,0),make_float4(0,1,0,-1)});          // the esplanade before it
    for(const float2&c:TOWER){ const float2 out=simd_normalize(c-simd_make_float2(1007.f,270.f)); const float2 q=c+out*11.f; O.lamps.push_back({make_float4(v3(q.x,G.elevation(q.x,q.y)+1.f,q.y),24),make_float4(v3(.45f,.62f,1.f)*330,0),make_float4(0,1,0,-1)}); }
}

// ---------------------------------------------------------------- Jardin Albert Ier: the carousel and the open-air theatre
static void carousel(const CityGrid&G,CityGeo&O){
    const float2 at=simd_make_float2(89.9f,-397.2f); const float base=G.elevation(at.x,at.y)+.1f; const float3 c=v3(at.x,base,at.y),up=v3(0,1,0); Geo&F=O.bPlain[size_t(farBlock(at))],&D=O.bPlain[size_t(nearBlock(at))];
    const u8x4 red={200,40,44,255},cream={244,234,206,255},gold={232,184,60,255};
    lathe(F,c,{simd_make_float2(5.6f,-.2f),simd_make_float2(5.6f,.4f),simd_make_float2(0,.45f)},24,[&](int){ return gold; },{200,90,0,0});
    tube(F,{c+up*.4f,c+up*4.4f},.8f,.8f,12,cream,{0,150,0,0});
    for(int k=0;k<12;k++){ const float a=TAU*k/12,b=TAU*(k+1)/12; const float3 p=c+v3(cosf(a)*5.4f,4.3f,sinf(a)*5.4f),q=c+v3(cosf(b)*5.4f,4.3f,sinf(b)*5.4f),top=c+up*7.f; const u8x4 col=k&1?cream:red;
        tri(F,p,top,q,col,{0,170,0,0}); tri(F,p,q,top,col,{0,170,0,0}); both(F,p,q,p-up*.55f,q-up*.55f,k&1?red:gold,{0,150,0,0});
        box(D,(p+q)*.5f-up*.62f,v3(.22f,.22f,.22f),0,{255,214,140,255},LAMP(120)); tube(D,{p+up*.05f,top},.04f,.04f,4,gold,{220,70,0,0});
        if(k&1){ const float3 h=c+v3(cosf(a)*4.2f,1.5f+.35f*sinf(k*2.1f),sinf(a)*4.2f),f=v3(-sinf(a),0,cosf(a));          // a wooden horse on its gilt pole
            tube(D,{h-up*1.2f,h+up*2.6f},.035f,.035f,5,gold,{220,70,0,0}); const u8x4 coat=k%4==1?cream:u8x4{120,78,50,255};
            tube(D,{h-f*.55f,h+f*.45f},.26f,.24f,7,coat,{30,90,0,0}); tube(D,{h+f*.4f,h+f*.75f+up*.55f},.17f,.11f,6,coat,{30,90,0,0}); tube(D,{h+f*.72f+up*.56f,h+f*1.05f+up*.42f},.12f,.07f,6,coat,{30,90,0,0});
            for(float k2:{-.35f,.3f}) for(float s:{-.16f,.16f}) tube(D,{h+f*k2+v3(cosf(a),0,sinf(a))*s,h+f*(k2+(k2>0?.3f:-.25f))+v3(cosf(a),0,sinf(a))*s-up*.55f},.06f,.035f,4,coat,{30,90,0,0}); box(D,h+up*.25f,v3(.34f,.1f,.34f),-a,red,{0,150,0,0}); } }
    blob(F,c+up*7.25f,.3f,.35f,8,5,gold,5);
    O.lamps.push_back({make_float4(c+up*3.6f,16),make_float4(v3(1.f,.72f,.38f)*190,0),make_float4(0,1,0,-1)});
}
static void theatre(const CityGrid&G,CityGeo&O){          // stone tiers in a half circle, facing the sea
    const float2 at=simd_make_float2(143.5f,-370.f); const float base=G.elevation(143.f,-384.f)+.1f; const float3 c=v3(at.x,base,at.y),up=v3(0,1,0); Geo&F=O.bPlain[size_t(farBlock(at))],&D=O.bPlain[size_t(nearBlock(at))];
    const u8x4 brick={196,116,78,255},stone={226,214,190,255};
    for(int row=0;row<7;row++){ const float r0=6.f+row*2.2f,r1=r0+2.2f,y=.5f+row*.62f; for(int k=0;k<24;k++){ const float a=3.14159265f*(1.f+k/24.f),b=3.14159265f*(1.f+(k+1)/24.f);          // the southern half
            auto P=[&](float r,float q,float h){ return c+v3(cosf(q)*r*1.05f,h,sinf(q)*r*.9f); };
            both(F,P(r0,a,y),P(r0,b,y),P(r1,a,y),P(r1,b,y),row&1?brick:stone,{0,200,0,0}); both(F,P(r0,a,y-.62f),P(r0,b,y-.62f),P(r0,a,y),P(r0,b,y),brick,{0,210,0,0});
            if(row==6) both(F,P(r1,a,-.2f),P(r1,b,-.2f),P(r1,a,y+.5f),P(r1,b,y+.5f),stone,STONE(12)); } }
    for(int k=0;k<=6;k++){ const float a=3.14159265f*(1.f+k/6.f); const float3 q=c+v3(cosf(a)*21.8f,0,sinf(a)*18.8f); tube(D,{q,q+up*6.f},.09f,.06f,8,{230,232,236,255},{80,120,0,0}); box(D,q+up*6.2f,v3(.4f,.4f,.4f),0,{255,226,170,255},LAMP(110)); O.lamps.push_back({make_float4(q+up*6.f,14),make_float4(v3(1.f,.74f,.42f)*120,0),make_float4(0,1,0,-1)}); }
}
}
