#pragma once
#include "live.h"
#include <string>
#include <vector>

namespace spira::ui {
struct Journal;

namespace orders {
using controls::Aim;
using controls::Effect;
using controls::Key;
using controls::Link;

enum class Section { Battle, Items, Gear, Formation };
enum class Stage { List, Target, Check, OptIn, Requested, Sent };
enum class Notice { None, Cancelled, Changed, Reloaded, Input, Moved, Closed,
                    Observed, Miss, Refused, Interrupted, Timeout, Unavailable, Locked };

// This is a proposal, never an instruction to write an inventory or an
// actor record. The backend can only accept the exact observed menu row.
struct Choice {
    Effect effect=Effect::Unknown;
    Aim aim=Aim::None;
    Key key=Key::None;
    int index=-1,price=0;
    const char* reason=nullptr;
};
struct Intent {
    Choice choice{};
    int actor=-1,target=-1,slot=0,old=-1;
    uint32_t receipt=0;
};
using List=std::vector<Choice>;
const char* effect_name(Effect);
const char* description(Effect);
const char* role_name(int id);
const char* condition_name(unsigned);
const char* ally_error(const Frame&,Effect,int);
int worn(const Frame&,int who,int slot);
bool ordinary(const Frame&,int who);
bool changed(const Frame&,const Frame&);
bool same_formation(const Frame&,const Frame&);

struct Desk {
    // Button indices are part of the manifest. Fixed disjoint rectangles
    // allow the controller and a finger to reach exactly the same actions.
    enum Button { Open=0, Toggle=1, Back=2, Confirm=3, Prev=4, Next=5, Slot=6,
                  Category=10, Row=20, Ally=30, Allies=33 };
    bool open=false,enabled=false;
    Section section=Section::Items;
    Stage stage=Stage::List;
    Notice notice=Notice::None;
    int actor=-1,target=-1,slot=0,selected=-1,page=0,allies=0;
    static constexpr int rows=5;
    Intent intent{};
    unsigned revision=0;
    bool pending()const{return stage==Stage::Requested||stage==Stage::Sent;}
    bool idle()const{return stage==Stage::List;}
    List choices(const Frame&) const;
    int pages(const Frame&) const;
    int ally_pages(const Frame&) const;
    bool can_select(const Frame&,int) const;
    bool can_submit(const Frame&) const;
    bool enter(const Journal&);
    bool press(const Frame&,int);
    void observe(const Frame&,const Frame&,bool gap);
    void halt(Notice);
    // Dispatch once after a fresh sample. A failed send is never retried.
    bool take(const Frame&,Intent&);
    void reset(Notice reason=Notice::None);
private:
    void cancel(Notice);
    bool pick(const Frame&,int);
    bool choose(const Frame&,int);
};
} // namespace orders
} // namespace spira::ui
