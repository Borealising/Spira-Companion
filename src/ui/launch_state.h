#pragma once
#include <algorithm>
#include <cstdint>

namespace spira::ui {
// One boundary for artwork, touch and desktop focus. Round to the nearest
// column so opposite rows add to one full width when the panels are idle.
struct Launch {
    // Match the 30000/1001 video track. Even the shortest shot has
    // distinct incoming and outgoing fades at this cadence.
    static constexpr int travel=86, duration=250, overlap=17;
    static constexpr int lead_ms=320, expand_ms=410, dissolve_ms=280;
    static constexpr int total_ms=expand_ms+dissolve_ms;
    int focus=0;                   // 0 at rest, 1 X, 2 X-2
    int shift=0, from=0;
    int64_t start=0, born=-1, shot=-1;
    int opening=0;                 // elapsed ms since a confirmed program change
    bool playing=false,quiet=false,blocked=false;
    static constexpr int edge(int y,int offset=0){return 710-(y+3)/6+offset;}
    static constexpr int side(int x,int y,int offset=0){
        return unsigned(x)>=1240||unsigned(y)>=1080?0:x<edge(y,offset)?1:2;
    }
    static constexpr int ease(int t,int span){
        int64_t x=std::clamp(t,0,span);
        return int(255*x*x*(3*span-2*x)/(int64_t(span)*span*span));
    }
    void tick(int next,int64_t ms,bool still){
        // Both reels have their own playheads. Moving the pointer or pad
        // changes only the emphasis and never seeks a playing stream.
        if(born<0||ms<born||quiet!=still){
            born=ms;quiet=still;blocked=false;shot=-1;
        }
        if(focus!=next){
            focus=next;from=shift;start=ms;blocked=false;
        }
        const int goal=focus==1?travel:focus==2?-travel:0;
        const int t=still?duration:int(std::clamp<int64_t>(ms-start,0,duration));
        shift=goal+(from-goal)*(255-ease(t,duration))/255;
        if(!still&&!blocked&&ms-born>=lead_ms)shot=(ms-born-lead_ms)*30/1001;
        playing=!still&&(!blocked||shift!=goal);
    }
    void choose(int side,int64_t ms){
        focus=side;from=shift;start=ms;opening=1;playing=false;
    }
    void advance(int64_t ms){
        if(!opening)return;
        opening=int(std::clamp<int64_t>(ms-start+1,1,total_ms));
        const int goal=focus==1?158:-158;
        shift=goal+(from-goal)*(255-ease(opening,expand_ms))/255;
        if(opening==total_ms)*this={};
    }
    bool changed(const Launch& other)const{
        return focus!=other.focus||shift!=other.shift||shot!=other.shot||
               quiet!=other.quiet||opening!=other.opening;
    }
};
}
