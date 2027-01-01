#pragma once
#include "report.h"
#include "loadout/request.h"
#include <memory>

namespace spira::ui {
struct Journal;
struct Canvas;
struct Palette;
void item_symbol(Canvas&,const Palette&,int x,int y,const loadout::Item&);

// The same boxes drive the menu and its widget-relative taps. The roster
// includes joined reserves, even if neither slot currently holds a piece.
struct Outfit {
    struct Box {
        int x,y,w,h;
        bool contains(int px,int py) const {
            return px>=x&&px<x+w&&py>=y&&py<y+h;
        }
    };
    static constexpr Box body{43,253,1154,546};
    int people[10]{},size=0,wearer=-1;
    int worn[2]{-1,-1};
    int choices[256]{},count=0,focus=-1;
    Box face(int i) const {
        if(i<0||i>=size)return {};
        const int left=body.w*i/size;
        return {body.x+left,body.y,body.w*(i+1)/size-left,156};
    }
    static Box slot(int i){return {43,475+i*130,502,130};}
    static Box filter(int i){return i?Box{1012,419,185,56}:Box{877,419,135,56};}
    static Box row(int i){return {556,475+81*i,641,81};}
    static constexpr Box compare{556,419,321,56};
    static constexpr Box back{43,253,270,94};
    static constexpr Box previous{877,253,120,94};
    static constexpr Box next{1077,253,120,94};

    // Owned puts the equipped piece first. Only alternatives belong
    // in the comparison carousel, including separately worn copies.
    int first_alternative(int slot) const {
        return count&&choices[0]==worn[slot]?1:0;
    }
    int selected() const {return focus<0?-1:choices[focus];}
    int pages() const {return count?(count+3)/4:1;}
    int page() const {return focus<0?0:focus/4;}
    int visible() const {return count-page()*4<4?count-page()*4:4;}
};

// Compare effect IDs, even if duplicate effects occupy different slots.
// Empty sockets are counted separately and never treated as abilities.
struct AbilityPair {
    bool shared[2][4]{};
    int different[2]{},empty[2]{};
    AbilityPair(const loadout::Gear* equipped,const loadout::Gear& candidate);
};

// Commands are ephemeral. A new game sample must verify an action before
// the UI can show a result, including in the interactive desktop preview.
struct Loadout {
    int section=0; // 0 items, 1 equipment, 2 battle report
    int selection[2]{0,-1}; // Inventory indices, before equipment filters.
    int wearer=-1,slot=0;
    bool bag_only=false,comparing=false;
    int report_page=0;
    int report_age=0; // Zero is the latest completed fight.
    bool latest=false;

    enum class Stage : uint8_t { Browse, Target, Review, Ready, Sending, Wait, Guide, Done };
    enum class Notice : uint8_t { None, Changed, TimedOut, Rejected, Applied };
    Stage stage=Stage::Browse;
    Notice notice=Notice::None;
    bool practice=false,controls=false,rehearsal=false;
    int allies=0,preferred=-1; // Optional ally from the Status shortcut.
    loadout::Request request{};
    std::shared_ptr<const Frame> source;
    int64_t started=-1,partial=-1;
    bool paused=false,armed=false;
    uint32_t hp_gain=0,mp_gain=0,revived=0;
    bool modal() const {return stage!=Stage::Browse;}
    bool manual() const {return stage==Stage::Guide&&!paused;}
    bool buttons_open() const {return manual()&&armed&&controls&&!practice;}
    bool pending() const {return stage==Stage::Wait||stage==Stage::Guide;}
    void cancel();
    void reject();
    void finish(bool dispatched);
    bool expire(int64_t now_ms);
    bool take_request(const Journal&,loadout::Request&);
    void observe_command(const Frame& before,const Frame& next,bool gap);
    loadout::Request choice(const Journal&) const;
    const char* reason(const Journal&) const;
    const char* help() const;
    static Outfit::Box control(int i);
    unsigned available(const Journal&) const;
    template<class Visit> void targets(const Journal& j,Visit visit) const {
        const unsigned mask=available(j);
        for(int i=0;i<16;++i)if(mask&(1u<<i))visit(i,control(i));
    }
    bool kit(const Journal&,int button);

    Outfit outfit(const Journal&) const;
    bool pick(const Journal&,int64_t payload);
    bool can_switch(const Journal&) const;
    bool can_recall(const Journal&,int direction) const;
    const BattleReport* report(const Journal&) const;
    int pages(const Journal&) const;
    int page(const Journal&) const;
    int rows(const Journal&) const;
    int selected(const Journal&) const;
    bool act(const Journal&,const char* what,int value);
};

void observe_loadout(Journal&,const Frame&,bool gap);
bool loadout_changed(const Journal&,const Journal&);
} // namespace spira::ui
