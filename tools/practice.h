#pragma once

// Desktop-only sample outcomes. No host callbacks or addresses are accepted.
// The native confirmation and readback checks run against the resulting Frame.
#include "loadout/request.h"
#include <algorithm>

namespace spira::demo {
namespace kit = spira::loadout;

inline bool recover(Frame& f,const kit::Request& r) {
    auto& bag=f.loadout;
    auto& stack=bag.items[r.index];
    if(r.id<0x2000||r.id>0x2009||!stack.quantity)return false;
    bool affected=false;
    for(int i=0;i<f.count;++i){
        if((r.member>=0&&r.member!=i)||kit::target_error(f,r.id,i))continue;
        auto& a=f.party[i];
        // Illustrative values for the sample roster only. The device reads
        // back actual changes, including any bonuses or status effects.
        switch(r.id-0x2000){
            case 0:a.hp=std::min(a.max_hp,a.hp+200u); break;
            case 1:a.hp=std::min(a.max_hp,a.hp+1000u); break;
            case 2:a.hp=a.max_hp; break;
            case 3:a.hp=std::min(a.max_hp,a.hp+2000u); break;
            case 4:a.mp=std::min(a.max_mp,a.mp+100u); break;
            case 5:a.mp=std::min(a.max_mp,a.mp+500u); break;
            case 6:case 7:a.hp=std::max(1u,a.max_hp/2); break;
            case 8:case 9:a.hp=a.max_hp;a.mp=a.max_mp;break;
        }
        affected=true;
    }
    if(!affected)return false;
    if(--stack.quantity==0){
        std::move(bag.items+r.index+1,bag.items+bag.item_count,bag.items+r.index);
        bag.items[--bag.item_count]={};
    }
    return true;
}

// X stores each individual piece in its own inventory slot. X-2 stores
// spare copies together, separately from the two equipped slots per ally.
inline bool change_gear(Frame& f,const kit::Request& r){
    auto& b=f.loadout;
    if(f.game==Game::X){
        if(r.previous>=0)b.gear[r.previous].wearer=-1;
        b.gear[r.index].wearer=int8_t(r.member);
        return true;
    }
    const bool remove=r.op==kit::Operation::Remove;
    const int index=remove?r.previous:r.index;
    if(index<0||index>=b.gear_count)return false;
    auto& chosen=b.gear[index];
    if(!remove&&chosen.wearer>=0){
        if(r.previous>=0)std::swap(chosen.id,b.gear[r.previous].id);
        else {chosen.wearer=int8_t(r.member);chosen.slot=uint8_t(r.slot);}
        return true;
    }
    const auto put_back=[&](kit::Gear piece){
        for(int i=0;i<b.gear_count;i++){
            auto& spare=b.gear[i];
            if(spare.wearer<0&&spare.id==piece.id){
                if(spare.quantity>=99)return false;
                ++spare.quantity;
                return true;
            }
        }
        if(b.gear_count>=256)return false;
        piece.wearer=-1;
        piece.slot=uint8_t(piece.id-0x9000);
        b.gear[b.gear_count++]=piece;
        return true;
    };
    const auto erase=[&](int i){
        std::move(b.gear+i+1,b.gear+b.gear_count,b.gear+i);
        b.gear[--b.gear_count]={};
    };
    if(remove){
        const auto piece=chosen;
        erase(index);
        return put_back(piece);
    }
    auto worn=chosen;
    worn.wearer=int8_t(r.member);worn.slot=uint8_t(r.slot);worn.quantity=1;
    if(r.previous>=0){
        const auto previous=b.gear[r.previous];
        b.gear[r.previous]=worn;
        if(!--chosen.quantity)erase(index);
        return put_back(previous);
    }
    if(chosen.quantity==1)chosen=worn;
    else{
        if(b.gear_count>=256)return false;
        --chosen.quantity;
        b.gear[b.gear_count++]=worn;
    }
    return true;
}

inline bool apply(Frame& f,const kit::Request& request){
    if(kit::check(f,request))return false;
    Frame next=f;
    switch(request.op){
        case kit::Operation::Use:if(!recover(next,request))return false;break;
        case kit::Operation::Equip:
        case kit::Operation::Remove:if(!change_gear(next,request))return false;break;
        default:return false;
    }
    if(kit::readback(f,next,request)!=kit::Result::Applied)return false;
    f=next;
    return true;
}
} // namespace spira::demo
