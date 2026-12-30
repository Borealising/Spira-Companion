#include "view.h"
#include "menu_labels.h"
#include "overlay.h"
#include <algorithm>
#include <cstdio>

namespace spira::ui {
namespace {
using namespace orders;
using std::string;
using std::to_string;

const char* notice_text(Notice n){
    switch(n){
        case Notice::Cancelled:return "Cancelled. No input sent.";
        case Notice::Changed:return "Game changed. Check the new selection.";
        case Notice::Reloaded:return "Session changed. Input is off.";
        case Notice::Input:return "Controller detected. Input is off.";
        case Notice::Moved:return "Cursor moved once. Input is off.";
        case Notice::Closed:return "Menu closed. Input is off.";
        case Notice::Observed:return "Action verified in sample data.";
        case Notice::Miss:return "Miss. Your turn has ended.";
        case Notice::Refused:return "Action refused. No change.";
        case Notice::Interrupted:return "Interrupted. Check the game.";
        case Notice::Timeout:return "No response. No retry sent.";
        case Notice::Unavailable:return "Read only on this build.";
        case Notice::Locked:return "That choice is unavailable.";
        default:return "";
    }
}
const char* aim_label(Aim a){
    switch(a){
        case Aim::Ally:return "One ally";
        case Aim::Enemy:return "One enemy";
        case Aim::Self:return "Self";
        case Aim::Enemies:return "All enemies";
        case Aim::Party:return "All active allies";
        default:return "";
    }
}
string fraction(int value,int cap){return to_string(value)+" / "+to_string(cap);}
string actor_name(const Frame& f,int index){
    return index>=0&&index<f.count&&f.party[index].name?f.party[index].name:"--";
}
string piece_label(const loadout::Gear& g){
    if(g.kind==loadout::Kind::Accessory)return "Bag  x"+to_string(g.quantity);
    return "No. "+to_string(g.slot+1)+"   "+to_string(g.slots)+(g.slots==1?" slot":" slots");
}
string detail_line(const string& s,size_t n){
    if(s.size()<=n)return s;
    auto end=s.rfind(' ',n-3);
    return s.substr(0,end==string::npos?n-3:end)+"...";
}
} // namespace

void View::shortcut(const Journal& j,const Host* host){
    bool open=j.desk.open,enabled=j.desk.enabled;
    string title=open?(enabled?(j.frame.menu.link==Link::Preview?"Preview on":"Input on"):"Read only"):"Commands";
    if(j.x2)block(host,883,36,314,87,enabled);
    else{
        c.grad(883,48,314,76,enabled?0x38728e:0x444977,enabled?0x184269:0x161830);
        c.hgrad(883,48,314,2,p.mist,p.edge,210,77);
        c.hgrad(883,122,314,2,p.edge,p.mist,91,155);
    }
    int cy=j.x2?80:86;
    if(open){
        c.ring(931,cy,16,2,p.edge);
        c.disc(931,cy,10,enabled?0xa7ffde:0xa4b1c8);
    }else emblem(c,930,cy,24,3,gold);
    label(host,strong36,1070,cy+12,title,224,enabled?0xa7ffde:gold,Center);
}

void View::commands(const Journal& j,const Host* host){
    const auto& d=j.desk;
    const auto& f=j.frame;
    const auto& m=f.menu;
    const bool x2=j.x2,battle=f.mode==Mode::Battle,preview=m.link==Link::Preview;
    const bool equipped=d.section==Section::Gear;
    const bool lab=m.link==Link::Lab;
    const auto options=d.choices(f);
    const bool selected=unsigned(d.selected)<options.size();
    Choice choice=selected?options[d.selected]:Choice{};
    const bool target=d.stage==Stage::Target,enemies=target&&choice.aim==Aim::Enemy;
    const bool review=d.stage==Stage::Check||d.pending(),permission=d.stage==Stage::OptIn;
    const Color muted=0xb2bcca,green=0x98ffd3,red=0xffaa99;
    const auto name=[&](int i){return actor_name(f,i);};
    const auto gear=[&](int i){
        return i>=0&&i<f.loadout.gear_count?gear_names.name(host,f.game,f.loadout.gear[i]):string("Empty");
    };
    const auto caption=[&](const Choice& row)->string{
        switch(row.effect){
            case Effect::Dress:return role_name(row.index);
            case Effect::Equip:return gear(row.index);
            case Effect::Switch:return name(row.index);
            case Effect::Move:return row.key==Key::Up?"Move up":row.key==Key::Down?"Move down":"Cancel menu";
            default:return effect_name(row.effect);
        }
    };
    const auto detail=[&](const Choice& row)->string{
        if(row.reason)return row.reason;
        if(row.effect==Effect::Equip){
            const auto& g=f.loadout.gear[row.index];
            return g.wearer>=0?name(g.wearer)+"  "+to_string(g.slot+1):piece_label(g);
        }
        if(row.effect==Effect::Remove)return gear(row.index);
        if(row.effect==Effect::Dress)return "Linked";
        if(row.effect==Effect::Switch)return to_string(f.party[row.index].hp)+" HP";
        if(row.effect==Effect::Move)return row.key==Key::Back?"B":"Row "+to_string(row.index+1);
        if(d.section==Section::Items)return "x "+to_string(f.loadout.items[row.index].quantity);
        return row.price?to_string(row.price)+" MP":aim_label(row.aim);
    };
    const auto plate=[&](int x,int y,int w,int h,bool lit=false){
        if(x2)block(host,x,y,w,h,lit);
        else{
            c.grad(x,y,w,h,lit?0x437baf:0x393e68,lit?0x23386b:0x151731,229,245);
            c.hgrad(x,y,w,2,p.mist,p.edge,lit?229:140,69);
            c.fill(x,y+h-2,w,2,lit?p.mist:ink,169);
        }
    };
    const char* names[]={"Battle","Items","Gear",x2?"Grid":"Switch"};
    for(int i=0;i<4;i++){
        bool active=int(d.section)==i;
        int x=43+201*i;
        plate(x,159,198,84,active);
        if(active)pointer(x2,host,x+21,201,1,true);
        label(host,strong32,x+(active?113:99),214,names[i],active?149:174,
              active?gold:d.idle()?white:muted,Center);
    }
    if((d.idle()||enemies)&&d.pages(f)>1){
        pointer(x2,host,912,201,-1);
        pointer(x2,host,1147,201,1);
        label(host,strong32,1030,213,fraction(d.page+1,d.pages(f)),145,white,Center);
    }else{
        const char* mode=permission?"Consent":d.pending()?"Waiting":review?"Review":target?"Target":
            !battle?"Field":x2?"Active time":"Turn order";
        label(host,strong32,1034,214,mode,284,p.mist,Center);
    }

    const auto footer=[&](string one,string two,string action,bool warn=false){
        window(c,p,43,808,1154,130);
        plate(43,808,200,130);
        pointer(x2,host,75,873,-1,true);
        label(host,strong32,157,885,d.idle()?"Back":d.pending()?"Stop":"Cancel",143,gold,Center);
        int width=action.empty()?888:629;
        label(host,strong32,267,861,detail_line(one,action.empty()?58:42),width,warn?red:gold);
        label(host,body28,267,905,detail_line(two,action.empty()?67:48),width,p.mist);
        if(!action.empty()){
            plate(918,808,279,130,true);
            label(host,strong36,1058,885,action,235,gold,Center);
        }
    };
    if(permission){
        window(c,p,43,256,1154,537);
        emblem(c,620,353,54,3,gold);
        label(host,display55,620,473,preview?"Try the controls":"Test a single input",1030,white,Center);
        label(host,body38,620,562,preview?"Changes apply only to this sample party.":
              "Use a copied save in the test app.",1030,p.mist,Center);
        label(host,body34,620,628,preview?"The preview has no connection to a running game.":
              "Only one cursor step or Back can be sent.",1040,p.mist,Center);
        label(host,body34,620,693,"Leaving Commands switches input off.",1050,gold,Center);
        footer(preview?"Practice mode":"Device test",preview?"Select a scene again to reset it.":"Watch the game menu for a response.",
               preview?"Enable":"Arm once");
        return;
    }
    const bool active=d.actor>=0&&d.actor<f.count;
    const int old=equipped?worn(f,d.actor,d.slot):-1;
    string category=d.section==Section::Battle?
        (!battle?"Battle commands":active?name(d.actor)+(x2?"   ATB":"   CTB"):"Waiting for turn"):
        d.section==Section::Items?"Inventory":d.section==Section::Formation?(x2?"Garment Grid":"Reserves"):
        x2?"Accessory "+to_string(d.slot+1):d.slot?"Armor":"Weapon";
    if(enemies)category="Choose an enemy";
    else if(target)category="Choose an ally";
    else if(review)category="Check selection";
    if(d.idle()&&equipped)plate(43,254,519,89);
    else window(c,p,43,254,519,89);
    label(host,strong36,68,311,category,equipped&&d.idle()?233:461,gold);
    if(equipped&&d.idle()){
        label(host,body28,494,309,"Change slot",156,white,Right);
        pointer(x2,host,531,298,1,true);
    }
    window(c,p,575,254,622,89);
    bool more=(d.idle()||(target&&!enemies))&&d.ally_pages(f)>1;
    label(host,strong36,599,311,d.allies?"Reserves":battle?"Front line":"Party",280,gold);
    if(more){
        label(host,body28,1123,307,d.allies?"Next allies":"Reserves",215,white,Right);
        pointer(x2,host,1162,298,1,true);
    }else{
        string context=preview?"Sample":lab?"Test build":"Read only";
        if(battle&&m.window==controls::Window::Queued)context="Queued";
        label(host,body28,1169,307,context,236,p.mist,Right);
    }
    for(int row=0;row<3;row++){
        const int i=d.allies*3+row;
        if(i>=f.count)break;
        auto& ally=f.party[i];
        bool selected_ally=(target||review)&&choice.aim==Aim::Ally;
        bool lit=selected_ally?i==d.target:i==d.actor;
        const int y=348+row*150;
        window(c,p,575,y,622,144);
        c.hgrad(577,y+2,205,140,lit?gold:p.bloom,p.field,lit?127:60,0);
        row_portrait(ally,578,y+142,70,host);
        if(lit){
            c.fill(575,y+1,4,142,gold);
            pointer(x2,host,590,y+74,1,true);
        }
        const char* hold=target&&!enemies?ally_error(f,choice.effect,i):nullptr;
        string tag=hold?hold:!ally.hp?"KO":
            (ally.conditions&&!(ally.conditions&controls::Unknown))?condition_name(ally.conditions):
            ally.status?ally.status:!ally.active?"Reserve":battle&&i==m.actor?"Acting":"";
        label(host,strong36,728,y+39,name(i),191,lit?gold:white);
        label(host,body28,1171,y+38,tag,238,hold||!ally.hp?red:p.mist,Right);
        for(int n=0;n<2;n++){
            const int base=y+79+n*42;
            auto value=n?ally.mp:ally.hp,limit=n?ally.max_mp:ally.max_hp;
            Color tint=x2?(n?green:gold):(n?0xd7b7ff:green);
            if(!menu_labels::stats[x2][n].draw(c,menu,host,731,base-21,23))
                label(host,strong26,731,base,n?"MP":"HP",51,tint);
            int delta=n?j.recent[i].mp.amount:j.recent[i].hp.amount;
            if(delta)label(host,strong26,785,base,(delta>0?"+":"")+to_string(delta),112,delta>0?green:red);
            label(host,strong29,1171,base,fraction(value,limit),259,white,Right);
            bar(c,731,base+7,440,6,limit?float(value)/limit:0,tint);
        }
    }
    const string who=name(d.actor);
    const auto explanation=[&]{
        if(choice.reason)return string(choice.reason);
        if(choice.effect==Effect::Equip){
            auto& selected_gear=f.loadout.gear[choice.index];
            if(selected_gear.wearer>=0)return "Swap with "+name(selected_gear.wearer)+" in slot "+to_string(selected_gear.slot+1)+".";
            return "Replaces "+gear(old)+".";
        }
        return string(description(choice.effect));
    };
    if(review||(target&&!enemies)){
        window(c,p,43,348,519,447);
        c.hgrad(46,350,513,95,p.bloom,p.abyss,118,0);
        label(host,strong40,68,413,caption(choice),465,white);
        label(host,strong32,68,486,who,222,gold);
        label(host,body28,535,486,detail(choice),228,p.mist,Right);
        c.hgrad(68,514,467,2,p.edge,p.edge,150,53);
        string subject=target?"Tap an ally":choice.aim==Aim::Enemy&&unsigned(d.target)<m.enemies.size()&&m.enemies[d.target]?
            m.enemies[d.target]:choice.aim==Aim::Ally||choice.effect==Effect::Switch?name(d.target):
            choice.effect==Effect::Move?detail(choice):aim_label(choice.aim);
        if(equipped)subject=x2?"Accessory "+to_string(d.slot+1):d.slot?"Armor":"Weapon";
        label(host,body28,68,568,equipped?"Slot":"Target",137,p.mist);
        label(host,strong36,535,571,subject,314,gold,Right);
        if(equipped){
            const auto& piece=f.loadout.gear[choice.index];
            label(host,body28,68,627,"Now",123,p.mist);
            label(host,strong32,535,628,gear(old),336,white,Right);
            if(x2){
                auto description=gear_names.detail(host,f.game,piece);
                label(host,body28,68,696,detail_line(description,36),455,white);
                if(piece.wearer>=0&&choice.effect==Effect::Equip)
                    label(host,body28,68,754,"From "+name(piece.wearer)+"   Slot "+to_string(piece.slot+1),458,gold);
            }else{
                const AbilityPair compare(old>=0?&f.loadout.gear[old]:nullptr,piece);
                label(host,body28,68,690,"Abilities gained   "+to_string(compare.different[1]),440,green);
                label(host,body28,68,749,"Abilities lost   "+to_string(compare.different[0]),440,
                      compare.different[0]?red:p.mist);
            }
        }else{
            label(host,body31,68,659,detail_line(explanation(),35),461,p.mist);
            if(choice.price&&active)
                label(host,strong32,68,737,"MP after   "+to_string(int(f.party[d.actor].mp)-choice.price),439,gold);
            else if(choice.effect==Effect::Dress&&active)
                label(host,strong29,68,737,string("From   ")+(f.party[d.actor].status?f.party[d.actor].status:"--"),441,gold);
            else if(d.section==Section::Items)
                label(host,strong29,68,737,"Remaining after use   "+to_string(f.loadout.items[choice.index].quantity-1),443,gold);
        }
    }else{
        int count=0;
        for(int i=0;i<orders::Desk::rows;i++){
            const int pos=d.page*orders::Desk::rows+i;
            const int y=348+90*i;
            bool lit=!enemies&&pos==d.selected;
            if(enemies?(unsigned(pos)>=m.enemies.size()||!m.enemies[pos]):unsigned(pos)>=options.size())continue;
            ++count;
            const auto option=enemies?Choice{}:options[pos];
            const string text=enemies?m.enemies[pos]:caption(option);
            const string note=enemies?"Enemy "+to_string(pos+1):detail(option);
            const int width=note.size()>10?213:157;
            plate(43,y,519,86,lit);
            if(lit)pointer(x2,host,65,y+43,1,true);
            int start=lit?98:69;
            label(host,strong32,start,y+55,text,519-start-width,option.reason?muted:lit?gold:white);
            label(host,body28,540,y+55,note,width,option.reason?red:p.mist,Right);
        }
        if(!count){
            window(c,p,43,348,519,447);
            emblem(c,302,479,45,equipped?3:d.section==Section::Items?12:0,p.edge);
            const string empty=equipped?"No changes":d.section==Section::Items?"No recovery items":
                d.section==Section::Formation?(x2?"No open link":"No reserves"):
                !battle?"Field party":m.link==Link::Off?"Battle controls":"Waiting for a turn";
            label(host,strong36,303,602,empty,475,white,Center);
            string reason=d.section==Section::Battle?(!battle?"Available during battle.":m.link==Link::Off?"Desktop preview only.":"Open a battle command menu."):
                equipped?"Choose an ally or another slot.":d.section==Section::Items?"Check the inventory in Loadout.":
                x2?"Requires a verified grid link.":"Check the party formation.";
            label(host,body28,303,668,reason,468,p.mist,Center);
        }
    }
    if(d.pending()){footer(preview&&battle&&x2?"Action queued":"Waiting for the game",
                           preview?"Waiting for the sample result.":"No automatic retry.","");return;}
    if(review){
        const string action=!preview&&!lab?"":!d.enabled?"Enable":choice.effect==Effect::Remove?"Remove":
            choice.effect==Effect::Equip&&f.loadout.gear[choice.index].wearer>=0?"Swap":choice.effect==Effect::Equip?"Equip":
            d.section==Section::Items?"Use":"Confirm";
        footer(explanation(),!preview&&!lab?"Read only on this build.":d.enabled?
               (preview?"Confirm in this sample party.":"One press. Input then switches off."):"Enable controls to continue.",action);
    }else if(target){
        footer(d.notice==Notice::Locked?"That ally is not eligible.":caption(choice),
               enemies?"Choose one enemy on the left.":"Choose a valid ally on the right.","",d.notice==Notice::Locked);
    }else if(d.notice!=Notice::None){
        footer(notice_text(d.notice),choice.reason?choice.reason:!d.enabled?"Controls are off.":"Make another selection.","",
               d.notice!=Notice::Observed&&d.notice!=Notice::Moved&&d.notice!=Notice::Closed);
    }else if(selected){
        footer(caption(choice),explanation(),choice.reason?"":"Review");
    }else if(battle&&m.link==Link::Off&&d.section==Section::Battle){
        footer("Read only on this build.","No game input is sent.","");
    }else if(battle&&!preview&&d.section==Section::Battle){
        string text=active?who+"    Row "+fraction(m.cursor+1,m.rows):"No verified command menu";
        if(m.code>=0){
            char code[20];std::snprintf(code,sizeof code,"    ID %04X",unsigned(m.code));
            text+=code;
        }
        footer(text,lab?"Arm one cursor step with the top switch.":"Watch the cursor here as you use the controller.","");
    }else{
        const string line=equipped?who+"    "+gear(old):battle&&active?who+"    "+(x2?"Active time":"Current turn"):
            d.section==Section::Items?"Recovery items":category;
        footer(line,d.enabled?"Select an action to review it.":preview?"Tap Read only to try the controls.":
               "Review only. Play with the controller.","");
    }
}
} // namespace spira::ui
