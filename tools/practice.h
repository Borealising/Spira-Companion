#pragma once
// Synthetic game responses for the desktop preview and host tests only.
// No code in this file is compiled into the Android module.
#include "ui/journal.h"
#include <algorithm>
#include <chrono>
#include <utility>

namespace spira::demo {
using namespace ui::orders;
using namespace controls;
using Clock=std::chrono::steady_clock;

struct Practice {
    Outcome next=Outcome::Accepted;
    Intent flight{};
    Clock::time_point due{};
    bool waiting=false;

    static void describe(Frame& f,int actor){
        bool x2=f.game==Game::X2,battle=f.mode==Mode::Battle;
        auto& m=f.menu;
        m.link=Link::Preview;
        m.actor=battle?actor:-1;
        m.window=battle?Window::Main:Window::Field;
        m.cursor=battle?0:-1;m.target=0;
        m.items=true;m.formation=!x2||battle;
        m.equipped=battle?0:3;m.removable=x2&&!battle?3:0;
        m.skills={};m.enemies={};m.adjacent={};
        if(!battle||actor<0||actor>=f.count)return;
        const auto& ally=f.party[actor];
        m.enemies[0]="Fiend A";m.enemies[1]="Fiend B";
        int index=0;
        auto add=[&](Effect effect,Aim aim,int mp=0){
            m.skills[index++]={effect,aim,mp,true};
        };
        if(!x2||ally.role!=8)add(Effect::Attack,Aim::Enemy);
        if(x2){
            // Only the edges of this small sample grid are traversable.
            // An owned sphere elsewhere in the journal is never sufficient.
            if(ally.role==4){add(Effect::ArmorBreak,Aim::Enemy,4);m.adjacent={10,9};}
            if(ally.role==10){add(Effect::Cure,Aim::Ally,2);m.adjacent={4,8};}
            if(ally.role==9){add(Effect::Fire,Aim::Enemy,4);add(Effect::Fire,Aim::Enemies,4);m.adjacent={4,11};}
            if(ally.role==11){add(Effect::Steal,Aim::Enemy);m.adjacent={9,1};}
            if(ally.role==8){add(Effect::Dance,Aim::Enemies);m.adjacent={10,1};}
            if(ally.role==1)m.adjacent={8,11};
        }else{
            if(ally.identity==0){add(Effect::Cheer,Aim::Party);add(Effect::Fire,Aim::Enemy,4);}
            if(ally.identity==1)add(Effect::Cure,Aim::Ally,4);
            if(ally.identity==2)add(Effect::ArmorBreak,Aim::Enemy,12);
            if(ally.identity==5)add(Effect::Fire,Aim::Enemy,4);
            add(Effect::Defend,Aim::Self);
        }
        m.rows=index;
    }
    static void populate(Frame& f){
        const bool sequel=f.game==Game::X2;
        for(int i=0;i<f.count;i++){
            auto& m=f.party[i];
            m.identity=sequel?i:int(m.growth.hero);
            m.conditions=0;
            if(sequel){constexpr int jobs[]={8,11,4};m.role=jobs[i];}
        }
        auto& bag=f.loadout;
        for(int i=10;i<=13;i++)bag.items[bag.item_count++]={uint16_t(0x2000+i),3};
        describe(f,sequel?2:0);
    }
    static int next_actor(const Frame& f){
        for(int k=1;k<=f.count;k++){
            int i=(f.menu.actor+k)%f.count;
            const auto& member=f.party[i];
            if(member.active&&member.hp&&!(member.conditions&(Stone|Sleep)))return i;
        }
        return -1;
    }
    static void swap_members(Frame& f,int a,int b){
        std::swap(f.party[a],f.party[b]);
        f.party[a].active=true;f.party[b].active=false;
        auto& bag=f.loadout;
        auto change=[&](int& id){id=id==a?b:id==b?a:id;};
        for(int i=0;i<bag.gear_count;i++){
            auto& piece=bag.gear[i];
            int w=piece.wearer,o=piece.owner;
            change(w);change(o);
            piece.owner=int8_t(o);piece.wearer=int8_t(w);
        }
        if(bool(bag.wearers&(1<<a))!=bool(bag.wearers&(1<<b)))
            bag.wearers^=(1<<a)|(1<<b);
    }
    static void equip(Frame& f,const Intent& in){
        auto& bag=f.loadout;
        auto& g=bag.gear[in.choice.index];
        if(in.choice.effect==Effect::Remove){g.wearer=-1;g.slot=0;return;}
        if(in.old>=0){
            auto& old=bag.gear[in.old];
            old.wearer=g.wearer;
            if(f.game==Game::X2)old.slot=g.slot;
        }
        if(f.game==Game::X2){
            if(g.quantity>1&&bag.gear_count<256){
                --g.quantity;
                auto& worn=bag.gear[bag.gear_count++];
                worn=g;worn.quantity=1;worn.wearer=int8_t(in.actor);worn.slot=uint8_t(in.slot);
                return;
            }
            g.slot=uint8_t(in.slot);
        }
        g.wearer=int8_t(in.actor);
    }
    static void effect(Frame& f,const Intent& in){
        const auto& c=in.choice;
        auto& actor=f.party[in.actor];
        actor.mp-=c.price;
        if(c.effect==Effect::Switch)swap_members(f,in.actor,in.target);
        if(c.effect==Effect::Dress){
            actor.role=c.index;
            actor.status=role_name(c.index);
            // Deliberately change the maxima to test the report boundary.
            int next=720+actor.role*25;
            actor.hp=std::max(1u,actor.hp*unsigned(next)/actor.max_hp);
            actor.max_hp=next;
        }
        if(c.effect==Effect::Remove||c.effect==Effect::Equip) equip(f,in);
        if(c.effect==Effect::Defend)actor.status="Defend";
        if(c.aim!=Aim::Ally)return;
        auto& ally=f.party[in.target];
        if(c.effect!=Effect::Cure)--f.loadout.items[c.index].quantity;
        switch(c.effect){
            case Effect::Potion:case Effect::HiPotion:case Effect::Cure:
                ally.hp=std::min(ally.max_hp,ally.hp+(c.effect==Effect::HiPotion?1000:200));break;
            case Effect::Ether:ally.mp=std::min(ally.max_mp,ally.mp+20);break;
            case Effect::Revive:
                ally.hp=std::max(1u,ally.max_hp/2);
                ally.status=role_name(ally.role);
                break;
            case Effect::Antidote:ally.conditions&=~Poison;break;
            case Effect::Soft:ally.conditions&=~Stone;break;
            case Effect::EyeDrops:ally.conditions&=~Dark;break;
            case Effect::EchoScreen:ally.conditions&=~Silence;break;
            default:break;
        }
    }
    void send(ui::Journal& j,Clock::time_point now){
        if(waiting||j.frame.menu.link!=Link::Preview||!j.desk.take(j.frame,flight))return;
        waiting=true;
        bool atb=j.x2&&j.frame.mode==Mode::Battle;
        due=now+std::chrono::milliseconds(atb?950:340);
    }
    void update(ui::Journal& j,Clock::time_point now){
        if(!waiting)return;
        if(!j.desk.open||j.desk.stage!=Stage::Sent||j.frame.menu.link!=Link::Preview||
           j.frame.menu.receipt!=flight.receipt){
            waiting=false;next=Outcome::Accepted;return;
        }
        if(now<due)return;
        waiting=false;
        auto f=j.frame;
        auto& m=f.menu;
        auto result=std::exchange(next,Outcome::Accepted);
        if(result==Outcome::Miss&&flight.choice.aim!=Aim::Enemy)result=Outcome::Refused;
        if(result==Outcome::Accepted)effect(f,flight);
        if(result==Outcome::Miss)f.party[flight.actor].mp-=flight.choice.price;
        if(result!=Outcome::Refused&&f.mode==Mode::Battle){
            ++m.turn;
            auto id=flight.choice.effect==Effect::Dress||flight.choice.effect==Effect::Switch?
                flight.actor:next_actor(f);
            describe(f,id);
        }
        ++m.receipt;m.outcome=result;
        ++f.play_seconds;j.observe(f);
    }
    // Sidebar events model changes on the other screen while choosing.
    bool event(ui::Journal& j,int command){
        auto f=j.frame;
        if(f.menu.link!=Link::Preview||f.count<3||!j.desk.open)return false;
        int id=f.menu.actor==1?0:1;
        auto& ally=f.party[id];
        const int index=j.desk.intent.choice.aim==Aim::Ally&&j.desk.target>=0?j.desk.target:id;
        switch(command){
            case 0:f.menu.manual=true;break;
            case 1:ally.hp=0;ally.status="KO";break;
            case 2:ally.conditions=Poison;break;
            case 3:f.loadout.items[0].quantity=1;break;
            case 4:next=Outcome::Miss;return true;
            case 5:next=Outcome::Refused;return true;
            case 6:f.party[index].hp=f.party[index].max_hp;break;
            case 7:
                if(f.mode!=Mode::Battle)return false;
                ++f.menu.turn;describe(f,next_actor(f));break;
            case 8:f.play_seconds=0;break;
            case 9:f.menu.paused=true;break;
            case 10:f.party[std::max(f.menu.actor,0)].mp=0;break;
            case 11:f.party[std::max(f.menu.actor,0)].conditions=Silence;break;
            case 12:ally.hp=std::max(1,int(ally.hp)-104);break;
            default:return false;
        }
        j.observe(f);
        if(command==0||command==9){
            f.menu.manual=f.menu.paused=false;j.observe(f);
        }
        return true;
    }
};
} // namespace spira::demo
