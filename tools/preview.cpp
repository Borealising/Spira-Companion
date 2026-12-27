// Local preview host. Include the implementation so only this tool can feed
// invented frames directly into the module. The Android ABI stays unchanged.
#include "module.cpp"
#include <map>
#include <memory>

namespace {
using namespace spira;
using namespace spira::ui;

std::unique_ptr<State> state;
static decltype(EdenDsmodHostApi::read_romfs) source=nullptr;
std::map<std::string,int64_t> bindings,flags;
std::vector<uint8_t> pixels;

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
    }else{
        f.story=365;f.primers=0x211;
        f.party[0]={"Tidus",nullptr,499,520,10,12,83,true};
        f.party[1]={"Auron",nullptr,156,1030,15,33,100,true};
        f.party[2]={"Yuna",nullptr,481,512,67,84,38,true};
        f.party[3]={"Lulu",nullptr,512,512,38,95,0,false};
        f.party[4]={"Wakka",nullptr,318,480,25,25,99,false};
    }
    auto& bag=f.loadout;
    bag.items_known=bag.gear_known=true;
    bag.item_count=8;bag.gear_count=10;bag.wearers=7;
    for(int i=0;i<bag.item_count;++i)bag.items[i]={uint16_t(0x2000+i),uint8_t(32-4*i)};
    for(int i=0;i<bag.gear_count;++i){
        auto& g=bag.gear[i];
        g.slot=uint8_t(i);g.quantity=1;
        if(i<6)g.wearer=int8_t(i/2);
        if(sequel){
            g.kind=loadout::Kind::Accessory;
            g.id=uint16_t(0x9000+i);
            if(i<6)g.slot=uint8_t(i%2);
        }else{
            constexpr uint8_t id[]={0,2,1};
            g.owner=int8_t(i<6?i/2:0);
            g.character=id[g.owner];
            g.kind=i%2?loadout::Kind::Armor:loadout::Kind::Weapon;
            g.id=i%2?0x509d:i==2?0x5045:0x5046;
            g.slots=uint8_t(4-i%3);
            g.abilities[0]=uint16_t(i%2?0x8072:0x8062+i%3);
        }
    }
    auto visit=[&](int room){
        f.location=room;++f.play_seconds;j.observe(f);j.observe(f);
    };
    if(sequel)for(int room:{311,184,185,186,187,160,161,156,166,167})visit(room);
    else for(int room:{368,376,371,389,48,49,50,63,19,20,22,21,67,69,17,60,42,17,144})visit(room);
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
    f.mode=Mode::Battle;j.observe(f);
    for(int i=0;i<10;++i){
        ++f.play_seconds;
        if(i==4){f.party[0].hp-=104;f.party[2].mp-=12;}
        if(i==9)f.party[1].hp+=72;
        j.observe(f);
    }
    if(scene%3){f.mode=Mode::Field;j.observe(f);j.act("tab",int(Tab::Home));}
}
}

extern "C" {
void set_source(decltype(EdenDsmodHostApi::read_romfs) read){source=read;}
int group_size(int game,int group){return tracker::group(game,group).size;}
void scene(int id){
    state=std::make_unique<State>();
    sample_scene(state->now,id);
}
int64_t binding(const char* key){
    const auto it=bindings.find(key);
    return it==bindings.end()?0:it->second;
}
void home(){
    if(!state->now.launcher()){
        state->accept("tab",int(Tab::Home));
        state->tapped=Tab::Collection; // Sidebar controls simulate navigation without a tab touch.
    }
}
void tap(const char* op,int64_t arg){state->accept(op,arg);}
void mark(const char* key){flags[std::string("@flag:")+key]^=1;}
const uint8_t* render(double zoom,double x,double y){
    Host h{};
    h.read_romfs=source;
    h.begin_output=[](void*){bindings.clear();};
    h.end_output=[](void*){};
    h.publish_i64=[](void*,const char* k,int64_t v){bindings[k]=v;};
    h.publish_text=[](void*,const char*,const char*){};
    h.get_i64=[](void*,const char* key,int64_t fallback){
        const auto i=flags.find(key);
        return i==flags.end()?fallback:i->second;
    };
    state->read_flags(h,true);
    state->now.reduced_motion=h.get_i64(nullptr,"@flag:spira.reduce_motion",0)>0;
    state->camera={zoom,x,y};
    const auto last=state->sequence;
    state->publish(h);
    if(last==state->sequence)return pixels.data();
    const auto sink=[](void*,uint32_t,uint32_t,const uint8_t* data,size_t n){
        pixels.assign(data,data+n);
    };
    if(!image(state.get(),&h,state->token,nullptr,sink))return nullptr;
    return pixels.data();
}
}
