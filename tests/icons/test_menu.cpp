#include "icons/menu.h"
#include "icons/surface.h"

#include <array>
#include <cassert>
#include <climits>
#include <cstring>
#include <vector>

namespace {
using Byte = std::uint8_t;
using Pixel = std::uint32_t;
using spira::icons::Format;
using spira::icons::Menu;
using spira::icons::MenuSheet;
using Rect = spira::icons::MenuRect;
constexpr Pixel black = 0xff000000, red = 0xff0000ff, green = 0xff00ff00;
constexpr Pixel blue = 0xffff0000, yellow = 0xff00ffff;
constexpr unsigned payload = 1024 * 1024;

// Only the requested directory record is present. Blocks use synthetic
// endpoint colors, with known locations in the two 512-pixel vertical bands.
struct Source {
    EdenDsmodHostApi host{};
    std::vector<Byte> bytes;
    unsigned body = 0, calls = 0;
    unsigned row, blocks;
    const unsigned header;
    bool mounted = true, sequel;

    void put(unsigned at, unsigned value) {
        for (unsigned i = 0; i < 4; ++i) bytes[at + i] = Byte(value >> (8 * i));
    }
    void block(unsigned address, unsigned rgb565, unsigned a = 255) {
        const auto at = body + header + address;
        bytes[at] = Byte(a);
        put(at + 8, rgb565);
    }
    Source(bool x2, unsigned slot, const char* name, unsigned head = 3149, unsigned rows = 1024,
           unsigned columns = 1024, Format format = Format::BC3)
        : header(head), sequel(x2) {
        const bool bc1 = format == Format::BC1;
        const bool raw = format == Format::BGRA8;
        const unsigned payload = raw ? (columns == 408 ? 416 * 384 * 4 : rows * columns * 4)
                                     : rows * columns / (bc1 ? 2 : 1);
        host.userdata = this;
        host.read_romfs = read;
        host.get_i64 = query;
        const unsigned count = slot + 1;
        row = 16 + 32 * (count + slot);
        const unsigned index = 16 + 64 * count;
        const unsigned span = 4 + std::strlen(name) + 1;
        blocks = index + span;
        body = blocks + 2 * ((payload + header + 65535) / 65536);
        bytes.resize(body + header + payload);
        std::memcpy(bytes.data(), "SRYK", 4);
        put(4, body);
        put(8, count);
        put(row + 8, header + payload);
        put(row + 16, body);
        put(index, span);
        std::memcpy(&bytes[index + 4], name, span - 4);
        bytes[body - 2] = Byte(header + payload);
        bytes[body - 1] = Byte((header + payload) >> 8);
        std::memcpy(&bytes[body], "RYHP", 4);
        put(body + 80, payload);
        if (raw) {
            put(body + header - 174, columns);
            put(body + header - 170, rows);
            std::memcpy(&bytes[body + header - 43], "ARGB8", 5);
            return;
        }
        put(body + header - 173, columns);
        put(body + header - 169, rows);
        std::memcpy(&bytes[body + header - 42], bc1 ? "DXT1" : "DXT5", 4);
        if (bc1) return;

        // A GOB contains 16x32 BC3 pixels. The top row of the last GOB
        // in a 16-GOB column is block row 7, offset 192 + 16.
        constexpr unsigned last = 15 * 512 + 192 + 16;
        const unsigned top = (rows == 512 ? 0 : payload / 2) + last;
        block(top, 0xf800);
        bytes[body + header + top + 10] = 0x1f;
        bytes[body + header + top + 14] = 0x55; // blue in the second row
        block(top + 32, 0x07e0, 0);             // (4, 0) transparent green
        block(top + 256, 0x001f, 128);          // (8, 0) half-blue
        block(top + 8192, 0xffe0);              // (16, 0)
        if (rows > 512) {
            block(payload / 2, 0xf800);         // (0, 511)
            block(last, 0x07e0);                // (0, 512)
        }
        block(0, 0x07e0);                       // bottom left
        block(payload - 16, 0x001f);            // top right
        block(63 * 8192 + 256 + 32, 0xffe0);   // bottom right
    }
    static std::size_t read(void* user, const char* path, std::uint64_t offset,
                            void* dst, std::size_t size) {
        auto& s = *static_cast<Source*>(user);
        assert(s.mounted);
        assert(!std::strcmp(path, s.sequel ? "aoc:data/FFX2_Data.vbf" : "data/FFX_Data.vbf"));
        ++s.calls;
        if (!dst) return s.bytes.size();
        assert(size <= 65536 && offset <= s.bytes.size() && size <= s.bytes.size() - offset);
        std::memcpy(dst, &s.bytes[offset], size);
        return size;
    }
    static std::int64_t query(void* user, const char* key, std::int64_t) {
        auto& s = *static_cast<Source*>(user);
        assert(!std::strcmp(key, s.sequel ? "__source:aoc" : "__source:romfs"));
        return s.mounted;
    }
};

void check(Source& file, MenuSheet sheet) {
    Menu menu;
    std::array<Pixel, 64> pixels{};
    pixels.fill(black);
    const Rect unit{0, 0, 1, 1};
    auto draw = [&](Rect src, Rect dst, int opacity = 255) {
        return menu.draw(&file.host, sheet, src, pixels.data(), 8, 8, dst, opacity);
    };
    file.mounted = false;
    assert(!draw(unit, unit));
    file.mounted = true;
    const auto initial = pixels;
    for (auto r : {Rect{INT_MIN, 0, 1, 1}, Rect{1, INT_MAX, 3, 4},
                   Rect{1, 0, INT_MAX, 1}, Rect{2, 2, 1, INT_MIN}, Rect{0, 0, 0, 0}}) {
        assert(!draw(unit, r) && !draw(r, unit));
    }
    assert(!draw({1023, 0, 2, 1}, unit) && !draw(unit, {-1, 0, 1, 1}));
    assert(!draw(unit, unit, 0) && !draw(unit, unit, 256));
    assert(!menu.draw(nullptr, sheet, unit, pixels.data(), 8, 8, unit));
    assert(!menu.draw(&file.host, MenuSheet(-1), unit, pixels.data(), 8, 8, unit));
    assert(!menu.draw(&file.host, sheet, unit, pixels.data(), 8, INT_MAX, unit));
    assert(!menu.draw(&file.host, sheet, unit, nullptr, 8, 8, unit));
    assert(file.calls == 0 && pixels == initial);

    assert(draw({0, 0, 4, 4}, {2, 2, 4, 4}));
    const auto calls = file.calls;
    assert(calls && pixels[18] == red && pixels[26] == blue && pixels[17] == black);
    assert(draw({0, 511, 1, 2}, {6, 0, 1, 2}) && pixels[6] == red && pixels[14] == green);
    assert(draw({16, 0, 1, 1}, unit) && pixels[0] == yellow);
    assert(draw({1023, 0, 1, 1}, unit) && pixels[0] == blue);
    assert(draw({0, 1023, 1, 1}, unit) && pixels[0] == green);
    assert(draw({0, 0, 1024, 1024}, {-1023, -1023, 1024, 1024}) && pixels[0] == yellow);

    // Only the last destination pixel intersects the canvas. Use the largest
    // accepted spans in both axes to exercise the tap products.
    assert(draw({0, 0, 1024, 1024}, {-8191, -8191, 8192, 8192}) && pixels[0] == yellow);
    assert(!draw(unit, {0, 0, 8193, 1}) && !draw(unit, {0, 0, 1, 8193}));

    pixels.fill(black);
    assert(!draw({4, 0, 1, 1}, {0, 0, 8, 8}) && pixels == initial);
    assert(draw({3, 0, 2, 1}, {0, 0, 4, 1}));
    assert(pixels[0] == red && pixels[1] == (black | 191) && pixels[2] == (black | 64));
    assert(pixels[3] == black);
    // Half of this 2x2 sprite is transparent green. Its other two texels
    // are red and blue. Both axes interpolate, without any green fringe.
    assert(draw({3, 0, 2, 2}, {1, 1, 1, 1}) && pixels[9] == 0xff400040u);
    // A one-pixel crop must not sample either adjacent color or alpha.
    assert(draw({3, 0, 1, 1}, {2, 2, 4, 4}));
    assert(pixels[18] == red && pixels[21] == red && pixels[42] == red && pixels[45] == red);
    assert(draw({8, 0, 1, 1}, {7, 7, 4, 4}, 128) && pixels.back() == 0xff400000u);
    assert(draw({8, 0, 1, 1}, {-3, 5, 4, 4}) && pixels[40] == 0xff800000u);

    // Force both slot and pixel-budget eviction, then hit the same sheet again.
    for (int i = 1; i <= 40; ++i) assert(draw(unit, {0, 0, i, 1}));
    for (int i = 254; i <= 261; ++i) assert(draw(unit, {0, 0, i, i}));
    assert(draw({1023, 0, 1, 1}, unit) && pixels[0] == blue && file.calls == calls);

    const auto before = pixels;
    // Truncate the declared length by one byte while keeping all markers.
    file.put(file.row + 8, payload + file.header - 1);
    --file.bytes[file.body - 2];
    menu.clear();
    assert(!draw(unit, unit) && pixels == before);
    ++file.bytes[file.body - 2];
    file.put(file.row + 8, payload + file.header);
    for (auto at : {0u, 80u, file.header - 173, file.header - 169, file.header - 42}) {
        file.bytes[file.body + at] ^= 1;
        menu.clear();
        assert(!draw(unit, unit) && pixels == before);
        const auto miss = file.calls;
        file.bytes[file.body + at] ^= 1;
        assert(!draw(unit, unit) && file.calls == miss && pixels == before);
    }
    menu.clear();
    assert(draw(unit, unit) && pixels[0] == red);
}

void check_stone() {
    Source stone(true, 3873, "ffx-2_data/gamedata/ps3data/menu/menu_plate/tex/nvn/12288_19_0_0_256_256.dds.phyre",
                 3173, 512, 512, Format::BC1);
    const unsigned base = stone.body + stone.header;
    // BC1 uses 8-byte blocks and one band of 16 columns, each 32 pixels wide.
    constexpr unsigned left = 15 * 512 + 208, right = 15 * 8192 + 296;
    stone.put(base + left, 0xf800);
    stone.put(base + left + right, 0x07e0);
    stone.put(base, 0x001f);
    stone.put(base + right, 0xffe0);
    stone.put(base + left + 8 + 4, 0xffffffff); // Transparent block beside red.

    Menu menu;
    Pixel p = yellow;
    auto draw = [&](int x, int y) {
        return menu.draw(&stone.host, MenuSheet::X2Stone, {x, y, 1, 1}, &p, 1, 1, {0, 0, 1, 1});
    };
    assert(!draw(512, 0) && !draw(0, 512) && !stone.calls);
    // A mismatched codec must leave the destination alone.
    std::memcpy(&stone.bytes[base - 42], "DXT5", 4);
    assert(!draw(0, 0) && p == yellow);
    std::memcpy(&stone.bytes[base - 42], "DXT1", 4);
    menu.clear();
    assert(draw(0, 0) && p == red);
    const auto calls = stone.calls;
    assert(!draw(4, 0) && p == red);
    assert(draw(511, 0) && p == green);
    assert(draw(0, 511) && p == blue);
    assert(draw(511, 511) && p == yellow);
    assert(stone.calls == calls);
}

void check_raw(Source& file, MenuSheet sheet, bool pad) {
    const int w = pad ? 408 : 1024, h = pad ? 272 : 512;
    const unsigned at = file.body + file.header;
    // On the padded pad sheet the top row is row 15 of tile group 2.
    const unsigned high = pad ? 2 * 416 * 128 * 4 + 512 + 208
                              : 3 * 1024 * 128 * 4 + 15 * 512 + 208;
    const unsigned right = pad ? 25 * 8192 + 44 : 63 * 8192 + 300;
    file.put(at, 0xff0000ff);
    file.put(at + high, 0xffff0000);
    file.put(at + high + right, 0xff00ff00);
    Menu menu;
    Pixel p = yellow;
    auto draw = [&](int x, int y) {
        return menu.draw(&file.host, sheet, {x, y, 1, 1}, &p, 1, 1, {0, 0, 1, 1});
    };
    assert(!draw(w, 0) && !draw(0, h) && file.calls == 0);
    assert(draw(0, 0) && p == red);
    const auto calls = file.calls;
    assert(draw(w - 1, 0) && p == green && file.calls == calls);
    assert(draw(0, h - 1) && p == blue && file.calls == calls);
    for (auto offset : {80u, file.header - 174, file.header - 170,
                        file.header - 43, file.header - 39}) {
        file.bytes[file.body + offset] ^= 1;
        menu.clear();
        assert(!draw(0, 0) && p == blue);
        file.bytes[file.body + offset] ^= 1;
    }
}

void check_items() {
    // A single raw block with an invented item table. Row one contains
    // a bad icon ID and must never point into another row of the atlas.
    Source file(false, 28721, "ffx_ps2/ffx/master/new_uspc/battle/kernel/item.bin");
    constexpr unsigned table_size = 20 + 96 * 112 + 1;
    file.put(file.row + 8, table_size);
    file.bytes.resize(file.body + table_size);
    file.put(file.blocks, table_size);
    file.put(file.body + 8, 111 << 16);
    file.put(file.body + 12, (96 * 112 << 16) + 96);
    file.bytes[file.body + 40] = 22;
    file.bytes[file.body + 40 + 96] = 45;
    file.bytes[file.body + 40 + 111 * 96] = 44;
    Menu menu;
    assert(!menu.item_sprite(nullptr, 0) && !menu.item_sprite(&file.host, 112));
    file.mounted = false;
    assert(!menu.item_sprite(&file.host, 0) && !file.calls);
    file.mounted = true;
    assert(menu.item_sprite(&file.host, 0) == 22);
    const auto calls = file.calls;
    assert(!menu.item_sprite(&file.host, 1));
    assert(menu.item_sprite(&file.host, 111) == 44 && file.calls == calls);
    file.put(file.body + 8, (0x206f << 16) + 0x2000);
    menu.clear();
    assert(menu.item_sprite(&file.host, 0) == 22);
    file.bytes[file.body + 12] = 95;
    menu.clear();
    assert(!menu.item_sprite(&file.host, 0));
    file.bytes[file.body + 12] = 96;
    file.put(file.body + 8, (0x306f << 16) + 0x3000);
    menu.clear();
    assert(!menu.item_sprite(&file.host, 0));
}
}  // namespace

int main() {
    {
        Source x(false, 2635, "ffx_data/gamedata/ps3data/menu/nvn/pad_icon.dds.phyre",
                 3150, 272, 408, Format::BGRA8);
        Source x2(true, 3852, "ffx-2_data/gamedata/ps3data/menu/nvn/pad_icon.dds.phyre",
                  3150, 272, 408, Format::BGRA8);
        Source bag(false, 2549, "ffx_data/gamedata/ps3data/menu_us/nvn/icon.dds.phyre",
                   3150, 512, 1024, Format::BGRA8);
        check_raw(x, MenuSheet::XPad, true);
        check_raw(x2, MenuSheet::X2Pad, true);
        check_raw(bag, MenuSheet::XIcons, false);
        check_items();
    }
    Source a(false, 2548, "ffx_data/gamedata/ps3data/menu_us/nvn/battle.dds.phyre");
    Source b(false, 2550, "ffx_data/gamedata/ps3data/menu_us/nvn/meswin.dds.phyre");
    Source c(true, 3764, "ffx-2_data/gamedata/ps3data/menu_us/nvn/b_menu1.dds.phyre");
    Source d(true, 3765, "ffx-2_data/gamedata/ps3data/menu_us/nvn/b_menu2.dds.phyre");
    Source e(true, 3761, "ffx-2_data/gamedata/ps3data/menu_us/shape/tex/nvn/15872_19_0_0_256_256.dds.phyre", 3173);
    Source f(true, 3767, "ffx-2_data/gamedata/ps3data/menu_us/menu_plate/tex/nvn/12032_19_0_0_256_256.dds.phyre", 3173);
    Source shapes(true, 3838, "ffx-2_data/gamedata/ps3data/menu/shape/tex/nvn/15680_19_0_0_256_128.dds.phyre",
                  3165, 512);
    {
        Menu menu;
        std::array<Pixel, 17> pixels{};
        auto sprite = [&](int row, bool flip) {
            return menu.draw(&shapes.host, MenuSheet::X2Shapes, {0, row, 17, 1}, pixels.data(),
                             17, 1, {0, 0, 17, 1}, 255, flip);
        };
        assert(!sprite(512, false) && !shapes.calls);
        assert(sprite(0, false) && pixels.front() == red && pixels.back() == yellow);
        const auto before = shapes.calls;
        assert(sprite(0, true) && pixels.back() == red && pixels.front() == yellow);
        assert(shapes.calls == before);
        assert(sprite(511, false) && pixels.front() == green);
        // A scaled sprite too large for the cache. Clip all but its last
        // pixel and mirror the complete sprite, not just the visible part.
        for (bool flip : {false, true}) {
            assert(menu.draw(&shapes.host, MenuSheet::X2Shapes, {0, 0, 17, 1}, pixels.data(),
                             1, 1, {-4095, -63, 4096, 64}, 255, flip));
            assert(pixels[0] == (flip ? red : yellow));
        }
        assert(shapes.calls == before);
    }
    check_stone();
    check(a, MenuSheet::XBattle);
    check(b, MenuSheet::XWindow);
    check(c, MenuSheet::X2Battle1);
    check(d, MenuSheet::X2Battle2);
    check(e, MenuSheet::X2MenuA);
    check(f, MenuSheet::X2MenuB);

    // Different sheets can use the same source and destination rectangles.
    Menu menu;
    Pixel pixel = black;
    const Rect src{0, 1023, 1, 1}, dst{0, 0, 1, 1};
    d.block(0, 0xf800);
    assert(menu.draw(&a.host, MenuSheet::XBattle, src, &pixel, 1, 1, dst) && pixel == green);
    const unsigned calls = a.calls;
    assert(menu.draw(&d.host, MenuSheet::X2Battle2, src, &pixel, 1, 1, dst) && pixel == red);
    assert(menu.draw(&a.host, MenuSheet::XBattle, src, &pixel, 1, 1, dst) && pixel == green);
    assert(a.calls == calls);

    // Rotate out the first BC3 sheet. A warm crop still needs no I/O,
    // while a different crop from that sheet should load it once more.
    assert(menu.draw(&b.host, MenuSheet::XWindow, src, &pixel, 1, 1, dst));
    assert(menu.draw(&c.host, MenuSheet::X2Battle1, src, &pixel, 1, 1, dst));
    assert(menu.draw(&e.host, MenuSheet::X2MenuA, src, &pixel, 1, 1, dst));
    assert(menu.draw(&f.host, MenuSheet::X2MenuB, src, &pixel, 1, 1, dst));
    assert(menu.draw(&a.host, MenuSheet::XBattle, src, &pixel, 1, 1, dst) && pixel == green);
    assert(a.calls == calls);
    assert(menu.draw(&a.host, MenuSheet::XBattle, dst, &pixel, 1, 1, dst) && pixel == red);
    assert(a.calls > calls);
}
