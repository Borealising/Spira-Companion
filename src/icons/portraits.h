#pragma once
#include "circle.h"
#include "dsmod_module_abi.h"
#include <cstdint>
#include <memory>

namespace spira::icons {

// The same roster and job names select portraits and menu icons. The
// icon sheets use compact cell numbers and reserve zero for a miss.
unsigned equipment_sprite(const char* wearer, bool armor);
unsigned job_sprite(const char* dressphere);

// Owned by the DSMod image worker. No guest pointers or host handles persist.
class Portraits {
public:
    // Draw into a tightly packed RGBA8 canvas. Artwork is optional. On a miss
    // the canvas is unchanged, so the caller can draw a fallback initial or emblem.
    bool draw(const EdenDsmodHostApi* host, bool x2, const char* name,
              std::uint32_t* rgba, int width, int height, int cx, int cy, int radius,
              const char* status = nullptr, PortraitShape shape = PortraitShape::Circle);

private:
    struct Image {
        std::unique_ptr<std::uint32_t[]> pixels;
        int variant = -1;
        int extent = 0;
    };
    Image entries[10];
};
}  // namespace spira::icons
