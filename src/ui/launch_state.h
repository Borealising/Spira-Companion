#pragma once
#include <algorithm>
#include <cstdint>

namespace spira::ui {
// Position and hit testing share one boundary. The half-pixel convention
// gives the two idle triangles exactly equal area on a 1240 x 1080 canvas.
struct Launch {
    static constexpr int travel=86, duration=250, frame_ms=50, frames=72;
    static constexpr int overlap=13, period=frames-overlap, release_ms=360;
    int focus=0;                   // 0 at rest, 1 X, 2 X-2
    int shift=0, from=0;
    int take[2]={-1,-1};
    int shot=-1, release=0;         // -1 holds the cover
    int64_t start=0,cycle=0;
    bool playing=false,quiet=false,blocked=false;
    static constexpr int edge(int y,int offset=0){return 800-(y+(y<540?1:2))/3+offset;}
    static constexpr int side(int x,int y,int offset=0){
        return unsigned(x)>=1240||unsigned(y)>=1080?0:x<edge(y,offset)?1:2;
    }
    static constexpr int ease(int t,int span){
        int64_t x=std::clamp(t,0,span);
        return int(255*x*x*(3*span-2*x)/(int64_t(span)*span*span));
    }
    void tick(int next,int64_t ms,bool still){
        if(focus!=next||quiet!=still){
            if(next&&focus!=next)take[next-1]=(take[next-1]+1)%3;
            focus=next;from=shift;start=ms;cycle=0;quiet=still;blocked=false;
        }
        const int goal=focus==1?travel:focus==2?-travel:0;
        const int64_t elapsed=std::max<int64_t>(0,ms-start);
        const int t=still?release_ms:int(std::min<int64_t>(elapsed,release_ms));
        shift=goal+(from-goal)*(255-ease(t,duration))/255;
        release=255-ease(t,release_ms);
        if(blocked){playing=false;return;}
        shot=-1;
        if(focus&&(still||elapsed>=duration)){
            // The final overlap frames of one shot play under the first
            // frames of its successor. Skip elapsed cycles after suspension.
            const int64_t index=still?0:(elapsed-duration)/frame_ms;
            int& scene=take[focus-1];
            scene=int((scene+(index/period-cycle)%3+3)%3);
            cycle=index/period;
            shot=still?frames/2:int(index%period);
        }
        playing=!still&&(focus||shift||release);
    }
    bool changed(const Launch& other)const{
        return focus!=other.focus||shift!=other.shift||shot!=other.shot||release!=other.release||
               quiet!=other.quiet||(focus&&take[focus-1]!=other.take[focus-1]);
    }
};
}
