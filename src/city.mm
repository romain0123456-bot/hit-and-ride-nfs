// The night city: house fronts along the streets, shops and neon, lamps, side streets, a harbour, and a skyline behind it all.
#ifdef __APPLE__
#import <CoreText/CoreText.h>
#import <CoreGraphics/CoreGraphics.h>
#endif
#include "name.h"
#include "props.h"
#include "citygrid.h"
#include "math.h"
#include <algorithm>
static const float WALK=4.2f;                                                             // pavement between the verge and the house fronts
static const u8x4 STEEL={92,96,98,255}, DARK={26,27,29,255}, SM={200,90,0,0}, DM={120,130,0,0};
// ---------------------------------------------------------------- every glowing sign (all names invented), painted once into one picture
struct Tint { uint32_t h; float3 l; }; static const Tint NEON[9]={{0xFF2E88,{1,.10f,.34f}},{0x19E3FF,{.06f,.72f,1}},{0xFFB000,{1,.50f,.03f}},{0xFF2A1F,{1,.07f,.03f}},{0x35FF6B,{.08f,1,.22f}},{0x9B5CFF,{.38f,.14f,1}},{0xFFF1DC,{1,.86f,.64f}},{0x2F6BFF,{.06f,.20f,1}},{0xFF6A13,{1,.22f,.02f}}};
static const char*SHOP[20]={"NO SLEEP NOODLES","Last Call","BAD IDEA TATTOO","PAWN & GONE","EVERYTHING FRIED","The Wet Clutch","LUCKY PISTON ARCADE","Loud Eel Karaoke","CHAIN & SPROCKET","MIDNIGHT MART","Second Helpings","GOLDEN GASKET","GLASS JAW GYM","SOFT LANDING HELMETS","Wrong Speed Records","HOTEL INSOMNIA","COLD CUTS BARBER","DUMPLING DEPARTMENT","LOST KEYS LOCKSMITH","SPARE PARTS DINER"};
static const char*BLADE[16]={"HOTEL","NOODLES","BAR","ARCADE","KARAOKE","TATTOO","PAWN","DINER","GARAGE","24 HOURS","CLUB","SUSHI","PIZZA","CINEMA","ROOMS","BILLIARDS"}; static const int BLADEC[16]={3,2,0,1,5,3,4,8,2,6,0,1,3,2,7,4};
static const char*BIG[8][2]={{GAME_NAME,"OWN THE STREETS."},{"APEX TUNING","STAGE 3 ECU & NOS"},{"MIDNIGHT GARAGE","CUSTOM NEON & PAINT"},{"REDLINE SYNDICATE","HARBOUR SPRINT TONIGHT"},{"IRON JACKALS","QUARTER MILE KINGS"},{"NEON PHANTOMS","MARKET TOUGE CREW"},{"NITRO EXPRESS","FULL THROTTLE ALL NIGHT"},{"BAYVIEW SOUND","98.5 FM UNDERGROUND"}};
static const char*WAY[4][2]={{"HARBOUR BLVD","OLD TOWN"},{"DOWNTOWN","NEON MARKET"},{"PORT DOCKS","EL-WAY EXP"},{"BAYVIEW VILLAGE","ROUTE 99 EAST"}};
static R4 shopR(int i){ return {(i%4)*.25f+.001f,(i/4)*96/2048.f+.001f,(i%4)*.25f+.249f,((i/4)*96+96)/2048.f-.001f}; } static R4 bladeR(int i){ return {i/16.f+.001f,.25f,i/16.f+.0615f,.4995f}; } static R4 bigR(int i){ return {(i%4)*.25f,(1024+(i/4)*256)/2048.f,(i%4)*.25f+.25f,(1280+(i/4)*256)/2048.f}; } static R4 wayR(int i){ return {i*.25f,.75f,i*.25f+.25f,.875f}; } static const R4 ARR={.001f,.876f,.124f,.999f}, ARL={.124f,.876f,.001f,.999f};
#ifdef __APPLE__
id<MTLTexture> paintNeon(id<MTLDevice> d,id<MTLCommandQueue> q,const std::string&root){
    const int S=2048; std::vector<uint8_t> px(S*S*4,0); CGColorSpaceRef cs=CGColorSpaceCreateWithName(kCGColorSpaceSRGB); CGContextRef c=CGBitmapContextCreate(px.data(),S,S,8,S*4,cs,kCGImageAlphaPremultipliedLast); CGContextTranslateCTM(c,0,S); CGContextScaleCTM(c,1,-1);
    auto C=[](uint32_t h,float a=1){ return CGColorCreateSRGB((h>>16&255)/255.,(h>>8&255)/255.,(h&255)/255.,a); }; auto fill=[&](uint32_t h,CGRect r){ CGColorRef k=C(h); CGContextSetFillColorWithColor(c,k); CGContextFillRect(c,r); CGColorRelease(k); };
    auto font=[&](const char*f){ NSData*fd=[NSData dataWithContentsOfFile:[NSString stringWithFormat:@"%s/assets/fonts/%s.ttf",root.c_str(),f]]; return CTFontManagerCreateFontDescriptorFromData((__bridge CFDataRef)fd); }; CTFontDescriptorRef F[4]={font("Bungee-Regular"),font("Monoton-Regular"),font("Pacifico-Regular"),font("BarlowCondensed-BlackItalic")};
    // mode 0 = flat letters, 1 = glowing letters, 2 = a glass tube bent round every letter
    auto text=[&](const char*s,int f,float x,float y,float size,uint32_t h,float maxw,int mode){ CTFontRef ft=CTFontCreateWithFontDescriptor(F[f],size,nullptr); auto line=[&](CGColorRef k,float stroke){ NSMutableDictionary*at=[@{(id)kCTFontAttributeName:(__bridge id)ft,(id)kCTForegroundColorAttributeName:(__bridge id)k,(id)kCTStrokeColorAttributeName:(__bridge id)k} mutableCopy]; if(stroke>0) at[(id)kCTStrokeWidthAttributeName]=@(stroke); return CTLineCreateWithAttributedString((__bridge CFAttributedStringRef)[[NSAttributedString alloc]initWithString:@(s) attributes:at]); };
        uint32_t hot=((h>>16&255)*2+3*255)/5<<16|((h>>8&255)*2+3*255)/5<<8|((h&255)*2+3*255)/5; CGColorRef k0=C(h),k1=C(hot); CTLineRef l=line(k0,mode==2?7.5f:0); CGFloat asc,desc; double w=CTLineGetTypographicBounds(l,&asc,&desc,0); float sc=w>maxw?maxw/w:1; CGContextSaveGState(c); CGContextTranslateCTM(c,x-w*sc/2,y); CGContextScaleCTM(c,sc,-1); if(mode){ CGContextSetShadowWithColor(c,CGSizeMake(0,0),size*.42f,k0); for(int i=0;i<2;i++){ CGContextSetTextPosition(c,0,0); CTLineDraw(l,c); } CGContextSetShadowWithColor(c,CGSizeMake(0,0),size*.12f,k0); } CGContextSetTextPosition(c,0,0); CTLineDraw(l,c); if(mode){ CGContextSetShadowWithColor(c,CGSizeMake(0,0),0,nullptr); CTLineRef m=line(k1,mode==2?2.6f:0); if(mode==2){ CGContextSetTextPosition(c,0,0); CTLineDraw(m,c); } CFRelease(m); } CGContextRestoreGState(c); CFRelease(l); CFRelease(ft); CGColorRelease(k0); CGColorRelease(k1); };
    for(int i=0;i<20;i++){ float x=(i%4)*512,y=(i/4)*96; int k=int(h01(i,77)*9), m=i%3; bool script=SHOP[i][1]>='a'; CGContextSaveGState(c); CGContextClipToRect(c,CGRectMake(x,y,512,96)); if(m==0&&!script){ fill(i%2?0xFFE9C0:0xFFC21A,CGRectMake(x,y,512,96)); fill(0x7A1208,CGRectMake(x,y+84,512,6)); text(SHOP[i],0,x+256,y+66,56,i%2?0xB01208:0x1A0F08,470,0); } else { fill(0x07070A,CGRectMake(x,y,512,96)); text(SHOP[i],script?2:0,x+256,y+(script?64:68),script?58:56,NEON[k].h,452,m==1&&!script?2:1); CGColorRef b=C(NEON[(k+3)%9].h); CGContextSetStrokeColorWithColor(c,b); CGContextSetLineWidth(c,3); CGContextSetShadowWithColor(c,CGSizeMake(0,0),12,b); CGContextStrokeRect(c,CGRectMake(x+9,y+9,494,78)); CGContextSetShadowWithColor(c,CGSizeMake(0,0),0,nullptr); CGColorRelease(b); } CGContextRestoreGState(c); }
    for(int i=0;i<16;i++){ float x=i*128,y=512; CGContextSaveGState(c); CGContextClipToRect(c,CGRectMake(x,y,128,512)); bool lit=i%4==1; uint32_t h=NEON[BLADEC[i]].h; fill(lit?h:0x08080B,CGRectMake(x,y,128,512)); int n=int(strlen(BLADE[i])); float st=std::min(100.f,460.f/n), sz=std::min(96.f,st*1.02f); for(int j=0;j<n;j++){ char s[2]={BLADE[i][j],0}; float yy=y+256-(n*st)/2+st*(j+.86f); if(s[0]!=' ') text(s,0,x+64,yy,sz,lit?0x120A08:h,96,lit?0:i%3==0?2:1); } if(!lit){ CGColorRef b=C(NEON[(BLADEC[i]+2)%9].h); CGContextSetStrokeColorWithColor(c,b); CGContextSetLineWidth(c,4); CGContextSetShadowWithColor(c,CGSizeMake(0,0),14,b); CGContextStrokeRect(c,CGRectMake(x+10,y+10,108,492)); CGContextSetShadowWithColor(c,CGSizeMake(0,0),0,nullptr); CGColorRelease(b); } CGContextRestoreGState(c); }
    const uint32_t bg[8]={0xFF4F00,0x101820,0xE8B500,0x3A1410,0x0B3A44,0x1B0E33,0xB3140C,0xF1EDE4}, fg[8]={0xFFFFFF,0xFFC21A,0x14100A,0xFFD9A0,0xFFFFFF,0xFF2E88,0xFFF1DC,0x141210}, sm[8]={0x141210,0xFFFFFF,0xB3200E,0xFF6A13,0x19E3FF,0x19E3FF,0xFFC21A,0xFF4F00}; for(int i=0;i<8;i++){ float x=(i%4)*512,y=1024+(i/4)*256; CGContextSaveGState(c); CGContextClipToRect(c,CGRectMake(x,y,512,256)); fill(bg[i],CGRectMake(x,y,512,256)); CGColorRef k=C(sm[i],.55f); CGContextSetFillColorWithColor(c,k); CGContextBeginPath(c); CGPoint p[4]={{x+330,y},{x+420,y},{x+250,y+256},{x+160,y+256}}; CGContextAddLines(c,p,4); CGContextFillPath(c); CGColorRelease(k); text(BIG[i][0],3,x+256,y+146,118,fg[i],470,0); fill(sm[i],CGRectMake(x+26,y+172,460,5)); text(BIG[i][1],3,x+256,y+222,46,fg[i],440,0); CGContextRestoreGState(c); }
    for(int i=0;i<4;i++){ float x=i*512,y=1536; fill(0x05603A,CGRectMake(x,y,512,256)); CGContextSetRGBStrokeColor(c,1,1,1,1); CGContextSetLineWidth(c,7); CGContextStrokeRect(c,CGRectMake(x+10,y+10,492,236)); for(int j=0;j<2;j++){ float yy=y+100+j*104; text(WAY[i][j],3,x+286,yy,84,0xFFFFFF,360,0); CGContextSetRGBFillColor(c,1,1,1,1); CGContextBeginPath(c); float ax=x+68,ay=yy-30; if(j){ CGPoint p[7]={{ax-34,ay-9},{ax+4,ay-9},{ax+4,ay-28},{ax+36,ay},{ax+4,ay+28},{ax+4,ay+9},{ax-34,ay+9}}; CGContextAddLines(c,p,7); } else { CGPoint p[7]={{ax-9,ay+34},{ax-9,ay-4},{ax-28,ay-4},{ax,ay-36},{ax+28,ay-4},{ax+9,ay-4},{ax+9,ay+34}}; CGContextAddLines(c,p,7); } CGContextFillPath(c); } }
    { float y=1792; fill(0x060403,CGRectMake(0,y,256,256)); CGContextSetRGBFillColor(c,1,.60,.03,1); for(int j=0;j<13;j++)for(int i=0;i<13;i++){ int a=i-(6-abs(j-6)); if(a>=2&&a<=5) CGContextFillEllipseInRect(c,CGRectMake(12+i*18,y+11+j*18,14,14)); } }        // an arrow of lamps
    MTLTextureDescriptor*t=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm_sRGB width:S height:S mipmapped:YES]; id<MTLTexture> x=[d newTextureWithDescriptor:t]; [x replaceRegion:MTLRegionMake2D(0,0,S,S) mipmapLevel:0 withBytes:px.data() bytesPerRow:S*4]; id<MTLCommandBuffer> cb=[q commandBuffer]; id<MTLBlitCommandEncoder> b=[cb blitCommandEncoder]; [b generateMipmapsForTexture:x]; [b endEncoding]; [cb commit]; CGContextRelease(c); CGColorSpaceRelease(cs); for(auto f:F) CFRelease(f); return x;
}
#elif defined(__linux__)
#include "../linux/paint_neon.h"
#else
#include "../win/paint_neon.h"
#endif

// ---------------------------------------------------------------- one house
struct Spec { int style=0, mat=0, nf=5, gk=1, recess=18, seed=0, unit=1; float fh=3.3f, bay=2.8f, ww=.5f, wh=.56f, sill=.24f, gh=4.4f, lit=.45f; float3 tint=v3(.8f,.8f,.8f); };
static u8x4 pack(float3 l,int a){ auto k=[](float v){ return uint8_t(std::clamp(sqrtf(std::max(v,0.f)),0.f,1.f)*255); }; return {k(l.x),k(l.y),k(l.z),uint8_t(a)}; }
static float3 along(float3 n){ return v3(-n.z,0,n.x); } static float yawOf(float3 t){ return atan2f(-t.z,t.x); }
static void wall(Geo&g,float3 a,float3 b,float y0,float y1,float base,int bays,const Spec&s,bool shops){
    float3 d=b-a; d.y=0; float len=length(d); d/=len; float3 n=v3(d.z,0,-d.x); uint32_t k=uint32_t(g.v.size()); auto B=[](float v){ return uint8_t(std::clamp(v,0.f,255.f)+.5f); };
    for(int i=0;i<4;i++){ float3 p=i&1?b:a; float y=i>>1?y1:y0; Vtx v={}; v.p={p.x,y,p.z}; v.n={n.x,n.y,n.z}; v.uv={i&1?float(bays):0.f,y-base}; v.col=pack(s.tint,s.style|s.unit<<4); v.jn={uint8_t(s.seed),B(s.lit*255),B(s.fh*50),B(len/bays*25)}; v.wt={B(s.ww*255),B(s.wh*255),B(s.gh*25),uint8_t(shops?s.gk:0)}; v.mr={uint8_t(s.nf),uint8_t(s.recess),uint8_t(s.mat),B(s.sill*255)}; g.v.push_back(v); }
    uint32_t t[6]={k,k+1,k+2,k+1,k+3,k+2}; g.i.insert(g.i.end(),t,t+6);
}
static void quad(Geo&g,float3 a,float3 b,float3 c,float3 d,u8x4 col,u8x4 mr){ float3 n=normalize(cross(b-a,c-a)); uint32_t k=uint32_t(g.v.size()); for(float3 p:{a,b,c,d}){ Vtx v={}; v.p={p.x,p.y,p.z}; v.n={n.x,n.y,n.z}; v.col=col; v.mr=mr; g.v.push_back(v); } uint32_t t[6]={k,k+1,k+2,k+1,k+3,k+2}; g.i.insert(g.i.end(),t,t+6); }
static int baysOf(float w,const Spec&s){ int u=std::max(1,int(roundf(6.4f/s.bay))); return std::max(1,int(roundf(w/s.bay/u)))*u; }
static float heightOf(const Spec&s){ return s.gh+s.nf*s.fh+.9f; }
static void house(Geo&F,Geo&P,float3 c,float3 n,float w,float dep,Spec s,bool close,float foot=7){                                          // c = middle of the front, at street level; n = towards the street
    float3 t=along(n), A=c-t*(w/2), B=c+t*(w/2), C=B-n*dep, D=A-n*dep; float H=heightOf(s), y0=c.y-foot, y1=c.y+H; s.unit=std::clamp(int(roundf(6.4f/s.bay)),1,15); int nb=baysOf(w,s), nd=std::max(1,int(roundf(dep/s.bay))); auto R=[&](int k){ return h01(s.seed*31+k,int(w*10)+k*3); };
    wall(F,A,B,y0,y1,c.y,nb,s,close); Spec z=s; z.lit*=.8f; wall(F,B,C,y0,y1,c.y,nd,z,close&&s.gk==2); wall(F,C,D,y0,y1,c.y,nb,z,false); wall(F,D,A,y0,y1,c.y,nd,z,close&&s.gk==2);
    { uint32_t k=uint32_t(F.v.size()); for(float3 p:{A,B,D,C}){ Vtx v={}; v.p={p.x,y1-.6f,p.z}; v.n={0,1,0}; v.col=pack(s.tint,s.style); F.v.push_back(v); } uint32_t q[6]={k,k+1,k+2,k+1,k+3,k+2}; F.i.insert(F.i.end(),q,q+6); }
    float yw=yawOf(t); float3 mid=c-n*(dep/2); u8x4 st=pack(s.style==2?v3(.03f,.032f,.036f):s.tint*.34f+v3(.05f,.05f,.05f),255), sm={uint8_t(s.style==2?160:0),uint8_t(s.style==2?90:190),0,0};
    if(!close){ if(s.style!=2) box(P,mid+v3(0,H,0),v3(w+.5f,.4f,dep+.5f),yw,st,sm); return; }
    if(s.style==0||s.style==3){ float o=s.mat==0?.42f:.20f; box(P,mid+v3(0,H-.10f,0),v3(w+2*o,.36f,dep+2*o),yw,st,sm); if(s.mat==0){ box(P,c+n*.16f+v3(0,H-.62f,0),v3(w+.3f,.22f,.5f),yw,st,sm); for(float x=-w/2+.4f;x<w/2;x+=.8f) box(P,c+t*x+n*.20f+v3(0,H-.42f,0),v3(.24f,.3f,.42f),yw,st,sm); } box(P,c+n*.08f+v3(0,s.gh-.10f,0),v3(w+.1f,.34f,.36f),yw,st,sm);
        if(s.mat!=0) for(int k=1;k<=s.nf;k++) box(P,c+n*.06f+v3(0,s.gh+k*s.fh,0),v3(w+.06f,.13f,.30f),yw,st,sm); else for(int k=2;k<s.nf;k+=2) box(P,c+n*.05f+v3(0,s.gh+k*s.fh,0),v3(w+.06f,.18f,.24f),yw,st,sm); }
    else if(s.style==1){ box(P,mid+v3(0,H-.10f,0),v3(w+.3f,.5f,dep+.3f),yw,st,sm); for(int k=0;k<=s.nf;k++) box(P,c+n*.11f+v3(0,s.gh+k*s.fh,0),v3(w+.1f,.42f,.40f),yw,st,sm); }
    else { bool fins=R(5)<.55f; if(fins) for(int k=0;k<=nb;k++) box(P,c+t*(w*(float(k)/nb-.5f))+n*.14f+v3(0,(H+s.gh)/2,0),v3(.09f,H-s.gh,.34f),yw,st,sm); box(P,c+n*.3f+v3(0,s.gh-.3f,0),v3(w+.4f,.45f,.9f),yw,st,sm); }
    // things on the roof
    if(R(7)<.6f){ float x=(R(8)-.5f)*w*.5f; box(P,mid+t*x+v3(0,H+1.0f,0),v3(3.4f,3.2f,3.0f),yw,st,sm); if(s.style==0&&R(9)<.6f){ float3 b=mid-t*x+v3(0,H+1.6f,0); lathe(P,b,{simd_make_float2(0,0),simd_make_float2(1.5f,0),simd_make_float2(1.45f,2.7f),simd_make_float2(.1f,3.7f)},14,[](int){return u8x4{72,52,38,255};},{0,220,0,0}); for(int k=0;k<4;k++) box(P,b+v3(k&1?1.f:-1.f,-1.1f,k>>1?1.f:-1.f),v3(.14f,2.2f,.14f),yw,DARK,DM); } }
}
// shops at street level: name boards, awnings, signs that stick out over the pavement
static void shopfront(Geo&P,Geo&E,std::vector<Light>&L,float3 c,float3 n,float w,const Spec&s,bool busy,float&lastLight,float here){
    float3 t=along(n); float yw=yawOf(t); int un=std::clamp(int(roundf(6.4f/s.bay)),1,15), nb=baysOf(w,s), units=nb/un; float W=w/units, top=std::min(s.gh-1.15f,3.05f); auto R=[&](int u,int k){ return h01(s.seed*53+u*7+k*101,k*13+u); };
    for(int u=0;u<units;u++){ bool open=h01(u+s.seed*17,3)<.72f; float x=(u+.5f)*W-w/2; float3 q=c+t*x; if(open){ int id=int(R(u,1)*20); float bw=std::min(W-.5f,4.6f), bh=bw/5.33f; box(P,q+n*.10f+v3(0,top+.12f+bh/2,0),v3(bw+.10f,bh+.10f,.16f),yw,DARK,DM); board(E,q+n*.19f+v3(0,top+.12f+bh/2,0),bw,bh,t,v3(0,1,0),shopR(id),{uint8_t(R(u,2)<.12f?1:0),uint8_t(R(u,3)*255),uint8_t(s.seed%3?46:60),0});
            if(R(u,4)<.34f){ float d=1.35f, y=top+.06f; u8x4 c0=pack(R(u,5)<.5f?v3(.30f,.02f,.015f):v3(.01f,.10f,.07f),255), c1={214,206,188,255}; int m=int((W-.6f)/.5f); for(int k=0;k<m;k++){ float a=-(m*.5f)/2+k*.5f; float3 A=q+t*a+v3(0,y,0),B=A+t*.5f,o=n*d-v3(0,.55f,0); quad(P,A,B,A+o,B+o,k&1?c1:c0,{0,200,0,0}); quad(P,A+o,B+o,A+o-v3(0,.24f,0),B+o-v3(0,.24f,0),k&1?c1:c0,{0,200,0,0}); } }
            if(here-lastLight>13){ lastLight=here; float3 k=NEON[int(h01(id,77)*9)].l*.5f+v3(1,.80f,.58f)*.5f; L.push_back({make_float4(q+n*1.5f+v3(0,2.5f,0),9),make_float4(k*26,0),make_float4(0,-1,0,-1)}); } } }
    int m=busy?1+int(R(90,6)*2.4f):R(90,6)<.45f?1:0; for(int k=0;k<m;k++){ int id=int(R(k,7)*16); float x=(R(k,8)-.5f)*(w-2), y=s.gh+2.3f+k*4.7f*(R(k,9)<.6f)+R(k,10)*1.6f, bw=1.12f, bh=4.48f; if(y+bh/2>heightOf(s)+2) continue; float3 q=c+t*x+n*(.42f+bw/2)+v3(0,y,0); uint8_t f=R(k,11)<.16f?1:0, i=uint8_t(R(k,12)*255); box(P,q,v3(.18f,bh+.12f,bw+.12f),yw,DARK,DM); board(E,q+t*.10f,bw,bh,-n,v3(0,1,0),bladeR(id),{f,i,52,0}); board(E,q-t*.10f,bw,bh,n,v3(0,1,0),bladeR(id),{f,i,52,0}); for(int z=-1;z<=1;z+=2) box(P,c+t*x+n*.3f+v3(0,y+z*1.7f,0),v3(.06f,.06f,.7f),yw,DARK,DM); if(k==0) L.push_back({make_float4(q+n*.8f-v3(0,1.2f,0),12.5f),make_float4(NEON[BLADEC[id]].l*52,0),make_float4(0,-1,0,-1)}); }
}
static void escape(Geo&P,float3 c,float3 n,float x,const Spec&s){                       // iron stairs outside an old brick house
    float3 t=along(n); float yw=yawOf(t); u8x4 k={30,30,32,255}, m={90,150,0,0}; const float w=4.4f,d=1.15f; float3 b=c+t*x+n*(d/2+.05f); for(int f=1;f<s.nf;f++){ float y=s.gh+f*s.fh+.02f; float3 q=b+v3(0,y,0); box(P,q,v3(w,.05f,d),yw,k,m); for(float h:{.52f,1.02f}){ box(P,q+n*(d/2)+v3(0,h,0),v3(w,.035f,.035f),yw,k,m); for(int z=-1;z<=1;z+=2) box(P,q+t*(z*w/2)+v3(0,h,0),v3(.035f,.035f,d),yw,k,m); } for(int i=0;i<=11;i++) box(P,q+t*(w*(i/11.f-.5f))+n*(d/2)+v3(0,.52f,0),v3(.022f,1.02f,.022f),yw,k,m);
        if(f+1<s.nf){ float sg=f&1?1:-1; float3 a=q+t*(-sg*1.5f)+n*.25f, e=q+t*(sg*1.35f)+n*.25f+v3(0,s.fh,0); for(int z=-1;z<=1;z+=2) tube(P,{a+n*(z*.28f),e+n*(z*.28f)},.035f,.035f,5,k,m); for(int i=1;i<11;i++) box(P,a+(e-a)*(i/11.f),v3(.24f,.03f,.56f),yw,k,m); } }
}
// ---------------------------------------------------------------- what kind of house stands where
static int district(float f){ return f<.16f||f>.95f?0:f<.34f?1:f<.54f?2:f<.72f?3:4; }        // harbour boulevard, old town, downtown core, neon market, port docks
static Spec specFor(int d,int seed,bool tall=false){
    auto R=[&](int k){ return h01(seed*13+k*3,seed*7+k*5+1); }; Spec s; s.seed=int(R(0)*255);
    const float3 pastel[6]={v3(.78f,.70f,.56f),v3(.44f,.56f,.54f),v3(.74f,.50f,.38f),v3(.62f,.63f,.68f),v3(.80f,.76f,.70f),v3(.42f,.46f,.40f)};
    auto brick=[&]{ s.style=0; s.mat=0; s.nf=4+int(R(1)*3.6f); s.fh=3.2f+.3f*R(2); s.bay=2.3f+.9f*R(3); s.ww=.44f+.10f*R(4); s.wh=.56f; s.sill=.22f; s.gh=4.4f; s.recess=20; s.lit=.40f; s.tint=R(5)<.7f?v3(.86f,.84f,.82f)*(.70f+.4f*R(6)):R(5)<.86f?v3(.9f,.9f,.9f):v3(.42f,.40f,.40f); };
    auto plaster=[&]{ s.style=0; s.mat=R(7)<.6f?1:3; s.nf=6+int(R(1)*7); s.fh=2.9f+.3f*R(2); s.bay=2.2f+1.1f*R(3); s.ww=.56f+.14f*R(4); s.wh=.52f; s.sill=.30f; s.gh=4.5f; s.recess=13; s.lit=.46f; s.tint=pastel[int(R(5)*6)]*(.65f+.35f*R(6)); };
    auto office=[&]{ s.style=1; s.mat=2; s.nf=8+int(R(1)*12); s.fh=3.6f; s.bay=5.4f; s.ww=.94f; s.wh=.50f; s.sill=.27f; s.gh=5.4f; s.recess=24; s.lit=.34f; s.gk=R(8)<.5f?2:1; s.tint=v3(.66f,.66f,.68f)*(.6f+.5f*R(6)); };
    auto glass=[&]{ s.style=2; s.mat=2; s.nf=16+int(R(1)*26); s.fh=3.9f; s.bay=1.5f+R(3)*1.6f; s.ww=1; s.wh=.76f; s.sill=.20f; s.gh=6.6f; s.recess=5; s.lit=.30f; s.gk=2; s.tint=R(5)<.5f?v3(.10f,.14f,.17f):v3(.12f,.12f,.12f); };
    auto shed=[&]{ s.style=R(8)<.5f?3:0; s.mat=R(7)<.5f?0:2; s.nf=1+int(R(1)*2.6f); s.fh=4.4f; s.bay=5.6f; s.ww=.62f; s.wh=.34f; s.sill=.50f; s.gh=5.2f; s.recess=22; s.lit=.22f; s.gk=1; s.tint=v3(.62f,.58f,.54f)*(.6f+.4f*R(6)); };
    float r=R(9); switch(d){ case 0: r<.45f?plaster():r<.75f?office():glass(); if(s.style==0) s.nf+=3; s.gk=2; break; case 1: r<.74f?brick():plaster(); break; case 2: r<.62f?glass():r<.92f?office():brick(); break; case 3: r<.72f?plaster():r<.9f?brick():office(); break; default: r<.55f?shed():r<.85f?brick():office(); if(s.style==1) s.nf=std::min(s.nf,9); } if(tall&&s.style==0) s.nf+=2; return s;
}
struct Occ { static constexpr int N=2600; std::vector<uint8_t> g=std::vector<uint8_t>(size_t(N)*N,0); uint8_t*at(float x,float z){ int i=int(x/2+N/2),j=int(z/2+N/2); static uint8_t full; full=1; return i<0||j<0||i>=N||j>=N?&full:&g[size_t(j)*N+i]; } };
template<class F> static bool overRect(float3 c,float3 t,float3 n,float w,float dep,F f){ int a=std::max(2,int(w/1.8f)),b=std::max(2,int(dep/1.8f)); for(int j=0;j<=b;j++)for(int i=0;i<=a;i++){ float3 p=c+t*(w*(float(i)/a-.5f))-n*(dep*j/b); if(!f(p)) return false; } return true; }

bool cityBend(const Track&T,int i,int side){ float sg=side?1:-1; for(int q=-14;q<=14;q+=2) if(T.curv[T.wrap(i+q)]*sg<-1/85.f) return true; return false; }
static void barriers(const Track&T,int c,Geo&P,Geo&E){                                       // concrete on tight outside bends, low railing only at harbour edge, open urban curbs everywhere else
    const float prof[8][2]={{-.05f,-.15f},{-.05f,.08f},{.12f,.32f},{.19f,.92f},{.35f,.92f},{.42f,.32f},{.60f,.08f},{.60f,-.15f}}; const float bar=T.bar(); int i0=c*100,i1=std::min(T.n,i0+100);
    for(int s=0;s<2;s++){ float sd=s?1:-1; for(int i=i0;i<i1;i+=2){ bool con=cityBend(T,i,s), nx=cityBend(T,i+2,s); float s0=i*T.ds,s1=(i+2)*T.ds; float3 a=T.at(s0,sd*bar),b=T.at(s1,sd*bar),oa=normalize(T.at(s0,sd*(bar+1))-a),ob=normalize(T.at(s1,sd*(bar+1))-b); oa.y=ob.y=0;
            if(con){ bool red=(i/2)%2; u8x4 col=red?u8x4{168,40,26,255}:u8x4{208,204,196,255}; for(int k=0;k<7;k++){ float3 p[4]={a+oa*prof[k][0]+v3(0,prof[k][1],0),b+ob*prof[k][0]+v3(0,prof[k][1],0),a+oa*prof[k+1][0]+v3(0,prof[k+1][1],0),b+ob*prof[k+1][0]+v3(0,prof[k+1][1],0)}; float3 n=oa*-(prof[k+1][1]-prof[k][1])+v3(0,prof[k+1][0]-prof[k][0],0); n=normalize(n); uint32_t q=uint32_t(P.v.size()); for(int j=0;j<4;j++){ Vtx v={}; v.p={p[j].x,p[j].y,p[j].z}; v.n={n.x,n.y,n.z}; v.col=col; v.mr={0,uint8_t(120+h01(i,k)*40),0,0}; P.v.push_back(v); } uint32_t t[6]={q,q+1,q+2,q+1,q+3,q+2}; P.i.insert(P.i.end(),t,t+6); } }
            else if(a.z<-518.f){ u8x4 gv={150,154,156,255}; for(float h:{1.04f,.62f,.24f}){ float r=h>1?.034f:.022f; tube(P,{a+oa*.05f+v3(0,h,0),(nx?b:b)+ob*.05f+v3(0,h,0)},r,r,6,gv,{230,95,0,0}); } float yw=T.dir(i); box(P,a+oa*.05f+v3(0,.48f,0),v3(.06f,1.15f,.07f),yw,gv,{230,100,0,0}); } } }
    for(int i=(i0+8)/9*9;i<i1;i+=9){ float cv=T.curv[i]; if(fabsf(cv)>1/70.f){ float sd=cv>0?-1:1; float3 p=T.at(i*T.ds,sd*(bar+.95f)); float th=T.dir(i)+sd*.45f; float3 rt=v3(cosf(th),0,-sinf(th)), bk=v3(sinf(th),0,cosf(th)); box(P,p+v3(0,1.62f,0)+bk*.05f,v3(1.16f,1.16f,.10f),th,DARK,DM); board(E,p+v3(0,1.62f,0)-bk*.01f,1.08f,1.08f,rt,v3(0,1,0),cv>0?ARR:ARL,{0,uint8_t(i),30,0}); for(int z=-1;z<=1;z+=2) box(P,p+rt*(z*.4f)+v3(0,.5f,0),v3(.06f,1.3f,.06f),th,STEEL,SM); } }
}
static void lamp(Geo&P,std::vector<Light>&L,float3 p,float3 in,float reach,float3 col,float power){ float yw=yawOf(in); u8x4 k={44,50,48,255}; const float H=8.6f; tube(P,{p-v3(0,.3f,0),p+v3(0,1.1f,0)},.13f,.12f,10,k,DM); tube(P,{p+v3(0,1.1f,0),p+v3(0,H-1,0),p+in*.25f+v3(0,H-.35f,0),p+in*.9f+v3(0,H,0),p+in*reach+v3(0,H+.12f,0)},.075f,.045f,10,k,DM); float3 h=p+in*(reach+.30f)+v3(0,H+.12f,0); box(P,h,v3(.95f,.10f,.34f),yw,k,DM); box(P,h-v3(0,.065f,0),v3(.74f,.04f,.24f),yw,pack(col,255),{0,60,150,255}); L.push_back({make_float4(h-v3(0,.25f,0),28),make_float4(col*power,0),make_float4(0,-1,0,.10f)}); }

void buildCity(const Track&T,CityGeo&O){
    const CityGrid& G=cityGrid();
    const int C=(T.n+99)/100, BC=20, BN=BC*BC;
    for(auto*v:{&O.plain,&O.signs,&O.front,&O.neon}) v->assign(C,{});
    for(auto*v:{&O.bPlain,&O.bFront,&O.bNeon}) v->assign(BN,{});
    const int sd0=T.def.seed;
    const float3 SOD=v3(1,.66f,.36f), COOL=v3(1,.82f,.58f);
    auto R=[&](int k,int s){ return h01(k*3+s*1009,s*17+sd0*5+k); };
    auto blk=[&](float3 p){ int i=std::clamp(int((p.x+2400)/300),0,BC-1), j=std::clamp(int((p.z+2400)/240),0,BC-1); return j*BC+i; };

    int bldCount=0;
    // Helper: fill a straight building frontage from (ax,az) to (bx,bz) with outward street normal n
    auto buildFrontage=[&](float ax,float az,float bx,float bz,float3 n,int dt,int seedBase,bool isMain){
        const float dx=bx-ax, dz=bz-az, totalLen=hypotf(dx,dz);
        if(totalLen<18.f) return;
        const float ux=dx/totalLen, uz=dz/totalLen;
        float pos=2.5f, lastL=-99.f;
        int k=0;
        const int specDt = (dt==5)?0:dt;
        while(pos<totalLen-14.f){
            k++;
            const int seed=seedBase*41+k*7+sd0*19;
            Spec sp=specFor(specDt,seed,dt==2);
            float w = (dt==2)?(22.f+14.f*R(seed,1)):(dt==3)?(16.f+12.f*R(seed,1)):(dt==4)?(24.f+16.f*R(seed,1)):(18.f+14.f*R(seed,1));
            if(pos+w>totalLen-2.f) w=totalLen-2.f-pos;
            if(w<11.f) break;
            float dep = (dt==2)?26.f:(18.f+7.f*R(seed,2));
            const float mid=pos+w*.5f;
            float3 c=v3(ax+ux*mid, G.elevation(ax+ux*mid,az+uz*mid)+.18f, az+uz*mid);
            int bk=blk(c);
            if(sp.style==2&&dt==2&&R(seed,3)<.55f){
                Spec pod=sp; pod.nf=2+int(R(seed,4)*2);
                house(O.bFront[bk],O.bPlain[bk],c,n,w,dep,pod,true);
                float3 up=c-n*4.f+v3(0,heightOf(pod)-.5f,0);
                sp.gk=0; sp.gh=1;
                house(O.bFront[bk],O.bPlain[bk],up,n,w*.76f,dep*.72f,sp,false,.2f);
            } else {
                house(O.bFront[bk],O.bPlain[bk],c,n,w,dep,sp,true);
            }
            bldCount++;
            if(sp.gk==1 && (isMain || R(seed,5)<.72f)){
                shopfront(O.bPlain[bk],O.bNeon[bk],O.lamps,c,n,w,sp,dt==3||(dt==1&&R(seed,6)<.45f),lastL,mid);
            } else if(mid-lastL>22.f && sp.gk==2){
                lastL=mid;
                O.lamps.push_back({make_float4(c+n*1.8f+v3(0,3.6f,0),12),make_float4(v3(1,.78f,.52f)*36,0),make_float4(0,-1,0,-1)});
            }
            if(sp.style==0&&sp.mat==0&&dt==1&&w>12.f&&R(seed,7)<.45f)
                escape(O.bPlain[bk],c,n,(R(seed,8)-.5f)*(w-6.f),sp);
            if((dt==2||dt==0||dt==5)&&sp.style==2&&R(seed,9)<.55f){
                int ci=int(R(seed,10)*9); u8x4 col=pack(NEON[ci].l,255);
                float3 t=along(n); float H=heightOf(sp)+(dt==2?4.f:0.f);
                for(int e=-1;e<=1;e+=2) box(O.bPlain[bk],c+t*(e*(w/2+.06f))+n*.10f+v3(0,sp.gh+(H-sp.gh)*.32f+2.5f,0),v3(.16f,(H-sp.gh)*.58f,.16f),yawOf(t),col,{0,60,34,255});
                box(O.bPlain[bk],c+n*.75f+v3(0,6.2f,0),v3(w+.3f,.12f,.12f),yawOf(t),col,{0,60,40,255});
            }
            if((dt==2||dt==3||dt==0)&&R(seed,11)<.28f){
                float bw=std::min(w-2.f,10.f), bh=bw*.5f; int id=int(R(seed,12)*8);
                float y=sp.gh+4.0f+R(seed,13)*6.f+bh*.5f;
                float3 q=c+n*.42f+v3(0,y,0);
                box(O.bPlain[bk],q-n*.16f,v3(bw+.4f,bh+.4f,.3f),yawOf(along(n)),DARK,DM);
                board(O.bNeon[bk],q,bw,bh,along(n),v3(0,1,0),bigR(id),{2,uint8_t(R(seed,14)*255),26,0});
            }
            pos += w + (R(seed,15)<.22f ? 1.8f+2.5f*R(seed,16) : 0.25f);
        }
    };

    // 1. ALL 30 SOLID OPEN-WORLD CITY BLOCKS (6 cols x 5 rows) — 4-sided street frontages + interior skyline towers!
    for(int row=0;row<CityGrid::NZ-1;row++){
        for(int col=0;col<CityGrid::NX-1;col++){
            float x0,x1,z0,z1;
            G.blockBounds(col,row,x0,x1,z0,z1,0.f);
            const float cx=(x0+x1)*.5f, cz=(z0+z1)*.5f;
            const int dt=G.districtId(cx,cz);
            const int bId=row*10+col+1;
            // 4 outer street facades facing South (-Z), North (+Z), West (-X), East (+X)
            buildFrontage(x0,z0,x1,z0,v3(0,0,-1),dt,bId*4+0,row==0||row==2||row==3);
            buildFrontage(x1,z1,x0,z1,v3(0,0, 1),dt,bId*4+1,row==1||row==2||row==3);
            buildFrontage(x0,z1,x0,z0,v3(-1,0,0),dt,bId*4+2,col==3||col==4);
            buildFrontage(x1,z0,x1,z1,v3( 1,0,0),dt,bId*4+3,col==2||col==3);

            // Interior skyline core towers inside the block (giving every district its iconic silhouette)
            for(int iz=0;iz<2;iz++) for(int ix=0;ix<3;ix++){
                const int tk=bId*17+iz*5+ix;
                const float tx=lerpf(x0+48.f,x1-48.f,(ix+.5f)/3.f)+(R(tk,20)-.5f)*14.f;
                const float tz=lerpf(z0+44.f,z1-44.f,(iz+.5f)/2.f)+(R(tk,21)-.5f)*12.f;
                const float tw=28.f+16.f*R(tk,22), td=26.f+14.f*R(tk,23);
                const float dCore=hypotf(tx-120.f,tz-240.f);
                const float core=expf(-(dCore*dCore)/(2.f*420.f*420.f));
                Spec s=specFor(core>.32f?2:(dt==5?0:dt),tk+3000);
                float want = 22.f+24.f*R(tk,24) + (45.f+155.f*R(tk,25)*R(tk,25))*core;
                if(dt==4) want=std::min(want,42.f);
                s.nf=std::clamp(int((want-s.gh)/s.fh),3,56); s.gk=0;
                float3 n=(tk&1)?v3(0,0,-1):v3(1,0,0);
                float3 c=v3(tx,G.elevation(tx,tz)+.15f,tz)+n*(td*.5f);
                int bk=blk(c);
                house(O.bFront[bk],O.bPlain[bk],c,n,tw,td,s,false,10);
                bldCount++;
                float H=heightOf(s);
                float3 t=along(n), m=c-n*(td*.5f);
                if(want>72.f && R(tk,26)<.65f){
                    u8x4 colN=pack(NEON[int(R(tk,27)*9)].l,255);
                    box(O.bPlain[bk],m+v3(0,H+.45f,0),v3(tw+.4f,1.1f,td+.4f),yawOf(t),colN,{0,60,44,255});
                    if(R(tk,28)<.45f) for(int e=0;e<4;e++){
                        float3 q=m+t*((e&1?1:-1)*tw*.5f)+n*((e>>1?1:-1)*td*.5f);
                        box(O.bPlain[bk],q+v3(0,H*.5f,0),v3(.48f,H,.48f),yawOf(t),colN,{0,60,36,255});
                    }
                }
                if(want>65.f){
                    float3 top=m+v3(0,H+4.5f,0);
                    box(O.bPlain[bk],top,v3(.28f,9.f,.28f),0,DARK,DM);
                    box(O.bPlain[bk],top+v3(0,4.8f,0),v3(.75f,.75f,.75f),0,{255,24,12,255},{0,60,255,255});
                }
            }
        }
    }

    // 2. OUTER CITY PERIMETER FRONTAGES (North of North Ring, West of West Docks, East of East Bayside — South Harbour stays open to the bay!)
    for(int c=0;c<CityGrid::NX-1;c++){
        float x0=G.xAt[c]+G.xHalf[c]+WALK, x1=G.xAt[c+1]-G.xHalf[c+1]-WALK;
        float zN=G.zAt[CityGrid::NZ-1]+G.zHalf[CityGrid::NZ-1]+WALK;
        buildFrontage(x0,zN,x1,zN,v3(0,0,-1),G.districtId((x0+x1)*.5f,zN),700+c,false);
    }
    for(int r=0;r<CityGrid::NZ-1;r++){
        float z0=G.zAt[r]+G.zHalf[r]+WALK, z1=G.zAt[r+1]-G.zHalf[r+1]-WALK;
        float xW=G.xAt[0]-G.xHalf[0]-WALK, xE=G.xAt[CityGrid::NX-1]+G.xHalf[CityGrid::NX-1]+WALK;
        buildFrontage(xW,z0,xW,z1,v3(1,0,0),G.districtId(xW,(z0+z1)*.5f),740+r,false);
        buildFrontage(xE,z1,xE,z0,v3(-1,0,0),G.districtId(xE,(z0+z1)*.5f),780+r,false);
    }

    // 3. STREETLAMPS & SIDEWALK FURNITURE ALONG ALL 6 E-W AVENUES AND 7 N-S CROSS-STREETS
    for(int r=0;r<CityGrid::NZ;r++){
        const float z=G.zAt[r], hw=G.zHalf[r];
        for(int c=0;c<CityGrid::NX-1;c++){
            float xA=G.xAt[c]+G.xHalf[c]+22.f, xB=G.xAt[c+1]-G.xHalf[c+1]-22.f;
            int idx=0;
            for(float x=xA;x<=xB;x+=46.f,idx++){
                float sd=(idx&1)?1.f:-1.f;
                float zp=z+sd*(hw+2.0f);
                float3 p=v3(x,G.elevation(x,zp)+.16f,zp);
                int bk=blk(p);
                int dt=G.districtId(x,z);
                lamp(O.bPlain[bk],O.lamps,p,v3(0,0,-sd),2.4f,dt==2?COOL:SOD,560);
                // Curb props on sidewalks
                float h=R(r*100+c*17+idx,81);
                if(h<.42f){
                    float3 sp=v3(x+14.f,G.elevation(x+14.f,zp)+.16f,z+sd*(hw+2.6f));
                    const char* w=h<.08f?"hydrant":h<.18f?"planter":h<.30f?"can":"box";
                    O.things[w].push_back({make_float4(sp,1),make_float4(sd>0?0:float(M_PI),0,0,R(idx,83))});
                }
            }
        }
    }
    for(int c=0;c<CityGrid::NX;c++){
        const float x=G.xAt[c], hw=G.xHalf[c];
        for(int r=0;r<CityGrid::NZ-1;r++){
            float zA=G.zAt[r]+G.zHalf[r]+22.f, zB=G.zAt[r+1]-G.zHalf[r+1]-22.f;
            int idx=0;
            for(float z=zA;z<=zB;z+=48.f,idx++){
                float sd=(idx&1)?1.f:-1.f;
                float xp=x+sd*(hw+2.0f);
                float3 p=v3(xp,G.elevation(xp,z)+.16f,z);
                int bk=blk(p);
                int dt=G.districtId(x,z);
                lamp(O.bPlain[bk],O.lamps,p,v3(-sd,0,0),2.4f,dt==2?COOL:SOD,540);
            }
        }
    }

    // 4. ALL 42 INTERSECTIONS: TRAFFIC LIGHTS + WHITE ZEBRA CROSSWALKS
    const u8x4 STRIPE={215,212,205,255};
    for(int r=0;r<CityGrid::NZ;r++){
        for(int c=0;c<CityGrid::NX;c++){
            const float ix=G.xAt[c], iz=G.zAt[r], hx=G.xHalf[c], hz=G.zHalf[r];
            const float y0=G.elevation(ix,iz);
            int bk=blk(v3(ix,y0,iz));
            Geo& P=O.bPlain[bk];
            // 2 diagonal traffic-light masts per intersection (clean framing without visual clutter)
            for(int d=0;d<2;d++){
                float sx=d?1.f:-1.f, sz=d?1.f:-1.f;
                float px=ix+sx*(hx+1.45f), pz=iz+sz*(hz+1.45f);
                float3 base=v3(px,G.elevation(px,pz)+.16f,pz);
                tube(P,{base-v3(0,.3f,0),base+v3(0,5.2f,0)},.085f,.070f,8,DARK,DM);
                // Cantilever arm reaching over the street
                float3 armDir=v3(-sx,0,0);
                tube(P,{base+v3(0,4.9f,0),base+v3(0,4.9f,0)+armDir*4.2f},.065f,.05f,6,DARK,DM);
                float3 head=base+v3(0,4.55f,0)+armDir*3.4f;
                box(P,head,v3(.36f,1.08f,.32f),0,{20,22,20,255},DM);
                bool green=((r+c+d)&1)==0;
                for(int z=0;z<3;z++){
                    u8x4 lc=(z==0)?(green?u8x4{70,18,12,255}:u8x4{255,36,18,255}):(z==1)?u8x4{85,55,10,255}:(green?u8x4{24,255,90,255}:u8x4{12,55,26,255});
                    uint8_t em=(z==0&&!green)||(z==2&&green)?255:0;
                    box(P,head+v3(0,.32f-z*.32f,0),v3(.22f,.20f,.36f),0,lc,{0,60,uint8_t(em?80:0),em});
                }
            }
            // Crisp zebra crosswalk strips at all valid entering street arms
            const float cwY=0.052f;
            if(c>0) for(float oz=-hz+1.4f;oz<=hz-1.4f;oz+=1.9f){ float x=ix-hx-2.6f,z=iz+oz; box(P,v3(x,G.elevation(x,z)+cwY,z),v3(2.8f,.02f,.72f),0,STRIPE,{0,210,0,0}); }
            if(c+1<CityGrid::NX) for(float oz=-hz+1.4f;oz<=hz-1.4f;oz+=1.9f){ float x=ix+hx+2.6f,z=iz+oz; box(P,v3(x,G.elevation(x,z)+cwY,z),v3(2.8f,.02f,.72f),0,STRIPE,{0,210,0,0}); }
            if(r>0) for(float ox=-hx+1.4f;ox<=hx-1.4f;ox+=1.9f){ float x=ix+ox,z=iz-hz-2.6f; box(P,v3(x,G.elevation(x,z)+cwY,z),v3(.72f,.02f,2.8f),0,STRIPE,{0,210,0,0}); }
            if(r+1<CityGrid::NZ) for(float ox=-hx+1.4f;ox<=hx-1.4f;ox+=1.9f){ float x=ix+ox,z=iz+hz+2.6f; box(P,v3(x,G.elevation(x,z)+cwY,z),v3(.72f,.02f,2.8f),0,STRIPE,{0,210,0,0}); }
        }
    }

    // 5. NEON MARKET LANTERN STRINGS (spanning across Neon Market St z = 480)
    for(int c=1;c<4;c++){
        float x0=G.xAt[c]+G.xHalf[c]+18.f, x1=G.xAt[c+1]-G.xHalf[c+1]-18.f;
        const float z=G.zAt[4], hw=G.zHalf[4]+WALK-.2f;
        for(float x=x0;x<x1;x+=18.f){
            float y=G.elevation(x,z)+7.8f;
            int bk=blk(v3(x,y,z)); Geo& P=O.bPlain[bk];
            float3 a=v3(x,y,z-hw), b=v3(x,y,z+hw);
            std::vector<float3> w;
            for(int j=0;j<=12;j++){ float t=j/12.f; float3 p=a+(b-a)*t; p.y-=1.0f*4*t*(1-t); w.push_back(p); }
            tube(P,w,.014f,.014f,5,{16,16,17,255},{0,170,0,100});
            for(int j=2;j<=10;j+=2){
                u8x4 col=(j+int(x))%4==0?pack(v3(1,.55f,.08f),255):pack(v3(1,.10f,.02f),255);
                lathe(P,w[j]-v3(0,.78f,0),{simd_make_float2(.10f,0),simd_make_float2(.24f,.08f),simd_make_float2(.33f,.30f),simd_make_float2(.24f,.52f),simd_make_float2(.10f,.60f)},10,[&](int){return col;},{0,70,56,255});
            }
            if(int(x)%36<18) O.lamps.push_back({make_float4(v3(x,y-1.6f,z),16),make_float4(v3(1,.24f,.07f)*85,0),make_float4(0,-1,0,-1)});
        }
    }

    // 6. OVERHEAD AVENUE & ROUTE 99 HIGHWAY SIGN GANTRIES
    struct GantryPos { float x,z,hw; bool isEW; int way; };
    const GantryPos gpos[9]={
        {-160,-480,8.4f,true,0}, {480,-480,8.4f,true,1},
        {-160, 240,8.4f,true,1}, {480, 240,8.4f,true,2},
        {   0,-120,8.4f,false,1},{  0, 360,8.4f,false,3},
        { 910,-480,8.4f,true,3}, {1560,-480,8.0f,true,3}, {2120,-480,8.0f,true,0}
    };
    for(const auto& gp:gpos){
        float y=G.elevation(gp.x,gp.z);
        int bk=blk(v3(gp.x,y,gp.z));
        Geo& P=O.bPlain[bk]; Geo& E=O.bNeon[bk];
        float yw=gp.isEW?1.5708f:0.f;
        float3 r=gp.isEW?v3(0,0,1):v3(1,0,0), f=gp.isEW?v3(1,0,0):v3(0,0,1);
        float3 p=v3(gp.x,y,gp.z);
        for(int s=-1;s<=1;s+=2) box(P,p+r*(s*(gp.hw+2.4f))+v3(0,3.5f,0),v3(.30f,7.4f,.30f),yw,STEEL,SM);
        for(float h:{6.2f,7.0f}) box(P,p+v3(0,h,0),v3(2*(gp.hw+2.4f),.16f,.16f),yw,STEEL,SM);
        for(int s=-1;s<=1;s+=2){
            box(P,p+r*(s*3.0f)+v3(0,6.6f,0)-f*.16f,v3(4.8f,2.4f,.08f),yw,DARK,DM);
            board(E,p+r*(s*3.0f)+v3(0,6.6f,0)-f*.22f,4.7f,2.35f,r,v3(0,1,0),wayR((gp.way+(s>0))%4),{0,3,7,0});
            board(E,p+r*(s*3.0f)+v3(0,6.6f,0)+f*.22f,4.7f,2.35f,-r,v3(0,1,0),wayR((gp.way+(s>0))%4),{0,3,7,0});
        }
    }

    // 7. ACROSS THE WATER: DISTANT BAY SKYLINE TOWERS (facing Neon Bay City only — Bayview Village overlooks open sea)
    for(int k=0;k<420;k++){
        float x=-2000+3200*R(k,70), row=R(k,71), z=-1640-560*row;
        float env=.25f+.75f*powf(vnoise(x*.0021f+4,3),1.4f)*1.5f, h=(34+210*R(k,72)*R(k,72)*env)*(.7f+.6f*row);
        float w=22+16*R(k,73); Spec s=specFor(R(k,74)<.6f?2:R(k,74)<.8f?3:0,k+9000);
        s.nf=std::clamp(int(h/s.fh),4,70); s.gk=0;
        float3 c=v3(x,2.5f,z), n=normalize(v3((R(k,75)-.5f)*.5f,0,1));
        int b=blk(c);
        house(O.bFront[b],O.bPlain[b],c,n,w,24,s,false,6);
        float H=heightOf(s); float3 t=along(n), m=c-n*12;
        if(h>70&&R(k,76)<.55f){ u8x4 col=pack(NEON[int(R(k,77)*9)].l,255); box(O.bPlain[b],m+v3(0,H+1,0),v3(w+.6f,2.2f,24.6f),yawOf(t),col,{0,60,60,255}); }
        if(h>120) box(O.bPlain[b],m+v3(0,H+12,0),v3(2.2f,2.2f,2.2f),0,{255,24,12,255},{0,60,255,255});
    }
    for(int b=0;b<12;b++){ float x=-2250+300*(b+.5f); int bk=blk(v3(x,-1.5f,-1930)); box(O.bPlain[bk],v3(x,-1.5f,-1930),v3(302,8,640),0,{40,40,42,255},{0,200,0,0}); }

    // 8. HARBOURFRONT QUAY, RAILING & PROMENADE (extending along City Harbour, Route 99 Highway & Bayview Village)
    for(int b=0;b<BC;b++){
        float x=-2400+300*(b+.5f);
        int bk=blk(v3(x,2.4f,-547.2f));
        box(O.bPlain[bk],v3(x,2.4f,-547.2f),v3(302,8.6f,2.6f),0,{104,102,98,255},{0,170,0,0});
        for(int k=0;k<36;k++) box(O.bPlain[bk],v3(x-150+k*8.2f,2.0f,-548.6f),v3(.5f,3.4f,.5f),0,{24,23,22,255},{0,210,0,0});
    }
    for(int k=0;k<64;k++){
        float x=-960+k*30.f;
        float3 p=v3(x,G.elevation(x,-493.5f)+.15f,-493.5f);
        int b=blk(p);
        for(int z=0;z<15;z++){ float3 q=p+v3(z*2.f,0,-1.5f); box(O.bPlain[b],q+v3(0,.55f,0),v3(.06f,1.1f,.06f),0,STEEL,SM); }
        for(float h:{1.08f,.6f}) box(O.bPlain[b],p+v3(15,h,-1.5f),v3(30,.05f,.05f),0,STEEL,SM);
    }

    // 9. ICONIC NEON FERRIS WHEEL ON HARBOURFRONT PROMENADE
    { const float RW=25; float3 at=v3(-220.f,G.elevation(-220.f,-520.f)+RW+4.5f,-520.f); O.wheelAt=at; Geo&W=O.wheel; const int K=24;
      for(int r=0;r<2;r++) for(int z=-1;z<=1;z+=2){ float q=r?RW-2.2f:RW; for(int k=0;k<K*3;k++){ float a=k*6.2831853f/(K*3),b=(k+1)*6.2831853f/(K*3); float3 A=v3(cosf(a)*q,sinf(a)*q,z*1.1f),B=v3(cosf(b)*q,sinf(b)*q,z*1.1f); tube(W,{A,B},.10f,.10f,6,{190,190,196,255},{120,110,0,0}); if(!r) tube(W,{A+v3(0,0,z*.16f),B+v3(0,0,z*.16f)},.07f,.07f,5,pack(NEON[(k/6)%2?1:0].l,255),{0,60,150,255}); } }
      for(int k=0;k<K;k++){ float a=k*6.2831853f/K; float3 e=v3(cosf(a)*RW,sinf(a)*RW,0); for(int z=-1;z<=1;z+=2){ tube(W,{v3(0,0,z*1.6f),e+v3(0,0,z*1.1f)},.05f,.05f,5,{190,190,196,255},{120,110,0,0}); tube(W,{e*.12f+v3(0,0,z*1.75f),e*.90f+v3(0,0,z*1.30f)},.05f,.05f,4,pack(NEON[k%3==0?6:k%3==1?0:1].l,255),{0,60,110,255}); } lathe(W,e-v3(0,1.5f,0),{simd_make_float2(.1f,2.0f),simd_make_float2(1.05f,1.75f),simd_make_float2(1.2f,.9f),simd_make_float2(1.0f,.15f),simd_make_float2(.1f,0)},10,[&](int i){ return i==1?u8x4{255,226,176,255}:u8x4{uint8_t(k&1?180:40),50,uint8_t(k&1?40:120),255}; },{0,80,30,0}); }
      lathe(W,v3(0,0,0),{simd_make_float2(0,-1.2f),simd_make_float2(1.6f,-1.2f),simd_make_float2(1.6f,1.2f),simd_make_float2(0,1.2f)},20,[&](int){return u8x4{255,240,210,255};},{0,60,40,255});
      float ax=.72f; float3 dirW=v3(sinf(ax),0,cosf(ax)); int b=blk(at);
      for(int z=-1;z<=1;z+=2)for(int x=-1;x<=1;x+=2){ float3 top=at+dirW*(z*2.1f), f=at+dirW*(z*4.5f)+v3(cosf(ax),0,-sinf(ax))*(x*9.f); f.y=G.elevation(at.x,at.z)-1; tube(O.bPlain[b],{f,top},.42f,.28f,10,{200,200,206,255},{100,110,0,0}); }
      O.lamps.push_back({make_float4(at-v3(0,RW-3,0),32),make_float4(v3(1,.45f,.75f)*420,0),make_float4(0,-1,0,-1)}); }

    // 10. PORT DOCKS CONTAINER CRANES (West waterfront only — East now opens onto scenic Route 99 Highway!)
    for(int k=0;k<3;k++){ float x=-1070-k*105; float3 p=v3(x,6,-524); int b=blk(p); Geo&P=O.bPlain[b]; u8x4 red={150,46,22,255}; for(int a=0;a<4;a++) box(P,p+v3(a&1?9:-9,18,a>>1?8:-8),v3(1.3f,38,1.3f),0,red,{60,150,0,0}); for(int a=0;a<2;a++) box(P,p+v3(a?9:-9,36,-10),v3(1.5f,2.2f,64),0,red,{60,150,0,0}); box(P,p+v3(0,36,4),v3(19,2,2),0,red,{60,150,0,0}); box(P,p+v3(0,40,8),v3(6,5,9),0,{200,196,188,255},{0,170,0,0}); for(int q=0;q<2;q++) box(P,p+v3(0,38,q?-41:21),v3(1.1f,1.1f,1.1f),0,{255,24,12,255},{0,60,255,255}); for(int q=0;q<3;q++) box(P,p+v3(-9+q*9,34,-10+q*8),v3(1.4f,.3f,.8f),0,{255,238,210,255},{0,60,150,255}); }

    // Helper: evergreen coastal pine tree (used along Route 99 Highway and throughout Bayview Village)
    auto addPine=[&](Geo& P, float x, float z, float scale, int seed){
        float y=G.elevation(x,z);
        u8x4 bark={92,66,44,255}, bm={0,225,0,0};
        uint8_t gShift=uint8_t(h01(seed,19)*22);
        u8x4 leaf={uint8_t(34+gShift/2), uint8_t(76+gShift), uint8_t(36+gShift/3), 255}, lm={0,235,0,0};
        float h=scale*(9.5f+4.0f*h01(seed,23));
        tube(P,{v3(x,y-.6f,z),v3(x,y+h*.68f,z)},.28f*scale,.10f*scale,7,bark,bm);
        // 4 layered conical pine tiers
        for(int tier=0;tier<4;tier++){
            float ty=y+h*(.26f+.19f*tier), tr=scale*(2.8f-.55f*tier), th=h*(.28f-.02f*tier);
            lathe(P,v3(x,ty,z),{simd_make_float2(.05f,th),simd_make_float2(tr,0.f),simd_make_float2(.1f,-.15f)},9,[&](int){return leaf;},lm);
        }
    };

    // Helper: pitched gable roof (two sloping halves) for authentic American small-town village buildings
    auto addGableRoof=[&](Geo& P, float3 c, float yw, float w, float d, float rise, float over, u8x4 col){
        float3 rt=v3(cosf(yw),0,-sinf(yw)), fw=v3(sinf(yw),0,cosf(yw));
        float hw=w*.5f+over, hd=d*.5f+over;
        for(int s=-1;s<=1;s+=2){
            float3 e=c+rt*(s*hw)-v3(0,rise*over/std::max(1.f,w*.5f),0), r=c+v3(0,rise,0);
            quad(P,e-fw*hd,e+fw*hd,r-fw*hd,r+fw*hd,col,{0,215,0,0});
            quad(P,r-fw*hd,r+fw*hd,e-fw*hd,e+fw*hd,col,{0,215,0,0});
        }
        // Triangular gable end walls
        for(int s=-1;s<=1;s+=2){
            float3 A=c-rt*(w*.5f)+fw*(s*d*.5f), B=c+rt*(w*.5f)+fw*(s*d*.5f), C=c+v3(0,rise,0)+fw*(s*d*.5f);
            float3 n=fw*float(s); uint32_t k=uint32_t(P.v.size());
            for(float3 q:{A,B,C}){ Vtx v={}; v.p={q.x,q.y,q.z}; v.n={n.x,n.y,n.z}; v.col=col; v.mr={0,215,0,0}; P.v.push_back(v); }
            uint32_t t[3]={k,k+1,k+2}; P.i.insert(P.i.end(),t,t+3);
        }
    };

    // 11. ROUTE 99 COASTAL HIGHWAY (x = 980 .. 2140, z = -480): guardrails, wooden utility poles, pines & warm highway lights
    {
        const u8x4 wood={114,92,68,255}, wm={0,225,0,0}, railCol={182,184,186,255}, rm={220,105,0,0};
        for(float x=985.f;x<2140.f;x+=20.f){
            float y=G.elevation(x,-489.6f);
            int bk=blk(v3(x,y,-489.6f));
            // Steel W-beam coastal guardrail along South ocean edge
            box(O.bPlain[bk],v3(x+10.f,y+.62f,-489.6f),v3(20.2f,.32f,.10f),0,railCol,rm);
            for(int p=0;p<4;p++) box(O.bPlain[bk],v3(x+p*5.f,y+.38f,-489.75f),v3(.12f,.95f,.12f),0,DARK,DM);
            if(int(x)%60<20) box(O.bPlain[bk],v3(x,y+.65f,-489.5f),v3(.10f,.10f,.06f),0,{255,140,20,255},{0,50,200,255});
        }
        // Wooden American roadside utility poles & rural lamps on North verge
        for(float x=1010.f;x<2130.f;x+=55.f){
            float zP=-468.5f, y=G.elevation(x,zP);
            int bk=blk(v3(x,y,zP)); Geo& P=O.bPlain[bk];
            tube(P,{v3(x,y-.6f,zP),v3(x,y+9.2f,zP)},.17f,.11f,8,wood,wm);
            box(P,v3(x,y+8.4f,zP),v3(.14f,.14f,2.3f),0,wood,wm);
            if(int(x)%110<55) lamp(P,O.lamps,v3(x+6.f,G.elevation(x+6.f,-469.5f),-469.5f),v3(0,0,-1),2.2f,SOD,460);
        }
        // Coastal pine groves along the northern hillside overlooking Route 99
        for(int k=0;k<85;k++){
            float x=1015.f+1110.f*R(k,91);
            float z=-454.f+180.f*powf(R(k,92),1.25f);
            int bk=blk(v3(x,G.elevation(x,z),z));
            addPine(O.bPlain[bk],x,z,.85f+.65f*R(k,93),5000+k);
        }
    }

    // 12. BAYVIEW VILLAGE (MAP 2 — AMERICAN ROADSIDE VILLAGE: GAS STATION, MOTEL, DINER, CLAPBOARD HOMES — ZERO SKYSCRAPERS!)
    {
        const u8x4 wh={234,228,214,255}, rd={184,38,24,255}, teal={42,146,142,255}, cr={198,200,204,255};
        const u8x4 warmWin={255,214,132,255}, wood={118,86,58,255}, shng={78,66,58,255};
        const u8x4 matM={0,175,0,0}, litM={0,40,90,255}, woodM={0,225,0,0}, chrM={220,65,0,0};

        // 12A. CLASSIC AMERICAN GAS STATION ("ROUTE 99 GAS & SERVICE") at (2290, -456) facing South onto Route 99 Main St
        {
            const float gx=2290.f, gz=-454.f, gy=G.elevation(gx,gz);
            int bk=blk(v3(gx,gy,gz)); Geo& P=O.bPlain[bk]; Geo& E=O.bNeon[bk];
            // Concrete forecourt pad
            box(P,v3(gx,gy+.06f,gz+4.f),v3(32.f,.24f,24.f),0,{166,162,154,255},{0,215,0,0});
            // Iconic wide Gas Station Canopy (19 x 11 m, red & white fascia + bright canopy ceiling glow)
            box(P,v3(gx,gy+4.9f,gz-2.5f),v3(19.5f,.85f,11.2f),0,wh,matM);
            box(P,v3(gx,gy+4.65f,gz-2.5f),v3(19.8f,.34f,11.5f),0,rd,matM);
            box(P,v3(gx,gy+4.44f,gz-2.5f),v3(17.5f,.08f,9.2f),0,{255,244,218,255},{0,50,120,255});
            // 4 steel canopy columns + 2 pump islands + 4 classic red/white fuel pumps
            for(int cx=-1;cx<=1;cx+=2) for(int cz=-1;cz<=1;cz+=2){
                box(P,v3(gx+cx*7.2f,gy+2.3f,gz-2.5f+cz*3.2f),v3(.42f,4.7f,.42f),0,wh,matM);
            }
            for(int isl=-1;isl<=1;isl+=2){
                float ix=gx+isl*4.2f;
                box(P,v3(ix,gy+.22f,gz-2.5f),v3(1.8f,.30f,7.2f),0,{182,178,170,255},{0,210,0,0});
                for(int pm=-1;pm<=1;pm+=2){
                    float pz=gz-2.5f+pm*2.1f;
                    box(P,v3(ix,gy+1.10f,pz),v3(.78f,1.85f,.58f),0,rd,matM);
                    box(P,v3(ix,gy+1.52f,pz),v3(.82f,.52f,.62f),0,wh,matM);
                    box(P,v3(ix,gy+1.52f,pz),v3(.84f,.30f,.42f),0,{22,32,26,255},{0,30,180,255});
                }
            }
            // Convenience Store & 2-Bay Service Garage behind the canopy
            box(P,v3(gx,gy+2.25f,gz+10.5f),v3(24.f,4.5f,9.5f),0,wh,matM);
            box(P,v3(gx,gy+4.65f,gz+10.5f),v3(24.8f,.55f,10.2f),0,rd,matM);
            // Glowing mart windows & service bay doors
            for(int k=0;k<4;k++) box(P,v3(gx-8.5f+k*2.7f,gy+2.0f,gz+5.70f),v3(2.1f,2.2f,.10f),0,warmWin,litM);
            for(int k=0;k<2;k++) box(P,v3(gx+4.2f+k*4.6f,gy+1.75f,gz+5.70f),v3(3.6f,3.3f,.12f),0,{134,138,142,255},chrM);
            board(E,v3(gx-3.f,gy+3.85f,gz+5.62f),6.2f,1.15f,v3(1,0,0),v3(0,1,0),shopR(8),{0,12,62,0});
            // Towering roadside Gas Station price sign pole on Route 99 edge
            float sx=gx-13.5f, sz=gz-9.5f, sy=G.elevation(sx,sz);
            tube(P,{v3(sx,sy-.5f,sz),v3(sx,sy+11.2f,sz)},.22f,.18f,10,cr,chrM);
            box(P,v3(sx,sy+9.8f,sz),v3(4.6f,3.2f,.42f),0,wh,matM);
            box(P,v3(sx,sy+11.2f,sz),v3(4.9f,.65f,.48f),0,rd,{0,50,80,255});
            board(E,v3(sx,sy+9.6f,sz-.24f),4.2f,1.6f,v3(1,0,0),v3(0,1,0),bigR(1),{0,3,68,0});
            board(E,v3(sx,sy+9.6f,sz+.24f),4.2f,1.6f,v3(-1,0,0),v3(0,1,0),bigR(1),{0,3,68,0});
            O.lamps.push_back({make_float4(v3(gx,gy+4.1f,gz-2.5f),34),make_float4(v3(1,.92f,.76f)*520,0),make_float4(0,-1,0,-1)});
            O.lamps.push_back({make_float4(v3(sx,sy+9.5f,sz-1.2f),24),make_float4(v3(1,.36f,.10f)*240,0),make_float4(0,-1,0,-1)});
            bldCount++;
        }

        // 12B. CLASSIC AMERICAN ROADSIDE MOTEL ("BAYVIEW MOTOR INN") at (2600, -448) — 2-storey L-shaped motel with exterior balcony & retro neon sign!
        {
            const float mx=2595.f, mz=-448.f, my=G.elevation(mx,mz);
            int bk=blk(v3(mx,my,mz)); Geo& P=O.bPlain[bk]; Geo& E=O.bNeon[bk];
            const u8x4 cream={232,220,196,255}, doorC={172,48,36,255};
            // Parking lot apron
            box(P,v3(mx,my+.05f,mz-4.f),v3(44.f,.22f,24.f),0,{136,134,130,255},{0,220,0,0});
            // Main 2-storey Motel Wing (36 m wide x 9 m deep x 6.4 m tall — low-rise, zero skyscrapers!)
            box(P,v3(mx,my+3.2f,mz+5.5f),v3(36.f,6.4f,9.2f),0,cream,matM);
            addGableRoof(P,v3(mx,my+6.4f,mz+5.5f),1.5708f,9.4f,36.4f,2.1f,.8f,shng);
            // Exterior covered 2nd-floor balcony walkway + wooden railings + pillars + 8 room doors & warm lit windows
            box(P,v3(mx,my+3.25f,mz-.1f),v3(36.4f,.24f,2.1f),0,wood,woodM);
            box(P,v3(mx,my+4.25f,mz-1.05f),v3(36.4f,.10f,.10f),0,teal,matM);
            box(P,v3(mx,my+6.25f,mz-.1f),v3(36.6f,.22f,2.3f),0,teal,matM);
            for(int k=0;k<9;k++){
                float px=mx-16.f+k*4.f;
                box(P,v3(px,my+3.1f,mz-1.02f),v3(.16f,6.2f,.16f),0,wh,matM);
            }
            for(int k=0;k<36;k++) box(P,v3(mx-17.5f+k*1.f,my+3.75f,mz-1.05f),v3(.06f,.95f,.06f),0,wh,matM);
            for(int fl=0;fl<2;fl++){
                float fy=my+fl*3.2f;
                for(int rm=0;rm<7;rm++){
                    float rx=mx-14.4f+rm*4.8f;
                    box(P,v3(rx-1.1f,fy+1.15f,mz+.86f),v3(.95f,2.15f,.10f),0,rm%2?doorC:teal,matM);
                    bool lit=((rm+fl*3)%3)!=0;
                    box(P,v3(rx+1.0f,fy+1.65f,mz+.86f),v3(1.65f,1.25f,.10f),0,lit?warmWin:u8x4{42,50,58,255},lit?litM:u8x4{0,30,180,0});
                }
            }
            // Side Motel Office & L-Wing (10 x 22 m along East side)
            box(P,v3(mx+13.5f,my+3.2f,mz-9.5f),v3(9.2f,6.4f,20.f),0,cream,matM);
            addGableRoof(P,v3(mx+13.5f,my+6.4f,mz-9.5f),0.f,9.4f,20.4f,2.0f,.8f,shng);
            box(P,v3(mx+8.85f,my+1.8f,mz-13.f),v3(.12f,2.4f,4.5f),0,warmWin,litM);
            // Iconic Retro American Neon MOTEL Pole Sign at SW corner on Route 99!
            float sx=mx-18.f, sz=mz-15.5f, sy=G.elevation(sx,sz);
            tube(P,{v3(sx,sy-.5f,sz),v3(sx,sy+10.5f,sz)},.19f,.15f,10,teal,matM);
            box(P,v3(sx,sy+8.2f,sz),v3(2.4f,5.6f,.42f),0,DARK,DM);
            board(E,v3(sx,sy+8.2f,sz-.24f),2.1f,5.2f,v3(1,0,0),v3(0,1,0),bladeR(0),{1,22,70,0});   // "HOTEL / MOTEL" neon vertical
            board(E,v3(sx,sy+8.2f,sz+.24f),2.1f,5.2f,v3(-1,0,0),v3(0,1,0),bladeR(14),{0,45,70,0}); // "ROOMS" neon vertical
            box(P,v3(sx,sy+5.1f,sz),v3(3.2f,.72f,.36f),0,rd,{0,40,120,255});                       // glowing red "VACANCY" bar
            O.lamps.push_back({make_float4(v3(mx,my+4.5f,mz-3.f),34),make_float4(v3(1,.74f,.38f)*360,0),make_float4(0,-1,0,-1)});
            O.lamps.push_back({make_float4(v3(sx,sy+8.2f,sz-1.f),26),make_float4(v3(.12f,.90f,1.f)*260,0),make_float4(0,-1,0,-1)});
            bldCount++;
        }

        // 12C. ROUTE 99 AMERICAN DINER + VILLAGE WATER TOWER at (2395, -452)
        {
            const float dx=2395.f, dz=-450.f, dy=G.elevation(dx,dz);
            int bk=blk(v3(dx,dy,dz)); Geo& P=O.bPlain[bk]; Geo& E=O.bNeon[bk];
            box(P,v3(dx,dy+2.0f,dz+5.f),v3(19.f,3.8f,8.6f),0,wh,matM);
            box(P,v3(dx,dy+1.1f,dz+5.f),v3(19.2f,.42f,8.8f),0,rd,matM);
            box(P,v3(dx,dy+3.95f,dz+5.f),v3(20.6f,.36f,10.2f),0,cr,chrM);
            box(P,v3(dx,dy+4.22f,dz+5.f),v3(20.2f,.22f,9.8f),0,rd,matM);
            for(int k=0;k<7;k++) box(P,v3(dx-7.5f+k*2.5f,dy+2.25f,dz+.64f),v3(2.0f,1.45f,.10f),0,warmWin,litM);
            board(E,v3(dx,dy+4.9f,dz+.5f),5.6f,1.1f,v3(1,0,0),v3(0,1,0),shopR(19),{0,8,65,0});
            // Classic American Village Water Tower behind the Diner
            float wx=dx+14.f, wz=dz+26.f, wy=G.elevation(wx,wz);
            for(int k=0;k<4;k++){
                float a=k*1.5708f+.4f;
                tube(P,{v3(wx+cosf(a)*2.8f,wy-1.f,wz+sinf(a)*2.8f),v3(wx+cosf(a)*2.1f,wy+13.f,wz+sinf(a)*2.1f)},.15f,.12f,8,{112,92,72,255},{120,170,0,0});
                float b=a+1.5708f;
                for(float h:{4.f,8.5f}){ float r=2.8f-.7f*h/13.f; tube(P,{v3(wx+cosf(a)*r,wy+h,wz+sinf(a)*r),v3(wx+cosf(b)*r,wy+h,wz+sinf(b)*r)},.06f,.06f,6,{112,92,72,255},{120,170,0,0}); }
            }
            lathe(P,v3(wx,wy+13.f,wz),{simd_make_float2(.1f,-.9f),simd_make_float2(2.7f,0),simd_make_float2(2.7f,3.8f),simd_make_float2(2.9f,3.8f),simd_make_float2(.1f,5.4f)},24,[&](int k){ return k==1?u8x4{190,180,162,255}:u8x4{150,64,42,255}; },{60,170,0,0});
            O.lamps.push_back({make_float4(v3(dx,dy+3.6f,dz-1.f),26),make_float4(v3(1,.72f,.34f)*280,0),make_float4(0,-1,0,-1)});
            bldCount++;
        }

        // 12D. SMALL-TOWN AMERICAN CLAPBOARD HOUSES, GENERAL STORE, ROADHOUSE PUB & BARN across the 4 village blocks (1-2 storeys max!)
        auto addVillageHouse=[&](float x, float z, float yw, int seed, bool isPub){
            float y=G.elevation(x,z);
            int bk=blk(v3(x,y,z)); Geo& P=O.bPlain[bk]; Geo& E=O.bNeon[bk];
            static const u8x4 PAL[6]={{226,218,200,255},{176,196,204,255},{176,188,164,255},{168,62,48,255},{214,192,158,255},{196,174,146,255}};
            u8x4 wallC=isPub?u8x4{124,78,48,255}:PAL[seed%6];
            u8x4 roofC=(seed%3==0)?u8x4{74,62,54,255}:(seed%3==1)?u8x4{98,52,42,255}:u8x4{62,68,72,255};
            float w=isPub?16.f:(9.5f+4.5f*h01(seed,1)), d=isPub?11.5f:(8.0f+3.2f*h01(seed,2)), h=isPub?5.6f:(3.8f+(seed%3==0?2.6f:0.f));
            float3 rt=v3(cosf(yw),0,-sinf(yw)), fw=v3(sinf(yw),0,cosf(yw));
            // Foundation + Clapboard walls + Pitched Gable Roof
            box(P,v3(x,y-.2f,z),v3(w+.4f,1.2f,d+.4f),yw,{132,128,120,255},{0,225,0,0});
            box(P,v3(x,y+h*.5f+.2f,z),v3(w,h,d),yw,wallC,matM);
            addGableRoof(P,v3(x,y+h+.2f,z),yw,w,d,w*.24f,.65f,roofC);
            // Covered American front wooden porch
            float3 pc=v3(x,y,z)+fw*(d*.5f+1.2f);
            box(P,pc+v3(0,.28f,0),v3(w*.92f,.24f,2.4f),yw,wood,woodM);
            box(P,pc+v3(0,2.9f,0),v3(w*.94f,.18f,2.5f),yw,roofC,matM);
            for(int p=-1;p<=1;p++) box(P,pc+rt*(p*w*.42f)+v3(0,1.6f,0)+fw*1.0f,v3(.15f,2.7f,.15f),yw,wh,matM);
            // Warm glowing front windows & door
            int nf=(h>5.f)?2:1;
            for(int f=0;f<nf;f++) for(int k=-1;k<=1;k++){
                if(f==0&&k==0){ box(P,v3(x,y+1.2f,z)+fw*(d*.5f+.05f),v3(1.1f,2.1f,.08f),yw,rd,matM); continue; }
                bool lit=isPub||(h01(seed+k*7,f+11)<.68f);
                box(P,v3(x,y+1.55f+f*2.6f,z)+rt*(k*w*.30f)+fw*(d*.5f+.05f),v3(1.25f,1.25f,.08f),yw,lit?warmWin:u8x4{40,48,56,255},lit?litM:u8x4{0,30,180,0});
            }
            if(isPub){
                board(E,pc+v3(0,3.85f,0)+fw*1.15f,5.2f,1.0f,rt,v3(0,1,0),shopR(1),{0,17,64,0});
                O.lamps.push_back({make_float4(pc+v3(0,2.6f,0)+fw*1.5f,24),make_float4(v3(1,.58f,.18f)*240,0),make_float4(0,-1,0,-1)});
            } else if(seed%3==0){
                O.lamps.push_back({make_float4(pc+v3(0,2.5f,0)+fw*1.0f,16),make_float4(v3(1,.76f,.42f)*110,0),make_float4(0,-1,0,-1)});
            }
            bldCount++;
        };

        // Village Roadhouse Pub at (2310, -214) facing South onto Motel Lane
        addVillageHouse(2310.f, -214.f, 3.14159f, 99, true);

        // Scatter American clapboard homes, general store, sheriff & pine yards across all 4 village blocks
        for(int vr=0;vr<CityGrid::VZ-1;vr++) for(int vc=0;vc<CityGrid::VX-1;vc++){
            float x0,x1,z0,z1; G.villageBlockBounds(vc,vr,x0,x1,z0,z1,10.f);
            // South frontage (skip Gas Station/Diner/Motel footprints on vr==0)
            if(vr>0){
                for(float x=x0+24.f;x<x1-20.f;x+=46.f){
                    if(vc==0&&fabsf(x-2310.f)<32.f) continue; // keep clear of Village Roadhouse Pub
                    addVillageHouse(x, z0+8.f, 3.14159f, 200+vr*31+vc*17+int(x), false);
                }
            }
            // North frontage facing Motel Lane / Pinewood Ave
            for(float x=x0+26.f;x<x1-20.f;x+=48.f)
                addVillageHouse(x, z1-8.f, 0.f, 300+vr*41+vc*19+int(x), false);
            // West & East frontages facing Village cross-streets
            for(float z=z0+48.f;z<z1-36.f;z+=48.f){
                addVillageHouse(x0+9.f, z, -1.5708f, 400+vr*29+vc*23+int(z), false);
                addVillageHouse(x1-9.f, z,  1.5708f, 500+vr*37+vc*13+int(z), false);
            }
            // Pine trees & wooden ranch fences inside the village yards
            for(int p=0;p<14;p++){
                float px=lerpf(x0+24.f,x1-24.f,R(vc*50+vr*20+p,94));
                float pz=lerpf(z0+26.f,z1-26.f,R(vc*50+vr*20+p,95));
                int bk=blk(v3(px,G.elevation(px,pz),pz));
                addPine(O.bPlain[bk],px,pz,.75f+.65f*R(p+vc*7,96),6000+vc*100+vr*40+p);
            }
        }
        // Village wooden streetlamps along the 3 E-W & 3 N-S village streets + outer pine tree backdrop
        for(int r=0;r<CityGrid::VZ;r++) for(float x=2185.f;x<2740.f;x+=68.f){
            float z=G.vzAt[r]+((int(x)&1)?1.f:-1.f)*(G.vzHalf[r]+2.2f);
            float3 p=v3(x,G.elevation(x,z)+.06f,z);
            lamp(O.bPlain[blk(p)],O.lamps,p,v3(0,0,(z>G.vzAt[r])?-1.f:1.f),2.0f,SOD,420);
        }
        for(int c=0;c<CityGrid::VX;c++) for(float z=-445.f;z<-20.f;z+=68.f){
            float x=G.vxAt[c]+((int(z)&1)?1.f:-1.f)*(G.vxHalf[c]+2.2f);
            float3 p=v3(x,G.elevation(x,z)+.06f,z);
            lamp(O.bPlain[blk(p)],O.lamps,p,v3((x>G.vxAt[c])?-1.f:1.f,0,0),2.0f,SOD,420);
        }
        // Scenic pine tree ring North & East of Bayview Village
        for(int k=0;k<70;k++){
            float x=2120.f+860.f*R(k,97), z=24.f+190.f*R(k,98);
            if(k>=45){ x=2790.f+180.f*R(k,97); z=-470.f+540.f*R(k,98); }
            int bk=blk(v3(x,G.elevation(x,z),z));
            addPine(O.bPlain[bk],x,z,.90f+.70f*R(k,99),7000+k);
        }
    }

    size_t tv=0; for(auto*v:{&O.plain,&O.front,&O.neon,&O.bPlain,&O.bFront,&O.bNeon}) for(auto&g:*v) tv+=g.i.size()/3;
    printf("Open-world Neon Bay City + Route 99 + Bayview Village: %d buildings, %zu lamps, %zu triangles\n",bldCount,O.lamps.size(),tv);
}
