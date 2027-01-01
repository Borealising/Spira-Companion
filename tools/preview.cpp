// Local preview host. Include the implementation so only this tool can feed
// invented frames directly into the module. The Android ABI stays unchanged.
#include "module.cpp"
#include "profile_sample.h"
#include "practice.h"
#include <map>
#include <memory>

namespace {
using namespace spira;
using namespace spira::ui;

std::unique_ptr<State> state;
static decltype(EdenDsmodHostApi::read_romfs) source=nullptr;
std::map<std::string,int64_t> bindings,flags;
std::vector<uint8_t> pixels;
bool prefer_still=false;
// A rehearsal uses the real guide panel and records the module's output
// pulse. The sample host has no controller or writable guest connected.
bool rehearsal=false;
uint64_t sample_tick=0;
int presses=0,last_button=0;
// A host may supply an in-process desktop decoder. Its only inputs are the
// exact same video packets the Android decoder receives, never a movie URL.
using Decode=int(*)(int,const uint8_t*,unsigned,int,int,uint8_t*);
Decode video=nullptr;
struct DesktopDecoder final: icons::Decoder {
    size_t cursor=0;
    bool frame(icons::Clip& clip,int frame,icons::Photo& out) override{
        const int target=clip.target(frame);
        if(!video)return false;
        if(!cursor&&!video(channel,clip.headers.data(),unsigned(clip.headers.size()),-1,target,nullptr))return false;
        out.resize(1280,720);
        while(cursor<clip.packets.size()){
            const auto& p=clip.packets[cursor++];
            int r=video(channel,clip.payload.data()+p.offset,p.size,p.pts,target,
                        reinterpret_cast<uint8_t*>(out.pixels.data()));
            if(r)return r==1;
        }
        return false;
    }
};

void sample_scene(Journal& j, int scene) {
    if(!scene)return;
    const bool sequel=scene>3;
    const Game game=sequel?Game::X2:Game::X;
    j.set_program(game);
    if(scene%3==1)return;
    Frame f;
    f.game=game;
    f.mode=Mode::Field;
    f.play_seconds=3971;
    f.gil=14280;
    f.count=sequel?3:5;
    if(sequel) {
        f.chapter=3;f.progress_percent=42;f.dresspheres=0x1b;
        f.party[0]={"Yuna","Songstress",643,850,86,96,-1,true,16};
        f.party[1]={"Rikku","Thief",522,720,37,52,-1,true,17};
        f.party[2]={"Paine","Warrior",950,950,35,42,-1,true,18};
        auto& cc=f.creator;
        cc.pods={3,1,1,2};cc.pod_count=7;cc.count=4;cc.unlocked=0x17;
        cc.entries={4,3,1,0,2};
        const auto add=[&](int i,const char* name,unsigned size){
            auto& r=cc.roster[i];
            std::snprintf(r.species.data(),r.species.size(),"%s",name);
            r.hp=340+351*i;r.max_hp=r.hp+72;r.mp=29+i;r.max_mp=44+i;
            r.level=12+i;r.size=uint8_t(size);
        };
        add(0,"Sallet",1);add(1,"Chocobo",2);add(3,"Flan Blanco",1);add(6,"Behemoth",3);
    }else{
        f.story=365;f.primers=0x211;
        f.party[0]={"Tidus",nullptr,499,520,10,12,83,true};
        f.party[1]={"Auron",nullptr,156,1030,15,33,100,true};
        f.party[2]={"Yuna",nullptr,481,512,67,84,38,true};
        f.party[3]={"Lulu",nullptr,512,512,38,95,0,false};
        f.party[4]={"Wakka",nullptr,318,480,25,25,99,false};
        constexpr unsigned heroes[]={0,2,1,5,4};
        for(int i=0;i<f.count;++i)f.party[i].growth=demo::example(heroes[i]);
        f.arena.known=true;
        for(int i=0;i<6;++i)for(int n=0;n<captures::areas[i].size;++n){
            const auto id=captures::areas[i].fiends[n].id;
            f.arena.counts[id]=uint8_t(i?(n+i*3)%11:10-n*4);
        }
    }
    auto& bag=f.loadout;
    bag.items_known=bag.gear_known=true;
    bag.item_count=11;
    bag.gear_count=sequel?10:4*f.count+2;
    bag.wearers=uint16_t((1u<<f.count)-1);
    for(int i=0;i<bag.item_count;++i)bag.items[i]={uint16_t(0x2000+i),uint8_t(i==6?1:32-3*i)};
    for(int i=0;i<bag.gear_count;++i){
        auto& g=bag.gear[i];
        g.slot=uint8_t(i);g.quantity=1;
        if(i<2*f.count)g.wearer=int8_t(i/2);
        if(sequel){
            g.kind=loadout::Kind::Accessory;
            g.id=uint16_t(0x9000+i);
            if(i==6)g.quantity=3;
            if(i<6)g.slot=uint8_t(i%2);
        }else{
            // Supply both slots and at least one alternative per hero,
            // including the two reserve members on the Field screen.
            constexpr uint8_t id[]={0,2,1,5,4};
            const int spare=i-2*f.count;
            g.owner=int8_t(spare<0?i/2:std::max(0,spare/2-1));
            g.character=id[g.owner];
            g.kind=i%2?loadout::Kind::Armor:loadout::Kind::Weapon;
            g.id=i%2?0x509d:i==2?0x5045:0x5046;
            g.slots=uint8_t(4-i%3);
            g.abilities[0]=uint16_t(i%2?0x8072:0x8062+i%3);
            // The first alternative should demonstrate changed and shared slots.
            if(spare>=0){
                g.id=uint16_t(i%2?0x507b:g.owner==1?0x5046:0x5045);
                g.slots=3;
                g.abilities[1]=uint16_t(i%2?0x8073:0x8022);
            }
            if(spare==0){g.id=0x5001;g.abilities[0]=0x8062;g.abilities[1]=0x801e;}
        }
    }
    auto visit=[&](int room){
        f.location=room;++f.play_seconds;j.observe(f);j.observe(f);
    };
    if(sequel)for(int room:{311,184,185,186,187,160,161,156,166,167,169,167,166})visit(room);
    else for(int room:{368,376,371,389,48,49,50,63,19,20,22,21,67,69,17,60,42,17,144})visit(room);
    // One stop from a separate journey makes the opt-in map prompt testable.
    j.chart().saved.record(sequel?162:41);
    auto speak=[&](int index,const char* words){
        std::snprintf(f.line.speaker,sizeof f.line.speaker,"%s",f.party[index].name);
        std::snprintf(f.line.text,sizeof f.line.text,"%s",words);
        ++f.play_seconds;j.observe(f);
    };
    speak(0,"The tide is falling. There's a path through the reef now.");
    speak(1,"Do the lights on the eastern shore still work?");
    speak(0,"One of them does.");
    speak(2,"Keep it on your left until the water changes color.");
    speak(1,"We'll meet you by the old harbor.");
    f.line={};
    j.act("tab",0);
    // Two earlier encounters let the preview exercise the report history.
    for(int cost:{32,54}){
        auto fight=f;
        fight.mode=Mode::Battle;
        j.observe(fight);
        ++fight.play_seconds;
        fight.party[0].hp-=cost;
        j.observe(fight);
        f.play_seconds=fight.play_seconds+1;
        j.observe(f);
    }
    f.mode=Mode::Battle;j.observe(f);
    for(int i=0;i<10;++i){
        ++f.play_seconds;
        if(i==4){f.party[0].hp-=104;f.party[2].mp-=12;}
        if(i==9)f.party[1].hp+=72;
        j.observe(f);
    }
    if(scene%3){
        f.mode=Mode::Field;j.observe(f);j.act("tab",int(Tab::Home));
        // Synthetic map samples for these two demo floors only. The
        // installed companion has no coordinates or simulated actors here.
        j.scene.location=f.location;
        j.scene.sequel=sequel;
        j.scene.yaw=.94f;
        j.scene.player={0,0,sequel?85.f:0.f,atlas::Sign::Player};
        j.scene.insert({1,sequel?-220.f:-15.f,sequel?20.f:5.f,atlas::Sign::Person});
        j.scene.insert({2,sequel?175.f:20.f,-5,atlas::Sign::Person});
    }
}
}

extern "C" {
void set_decoder(Decode callback){
    video=callback;
    icons::Movie::factory=[]()->std::unique_ptr<icons::Decoder>{
        return std::make_unique<DesktopDecoder>();
    };
}
void highlight(int focus,int reduced){
    flags["@flag:spira.pad"]=focus;
    prefer_still=bool(reduced);
}
void pad_mode(int active){
    flags["@flag:spira.pad"]=active?3:0;
}
int launch_shift(){return state->displayed_shift.load();}
int launch_edge(int y){return Launch::edge(y);}
int launching(){return state->now.launcher()&&state->now.launch.playing;}
int launch_motion(){return state->now.reduced_motion?0:1;}
int launch_shot(){return int(state->now.launch.shot);}
int launch_take(int side){return state->art.clip(side==2);}
int launch_movie(){return state->art.playback()==icons::Playback::Showing;}
void set_source(decltype(EdenDsmodHostApi::read_romfs) read){source=read;}
int group_size(int game,int group){return tracker::group(game,group).size;}
void scene(int id){
    flags["@flag:spira.pad"]=0;
    // Launching from a guide goes through the same program detection path
    // as the device. A fresh sample session keeps repeated demos deterministic.
    // A link to a specific page skips the collection handoff. Rehearsal
    // has a simulated clock, so it must never inherit a real-time intro.
    if(!state||!id||id>=7||state->now.program!=Game::Unknown)state=std::make_unique<State>();
    rehearsal=id==13||id==14;
    presses=last_button=0;
    sample_tick=0;
    if(id>=11&&id<=14){
        auto& j=state->now;
        sample_scene(j,(id%2)?2:5);
        Frame f=j.frame;
        f.party[2].hp=0;
        j.observe(f);
        j.act("tab",int(Tab::Loadout));
    }else if(id==9||id==10){
        sample_scene(state->now,id==9?2:5);
        state->now.act("tab",int(Tab::Journal));
        state->now.act("fiends",0);
    }else if(id==7||id==8){
        sample_scene(state->now,2);
        state->now.act("hub",1);
        state->now.act("profile",id-6);
    }else sample_scene(state->now,id);
    state->now.loadout.practice=!rehearsal;
    state->now.loadout.rehearsal=rehearsal;
}
// Let the browser reflect taps on the native profile, including navigation
// back to the field. This query is local to the sample host.
int profile_panel(){
    const auto& j=state->now;
    return j.tab==Tab::Party&&j.profile.detail(j.frame)?int(j.profile.panel):-1;
}
int64_t binding(const char* key){
    const auto it=bindings.find(key);
    return it==bindings.end()?0:it->second;
}
void home(){
    if(!state->now.launcher()){
        state->now.loadout.cancel();
        state->accept("tab",int(Tab::Home));
        state->tapped=Tab::Collection; // Sidebar controls simulate navigation without a tab touch.
    }
}
void tap(const char* op,int64_t arg){
    auto& j=state->now;
    auto& kit=j.loadout;
    const bool was_open=kit.buttons_open();
    if(!state->accept(op,arg))return;
    if(rehearsal){
        if(!was_open&&kit.buttons_open())presses=last_button=0;
        return;
    }
    loadout::Request r;
    if(!kit.take_request(j,r))return;
    Frame sample=j.frame;
    if(!demo::apply(sample,r)){kit.reject();return;}
    kit.finish(true);
    j.observe(sample);
}
int practice_result(){
    // Test the change independently. A button is never evidence that
    // the user activated an item or successfully changed a slot.
    auto& j=state->now;
    auto& kit=j.loadout;
    if(!rehearsal||!kit.buttons_open()||!presses)return 0;
    Frame sample=j.frame;
    if(!demo::apply(sample,kit.request)){kit.reject();return 0;}
    j.observe(sample);
    return 1;
}
int practice_press(){return rehearsal?last_button:0;}
int practice_count(){return rehearsal?presses:-1;}
int practice_cooling(){return rehearsal&&state->pad.cooling();}
int practice_panel(){
    const auto& j=state->now;
    return j.tab==Tab::Loadout?int(j.loadout.stage):-1;
}
int practice_value(int field,int index){
    const auto& j=state->now;
    const auto& f=j.frame;
    const auto& b=f.loadout;
    if(field==0)return int(j.loadout.notice);
    if(field==1&&unsigned(index)<unsigned(f.count))return int(f.party[index].hp);
    if(field==2&&unsigned(index)<unsigned(f.count))return int(f.party[index].mp);
    if(field==3){
        for(int i=0;i<b.item_count;i++)if(b.items[i].id==index)return b.items[i].quantity;
        return 0;
    }
    if(field==4||field==5){
        for(int i=0;i<b.gear_count;i++){
            const auto& g=b.gear[i];
            if(field==4&&g.wearer>=0&&2*g.wearer+(j.x2?int(g.slot):int(g.kind))==index)return g.id;
            if(field==5&&g.wearer<0&&g.id==index)return g.quantity;
        }
        return 0;
    }
    return -1;
}
void mark(const char* key){flags[std::string("@flag:")+key]^=1;}
int phase_top(){return Motion::top(state->now.x2);}
int phase_height(){return Motion::height;}
int phase_count(){return Motion::end;}
int phase_ms(){return Motion::interval;}
const uint8_t* render(double zoom,double x,double y,int phase){
    Host h{};
    h.read_romfs=source;
    if(rehearsal){
        h.get_tick=[](void*){return sample_tick;};
        ++sample_tick;
        if(state->pad.pending()){
            // A fresh, unchanged synthetic frame acts as the sample
            // between the lower-screen tap and its host publication.
            const Frame frame=state->now.frame;
            state->now.observe(frame);
            state->pad.sampled();
        }
    }
    h.begin_output=[](void*){bindings.clear();};
    h.end_output=[](void*){};
    h.publish_i64=[](void*,const char* k,int64_t v){bindings[k]=v;};
    h.publish_text=[](void*,const char*,const char*){};
    h.get_i64=[](void*,const char* key,int64_t fallback){
        if(rehearsal&&!std::strcmp(key,"__aux_present"))return int64_t(1);
        const auto i=flags.find(key);
        return i==flags.end()?fallback:i->second;
    };
    state->visits.restore(h,state->now.charts);
    state->restore_goals(h);
    state->read_flags(h,true);
    state->now.reduced_motion=prefer_still||h.get_i64(nullptr,"@flag:spira.reduce_motion",0)>0;
    state->camera={zoom,x,y};
    const auto last=state->sequence;
    // This host runs only on a browser request. Step with simulated
    // time during pad rehearsal so thinking time isn't a lost surface.
    const auto clock=phase>=0?state->entered+std::chrono::milliseconds(phase*Motion::interval):
        rehearsal?State::Clock::time_point(std::chrono::milliseconds(17*sample_tick)):State::Clock::now();
    state->publish(h,clock);
    if(rehearsal&&binding("spira.pulse")){
        ++presses;
        last_button=int(binding("spira.pulse"));
    }
    if(binding("spira.atlas.sync")){
        for(auto key:State::goal_keys)flags[key]=binding(key+6);
        for(int title=1;title<=2;title++)for(int w=0;w<atlas::Visits::words;w++){
            auto key="spira.atlas."+std::to_string(title)+"."+std::to_string(w);
            flags["@flag:"+key]=binding(key.c_str());
        }
    }
    if(last==state->sequence)return pixels.data();
    const auto sink=[](void*,uint32_t,uint32_t,const uint8_t* data,size_t n){
        pixels.assign(data,data+n);
    };
    if(!image(state.get(),&h,state->token,nullptr,sink))return nullptr;
    return pixels.data();
}
}
