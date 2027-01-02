// The night city: house fronts along the streets, shops and neon, lamps, side streets, a harbour, and a skyline behind it all.
#ifdef __APPLE__
#import <CoreText/CoreText.h>
#import <CoreGraphics/CoreGraphics.h>
#endif
#include "name.h"
#include "props.h"
#include "citygrid.h"
#include "math.h"
#include "tram.h"
#include <algorithm>
static const float WALK=4.2f;                                                             // pavement between the verge and the house fronts
static const u8x4 STEEL={92,96,98,255}, DARK={26,27,29,255}, SM={200,90,0,0}, DM={120,130,0,0};
// ---------------------------------------------------------------- every glowing sign (all names invented), painted once into one picture
struct Tint { uint32_t h; float3 l; }; static const Tint NEON[9]={{0xFF2E88,{1,.10f,.34f}},{0x19E3FF,{.06f,.72f,1}},{0xFFB000,{1,.50f,.03f}},{0xFF2A1F,{1,.07f,.03f}},{0x35FF6B,{.08f,1,.22f}},{0x9B5CFF,{.38f,.14f,1}},{0xFFF1DC,{1,.86f,.64f}},{0x2F6BFF,{.06f,.20f,1}},{0xFF6A13,{1,.22f,.02f}}};
static const char*SHOP[20]={"CAFÉ MASSÉNA","La Promenade","ATELIER RIVIERA","BOULANGERIE AZUR","SOCCA DU COURS","Le Bar du Port","GLACIER NIÇOIS","Bistrot Saleya","GARAGE CÔTE D'AZUR","MOTO RIVIERA","Chez Marco","PALACE GARIBALDI","ESPRESSO BAR","CASQUES & CUIR","Disques du Soleil","HÔTEL DES ANGES","BARBIER DU PORT","PIZZA BELLANDA","FLEURS SALEYA","ROUTE 99 DINER"};
static const char*BLADE[16]={"HOTEL","CAFE","BAR","GLACES","BISTRO","MOTO","PIZZA","DINER","GARAGE","OUVERT","CLUB","TAPAS","PLAGE","CINEMA","ROOMS","PORT"}; static const int BLADEC[16]={3,2,0,1,5,3,4,8,2,6,0,1,3,2,7,4};
static const char*BIG[8][2]={{GAME_NAME,"RIVIERA CLASSIC · CÔTE D'AZUR"},{"APEX TUNING","STAGE 3 ECU & NOS"},{"ATELIER MASSÉNA","PEINTURE & NÉONS"},{"RIVIERA KINGS","ROYAL MOTORCYCLE SYNDICATE"},{"ASPHALT RATZ","SCRAPERS · DIRT & ASPHALT"},{"VIPER SYNDICATE","NIGHT VIPERS · STREET CLAN"},{"NITRO RIVIERA","DRAG 1000M · NUIT"},{"BAYVIEW SOUND","98.5 FM UNDERGROUND"}};
static const char*WAY[4][2]={{"PROMENADE","PLACE MASSÉNA"},{"VIEILLE VILLE","JARDIN ALBERT 1ER"},{"AUTOROUTE A8","DRAG 1000M NORD"},{"BAYVIEW VILLAGE","PORT RIVIERA"}};
// Street furniture uses the last two rows of the existing sign atlas.
static const char* const niceNames[]={"LE NEGRESCO","PALAIS DE LA MÉDITERRANÉE","COURS SALEYA","JEAN MÉDECIN","OPÉRA · VIEILLE VILLE","GARIBALDI","PROMENADE DES ANGLAIS","MASSÉNA"};
template<class Fill,class Type>
static void niceSigns(Fill fill,Type text){
    for(int i=0;i<8;i++){
        float x=256+448*(i%4), y=1792+128*(i/4);
        fill(x,y,i==0?0x3A0C16:i==1?0x192735:0x104479);
        text(niceNames[i],3,x+224,y+90,73,i<2?0xFFEAC1:0xFFFFFF,417,0);
    }
}
static void plaque(Geo& g,float3 p,float3 right,float width,int i,uint8_t glow=128){
    float x=256+448*(i%4), y=1792+128*(i/4);
    board(g,p,width,width*.22f,right,v3(0,1,0),{(x+3)/2048,(y+3)/2048,(x+445)/2048,(y+125)/2048},{0,140,glow,0});
}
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
    for(int i=0;i<4;i++){ float x=i*512,y=1536; fill(0x0A4F8C,CGRectMake(x,y,512,256)); CGContextSetRGBStrokeColor(c,1,1,1,1); CGContextSetLineWidth(c,7); CGContextStrokeRect(c,CGRectMake(x+10,y+10,492,236)); for(int j=0;j<2;j++){ float yy=y+100+j*104; text(WAY[i][j],3,x+286,yy,84,0xFFFFFF,360,0); CGContextSetRGBFillColor(c,1,1,1,1); CGContextBeginPath(c); float ax=x+68,ay=yy-30; if(j){ CGPoint p[7]={{ax-34,ay-9},{ax+4,ay-9},{ax+4,ay-28},{ax+36,ay},{ax+4,ay+28},{ax+4,ay+9},{ax-34,ay+9}}; CGContextAddLines(c,p,7); } else { CGPoint p[7]={{ax-9,ay+34},{ax-9,ay-4},{ax-28,ay-4},{ax,ay-36},{ax+28,ay-4},{ax+9,ay-4},{ax+9,ay+34}}; CGContextAddLines(c,p,7); } CGContextFillPath(c); } }
    { float y=1792; fill(0x060403,CGRectMake(0,y,256,256)); CGContextSetRGBFillColor(c,1,.60,.03,1); for(int j=0;j<13;j++)for(int i=0;i<13;i++){ int a=i-(6-abs(j-6)); if(a>=2&&a<=5) CGContextFillEllipseInRect(c,CGRectMake(12+i*18,y+11+j*18,14,14)); } }        // an arrow of lamps
    niceSigns([&](float x,float y,uint32_t h){ fill(h,CGRectMake(x,y,448,128)); },text);
    MTLTextureDescriptor*t=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm_sRGB width:S height:S mipmapped:YES]; id<MTLTexture> x=[d newTextureWithDescriptor:t]; [x replaceRegion:MTLRegionMake2D(0,0,S,S) mipmapLevel:0 withBytes:px.data() bytesPerRow:S*4]; id<MTLCommandBuffer> cb=[q commandBuffer]; id<MTLBlitCommandEncoder> b=[cb blitCommandEncoder]; [b generateMipmapsForTexture:x]; [b endEncoding]; [cb commit]; CGContextRelease(c); CGColorSpaceRelease(cs); for(auto f:F) CFRelease(f); return x;
}
#elif defined(__linux__)
#include "../linux/paint_neon.h"
#else
#include "../win/paint_neon.h"
#endif

// ---------------------------------------------------------------- one Niçois Mediterranean house
struct Spec { int style=0, mat=1, nf=5, gk=1, recess=18, seed=0, unit=1; float fh=3.2f, bay=2.7f, ww=.48f, wh=.58f, sill=.22f, gh=4.3f, lit=.42f; float3 tint=v3(.85f,.68f,.44f); bool terracotta=true; bool shutters=true; };
static u8x4 pack(float3 l,int a){ auto k=[](float v){ return uint8_t(std::clamp(sqrtf(std::max(v,0.f)),0.f,1.f)*255); }; return {k(l.x),k(l.y),k(l.z),uint8_t(a)}; }
static float3 along(float3 n){ return v3(-n.z,0,n.x); } static float yawOf(float3 t){ return atan2f(-t.z,t.x); }
static void wall(Geo&g,float3 a,float3 b,float y0,float y1,float base,int bays,const Spec&s,bool shops){
    float3 d=b-a; d.y=0; float len=length(d); d/=len; float3 n=v3(d.z,0,-d.x); uint32_t k=uint32_t(g.v.size()); auto B=[](float v){ return uint8_t(std::clamp(v,0.f,255.f)+.5f); };
    for(int i=0;i<4;i++){ float3 p=i&1?b:a; float y=i>>1?y1:y0; Vtx v={}; v.p={p.x,y,p.z}; v.n={n.x,n.y,n.z}; v.uv={i&1?float(bays):0.f,y-base}; v.col=pack(s.tint,s.style|s.unit<<4); v.jn={uint8_t(s.seed),B(s.lit*255),B(s.fh*50),B(len/bays*25)}; v.wt={B(s.ww*255),B(s.wh*255),B(s.gh*25),uint8_t(shops?s.gk:0)}; v.mr={uint8_t(s.nf),uint8_t(s.recess),uint8_t(s.mat),B(s.sill*255)}; g.v.push_back(v); }
    uint32_t t[6]={k,k+1,k+2,k+1,k+3,k+2}; g.i.insert(g.i.end(),t,t+6);
}
static void quad(Geo&g,float3 a,float3 b,float3 c,float3 d,u8x4 col,u8x4 mr){ float3 n=normalize(cross(b-a,c-a)); uint32_t k=uint32_t(g.v.size()); for(float3 p:{a,b,c,d}){ Vtx v={}; v.p={p.x,p.y,p.z}; v.n={n.x,n.y,n.z}; v.col=col; v.mr=mr; g.v.push_back(v); } uint32_t t[6]={k,k+1,k+2,k+1,k+3,k+2}; g.i.insert(g.i.end(),t,t+6); }
static int baysOf(float w,const Spec&s){ int u=std::max(1,int(roundf(6.4f/s.bay))); return std::max(1,int(roundf(w/s.bay/u)))*u; }
static float heightOf(const Spec&s){ return s.gh+s.nf*s.fh+.75f; }
static void terracottaRoof(Geo&P, float3 mid, float3 t, float3 n, float w, float dep, float H, float rise, int seed){
    // Classic Mediterranean hipped terracotta-tile roof with overhanging eaves
    const float ov=0.55f, hw=w*.5f+ov, hd=dep*.5f+ov;
    const float rw=std::max(0.6f, hw - hd*.55f), rd=std::max(0.4f, hd - hw*.35f);
    const float3 e0=mid-t*hw+n*hd+v3(0,H,0), e1=mid+t*hw+n*hd+v3(0,H,0), e2=mid+t*hw-n*hd+v3(0,H,0), e3=mid-t*hw-n*hd+v3(0,H,0);
    const float3 r0=mid-t*rw+n*rd+v3(0,H+rise,0), r1=mid+t*rw+n*rd+v3(0,H+rise,0), r2=mid+t*rw-n*rd+v3(0,H+rise,0), r3=mid-t*rw-n*rd+v3(0,H+rise,0);
    static const u8x4 TILES[4]={{182,82,46,255},{196,96,52,255},{166,74,42,255},{188,104,58,255}};
    const u8x4 tc=TILES[seed&3], tm={0,210,0,0};
    quad(P,e0,e1,r0,r1,tc,tm); quad(P,e1,e2,r1,r2,tc,tm);
    quad(P,e2,e3,r2,r3,tc,tm); quad(P,e3,e0,r3,r0,tc,tm);
    quad(P,r0,r1,r3,r2,tc,tm);
}
static void house(Geo&F,Geo&P,float3 c,float3 n,float w,float dep,Spec s,bool close,float foot=7){                                          // c = middle of the front, at street level; n = towards the street
    float3 t=along(n), A=c-t*(w/2), B=c+t*(w/2), C=B-n*dep, D=A-n*dep; float H=heightOf(s), y0=c.y-foot, y1=c.y+H; s.unit=std::clamp(int(roundf(6.4f/s.bay)),1,15); int nb=baysOf(w,s), nd=std::max(1,int(roundf(dep/s.bay)));
    wall(F,A,B,y0,y1,c.y,nb,s,close); Spec z=s; z.lit*=.8f; wall(F,B,C,y0,y1,c.y,nd,z,false); wall(F,C,D,y0,y1,c.y,nb,z,false); wall(F,D,A,y0,y1,c.y,nd,z,false);
    float yw=yawOf(t); float3 mid=c-n*(dep/2);
    const u8x4 creamTrim={238,228,204,255}, iron={34,36,40,255}, sm={0,190,0,0};
    // Terracotta Mediterranean pitched roof on Azuria Bay buildings!
    if(s.terracotta){
        terracottaRoof(P, mid, t, n, w, dep, H-.12f, std::clamp(std::min(w,dep)*.18f, 1.8f, 3.6f), s.seed);
    } else {
        uint32_t k=uint32_t(F.v.size()); for(float3 p:{A,B,D,C}){ Vtx v={}; v.p={p.x,y1-.4f,p.z}; v.n={0,1,0}; v.col=pack(s.tint,s.style); F.v.push_back(v); } uint32_t q[6]={k,k+1,k+2,k+1,k+3,k+2}; F.i.insert(F.i.end(),q,q+6);
        box(P,mid+v3(0,H,0),v3(w+.5f,.4f,dep+.5f),yw,creamTrim,sm);
    }
    if(!close) return;
    // White/cream Riviera cornice, balcony ledges, wrought-iron Juliet balconies & Provençal green shutters
    box(P,c+n*.14f+v3(0,H-.18f,0),v3(w+.35f,.34f,.48f),yw,creamTrim,sm);
    box(P,c+n*.10f+v3(0,s.gh-.08f,0),v3(w+.18f,.32f,.36f),yw,creamTrim,sm);
    for(int k=1;k<s.nf;k+=2) box(P,c+n*.12f+v3(0,s.gh+k*s.fh,0),v3(w+.14f,.16f,.42f),yw,creamTrim,sm);
    if(s.shutters){
        constexpr u8x4 shutters[]={{41,90,77,255},{69,115,93,255},{53,94,117,255},
                                   {97,132,126,255},{61,94,74,255}};
        const float bayW=w/std::max(1,nb), win=bayW*s.ww;
        // Reserve projecting lintels and planters for the lower floors of
        // the waterfront, old town and central shopping streets.
        bool centre=(c.z<45.f && c.z>-560.f && c.x>-510.f && c.x<940.f);
        auto up=v3(0,1,0);
        for(int f=0;f<s.nf;f++){
            float sill=s.gh+(f+s.sill)*s.fh, height=s.fh*s.wh;
            for(int b=0;b<nb;b++){
                auto base=c+t*((b+.5f)*bayW-w*.5f)+up*sill;
                int id=s.seed*53+f*17+b;
                float width=std::min(.51f,(bayW-win)*.45f);
                auto sc=shutters[(s.seed+(h01(id,5)<.18f))%5];
                for(float side:{-1.f,1.f}){
                    // Rotate the shutter about its hinge, leaving the glass clear.
                    float angle=h01(id,int(side)+3)<.23f?.71f:.055f;
                    auto hinge=base+t*(side*(win*.5f+.035f))+n*.05f;
                    auto leaf=hinge+(t*(side*cosf(angle))+n*sinf(angle))*(width*.5f);
                    if(f<2 && centre){
                        box(P,leaf+up*(height*.5f),v3(width,height,.067f),yw-side*angle,sc,{0,196,0,152});
                    }else{
                        auto outer=leaf+(leaf-hinge), top=up*height;
                        quad(P,hinge,outer,hinge+top,outer+top,sc,{0,196,0,152});
                        quad(P,outer,hinge,outer+top,hinge+top,sc,{0,196,0,152});
                    }
                }
                bool balcony=f%2==0 && (b+s.seed)%2==0;
                if(!balcony && (f>1 || !centre)) continue;
                box(P,base+n*.145f-up*.06f,v3(win+.32f,.13f,.39f),yw,creamTrim,sm);
                if(f==0 && centre)
                    box(P,base+n*.12f+up*(height+.105f),v3(win+.39f,.17f,.29f),yw,creamTrim,sm);
                if(!balcony) continue;
                auto rail=base+n*.34f;
                box(P,rail+up*.69f,v3(win+.19f,.054f,.055f),yw,iron,DM);
                if(f>2 || !centre){
                    for(float side:{-1.f,1.f}){
                        auto edge=rail+t*(side*win*.5f);
                        auto z=edge+t*.035f;
                        quad(P,edge,z,edge+up*.69f,z+up*.69f,iron,DM);
                    }
                    continue;
                }
                box(P,rail+up*.12f,v3(win+.19f,.044f,.05f),yw,iron,DM);
                // Thin uprights are two-sided ribbons rather than six-sided posts.
                for(int j=0;j<=8;j++){
                    auto a=rail+t*((win+.16f)*(j*.125f-.5f));
                    auto z=a+t*.026f;
                    quad(P,a,z,a+up*.69f,z+up*.69f,iron,DM);
                    quad(P,z,a,z+up*.69f,a+up*.69f,iron,DM);
                }
                if(h01(id,9)<.28f){
                    auto pot=rail+up*.56f+n*.125f;
                    box(P,pot,v3(.91f,.22f,.23f),yw,{168,79,51,255},sm);
                    box(P,pot+up*.16f,v3(.96f,.14f,.26f),yw,{46,99,59,255},sm);
                    for(int j=-1;j<=1;j++){
                        auto bud=pot+up*(.23f+.04f*h01(id,j))+t*(j*.30f);
                        tube(P,{bud-up*.078f,bud+up*.087f},.12f,.044f,5,
                             id%2?u8x4{210,45,77,255}:u8x4{236,157,63,255},sm);
                    }
                }
            }
        }
    }
}
// Mediterranean street-level cafés, striped Riviera awnings, café umbrellas & warm signage
static void shopfront(Geo&P,Geo&E,std::vector<Light>&L,float3 c,float3 n,float w,const Spec&s,bool busy,float&lastLight,float here,bool vivid=false){
    float3 t=along(n); float yw=yawOf(t); int un=std::clamp(int(roundf(6.4f/s.bay)),1,15), nb=baysOf(w,s), units=std::max(1,nb/un); float W=w/units, top=std::min(s.gh-1.05f,3.15f); auto R=[&](int u,int k){ return h01(s.seed*53+u*7+k*101,k*13+u); };
    for(int u=0;u<units;u++){ bool open=h01(u+s.seed*17,3)<.78f; float x=(u+.5f)*W-w/2; float3 q=c+t*x; if(open){ int id=int(R(u,1)*20); float bw=std::min(W-.5f,4.5f), bh=bw/5.33f; box(P,q+n*.10f+v3(0,top+.14f+bh/2,0),v3(bw+.10f,bh+.10f,.16f),yw,DARK,DM); board(E,q+n*.19f+v3(0,top+.14f+bh/2,0),bw,bh,t,v3(0,1,0),shopR(id),{uint8_t(busy&&R(u,8)<.42f?3:0),uint8_t(R(u,3)*255),uint8_t(s.seed%3?36:48),0});
            if(R(u,4)<.60f){ float d=1.55f, y=top+.06f; u8x4 c0=pack(R(u,5)<.45f?v3(.68f,.12f,.08f):R(u,5)<.78f?v3(.06f,.28f,.54f):v3(.84f,.46f,.08f),255), c1={244,238,224,255}; int m=std::max(2,int((W-.6f)/.55f)); for(int k=0;k<m;k++){ float a=-(m*.55f)/2+k*.55f; float3 A=q+t*a+v3(0,y,0),B=A+t*.55f,o=n*d-v3(0,.52f,0); quad(P,A,B,A+o,B+o,k&1?c1:c0,{0,200,0,0}); quad(P,A+o,B+o,A+o-v3(0,.24f,0),B+o-v3(0,.24f,0),k&1?c1:c0,{0,200,0,0}); } }
            // Vieille Ville sidewalk café parasol (Photo 2)
            if(busy && R(u,9)<.32f){
                float3 up=q+n*2.2f;
                u8x4 uc=(u&1)?u8x4{224,74,48,255}:u8x4{242,232,208,255};
                tube(P,{up,up+v3(0,2.45f,0)},.05f,.04f,6,DARK,DM);
                lathe(P,up+v3(0,2.15f,0),{simd_make_float2(1.25f,0),simd_make_float2(.95f,.28f),simd_make_float2(.08f,.55f)},8,[&](int){return uc;},{0,200,0,0});
            }
            if(here-lastLight>16){ lastLight=here; const bool tube=vivid&&!(id%3==0&&SHOP[id][1]<'a'); float3 k=tube?NEON[int(h01(id,77)*9)].l:v3(1,.78f,.48f); L.push_back({make_float4(q+n*1.6f+v3(0,2.5f,0),vivid?12:10),make_float4(k*(tube?52:28),0),make_float4(0,-1,0,-1)}); } } }
    if(busy && R(90,6)<(vivid?.80f:.38f)){ int id=int(R(0,7)*16); float x=(R(0,8)-.5f)*(w-2), y=s.gh+2.1f, bw=1.05f, bh=3.8f; if(y+bh/2<heightOf(s)){ float3 q=c+t*x+n*(.40f+bw/2)+v3(0,y,0); box(P,q,v3(.16f,bh+.10f,bw+.10f),yw,DARK,DM); board(E,q+t*.09f,bw,bh,-n,v3(0,1,0),bladeR(id),{0,uint8_t(R(0,12)*255),42,0}); board(E,q-t*.09f,bw,bh,n,v3(0,1,0),bladeR(id),{0,uint8_t(R(0,12)*255),42,0}); if(vivid) L.push_back({make_float4(q+n*1.1f-v3(0,.8f,0),13),make_float4(NEON[BLADEC[id]].l*70,0),make_float4(0,-1,0,-1)}); } }
}
// Shared walk cycle. The support foot moves backwards at walking speed,
// the other foot swings forward. The same proportions are used at rest.
enum class Posture { Walk, Stand, Sit };
static void pedestrian(Geo& g,float3 p,float3 f,Posture pose,u8x4 shirt,float phase=0,int style=-1){
    if(style<0) style=std::abs(int(p.x*3+p.z))%Stroll::styles;
    constexpr u8x4 skins[]={{206,148,108,255},{146,88,60,255},{234,177,142,255}};
    constexpr u8x4 fabrics[]={{45,61,83,255},{201,176,132,255},{54,58,66,255}};
    constexpr u8x4 heads[]={{66,42,29,255},{40,32,28,255},{142,81,45,255}};
    const auto skin=skins[style],denim=fabrics[style],hair=heads[style];
    constexpr u8x4 cotton={0,210,0,0}, shoe={236,230,212,255};
    const bool walk=pose==Posture::Walk, sit=pose==Posture::Sit;
    const auto cloth=walk?u8x4{0,180,0,200}:cotton;
    auto up=v3(0,1,0), right=cross(up,f);
    float hip=sit?.54f:walk?.895f-.023f*cosf(12.56637f*phase):.90f;
    float sway=walk?sinf(6.283185f*phase)*.027f:0;
    auto base=p+up*hip+right*sway;
    auto ring=[&](float3 c,float r,float end,float h,u8x4 col,u8x4 mat){
        tube(g,{c,c+up*h},r,end,9,col,mat);
    };
    float yaw=yawOf(along(f)), height=style==1?.035f:style==2?-.036f:0;
    auto shoulderLine=base+up*(.42f+height);
    ring(base-up*.065f,.146f,.134f,.15f,denim,cotton);
    // Fitted waist and sloped shoulders. Offset the head slightly forward.
    tube(g,{base+up*.02f,base+up*.18f,shoulderLine,shoulderLine+up*.029f},
         .145f,.18f,10,shirt,cloth);
    ring(shoulderLine+up*.027f,.18f,.064f,.078f,shirt,cloth);
    ring(shoulderLine+up*.051f,.065f,.058f,.17f,skin,cotton);
    auto chin=shoulderLine+up*.167f+f*.037f;
    tube(g,{chin,chin+up*.046f,chin+up*.15f},.069f,.101f,10,skin,cotton);
    ring(chin-up*.017f,.014f,.071f,.023f,skin,cotton);
    ring(chin-f*.013f+up*.133f,.109f,.099f,.061f,hair,cotton);
    ring(chin-f*.013f+up*.194f,.099f,.027f,.038f,hair,cotton);
    box(g,chin+up*.085f+f*.091f,v3(.032f,.037f,.045f),yaw,skin,cotton);
    for(float side:{-1.f,1.f}){
        ring(chin+up*.074f+right*(side*.092f),.017f,.017f,.049f,skin,cotton);
        box(g,chin+up*.112f+f*.089f+right*(side*.044f),v3(.078f,.043f,.026f),yaw,DARK,SM);
    }
    if(style==0){ // cap and canvas rucksack
        ring(chin+up*.153f,.119f,.079f,.076f,denim,cotton);
        box(g,chin+up*.165f+f*.105f,v3(.179f,.015f,.162f),yaw,denim,cotton);
        auto bag=shoulderLine-up*.124f-f*.194f;
        box(g,bag,v3(.285f,.345f,.128f),yaw,{103,67,44,255},cotton);
        box(g,bag-f*.077f-up*.06f,v3(.234f,.124f,.072f),yaw,denim,cotton);
        for(float side:{-1.f,1.f}){
            auto strap=shoulderLine+right*(side*.119f);
            tube(g,{strap-f*.174f,strap+up*.061f,strap+f*.138f-up*.071f,
                    strap+f*.112f-up*.212f},.022f,.019f,5,denim,cotton);
        }
    }else if(style==1){
        ring(shoulderLine+up*.08f,.116f,.089f,.036f,shoe,cotton);
        ring(chin-f*.016f+up*.189f,.108f,.049f,.059f,hair,cotton);
    }else{
        tube(g,{chin+up*.132f-f*.063f,chin+up*.113f-f*.172f,chin-up*.10f-f*.18f},
             .079f,.048f,7,hair,cotton);
        ring(shoulderLine-up*.166f,.174f,.177f,.033f,shoe,cotton);
    }
    for(float side:{-1.f,1.f}){
        float t=walk?fmodf(phase+(side>0?.5f:0.f),1.f):.25f;
        float swing=std::max(0.f,(t-.5f)*2);
        float z=Stroll::stride*(.25f-t+swing*swing*(3-2*swing));
        auto ankle=p+right*(.102f*side)+f*(sit?.40f:z)+up*(.095f+.135f*sinf(swing*3.141593f));
        auto joint=base+right*(.089f*side);
        auto leg=ankle-joint;
        auto knee=(ankle+joint)*.5f+normalize(f*dot(-leg,up)+up*dot(leg,f))*
                  sqrtf(std::max(.0001f,.423f*.423f-dot(leg,leg)*.25f));
        tube(g,{joint,knee},.093f,.069f,7,denim,cotton);
        tube(g,{knee,knee+(ankle-knee)*.35f,ankle},.07f,.041f,7,style==1?skin:denim,cotton);
        box(g,ankle+f*.062f-up*.043f,v3(.116f,.098f,.239f),yawOf(along(f)),shoe,cotton);
        auto arm=right*side;
        auto shoulder=shoulderLine+arm*.168f;
        auto elbow=shoulder+arm*.06f-up*.29f-f*(z*.45f);
        auto hand=elbow+f*(sit?.265f:.067f-z*.51f)-up*(sit?.032f:.244f);
        tube(g,{shoulder+up*.036f,(shoulder+elbow)*.5f},.081f,.073f,7,shirt,cloth);
        tube(g,{(shoulder+elbow)*.5f,elbow,hand},.057f,.038f,6,skin,cotton);
        ring(hand-up*.055f,.036f,.047f,.09f,skin,cotton);
    }
}

namespace Riviera {
constexpr u8x4 ivory={248,239,210,255}, iron={35,54,51,255}, teak={166,99,53,255};
constexpr u8x4 timber={0,142,0,151}, stone={0,195,0,150}, matte={0,201,0,0};
constexpr u8x4 canvas[]={{174,41,46,255},{18,99,92,255},{41,79,139,255},{226,146,34,255}};

// Lobed crowns, lit tips and individual blooms replace rectangular shrubs.
static void flowers(Geo& g,float3 p,int seed){
    const u8x4 blooms[]={{231,68,99,255},{251,181,54,255},{209,75,161,255},ivory};
    for(int k=0;k<6;k++){
        float a=k*2.4f, h=.21f+.16f*h01(seed,k);
        auto q=p+v3(.29f*cosf(a),0,.29f*sinf(a));
        lathe(g,q,{simd_make_float2(.18f,0),simd_make_float2(.285f,h*.63f),
                   simd_make_float2(.09f,h),simd_make_float2(0,h)},5,
              [](int i){return i?u8x4{74,134,54,255}:u8x4{29,88,49,255};},matte);
        auto bud=q+v3(.06f*cosf(a),h,0);
        lathe(g,bud,{simd_make_float2(.088f,-.05f),simd_make_float2(.125f,.022f),
                     simd_make_float2(0,.097f)},5,[&](int){return blooms[seed%4];},matte);
    }
}
static void canopy(Geo& g,float3 p,float3 n,int count,float depth,u8x4 color){
    auto t=along(n), down=v3(0,-.24f,0);
    for(int k=0;k<count;k++){
        auto a=p+t*((k-count*.5f)*.55f), b=a+t*.55f;
        auto edge=n*depth+down*1.65f;
        auto col=k%2?ivory:color;
        quad(g,b,a,b+edge,a+edge,col,matte);
        quad(g,b+edge,a+edge,b+edge+down,a+edge+down,col,matte);
    }
}
static void bistro(Geo& g,float3 p,float3 n,int id){
    auto t=along(n), up=v3(0,1,0);
    float yaw=yawOf(t);
    tube(g,{p,p+up*.72f},.062f,.044f,7,iron,DM);
    lathe(g,p,{simd_make_float2(.36f,.72f),simd_make_float2(.36f,.773f),
               simd_make_float2(0,.773f)},12,[](int k){return k?ivory:teak;},DM);
    for(float side:{-1.f,1.f}){
        auto chair=p+t*(side*.66f);
        box(g,chair+up*.43f,v3(.4f,.063f,.415f),yaw,teak,timber);
        box(g,chair+t*(side*.19f)+up*.78f,v3(.044f,.19f,.412f),yaw,canvas[id%4],matte);
        for(float z:{-.18f,.18f}){
            auto foot=chair+n*z;
            tube(g,{foot-t*(side*.166f),foot-t*(side*.166f)+up*.42f,
                    foot+t*(side*.17f)+up*.42f,foot+t*(side*.17f)},.019f,.019f,5,iron,DM);
            tube(g,{foot+t*(side*.17f)+up*.42f,foot+t*(side*.19f)+up*.79f},.019f,.019f,5,iron,DM);
        }
        auto cup=p+t*(side*.165f);
        tube(g,{cup+up*.775f,cup+up*.87f},.04f,.055f,7,ivory,matte);
        if(side>0?id%3==0:id%2==0)
            pedestrian(g,chair,-t*side,Posture::Sit,side>0?ivory:canvas[(id+1)%4]);
    }
}
static void terrace(Geo& g,Geo& signs,std::vector<Light>& lights,float3 front,float3 n,int id){
    auto up=v3(0,1,0), t=along(n);
    float yaw=yawOf(t);
    auto accent=canvas[id%4];
    auto floor=front+up*.18f;
    box(g,floor+n*1.91f-up*.12f,v3(20.8f,.24f,3.8f),yaw,{210,190,157,255},stone);
    for(int k=-2;k<=2;k++){
        auto q=floor+t*(4.15f*k);
        for(float h:{.27f,1.97f,2.42f})
            box(g,q+n*.23f+up*h,v3(3.17f,.08f,.09f),yaw,teak,timber);
        if(k==0 || k==2) continue;
        canopy(g,q+up*2.71f,n,7,2.28f,accent);
        bistro(g,q+n*1.42f,n,id+k+2);
        box(g,q+n*1.08f+up*2.25f,v3(.29f,.19f,.29f),yaw,{255,191,102,255},{0,60,148,255});
    }
    for(float x:{-9.6f,4.15f,8.3f}){
        auto p=floor+n*1.44f+t*x;
        tube(g,{p,p+up*.56f},.28f,.42f,9,{174,84,53,255},matte);
        flowers(g,p+up*.51f,id+int(x+10));
    }
    const int names[]={7,4,12,10,6,3,17,1};
    auto sign=front+up*3.59f;
    box(g,sign+n*.20f,v3(3.05f,.68f,.24f),yaw,iron,DM);
    board(signs,sign+n*.33f,2.96f,.56f,t,up,shopR(names[id%8]),{0,137,78,0});
    lights.push_back({make_float4(front+n*2.2f+up*2.35f,8),
                      make_float4(v3(1,.58f,.27f)*32,0),make_float4(0,-1,0,-1)});
}
}

// Recessed arch with a glass fanlight and a raised stone archivolt.
static void arcade(Geo& g,float3 foot,float3 n,float r,float spring,u8x4 stone){
    const auto t=along(n), up=v3(0,1,0);
    const float yaw=yawOf(t);
    const u8x4 glass={41,60,67,255}, stoneMat={0,180,0,0};
    box(g,foot+up*(spring*.5f)+n*.06f,v3(2*r,spring,.16f),yaw,glass,{35,52,0,0});
    for(float side:{-1.f,1.f}){
        auto post=foot+t*(side*(r+.09f));
        box(g,post+up*(spring*.5f)+n*.16f,v3(.23f,spring,.36f),yaw,stone,stoneMat);
        box(g,post+up*spring+n*.2f,v3(.46f,.23f,.45f),yaw,stone,stoneMat);
    }
    const auto center=foot+up*spring+n*.15f;
    std::vector<float3> rim;
    for(int k=0;k<=10;++k){
        float a=k*.31415927f;
        const auto d=t*cosf(a)+up*sinf(a);
        rim.push_back(center+d*(r+.05f));
        if(k){
            auto a0=rim[k-1], a1=rim[k];
            auto b0=a0,b1=a1; b0.y=b1.y=center.y-.02f;
            quad(g,b1,b0,a1,a0,glass,{30,60,0,0});
        }
    }
    tube(g,rim,.14f,.14f,6,stone,stoneMat);
    box(g,center+n*.07f,v3(2*r,.105f,.16f),yaw,stone,stoneMat);
}

// ---------------------------------------------------------------- Mediterranean Niçois building palette (warm tangerine, ochre, terracotta, rose, cream — zero Manhattan skyscrapers!)
static Spec specFor(int d,int seed,bool belleEpoque=false){
    auto R=[&](int k){ return h01(seed*13+k*3,seed*7+k*5+1); }; Spec s; s.seed=int(R(0)*255);
    static const float3 NICOIS[8]={
        v3(.94f,.66f,.26f), // Ocre doré niçois (Photo 2 & 3)
        v3(.86f,.34f,.22f), // Rouge terracotta / Place Masséna
        v3(.95f,.54f,.28f), // Mandarine / Abricot Vieille Ville (Photo 2)
        v3(.90f,.52f,.48f), // Rose pastel niçois (Photo 2)
        v3(.94f,.88f,.76f), // Crème Belle-Époque
        v3(.90f,.78f,.50f), // Sable doré méditerranéen
        v3(.82f,.42f,.26f), // Terre de Sienne génoise (Port Lympia)
        v3(.90f,.82f,.70f), // Pierre calcaire claire
    };
    s.style=0; s.mat=1; s.terracotta=true; s.shutters=true;
    s.fh=3.1f+.25f*R(2); s.bay=2.5f+.65f*R(3); s.ww=.44f+.08f*R(4); s.wh=.60f; s.sill=.20f; s.gh=4.3f; s.recess=16; s.lit=.44f; s.gk=1;
    if(d==0 || belleEpoque){
        // Promenade des Anglais / Carré d'Or: stately 5-7 storey Belle-Époque cream, golden ochre & rose palaces
        s.nf=5+int(R(1)*2.4f);
        s.tint=(R(5)<.52f)?NICOIS[4]:(R(5)<.78f?NICOIS[5]:NICOIS[3]);
        s.gk=(R(6)<.65f)?1:2;
    } else if(d==1){
        // Vieille Ville: vibrant 4-5 storey tangerine, golden ochre, terracotta & pastel-pink facades (Photo 2!)
        s.nf=4+int(R(1)*2.2f); s.bay=2.25f+.45f*R(3);
        s.tint=NICOIS[int(R(5)*4)];
    } else if(d==4){
        // Port d'Azuria (Port Lympia, Photo 3): iconic Genoese golden-ochre and Pompeian red quayside facades
        s.nf=4+int(R(1)*2.1f);
        s.tint=(R(5)<.52f)?NICOIS[0]:(R(5)<.84f?NICOIS[1]:NICOIS[6]);
    } else if(d==5){
        // Cimiez / Foothills: sunlit cream, yellow & rose Niçois villas/apartments (3-5 storeys)
        s.nf=3+int(R(1)*2.4f);
        s.tint=NICOIS[4+int(R(5)*4)];
    } else {
        // Jean-Médecin / Carré d'Or / Centre: 5-6 storey Haussmann/Niçois mixed palette
        s.nf=4+int(R(1)*2.6f);
        s.tint=NICOIS[int(R(5)*8)];
    }
    return s;
}

bool cityBend(const Track&T,int i,int side){ float sg=side?1:-1; for(int q=-14;q<=14;q+=2) if(T.curv[T.wrap(i+q)]*sg<-1/85.f) return true; return false; }
static void barriers(const Track&T,int c,Geo&P,Geo&E){ (void)T; (void)c; (void)P; (void)E; }
static void lamp(Geo&P,std::vector<Light>&L,float3 p,float3 in,float reach,float3 col,float power){ float yw=yawOf(in); u8x4 k={46,56,52,255}; const float H=8.4f; tube(P,{p-v3(0,.3f,0),p+v3(0,1.1f,0)},.14f,.12f,10,k,DM); tube(P,{p+v3(0,1.1f,0),p+v3(0,H-1,0),p+in*.25f+v3(0,H-.35f,0),p+in*.9f+v3(0,H,0),p+in*reach+v3(0,H+.12f,0)},.075f,.045f,10,k,DM); float3 h=p+in*(reach+.28f)+v3(0,H+.12f,0); box(P,h,v3(.72f,.14f,.36f),yw,k,DM); box(P,h-v3(0,.07f,0),v3(.58f,.08f,.28f),yw,pack(col,255),{0,55,160,255}); L.push_back({make_float4(h-v3(0,.25f,0),30),make_float4(col*power,0),make_float4(0,-1,0,.10f)}); }
// Iconic Nice Promenade des Anglais Belle-Époque twin-globe warm candélabre
static void promLamp(Geo&P,std::vector<Light>&L,float3 p,float3 side,float3 col,float power,bool addDynamicLight=true){
    const u8x4 ivory={224,222,216,255}, base={188,186,180,255}, globe={255,198,108,255};
    const float H=7.6f;
    tube(P,{p-v3(0,.25f,0),p+v3(0,1.15f,0)},.19f,.13f,10,base,DM);
    tube(P,{p+v3(0,1.15f,0),p+v3(0,H,0)},.10f,.068f,10,ivory,DM);
    // Decorative twin-arm Belle-Époque brackets + luminous warm globes
    for(float s : {-1.f, 1.f}){
        float3 tip=p+side*(s*.82f)+v3(0,H+.34f,0);
        tube(P,{p+v3(0,H-.38f,0),p+side*(s*.46f)+v3(0,H-.08f,0),tip-v3(0,.22f,0)},.045f,.032f,8,ivory,DM);
        lathe(P,tip-v3(0,.22f,0),{simd_make_float2(.08f,0),simd_make_float2(.26f,.16f),simd_make_float2(.28f,.30f),simd_make_float2(.19f,.46f),simd_make_float2(.05f,.54f)},10,[&](int){ return globe; },{0,30,175,255});
    }
    // Central finial globe
    lathe(P,p+v3(0,H+.26f,0),{simd_make_float2(.08f,0),simd_make_float2(.24f,.15f),simd_make_float2(.25f,.28f),simd_make_float2(.16f,.42f),simd_make_float2(.04f,.48f)},10,[&](int){ return globe; },{0,30,175,255});
    if(addDynamicLight)
        L.push_back({make_float4(p+v3(0,H-.15f,0),34),make_float4(col*power,0),make_float4(0,-1,0,.04f)});
}
// Iconic Port de Nice yellow lattice gantry crane (A-frame legs, diagonal bracing, cab & angled jib boom)
static void portLatticeCrane(Geo&P,float3 base,float yaw){
    const u8x4 yel={236,184,36,255}, yelD={198,148,24,255}, cabGlass={48,74,92,255}, cable={46,50,56,255};
    const u8x4 cm={125,95,0,0};
    const float3 fwd=v3(sinf(yaw),0,cosf(yaw)), rt=v3(fwd.z,0,-fwd.x), up=v3(0,1,0);
    auto at=[&](float x,float y,float z){ return base+rt*x+up*y+fwd*z; };
    const float bX=4.6f, bZ=4.6f, tX=2.2f, tZ=2.2f, pH=13.5f;
    // 4 splayed steel A-frame portal legs + horizontal rings + X-bracing
    const float sx[4]={-1,1,1,-1}, sz[4]={-1,-1,1,1};
    for(int i=0;i<4;i++){
        tube(P,{at(sx[i]*bX,0,sz[i]*bZ),at(sx[i]*tX,pH,sz[i]*tZ)},.44f,.34f,8,yel,cm);
        int j=(i+1)&3;
        tube(P,{at(sx[i]*bX*.75f,4.5f,sz[i]*bZ*.75f),at(sx[j]*bX*.75f,4.5f,sz[j]*bZ*.75f)},.22f,.22f,6,yelD,cm);
        tube(P,{at(sx[i]*tX,pH,sz[i]*tZ),at(sx[j]*tX,pH,sz[j]*tZ)},.28f,.28f,6,yel,cm);
        tube(P,{at(sx[i]*bX*.75f,4.5f,sz[i]*bZ*.75f),at(sx[j]*tX,pH,sz[j]*tZ)},.14f,.14f,6,yelD,cm);
        tube(P,{at(sx[j]*bX*.75f,4.5f,sz[j]*bZ*.75f),at(sx[i]*tX,pH,sz[i]*tZ)},.14f,.14f,6,yelD,cm);
    }
    // Slewing deck + machinery house + operator cab
    box(P,at(0,pH+1.1f,0),v3(5.4f,1.6f,5.6f),yaw,yel,cm);
    box(P,at(0,pH+3.6f,-1.8f),v3(4.2f,3.6f,5.2f),yaw,yelD,cm);
    box(P,at(1.6f,pH+3.2f,2.6f),v3(2.2f,2.6f,2.6f),yaw,yel,cm);
    box(P,at(1.6f,pH+3.3f,3.95f),v3(1.8f,1.4f,.12f),yaw,cabGlass,{25,35,0,0});
    // Tall angled lattice jib boom rising forward toward the harbour water + apex A-frame
    const float3 j0=at(0,pH+2.6f,2.2f), j1=at(0,pH+22.5f,17.5f), apex=at(0,pH+11.5f,-1.2f);
    for(float dx : {-1.15f, 1.15f}){
        tube(P,{j0+rt*dx, j1+rt*(dx*.45f)},.22f,.15f,6,yel,cm);
        tube(P,{j0+rt*dx-up*1.2f, j1+rt*(dx*.45f)-up*.7f},.18f,.13f,6,yelD,cm);
        tube(P,{at(dx*1.4f,pH+5.0f,-2.2f), apex+rt*(dx*.7f)},.20f,.16f,6,yel,cm);
        tube(P,{apex+rt*(dx*.7f), j1+rt*(dx*.45f)},.10f,.09f,6,cable,SM);
    }
    for(int s=1;s<=6;s++){
        float u=float(s)/7.f;
        float3 m0=j0+(j1-j0)*u, m1=j0+(j1-j0)*(u+.12f);
        float w=lerpf(1.15f,.52f,u);
        tube(P,{m0-rt*w, m0+rt*w},.10f,.10f,5,yelD,cm);
        tube(P,{m0-rt*w, m1+rt*w-up*.9f},.09f,.09f,5,yelD,cm);
        tube(P,{m0+rt*w, m1-rt*w-up*.9f},.09f,.09f,5,yelD,cm);
    }
    // Suspended steel hoist cable + yellow hook block & red aviation beacon
    tube(P,{j1, j1-up*14.5f},.06f,.05f,6,cable,SM);
    box(P,j1-up*15.0f,v3(.75f,1.1f,.55f),yaw,yel,cm);
    box(P,j1+up*.6f,v3(.65f,.65f,.65f),yaw,{255,48,28,255},{0,30,230,255});
}
// Lightweight Vauban pedestrian barrier + cheering street-race spectator silhouette
static void crowdBarrier(Geo&P,float3 c,float yaw){
    const u8x4 galv={172,178,184,255};
    const float3 rt=v3(cosf(yaw),0,-sinf(yaw)), up=v3(0,1,0);
    tube(P,{c-rt*1.25f+up*1.08f, c+rt*1.25f+up*1.08f},.032f,.032f,6,galv,SM);
    tube(P,{c-rt*1.25f+up*.20f,  c+rt*1.25f+up*.20f}, .028f,.028f,6,galv,SM);
    for(float x : {-1.22f, -.74f, -.25f, .25f, .74f, 1.22f})
        tube(P,{c+rt*x+up*(fabsf(x)>1.1f?0.f:.20f), c+rt*x+up*1.08f},.024f,.024f,5,galv,SM);
}
static void spectator(Geo&P,float3 p,float yaw,int seed){
    static const u8x4 TOPS[7]={{232,232,236,255},{36,42,52,255},{196,42,46,255},{42,96,156,255},{228,156,44,255},{48,128,84,255},{138,52,148,255}};
    static const u8x4 PANTS[3]={{44,62,92,255},{32,34,40,255},{142,126,104,255}};
    static const u8x4 SKIN[3]={{218,176,144,255},{196,150,118,255},{152,108,78,255}};
    const u8x4 top=TOPS[seed%7], leg=PANTS[(seed/7)%3], sk=SKIN[(seed/3)%3], hair={42,32,26,255};
    const float sc=.94f+.12f*h01(seed,19);
    const float3 fwd=v3(sinf(yaw),0,cosf(yaw)), rt=v3(fwd.z,0,-fwd.x), up=v3(0,1,0);
    // Legs, torso, arms (some raised/holding phone camera!), head
    for(float s : {-1.f, 1.f})
        tube(P,{p+rt*(s*.11f*sc), p+rt*(s*.10f*sc)+up*(.84f*sc)},.085f*sc,.095f*sc,6,leg,{0,210,0,0});
    box(P,p+up*(1.15f*sc),v3(.40f*sc,.58f*sc,.23f*sc),yaw,top,{0,200,0,0});
    for(float s : {-1.f, 1.f}){
        const bool cheer=(seed%3==0 && s>0) || (seed%5==1);
        float3 sh=p+rt*(s*.24f*sc)+up*(1.38f*sc);
        float3 hand=cheer?(sh+fwd*(.24f*sc)+up*(.26f*sc)):(sh+rt*(s*.04f*sc)-up*(.46f*sc));
        tube(P,{sh,hand},.058f*sc,.046f*sc,5,(seed&1)?top:sk,{0,195,0,0});
    }
    lathe(P,p+up*(1.50f*sc),{simd_make_float2(.07f*sc,0),simd_make_float2(.11f*sc,.11f*sc),simd_make_float2(.10f*sc,.21f*sc),simd_make_float2(.03f*sc,.25f*sc)},8,[&](int k){ return k>=2?hair:sk; },{0,190,0,0});
}

// One shared, double-ended three-section set. Body, bellows, glazing and
// wheels are baked together so only one extra draw per visible car is needed.
static void tramBody(Geo& g){
    const u8x4 ivory={220,219,207,255}, glass={23,44,55,255}, red={169,38,31,255};
    const u8x4 enamel={62,95,0,0}, window={95,24,0,0}, tire={18,24,27,255};
    auto part=[&](float x,float y,float z,float w,float h,float d,u8x4 c,u8x4 m){
        box(g,v3(x,y,z),v3(w,h,d),0,c,m);
    };
    for(int k=-1;k<=1;k++){
        float x=9.6f*k;
        part(x,1.68f,0,8.94f,2.77f,2.51f,ivory,enamel);
        part(x,1.98f,0,8.96f,1.4f,2.56f,glass,window);
        part(x,1.19f,0,8.96f,.15f,2.58f,red,enamel);
        part(x,3.04f,0,8.96f,.28f,2.57f,red,enamel);
        part(x,3.32f,0,6.1f,.33f,1.96f,STEEL,DM);
        for(float side:{-1.f,1.f}){
            for(float b:{-3.1f,3.1f}){
                part(x+b,1.54f,side*1.295f,1.3f,2.52f,.06f,glass,window);
                part(x+b,1.36f,side*1.33f,1.27f,.068f,.04f,ivory,enamel);
                part(x+b,1.53f,side*1.33f,.05f,2.54f,.04f,ivory,SM);
                part(x+b,.38f,side*1.33f,1.3f,.085f,.06f,{251,184,39,255},SM);
                auto hub=v3(x+b,.39f,side*1.02f);
                tube(g,{hub,hub+v3(0,0,.2f*side)},.39f,.39f,12,tire,DM);
            }
            part(x,2.53f,1.29f*side,4.8f,.06f,.04f,{239,214,172,255},{0,60,58,255});
            for(int j=-1;j<=1;j++)
                part(x+1.23f*j,2.01f,1.29f*side,.11f,1.35f,.048f,STEEL,DM);
        }
    }
    // Contact shoe tracks the wire. The whole car is one rigid mesh.
    for(float z:{-.46f,.46f}){
        tube(g,{v3(-1,3.46f,z),v3(1,4.52f,z),v3(-.65f,5.41f,z)},.065f,.052f,5,DARK,SM);
    }
    part(-.65f,5.44f,0,.17f,.08f,1.64f,DARK,SM);
    for(float side:{-1.f,1.f}){
        for(int j=-3;j<=3;j++)
            part(4.8f*side+j*.09f,1.72f,0,.095f,2.79f,2.44f,j%2?DARK:STEEL,DM);
        // Raked cab with a wraparound windscreen and amber destination display.
        for(int j=0;j<20;j++){
            float y=.32f+.14f*j;
            float dx=1.84f-.43f*(y-1.24f)*(y-1.24f);
            float w=2.48f-.13f*fabsf(y-1.2f);
            part(side*(14.03f+dx*.5f),y,0,dx+.1f,.15f,w,
                 j<2||j>=18?red:j<6?ivory:glass,j>=6&&j<18?window:enamel);
        }
        part(15.33f*side,2.44f,0,.15f,.23f,1.38f,{255,162,43,255},{0,60,160,255});
        for(float z:{-.82f,.82f})
            part(15.91f*side,1.08f,z,.13f,.19f,.42f,{244,248,255,255},{0,30,240,255});
    }
}

// Build the reservation in track space, transform once and submit it with
// ordinary street props. All platform furniture stays on the far side.
static void tramStreet(Geo& g,Geo& signs,int line){
    const auto run=niceTram(line);
    const auto frame=run.at(run.start);
    float span=length(run.end-run.start);
    auto point=[&](float x,float y,float z){
        auto h=simd_mul(frame,simd_make_float4(x,y,z,1));
        return v3(h.x,h.y,h.z);
    };
    const auto tangent=normalize(point(1,0,0)-run.start);
    const auto yaw=yawOf(tangent);
    const auto t=v3(cosf(yaw),0,-sinf(yaw));
    const u8x4 stone={189,180,158,255}, grass={88,128,64,255};
    size_t base=g.v.size();
    box(g,v3(span/2,-.53f,0),v3(span,1.0f,4.4f),0,line?grass:stone,DM);
    for(float side:{-1.f,1.f}){
        box(g,v3(span/2,-.04f,side*.72f),v3(span,.08f,.23f),0,DARK,DM);
        box(g,v3(span/2,.006f,side*.72f),v3(span,.04f,.092f),0,{202,206,214,255},SM);
        box(g,v3(span/2,-.06f,side*2.15f),v3(span,.21f,.16f),0,stone,DM);
    }
    for(float x:{TramRun::stop,span-TramRun::stop}){
        box(g,v3(x,-.34f,3.12f),v3(36,1.32f,3.36f),0,stone,DM);
        box(g,v3(x,.335f,1.66f),v3(35,.04f,.24f),0,{248,232,169,255},DM);
        for(int i=-2;i<=2;++i){
            box(g,v3(x+i*3,1.75f,4.3f),v3(.13f,3,.13f),0,DARK,SM);
            if(i<2) box(g,v3(x+i*3+1.5f,1.34f,4.31f),v3(2.94f,1.97f,.04f),0,{85,121,133,255},SM);
        }
        box(g,v3(x,3.28f,3.38f),v3(14,.19f,2.8f),0,DARK,SM);
        box(g,v3(x,3.18f,2.1f),v3(13,.08f,.08f),0,{236,238,233,255},{0,48,175,255});
        box(g,v3(x,.71f,3.7f),v3(9,.16f,.52f),0,STEEL,SM);
        plaque(signs,point(x,2.95f,1.95f),t,5.4f,line?4:3);
        plaque(signs,point(x,2.95f,4.86f),-t,5.4f,line?4:3);
    }
    for(int j=0;j<=5;j++){
        float x=1+(span-2)*j/5;
        box(g,v3(x,2.8f,-2.16f),v3(.14f,5.95f,.14f),0,STEEL,SM);
        box(g,v3(x,5.57f,-.79f),v3(.12f,.1f,2.92f),0,STEEL,SM);
    }
    box(g,v3(span/2,5.5f,0),v3(span,.038f,.038f),0,DARK,DM);
    for(size_t i=base;i<g.v.size();++i){
        auto& v=g.v[i];
        auto p=point(v.p.x,v.p.y,v.p.z);
        auto n=simd_mul(frame,simd_make_float4(v.n.x,v.n.y,v.n.z,0));
        v.p={p.x,p.y,p.z}; v.n={n.x,n.y,n.z};
    }
}

#include "nicecity.h"

// the steps every walker shares, drawn once per gait
static void walkingSteps(CityGeo&O){
    if(O.walkers.empty()) return;
    O.steps.resize(Stroll::styles*Stroll::frames);
    for(int style=0;style<Stroll::styles;style++) for(int i=0;i<Stroll::frames;i++)
        pedestrian(O.steps[style*Stroll::frames+i],v3(0,0,0),v3(0,0,1),
                   Posture::Walk,DARK,float(i)/Stroll::frames,style);
}

void buildCity(const Track&T,CityGeo&O){
    const CityGrid& G=*T.town;
    const int C=(T.n+99)/100, BC=20, BN=BC*BC;
    for(auto*v:{&O.plain,&O.signs,&O.front,&O.neon}) v->assign(C,{});
    if(G.real){ nicetown::build(G,O); walkingSteps(O); return; }
    for(auto*v:{&O.bPlain,&O.bFront,&O.bNeon}) v->assign(BN,{});
    const int sd0=T.def.seed;
    const float3 SOD=v3(1,.66f,.36f), COOL=v3(1,.82f,.58f);
    auto R=[&](int k,int s){ return h01(k*3+s*1009,s*17+sd0*5+k); };
    auto blk=[&](float3 p){ int i=std::clamp(int((p.x+2400)/300),0,BC-1), j=std::clamp(int((p.z+2400)/240),0,BC-1); return j*BC+i; };

    int bldCount=0;
    O.wheelAt = v3(0.f, -999.f, 0.f);

    // ---- Mediterranean & Coastal Vegetation Helpers
    auto addPalm=[&](Geo& P, float x, float z, float scale, int seed){
        float y=G.elevation(x,z);
        float h=scale*(8.5f+3.2f*h01(seed,11));
        float leanA=h01(seed,13)*6.2831853f, leanR=scale*(0.7f+1.1f*h01(seed,15));
        u8x4 bark={145,110,78,255}, bm={0,230,0,153};
        u8x4 frond={56,118,52,255}, frond2={74,136,58,255}, fm={0,220,0,0};
        std::vector<float3> tr;
        for(int i=0;i<=5;i++){
            float t=i/5.f;
            float bend=t*t*leanR;
            tr.push_back(v3(x+cosf(leanA)*bend, y-.4f+t*h, z+sinf(leanA)*bend));
        }
        tube(P,tr,.34f*scale,.19f*scale,9,bark,bm);
        tube(P,{tr[4],tr.back()-v3(0,.35f*scale,0),tr.back()},.22f*scale,.44f*scale,9,bark,bm);
        float3 top=tr.back();
        // Two tiers of recurved date-palm leaves, split into tapered leaflets.
        for(int k=0;k<19;++k){
            float a=k*2.39996f+h01(seed,17)*.8f;
            float fl=scale*(3.25f+1.22f*h01(seed+k,19))*(k<12?1.f:.73f);
            float lift=(k<12?.93f:1.75f)+.36f*h01(seed+k,20);
            float3 d=v3(cosf(a),0,sinf(a)), rt=v3(-d.z,0,d.x);
            auto stem=[&](float t){
                float arc=lift*t-1.48f*t*t;
                return top+d*(fl*t)+v3(0,arc*fl,0);
            };
            for(int j=0;j<8;j++){
                float u=j*.125f, v=u+.125f;
                auto p=stem(u),q=stem(v);
                float w=(.12f+.51f*sinf(v*3.14f))*scale;
                auto rib=rt*((1-u)*.045f*scale);
                quad(P,p-rib,p+rib,q-rib,q+rib,{118,139,61,255},fm);
                for(float side:{-1.f,1.f}){
                    float bend=.38f+.47f*h01(k*31+j,seed);
                    auto r=rt*side*w+d*(w*.58f)-v3(0,w*bend,0);
                    auto col=k<4?u8x4{100,119,53,255}:(k+j)%3?frond:frond2;
                    auto tip=q+r, cut=tip-(q-p)*.33f;
                    quad(P,p,q,cut,tip,col,fm);
                    quad(P,q,p,tip,cut,col,fm);
                }
            }
        }
    };
    auto addCypress=[&](Geo& P, float x, float z, float scale, int seed){
        float y=G.elevation(x,z);
        float h=scale*(10.5f+4.5f*h01(seed,31));
        uint8_t s=uint8_t(h01(seed,33)*16);
        u8x4 leaf={uint8_t(32+s/2), uint8_t(76+s), uint8_t(42+s/2), 255}, lm={0,235,0,0};
        tube(P,{v3(x,y-.5f,z),v3(x,y+1.8f*scale,z)},.20f*scale,.16f*scale,6,{94,72,52,255},{0,230,0,0});
        lathe(P,v3(x,y+1.1f*scale,z),{
            simd_make_float2(.12f,0), simd_make_float2(.88f*scale,h*.14f),
            simd_make_float2(.96f*scale,h*.42f), simd_make_float2(.72f*scale,h*.74f),
            simd_make_float2(.28f*scale,h*.92f), simd_make_float2(.04f,h)
        },8,[&](int){return leaf;},lm);
    };
    auto addUmbrellaPine=[&](Geo& P, float x, float z, float scale, int seed){
        float y=G.elevation(x,z);
        float h=scale*(10.f+4.5f*h01(seed,41));
        uint8_t s=uint8_t(h01(seed,43)*18);
        u8x4 bark={118,82,56,255}, leaf={uint8_t(44+s/2), uint8_t(96+s), uint8_t(46+s/2), 255};
        tube(P,{v3(x,y-.5f,z),v3(x+.3f*scale,y+h*.52f,z-.2f*scale),v3(x,y+h*.82f,z)},.30f*scale,.18f*scale,7,bark,{0,230,0,0});
        for(int i=0;i<5;i++){
            const float a=1.256637f*i+h01(seed,33)*4;
            const auto tip=v3(x+cosf(a)*2*scale,y+h*(.68f+.14f*h01(seed+i,71)),z+sinf(a)*2*scale);
            tube(P,{v3(x,y+.58f*h,z),tip+v3(0,1.2f,0)},.14f,.08f,5,bark,DM);
            lathe(P,tip,{simd_make_float2(.1f,0),simd_make_float2(2.3f*scale,.7f*scale),
                  simd_make_float2(2.65f*scale,1.65f*scale),simd_make_float2(1.7f*scale,2.7f*scale),
                  simd_make_float2(.05f,2.95f*scale)},7,[&](int){return leaf;},DM);
        }
    };
    // Coastal evergreen pine tree (used along Basse Corniche / Route 99 and throughout Bayview Village)
    auto addPine=[&](Geo& P, float x, float z, float scale, int seed){
        float y=G.elevation(x,z);
        u8x4 bark={92,66,44,255}, bm={0,225,0,0};
        uint8_t gShift=uint8_t(h01(seed,19)*22);
        u8x4 leaf={uint8_t(34+gShift/2), uint8_t(76+gShift), uint8_t(36+gShift/3), 255}, lm={0,235,0,0};
        float h=scale*(9.5f+4.0f*h01(seed,23));
        tube(P,{v3(x,y-.6f,z),v3(x,y+h*.68f,z)},.28f*scale,.10f*scale,7,bark,bm);
        for(int tier=0;tier<4;tier++){
            float ty=y+h*(.26f+.19f*tier), tr=scale*(2.8f-.55f*tier), th=h*(.28f-.02f*tier);
            lathe(P,v3(x,ty,z),{simd_make_float2(.05f,th),simd_make_float2(tr,0.f),simd_make_float2(.1f,-.15f)},9,[&](int){return leaf;},lm);
        }
    };
    // Pitched gable roof (two sloping halves) for Bayview Village American buildings
    auto addGableRoof=[&](Geo& P, float3 c, float yw, float w, float d, float rise, float over, u8x4 col){
        float3 rt=v3(cosf(yw),0,-sinf(yw)), fw=v3(sinf(yw),0,cosf(yw));
        float hw=w*.5f+over, hd=d*.5f+over;
        for(int s=-1;s<=1;s+=2){
            float3 e=c+rt*(s*hw)-v3(0,rise*over/std::max(1.f,w*.5f),0), r=c+v3(0,rise,0);
            quad(P,e-fw*hd,e+fw*hd,r-fw*hd,r+fw*hd,col,{0,215,0,0});
            quad(P,r-fw*hd,r+fw*hd,e-fw*hd,e+fw*hd,col,{0,215,0,0});
        }
        for(int s=-1;s<=1;s+=2){
            float3 A=c-rt*(w*.5f)+fw*(s*d*.5f), B=c+rt*(w*.5f)+fw*(s*d*.5f), C=c+v3(0,rise,0)+fw*(s*d*.5f);
            float3 n=fw*float(s); uint32_t k=uint32_t(P.v.size());
            for(float3 q:{A,B,C}){ Vtx v={}; v.p={q.x,q.y,q.z}; v.n={n.x,n.y,n.z}; v.col=col; v.mr={0,215,0,0}; P.v.push_back(v); }
            uint32_t t[3]={k,k+1,k+2}; P.i.insert(P.i.end(),t,t+3);
        }
    };

    // Footprint safety check: never overlap any Azuria Bay road, parks, Place Masséna, Colline du Château, landmarks, or sea!
    // Clear the Paillon between Félix Faure and Jean Jaurès, both palaces
    // beside (not across) their junctions, and the tram reservation.
    auto inParkOrLandmark=[&](float x, float z) -> bool {
        // Jardin Albert 1er (Grande Roue + Arc de Venet + emerald lawns)
        if(x >= -90.f && x <= 78.f && z >= -425.f && z <= -310.f) return true;
        // Fontaine du Soleil + Promenade du Paillon + Miroir d'Eau green corridor
        if(x>145 && x<640 && z>-310+.19f*(x-145) && z<-278+.54f*(x-145)) return true;
        if(x>135 && x<180 && z>-361 && z<-331) return true;
        const float jeanOffset=x-(120-(z+305)*.289f);
        if(z>-278 && z<-96 && jeanOffset>9 && jeanOffset<48) return true;
        if(hypotf(x-645,z+25)<61) return true;
        if(z>-420 && z<-350 && x>194 && x<603) return true;
        // Les Ponchettes seafront colonnade strip along Quai des États-Unis (x = 180..625, north side of Quai)
        if(x >= 180.f && x <= 625.f && z >= -456.f && z <= -406.f) return true;
        // Cathédrale Sainte-Réparate (495, -335) & Tour Saint-François (525, -245)
        if(hypotf(x-495.f, z+335.f) < 32.f || hypotf(x-525.f, z+245.f) < 24.f) return true;
        // Station Promenade · Ouest Gas Station (-568, -464)
        if(hypotf(x+568.f, z+464.f) < 34.f) return true;
        // Port Bike Meet Pad (935, -498) & Notre-Dame-du-Port (915, -84)
        if(hypotf(x-935.f, z+498.f) < 32.f || hypotf(x-915.f, z+84.f) < 38.f) return true;
        // Gare de Nice-Ville (Thiers) Belle-Époque station (-293, 200)
        if(fabsf(x+293.f) < 40.f && fabsf(z-200.f) < 24.f) return true;
        // 1000 m Straight Drag Strip & Autoroute Nord A8 corridor
        if(z > 362.f && x < -170.f) return true;
        if(z > 485.f) return true;
        return false;
    };
    std::vector<CityGrid::SolidBox> builtSolids;
    builtSolids.reserve(600);
    auto addBuildingSolid=[&](float3 c, float3 n, float w, float dep){
        float3 mid = c - n*(dep*.5f);
        float yw = yawOf(along(n));
        builtSolids.push_back(CityGrid::makeSolid(mid.x, mid.z, w*.5f, dep*.5f, yw));
    };

    auto plotClear=[&](float3 c, float3 t, float3 n, float w, float dep) -> bool {
        for(float u : {-0.48f, 0.f, 0.48f}) for(float v : {0.0f, 0.5f, 1.0f}){
            float3 p = c + t*(u*w) - n*(v*dep);
            if(p.z < G.shoreZ(p.x) + 12.f) return false;
            if(G.distFromAsphalt(p.x, p.z) < 4.15f) return false;
            if(G.inMassena(p.x, p.z, 12.f)) return false;
            if(inParkOrLandmark(p.x, p.z)) return false;
            float chx=(p.x-CityGrid::CHATEAU_X)/100.f, chz=(p.z-CityGrid::CHATEAU_Z)/86.f;
            if(chx*chx+chz*chz < 1.06f) return false;
            // Keep Hôtel Negresco (-348, -434) & Palais de la Méditerranée (-191, -414) footprints clear
            if(fabsf(p.x+348.f)<40.f && fabsf(p.z+434.f)<18.f) return false;
            if(fabsf(p.x+191.f)<32.f && fabsf(p.z+414.f)<16.f) return false;
        }
        return true;
    };

    // 1. AZURIA BAY MEDITERRANEAN STREET FRONTAGES ALONG EVERY CURVED & DIAGONAL ROAD (Zone 0)
    for(int ei=0; ei<int(G.edges.size()); ei++){
        const auto& e = G.edges[size_t(ei)];
        if(e.zone != 0 || ei == G.dragEdgeIdx) continue;
        const float off = e.halfW + WALK;
        for(int side=-1; side<=1; side+=2){
            // Seafront edges run West -> East, so right (+1) faces the Mediterranean Sea — keep it 100% open!
            if(e.seafront && side > 0) continue;
            float sPos = 22.f, lastL = -99.f;
            int k = 0;
            while(sPos < e.len - 22.f){
                k++;
                const int seed = ei*67 + (side>0?31:7) + k*13 + sd0*19;
                float w = 15.f + 11.f * R(seed, 1);
                float dep = 14.f + 6.f * R(seed, 2);
                const float midS = sPos + w*.5f;
                if(midS + w*.5f > e.len - 18.f) break;
                float fx, fz, fyaw;
                G.edgePose(ei, midS, 1, float(side)*off, fx, fz, fyaw);
                float3 fwd = v3(sinf(fyaw), 0, cosf(fyaw));
                float3 rt  = v3(fwd.z, 0, -fwd.x);
                float3 n   = rt * float(-side); // outward normal facing toward the street
                float3 t   = along(n);
                float3 c   = v3(fx, G.elevation(fx, fz)+.15f, fz);
                if(plotClear(c, t, n, w, dep)){
                    int dt = G.districtId(fx, fz);
                    Spec sp = specFor(dt, seed, e.seafront);
                    house(O.bFront[blk(c)], O.bPlain[blk(c)], c, n, w, dep, sp, true);
                    addBuildingSolid(c, n, w, dep);
                    bldCount++;
                    if(sp.gk==1 && (e.isMain || R(seed,5)<.68f))
                        shopfront(O.bPlain[blk(c)], O.bNeon[blk(c)], O.lamps, c, n, w, sp, dt==1||dt==3, lastL, midS);
                }
                sPos += w + 0.6f + (R(seed,6)<.20f ? 2.8f : 0.f);
            }
        }
    }

    // 2. INTERIOR NIÇOIS TERRACOTTA BLOCK INFILL (dense Mediterranean red-tile roofs between curved & diagonal avenues!)
    for(float iz=-410.f; iz<=430.f; iz+=32.f){
        for(float ix=-1040.f; ix<=940.f; ix+=34.f){
            int seed = int(ix*3.f + iz*7.f) + 4100;
            float x = ix + (R(seed,1)-.5f)*8.f, z = iz + (R(seed,2)-.5f)*8.f;
            if(z < G.shoreZ(x) + 34.f) continue;
            if(G.distFromAsphalt(x, z) < 16.5f) continue;
            if(G.inMassena(x, z, 28.f)) continue;
            if(inParkOrLandmark(x, z)) continue;
            float chx=(x-CityGrid::CHATEAU_X)/112.f, chz=(z-CityGrid::CHATEAU_Z)/94.f;
            if(chx*chx+chz*chz < 1.15f) continue;
            if(fabsf(x+340.f)<46.f && fabsf(z+410.f)<28.f) continue;
            // Outside organic perimeter of Azuria Bay -> scatter hills trees instead of buildings
            if(hypotf(x*.82f, (z-30.f)*1.06f) > 840.f) continue;
            float w = 18.f + 10.f*R(seed,3), dep = 16.f + 8.f*R(seed,4);
            float ang = (R(seed,5) < .5f) ? 0.f : 1.5708f;
            if(x > 250.f && z < -80.f) ang = 0.58f; // Vieille Ville / Paillon diagonal alignment!
            float3 n = v3(sinf(ang), 0, cosf(ang));
            float3 t = along(n);
            float3 c = v3(x, G.elevation(x, z)+.15f, z) + n*(dep*.5f);
            if(!plotClear(c, t, n, w, dep)) continue;
            int dt = G.districtId(x, z);
            Spec sp = specFor(dt, seed+88, false);
            sp.gk = 0; sp.shutters = false;
            house(O.bFront[blk(c)], O.bPlain[blk(c)], c, n, w, dep, sp, false, 9.f);
            addBuildingSolid(c, n, w, dep);
            bldCount++;
        }
    }

    // 3. ICONIC PLACE MASSÉNA LANDMARK (120, -305):
    //    Black-and-white checkerboard plaza, red-ochre arched buildings with yellow cornices & green shutters,
    //    7 tall masts with glowing seated Jaume Plensa statues & warm Belle-Époque globe lamps!
    {
        const float mx=CityGrid::MASSENA_X, mz=CityGrid::MASSENA_Z;
        const float hx=CityGrid::MASSENA_HX, hz=CityGrid::MASSENA_HZ;
        const float my=G.elevation(mx, mz);
        int bk=blk(v3(mx, my, mz));
        Geo& P=O.bPlain[bk];

        // 3A. Black-and-white checkerboard Mediterranean plaza tiles (raised cleanly 4.5 cm above asphalt)
        const float tile=3.5f;
        const u8x4 tileW={234,228,214,255}, tileB={36,38,44,255}, tm={0,140,0,0};
        const int nx=int(2.f*hx/tile), nz=int(2.f*hz/tile);
        for(int j=0;j<nz;j++) for(int i=0;i<nx;i++){
            float tx = mx - hx + (i+.5f)*tile;
            float tz = mz - hz + (j+.5f)*tile;
            float ty = G.elevation(tx, tz) + 0.055f;
            box(P, v3(tx, ty, tz), v3(tile-.04f, .04f, tile-.04f), 0, ((i+j)&1)?tileW:tileB, tm);
        }

        // 3B. Signature Place Masséna terracotta-ochre arched palazzos with golden-yellow trim & green shutters on ALL visible walls!
        auto massenaFacade=[&](float3 c, float3 n, float w, float dep, int seed){
            Geo& P=O.bPlain[blk(c)];
            float3 t=along(n); float yw=yawOf(t);
            const u8x4 redWall=seed>=7?u8x4{231,175,88,255}:u8x4{191,63,45,255}, yelTrim={246,224,184,255}, shutG={52,102,68,255};
            const u8x4 warmWin={255,222,150,255};
            const u8x4 wm={0,195,0,0}, litM={0,40,95,255};
            const float H=18.2f;
            float3 mid=c-n*(dep*.5f);
            // Main terracotta-ochre palazzo body + wraparound yellow cornice/stringcourse + terracotta roof
            box(P, mid+v3(0,H*.5f-1.f,0), v3(w,H+2.f,dep), yw, redWall, wm);
            terracottaRoof(P, mid, t, n, w, dep, H-.05f, 3.0f, seed);
            box(P, mid+v3(0,H-.15f,0), v3(w+.55f,.52f,dep+.55f), yw, yelTrim, wm);
            box(P, mid+v3(0,5.2f,0), v3(w+.34f,.36f,dep+.34f), yw, yelTrim, wm);
            int bays=std::max(3, int(w/3.4f));
            float bw=w/bays;
            for(int b=0;b<=bays;b++){
                float bx=-w*.5f+b*bw;
                box(P, c+t*bx+n*.12f+v3(0,H*.5f,0), v3(.38f,H,.32f), yw, yelTrim, wm);
            }
            // Ground-floor glowing arcades + upper floors with warm windows & Provençal green shutters (front)
            for(int b=0;b<bays;b++){
                float bx=-w*.5f+(b+.5f)*bw;
                arcade(P,c+t*bx,n,bw*.40f,3.15f,yelTrim);
                box(P,c+t*bx+n*.17f+v3(0,1.53f,0),v3(.11f,3.f,.1f),yw,yelTrim,wm);
                for(int fl=0;fl<3;fl++){
                    float wy=7.1f+fl*3.5f;
                    bool lit=((b+fl+seed)%3)!=0;
                    box(P, c+t*bx+n*.09f+v3(0,wy,0), v3(1.15f,1.95f,.12f), yw, lit?warmWin:u8x4{42,48,58,255}, lit?litM:u8x4{0,40,180,0});
                    for(int sd=-1;sd<=1;sd+=2)
                        box(P, c+t*(bx+sd*.82f)+n*.11f+v3(0,wy,0), v3(.42f,2.0f,.08f), yw, shutG, wm);
                }
            }
            // Side & back wall windows + shutters so buildings never look like blank red slabs from Promenade des Anglais!
            int sbays=std::max(2, int(dep/4.5f));
            float sbw=dep/sbays;
            for(int side : {-1, 1}){
                float3 sc=mid+t*(float(side)*w*.5f);
                for(int b=0;b<sbays;b++){
                    float bz=-dep*.5f+(b+.5f)*sbw;
                    for(int fl=0;fl<3;fl++){
                        float wy=7.1f+fl*3.5f;
                        bool lit=((b+fl+seed+side)%3)==0;
                        box(P, sc-n*bz+t*(float(side)*.09f)+v3(0,wy,0), v3(.12f,1.90f,1.15f), yw, lit?warmWin:u8x4{42,48,58,255}, lit?litM:u8x4{0,40,180,0});
                        for(int sd=-1;sd<=1;sd+=2)
                            box(P, sc-n*(bz+sd*.80f)+t*(float(side)*.11f)+v3(0,wy,0), v3(.08f,1.95f,.40f), yw, shutG, wm);
                    }
                }
            }
            O.lamps.push_back({make_float4(c+n*3.5f+v3(0,4.5f,0),26),make_float4(v3(1,.74f,.38f)*260,0),make_float4(0,-1,0,-1)});
            addBuildingSolid(c, n, w, dep);
            bldCount++;
        };
        // Frame Place Masséna leaving wide clear street portals for NNW Jean-Médecin (N), Verdun (S), Liberté (W), Félix Faure (E)!
        massenaFacade(v3(mx-39.f, my, mz+hz+5.f), v3(0,0,-1), 24.f, 16.f, 1);
        massenaFacade(v3(mx+25.f, my, mz+hz+5.f), v3(0,0,-1), 26.f, 16.f, 2);
        massenaFacade(v3(mx-37.f, my, mz-hz-5.f), v3(0,0, 1), 24.f, 16.f, 3);
        massenaFacade(v3(mx-hx-5.f, my, mz+17.f), v3( 1,0,0), 18.f, 15.f, 5);

        plaque(O.bNeon[bk],v3(mx+25,my+5.9f,mz+hz+4.5f),v3(1,0,0),6,7);
        // Place Garibaldi: ochre arcades, open sight lines to Cassini and the tram.
        const float gy=G.elevation(645,-25);
        massenaFacade(v3(620,gy,17),v3(0,0,-1),48,12,7);
        massenaFacade(v3(689,gy,10),v3(-1,0,0),34,11,8);
        massenaFacade(v3(664,gy,-72),v3(0,0,1),44,12,9);
        massenaFacade(v3(595,gy,-14),v3(1,0,0),31,12,10);
        plaque(O.bNeon[blk(v3(620,gy,16))],v3(620,gy+5.9f,16.4f),v3(1,0,0),7,5);
        // 3C. 7 Iconic Jaume Plensa tall silver masts + glowing seated sculptures ("Conversation à Nice")!
        static const float PLENSA[7][2]={
            {mx-26.f, mz-14.f}, {mx-18.f, mz-18.f}, {mx+14.f, mz-18.f},
            {mx+28.f, mz-12.f}, {mx+35.f, mz+5.f}, {mx-26.f, mz+14.f}, {mx+8.f, mz+21.f}
        };
        static const float3 PLENSA_COL[7]={
            v3(1.f,.92f,.76f), v3(.55f,.86f,1.f), v3(1.f,.58f,.78f),
            v3(1.f,.82f,.42f), v3(.72f,.62f,1.f), v3(.52f,1.f,.82f), v3(1.f,.94f,.82f)
        };
        for(int k=0;k<7;k++){
            float px=PLENSA[k][0], pz=PLENSA[k][1], py=G.elevation(px,pz);
            // Tall slender brushed-steel mast (10.5 m)
            tube(P, {v3(px,py-.2f,pz), v3(px,py+10.5f,pz)}, .16f, .10f, 10, {186,190,196,255}, {210,80,0,0});
            // Glowing seated humanoid figure perched atop the mast!
            u8x4 sc = pack(PLENSA_COL[k], 255);
            u8x4 sem = {0, 40, 210, 255};
            box(P, v3(px, py+11.0f, pz), v3(.82f, .95f, .62f), 0, sc, sem);          // torso
            box(P, v3(px, py+10.75f, pz+.42f), v3(.78f, .44f, .62f), 0, sc, sem);    // bent knees
            lathe(P, v3(px, py+11.55f, pz), {simd_make_float2(.05f,0), simd_make_float2(.30f,.18f), simd_make_float2(.28f,.44f), simd_make_float2(.05f,.60f)}, 10, [&](int){return sc;}, sem); // head
            O.lamps.push_back({make_float4(v3(px,py+11.2f,pz),26), make_float4(PLENSA_COL[k]*240,0), make_float4(0,-1,0,-1)});
        }
        // Belle-Époque warm globe lamps + ornamental palms framing Place Masséna corners
        for(float ox : {-36.f, 36.f}) for(float oz : {-22.f, 22.f}){
            float lx=mx+ox, lz=mz+oz, ly=G.elevation(lx,lz);
            tube(P,{v3(lx,ly-.2f,lz),v3(lx,ly+5.2f,lz)},.13f,.08f,8,{38,44,42,255},DM);
            lathe(P,v3(lx,ly+5.1f,lz),{simd_make_float2(.05f,0),simd_make_float2(.34f,.24f),simd_make_float2(.34f,.52f),simd_make_float2(.05f,.76f)},10,[](int){return u8x4{255,232,174,255};},{0,30,220,255});
            addPalm(P, lx + (ox>0?4.5f:-4.5f), lz, 0.92f, 800+int(ox+oz));
        }
    }

    // 4. HÔTEL NEGRESCO (-348, -434), PALAIS DE LA MÉDITERRANÉE (-191, -414) & GARE DE NICE-VILLE (-293, 200)!
    {
        // 4A. HÔTEL NEGRESCO — iconic Belle-Époque white palace + rose-pink dome facing Promenade des Anglais!
        const float nx=-348.f, nz=-434.f, ny=G.elevation(nx, nz), nyw=-0.14f;
        int bk=blk(v3(nx,ny,nz)); Geo& P=O.bPlain[bk];
        const u8x4 whiteW={244,238,226,255}, creamW={234,224,206,255}, roseDome={206,96,108,255}, goldT={234,194,94,255}, warmW={255,204,116,255};
        float3 nRt=v3(cosf(nyw),0,-sinf(nyw)), nFw=v3(sinf(nyw),0,cosf(nyw));
        box(P, v3(nx, ny+9.5f, nz), v3(56.f, 20.f, 20.f), nyw, whiteW, {0,180,0,0});
        box(P, v3(nx, ny+2.2f, nz)-nFw*9.92f, v3(44.f, 4.4f, .14f), nyw, creamW, {0,175,0,0}); // Belle-Époque ground veranda
        box(P, v3(nx, ny+19.6f, nz), v3(57.f, .9f, 21.f), nyw, goldT, {0,160,0,0});
        box(P, v3(nx, ny+11.2f, nz)-nFw*10.15f, v3(56.4f, .38f, .35f), nyw, goldT, {0,160,0,0});
        // A corner rotunda, ribbed copper roof, wraparound balconies and porte-cochère.
        const float3 hotel=v3(nx,ny,nz), up=v3(0,1,0);
        const auto rotunda=hotel-nRt*21.f-nFw*6.f;
        const u8x4 glass={50,74,89,255}, slate={75,83,98,255};
        lathe(P,rotunda,{simd_make_float2(7,-1),simd_make_float2(7,20),simd_make_float2(7.4f,20.5f),simd_make_float2(6.7f,21)},32,[&](int){return whiteW;},DM);
        std::vector<float2> roof={simd_make_float2(6.7f,21),simd_make_float2(6.6f,23),simd_make_float2(6,25),simd_make_float2(4.6f,27),simd_make_float2(2.5f,28.5f),simd_make_float2(1.25f,29),simd_make_float2(1,31),simd_make_float2(.2f,32),simd_make_float2(.06f,35)};
        lathe(P,rotunda,roof,32,[&](int k){return k>5?goldT:roseDome;},{46,115,0,0});
        for(int i=0;i<16;++i){
            float a=i*.39269908f;
            auto out=nRt*cosf(a)+nFw*sinf(a);
            std::vector<float3> rib;
            for(auto p:roof) rib.push_back(rotunda+out*(p.x+.035f)+up*p.y);
            tube(P,rib,.08f,.035f,5,creamW,SM);
            for(int j=0;j<4;++j){
                const bool litW=((i+j*3)%4!=0);
                box(P,rotunda+out*6.99f+up*(6.55f+3.65f*j),v3(1.38f,2.5f,.14f),yawOf(along(out)),litW?warmW:glass,litW?u8x4{0,38,78,255}:u8x4{34,42,0,0});
            }
        }
        for(int i=0;i<8;i++){
            float a=2.1f+.375f*i;
            auto out=nRt*cosf(a)+nFw*sinf(a);
            arcade(P,rotunda+out*6.96f,out,1.09f,2.8f,whiteW);
        }
        for(float h:{4.5f,8.35f,15.65f,19.65f})
            lathe(P,rotunda,{simd_make_float2(6.9f,h-.38f),simd_make_float2(7.58f,h-.12f),simd_make_float2(7.58f,h+.1f),simd_make_float2(6.9f,h+.2f)},32,[&](int){return creamW;},DM);
        box(P,hotel+up*21,v3(53,3,17),nyw,slate,DM);
        auto gallery=[&](float3 start,float3 normal,int count){
            float3 t=along(normal);
            float yaw=yawOf(t);
            for(int i=0;i<count;++i){
                auto bay=start+t*((i-(count-1)*.5f)*3.9f);
                arcade(P,bay,normal,1.56f,2.68f,creamW);
                for(int fl=0;fl<5;++fl){
                    auto w=bay+up*(6.55f+fl*3.65f);
                    if(fl==4) w-=normal*1.35f;
                    const bool litW=((fl*5+i*3)%4!=0);
                    box(P,w,v3(1.94f,2.84f,.26f),yaw,whiteW,DM);
                    box(P,w+normal*.15f,v3(1.61f,2.50f,.12f),yaw,litW?warmW:glass,litW?u8x4{0,38,74,255}:u8x4{24,42,0,0});
                    box(P,w+normal*.23f,v3(.09f,2.5f,.1f),yaw,whiteW,DM);
                    box(P,w+up*1.36f,v3(2.42f,.22f,.62f),yaw,creamW,DM);
                    if(fl!=1 && fl!=3) continue;
                    box(P,w-up*1.28f+normal*.38f,v3(3.88f,.21f,1.08f),yaw,whiteW,DM);
                    box(P,w-up*.47f+normal*.89f,v3(3.88f,.09f,.09f),yaw,DARK,SM);
                    for(int j=-4;j<=4;j++)
                        box(P,w-up*.85f+normal*.89f+t*(j*.43f),v3(.048f,.8f,.05f),yaw,DARK,SM);
                }
            }
        };
        gallery(hotel-nFw*10.08f+nRt*6.f,-nFw,11);
        gallery(hotel+nRt*28.f,nRt,5);
        gallery(hotel-nRt*28.f+nFw*5.f,-nRt,2);
        auto entrance=hotel-nFw*10.f+nRt*6.f;
        box(P,entrance+up*4.4f-nFw*2.35f,v3(12,.44f,5),nyw,{142,26,41,255},DM);
        for(float side:{-5.3f,5.3f})
            tube(P,{entrance+nRt*side-nFw*4.3f,entrance+nRt*side-nFw*4.3f+up*4.4f},.16f,.12f,8,goldT,SM);
        // Illuminated Belle-Époque "LE NEGRESCO" signs: entrance canopy + iconic glowing rooftop crown below the rose dome!
        plaque(O.bNeon[bk],entrance+up*4.6f-nFw*4.9f,nRt,9.5f,0,115);
        plaque(O.bNeon[bk],rotunda+up*21.6f-nFw*7.2f,nRt,13.5f,0,105);
        plaque(O.bNeon[bk],rotunda+up*21.6f-nRt*5.2f-nFw*5.2f,normalize(nRt-nFw),12.5f,0,105);
        builtSolids.push_back(CityGrid::makeSolid(rotunda.x,rotunda.z,6,6,nyw));
        // Warm golden Belle-Époque palace uplighting bathing the cream stone facade, rotunda & rose dome!
        O.lamps.push_back({make_float4(rotunda-nFw*10.f-nRt*6.f+up*12.f,46), make_float4(v3(1,.82f,.52f)*540,0), make_float4(0,-1,0,-1)});
        O.lamps.push_back({make_float4(rotunda-nFw*5.f-nRt*4.f+up*25.f,34),  make_float4(v3(1,.78f,.48f)*360,0), make_float4(0,-1,0,-1)});
        O.lamps.push_back({make_float4(v3(nx,ny+12.f,nz)-nFw*14.f,44),       make_float4(v3(1,.82f,.54f)*480,0), make_float4(0,-1,0,-1)});
        O.lamps.push_back({make_float4(v3(nx,ny+12.f,nz)+nRt*18.f-nFw*14.f,42), make_float4(v3(1,.82f,.54f)*420,0), make_float4(0,-1,0,-1)});
        builtSolids.push_back(CityGrid::makeSolid(nx, nz, 28.f, 10.4f, nyw));
        bldCount++;

        // 4B. PALAIS DE LA MÉDITERRANÉE (-191, -414) — iconic luminous white Art Deco sculpted facade on Promenade des Anglais!
        {
            const float px=-191.f, pz=-414.f, py=G.elevation(px, pz), pyw=-0.08f;
            int pb=blk(v3(px,py,pz)); Geo& PP=O.bPlain[pb];
            const u8x4 artW={248,245,238,255}, artS={224,218,204,255}, turqW={110,224,242,255};
            float3 pRt=v3(cosf(pyw),0,-sinf(pyw)), pFw=v3(sinf(pyw),0,cosf(pyw));
            box(PP, v3(px, py+10.5f, pz), v3(48.f, 21.f, 18.f), pyw, artW, {0,165,0,0});
            // Iconic stepped Art Deco crown & sculpted central pediment
            box(PP, v3(px, py+22.2f, pz)-pFw*2.5f, v3(30.f, 3.0f, 13.f), pyw, artW, {0,165,0,0});
            box(PP, v3(px, py+24.4f, pz)-pFw*3.5f, v3(16.f, 2.0f, 9.f),  pyw, artS, {0,165,0,0});
            // Tall fluted Art Deco pilasters & illuminated turquoise/gold seafront loggia bays
            for(int k=-5;k<=5;k++)
                box(PP, v3(px, py+10.5f, pz)+pRt*(k*4.4f)-pFw*9.15f, v3(.85f, 20.5f, .65f), pyw, artS, {0,170,0,0});
            for(int fl=0;fl<4;fl++) for(int k=-4;k<=4;k++)
                box(PP, v3(px, py+3.6f+fl*4.2f, pz)+pRt*(k*4.4f+2.2f)-pFw*9.08f, v3(2.4f, 2.8f, .14f), pyw, (fl==0)?turqW:warmW, {0,35,95,255});
            plaque(O.bNeon[pb],v3(px,py+19.2f,pz)-pFw*9.62f,pRt,16,1);
            for(float side:{-1.f,1.f}){
                const auto n=pRt*side;
                for(int i=-1;i<=1;i++){
                    const auto b=v3(px,py,pz)+n*24.05f+pFw*(i*4.5f);
                    box(PP,b+up*10,v3(.24f,16,3.6f),pyw,glass,{54,55,0,0});
                    for(float h:{3.f,7.f,11.f,15.f,19.f})
                        box(PP,b+up*h,v3(.75f,.39f,4.5f),pyw,artS,DM);
                }
            }
            O.lamps.push_back({make_float4(v3(px,py+12.f,pz)-pFw*13.f,38), make_float4(v3(.96f,.92f,.84f)*300,0), make_float4(0,-1,0,-1)});
            builtSolids.push_back(CityGrid::makeSolid(px, pz, 24.2f, 9.4f, pyw));
            bldCount++;
        }

        // 4C. GARE DE NICE-VILLE (Gare Thiers, -293, 200) — classic Louis XIII stone & glass railway station on Avenue Thiers!
        {
            const float gx=-293.f, gz=200.f, gy=G.elevation(gx, gz);
            int gb=blk(v3(gx,gy,gz)); Geo& GP=O.bPlain[gb];
            const u8x4 stoneG={236,226,204,255}, roofB={72,84,96,255}, glassC={142,208,236,255};
            box(GP, v3(gx, gy+7.5f, gz), v3(56.f, 15.f, 18.f), 0, stoneG, {0,190,0,0});
            box(GP, v3(gx, gy+16.2f, gz), v3(57.f, 2.4f, 18.6f), 0, roofB, {40,150,0,0});
            // Central arched iron-and-glass hall gable + illuminated station clock
            box(GP, v3(gx, gy+11.5f, gz-9.1f), v3(18.f, 12.f, .6f), 0, glassC, {40,60,115,255});
            box(GP, v3(gx, gy+19.2f, gz-8.9f), v3(12.f, 4.2f, 1.2f), 0, stoneG, {0,180,0,0});
            box(GP, v3(gx, gy+19.2f, gz-9.6f), v3(2.8f, 2.8f, .16f), 0, warmW, {0,35,160,255});
            builtSolids.push_back(CityGrid::makeSolid(gx, gz, 28.2f, 9.4f, 0.f));
            bldCount++;
        }
    }

    // 5. CURVED PROMENADE DES ANGLAIS & BAIE DES ANGES SEAFRONT (100% FLAT esplanade matching Nice Street View!)
    //    Wide warm rose-ochre pedestrian promenade + continuous green cycle lane + white Riviera double-rail guardrail +
    //    vertical stone sea-wall retaining bulkhead + pebble beach parasols/cabanas + palms, Chaises Bleues & pergolas!
    {
        const u8x4 promOchre={224,186,162,255}, promTrim={238,232,222,255}, cycleGrn={62,144,86,255};
        const u8x4 balW={246,244,238,255}, seaWall={196,184,164,255}, bluePerg={24,116,196,255}, blueChair={22,126,214,255};
        const u8x4 lawnG={56,126,64,255}, goldL={255,212,126,255};
        const u8x4 paraBlue={28,128,214,255}, paraW={248,246,240,255}, deckWood={166,126,84,255};

        // Follow every curved Baie des Anges seafront edge (Promenade des Anglais -> Quai des États-Unis -> Rauba-Capeù -> Quai Lunel)
        for(int ei=0; ei<int(G.edges.size()); ei++){
            const auto& e = G.edges[size_t(ei)];
            if(!e.seafront || e.zone != 0) continue;
            const bool isProm = (ei <= 4); // Promenade des Anglais + West Quai des États-Unis
            for(float s=12.f; s<e.len-8.f; s+=24.f){
                float px, pz, pyaw;
                G.edgePose(ei, s, 1, e.halfW + 0.8f, px, pz, pyaw); // right edge of south asphalt curb
                float py = G.elevation(px, pz); // dead-flat 5.80 m!
                int bk = blk(v3(px, py, pz));
                Geo& P = O.bPlain[bk];
                float3 fwd = v3(sinf(pyaw), 0, cosf(pyaw));
                float3 sea = v3(fwd.z, 0, -fwd.x); // right side = South toward Baie des Anges
                const float fyaw = yawOf(fwd);
                const float segW = 24.4f;

                // 5.1 Continuous wide FLAT warm rose-ochre pedestrian promenade esplanade (12.0 m wide, sea*0.0 .. sea*12.0)
                float3 espC = v3(px, py, pz) + sea * 6.0f;
                box(P, espC + v3(0, -0.34f, 0), v3(segW, 0.90f, 12.2f), fyaw, promOchre, {0,190,0,150});

                // 5.2 Iconic GREEN PAINTED CYCLE LANE ("Piste Cyclable Promenade des Anglais") + crisp white lane borders!
                if(isProm){
                    float3 cycC = v3(px, py, pz) + sea * 1.45f;
                    box(P, cycC + v3(0, 0.13f, 0), v3(segW, 0.04f, 2.05f), fyaw, cycleGrn, {0,175,0,0});
                    box(P, cycC + sea*1.08f + v3(0, 0.14f, 0), v3(segW, 0.04f, 0.14f), fyaw, promTrim, {0,165,0,0});
                    box(P, cycC - sea*1.08f + v3(0, 0.14f, 0), v3(segW, 0.04f, 0.14f), fyaw, promTrim, {0,165,0,0});
                }

                // 5.3 Vertical stone coastal retaining sea-wall dropping cleanly from the Promenade down to the pebble beach!
                float3 wallC = v3(px, py, pz) + sea * 12.1f;
                box(P, wallC + v3(0, -2.35f, 0), v3(segW, 4.9f, 1.15f), fyaw, seaWall, {0,215,0,0});
                // Coping stone ledge along top of sea-wall
                box(P, wallC + v3(0, 0.18f, 0), v3(segW, 0.24f, 0.85f), fyaw, promTrim, {0,180,0,0});

                // 5.4 Iconic White Riviera Double-Rail Balustrade / Guardrail overlooking the pebble beach & turquoise sea!
                box(P, wallC + v3(0, 1.04f, 0), v3(segW, 0.12f, 0.16f), fyaw, balW, {0,155,0,0});
                box(P, wallC + v3(0, 0.62f, 0), v3(segW, 0.08f, 0.10f), fyaw, balW, {0,155,0,0});
                for(float bp=-10.f; bp<=10.f; bp+=2.5f)
                    box(P, wallC + fwd*bp + v3(0, 0.58f, 0), v3(.12f, 0.92f, .12f), fyaw, balW, {0,165,0,0});

                // 5.5 Promenade Palm Trees & Mediterranean flowerbeds (set neatly between cycle lane & walkway!)
                float3 palmP = v3(px, py, pz) + sea * (isProm ? 3.55f : 2.6f);
                addPalm(P, palmP.x, palmP.z, 0.98f + 0.30f*R(ei*97+int(s), 44), ei*100+int(s));
                if(isProm){
                    box(P, palmP + v3(0,.18f,0), v3(9.6f, .28f, 1.55f), fyaw, promTrim, {0,190,0,0});
                    box(P, palmP + v3(0,.30f,0), v3(9.0f, .20f, 1.20f), fyaw, lawnG, {0,230,0,0});
                    for(float sx : {-3.0f, 0.f, 3.0f})
                        Riviera::flowers(P,palmP+fwd*sx+v3(0,.39f,0),int(s+sx)+ei);
                }

                // 5.6 Iconic Chaises Bleues de Nice (Riviera blue chairs facing Baie des Anges!)
                if(isProm){
                    for(float ch : {-4.5f, -3.1f, -1.7f, 2.8f, 4.2f}){
                        float3 cp = v3(px, py, pz) + fwd*ch + sea*9.8f;
                        for(float dx:{-.24f,.24f})
                            box(P,cp+fwd*dx+v3(0,.28f,0),v3(.055f,.45f,.46f),fyaw,blueChair,SM);
                        box(P, cp + v3(0,.46f,0), v3(.58f,.08f,.58f), fyaw, blueChair, {0,145,0,0});
                        box(P, cp - sea*.24f + v3(0,.82f,0), v3(.58f,.68f,.08f), fyaw, blueChair, {0,145,0,0});
                    }
                }

                if(isProm && s+12<=e.len){
                    int seed=ei*197+int(s);
                    const float3 shirts[]={v3(.85f,.20f,.078f),v3(.07f,.45f,.48f),v3(.89f,.85f,.74f),
                                           v3(.94f,.57f,.09f),v3(.11f,.2f,.37f)};
                    float speed=1.12f+.36f*R(seed,3), start=Stroll::lap*R(seed,7);
                    int count=R(seed,8)<.45f?2:1;
                    for(int j=0;j<count;j++)
                        O.walkers.push_back({espC+sea*1.4f+v3(0,.115f,0),fwd,shirts[(seed+j)%5],
                                             speed,start+j*Stroll::half,(seed/24+j)%Stroll::styles});
                }

                // 5.7 Riviera Blue Pergola every ~96 m on Promenade des Anglais
                if(isProm && int(s)%96 < 24){
                    float3 pg = v3(px, py, pz) + sea*7.4f;
                    for(int px_=-1;px_<=1;px_+=2) for(int pz_=-1;pz_<=1;pz_+=2)
                        box(P, pg + fwd*(px_*3.2f) + sea*(pz_*1.4f) + v3(0,1.65f,0), v3(.18f,3.2f,.18f), fyaw, balW, {0,175,0,0});
                    for(float side:{-1.f,1.f})
                        box(P,pg+sea*(1.46f*side)+v3(0,3.24f,0),v3(9,.32f,.18f),fyaw,balW,DM);
                    for(int q=-9;q<=9;++q)
                        box(P,pg+fwd*(q*.48f)+v3(0,3.48f,0),v3(.28f,.22f,4.2f),fyaw,bluePerg,DM);
                    plaque(O.bNeon[bk],pg-sea*1.61f+v3(0,3,0),-fwd,5.6f,6);
                }

                // 5.8 Pebble Beach ("Plage de Galets") Private Beach Cabanas & Blue/White Parasols below the sea-wall!
                if(isProm && int(s)%72 < 24){
                    float3 bP = v3(px, 0.f, pz) + sea*18.5f;
                    float by = G.elevation(bP.x, bP.z);
                    if(by > 0.15f){
                        box(P, v3(bP.x, by+.15f, bP.z), v3(14.f, .24f, 6.5f), fyaw, deckWood, {0,210,0,0});
                        box(P, v3(bP.x, by+1.45f, bP.z) - sea*2.4f, v3(7.2f, 2.5f, 3.0f), fyaw, paraW, {0,185,0,0});
                        box(P, v3(bP.x, by+2.80f, bP.z) - sea*2.4f, v3(7.6f, .32f, 3.6f), fyaw, paraBlue, {0,170,0,0});
                        for(float uo : {-5.2f, -2.0f, 1.8f, 5.0f}){
                            float3 up = v3(bP.x, by, bP.z) + fwd*uo + sea*2.4f;
                            tube(P, {up, up+v3(0,2.25f,0)}, .06f, .05f, 6, promTrim, {0,180,0,0});
                            lathe(P, up+v3(0,1.95f,0), {simd_make_float2(1.45f,0), simd_make_float2(.85f,.38f), simd_make_float2(.08f,.60f)}, 8,
                                  [&](int){ return (int(uo)&1)?paraW:paraBlue; }, {0,175,0,0});
                        }
                    }
                }

                // 5.9 Continuous iconic Belle-Époque warm golden twin-globe candélabre ribbon curving along Baie des Anges!
                float3 lp = v3(px, py+.1f, pz) + sea*3.0f;
                const float3 warmProm = v3(1.f, .76f, .40f);
                if(isProm){
                    promLamp(P, O.lamps, lp, sea, warmProm, 560.f, (int(s)%48 < 24));
                } else if(int(s)%48 < 24){
                    lamp(P, O.lamps, lp, -sea, 2.2f, SOD, 520);
                } else {
                    tube(P, {lp, lp+v3(0,6.6f,0)}, .11f, .07f, 6, {44,54,50,255}, DM);
                    box(P, lp+v3(0,6.75f,0), v3(.42f,.32f,.42f), fyaw, goldL, {0,40,185,255});
                }
            }
        }
    }

    // 5B. JARDIN ALBERT 1ER, GRANDE ROUE, ARC DE VENET (115.5°), FONTAINE DU SOLEIL (APOLLO) & PROMENADE DU PAILLON + MIROIR D'EAU! (Photos 4, 5, 7)
    {
        const u8x4 lawn={58,132,62,255}, walkS={228,220,202,255}, marble={242,238,228,255};
        const u8x4 basinW={44,178,204,255}, corten={132,38,32,255}, wheelW={248,248,252,255};
        const u8x4 goldGlow={255,216,136,255}, cyanGlow={94,232,255,255}, bronze={88,74,56,255};

        // 5B-1. JARDIN ALBERT 1ER lush emerald lawns & cream walkways (-82..+72, -412..-318)
        {
            const float jx=-6.f, jz=-366.f, jy=G.elevation(jx, jz);
            int bk=blk(v3(jx, jy, jz)); Geo& P=O.bPlain[bk];
            box(P, v3(jx, jy+.05f, jz), v3(148.f, .36f, 88.f), 0, lawn, {0,232,0,0});
            // Diagonal cream stone Riviera paths crossing the park
            box(P, v3(jx, jy+.20f, jz), v3(144.f, .14f, 6.5f), 0.14f, walkS, {0,195,0,0});
            box(P, v3(jx, jy+.20f, jz), v3(6.5f, .14f, 82.f), -0.10f, walkS, {0,195,0,0});
            // Mediterranean palms, cypresses & umbrella pines framing Jardin Albert 1er
            const float jt[14][2]={
                {-68,-392},{-52,-336},{-32,-396},{-18,-332},{34,-336},{52,-342},{44,-394},
                {-64,-356},{-42,-366},{26,-384},{-74,-332},{-24,-352},{48,-368},{-56,-382}
            };
            for(int k=0;k<14;k++){
                float tx=jt[k][0], tz=jt[k][1];
                int tb=blk(v3(tx, G.elevation(tx,tz), tz));
                if(k%3==0)      addPalm(O.bPlain[tb], tx, tz, 1.05f+.25f*R(k,101), 7100+k);
                else if(k%3==1) addUmbrellaPine(O.bPlain[tb], tx, tz, .92f+.30f*R(k,102), 7200+k);
                else            addCypress(O.bPlain[tb], tx, tz, .95f+.35f*R(k,103), 7300+k);
            }

            // ICONIC GRANDE ROUE (Illuminated White Ferris Wheel at (8, -365) — Photo 5!)
            const float wx=8.f, wz=-365.f, wy=G.elevation(wx, wz), hubY=wy+24.5f, rad=21.f;
            int wb=blk(v3(wx, wy, wz)); Geo& WP=O.bPlain[wb];
            // A-frame steel support legs & base boarding platform
            box(WP, v3(wx, wy+1.1f, wz), v3(14.f, 2.2f, 10.f), 0, walkS, {0,185,0,0});
            for(float sd : {-3.6f, 3.6f}){
                tube(WP, {v3(wx-11.f, wy, wz+sd), v3(wx, hubY, wz+sd)}, .48f, .36f, 8, wheelW, SM);
                tube(WP, {v3(wx+11.f, wy, wz+sd), v3(wx, hubY, wz+sd)}, .48f, .36f, 8, wheelW, SM);
            }
            tube(WP, {v3(wx, hubY, wz-4.2f), v3(wx, hubY, wz+4.2f)}, .75f, .75f, 10, wheelW, SM);
            // Illuminated outer rim, inner ring, 16 spokes & 16 warm-lit passenger cabins
            // One local-space mesh. Only the rim and spokes rotate rigidly.
            // Cabins carry their own pivot in the otherwise unused UVs.
            O.wheelAt=v3(wx,hubY,wz);
            Geo& rim=O.wheel;
            constexpr int NSEG=32;
            for(int k=0;k<NSEG;k++){
                float a=k*(6.2831853f/NSEG), next=(k+1)*(6.2831853f/NSEG);
                float3 p=v3(cosf(a)*rad,sinf(a)*rad,0);
                float3 q=v3(cosf(next)*rad,sinf(next)*rad,0);
                for(float sd:{-2.f,2.f}){
                    const float3 off=v3(0,0,sd);
                    if(!(k&1)) tube(rim,{off,p+off},.14f,.10f,6,wheelW,SM);
                    tube(rim,{p+off,q+off},.23f,.23f,6,wheelW,SM);
                    tube(rim,{p*.93f+off,q*.93f+off},.12f,.12f,5,(k&2)?goldGlow:wheelW,{0,32,175,255});
                }
                if(k&1) continue;
                tube(rim,{p-v3(0,0,2),p+v3(0,0,2)},.12f,.12f,6,wheelW,SM);
                const size_t start=rim.v.size();
                box(rim,p-v3(0,1.12f,0),v3(2.05f,1.72f,2.38f),0,{73,99,126,255},SM);
                box(rim,p-v3(0,.90f,0),v3(2.10f,.84f,2.42f),0,goldGlow,{0,55,125,255});
                box(rim,p-v3(0,.29f,0),v3(2.22f,.20f,2.52f),0,wheelW,SM);
                for(size_t j=start;j<rim.v.size();++j){
                    rim.v[j].jn.x=1;
                    rim.v[j].uv={p.x,p.y};
                }
            }
            O.lamps.push_back({make_float4(v3(wx,hubY,wz-5.f),75), make_float4(v3(1,.90f,.72f)*620,0), make_float4(0,-1,0,-1)});

            // ARC DE VENET ("115.5° Arc" tall dark-red steel sculpture at seafront edge (62, -408) — Photos 4 & 7!)
            const float ax=62.f, az=-408.f, ay=G.elevation(ax, az);
            int ab=blk(v3(ax, ay, az)); Geo& AP=O.bPlain[ab];
            box(AP, v3(ax, ay+.35f, az), v3(5.5f, .9f, 5.5f), 0, walkS, {0,200,0,0});
            std::vector<float3> arcPts;
            for(int i=0;i<=12;i++){
                float u = i / 12.f;
                float ang = -0.35f + u * 2.02f; // sweeping 115.5° arc rising 19 m over Jardin Albert 1er!
                arcPts.push_back(v3(ax - 7.5f + cosf(ang)*9.5f, ay + 0.5f + sinf(ang+0.35f)*18.5f, az));
            }
            tube(AP, arcPts, .68f, .52f, 8, corten, {120,165,0,0});
            O.lamps.push_back({make_float4(v3(ax,ay+5.f,az-2.f),26), make_float4(v3(1,.62f,.32f)*220,0), make_float4(0,-1,0,-1)});
        }

        // 5B-2. FONTAINE DU SOLEIL (Monumental Apollo marble statue + circular stone basin at (152, -346) — Photos 4 & 7!)
        {
            const float fx=152.f, fz=-346.f, fy=G.elevation(fx, fz);
            int bk=blk(v3(fx, fy, fz)); Geo& P=O.bPlain[bk];
            // Circular stone fountain basin + turquoise water surface + stepped marble plinth
            lathe(P, v3(fx, fy, fz), {
                simd_make_float2(11.4f,0), simd_make_float2(11.4f,1.15f), simd_make_float2(10.5f,1.15f),
                simd_make_float2(10.5f,.85f), simd_make_float2(.1f,.85f)
            }, 24, [&](int k){ return k>=3 ? basinW : marble; }, {0,65,0,0});
            // Central tall pedestal + sculpted white marble Apollo statue (7 m tall!)
            lathe(P, v3(fx, fy+.8f, fz), {
                simd_make_float2(3.2f,0), simd_make_float2(2.6f,1.6f), simd_make_float2(1.9f,2.6f), simd_make_float2(2.1f,3.1f)
            }, 14, [&](int){ return marble; }, {0,150,0,0});
            // Apollo body, draped torso, uplifted arms & radiant halo crown
            box(P, v3(fx, fy+5.6f, fz), v3(1.55f, 3.4f, 1.15f), 0.15f, marble, {0,130,0,0});
            box(P, v3(fx, fy+6.6f, fz), v3(2.8f, .55f, .65f), 0.15f, marble, {0,130,0,0});
            lathe(P, v3(fx, fy+7.35f, fz), {simd_make_float2(.1f,0),simd_make_float2(.52f,.35f),simd_make_float2(.48f,.78f),simd_make_float2(.1f,1.08f)}, 10, [&](int){return marble;}, {0,130,0,0});
            // 5 surrounding bronze sea-horse / classical deity sculptures + illuminated sparkling water plumes
            for(int k=0;k<5;k++){
                float a = k * 1.256637f;
                float bx = fx + cosf(a)*6.8f, bz = fz + sinf(a)*6.8f;
                box(P, v3(bx, fy+1.8f, bz), v3(1.5f, 2.2f, 2.1f), a, bronze, {170,120,0,0});
                tube(P, {v3(bx, fy+1.0f, bz), v3(bx*0.75f+fx*0.25f, fy+4.2f, bz*0.75f+fz*0.25f)}, .22f, .08f, 6, cyanGlow, {0,25,180,255});
            }
            O.lamps.push_back({make_float4(v3(fx,fy+4.5f,fz),36), make_float4(v3(.65f,.92f,1.f)*340,0), make_float4(0,-1,0,-1)});
        }

        // A planted ribbon between the two boulevards. Sample the same road
        // clearances as the building generator, including the transverse street.
        const u8x4 turf={87,132,72,255}, leaves={46,95,58,255};
        auto greenway=[&](float3 start,float3 end,float slope,float upper){
            auto point=[&](int i,int j){
                float x=start.x+(end.x-start.x)*i/32.f;
                float lo=start.z+(end.z-start.z)*i/32.f;
                float hi=upper+(x-start.x)*slope;
                float z=lo+(hi-lo)*j/12.f;
                return v3(x,G.elevation(x,z)+.16f,z);
            };
            for(int i=0;i<32;i++) for(int j=0;j<12;j++){
                auto p=point(i,j), q=point(i+1,j+1);
                if(G.distFromAsphalt(p.x,p.z)<4 || G.distFromAsphalt(q.x,q.z)<4) continue;
                Geo& g=O.bPlain[blk(p)];
                bool path=j==0||j==11||j==5||i==11||i==27;
                quad(g,p,point(i,j+1),point(i+1,j),q,path?walkS:turf,DM);
                if(path || p.x<423 || R(i,j)>.23f) continue;
                if((i+j)%3) addUmbrellaPine(g,p.x,p.z,.97f,i*37+j);
                else addCypress(g,p.x,p.z,1.3f,i*37+j);
            }
        };
        greenway(v3(218,0,-283),v3(392,0,-249),.51f,-271);
        greenway(v3(444,0,-235),v3(577,0,-204),.55f,-156);
        // Water mirror and stepped jets, oriented along the old riverbed.
        {
            auto t=normalize(v3(1,0,.37f)), n=v3(-t.z,0,t.x);
            auto center=v3(328,6.42f,-223);
            Geo& g=O.bPlain[blk(center)];
            const float yaw=yawOf(t);
            box(g,center-v3(0,.35f,0),v3(101,1,23),yaw,walkS,DM);
            box(g,center+v3(0,.19f,0),v3(97,.12f,18),yaw,{61,119,135,255},{98,14,0,0});
            for(int i=0;i<32;i++) for(int j=0;j<4;j++){
                auto p=center+t*((i-15.5f)*3)+n*((j-1.5f)*4.3f)+v3(0,.25f,0);
                float h=.38f+2.25f*powf(.5f+.5f*cosf(.44f*i+j*.64f),2);
                tube(g,{p,p+v3(.07f,h,0)},.085f,.028f,5,{209,240,244,255},{20,26,32,255});
                tube(g,{p,p+v3(0,.035f,0)},.43f,.27f,8,{157,217,225,255},SM);
            }
            O.lamps.push_back({make_float4(center+v3(0,3,0),48),make_float4(v3(.45f,.84f,1)*330,0),make_float4(0,-1,0,-1)});
            for(int i=-5;i<=5;i++){
                auto p=center+t*(i*9.f)+n*14.f;
                if(G.distFromAsphalt(p.x,p.z)>6) addPalm(g,p.x,p.z,.99f,167+i);
            }
            for(int i=0;i<15;i++){
                float x=210+13*i,z=-300+(x-120)*.164f;
                if(G.distFromAsphalt(x,z)<5) continue;
                float3 p=v3(x,G.elevation(x,z),z);
                Geo& garden=O.bPlain[blk(p)];
                box(garden,p+v3(0,.42f,0),v3(9,.76f,2),-.16f,leaves,DM);
                if(i%3==0) addCypress(garden,x,z,1.08f,921+i);
                else addUmbrellaPine(garden,x,z,.85f,87+i);
            }
        }
        // Albert I: formal beds frame the pedestrian paths, away from Verdun.
        for(int j=0;j<4;j++) for(int i=0;i<5;i++){
            const float3 p=v3(-65+28*i,6.12f,-399+22*j);
            if(fabsf(p.x+6)<12 || fabsf(p.z+366+p.x*.14f)<9) continue;
            Geo& g=O.bPlain[blk(p)];
            lathe(g,p,{simd_make_float2(6,-.2f),simd_make_float2(5.8f,.44f),simd_make_float2(.01f,.44f)},16,[&](int){return leaves;},DM);
            for(int k=0;k<12;k++){
                float a=k*.5235988f;
                box(g,p+v3(4.6f*cosf(a),.51f,4.6f*sinf(a)),v3(1.3f,.36f,1.1f),-a,(i+j)%2?u8x4{207,78,94,255}:u8x4{238,175,38,255},DM);
            }
        }
    }

    // Shops face the platform across a pedestrian strip on Jean Médecin.
    const auto jean=niceTram(0);
    const auto n=normalize(v3(jean.start.z-jean.end.z,0,jean.end.x-jean.start.x));
    float lastLight=-90;
    for(int k=0;k<8;++k){
        auto p=jean.start+(jean.end-jean.start)*((k+.5f)/8)-n*8;
        p.y=G.elevation(p.x,p.z)+.12f;
        const int b=blk(p);
        auto sp=specFor(0,876+k,true);
        sp.gk=1;
        house(O.bFront[b],O.bPlain[b],p,n,20.05f,14,sp,true);
        shopfront(O.bPlain[b],O.bNeon[b],O.lamps,p,n,20.05f,sp,true,lastLight,k*20.f);
        addBuildingSolid(p,n,20.05f,14);
        ++bldCount;
    }
    walkingSteps(O);
    tramBody(O.tram);
    for(int line=0;line<2;line++){
        auto run=niceTram(line);
        int b=blk((run.start+run.end)*.5f);
        tramStreet(O.bPlain[b],O.bNeon[b],line);
    }

    // 5C. LES PONCHETTES (WHITE ARCHED SEAFRONT COLONNADES) & VIEILLE VILLE BAROQUE DOMED BELL-TOWERS! (Photos 6 & 7)
    {
        const u8x4 limeW={240,234,222,255}, warmG={255,214,136,255};
        const u8x4 domeTile={194,108,42,255}, domeGold={234,186,62,255}, ochreT={228,158,64,255};

        // 5C-1. LES PONCHETTES low white arched gallery terrace along North edge of Quai des États-Unis (x = 190..615)
        // Follow the curved quay. Leave openings into the market and at cross streets.
        int arcadeId=0;
        for(int edge:{4,5}){
            const auto& road=G.edges[edge];
            for(float d=edge==4?116:34;d<road.len-27;d+=21){
                float x,z,yaw;
                G.edgePose(edge,d,1,-road.halfW-10,x,z,yaw);
                auto t=v3(sinf(yaw),0,cosf(yaw)), n=v3(t.z,0,-t.x);
                auto c=v3(x,G.elevation(x,z),z);
                if(G.distFromAsphalt(x,z)<9) continue;
                Geo& P=O.bPlain[blk(c)];
                box(P,c+v3(0,2.4f,0),v3(20.8f,6,9),yawOf(t),limeW,DM);
                box(P,c+v3(0,5.58f,0),v3(21,.43f,9.65f),yawOf(t),limeW,DM);
                auto& walls=O.bFront[blk(c)];
                auto up=v3(0,1,0);
                for(int i=-2;i<=2;++i){
                    auto bay=c+n*4.5f+t*(4.15f*i);
                    arcade(P,bay,n,1.66f,2.75f,limeW);
                    // Use the existing shop shader for recessed rooms behind the glass.
                    Spec spec;
                    spec.seed=5*arcadeId+i+3;
                    // Ground-floor type 2 spans eight panes and has a reception counter.
                    bool cafe=arcadeId%3!=2 && (i==-2 || i==0 || i==1);
                    spec.gk=cafe?2:1;
                    spec.gh=cafe?3.38f:3.64f;
                    auto window=bay+n*.167f;
                    wall(walls,window-t*1.63f,window+t*1.63f,c.y+.12f,c.y+2.67f,c.y+.15f,cafe?8:1,spec,true);
                    for(int ray=1;ray<6;ray++){
                        auto fan=bay+n*.197f+up*2.75f;
                        float a=ray*.523599f;
                        tube(P,{fan,fan+(t*cosf(a)+up*sinf(a))*1.56f},.036f,.024f,5,Riviera::iron,DM);
                    }
                    // Shuttered service doors on the Saleya side of the gallery.
                    auto back=c-n*4.52f+t*(4.15f*i);
                    box(P,back+up*1.39f,v3(2.2f,2.78f,.15f),yawOf(t),Riviera::iron,DM);
                    for(float side:{-1.f,1.f})
                        box(P,back-n*.11f+t*(.52f*side)+up*1.33f,v3(.99f,2.65f,.14f),
                            yawOf(t),{53,107,96,255},Riviera::timber);
                    box(P,back+up*2.87f,v3(2.52f,.18f,.61f),yawOf(t),limeW,DM);
                }
                if(arcadeId%3!=2)
                    Riviera::terrace(P,O.bNeon[blk(c)],O.lamps,c+n*4.5f,n,arcadeId);
                ++arcadeId;
                addBuildingSolid(c+n*4.5f,n,20.8f,9);
                ++bldCount;
            }
        }

        // 5C-2. CATHÉDRALE SAINTE-RÉPARATE (Baroque polychrome tiled dome + campanile at (495, -335)) & COURS SALEYA FLOWER MARKET AWNINGS!
        {
            const float sx=495.f, sz=-335.f, sy=G.elevation(sx, sz);
            int bk=blk(v3(sx, sy, sz)); Geo& P=O.bPlain[bk];
            box(P, v3(sx, sy+9.5f, sz), v3(26.f, 19.f, 22.f), 0.22f, {236,210,164,255}, {0,195,0,0});
            terracottaRoof(P, v3(sx, sy, sz), v3(1,0,0), v3(0,0,1), 26.f, 22.f, 19.f, 3.5f, 1);
            // Iconic octagonal drum + glazed Baroque polychrome terracotta & gold dome + lantern cupola
            lathe(P, v3(sx, sy+21.f, sz), {
                simd_make_float2(6.8f,0), simd_make_float2(6.6f,5.2f), simd_make_float2(6.2f,8.2f),
                simd_make_float2(4.4f,11.6f), simd_make_float2(1.9f,13.6f), simd_make_float2(1.6f,16.5f), simd_make_float2(.25f,19.2f)
            }, 12, [&](int k){ return k<=1 ? limeW : (k&1 ? domeGold : domeTile); }, {40,120,0,0});
            // Square Baroque bell-tower campanile flanking the dome
            box(P, v3(sx+14.f, sy+18.f, sz+5.f), v3(6.8f, 36.f, 6.8f), 0.22f, ochreT, {0,190,0,0});
            box(P, v3(sx+14.f, sy+36.5f, sz+5.f), v3(7.4f, .8f, 7.4f), 0.22f, limeW, {0,180,0,0});
            lathe(P, v3(sx+14.f, sy+36.9f, sz+5.f), {simd_make_float2(3.2f,0),simd_make_float2(2.4f,3.2f),simd_make_float2(.2f,6.5f)}, 8, [&](int){return domeTile;}, {30,130,0,0});
            O.lamps.push_back({make_float4(v3(sx,sy+26.f,sz-6.f),52), make_float4(v3(1,.82f,.48f)*360,0), make_float4(0,-1,0,-1)});
            // The market follows both halves of Saleya, with through lanes
            // and sight triangles at the three exits kept clear.
            for(int i=0;i<int(G.edges.size());i++){
                auto& edge=G.edges[i];
                if(std::string(edge.name)!="COURS SALEYA") continue;
                for(int side:{-1,1}){
                    for(int j=0;22+8*j<edge.len-16;++j){
                        float x,z,yaw;
                        G.edgePose(i,22+8*j,1,side*9.4f,x,z,yaw);
                        auto t=v3(sinf(yaw),0,cosf(yaw)), n=v3(t.z,0,-t.x)*float(-side);
                        auto c=v3(x,G.elevation(x,z),z);
                        Geo& g=O.bPlain[blk(c)];
                        const auto cloth=Riviera::canvas[(j/2+(side>0))%4];
                        auto up=v3(0,1,0);
                        box(g,c-n*.9f+up*.041f,v3(8,.19f,7.3f),yawOf(t),{206,180,146,255},Riviera::stone);
                        c+=up*.136f;
                        for(float dx:{-2.8f,2.8f})
                            box(g,c+t*dx+up*1.52f,v3(.08f,3.04f,.08f),yawOf(t),DARK,DM);
                        box(g,c+up*.44f,v3(5.9f,.88f,1.42f),yawOf(t),Riviera::teak,Riviera::timber);
                        for(float h:{.12f,.79f})
                            box(g,c+n*.72f+up*h,v3(5.92f,.065f,.064f),yawOf(t),Riviera::iron,DM);
                        for(float dir:{1.f,-1.f})
                            Riviera::canopy(g,c+up*3.01f,n*dir,13,1.91f,cloth);
                        // Stands alternate between bouquets and shallow crates of fruit.
                        for(int k=0;k<5;k++){
                            auto p=c+t*((k-2)*1.12f)+n*.18f+up*.88f;
                            if((j+k)%3==0){
                                Riviera::flowers(g,p,j+k+i);
                            }else{
                                box(g,p+up*.081f,v3(1.04f,.16f,.92f),yawOf(t),{209,152,91,255},Riviera::timber);
                                for(int m=0;m<8;++m){
                                    auto fruit=p+t*((m%4-1.5f)*.225f)+n*((m/4-.5f)*.32f)+up*.14f;
                                    lathe(g,fruit,{simd_make_float2(.088f,0),simd_make_float2(.121f,.066f),
                                          simd_make_float2(.092f,.136f),simd_make_float2(0,.154f)},5,
                                         [&](int){return (j+k)%3==1?u8x4{247,160,29,255}:u8x4{208,57,38,255};},Riviera::matte);
                                }
                            }
                        }
                        if(j%3!=2){
                            pedestrian(g,c-n*1.03f+t*(j%2?1.f:-1.f),n,Posture::Stand,Riviera::ivory);
                            if(j%2==0) pedestrian(g,c+n*1.27f+t*.42f,-n,Posture::Stand,cloth);
                        }
                        for(float dx:{-.52f,.52f})
                            tube(g,{c+n*.38f+up*2.56f+t*dx,c+n*.38f+up*2.94f+t*dx},.012f,.012f,4,DARK,DM);
                        box(g,c+n*.38f+up*2.56f,v3(1.28f,.06f,.12f),yawOf(t),{255,220,172,255},{0,60,98,255});
                        if(j%3==1) O.lamps.push_back({make_float4(c+n*.85f+up*2.46f,7),
                            make_float4(v3(1,.73f,.47f)*23,0),make_float4(0,-1,0,-1)});
                        if(j==0) plaque(O.bNeon[blk(c)],c+n*1.93f+v3(0,3.03f,0),along(n),4,2);
                        if(side<0 && j%2==0){
                            auto front=c-n*5.f;
                            auto sp=specFor(1,182+j+i);
                            sp.nf=3+j%3;
                            house(O.bFront[blk(c)],g,front,n,15.8f,12,sp,true);
                            addBuildingSolid(front,n,15.8f,12);
                            ++bldCount;
                        }
                    }
                }
            }
            bldCount++;
        }

        // 5C-3. TOUR SAINT-FRANÇOIS (Tall ochre Baroque belfry clock tower at (525, -245))
        {
            const float tx=525.f, tz=-245.f, ty=G.elevation(tx, tz);
            int bk=blk(v3(tx, ty, tz)); Geo& P=O.bPlain[bk];
            box(P, v3(tx, ty+19.f, tz), v3(8.2f, 38.f, 8.2f), 0.12f, ochreT, {0,195,0,0});
            box(P, v3(tx, ty+38.4f, tz), v3(9.0f, 1.0f, 9.0f), 0.12f, limeW, {0,185,0,0});
            box(P, v3(tx, ty+32.f, tz-4.18f), v3(2.8f, 2.8f, .14f), 0.12f, warmG, {0,40,140,255});
            box(P, v3(tx, ty+32.f, tz+4.18f), v3(2.8f, 2.8f, .14f), 0.12f, warmG, {0,40,140,255});
            for(float dx : {-1.8f, 1.8f}) for(float dz : {-1.8f, 1.8f})
                tube(P, {v3(tx+dx,ty+38.8f,tz+dz), v3(tx+dx*.4f,ty+44.5f,tz+dz*.4f)}, .14f, .10f, 6, DARK, DM);
            O.lamps.push_back({make_float4(v3(tx,ty+38.f,tz),44), make_float4(v3(1,.78f,.44f)*280,0), make_float4(0,-1,0,-1)});
            bldCount++;
        }
    }

    // 6. COLLINE DU CHÂTEAU HEADLAND (745, -355), CASCADE WATERFALL, TOUR BELLANDA, CYPRESS FOREST & #ILoveNICE AT RAUBA-CAPEÙ!
    {
        const float cx=CityGrid::CHATEAU_X, cz=CityGrid::CHATEAU_Z, cy=G.elevation(cx, cz);
        int bk=blk(v3(cx, cy, cz)); Geo& P=O.bPlain[bk];
        const u8x4 lime={214,202,178,255}, limeD={186,172,148,255}, foamW={196,238,252,255}, fallB={84,204,232,255};
        // The citadel is gone. Low, broken masonry and a planted lookout
        // crown the hill. The water follows the west face of the actual terrain.
        for(int i=0;i<22;i++){
            float a=.26f*i;
            float x=cx+25*cosf(a), z=cz+20*sinf(a);
            float top=G.elevation(x,z)+1.2f+1.6f*R(i,77);
            box(P,v3(x,top-4,z),v3(5,8,7.4f),-a,limeD,DM);
            if(i%4==0) addUmbrellaPine(P,x,z,.94f,i+100);
        }
        for(int j=-7;j<=7;j++){
            float z=cz-16+j*1.6f;
            float x=cx-34-R(j+67,4)*5;
            for(int step=0;step<6;++step){
                float xx=x-5.2f*step, yy=G.elevation(xx,z);
                float r=R(j+71,step);
                if(abs(j)>4 || step==5 || (step==0 && abs(j)>2)){
                    lathe(P,v3(xx,yy-4,z),{simd_make_float2(3.9f,0),simd_make_float2(3,5+3*r),
                          simd_make_float2(.5f,7+4*r)},6,[&](int){return r>.46f?limeD:lime;},DM);
                } else {
                    float y2=G.elevation(xx-5.2f,z);
                    auto lip=v3(xx,yy+1.7f,z);
                    auto foot=v3(xx-5.2f,y2+1.78f,z);
                    for(int k=-1;k<=1;++k){
                        auto dz=v3(0,0,k*.53f);
                        tube(P,{lip+dz,lip+dz+v3(-2,-.25f,0),foot+dz},.34f,.48f,6,
                             k==0?foamW:fallB,{12,32,130,255});
                    }
                    box(P,foot,v3(1.2f,.58f+r,1.7f),r,foamW,SM);
                }
            }
        }
        // Rock outcrops and scrub break up the bare slope below the lookout.
        for(int j=0;j<130;j++){
            float a=R(j,8)*3.65f-.4f, r=31+48*R(j,99);
            float x=cx-cosf(a)*r,z=cz-sinf(a)*r*.9f;
            if((x<cx-24 && fabsf(z-cz+16)<14) || G.distFromAsphalt(x,z)<13 || hypotf(x-694,z+419)<14) continue;
            float h=R(j,44);
            if(h>.59f) addUmbrellaPine(P,x,z,.55f+.38f*h,j+45);
            else lathe(P,v3(x,G.elevation(x,z)-5,z),{simd_make_float2(6.7f,0),simd_make_float2(4.4f,6+h*5),
                  simd_make_float2(.2f,8+5*h)},6,[&](int){return h>.29f?limeD:lime;},DM);
        }
        // Coastal scrub on the exposed outer skirt down to the corniche.
        for(int j=0;j<175;j++){
            float a=R(j,80)*3.1f, r=68+56*R(j,108);
            float x=cx-cosf(a)*r,z=cz-sinf(a)*r*.9f;
            if(G.distFromAsphalt(x,z)<10 || hypotf(x-694,z+419)<14) continue;
            float y=G.elevation(x,z);
            if(j%4==0) addCypress(P,x,z,.88f,j*3);
            else if(j%4==1) addUmbrellaPine(P,x,z,.94f,j+1);
            else lathe(P,v3(x,y-2,z),{simd_make_float2(6,0),simd_make_float2(5,3),
                  simd_make_float2(.2f,4+3*R(j,123))},7,[&](int){return u8x4{63,103,54,255};},DM);
        }
        // Bellanda's circular belvedere, buttresses, balustrade and shuttered pavilion.
        const float bx=694,bz=-419,by=G.elevation(bx,bz);
        auto tower=v3(bx,by,bz);
        lathe(P,tower,{simd_make_float2(12,-5),simd_make_float2(10,15),simd_make_float2(10.9f,16),simd_make_float2(.01f,16)},32,[&](int){return lime;},DM);
        for(int j=0;j<40;j++){
            float a=j*.15707963f;
            auto dir=v3(cosf(a),0,sinf(a));
            box(P,tower+dir*10.4f+v3(0,16.58f,0),v3(.24f,1.2f,.24f),-a,lime,DM);
            box(P,tower+dir*10.4f+v3(0,17.22f,0),v3(.38f,.19f,1.7f),-a,lime,DM);
            if(j%4==0) box(P,tower+dir*10.64f+v3(0,11.4f,0),v3(.31f,2.1f,.77f),-a,DARK,DM);
        }
        auto villa=tower+v3(1,16,2);
        box(P,villa+v3(0,2.6f,0),v3(11,5.2f,9),0,{230,174,104,255},DM);
        terracottaRoof(P,villa,v3(1,0,0),v3(0,0,1),11,9,5.2f,2.1f,13);
        for(int i=-1;i<=1;i++) box(P,villa+v3(3*i,2.3f,-4.55f),v3(1.5f,3,.2f),0,{44,84,66,255},DM);
        O.lamps.push_back({make_float4(v3(cx,cy+12.f,cz),55), make_float4(v3(1,.78f,.44f)*340,0), make_float4(0,-1,0,-1)});

        // Lush Mediterranean Umbrella Pines & slender Italian Cypresses covering Colline du Château!
        for(int k=0;k<72;k++){
            float a = R(k,60)*6.2831853f;
            float r = 24.f + 72.f*sqrtf(R(k,61));
            float tx = cx + cosf(a)*r*1.08f, tz = cz + sinf(a)*r*0.88f;
            if(G.distFromAsphalt(tx, tz) < 7.f || tz < G.shoreZ(tx)+6.f || hypotf(tx-bx,tz-bz)<13 || (tx<cx-25 && fabsf(tz-cz+16)<14)) continue;
            int tb = blk(v3(tx, G.elevation(tx, tz), tz));
            if(k%3==0) addCypress(O.bPlain[tb], tx, tz, .85f+.55f*R(k,62), 3000+k);
            else       addUmbrellaPine(O.bPlain[tb], tx, tz, .80f+.55f*R(k,63), 3200+k);
        }

        // Iconic #ILoveNICE waterfront monument on Quai Rauba-Capeù terrace (795, -562) overlooking Baie des Anges!
        float lx=795.f, lz=-562.f, ly=G.elevation(lx, lz);
        int lb=blk(v3(lx,ly,lz)); Geo& LP=O.bPlain[lb];
        box(LP, v3(lx, ly-.2f, lz), v3(22.f, 2.2f, 9.f), 0.f, lime, {0,200,0,0});
        const u8x4 wLit={250,248,244,255}, rHeart={236,34,42,255};
        box(LP, v3(lx-7.2f, ly+2.2f, lz), v3(1.1f, 3.0f, .75f), 0, wLit, {0,50,110,255});
        box(LP, v3(lx-4.2f, ly+2.3f, lz), v3(2.4f, 2.4f, .85f), 0.785f, rHeart, {0,40,140,255});
        box(LP, v3(lx-0.8f, ly+2.2f, lz), v3(2.2f, 3.0f, .75f), 0, wLit, {0,50,110,255});
        box(LP, v3(lx+1.9f, ly+2.2f, lz), v3(1.1f, 3.0f, .75f), 0, wLit, {0,50,110,255});
        box(LP, v3(lx+4.4f, ly+2.2f, lz), v3(2.1f, 3.0f, .75f), 0, wLit, {0,50,110,255});
        box(LP, v3(lx+7.2f, ly+2.2f, lz), v3(2.1f, 3.0f, .75f), 0, wLit, {0,50,110,255});
        O.lamps.push_back({make_float4(v3(lx,ly+3.8f,lz+2.f),28), make_float4(v3(1,.92f,.84f)*220,0), make_float4(0,-1,0,-1)});
    }

    // 7. PORT LYMPIA (PORT DE NICE): RIVIERA YACHTS, ÉGLISE NOTRE-DAME-DU-PORT, QUAY TREES, FORT DU MONT ALBAN & PORT BIKE MEET!
    {
        // Église Notre-Dame-du-Port neoclassical white colonnade pediment on Place de l'Île-de-Beauté (915, -84)
        {
            const float ex=915.f, ez=-84.f, ey=G.elevation(ex, ez);
            int eb=blk(v3(ex,ey,ez)); Geo& EP=O.bPlain[eb];
            const u8x4 neoW={246,240,226,255}, portOchre={228,162,68,255}, portRed={188,68,46,255};
            box(EP, v3(ex, ey+9.f, ez), v3(24.f, 18.f, 22.f), 0.f, portOchre, {0,185,0,0});
            box(EP, v3(ex, ey+18.6f, ez), v3(25.f, 1.4f, 23.f), 0.f, neoW, {0,175,0,0});
            // Iconic 6-column neoclassical white temple portico facing South over the Port Lympia basin!
            for(int c=-2; c<=3; c++)
                tube(EP, {v3(ex+(c-0.5f)*3.6f, ey, ez-11.8f), v3(ex+(c-0.5f)*3.6f, ey+13.5f, ez-11.8f)}, .52f, .44f, 10, neoW, {0,165,0,0});
            box(EP, v3(ex, ey+14.6f, ez-11.8f), v3(23.f, 2.2f, 2.2f), 0.f, neoW, {0,165,0,0});
            box(EP, v3(ex, ey+16.8f, ez-11.8f), v3(15.f, 2.0f, 1.8f), 0.f, neoW, {0,165,0,0});
            // Flanking red-ochre Italianate port wings
            box(EP, v3(ex-18.f, ey+7.5f, ez+2.f), v3(12.f, 15.f, 14.f), 0.f, portRed, {0,190,0,0});
            box(EP, v3(ex+18.f, ey+7.5f, ez+2.f), v3(12.f, 15.f, 14.f), 0.f, portRed, {0,190,0,0});
            builtSolids.push_back(CityGrid::makeSolid(ex, ez, 24.f, 11.5f, 0.f));
            bldCount++;
        }
        // Port breakwater quay, mooring bollards, iconic yellow lattice port crane & 20 docked Riviera yachts/sailboats!
        int pb = blk(v3(950.f, 1.f, -545.f));
        box(O.bPlain[pb], v3(955.f, 1.2f, -548.f), v3(145.f, 3.4f, 12.f), 0.10f, {206,198,184,255}, {0,210,0,0});
        // Stone quay coping & cast-iron mooring bollards along the harbour pier
        for(float bx_=-62.f; bx_<=62.f; bx_+=14.f){
            float3 bp=v3(955.f+bx_, 2.95f, -543.5f-bx_*.10f);
            tube(O.bPlain[pb], {bp, bp+v3(0,.62f,0)}, .22f, .26f, 8, {54,58,64,255}, SM);
        }
        // Iconic Port de Nice Yellow Lattice Crane towering over the harbour pier!
        portLatticeCrane(O.bPlain[blk(v3(1018.f, 2.8f, -552.f))], v3(1018.f, 2.8f, -552.f), -1.85f);
        for(int k=0;k<20;k++){
            float yx = 855.f + (k%10)*22.f + (k/10)*10.f, yz = -568.f - (k/10)*36.f - (k%3)*16.f;
            int yb = blk(v3(yx, 0.f, yz)); Geo& YP = O.bPlain[yb];
            float yw = 0.22f + (k%2)*2.9f;
            float sc = 0.85f + 0.35f*R(k, 72);
            box(YP, v3(yx, .85f, yz), v3(3.2f*sc, 1.6f, 11.5f*sc), yw, {246,246,248,255}, {20,105,0,0});   // white hull
            box(YP, v3(yx, 2.2f, yz-1.f), v3(2.3f*sc, 1.5f, 5.0f*sc), yw, {236,240,246,255}, {30,90,0,0}); // cabin
            box(YP, v3(yx, 1.6f, yz), v3(3.3f*sc, .22f, 11.6f*sc), yw, (k%3==0)?u8x4{22,86,162,255}:u8x4{186,44,36,255}, {20,130,0,0}); // stripe
            tube(YP, {v3(yx,2.5f,yz+1.f), v3(yx,12.5f*sc,yz+1.f)}, .09f, .05f, 6, {216,218,222,255}, SM); // sailboat mast
        }
        // Leafy green quay trees along Port Lympia promenade (Photo 3!)
        for(int k=0;k<8;k++){
            float qx = 964.f, qz = -440.f + k*34.f;
            if(G.distFromAsphalt(qx, qz) < 6.f) qx -= 11.f;
            addUmbrellaPine(O.bPlain[blk(v3(qx, G.elevation(qx,qz), qz))], qx, qz, .78f+.22f*R(k,73), 7800+k);
        }
        // Mont Boron hilltop watchtower (Fort du Mont Alban crowning the real Mont Boron/Alban ridge East of Port Lympia!)
        {
            float fx=1380.f, fz=180.f, fy=G.elevation(fx, fz);
            int fb=blk(v3(fx, fy, fz)); Geo& FP=O.bPlain[fb];
            box(FP, v3(fx, fy+4.5f, fz), v3(24.f, 10.f, 24.f), 0.35f, {218,206,184,255}, {0,220,0,0});
            for(float dx : {-10.f, 10.f}) for(float dz : {-10.f, 10.f})
                box(FP, v3(fx+dx, fy+9.5f, fz+dz), v3(5.5f, 12.f, 5.5f), 0.35f, {196,182,158,255}, {0,215,0,0});
        }

        // 7B. RASSEMBLEMENT DE MOTARDS DU PORT (PORT BIKE MEET PAD at (935, -498) — neon arch, floodlights & 5 custom parked crew motorcycles!)
        {
            const float mx=935.f, mz=-498.f, my=G.elevation(mx, mz);
            int mb=blk(v3(mx, my, mz)); Geo& P=O.bPlain[mb]; Geo& E=O.bNeon[mb];
            const u8x4 padCol={58,62,70,255}, cyanN={34,234,255,255}, magN={255,54,158,255}, ambN={255,186,42,255};
            // Waterfront paved meet plaza
            box(P, v3(mx, my+.08f, mz), v3(28.f, .40f, 22.f), 0.12f, padCol, {0,185,0,0});
            // Glowing Neon Bike Meet Archway facing Quai Lunel
            for(float sx : {-8.5f, 8.5f})
                box(P, v3(mx+sx, my+3.6f, mz+7.5f), v3(.55f, 7.2f, .55f), 0.12f, DARK, DM);
            box(P, v3(mx, my+7.1f, mz+7.5f), v3(17.8f, 1.3f, .65f), 0.12f, DARK, DM);
            box(P, v3(mx, my+7.8f, mz+7.5f), v3(17.9f, .24f, .72f), 0.12f, cyanN, {0,30,220,255});
            box(P, v3(mx, my+6.38f, mz+7.5f), v3(17.9f, .22f, .72f), 0.12f, magN, {0,30,220,255});
            board(E, v3(mx, my+7.1f, mz+7.10f), 11.f, 1.15f, v3(1,0,0), v3(0,1,0), bigR(4), {3,14,72,0});
            board(E, v3(mx, my+7.1f, mz+7.90f), 11.f, 1.15f, v3(-1,0,0), v3(0,1,0), bigR(4), {3,14,72,0});
            // 5 Custom Parked Crew Motorcycles arranged in a semicircle with glowing underglow neons & headlights!
            static const u8x4 BCOL[5]={{224,38,44,255},{32,168,244,255},{244,174,28,255},{168,54,236,255},{42,216,112,255}};
            static const float3 NGLOW[5]={v3(1,.14f,.24f),v3(.10f,.82f,1.f),v3(1,.68f,.10f),v3(.72f,.18f,1.f),v3(.16f,1.f,.44f)};
            for(int b=0;b<5;b++){
                float ang = -0.95f + b * 0.475f;
                float bx = mx + sinf(ang)*8.2f, bz = mz - 2.5f - cosf(ang)*5.5f;
                float by = my + .28f;
                float byaw = -ang; // facing inward toward meet center
                float3 bf = v3(sinf(byaw), 0, cosf(byaw));
                // Front & rear tires + engine + fairing/tank + seat + handlebars + chrome pipes + glowing headlight + underglow strip
                const float3 rt=v3(bf.z,0,-bf.x);
                for(float end:{-1.f,1.f}){
                    float3 hub=v3(bx,by+.34f,bz)+bf*(end*.75f);
                    tube(P,{hub-rt*.095f,hub+rt*.095f},.34f,.34f,14,DARK,DM);
                    tube(P,{hub-rt*.10f,hub+rt*.10f},.235f,.235f,14,BCOL[b],SM);
                    tube(P,{hub-rt*.11f,hub+rt*.11f},.182f,.182f,12,STEEL,SM);
                    for(float side:{-.13f,.13f})
                        tube(P,{hub+rt*side,v3(bx,by+(end>0?1.12f:.55f),bz)+bf*(end>0?.52f:0.f)+rt*side},.038f,.04f,6,STEEL,SM);
                }
                box(P, v3(bx,by+.62f,bz),         v3(.44f,.58f,1.25f), byaw, {64,68,74,255}, SM);
                box(P, v3(bx,by+.96f,bz)+bf*.18f, v3(.46f,.36f,.76f),  byaw, BCOL[b], {60,75,0,0});
                box(P, v3(bx,by+.86f,bz)-bf*.42f, v3(.38f,.18f,.62f),  byaw, DARK, DM);
                box(P, v3(bx,by+1.16f,bz)+bf*.56f,v3(.76f,.10f,.12f),  byaw, STEEL, SM);
                box(P, v3(bx,by+.98f,bz)+bf*.84f, v3(.26f,.20f,.14f),  byaw, {255,248,220,255}, {0,20,235,255}); // headlight
                box(P, v3(bx,by+.10f,bz),         v3(.52f,.08f,1.35f), byaw, pack(NGLOW[b],255), {0,20,220,255}); // neon underglow!
                if(b==0||b==2||b==4)
                    O.lamps.push_back({make_float4(v3(bx,by+1.2f,bz),18), make_float4(NGLOW[b]*180,0), make_float4(0,-1,0,-1)});
            }
            // Strips light up successively across the arch.
            for(int j=0;j<20;++j)
                box(P,v3(mx,my+6.12f,mz+7.5f)+v3(cosf(.12f),0,-sinf(.12f))*((j-9.5f)*.80f),
                    v3(.65f,.16f,.48f),.12f,j<10?cyanN:magN,{0,30,200,MEET_LED});
            // Meet floodlights
            O.lamps.push_back({make_float4(v3(mx,my+7.5f,mz+2.f),42), make_float4(v3(.82f,.92f,1.f)*440,0), make_float4(0,-1,0,-1)});
            box(P, v3(mx-11.f,my+3.8f,mz-6.f), v3(.32f,7.6f,.32f), 0, STEEL, SM);
            box(P, v3(mx+11.f,my+3.8f,mz-6.f), v3(.32f,7.6f,.32f), 0, STEEL, SM);
            box(P, v3(mx-11.f,my+7.6f,mz-6.f), v3(1.2f,.55f,.55f), 0, ambN, {0,25,220,255});
            box(P, v3(mx+11.f,my+7.6f,mz-6.f), v3(1.2f,.55f,.55f), 0, ambN, {0,25,220,255});
            // Vauban steel crowd barriers & cheering spectators lining the Port Bike Meet / Start-Line quay!
            const float3 mRt=v3(cosf(.12f),0,-sinf(.12f)), mFw=v3(sinf(.12f),0,cosf(.12f));
            for(int k=0;k<7;k++){
                float off=(k-3)*2.7f;
                float3 bc=v3(mx,my+.28f,mz)-mRt*13.4f+mFw*off;
                crowdBarrier(P,bc,.12f+1.5708f);
                spectator(P,bc-mRt*.78f+mFw*((k&1)?.35f:-.35f),.12f+1.5708f,510+k*3);
                if(k%2==0) spectator(P,bc-mRt*1.15f+mFw*-.55f,.12f+1.5708f,580+k*5);
            }
            for(int k=0;k<6;k++){
                float off=(k-2.5f)*2.7f;
                float3 bc=v3(mx,my+.28f,mz)+mRt*13.4f+mFw*off;
                crowdBarrier(P,bc,.12f-1.5708f);
                spectator(P,bc+mRt*.78f+mFw*((k&1)?-.30f:.30f),.12f-1.5708f,640+k*3);
            }
        }

        // Mediterranean hills forest canopy: Mont Boron / Mont Alban wooded ridge, Colline de Cimiez & Fabron/Baumettes western hills!
        for(int k=0;k<220;k++){
            float tx=0.f, tz=0.f;
            if(k < 80){
                // Dense Mont Boron & Cap de Nice maritime pine forest East of Port Lympia!
                tx = 1140.f + 460.f*R(k,65);
                tz = -360.f + 720.f*R(k,66);
            } else if(k < 140){
                // Colline de Cimiez wooded hillside North of Carabacel
                tx = 60.f + 520.f*R(k,65);
                tz = 320.f + 320.f*R(k,66);
            } else {
                // Western Fabron / Baumettes / La Madeleine terraced hills & northern foothills
                tx = -1280.f + 720.f*R(k,65);
                tz = -340.f + 860.f*R(k,66);
            }
            if(tz < G.shoreZ(tx)+22.f || G.distFromAsphalt(tx, tz) < 14.f) continue;
            int tb = blk(v3(tx, G.elevation(tx, tz), tz));
            if(k%3==0) addCypress(O.bPlain[tb], tx, tz, .95f+.70f*R(k,67), 4100+k);
            else       addUmbrellaPine(O.bPlain[tb], tx, tz, .90f+.75f*R(k,68), 4400+k);
        }
    }

    // 8. NICE STREETLAMPS, INTERSECTION SIGNALS & FRENCH BLUE MOTORWAY/BOULEVARD SIGN GANTRIES
    for(int ei=0; ei<int(G.edges.size()); ei++){
        const auto& e = G.edges[size_t(ei)];
        if(e.zone != 0 || e.seafront) continue;
        float step = e.isMain ? 44.f : 56.f;
        int idx=0;
        for(float s=24.f; s<e.len-22.f; s+=step, idx++){
            float sd = (idx&1)?1.f:-1.f;
            float px, pz, pyaw;
            G.edgePose(ei, s, 1, sd*(e.halfW + 1.9f), px, pz, pyaw);
            if(G.inMassena(px, pz, 8.f) || G.distFromOpenZone(px, pz) < 4.f) continue;
            float3 p = v3(px, G.elevation(px, pz)+.14f, pz);
            float3 fwd = v3(sinf(pyaw), 0, cosf(pyaw));
            float3 inDir = v3(-fwd.z*sd, 0, fwd.x*sd);
            if(mathisRoof(px,pz)) continue;
            Geo& street=O.bPlain[blk(p)];
            lamp(street, O.lamps, p, inDir, 2.2f, SOD, 500);
            if(idx%3==1&&e.isMain&&s<e.len-30.f){
                const float3 seat=p+fwd*3.f;
                const float angle=yawOf(fwd);
                const u8x4 wood={162,92,55,255};
                for(float side:{-.76f,.76f})
                    box(street,seat+fwd*side+v3(0,.22f,0),v3(.13f,.48f,.50f),angle,DARK,DM);
                box(street,seat+v3(0,.48f,0),v3(2.10f,.10f,.58f),angle,wood,DM);
                box(street,seat-inDir*.27f+v3(0,.76f,0),v3(2.10f,.46f,.09f),angle,wood,DM);
                const float3 bin=p-fwd*1.6f;
                tube(street,{bin,bin+v3(0,.85f,0)},.28f,.30f,8,DARK,DM);
                tube(street,{bin+v3(0,.78f,0),bin+v3(0,.84f,0)},.31f,.31f,8,STEEL,SM);
            }
        }
    }
    // Covered Voie Mathis. Open sides at the Jean-Médecin crossing.
    for(float a=MATHIS_WEST;a<MATHIS_EAST;){
        const float stop=a< -18.f?-18.f:a<18.f?18.f:MATHIS_EAST;
        const float b=std::min(a+12.f,stop), x=.5f*(a+b), z=mathisZ(x);
        const float y=G.elevation(x,z), span=mathisHalf(x);
        const float3 center=v3(x,y,z);
        const float angle=-atan2f(mathisZ(b)-mathisZ(a),b-a);
        Geo& roof=O.bPlain[blk(center)];
        const u8x4 concrete={113,120,128,255}, tile={187,195,198,255};
        const u8x4 amber={255,178,65,255}, strip={0,42,175,255};
        box(roof,center+v3(0,7.85f,0),v3(b-a+.24f,.94f,2*span),angle,concrete,DM);
        for(float side:{-1.f,1.f}){
            const float3 lampAt=center+v3(0,7.26f,side*5.2f);
            box(roof,lampAt,v3((b-a)*.72f,.16f,.32f),angle,{236,244,255,255},strip);
            if(fabsf(x)<18.f) continue;
            const float3 wall=center+v3(0,3.54f,side*(span-.46f));
            box(roof,wall,v3(b-a+.24f,8.f,.88f),angle,concrete,DM);
            box(roof,wall-v3(0,1.58f,side*.44f),v3(b-a+.14f,2.50f,.12f),angle,tile,DM);
            box(roof,wall-v3(0,.27f,side*.52f),v3(b-a,.14f,.10f),angle,amber,strip);
        }
        if(int(a-MATHIS_WEST)%24<12)
            O.lamps.push_back({make_float4(center+v3(0,6.9f,0),19.f),
                make_float4(v3(.76f,.86f,1.f)*55.f,0),simd_make_float4(0,-1,0,.24f)});
        a=b;
    }
    // Signal heads are part of the existing culled street blocks. A material
    // tag selects the lens, so no extra dynamic light or draw per junction.
    for(int ei=0;ei<int(G.edges.size());++ei){
        const auto& road=G.edges[ei];
        for(int dir:{-1,1}){
            const int group=road.signalFor(dir);
            if(group<0) continue;
            float x,z,yaw;
            G.edgePose(ei,dir>0?road.len-SIGNAL_STOP:SIGNAL_STOP,dir,road.halfW+.72f,x,z,yaw);
            const float3 p=v3(x,G.elevation(x,z)+.1f,z), up=v3(0,1,0);
            const float3 forward=v3(sinf(yaw),0,cosf(yaw));
            const float3 right=v3(forward.z,0,-forward.x);
            Geo& mesh=O.bPlain[blk(p)];
            const u8x4 body={34,40,47,255},mat={75,137,0,0};
            tube(mesh,{p-up*.22f,p+up*4.4f},.10f,.072f,8,body,mat);
            tube(mesh,{p+up*4.35f,p+up*4.35f-right*1.6f},.07f,.06f,8,body,mat);
            const float3 head=p+up*3.79f-right*1.55f;
            box(mesh,head,v3(.47f,1.30f,.29f),yaw,body,mat);
            const u8x4 colors[]={{255,24,12,255},{255,161,9,255},{8,255,124,255}};
            for(int i=0;i<3;++i){
                const float3 face=head+up*((1-i)*.40f)-forward*.15f;
                box(mesh,face+up*.17f-forward*.06f,v3(.39f,.035f,.18f),yaw,body,mat);
                tube(mesh,{face,face-forward*.045f},.155f,.001f,12,colors[i],
                     {0,70,0,uint8_t(SIGNAL_TAG+3*group+i)});
            }
        }
    }
    // Overhead French blue direction gantries on Promenade, Avenue Jean-Médecin, Voie Mathis & Basse Corniche
    struct NiceGantry { int edgeIdx; float frac; int way; };
    const NiceGantry gList[6]={{1,.55f,0}, {3,.50f,1}, {8,.55f,1}, {44,.50f,2}, {6,.60f,3}, {G.hwyEdgeIdx,.48f,3}};
    for(const auto& gp : gList){
        if(gp.edgeIdx < 0 || gp.edgeIdx >= int(G.edges.size())) continue;
        const auto& e = G.edges[size_t(gp.edgeIdx)];
        float gx, gz, gyaw;
        G.edgePose(gp.edgeIdx, e.len*gp.frac, 1, 0.f, gx, gz, gyaw);
        float gy = G.elevation(gx, gz);
        int bk = blk(v3(gx, gy, gz));
        Geo& P = O.bPlain[bk]; Geo& E = O.bNeon[bk];
        float3 f = v3(sinf(gyaw), 0, cosf(gyaw)), r = v3(f.z, 0, -f.x);
        float3 p = v3(gx, gy, gz);
        float yw = yawOf(r);
        for(int s=-1;s<=1;s+=2) box(P,p+r*(s*(e.halfW+2.4f))+v3(0,3.5f,0),v3(.30f,7.4f,.30f),yw,STEEL,SM);
        for(float h:{6.2f,7.0f}) box(P,p+v3(0,h,0),v3(2*(e.halfW+2.4f),.16f,.16f),yw,STEEL,SM);
        for(int s=-1;s<=1;s+=2){
            box(P,p+r*(s*3.0f)+v3(0,6.6f,0)-f*.16f,v3(4.8f,2.4f,.08f),yw,DARK,DM);
            board(E,p+r*(s*3.0f)+v3(0,6.6f,0)-f*.22f,4.7f,2.35f,r,v3(0,1,0),wayR((gp.way+(s>0))%4),{0,3,7,0});
            board(E,p+r*(s*3.0f)+v3(0,6.6f,0)+f*.22f,4.7f,2.35f,-r,v3(0,1,0),wayR((gp.way+(s>0))%4),{0,3,7,0});
        }
    }

    // 9. CURVED BASSE CORNICHE / ROUTE 99 (Port de Nice <-> Bayview Village): coastal guardrails, utility poles & Mediterranean pines!
    if(G.hwyEdgeIdx >= 0){
        const auto& he = G.edges[size_t(G.hwyEdgeIdx)];
        const u8x4 wood={114,92,68,255}, wm={0,225,0,0}, railCol={182,184,186,255}, rm={220,105,0,0};
        for(float s=12.f; s<he.len-12.f; s+=18.f){
            float rx, rz, ryaw;
            G.edgePose(G.hwyEdgeIdx, s, 1, he.halfW+1.6f, rx, rz, ryaw); // right side = South ocean edge
            float ry = G.elevation(rx, rz);
            int bk = blk(v3(rx, ry, rz));
            float3 fwd = v3(sinf(ryaw), 0, cosf(ryaw));
            box(O.bPlain[bk], v3(rx, ry+.62f, rz), v3(18.4f, .32f, .10f), yawOf(fwd), railCol, rm);
            box(O.bPlain[bk], v3(rx, ry+.38f, rz), v3(.12f, .95f, .12f), yawOf(fwd), DARK, DM);
            if(int(s)%54 < 18) box(O.bPlain[bk], v3(rx, ry+.68f, rz), v3(.12f, .12f, .12f), 0, {255,140,20,255}, {0,50,200,255});
        }
        for(float s=30.f; s<he.len-30.f; s+=56.f){
            float px, pz, pyaw;
            G.edgePose(G.hwyEdgeIdx, s, 1, -(he.halfW+3.5f), px, pz, pyaw); // North hillside verge
            float py = G.elevation(px, pz);
            int bk = blk(v3(px, py, pz)); Geo& P = O.bPlain[bk];
            tube(P, {v3(px,py-.6f,pz), v3(px,py+9.0f,pz)}, .16f, .11f, 8, wood, wm);
            box(P, v3(px,py+8.2f,pz), v3(.14f,.14f,2.2f), 0, wood, wm);
            if(int(s)%112 < 56){
                float3 fwd = v3(sinf(pyaw), 0, cosf(pyaw));
                lamp(P, O.lamps, v3(px, py, pz), v3(fwd.z, 0, -fwd.x), 2.2f, SOD, 460);
            }
        }
        // 9B. TUNNEL DE LA CORNICHE (x = 1425..1825 along Basse Corniche M6098 — triggers live concrete tunnel reverb in sound.mm!)
        {
            const u8x4 conc={126,124,120,255}, cMat={0,210,0,0}, vault={84,86,90,255}, tunGlow={255,168,68,255}, glowM={0,30,220,255};
            for(float s=260.f; s<760.f; s+=24.f){
                float cx, cz, cyaw; G.edgePose(G.hwyEdgeIdx, s, 1, 0.f, cx, cz, cyaw);
                if(cx < 1425.f || cx > 1825.f) continue;
                float cy = G.elevation(cx, cz);
                int bk = blk(v3(cx, cy, cz)); Geo& P = O.bPlain[bk];
                float3 fwd = v3(sinf(cyaw), 0, cosf(cyaw)), rt = v3(fwd.z, 0, -fwd.x);
                const float yw = yawOf(fwd), span = he.halfW + 1.8f;
                // Left & right reinforced concrete tunnel side walls + vaulted ceiling slab
                for(int sd:{-1,1}) box(P, v3(cx,cy+3.8f,cz)+rt*(sd*span), v3(25.2f, 7.6f, 1.4f), yw, conc, cMat);
                box(P, v3(cx,cy+7.9f,cz), v3(25.4f, 1.3f, span*2.f+2.8f), yw, vault, cMat);
                // Glowing warm orange sodium ceiling strips inside the tunnel!
                box(P, v3(cx,cy+7.15f,cz), v3(4.5f, .18f, 1.2f), yw, tunGlow, glowM);
                if(int(s)%48 < 24) O.lamps.push_back({make_float4(v3(cx,cy+6.8f,cz),24.f),make_float4(v3(1.f,.56f,.16f)*28.f,0),simd_make_float4(0,-1,0,.35f)});
            }
        }
        // Mediterranean umbrella pines & coastal pines along northern Corniche hillside
        for(int k=0;k<90;k++){
            float x=1160.f+970.f*R(k,91);
            float z=-460.f+180.f*powf(R(k,92),1.25f);
            if(G.distFromAsphalt(x, z) < 10.f) continue;
            int bk=blk(v3(x,G.elevation(x,z),z));
            if(x < 1650.f) addUmbrellaPine(O.bPlain[bk],x,z,.85f+.65f*R(k,93),5000+k);
            else           addPine(O.bPlain[bk],x,z,.85f+.65f*R(k,93),5000+k);
        }
    }

    // 10. ZONE INDUSTRIELLE / DOCKS DU PORT (warehouses, colourful shipping containers & giant gantry cranes!)
    {
        const u8x4 steel={104,114,126,255}, sMat={170,110,0,0}, craneY={232,174,24,255}, craneR={198,42,30,255}, cM={130,90,0,0};
        const u8x4 contCol[4]={{32,102,178,255},{214,72,28,255},{36,142,84,255},{184,38,44,255}};
        // 3 Industrial Corrugated Warehouses flanking the Docks drift loop
        const float whPos[3][3]={{1290.f,-105.f,0.2f},{1140.f,-185.f,-0.1f},{1330.f,-315.f,0.35f}};
        for(int w=0;w<3;w++){
            float wx=whPos[w][0], wz=whPos[w][1], wy=G.elevation(wx,wz), yaw=whPos[w][2];
            int bk=blk(v3(wx,wy,wz)); Geo& P=O.bPlain[bk];
            box(P,v3(wx,wy+5.5f,wz),v3(34.f,11.f,20.f),yaw,steel,sMat);
            box(P,v3(wx,wy+11.4f,wz),v3(35.5f,1.2f,21.5f),yaw,{62,68,76,255},sMat);
            box(P,v3(wx,wy+9.6f,wz),v3(34.6f,.55f,20.6f),yaw,w==0?craneY:craneR,{0,40,180,255});
        }
        // Stacked shipping containers
        for(int c=0;c<12;c++){
            float cx=1165.f+(c%4)*26.f, cz=-265.f+(c/4)*18.f;
            if(G.distFromAsphalt(cx,cz)<11.f) continue;
            float cy=G.elevation(cx,cz); int bk=blk(v3(cx,cy,cz));
            const float cyw=.15f*float(c%3);
            box(O.bPlain[bk],v3(cx,cy+1.4f,cz),v3(11.f,2.8f,2.6f),cyw,contCol[c&3],sMat);
            if(c%2==0) box(O.bPlain[bk],v3(cx,cy+4.2f,cz),v3(11.f,2.8f,2.6f),cyw,contCol[(c+1)&3],sMat);
            builtSolids.push_back(CityGrid::makeSolid(cx, cz, 5.6f, 1.4f, cyw));
        }
        // 2 Towering Port Gantry Cranes visible across Port de Nice & Baie des Anges
        for(int k=0;k<2;k++){
            float gx=1075.f+k*175.f, gz=-345.f+k*55.f, gy=G.elevation(gx,gz);
            if(G.distFromAsphalt(gx,gz)<8.f) gz+=16.f;
            int bk=blk(v3(gx,gy,gz)); Geo& P=O.bPlain[bk];
            for(float dx:{-5.f,5.f}) for(float dz:{-3.f,3.f}) box(P,v3(gx+dx,gy+16.f,gz+dz),v3(1.1f,32.f,1.1f),0,k?craneR:craneY,cM);
            box(P,v3(gx,gy+29.f,gz),v3(14.f,2.4f,38.f),.3f,k?craneR:craneY,cM);
            box(P,v3(gx,gy+33.f,gz),v3(3.f,3.f,3.f),0,{255,48,28,255},{0,30,220,255}); // red aviation beacon
        }
        // Mont Boron Panoramic Belvedere stone parapet + pines at (1410, 175)
        {
            float bx=1410.f, bz=175.f, by=G.elevation(bx,bz);
            int bk=blk(v3(bx,by,bz));
            box(O.bPlain[bk],v3(bx,by+1.0f,bz-12.f),v3(28.f,2.0f,1.2f),.25f,{218,208,188,255},{0,210,0,0});
            for(int p=0;p<6;p++) addUmbrellaPine(O.bPlain[bk],bx-24.f+p*10.f,bz+14.f,.95f+.3f*R(p,77),6100+p);
        }
    }

    // 10B. DEDICATED 1000 M STRAIGHT DRAG STRIP ("LIGNE DROITE · DRAG 1000M", x = -1210 -> -210, z = +405)
    if(G.dragEdgeIdx >= 0){
        const auto& de = G.edges[size_t(G.dragEdgeIdx)];
        const u8x4 railW={220,224,230,255}, redA={236,38,44,255}, grnA={42,238,118,255}, ambA={255,186,32,255}, cyanA={32,226,255,255};
        // Safety barriers & stadium floodlights every 50 m along the full 1000 m strip
        for(float s=20.f; s<=980.f; s+=25.f){
            float dx = CityGrid::DRAG_X0 + s, dz = CityGrid::DRAG_Z, dy = G.elevation(dx, dz);
            int bk = blk(v3(dx, dy, dz)); Geo& P = O.bPlain[bk];
            for(int sd : {-1, 1}){
                float bz = dz + sd*(de.halfW + 1.8f);
                box(P, v3(dx, dy+.48f, bz), v3(25.2f, .88f, .42f), 0, (int(s/25)&1)?railW:u8x4{190,46,42,255}, {0,185,0,0});
            }
            if(int(s)%100 == 0 && s > 0.f && s < 1000.f){
                for(int sd : {-1, 1})
                    lamp(P, O.lamps, v3(dx, dy+.1f, dz + sd*(de.halfW + 2.6f)), v3(0,0,float(-sd)), 2.5f, COOL, 560);
            }
            // Glowing 250 m / 500 m / 750 m distance marker arches
            if(s==250.f || s==500.f || s==750.f){
                for(int sd : {-1, 1}) box(P, v3(dx, dy+3.5f, dz+sd*(de.halfW+2.2f)), v3(.38f,7.0f,.38f), 0, DARK, DM);
                box(P, v3(dx, dy+6.8f, dz), v3(.36f, .42f, (de.halfW+2.4f)*2.f), 0, cyanA, {0,25,220,255});
            }
        }
        // START 0M Gantry + Drag Christmas Tree at x = -1198 & FINISH 1000M Gantry at x = -222
        for(int end=0; end<2; end++){
            float gx = end ? (CityGrid::DRAG_X1 - 12.f) : (CityGrid::DRAG_X0 + 12.f);
            float gz = CityGrid::DRAG_Z, gy = G.elevation(gx, gz);
            int bk = blk(v3(gx, gy, gz)); Geo& P = O.bPlain[bk]; Geo& E = O.bNeon[bk];
            float span = de.halfW + 2.6f;
            for(int sd : {-1, 1}) box(P, v3(gx, gy+4.0f, gz+sd*span), v3(.65f, 8.2f, .65f), 0, DARK, DM);
            box(P, v3(gx, gy+7.6f, gz), v3(.90f, 1.8f, span*2.f+1.2f), 0, DARK, DM);
            box(P, v3(gx, gy+8.55f, gz), v3(.96f, .24f, span*2.f+1.2f), 0, end?grnA:ambA, {0,25,230,255});
            box(P, v3(gx, gy+6.65f, gz), v3(.96f, .24f, span*2.f+1.2f), 0, end?cyanA:redA, {0,25,230,255});
            board(E, v3(gx-.48f, gy+7.6f, gz), 10.f, 1.55f, v3(0,0,1), v3(0,1,0), bigR(6), {0,5,74,0});
            board(E, v3(gx+.48f, gy+7.6f, gz), 10.f, 1.55f, v3(0,0,-1), v3(0,1,0), bigR(6), {0,5,74,0});
            // Christmas Tree starting lights tower at Start 0M
            if(!end){
                box(P, v3(gx+4.f, gy+2.1f, gz-de.halfW-1.2f), v3(.34f, 4.2f, .34f), 0, DARK, DM);
                box(P, v3(gx+4.f, gy+3.4f, gz-de.halfW-1.0f), v3(.24f, .36f, .24f), 0, ambA, {0,20,240,255});
                box(P, v3(gx+4.f, gy+2.8f, gz-de.halfW-1.0f), v3(.24f, .36f, .24f), 0, ambA, {0,20,240,255});
                box(P, v3(gx+4.f, gy+2.2f, gz-de.halfW-1.0f), v3(.24f, .42f, .24f), 0, grnA, {0,20,240,255});
            }
            O.lamps.push_back({make_float4(v3(gx,gy+7.2f,gz),42), make_float4((end?v3(.2f,1.f,.65f):v3(1.f,.74f,.24f))*380,0), make_float4(0,-1,0,-1)});
        }
    }

    // 10C. AUTOROUTE NORD A8 ("A8 · AUTOROUTE AZURIA"): CONCRETE BARRIERS, VIADUCT PIERS, TUNNEL A8 & FRENCH MOTORWAY GANTRIES!
    {
        const u8x4 conc={158,156,150,255}, railC={186,190,196,255}, vault={84,88,94,255}, tunGlow={255,168,68,255};
        for(int ei : G.a8Edges){
            const auto& ae = G.edges[size_t(ei)];
            for(float s=16.f; s<ae.len-12.f; s+=24.f){
                float ax, az, ayaw; G.edgePose(ei, s, 1, 0.f, ax, az, ayaw);
                float ay = G.elevation(ax, az);
                int bk = blk(v3(ax, ay, az)); Geo& P = O.bPlain[bk];
                float3 fwd = v3(sinf(ayaw), 0, cosf(ayaw)), rt = v3(fwd.z, 0, -fwd.x);
                const float yw = yawOf(fwd);
                const bool inA8Tun = (ax >= 1610.f && ax <= 1940.f && az > 250.f);
                if(inA8Tun){
                    // TUNNEL AUTOROUTE A8 concrete vault + glowing sodium ceiling strips (triggers tunnel reverb in sound.mm!)
                    const float span = ae.halfW + 1.8f;
                    for(int sd : {-1, 1}) box(P, v3(ax,ay+4.1f,az)+rt*(sd*span), v3(25.2f, 8.2f, 1.5f), yw, conc, {0,210,0,0});
                    box(P, v3(ax,ay+8.4f,az), v3(25.4f, 1.4f, span*2.f+3.0f), yw, vault, {0,210,0,0});
                    box(P, v3(ax,ay+7.6f,az), v3(5.2f, .20f, 1.4f), yw, tunGlow, {0,30,220,255});
                    if(int(s)%48 < 24)
                        O.lamps.push_back({make_float4(v3(ax,ay+7.2f,az),26.f), make_float4(v3(1.f,.58f,.18f)*36.f,0), simd_make_float4(0,-1,0,.35f)});
                } else {
                    // Left & right motorway Jersey barriers (leave wide 48m open entrance into Aire Autoroute A8 service bay!)
                    for(int sd : {-1, 1}){
                        float3 bp = v3(ax,ay+.55f,az)+rt*(sd*(ae.halfW+1.2f));
                        if((sd > 0 && ax >= 1434.f && ax <= 1486.f && az > 470.f) || G.distFromOpenZone(bp.x, bp.z) < 3.5f) continue;
                        box(P, bp, v3(24.4f, 1.05f, .46f), yw, railC, {180,110,0,0});
                    }
                    // Elevated motorway viaduct piers along Viaduc Est (x = 760..1400)
                    if(ax > 760.f && ax < 1400.f && int(s)%48 < 24){
                        for(int sd : {-1, 1})
                            box(P, v3(ax,ay-9.f,az)+rt*(sd*(ae.halfW-1.8f)), v3(2.4f, 18.f, 2.4f), yw, conc, {0,215,0,0});
                    }
                    if(int(s)%72 < 24)
                        lamp(P, O.lamps, v3(ax,ay+.1f,az)-rt*(ae.halfW+1.8f), rt, 2.8f, SOD, 560);
                }
            }
            // French blue motorway overhead direction gantry at midpoint of each major A8 segment
            if(ae.len > 420.f){
                float gx, gz, gyaw; G.edgePose(ei, ae.len*0.48f, 1, 0.f, gx, gz, gyaw);
                if(!(gx >= 1580.f && gx <= 1940.f)){
                    float gy = G.elevation(gx, gz);
                    int bk = blk(v3(gx, gy, gz)); Geo& P = O.bPlain[bk]; Geo& E = O.bNeon[bk];
                    float3 f = v3(sinf(gyaw), 0, cosf(gyaw)), r = v3(f.z, 0, -f.x), p = v3(gx, gy, gz);
                    float yw = yawOf(r);
                    for(int s=-1;s<=1;s+=2) box(P,p+r*(s*(ae.halfW+2.2f))+v3(0,3.8f,0),v3(.34f,7.8f,.34f),yw,STEEL,SM);
                    for(float h:{6.6f,7.4f}) box(P,p+v3(0,h,0),v3(2*(ae.halfW+2.2f),.18f,.18f),yw,STEEL,SM);
                    for(int s=-1;s<=1;s+=2){
                        box(P,p+r*(s*3.4f)+v3(0,7.0f,0)-f*.16f,v3(5.2f,2.5f,.08f),yw,DARK,DM);
                        board(E,p+r*(s*3.4f)+v3(0,7.0f,0)-f*.22f,5.0f,2.4f,r,v3(0,1,0),wayR(s>0?3:2),{0,3,7,0});
                        board(E,p+r*(s*3.4f)+v3(0,7.0f,0)+f*.22f,5.0f,2.4f,-r,v3(0,1,0),wayR(s>0?3:2),{0,3,7,0});
                    }
                }
            }
        }
    }

    // 10D. 2 AZURIA BAY INTERACTIVE 3D GAS STATIONS (Station Promenade Californie + Aire Autoroute A8 Nord!)
    {
        auto buildGasStation=[&](float gx, float gz, float yw, u8x4 accent, int signIdx){
            float gy = G.elevation(gx, gz);
            int bk = blk(v3(gx, gy, gz)); Geo& P = O.bPlain[bk]; Geo& E = O.bNeon[bk];
            const u8x4 wh={240,238,232,255}, padC={142,144,148,255}, warmW={255,222,148,255};
            float3 rt=v3(cosf(yw),0,-sinf(yw)), fw=v3(sinf(yw),0,cosf(yw));
            // Flush concrete forecourt pad (seamless roll-in from road tarmac — zero step!)
            box(P, v3(gx, gy-.06f, gz), v3(28.f, .24f, 22.f), yw, padC, {0,210,0,0});
            // Bright illuminated station canopy + colored Riviera/Autoroute fascia
            float3 canC = v3(gx, gy, gz) - fw*2.0f;
            box(P, canC+v3(0,5.0f,0),  v3(18.5f, .90f, 10.5f), yw, wh, {0,165,0,0});
            box(P, canC+v3(0,4.75f,0), v3(18.8f, .38f, 10.8f), yw, accent, {0,145,0,0});
            box(P, canC+v3(0,4.52f,0), v3(16.6f, .08f, 8.6f),  yw, {255,248,230,255}, {0,35,165,255});
            for(float cx : {-6.8f, 6.8f}) for(float cz : {-3.0f, 3.0f})
                box(P, canC+rt*cx+fw*cz+v3(0,2.35f,0), v3(.44f,4.8f,.44f), yw, wh, {0,175,0,0});
            // 2 Fuel Pump Islands with 4 modern digital pumps
            for(float isl : {-3.8f, 3.8f}){
                float3 ic = canC + rt*isl;
                box(P, ic+v3(0,.22f,0), v3(1.6f,.28f,6.8f), yw, {178,176,170,255}, {0,210,0,0});
                for(float pm : {-1.9f, 1.9f}){
                    float3 pc = ic + fw*pm;
                    box(P, pc+v3(0,1.10f,0), v3(.76f,1.88f,.56f), yw, accent, {0,160,0,0});
                    box(P, pc+v3(0,1.54f,0), v3(.80f,.52f,.60f),  yw, wh, {0,160,0,0});
                    box(P, pc+v3(0,1.54f,0), v3(.82f,.28f,.40f),  yw, {40,235,148,255}, {0,25,210,255});
                }
            }
            // Station boutique building behind the canopy
            float3 shopC = v3(gx, gy, gz) + fw*8.2f;
            box(P, shopC+v3(0,2.2f,0),  v3(20.f, 4.4f, 7.6f), yw, wh, {0,180,0,0});
            box(P, shopC+v3(0,4.55f,0), v3(20.6f, .52f, 8.2f), yw, accent, {0,155,0,0});
            for(int k=-2;k<=2;k++)
                box(P, shopC+rt*(k*3.2f)-fw*3.84f+v3(0,2.0f,0), v3(2.4f,2.2f,.10f), yw, warmW, {0,40,110,255});
            // Glowing roadside price totem pylon
            float3 pyC = v3(gx, gy, gz) - rt*12.5f - fw*7.5f;
            tube(P, {pyC-v3(0,.5f,0), pyC+v3(0,10.5f,0)}, .22f, .18f, 8, STEEL, SM);
            box(P, pyC+v3(0,8.6f,0), v3(3.8f, 4.2f, .44f), yw, accent, {0,40,130,255});
            board(E, pyC+v3(0,8.8f,0)-fw*.25f, 3.4f, 1.4f, rt, v3(0,1,0), bigR(signIdx), {0,3,68,0});
            board(E, pyC+v3(0,8.8f,0)+fw*.25f, 3.4f, 1.4f, -rt, v3(0,1,0), bigR(signIdx), {0,3,68,0});
            O.lamps.push_back({make_float4(canC+v3(0,4.2f,0),38), make_float4(v3(1.f,.94f,.80f)*540,0), make_float4(0,-1,0,-1)});
            bldCount++;
        };
        // (1) Station Promenade · Ouest (directly on north sidewalk of Promenade des Anglais · Magnan)
        buildGasStation(-568.f, -464.f, -0.165f, {24,132,218,255}, 0);
        // (2) Aire Autoroute A8 · Nord (directly beside the A8 Motorway service bay)
        buildGasStation(1460.f, 496.f, 3.14159f, {236,154,24,255}, 5);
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
            // Flush concrete forecourt pad (seamless roll-in from Route 99 — zero step!)
            box(P,v3(gx,gy-.06f,gz+4.f),v3(32.f,.24f,24.f),0,{166,162,154,255},{0,215,0,0});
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
            builtSolids.push_back(CityGrid::makeSolid(x, z, w*.5f+.2f, d*.5f+.2f, yw));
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

    G.setRuntimeSolids(std::move(builtSolids));
    size_t tv=0; for(auto*v:{&O.plain,&O.front,&O.neon,&O.bPlain,&O.bFront,&O.bNeon}) for(auto&g:*v) tv+=g.i.size()/3;
    printf("Open-world Azuria Bay (Nice) + Drag 1000m + Autoroute Nord A8 + Basse Corniche + Bayview Village: %d buildings, %zu lamps, %zu triangles\n",bldCount,O.lamps.size(),tv);
}
