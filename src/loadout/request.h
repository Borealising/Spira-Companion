#pragma once

#include "live.h"

namespace spira::loadout {

// A request describes a selection on the companion. It never authorizes
// writing a save, sending a macro or assuming that the game accepted it.
enum class Operation : uint8_t { None, Use, Equip, Remove };
struct Request {
    Operation op = Operation::None;
    Game game = Game::Unknown;
    int index = -1;       // Row in the sampled item or equipment array.
    int member = -1;      // Party row. -1 means a party-wide recovery item.
    int slot = -1;        // X weapon/armor or X-2 accessory 1/2, zero based.
    uint16_t id = 0;
    int previous = -1;    // Gear row previously equipped in that slot.
};

enum class Result : uint8_t { Waiting, Partial, Applied, Changed };

// A null reason means this particular target can benefit.
bool party_item(uint16_t id);
const char* target_error(const Frame&,uint16_t id,int member);
const char* check(const Frame&,const Request&);
bool same_session(const Frame&,const Frame&);
bool unchanged(const Frame&,const Frame&,const Request&);
Result readback(const Frame& before,const Frame& current,const Request&);
} // namespace spira::loadout
