#include "../../tools/practice.h"
#include <cassert>
#include <cstdio>

using namespace spira;
using namespace spira::ui;
using namespace spira::ui::orders;
using namespace std::chrono_literals;

int main(){
    const auto now=demo::Clock::now();
    for(bool battle:{false,true}){
        Frame f;
        f.game=Game::X2;
        f.mode=battle?Mode::Battle:Mode::Field;
        f.location=1;f.play_seconds=10;f.count=3;
        f.party[0]={"Yuna","Songstress",150,800,45,60,-1,true,12};
        f.party[1]={"Rikku","Thief",500,600,35,50,-1,true,13};
        f.party[2]={"Paine","Warrior",430,720,23,42,-1,true,14};
        f.loadout.items_known=true;
        f.loadout.items[0]={0x2000,1};
        f.loadout.item_count=1;
        demo::Practice::populate(f);

        for(bool simulated:{false,true}){
            Frame input=f;
            if(!simulated)input.menu={};
            Journal j;
            j.observe(input);
            auto press=[&](int key){return j.act("commands",key);};
            assert(press(Desk::Open)&&press(Desk::Toggle));
            if(!simulated){
                assert(!j.desk.enabled&&j.desk.notice==Notice::Unavailable);
                assert(!j.desk.can_submit(j.frame)&&!j.desk.pending());
                Intent blocked;
                assert(!j.desk.take(j.frame,blocked));
                continue;
            }
            assert(j.desk.stage==Stage::OptIn&&press(Desk::Confirm)&&j.desk.enabled);
            assert(press(Desk::Row+int(battle))&&j.desk.stage==Stage::Target);
            assert(press(battle?Desk::Row:Desk::Ally)&&j.desk.stage==Stage::Check);
            assert(j.desk.can_submit(j.frame));
            demo::Practice p;
            Journal interrupted=j;
            assert(p.event(interrupted,0));
            assert(!interrupted.desk.enabled&&!interrupted.desk.can_submit(interrupted.frame));
            assert(press(Desk::Confirm)&&!press(Desk::Confirm));
            p.send(j,now);p.send(j,now);
            p.update(j,now+100ms);
            assert(p.waiting&&!j.frame.menu.receipt);
            p.update(j,now+2s);
            assert(!p.waiting&&j.desk.notice==Notice::Observed&&j.frame.menu.receipt==1);
            if(battle)assert(j.frame.party[2].mp==19&&j.frame.menu.actor==0);
            else assert(j.frame.party[0].hp==350&&j.frame.loadout.items[0].quantity==0);
            assert(press(Desk::Back)&&!j.desk.open&&!j.desk.enabled);
        }
    }
    std::puts("Read-only gating, opt-in, interruption and single action results passed");
}
