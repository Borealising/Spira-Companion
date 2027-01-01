#include "../../tools/practice.h"

#include <cassert>
#include <cstdio>

using namespace spira;
using namespace spira::loadout;

namespace {
Frame example(Game game) {
    Frame f;
    f.game=game;
    f.mode=Mode::Field;
    f.location=12;
    f.play_seconds=94;
    f.count=3;
    f.party[0]={game==Game::X?"Tidus":"Yuna",nullptr,45,800,40,200};
    f.party[1]={game==Game::X?"Wakka":"Paine",nullptr,221,450,7,15};
    f.party[2]={"Rikku",nullptr,0,200,0,40};
    auto& b=f.loadout;
    b.items_known=b.gear_known=true;
    b.wearers=7;
    b.item_count=11;
    for(int i=0;i<b.item_count;++i)b.items[i]={uint16_t(0x2000+i),uint8_t(i==6?1:9)};
    return f;
}

void items(Game game) {
    for(int i=0;i<10;++i){
        auto f=example(game);
        auto first=f;
        auto id=uint16_t(0x2000+i);
        Request r{Operation::Use,game,i,party_item(id)?-1:i==6?2:0,-1,id};
        assert(demo::apply(f,r));
        assert(readback(first,f,r)==Result::Applied);
        assert((i==6||i==7)==(f.party[2].hp>0));
        assert((i==3||i==9)==(f.party[1].hp>first.party[1].hp));
        assert((i==4||i==5||i==8||i==9)==(f.party[0].mp>first.party[0].mp));
        for(const auto& a:f.party)assert(a.hp<=a.max_hp&&a.mp<=a.max_mp);
        if(i==6){
            assert(f.loadout.item_count==10&&f.loadout.items[6].id==0x2007);
            assert(!demo::apply(f,r)); // deleted stack cannot spend a different item
        }else assert(f.loadout.items[i].quantity==8);
    }
    auto f=example(game);
    auto first=f;
    assert(!demo::apply(f,{Operation::Use,game,6,0,-1,0x2006}));
    assert(!demo::apply(f,{Operation::Use,game,0,2,-1,0x2000}));
    assert(!demo::apply(f,{Operation::Use,game,10,0,-1,0x200a}));
    f.mode=Mode::Battle;
    assert(!demo::apply(f,{Operation::Use,game,0,0,-1,0x2000}));
    assert(f.loadout==first.loadout&&f.party[0].hp==45&&f.party[2].hp==0);
}

void equipment() {
    auto f=example(Game::X);
    auto& b=f.loadout;
    b.gear_count=3;
    for(int i=0;i<3;++i){
        auto& g=b.gear[i];
        g.kind=i==2?Kind::Armor:Kind::Weapon;
        g.id=i==2?0x509d:0x5046;
        g.quantity=1;g.slot=uint8_t(23+i);g.owner=0;
        if(i!=1)g.wearer=0;
    }
    // Two swords can have the same name and properties.
    assert(demo::apply(f,{Operation::Equip,Game::X,1,0,0,0x5046,0}));
    assert(b.gear[0].wearer==-1&&b.gear[1].wearer==0&&b.gear[2].wearer==0);
    assert(!demo::apply(f,{Operation::Remove,Game::X,2,0,1,0x509d,2}));

    f=example(Game::X2);
    b.gear_count=4;
    for(int i=0;i<4;i++){
        auto& g=b.gear[i];
        g.kind=Kind::Accessory;
        g.id=uint16_t(0x9000+i);
        g.quantity=i==3?2:1;
        g.wearer=i==3?-1:i/2;
        g.slot=i==3?3:i%2;
    }
    assert(demo::apply(f,{Operation::Equip,Game::X2,2,0,1,0x9002,1}));
    assert(b.gear[0].id==0x9000&&b.gear[1].id==0x9002&&b.gear[2].id==0x9001);
    assert(demo::apply(f,{Operation::Equip,Game::X2,3,0,1,0x9003,1}));
    assert(b.gear[1].id==0x9003&&b.gear[1].quantity==1&&b.gear[3].quantity==1);
    assert(b.gear_count==5&&b.gear[4].id==0x9002&&b.gear[4].wearer<0);
    assert(demo::apply(f,{Operation::Remove,Game::X2,1,0,1,0x9003,1}));
    assert(b.gear_count==4&&b.gear[2].quantity==2&&b.gear[2].wearer<0);
    assert(demo::apply(f,{Operation::Equip,Game::X2,2,0,1,0x9003,-1}));
    assert(b.gear_count==5&&b.gear[4].id==0x9003&&b.gear[4].slot==1&&b.gear[4].wearer==0);
    // Returning a removed copy to a full stack must not change any slot.
    b.gear[2].quantity=99;
    const auto full=b;
    assert(!demo::apply(f,{Operation::Remove,Game::X2,4,0,1,0x9003,4}));
    assert(b==full);
}
} // namespace

int main(){
    items(Game::X);
    items(Game::X2);
    equipment();
    std::puts("Desktop inventory and equipment outcomes passed");
}
