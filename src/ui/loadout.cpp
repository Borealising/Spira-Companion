#include "loadout.h"
#include "loadout/labels.h"
#include "digits.h"
#include "menu_labels.h"
#include "overlay.h"
#include "view.h"
#include <algorithm>
#include <array>
#include <cstring>
#include <string>

namespace spira::ui {
namespace {
namespace bag=spira::loadout;
using std::string;
using std::to_string;

// Negative means the bag could not be read, not that it is empty.
int entries(const Frame& f,int section) {
    const auto& pack=f.loadout;
    if(section<0||section>1||!(section?pack.gear_known:pack.items_known))return -1;
    const int n=section?pack.gear_count:pack.item_count;
    return n>=0&&n<=256?n:-1;
}
const Member* actor(const Frame& f,int index) {
    if(index<0||index>=f.count||f.count>10)return nullptr;
    const auto& m=f.party[index];
    return m.name&&*m.name&&!std::strchr(m.name,'?')?&m:nullptr;
}
bool same_actor(const Member* a,const Member* b,bool role) {
    if(!a||!b)return a==b;
    return !std::strcmp(a->name,b->name) && (!role||
        (a->level==b->level && !std::strcmp(a->status?a->status:"",b->status?b->status:"")));
}
bool eligible(const Frame& f,int index) {
    return actor(f,index) && (f.loadout.wearers & (1u<<index));
}

// Items can be sorted. X assigns a persistent equipment slot, while X-2
// lists a bag stack and each wearer's accessory slots independently.
bool same_entry(const Frame& from,const Frame& to,int section,int i,int k) {
    if(!section)return from.loadout.items[i].id==to.loadout.items[k].id;
    const auto& a=from.loadout.gear[i];
    const auto& b=to.loadout.gear[k];
    if(a.id!=b.id||a.kind!=b.kind)return false;
    if(to.game==Game::X)return a.slot==b.slot&&a.character==b.character;
    if(a.wearer<0||b.wearer<0)return a.wearer==b.wearer;
    return a.slot==b.slot&&same_actor(actor(from,a.wearer),actor(to,b.wearer),false);
}
// A bag stack excludes every equipped copy, including a second copy
// on the same wearer. A vacant slot has no item ID to count.
std::array<int,2> copies(const bag::Snapshot& pack,int index){
    std::array<int,2> counts{};
    if(index<0)return counts;
    for(int i=0;i<pack.gear_count;++i){
        const auto& item=pack.gear[i];
        if(item.kind==bag::Kind::Accessory&&item.id==pack.gear[index].id)
            counts[item.wearer>=0]+=item.quantity;
    }
    return counts;
}
} // namespace

Outfit::Box Loadout::control(int i){
    switch(i){
        case 0:return {911,805,286,136};
        case 1:return {43,805,286,136};
        case 2:return {951,805,246,136};
        case 3:case 4:case 5:return {480,253+(i-3)*183,717,178};
        case 6:case 7:return {i==6?43:262,683,196,110};
        case 8:return {252,283,150,150};
        case 9:return {252,617,150,150};
        case 10:return {85,450,150,150};
        case 11:return {419,450,150,150};
        case 12:return {1003,450,150,150};
        case 13:return {836,617,150,150};
        case 14:return {836,283,150,150};
        case 15:return {669,450,150,150};
        default:return {};
    }
}

bag::Request Loadout::choice(const Journal& j)const{
    const auto& f=j.frame;
    bag::Request r;
    if(j.tab!=Tab::Loadout||!j.active()||f.game!=j.program)return r;
    r.game=f.game;
    r.index=selected(j);
    if(r.index<0)return r;
    if(section==0){
        r.op=bag::Operation::Use;
        r.id=f.loadout.items[r.index].id;
        if(!bag::party_item(r.id)){
            if(!bag::target_error(f,r.id,preferred))r.member=preferred;
            else for(int i=0;i<f.count;++i)if(!bag::target_error(f,r.id,i)){r.member=i;break;}
        }
    }else if(section==1){
        const auto list=outfit(j);
        r.slot=slot;
        r.member=list.wearer;
        r.previous=list.worn[slot];
        r.id=f.loadout.gear[r.index].id;
        r.op=j.x2&&r.previous==r.index?bag::Operation::Remove:bag::Operation::Equip;
    }
    return r;
}
const char* Loadout::reason(const Journal& j) const {
    const auto r=choice(j);
    if(r.op==bag::Operation::None)return "Unavailable";
    return bag::check(j.frame,r);
}
unsigned Loadout::available(const Journal& j) const {
    if(j.tab!=Tab::Loadout||section==2)return 0;
    if(!modal())return !reason(j)?1:0;
    constexpr unsigned back=1u<<2;
    if(stage==Stage::Done||!source||!j.active()||j.program!=request.game||paused||
       !bag::unchanged(*source,j.frame,request))return back;
    if(buttons_open())return back|0xff00u;
    if(stage==Stage::Review&&!bag::check(j.frame,request))return back|(1u<<1);
    if(stage!=Stage::Target)return back;
    unsigned mask=back;
    if(j.frame.count>3)mask|=3u<<6;
    for(int i=0;i<3;++i)
        if(!bag::target_error(j.frame,request.id,allies*3+i))mask|=1u<<(3+i);
    return mask;
}

void Loadout::cancel(){
    started=partial=-1;
    paused=armed=false;
    hp_gain=mp_gain=revived=0;
    stage=Stage::Browse;notice=Notice::None;
    request={};source.reset();allies=0;
}
void Loadout::reject(){
    if(!modal())return;
    stage=Stage::Done;notice=Notice::Rejected;paused=false;
}
bool Loadout::kit(const Journal& j,int button){
    // The eight pad buttons belong to the host. They never synthesize a
    // key here and have no binding until the player confirms a selection.
    if(unsigned(button)>=8||!(available(j)&(1u<<button)))return false;
    if(button==0){
        request=choice(j);
        source=std::make_shared<const Frame>(j.frame);
        started=partial=-1;
        if(request.op==bag::Operation::Use&&!bag::party_item(request.id)){
            allies=request.member/3;
            request.member=-1;
            stage=Stage::Target;
        }else stage=Stage::Review;
    }else if(button==1){
        // Selecting Track must never grant access to game input if a
        // second screen reconnects while observing the result.
        armed=controls&&!practice;
        stage=Stage::Ready;
    }else if(button==2){
        if(stage==Stage::Review&&request.op==bag::Operation::Use&&!bag::party_item(request.id)){
            stage=Stage::Target;request.member=-1;
        }else cancel();
    }else if(button<6){
        request.member=allies*3+button-3;
        stage=Stage::Review;
    }else{
        const int pages=(j.frame.count+2)/3;
        allies=(allies+pages+(button==6?-1:1))%pages;
    }
    return true;
}
bool Loadout::take_request(const Journal& j,bag::Request& out){
    if(stage!=Stage::Ready)return false;
    if(!source||j.tab!=Tab::Loadout||!j.active()||j.program!=request.game||
       !bag::unchanged(*source,j.frame,request)||bag::check(j.frame,request)){
        stage=Stage::Done;notice=Notice::Changed;return false;
    }
    stage=Stage::Sending;
    out=request;
    return true;
}
void Loadout::finish(bool dispatched){
    if(stage!=Stage::Sending)return;
    if(practice&&!dispatched){reject();return;}
    started=partial=-1;
    paused=false;
    stage=dispatched?Stage::Wait:Stage::Guide;
}
bool Loadout::expire(int64_t ms){
    if(!modal()||stage==Stage::Done)return false;
    if(!controls||practice)armed=false;
    if(started<0)started=ms;
    if(paused&&partial<0)partial=ms;
    if(ms>=started&&ms-started<45000&&(!paused||(ms>=partial&&ms-partial<1600)))return false;
    stage=Stage::Done;
    notice=paused?Notice::Changed:Notice::TimedOut;
    paused=false;
    return true;
}

void Loadout::observe_command(const Frame& before,const Frame& f,bool gap){
    if(!modal()||stage==Stage::Done)return;
    if(!source||gap||!bag::same_session(before,f)||f.play_seconds-before.play_seconds>2){
        stage=Stage::Done;notice=Notice::Changed;
    }else if(!pending()){
        if(bag::unchanged(*source,f,request))return;
        stage=Stage::Done;notice=Notice::Changed;
    }else{
        switch(bag::readback(*source,f,request)){
            case bag::Result::Waiting:
                if(!paused)return;
                stage=Stage::Done;notice=Notice::Changed;break;
            case bag::Result::Applied:
                stage=Stage::Done;notice=Notice::Applied;
                if(section==1){comparing=false;bag_only=false;selection[1]=-1;}
                else for(int i=0;i<f.count;++i){
                    const auto& first=source->party[i];
                    hp_gain+=f.party[i].hp-first.hp;
                    mp_gain+=f.party[i].mp-first.mp;
                    revived+=!first.hp&&f.party[i].hp;
                }
                break;
            case bag::Result::Partial:
                // The stock and the gauges can appear on different ticks.
                // Disable all game buttons while the second value settles.
                paused=true;return;
            case bag::Result::Changed:
                stage=Stage::Done;notice=Notice::Changed;break;
        }
    }
    paused=false;
}

const char* Loadout::help()const{
    if(stage==Stage::Target)return "Dimmed allies cannot use this item.";
    if(stage==Stage::Review&&rehearsal)return "Try the pad with the sample party.";
    if(stage==Stage::Review)return practice?"Confirm a change to the sample party.":
        controls?"Open the pad to use the game menu.":"Complete this action on the upper screen.";
    if(stage==Stage::Done)return notice==Notice::Applied?"The party record has changed.":"Check the current party record.";
    if(buttons_open())return rehearsal?"Each button simulates one input.":"Follow the cursor in the game menu.";
    return "Waiting for the party record to update.";
}

AbilityPair::AbilityPair(const bag::Gear* equipped,const bag::Gear& candidate) {
    const bag::Gear* pieces[]={equipped,&candidate};
    for(int side=0;side<2;++side){
        const auto* piece=pieces[side];
        if(!piece||piece->slots>4)continue;
        for(int i=0;i<piece->slots;++i){
            if(piece->abilities[i])++different[side];
            else ++empty[side];
        }
    }
    if(!equipped||equipped->slots>4||candidate.slots>4)return;
    for(int i=0;i<equipped->slots;++i){
        const auto ability=equipped->abilities[i];
        if(!ability)continue;
        for(int k=0;k<candidate.slots;++k){
            if(shared[1][k]||candidate.abilities[k]!=ability)continue;
            shared[0][i]=shared[1][k]=true;
            --different[0];--different[1];
            break;
        }
    }
}

Outfit Loadout::outfit(const Journal& j) const {
    Outfit result;
    const auto& f=j.frame;
    const int n=entries(f,1);
    if(section!=1||slot<0||slot>1||!j.active()||n<0)return result;
    for(int i=0;i<f.count;++i)
        if(eligible(f,i))result.people[result.size++]=i;
    if(!result.size)return result;
    result.wearer=eligible(f,wearer)?wearer:result.people[0];
    const int who=result.wearer;
    const auto* gear=f.loadout.gear;
    auto slot_of=[&](const bag::Gear& g){
        if(!g.quantity)return -1;
        if(j.x2)return g.kind==bag::Kind::Accessory&&g.slot<2?int(g.slot):-1;
        if(g.owner!=who)return -1;
        return g.kind==bag::Kind::Weapon?0:g.kind==bag::Kind::Armor?1:-1;
    };
    for(int i=0;i<n;++i)if(gear[i].wearer==who){
        const int k=slot_of(gear[i]);
        if(k>=0)result.worn[k]=i;
    }

    // Start with the actual piece in this slot. Only bag stacks are spare.
    // X-2's other worn accessories remain separate, even for the same ID.
    const int equipped=result.worn[slot];
    if(!bag_only&&equipped>=0)result.choices[result.count++]=equipped;
    for(int i=0;i<n;++i){
        const auto& g=gear[i];
        if(g.wearer!=-1||!g.quantity)continue;
        if(j.x2?g.kind==bag::Kind::Accessory:slot_of(g)==slot)
            result.choices[result.count++]=i;
    }
    if(j.x2&&!bag_only)for(int i=0;i<n;++i){
        if(i!=equipped&&eligible(f,gear[i].wearer)&&slot_of(gear[i])>=0)
            result.choices[result.count++]=i;
    }
    if(result.count)result.focus=0;
    for(int i=0;i<result.count;++i)
        if(result.choices[i]==selection[1])result.focus=i;
    return result;
}

bool Loadout::pick(const Journal& j,int64_t payload) {
    if(modal()||payload<0||j.tab!=Tab::Loadout||section!=1)return false;
    const auto dx=uint32_t(payload>>32),dy=uint32_t(payload);
    if(dx>=Outfit::body.w||dy>=Outfit::body.h)return false;
    const int x=Outfit::body.x+int(dx),y=Outfit::body.y+int(dy);
    const auto list=outfit(j);
    if(!list.size)return false;
    const int first=list.first_alternative(slot),n=list.count-first;
    if(comparing){
        if(Outfit::back.contains(x,y)){
            comparing=false;
            return true;
        }
        const int step=Outfit::previous.contains(x,y)?-1:Outfit::next.contains(x,y)?1:0;
        if(!step||n<2||list.focus<first)return false;
        selection[1]=list.choices[first+(list.focus-first+step+n)%n];
        return true;
    }
    if(Outfit::compare.contains(x,y)&&n>0){
        comparing=true;
        wearer=list.wearer;
        selection[1]=list.choices[std::max(first,list.focus)];
        return true;
    }
    for(int i=0;i<list.size;++i)if(list.face(i).contains(x,y)){
        wearer=list.people[i];bag_only=false;selection[1]=-1;
        return true;
    }
    for(int i=0;i<2;++i){
        if(Outfit::slot(i).contains(x,y)){
            slot=i;bag_only=false;selection[1]=-1;
            return true;
        }
        if(Outfit::filter(i).contains(x,y)){
            bag_only=i==1;selection[1]=-1;
            return true;
        }
    }
    for(int i=0;i<list.visible();++i)if(Outfit::row(i).contains(x,y)){
        selection[1]=list.choices[list.page()*4+i];
        return true;
    }
    return false;
}

bool Loadout::can_switch(const Journal& j) const {
    const auto& book=j.reports[j.x2];
    return section==2&&j.active()&&book.latest.count&&(book.current.count||report_age>0);
}
bool Loadout::can_recall(const Journal& j,int direction) const {
    const auto& book=j.reports[j.x2];
    return section==2&&j.active()&&(direction==-1||direction==1)&&
           (!book.current.count||latest)&&book.past(report_age+direction);
}
const BattleReport* Loadout::report(const Journal& j) const {
    if(section!=2||!j.active())return nullptr;
    const auto& book=j.reports[j.x2];
    if(book.current.count&&(!latest||!book.latest.count))return &book.current;
    return book.past(report_age);
}
int Loadout::selected(const Journal& j) const {
    if(section==1)return outfit(j).selected();
    const int count=j.active()?entries(j.frame,section):-1;
    return count>0?std::clamp(selection[section],0,count-1):-1;
}
int Loadout::pages(const Journal& j) const {
    if(modal())return 1;
    if(section==1)return comparing?1:outfit(j).pages();
    if(const auto* fight=report(j))return (fight->count+2)/3;
    const int count=j.active()?entries(j.frame,section):-1;
    return std::max(1,(count+5)/6);
}
int Loadout::page(const Journal& j) const {
    if(modal())return 0;
    if(section==1)return comparing?0:outfit(j).page();
    if(section==2)return std::clamp(report_page,0,pages(j)-1);
    return std::max(0,selected(j))/6;
}
int Loadout::rows(const Journal& j) const {
    if(modal()||!j.active()||section!=0)return 0;
    return std::clamp(entries(j.frame,section)-page(j)*6,0,6);
}
bool Loadout::act(const Journal& j,const char* what,int v) {
    if(!what)return false;
    if(!std::strcmp(what,"kit"))return kit(j,v);
    if(modal())return false;
    if(!std::strcmp(what,"loadout") && v>=0 && v<=2){
        comparing=false;
        section=v;
        return true;
    }
    if(!std::strcmp(what,"fight") && (v==0||v==1) && can_switch(j)){
        if(v==0&&!j.reports[j.x2].current.count)return false;
        latest=v==1;
        report_age=0;
        report_page=0;
        return true;
    }
    if(!std::strcmp(what,"recall") && can_recall(j,v)){
        report_age+=v;
        report_page=0;
        return true;
    }
    if(!std::strcmp(what,"turn") && (v==-1||v==1) && pages(j)>1){
        const int next=(page(j)+v+pages(j))%pages(j);
        if(section==2)report_page=next;
        else if(section==1)selection[1]=outfit(j).choices[next*4];
        else selection[0]=next*6;
        return true;
    }
    if(!std::strcmp(what,"gear_row") && v>=0 && v<rows(j)){
        selection[section]=page(j)*6+v;
        return true;
    }
    return false;
}

void observe_loadout(Journal& j,const Frame& f,bool gap) {
    auto& cursor=j.loadout;
    const auto& before=j.frame;
    cursor.observe_command(before,f,gap);
    if(before.game!=f.game&&before.game!=Game::Unknown)
        j.reports[before.game==Game::X2]={};
    if(j.reports[f.game==Game::X2].observe(before,f,gap)){
        cursor.report_page=0;
        cursor.report_age=0;
        cursor.latest=false;
    }

    const bool same=before.game==f.game && f.game==(j.x2?Game::X2:Game::X) &&
                    f.count>0 && f.count<=10 && f.play_seconds>=before.play_seconds;
    if(cursor.preferred>=0){
        const auto* prior=actor(before,cursor.preferred);
        cursor.preferred=-1;
        if(same&&!gap&&prior)for(int i=0;i<f.count;++i){
            if(!same_actor(prior,actor(f,i),false))continue;
            if(cursor.preferred>=0){cursor.preferred=-1;break;}
            cursor.preferred=i;
        }
    }
    if(!same){
        cursor.wearer=-1;cursor.slot=0;cursor.bag_only=false;
    }else if(cursor.wearer>=0||cursor.section==1){
        // Follow the character across a formation change. A replacement in
        // the same position never inherits another member's selection.
        int old=cursor.wearer;
        if(old<0)for(int i=0;i<before.count;++i)
            if(eligible(before,i)){old=i;break;}
        const auto* prior=actor(before,old);
        cursor.wearer=-1;
        if(prior)for(int i=0;i<f.count;++i){
            if(same_actor(prior,actor(f,i),false)&&(!f.loadout.gear_known||eligible(f,i))){
                cursor.wearer=i;break;
            }
        }
        if(prior&&cursor.wearer<0){
            cursor.slot=0;cursor.bag_only=false;cursor.selection[1]=-1;
        }
    }
    for(int section=0;section<2;section++){
        auto& pos=cursor.selection[section];
        const int n=entries(f,section);
        if(!same||!n){pos=section?-1:0;continue;}
        // The runtime stops reading both lists while showing a report.
        // Keep the page index, but never keep displaying old gear.
        if(n<0||pos<0)continue;
        if(pos>=0&&pos<entries(before,section)){
            if(pos<n&&same_entry(before,f,section,pos,pos))continue;
            int replacement=section?-1:std::min(pos,n-1);
            for(int k=0;k<n;++k)
                if(same_entry(before,f,section,pos,k)){replacement=k;break;}
            pos=replacement;
            continue;
        }
        pos=std::clamp(pos,0,n-1);
    }
    if(cursor.comparing){
        // Never silently substitute a different item after a missing read,
        // an equipment change in the game, or a change of wearer.
        const int i=cursor.selection[1];
        if(gap||!same||!eligible(f,cursor.wearer)||i<0||i>=entries(f,1)){
            cursor.comparing=false;
        }else{
            const auto& g=f.loadout.gear[i];
            const bool worn_elsewhere=j.x2&&!cursor.bag_only&&eligible(f,g.wearer)&&
                                      g.slot<2&&(g.wearer!=cursor.wearer||g.slot!=cursor.slot);
            if(!g.quantity||(g.wearer!=-1&&!worn_elsewhere)||(!j.x2&&g.owner!=cursor.wearer))
                cursor.comparing=false;
        }
    }
}

bool loadout_changed(const Journal& a,const Journal& b) {
    const auto& left=a.loadout;
    const auto& right=b.loadout;
    const int section=left.section;
    if(section!=right.section||a.x2!=b.x2||a.frame.game!=b.frame.game||
       a.active()!=b.active()||left.page(a)!=right.page(b))return true;
    if(left.stage!=right.stage||left.notice!=right.notice||left.source!=right.source||
       left.paused!=right.paused||left.armed!=right.armed||left.request.member!=right.request.member||
       left.allies!=right.allies||left.practice!=right.practice||left.rehearsal!=right.rehearsal||
       left.controls!=right.controls)return true;
    if(!a.active())return false;
    if(left.modal())return false;
    if(section!=2){
        const auto* l=left.reason(a);
        const auto* r=right.reason(b);
        if(l!=r&&(!l||!r||std::strcmp(l,r)))return true;
    }
    if(section==2){
        const auto* x=left.report(a);
        const auto* y=right.report(b);
        if(!x||!y)return x!=y;
        if(left.report_age!=right.report_age||x->revision!=y->revision ||
           a.reports[a.x2].completed()!=b.reports[b.x2].completed() ||
           left.can_switch(a)!=right.can_switch(b) ||
           (x==&a.reports[a.x2].current)!=(y==&b.reports[b.x2].current))return true;
        const int first=left.page(a)*3;
        for(int i=first;i<std::min(x->count,first+3);++i)
            if(bool(x->members[i].portrait(a.frame))!=bool(y->members[i].portrait(b.frame)))return true;
        return false;
    }
    const auto& x=a.frame.loadout;
    const auto& y=b.frame.loadout;
    if(entries(a.frame,section)!=entries(b.frame,section))return true;
    if(section==1){
        const auto u=left.outfit(a),v=right.outfit(b);
        if(left.comparing!=right.comparing||left.slot!=right.slot||left.bag_only!=right.bag_only||
           u.size!=v.size||u.wearer!=v.wearer||u.focus!=v.focus||u.count!=v.count)return true;
        if(left.comparing&&a.x2&&(copies(x,u.selected())!=copies(y,v.selected())||
                                 copies(x,u.worn[left.slot])!=copies(y,v.worn[right.slot])))return true;
        for(int i=0;i<u.size;++i){
            const auto& m=a.frame.party[u.people[i]];
            const auto& n=b.frame.party[v.people[i]];
            if(u.people[i]!=v.people[i]||!same_actor(&m,&n,a.x2)||m.active!=n.active)return true;
            if(u.people[i]==u.wearer&&(m.hp!=n.hp||m.max_hp!=n.max_hp||
                                      m.mp!=n.mp||m.max_mp!=n.max_mp))return true;
        }
        for(int i=0;i<2;++i)
            if(u.worn[i]!=v.worn[i]||(u.worn[i]>=0&&!(x.gear[u.worn[i]]==y.gear[v.worn[i]])))return true;
        for(int i=u.page()*4;i<u.page()*4+u.visible();++i)
            if(!(x.gear[u.choices[i]]==y.gear[v.choices[i]]))return true;
        return false;
    }
    if(left.selected(a)!=right.selected(b))return true;
    const int first=left.page(a)*6;
    for(int i=first;i<first+left.rows(a);++i)
        if(!(x.items[i]==y.items[i]))return true;
    return false;
}

namespace {
string trim(const Face& face,const string& text,int width) {
    if(Canvas::width(face,text)<=width)return text;
    const int room=width-Canvas::width(face,"...");
    size_t end=0;
    while(end<text.size()&&Canvas::width(face,text.substr(0,end+1))<=room)++end;
    return text.substr(0,end)+"...";
}

// Use the same wrapping rules in the inventory and confirmation windows.
// Measure the loaded lettering as well as the fallback.
template<class Draw>
void describe(icons::Typeface& font,const EdenDsmodHostApi* host,bool x2,const Face& face,
              string text,int width,int limit,Draw draw){
    if(text.empty())text="No description available.";
    const int cap=(face.size*71+50)/100;
    std::array<string,4> lines;
    limit=std::min(limit,int(lines.size()));
    int n=0;
    while(!text.empty()&&n<limit){
        size_t end=text.size();
        while(n+1<limit&&end){
            const string part=text.substr(0,end);
            if(Canvas::width(face,part)<=width&&font.measure(host,x2,part,cap)<=width)break;
            const auto space=text.rfind(' ',end-1);
            if(space==string::npos||!space)break;
            end=space;
        }
        lines[n++]=trim(face,text.substr(0,end),width);
        text.erase(0,end+1);
    }
    for(int i=0;i<n;++i)draw(lines[i],i,n);
}

const char* operation_name(const bag::Snapshot& pack,const bag::Request& r){
    if(r.op==bag::Operation::Use)return "Use";
    if(r.op==bag::Operation::Remove)return "Remove";
    if(pack.gear[r.index].wearer<0)return "Equip";
    return r.previous<0?"Move":"Swap";
}

const char* category(bag::Kind kind) {
    switch(kind){
        case bag::Kind::Weapon:return "Weapon";
        case bag::Kind::Armor:return "Armor";
        case bag::Kind::Accessory:return "Accessory";
    }
    return "Equipment";
}

void symbol(Canvas& c,int x,int y,bag::Kind kind,Color color) {
    if(kind==bag::Kind::Weapon)emblem(c,x,y,27,3,color);
    else if(kind==bag::Kind::Accessory)emblem(c,x,y,27,7,color);
    else {
        for(int side:{-1,1}){
            c.line(x,y-20,x+side*18,y-14,3.1f,color);
            c.curve({float(x+side*18),float(y-14)},{float(x+side*18),float(y+10)},
                    {float(x+side*15),float(y+14)},{float(x),float(y+22)},3.1f,color);
        }
        c.gem(x,y-1,5,11,color);
    }
}

} // namespace

// A small inventory symbol sits on the same baseline for both games. The
// recovery items share their first sixteen IDs. Grid spheres belong to X.
void item_symbol(Canvas& c,const Palette& p,int x,int y,const bag::Item& item) {
    const int index=int(item.id)-0x2000;
    if(index==6||index==7){
        const Color color=index==6?0xffc871:0xff9965;
        c.curve({x-16.f,y+23.f},{x-7.f,y+6.f},{x+9.f,y+1.f},{x+15.f,y-22.f},3,ink);
        for(int i=0;i<8;++i){
            const float u=x-10+i*3, v=y+13-i*4;
            c.line(u,v,u-7,v-14+i,4,color);
            c.line(u,v,u+11-i,v-1-i,4,color);
        }
        c.line(x-16,y+23,x+13,y-20,2.5f,white);
    }else if(index>=0&&index<16){
        const Color color=index<4?0x5799f7:index<6?0x84df9c:index<10?0xffc064:0x97cbe6;
        c.disc(x,y+6,18,ink);
        c.fill(x-9,y-20,18,18,ink);
        c.grad(x-6,y-15,12,12,pale,color);
        c.disc(x,y+6,15,blend(color,ink,64));
        c.disc(x,y+3,13,color,223,true);
        c.arc(x,y+6,15,15,187,350,1.8f,white,185);
        c.disc(x-6,y+1,4,white,212);
        c.fill(x-12,y-22,24,9,ink);
        c.grad(x-10,y-21,20,6,0xffdfa1,0x9f6533);
    }else if(!p.sequel&&index>=70&&index<100){
        constexpr Color sphere[]={0xef715e,0xb799ee,0x8ddd91,0x78aafa};
        orb(c,x,y,18,index<74?sphere[index-70]:0xffd694);
    }else emblem(c,x,y,22,2,p.mist);
}

namespace {
void quantity_badge(Canvas& c,int x,int y,bool selected) {
    c.disc(x+1,y+3,34,ink,174);
    c.disc(x,y,33,0x100f1c);
    c.disc(x,y,31,0x252439);
    c.disc(x,y-11,25,pale,47,true);
    c.ring(x,y,31,2,selected?gold:pale,165);
    c.arc(x,y,29,29,204,334,1,white,93);
}

void field(Canvas& c,const Palette& p,bool x2,int y,int height) {
    if(x2)window(c,p,43,y,1154,height);
    else{
        c.grad(43,y,1154,height,0x383c63,0x222541,199,216);
        c.hgrad(43,y,411,height,0x191b3c,0x252747,169,0);
        c.hgrad(43,y,1154,1,0xdfe5fa,0xafb8e1,176,83);
        c.fill(43,y+height-1,1154,1,0x0c102a,166);
    }
}
} // namespace

// Keep the proposed action visible until a new sample confirms it. The
// preview uses the same panels and readback, with no host input controls.
void View::loadout_command(const Journal& j,const Host* host){
    using Stage=Loadout::Stage;
    using Notice=Loadout::Notice;
    const auto& d=j.loadout;
    const auto& r=d.request;
    if(!d.source)return;
    const auto& f=*d.source;
    const auto& pack=f.loadout;
    const bool demo=d.practice||d.rehearsal;
    const bool item=r.op==bag::Operation::Use;
    const bool remove=r.op==bag::Operation::Remove;
    const bool transfer=!item&&!remove&&pack.gear[r.index].wearer>=0;
    const bool group=item&&bag::party_item(r.id);
    const bool x2=j.x2;
    const bool target=d.stage==Stage::Target,review=d.stage==Stage::Review;
    const bool done=d.stage==Stage::Done,applied=d.notice==Notice::Applied;
    constexpr Color green=0x97ffda,red=0xffa896;
    auto gear=[&](int i){
        if(i<0)return string("Empty");
        auto title=gear_names.name(host,f.game,pack.gear[i]);
        return title.empty()?string(category(pack.gear[i].kind))+" "+to_string(i+1):title;
    };
    const auto title=item?bag::name(f.game,pack.items[r.index]):gear(r.index);
    const auto actor=[&](int who){return who>=0&&who<f.count&&f.party[who].name?
        string(f.party[who].name):string("Party");};
    const auto subject=group?string("Party"):actor(r.member);
    const auto* operation=operation_name(pack,r);
    const auto area=item?string("Items"):x2?"Accessory "+to_string(r.slot+1):r.slot?"Armor":"Weapon";
    auto surface=[&](int x,int y,int w,int h,bool lit=false){
        if(x2)window(c,p,x,y,w,h);
        else{
            c.grad(x,y,w,h,lit?0x464c81:0x363962,lit?0x23294c:0x141633,221,231);
            c.hgrad(x,y,w,2,p.mist,p.edge,201,59);
            c.fill(x,y+h-2,w,2,ink,165);
        }
        if(lit){
            c.hgrad(x+1,y+2,w/2,h-4,p.hot,p.bloom,52,0);
            c.fill(x+1,y+2,4,h-4,gold,217);
        }
    };
    auto control=[&](int i,const string& label_text,bool active){
        const auto b=Loadout::control(i);
        // The runtime draws the actual controller focus, initially on Back.
        // A fixed pointer here would falsely suggest that A confirms.
        const bool mark=active&&!j.controller;
        if(x2)block(host,b.x,b.y,b.w,b.h,mark);
        else panel(c,p,b.x,b.y,b.w,b.h,mark);
        if(mark)pointer(x2,host,b.x+31,b.y+b.h/2,1,true);
        label(host,strong36,b.x+b.w/2+(mark?15:0),b.y+b.h/2+12,label_text,
              b.w-(mark?64:27),active?gold:white,Center);
    };
    auto wordwrap=[&](const string& text,int x,int y,int width,int lines){
        describe(font,host,x2,body31,text,width,lines,[&](const string& part,int row,int){
            label(host,body31,x,y+row*42,part,width,p.mist);
        });
    };
    auto icon=[&](int i,int x,int y,int size){
        if(item){
            if(!item_icon(c,menu,host,x2,r.id,x,y,size))item_symbol(c,p,x,y,pack.items[r.index]);
        }else if(i>=0){
            const auto& g=pack.gear[i];
            if(!equipment_icon(c,menu,host,x2,g.kind==bag::Kind::Armor,f.party[r.member].name,x,y,size))
                symbol(c,x,y,g.kind,gold);
        }
    };

    field(c,p,x2,157,87);
    const auto action=target?"Select an ally":review?"Confirm":done?"Result":
        d.buttons_open()?(d.rehearsal?"Sample controls":"Game controls"):"Waiting";
    label(host,strong32,73,213,area,254,gold);
    c.fill(343,176,1,48,p.edge,119);
    label(host,strong36,377,214,action,442,white);
    label(host,strong29,1165,212,d.rehearsal?"Rehearsal":d.practice?"Practice":"In game",298,p.mist,Right);
    field(c,p,x2,805,136);

    if(done){
        surface(43,253,1154,540);
        const auto color=applied?green:red;
        const char* status=applied?(item?"Item used":remove?"Accessory removed":!transfer?"Equipped":
            r.previous<0?"Accessory moved":"Accessories swapped"):d.notice==Notice::TimedOut?
            "Time expired":d.notice==Notice::Rejected?"Action unavailable":"Party or inventory changed";
        label(host,display47,620,354,status,1046,color,Center);
        rail(c,p,133,393,974);
        icon(r.index,182,476,68);
        label(host,strong46,256,491,title,574,gold);
        label(host,strong40,1090,491,subject,244,white,Right);
        if(applied&&item){
            const auto& stack=pack.items[r.index];
            const string readout=d.revived?to_string(d.revived)+(d.revived==1?" ally revived":" allies revived"):
                (d.hp_gain?"+"+to_string(d.hp_gain)+" HP":"")+
                (d.hp_gain&&d.mp_gain?string("     "):string())+(d.mp_gain?"+"+to_string(d.mp_gain)+" MP":"");
            label(host,strong40,620,613,readout,930,green,Center);
            label(host,body34,620,699,"In bag    "+to_string(stack.quantity)+"    to    "+to_string(stack.quantity-1),
                  956,p.mist,Center);
        }else if(applied){
            label(host,strong36,620,618,area+"     /     "+(remove?"Empty":title),960,white,Center);
            const auto& piece=pack.gear[r.index];
            const string note=remove?"Returned to the bag.":transfer?
                actor(piece.wearer)+"    /    Slot "+to_string(piece.slot+1)+"    /    "+gear(r.previous):
                r.previous<0?"Filled an empty slot.":"Replaced    "+gear(r.previous);
            label(host,body31,620,688,note,965,p.mist,Center);
        }else{
            label(host,strong36,620,615,"No change verified.",1026,white,Center);
            label(host,body31,620,681,demo?"Review your selection before trying again.":
                  "Check the game before trying again.",972,p.mist,Center);
        }
        label(host,strong32,81,883,demo?"Sample party":applied?"Verified from the current game.":"Game controls closed.",
              802,p.mist);
        control(2,"Done",true);
        return;
    }

    if(d.pending()||d.stage==Stage::Ready||d.stage==Stage::Sending){
        if(d.buttons_open()){
            surface(43,253,571,540);surface(626,253,571,540);
            for(int i=8;i<=15;++i){
                const auto b=Loadout::control(i);
                const int x=b.x+b.w/2,y=b.y+b.h/2;
                if(x2)block(host,b.x,b.y,b.w,b.h);
                else panel(c,p,b.x,b.y,b.w,b.h);
                const auto key=i>=12?PadIcon(i-12):PadIcon(int(PadIcon::Up)+i-8);
                pad_icon(c,menu,host,x2,key,x,y,i>=12?80:62);
            }
            icon(r.index,327,525,62);
            const auto* m=r.member>=0?&f.party[r.member]:nullptr;
            if(!m||!m->name||(x2&&!m->status)||
               !portraits.draw(host,x2,m->name,c.pixels.data(),W,H,911,525,55,m->status,icons::PortraitShape::Full))
                label(host,strong26,911,534,subject,136,p.mist,Center);
        }else{
            surface(43,253,1154,540);
            icon(r.index,620,376,74);
            label(host,strong46,620,489,title,1027,gold,Center);
            label(host,strong40,620,565,subject,1027,white,Center);
            label(host,body34,620,685,d.manual()&&!demo?"Complete your selection on the upper screen.":
                  "Checking the party and inventory...",1080,p.mist,Center);
        }
        label(host,strong36,78,860,area+"     /     "+title+"     /     "+subject,846,gold);
        label(host,body28,78,911,!d.buttons_open()?"Waiting for a matching change.":d.rehearsal?
              "Simulated inputs only. No game connected.":"Watch the upper screen. Each tap sends one input.",848,p.mist);
        control(2,"Stop",false);
        return;
    }

    if(item){
        const auto& stack=pack.items[r.index];
        const bool pager=target&&f.count>3;
        surface(43,253,415,pager?418:540);
        icon(r.index,111,329,62);
        label(host,strong40,167,342,title,268,gold);
        rail(c,p,63,395,375);
        wordwrap(gear_names.detail(host,f.game,stack),74,454,356,3);
        const int base=pager?621:667;
        label(host,strong29,74,base,"In bag",136,p.mist);
        label(host,strong36,425,base,to_string(stack.quantity),145,white,Right);
        if(pager){
            control(6,"Previous",false);control(7,"Next",false);
        }else{
            label(host,strong29,74,base+63,"After use",170,p.mist);
            label(host,strong36,425,base+63,to_string(stack.quantity-1),145,gold,Right);
        }
        auto ally=[&](int index,int row){
            auto b=Loadout::control(row+3);
            auto& m=f.party[index];
            const auto* error=bag::target_error(f,r.id,index);
            const bool on=!error&&((review&&(group||index==r.member))||(target&&index==d.preferred));
            surface(b.x,b.y,b.w,b.h,on);
            c.hgrad(b.x+4,b.y+2,236,b.h-4,x2?gold:0x91d4f8,p.bloom,97,0);
            row_portrait(m,b.x+5,b.y+b.h-3,86,host);
            if(on)pointer(x2,host,b.x+22,b.y+92,1,true);
            const int x=b.x+193;
            const auto tag=error?error:!m.hp?"KO":!m.active?"Reserve":x2&&m.status?m.status:"Front line";
            label(host,strong40,x,b.y+44,actor(index),229,on?gold:white);
            if(!error&&x2&&m.hp&&m.status&&m.active)job_icon(c,menu,host,m.status,929,b.y+31,40);
            label(host,strong29,1169,b.y+41,tag,211,error?p.edge:p.mist,Right);
            for(int k=0;k<2;++k){
                const int base=b.y+92+51*k;
                const auto value=k?m.mp:m.hp,cap=k?m.max_mp:m.max_hp;
                const auto color=x2?(k?green:gold):(k?0xdabfff:green);
                if(!menu_labels::stats[x2][k].draw(c,menu,host,x,base-22,26))
                    label(host,strong29,x,base,k?"MP":"HP",63,color);
                auto number=[&](uint32_t n,int right){
                    const int h=x2?26:30;
                    if(!digits(c,menu,host,x2,n,right,base+2,h))
                        label(host,strong29,right,base,to_string(n),152,white,Right);
                };
                number(value,985);number(cap,1168);
                c.line(1006,base+2,1017,base-22,2,p.mist);
                bar(c,x+2,base+9,493,8,cap?float(value)/cap:0,color);
            }
            if(error)c.fill(b.x,b.y,b.w,b.h,ink,60);
        };
        if(group&&f.count>3){
            // Show the same health information for all reserves at once.
            // The whole party is one target, with no second selection.
            const int h=540/f.count;
            for(int i=0;i<f.count;++i){
                const auto& m=f.party[i];
                const int y=253+i*h,mid=y+h/2;
                const auto* error=bag::target_error(f,r.id,i);
                surface(480,y,717,h-3,!error);
                row_portrait(m,492,y+h-5,(h-9)/2,host);
                label(host,strong32,634,mid+10,actor(i),184,error?p.edge:gold);
                if(error){
                    label(host,body28,1165,mid+10,error,328,p.edge,Right);
                    c.fill(480,y,717,h-3,ink,60);
                    continue;
                }
                const auto stat=[&](int x,const char* key,uint32_t value,uint32_t cap,Color color){
                    label(host,strong26,x,mid+4,key,48,color);
                    label(host,strong26,x+144,mid+4,to_string(value),92,white,Right);
                    bar(c,x,mid+13,144,7,cap?float(value)/cap:0,color);
                };
                stat(835,"HP",m.hp,m.max_hp,x2?gold:green);
                stat(1019,"MP",m.mp,m.max_mp,x2?green:0xdabfff);
            }
        }else{
            const int offset=3*d.allies;
            const int n=std::min(3,f.count-offset);
            for(int i=0;i<n;++i)ally(offset+i,i);
        }
    }else{
        const auto& chosen=pack.gear[r.index];
        const auto* current=r.previous<0?nullptr:&pack.gear[r.previous];
        surface(43,253,1154,142);
        row_portrait(f.party[r.member],55,393,68,host);
        label(host,strong40,220,319,subject,381,gold);
        label(host,body31,220,365,area,381,p.mist);
        label(host,strong32,1158,316,transfer?"From "+actor(chosen.wearer)+"    /    Slot "+to_string(chosen.slot+1):
              remove?"Return to bag":"From bag",520,white,Right);
        if(x2&&!remove&&chosen.wearer<0)
            label(host,body28,1158,362,"Available    "+to_string(chosen.quantity),477,p.mist,Right);
        if(!x2)label(host,body28,1158,365,"Check HP and MP after changing gear.",534,p.mist,Right);
        const bag::Gear empty{};
        const AbilityPair changes(current,remove?empty:chosen);
        for(int side=0;side<2;++side){
            const int x=43+584*side;
            const int index=side?(remove?-1:r.index):r.previous;
            surface(x,405,570,388,side);
            label(host,strong29,x+33,458,side?"After":"Now",414,side?gold:p.mist);
            icon(index,x+59,517,50);
            label(host,strong36,x+109,530,gear(index),437,white);
            rail(c,p,x+23,569,521);
            if(index<0){
                if(x2&&remove){
                    const int n=copies(pack,r.index)[0];
                    label(host,body31,x+32,637,"Back in the bag",488,p.mist);
                    label(host,strong36,x+32,710,title,308,white);
                    label(host,strong29,x+539,708,to_string(n)+"   to   "+to_string(n+1),186,green,Right);
                }else if(x2){
                    int other=-1;
                    for(int i=0;i<pack.gear_count;++i)
                        if(pack.gear[i].wearer==r.member&&pack.gear[i].slot==1-r.slot)other=i;
                    label(host,body31,x+32,637,"Accessory "+to_string(2-r.slot),488,p.mist);
                    icon(other,x+59,704,48);
                    label(host,strong32,x+109,715,gear(other),426,white);
                }
                continue;
            }
            const auto& g=pack.gear[index];
            if(x2)wordwrap(gear_names.detail(host,f.game,g),x+31,624,509,4);
            else if(!g.slots)label(host,body31,x+32,645,"No ability slots",496,p.mist);
            else for(int k=0;k<g.slots&&k<4;++k){
                const auto id=g.abilities[k];
                const bool different=id&&!changes.shared[side][k];
                const auto tint=different?(side?green:red):p.edge;
                label(host,strong29,x+32,616+k*48,different?(side?"+":"-"):"",40,tint);
                label(host,body31,x+69,616+k*48,id?bag::ability(f.game,id):"Empty slot",471,id?tint:p.edge);
            }
        }
    }
    if(target){
        int valid=0;
        for(int i=0;i<f.count;++i)if(!bag::target_error(f,r.id,i))++valid;
        label(host,strong36,80,885,to_string(valid)+(valid==1?" eligible ally":" eligible allies"),476,gold);
        label(host,body31,903,883,"Party    "+to_string(d.allies+1)+" / "+to_string((f.count+2)/3),284,p.mist,Right);
    }else if(review){
        control(1,d.practice?operation:d.controls?"Controls":"Track",true);
        label(host,strong32,355,858,string(operation)+"     /     "+subject,565,gold);
        label(host,body28,355,909,d.rehearsal?"Try the pad with the sample party.":
              d.practice?"Apply to this sample party.":d.controls?
              "Use the pad to finish on the upper screen.":"Finish on the upper screen.",570,p.mist);
    }
    control(2,"Back",false);
}

void View::loadout(const Journal& j,const Host* host) {
    if(j.loadout.modal()){loadout_command(j,host);return;}
    const auto& cursor=j.loadout;
    const int section=cursor.section;
    const auto& f=j.frame;
    const auto& pack=f.loadout;
    const int total=j.active()?entries(f,section):-1;
    constexpr const char* tabs[]={"Items","Equipment","Battle report"};
    for(int i=0;i<3;i++){
        const int x=43+262*i;
        const bool chosen=section==i;
        if(j.x2){
            block(host,x,165,256,72,chosen);
            if(chosen)pointer(true,host,x+25,201,1);
        }
        else {
            if(chosen){
                c.grad(x+2,166,252,70,0x454775,0x5d568a,84,127);
                c.hgrad(x+13,233,115,3,p.edge,gold,17,235);
                c.hgrad(x+128,233,115,3,gold,p.edge,235,17);
            }
            if(i)c.fill(x-4,175,1,51,p.edge,108);
        }
        // Keep the lettering still while the cursor changes commands.
        label(host,strong32,x+(j.x2?148:128),213,tabs[i],j.x2?188:224,chosen?gold:white,Center);
    }
    if(cursor.pages(j)>1)page_number(j,host);
    else if(section==1&&total>=0)label(host,strong29,1166,213,
              j.x2?"Accessories":cursor.slot?"Armor":"Weapons",295,p.mist,Right);
    else if(total>=0)
        label(host,strong29,1166,213,to_string(total)+(total==1?" entry":" entries"),295,p.mist,Right);
    if(j.active()&&section==2){report(j,host);return;}

    const bool gear=section==1;
    const auto list=cursor.outfit(j);
    if(total<0 || (gear?!list.size:!total)){
        field(c,p,j.x2,261,532);
        const char* title=!j.active()?"Waiting for the party":
            total<0?(gear?"Equipment unavailable":"Items unavailable"):
                    (gear?"No equipment to inspect":"No items");
        const char* note=!j.active()?(section==2?"Reports begin with the first battle.":
            j.x2?"Start or load a game to inspect the party.":nullptr):
            total<0?"This list will appear when the game provides a complete reading.":
            gear?"Select a party member when their slots appear.":"Items will appear here as you collect them.";
        label(host,display47,620,note?510:546,title,1062,white,Center);
        if(note)label(host,body31,620,580,note,1062,p.mist,Center);
        return;
    }

    const int selected=gear?list.selected():cursor.selected(j);
    auto highlight=[&](Outfit::Box b){
        if(j.x2){block(host,b.x,b.y,b.w,b.h-4,true);return;}
        if(overlay(menu,host,c.pixels.data(),W,H,{b.x,b.y+2,b.w,b.h-6},Overlay::Stat))return;
        c.hgrad(b.x,b.y+2,b.w,b.h-6,0x453985,p.dusk,177,71);
        c.grad(b.x,b.y+2,b.w,39,p.edge,p.edge,69,0);
        for(int y:{b.y+1,b.y+b.h-4})c.hgrad(b.x,y,b.w,1,gold,p.mist,231,53);
    };
    auto gear_name=[&](int i){
        if(i<0)return string("Empty");
        const auto& g=pack.gear[i];
        auto name=gear_names.name(host,f.game,g);
        return name.empty()?string(category(g.kind))+" "+to_string(i+1):name;
    };
    auto item_name=[&](int i){
        auto name=bag::name(f.game,pack.items[i]);
        return name.empty()?"Item "+to_string(i+1):name;
    };
    auto description=[&](const Face& face,const string& text,int x,int y,int width,int limit,bool centered){
        describe(font,host,j.x2,face,text,width,limit,[&](const string& line,int i,int n){
            label(host,face,x,y+36*i-(centered?(n-1)*18:0),line,width,white);
        });
    };
    auto action=[&]{
        // Single-item use always opens target selection first. The confirm
        // button is on the opposite edge, clear of the original tap.
        const auto* unavailable=cursor.reason(j);
        const auto b=Loadout::control(0);
        const int middle=b.x+b.w/2,base=b.y+b.h/2;
        if(unavailable){
            c.fill(b.x+8,b.y+20,1,b.h-40,p.edge,122);
            label(host,strong29,middle,base+10,unavailable,254,p.mist,Center);
            return;
        }
        const auto req=cursor.choice(j);
        if(j.x2)block(host,b.x,b.y,b.w,b.h,true);
        else panel(c,p,b.x,b.y,b.w,b.h,true);
        pointer(j.x2,host,b.x+40,base,1,true);
        label(host,strong40,middle+20,base+14,operation_name(pack,req),b.w-96,gold,Center);
    };
    if(gear){
        const auto& person=f.party[list.wearer];
        auto portrait=[&](const Member& member,int x,int y,int radius,bool chosen){
            const bool known=!j.x2||(member.status&&*member.status&&std::strcmp(member.status,"KO")&&
                                      member.level>=1&&member.level<=99);
            if(!known||!portraits.draw(host,j.x2,member.name,c.pixels.data(),W,H,x,y,radius,
                                       member.status,icons::PortraitShape::Full)){
                c.hgrad(x-radius,y-radius,2*radius,2*radius,chosen?gold:p.edge,p.bloom,51,0);
                label(host,radius>40?strong46:strong29,x,y+(radius>40?16:10),
                      string(1,*member.name),radius*2,white,Center);
            }
        };

        const int first=list.first_alternative(cursor.slot);
        const int alternatives=list.count-first;
        if(cursor.comparing&&list.focus>=first){
            const int worn=list.worn[cursor.slot];
            const auto* current=worn>=0?&pack.gear[worn]:nullptr;
            const auto& candidate=pack.gear[selected];
            const AbilityPair pair(current,candidate);
            const string slot_name=j.x2?"Accessory "+to_string(cursor.slot+1):category(candidate.kind);

            field(c,p,j.x2,253,94);
            highlight(Outfit::back);
            pointer(j.x2,host,84,300,-1);
            label(host,strong32,207,311,"Gear list",169,gold,Center);
            label(host,strong32,590,311,"Compare   /   "+slot_name,534,white,Center);
            if(alternatives>1){
                for(auto b:{Outfit::previous,Outfit::next}){
                    const int mid=b.x+b.w/2;
                    const int dir=mid<1000?-1:1;
                    c.disc(mid,300,37,p.abyss,146,true);
                    c.arc(mid,300,27,27,dir<0?98:-82,dir<0?262:82,1.6f,p.edge,144);
                    pointer(j.x2,host,mid,300,dir);
                }
                label(host,strong29,1037,310,to_string(list.focus-first+1)+" / "+to_string(alternatives),
                      128,white,Center);
            }
            // The equipment and candidate headings, portraits and names
            // stay fixed. Only the difference marks depend on both sides.
            for(int side=0;side<2;++side){
                const int x=43+side*584;
                const auto* piece=side?&candidate:current;
                const auto* wearer=side?actor(f,candidate.wearer):&person;
                const Color accent=side?gold:p.mist;
                if(j.x2)window(c,p,x,359,570,438);
                else{
                    c.grad(x,359,570,438,0x393d63,0x191a39,219,234);
                    c.hgrad(x,359,570,2,p.edge,p.mist,171,109);
                }
                c.hgrad(x+2,361,566,91,j.x2?0x201c18:0x15162a,ink,211,143);
                if(wearer)portrait(*wearer,x+58,407,37,false);
                else if(!equipment_icon(c,menu,host,j.x2,candidate.kind==bag::Kind::Armor,person.name,x+58,407,56))
                    symbol(c,x+58,407,candidate.kind,gold);
                const bool same=j.x2&&side&&current&&current->id==candidate.id;
                const string heading=side?(same?"Candidate   /   Same accessory":"Candidate"):"Equipped";
                label(host,strong26,x+116,396,heading,435,accent);
                const string source=!side?person.name:wearer?
                    string(wearer->name)+"   /   Slot "+to_string(candidate.slot+1):"In bag";
                label(host,strong32,x+116,435,trim(strong32,source,435),435,white);
                const auto name=piece?gear_name(side?selected:worn):"Empty slot";
                c.hgrad(x+2,452,566,77,side?p.bloom:p.dusk,p.field,182,52);
                const auto& name_face=Canvas::width(strong40,name)<=508?strong40:strong32;
                label(host,name_face,x+30,504,trim(name_face,name,508),508,piece?accent:p.edge);
                rail(c,p,x+23,529,524);
                if(!piece)continue;
                if(j.x2){
                    description(body28,gear_names.detail(host,f.game,*piece),x+31,572,502,4,false);
                    // A stack in inventory excludes worn copies. Counting the
                    // two separately avoids inventing an available accessory.
                    const auto counts=copies(pack,side?selected:worn);
                    rail(c,p,x+23,706,524);
                    for(int i=0;i<2;++i){
                        const int left=x+31+i*271;
                        const auto amount=to_string(counts[i]);
                        const auto& face=Canvas::width(strong36,amount)<=94?strong36:strong26;
                        label(host,body28,left,762,i?"Worn":"In bag",128,p.mist);
                        label(host,face,left+224,762,amount,94,counts[i]?white:p.edge,Right);
                    }
                    c.fill(x+285,727,1,47,p.edge,121);
                }else if(!piece->slots||piece->slots>4){
                    label(host,body28,x+285,671,piece->slots?"Slots unavailable":"No ability slots",502,p.edge,Center);
                }else for(int i=0;i<piece->slots;++i){
                    const auto id=piece->abilities[i];
                    const auto text=id?bag::ability(f.game,id):"Empty slot";
                    const int y=582+58*i;
                    const bool different=id&&!pair.shared[side][i];
                    const auto color=different?(side?0x99f9dcu:0xffac9au):id?white:p.edge;
                    if(i)rail(c,p,x+25,y-41,520);
                    if(different)c.hgrad(x+4,y-39,558,55,color,color,44,0);
                    c.ring(x+47,y-10,12,2,color);
                    if(different){
                        c.fill(x+40,y-11,15,3,color);
                        if(side)c.fill(x+46,y-17,3,15,color);
                    }else if(id)c.disc(x+47,y-10,6,color);
                    label(host,body31,x+80,y,trim(body31,text.empty()?"Unknown ability":text,459),459,color);
                }
            }
            field(c,p,j.x2,808,133);
            action();
            if(j.x2){
                // Keep the second slot visible when considering a duplicate
                // from the same wearer's other slot.
                const int other=1-cursor.slot;
                const int companion=list.worn[other];
                const string title=string(person.name)+"   /   Accessory "+to_string(other+1);
                label(host,strong26,76,852,trim(strong26,title,330),330,p.mist);
                const auto other_name=gear_name(companion);
                label(host,strong36,76,906,trim(strong36,other_name,330),330,companion>=0?gold:p.edge);
                if(companion>=0){
                    c.fill(420,832,1,86,p.edge,129);
                    description(body28,gear_names.detail(host,f.game,pack.gear[companion]),442,886,446,3,true);
                }
            }else{
                label(host,strong26,77,856,"Abilities removed",248,p.mist);
                label(host,strong26,362,856,"Abilities added",242,p.mist);
                label(host,strong26,642,856,"Empty slots",240,p.mist);
                label(host,strong36,77,911,to_string(pair.different[0]),260,pair.different[0]?0xffac9a:white);
                label(host,strong36,362,911,to_string(pair.different[1]),232,pair.different[1]?0x99f9dc:white);
                label(host,strong36,642,911,to_string(pair.empty[0])+"   to   "+to_string(pair.empty[1]),232,white);
                for(int x:{338,618})c.fill(x,830,1,89,p.edge,118);
            }
            return;
        }

        // Use the full width for the joined roster. A longer party stacks
        // names beneath the faces so reserves never fall off the right edge.
        field(c,p,j.x2,253,156);
        for(int i=0;i<list.size;++i){
            const auto b=list.face(i);
            const auto& m=f.party[list.people[i]];
            const bool on=list.people[i]==list.wearer;
            if(i&&!j.x2)c.fill(b.x,b.y+14,1,b.h-28,p.edge,108);
            if(j.x2&&!on)block(host,b.x,b.y,b.w,b.h-4);
            if(on){
                highlight(b);
                c.fill(b.x+3,b.y+b.h-5,b.w-6,2,gold);
                c.gem(b.x+b.w/2,b.y+b.h-5,9,5,gold);
            }
            const string role=!m.active?"Reserve":j.x2&&m.status&&*m.status?m.status:"Front line";
            if(b.w>=275){
                const int x=b.x+(b.w>400?b.w/2-120:74);
                portrait(m,x,b.y+76,55,on);
                const int room=b.x+b.w-x-84;
                const auto& face=Canvas::width(strong36,m.name)<=room?strong36:strong29;
                label(host,face,x+73,b.y+71,trim(face,m.name,room),room,on?gold:white);
                const auto& subtitle=Canvas::width(body28,role)<=room?body28:body24;
                const int icon=j.x2&&m.active&&room>=163&&job_icon(c,menu,host,m.status,x+89,b.y+102,34)?43:0;
                label(host,subtitle,x+73+icon,b.y+111,trim(subtitle,role,room-icon),room-icon,p.mist);
            }else {
                const int cx=b.x+b.w/2;
                portrait(m,cx,b.y+51,42,on);
                label(host,strong26,cx,b.y+121,trim(strong26,m.name,b.w-8),b.w-8,on?gold:white,Center);
                label(host,strong23,cx,b.y+146,trim(strong23,role,b.w-8),b.w-8,
                      m.active?p.mist:p.edge,Center);
            }
        }
        for(auto box:{Outfit::Box{43,419,502,378},Outfit::Box{556,419,641,378}}){
            if(j.x2)window(c,p,box.x,box.y,box.w,box.h);
            else {
                c.grad(box.x,box.y,box.w,box.h,0x393d63,0x191a39,206,230);
                c.hgrad(box.x,box.y,box.w,1,p.edge,p.mist,171,109);
                c.fill(box.x,box.y+box.h-1,box.w,1,ink,188);
            }
            c.fill(box.x+2,box.y+2,box.w-4,53,ink,126);
        }
        label(host,strong29,67,457,"Equipped",184,gold);
        label(host,strong29,523,457,trim(strong29,person.name,252),252,white,Right);
        for(int i=0;i<2;++i){
            const auto b=Outfit::slot(i);
            const bool on=i==cursor.slot;
            const auto kind=j.x2?bag::Kind::Accessory:i?bag::Kind::Armor:bag::Kind::Weapon;
            const string title=j.x2?"Accessory "+to_string(i+1):category(kind);
            const int index=list.worn[i];
            const auto name=gear_name(index);
            if(i&&!j.x2)rail(c,p,b.x+7,b.y,b.w-14);
            if(j.x2&&!on)block(host,b.x,b.y,b.w,b.h-4);
            if(on){highlight(b);pointer(j.x2,host,b.x+2,b.y+b.h/2,1);}
            if(!equipment_icon(c,menu,host,j.x2,kind==bag::Kind::Armor,person.name,b.x+60,b.y+65,59))
                symbol(c,b.x+60,b.y+65,kind,on?gold:p.edge);
            label(host,strong23,145,b.y+33,title,366,on?gold:p.mist);
            const auto& face=Canvas::width(strong32,name)<=380?strong32:strong26;
            label(host,face,145,b.y+74,trim(face,name,380),380,index<0?p.edge:white);
            if(index<0)continue;
            const auto& worn=pack.gear[index];
            if(j.x2){
                const auto text=gear_names.detail(host,f.game,worn);
                label(host,body24,145,b.y+109,trim(body24,text,376),376,p.mist);
            }else if(worn.slots<=4){
                for(int k=0;k<worn.slots;++k){
                    const int x=156+k*30;
                    c.ring(x,b.y+100,9,2,worn.abilities[k]?gold:p.edge);
                    if(worn.abilities[k])c.disc(x,b.y+100,5,gold);
                }
                if(!worn.slots)label(host,body24,145,b.y+109,"No ability slots",376,p.edge);
            }
        }
        rail(c,p,52,735,484);
        auto stat=[](uint32_t n,uint32_t cap){
            return cap&&n<=cap?to_string(n)+" / "+to_string(cap):"--";
        };
        for(int i=0;i<2;++i){
            const int x=i?310:61;
            if(!menu_labels::stats[j.x2][i].draw(c,menu,host,x,756,23))
                label(host,strong26,x,776,i?"MP":"HP",47,i?0xe4c1ff:0x99f9dc);
            const auto text=i?stat(person.mp,person.max_mp):stat(person.hp,person.max_hp);
            label(host,body24,i?525:283,776,trim(body24,text,166),166,white,Right);
        }
        c.fill(298,749,1,34,p.edge,128);

        if(alternatives){
            highlight(Outfit::compare);
            label(host,strong29,580,457,"Compare",234,gold);
            arrow(c,839,446,1,10,gold);
        }else label(host,strong29,580,457,j.x2?"Accessories":cursor.slot?"Armor":"Weapons",284,gold);
        for(int i=0;i<2;++i){
            const auto b=Outfit::filter(i);
            const bool on=bool(i)==cursor.bag_only;
            c.fill(b.x,b.y+6,1,b.h-12,p.edge,108);
            if(j.x2)block(host,b.x,b.y,b.w,b.h-4,on);
            else if(on){
                c.grad(b.x+1,b.y+1,b.w-2,b.h-2,p.dusk,p.bloom,135,225);
                c.fill(b.x+3,b.y+b.h-3,b.w-6,2,gold);
            }
            label(host,strong26,b.x+b.w/2,456,i?"In bag":"Owned",b.w-12,on?gold:p.mist,Center);
        }
        if(!list.count){
            label(host,strong32,877,625,cursor.bag_only?"No spare pieces":"No matching pieces",578,white,Center);
            label(host,body28,877,671,cursor.bag_only?"Select Owned to see worn gear.":"This slot is empty.",
                  578,p.mist,Center);
        }
        for(int i=0;i<list.visible();++i){
            const auto b=Outfit::row(i);
            const int index=list.choices[4*list.page()+i];
            const auto& g=pack.gear[index];
            const int cy=b.y+b.h/2;
            const bool focused=index==selected;
            if(j.x2&&!focused)block(host,b.x,b.y,b.w,b.h-4);
            else if(i&&!j.x2)rail(c,p,b.x+8,b.y,b.w-16);
            if(focused){highlight(b);pointer(j.x2,host,b.x+31,cy,1);}
            const auto name=gear_name(index);
            const auto& face=Canvas::width(strong32,name)<=317?strong32:strong26;
            label(host,face,622,cy+11,trim(face,name,317),317,focused?gold:white);
            if(const auto* wearer=actor(f,g.wearer)){
                portrait(*wearer,978,cy,28,false);
                label(host,strong26,1018,cy-4,trim(strong26,wearer->name,165),165,white);
                const auto line=j.x2?"Slot "+to_string(g.slot+1):string("Equipped");
                label(host,body24,1018,cy+25,line,165,p.mist);
            }else{
                const string amount=j.x2?"In bag   x "+to_string(g.quantity):"In bag";
                label(host,body28,1171,cy+10,amount,209,p.mist,Right);
            }
        }
    }else {
        const int first=cursor.page(j)*6;
        for(int r=0;r<cursor.rows(j);++r){
            const int i=first+r,y=261+r*89,cy=y+44;
            const bool chosen=i==selected;
            const auto& item=pack.items[i];
            if(!j.x2)field(c,p,false,y,87);
            else if(!chosen)block(host,44,y,1152,85);
            if(chosen){highlight({44,y,1152,89});pointer(j.x2,host,42,cy,1);}
            const auto name=item_name(i);
            const auto& face=Canvas::width(strong36,name)<=816?strong36:strong29;
            if(!item_icon(c,menu,host,j.x2,item.id,115,cy,52))item_symbol(c,p,115,cy,item);
            label(host,face,175,cy+12,trim(face,name,816),816,chosen?gold:white);
            const int size=item.quantity>=100?20:25;
            const int width=digit_width(j.x2,item.quantity,size);
            if(j.x2){
                c.fill(1044,y+17,1,54,p.edge,87);
                label(host,body28,1071,cy+9,"x",29,p.mist);
            }else quantity_badge(c,1126,cy,chosen);
            const int right=j.x2?1162:1126+width/2;
            if(!digits(c,menu,host,j.x2,item.quantity,right,cy+size/2,size)){
                const auto& number=size==20?strong29:strong36;
                label(host,number,j.x2?1162:1126,cy+(size==20?10:12),to_string(item.quantity),
                      62,chosen?gold:white,j.x2?Right:Center);
            }
        }
    }

    if(j.x2)window(c,p,43,805,1154,136);
    else{
        c.grad(43,805,1154,136,ink,p.abyss,217,197);
        if(!overlay(menu,host,c.pixels.data(),W,H,{43,805,1154,136},Overlay::Strip))
            c.fill(43,805,1154,2,p.edge,179);
    }
    if(selected<0){
        label(host,strong29,76,851,"Equipment",500,gold);
        label(host,body31,76,904,"Choose another slot or party member to inspect their gear.",1080);
        return;
    }
    const auto* piece=gear?&pack.gear[selected]:nullptr;
    const int slots=piece&&!j.x2&&piece->slots<=4?piece->slots:0;
    const string title=gear?gear_name(selected):item_name(selected);
    string tag=to_string(selected+1)+" / "+to_string(total);
    if(piece){
        if(const auto* wearer=actor(f,piece->wearer)){
            if(j.x2)tag=string(wearer->name)+"   /   Slot "+to_string(piece->slot+1);
            else{
                const int other=list.count-list.first_alternative(cursor.slot);
                tag=to_string(other)+(other==1?" alternative":" alternatives");
            }
        }else if(j.x2)tag="In bag   x "+to_string(piece->quantity);
        else tag="In bag   /   For "+string(f.party[list.wearer].name);
    }
    action();
    label(host,strong26,76,842,trim(strong26,title,405),405,gold);
    label(host,body24,886,842,trim(body24,tag,386),386,p.mist,Right);
    if(slots){
        for(int k=0;k<slots;++k){
            const auto id=piece->abilities[k];
            const auto text=id?bag::ability(f.game,id):"Empty slot";
            const int left=80+(k%2)*408;
            const int baseline=slots<=2?901:883+(k/2)*37;
            c.ring(left+6,baseline-10,8,2,id?gold:p.edge);
            if(id)c.disc(left+6,baseline-10,4,gold);
            label(host,body28,left+34,baseline,trim(body28,text.empty()?"Unknown ability":text,364),
                  364,id?white:p.edge);
        }
        return;
    }
    description(body31,piece?gear_names.detail(host,f.game,*piece):gear_names.detail(host,f.game,pack.items[selected]),
                76,900,812,2,true);
}
} // namespace spira::ui
