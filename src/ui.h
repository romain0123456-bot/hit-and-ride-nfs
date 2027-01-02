// Menus and dials, drawn by the graphics chip: boxes, lines, pictures and letters. Everything is placed on a page 1080 units high.
#pragma once
#import <Metal/Metal.h>
#include "shared.h"
#include <string>
#include <vector>
#include <map>
#include <algorithm>
enum Font { BLACK_I, BOLD_I, SEMI, MEDIUM, BLACK, BOLD, MEDIUM_I, SEMI_I, FONTS };
enum Icon { PIN, ROADWAY, BENDS, LAPS, WATCH, FLAG, CUP };
inline float4 rgb(uint32_t h,float a=1){ auto L=[](float c){ return c<=.04045f?c/12.92f:powf((c+.055f)/1.055f,2.4f); }; return simd_make_float4(L((h>>16&255)/255.f),L((h>>8&255)/255.f),L((h&255)/255.f),a); }
constexpr uint32_t ACCENT=0xEE1810, INK=0x141210, PAPER=0xFFFFFF;
struct UI {
    float W=1920,H=1080,k=1; std::vector<UIV> v;
    void init(id<MTLDevice> d,const std::string&root); void begin(int outW,int outH);
    void box(float x,float y,float w,float h,float4 c,float r=0,float soft=0,float border=0,float skew=0);
    void fade(float x,float y,float w,float h,float4 a,float4 b,bool down=false);              // colour a to colour b, across or down
    void line(const std::vector<float2>&p,float w,float4 c,bool closed=false);
    void arc(float x,float y,float r,float a0,float a1,float w,float4 c);
    void pic(int slice,float x,float y,float w,float h,float r=0,float4 tint=simd_make_float4(1,1,1,1),float skew=0,float u0=0,float u1=1);
    void part(int slice,float x,float y,float w,float h,float tx,float ty,float tw,float th,float4 tint=simd_make_float4(1,1,1,1));          // the rectangle tx,ty,tw,th (in its 1024x640 pixels) of a picture, with its holes
    float text(const std::string&s,float x,float y,float size,float4 c,Font f=BOLD,int align=0,float track=0);   // y = baseline; align 0 left, 1 centre, 2 right
    float width(const std::string&s,float size,Font f=BOLD,float track=0);
    void icon(Icon i,float x,float y,float s,float4 c);                                        // x, y = its centre
    void makeLogo(const std::string&a,const std::string&b); float logo(float x,float y,float w,float4 a,float4 b);      // the name of the game, second word painted with a dry brush; returns its height
    void setPic(int slice,const std::string&file);          // slices 0..7: pictures of roads, dark at the bottom where their name stands; 8..11: as they are, with holes
    void photo(const std::string&file,float x,float y,float w,float h,float u0,float v0,float u1,float v1,float4 tint);          // a full-size picture (a bar seen from inside), read once and kept; one file on screen at a time
    std::map<std::string,id<MTLTexture>> photos; id<MTLTexture> shown=nil;
    struct Seen { float x0,y0,x1,y1; std::string s; }; std::vector<Seen> seen; bool watch=false;          // tests: where every piece of text was written
    // Keep fine dial markings at output resolution after temporal upscaling.
    // Use the very same steering transform and lens as the 3D housing.
    struct Mark { size_t vertex, label; };
    Mark mark() const { return {v.size(),seen.size()}; }
    Mark dashBegin{},dashEnd{};
    void projectDash(const float4x4& clip){
        auto project=[&](float x,float y){
            const auto h=simd_mul(clip,simd_make_float4(x,y,0,1));
            const float w=std::max(.1f,h.w);
            return simd_make_float2((1+h.x/w)*W*.5f,(1-h.y/w)*H*.5f);
        };
        for(size_t i=dashBegin.vertex;i<dashEnd.vertex;++i){
            auto& p=v[i].pos;
            p=project(p.x,p.y);
        }
        // --layout inspects screen-space bounds, including the rotated corners.
        for(size_t i=dashBegin.label;i<dashEnd.label;++i){
            auto& t=seen[i];
            const auto a=project(t.x0,t.y0), b=project(t.x1,t.y0);
            const auto c=project(t.x0,t.y1), d=project(t.x1,t.y1);
            t.x0=std::min({a.x,b.x,c.x,d.x}); t.x1=std::max({a.x,b.x,c.x,d.x});
            t.y0=std::min({a.y,b.y,c.y,d.y}); t.y1=std::max({a.y,b.y,c.y,d.y});
        }
    }
    void encode(id<MTLRenderCommandEncoder> e,int ring);
    id<MTLRenderPipelineState> pipe; id<MTLTexture> atlas, pics, art; id<MTLDevice> dev;
private:
    struct Glyph { float u0,v0,u1,v1,w,h,ox,oy,adv; }; std::map<uint64_t,Glyph> glyphs; void*font[FONTS]={}; std::map<uint64_t,void*> sized; int px=2,py=2,row=0; id<MTLBuffer> buf[3];
    const Glyph&glyph(uint32_t ch,int size,Font f); void quad(const float2*p,const float2*uv,float4 c0,float4 c1,float4 box,float4 kind,bool down=false);
};
