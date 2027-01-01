// Synthetic field samples. No guest memory, archives or host callbacks.
#include "loadout/request.h"
#include <algorithm>
#include <cassert>
#include <iostream>

using namespace spira;
using namespace spira::loadout;
namespace {
Frame sample(Game game){
    Frame f;
    f.game=game;
    f.location=10;f.play_seconds=42;f.count=3;
    f.party[0]={game==Game::X?"Tidus":"Yuna",nullptr,150,640,0,40};
    f.party[1]={game==Game::X?"Yuna":"Rikku",nullptr,203,320,35,35};
    f.party[2]={game==Game::X?"Auron":"Paine","KO",0,800,18,28};
    auto& b=f.loadout;
    b.items_known=true;b.item_count=11;
    for(int i=0;i<b.item_count;++i)b.items[i]={uint16_t(0x2000+i),2};
    b.gear_known=true;b.gear_count=4;b.wearers=7;
    for(int i=0;i<b.gear_count;++i){
        auto& g=b.gear[i];
        g.wearer=i<2?i:-1;g.quantity=1;
        if(game==Game::X){
            g.id=0x5001;g.owner=g.character=i==1;g.slot=uint8_t(123+i);
            g.kind=i==3?Kind::Armor:Kind::Weapon;
            g.slots=2;g.abilities[0]=0x8010;
        }else{
            g.kind=Kind::Accessory;
            g.id=0x9000+(i%3);
            if(i>=2)g.quantity=3;
        }
    }
    return f;
}

void recovery(Game game){
    auto f=sample(game);
    const Request use{Operation::Use,game,0,0,-1,0x2000};
    assert(!check(f,use)&&readback(f,f,use)==Result::Waiting);
    // Only sample-confirmed gains from the chosen person can complete it.
    auto next=f;
    next.mode=Mode::Menu;
    ++next.play_seconds;
    assert(!check(next,use)&&unchanged(f,next,use));
    next.party[0].hp+=130;
    assert(readback(f,next,use)==Result::Partial);
    --next.loadout.items[0].quantity;
    assert(readback(f,next,use)==Result::Applied);
    next.party[0]=f.party[0];
    assert(readback(f,next,use)==Result::Partial);
    next.party[1].hp++;
    assert(readback(f,next,use)==Result::Changed);
    auto reject=[&](auto modify){
        Frame invalid=f;
        modify(invalid);
        assert(!unchanged(f,invalid,use)&&readback(f,invalid,use)==Result::Changed);
    };
    reject([](Frame& x){x.mode=Mode::Battle;});
    reject([](Frame& x){x.commands_blocked=true;assert(check(x,{Operation::Use,x.game,0,0,-1,0x2000}));});
    reject([](Frame& x){x.line.text[0]='!';});
    reject([](Frame& x){x.count=11;});
    reject([](Frame& x){x.location++;});
    reject([](Frame& x){x.gil++;});
    reject([](Frame& x){--x.play_seconds;});
    reject([](Frame& x){std::swap(x.party[0],x.party[1]);});
    reject([](Frame& x){x.loadout.items_known=false;});
    reject([](Frame& x){x.loadout.item_count=257;});
    reject([](Frame& x){std::swap(x.loadout.items[0],x.loadout.items[1]);});
    reject([](Frame& x){x.loadout.items[1].id=x.loadout.items[0].id;});
    reject([](Frame& x){x.loadout.items[1].quantity--;});
    reject([](Frame& x){x.loadout.gear[0].wearer=-1;});
    reject([](Frame& x){x.party[0].hp--;});
    reject([](Frame& x){x.party[0].mp++;});
    reject([](Frame& x){x.party[0].max_hp++;});

    for(int k=0;k<10;++k){
        const auto id=uint16_t(0x2000+k);
        const bool revive=k==6||k==7,magic=k==4||k==5;
        const bool all=k==3||k==7||k==9;
        assert(party_item(id)==all);
        Request r{Operation::Use,game,k,all?-1:(revive?2:0),-1,id};
        assert(!check(f,r));
        assert(bool(target_error(f,id,2))!=revive);
        assert(bool(target_error(f,id,1))==(revive||magic));
        next=f;
        --next.loadout.items[k].quantity;
        if(revive){
            next.party[2].hp=1;next.party[2].status=nullptr;
        }else{
            if(!magic)next.party[0].hp+=100;
            if(magic||k>=8)next.party[0].mp+=5;
            if(all)next.party[1].hp+=100;
        }
        assert(readback(f,next,r)==Result::Applied);
        if(k==9){
            next.party[0].mp=0;
            assert(readback(f,next,r)==Result::Partial);
        }
    }
    assert(check(f,{Operation::Use,game,10,0,-1,0x200a})); // no ailment data
    assert(check(f,{Operation::Use,game,3,0,-1,0x2003}));  // party-wide only
    assert(check(f,{Operation::Use,game,6,1,-1,0x2006}));  // already standing
    assert(check(f,{Operation::Use,game,0,2,-1,0x2000}));  // unconscious
    f.loadout.items[0].quantity=1;
    next=f;
    next.party[0].hp++;
    --next.loadout.item_count;
    std::move(next.loadout.items+1,next.loadout.items+11,next.loadout.items);
    assert(readback(f,next,use)==Result::Applied); // last copy removed
}

void weapons(){
    constexpr Game x=Game::X;
    const auto f=sample(x);
    Request r{Operation::Equip,x,2,0,0,0x5001,0};
    assert(!check(f,r)&&readback(f,f,r)==Result::Waiting);
    auto next=f;
    next.loadout.gear[0].wearer=-1;
    assert(readback(f,next,r)==Result::Partial);
    next.loadout.gear[2].wearer=0;
    std::swap(next.loadout.gear[2],next.loadout.gear[0]);
    assert(readback(f,next,r)==Result::Applied); // same title, distinct physical slots
    ++next.party[0].max_hp;
    assert(readback(f,next,r)==Result::Applied);
    ++next.party[1].max_hp;
    assert(readback(f,next,r)==Result::Changed);
    --next.party[1].max_hp;
    next.loadout.gear[0].abilities[0]++;
    assert(readback(f,next,r)==Result::Changed);
    next=f;
    next.loadout.gear[2].slot=next.loadout.gear[1].slot;
    assert(check(next,r));
    next=f;next.loadout.gear[2].character=1;
    assert(check(next,r));
    next=f;next.loadout.gear[2].abilities[0]=0x8081;
    assert(check(next,r));
    next=f;next.loadout.gear[1].owner=-1;
    assert(check(next,r));
    r.index=3;
    assert(check(f,r)); // armor in weapon slot
    r.slot=1;r.previous=-1;
    assert(!check(f,r));
    next=f;next.loadout.gear[3].wearer=0;
    assert(readback(f,next,r)==Result::Applied);
    r.op=Operation::Remove; r.previous=r.index;
    assert(check(next,r)); // X needs a replacement
}

void accessories(){
    constexpr Game x2=Game::X2;
    auto f=sample(x2);
    Request r{Operation::Equip,x2,2,0,0,0x9002,0};
    assert(!check(f,r));
    auto next=f;
    next.loadout.gear[0].id=0x9002;
    assert(readback(f,next,r)==Result::Partial);
    --next.loadout.gear[2].quantity;
    ++next.loadout.gear[3].quantity;
    assert(readback(f,next,r)==Result::Applied);
    --next.loadout.gear[2].quantity;
    assert(readback(f,next,r)==Result::Changed);
    r.index=1;r.id=0x9001;
    next=f;
    std::swap(next.loadout.gear[0].id,next.loadout.gear[1].id);
    assert(readback(f,next,r)==Result::Applied);
    next.loadout.gear[1].slot=1;
    assert(readback(f,next,r)==Result::Changed); // other copy in wrong slot
    r.slot=1;r.previous=-1;
    next=f;
    next.loadout.gear[1].wearer=0;
    next.loadout.gear[1].slot=1;
    assert(readback(f,next,r)==Result::Applied); // direct move to a vacant position
    r={Operation::Remove,x2,0,0,0,0x9000,0};
    next=f;
    next.loadout.gear[0]=next.loadout.gear[--next.loadout.gear_count];
    ++next.loadout.gear[0].quantity;
    assert(readback(f,next,r)==Result::Applied);
    f.loadout.gear[3].quantity=99;
    assert(check(f,r)); // no room to remove it
    r={Operation::Equip,x2,2,0,0,0x9002,0};
    assert(check(f,r));
    r.slot=1;r.previous=-1;
    assert(!check(f,r)); // empty second slot
    next=f;
    auto& b=next.loadout;
    --b.gear[2].quantity;
    auto& piece=b.gear[b.gear_count++];
    piece=b.gear[2];piece.wearer=0;piece.slot=1;piece.quantity=1;
    assert(readback(f,next,r)==Result::Applied);
    piece.slot=2;
    assert(readback(f,next,r)==Result::Changed);
    piece.slot=1;piece.wearer=38;
    assert(readback(f,next,r)==Result::Changed);
    next=f;
    next.loadout.wearers=0xffff;
    assert(check(next,r));
}
} // namespace

int main(){
    recovery(Game::X);recovery(Game::X2);weapons();accessories();
    std::cout<<"Item and equipment request checks passed.\n";
}
