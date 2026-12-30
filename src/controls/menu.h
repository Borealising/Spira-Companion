#pragma once
#include <array>
#include <cstdint>

namespace spira::controls {
// Only the desktop fixture advertises Preview. The installed module stays
// Off. Monitor and Lab are reserved for future device validation.
// A character index here always means the current Frame::party index.
enum class Link : uint8_t { Off, Monitor, Lab, Preview };
enum class Window : uint8_t { Closed, Field, Main, Sub, Target, Queued };
enum class Key : uint8_t { None, Up, Down, Back };
enum class Aim : uint8_t { None, Self, Ally, Enemy, Party, Enemies };
enum class Effect : uint8_t {
    Unknown, Attack, Defend, Fire, Cure, Cheer, Steal, ArmorBreak, Dance,
    Potion, HiPotion, Ether, Revive, Antidote, Soft, EyeDrops, EchoScreen,
    Equip, Remove, Switch, Dress, Move
};
enum class Outcome : uint8_t { None, Accepted, Miss, Refused, Interrupted };
enum Condition : unsigned { Poison=1, Stone=2, Dark=4, Silence=8, Sleep=16, Unknown=128 };

struct Skill {
    Effect effect=Effect::Unknown;
    Aim aim=Aim::None;
    int cost=-1;
    bool available=false;
    bool operator==(const Skill& o) const {
        return effect==o.effect && aim==o.aim && cost==o.cost && available==o.available;
    }
};

struct Menu {
    Link link=Link::Off;
    Window window=Window::Closed;
    // The raw code is for hardware correlation. Never map an unknown
    // entry to a skill, MP price or target just from its menu position.
    int actor=-1,cursor=-1,rows=0,code=-1;
    uint32_t target=0,turn=0;
    std::array<uint16_t,32> commands{}; // exact current rows, never guest pointers
    bool manual=false,paused=false,items=false,formation=false;
    std::array<Skill,12> skills{};
    std::array<const char*,8> enemies{};
    std::array<uint8_t,10> adjacent{}; // validated edges out of this sphere
    uint8_t equipped=0,removable=0;    // slots explicitly allowed by the game
    Outcome outcome=Outcome::None;
    uint32_t receipt=0;
    bool operator==(const Menu& o) const {
        return link==o.link && window==o.window && actor==o.actor &&
               cursor==o.cursor && rows==o.rows && code==o.code &&
               target==o.target && turn==o.turn && commands==o.commands && manual==o.manual && paused==o.paused &&
               items==o.items && formation==o.formation && skills==o.skills &&
               enemies==o.enemies && adjacent==o.adjacent && equipped==o.equipped &&
               removable==o.removable && outcome==o.outcome && receipt==o.receipt;
    }
};
} // namespace spira::controls
