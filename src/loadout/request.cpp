#include "request.h"

#include <cstring>

namespace spira::loadout {
namespace {
bool same(const char* a,const char* b){
    return a==b||(a&&b&&!std::strcmp(a,b));
}
bool has(const Frame& f,int i){
    return f.count>0&&f.count<=10&&i>=0&&i<f.count;
}
bool vitals(const Member& m){
    return m.max_hp>0&&m.max_hp<=99999&&m.hp<=m.max_hp&&m.max_mp<=9999&&m.mp<=m.max_mp;
}

// Party positions change with formation. Only ordinary members have the
// field item and equipment records used by the two readers.
int hero(const Frame& f,int i){
    if(!has(f,i)||!vitals(f.party[i]))return -1;
    const auto* name=f.party[i].name;
    if(!name||!*name)return -1;
    for(int k=0;k<f.count;++k)if(k!=i&&same(name,f.party[k].name))return -1;
    constexpr const char* team[][7]={{"Tidus","Yuna","Auron","Kimahri","Wakka","Lulu","Rikku"},
                                     {"Yuna","Rikku","Paine"}};
    const bool sequel=f.game==Game::X2;
    if(!sequel&&f.game!=Game::X)return -1;
    for(int k=0;k<(sequel?3:7);++k)if(same(name,team[sequel][k]))return k;
    return -1;
}

bool items_valid(const Frame& f){
    const auto& bag=f.loadout;
    if(!bag.items_known||unsigned(bag.item_count)>256)return false;
    bool seen[112]{};
    for(int i=0;i<bag.item_count;++i){
        const auto& it=bag.items[i];
        const unsigned key=it.id-0x2000;
        if(key>=(f.game==Game::X?112u:68u)||seen[key]||!it.quantity||it.quantity>99)return false;
        seen[key]=true;
    }
    return true;
}
int socket(const Gear& g){
    return g.kind==Kind::Accessory?int(g.slot):int(g.kind==Kind::Armor);
}
int worn(const Snapshot& a,int actor,int slot){
    for(int i=0;i<a.gear_count;++i)
        if(a.gear[i].wearer==actor&&socket(a.gear[i])==slot)return i;
    return -1;
}
bool gear_valid(const Frame& f){
    const auto& a=f.loadout;
    if(!a.gear_known||unsigned(a.gear_count)>256||!has(f,0)||(a.wearers>>f.count))return false;
    int heroes[10]{};
    for(int i=0;i<f.count;++i){
        heroes[i]=hero(f,i);
        if((a.wearers&(1u<<i))&&heroes[i]<0)return false;
    }
    bool seen[200]{},placed[10][2]{};
    for(int i=0;i<a.gear_count;++i){
        const auto& g=a.gear[i];
        if(!g.quantity||g.quantity>99||g.wearer< -1)return false;
        if(f.game==Game::X){
            if(g.id<0x5000||g.id>0x50a9||g.quantity!=1||g.slots>4||
               (g.kind!=Kind::Weapon&&g.kind!=Kind::Armor)||!has(f,g.owner)||heroes[g.owner]!=g.character||
               !(a.wearers&(1u<<g.owner))||(g.wearer>=0&&g.wearer!=g.owner)||g.slot>=200||seen[g.slot])return false;
            for(int k=0;k<g.slots;++k){
                const auto id=g.abilities[k];
                if(id&&(id<0x8000||id>0x8080))return false;
            }
            seen[g.slot]=true;
        }else{
            if(g.kind!=Kind::Accessory||g.id<0x9000||g.id>0x907f)return false;
            if(g.wearer<0){
                if(seen[g.id-0x9000])return false;
                seen[g.id-0x9000]=true;
            }else if(g.slot>1||g.quantity!=1)return false;
        }
        if(g.wearer<0)continue;
        if(!has(f,g.wearer)||!(a.wearers&(1u<<g.wearer))||placed[g.wearer][socket(g)])return false;
        placed[g.wearer][socket(g)]=true;
    }
    return true;
}
int stock(const Snapshot& a,uint16_t id){
    for(int i=0;i<a.gear_count;++i)
        if(a.gear[i].wearer==-1&&a.gear[i].id==id)return a.gear[i].quantity;
    return 0;
}
bool roster_ok(const Frame& f){
    return has(f,0)&&f.party[0].active&&(f.game==Game::X||f.game==Game::X2)&&
           (f.mode==Mode::Unknown||f.mode==Mode::Menu||f.mode==Mode::Field)&&!f.commands_blocked&&
           f.location>=0&&f.play_seconds>=0&&!f.line.text[0];
}

bool hp_item(uint16_t id){return id<=0x2003||id==0x2008||id==0x2009;}
bool mp_item(uint16_t id){return id==0x2004||id==0x2005||id==0x2008||id==0x2009;}
bool revive(uint16_t id){return id==0x2006||id==0x2007;}

Result recovery(const Frame& before,const Frame& after,const Request& r){
    if(!items_valid(after))return Result::Changed;
    // The last item in a stack disappears, and the list may compact.
    int delta[112]{};
    for(int i=0;i<before.loadout.item_count;++i){
        const auto& it=before.loadout.items[i];
        delta[it.id-0x2000]+=it.quantity;
    }
    for(int i=0;i<after.loadout.item_count;++i){
        const auto& it=after.loadout.items[i];
        delta[it.id-0x2000]-=it.quantity;
    }
    const int used=delta[r.id-0x2000];
    if(used<0||used>1)return Result::Changed;
    delta[r.id-0x2000]=0;
    for(int n:delta)if(n)return Result::Changed;
    bool improved=false,complete=true;
    for(int i=0;i<before.count;++i){
        const auto& a=before.party[i];
        const auto& b=after.party[i];
        if(!vitals(b)||a.max_hp!=b.max_hp||a.max_mp!=b.max_mp)return Result::Changed;
        if((r.member>=0&&i!=r.member)||target_error(before,r.id,i)){
            if(a.hp!=b.hp||a.mp!=b.mp)return Result::Changed;
            continue;
        }
        const bool hp=revive(r.id)||(hp_item(r.id)&&a.hp<a.max_hp);
        const bool mp=mp_item(r.id)&&a.mp<a.max_mp;
        if((!hp&&a.hp!=b.hp)||(!mp&&a.mp!=b.mp)||b.hp<a.hp||b.mp<a.mp)return Result::Changed;
        improved|=b.hp>a.hp||b.mp>a.mp;
        complete&=(!hp||b.hp>a.hp)&&(!mp||b.mp>a.mp);
    }
    if(used&&improved&&complete)return Result::Applied;
    return used||improved?Result::Partial:Result::Changed;
}

// X may have two otherwise identical weapons. Match by the original slot
// and every attribute, allowing only the two wearers to change.
Result arms(const Snapshot& a,const Snapshot& b,const Request& r){
    if(a.gear_count!=b.gear_count)return Result::Changed;
    const Gear* by_slot[200]{};
    for(int i=0;i<b.gear_count;++i)by_slot[b.gear[i].slot]=&b.gear[i];
    bool changed=false,complete=true;
    for(int i=0;i<a.gear_count;++i){
        auto want=a.gear[i];
        const auto* piece=by_slot[want.slot];
        if(!piece)return Result::Changed;
        if(i==r.index)want.wearer=int8_t(r.member);
        else if(i==r.previous)want.wearer=-1;
        if(!(*piece==want))complete=false;
        if(!(*piece==a.gear[i])){
            if(!(*piece==want))return Result::Changed;
            changed=true;
        }
    }
    return complete?Result::Applied:changed?Result::Partial:Result::Waiting;
}

// X-2 stores each equipped copy separately from the stack in the bag. A
// matching title on a second person is insufficient evidence of a swap.
Result accessories(const Snapshot& a,const Snapshot& b,const Request& r){
    struct Set {
        int spare[128]{};
        uint16_t pair[10][2]{};
        explicit Set(const Snapshot& s){
            for(int i=0;i<s.gear_count;++i){
                const auto& g=s.gear[i];
                if(g.wearer<0)spare[g.id-0x9000]=g.quantity;
                else pair[g.wearer][g.slot]=g.id;
            }
        }
    };
    const Set start(a),current(b);
    auto wanted=start;
    const auto& item=a.gear[r.index];
    auto& target=wanted.pair[r.member][r.slot];
    const auto old=target;
    if(r.op==Operation::Remove){
        target=0;
        ++wanted.spare[old-0x9000];
    }else{
        target=item.id;
        if(item.wearer>=0)wanted.pair[item.wearer][item.slot]=old;
        else{
            --wanted.spare[item.id-0x9000];
            if(old)++wanted.spare[old-0x9000];
        }
    }
    bool changed=false,complete=true;
    auto match=[&](int before,int now,int after){
        changed|=before!=now;
        complete&=now==after;
        return now==before||now==after;
    };
    for(int k=0;k<128;++k)if(!match(start.spare[k],current.spare[k],wanted.spare[k]))return Result::Changed;
    for(int member=0;member<10;++member)for(int slot=0;slot<2;++slot)
        if(!match(start.pair[member][slot],current.pair[member][slot],wanted.pair[member][slot]))return Result::Changed;
    return complete?Result::Applied:changed?Result::Partial:Result::Waiting;
}
bool same_items(const Snapshot& a,const Snapshot& b){
    if(a.items_known!=b.items_known||a.item_count!=b.item_count||unsigned(a.item_count)>256)return false;
    for(int i=0;i<a.item_count;++i)if(!(a.items[i]==b.items[i]))return false;
    return true;
}
bool same_gear(const Snapshot& a,const Snapshot& b){
    if(a.gear_known!=b.gear_known||a.gear_count!=b.gear_count||unsigned(a.gear_count)>256||
       a.wearers!=b.wearers)return false;
    for(int i=0;i<a.gear_count;++i)if(!(a.gear[i]==b.gear[i]))return false;
    return true;
}
} // namespace

bool party_item(uint16_t id){return id==0x2003||id==0x2007||id==0x2009;}

const char* target_error(const Frame& f,uint16_t id,int member){
    if(hero(f,member)<0)return "Unavailable";
    if(id<0x2000||id>0x2009)return "Inspect only";
    const auto& m=f.party[member];
    if(revive(id))return m.hp?"Still standing":nullptr;
    if(!m.hp)return "Knocked out";
    if((hp_item(id)&&m.hp<m.max_hp)||(mp_item(id)&&m.mp<m.max_mp))return nullptr;
    if(hp_item(id)&&mp_item(id))return "Full HP and MP";
    return hp_item(id)?"Full HP":"Full MP";
}

const char* check(const Frame& f,const Request& r){
    if(f.mode==Mode::Battle||f.commands_blocked)return "Field only";
    if(f.line.text[0])return "In dialogue";
    if(!roster_ok(f)||r.game!=f.game)return "Unavailable";
    const auto& a=f.loadout;
    if(r.op==Operation::Use){
        if(!items_valid(f)||r.index<0||r.index>=a.item_count||a.items[r.index].id!=r.id)return "Check stock";
        if(r.id<0x2000||r.id>0x2009)return "Inspect only";
        if(!party_item(r.id)&&r.member!=-1)return target_error(f,r.id,r.member);
        if(r.member!=-1)return "Whole party";
        for(int i=0;i<f.count;++i)
            if(!target_error(f,r.id,i))return party_item(r.id)?nullptr:"Choose an ally";
        return revive(r.id)?"No KO allies":"No effect";
    }
    if((r.op!=Operation::Equip&&r.op!=Operation::Remove)||!gear_valid(f)||
       r.index<0||r.index>=a.gear_count||a.gear[r.index].id!=r.id||
       hero(f,r.member)<0||!(a.wearers&(1u<<r.member))||unsigned(r.slot)>1||
       worn(a,r.member,r.slot)!=r.previous)return "Check gear";
    const auto& piece=a.gear[r.index];
    if(f.game==Game::X){
        if(r.op!=Operation::Equip||piece.wearer>=0)return "Equipped";
        if(piece.owner!=r.member||socket(piece)!=r.slot)return "Wrong slot";
    }else if(r.op==Operation::Remove){
        if(r.previous!=r.index)return "Wrong slot";
        if(stock(a,r.id)>=99)return "Bag full";
    }else if(r.previous>=0){
        const auto old=a.gear[r.previous].id;
        if(old==r.id)return "Equipped";
        if(piece.wearer<0&&stock(a,old)>=99)return "Bag full";
    }
    return nullptr;
}

bool same_session(const Frame& a,const Frame& b){
    if(!roster_ok(a)||!roster_ok(b)||a.game!=b.game||a.location!=b.location||
       a.story!=b.story||a.chapter!=b.chapter||b.play_seconds<a.play_seconds||
       a.count!=b.count||a.gil!=b.gil)return false;
    for(int i=0;i<a.count;++i){
        const auto& from=a.party[i];
        const auto& to=b.party[i];
        if(!same(from.name,to.name)||from.level!=to.level||from.active!=to.active)return false;
        if(from.hp&&to.hp&&!same(from.status,to.status))return false;
    }
    return true;
}

bool unchanged(const Frame& a,const Frame& b,const Request& r){
    if(!same_session(a,b)||r.game!=b.game)return false;
    if((r.op==Operation::Use?!b.loadout.items_known:!b.loadout.gear_known)||
       !same_items(a.loadout,b.loadout)||!same_gear(a.loadout,b.loadout))return false;
    for(int i=0;i<a.count;++i){
        const auto& m=a.party[i];
        const auto& n=b.party[i];
        if(m.hp!=n.hp||m.mp!=n.mp||m.max_hp!=n.max_hp||m.max_mp!=n.max_mp)return false;
    }
    return true;
}

Result readback(const Frame& before,const Frame& current,const Request& r){
    if(check(before,r)||!same_session(before,current))return Result::Changed;
    if(unchanged(before,current,r))return Result::Waiting;
    if(r.op==Operation::Use)
        return same_gear(before.loadout,current.loadout)?recovery(before,current,r):Result::Changed;
    if(!same_items(before.loadout,current.loadout)||!gear_valid(current)||
       before.loadout.wearers!=current.loadout.wearers)return Result::Changed;
    // Replacing a piece can change the wearer's maximum HP or MP. A
    // simultaneous change to an unrelated party member is unexpected.
    const int other=before.loadout.gear[r.index].wearer;
    for(int i=0;i<current.count;++i){
        const auto& m=before.party[i];
        const auto& n=current.party[i];
        if(!vitals(n)||(i!=r.member&&i!=other&&
           (m.hp!=n.hp||m.mp!=n.mp||m.max_hp!=n.max_hp||m.max_mp!=n.max_mp)))return Result::Changed;
    }
    const auto result=r.game==Game::X?
        arms(before.loadout,current.loadout,r):accessories(before.loadout,current.loadout,r);
    // A menu reorder or unrelated stat change disarms input immediately.
    return result==Result::Waiting?Result::Changed:result;
}
} // namespace spira::loadout
