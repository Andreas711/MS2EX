// Unit tests of the smooth display's parts that need no ROM: the picture taken apart and put together again, and the rhythm of
// the pictures. tools/check_smooth_display.py checks the whole of it on real play.

#include "mslug2/recomp/stage_data.h"
#include "mslug2/runtime/host_text.h"
#include "mslug2/runtime/smooth_display.h"
#include "mslug2/runtime/smooth_screen.h"
#include "mslug2/video/moving_picture.h"
#include "paint_scene.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <random>
#include <vector>

namespace {

using namespace mslug2;

int failures = 0;
void check(bool condition, const char* what, int line) {
    if (condition) return;
    ++failures;
    std::cerr << "smooth_tests.cpp:" << line << ": " << what << '\n';
}
#define CHECK(condition) check((condition), #condition, __LINE__)

constexpr int kWidth = video::kScreenWidth, kHeight = video::kScreenHeight;
using Picture = video::MovingPicture;

// Tiles full of noise; every other pixel or so is transparent.
class NoiseTiles final : public hal::TileSource {
public:
    explicit NoiseTiles(unsigned seed) {
        std::mt19937 random(seed);
        for (auto& byte : bytes_) byte = static_cast<std::uint8_t>(random() & random());
    }
    hal::SpriteTile sprite_tile(std::uint32_t code) override {
        const auto at = static_cast<std::size_t>(code * 64U % 60000U);
        return {bytes_.data() + at, bytes_.data() + at + 1000U};
    }
    const std::uint8_t* fix_tile(std::uint16_t code) override { return (code & 3U) != 0U ? nullptr : bytes_.data() + code * 8U; }

private:
    std::array<std::uint8_t, 65536> bytes_{};
};

struct Scene {
    std::unique_ptr<video::LspcState> state = std::make_unique<video::LspcState>();
    std::vector<std::uint16_t> palette = std::vector<std::uint16_t>(0x1000U);
};

Scene random_scene(unsigned seed) {
    Scene scene;
    std::mt19937 random(seed);
    for (auto& word : scene.palette) word = static_cast<std::uint16_t>(random());
    auto& vram = scene.state->vram;
    for (std::size_t i = 0; i < 0x7000U; ++i) vram[i] = static_cast<std::uint16_t>(random());
    for (std::size_t i = 0x7000U; i < 0x7500U; ++i) vram[i] = static_cast<std::uint16_t>(random() % 8U == 0U ? random() : 1U);
    for (std::size_t sprite = 0; sprite < 381U; ++sprite) {
        const bool chained = random() % 3U != 0U;
        vram[0x8000U + sprite] = static_cast<std::uint16_t>(random() % 2U ? random() : 0x0FFFU);
        vram[0x8200U + sprite] = static_cast<std::uint16_t>((random() % 512U) << 7U | (chained ? 0x40U : 0U) | random() % 34U);
        vram[0x8400U + sprite] = static_cast<std::uint16_t>((random() % 512U) << 7U);
    }
    scene.state->shadow = seed % 4U == 3U;
    return scene;
}

void take_apart(const Scene& scene, hal::TileSource& tiles, video::MovingPicture& picture) {
    video::ReferenceRenderer renderer;
    picture.clear();
    for (int line = video::kFirstVisibleLine - video::MovingPicture::kMargin; line < video::kVblankLine + video::MovingPicture::kMargin; ++line) {
        renderer.select_sprites(*scene.state, line);
        picture.add_line(renderer, *scene.state, scene.palette, tiles, line);
    }
    picture.read_places(*scene.state);
    picture.sort();
}

std::vector<std::uint32_t> exact(const Scene& scene, hal::TileSource& tiles) {
    std::vector<std::uint32_t> out;
    video::ReferenceRenderer renderer;
    video::LineIndices indices;
    for (int line = video::kFirstVisibleLine; line < video::kVblankLine; ++line) {
        renderer.select_sprites(*scene.state, line);
        renderer.draw_line(*scene.state, tiles, line, indices);
        for (const auto index : indices) out.push_back(video::palette_word_to_rgb(scene.palette[index], scene.state->shadow) | 0xFF000000U);
    }
    return out;
}

void test_unmoved_picture() {
    NoiseTiles tiles(1U);
    const auto picture = std::make_unique<video::MovingPicture>();
    for (unsigned seed = 0U; seed < 40U; ++seed) {
        const auto scene = random_scene(seed);
        take_apart(scene, tiles, *picture);
        const auto wanted = exact(scene, tiles);
        std::vector<std::uint32_t> drawn(wanted.size());
        picture->draw({}, {}, Picture::original(1), 1, 0, kHeight, drawn);
        CHECK(drawn == wanted);
        if (seed % 8U != 0U) continue;
        // Enlarged, and in parts of any height.
        const int scale = 2 + static_cast<int>(seed / 8U);
        const auto row = static_cast<std::size_t>(kWidth * scale);
        std::vector<std::uint32_t> large(row * static_cast<std::size_t>(kHeight * scale));
        for (int first = 0; first < kHeight * scale; first += 101) {
            const int last = std::min(first + 101, kHeight * scale);
            picture->draw({}, {}, Picture::original(scale), scale, first, last, std::span(large).subspan(static_cast<std::size_t>(first) * row, static_cast<std::size_t>(last - first) * row));
        }
        bool same = true;
        for (std::size_t i = 0U; i < large.size(); ++i)
            same = same && large[i] == wanted[i / row / static_cast<std::size_t>(scale) * static_cast<std::size_t>(kWidth) + i % row / static_cast<std::size_t>(scale)];
        CHECK(same);
    }
}

void test_moved_sprite() {
    // One strip of two tiles at (100, 50), and one that is only seen when it moves in from below.
    NoiseTiles tiles(2U);
    Scene scene;
    scene.palette[video::kBackdropColor] = 0x1234U;
    for (std::size_t i = 1U; i < 0x100U; ++i) scene.palette[i] = static_cast<std::uint16_t>(0x0F00U + i);
    auto& vram = scene.state->vram;
    std::fill(vram.begin() + 0x7000, vram.begin() + 0x7500, std::uint16_t{1U});     // no text
    const auto place = [&](std::size_t sprite, unsigned x, unsigned y, unsigned rows) {
        vram[0x8000U + sprite] = 0x0FFFU;
        vram[0x8200U + sprite] = static_cast<std::uint16_t>((0x200U - y) << 7U | rows);
        vram[0x8400U + sprite] = static_cast<std::uint16_t>(x << 7U);
        for (std::size_t tile = 0U; tile < rows; ++tile) vram[sprite * 64U + tile * 2U] = static_cast<std::uint16_t>(sprite * 8U + tile);
    };
    vram[0x8400U] = 400U << 7U;     // the chip shows sprite 0 without any rows
    place(5U, 100U, 50U + 16U, 2U);
    place(6U, 200U, 224U + 16U + 2U, 1U);
    const auto still = std::make_unique<video::MovingPicture>(), moved = std::make_unique<video::MovingPicture>();
    take_apart(scene, tiles, *still);
    CHECK(still->places()[5].x == 100 && still->places()[5].y == 66 && still->places()[5].rows == 2U);
    // Moved by whole pixels it is the picture with the sprite somewhere else.
    place(5U, 93U, 53U + 16U, 2U);
    place(6U, 200U, 224U + 16U - 9U, 1U);
    take_apart(scene, tiles, *moved);
    video::MovingPicture::Moves moves{};
    moves[5] = {-7.0F, 3.0F};
    moves[6] = {0.0F, -11.0F};
    std::vector<std::uint32_t> a(static_cast<std::size_t>(kWidth * kHeight) * 16U), b(a.size());
    still->draw(moves, {}, Picture::original(4), 4, 0, kHeight * 4, a);
    moved->draw({}, {}, Picture::original(4), 4, 0, kHeight * 4, b);
    CHECK(a == b);
    // A quarter pixel is one pixel of the enlarged picture.
    moves[5] = {-6.75F, 3.0F};
    still->draw(moves, {}, Picture::original(4), 4, 0, kHeight * 4, a);
    CHECK(a != b);
    bool shifted = true;
    for (std::size_t y = 0U; y < static_cast<std::size_t>(kHeight) * 4U; ++y)
        for (std::size_t x = 1U; x < 150U * 4U; ++x) shifted = shifted && a[y * kWidth * 4U + x] == b[y * kWidth * 4U + x - 1U];
    CHECK(shifted);
    // The other picture's sprite, moved back, is the same again.
    moves = {};
    moves[5] = {-1000.0F, 0.0F};
    moves[6] = {0.0F, -11.0F};
    const std::array<video::MovingPicture::Extra, 1> extra{{{moved.get(), 5U, 5U, {7.0F, -3.0F}}}};
    still->draw(moves, extra, Picture::original(4), 4, 0, kHeight * 4, a);
    moves[5] = {};
    still->draw(moves, {}, Picture::original(4), 4, 0, kHeight * 4, b);
    CHECK(a == b);
}

// Every pixel opaque, in color 15 of the sprite's palette.
class SolidTiles final : public hal::TileSource {
public:
    SolidTiles() { bytes_.fill(0xFFU); }
    hal::SpriteTile sprite_tile(std::uint32_t code) override { return code == 0U ? hal::SpriteTile{} : hal::SpriteTile{bytes_.data(), bytes_.data()}; }
    const std::uint8_t* fix_tile(std::uint16_t code) override { return code == 1U ? nullptr : bytes_.data(); }

private:
    std::array<std::uint8_t, 64> bytes_{};
};

constexpr int kMargin = 40, kWideWidth = kWidth + 2 * kMargin;       // of the views in these tests
constexpr Picture::View around(int margin, int scale) { return margin == 0 ? Picture::original(scale) : Picture::View{-margin * scale, (kWidth + 2 * margin) * scale, true}; }
constexpr std::uint32_t kBlack = 0xFF000000U;

// A picture of the chip, scroll planes and strips beside it, drawn wide.
struct WideScene : Scene {
    std::vector<video::ReferenceRenderer::Column> planes{};
    std::unique_ptr<video::LspcState> strips = std::make_unique<video::LspcState>();
    std::vector<std::uint16_t> behind{};
    std::vector<std::int16_t> left_edges{};
    std::unique_ptr<video::MovingPicture> picture = std::make_unique<video::MovingPicture>();
    const video::MovingPicture* before = nullptr;

    WideScene() {
        // Each palette has a colour of its own; the text is empty.
        for (std::size_t i = 0U; i < palette.size(); ++i) palette[i] = static_cast<std::uint16_t>(0x0111U * (i / 16U % 15U + 1U));
        palette[video::kBackdropColor] = 0x4F00U;
        std::fill(state->vram.begin() + 0x7000, state->vram.begin() + 0x7500, std::uint16_t{1U});
        state->vram[0x8400U] = 408U << 7U;
    }
    static std::uint16_t word(int y, unsigned rows) { return static_cast<std::uint16_t>((0x200U - static_cast<unsigned>(y + 16)) << 7U | rows); }
    // Tiles with the palette `color` at (x, y) of the picture.
    static void place(video::LspcState& chip, std::size_t sprite, int x, int y, unsigned rows, unsigned color) {
        chip.vram[0x8000U + sprite] = 0x0FFFU;
        chip.vram[0x8200U + sprite] = word(y, rows);
        chip.vram[0x8400U + sprite] = static_cast<std::uint16_t>((static_cast<unsigned>(x) & 0x1FFU) << 7U);
        for (std::size_t row = 0U; row < 32U; ++row) {
            chip.vram[sprite * 64U + row * 2U] = 1U;
            chip.vram[sprite * 64U + row * 2U + 1U] = static_cast<std::uint16_t>(color << 8U);
        }
    }
    void column(std::size_t sprite, int x, unsigned rows, unsigned color) {        // of a scroll plane, as the game has it
        const bool beside = x <= -16 || x >= kWidth;
        place(*state, sprite, x, 0, rows, color);
        planes.push_back({static_cast<std::uint16_t>(sprite), beside ? state->vram[0x8200U + sprite] : std::uint16_t{0U}});
        if (beside) state->vram[0x8200U + sprite] = word(0, 0U);
    }
    void strip(int x, int y, unsigned rows, unsigned color, std::size_t in_front) {
        left_edges.push_back(static_cast<std::int16_t>(x));
        behind.push_back(static_cast<std::uint16_t>(in_front));
        place(*strips, left_edges.size(), 0, y, rows, color);
    }
    std::vector<std::uint32_t> draw(hal::TileSource& tiles, int margin = kMargin, int scale = 1, const video::MovingPicture::Moves& moves = {}) {
        video::ReferenceRenderer renderer, other;
        picture->set_wide(true);
        picture->clear();
        picture->read_places(*state, planes);
        picture->set_strips(*strips, behind, left_edges);
        for (int line = video::kFirstVisibleLine - video::MovingPicture::kMargin; line < video::kVblankLine + video::MovingPicture::kMargin; ++line) {
            renderer.select_sprites(*state, line);
            picture->add_line(renderer, *state, palette, tiles, line);
            other.select_sprites(*strips, line);
            picture->add_strips(other, *strips, palette, tiles, line);
        }
        picture->sort(before);
        return again(around(margin, scale), scale, moves);
    }
    std::vector<std::uint32_t> again(Picture::View view, int scale, const video::MovingPicture::Moves& moves = {}) const {
        std::vector<std::uint32_t> out(static_cast<std::size_t>(view.width * kHeight * scale));
        picture->draw(moves, {}, view, scale, 0, kHeight * scale, out);
        return out;
    }
    std::uint32_t color(unsigned number) const { return video::palette_word_to_rgb(palette[number * 16U + 15U], false) | 0xFF000000U; }
    std::uint32_t backdrop() const { return video::palette_word_to_rgb(palette[video::kBackdropColor], false) | 0xFF000000U; }
};
std::uint32_t at(const std::vector<std::uint32_t>& wide, int x, int y, int scale = 1) {
    return wide[static_cast<std::size_t>(y * kWideWidth * scale + x + kMargin * scale)];
}

// Kept wide, the original's picture is still the same; drawn wide, all of it that its black columns do not cover.
void test_wide_middle() {
    NoiseTiles tiles(3U);
    for (unsigned seed = 0U; seed < 24U; ++seed) {
        WideScene scene;
        static_cast<Scene&>(scene) = random_scene(seed);
        const auto wanted = exact(scene, tiles);
        CHECK(scene.draw(tiles, 0) == wanted);
        const auto wide = scene.draw(tiles);
        bool same = true;
        for (int y = 0; y < kHeight; ++y)
            for (int x = 8; x < kWidth - 8; ++x) same = same && at(wide, x, y) == wanted[static_cast<std::size_t>(y * kWidth + x)];
        CHECK(same);
    }
}

void test_wide_sides() {
    SolidTiles tiles;
    WideScene scene;
    scene.place(*scene.state, 10U, -30, 100, 1U, 2U);       // the chip has it at 482
    scene.place(*scene.state, 11U, kWidth + 20, 100, 1U, 3U);
    // Two strips that the game left out: behind sprite 11, which covers the first, and in front of everything.
    scene.strip(kWidth + 12, 100, 1U, 4U, 11U);
    scene.strip(kWidth + 28, 100, 1U, 5U, video::MovingPicture::kPlaces - 1);
    auto wide = scene.draw(tiles);
    CHECK(at(wide, -31, 100) == scene.backdrop() && at(wide, -30, 100) == scene.color(2U) && at(wide, -15, 115) == scene.color(2U) && at(wide, -14, 100) == scene.backdrop());
    CHECK(at(wide, kWidth + 11, 100) == scene.backdrop() && at(wide, kWidth + 12, 100) == scene.color(4U) && at(wide, kWidth + 20, 100) == scene.color(3U));
    CHECK(at(wide, kWidth + 27, 100) == scene.color(3U) && at(wide, kWidth + 28, 100) == scene.color(5U) && at(wide, kWidth + 39, 116) == scene.backdrop());
    // The original's picture shows none of them, and strips move like all the others.
    const auto narrow = scene.draw(tiles, 0);
    CHECK(std::all_of(narrow.begin(), narrow.end(), [&](std::uint32_t color) { return color == scene.backdrop(); }));
    video::MovingPicture::Moves moves{};
    moves[static_cast<std::size_t>(video::MovingPicture::kPlaces)] = {-10.25F, 0.0F};       // the first strip
    wide = scene.draw(tiles, kMargin, 4, moves);
    CHECK(at(wide, (kWidth + 1) * 4 + 2, 400, 4) == scene.backdrop() && at(wide, (kWidth + 1) * 4 + 3, 400, 4) == scene.color(4U));
}

// The black columns at the edges go, but a wipe next to them goes on to the wide picture's edge.
void test_wide_text() {
    SolidTiles tiles;
    WideScene scene;
    scene.place(*scene.state, 10U, 0, 0, 14U, 2U);
    scene.place(*scene.state, 11U, kWidth - 16, 0, 14U, 3U);
    auto& vram = scene.state->vram;
    for (std::size_t row = 0U; row < 32U; ++row) vram[0x7000U + row] = vram[0x7000U + 39U * 32U + row] = 0U;
    scene.palette[15] = 0U;
    CHECK(scene.draw(tiles, 0)[100U * kWidth] == scene.color(0U));
    auto wide = scene.draw(tiles);
    CHECK(at(wide, 0, 100) == scene.color(2U) && at(wide, kWidth - 1, 100) == scene.color(3U) && at(wide, -1, 100) == scene.backdrop());
    // The wipe's cells beside the left column on lines 96 to 103: row 14 is the one that begins on beam line 112.
    vram[0x7000U + 32U + 14U] = 0x04E3U;
    wide = scene.draw(tiles);
    CHECK(at(wide, 8, 96) == scene.color(0U) && at(wide, 0, 96) == scene.color(0U) && at(wide, -kMargin, 103) == scene.color(0U));
    CHECK(at(wide, 0, 95) == scene.color(2U) && at(wide, 0, 104) == scene.color(2U) && at(wide, kWidth - 1, 96) == scene.color(3U));
    // Other text there does not go on.
    vram[0x7000U + 32U + 14U] = 0x1320U;
    wide = scene.draw(tiles);
    CHECK(at(wide, 8, 96) == scene.color(1U) && at(wide, 0, 96) == scene.color(2U) && at(wide, -kMargin, 96) == scene.backdrop());
    // The system ROM has another black cell in the outer columns; one that is not black stays.
    vram[0x7000U + 14U] = 0x0320U;
    wide = scene.draw(tiles);
    CHECK(at(wide, 0, 96) == scene.color(2U));
    vram[0x7000U + 14U] = 0x1320U;
    wide = scene.draw(tiles);
    CHECK(at(wide, 0, 96) == scene.color(1U));
}

// The game switches the columns of its scroll planes off beside the picture. The wide one shows them, up to where they end.
void test_wide_scenery() {
    SolidTiles tiles;
    const auto fill = [](WideScene& scene, int from, int to, unsigned rows) {
        std::size_t sprite = 20U;
        for (int x = from; x < to; x += 16) scene.column(sprite++, x, rows, 2U);
    };
    WideScene whole;
    fill(whole, -68, kWidth + 112, 14U);     // as far as it can be seen
    auto wide = whole.draw(tiles);
    CHECK(std::all_of(wide.begin(), wide.end(), [&](std::uint32_t color) { return color == whole.color(2U); }));
    CHECK(whole.picture->ends()[0].place < 0 && whole.picture->ends()[1].place < 0);
    // Nothing left of -20 and right of 332, but something stands there.
    WideScene ends;
    fill(ends, -20, kWidth + 12, 14U);
    ends.place(*ends.state, 100U, -36, 50, 1U, 3U);
    ends.place(*ends.state, 101U, kWidth + 4, 50, 1U, 3U);
    wide = ends.draw(tiles);
    CHECK(ends.picture->ends()[0].x == -20 && ends.picture->ends()[1].x == kWidth + 12);
    CHECK(at(wide, -21, 50) == kBlack && at(wide, -kMargin, 0) == kBlack && at(wide, -20, 10) == ends.color(2U));
    CHECK(at(wide, kWidth + 11, 50) == ends.color(3U) && at(wide, kWidth + 12, 50) == kBlack && at(wide, kWidth + kMargin - 1, kHeight - 1) == kBlack);
    // The end moves with the scenery.
    video::MovingPicture::Moves moves{};
    for (std::size_t sprite = 20U; sprite < 60U; ++sprite) moves[sprite] = {2.5F, 0.0F};
    wide = ends.draw(tiles, kMargin, 2, moves);
    CHECK(at(wide, -36, 20, 2) == kBlack && at(wide, -35, 20, 2) == ends.color(2U) && at(wide, (kWidth + 12) * 2 + 4, 20, 2) == ends.color(2U) && at(wide, (kWidth + 12) * 2 + 5, 20, 2) == kBlack);
    // A scene that shows the backdrop on as many lines inside of the picture has no end.
    WideScene open;
    fill(open, -20, 100, 14U);
    fill(open, 100, kWidth + 12, 3U);
    open.planes.clear();
    for (std::size_t sprite = 20U; sprite < 60U; ++sprite) if (open.state->vram[0x8000U + sprite] != 0U) open.planes.push_back({static_cast<std::uint16_t>(sprite), 0U});
    wide = open.draw(tiles);
    CHECK(open.picture->ends()[1].place < 0 && at(wide, kWidth + 20, 10) == open.backdrop());
    // The title has its letters on a scroll plane, before a background of sprites. Letters that fly over black are not a background.
    WideScene title;
    fill(title, 100, 180, 6U);
    for (std::size_t i = 0U; i < 20U; ++i) title.place(*title.state, 40U + i, static_cast<int>(i) * 16, 0, 14U, 2U);
    title.place(*title.state, 120U, -6, 100, 2U, 5U);
    (void)title.draw(tiles);
    CHECK(title.picture->ends()[0].place == 40 && title.picture->ends()[0].x == 0 && title.picture->ends()[1].x == kWidth);
    // It is not stretched: its background goes on, but neither the letters nor somebody who stands at the edge do.
    const auto whole_title = title.again(title.picture->best_view({}, 400, 1), 1);
    const auto title_at = [&](int x, int y) { return whole_title[static_cast<std::size_t>(y * 400 + x + 40)]; };
    CHECK(whole_title.size() == static_cast<std::size_t>(400 * kHeight) && title_at(-40, 10) == title.color(2U) && title_at(359, 110) == title.color(2U));
    CHECK(title_at(-3, 110) == title.color(5U) && title_at(-19, 110) == title.color(2U) && title_at(9, 110) == title.color(5U) && title_at(10, 110) == title.color(2U));
    WideScene letters;
    for (std::size_t i = 0U; i < 6U; ++i) letters.place(*letters.state, 20U + i, static_cast<int>(i) * 48, 20, 6U, 2U);
    (void)letters.draw(tiles);
    CHECK(letters.picture->ends()[0].place < 0 && letters.picture->ends()[1].place < 0);
    // Neither has one where large sprites stand, unless the end was there before they came.
    WideScene hidden;
    fill(hidden, -20, kWidth + 112, 14U);
    for (std::size_t i = 0U; i < 3U; ++i) hidden.strip(-36 - 16 * static_cast<int>(i), 0, 14U, 4U, 1U);
    wide = hidden.draw(tiles);
    CHECK(hidden.picture->ends()[0].place < 0 && at(wide, -21, 10) == hidden.color(4U));
    hidden.before = ends.picture.get();
    (void)hidden.draw(tiles);
    CHECK(hidden.picture->ends()[0].x == -20 && hidden.picture->ends()[1].place < 0);
}

class NoStorage final : public hal::Storage {
public:
    std::span<const std::uint8_t> p1_rom() const override { return {}; }
    std::span<const std::uint8_t> p2_rom() const override { return {}; }
    std::span<const std::uint8_t> sound_rom() const override { return {}; }
    std::span<const std::uint8_t> sample_rom() const override { return {}; }
    hal::TileSource& tiles() override { return tiles_; }

private:
    NoiseTiles tiles_{4U};
};

// The view shows what there is: the middle, or more of one side where the scenery ends on the other.
void test_view() {
    SolidTiles tiles;
    const auto view_of = [&tiles](int from, int to, int width, int scale, const Picture::Moves& moves = {}) {
        WideScene scene;
        std::size_t sprite = 20U;
        for (int x = from; x < to; x += 16) scene.column(sprite++, x, 14U, 2U);
        (void)scene.draw(tiles);
        const auto view = scene.picture->best_view(moves, width, scale);
        const auto shown = scene.again(view, scale, moves);
        CHECK(std::all_of(shown.begin(), shown.end(), [&](std::uint32_t color) { return color == scene.color(2U); }));      // never beyond the end
        return std::pair(view.left, view.width);
    };
    using Shown = std::pair<int, int>;
    CHECK(view_of(-80, 432, 400, 1) == Shown(-40, 400) && view_of(-80, 432, 448, 1) == Shown(-64, 448));
    CHECK(view_of(-32, 432, 400, 1) == Shown(-32, 400) && view_of(0, 432, 400, 1) == Shown(0, 400));       // a stage begins
    CHECK(view_of(-80, 352, 400, 1) == Shown(-48, 400) && view_of(-80, 320, 400, 1) == Shown(-64, 384));    // it ends; no more than there is
    CHECK(view_of(-16, 336, 400, 1) == Shown(-16, 352));
    CHECK(view_of(0, 320, 400, 1) == Shown(-40, 400) && view_of(0, 320, 448 * 3, 3) == Shown(-64 * 3, 448 * 3) && view_of(0, 320, 320, 1) == Shown(0, 320));       // painted for the screen
    // Enlarged it follows the scenery by parts of a pixel.
    Picture::Moves moves{};
    for (std::size_t sprite = 20U; sprite < 60U; ++sprite) moves[sprite] = {-0.75F, 0.0F};
    CHECK(view_of(-32, 432, 398 * 4, 4, moves) == Shown(-131, 398 * 4));
    // The game's text stays in the middle of the view.
    WideScene text;
    text.state->vram[0x7000U + 20U * 32U + 14U] = 0x1002U;      // on lines 96 to 103, 160 pixels from the left
    (void)text.draw(tiles);
    const auto shown = text.again({-10, 400, true}, 1);
    CHECK(shown[100U * 400U + 199U] == text.backdrop() && shown[100U * 400U + 200U] == text.color(1U) && shown[100U * 400U + 207U] == text.color(1U) && shown[100U * 400U + 208U] == text.backdrop());
}

void test_shape() {
    NoStorage storage;
    const auto session = std::make_unique<runtime::GameSession>(storage);
    const auto width = [&](bool wide, double shape, int scale) {
        const auto display = std::make_unique<runtime::SmoothDisplay>(*session, storage, nullptr, runtime::SmoothDisplay::Options{false, wide});
        if (shape != 0.0) display->set_shape(shape);
        return display->width(scale);
    };
    CHECK(width(false, 2.0, 1) == kWidth && width(false, 2.0, 4) == 4 * kWidth);
    CHECK(width(true, 0.0, 1) == 400 && width(true, 16.0 / 9.0, 1) == 398 && width(true, 16.0 / 9.0, 4) == 1593);
    CHECK(width(true, 1.0, 1) == kWidth && width(true, 4.0, 1) == runtime::SmoothDisplay::kWidest);     // stretched, then
}

void test_scale() {
    CHECK(runtime::filling_scale(1) == 3 && runtime::filling_scale(4) == 4 && runtime::filling_scale(9) == 5);
    CHECK(runtime::smooth_scale(0) == 1 && runtime::smooth_scale(3) == 3 && runtime::smooth_scale(5) == 5);
    CHECK(runtime::smooth_scale(6) == 3 && runtime::smooth_scale(8) == 4 && runtime::smooth_scale(9) == 3 && runtime::smooth_scale(10) == 5);
    CHECK(runtime::smooth_scale(7) == 7 && runtime::smooth_scale(13) == 8);
}

void test_steady_time() {
    std::mt19937 random(3U);
    runtime::SteadyTime time;
    time.set_rate(240.0);
    const double step = 1e9 / 240.0;
    double worst = 0.0, last = 0.0, average = 0.0;
    for (int i = 0; i < 5000; ++i) {
        // Up to 1.5 ms late, and slightly faster than the rate says.
        const double late = static_cast<double>(random() % 1500000U);
        const double at = time.at(static_cast<std::uint64_t>(1e9 + i * step * 0.999 + late));
        if (i > 200) {
            worst = std::max(worst, std::abs(at - last - step));
            average += (at - 1e9 - i * step * 0.999) / 4800.0;
        }
        last = at;
    }
    CHECK(worst < step / 20.0);
    CHECK(average > 0.0 && average < 1.6e6);
    // After a pause it does not pretend that nothing happened.
    CHECK(std::abs(time.at(static_cast<std::uint64_t>(last + 5e8)) - last - 5e8) < 1.0);
}

// A clock that only moves when somebody waits, and a screen that takes a picture at each refresh.
class Bench final : public hal::VideoOutput, public hal::Clock {
public:
    explicit Bench(double rate) : rate_(rate) {}
    bool present(const hal::FrameBuffer&, std::string_view) override { return true; }
    int scale(int) const override { return 1; }
    double refresh_rate() const override { return rate_; }
    bool wait_for_screen(bool wait) override { waits_ = wait; return rate_ > 0.0; }
    bool present_enlarged(std::span<const std::uint32_t>, int, int, std::string_view) override {
        const double extra = late_every != 0U && (shown.size() + 1U) % late_every == 0U ? 2.0 : 1.0;
        if (waits_) now_ = static_cast<std::uint64_t>((std::floor(static_cast<double>(now_) * rate_ / 1e9) + extra) * 1e9 / rate_) + 1U;
        shown.push_back(now_);
        return true;
    }
    std::uint64_t now_ns() override { return now_ += 1000U; }
    void sleep_until_ns(std::uint64_t deadline) override { now_ = std::max(now_, deadline); }
    void set_rate(double rate) { rate_ = rate; }
    std::vector<std::uint64_t> shown;
    std::size_t late_every = 0U;        // each of these pictures misses the screen's next one

private:
    double rate_;
    std::uint64_t now_ = 1000000000U;
    bool waits_ = false;
};

void test_rhythm(double screen, double wanted, double expected) {
    NoStorage storage;
    const auto session = std::make_unique<runtime::GameSession>(storage);
    const auto display = std::make_unique<runtime::SmoothDisplay>(*session, storage, nullptr);
    Bench bench(screen);
    hal::FramePacer pacer;
    std::uint64_t pictures = 0U;
    {
        runtime::SmoothScreen output(bench, bench, wanted);
        CHECK(std::abs(output.rate() - expected) < 0.01);
        for (int period = 0; period < 592; ++period) CHECK(output.show(*display, pacer.next_frame(bench), ""));     // ten seconds
        pictures = output.pictures();
    }
    CHECK(std::abs(static_cast<double>(pictures) - 10.0 * expected) < 12.0);
    CHECK(std::abs(static_cast<double>(bench.shown.back() - bench.shown.front()) - 1e10) < 5e7);
    // Evenly spread: never two at once and never a gap.
    bool even = true;
    for (std::size_t i = 1U; i < bench.shown.size(); ++i) {
        const auto apart = static_cast<double>(bench.shown[i] - bench.shown[i - 1U]) * expected / 1e9;
        even = even && apart > 0.5 && apart < 1.6;
    }
    CHECK(even);
}

// The window goes to another screen, or this one gets another rate.
void test_other_screen() {
    Bench bench(144.0);
    {
        runtime::SmoothScreen output(bench, bench, 0.0);
        CHECK(output.suits_screen());
        bench.set_rate(60.0);
        CHECK(!output.suits_screen());
        runtime::SmoothScreen still(bench, bench, 0.0, {}, false);      // a wide picture alone does not care
        bench.set_rate(144.0);
        CHECK(output.suits_screen() && still.suits_screen());
    }
}

// A screen that is hardly faster than the game, and a machine that misses some of its pictures: the game must not get slower.
void test_late_pictures() {
    NoStorage storage;
    const auto session = std::make_unique<runtime::GameSession>(storage);
    const auto display = std::make_unique<runtime::SmoothDisplay>(*session, storage, nullptr);
    const auto seconds = [&](bool leaves_out, std::size_t late_every) {
        Bench bench(60.0);
        bench.late_every = late_every;
        hal::FramePacer pacer;
        runtime::SmoothScreen output(bench, bench, 0.0);
        const auto begin = bench.now_ns();
        for (int period = 0; period < 5919; ++period) {
            bench.sleep_until_ns(bench.now_ns() + 3000000U);        // the period itself takes 3 ms
            const auto end = pacer.next_frame(bench);
            if (leaves_out && pacer.leave_out(bench, end)) continue;
            CHECK(output.show(*display, end, ""));
        }
        return static_cast<double>(bench.now_ns() - begin) / 1e9;
    };
    CHECK(seconds(false, 24U) > 101.5);         // 2.5 late pictures a second: what is lost comes back only at 0.8 a second
    CHECK(std::abs(seconds(true, 24U) - 100.0) < 0.1);
    CHECK(std::abs(seconds(true, 6U) - 100.0) < 0.1);
    CHECK(std::abs(seconds(true, 0U) - 100.0) < 0.1);
}

// Letters keep their dark edge, and a menu keeps its shape in the middle of any picture.
// The list of its parts gives the same picture: all sizes, moved sprites, sprites of another picture, narrow and wide.
void test_scene_list() {
    NoiseTiles tiles(5U);
    std::mt19937 random(11U);
    const auto picture = std::make_unique<Picture>(), other = std::make_unique<Picture>();
    video::Scene scene;
    std::size_t moved = 0U;
    for (unsigned seed = 0U; seed < 48U; ++seed) {
        const bool wide = seed % 2U != 0U;
        for (auto* const one : {picture.get(), other.get()}) {
            one->set_wide(wide);
            take_apart(random_scene(seed * 2U + (one == other.get() ? 1U : 0U)), tiles, *one);
            one->sort();
        }
        Picture::Actors actors;
        for (auto& actor : actors) actor = random() % 2U != 0U;
        picture->set_actors(actors);
        Picture::Moves moves{};
        std::vector<Picture::Extra> extra;
        for (std::size_t place = 0U; place < moves.size(); ++place) {
            if (seed >= 8U) moves[place] = {static_cast<float>(random() % 2000U) / 50.0F - 20.0F, static_cast<float>(random() % 1000U) / 50.0F - 10.0F};
            if (seed >= 16U && place < static_cast<std::size_t>(Picture::kPlaces) && random() % 20U == 0U)
                extra.push_back({other.get(), static_cast<std::uint16_t>(place), static_cast<std::uint16_t>(place), {static_cast<float>(random() % 100U) / 7.0F, -3.3F}});
        }
        const int scale = 1 + static_cast<int>(seed / 2U % 8U);
        const auto view = wide ? picture->best_view(moves, (330 + static_cast<int>(random() % 110U)) * scale + static_cast<int>(random() % static_cast<unsigned>(scale)), scale) : Picture::original(scale);
        std::vector<std::uint32_t> drawn(static_cast<std::size_t>(view.width * kHeight * scale));
        picture->draw(moves, extra, view, scale, 0, kHeight * scale, drawn);
        picture->read_scene(moves, extra, view, scale, scene);
        const auto painted = paint_scene(scene);
        CHECK(scene.width == view.width && scene.scale == scale);
        CHECK(painted == drawn);
        for (const auto& strip : scene.strips) moved += strip.kind == video::Scene::actor ? 1U : 0U;
        // A menu, which has its own place.
        const auto layer = std::make_unique<hal::FrameBuffer>();
        runtime::clear_layer(*layer);
        runtime::draw_box(*layer, 0, 10, 70, 30, 0x123456U);
        runtime::draw_box(*layer, 250, 190, 70, 34, 0x000000U);
        runtime::draw_layer(*layer, view.wide ? (view.width - kWidth * scale) / 2 : -view.left, view.width, scale, 0, kHeight * scale, drawn);
        runtime::put_layer(*layer, scene);
        CHECK(paint_scene(scene) == drawn);
    }
    CHECK(moved > 1'000U);
}

void test_menu_layer() {
    struct Letters final : hal::TileSource {
        std::array<std::uint8_t, 32> tile{};
        hal::SpriteTile sprite_tile(std::uint32_t) override { return {}; }
        const std::uint8_t* fix_tile(std::uint16_t code) override { return code == 0x300U + 'A' ? tile.data() : nullptr; }
    } letters;
    letters.tile[16] = 0x7FU;       // two pixels in the corner: the face and its edge
    const auto layer = std::make_unique<hal::FrameBuffer>();
    runtime::clear_layer(*layer);
    runtime::draw_text(*layer, letters, 0, 0, "a", 0x123456U);
    const auto edge = layer->pixels[1];
    CHECK(layer->pixels[0] == 0x123456U && edge != 0x123456U && (edge & 0xFF000000U) == 0U);
    runtime::draw_box(*layer, 319, 223, 1, 1, 0x00FF00U);
    constexpr std::uint32_t kBehind = 0xFF654321U;
    constexpr int kScale = 3, kWide = 400 * kScale, kLeft = 40 * kScale;
    std::vector<std::uint32_t> picture(static_cast<std::size_t>(kWide * kHeight * kScale), kBehind);
    runtime::draw_layer(*layer, kLeft, kWide, kScale, 0, kHeight * kScale, picture);
    const auto pixel = [&](int x, int y) { return picture[static_cast<std::size_t>(y * kWide + x)]; };
    CHECK(pixel(kLeft - 1, 0) == kBehind && pixel(kLeft, 0) == 0xFF123456U && pixel(kLeft + 2, 2) == 0xFF123456U && pixel(kLeft + 3, 2) == (edge | 0xFF000000U));
    CHECK(pixel(kLeft + 6, 0) == kBehind && pixel(kLeft, 3) == kBehind && pixel(kLeft + 960 - 1, kHeight * kScale - 1) == 0xFF00FF00U);
    CHECK(std::ranges::count(picture, kBehind) == static_cast<std::ptrdiff_t>(picture.size()) - 3 * kScale * kScale);
    // A part of it, and beyond the picture's edges.
    std::vector<std::uint32_t> part(static_cast<std::size_t>(100), kBehind);
    runtime::draw_layer(*layer, -1, 100, 1, 0, 1, part);
    CHECK(part[0] == (edge | 0xFF000000U) && part[1] == kBehind);
}

// Where a stage's map ends, the places after it keep old columns. The log knows which column belongs to a place, and the display
// leaves out the old ones, unless the plane is made to go round. The numbers are those of the boss of Mission 1.
void test_old_columns() {
    constexpr std::uint32_t kHouses = 0x100U, kSky = 0x120U, kLayer = 0xC538U;
    std::vector<std::uint8_t> p1(0x0CAD00U);
    const auto map_of = [&](std::uint32_t map, unsigned columns) { p1[map + 8U] = static_cast<std::uint8_t>(columns >> 8U); p1[map + 9U] = static_cast<std::uint8_t>(columns); };
    map_of(kHouses, 240U);
    map_of(kSky, 32U);
    map_of(0x0C7A66U, 33U);
    map_of(0x0CAC82U, 144U);

    auto ram = std::make_unique<recomp::CartridgeRam>();
    auto log = std::make_unique<recomp::SpriteLog>();
    log->beside_left = video::kWideLeft;
    log->beside_right = video::kWideRight;
    ram->sprites = log.get();
    const auto put = [&](std::uint32_t at, unsigned value) { ram->bytes[kLayer + at] = static_cast<std::uint8_t>(value >> 8U); ram->bytes[kLayer + at + 1U] = static_cast<std::uint8_t>(value); };
    std::vector<std::uint16_t> positions(recomp::SpriteLog::kPlaces);
    const auto emit = [&](unsigned window, unsigned origin, int x) {
        put(0x2EU, kHouses);        // the map, below 64 KiB
        put(0x34U, window);
        put(0x30U, origin);
        put(0x82U, static_cast<unsigned>(x) & 0xFFFFU);
        ram->bytes[kLayer + 0x80U] = 1U;
        for (std::uint32_t i = 0U; i < 32U; ++i) put(0x40U + i * 2U, 14U);
        (void)recomp::emit_stage_layers_lspc_in_work_ram(*ram, [&](std::uint16_t address, std::uint16_t word) {
            if (address >= 0x8400U && address < 0x8400U + positions.size()) positions[address - 0x8400U] = word;
        });
    };
    std::size_t first = 0U;
    emit(216U, 0U, -3520);
    while (first < log->planes.size() && !log->planes[first].used) ++first;
    CHECK(first + 32U <= log->planes.size());
    if (first + 32U > log->planes.size()) return;
    const auto old = [&](std::size_t i) { return runtime::shows_old_column(p1, log->planes[first + i], positions[first + i]); };
    CHECK(log->planes[first].map == kHouses && log->planes[first].column == 224 && log->planes[first + 15U].column == 239);
    CHECK(log->planes[first + 16U].column == 240 && positions[first + 16U] >> 7U == 320U && log->planes[first + 24U].column == 216);
    CHECK(!old(15U) && old(16U) && old(22U) && !old(24U));
    CHECK(positions[first + 23U] >> 7U == 432U && log->planes[first + 23U].column == 247 && !old(23U));     // at the left side already

    auto column = log->planes[first + 16U];
    const auto right = positions[first + 16U];
    const auto is_old = [&](std::uint32_t map, int number) { column.map = map; column.column = static_cast<std::int16_t>(number); return runtime::shows_old_column(p1, column, right); };
    CHECK(is_old(kHouses, 240) && !is_old(kHouses, 239) && !is_old(kHouses, -1));
    CHECK(!is_old(kSky, 32) && !is_old(kSky, 500) && !is_old(0x0C7A66U, 33) && !is_old(0x0CAC82U, 144));     // these go round
    CHECK(!is_old(0x0010C538U, 240) && !is_old(0xFFFFFFFFU, 240));      // no map in the ROM

    emit(78U, 116U, -1312);     // a map that has just taken the place of another, whose columns are still in the picture
    CHECK(log->planes[first + 14U].column == -38 && !old(14U));
}

}  // namespace

int main() {
    test_unmoved_picture();
    test_moved_sprite();
    test_wide_middle();
    test_wide_sides();
    test_wide_text();
    test_wide_scenery();
    test_view();
    test_old_columns();
    test_shape();
    test_menu_layer();
    test_scene_list();
    test_scale();
    test_steady_time();
    test_rhythm(240.0, 0.0, 240.0);
    test_rhythm(144.0, 0.0, 144.0);
    test_rhythm(60.0, 0.0, 60.0);
    test_rhythm(240.0, 120.0, 120.0);
    test_rhythm(0.0, 0.0, 240.0);
    test_late_pictures();
    test_other_screen();
    if (failures == 0) std::cout << "smooth_tests: all passed\n";
    return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
