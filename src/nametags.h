// Which rider names are on screen and where they stand. Riders side by side keep trading places by a few centimetres, so the choice is
// remembered from one picture to the next: a name comes up or goes only when the reason has lasted a moment, and it fades and slides
// instead of blinking and jumping.
#pragma once
#include <algorithm>
#include <cmath>
#include <vector>

struct NameTags {
    // One rider whose head is in front of the camera: distance, the point of the chevron, size of the name, how far down the
    // bands of the HUD push it, and whether that part of the screen is free.
    struct In { int i; float far, x, y, w, h, down; bool room; };
    struct Out { int i; float x, y, a; };          // a: opacity

    static constexpr int MOST=3;
    // Was this rider's name up in the last picture? The caller lets it go a little past its limits then.
    bool up(int i) const { return i<int(s.size()) && s[size_t(i)].on; }

    // now: the game's clock in seconds. cut: the camera jumped, forget everything. The names to draw, the ones in front last.
    std::vector<Out> layout(const std::vector<In>&in,float now,bool cut){
        const float dt=now-last; last=now;
        const bool snap=cut||dt<0||dt>.25f;
        if(snap){ s.clear(); order.clear(); }
        int top=0; for(const In&q:in) top=std::max(top,q.i+1);
        if(int(s.size())<top) s.resize(size_t(top));
        std::vector<const In*> by(s.size(),nullptr); for(const In&q:in) by[size_t(q.i)]=&q;

        // Priority: as in the last picture; a rider overtakes another only when clearly nearer. Newcomers come in at the back.
        order.erase(std::remove_if(order.begin(),order.end(),[&](int i){ return i>=int(by.size())||!by[size_t(i)]; }),order.end());
        std::vector<int> fresh; for(const In&q:in) if(std::find(order.begin(),order.end(),q.i)==order.end()) fresh.push_back(q.i);
        std::sort(fresh.begin(),fresh.end(),[&](int a,int b){ return by[size_t(a)]->far<by[size_t(b)]->far; });
        order.insert(order.end(),fresh.begin(),fresh.end());
        for(bool moved=true;moved;){ moved=false; for(size_t k=0;k+1<order.size();k++){ const float a=by[size_t(order[k])]->far, b=by[size_t(order[k+1])]->far; if(b<a-(3+.12f*a)){ std::swap(order[k],order[k+1]); moved=true; } } }

        // A name that would cover one already placed moves up, twice at most. One that has moved up waits for more room before it comes down again.
        struct Put{ float x,y,w; }; std::vector<Put> put; std::vector<int> drawn;
        for(int i:order){
            const In&q=*by[size_t(i)]; State&m=s[size_t(i)];
            float y=q.y+q.down; const float slack=m.raised?36.f:0.f;
            bool hit=true; for(int again=0;again<3&&hit;again++){ hit=false; for(const Put&o:put) if(std::fabs(o.x-q.x)<(o.w+q.w)/2+4+slack && std::fabs(o.y-y)<q.h){ y=o.y-q.h; hit=true; } }
            const bool want=q.room&&!hit&&int(put.size())<MOST;
            if(snap) m.on=want;
            else if(want==m.on) m.wait=0;
            else if((m.wait+=dt)>=(want?.15f:.3f)){ m.on=want; m.wait=0; }          // quick to come up, slower to go
            const float to=want?y-q.y:m.lift;
            if(want) m.raised=y<q.y+q.down-1;
            if(snap){ m.a=m.on?1.f:0.f; m.lift=to; }
            else {
                if(m.a<=0) m.lift=to; else m.lift+=(to-m.lift)*(1-std::exp(-dt*14));
                m.a=std::clamp(m.a+(m.on?dt/.15f:-dt/.25f),0.f,1.f);
            }
            if(m.on) put.push_back({q.x,q.y+to,q.w});
            if(m.a>0) drawn.push_back(i);
        }
        for(size_t i=0;i<s.size();i++) if(!by[i]) s[i]=State{};          // behind the camera or off the screen
        std::vector<Out> out; for(auto it=drawn.rbegin();it!=drawn.rend();++it){ const In&q=*by[size_t(*it)]; const State&m=s[size_t(*it)]; out.push_back({*it,q.x,q.y+m.lift,m.a}); }
        return out;
    }
private:
    struct State{ float a=0, lift=0, wait=0; bool on=false, raised=false; };
    std::vector<State> s; std::vector<int> order; float last=-1e9f;
};
