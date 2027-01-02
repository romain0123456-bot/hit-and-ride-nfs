// The four gang bars of the real town: each one its own front on a real house wall, neon lettering, emblem, members at the door
// and their bikes parked outside. Included by nicecity.h, inside namespace nicetown.
#pragma once

// ---------------------------------------------------------------- which wall each bar sits on: the street wall nearest its door on the map
struct BarSite { int crew; int side; float2 a,b; };
static const std::vector<BarSite>& barSites(const CityGrid& G){
    static const std::vector<BarSite> L=[&]{
        std::vector<BarSite> out; const NiceMap& M=*G.real;
        for(const auto& p:cityPoisOf("nice")){
            if(p.kind!=POI_PUB) continue; const float2 door=simd_make_float2(p.wx,p.wz); int best=-1; float far=1e9f;
            for(const auto& h:M.houses){ if(simd_distance(h.c,door)>90||h.top-h.lo<4.6f) continue;
                for(int i=0;i<h.sides;i++){ const auto& w=M.sides[size_t(h.side0+i)]; if(w.hidden||!w.street||simd_distance(w.a,w.b)<11) continue;
                    const float2 d=w.b-w.a; const float u=std::clamp(simd_dot(door-w.a,d)/simd_dot(d,d),.25f,.75f); const float e=simd_distance(door,w.a+d*u); if(e<far){ far=e; best=h.side0+i; } } }
            if(best>=0) out.push_back({p.param,best,M.sides[size_t(best)].a,M.sides[size_t(best)].b});
        }
        return out;
    }();
    return L;
}
static bool isBarWall(const CityGrid& G,int side){ for(const auto& b:barSites(G)) if(b.side==side) return true; return false; }

// ---------------------------------------------------------------- lettering bent out of tubes, on a grid 4 wide and 6 high
static const char* tubeLetter(char c){
    switch(c){
        case 'A': return "00 04 26 44 40|02 42";       case 'B': return "00 06 36 45 44 33 03|33 42 41 30 00";
        case 'C': return "45 36 16 05 01 10 30 41";    case 'D': return "00 06 26 44 42 20 00";
        case 'E': return "46 06 00 40|03 33";          case 'F': return "46 06 00|03 33";
        case 'G': return "45 36 16 05 01 10 30 41 43 23";   case 'H': return "00 06|40 46|03 43";
        case 'I': return "10 30|20 26|16 36";          case 'K': return "00 06|46 03 40";
        case 'L': return "06 00 40";                   case 'M': return "00 06 23 46 40";
        case 'N': return "00 06 40 46";                case 'O': return "10 01 05 16 36 45 41 30 10";
        case 'P': return "00 06 36 45 44 33 03";       case 'R': return "00 06 36 45 44 33 03|23 40";
        case 'S': return "45 36 16 05 04 13 33 42 41 30 10 01";   case 'T': return "06 46|26 20";
        case 'U': return "06 01 10 30 41 46";          case 'V': return "06 20 46";
        case 'W': return "06 10 23 30 46";             case 'Y': return "06 23 46|23 20";
        case 'Z': return "06 46 00 40";                case '&': return "40 14 15 26 35 34 02 01 10 20 42";
    }
    return "";
}
static float tubeWidth(const char* s,float h){ return float(strlen(s))*h*.92f-h*.25f; }
// centred on c; right = the reader's right, out = towards the reader
static void tubeText(Geo& g,const char* s,float3 c,float3 right,float h,u8x4 col,u8x4 mr,float r){
    const float k=h/6.f; float x=-tubeWidth(s,h)*.5f; const float3 up=v3(0,1,0);
    for(const char* p=s;*p;++p,x+=h*.92f){
        const char* q=tubeLetter(*p); std::vector<float3> line;
        auto flush=[&]{ if(line.size()>1) for(size_t i=1;i<line.size();i++){ tube(g,{line[i-1],line[i]},r,r,5,col,mr); } line.clear(); };
        while(*q){ if(*q=='|'){ flush(); q++; continue; } if(*q==' '){ q++; continue; } line.push_back(c+right*(x+(q[0]-'0')*k)+up*((q[1]-'0')*k-h*.5f)); q+=2; }
        flush();
    }
}

static void barFronts(const CityGrid& G,CityGeo& O){
    const NiceMap& M=*G.real; const float3 up=v3(0,1,0);
    const u8x4 matte={0,215,0,0},gloss={0,60,0,0},metal={150,90,0,0},NEON_ON={0,30,230,255},SOFT={0,60,120,255};
    for(const auto& site:barSites(G)){
        const float len=simd_distance(site.a,site.b); const float2 d2=(site.b-site.a)/len,m2=(site.a+site.b)*.5f;
        const float3 t=v3(d2.x,0,d2.y),n=v3(t.z,0,-t.x); const float yaw=yawOf(t); const float W=std::min(16.f,len-.6f),half=W*.5f;
        float base=1e9f,highest=-1e9f; for(float u=-half;u<=half;u+=1.f){ const float y=G.elevation(m2.x+d2.x*u+n.x*.7f,m2.y+d2.y*u+n.z*.7f)+.15f; base=std::min(base,y); highest=std::max(highest,y); }
        const float floor_=highest; const float3 o=v3(m2.x,floor_,m2.y);
        auto at=[&](float u,float v,float w){ return o+t*u+up*v+n*w; };
        Geo& F=O.bPlain[size_t(farBlock(m2))]; Geo& P=O.bPlain[size_t(nearBlock(m2))];
        auto slab=[&](Geo& g,float u,float v,float w,float su,float sv,float sw,u8x4 col,u8x4 mr){ box(g,at(u,v,w),v3(su,sv,sw),yaw,col,mr); };
        auto neon=[&](std::initializer_list<float> q,float w,u8x4 col,float r){ const std::vector<float> p(q); for(size_t i=3;i<p.size();i+=2) tube(F,{at(p[i-3],p[i-2],w),at(p[i-1],p[i],w)},r,r,5,col,NEON_ON); };          // u,v pairs
        auto ring=[&](float u,float v,float w,float rx,float ry,u8x4 col,float r){ for(int i=0;i<24;i++){ const float a=i*.2618f,b=a+.2618f; tube(F,{at(u+cosf(a)*rx,v+sinf(a)*ry,w),at(u+cosf(b)*rx,v+sinf(b)*ry,w)},r,r,5,col,NEON_ON); } };
        auto glow=[&](float u,float v,float w,float3 col,float radius,float power){ O.lamps.push_back({make_float4(at(u,v,w),radius),make_float4(col*power,0),make_float4(0,-1,0,-1)}); };
        auto words=[&](const char* s,float u,float v,float w,float h,u8x4 col,u8x4 mr,float r){ const float room=W-1.f,wide=tubeWidth(s,h); if(wide>room) h*=room/wide; tubeText(F,s,at(u,v,w),t,h,col,mr,r); };
        auto member=[&](float u,float w,u8x4 shirt,int style){ static const int DARK_CLOTHES[5]={5,9,11,6,10}; pedestrian(P,at(u,0,w)-up*(floor_-G.elevation((at(u,0,w)).x,(at(u,0,w)).z)-.15f),n,Posture::Stand,shirt,0,DARK_CLOTHES[(int(site.crew)*2+style)%5]); };
        auto tyres=[&](float u,float w,int count){ for(int i=0;i<count;i++){ const float3 c=at(u,.12f+i*.24f,w); lathe(P,c-up*.11f,{simd_make_float2(.18f,0),simd_make_float2(.36f,.01f),simd_make_float2(.38f,.11f),simd_make_float2(.36f,.21f),simd_make_float2(.18f,.22f)},14,[&](int){ return u8x4{22,22,24,255}; },matte); } };
        const float top=4.9f; const float3 here=o;
        // a dark plinth down to the lowest point of the pavement, so no bar floats on a slope
        slab(F,0,(base-floor_)*.5f-.1f,.14f,W+.2f,floor_-base+.25f,.30f,{34,32,32,255},matte);

        if(site.crew==CREW_APEX){                                                   // AZURA BAY MC: red brick, dark wood, cyan neon
            slab(F,0,top*.5f,.10f,W,top,.20f,{92,58,48,255},matte);
            for(int row=0;row<int(top/.16f);row++){ const float v=.08f+row*.16f; for(float u=-half+(row%2)*.22f;u<half-.20f;u+=.44f){ const float k=h01(int(u*13)+row*131,row); slab(P,u+.20f,v,.21f,.40f,.135f,.03f,{uint8_t(128+50*k),uint8_t(56+24*k),uint8_t(44+16*k),255},matte); } }
            const u8x4 wood={74,46,28,255};
            slab(F,0,1.45f,.24f,2.3f,2.9f,.10f,wood,gloss); slab(F,0,1.35f,.30f,1.8f,2.6f,.04f,{168,112,56,255},{0,30,40,255}); slab(F,0,1.35f,.33f,.10f,2.6f,.04f,wood,gloss);          // the door, warm light behind its glass
            for(float s:{-1.f,1.f}){ slab(F,s*4.2f,1.75f,.24f,3.6f,2.0f,.08f,wood,gloss); slab(F,s*4.2f,1.75f,.29f,3.3f,1.7f,.04f,{178,108,48,255},{0,40,36,255}); for(int i=-1;i<=1;i++) slab(F,s*4.2f+i*1.1f,1.75f,.32f,.09f,1.7f,.03f,wood,gloss); for(int i=0;i<9;i++) slab(P,s*4.2f-1.45f+i*.36f,1.12f,.33f,.13f,.42f,.05f,{uint8_t(60+h01(i,3)*120),uint8_t(40+h01(i,4)*80),20,255},gloss); }
            slab(F,0,3.15f,.30f,W,.22f,.30f,wood,gloss);
            words("AZURA BAY MC",0,4.15f,.34f,.95f,{40,220,255,255},NEON_ON,.045f);
            words("WHISKEY & FUEL",-4.4f,3.47f,.47f,.30f,{255,60,40,255},NEON_ON,.022f); words("RIDE HARD",4.4f,3.47f,.47f,.30f,{255,60,200,255},NEON_ON,.022f);
            ring(0,5.75f,.34f,.55f,.55f,{255,240,214,255},.04f); ring(0,5.75f,.34f,.22f,.22f,{255,240,214,255},.03f);          // the winged wheel
            for(float s:{-1.f,1.f}) for(int i=0;i<3;i++) neon({s*.6f,5.95f-i*.24f,s*(2.2f-i*.35f),6.15f-i*.22f,s*(1.6f-i*.3f),5.85f-i*.25f,s*.6f,5.75f-i*.24f},.34f,{255,240,214,255},.03f);
            for(float s:{-1.f,1.f}){ lathe(P,at(s*1.75f,0,.75f),{simd_make_float2(.30f,0),simd_make_float2(.40f,.45f),simd_make_float2(.30f,.9f),simd_make_float2(.02f,.92f)},12,[&](int){ return u8x4{106,66,36,255}; },gloss); }          // barrels by the door
            glow(0,3.6f,2.6f,v3(.10f,.62f,1.f),14,300); glow(-4.2f,2.2f,1.6f,v3(1.f,.42f,.16f),8,120); glow(4.2f,2.2f,1.6f,v3(1.f,.42f,.16f),8,120);
            member(-1.35f,.85f,{28,28,32,255},0); member(1.3f,1.0f,{36,32,30,255},2);
        } else if(site.crew==CREW_REDLINE){                                         // RIVIERA KINGS: pale stone, three arches, burgundy and gold
            slab(F,0,top*.5f,.10f,W,top,.20f,{196,176,146,255},matte);
            for(int row=0;row<int(top/.40f);row++){ for(float u=-half+(row%2)*.45f;u<half-.45f;u+=.90f){ const float k=h01(int(u*7)+row*57,row+3); slab(P,u+.42f,.20f+row*.40f,.21f,.84f,.35f,.035f,{uint8_t(196+34*k),uint8_t(176+32*k),uint8_t(142+30*k),255},matte); } }
            const u8x4 gold={232,184,86,255},burgundy={112,16,34,255};
            for(int a=-1;a<=1;a++){ const float u=a*W*.31f,r=a?1.55f:1.35f,spring=2.25f;
                slab(F,u,spring*.5f,.25f,r*2,spring,.06f,a?u8x4{168,104,52,255}:u8x4{196,126,60,255},{0,30,a?uint8_t(26):uint8_t(44),255});
                for(float v=0;v<r;v+=.12f){ const float wide=sqrtf(std::max(0.f,r*r-v*v)); slab(F,u,spring+v+.06f,.25f,wide*2,.125f,.06f,{168,104,52,255},{0,30,26,255}); }
                for(int i=0;i<=12;i++){ const float an=3.14159f*i/12; slab(F,u+cosf(an)*(r+.16f),spring+sinf(an)*(r+.16f),.30f,.40f,.40f,.16f,i%2?u8x4{214,196,164,255}:u8x4{232,218,188,255},matte); }
                for(float s:{-1.f,1.f}) slab(F,u+s*(r+.16f),spring*.5f,.30f,.34f,spring,.16f,{222,206,176,255},matte);
                for(float k:{-.5f,0.f,.5f}) slab(F,u+k*r,spring*.5f+.2f,.30f,.06f,spring+.4f,.03f,{40,30,26,255},metal);
                slab(F,u,spring,.31f,r*2,.07f,.03f,{40,30,26,255},metal);
            }
            slab(F,0,4.5f,.30f,W,.75f,.14f,burgundy,gloss); slab(F,0,4.9f,.34f,W+.1f,.08f,.14f,gold,metal); slab(F,0,4.1f,.34f,W+.1f,.06f,.14f,gold,metal);
            words("RIVIERA KINGS",0,4.50f,.40f,.50f,{255,196,70,255},NEON_ON,.035f);
            for(float s:{-1.f,1.f}){ const float u=s*W*.155f; slab(F,u,2.75f,.40f,.90f,2.2f,.04f,burgundy,matte); slab(F,u,3.9f,.42f,1.05f,.08f,.06f,gold,metal);
                neon({u-.30f,2.6f,u-.34f,3.25f,u-.12f,2.95f,u,3.40f,u+.12f,2.95f,u+.34f,3.25f,u+.30f,2.6f,u-.30f,2.6f},.45f,{255,196,70,255},.022f);
                lathe(P,at(s*(half-.5f),0,.75f),{simd_make_float2(.26f,0),simd_make_float2(.38f,.6f),simd_make_float2(.30f,.62f)},12,[&](int){ return u8x4{160,92,60,255}; },matte);          // a palm in a pot at each end
                tube(P,{at(s*(half-.5f),.5f,.75f),at(s*(half-.5f),2.1f,.80f)},.09f,.07f,7,{112,88,60,255},matte);
                for(int i=0;i<9;i++){ const float an=i*.698f; const float3 hub=at(s*(half-.5f),2.1f,.80f),tip=hub+v3(cosf(an)*.95f,-.25f,sinf(an)*.95f),mid=hub+v3(cosf(an)*.5f,.35f,sinf(an)*.5f); tube(P,{hub,mid,tip},.07f,.01f,4,{62,116,56,255},matte); } }
            neon({-.9f,5.35f,-1.05f,6.35f,-.45f,5.85f,0,6.65f,.45f,5.85f,1.05f,6.35f,.9f,5.35f,-.9f,5.35f},.34f,{255,196,70,255},.05f);          // the crown
            glow(0,3.4f,2.4f,v3(1.f,.66f,.26f),15,230); glow(-W*.31f,2.4f,1.6f,v3(1.f,.55f,.24f),7,60); glow(W*.31f,2.4f,1.6f,v3(1.f,.55f,.24f),7,60);
            member(-1.9f,.85f,{40,26,20,255},1); member(1.9f,.85f,{40,26,20,255},0);
        } else if(site.crew==CREW_PHANTOMS){                                        // VIPER SYNDICATE: stacked sea containers, acid green and violet
            const u8x4 green={34,112,78,255},violet={92,40,128,255},steel={62,68,76,255};
            slab(F,0,top*.5f,.10f,W,top,.20f,{30,34,40,255},metal);
            auto container=[&](float u,float v,float su,float sv,u8x4 col,float w){ slab(F,u,v,w,su,sv,.24f,col,{90,120,0,0}); for(float k=-su*.5f+.14f;k<su*.5f-.1f;k+=.30f) slab(P,u+k,v,w+.14f,.12f,sv-.24f,.05f,{uint8_t(col.x*3/4),uint8_t(col.y*3/4),uint8_t(col.z*3/4),255},{90,120,0,0}); for(float s:{-1.f,1.f}){ slab(F,u,v+s*(sv*.5f-.06f),w+.14f,su,.12f,.08f,steel,metal); slab(F,u+s*(su*.5f-.06f),v,w+.14f,.12f,sv,.08f,steel,metal); } };
            const float side=(W-3.6f)*.5f;
            container(-(1.8f+side*.5f),1.30f,side,2.55f,violet,.28f); container(1.8f+side*.5f,1.30f,side,2.55f,green,.28f);
            container(-W*.25f,3.95f,W*.5f-.1f,2.4f,green,.40f); container(W*.25f,3.95f,W*.5f-.1f,2.4f,violet,.28f);
            slab(F,0,1.45f,.24f,3.2f,2.9f,.08f,{18,22,26,255},matte); for(int i=0;i<8;i++) slab(F,0,2.75f-i*.13f,.30f,3.0f,.10f,.05f,{120,126,134,255},metal); slab(F,0,.85f,.29f,3.0f,1.6f,.02f,{44,190,112,255},{0,40,30,255});          // the shutter, half up
            for(float s:{-1.f,1.f}){ neon({s*1.7f,.1f,s*1.7f,2.9f},.48f,{60,255,110,255},.05f); neon({s*(1.8f+side*.15f),2.70f,s*(1.8f+side*.85f),2.70f},.48f,{190,60,255,255},.04f); }
            neon({-half,5.22f,half,5.22f},.44f,{60,255,110,255},.05f);
            words("VIPER SYNDICATE",0,4.05f,.62f,.85f,{80,255,90,255},NEON_ON,.05f);
            words("NIGHT VIPERS",0,3.15f,.62f,.34f,{200,80,255,255},NEON_ON,.025f);
            { std::vector<float3> s; for(int i=0;i<=28;i++){ const float q=i/28.f; s.push_back(at(-2.6f+5.2f*q,5.95f+sinf(q*15.7f)*.38f*(1-q*.4f),.46f)); } for(size_t i=1;i<s.size();i++) tube(F,{s[i-1],s[i]},.035f+.05f*i/28.f,.035f+.05f*(i+1)/28.f,6,{80,255,90,255},NEON_ON); }          // the viper
            neon({2.6f,5.95f,3.05f,6.25f,3.5f,6.05f,3.15f,5.95f,3.5f,5.75f,3.0f,5.65f,2.6f,5.95f},.46f,{80,255,90,255},.04f); neon({3.35f,5.93f,3.8f,5.93f,4.0f,6.08f},.46f,{255,40,80,255},.022f);
            for(float s:{-1.f,1.f}) tyres(s*(half-.55f),.75f,4);
            glow(0,2.8f,2.6f,v3(.12f,1.f,.36f),15,320); glow(-half*.65f,3.2f,1.8f,v3(.62f,.14f,1.f),9,180); glow(half*.65f,3.2f,1.8f,v3(.62f,.14f,1.f),9,180);
            member(-2.1f,.95f,{20,30,24,255},0); member(2.1f,.95f,{30,22,40,255},2);
            // two harbour cranes at the edge of the basin, the view from the door
            { float s=8; while(s<220&&M.height(m2.x+n.x*s,m2.y+n.z*s)>-.3f) s+=2; if(s<220){ const float3 red={},steelr={}; (void)red; (void)steelr;
                for(float u:{-34.f,30.f}){ const float cx=m2.x+n.x*(s+14)+t.x*u,cz=m2.y+n.z*(s+14)+t.z*u; const float3 c=v3(cx,-1.f,cz); Geo& C=O.bPlain[size_t(farBlock(simd_make_float2(cx,cz)))]; const u8x4 paint={176,84,40,255};
                    for(float a:{-5.f,5.f}) for(float b:{-4.f,4.f}) box(C,c+t*a+n*b+up*10.f,v3(.8f,20.f,.8f),yaw,paint,metal);
                    for(float b:{-4.f,4.f}) box(C,c+n*b+up*20.f,v3(11.2f,1.1f,.9f),yaw,paint,metal);
                    box(C,c+up*21.f,v3(3.f,1.6f,26.f),yaw,paint,metal); box(C,c+n*8.f+up*23.f,v3(2.6f,2.4f,3.4f),yaw,{60,66,74,255},metal);
                    tube(C,{c+n*-2.f+up*21.5f,c+n*-2.f+up*31.f},.22f,.18f,6,paint,metal); for(float e:{-13.f,10.f}) tube(C,{c+n*-2.f+up*31.f,c+n*e+up*21.8f},.06f,.06f,4,{50,52,56,255},metal);
                    for(float e:{-13.f,13.f}) box(C,c+n*e+up*22.1f,v3(.45f,.45f,.45f),yaw,{255,40,20,255},NEON_ON); box(C,c+n*-2.f+up*31.3f,v3(.5f,.5f,.5f),yaw,{255,40,20,255},NEON_ON);
                    for(float e:{-8.f,2.f}) box(C,c+n*e+up*20.1f,v3(1.4f,.3f,.9f),yaw,{255,214,150,255},NEON_ON);
                    O.lamps.push_back({make_float4(c+up*19.f,30),make_float4(v3(1.f,.66f,.30f)*500,0),make_float4(0,-1,0,-1)}); } } }
        } else {                                                                    // ASPHALT RATZ: a tagged warehouse, rusty tin and a fire in a drum
            slab(F,0,top*.5f,.10f,W,top,.20f,{128,124,118,255},matte);
            for(int i=0;i<90;i++){ const float u=(h01(i,11)-.5f)*(W-1.4f),v=.5f+h01(i,12)*3.9f,k=h01(i,13); slab(P,u,v,.205f+.001f*(i%7),.3f+h01(i,14)*1.1f,.08f+h01(i,15)*.5f,.01f,{uint8_t(92+50*k),uint8_t(90+46*k),uint8_t(86+40*k),255},matte); }
            static const u8x4 TAG[4]={{238,196,30,255},{32,168,206,255},{236,72,40,255},{150,64,170,255}};
            auto tag=[&](const char* w,float u,float v,float h,u8x4 fill,float lean){ const float3 right=normalize(t+up*lean); tubeText(F,w,at(u+.07f,v-.07f,.235f),right,h,{14,14,16,255},matte,.105f); tubeText(F,w,at(u,v,.29f),right,h,fill,gloss,.07f); };          // bubble letters over their own shadow
            tag("DWGZ",-half*.62f,1.45f,1.0f,TAG[1],.07f); tag("RATZ",half*.60f,1.55f,1.05f,TAG[0],-.06f); tag("AZB",-half*.28f,.75f,.55f,TAG[2],.14f); tag("SKID",half*.30f,.70f,.5f,TAG[3],.10f);
            slab(F,0,1.6f,.23f,3.4f,3.2f,.06f,{26,24,24,255},matte); for(int i=0;i<9;i++) slab(F,0,3.15f-i*.14f,.29f,3.3f,.11f,.05f,{132,136,140,255},metal); slab(F,0,.95f,.26f,3.2f,1.8f,.02f,{170,92,38,255},{0,40,30,255});
            for(float k=-half+.15f;k<half;k+=.34f){ const float3 a=at(k,3.65f,.22f),b=at(k+.34f,3.65f,.22f),c=at(k,3.25f,1.25f),e=at(k+.34f,3.25f,1.25f); const bool odd=int((k+half)/.34f)&1; quad(F,a,b,c,e,odd?u8x4{132,72,40,255}:u8x4{108,60,38,255},{60,170,0,0}); }          // rusty tin roof
            words("ASPHALT RATZ",0,4.35f,.34f,.80f,{255,122,20,255},NEON_ON,.05f);
            words("SCRAPERS",-4.9f,2.6f,.30f,.62f,{240,238,230,255},matte,.05f); words("DIRT & ASPHALT",4.9f,2.6f,.30f,.38f,{240,238,230,255},matte,.035f);
            ring(0,5.75f,.34f,.62f,.62f,{255,122,20,255},.045f); for(float s:{-1.f,1.f}){ neon({-1.0f*s,5.05f,1.0f*s,6.45f},.36f,{240,238,230,255},.05f); ring(s*1.08f,6.52f,.36f,.17f,.17f,{240,238,230,255},.03f); }          // crossed spanners
            { const float3 c=at(half-1.3f,0,1.4f); lathe(P,c,{simd_make_float2(.30f,0),simd_make_float2(.33f,.45f),simd_make_float2(.30f,.5f),simd_make_float2(.33f,.95f),simd_make_float2(.27f,.96f)},12,[&](int){ return u8x4{128,62,34,255}; },{90,150,0,0});
              for(int i=0;i<9;i++){ const float a=i*2.4f,r=.17f*h01(i,31); const float3 f=c+up*.9f+v3(cosf(a)*r,0,sinf(a)*r); tube(P,{f,f+up*(.25f+.4f*h01(i,32))},.08f,.005f,5,i%3?u8x4{255,120,14,255}:u8x4{255,214,60,255},NEON_ON); }
              glow(half-1.3f,1.7f,1.4f,v3(1.f,.40f,.06f),9,240); }
            tyres(-half+.6f,.75f,4); tyres(-half+1.35f,.70f,2);
            glow(0,3.0f,2.6f,v3(1.f,.48f,.12f),14,260); glow(-4.5f,3.2f,1.6f,v3(1.f,.86f,.64f),8,130);
            member(-2.2f,1.0f,{74,26,24,255},0); member(half-2.4f,1.5f,{52,40,30,255},2); member(half-.5f,1.9f,{28,28,30,255},1);
        }
        // a blade sign high above the door, seen from far down the street
        { static const char* const SHORT[4]={"AZB","KINGS","VIPERS","RATZ"}; static const u8x4 TONE[4]={{40,220,255,255},{255,196,70,255},{80,255,90,255},{255,122,20,255}};
          const int i=site.crew==CREW_APEX?0:site.crew==CREW_REDLINE?1:site.crew==CREW_PHANTOMS?2:3; const char* s=SHORT[i]; const int count=int(strlen(s)); const float step=.72f,tall=count*step+.4f,y0=7.2f,u=-half+.5f;
          const float wallTop=tall+y0;
          slab(F,u,y0+tall*.5f,.95f,.16f,tall,1.1f,{20,20,24,255},metal);
          for(float sd:{-1.f,1.f}){ const float3 side=t*sd,right=n*(-sd); for(int k=0;k<count;k++){ const char one[2]={s[k],0}; tubeText(F,one,at(u,wallTop-.55f-k*step,.95f)+side*.12f,right,.55f,TONE[i],NEON_ON,.04f); } }
          for(float e:{.40f,1.50f}) tube(F,{at(u,y0,e),at(u,wallTop,e)},.04f,.04f,5,TONE[i],NEON_ON); }
        // the gang's bikes, noses to the street, leaning on their stands
        { const float yawOut=atan2f(n.x,n.z); int k=0; for(float u:{-2.9f,-4.3f,-5.7f,2.9f,4.3f,5.7f}){ if(fabsf(u)>half-.9f) continue; const float3 p=at(u,0,2.05f); if(M.inHouse(p.x,p.z)) continue;
              O.things["bike:"+std::to_string(site.crew)].push_back({simd_make_float4(p.x,G.elevation(p.x,p.z)+.15f,p.z,1),simd_make_float4(yawOut+(u<0?.55f:-.55f)+(h01(k,41)-.5f)*.15f,0,0,.5f)}); k++; } }
        printf("nice: gang bar %d on %s (%.0f m of front) at %.0f, %.0f\n",site.crew,G.streetName(here.x+n.x*6,here.z+n.z*6).c_str(),len,m2.x,m2.y);
    }
}
