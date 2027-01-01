#include "menu.h"

#include "archive.h"
#include "surface.h"

#include <algorithm>
#include <cstring>
#include <iterator>
#include <new>
#include <utility>

namespace spira::icons {
namespace {
using Byte = std::uint8_t;
using Pixel = std::uint32_t;
using Rect = MenuRect;

// Directory slots for the supported English builds. Archive also verifies
// the full path before reading a member from the player's program or add-on.
struct Source {
    bool sequel;
    unsigned slot;
    const char* path;
    std::size_t header = 3149;
    int width = 1024, height = 1024;
    Format format = Format::BC3;
};
constexpr Source sources[] = {
    {false, 2548, "ffx_data/gamedata/ps3data/menu_us/nvn/battle.dds.phyre"},
    {false, 2550, "ffx_data/gamedata/ps3data/menu_us/nvn/meswin.dds.phyre"},
    {true, 3764, "ffx-2_data/gamedata/ps3data/menu_us/nvn/b_menu1.dds.phyre"},
    {true, 3765, "ffx-2_data/gamedata/ps3data/menu_us/nvn/b_menu2.dds.phyre"},
    {true, 3761, "ffx-2_data/gamedata/ps3data/menu_us/shape/tex/nvn/15872_19_0_0_256_256.dds.phyre", 3173},
    {true, 3767, "ffx-2_data/gamedata/ps3data/menu_us/menu_plate/tex/nvn/12032_19_0_0_256_256.dds.phyre", 3173},
    {false, 2627, "ffx_data/gamedata/ps3data/menu/nvn/battle_kuang.dds.phyre", 3149, 2048},
    {true, 3838, "ffx-2_data/gamedata/ps3data/menu/shape/tex/nvn/15680_19_0_0_256_128.dds.phyre",
     3165, 1024, 512},
    {true, 3873, "ffx-2_data/gamedata/ps3data/menu/menu_plate/tex/nvn/12288_19_0_0_256_256.dds.phyre",
     3173, 512, 512, Format::BC1},
    {false, 2549, "ffx_data/gamedata/ps3data/menu_us/nvn/icon.dds.phyre",
     3150, 1024, 512, Format::BGRA8},
    {false, 2635, "ffx_data/gamedata/ps3data/menu/nvn/pad_icon.dds.phyre",
     3150, 408, 272, Format::BGRA8},
    {true, 3852, "ffx-2_data/gamedata/ps3data/menu/nvn/pad_icon.dds.phyre",
     3150, 408, 272, Format::BGRA8},
};
unsigned payload(const Source& source) {
    // Raw menu sheets use 64-byte columns and 128-row tile groups. In
    // particular, a 408 x 272 button sheet occupies 416 x 384 pixels.
    if (source.format == Format::BGRA8)
        return ((source.width + 15) & ~15) * ((source.height + 127) & ~127) * 4;
    return source.width * source.height / (source.format == Format::BC1 ? 2 : 1);
}

unsigned le32(const Byte* b) {
    return b[0] | b[1] << 8 | b[2] << 16 | unsigned(b[3]) << 24;
}

std::unique_ptr<Byte[]> load(const EdenDsmodHostApi& host, const Source& source) {
    Archive archive(host, source.sequel ? "aoc:data/FFX2_Data.vbf" : "data/FFX_Data.vbf");
    auto texture = archive.member(source.slot, source.path);
    const auto header = source.header;
    const auto* p = texture.bytes.get();
    const bool raw = source.format == Format::BGRA8;
    // The longer ARGB8 identifier moves the dimensions back one byte
    // relative to the start of the tiled payload.
    const auto dimensions = header - (raw ? 174 : 173);
    const char* codec = raw ? "ARGB8" : source.format == Format::BC1 ? "DXT1" : "DXT5";
    if (!p || texture.size != header + payload(source) || std::memcmp(p, "RYHP", 4) ||
        le32(p + 80) != payload(source) ||
        std::memcmp(p + dimensions + 131, codec, raw ? 5 : 4) ||
        le32(p + dimensions) != unsigned(source.width) ||
        le32(p + dimensions + 4) != unsigned(source.height)) return {};
    return std::move(texture.bytes);
}

// Align pixel centers at 1:1 and clamp both taps to the requested sprite.
// Transparent padding must not tint the result, nor may adjacent icons bleed in.
struct Tap { int offset; unsigned weight; };
Tap tap(int pos, int size, int output) {
    const int centered = int((2LL * pos + 1) * size * 128 / output) - 128;
    const int u = std::clamp(centered, 0, (size - 1) * 256);
    return {u / 256, unsigned(u & 255)};
}

Pixel sample(const Surface& image, int rows, Rect src, Tap u, Tap v) {
    const int x = src.x + u.offset, y = rows - 1 - src.y - v.offset;
    const auto top = image.pixel(x, y);
    if (!u.weight && !v.weight) return top;
    const int right = x + (u.weight != 0), bottom = y - (v.weight != 0);
    const Pixel colors[] = {top, image.pixel(right, y), image.pixel(x, bottom),
                            image.pixel(right, bottom)};
    const unsigned weights[] = {
        (256 - u.weight) * (256 - v.weight) * (colors[0] >> 24),
        u.weight * (256 - v.weight) * (colors[1] >> 24),
        (256 - u.weight) * v.weight * (colors[2] >> 24),
        u.weight * v.weight * (colors[3] >> 24),
    };
    const unsigned sum = weights[0] + weights[1] + weights[2] + weights[3];
    if (!sum) return 0;
    Pixel result = ((sum + 32768) >> 16) << 24;
    for (int shift = 0; shift < 24; shift += 8) {
        unsigned c = 0;
        for (int i = 0; i < 4; ++i) c += ((colors[i] >> shift) & 255) * weights[i];
        result |= ((c + sum / 2) / sum) << shift;
    }
    return result;
}

bool composite(Pixel& dst, Pixel src, int opacity) {
    const unsigned a = ((src >> 24) * opacity + 127) / 255;
    if (!a) return false;
    if (a == 255) {
        dst = src;
    } else {
        Pixel result = 0xff000000u;
        for (int shift = 0; shift < 24; shift += 8) {
            const unsigned c = (src >> shift) & 255, d = (dst >> shift) & 255;
            result |= ((c * a + d * (255 - a) + 127) / 255) << shift;
        }
        dst = result;
    }
    return true;
}
}  // namespace

void Menu::clear() { *this = Menu{}; }

unsigned Menu::item_sprite(const EdenDsmodHostApi* host, unsigned row) {
    if (!host || !host->read_romfs || row >= std::size(items)) return 0;
    if (!tried_items) {
        if (host->get_i64 && !host->get_i64(host->userdata, "__source:romfs", -1)) return 0;
        tried_items = true;
        Archive archive(*host, "data/FFX_Data.vbf");
        auto table = archive.member(28721, "ffx_ps2/ffx/master/new_uspc/battle/kernel/item.bin");
        constexpr unsigned header = 20, stride = 96, icon = 20;
        const unsigned rows = std::size(items), bytes = stride * rows;
        const auto* p = table.bytes.get();
        if (!p || table.size <= header + bytes || table.size > header + bytes + 65536) return 0;
        const unsigned first = le32(p + 8) & 0xffff;
        if ((first != 0 && first != 0x2000) || (le32(p + 8) >> 16) != first + rows - 1 ||
            le32(p + 12) != stride + (bytes << 16)) return 0;
        for (unsigned i = 0; i < rows; ++i) {
            const unsigned index = p[header + i * stride + icon];
            if (index >= 22 && index <= 44) items[i] = std::uint8_t(index);
        }
    }
    return items[row];
}

// Keep up to 4 MiB of tiled data. A mount that is still opening
// may become available on the next redraw. Remember absent
// or malformed members on mounted sources for the lifetime of the View.
const Byte* Menu::tiled(const EdenDsmodHostApi& host, MenuSheet id) {
    const auto& source = sources[unsigned(id)];
    for (const auto& sheet : sheets)
        if (sheet.id == id && sheet.bytes) return sheet.bytes.get() + source.header;
    if (host.get_i64 && host.get_i64(host.userdata,
        source.sequel ? "__source:aoc" : "__source:romfs", -1) == 0) return nullptr;

    // Wide frames and the item sheet each occupy two 1 MiB slots. Store
    // the owner first so rotation always evicts it before reusing either.
    const unsigned slots = (payload(source) + (1u << 20) - 1) >> 20;
    for (unsigned i = 0; i < slots; ++i)
        sheets[(next_sheet + i) % std::size(sheets)].bytes.reset();
    auto& slot = sheets[next_sheet];
    slot.bytes = load(host, source);
    if (!slot.bytes) {
        missing[unsigned(id)] = true;
        return nullptr;
    }
    slot.id = id;
    next_sheet = (next_sheet + slots) % std::size(sheets);
    return slot.bytes.get() + source.header;
}

bool Menu::draw(const EdenDsmodHostApi* host, MenuSheet id, Rect src, Pixel* rgba,
                int width, int height, Rect dst, int opacity, bool mirrored) {
    static_assert(std::size(sources) == sizeof(missing) / sizeof(missing[0]));
    const unsigned index = unsigned(id);
    if (!host || !host->read_romfs || !rgba || index >= std::size(sources) || missing[index] ||
        width <= 0 || height <= 0 || width > 8192 || height > 8192 ||
        src.w <= 0 || src.h <= 0 || src.x < 0 || src.y < 0 ||
        src.x > sources[index].width - src.w || src.y > sources[index].height - src.h ||
        dst.w <= 0 || dst.h <= 0 || dst.w > 8192 || dst.h > 8192 ||
        dst.x <= -dst.w || dst.y <= -dst.h || dst.x >= width || dst.y >= height ||
        opacity <= 0 || opacity > 255) return false;

    // X's wide lower detail strip, header and selected row must fit at
    // once. Its two 70,394-pixel inner bands otherwise miss on every
    // refresh of the report. Position and opacity do not affect this key.
    constexpr int budget = 320 * 1024; // 1.25 MiB of straight-alpha pixels
    const auto capacity = std::size(sprites);
    const auto size = dst.w * dst.h;
    const Pixel* cached = nullptr;
    for (unsigned i = 0; i < count; ++i) {
        const auto& s = sprites[(first + i) % capacity];
        if (s.sheet == id && s.src.x == src.x && s.src.y == src.y &&
            s.src.w == src.w && s.src.h == src.h && s.w == dst.w && s.h == dst.h) {
            cached = s.pixels.get();
            break;
        }
    }
    // A scaled sprite remains usable after its source sheet has rotated out.
    const auto& source = sources[index];
    const Surface image(cached ? nullptr : tiled(*host, id), payload(source),
                        source.width, source.height, source.format, 16);
    if (!cached && !image) return false;
    if (!cached && size <= budget / 2) {
        while (count == capacity || cached_pixels + size > budget) {
            auto& oldest = sprites[first];
            cached_pixels -= oldest.w * oldest.h;
            oldest = {};
            first = (first + 1) % capacity;
            --count;
        }
        std::unique_ptr<Pixel[]> pixels(new(std::nothrow) Pixel[size]);
        if (pixels) {
            for (int y = 0; y < dst.h; ++y) {
                const auto v = tap(y, src.h, dst.h);
                for (int x = 0; x < dst.w; ++x)
                    pixels[y * dst.w + x] = sample(image, source.height, src, tap(x, src.w, dst.w), v);
            }
            cached = pixels.get();
            sprites[(first + count) % capacity] = {id, src, dst.w, dst.h, std::move(pixels)};
            ++count;
            cached_pixels += size;
        }
    }

    const int right = std::min(dst.w, width - dst.x);
    const int bottom = std::min(dst.h, height - dst.y);
    bool drew = false;
    for (int y = std::max(0, -dst.y); y < bottom; ++y) {
        const auto v = tap(y, src.h, dst.h);
        auto* row = rgba + (dst.y + y) * width;
        for (int x = std::max(0, -dst.x); x < right; ++x) {
            const int u = mirrored ? dst.w - x - 1 : x;
            const auto color = cached ? cached[y * dst.w + u]
                                      : sample(image, source.height, src, tap(u, src.w, dst.w), v);
            drew |= composite(row[dst.x + x], color, opacity);
        }
    }
    return drew;
}
}  // namespace spira::icons
