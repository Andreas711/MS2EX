// Unit tests of the picture that is drawn without the original's video chip (recomp/game_picture.h, video/direct_picture.h).
// Synthetic data only: no ROM, no MAME, no window. Real play: tools/check_direct_picture.py.

#include "mslug2/recomp/game_picture.h"
#include "mslug2/recomp/stage_data.h"
#include "mslug2/video/direct_picture.h"
#include "mslug2/video/lspc.h"
#include "mslug2/video/reference_renderer.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <random>
#include <vector>

namespace {

using namespace mslug2;
using recomp::GamePicture;

int failures = 0;
void check(bool condition, const char* what, int line) {
    if (condition) return;
    ++failures;
    std::cerr << "direct_tests.cpp:" << line << ": " << what << '\n';
}
#define CHECK(condition) check((condition), #condition, __LINE__)

// Tile 0 is empty, like the original's; the others are full of noise.
class NoiseTiles final : public hal::TileSource {
public:
    NoiseTiles() {
        std::mt19937 random(5U);
        for (auto& byte : bytes_) byte = static_cast<std::uint8_t>(random() & random());
    }
    hal::SpriteTile sprite_tile(std::uint32_t code) override {
        if (code == 0U) return {empty_.data(), empty_.data()};
        const auto at = static_cast<std::size_t>(code * 64U % 60000U);
        return {bytes_.data() + at, bytes_.data() + at + 1000U};
    }
    const std::uint8_t* fix_tile(std::uint16_t code) override { return (code & 3U) != 0U ? nullptr : bytes_.data() + code * 8U; }

private:
    std::array<std::uint8_t, 65536> bytes_{};
    std::array<std::uint8_t, 64> empty_{};
};

// ROMs with drawings of random blocks, as the original has them.
struct Roms {
    std::vector<std::uint8_t> p1 = std::vector<std::uint8_t>(0x100000U), p2 = std::vector<std::uint8_t>(0x200000U);
    std::vector<std::uint32_t> drawings;
    explicit Roms(unsigned seed) {
        std::mt19937 random(seed);
        for (std::size_t i = 0U; i < recomp::kLspcPaletteFadeRampLutSize; ++i) p1[recomp::kLspcPaletteFadeRampLutOffset + i] = static_cast<std::uint8_t>(random() % 16U);
        std::size_t at = 0x100U;
        const auto word = [&](unsigned value) {
            p2[at++] = static_cast<std::uint8_t>(value >> 8U);
            p2[at++] = static_cast<std::uint8_t>(value);
        };
        for (int i = 0; i < 40; ++i) {
            drawings.push_back(0x100000U + static_cast<std::uint32_t>(at));
            const unsigned blocks = 1U + random() % 3U;
            p2[at++] = static_cast<std::uint8_t>(blocks);
            p2[at++] = static_cast<std::uint8_t>(random() % 4U << 4U);      // the tile numbers' highest bits
            for (unsigned block = 0U; block < blocks; ++block) {
                const unsigned columns = 1U + random() % 4U, tiles = 1U + random() % 9U;
                word(random() % 160U - 80U);
                word(random() % 160U - 80U);
                p2[at++] = static_cast<std::uint8_t>(columns);
                p2[at++] = static_cast<std::uint8_t>(tiles);
                for (unsigned tile = 0U; tile < columns * tiles; ++tile) word(1U + random() % 0xFFFFU);
            }
        }
    }
};

// A game that draws figures, seen by the video chip and by the description.
struct Game {
    std::unique_ptr<recomp::CartridgeRam> ram = std::make_unique<recomp::CartridgeRam>();
    std::unique_ptr<GamePicture> picture = std::make_unique<GamePicture>();
    std::unique_ptr<video::LspcState> chip = std::make_unique<video::LspcState>();
    std::size_t written = 0U, unfinished = 0U;
    Game() {
        ram->picture = picture.get();
        recomp::reset_lspc_sprite_buffers_in_work_ram(*ram);
        word(recomp::kLspcSpriteLayer0DescAddress, {33U, 120U, 33U, 33U, 33U});
        word(recomp::kLspcSpriteLayer1DescAddress, {200U, 290U, 200U, 200U, 200U});
    }
    void word(std::uint32_t address, std::initializer_list<unsigned> values) {
        for (const auto value : values) {
            ram->bytes[address & 0xFFFFU] = static_cast<std::uint8_t>(value >> 8U);
            ram->bytes[(address & 0xFFFFU) + 1U] = static_cast<std::uint8_t>(value);
            address += 2U;
        }
    }
    void draw(const Roms& roms, std::mt19937& random, unsigned figures) {
        for (unsigned i = 0U; i < figures; ++i) {
            // One after the other: within one expression each compiler has an order of its own.
            const auto full = random() % 3U == 0U;
            const unsigned palette = random() % 200U, flips = random() % 8U, width = full ? 0xFFU : random() % 256U, height = full ? 0xFFU : random() % 256U;
            const auto drawing = roms.drawings[random() % roms.drawings.size()];
            const unsigned x = random() % 420U - 50U, y = random() % 300U + 200U, depth = random() % 5U;
            CHECK(recomp::submit_lspc_metasprite_in_work_ram(*ram, roms.p1, roms.p2, drawing, static_cast<std::int16_t>(x), static_cast<std::int16_t>(y),
                static_cast<std::uint16_t>(palette << 8U | flips), static_cast<std::uint16_t>(width), static_cast<std::uint16_t>(height), static_cast<std::uint16_t>(depth)).valid);
        }
    }
    // The game sorts the list and puts tiles into places that are free already, and the rest follows while nothing is drawn.
    void show(const Roms& roms) {
        const auto staged = recomp::sort_and_stage_lspc_sprites_in_work_ram(*ram, roms.p2, 1U);
        const auto flushed = recomp::flush_lspc_sprites_vblank_in_work_ram(*ram, roms.p2, 1U);
        CHECK(staged.valid && flushed.valid);
        written = staged.vram_writes.size() + flushed.vram_writes.size();
        for (const auto& write : staged.vram_writes) chip->vram[write.address] = write.value;
        for (const auto& write : flushed.vram_writes) chip->vram[write.address] = write.value;
        // The original writes all 32 tiles of a strip, except when its count of strips, which begins with what the sorting left behind,
        // comes round to zero: then it leaves the old tiles under the figure. The description does not have them, so they are cleared here.
        for (const auto* writes : {&staged.vram_writes, &flushed.vram_writes})
            for (std::size_t i = 0U; i < writes->size();) {
                const unsigned strip = (*writes)[i].address >> 6U;
                std::size_t end = i;
                while (end < writes->size() && (*writes)[end].address >> 6U == strip) ++end;
                if (strip < 0x7000U >> 6U && end - i < 64U) {
                    std::fill_n(chip->vram.begin() + static_cast<std::ptrdiff_t>(strip * 64U + end - i), 64U - (end - i), std::uint16_t{0U});
                    ++unfinished;
                }
                i = end;
            }
    }
};

bool same_picture(const Game& game, const Roms& roms, hal::TileSource& tiles, video::DirectPicture& direct) {
    direct.read(*game.picture, roms.p1, roms.p2, {false, true});
    video::ReferenceRenderer renderer;
    video::LineIndices wanted, drawn, letters;
    bool same = true;
    for (int line = video::kFirstVisibleLine; line < video::kVblankLine; ++line) {
        renderer.select_sprites(*game.chip, line);
        renderer.draw_line(*game.chip, tiles, line, wanted);
        direct.draw_line(tiles, *game.chip, line, drawn);
        same = same && wanted == drawn;
        // In parts: painted one over the other they are the line.
        const auto spans = std::make_unique<video::DirectPicture::Spans>();
        drawn.fill(video::kBackdropColor);
        for (const auto& span : std::span(*spans).first(direct.read_line(tiles, *game.chip, line, *spans, letters)))
            for (int pixel = 0; pixel < 16; ++pixel)
                if (const int x = span.x + pixel; (span.opaque >> pixel & 1U) != 0U && x >= 0 && x < video::kScreenWidth)
                    drawn[static_cast<std::size_t>(x)] = span.colors[static_cast<std::size_t>(pixel)];
        for (std::size_t x = 0U; x < letters.size(); ++x) if (letters[x] != 0U) drawn[x] = letters[x];
        same = same && wanted == drawn;
    }
    return same;
}

void test_figures() {
    NoiseTiles tiles;
    const auto direct = std::make_unique<video::DirectPicture>();
    std::size_t strips = 0U, unfinished = 0U;
    for (unsigned seed = 0U; seed < 12U; ++seed) {
        const Roms roms(seed);
        Game game;
        std::mt19937 random(seed + 100U);
        for (int picture = 0; picture < 6; ++picture) {     // every other one is filled from the front
            game.draw(roms, random, 1U + random() % 8U);
            game.show(roms);
            CHECK(same_picture(game, roms, tiles, *direct));
            strips += direct->order().size();
            CHECK(game.picture->shown().whole || picture == 0);
        }
        unfinished += game.unfinished;
    }
    CHECK(strips > 1000U && unfinished > 0U);
}

// More figures than the original has room for: it leaves the last ones out, from the front or from the back in turn.
void test_room() {
    NoiseTiles tiles;
    const Roms roms(50U);
    const auto direct = std::make_unique<video::DirectPicture>();
    Game game;
    game.word(recomp::kLspcSpriteLayer0DescAddress, {33U, 45U, 33U, 33U, 33U});
    std::mt19937 random(51U);
    bool more = false;
    for (int picture = 0; picture < 20; ++picture) {
        game.draw(roms, random, 10U);
        game.show(roms);
        CHECK(same_picture(game, roms, tiles, *direct));
        const auto room = direct->order().size();
        direct->read(*game.picture, roms.p1, roms.p2);
        CHECK(direct->order().size() >= room);
        more = more || direct->order().size() > room;
    }
    CHECK(more);
}

// Nobody keeps the chip's memory: the game leaves its tiles out, and everything else stays as it was.
void test_alone() {
    const Roms roms(60U);
    Game with, without;
    without.picture->alone = true;
    std::mt19937 random(61U), again(61U);
    for (int picture = 0; picture < 10; ++picture) {
        with.draw(roms, random, 6U);
        without.draw(roms, again, 6U);
        with.show(roms);
        without.show(roms);
        CHECK(with.ram->bytes == without.ram->bytes && with.ram->cycles == without.ram->cycles);
        CHECK(with.picture->shown().count == without.picture->shown().count);
        CHECK(without.written < with.written || with.picture->shown().count == 0U);
    }
}

// Beside the original's picture there is more of the same figure, and nothing of it gets lost.
void test_wide() {
    const Roms roms(70U);
    Game game;
    std::mt19937 random(71U);
    const auto narrow = std::make_unique<video::DirectPicture>(), wide = std::make_unique<video::DirectPicture>();
    std::size_t beside = 0U;
    for (int picture = 0; picture < 20; ++picture) {
        game.draw(roms, random, 6U);
        game.show(roms);
        narrow->read(*game.picture, roms.p1, roms.p2);
        wide->read(*game.picture, roms.p1, roms.p2, {true, false});
        std::vector<std::uint16_t> inside;
        for (const auto part : wide->order()) {
            if (wide->shape(part).beside) ++beside;
            else inside.push_back(part);
        }
        CHECK(inside.size() == narrow->order().size());
        for (std::size_t i = 0U; i < std::min(inside.size(), narrow->order().size()); ++i) {
            const auto a = wide->shape(inside[i]), b = narrow->shape(narrow->order()[i]);
            CHECK(a.x == b.x && a.y == b.y && a.rows == b.rows && a.shrink_x == b.shrink_x && a.shrink_y == b.shrink_y);
        }
    }
    CHECK(beside > 0U);
}

void test_letters() {
    GamePicture picture;
    picture.write_letters(4U, 0x20U);
    picture.write_letters(0U, 0x7000U);
    picture.write_letters(2U, 0x1234U);
    picture.write_letters(2U, 0x5678U);
    CHECK(picture.text[0] == 0x1234U && picture.text[GamePicture::kTextRows] == 0x5678U && picture.pen == 0x7040U);
    picture.write_letters(0U, 0x8000U);         // not a cell of the grid
    picture.write_letters(2U, 0xFFFFU);
    CHECK(std::ranges::count(picture.text, 0xFFFFU) == 0);
}

// A plane goes round, its columns can have heights of their own, and the hot air moves those of plane 1 while the picture is drawn.
void test_planes() {
    NoiseTiles tiles;
    const Roms roms(80U);
    const auto picture = std::make_unique<GamePicture>();
    const auto direct = std::make_unique<video::DirectPicture>();
    video::LspcState chip;
    std::mt19937 random(81U);
    const auto show = [&](std::size_t column) {     // as the game writes it
        const auto& plane = picture->planes[GamePicture::kShakenPlane];
        const auto place = plane.depth + 1U + column;
        const auto x = (plane.x + column * 16U) & 0x1FFU;
        chip.vram[0x8000U + place] = 0x0FFFU;
        chip.vram[0x8200U + place] = static_cast<std::uint16_t>(plane.columns[column].y << 7U | plane.columns[column].rows);
        chip.vram[0x8400U + place] = static_cast<std::uint16_t>(x << 7U);
    };
    auto& plane = picture->planes[GamePicture::kShakenPlane];
    plane.shown = true;
    plane.depth = 32U;
    picture->fill_plane(GamePicture::kShakenPlane, 32U);
    for (std::size_t column = 0U; column < 32U; ++column)
        for (std::size_t row = 0U; row < 32U; ++row) {
            const GamePicture::Tile tile{static_cast<std::uint16_t>(random()), static_cast<std::uint16_t>(random())};
            picture->set_tile(GamePicture::kShakenPlane, column, row, tile);
            chip.vram[(33U + column) * 64U + row * 2U] = tile.number;
            chip.vram[(33U + column) * 64U + row * 2U + 1U] = tile.look;
        }
    for (int turn = 0; turn < 20; ++turn) {
        chip.animation_counter = static_cast<std::uint8_t>(turn);
        plane.x = static_cast<std::uint16_t>(random() % 512U);
        for (std::size_t column = 0U; column < 32U; ++column) {
            plane.columns[column] = {static_cast<std::uint16_t>(random() % 512U), static_cast<std::uint8_t>(random() % 34U), false};
            show(column);
        }
        picture->shake(static_cast<std::uint16_t>(turn), 300U, 7U);
        picture->shakes[picture->shake_count - 1U].pixel = 100 * video::kPixelsPerLine;
        direct->read(*picture, roms.p1, roms.p2);
        video::ReferenceRenderer renderer;
        video::LineIndices wanted, drawn;
        bool same = true;
        for (int line = video::kFirstVisibleLine; line < video::kVblankLine; ++line) {
            picture->run_shakes(line * video::kPixelsPerLine);
            show(static_cast<std::size_t>(turn));
            renderer.select_sprites(chip, line);
            renderer.draw_line(chip, tiles, line, wanted);
            direct->draw_line(tiles, chip, line, drawn);
            same = same && wanted == drawn;
        }
        CHECK(same);
        CHECK(plane.columns[static_cast<std::size_t>(turn)].y == 300U && picture->shake_count == 0U);
    }
    // At another depth the chip has other places, and nothing of the plane is there yet.
    picture->fill_plane(GamePicture::kShakenPlane, 32U);
    CHECK(plane.tiles[3][4].number != 0U || plane.tiles[3][5].number != 0U);
    picture->fill_plane(GamePicture::kShakenPlane, 160U);
    CHECK(plane.tiles[3][4].number == 0U && plane.tiles[3][5].number == 0U && plane.filled_at == 160U);
    picture->end_scene();
    direct->read(*picture, roms.p1, roms.p2);
    CHECK(direct->order().empty());
}

// Changing over during play. A plane that stands still is not given again, and a hidden one can have the same places in the chip as
// one that is shown.
void test_change() {
    NoiseTiles tiles;
    const Roms roms(90U);
    std::mt19937 random(91U);
    const auto picture = std::make_unique<GamePicture>(), again = std::make_unique<GamePicture>();
    const auto direct = std::make_unique<video::DirectPicture>();
    const auto ram = std::make_unique<recomp::CartridgeRam>();
    const auto depth = [&](std::size_t at, unsigned value) { ram->bytes[at + 0x2AU] = static_cast<std::uint8_t>(value >> 8U), ram->bytes[at + 0x2BU] = static_cast<std::uint8_t>(value); };
    const auto fill = [&](std::size_t plane, std::uint16_t at) {
        picture->fill_plane(plane, at);
        picture->planes[plane].depth = at;
        for (std::size_t tile = 0U; tile < 1024U; ++tile) picture->set_tile(plane, tile / 32U, tile % 32U, {static_cast<std::uint16_t>(random()), static_cast<std::uint16_t>(random())});
    };
    fill(2U, 298U);                     // hidden, and older
    fill(1U, 316U);
    fill(0U, 0U);
    for (const std::size_t plane : {0U, 1U}) {
        picture->planes[plane].shown = true;
        picture->planes[plane].x = static_cast<std::uint16_t>(random() % 512U);
        for (std::size_t column = 0U; column < 32U; ++column) {
            const auto x = static_cast<std::uint16_t>((picture->planes[plane].x << 7U) + column * recomp::kStageLayerLspcColumnStep);
            picture->planes[plane].columns[column] = {static_cast<std::uint16_t>(random() % 512U), static_cast<std::uint8_t>(random() % 33U),
                static_cast<std::uint16_t>(x + recomp::kStageLayerLspcClipBias) >= recomp::kStageLayerLspcVisibleLimit};
        }
    }
    for (auto& cell : picture->text) cell = static_cast<std::uint16_t>(random() & 0xF0FCU);
    depth(0xC538U, 0U), depth(0xD5BEU, 316U), depth(0xE644U, 0xFFFFU), depth(0xE6CAU, 0xFFFFU);
    const auto chip = std::make_unique<video::LspcState>();
    for (auto& word : chip->vram) word = static_cast<std::uint16_t>(random());      // what was there before does not matter
    chip->vram[0x8200U] = 0U;           // but for place 0, which the game never uses
    video::chip_from_picture(*picture, *chip);
    video::picture_from_chip(*chip, *ram, *again);
    CHECK(again->planes[0].shown && again->planes[1].shown && !again->planes[2].shown && !again->planes[3].shown);
    video::ReferenceRenderer renderer;
    for (const auto* one : {picture.get(), again.get()}) {
        direct->read(*one, roms.p1, roms.p2);
        CHECK(direct->order().size() > 40U);
        video::LineIndices wanted, drawn;
        bool same = true;
        for (int line = video::kFirstVisibleLine; line < video::kVblankLine; ++line) {
            renderer.select_sprites(*chip, line);
            renderer.draw_line(*chip, tiles, line, wanted);
            direct->draw_line(tiles, *chip, line, drawn);
            same = same && wanted == drawn;
        }
        CHECK(same);
    }
}

}  // namespace

int main() {
    test_figures();
    test_room();
    test_alone();
    test_wide();
    test_letters();
    test_planes();
    test_change();
    std::cout << (failures == 0 ? "direct_tests: all passed" : "direct_tests: FAILED") << '\n';
    return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
