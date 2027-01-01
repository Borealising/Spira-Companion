#pragma once
#include <cstdint>

namespace spira::ui {

// The host processes A as a tap at the focused widget's centre after tick.
// One explicit command may cross to the very next tick. There is no backlog
// and a failed validation never retries a press on another screen.
class MenuPad {
    uint64_t tick=0;
    int64_t sampled_at=0,epoch=0;
    int queued=0,button=0;
    unsigned remaining=0;
    bool refreshed=false;
    bool present=false;
    bool focused=false;
public:
    static constexpr int first=8, last=15;
    bool pending()const{return queued!=0;}
    bool cooling()const{return remaining>0;}
    int held()const{return cooling()?button:0;}
    // On the release tick a still-held physical A becomes visible again.
    // Leave the pressed highlight up but offer the host no target to fire.
    bool releasing()const{return focused&&button==12&&remaining==2;}

    bool request(int key){
        if(key<first||key>last||pending()||cooling()||!present)return false;
        queued=key;
        refreshed=false;
        return true;
    }
    void sampled(){refreshed=true;}
    void clear(){queued=0;refreshed=false;}

    // A missing surface, skipped ticks, or giving control back to the game
    // disarms a live panel. Runtime 25 exposes no raw physical pad to mods.
    bool update(uint64_t next,int64_t ms,bool visible,bool nav,int64_t lifecycle=0){
        const bool gap=next!=tick+1||lifecycle!=epoch||ms<sampled_at||ms-sampled_at>125;
        const bool leave=(focused&&!nav)||(present&&(!visible||gap));
        const bool drop=!visible||leave||gap||!refreshed;
        if(drop)clear();
        if(remaining&&next!=tick)--remaining;
        if(!remaining||leave||!visible)button=0;
        tick=next;
        sampled_at=ms;
        epoch=lifecycle;
        present=visible;
        focused=nav;
        return leave;
    }

    // The host masks a virtual A during its four-tick hold. If the real
    // A is still down it can look like a fresh edge just as the hold ends.
    // Reject that edge and allow a full neutral tick before another tap.
    int consume(unsigned allowed){
        const int key=queued;
        clear();
        if(!key||!(allowed&(1u<<key)))return 0;
        button=key;
        remaining=6;
        return key;
    }
};

} // namespace spira::ui
