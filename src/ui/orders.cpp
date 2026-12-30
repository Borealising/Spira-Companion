#include "orders.h"
#include "journal.h"
#include <algorithm>
#include <cstring>

namespace spira::ui::orders {
using controls::Window;
using controls::Outcome;
using namespace controls;
using loadout::Kind;
namespace {
struct Remedy {unsigned id;Effect effect;};
constexpr Remedy remedies[]={
    {0x2000,Effect::Potion},{0x2006,Effect::Revive},{0x2001,Effect::HiPotion},
    {0x2004,Effect::Ether},{0x200a,Effect::Antidote},{0x200b,Effect::Soft},
    {0x200c,Effect::EyeDrops},{0x200d,Effect::EchoScreen}
};
bool valid(const Frame& f){
    return (f.game==Game::X||f.game==Game::X2)&&f.count>0&&f.count<=10;
}
bool has(const Frame& f,int i){return valid(f)&&i>=0&&i<f.count;}
bool equals(const char* a,const char* b){return a==b||(a&&b&&!std::strcmp(a,b));}
bool ready(const Frame& f,int i){
    if(!ordinary(f,i)||!f.party[i].active||!f.party[i].hp||f.menu.paused||f.menu.manual)return false;
    if(f.mode!=Mode::Battle)return f.menu.window==Window::Field;
    return f.menu.actor==i&&(f.menu.window==Window::Main||f.menu.window==Window::Sub);
}
int initial(const Frame& f){
    if(f.mode==Mode::Battle)return has(f,f.menu.actor)?f.menu.actor:-1;
    for(int i=0;i<f.count&&i<10;i++)if(ready(f,i))return i;
    return valid(f)?0:-1;
}
const char* ailment(const Member& member,bool spell){
    if(!member.hp)return "Knocked out";
    unsigned flags=member.conditions;
    if(flags&Unknown)return "Status unverified";
    if(flags&(Sleep|Stone))return condition_name(flags);
    if(spell&&(flags&Silence))return "Silenced";
    return nullptr;
}
bool gear_ok(const Frame& f){
    return f.loadout.gear_known&&unsigned(f.loadout.gear_count)<=256;
}
bool holds(const Frame& f,int who,int slot,const loadout::Gear& g){
    if(!g.quantity||g.wearer!=who)return false;
    if(f.game==Game::X2)return g.kind==Kind::Accessory&&g.slot==slot;
    return g.owner==who&&g.character==f.party[who].identity&&
           g.kind==(slot==0?Kind::Weapon:Kind::Armor);
}
int quantity(const Frame& f,uint16_t id){
    if(!f.loadout.items_known||unsigned(f.loadout.item_count)>256)return -1;
    int stock=-1;
    for(int i=0;i<f.loadout.item_count;i++)if(f.loadout.items[i].id==id){
        if(stock>=0)return -1;
        stock=f.loadout.items[i].quantity;
    }
    return std::max(0,stock);
}
int gear_total(const Frame& f,uint16_t id){
    int n=0;
    if(!gear_ok(f))return -1;
    for(int i=0;i<f.loadout.gear_count;i++)
        if(f.loadout.gear[i].id==id)n+=f.loadout.gear[i].quantity;
    return n;
}
bool valid_skill(const Skill& s){
    switch(s.effect){
        case Effect::Attack:return s.aim==Aim::Enemy;
        case Effect::Defend:return s.aim==Aim::Self;
        case Effect::Fire:return s.aim==Aim::Enemy||s.aim==Aim::Enemies;
        case Effect::Cure:return s.aim==Aim::Ally;
        case Effect::Cheer:return s.aim==Aim::Party;
        case Effect::Dance:return s.aim==Aim::Enemies;
        case Effect::Steal:case Effect::ArmorBreak:return s.aim==Aim::Enemy;
        default:return false;
    }
}
const char* target_error(const Frame& f,Effect effect){
    for(int i=0;i<f.count;i++)if(!ally_error(f,effect,i))return nullptr;
    switch(effect){
        case Effect::Revive:return "No KO ally";
        case Effect::Ether:return "No missing MP";
        case Effect::Potion:case Effect::HiPotion:case Effect::Cure:return "No wounded ally";
        default:return "No valid target";
    }
}
bool any_enemy(const Frame& f){
    for(auto name:f.menu.enemies)if(name&&*name)return true;
    return false;
}
bool same_item(const Choice& a,const Choice& b){
    return a.effect==b.effect&&a.aim==b.aim&&a.key==b.key&&a.index==b.index&&a.price==b.price;
}
bool moved(const Frame& a,const Frame& b,const Intent& order){
    if(!same_formation(a,b)||a.menu.actor!=b.menu.actor||a.menu.turn!=b.menu.turn||
       a.menu.link!=b.menu.link||a.menu.target||b.menu.target||b.menu.paused||b.menu.manual||
       a.menu.window!=b.menu.window||a.menu.rows!=b.menu.rows||
       a.menu.cursor<0||b.menu.cursor<0||b.menu.cursor>=b.menu.rows)return false;
    int step=order.choice.key==Key::Down?1:order.choice.key==Key::Up?-1:0;
    return step&&b.menu.cursor==a.menu.cursor+step;
}
// The receipt is a new game sample in the preview. Confirm stock, target
// and effects independently. An unchanged result is never a successful use.
bool observed(const Frame& a,const Frame& b,const Intent& intent){
    const auto c=intent.choice;
    const int i=intent.actor,k=intent.target;
    if(!has(a,i)||!has(b,i))return false;
    if(c.effect==Effect::Switch)return has(a,k)&&has(b,k)&&
        a.party[i].identity==b.party[k].identity&&b.party[i].identity==a.party[k].identity&&
        b.party[i].active&&!b.party[k].active;
    if(a.party[i].identity!=b.party[i].identity)return false;
    if(c.effect==Effect::Dress)return a.party[i].role!=c.index&&b.party[i].role==c.index;
    if(c.effect==Effect::Remove||c.effect==Effect::Equip){
        if(!gear_ok(a)||!gear_ok(b)||c.index<0||c.index>=a.loadout.gear_count)return false;
        const auto& old=a.loadout.gear[c.index];
        const int next=worn(b,i,intent.slot);
        if(gear_total(a,old.id)!=gear_total(b,old.id))return false;
        if(c.effect==Effect::Remove)return next==-1&&intent.old==c.index;
        if(next<0)return false;
        const auto& piece=b.loadout.gear[next];
        if(piece.id!=old.id||piece.kind!=old.kind)return false;
        if(a.game==Game::X){
            auto expected=old;
            expected.wearer=int8_t(i);
            return piece==expected;
        }
        if(old.wearer>=0){
            int replaced=worn(b,old.wearer,old.slot);
            if(intent.old<0)return replaced==-1;
            return replaced>=0&&b.loadout.gear[replaced].id==a.loadout.gear[intent.old].id;
        }
        return true;
    }
    if(!same_formation(a,b))return false;
    if(c.effect>=Effect::Potion&&c.effect<=Effect::EchoScreen){
        if(!has(a,k)||c.index<0||c.index>=a.loadout.item_count)return false;
        const auto id=a.loadout.items[c.index].id;
        if(quantity(a,id)<1||quantity(b,id)!=quantity(a,id)-1)return false;
        if(c.effect==Effect::Ether)return a.party[k].mp<b.party[k].mp;
        if(c.effect==Effect::Revive)return !a.party[k].hp&&b.party[k].hp;
        if(c.effect==Effect::Potion||c.effect==Effect::HiPotion)return a.party[k].hp<b.party[k].hp;
        return b.party[k].conditions!=Unknown&&a.party[k].conditions!=b.party[k].conditions&&
               ally_error(b,c.effect,k);
    }
    if(a.menu.turn==b.menu.turn)return false;
    if(c.price&&b.party[i].mp+c.price!=a.party[i].mp)return false;
    return c.effect!=Effect::Cure||(has(a,k)&&b.party[k].hp>a.party[k].hp);
}
} // namespace

const char* condition_name(unsigned flags){
    if(flags&Unknown)return "Unknown";
    if(flags&Stone)return "Petrified";
    if(flags&Sleep)return "Asleep";
    if(flags&Silence)return "Silence";
    if(flags&Poison)return "Poison";
    if(flags&Dark)return "Darkness";
    return "";
}
const char* role_name(int id){
    switch(id){
        case 1:return "Gunner";
        case 4:return "Warrior";
        case 8:return "Songstress";
        case 9:return "Black Mage";
        case 10:return "White Mage";
        case 11:return "Thief";
        default:return nullptr;
    }
}
const char* effect_name(Effect effect){
    switch(effect){
        case Effect::Attack:return "Attack";
        case Effect::Defend:return "Defend";
        case Effect::Fire:return "Fire";
        case Effect::Cure:return "Cure";
        case Effect::Cheer:return "Cheer";
        case Effect::Dance:return "Darkness Dance";
        case Effect::Steal:return "Steal";
        case Effect::ArmorBreak:return "Armor Break";
        case Effect::Remove:return "Remove";
        case Effect::Revive:return "Phoenix Down";
        case Effect::Potion:return "Potion";
        case Effect::HiPotion:return "Hi-Potion";
        case Effect::Ether:return "Ether";
        case Effect::Antidote:return "Antidote";
        case Effect::Soft:return "Soft";
        case Effect::EyeDrops:return "Eye Drops";
        case Effect::EchoScreen:return "Echo Screen";
        case Effect::Equip:return "Equip";
        case Effect::Switch:return "Switch";
        case Effect::Dress:return "Spherechange";
        default:return "";
    }
}
const char* description(Effect effect){
    switch(effect){
        case Effect::Attack:return "Strike one enemy.";
        case Effect::Fire:return "Deal fire damage.";
        case Effect::Cure:return "Restore HP to one ally.";
        case Effect::Dance:return "Try to blind all enemies.";
        case Effect::Cheer:return "Raise the party's strength and defense.";
        case Effect::Steal:return "Try to steal from one enemy.";
        case Effect::ArmorBreak:return "Strike and lower defense.";
        case Effect::Defend:return "Guard until the next turn.";
        case Effect::Potion:return "Restore HP to one ally.";
        case Effect::HiPotion:return "Restore more HP to one ally.";
        case Effect::Ether:return "Restore MP to one ally.";
        case Effect::Revive:return "Revive one KO ally.";
        case Effect::Antidote:return "Cure poison.";
        case Effect::Soft:return "Cure petrification.";
        case Effect::EyeDrops:return "Cure darkness.";
        case Effect::EchoScreen:return "Cure silence.";
        case Effect::Switch:return "Bring a reserve into the front line.";
        case Effect::Dress:return "Move along an open Garment Grid link.";
        case Effect::Remove:return "Return this accessory to the bag.";
        case Effect::Equip:return "Replace the selected piece.";
        case Effect::Move:return "Send one reversible button press.";
        default:return "No verified action.";
    }
}
bool ordinary(const Frame& f,int who){
    if(!has(f,who))return false;
    const auto& m=f.party[who];
    if(!m.name||!*m.name||m.identity<0||m.identity>=(f.game==Game::X2?3:7)||
       !m.max_hp||m.hp>m.max_hp||m.mp>m.max_mp)return false;
    if(f.game==Game::X2&&m.role<1)return false;
    for(int i=0;i<f.count;i++)if(i!=who&&m.identity==f.party[i].identity)return false;
    return true;
}
const char* ally_error(const Frame& f,Effect e,int i){
    if(!ordinary(f,i))return "Not available";
    const auto& m=f.party[i];
    if(f.mode==Mode::Battle&&!m.active)return "Reserve";
    if(e==Effect::Revive)return m.hp?"Still standing":nullptr;
    if(!m.hp)return "Knocked out";
    if(e==Effect::Potion||e==Effect::HiPotion||e==Effect::Cure)
        return m.hp==m.max_hp?"Full HP":nullptr;
    if(e==Effect::Ether)return m.mp==m.max_mp?"Full MP":nullptr;
    if(m.conditions&Unknown)return "Status unverified";
    unsigned flag=e==Effect::Antidote?Poison:e==Effect::Soft?Stone:
                  e==Effect::EyeDrops?Dark:e==Effect::EchoScreen?Silence:0;
    return (m.conditions&flag)?nullptr:"No effect";
}
int worn(const Frame& f,int who,int slot){
    if(!gear_ok(f)||!ordinary(f,who)||unsigned(slot)>1)return -2;
    int found=-1;
    for(int i=0;i<f.loadout.gear_count;i++)
        if(holds(f,who,slot,f.loadout.gear[i])){
            if(found>=0)return -2; // Ambiguous slot. Do not guess.
            found=i;
        }
    return found;
}
bool same_formation(const Frame& a,const Frame& b){
    if(!valid(a)||a.count!=b.count||a.game!=b.game)return false;
    for(int i=0;i<a.count;i++){
        auto& x=a.party[i];auto& y=b.party[i];
        if(x.identity!=y.identity||x.role!=y.role||x.active!=y.active||
           !equals(x.name,y.name)||x.level!=y.level||
           x.max_hp!=y.max_hp||x.max_mp!=y.max_mp)return false;
    }
    return true;
}
bool changed(const Frame& a,const Frame& b){
    if(a.mode!=b.mode||a.location!=b.location||!same_formation(a,b)||
       !(a.menu==b.menu)||a.loadout!=b.loadout)return true;
    for(int i=0;i<a.count;i++){
        auto& x=a.party[i];auto& y=b.party[i];
        if(x.hp!=y.hp||x.mp!=y.mp||x.conditions!=y.conditions||
           !equals(x.status,y.status))return true;
    }
    return false;
}

List Desk::choices(const Frame& f)const{
    List list;
    if(!valid(f))return list;
    const auto& menu=f.menu;
    const bool preview=menu.link==Link::Preview,sequel=f.game==Game::X2;
    const bool battle=f.mode==Mode::Battle;
    const bool playable=ready(f,actor);
    if(section==Section::Battle){
        if(!battle)return list;
        if(!preview){
            if(!playable||menu.rows<1||menu.cursor<0||menu.cursor>=menu.rows||menu.target)return list;
            list.push_back({Effect::Move,Aim::None,Key::Up,menu.cursor-1,0,menu.cursor?nullptr:"First row"});
            list.push_back({Effect::Move,Aim::None,Key::Down,menu.cursor+1,0,
                            menu.cursor+1<menu.rows?nullptr:"Last row"});
            if(menu.window==Window::Sub)list.push_back({Effect::Move,Aim::None,Key::Back});
            return list;
        }
        for(unsigned i=0;i<menu.skills.size();i++){
            auto& s=menu.skills[i];
            if(!valid_skill(s))continue;
            const char* reason=nullptr;
            if(!playable)reason=menu.window==Window::Queued?"Already queued":"Wait for turn";
            else if(!s.available||s.cost<0)reason="Unavailable";
            else if(auto hold=ailment(f.party[actor],s.effect==Effect::Fire||s.effect==Effect::Cure))reason=hold;
            else if(unsigned(s.cost)>f.party[actor].mp)reason="Not enough MP";
            else if((s.aim==Aim::Enemy||s.aim==Aim::Enemies)&&!any_enemy(f))reason="No enemy";
            else if(s.aim==Aim::Ally)reason=target_error(f,s.effect);
            list.push_back({s.effect,s.aim,Key::None,int(i),s.cost,reason});
        }
    }else if(section==Section::Items){
        if(!f.loadout.items_known||unsigned(f.loadout.item_count)>256)return list;
        for(auto r:remedies)for(int i=0;i<f.loadout.item_count;i++){
            auto& item=f.loadout.items[i];
            if(item.id!=r.id)continue;
            const char* reason=nullptr;
            if(!item.quantity)reason="None left";
            else if(quantity(f,item.id)<0)reason="Stock changed";
            else if(preview&&(!playable||!menu.items))reason="Items locked";
            else if(preview&&battle)reason=ailment(f.party[actor],false);
            if(!reason)reason=target_error(f,r.effect);
            list.push_back({r.effect,Aim::Ally,Key::None,i,0,reason});
        }
    }else if(section==Section::Gear){
        if(!gear_ok(f)||!ordinary(f,actor)||unsigned(slot)>1||!(f.loadout.wearers&(1<<actor)))return list;
        int current=worn(f,actor,slot);
        if(current< -1)return list;
        const char* lock=battle?"Field only":(preview&&!(menu.equipped&(1<<slot)))?"Slot locked":nullptr;
        if(sequel&&current>=0)
            list.push_back({Effect::Remove,Aim::Self,Key::None,current,0,
                            lock?lock:preview&&!(menu.removable&(1<<slot))?"Cannot clear":nullptr});
        for(int i=0;i<f.loadout.gear_count;i++){
            auto& g=f.loadout.gear[i];
            if(!g.quantity||g.slots>4||i==current)continue;
            if(sequel){
                if(g.kind!=Kind::Accessory)continue;
            }else if(g.owner!=actor||g.character!=f.party[actor].identity||g.wearer!=-1||
                     g.kind!=(slot==0?Kind::Weapon:Kind::Armor))continue;
            const char* reason=lock;
            if(g.wearer>=0&&(!ordinary(f,g.wearer)||worn(f,g.wearer,g.slot)!=i||
               (preview&&(!(menu.equipped&(1<<g.slot))||
               (current<0&&!(menu.removable&(1<<g.slot)))))))reason="Owner locked";
            list.push_back({Effect::Equip,Aim::Self,Key::None,i,0,reason});
        }
    }else if(sequel){
        if(!ordinary(f,actor))return list;
        for(int id:menu.adjacent)if(id&&role_name(id)&&id!=f.party[actor].role)
            list.push_back({Effect::Dress,Aim::Self,Key::None,id,0,
                playable&&battle&&menu.formation?nullptr:"Grid locked"});
    }else{
        for(int i=0;i<f.count;i++)if(!f.party[i].active&&ordinary(f,i)){
            const char* reason=nullptr;
            if(!playable||!menu.formation)reason="Switch locked";
            else if(!f.party[i].hp)reason="Knocked out";
            list.push_back({Effect::Switch,Aim::None,Key::None,i,0,reason});
        }
    }
    return list;
}
int Desk::pages(const Frame& f)const{
    int n=int(choices(f).size());
    if(stage==Stage::Target&&intent.choice.aim==Aim::Enemy){
        n=int(f.menu.enemies.size());
        while(n&&!f.menu.enemies[n-1])--n;
    }
    return std::max(1,(n+rows-1)/rows);
}
int Desk::ally_pages(const Frame& f)const{
    return valid(f)&&f.mode!=Mode::Battle?(f.count+2)/3:1;
}
bool Desk::can_select(const Frame& f,int i)const{
    if(!ordinary(f,i))return false;
    if(stage==Stage::Target)return intent.choice.aim==Aim::Ally&&!ally_error(f,intent.choice.effect,i);
    if(!idle())return false;
    if(f.mode==Mode::Battle)return i==f.menu.actor;
    if(section==Section::Gear)return gear_ok(f)&&(f.loadout.wearers&(1<<i));
    if(section==Section::Formation)return f.party[i].active;
    return f.party[i].active&&f.party[i].hp;
}
bool Desk::can_submit(const Frame& f)const{
    const auto& menu=f.menu;
    if(!open||!enabled||(stage!=Stage::Check&&stage!=Stage::Requested)||
       menu.paused||menu.manual||menu.receipt!=intent.receipt||!ordinary(f,actor)||
       intent.actor!=actor||intent.slot!=slot||intent.target!=target)return false;
    auto list=choices(f);
    if(selected<0||unsigned(selected)>=list.size()||list[selected].reason||
       !same_item(intent.choice,list[selected]))return false;
    const auto c=intent.choice;
    if(menu.link==Link::Lab){
        return c.effect==Effect::Move&&ready(f,actor)&&!menu.target&&menu.code>=0&&
               f.mode==Mode::Battle&&c.key!=Key::None;
    }
    if(menu.link!=Link::Preview||c.effect==Effect::Move||c.effect==Effect::Unknown)return false;
    if(section==Section::Gear){
        if(f.mode!=Mode::Field||menu.window!=Window::Field||intent.old!=worn(f,actor,slot))return false;
    }else if(!ready(f,actor))return false;
    switch(c.aim){
        case Aim::Ally:return !ally_error(f,c.effect,target);
        case Aim::Enemy:return unsigned(target)<menu.enemies.size()&&menu.enemies[target];
        case Aim::Self:return target==actor;
        case Aim::Enemies:return target==-1&&any_enemy(f);
        case Aim::Party:return target==-1;
        case Aim::None:return c.effect==Effect::Switch&&target==c.index;
    }
    return false;
}

void Desk::reset(Notice reason){
    ++revision;
    stage=Stage::List;notice=reason;selected=target=-1;
    page=0;intent={};
}
void Desk::cancel(Notice reason){
    const int previous=selected;
    reset(reason);
    page=std::max(0,previous)/rows;
}
void Desk::halt(Notice reason){enabled=false;reset(reason);}

bool Desk::enter(const Journal& j){
    if(open||!j.active()||j.program!=j.frame.game||
       (j.tab!=Tab::Party&&j.tab!=Tab::Loadout&&j.tab!=Tab::Home))return false;
    *this={};open=true;
    const auto& f=j.frame;
    actor=initial(f);
    section=f.mode==Mode::Battle?Section::Battle:Section::Items;
    if(j.tab==Tab::Party&&j.profile.open()&&f.mode!=Mode::Battle&&ordinary(f,j.profile.index)){
        actor=j.profile.index;section=Section::Gear;
    }
    int preselect=-1;
    if(j.tab==Tab::Loadout&&j.loadout.section!=2){
        section=j.loadout.section?Section::Gear:Section::Items;
        if(j.loadout.section==1){
            slot=j.loadout.slot;
            int wearer=j.loadout.outfit(j).wearer;
            if(f.mode!=Mode::Battle&&ordinary(f,wearer))actor=wearer;
        }
        preselect=j.loadout.selected(j);
    }
    allies=std::max(actor,0)/3;
    auto options=choices(f);
    if(preselect>=0)for(size_t i=0;i<options.size();i++)
        if(options[i].index==preselect&&options[i].effect!=Effect::Remove){
            selected=int(i);page=selected/rows;
            break;
        }
    ++revision;
    return true;
}
bool Desk::pick(const Frame& f,int i){
    const auto list=choices(f);
    if(i<0||unsigned(i)>=list.size())return false;
    notice=Notice::None;
    selected=i;
    const auto c=list[i];
    if(c.reason){notice=Notice::Locked;return true;}
    intent={c,actor,-1,slot,worn(f,actor,slot),f.menu.receipt};
    if(c.aim==Aim::Ally||c.aim==Aim::Enemy){
        stage=Stage::Target;
        page=0;
        allies=0;
    }else{
        intent.target=target=c.aim==Aim::Self?actor:c.effect==Effect::Switch?c.index:-1;
        stage=Stage::Check;
    }
    return true;
}
bool Desk::choose(const Frame& f,int i){
    if(intent.choice.aim==Aim::Ally){
        if(!can_select(f,i)){notice=Notice::Locked;return true;}
    }else if(intent.choice.aim!=Aim::Enemy||unsigned(i)>=f.menu.enemies.size()||!f.menu.enemies[i])return false;
    stage=Stage::Check;target=i;intent.target=i;notice=Notice::None;
    return true;
}

bool Desk::press(const Frame& f,int n){
    if(!open)return false;
    ++revision;
    if(n==Back){
        if(idle()){*this={};return true;}
        if(pending())halt(Notice::Interrupted);
        else cancel(Notice::Cancelled);
        return true;
    }
    if(!valid(f))return false;
    if(n==Toggle){
        if(enabled||pending()){halt(Notice::None);return true;}
        if(stage==Stage::OptIn){reset();return true;}
        if(f.menu.link!=Link::Lab&&f.menu.link!=Link::Preview){
            reset(Notice::Unavailable);return true;
        }
        stage=Stage::OptIn;notice=Notice::None;
        return true;
    }
    if(pending())return false;
    if(stage==Stage::OptIn){
        if(n!=Confirm)return false;
        if((f.menu.link!=Link::Preview&&f.menu.link!=Link::Lab)||f.menu.manual||f.menu.paused){
            halt(Notice::Unavailable);return true;
        }
        enabled=true;cancel(Notice::None);
        return true;
    }
    if(n==Confirm){
        if(idle()&&selected>=0)return pick(f,selected);
        if(stage!=Stage::Check)return false;
        if(!enabled)return press(f,Toggle);
        if(!can_submit(f)){halt(Notice::Changed);return true;}
        stage=Stage::Requested;notice=Notice::None;
        return true;
    }
    if(idle()&&n>=Category&&n<Category+4){
        section=Section(n-Category);
        if(f.mode==Mode::Battle||!ordinary(f,actor)||
           (section!=Section::Gear&&!ready(f,actor)))actor=initial(f);
        slot=0;allies=std::max(0,actor)/3;reset();
        return true;
    }
    if(n==Allies&&(idle()||(stage==Stage::Target&&intent.choice.aim==Aim::Ally))&&ally_pages(f)>1){
        allies=(allies+1)%ally_pages(f);return true;
    }
    if((n==Prev||n==Next)&&(idle()||(stage==Stage::Target&&intent.choice.aim==Aim::Enemy))){
        int count=pages(f);
        if(count<2)return false;
        if(idle()){notice=Notice::None;selected=-1;}
        page=(page+count+(n==Next?1:-1))%count;
        return true;
    }
    if(n==Slot&&idle()&&section==Section::Gear){
        slot^=1;reset();return true;
    }
    if(n>=Ally&&n<Ally+3){
        int i=3*allies+n-Ally;
        if(stage==Stage::Target&&intent.choice.aim==Aim::Ally)return choose(f,i);
        if(!idle())return false;
        if(!can_select(f,i)){notice=Notice::Locked;return true;}
        actor=i;reset();return true;
    }
    if(n>=Row&&n<Row+rows){
        int i=page*rows+n-Row;
        if(stage==Stage::Target&&intent.choice.aim==Aim::Enemy)return choose(f,i);
        if(idle())return pick(f,i);
    }
    return false;
}

bool Desk::take(const Frame& f,Intent& out){
    if(stage!=Stage::Requested)return false;
    if(!can_submit(f)){halt(Notice::Changed);return false;}
    out=intent;stage=Stage::Sent;++revision;
    return true;
}
void Desk::observe(const Frame& a,const Frame& b,bool gap){
    if(!open)return;
    const bool discontinuity=gap||!valid(a)||!valid(b)||a.game!=b.game||a.location!=b.location||
        b.play_seconds<a.play_seconds||b.play_seconds-a.play_seconds>1||a.mode!=b.mode||
        a.menu.link!=b.menu.link;
    if(discontinuity||b.menu.manual||b.menu.paused||b.line.text[0]){
        halt(b.menu.manual?Notice::Input:discontinuity?Notice::Reloaded:Notice::Interrupted);
        actor=initial(b);allies=0;
        return;
    }
    if(stage==Stage::Sent){
        if(b.menu.link==Link::Preview&&b.menu.receipt==intent.receipt+1){
            auto outcome=b.menu.outcome;
            if(outcome==Outcome::Refused)reset(Notice::Refused);
            else if(outcome==Outcome::Miss)reset(Notice::Miss);
            else if(outcome==Outcome::Accepted&&observed(a,b,intent))reset(Notice::Observed);
            else halt(Notice::Interrupted);
            if(b.mode==Mode::Battle||!same_formation(a,b))actor=initial(b);
            allies=std::max(0,actor)/3;
            return;
        }
        if(b.menu.link==Link::Lab&&moved(a,b,intent)){
            halt(Notice::Moved);return;
        }
        if(b.menu.link==Link::Lab&&intent.choice.key==Key::Back&&a.menu.window==Window::Sub&&
           b.menu.window==Window::Main&&a.menu.actor==b.menu.actor&&a.menu.turn==b.menu.turn&&
           same_formation(a,b)){halt(Notice::Closed);return;}
    }
    if(!changed(a,b))return;
    const bool reset_actor=!same_formation(a,b)||a.menu.actor!=b.menu.actor||
                           a.menu.turn!=b.menu.turn||a.menu.window!=b.menu.window;
    if(!idle()||reset_actor||!(a.menu==b.menu)||a.loadout!=b.loadout){
        halt(enabled||!idle()||selected>=0?Notice::Changed:(a.menu.manual||a.menu.paused)?notice:Notice::None);
        actor=initial(b);allies=0;
    }else ++revision;
}
} // namespace spira::ui::orders
