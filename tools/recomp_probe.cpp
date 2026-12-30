#include "mslug2/recomp/cartridge.h"
#include "mslug2/recomp/stage_data.h"
#include "mslug2/recomp/motion.h"
#include "mslug2/recomp/frame_runner.h"
#include "mslug2/recomp/diagnostics.h"

#include <cstdio>
#include <cstdlib>
#include <algorithm>
#include <array>
#include <iostream>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <iterator>
#include <memory>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

static int handle_upper_and_post_probes(int argc, char** argv) {
    if (argc >= 23 && std::string_view(argv[1]) == "playerupperidletickmany" && (argc - 3) % 20 == 0) {
        std::ifstream p1_file{argv[2], std::ios::binary};
        std::vector<std::uint8_t> p1(1048576);
        if (!p1_file.read(reinterpret_cast<char*>(p1.data()), p1.size())) return EXIT_FAILURE;
        for (int start = 3; start < argc; start += 20) {
            std::uint32_t v[20]{};
            for (int i = 0; i < 20; ++i) {
                char* end = nullptr;
                const auto value = std::strtoull(argv[start + i], &end, 16);
                const auto limit = (i == 0) ? 0xffffffffULL : (i >= 18) ? 0xffffULL : 0xffULL;
                if (*argv[start + i] == '\0' || *end != '\0' || value > limit) return EXIT_FAILURE;
                v[i] = static_cast<std::uint32_t>(value);
            }
            const auto r = mslug2::recomp::step_player_upper_idle_tick(
                p1,
                {{v[0], static_cast<std::uint8_t>(v[1]), static_cast<std::uint8_t>(v[2]),
                  static_cast<std::uint8_t>(v[3]), static_cast<std::uint8_t>(v[4]),
                  static_cast<std::uint8_t>(v[5]), static_cast<std::uint8_t>(v[6]),
                  static_cast<std::uint8_t>(v[7]), static_cast<std::uint8_t>(v[8]),
                  static_cast<std::uint8_t>(v[9])},
                 static_cast<std::uint8_t>(v[10]), static_cast<std::uint8_t>(v[11]),
                 static_cast<std::uint8_t>(v[12]), static_cast<std::uint8_t>(v[13]),
                 static_cast<std::uint8_t>(v[14]), static_cast<std::uint8_t>(v[15]),
                 static_cast<std::uint8_t>(v[16]), static_cast<std::uint8_t>(v[17]),
                 static_cast<std::uint16_t>(v[18]), static_cast<std::uint16_t>(v[19])});
            if (!r) { std::cout << "unsupported\n"; continue; }
            const bool has_p = r->posture_dispatch.has_value();
            const std::uint32_t script_ptr = (has_p && r->posture_dispatch->secondary_track)
                ? r->posture_dispatch->secondary_track->script_address : 0U;
            std::cout << std::hex << r->filtered_input << ' '
                      << static_cast<unsigned>(r->field_95) << ' '
                      << (r->rng_consumed ? 1U : 0U) << ' '
                      << r->target_address << ' '
                      << (has_p ? 1U : 0U) << ' '
                      << (has_p ? static_cast<unsigned>(r->posture_dispatch->field_8f) : 0U) << ' '
                      << (has_p ? static_cast<unsigned>(r->posture_dispatch->field_90) : 0U) << ' '
                      << (has_p ? static_cast<unsigned>(r->posture_dispatch->field_96) : 0U) << ' '
                      << (has_p && r->posture_dispatch->compatible_bypass ? 1U : 0U) << ' '
                      << script_ptr << '\n';
        }
        return EXIT_SUCCESS;
    }
    if (argc == 12 && std::string_view(argv[1]) == "playerupperidleentry") {
        std::ifstream p1_file{argv[2], std::ios::binary};
        std::vector<std::uint8_t> p1(1048576);
        if (!p1_file.read(reinterpret_cast<char*>(p1.data()), p1.size())) return EXIT_FAILURE;
        std::uint32_t v[9]{};
        for (int i = 0; i < 9; ++i) {
            char* end = nullptr;
            const auto value = std::strtoull(argv[3 + i], &end, 16);
            const auto limit = (i == 5 || i == 8) ? 0xffffULL : 0xffULL;
            if (*argv[3 + i] == '\0' || *end != '\0' || value > limit) return EXIT_FAILURE;
            v[i] = static_cast<std::uint32_t>(value);
        }
        const auto r = mslug2::recomp::enter_player_upper_idle(
            p1, static_cast<std::uint8_t>(v[0]), static_cast<std::uint8_t>(v[1]),
            static_cast<std::uint8_t>(v[2]), static_cast<std::uint8_t>(v[3]),
            static_cast<std::uint8_t>(v[4]), static_cast<std::uint16_t>(v[5]),
            static_cast<std::uint8_t>(v[6]), static_cast<std::uint8_t>(v[7]),
            static_cast<std::uint16_t>(v[8]));
        if (!r) { std::cout << "unsupported\n"; return EXIT_SUCCESS; }
        std::cout << std::hex << static_cast<unsigned>(r->flags_98) << ' '
                  << static_cast<unsigned>(r->field_96) << ' '
                  << static_cast<unsigned>(r->field_8f) << ' '
                  << static_cast<unsigned>(r->field_93) << ' '
                  << static_cast<unsigned>(r->field_95) << ' '
                  << static_cast<std::uint32_t>(r->selected_table) << ' '
                  << r->secondary_track.script_address << ' '
                  << r->upper_handler_7a << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 9 && std::string_view(argv[1]) == "playerpostpaletteflash") {
        std::ifstream p1_file{argv[2], std::ios::binary};
        std::vector<std::uint8_t> p1(1048576);
        if (!p1_file.read(reinterpret_cast<char*>(p1.data()), p1.size())) return EXIT_FAILURE;
        std::uint32_t v[6]{};
        for (int i = 0; i < 6; ++i) {
            char* end = nullptr;
            const auto value = std::strtoull(argv[3 + i], &end, 16);
            const auto limit = (i == 3) ? 0xffffffffULL : (i == 1) ? 0xffffULL : 0xffULL;
            if (*argv[3 + i] == '\0' || *end != '\0' || value > limit) return EXIT_FAILURE;
            v[i] = static_cast<std::uint32_t>(value);
        }
        const auto r = mslug2::recomp::step_player_post_frame_palette_flash(
            p1, static_cast<std::uint8_t>(v[0]), static_cast<std::uint16_t>(v[1]),
            static_cast<std::uint8_t>(v[2]), v[3],
            static_cast<std::uint8_t>(v[4]), static_cast<std::uint8_t>(v[5]));
        if (!r) { std::cout << "unsupported\n"; return EXIT_SUCCESS; }
        const bool has_u = r->upload.has_value();
        std::cout << std::hex << static_cast<unsigned>(r->field_97) << ' '
                  << (r->upload_requested ? 1U : 0U) << ' '
                  << static_cast<unsigned>(r->palette_slot) << ' '
                  << r->palette_index << ' '
                  << static_cast<unsigned>(r->palette_mode) << ' '
                  << (has_u && r->upload->updated ? 1U : 0U) << ' '
                  << (has_u ? r->upload->slot_address : 0U) << ' '
                  << (has_u ? r->upload->source_address : 0U) << ' '
                  << (has_u ? static_cast<unsigned>(r->upload->flags_0c) : 0U) << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 5 && std::string_view(argv[1]) == "playerpostgate") {
        std::uint32_t v[3]{};
        for (int i = 0; i < 3; ++i) {
            char* end = nullptr;
            const auto value = std::strtoull(argv[2 + i], &end, 16);
            const auto limit = (i == 2) ? 1ULL : 0xffULL;
            if (*argv[2 + i] == '\0' || *end != '\0' || value > limit) return EXIT_FAILURE;
            v[i] = static_cast<std::uint32_t>(value);
        }
        const auto r = mslug2::recomp::step_player_post_frame_external_gate(
            static_cast<std::uint8_t>(v[0]), static_cast<std::uint8_t>(v[1]), v[2] != 0U);
        std::cout << std::hex << (r.checked_external ? 1U : 0U) << ' '
                  << static_cast<unsigned>(r.flags_98) << ' '
                  << (r.handler_written ? 1U : 0U) << ' '
                  << r.handler << ' '
                  << r.next_address << '\n';
        return EXIT_SUCCESS;
    }
    return -1;
}

static int handle_crouch_and_standup_probes(int argc, char** argv) {
    if (argc == 7 && std::string_view(argv[1]) == "playerstandupentry") {
        std::ifstream p1_file{argv[2], std::ios::binary};
        std::vector<std::uint8_t> p1(1048576);
        if (!p1_file.read(reinterpret_cast<char*>(p1.data()), p1.size())) return EXIT_FAILURE;
        std::uint32_t v[4]{};
        for (int i = 0; i < 4; ++i) {
            char* end = nullptr;
            const auto value = std::strtoull(argv[3 + i], &end, 16);
            const auto limit = (i == 0) ? 0xffffffffULL : (i == 3) ? 0xffffULL : 0xffULL;
            if (*argv[3 + i] == '\0' || *end != '\0' || value > limit) return EXIT_FAILURE;
            v[i] = static_cast<std::uint32_t>(value);
        }
        const auto r = mslug2::recomp::enter_player_standup_or_idle_special(
            p1, v[0], static_cast<std::uint8_t>(v[1]), static_cast<std::uint8_t>(v[2]),
            static_cast<std::uint16_t>(v[3]));
        if (!r) { std::cout << "unsupported\n"; return EXIT_SUCCESS; }
        std::cout << std::hex << (r->field_50 ? 1U : 0U) << ' ' << r->field_50.value_or(0U) << ' '
                  << (r->field_84 ? 1U : 0U) << ' ' << static_cast<unsigned>(r->field_84.value_or(0U)) << ' '
                  << static_cast<std::uint32_t>(r->selected_table) << ' '
                  << static_cast<unsigned>(r->flags_98) << ' '
                  << r->track.script_address << ' '
                  << r->handler << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 12 && std::string_view(argv[1]) == "playercrouchattackentry") {
        std::ifstream p1_file{argv[2], std::ios::binary};
        std::vector<std::uint8_t> p1(1048576);
        if (!p1_file.read(reinterpret_cast<char*>(p1.data()), p1.size())) return EXIT_FAILURE;
        std::uint32_t v[9]{};
        for (int i = 0; i < 9; ++i) {
            char* end = nullptr;
            const auto value = std::strtoull(argv[3 + i], &end, 16);
            const auto limit = (i == 0) ? 0xffffffffULL : (i == 8) ? 0xffffULL : 0xffULL;
            if (*argv[3 + i] == '\0' || *end != '\0' || value > limit) return EXIT_FAILURE;
            v[i] = static_cast<std::uint32_t>(value);
        }
        const auto r = mslug2::recomp::enter_player_crouch_attack(
            p1, v[0], static_cast<std::uint8_t>(v[1]), static_cast<std::uint8_t>(v[2]),
            static_cast<std::uint8_t>(v[3]), static_cast<std::uint8_t>(v[4]),
            static_cast<std::uint8_t>(v[5]), static_cast<std::uint8_t>(v[6]),
            static_cast<std::uint8_t>(v[7]), static_cast<std::uint16_t>(v[8]));
        if (!r) { std::cout << "unsupported\n"; return EXIT_SUCCESS; }
        std::cout << std::hex << static_cast<unsigned>(r->field_7e_byte) << ' '
                  << static_cast<unsigned>(r->flags_98) << ' '
                  << static_cast<unsigned>(r->latched_99) << ' '
                  << static_cast<unsigned>(r->gate_9a) << ' '
                  << static_cast<std::uint32_t>(r->selected_table) << ' '
                  << r->track.script_address << ' '
                  << r->handler << '\n';
        return EXIT_SUCCESS;
    }
    return -1;
}

static int handle_idle_and_upper_attack_probes(int argc, char** argv) {
    if (argc == 15 && std::string_view(argv[1]) == "playerupperfireentry") {
        std::ifstream p1_file{argv[2], std::ios::binary};
        std::vector<std::uint8_t> p1(1048576);
        if (!p1_file.read(reinterpret_cast<char*>(p1.data()), p1.size())) return EXIT_FAILURE;
        std::uint32_t v[12]{};
        for (int i = 0; i < 12; ++i) {
            char* end = nullptr;
            const auto value = std::strtoull(argv[3 + i], &end, 16);
            const auto limit = (i == 2) ? 0xffffffffULL : (i == 11) ? 0xffffULL : 0xffULL;
            if (*argv[3 + i] == '\0' || *end != '\0' || value > limit) return EXIT_FAILURE;
            v[i] = static_cast<std::uint32_t>(value);
        }
        const mslug2::recomp::PlayerInputFilter in{
            v[2], 0U, 0U, 0U, 0xFFU,
            static_cast<std::uint8_t>(v[7]), static_cast<std::uint8_t>(v[3]),
            static_cast<std::uint8_t>(v[4]), static_cast<std::uint8_t>(v[5]),
            static_cast<std::uint8_t>(v[6])};
        const auto r = mslug2::recomp::enter_player_upper_fire(
            p1, static_cast<std::uint8_t>(v[0]), static_cast<std::uint8_t>(v[1]),
            in, static_cast<std::uint8_t>(v[8]), static_cast<std::uint8_t>(v[9]),
            static_cast<std::uint8_t>(v[10]), static_cast<std::uint16_t>(v[11]));
        if (!r) { std::cout << "unsupported\n"; return EXIT_SUCCESS; }
        std::cout << std::hex << r->target_address << ' '
                  << static_cast<unsigned>(r->flags_98) << ' '
                  << static_cast<unsigned>(r->field_96) << ' '
                  << static_cast<unsigned>(r->field_90) << ' '
                  << static_cast<unsigned>(r->field_74) << ' '
                  << (r->selected_table ? 1U : 0U) << ' '
                  << (r->selected_table ? static_cast<std::uint32_t>(*r->selected_table) : 0U) << ' '
                  << (r->secondary_track ? 1U : 0U) << ' '
                  << (r->secondary_track ? r->secondary_track->script_address : 0U) << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 13 && std::string_view(argv[1]) == "playeruppergrenadeentry") {
        std::ifstream p1_file{argv[2], std::ios::binary};
        std::vector<std::uint8_t> p1(1048576);
        if (!p1_file.read(reinterpret_cast<char*>(p1.data()), p1.size())) return EXIT_FAILURE;
        std::uint32_t v[10]{};
        for (int i = 0; i < 10; ++i) {
            char* end = nullptr;
            const auto value = std::strtoull(argv[3 + i], &end, 16);
            const auto limit = (i == 7 || i == 9) ? 0xffffULL : 0xffULL;
            if (*argv[3 + i] == '\0' || *end != '\0' || value > limit) return EXIT_FAILURE;
            v[i] = static_cast<std::uint32_t>(value);
        }
        mslug2::recomp::P2RngState rng{};
        rng.words[0] = static_cast<std::uint16_t>(v[7]);
        const auto r = mslug2::recomp::enter_player_upper_grenade(
            p1, static_cast<std::uint8_t>(v[0]), static_cast<std::uint8_t>(v[1]),
            static_cast<std::uint8_t>(v[2]), static_cast<std::uint8_t>(v[3]),
            static_cast<std::uint8_t>(v[4]), static_cast<std::uint8_t>(v[5]),
            static_cast<std::uint8_t>(v[6]), rng,
            static_cast<std::uint8_t>(v[8]), static_cast<std::uint16_t>(v[9]));
        if (!r) { std::cout << "unsupported\n"; return EXIT_SUCCESS; }
        std::cout << std::hex << (r->special_throw ? 1U : 0U) << ' '
                  << (r->rng_consumed ? 1U : 0U) << ' '
                  << static_cast<unsigned>(r->flags_98) << ' '
                  << static_cast<unsigned>(r->field_90) << ' '
                  << static_cast<std::uint32_t>(r->selected_table) << ' '
                  << r->secondary_track.script_address << ' '
                  << r->upper_handler_7a << '\n';
        return EXIT_SUCCESS;
    }
    return -1;
}

static int handle_transform_and_weapon_probes(int argc, char** argv) {
    if (argc == 6 && std::string_view(argv[1]) == "playertransformentry") {
        std::ifstream p1_file{argv[2], std::ios::binary};
        std::vector<std::uint8_t> p1(1048576);
        if (!p1_file.read(reinterpret_cast<char*>(p1.data()), p1.size())) return EXIT_FAILURE;
        std::uint32_t v[3]{};
        for (int i = 0; i < 3; ++i) {
            char* end = nullptr;
            const auto value = std::strtoull(argv[3 + i], &end, 16);
            const auto limit = (i == 0) ? 0xffffffffULL : (i == 2) ? 0xffffULL : 0xffULL;
            if (*argv[3 + i] == '\0' || *end != '\0' || value > limit) return EXIT_FAILURE;
            v[i] = static_cast<std::uint32_t>(value);
        }
        const auto r = mslug2::recomp::enter_player_transform(
            p1, v[0], static_cast<std::uint8_t>(v[1]), static_cast<std::uint16_t>(v[2]));
        if (!r) { std::cout << "unsupported\n"; return EXIT_SUCCESS; }
        std::cout << std::hex << static_cast<std::uint32_t>(r->selected_table) << ' '
                  << r->track.script_address << ' '
                  << r->timer_82 << ' '
                  << static_cast<unsigned>(r->flags_98) << ' '
                  << r->handler << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 13 && std::string_view(argv[1]) == "playerupperweaponfire") {
        std::ifstream p1_file{argv[2], std::ios::binary};
        std::vector<std::uint8_t> p1(1048576);
        if (!p1_file.read(reinterpret_cast<char*>(p1.data()), p1.size())) return EXIT_FAILURE;
        std::uint32_t v[10]{};
        for (int i = 0; i < 10; ++i) {
            char* end = nullptr;
            const auto value = std::strtoull(argv[3 + i], &end, 16);
            const auto limit = (i == 1) ? 0xffffffffULL : (i == 9) ? 0xffffULL : 0xffULL;
            if (*argv[3 + i] == '\0' || *end != '\0' || value > limit) return EXIT_FAILURE;
            v[i] = static_cast<std::uint32_t>(value);
        }
        const mslug2::recomp::PlayerInputFilter in{
            v[1], 0U, 0U, 0U, 0xFFU,
            static_cast<std::uint8_t>(v[6]), static_cast<std::uint8_t>(v[2]),
            static_cast<std::uint8_t>(v[3]), static_cast<std::uint8_t>(v[4]),
            static_cast<std::uint8_t>(v[5])};
        const auto r = mslug2::recomp::enter_player_upper_weapon_fire(
            p1, static_cast<std::uint8_t>(v[0]), in,
            static_cast<std::uint8_t>(v[7]), static_cast<std::uint8_t>(v[8]),
            static_cast<std::uint16_t>(v[9]));
        if (!r) { std::cout << "unsupported\n"; return EXIT_SUCCESS; }
        std::cout << std::hex << r->target_address << ' '
                  << static_cast<unsigned>(r->field_90) << ' '
                  << static_cast<unsigned>(r->field_74) << ' '
                  << (r->selected_table ? 1U : 0U) << ' '
                  << (r->selected_table ? static_cast<std::uint32_t>(*r->selected_table) : 0U) << ' '
                  << (r->secondary_track ? 1U : 0U) << ' '
                  << (r->secondary_track ? r->secondary_track->script_address : 0U) << '\n';
        return EXIT_SUCCESS;
    }
    return -1;
}

static int handle_death_probes(int argc, char** argv) {
    if (argc == 8 && std::string_view(argv[1]) == "playerdeathdispatch") {
        std::ifstream p1_file{argv[2], std::ios::binary};
        std::vector<std::uint8_t> p1(1048576);
        if (!p1_file.read(reinterpret_cast<char*>(p1.data()), p1.size())) return EXIT_FAILURE;
        std::uint32_t v[5]{};
        for (int i = 0; i < 5; ++i) {
            char* end = nullptr;
            const auto value = std::strtoull(argv[3 + i], &end, 16);
            const auto limit = (i == 2) ? 0xffffULL : 0xffULL;
            if (*argv[3 + i] == '\0' || *end != '\0' || value > limit) return EXIT_FAILURE;
            v[i] = static_cast<std::uint32_t>(value);
        }
        const auto r = mslug2::recomp::dispatch_player_death_entry(
            p1, static_cast<std::uint8_t>(v[0]), static_cast<std::uint8_t>(v[1]),
            static_cast<std::uint16_t>(v[2]), static_cast<std::uint8_t>(v[3]),
            static_cast<std::uint8_t>(v[4]));
        if (!r) { std::cout << "unsupported\n"; return EXIT_SUCCESS; }
        std::cout << std::hex << r->target_address << ' '
                  << r->sound_id << ' '
                  << static_cast<unsigned>(r->flags_98) << ' '
                  << static_cast<unsigned>(r->field_12) << ' '
                  << r->field_64 << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 5 && std::string_view(argv[1]) == "playerdeathoffscreen") {
        std::uint32_t v[3]{};
        for (int i = 0; i < 3; ++i) {
            char* end = nullptr;
            const auto value = std::strtoull(argv[2 + i], &end, 16);
            const auto limit = (i == 2) ? 0xffffffffULL : 0xffffULL;
            if (*argv[2 + i] == '\0' || *end != '\0' || value > limit) return EXIT_FAILURE;
            v[i] = static_cast<std::uint32_t>(value);
        }
        const auto r = mslug2::recomp::check_player_death_offscreen(
            static_cast<std::uint16_t>(v[0]), static_cast<std::uint16_t>(v[1]), v[2]);
        std::cout << std::hex << (r.offscreen ? 1U : 0U) << ' '
                  << r.next_handler << ' '
                  << (r.falls_into_despawn_wait ? 1U : 0U) << '\n';
        return EXIT_SUCCESS;
    }
    return -1;
}

static int handle_vehicle_and_weapon_spawn_probes(int argc, char** argv) {
    if (argc == 9 && std::string_view(argv[1]) == "playervehicleexit") {
        std::uint32_t v[7]{};
        for (int i = 0; i < 7; ++i) {
            char* end = nullptr;
            const auto value = std::strtoull(argv[2 + i], &end, 16);
            const auto limit = (i == 6) ? 1ULL : 0xffULL;
            if (*argv[2 + i] == '\0' || *end != '\0' || value > limit) return EXIT_FAILURE;
            v[i] = static_cast<std::uint32_t>(value);
        }
        const auto r = mslug2::recomp::dispatch_player_vehicle_exit(
            static_cast<std::uint8_t>(v[0]), static_cast<std::uint8_t>(v[1]),
            static_cast<std::uint8_t>(v[2]), static_cast<std::uint8_t>(v[3]),
            static_cast<std::uint8_t>(v[4]), static_cast<std::uint8_t>(v[5]),
            v[6] != 0U);
        std::cout << std::hex << r.target_address << ' '
                  << static_cast<unsigned>(r.flags_13) << ' '
                  << static_cast<unsigned>(r.flags_14) << ' '
                  << static_cast<unsigned>(r.flags_98) << ' '
                  << static_cast<unsigned>(r.field_58) << ' '
                  << (r.calls_08f14c ? 1U : 0U) << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 9 && std::string_view(argv[1]) == "playerlaserspawn") {
        std::ifstream p1_file{argv[2], std::ios::binary};
        std::vector<std::uint8_t> p1(1048576);
        if (!p1_file.read(reinterpret_cast<char*>(p1.data()), p1.size())) return EXIT_FAILURE;
        std::uint32_t v[6]{};
        for (int i = 0; i < 6; ++i) {
            char* end = nullptr;
            const auto value = std::strtoull(argv[3 + i], &end, 16);
            const auto limit = (i == 2 || i == 3) ? 0xffULL : 0xffffULL;
            if (*argv[3 + i] == '\0' || *end != '\0' || value > limit) return EXIT_FAILURE;
            v[i] = static_cast<std::uint32_t>(value);
        }
        const auto r = mslug2::recomp::plan_player_laser_shot_spawn(
            p1, static_cast<std::uint16_t>(v[0]), static_cast<std::uint16_t>(v[1]),
            static_cast<std::uint8_t>(v[2]), static_cast<std::uint8_t>(v[3]),
            static_cast<std::int16_t>(static_cast<std::uint16_t>(v[4])),
            static_cast<std::int16_t>(static_cast<std::uint16_t>(v[5])));
        if (!r) { std::cout << "unsupported\n"; return EXIT_SUCCESS; }
        std::cout << std::hex << (r->consumes_ammo ? 1U : 0U) << ' '
                  << static_cast<std::uint32_t>(r->selected_table) << ' '
                  << static_cast<std::uint16_t>(r->offset_x_d0) << ' '
                  << static_cast<std::uint16_t>(r->offset_y_d1) << ' '
                  << static_cast<unsigned>(r->out_field_90) << '\n';
        return EXIT_SUCCESS;
    }
    return -1;
}

static int handle_weapon_spawner_probes(int argc, char** argv) {
    if (argc == 4 && std::string_view(argv[1]) == "playerweaponshotdispatch") {
        std::uint32_t v[2]{};
        for (int i = 0; i < 2; ++i) {
            char* end = nullptr;
            const auto value = std::strtoull(argv[2 + i], &end, 16);
            const auto limit = (i == 0) ? 0xffffULL : 0xffULL;
            if (*argv[2 + i] == '\0' || *end != '\0' || value > limit) return EXIT_FAILURE;
            v[i] = static_cast<std::uint32_t>(value);
        }
        const auto r = mslug2::recomp::dispatch_player_weapon_shot(
            static_cast<std::uint16_t>(v[0]), static_cast<std::uint8_t>(v[1]));
        std::cout << std::hex << r.weapon_byte_address << ' ' << r.target_address << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 11 && std::string_view(argv[1]) == "playerprojectileplace") {
        std::ifstream p1_file{argv[2], std::ios::binary};
        std::vector<std::uint8_t> p1(1048576);
        if (!p1_file.read(reinterpret_cast<char*>(p1.data()), p1.size())) return EXIT_FAILURE;
        std::uint32_t v[8]{};
        for (int i = 0; i < 8; ++i) {
            char* end = nullptr;
            const auto value = std::strtoull(argv[3 + i], &end, 16);
            const auto limit = (i == 0 || i >= 6) ? 0xffffULL : 0xffULL;
            if (*argv[3 + i] == '\0' || *end != '\0' || value > limit) return EXIT_FAILURE;
            v[i] = static_cast<std::uint32_t>(value);
        }
        const auto r = mslug2::recomp::plan_player_projectile_placement(
            p1, static_cast<std::uint16_t>(v[0]), static_cast<std::uint8_t>(v[1]),
            static_cast<std::uint8_t>(v[2]), static_cast<std::uint8_t>(v[3]),
            static_cast<std::uint8_t>(v[4]), static_cast<std::uint8_t>(v[5]),
            static_cast<std::int16_t>(static_cast<std::uint16_t>(v[6])),
            static_cast<std::int16_t>(static_cast<std::uint16_t>(v[7])));
        if (!r) { std::cout << "unsupported\n"; return EXIT_SUCCESS; }
        std::cout << std::hex << static_cast<std::uint32_t>(r->table_offset) << ' '
                  << static_cast<unsigned>(r->child_angle_6c) << ' '
                  << static_cast<std::uint16_t>(r->offset_x_d2) << ' '
                  << static_cast<std::uint16_t>(r->offset_y_d3) << '\n';
        return EXIT_SUCCESS;
    }
    return -1;
}

static int handle_ammo_and_child_object_probes(int argc, char** argv) {
    if (argc == 9 && std::string_view(argv[1]) == "playerammoconsume") {
        std::uint32_t v[7]{};
        for (int i = 0; i < 7; ++i) {
            char* end = nullptr;
            const auto value = std::strtoull(argv[2 + i], &end, 16);
            const auto limit = (i == 0 || i == 4) ? 0xffffULL : 0xffULL;
            if (*argv[2 + i] == '\0' || *end != '\0' || value > limit) return EXIT_FAILURE;
            v[i] = static_cast<std::uint32_t>(value);
        }
        const auto r = mslug2::recomp::consume_player_weapon_ammo(
            static_cast<std::uint16_t>(v[0]), static_cast<std::uint8_t>(v[1]),
            static_cast<std::uint8_t>(v[2]), static_cast<std::uint8_t>(v[3]),
            static_cast<std::uint16_t>(v[4]), static_cast<std::uint8_t>(v[5]),
            static_cast<std::uint8_t>(v[6]));
        std::cout << std::hex << (r.carry ? 1U : 0U) << ' '
                  << r.out_ammo_word << ' '
                  << static_cast<unsigned>(r.out_active_shots) << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 4 && std::string_view(argv[1]) == "playerfioglassesspawn") {
        std::uint32_t v[2]{};
        for (int i = 0; i < 2; ++i) {
            char* end = nullptr;
            const auto value = std::strtoull(argv[2 + i], &end, 16);
            const auto limit = (i == 0) ? 0xffffULL : 0xffULL;
            if (*argv[2 + i] == '\0' || *end != '\0' || value > limit) return EXIT_FAILURE;
            v[i] = static_cast<std::uint32_t>(value);
        }
        const auto r = mslug2::recomp::plan_player_fio_glasses_spawn(
            static_cast<std::uint16_t>(v[0]), static_cast<std::uint8_t>(v[1]));
        std::cout << std::hex << (r.spawned ? 1U : 0U) << ' '
                  << r.alloc_handler << ' '
                  << static_cast<std::uint16_t>(r.offset_x) << ' '
                  << static_cast<std::uint16_t>(r.offset_y) << '\n';
        return EXIT_SUCCESS;
    }
    return -1;
}

static int handle_mummy_probes(int argc, char** argv) {
    if (argc == 4 && std::string_view(argv[1]) == "playermummywalkentry") {
        std::ifstream p1_file{argv[2], std::ios::binary};
        std::vector<std::uint8_t> p1(1048576);
        if (!p1_file.read(reinterpret_cast<char*>(p1.data()), p1.size())) return EXIT_FAILURE;
        char* end = nullptr;
        const auto character = std::strtoull(argv[3], &end, 16);
        if (*argv[3] == '\0' || *end != '\0' || character > 0xffffULL) return EXIT_FAILURE;
        const auto r = mslug2::recomp::enter_player_mummy_walk(
            p1, static_cast<std::uint16_t>(character));
        if (!r) { std::cout << "unsupported\n"; return EXIT_SUCCESS; }
        std::cout << std::hex << r->track.script_address << ' '
                  << r->track.speed << ' '
                  << static_cast<unsigned>(r->field_8e) << ' '
                  << r->handler << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 6 && std::string_view(argv[1]) == "playermummycrouchturn") {
        std::ifstream p1_file{argv[2], std::ios::binary};
        std::vector<std::uint8_t> p1(1048576);
        if (!p1_file.read(reinterpret_cast<char*>(p1.data()), p1.size())) return EXIT_FAILURE;
        std::uint32_t v[3]{};
        for (int i = 0; i < 3; ++i) {
            char* end = nullptr;
            const auto value = std::strtoull(argv[3 + i], &end, 16);
            const auto limit = (i == 2) ? 0xffffULL : 0xffULL;
            if (*argv[3 + i] == '\0' || *end != '\0' || value > limit) return EXIT_FAILURE;
            v[i] = static_cast<std::uint32_t>(value);
        }
        const auto r = mslug2::recomp::enter_player_mummy_crouch_turn(
            p1, static_cast<std::uint8_t>(v[0]), static_cast<std::uint8_t>(v[1]),
            static_cast<std::uint16_t>(v[2]));
        if (!r) { std::cout << "unsupported\n"; return EXIT_SUCCESS; }
        std::cout << std::hex << static_cast<unsigned>(r->flags_13) << ' '
                  << r->target_address << ' '
                  << (r->track ? 1U : 0U) << ' '
                  << (r->track ? r->track->script_address : 0U) << '\n';
        return EXIT_SUCCESS;
    }
    return -1;
}

static int handle_spawn_and_mummy_entry_probes(int argc, char** argv) {
    if (argc == 6 && std::string_view(argv[1]) == "playerparachuteentry") {
        std::ifstream p1_file{argv[2], std::ios::binary};
        std::vector<std::uint8_t> p1(1048576);
        if (!p1_file.read(reinterpret_cast<char*>(p1.data()), p1.size())) return EXIT_FAILURE;
        std::uint32_t v[3]{};
        for (int i = 0; i < 3; ++i) {
            char* end = nullptr;
            const auto value = std::strtoull(argv[3 + i], &end, 16);
            const auto limit = (i == 1) ? 0xffffULL : 0xffULL;
            if (*argv[3 + i] == '\0' || *end != '\0' || value > limit) return EXIT_FAILURE;
            v[i] = static_cast<std::uint32_t>(value);
        }
        const auto r = mslug2::recomp::enter_player_parachute(
            p1, static_cast<std::uint8_t>(v[0]), static_cast<std::uint16_t>(v[1]),
            static_cast<std::uint8_t>(v[2]));
        if (!r) { std::cout << "unsupported\n"; return EXIT_SUCCESS; }
        std::cout << std::hex << r->track.script_address << ' '
                  << r->field_34 << ' '
                  << r->spawn_handler << ' '
                  << r->handler << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 9 && std::string_view(argv[1]) == "playermummytransformentry") {
        std::ifstream p1_file{argv[2], std::ios::binary};
        std::vector<std::uint8_t> p1(1048576);
        if (!p1_file.read(reinterpret_cast<char*>(p1.data()), p1.size())) return EXIT_FAILURE;
        std::uint32_t v[6]{};
        for (int i = 0; i < 6; ++i) {
            char* end = nullptr;
            const auto value = std::strtoull(argv[3 + i], &end, 16);
            const auto limit = (i == 1) ? 0xffffULL : 0xffULL;
            if (*argv[3 + i] == '\0' || *end != '\0' || value > limit) return EXIT_FAILURE;
            v[i] = static_cast<std::uint32_t>(value);
        }
        const auto r = mslug2::recomp::enter_player_mummy_transform(
            p1, static_cast<std::uint8_t>(v[0]), static_cast<std::uint16_t>(v[1]),
            static_cast<std::uint8_t>(v[2]), static_cast<std::uint8_t>(v[3]),
            static_cast<std::uint8_t>(v[4]), v[5] != 0U);
        if (!r) { std::cout << "unsupported\n"; return EXIT_SUCCESS; }
        std::cout << std::hex << r->palette_id << ' '
                  << r->track.script_address << ' '
                  << static_cast<unsigned>(r->field_5e) << ' '
                  << r->handler << '\n';
        return EXIT_SUCCESS;
    }
    return -1;
}

static int handle_spawn_init_probes(int argc, char** argv) {
    if (argc == 8 && std::string_view(argv[1]) == "playerspawndispatch") {
        std::ifstream p1_file{argv[2], std::ios::binary};
        std::vector<std::uint8_t> p1(1048576);
        if (!p1_file.read(reinterpret_cast<char*>(p1.data()), p1.size())) return EXIT_FAILURE;
        std::uint32_t v[5]{};
        for (int i = 0; i < 5; ++i) {
            char* end = nullptr;
            const auto value = std::strtoull(argv[3 + i], &end, 16);
            const auto limit = (i == 1 || i >= 3) ? 0xffffULL : 0xffULL;
            if (*argv[3 + i] == '\0' || *end != '\0' || value > limit) return EXIT_FAILURE;
            v[i] = static_cast<std::uint32_t>(value);
        }
        const auto r = mslug2::recomp::step_player_spawn_wait_dispatch(
            p1, 0U, true, static_cast<std::uint8_t>(v[0]), static_cast<std::uint16_t>(v[1]),
            0x08U, 0x80U, static_cast<std::uint8_t>(v[2]),
            static_cast<std::uint16_t>(v[3]), static_cast<std::uint16_t>(v[4]));
        if (!r) { std::cout << "unsupported\n"; return EXIT_SUCCESS; }
        std::cout << std::hex << (r->palette_id ? *r->palette_id : 0U) << ' '
                  << static_cast<unsigned>(r->flags_14) << ' '
                  << r->next_handler << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 6 && std::string_view(argv[1]) == "playervehiclespawntick") {
        std::ifstream p1_file{argv[2], std::ios::binary};
        std::vector<std::uint8_t> p1(1048576);
        if (!p1_file.read(reinterpret_cast<char*>(p1.data()), p1.size())) return EXIT_FAILURE;
        std::uint32_t v[3]{};
        for (int i = 0; i < 3; ++i) {
            char* end = nullptr;
            const auto value = std::strtoull(argv[3 + i], &end, 16);
            const auto limit = (i == 0) ? 0xffffULL : 0xffULL;
            if (*argv[3 + i] == '\0' || *end != '\0' || value > limit) return EXIT_FAILURE;
            v[i] = static_cast<std::uint32_t>(value);
        }
        const auto r = mslug2::recomp::step_player_vehicle_spawn_frame(
            p1, static_cast<std::uint16_t>(v[0]), static_cast<std::uint8_t>(v[1]),
            static_cast<std::uint8_t>(v[2]), mslug2::recomp::kPlayerVehicleSpawnTickHandler);
        if (!r) { std::cout << "unsupported\n"; return EXIT_SUCCESS; }
        std::cout << std::hex << (r->completed ? 1U : 0U) << ' '
                  << r->next_handler << ' '
                  << (r->vehicle_spawn_handler ? *r->vehicle_spawn_handler : 0U) << ' '
                  << static_cast<unsigned>(r->out_field_9c) << '\n';
        return EXIT_SUCCESS;
    }
    return -1;
}

static int handle_pickup_probes(int argc, char** argv) {
    if (argc == 8 && std::string_view(argv[1]) == "playerweaponpickup") {
        std::ifstream p1_file{argv[2], std::ios::binary};
        std::vector<std::uint8_t> p1(1048576);
        if (!p1_file.read(reinterpret_cast<char*>(p1.data()), p1.size())) return EXIT_FAILURE;
        std::uint32_t v[5]{};
        for (int i = 0; i < 5; ++i) {
            char* end = nullptr;
            const auto value = std::strtoull(argv[3 + i], &end, 16);
            const auto limit = (i <= 1 || i == 4) ? 0xffffULL : 0xffULL;
            if (*argv[3 + i] == '\0' || *end != '\0' || value > limit) return EXIT_FAILURE;
            v[i] = static_cast<std::uint32_t>(value);
        }
        const auto r = mslug2::recomp::plan_player_weapon_pickup(
            p1, static_cast<std::uint16_t>(v[0]), static_cast<std::uint16_t>(v[1]),
            true, static_cast<std::uint8_t>(v[2]), static_cast<std::uint8_t>(v[3]),
            static_cast<std::uint16_t>(v[4]));
        if (!r) { std::cout << "unsupported\n"; return EXIT_SUCCESS; }
        std::cout << std::hex << (r->carry ? 1U : 0U) << ' '
                  << (r->shot_cap ? static_cast<unsigned>(*r->shot_cap) : 0U) << ' '
                  << (r->out_ammo_word ? *r->out_ammo_word : 0U) << ' '
                  << (r->voice_sound_id ? *r->voice_sound_id : 0U) << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 6 && std::string_view(argv[1]) == "playerfoodpickup") {
        std::uint32_t v[4]{};
        for (int i = 0; i < 4; ++i) {
            char* end = nullptr;
            const auto value = std::strtoull(argv[2 + i], &end, 16);
            const auto limit = (i == 1) ? 0xffULL : 0xffffULL;
            if (*argv[2 + i] == '\0' || *end != '\0' || value > limit) return EXIT_FAILURE;
            v[i] = static_cast<std::uint32_t>(value);
        }
        const auto r = mslug2::recomp::plan_player_food_pickup(
            static_cast<std::uint16_t>(v[0]), static_cast<std::uint8_t>(v[1]),
            static_cast<std::uint16_t>(v[2]), static_cast<std::uint16_t>(v[3]));
        std::cout << std::hex << static_cast<unsigned>(r.flags_98) << ' '
                  << r.out_fatness << ' '
                  << (r.field_92 ? 1U : 0U) << '\n';
        return EXIT_SUCCESS;
    }
    return -1;
}

static int handle_player_query_probes(int argc, char** argv) {
    const auto parse_hex_u32 = [](const char* s, std::uint64_t limit, std::uint32_t& out) -> bool {
        char* end = nullptr;
        const auto value = std::strtoull(s, &end, 16);
        if (*s == '\0' || *end != '\0' || value > limit) return false;
        out = static_cast<std::uint32_t>(value);
        return true;
    };
    const auto parse_bool_01 = [](const char* s, bool& out) -> bool {
        if (std::string_view(s) == "0") { out = false; return true; }
        if (std::string_view(s) == "1") { out = true; return true; }
        return false;
    };
    if (argc == 10 && std::string_view(argv[1]) == "playerqueryfalling") {
        bool precheck_carry = false;
        bool actor_active = false;
        std::uint32_t slot_byte = 0U, flags13 = 0U, flags14 = 0U, vy_u32 = 0U, group91 = 0U, field9c = 0U;
        if (!parse_bool_01(argv[2], precheck_carry) ||
            !parse_hex_u32(argv[3], 0xffULL, slot_byte) ||
            !parse_bool_01(argv[4], actor_active) ||
            !parse_hex_u32(argv[5], 0xffULL, flags13) ||
            !parse_hex_u32(argv[6], 0xffULL, flags14) ||
            !parse_hex_u32(argv[7], 0xffffffffULL, vy_u32) ||
            !parse_hex_u32(argv[8], 0xffULL, group91) ||
            !parse_hex_u32(argv[9], 0xffULL, field9c)) {
            return EXIT_FAILURE;
        }
        const auto r = mslug2::recomp::query_player_vehicle_or_airborne_falling({
            precheck_carry,
            static_cast<std::uint8_t>(slot_byte),
            actor_active,
            static_cast<std::uint8_t>(flags13),
            static_cast<std::uint8_t>(flags14),
            static_cast<std::int32_t>(vy_u32),
            static_cast<std::uint8_t>(group91),
            static_cast<std::uint8_t>(field9c)});
        std::cout << std::hex << r.actor_address << std::dec << ' '
                  << static_cast<int>(r.d0_result) << ' '
                  << (r.carry ? 1 : 0) << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 5 && std::string_view(argv[1]) == "playerstategroup") {
        std::uint32_t slot_byte = 0U, p1_group = 0U, p2_group = 0U;
        if (!parse_hex_u32(argv[2], 0xffULL, slot_byte) ||
            !parse_hex_u32(argv[3], 0xffULL, p1_group) ||
            !parse_hex_u32(argv[4], 0xffULL, p2_group)) {
            return EXIT_FAILURE;
        }
        const auto r = mslug2::recomp::read_player_state_group(
            static_cast<std::uint8_t>(slot_byte),
            static_cast<std::uint8_t>(p1_group),
            static_cast<std::uint8_t>(p2_group));
        std::cout << std::hex << r.actor_address << ' '
                  << static_cast<unsigned>(r.state_group_91) << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 7 && std::string_view(argv[1]) == "playerinvulnblink") {
        std::uint32_t slot_word = 0U, flags14 = 0U, timer82 = 0U, flags98 = 0U;
        bool actor_active = false;
        if (!parse_hex_u32(argv[2], 0xffffULL, slot_word) ||
            !parse_bool_01(argv[3], actor_active) ||
            !parse_hex_u32(argv[4], 0xffULL, flags14) ||
            !parse_hex_u32(argv[5], 0xffffULL, timer82) ||
            !parse_hex_u32(argv[6], 0xffULL, flags98)) {
            return EXIT_FAILURE;
        }
        const auto r = mslug2::recomp::query_player_invuln_blink_flags({
            static_cast<std::uint16_t>(slot_word),
            actor_active,
            static_cast<std::uint8_t>(flags14),
            static_cast<std::uint16_t>(timer82),
            static_cast<std::uint8_t>(flags98)});
        std::cout << std::hex << r.actor_address << ' '
                  << static_cast<unsigned>(r.invuln_active_d1) << ' '
                  << static_cast<unsigned>(r.flag_98_bit2_d2) << ' '
                  << static_cast<unsigned>(r.blink_odd_d3) << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 5 && std::string_view(argv[1]) == "playerweaponididx") {
        std::uint32_t slot_word = 0U, b346 = 0U, b348 = 0U;
        if (!parse_hex_u32(argv[2], 0xffffULL, slot_word) ||
            !parse_hex_u32(argv[3], 0xffULL, b346) ||
            !parse_hex_u32(argv[4], 0xffULL, b348)) {
            return EXIT_FAILURE;
        }
        const auto r = mslug2::recomp::read_player_weapon_id_indexed(
            static_cast<std::uint16_t>(slot_word),
            static_cast<std::uint8_t>(b346),
            static_cast<std::uint8_t>(b348));
        std::cout << std::dec << r.slot << ' ' << std::hex << r.ram_address << ' '
                  << static_cast<unsigned>(r.weapon_id_d7) << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 6 && std::string_view(argv[1]) == "playeraimangle") {
        std::uint32_t slot_byte = 0U, flags13 = 0U, field8e = 0U;
        if (!parse_hex_u32(argv[2], 0xffULL, slot_byte) ||
            !parse_hex_u32(argv[3], 0xffULL, flags13) ||
            !parse_hex_u32(argv[4], 0xffULL, field8e)) {
            return EXIT_FAILURE;
        }
        char* end = nullptr;
        const long long vert90 = std::strtoll(argv[5], &end, 10);
        if (*argv[5] == '\0' || *end != '\0' || vert90 < -128 || vert90 > 127) {
            return EXIT_FAILURE;
        }
        const auto r = mslug2::recomp::compute_player_aim_angle({
            static_cast<std::uint8_t>(slot_byte),
            static_cast<std::uint8_t>(flags13),
            static_cast<std::uint8_t>(field8e),
            static_cast<std::int8_t>(vert90)});
        std::cout << std::hex << r.actor_address << ' '
                  << static_cast<unsigned>(r.angle_d1) << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 9 && std::string_view(argv[1]) == "playermeleeeligible") {
        std::uint32_t slot_word = 0U, exp_facing = 0U, flags13 = 0U, flags14 = 0U, group91 = 0U, mask_word = 0U;
        bool actor_active = false;
        if (!parse_hex_u32(argv[2], 0xffffULL, slot_word) ||
            !parse_hex_u32(argv[3], 0xffULL, exp_facing) ||
            !parse_bool_01(argv[4], actor_active) ||
            !parse_hex_u32(argv[5], 0xffULL, flags13) ||
            !parse_hex_u32(argv[6], 0xffULL, flags14) ||
            !parse_hex_u32(argv[7], 0xffULL, group91) ||
            !parse_hex_u32(argv[8], 0xffffULL, mask_word)) {
            return EXIT_FAILURE;
        }
        const auto r = mslug2::recomp::query_player_melee_target_eligible({
            static_cast<std::uint16_t>(slot_word),
            static_cast<std::uint8_t>(exp_facing),
            actor_active,
            static_cast<std::uint8_t>(flags13),
            static_cast<std::uint8_t>(flags14),
            static_cast<std::uint8_t>(group91),
            static_cast<std::uint16_t>(mask_word)});
        std::cout << std::hex << r.actor_address << ' ' << r.mask_address << ' '
                  << std::dec << static_cast<int>(r.d0_result) << ' '
                  << (r.eligible ? 1 : 0) << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 5 && std::string_view(argv[1]) == "playerhudammo") {
        std::uint32_t slot_word = 0U, veh_state = 0U, ammo_word = 0U;
        if (!parse_hex_u32(argv[2], 0xffffULL, slot_word) ||
            !parse_hex_u32(argv[3], 0xffULL, veh_state) ||
            !parse_hex_u32(argv[4], 0xffffULL, ammo_word)) {
            return EXIT_FAILURE;
        }
        const auto r = mslug2::recomp::query_player_hud_ammo({
            static_cast<std::uint16_t>(slot_word),
            static_cast<std::uint8_t>(veh_state),
            static_cast<std::uint16_t>(ammo_word)});
        std::cout << (r.use_player_ammo ? 1 : 0) << ' '
                  << std::hex << r.ammo_ram_address << ' ' << r.ammo_d7 << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 5 && std::string_view(argv[1]) == "playerdirectgrenade") {
        std::uint32_t slot_word = 0U, count = 0U, type = 0U;
        if (!parse_hex_u32(argv[2], 0xffffULL, slot_word) ||
            !parse_hex_u32(argv[3], 0xffULL, count) ||
            !parse_hex_u32(argv[4], 0xffULL, type)) {
            return EXIT_FAILURE;
        }
        const auto r = mslug2::recomp::read_player_direct_grenade_info(
            static_cast<std::uint16_t>(slot_word),
            static_cast<std::uint8_t>(count),
            static_cast<std::uint8_t>(type));
        std::cout << std::dec << r.slot_d7 << ' ' << std::hex
                  << r.count_ram_address << ' ' << r.type_ram_address << ' '
                  << static_cast<unsigned>(r.grenade_count_d0) << ' '
                  << static_cast<unsigned>(r.grenade_type_d1) << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 10 && std::string_view(argv[1]) == "playerhudgrenade") {
        std::uint32_t slot_word = 0U, veh_state = 0U, veh_bombs = 0U, veh_type = 0U;
        std::uint32_t mask_word = 0U, flags13 = 0U, p_count = 0U, p_type = 0U;
        if (!parse_hex_u32(argv[2], 0xffffULL, slot_word) ||
            !parse_hex_u32(argv[3], 0xffULL, veh_state) ||
            !parse_hex_u32(argv[4], 0xffULL, veh_bombs) ||
            !parse_hex_u32(argv[5], 0xffULL, veh_type) ||
            !parse_hex_u32(argv[6], 0xffffULL, mask_word) ||
            !parse_hex_u32(argv[7], 0xffULL, flags13) ||
            !parse_hex_u32(argv[8], 0xffULL, p_count) ||
            !parse_hex_u32(argv[9], 0xffULL, p_type)) {
            return EXIT_FAILURE;
        }
        const auto r = mslug2::recomp::query_player_hud_grenade_info({
            static_cast<std::uint16_t>(slot_word),
            static_cast<std::uint8_t>(veh_state),
            static_cast<std::uint8_t>(veh_bombs),
            static_cast<std::uint8_t>(veh_type),
            static_cast<std::uint16_t>(mask_word),
            static_cast<std::uint8_t>(flags13),
            static_cast<std::uint8_t>(p_count),
            static_cast<std::uint8_t>(p_type)});
        std::cout << (r.use_player_grenades ? 1 : 0) << ' '
                  << (r.checked_slot_mask ? 1 : 0) << ' '
                  << std::hex << static_cast<unsigned>(r.count_d0) << ' '
                  << static_cast<unsigned>(r.type_d1) << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 5 && std::string_view(argv[1]) == "playershotcap") {
        std::uint32_t slot_word = 0U, index_d7 = 0U, count = 0U;
        if (!parse_hex_u32(argv[2], 0xffffULL, slot_word) ||
            !parse_hex_u32(argv[3], 0xffffULL, index_d7) ||
            !parse_hex_u32(argv[4], 0xffULL, count)) {
            return EXIT_FAILURE;
        }
        const auto r = mslug2::recomp::check_player_shot_cap_two(
            static_cast<std::uint16_t>(slot_word),
            static_cast<std::uint16_t>(index_d7),
            static_cast<std::uint8_t>(count));
        std::cout << std::dec << r.masked_slot_d0 << ' ' << std::hex << r.counter_address << ' '
                  << (r.below_cap_carry ? 1 : 0) << ' ' << (r.equal_cap_zero ? 1 : 0) << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 7 && std::string_view(argv[1]) == "playergrenadespawn") {
        std::uint32_t slot_word = 0U, flags10f001 = 0U, count = 0U, group91 = 0U, field5b = 0U;
        if (!parse_hex_u32(argv[2], 0xffffULL, slot_word) ||
            !parse_hex_u32(argv[3], 0xffULL, flags10f001) ||
            !parse_hex_u32(argv[4], 0xffULL, count) ||
            !parse_hex_u32(argv[5], 0xffULL, group91) ||
            !parse_hex_u32(argv[6], 0xffULL, field5b)) {
            return EXIT_FAILURE;
        }
        const auto r = mslug2::recomp::plan_player_consume_and_spawn_grenade_child({
            static_cast<std::uint16_t>(slot_word),
            static_cast<std::uint8_t>(flags10f001),
            static_cast<std::uint8_t>(count),
            static_cast<std::uint8_t>(group91),
            static_cast<std::uint8_t>(field5b)});
        std::cout << (r.spawned ? 1 : 0) << ' ' << (r.decremented_grenade ? 1 : 0) << ' '
                  << std::hex << static_cast<unsigned>(r.next_grenade_count) << ' '
                  << r.child_routine_address << ' ' << r.tail_jump_address << '\n';
        return EXIT_SUCCESS;
    }
    return -1;
}

static int handle_player_fx_actor_probes(int argc, char** argv) {
    const auto parse_hex_u32 = [](const char* s, std::uint64_t limit, std::uint32_t& out) -> bool {
        char* end = nullptr;
        const auto value = std::strtoull(s, &end, 16);
        if (*s == '\0' || *end != '\0' || value > limit) return false;
        out = static_cast<std::uint32_t>(value);
        return true;
    };
    const auto parse_bool_01 = [](const char* s, bool& out) -> bool {
        if (std::string_view(s) == "0") { out = false; return true; }
        if (std::string_view(s) == "1") { out = true; return true; }
        return false;
    };
    if (argc == 5 && std::string_view(argv[1]) == "playermummywrapfx") {
        std::uint32_t p1e = 0U, s5e = 0U;
        bool carry = false;
        if (!parse_hex_u32(argv[2], 0xffffULL, p1e) ||
            !parse_hex_u32(argv[3], 0xffULL, s5e) ||
            !parse_bool_01(argv[4], carry)) {
            return EXIT_FAILURE;
        }
        const auto e = mslug2::recomp::plan_player_mummy_wrap_fx_entry();
        const auto t = mslug2::recomp::step_player_mummy_wrap_fx_frame({
            static_cast<std::uint16_t>(p1e),
            static_cast<std::uint8_t>(s5e),
            carry});
        std::cout << std::hex << e.palette_id << ' ' << e.anim_script_a1 << ' '
                  << e.sound_id << ' ' << t.out_self_field_1e << ' '
                  << static_cast<unsigned>(t.out_parent_field_5e) << ' '
                  << (t.despawns ? 1 : 0) << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 4 && std::string_view(argv[1]) == "playerlandingdustfx") {
        std::uint32_t p1e = 0U;
        bool carry = false;
        if (!parse_hex_u32(argv[2], 0xffffULL, p1e) || !parse_bool_01(argv[3], carry)) {
            return EXIT_FAILURE;
        }
        const auto e = mslug2::recomp::plan_player_landing_dust_fx_entry();
        const auto t = mslug2::recomp::step_player_landing_dust_fx_frame(
            static_cast<std::uint16_t>(p1e), carry);
        std::cout << std::hex << e.anim_script_a1 << ' ' << e.palette_id << ' '
                  << t.out_self_field_1e << ' ' << (t.despawns ? 1 : 0) << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 5 && std::string_view(argv[1]) == "playerdebrisfxentry") {
        std::ifstream rom(argv[2], std::ios::binary);
        if (!rom) return EXIT_FAILURE;
        std::vector<std::uint8_t> p1(
            (std::istreambuf_iterator<char>(rom)),
            std::istreambuf_iterator<char>());
        std::uint32_t field6c = 0U, flags13 = 0U;
        if (!parse_hex_u32(argv[3], 0xffffULL, field6c) ||
            !parse_hex_u32(argv[4], 0xffULL, flags13)) {
            return EXIT_FAILURE;
        }
        const auto r = mslug2::recomp::plan_player_debris_fx_entry(
            p1, static_cast<std::uint16_t>(field6c), static_cast<std::uint8_t>(flags13));
        if (!r) return EXIT_FAILURE;
        std::cout << std::hex << r->anim_script_a1 << ' ' << r->palette_id << ' '
                  << static_cast<std::uint32_t>(r->out_velocity_x_30) << ' '
                  << static_cast<std::uint32_t>(r->out_velocity_y_34) << ' '
                  << static_cast<unsigned>(r->out_bounce_count_7e) << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 7 && std::string_view(argv[1]) == "playerdebrisfxtick") {
        std::uint32_t vx = 0U, vy = 0U, flags13 = 0U, bounce = 0U, y40 = 0U;
        if (!parse_hex_u32(argv[2], 0xffffffffULL, vx) ||
            !parse_hex_u32(argv[3], 0xffffffffULL, vy) ||
            !parse_hex_u32(argv[4], 0xffULL, flags13) ||
            !parse_hex_u32(argv[5], 0xffULL, bounce) ||
            !parse_hex_u32(argv[6], 0xffffULL, y40)) {
            return EXIT_FAILURE;
        }
        const auto r = mslug2::recomp::step_player_debris_fx_frame({
            static_cast<std::int32_t>(vx),
            static_cast<std::int32_t>(vy),
            static_cast<std::uint8_t>(flags13),
            static_cast<std::uint8_t>(bounce),
            static_cast<std::uint16_t>(y40)});
        std::cout << std::hex << static_cast<std::uint32_t>(r.eased_velocity_x_30) << ' '
                  << static_cast<std::uint32_t>(r.out_velocity_y_34) << ' '
                  << static_cast<unsigned>(r.out_bounce_count_7e) << ' '
                  << (r.bounced ? 1 : 0) << ' ' << (r.despawns ? 1 : 0) << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 7 && std::string_view(argv[1]) == "playerarrowfx") {
        std::uint32_t slot = 0U, flags13 = 0U, px = 0U, py = 0U;
        bool carry = false;
        if (!parse_hex_u32(argv[2], 0xffffULL, slot) ||
            !parse_hex_u32(argv[3], 0xffULL, flags13) ||
            !parse_hex_u32(argv[4], 0xffffULL, px) ||
            !parse_hex_u32(argv[5], 0xffffULL, py) ||
            !parse_bool_01(argv[6], carry)) {
            return EXIT_FAILURE;
        }
        const auto e = mslug2::recomp::plan_player_indicator_arrow_fx_entry(
            static_cast<std::uint16_t>(slot));
        const auto w = mslug2::recomp::step_player_indicator_arrow_fx_wait_grounded(
            static_cast<std::uint8_t>(flags13));
        const auto t = mslug2::recomp::step_player_indicator_arrow_fx_frame(
            static_cast<std::uint16_t>(px),
            static_cast<std::uint16_t>(py),
            carry);
        std::cout << std::hex << e.palette_id << ' ' << e.anim_script_a1 << ' '
                  << (w.advances_to_tick ? 1 : 0) << ' '
                  << t.out_x_3c << ' ' << t.out_y_40 << ' ' << (t.despawns ? 1 : 0) << '\n';
        return EXIT_SUCCESS;
    }
    return -1;
}

static int handle_stage_layer_probes(int argc, char** argv) {
    const auto parse_hex_u16 = [](const char* s, std::uint16_t& out) -> bool {
        char* end = nullptr;
        const auto value = std::strtoull(s, &end, 16);
        if (*s == '\0' || *end != '\0' || value > 0xffffULL) return false;
        out = static_cast<std::uint16_t>(value);
        return true;
    };
    if (argc == 3 && std::string_view(argv[1]) == "stagelayerreset") {
        std::uint16_t base = 0U;
        if (!parse_hex_u16(argv[2], base)) return EXIT_FAILURE;
        const auto r = mslug2::recomp::reset_stage_layer_state(static_cast<std::int16_t>(base));
        std::cout << (r.clear_vram_plan.emitted_writes ? 1 : 0) << ' '
                  << std::hex << r.clear_vram_plan.start_vram_address << ' '
                  << (r.hide_sprites_plan.emitted_writes ? 1 : 0) << ' '
                  << r.hide_sprites_plan.writes[0].vram_address << ' '
                  << r.hide_sprites_plan.writes[1].vram_address << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 8 && std::string_view(argv[1]) == "stagelayershift") {
        std::uint16_t ox = 0U, oy = 0U, pwx = 0U, pwy = 0U, dx = 0U, dy = 0U;
        if (!parse_hex_u16(argv[2], ox) || !parse_hex_u16(argv[3], oy) ||
            !parse_hex_u16(argv[4], pwx) || !parse_hex_u16(argv[5], pwy) ||
            !parse_hex_u16(argv[6], dx) || !parse_hex_u16(argv[7], dy)) {
            return EXIT_FAILURE;
        }
        const auto r = mslug2::recomp::shift_stage_layer_origin(
            static_cast<std::int16_t>(ox), static_cast<std::int16_t>(oy),
            static_cast<std::int16_t>(pwx), static_cast<std::int16_t>(pwy),
            static_cast<std::int16_t>(dx), static_cast<std::int16_t>(dy));
        std::cout << std::hex << static_cast<std::uint16_t>(r.origin_x_30) << ' '
                  << static_cast<std::uint16_t>(r.origin_y_32) << ' '
                  << static_cast<std::uint16_t>(r.window_x_34) << ' '
                  << static_cast<std::uint16_t>(r.window_y_36) << ' '
                  << r.tail_branch_address << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 6 && std::string_view(argv[1]) == "stagelayertilecoords") {
        std::uint16_t ox = 0U, oy = 0U, rx = 0U, ry = 0U;
        if (!parse_hex_u16(argv[2], ox) || !parse_hex_u16(argv[3], oy) ||
            !parse_hex_u16(argv[4], rx) || !parse_hex_u16(argv[5], ry)) {
            return EXIT_FAILURE;
        }
        const auto r = mslug2::recomp::compute_stage_layer_tile_coords(
            static_cast<std::int16_t>(ox), static_cast<std::int16_t>(oy),
            static_cast<std::int16_t>(rx), static_cast<std::int16_t>(ry));
        std::cout << std::hex << static_cast<std::uint16_t>(r.col_d4) << ' '
                  << static_cast<std::uint16_t>(r.row_d5) << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 8 && std::string_view(argv[1]) == "stagelayerrectvis") {
        std::uint16_t wx = 0U, wy = 0U, w = 0U, h = 0U, dx = 0U, dy = 0U;
        if (!parse_hex_u16(argv[2], wx) || !parse_hex_u16(argv[3], wy) ||
            !parse_hex_u16(argv[4], w) || !parse_hex_u16(argv[5], h) ||
            !parse_hex_u16(argv[6], dx) || !parse_hex_u16(argv[7], dy)) {
            return EXIT_FAILURE;
        }
        const auto r = mslug2::recomp::check_stage_layer_rect_visible(
            static_cast<std::int16_t>(wx), static_cast<std::int16_t>(wy),
            static_cast<std::int16_t>(w), static_cast<std::int16_t>(h),
            static_cast<std::int16_t>(dx), static_cast<std::int16_t>(dy));
        std::cout << std::hex << r.flags_d7 << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 10 && std::string_view(argv[1]) == "stagelayercliprect") {
        std::uint16_t wx = 0U, wy = 0U, mx = 0U, my = 0U, w = 0U, h = 0U, dx = 0U, dy = 0U;
        if (!parse_hex_u16(argv[2], wx) || !parse_hex_u16(argv[3], wy) ||
            !parse_hex_u16(argv[4], mx) || !parse_hex_u16(argv[5], my) ||
            !parse_hex_u16(argv[6], w) || !parse_hex_u16(argv[7], h) ||
            !parse_hex_u16(argv[8], dx) || !parse_hex_u16(argv[9], dy)) {
            return EXIT_FAILURE;
        }
        const auto r = mslug2::recomp::clip_stage_layer_window_rect(
            static_cast<std::int16_t>(wx), static_cast<std::int16_t>(wy),
            static_cast<std::int16_t>(mx), static_cast<std::int16_t>(my),
            static_cast<std::int16_t>(w), static_cast<std::int16_t>(h),
            static_cast<std::int16_t>(dx), static_cast<std::int16_t>(dy));
        std::cout << (r.visible ? 1 : 0) << ' ' << std::hex
                  << static_cast<std::uint16_t>(r.map_x_d0) << ' '
                  << static_cast<std::uint16_t>(r.map_y_d1) << ' '
                  << static_cast<std::uint16_t>(r.width_d2) << ' '
                  << static_cast<std::uint16_t>(r.height_d3) << ' '
                  << static_cast<std::uint16_t>(r.dst_x_d4) << ' '
                  << static_cast<std::uint16_t>(r.dst_y_d5) << ' '
                  << r.next_address << '\n';
        return EXIT_SUCCESS;
    }
    return -1;
}

static int handle_stage_scroll_probes(int argc, char** argv) {
    const auto parse_hex = [](const char* s, std::uint64_t limit, std::uint32_t& out) -> bool {
        char* end = nullptr;
        const auto value = std::strtoull(s, &end, 16);
        if (*s == '\0' || *end != '\0' || value > limit) return false;
        out = static_cast<std::uint32_t>(value);
        return true;
    };
    if (argc == 7 && std::string_view(argv[1]) == "stagelayermapclear") {
        std::uint32_t base = 0U, w = 0U, h = 0U, rx = 0U, ry = 0U;
        if (!parse_hex(argv[2], 0xffffULL, base) || !parse_hex(argv[3], 0xffffULL, w) ||
            !parse_hex(argv[4], 0xffffULL, h) || !parse_hex(argv[5], 0xffffULL, rx) ||
            !parse_hex(argv[6], 0xffffULL, ry)) {
            return EXIT_FAILURE;
        }
        std::array<std::uint16_t, 32> col_heights{};
        const auto r = mslug2::recomp::plan_stage_map_clear_rect_vram(
            static_cast<std::int16_t>(base), col_heights,
            static_cast<std::uint16_t>(w), static_cast<std::uint16_t>(h),
            static_cast<std::uint16_t>(rx), static_cast<std::uint16_t>(ry));
        const std::uint16_t first_addr = r.writes.empty() ? 0U : r.writes.front().vram_address;
        const std::uint16_t last_addr = r.writes.empty() ? 0U : r.writes.back().vram_address;
        std::cout << std::dec << r.watchdog_kick_count << ' ' << r.writes.size() << ' '
                  << std::hex << first_addr << ' ' << last_addr << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 7 && std::string_view(argv[1]) == "stagelayerfullredraw") {
        std::uint32_t desc = 0U, ox = 0U, oy = 0U, wx = 0U, wy = 0U;
        if (!parse_hex(argv[2], 0xffffffffULL, desc) || !parse_hex(argv[3], 0xffffULL, ox) ||
            !parse_hex(argv[4], 0xffffULL, oy) || !parse_hex(argv[5], 0xffffffffULL, wx) ||
            !parse_hex(argv[6], 0xffffffffULL, wy)) {
            return EXIT_FAILURE;
        }
        const auto r = mslug2::recomp::plan_stage_layer_full_redraw(
            desc, static_cast<std::int16_t>(ox), static_cast<std::int16_t>(oy), wx, wy);
        std::cout << (r.executed ? 1 : 0) << ' ' << std::hex
                  << static_cast<std::uint16_t>(r.window_x_34) << ' '
                  << static_cast<std::uint16_t>(r.window_y_36) << ' '
                  << static_cast<std::uint16_t>(r.rect.map_x_d0) << ' '
                  << static_cast<std::uint16_t>(r.rect.map_y_d1) << ' '
                  << static_cast<std::uint16_t>(r.rect.dst_x_d4) << ' '
                  << static_cast<std::uint16_t>(r.rect.dst_y_d5) << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 10 && std::string_view(argv[1]) == "stagelayerscroll") {
        std::uint32_t desc = 0U, wx = 0U, wy = 0U, ox = 0U, oy = 0U, cwx = 0U, cwy = 0U, f80 = 0U;
        if (!parse_hex(argv[2], 0xffffffffULL, desc) || !parse_hex(argv[3], 0xffffffffULL, wx) ||
            !parse_hex(argv[4], 0xffffffffULL, wy) || !parse_hex(argv[5], 0xffffULL, ox) ||
            !parse_hex(argv[6], 0xffffULL, oy) || !parse_hex(argv[7], 0xffffULL, cwx) ||
            !parse_hex(argv[8], 0xffffULL, cwy) || !parse_hex(argv[9], 0xffULL, f80)) {
            return EXIT_FAILURE;
        }
        const auto r = mslug2::recomp::plan_stage_layer_scroll_update({
            desc, wx, wy,
            static_cast<std::int16_t>(ox), static_cast<std::int16_t>(oy),
            static_cast<std::int16_t>(cwx), static_cast<std::int16_t>(cwy),
            static_cast<std::int16_t>(cwx), static_cast<std::int16_t>(cwy),
            static_cast<std::uint8_t>(f80)});
        std::cout << (r.executed ? 1 : 0) << ' ' << std::hex
                  << static_cast<std::uint16_t>(r.out_window_x_34) << ' '
                  << static_cast<std::uint16_t>(r.out_window_y_36) << ' '
                  << (r.horizontal_strip ? 1 : 0) << ' '
                  << (r.horizontal_strip ? r.horizontal_strip->width_d2 : 0U) << ' '
                  << (r.vertical_strip ? 1 : 0) << ' '
                  << (r.vertical_strip ? r.vertical_strip->height_d3 : 0U) << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 5 && std::string_view(argv[1]) == "stagelayerlatch") {
        std::uint32_t wx = 0U, wy = 0U, carry = 0U;
        if (!parse_hex(argv[2], 0xffffffffULL, wx) || !parse_hex(argv[3], 0xffffffffULL, wy) ||
            !parse_hex(argv[4], 0xffULL, carry)) {
            return EXIT_FAILURE;
        }
        const auto r = mslug2::recomp::latch_stage_layer_scroll_pixels(
            wx, wy, static_cast<std::uint8_t>(carry));
        std::cout << std::hex << static_cast<std::uint16_t>(r.render_x_82) << ' '
                  << static_cast<std::uint16_t>(r.render_y_84) << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 7 && std::string_view(argv[1]) == "stagelayeremitlspc") {
        std::uint32_t f80 = 0U, base = 0U, rx = 0U, ry = 0U, ch0 = 0U;
        if (!parse_hex(argv[2], 0xffULL, f80) || !parse_hex(argv[3], 0xffffULL, base) ||
            !parse_hex(argv[4], 0xffffULL, rx) || !parse_hex(argv[5], 0xffffULL, ry) ||
            !parse_hex(argv[6], 0xffffULL, ch0)) {
            return EXIT_FAILURE;
        }
        std::array<std::uint16_t, 32> col_heights{};
        col_heights[0] = static_cast<std::uint16_t>(ch0);
        const auto r = mslug2::recomp::plan_stage_layer_emit_lspc_sprites(
            static_cast<std::uint8_t>(f80), static_cast<std::int16_t>(base),
            static_cast<std::int16_t>(rx), static_cast<std::int16_t>(ry), col_heights);
        std::cout << (r.emitted_writes ? 1 : 0) << ' ' << std::hex
                  << r.writes[0].vram_address << ' ' << r.writes[0].data << ' '
                  << r.writes[1].vram_address << ' ' << r.writes[1].data << '\n';
        return EXIT_SUCCESS;
    }
    return -1;
}

static int handle_core_actor_and_credit_probes(int argc, char** argv) {
    const auto parse_hex = [](const char* s, std::uint64_t limit, std::uint32_t& out) -> bool {
        char* end = nullptr;
        const auto value = std::strtoull(s, &end, 16);
        if (*s == '\0' || *end != '\0' || value > limit) return false;
        out = static_cast<std::uint32_t>(value);
        return true;
    };
    if (argc == 9 && std::string_view(argv[1]) == "credithuddraw") {
        std::uint32_t mvs = 0U, alt = 0U, dual = 0U, p1pos = 0U, p2pos = 0U, b0 = 0U, b1 = 0U;
        if (!parse_hex(argv[2], 0xffULL, mvs) || !parse_hex(argv[3], 0xffULL, alt) ||
            !parse_hex(argv[4], 0xffULL, dual) || !parse_hex(argv[5], 0xffffULL, p1pos) ||
            !parse_hex(argv[6], 0xffffULL, p2pos) || !parse_hex(argv[7], 0xffULL, b0) ||
            !parse_hex(argv[8], 0xffULL, b1)) {
            return EXIT_FAILURE;
        }
        const auto r = mslug2::recomp::plan_credit_hud_draw({
            static_cast<std::uint8_t>(mvs), static_cast<std::uint8_t>(alt),
            static_cast<std::uint8_t>(dual), static_cast<std::uint16_t>(p1pos),
            static_cast<std::uint16_t>(p2pos), static_cast<std::uint8_t>(b0),
            static_cast<std::uint8_t>(b1)});
        std::cout << std::hex << r.credit_base_address << ' '
                  << static_cast<unsigned>(r.draw_count) << ' '
                  << r.draws[0].label_string_address << ' ' << r.draws[0].digits_vram_pos_d0 << ' '
                  << r.draws[1].label_string_address << ' ' << r.draws[1].digits_vram_pos_d0 << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 8 && std::string_view(argv[1]) == "creditreadbcd") {
        std::uint32_t slot = 0U, mvs = 0U, alt = 0U, dual = 0U, b0 = 0U, b1 = 0U;
        if (!parse_hex(argv[2], 0xffffULL, slot) || !parse_hex(argv[3], 0xffULL, mvs) ||
            !parse_hex(argv[4], 0xffULL, alt) || !parse_hex(argv[5], 0xffULL, dual) ||
            !parse_hex(argv[6], 0xffULL, b0) || !parse_hex(argv[7], 0xffULL, b1)) {
            return EXIT_FAILURE;
        }
        const auto r = mslug2::recomp::read_credit_slot_bcd(
            static_cast<std::uint16_t>(slot),
            static_cast<std::uint8_t>(mvs), static_cast<std::uint8_t>(alt),
            static_cast<std::uint8_t>(dual), static_cast<std::uint8_t>(b0),
            static_cast<std::uint8_t>(b1));
        std::cout << std::hex << r.credit_ram_address << ' '
                  << static_cast<unsigned>(r.effective_slot) << ' '
                  << static_cast<unsigned>(r.credit_bcd) << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 9 && std::string_view(argv[1]) == "creditstartmask") {
        std::uint32_t mvs = 0U, dual = 0U, mode88 = 0U, b0 = 0U, b1 = 0U, a0 = 0U, a1 = 0U;
        if (!parse_hex(argv[2], 0xffULL, mvs) || !parse_hex(argv[3], 0xffULL, dual) ||
            !parse_hex(argv[4], 0xffULL, mode88) || !parse_hex(argv[5], 0xffULL, b0) ||
            !parse_hex(argv[6], 0xffULL, b1) || !parse_hex(argv[7], 0xffULL, a0) ||
            !parse_hex(argv[8], 0xffULL, a1)) {
            return EXIT_FAILURE;
        }
        const auto m = mslug2::recomp::build_credit_startable_mask({
            0U,
            static_cast<std::uint8_t>(mvs), static_cast<std::uint8_t>(dual),
            static_cast<std::uint8_t>(mode88), static_cast<std::uint8_t>(b0),
            static_cast<std::uint8_t>(b1), static_cast<std::uint8_t>(a0),
            static_cast<std::uint8_t>(a1)});
        std::cout << std::hex << static_cast<unsigned>(m) << '\n';
        return EXIT_SUCCESS;
    }
    return -1;
}

static int handle_terrain_helper_probes(int argc, char** argv) {
    const auto parse_hex = [](const char* s, std::uint64_t limit, std::uint32_t& out) -> bool {
        char* end = nullptr;
        const auto value = std::strtoull(s, &end, 16);
        if (*s == '\0' || *end != '\0' || value > limit) return false;
        out = static_cast<std::uint32_t>(value);
        return true;
    };
    const auto read_p2_atan2_tables = [](const char* p2_path, std::array<std::uint8_t, mslug2::recomp::kP2Atan2TablesSize>& out) -> bool {
        std::ifstream rom(p2_path, std::ios::binary);
        if (!rom) return false;
        rom.seekg(static_cast<std::streamoff>(mslug2::recomp::kP2Atan2LogTableOffset));
        rom.read(reinterpret_cast<char*>(out.data()), static_cast<std::streamsize>(out.size()));
        return static_cast<bool>(rom);
    };
    const std::string_view cmd(argv[1]);
    if (argc >= 3 && cmd == "framewaitmany") {
        for (int i = 2; i < argc; ++i) {
            std::uint32_t flags = 0;
            if (!parse_hex(argv[i], 0xffULL, flags)) return EXIT_FAILURE;
            mslug2::recomp::CartridgeRam ram{};
            ram.bytes[0x008dU] = static_cast<std::uint8_t>(flags);
            const auto next = mslug2::recomp::poll_frame_vblank_wait_in_work_ram(ram);
            std::cout << std::hex << static_cast<unsigned>(ram.bytes[0x008dU]) << ' ' << next << '\n';
        }
        return EXIT_SUCCESS;
    }
    if (argc >= 4 && argc % 2 == 0 && cmd == "framewaithandoffmany") {
        for (int i = 2; i < argc; i += 2) {
            std::uint32_t flags = 0, counter = 0;
            if (!parse_hex(argv[i], 0xffULL, flags) || !parse_hex(argv[i + 1], 0xffULL, counter))
                return EXIT_FAILURE;
            mslug2::recomp::CartridgeRam ram{};
            ram.bytes[0x008dU] = static_cast<std::uint8_t>(flags);
            ram.bytes[0x008aU] = static_cast<std::uint8_t>(counter);
            const auto result = mslug2::recomp::poll_and_finish_frame_vblank_in_work_ram(ram);
            std::cout << std::hex << static_cast<unsigned>(ram.bytes[0x008dU]) << ' '
                      << static_cast<unsigned>(ram.bytes[0x008aU]) << ' '
                      << static_cast<unsigned>(ram.bytes[0x008bU]) << ' '
                      << result.next_pc << ' ' << result.vblank.video_register_long << '\n';
        }
        return EXIT_SUCCESS;
    }
    if (argc == 11 && cmd == "terrainrollback") {
        std::uint32_t v[9]{};
        const std::uint64_t limits[9]{
            0xffffffffULL, 0xffffffffULL, 0xffffffffULL,
            0xffffffffULL, 0xffffffffULL, 0xffffffffULL,
            0xffULL, 0xffULL, 0xffffULL};
        for (int i = 0; i < 9; ++i) {
            if (!parse_hex(argv[i + 2], limits[i], v[i])) return EXIT_FAILURE;
        }
        const auto res = mslug2::recomp::evaluate_terrain_grounded_step_or_rollback({
            v[0], v[1], v[2], v[3], v[4], v[5],
            static_cast<std::uint8_t>(v[6]),
            static_cast<std::uint8_t>(v[7]),
            static_cast<std::uint16_t>(v[8])});
        std::cout << std::hex << (res.rolled_back ? 1U : 0U) << ' ' << res.final_x_28 << ' '
            << res.final_y_2c << ' ' << res.final_surface_38 << ' '
            << static_cast<unsigned>(res.final_flags_14) << ' ' << res.refresh_target << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 12 && cmd == "terrainplacechild") {
        std::uint32_t v[10]{};
        const std::uint64_t limits[10]{
            0xffULL, 0xffffffffULL, 0xffffffffULL, 0xffffffffULL,
            0xffffULL, 0xffffULL,
            0xffffffffULL, 0xffffffffULL, 0xffffffffULL, 0xffULL};
        for (int i = 0; i < 10; ++i) {
            if (!parse_hex(argv[i + 2], limits[i], v[i])) return EXIT_FAILURE;
        }
        const auto res = mslug2::recomp::apply_terrain_place_child_at_offset(
            static_cast<std::uint8_t>(v[0]), v[1], v[2], v[3],
            static_cast<std::int16_t>(static_cast<std::uint16_t>(v[4])),
            static_cast<std::int16_t>(static_cast<std::uint16_t>(v[5])),
            {v[6], v[7], v[8], static_cast<std::uint8_t>(v[9]), 0U, 0U, 0U});
        std::cout << std::hex << static_cast<unsigned>(res.config.oneway_gate_435a) << ' '
            << res.driver_input.dx << ' ' << res.driver_input.dy << ' '
            << res.child_x_28 << ' ' << res.child_y_2c << ' ' << res.child_surface_38 << ' '
            << static_cast<unsigned>(res.masked_status_d6) << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 12 && cmd == "terrainfloordist") {
        std::uint32_t v[10]{};
        const std::uint64_t limits[10]{
            0xffULL, 0xffffffffULL, 0xffffffffULL, 0xffffffffULL, 0xffffffffULL,
            0xffffULL, 0xffffffffULL, 0xffffffffULL, 0xffffffffULL, 0xffULL};
        for (int i = 0; i < 10; ++i) {
            if (!parse_hex(argv[i + 2], limits[i], v[i])) return EXIT_FAILURE;
        }
        const auto res = mslug2::recomp::evaluate_terrain_probe_floor_distance(
            static_cast<std::uint8_t>(v[0]), v[1], v[2], v[3], v[4],
            static_cast<std::int16_t>(static_cast<std::uint16_t>(v[5])),
            {0U, v[6], v[7], static_cast<std::uint8_t>(v[9]), 0U, 0U, v[8]});
        std::cout << std::hex << (res.hit ? 1U : 0U) << ' ' << res.start_world_y << ' '
            << static_cast<std::uint16_t>(res.delta_y_pixels) << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 5 && cmd == "p2atan2") {
        std::uint32_t dx_w = 0, dy_w = 0;
        if (!parse_hex(argv[3], 0xffffULL, dx_w) || !parse_hex(argv[4], 0xffffULL, dy_w)) {
            return EXIT_FAILURE;
        }
        std::array<std::uint8_t, mslug2::recomp::kP2Atan2TablesSize> tables{};
        if (!read_p2_atan2_tables(argv[2], tables)) return EXIT_FAILURE;
        const auto ang = mslug2::recomp::p2_atan2_byte(
            tables,
            static_cast<std::int16_t>(static_cast<std::uint16_t>(dx_w)),
            static_cast<std::int16_t>(static_cast<std::uint16_t>(dy_w)));
        if (!ang) return EXIT_FAILURE;
        std::cout << std::hex << static_cast<unsigned>(*ang) << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 5 && cmd == "terrainvectorangle") {
        std::uint32_t dx_fp = 0, dy_fp = 0;
        if (!parse_hex(argv[3], 0xffffffffULL, dx_fp) || !parse_hex(argv[4], 0xffffffffULL, dy_fp)) {
            return EXIT_FAILURE;
        }
        std::array<std::uint8_t, mslug2::recomp::kP2Atan2TablesSize> tables{};
        if (!read_p2_atan2_tables(argv[2], tables)) return EXIT_FAILURE;
        const auto ang = mslug2::recomp::compute_terrain_vector_angle_word(tables, dx_fp, dy_fp);
        if (!ang) return EXIT_FAILURE;
        std::cout << std::hex << *ang << '\n';
        return EXIT_SUCCESS;
    }
    return -1;
}

static int handle_terrain_registry_and_motion_probes(int argc, char** argv) {
    const auto parse_hex = [](const char* s, std::uint64_t limit, std::uint32_t& out) -> bool {
        char* end = nullptr;
        const auto value = std::strtoull(s, &end, 16);
        if (*s == '\0' || *end != '\0' || value > limit) return false;
        out = static_cast<std::uint32_t>(value);
        return true;
    };
    const std::string_view cmd(argv[1]);
    if (argc == 5 && cmd == "terrainvertcondflat") {
        std::uint32_t b = 0, d = 0, y = 0;
        if (!parse_hex(argv[2], 0xffULL, b) || !parse_hex(argv[3], 0xffULL, d) ||
            !parse_hex(argv[4], 0xffffffffULL, y)) {
            return EXIT_FAILURE;
        }
        const auto dist = mslug2::recomp::evaluate_terrain_vertical_conditional_flat(
            static_cast<std::uint8_t>(b), static_cast<std::uint8_t>(d), y);
        std::cout << std::hex << dist << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 12 && cmd == "terrainpointmatch") {
        std::uint32_t v[10]{};
        for (int i = 0; i < 10; ++i) {
            const auto lim = (i == 5) ? 0xffffULL : 0xffffffffULL;
            if (!parse_hex(argv[i + 2], lim, v[i])) return EXIT_FAILURE;
        }
        const std::array<mslug2::recomp::TerrainObjectPointSample, 1> cands{
            mslug2::recomp::TerrainObjectPointSample{v[6], v[7], v[8], v[9]}};
        const auto r = mslug2::recomp::find_matching_terrain_surface_at_point(
            v[0], v[1], v[2], v[3], v[4], static_cast<std::uint16_t>(v[5]), cands);
        std::cout << std::hex << (r.found ? 1U : 0U) << ' ' << r.final_x << ' ' << r.final_y << ' '
            << r.final_surface << ' ' << r.checked_count << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 11 && cmd == "terrainpointocc") {
        std::uint32_t v[9]{};
        for (int i = 0; i < 9; ++i) {
            if (!parse_hex(argv[i + 2], 0xffffffffULL, v[i])) return EXIT_FAILURE;
        }
        const std::array<mslug2::recomp::TerrainObjectPointSample, 1> cands{
            mslug2::recomp::TerrainObjectPointSample{v[5], v[6], v[7], v[8]}};
        const auto r = mslug2::recomp::query_terrain_point_occupied(
            v[0], v[1], v[2], v[3], v[4], cands);
        std::cout << std::hex << (r.occupied ? 1U : 0U) << ' ' << r.final_x << ' ' << r.final_y << ' '
            << r.final_surface << ' ' << r.final_cell_d7 << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 5 && cmd == "dynterrainslotdemo") {
        std::uint32_t desc = 0, ox = 0, oy = 0;
        if (!parse_hex(argv[2], 0xffffffffULL, desc) ||
            !parse_hex(argv[3], 0xffffULL, ox) ||
            !parse_hex(argv[4], 0xffffULL, oy)) {
            return EXIT_FAILURE;
        }
        mslug2::recomp::CartridgeRam ram{};
        mslug2::recomp::init_all_dynamic_terrain_slots_in_work_ram(ram);
        constexpr std::uint32_t kActor = 0x00101400U;
        mslug2::recomp::clear_actor_dynamic_terrain_slot_index_in_work_ram(ram, kActor);
        const auto write32 = [&](std::uint32_t addr, std::uint32_t val) {
            const auto off = static_cast<std::size_t>(addr - 0x00100000U);
            ram.bytes[off] = static_cast<std::uint8_t>(val >> 24U);
            ram.bytes[off + 1U] = static_cast<std::uint8_t>(val >> 16U);
            ram.bytes[off + 2U] = static_cast<std::uint8_t>(val >> 8U);
            ram.bytes[off + 3U] = static_cast<std::uint8_t>(val);
        };
        write32(kActor + 0x28U, 0x01000000U);
        write32(kActor + 0x2CU, 0x00C00000U);
        write32(kActor + 0x38U, 0x0010E76AU);
        const auto attached = mslug2::recomp::attach_or_update_dynamic_terrain_slot_in_work_ram(
            ram, kActor, desc,
            static_cast<std::int16_t>(static_cast<std::uint16_t>(ox)),
            static_cast<std::int16_t>(static_cast<std::uint16_t>(oy)));
        const auto released = mslug2::recomp::release_dynamic_terrain_slot_in_work_ram(ram, kActor);
        const auto rel_cd_off = static_cast<std::size_t>(released.slot_address - 0x00100000U) + 0x2AU;
        const std::uint16_t rel_cd = static_cast<std::uint16_t>(
            (static_cast<std::uint16_t>(ram.bytes[rel_cd_off]) << 8U) | ram.bytes[rel_cd_off + 1U]);
        const auto t1 = mslug2::recomp::tick_all_dynamic_terrain_slots_in_work_ram(ram);
        const auto t2 = mslug2::recomp::tick_all_dynamic_terrain_slots_in_work_ram(ram);
        std::cout << std::hex << static_cast<unsigned>(attached.slot_index) << ' '
            << attached.slot_address << ' ' << rel_cd << ' ' << t1.value_or(0xFFFFFFFFU) << ' ' << t2.value_or(0xFFFFFFFFU) << '\n';
        return EXIT_SUCCESS;
    }
    return -1;
}

static int handle_cartridge_system_and_aabb_probes(int argc, char** argv) {
    const auto parse_hex = [](const char* s, std::uint64_t limit, std::uint32_t& out) -> bool {
        char* end = nullptr;
        const auto value = std::strtoull(s, &end, 16);
        if (*s == '\0' || *end != '\0' || value > limit) return false;
        out = static_cast<std::uint32_t>(value);
        return true;
    };
    const std::string_view cmd(argv[1]);
    if (argc == 14 && cmd == "aabboverlap") {
        std::uint32_t v[12]{};
        for (int i = 0; i < 12; ++i) {
            if (!parse_hex(argv[i + 2], 0xffffULL, v[i])) return EXIT_FAILURE;
        }
        const auto s16 = [](std::uint32_t x) {
            return static_cast<std::int16_t>(static_cast<std::uint16_t>(x));
        };
        const bool hit = mslug2::recomp::test_aabb_overlap(
            s16(v[0]), s16(v[1]), {s16(v[2]), s16(v[3]), s16(v[4]), s16(v[5])},
            s16(v[6]), s16(v[7]), {s16(v[8]), s16(v[9]), s16(v[10]), s16(v[11])});
        std::cout << (hit ? 1U : 0U) << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 5 && cmd == "playerslottrans") {
        std::uint32_t cur = 0, ev = 0;
        if (!parse_hex(argv[3], 0xffULL, cur) || !parse_hex(argv[4], 0xffULL, ev)) {
            return EXIT_FAILURE;
        }
        std::ifstream rom(argv[2], std::ios::binary);
        std::array<std::uint8_t, mslug2::recomp::kPlayerSlotTransitionTableSize> tbl{};
        rom.seekg(static_cast<std::streamoff>(mslug2::recomp::kPlayerSlotTransitionTableOffset));
        rom.read(reinterpret_cast<char*>(tbl.data()), static_cast<std::streamsize>(tbl.size()));
        if (!rom) return EXIT_FAILURE;
        const auto r = mslug2::recomp::apply_player_slot_transition(
            tbl, static_cast<std::uint8_t>(cur), static_cast<std::uint8_t>(ev));
        if (!r) return EXIT_FAILURE;
        std::cout << std::hex << (r->trapped ? 1U : 0U) << ' ' << static_cast<unsigned>(r->next_status)
            << ' ' << static_cast<unsigned>(r->table_index) << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 3 && cmd == "lspcautoanim") {
        std::uint32_t spd = 0;
        if (!parse_hex(argv[2], 0xffffULL, spd)) return EXIT_FAILURE;
        mslug2::recomp::CartridgeRam ram{};
        const auto reg_w = mslug2::recomp::set_lspc_auto_anim_speed_in_work_ram(
            ram, static_cast<std::uint16_t>(spd));
        const auto rb = mslug2::recomp::get_lspc_auto_anim_speed_from_work_ram(ram);
        std::cout << std::hex << reg_w << ' ' << rb << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 7 && cmd == "cartuserentry") {
        std::uint32_t req = 0, mvs = 0, cty = 0, sec = 0, lspc = 0;
        if (!parse_hex(argv[2], 0xffULL, req) || !parse_hex(argv[3], 0xffULL, mvs) ||
            !parse_hex(argv[4], 0xffULL, cty) || !parse_hex(argv[5], 0xffffULL, sec) ||
            !parse_hex(argv[6], 0xffffULL, lspc)) {
            return EXIT_FAILURE;
        }
        mslug2::recomp::CartridgeRam ram{};
        ram.bytes[0xFDAEU] = static_cast<std::uint8_t>(req);
        ram.bytes[0xFD82U] = static_cast<std::uint8_t>(mvs);
        ram.bytes[0xFD83U] = static_cast<std::uint8_t>(cty);
        const auto r = mslug2::recomp::run_cartridge_user_entry_in_work_ram(
            ram, static_cast<std::uint16_t>(lspc), static_cast<std::uint16_t>(sec));
        std::cout << std::hex << static_cast<unsigned>(r.exit_kind) << ' ' << r.exit_target
            << ' ' << static_cast<unsigned>(ram.bytes[0x0002U]) << ' '
            << static_cast<unsigned>(ram.bytes[0xFDAFU]) << ' '
            << static_cast<unsigned>(r.init_call_count) << '\n';
        return EXIT_SUCCESS;
    }
    return -1;
}

static int handle_frame_scheduler_and_pause_probes(int argc, char** argv) {
    const auto parse_hex = [](const char* s, std::uint64_t limit, std::uint32_t& out) -> bool {
        char* end = nullptr;
        const auto value = std::strtoull(s, &end, 16);
        if (*s == '\0' || *end != '\0' || value > limit) return false;
        out = static_cast<std::uint32_t>(value);
        return true;
    };
    const std::string_view cmd(argv[1]);
    if (argc == 6 && cmd == "vblankgametick") {
        std::uint32_t sub = 0, busy = 0, ready = 0, queued = 0;
        if (!parse_hex(argv[2], 0xffULL, sub) || !parse_hex(argv[3], 0xffULL, busy) ||
            !parse_hex(argv[4], 0xffULL, ready) || !parse_hex(argv[5], 16ULL, queued)) {
            return EXIT_FAILURE;
        }
        mslug2::recomp::CartridgeRam ram{};
        ram.bytes[0x008AU] = static_cast<std::uint8_t>(sub);
        ram.bytes[0x008CU] = static_cast<std::uint8_t>(busy);
        const std::uint32_t sp_top = mslug2::recomp::kFrameSchedulerStackTopAddress;
        ram.bytes[0x1092U] = static_cast<std::uint8_t>(sp_top >> 24U);
        ram.bytes[0x1093U] = static_cast<std::uint8_t>(sp_top >> 16U);
        ram.bytes[0x1094U] = static_cast<std::uint8_t>(sp_top >> 8U);
        ram.bytes[0x1095U] = static_cast<std::uint8_t>(sp_top);
        for (std::uint32_t i = 0; i < queued; ++i) {
            mslug2::recomp::enqueue_frame_vblank_callback_in_work_ram(ram, i, 0x00010000U + i * 4U);
        }
        const auto r = mslug2::recomp::run_frame_vblank_game_tick_in_work_ram(ram, ready != 0U);
        std::cout << std::hex << (r.reentered_busy ? 1U : 0U) << ' '
            << static_cast<unsigned>(r.subframe_counter_10008a) << ' '
            << (r.reached_30hz_cadence ? 1U : 0U) << ' '
            << r.drained_callback_count << ' '
            << static_cast<unsigned>(r.vblank_done_flag_10008d) << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 8 && cmd == "pausepoll") {
        std::uint32_t v[6]{};
        for (int i = 0; i < 6; ++i) {
            const auto lim = (i == 3) ? 0xffffULL : 0xffULL;
            if (!parse_hex(argv[i + 2], lim, v[i])) return EXIT_FAILURE;
        }
        mslug2::recomp::CartridgeRam ram{};
        ram.bytes[0x0088U] = static_cast<std::uint8_t>(v[0]);
        ram.bytes[0xFD82U] = static_cast<std::uint8_t>(v[1]);
        ram.bytes[0x1099U] = static_cast<std::uint8_t>(v[2]);
        ram.bytes[0x6528U] = static_cast<std::uint8_t>(v[3] >> 8U);
        ram.bytes[0x6529U] = static_cast<std::uint8_t>(v[3] & 0xFFU);
        ram.bytes[0x652DU] = static_cast<std::uint8_t>(v[4]);
        ram.bytes[0x6533U] = static_cast<std::uint8_t>(v[5]);
        std::cout << std::hex << mslug2::recomp::poll_pause_start_select_buttons_from_work_ram(ram) << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 9 && cmd == "pausetick") {
        std::uint32_t v[7]{};
        for (int i = 0; i < 7; ++i) {
            const auto lim = (i == 5) ? 0xffffULL : 0xffULL;
            if (!parse_hex(argv[i + 2], lim, v[i])) return EXIT_FAILURE;
        }
        mslug2::recomp::CartridgeRam ram{};
        ram.bytes[0x1096U] = static_cast<std::uint8_t>(v[0]);
        ram.bytes[0x1098U] = static_cast<std::uint8_t>(v[1]);
        ram.bytes[0x1099U] = static_cast<std::uint8_t>(v[2]);
        ram.bytes[0x109AU] = static_cast<std::uint8_t>(v[3]);
        ram.bytes[0xFDB6U] = static_cast<std::uint8_t>(v[4]);
        ram.bytes[0x6528U] = static_cast<std::uint8_t>(v[5] >> 8U);
        ram.bytes[0x6529U] = static_cast<std::uint8_t>(v[5] & 0xFFU);
        ram.bytes[0x652DU] = static_cast<std::uint8_t>(v[6]);
        ram.bytes[0x109CU] = 0xFFU;
        const auto r = mslug2::recomp::step_pause_check_and_tick_in_work_ram(ram);
        std::cout << std::hex << r.return_mode_d0 << ' ' << (r.entered_pause ? 1U : 0U) << ' '
            << (r.exited_pause ? 1U : 0U) << ' ' << (r.single_step_frame ? 1U : 0U) << ' '
            << r.hud_string_address << '\n';
        return EXIT_SUCCESS;
    }
    return -1;
}

static int handle_actor_pool_sound_and_flash_probes(int argc, char** argv) {
    using namespace mslug2::recomp;
    if (argc==4 && std::string_view(argv[1])=="framewaitentry") {
        CartridgeRam ram{};
        std::ifstream input(argv[2],std::ios::binary);
        if (!input.read(reinterpret_cast<char*>(ram.bytes.data()),static_cast<std::streamsize>(ram.bytes.size()))) return EXIT_FAILURE;
        const auto result=begin_frame_root_wait_in_work_ram(ram);
        if (!result.accepted) return EXIT_FAILURE;
        std::cout<<std::hex<<result.video_address<<' '<<result.video_word<<' '<<result.next_pc<<'\n';
        std::ofstream output(argv[3],std::ios::binary);
        output.write(reinterpret_cast<const char*>(ram.bytes.data()),static_cast<std::streamsize>(ram.bytes.size()));
        return output ? EXIT_SUCCESS : EXIT_FAILURE;
    }
    if (argc==10 && (std::string_view(argv[1])=="actorsrootrender" || std::string_view(argv[1])=="actorsrootwait")) {
        // actorsrootrender <ram_in> <p1> <p2> <returned_a6> <limit> <bios> <flush 0|1> <ram_out>
        CartridgeRam ram{};
        std::ifstream input(argv[2],std::ios::binary), p1_file(argv[3],std::ios::binary), p2_file(argv[4],std::ios::binary);
        if (!input.read(reinterpret_cast<char*>(ram.bytes.data()),static_cast<std::streamsize>(ram.bytes.size()))) return EXIT_FAILURE;
        const std::vector<std::uint8_t> p1{std::istreambuf_iterator<char>(p1_file),std::istreambuf_iterator<char>()};
        const std::vector<std::uint8_t> p2{std::istreambuf_iterator<char>(p2_file),std::istreambuf_iterator<char>()};
        if (p1.size()!=0x100000U || p2.size()!=0x200000U) return EXIT_FAILURE;
        const auto previous=static_cast<std::uint32_t>(std::stoul(argv[5],nullptr,16));
        const auto limit=std::stoul(argv[6],nullptr,10);
        const std::string bios_text=argv[7];
        const auto bios=std::stoul(bios_text,nullptr,16);
        NativeActorHost host{};
        if (bios_text.size()==6U) {
            host.bios_d00046=static_cast<std::uint8_t>(bios>>16U);
            host.bios_credits_d00034=std::array<std::uint8_t,2>{static_cast<std::uint8_t>(bios>>8U),static_cast<std::uint8_t>(bios)};
        } else host.bios_d00046=static_cast<std::uint8_t>(bios);
        const auto flush=std::strtoul(argv[8],nullptr,10);
        if (flush>1U || limit==0U || limit>1000U) return EXIT_FAILURE;
        NeoGeoPaletteBanks banks{};
        NativeActorsToRootResult result{};
        if (std::string_view(argv[1])=="actorsrootwait") {
            auto combined=run_native_actors_to_root_wait_in_work_ram(ram,p1,p2,previous,limit,host,flush ? &banks : nullptr);
            if (!combined.wait.accepted || combined.wait.next_pc!=0x1650U) return EXIT_FAILURE;
            result=std::move(combined.render);
        } else result=run_native_actors_to_root_render_in_work_ram(ram,p1,p2,previous,limit,host,flush ? &banks : nullptr);
        if (result.actors.stop!=NativeActorSegmentStop::boundary || result.actors.handlers_called!=limit ||
            !result.root.accepted || !result.root.frame.render.scene.handoff_written) return EXIT_FAILURE;
        for (const auto& event:result.video_writes) {
            if (event.width==4U) std::cout<<std::hex<<event.address<<':'<<(event.value>>16U)<<":2;"
                                           <<event.address+2U<<':'<<(event.value&0xffffU)<<":2;";
            else std::cout<<std::hex<<event.address<<':'<<event.value<<':'<<static_cast<unsigned>(event.width)<<';';
        }
        std::cout<<'\n';
        const char* hex="0123456789abcdef";
        const auto emit=[&](std::uint8_t v) {std::cout<<hex[v>>4U]<<hex[v&15U];};
        if (flush) for (const auto word:banks.bank0) {emit(static_cast<std::uint8_t>(word>>8U));emit(static_cast<std::uint8_t>(word));}
        std::cout<<'\n';
        std::ofstream output(argv[9],std::ios::binary);
        output.write(reinterpret_cast<const char*>(ram.bytes.data()),static_cast<std::streamsize>(ram.bytes.size()));
        return output ? EXIT_SUCCESS : EXIT_FAILURE;
    }
    if(argc==6 && (std::string_view(argv[1])=="rootrendersnapshot" ||
                   std::string_view(argv[1])=="rootrenderflushsnapshot" ||
                   std::string_view(argv[1])=="rootrenderindependentsnapshot" ||
                   std::string_view(argv[1])=="rootrenderindependentflushsnapshot")) {
        const auto command=std::string_view(argv[1]);
        const bool flush=command=="rootrenderflushsnapshot" || command=="rootrenderindependentflushsnapshot";
        const bool independent=command=="rootrenderindependentsnapshot" || command=="rootrenderindependentflushsnapshot";
        CartridgeRam ram{}; std::ifstream input(argv[2],std::ios::binary);
        if(!input.read(reinterpret_cast<char*>(ram.bytes.data()),static_cast<std::streamsize>(ram.bytes.size()))) return EXIT_FAILURE;
        std::ifstream file(argv[3],std::ios::binary); if(!file) return EXIT_FAILURE;
        const std::vector<std::uint8_t> p2{std::istreambuf_iterator<char>(file),std::istreambuf_iterator<char>()};
        char* end=nullptr; const auto d0=std::strtoul(argv[4],&end,16);
        if(*argv[4]=='\0'||*end!='\0'||d0>255UL) return EXIT_FAILURE;
        const auto d5=std::strtoul(argv[5],&end,16);
        if(*argv[5]=='\0'||*end!='\0'||d5>255UL) return EXIT_FAILURE;
        std::vector<std::array<std::uint32_t,3>> events;
        const auto sink=[&](std::uint32_t address,std::uint32_t value,std::uint8_t width) {
            if(width==4U) {events.push_back({address,value>>16U,2U});events.push_back({address+2U,value&0xffffU,2U});}
            else events.push_back({address,value,width});
        };
        FrameRootRenderResult result{};
        NeoGeoPaletteBanks banks{};
        if(independent) {
            const auto combined=render_frame_root_without_register_handoffs_in_work_ram(ram,p2,flush ? &banks : nullptr,sink);
            if(!combined.accepted || (flush && !combined.frame.palette_vblank_applied)) return EXIT_FAILURE;
            result=combined.frame.render;
        } else if(flush) {
            const auto combined=render_frame_root_with_palette_vblank_in_work_ram(
                ram,banks,p2,static_cast<std::uint8_t>(d0),static_cast<std::uint8_t>(d5),sink);
            if(!combined.palette_vblank_applied) return EXIT_FAILURE;
            result=combined.render;
        } else result=render_frame_root_in_work_ram(ram,p2,static_cast<std::uint8_t>(d0),static_cast<std::uint8_t>(d5),sink);
        if(!result.display.completed || !result.scene.sprite_writes_submitted || !result.scene.handoff_written) return EXIT_FAILURE;
        const char* hex="0123456789abcdef";
        const auto emit=[&](std::uint8_t v){std::cout<<hex[v>>4U]<<hex[v&15U];};
        for(std::size_t i=0x6656U;i<0xc248U;++i) emit(ram.bytes[i]);
        std::cout<<' ';
        for(const auto base:std::array<std::uint32_t,4>{0x10c538U,0x10d5beU,0x10e644U,0x10e6caU})
            for(unsigned n=0;n<4U;++n) emit(ram.bytes[base-0x100000U+0x82U+n]);
        std::cout<<'\n';
        for(const auto& e:events) std::cout<<std::hex<<e[0]<<':'<<e[1]<<':'<<e[2]<<';';
        std::cout<<'\n';
        if(flush) {
            for(const auto word:banks.bank0) {emit(static_cast<std::uint8_t>(word>>8U));emit(static_cast<std::uint8_t>(word));}
            std::cout<<'\n';
        }
        return EXIT_SUCCESS;
    }
    if (argc==5 && std::string_view(argv[1])=="staged0snapshot") {
        CartridgeRam ram{}; std::ifstream input(argv[2],std::ios::binary);
        if(!input.read(reinterpret_cast<char*>(ram.bytes.data()),static_cast<std::streamsize>(ram.bytes.size()))) return EXIT_FAILURE;
        std::ifstream file(argv[3],std::ios::binary); if(!file) return EXIT_FAILURE;
        const std::vector<std::uint8_t> p2{std::istreambuf_iterator<char>(file),std::istreambuf_iterator<char>()};
        char* end=nullptr;const auto d5=std::strtoul(argv[4],&end,16);
        if(*argv[4]=='\0'||*end!='\0'||d5>255UL) return EXIT_FAILURE;
        const auto result=sort_and_stage_lspc_sprites_in_work_ram(ram,p2,static_cast<std::uint8_t>(d5));
        if(!result.valid || !result.returned_d0) return EXIT_FAILURE;
        std::cout << std::hex << *result.returned_d0 << '\n'; return EXIT_SUCCESS;
    }
    if(argc>=3 && std::string_view(argv[1])=="roothandoffmany") {
        for(int i=2;i<argc;++i) {
            char* end=nullptr; const auto d0=std::strtoul(argv[i],&end,16);
            if(*argv[i]=='\0'||*end!='\0'||d0>255UL) return EXIT_FAILURE;
            bool emitted=false;
            if(!finish_frame_root_sprite_handoff(static_cast<std::uint8_t>(d0),
                [&](std::uint32_t address,std::uint32_t value,std::uint8_t width) {
                    emitted=true; std::cout<<std::hex<<address<<' '<<value<<' '<<static_cast<unsigned>(width)<<'\n';
                }) || !emitted) return EXIT_FAILURE;
        }
        return EXIT_SUCCESS;
    }
    if (argc==5 && std::string_view(argv[1])=="spriteflushsnapshot") {
        CartridgeRam ram{}; std::ifstream input(argv[2],std::ios::binary);
        if(!input.read(reinterpret_cast<char*>(ram.bytes.data()),static_cast<std::streamsize>(ram.bytes.size()))) return EXIT_FAILURE;
        std::ifstream file(argv[3],std::ios::binary); if(!file) return EXIT_FAILURE;
        const std::vector<std::uint8_t> p2{std::istreambuf_iterator<char>(file),std::istreambuf_iterator<char>()};
        char* end=nullptr;const auto d5=std::strtoul(argv[4],&end,16);
        if(*argv[4]=='\0'||*end!='\0'||d5>255UL) return EXIT_FAILURE;
        const auto result=flush_lspc_sprites_vblank_in_work_ram(ram,p2,static_cast<std::uint8_t>(d5));
        const char* hex="0123456789abcdef";
        for(std::size_t i=0x6656U;i<0x9218U;++i){const auto v=ram.bytes[i];std::cout<<hex[v>>4U]<<hex[v&15U];}
        std::cout << ' ' << std::hex << static_cast<unsigned>(ram.bytes[0x14]) << ' '
                  << static_cast<unsigned>(ram.bytes[0x15]) << ' ' << static_cast<unsigned>(result.d5_low_byte_out)
                  << ' ' << result.carry_flushed << '\n';
        for(const auto& write:result.vram_writes) std::cout << std::hex << write.address << ':' << write.value << ';';
        std::cout << '\n'; return EXIT_SUCCESS;
    }
    if ((argc==5 && std::string_view(argv[1])=="spritestagesnapshot") ||
        (argc==6 && (std::string_view(argv[1])=="rootscenestagesnapshot" ||
                     std::string_view(argv[1])=="rootscenevideosnapshot"))) {
        const bool with_video=std::string_view(argv[1])=="rootscenevideosnapshot";
        const bool scene=with_video || std::string_view(argv[1])=="rootscenestagesnapshot";
        CartridgeRam ram{}; std::ifstream input(argv[2],std::ios::binary);
        if(!input.read(reinterpret_cast<char*>(ram.bytes.data()),static_cast<std::streamsize>(ram.bytes.size()))) return EXIT_FAILURE;
        std::ifstream file(argv[3],std::ios::binary); if(!file) return EXIT_FAILURE;
        const std::vector<std::uint8_t> p2{std::istreambuf_iterator<char>(file),std::istreambuf_iterator<char>()};
        char* end=nullptr;const auto d5=std::strtoul(argv[4],&end,16);
        if(*argv[4]=='\0'||*end!='\0'||d5>255UL) return EXIT_FAILURE;
        std::uint8_t d0=0U;
        if(scene) {
            const auto value=std::strtoul(argv[5],&end,16);
            if(*argv[5]=='\0'||*end!='\0'||value>255UL) return EXIT_FAILURE;
            d0=static_cast<std::uint8_t>(value);
        }
        bool shadow=false; std::uint8_t shadow_value=0U;
        std::vector<std::array<std::uint32_t,3>> video_events;
        LspcStageSpritesResult result{};
        if(scene) {
            const auto sink=[&](std::uint32_t address,std::uint32_t value,std::uint8_t width) {
                if(address==0x3a0011U && width==1U) {shadow=true;shadow_value=static_cast<std::uint8_t>(value);}
                if(with_video) video_events.push_back({address,value,width});
            };
            if(with_video) {
                auto combined=stage_frame_root_scene_with_video_in_work_ram(ram,p2,d0,static_cast<std::uint8_t>(d5),sink);
                if(!combined.staged.scene.scene.completed || !combined.sprite_writes_submitted || !combined.handoff_written) return EXIT_FAILURE;
                result=std::move(combined.staged.sprites);
            } else {
                auto combined=stage_frame_root_scene_in_work_ram(ram,p2,d0,static_cast<std::uint8_t>(d5),sink);
                if(!combined.scene.scene.completed) return EXIT_FAILURE;
                result=std::move(combined.sprites);
            }
        } else result=sort_and_stage_lspc_sprites_in_work_ram(ram,p2,static_cast<std::uint8_t>(d5));
        if(!result.valid) return EXIT_FAILURE;
        const char* hex="0123456789abcdef";
        for(std::size_t i=0x6656U;i<0x9218U;++i){const auto v=ram.bytes[i];std::cout<<hex[v>>4U]<<hex[v&15U];}
        std::cout << ' ' << std::hex << static_cast<unsigned>(ram.bytes[0x14]) << ' '
                  << static_cast<unsigned>(ram.bytes[0x15]) << ' ' << static_cast<unsigned>(result.d5_low_byte_out);
        if(scene) {
            std::cout << ' ';
            for(const auto base:std::array<std::uint32_t,4>{0x10c538U,0x10d5beU,0x10e644U,0x10e6caU})
                for(unsigned n=0;n<4U;++n) {const auto v=ram.bytes[base-0x100000U+0x82U+n];std::cout<<hex[v>>4U]<<hex[v&15U];}
            std::cout << ' ';
            if(shadow) {std::cout<<hex[shadow_value>>4U]<<hex[shadow_value&15U];} else std::cout<<"none";
        }
        std::cout << '\n';
        for(const auto& write:result.vram_writes) std::cout << std::hex << write.address << ':' << write.value << ';';
        std::cout << '\n';
        if(with_video) {
            for(const auto& event:video_events) std::cout<<std::hex<<event[0]<<':'<<event[1]<<':'<<event[2]<<';';
            std::cout << '\n';
        }
        return EXIT_SUCCESS;
    }
    if (argc>=3 && (std::string_view(argv[1])=="stagelatchmany" || std::string_view(argv[1])=="rootlatchscenemany")) {
        const bool scene=std::string_view(argv[1])=="rootlatchscenemany";
        constexpr std::array<std::uint32_t,4> bases{0x10c538U,0x10d5beU,0x10e644U,0x10e6caU};
        const auto digit=[](char c)->int{if(c>='0'&&c<='9')return c-'0';if(c>='a'&&c<='f')return c-'a'+10;return -1;};
        for(int i=2;i<argc;++i) {
            const std::string_view s(argv[i]); if(s.size()!=(scene ? 76U : 72U)) return EXIT_FAILURE;
            CartridgeRam ram{};
            for(std::size_t n=0;n<36U;++n) {
                const int hi=digit(s[n*2]),lo=digit(s[n*2+1]); if(hi<0||lo<0) return EXIT_FAILURE;
                const auto base=bases[n/9U]-0x100000U;
                const auto offset=n%9U<8U ? 0x14U+n%9U : 0x25U;
                ram.bytes[base+offset]=static_cast<std::uint8_t>((hi<<4)|lo);
            }
            std::array<StageLayerLatchedScrollPixels,4> result{};
            bool shadow=false; std::uint8_t shadow_value=0U;
            if(scene) {
                const int a=digit(s[72]),b=digit(s[73]),c=digit(s[74]),d=digit(s[75]);
                if(a<0||b<0||c<0||d<0) return EXIT_FAILURE;
                ram.bytes[0xf000U]=static_cast<std::uint8_t>((a<<4)|b);
                const auto combined=begin_frame_root_latched_scene_in_work_ram(ram,static_cast<std::uint8_t>((c<<4)|d),
                    [&](std::uint32_t address,std::uint32_t value,std::uint8_t width) {
                        if(address==0x3a0011U && width==1U){shadow=true; shadow_value=static_cast<std::uint8_t>(value);}
                    });
                if(!combined.scene.completed) return EXIT_FAILURE;
                result=combined.layers;
            } else result=latch_stage_scroll_layers_in_work_ram(ram);
            const char* hex="0123456789abcdef";
            const auto emit=[&](std::uint8_t x){std::cout<<hex[x>>4U]<<hex[x&15U];};
            for(auto base:bases) for(unsigned n=0;n<4U;++n) emit(ram.bytes[base-0x100000U+0x82U+n]);
            std::cout << ' ';
            for(auto p:result) for(auto word:{static_cast<std::uint16_t>(p.render_x_82),static_cast<std::uint16_t>(p.render_y_84)}) {
                emit(static_cast<std::uint8_t>(word>>8U)); emit(static_cast<std::uint8_t>(word));
            }
            if(scene) {std::cout << ' '; if(shadow) emit(shadow_value); else std::cout << "none";}
            std::cout << '\n';
        }
        return EXIT_SUCCESS;
    }
    if (argc==4 && std::string_view(argv[1])=="framedisplaystart") {
        CartridgeRam ram{}; std::ifstream input(argv[2],std::ios::binary);
        if(!input.read(reinterpret_cast<char*>(ram.bytes.data()),static_cast<std::streamsize>(ram.bytes.size()))) return EXIT_FAILURE;
        std::ifstream file(argv[3],std::ios::binary); if(!file) return EXIT_FAILURE;
        const std::vector<std::uint8_t> p2{std::istreambuf_iterator<char>(file),std::istreambuf_iterator<char>()};
        std::vector<std::array<std::uint32_t,3>> writes;
        const auto result=begin_frame_root_display_in_work_ram(ram,p2,
            [&](std::uint32_t address,std::uint32_t value,std::uint8_t width){writes.push_back({address,value,width});});
        if(!result.completed || writes.size()!=2U) return EXIT_FAILURE;
        const char* hex="0123456789abcdef";
        for(std::size_t i=0x921aU;i<0xc248U;++i) {const auto v=ram.bytes[i]; std::cout<<hex[v>>4U]<<hex[v&15U];}
        std::cout << ' ' << std::hex << writes[0][0] << ':' << writes[0][1] << ':' << writes[0][2]
                  << ' ' << writes[1][0] << ':' << writes[1][1] << ':' << writes[1][2] << '\n';
        return EXIT_SUCCESS;
    }
    if (argc==5 && (std::string_view(argv[1])=="frameinputwait" || std::string_view(argv[1])=="framepauseiterate")) {
        const bool iterate=std::string_view(argv[1])=="framepauseiterate";
        CartridgeRam ram{};
        std::ifstream input(argv[2],std::ios::binary);
        if(!input.read(reinterpret_cast<char*>(ram.bytes.data()),static_cast<std::streamsize>(ram.bytes.size()))) return EXIT_FAILURE;
        std::ifstream file(argv[3],std::ios::binary); if(!file) return EXIT_FAILURE;
        const std::vector<std::uint8_t> p2{std::istreambuf_iterator<char>(file),std::istreambuf_iterator<char>()};
        char* end=nullptr; const auto actor=std::strtoul(argv[4],&end,16);
        if (*argv[4]=='\0' || *end!='\0' || actor<0x100000UL || actor>0x10ff90UL || (actor&1UL)) return EXIT_FAILURE;
        PauseWaitStartResult wait{};
        if (iterate) {
            std::uint32_t address=0U,value=0U;
            const auto result=resume_pause_and_continue_wait_in_work_ram(ram,static_cast<std::uint32_t>(actor),{},p2,
                HardwareInputPorts{0x7fU,0xffU,0xfdU},[&](std::uint32_t a,std::uint32_t v){address=a;value=v;});
            if(!result.resume.resumed || !result.resume.frame.prelude.input_completed || !result.wait ||
                (result.wait->palette_called && !result.wait->palette_completed) ||
                address!=0x3c0000U || value!=0x82000000U) return EXIT_FAILURE;
            wait=*result.wait;
        } else {
            const auto result=run_frame_input_root_and_start_wait_in_work_ram(
                ram,static_cast<std::uint32_t>(actor),{},p2,HardwareInputPorts{0x7fU,0xffU,0xfdU});
            if (!result.frame.valid_actor || !result.frame.prelude.input_completed || !result.wait ||
                !result.wait->palette_completed) return EXIT_FAILURE;
            wait=*result.wait;
        }
        constexpr std::array<std::pair<std::uint32_t,unsigned>,10> ranges{{
            {0x100088U,1U},{0x101096U,14U},{0x10651cU,26U},{0x106542U,3U},
            {0x10f000U,5U},{0x10fd82U,1U},{0x10fd94U,1U},{0x10fd9aU,1U},{0x10fdafU,1U},{0x10fdb6U,4U}}};
        const char* hex="0123456789abcdef";
        const auto emit=[&](std::uint8_t x){std::cout<<hex[x>>4U]<<hex[x&15U];};
        for(auto [base,size]:ranges) for(unsigned n=0;n<size;++n) emit(ram.bytes[base-0x100000U+n]);
        const auto off=static_cast<std::size_t>(actor-0x100000UL);
        std::cout << ' ';
        for(auto v:std::array<std::uint8_t,8>{ram.bytes[0xeU],ram.bytes[0xfU],ram.bytes[0x8eU],ram.bytes[0x8fU],
            ram.bytes[off+0x6cU],ram.bytes[off+0x6dU],ram.bytes[off+0x6eU],ram.bytes[0x5b0aU]}) emit(v);
        std::cout << ' ';
        for(std::size_t i=0x921aU;i<0xc248U;++i) emit(ram.bytes[i]);
        std::cout << ' ' << std::hex << wait.next_address << '\n';
        return EXIT_SUCCESS;
    }
    if (argc==4 && std::string_view(argv[1])=="pausewaitpalettestart") {
        CartridgeRam ram{};
        std::ifstream input(argv[2],std::ios::binary);
        if (!input.read(reinterpret_cast<char*>(ram.bytes.data()),static_cast<std::streamsize>(ram.bytes.size()))) return EXIT_FAILURE;
        std::ifstream file(argv[3],std::ios::binary);
        if (!file) return EXIT_FAILURE;
        const std::vector<std::uint8_t> p2{std::istreambuf_iterator<char>(file),std::istreambuf_iterator<char>()};
        const auto result=begin_pause_vblank_wait_in_work_ram(ram,p2);
        if (!result.palette_completed) return EXIT_FAILURE;
        const char* hex="0123456789abcdef";
        for (std::size_t i=0x921aU;i<0xc248U;++i) {
            const auto v=ram.bytes[i]; std::cout<<hex[v>>4U]<<hex[v&15U];
        }
        std::cout << ' ' << std::hex << result.next_address << '\n';
        return EXIT_SUCCESS;
    }
    if (argc==8 && std::string_view(argv[1])=="cameradrive") {
        // P1 0x08F980..0x08FAF9 (player-follow camera driver with tick and script) on a work-RAM image:
        //   cameradrive <ram_in> <p1> <p2> <a6 hex> <ram_out> <writes_out>
        // Prints "d0 d1 probe_d7" then 17 command counts and held waits. Exit 3: a host-only path was reached.
        const auto load=[](const char* path) {
            std::ifstream file(path,std::ios::binary);
            return std::vector<std::uint8_t>{std::istreambuf_iterator<char>(file),std::istreambuf_iterator<char>()};
        };
        CartridgeRam ram{};
        std::ifstream input(argv[2],std::ios::binary);
        if (!input.read(reinterpret_cast<char*>(ram.bytes.data()),static_cast<std::streamsize>(ram.bytes.size()))) return EXIT_FAILURE;
        const auto p1=load(argv[3]), p2=load(argv[4]);
        if (p1.empty() || p2.empty()) return EXIT_FAILURE;
        const auto a6=static_cast<std::uint32_t>(std::stoul(argv[5],nullptr,16));
        const auto [d0,d1]=stage_camera_follow_delta(ram,a6);
        const auto probe=probe_stage_camera_players(ram);
        std::ofstream writes(argv[7]);
        StageLayerRamContext context{ram,p1,p2,[&](std::uint32_t address,std::uint16_t value) {
            char text[24]; std::snprintf(text,sizeof(text),"%06x %04x\n",address,value); writes<<text;
        }};
        const auto result=drive_stage_camera_in_work_ram(context,a6,StageCameraScriptHost{});
        std::cout<<std::hex<<d0<<' '<<d1<<' '<<probe.d7<<std::dec;
        for (const auto count:result.commands) std::cout<<' '<<count;
        std::cout<<' '<<result.waits_held<<'\n';
        if (result.needs_host) return 3;
        if (!result.ok) return EXIT_FAILURE;
        std::ofstream output(argv[6],std::ios::binary);
        output.write(reinterpret_cast<const char*>(ram.bytes.data()),static_cast<std::streamsize>(ram.bytes.size()));
        return output ? EXIT_SUCCESS : EXIT_FAILURE;
    }
    if (argc==5 && (std::string_view(argv[1])=="actordispatchbatch" || std::string_view(argv[1])=="actorsecondbatch" ||
                    std::string_view(argv[1])=="actorcallbackbatch")) {
        // actordispatchbatch <p1> <p2> <list>: like actordispatch for every "<ram_in> <a6> <bios> <ram_out>" line of
        // <list>, loading the ROMs once. Prints one line per sample: "<index> <status> <resume_a6> <lspc_writes>"
        // with status 0 (ok), 1 (rejected) or 2 (no native translation).
        // actorsecondbatch: the same by the state's second translation, status 2 without one.
        // actorcallbackbatch: <ram_out> is followed by the animation callback or stage hook to run and its A0.
        const bool second=std::string_view(argv[1])=="actorsecondbatch", callbacks=std::string_view(argv[1])=="actorcallbackbatch";
        std::ifstream p1_file(argv[2],std::ios::binary), p2_file(argv[3],std::ios::binary);
        const std::vector<std::uint8_t> p1{std::istreambuf_iterator<char>(p1_file),std::istreambuf_iterator<char>()};
        const std::vector<std::uint8_t> p2{std::istreambuf_iterator<char>(p2_file),std::istreambuf_iterator<char>()};
        if (p1.size()!=0x100000U || p2.size()!=0x200000U) return EXIT_FAILURE;
        std::ifstream list(argv[4]);
        auto ram=std::make_unique<CartridgeRam>();
        std::string in_path, a6_text, bios_text, out_path;
        for (std::size_t index=0; list>>in_path>>a6_text>>bios_text>>out_path; ++index) {
            std::ifstream input(in_path,std::ios::binary);
            if (!input.read(reinterpret_cast<char*>(ram->bytes.data()),static_cast<std::streamsize>(ram->bytes.size()))) return EXIT_FAILURE;
            NativeActorHost host{};
            const auto bios=std::stoul(bios_text,nullptr,16);
            if (bios_text.size()==6U) {
                host.bios_d00046=static_cast<std::uint8_t>(bios>>16U);
                host.bios_credits_d00034=std::array<std::uint8_t,2>{static_cast<std::uint8_t>(bios>>8U),static_cast<std::uint8_t>(bios)};
            } else {
                host.bios_d00046=static_cast<std::uint8_t>(bios);
            }
            const auto a6=static_cast<std::uint32_t>(std::stoul(a6_text,nullptr,16));
            MSLUG_RESET_TRAIL();
            std::string target, payload;
            if (callbacks && !(list>>target>>payload)) return EXIT_FAILURE;
            const auto r=callbacks ? run_actor_callback_in_work_ram(*ram,p1,p2,a6,static_cast<std::uint32_t>(std::stoul(target,nullptr,16)),
                                         static_cast<std::uint32_t>(std::stoul(payload,nullptr,16)),host) :
                second ? dispatch_second_translation_in_work_ram(*ram,p1,p2,a6,host) : dispatch_native_actor_in_work_ram(*ram,p1,p2,a6,host);
            std::cout<<std::dec<<index<<' '<<(!r.known ? 2 : !r.ok ? 1 : 0)<<' '<<std::hex<<r.resume_actor_a6<<' ';
            if (r.lspc_writes.empty()) std::cout<<'-';
            for (std::size_t i=0;i<r.lspc_writes.size();++i)
                std::cout<<(i?";":"")<<std::setw(6)<<std::setfill('0')<<r.lspc_writes[i].address<<':'
                         <<std::setw(4)<<r.lspc_writes[i].data;
            std::cout<<std::setfill(' ')<<'\n';
#if defined(MSLUG_DEV_DIAGNOSTICS)   // a Debug probe says on stderr what declined
            if (r.known && !r.ok) {
                const auto& trail=diagnostics::trail;
                for (std::size_t k=0;k<trail.count;++k)
                    std::cerr<<std::dec<<index<<": "<<trail.events[k].reason<<" 0x"<<std::hex<<trail.events[k].detail<<std::dec<<' '
                             <<trail.events[k].site.function_name()<<':'<<trail.events[k].site.line()<<'\n';
            }
#endif
            if (r.known && r.ok) {
                std::ofstream output(out_path,std::ios::binary);
                output.write(reinterpret_cast<const char*>(ram->bytes.data()),static_cast<std::streamsize>(ram->bytes.size()));
            }
        }
        return EXIT_SUCCESS;
    }
    if ((argc==8 && std::string_view(argv[1])=="actordispatch") ||
        ((argc==9 || argc==10) && std::string_view(argv[1])=="actorsegment")) {
        // Native actor handler dispatch on a work-RAM image:
        //   actordispatch <ram_in> <p1> <p2> <a6 hex> <bios hex> <ram_out>
        //   actorsegment <ram_in> <p1> <p2> <returned_a6 hex> <boundary_a6 hex> <bios hex> <ram_out> [count]
        // Prints "resume_a6 lspc_writes". Exit 2 when the handler has no native translation.
        std::ifstream p1_file(argv[3],std::ios::binary), p2_file(argv[4],std::ios::binary);
        std::vector<std::uint8_t> p1{std::istreambuf_iterator<char>(p1_file),std::istreambuf_iterator<char>()};
        std::vector<std::uint8_t> p2{std::istreambuf_iterator<char>(p2_file),std::istreambuf_iterator<char>()};
        CartridgeRam ram{};
        std::ifstream input(argv[2],std::ios::binary);
        if (p1.size()!=0x100000U || p2.size()!=0x200000U ||
            !input.read(reinterpret_cast<char*>(ram.bytes.data()),static_cast<std::streamsize>(ram.bytes.size()))) return EXIT_FAILURE;
        // <bios> is 2 hex digits (0xD00046) or 6 (0xD00046, 0xD00034, 0xD00035: MVS credits).
        const bool segment=std::string_view(argv[1])=="actorsegment";
        const std::string bios_text=argv[segment ? 7 : 6];
        NativeActorHost host{};
        const auto bios=std::stoul(bios_text,nullptr,16);
        if (bios_text.size()==6U) {
            host.bios_d00046=static_cast<std::uint8_t>(bios>>16U);
            host.bios_credits_d00034=std::array<std::uint8_t,2>{static_cast<std::uint8_t>(bios>>8U),static_cast<std::uint8_t>(bios)};
        } else {
            host.bios_d00046=static_cast<std::uint8_t>(bios);
        }
        NativeActorDispatchResult r{};
        if (segment) {
            const auto count=argc==10 ? std::stoul(argv[9],nullptr,10) : 1UL;
            if (count==0U || count>1000U) return EXIT_FAILURE;
            const auto result=run_native_actor_segment_in_work_ram(ram,p1,p2,
                static_cast<std::uint32_t>(std::stoul(argv[5],nullptr,16)),
                static_cast<std::uint32_t>(std::stoul(argv[6],nullptr,16)),count,host);
            if (result.stop==NativeActorSegmentStop::unknown_handler) return 2;
            if (result.stop!=NativeActorSegmentStop::boundary || result.handlers_called!=count) return EXIT_FAILURE;
            r.known=true; r.ok=true; r.resume_actor_a6=result.returned_actor_a6; r.lspc_writes=result.lspc_writes;
        } else {
            r=dispatch_native_actor_in_work_ram(ram,p1,p2,static_cast<std::uint32_t>(std::stoul(argv[5],nullptr,16)),host);
            if (!r.known) return 2;
            if (!r.ok) return EXIT_FAILURE;
        }
        // Second token: the handler's LSPC register writes ("address:data;..." or "-").
        std::cout<<std::hex<<r.resume_actor_a6<<' ';
        if (r.lspc_writes.empty()) std::cout<<'-';
        for (std::size_t i=0;i<r.lspc_writes.size();++i)
            std::cout<<(i?";":"")<<std::setw(6)<<std::setfill('0')<<r.lspc_writes[i].address<<':'
                     <<std::setw(4)<<r.lspc_writes[i].data;
        std::cout<<std::setfill(' ')<<'\n';
        std::ofstream output(argv[segment ? 8 : 7],std::ios::binary);
        output.write(reinterpret_cast<const char*>(ram.bytes.data()),static_cast<std::streamsize>(ram.bytes.size()));
        return output ? EXIT_SUCCESS : EXIT_FAILURE;
    }
    if (argc==7 && std::string_view(argv[1])=="terrainentry") {
        // Terrain-collision entry P1 0x099D6A on a work-RAM image:
        //   terrainentry <ram_in> <p1> <p2> <a6 hex> <ram_out>
        // Prints "flags parent surface status13 status14". Exit 3: an address outside the machine's memory, or the TRAP.
        std::ifstream p1_file(argv[3],std::ios::binary), p2_file(argv[4],std::ios::binary);
        std::vector<std::uint8_t> p1{std::istreambuf_iterator<char>(p1_file),std::istreambuf_iterator<char>()};
        std::vector<std::uint8_t> p2{std::istreambuf_iterator<char>(p2_file),std::istreambuf_iterator<char>()};
        CartridgeRam ram{};
        std::ifstream input(argv[2],std::ios::binary);
        if (p1.size()!=0x100000U || p2.size()!=0x200000U ||
            !input.read(reinterpret_cast<char*>(ram.bytes.data()),static_cast<std::streamsize>(ram.bytes.size()))) return EXIT_FAILURE;
        const auto r=mslug2::recomp::run_terrain_collision_entry_in_work_ram(ram,p1,p2,
            static_cast<std::uint32_t>(std::stoul(argv[5],nullptr,16)));
        if (!r) return 3;
        std::cout<<std::hex<<r->collision.flags<<' '<<r->collision.parent_ptr<<' '<<r->collision.surface<<' '
                 <<static_cast<unsigned>(r->status.flags_13)<<' '<<static_cast<unsigned>(r->status.flags_14)<<'\n';
        std::ofstream output(argv[6],std::ios::binary);
        output.write(reinterpret_cast<const char*>(ram.bytes.data()),static_cast<std::streamsize>(ram.bytes.size()));
        return output ? EXIT_SUCCESS : EXIT_FAILURE;
    }
    if (argc==6 && std::string_view(argv[1])=="eventscript") {
        // Event-script actor dispatch (P1 0x0906D6/0x0906E0/0x090B82/0x090B98) on a work-RAM image:
        //   eventscript <ram_in> <p1> <a6 hex> <ram_out>
        // Prints "resume_a6 despawned spawned forks random_draws immediates waits_released".
        std::ifstream p1_file(argv[3],std::ios::binary);
        std::vector<std::uint8_t> p1{std::istreambuf_iterator<char>(p1_file),std::istreambuf_iterator<char>()};
        CartridgeRam ram{};
        std::ifstream input(argv[2],std::ios::binary);
        if (p1.size()!=0x100000U || !input.read(reinterpret_cast<char*>(ram.bytes.data()),static_cast<std::streamsize>(ram.bytes.size()))) return EXIT_FAILURE;
        const auto r=run_event_script_actor_in_work_ram(ram,p1,static_cast<std::uint32_t>(std::stoul(argv[4],nullptr,16)));
        if (!r.ok) return EXIT_FAILURE;
        std::cout<<std::hex<<r.resume_actor_a6<<std::dec<<' '<<r.despawned<<' '<<r.spawned<<' '<<r.forks<<' '<<r.random_draws
                 <<' '<<r.immediates<<' '<<r.waits_released<<'\n';
        std::ofstream output(argv[5],std::ios::binary);
        output.write(reinterpret_cast<const char*>(ram.bytes.data()),static_cast<std::streamsize>(ram.bytes.size()));
        return output ? EXIT_SUCCESS : EXIT_FAILURE;
    }
    if (argc==8 && std::string_view(argv[1])=="missionframe") {
        // P1 0x08F95C (mission per-frame routine) on a work-RAM image:
        //   missionframe <ram_in> <p1> <p2> <a6 hex> <ram_out> <writes_out>
        // Prints "players_present" then 17 camera command counts and held waits. Exit 3: host-only path.
        const auto load=[](const char* path) {
            std::ifstream file(path,std::ios::binary);
            return std::vector<std::uint8_t>{std::istreambuf_iterator<char>(file),std::istreambuf_iterator<char>()};
        };
        CartridgeRam ram{};
        std::ifstream input(argv[2],std::ios::binary);
        if (!input.read(reinterpret_cast<char*>(ram.bytes.data()),static_cast<std::streamsize>(ram.bytes.size()))) return EXIT_FAILURE;
        const auto p1=load(argv[3]), p2=load(argv[4]);
        if (p1.empty() || p2.empty()) return EXIT_FAILURE;
        const auto a6=static_cast<std::uint32_t>(std::stoul(argv[5],nullptr,16));
        std::ofstream writes(argv[7]);
        StageLayerRamContext context{ram,p1,p2,[&](std::uint32_t address,std::uint16_t value) {
            char text[24]; std::snprintf(text,sizeof(text),"%06x %04x\n",address,value); writes<<text;
        }};
        const auto result=run_mission_frame_in_work_ram(context,a6,StageCameraScriptHost{});
        std::cout<<result.players_present;
        for (const auto count:result.camera.commands) std::cout<<' '<<count;
        std::cout<<' '<<result.camera.waits_held<<'\n';
        if (result.needs_host) return 3;
        if (!result.ok) return EXIT_FAILURE;
        std::ofstream output(argv[6],std::ios::binary);
        output.write(reinterpret_cast<const char*>(ram.bytes.data()),static_cast<std::streamsize>(ram.bytes.size()));
        return output ? EXIT_SUCCESS : EXIT_FAILURE;
    }
    if (argc==4 && std::string_view(argv[1])=="inputlatch") {
        // P1 0x09F106 on a work-RAM image: inputlatch <ram_in> <ram_out>
        CartridgeRam ram{};
        std::ifstream input(argv[2],std::ios::binary);
        if (!input.read(reinterpret_cast<char*>(ram.bytes.data()),static_cast<std::streamsize>(ram.bytes.size()))) return EXIT_FAILURE;
        if (!latch_player_inputs_in_work_ram(ram)) return EXIT_FAILURE;
        std::ofstream output(argv[3],std::ios::binary);
        output.write(reinterpret_cast<const char*>(ram.bytes.data()),static_cast<std::streamsize>(ram.bytes.size()));
        return output ? EXIT_SUCCESS : EXIT_FAILURE;
    }
    if (argc==5 && std::string_view(argv[1])=="playerhud") {
        // P1 0x05D974 on a work-RAM image: playerhud <p1.be.bin> <ram_in> <ram_out>
        std::ifstream p1_file(argv[2],std::ios::binary);
        std::vector<std::uint8_t> p1_rom((std::istreambuf_iterator<char>(p1_file)),std::istreambuf_iterator<char>());
        CartridgeRam ram{};
        std::ifstream input(argv[3],std::ios::binary);
        if (p1_rom.size()!=0x100000U || !input.read(reinterpret_cast<char*>(ram.bytes.data()),static_cast<std::streamsize>(ram.bytes.size()))) return EXIT_FAILURE;
        const auto p1_pose=select_player_hud_pose_in_work_ram(ram,0U);
        const auto p2_pose=select_player_hud_pose_in_work_ram(ram,1U);
        if (!tick_player_hud_state_in_work_ram(ram,p1_rom)) return EXIT_FAILURE;
        std::cout<<std::hex<<p1_pose.value_or(0xFFFFU)<<' '<<p2_pose.value_or(0xFFFFU)<<'\n';
        std::ofstream output(argv[4],std::ios::binary);
        output.write(reinterpret_cast<const char*>(ram.bytes.data()),static_cast<std::streamsize>(ram.bytes.size()));
        return output ? EXIT_SUCCESS : EXIT_FAILURE;
    }
    if (argc==5 && std::string_view(argv[1])=="actorcategories") {
        // P1 0x0906A4 on a work-RAM image: actorcategories <ram_in> <a6 hex> <ram_out>; prints the count.
        CartridgeRam ram{};
        std::ifstream input(argv[2],std::ios::binary);
        if (!input.read(reinterpret_cast<char*>(ram.bytes.data()),static_cast<std::streamsize>(ram.bytes.size()))) return EXIT_FAILURE;
        const auto visited=count_actor_categories_in_work_ram(ram,static_cast<std::uint32_t>(std::stoul(argv[3],nullptr,16)));
        if (!visited) return EXIT_FAILURE;
        std::cout<<*visited<<'\n';
        std::ofstream output(argv[4],std::ios::binary);
        output.write(reinterpret_cast<const char*>(ram.bytes.data()),static_cast<std::streamsize>(ram.bytes.size()));
        return output ? EXIT_SUCCESS : EXIT_FAILURE;
    }
    if (argc==6 && std::string_view(argv[1])=="dynslot") {
        // P1 0x0989BC (tick) or 0x0989E2/0x0989E6 (attach/update) on a work-RAM image:
        //   dynslot <ram_in> <kind tick|attach|update> <a6:a0:d0:d1 hex> <ram_out>
        // Prints "count" for tick or "slot attached" for attach/update.
        CartridgeRam ram{};
        std::ifstream input(argv[2],std::ios::binary);
        if (!input.read(reinterpret_cast<char*>(ram.bytes.data()),static_cast<std::streamsize>(ram.bytes.size()))) return EXIT_FAILURE;
        const std::string kind=argv[3];
        std::array<std::uint32_t,4> args{};
        std::stringstream fields(argv[4]);
        for (auto& value:args) { std::string item; std::getline(fields,item,':'); value=static_cast<std::uint32_t>(std::stoul(item,nullptr,16)); }
        if (kind=="tick") {
            const auto count=tick_all_dynamic_terrain_slots_in_work_ram(ram);
            if (!count) return EXIT_FAILURE;
            std::cout<<*count<<'\n';
        } else {
            const auto result=attach_or_update_dynamic_terrain_slot_in_work_ram(ram,args[0],args[1],
                static_cast<std::int16_t>(args[2]),static_cast<std::int16_t>(args[3]));
            if (!result.valid || result.trapped || !result.modified || result.calls_init_fixed!=(kind=="attach")) return EXIT_FAILURE;
            std::cout<<static_cast<unsigned>(result.slot_index)<<' '<<result.calls_init_fixed<<'\n';
        }
        std::ofstream output(argv[5],std::ios::binary);
        output.write(reinterpret_cast<const char*>(ram.bytes.data()),static_cast<std::streamsize>(ram.bytes.size()));
        return output ? EXIT_SUCCESS : EXIT_FAILURE;
    }
    if (argc==7 && std::string_view(argv[1])=="camerascript") {
        // P1 0x09B382..0x09B3F7 (camera script interpreter and four-layer streaming) on a work-RAM image:
        //   camerascript <ram_in> <p1> <p2> <ram_out> <writes_out>
        // Prints 17 per-command execution counts and the held-wait count. Exit 3: a host-only path was reached.
        const auto load=[](const char* path) {
            std::ifstream file(path,std::ios::binary);
            return std::vector<std::uint8_t>{std::istreambuf_iterator<char>(file),std::istreambuf_iterator<char>()};
        };
        CartridgeRam ram{};
        std::ifstream input(argv[2],std::ios::binary);
        if (!input.read(reinterpret_cast<char*>(ram.bytes.data()),static_cast<std::streamsize>(ram.bytes.size()))) return EXIT_FAILURE;
        const auto p1=load(argv[3]), p2=load(argv[4]);
        if (p1.empty() || p2.empty()) return EXIT_FAILURE;
        std::ofstream writes(argv[6]);
        StageLayerRamContext context{ram,p1,p2,[&](std::uint32_t address,std::uint16_t value) {
            char text[24]; std::snprintf(text,sizeof(text),"%06x %04x\n",address,value); writes<<text;
        }};
        const auto result=run_stage_camera_script_in_work_ram(context,StageCameraScriptHost{});
        for (const auto count:result.commands) std::cout<<count<<' ';
        std::cout<<result.waits_held<<'\n';
        if (result.needs_host) return 3;
        if (!result.ok) return EXIT_FAILURE;
        std::ofstream output(argv[5],std::ios::binary);
        output.write(reinterpret_cast<const char*>(ram.bytes.data()),static_cast<std::streamsize>(ram.bytes.size()));
        return output ? EXIT_SUCCESS : EXIT_FAILURE;
    }
    if (argc==6 && std::string_view(argv[1])=="cameratick") {
        // P1 0x09B228..0x09B381 (camera follow, layer parallax, shake decay) on a work-RAM image:
        //   cameratick <ram_in> <d0 hex> <d1 hex> <ram_out>
        // Prints "mode progress_before limit clamped_x clamped_y".
        CartridgeRam ram{};
        std::ifstream input(argv[2],std::ios::binary);
        if (!input.read(reinterpret_cast<char*>(ram.bytes.data()),static_cast<std::streamsize>(ram.bytes.size()))) return EXIT_FAILURE;
        const auto d0=static_cast<std::uint32_t>(std::stoul(argv[3],nullptr,16));
        const auto d1=static_cast<std::uint32_t>(std::stoul(argv[4],nullptr,16));
        const auto rd32=[&](std::uint32_t a) {
            const auto o=a-0x100000U;
            return (static_cast<std::uint32_t>(ram.bytes[o])<<24U)|(static_cast<std::uint32_t>(ram.bytes[o+1U])<<16U)|
                   (static_cast<std::uint32_t>(ram.bytes[o+2U])<<8U)|ram.bytes[o+3U];
        };
        const auto mode=static_cast<unsigned>((ram.bytes[0x67B8U+0x8000U]<<8U)|ram.bytes[0x67B9U+0x8000U]);
        const auto progress=rd32(0x10E7A0U), limit=rd32(0x10E7BEU);
        const auto flags=ram.bytes[0x675CU+0x8000U];
        const auto x_in=(flags&1U)?rd32(0x10E75EU):d0, y_in=(flags&2U)?rd32(0x10E762U):d1;
        const auto want_x=x_in+rd32(0x10E790U), want_y=y_in+rd32(0x10E794U);
        if (!tick_stage_camera_layers_in_work_ram(ram,d0,d1)) return EXIT_FAILURE;
        std::ofstream output(argv[5],std::ios::binary);
        output.write(reinterpret_cast<const char*>(ram.bytes.data()),static_cast<std::streamsize>(ram.bytes.size()));
        std::cout<<mode<<' '<<std::hex<<progress<<' '<<limit<<std::dec<<' '<<(rd32(0x10E790U)!=want_x)<<' '
                 <<(rd32(0x10E794U)!=want_y)<<'\n';
        return output ? EXIT_SUCCESS : EXIT_FAILURE;
    }
    if (argc==7 && std::string_view(argv[1])=="stagescroll") {
        // P1 0x09B3C6..0x09B3F7 (four-layer scroll streaming) on a complete work-RAM image:
        //   stagescroll <ram_in> <p1> <p2> <ram_out> <writes_out>
        // writes_out lists "address value" hardware writes (LSPC words, watchdog bytes) in order.
        const auto load=[](const char* path) {
            std::ifstream file(path,std::ios::binary);
            return std::vector<std::uint8_t>{std::istreambuf_iterator<char>(file),std::istreambuf_iterator<char>()};
        };
        CartridgeRam ram{};
        std::ifstream input(argv[2],std::ios::binary);
        if (!input.read(reinterpret_cast<char*>(ram.bytes.data()),static_cast<std::streamsize>(ram.bytes.size()))) return EXIT_FAILURE;
        const auto p1=load(argv[3]), p2=load(argv[4]);
        if (p1.empty() || p2.empty()) return EXIT_FAILURE;
        std::ofstream writes(argv[6]);
        std::size_t count=0;
        StageLayerRamContext context{ram,p1,p2,[&](std::uint32_t a,std::uint16_t v) {
            char text[24]; std::snprintf(text,sizeof(text),"%06x %04x\n",a,v); writes<<text; ++count;
        }};
        StageLayerScrollCoverage cover{};
        context.coverage=&cover;
        if (!update_stage_layers_scroll_in_work_ram(context)) return EXIT_FAILURE;
        std::ofstream ram_out(argv[5],std::ios::binary);
        if (!ram_out.write(reinterpret_cast<const char*>(ram.bytes.data()),static_cast<std::streamsize>(ram.bytes.size())) || !writes)
            return EXIT_FAILURE;
        std::cout<<count;
        for (const auto value:{cover.horizontal,cover.vertical,cover.height_columns,cover.height_out_of_map,cover.height_full,
                               cover.height_records,cover.height_tall,cover.cursor_steps,cover.rects_drawn,cover.rects_clipped_out,
                               cover.rects_trimmed,cover.tile_columns,cover.blank_columns,cover.terrain_columns,
                               cover.terrain_clear_columns}) std::cout<<' '<<value;
        std::cout<<'\n';
        return EXIT_SUCCESS;
    }
    if (argc==14 && std::string_view(argv[1])=="irqvblank") {
        // P1 0x000EDE..0x000F53 with native callees, on a complete work-RAM image:
        //   irqvblank <ram_in> <p1> <p2> <d2> <d5> <sound_status> <bank> <lspc_mode> <nested_timers>
        //             <bios_writes> <ram_out> <streams_out>
        // User callbacks 0x000DAC (rts) and 0x0537EC (raster shimmer) are run natively, then the game
        // tick (RTS continuations only), then SYSTEM_IO as the "address byte" lines of <bios_writes>.
        // <nested_timers> is "c.t.i" (hex): timer interrupts (0x000F54 with 0x000DAC or 0x053A9E) run
        // after the callback, after the tick and after SYSTEM_IO respectively.
        // Streams: "H/C/T addr data" register writes from the handler, the VBlank callback and the
        // timer interrupts, "L vram data" logical LSPC writes from the tick. Palette words are found
        // by running twice with opposite bank fills.
        const auto load=[](const char* path) {
            std::ifstream file(path,std::ios::binary);
            return std::vector<std::uint8_t>{std::istreambuf_iterator<char>(file),std::istreambuf_iterator<char>()};
        };
        CartridgeRam initial{};
        std::ifstream input(argv[2],std::ios::binary);
        if (!input.read(reinterpret_cast<char*>(initial.bytes.data()),static_cast<std::streamsize>(initial.bytes.size()))) return EXIT_FAILURE;
        const auto p1=load(argv[3]), p2=load(argv[4]);
        if (p1.empty() || p2.empty()) return EXIT_FAILURE;
        std::array<unsigned long,3> phase_timers{};
        {
            const std::string text(argv[10]);
            const auto a=text.find('.'), b=text.find('.',a==std::string::npos ? a : a+1U);
            if (a==std::string::npos || b==std::string::npos) return EXIT_FAILURE;
            phase_timers={std::stoul(text.substr(0,a),nullptr,16),std::stoul(text.substr(a+1U,b-a-1U),nullptr,16),
                          std::stoul(text.substr(b+1U),nullptr,16)};
            for (const auto count:phase_timers) if (count>64UL) return EXIT_FAILURE;
        }
        std::array<unsigned long,5> v{};
        for (int i=0;i<5;++i) {
            char* end=nullptr; v[i]=std::strtoul(argv[5+i],&end,16);
            if (*argv[5+i]=='\0' || *end!='\0') return EXIT_FAILURE;
        }
        const auto d2=static_cast<std::uint32_t>(v[0]);
        const auto d5=static_cast<std::uint8_t>(v[1]), status=static_cast<std::uint8_t>(v[2]);
        const auto bank=v[3];
        const auto mode=static_cast<std::uint16_t>(v[4]);
        if (bank>1UL) return EXIT_FAILURE;
        std::vector<std::pair<std::uint32_t,std::uint8_t>> bios;
        {
            std::ifstream file(argv[11]);
            std::string a, b;
            while (file>>a>>b) bios.emplace_back(static_cast<std::uint32_t>(std::stoul(a,nullptr,16)),
                                                 static_cast<std::uint8_t>(std::stoul(b,nullptr,16)));
        }
        struct Run {
            CartridgeRam ram;
            std::unique_ptr<NeoGeoPaletteBanks> banks=std::make_unique<NeoGeoPaletteBanks>();
            std::vector<std::string> streams;
            FrameVblankGameTickHostResult tick{};
            IrqHandlerResult irq{};
            bool ok=true;
        };
        const auto run_once=[&](Run& r) {
            const auto tagged=[&](char tag) {
                return [&r,tag](std::uint32_t a,std::uint16_t value) {
                    char text[32]; std::snprintf(text,sizeof(text),"%c %06x %04x",tag,a,value); r.streams.emplace_back(text);
                };
            };
            const auto timer_host=IrqHandlerHost{tagged('T'),{},[&](std::uint32_t cb) {
                if (cb==0x000DACU) return true;
                if (cb!=kRasterShimmerTimerCallback) return false;
                return run_raster_shimmer_timer_in_work_ram(r.ram,p1,tagged('T')).valid;
            },{},{}};
            const auto run_timers=[&](unsigned long count) {
                for (unsigned long t=0;t<count;++t)
                    if (!run_irq_timer_with_host_in_work_ram(r.ram,timer_host).valid) return false;
                return true;
            };
            IrqHandlerHost host{};
            host.reg_write=tagged('H');
            host.read_lspc_mode=[&]{ return mode; };
            host.run_callback=[&](std::uint32_t cb) {
                if (cb==kRasterShimmerVblankCallback) run_raster_shimmer_vblank_in_work_ram(r.ram,d2,tagged('C'));
                else if (cb!=0x000DACU) return false;
                return run_timers(phase_timers[0]);
            };
            host.run_game_tick=[&] {
                const auto rts=[&](const FrameVblankCallbackEntry& entry) {
                    const auto pc=entry.continuation_address;
                    if (pc+1U>=p1.size() || p1[pc]!=0x4EU || p1[pc+1U]!=0x75U) r.ok=false;
                };
                r.tick=run_frame_vblank_game_tick_with_hardware_in_work_ram(r.ram,*r.banks,p2,d5,status,
                    [&](std::uint16_t a,std::uint16_t value) {
                        char text[32]; std::snprintf(text,sizeof(text),"L %04x %04x",a,value); r.streams.emplace_back(text);
                    },rts);
                return r.tick.valid && r.ok && run_timers(phase_timers[1]);
            };
            host.run_system_io=[&] {
                for (const auto& [address,value]:bios) {
                    if (address<0x100000U || address>0x10FFFFU) return false;
                    r.ram.bytes[address-0x100000U]=value;
                }
                return run_timers(phase_timers[2]);
            };
            r.irq=run_irq_vblank_with_host_in_work_ram(r.ram,host);
            return r.irq.valid && r.irq.game_running && r.ok;
        };
        Run a{initial}, b{initial};
        a.banks->active_bank=b.banks->active_bank=static_cast<std::uint8_t>(bank);
        b.banks->bank0.fill(0xffffU); b.banks->bank1.fill(0xffffU);
        if (!run_once(a) || !run_once(b) || a.ram.bytes!=b.ram.bytes) return EXIT_FAILURE;
        std::ofstream ram_out(argv[12],std::ios::binary);
        if (!ram_out.write(reinterpret_cast<const char*>(a.ram.bytes.data()),static_cast<std::streamsize>(a.ram.bytes.size()))) return EXIT_FAILURE;
        std::ofstream streams_out(argv[13]);
        for (const auto& line:a.streams) streams_out<<line<<'\n';
        if (!streams_out) return EXIT_FAILURE;
        std::cout << std::hex << a.irq.callback << ' ' << a.tick.watchdog_kicks << ' ' << a.tick.callbacks_run << ' '
                  << (a.tick.sound.command ? std::to_string(*a.tick.sound.command) : std::string("-")) << ' '
                  << static_cast<unsigned>(a.banks->active_bank) << ' ';
        std::size_t written=0;
        for (unsigned k=0;k<2U;++k) {
            const auto& x=k ? a.banks->bank1 : a.banks->bank0; const auto& y=k ? b.banks->bank1 : b.banks->bank0;
            for (std::size_t i=0;i<x.size();++i) if (x[i]==y[i]) std::cout << (written++ ? ";" : "") << std::dec << k << ':' << i << ':' << x[i];
        }
        if (!written) std::cout << '-';
        std::cout << '\n';
        return EXIT_SUCCESS;
    }
    if ((argc==6 || argc==7) && std::string_view(argv[1])=="rastershimmer") {
        // P1 0x0537EC / 0x053A9E on a complete work-RAM image:
        //   rastershimmer vblank <ram_in> <d2 hex> <ram_out> [install]
        //   rastershimmer timer <ram_in> <p1> <ram_out>
        // Prints the register word writes as "address:value;..." (or "-") and the result fields.
        const std::string_view kind(argv[2]);
        CartridgeRam ram{};
        std::ifstream input(argv[3],std::ios::binary);
        if (!input.read(reinterpret_cast<char*>(ram.bytes.data()),static_cast<std::streamsize>(ram.bytes.size()))) return EXIT_FAILURE;
        std::string writes;
        const auto sink=[&](std::uint32_t address,std::uint16_t value) {
            char text[24];
            std::snprintf(text,sizeof(text),"%s%06x:%04x",writes.empty() ? "" : ";",address,value);
            writes+=text;
        };
        std::string fields;
        if (kind=="vblank") {
            char* end=nullptr; const auto d2=std::strtoul(argv[4],&end,16);
            if (*argv[4]=='\0' || *end!='\0') return EXIT_FAILURE;
            if (argc==7) {
                if (std::string_view(argv[6])!="install") return EXIT_FAILURE;
                install_raster_shimmer_callbacks_in_work_ram(ram);
            }
            const auto result=run_raster_shimmer_vblank_in_work_ram(ram,static_cast<std::uint32_t>(d2),sink);
            fields=std::to_string(result.timer_armed ? 1 : 0)+" "+std::to_string(result.line_budget_105be8);
        } else if (kind=="timer" && argc==6) {
            std::ifstream p1_file(argv[4],std::ios::binary);
            const std::vector<std::uint8_t> p1{std::istreambuf_iterator<char>(p1_file),std::istreambuf_iterator<char>()};
            const auto result=run_raster_shimmer_timer_in_work_ram(ram,p1,sink);
            if (!result.valid) return EXIT_FAILURE;
            fields=std::to_string(result.budget_expired ? 1 : 0)+" "+std::to_string(result.offset);
        } else {
            return EXIT_FAILURE;
        }
        std::ofstream output(argv[5],std::ios::binary);
        if (!output.write(reinterpret_cast<const char*>(ram.bytes.data()),static_cast<std::streamsize>(ram.bytes.size()))) return EXIT_FAILURE;
        std::cout<<fields<<' '<<(writes.empty() ? std::string("-") : writes)<<'\n';
        return EXIT_SUCCESS;
    }
    if ((argc==8 || argc==9) && std::string_view(argv[1])=="vblanktickram") {
        // P1 0x001450..0x0014E5 on a complete work-RAM image: <ram_in> <p2> <d5:sound_status hex> <bank> <ram_out> <lspc_out> [p1].
        // With P1, queued continuations are run by the host only when they are a bare RTS (0x4E75) in P1.
        // Palette writes are found by running twice with opposite bank fills; written words are printed.
        CartridgeRam ram{};
        std::ifstream input(argv[2],std::ios::binary);
        if (!input.read(reinterpret_cast<char*>(ram.bytes.data()),static_cast<std::streamsize>(ram.bytes.size()))) return EXIT_FAILURE;
        std::ifstream file(argv[3],std::ios::binary);
        const std::vector<std::uint8_t> p2{std::istreambuf_iterator<char>(file),std::istreambuf_iterator<char>()};
        if (p2.empty()) return EXIT_FAILURE;
        char* end=nullptr; const auto regs=std::strtoul(argv[4],&end,16);
        if (std::string_view(argv[4]).size()!=4U || *end!='\0') return EXIT_FAILURE;
        const auto bank=std::strtoul(argv[5],&end,16);
        if (*argv[5]=='\0' || *end!='\0' || bank>1UL) return EXIT_FAILURE;
        const auto d5=static_cast<std::uint8_t>(regs>>8U), status=static_cast<std::uint8_t>(regs);
        std::vector<std::uint8_t> p1;
        if (argc==9) {
            std::ifstream p1_file(argv[8],std::ios::binary);
            p1.assign(std::istreambuf_iterator<char>(p1_file),std::istreambuf_iterator<char>());
            if (p1.empty()) return EXIT_FAILURE;
        }
        bool foreign_continuation=false;
        const auto run_rts=[&](const FrameVblankCallbackEntry& entry) {
            const auto pc=entry.continuation_address;
            if (pc+1U>=p1.size() || p1[pc]!=0x4EU || p1[pc+1U]!=0x75U) foreign_continuation=true;
        };
        const std::function<void(const FrameVblankCallbackEntry&)> runner=
            p1.empty() ? std::function<void(const FrameVblankCallbackEntry&)>{} : run_rts;
        CartridgeRam ram_b=ram;
        auto banks_a=std::make_unique<NeoGeoPaletteBanks>(), banks_b=std::make_unique<NeoGeoPaletteBanks>();
        banks_a->active_bank=banks_b->active_bank=static_cast<std::uint8_t>(bank);
        banks_b->bank0.fill(0xffffU); banks_b->bank1.fill(0xffffU);
        std::vector<std::uint16_t> lspc;
        const auto result=run_frame_vblank_game_tick_with_hardware_in_work_ram(ram,*banks_a,p2,d5,status,
            [&](std::uint16_t a,std::uint16_t v){lspc.push_back(a); lspc.push_back(v);},runner);
        const auto again=run_frame_vblank_game_tick_with_hardware_in_work_ram(ram_b,*banks_b,p2,d5,status,
            [](std::uint16_t,std::uint16_t){},runner);
        if (!result.valid || !again.valid || foreign_continuation || ram.bytes!=ram_b.bytes) return EXIT_FAILURE;
        std::ofstream ram_out(argv[6],std::ios::binary);
        if (!ram_out.write(reinterpret_cast<const char*>(ram.bytes.data()),static_cast<std::streamsize>(ram.bytes.size()))) return EXIT_FAILURE;
        std::ofstream lspc_out(argv[7],std::ios::binary);
        for (const auto word:lspc) { const char b[2]{static_cast<char>(word>>8U),static_cast<char>(word)}; lspc_out.write(b,2); }
        if (!lspc_out) return EXIT_FAILURE;
        std::cout << std::hex << result.watchdog_kicks << ' ' << (result.frame_ready_set ? 1 : 0)
                  << (result.sprite_flush_called ? 1 : 0) << (result.reentered_busy ? 1 : 0) << ' '
                  << result.callbacks_run << ' '
                  << (result.sound.command ? std::to_string(*result.sound.command) : std::string("-")) << ' '
                  << static_cast<unsigned>(banks_a->active_bank) << ' ';
        std::size_t written=0;
        for (unsigned b=0;b<2U;++b) {
            const auto& x=b ? banks_a->bank1 : banks_a->bank0; const auto& y=b ? banks_b->bank1 : banks_b->bank0;
            for (std::size_t i=0;i<x.size();++i) if (x[i]==y[i]) {
                std::cout << (written++ ? ";" : "") << b << ':' << i << ':' << x[i];
            }
        }
        if (!written) std::cout << '-';
        std::cout << '\n';
        return EXIT_SUCCESS;
    }
    if (argc==8 && std::string_view(argv[1])=="framewaitpauseentry") {
        // P1 0x001650..0x0016B4: ready poll, video write, input/root and pause-entry palette update,
        // applied to a complete 64 KiB work-RAM image. Writes the resulting image to argv[7].
        CartridgeRam ram{};
        std::ifstream input(argv[2],std::ios::binary);
        if (!input.read(reinterpret_cast<char*>(ram.bytes.data()),static_cast<std::streamsize>(ram.bytes.size()))) return EXIT_FAILURE;
        const auto load=[](const char* path) {
            std::ifstream file(path,std::ios::binary);
            return std::vector<std::uint8_t>{std::istreambuf_iterator<char>(file),std::istreambuf_iterator<char>()};
        };
        const auto p1=load(argv[3]), p2=load(argv[4]);
        if (p1.empty() || p2.empty()) return EXIT_FAILURE;
        char* end=nullptr; const auto actor=std::strtoul(argv[5],&end,16);
        if (*argv[5]=='\0' || *end!='\0' || actor<0x100000UL || actor>0x10ff90UL || (actor&1UL)) return EXIT_FAILURE;
        const auto packed=std::strtoul(argv[6],&end,16);
        if (std::string_view(argv[6]).size()!=6U || *end!='\0') return EXIT_FAILURE;
        const HardwareInputPorts ports{static_cast<std::uint8_t>(packed>>16U),static_cast<std::uint8_t>(packed>>8U),
                                       static_cast<std::uint8_t>(packed)};
        std::vector<std::pair<std::uint32_t,std::uint32_t>> video;
        const auto result=poll_frame_vblank_and_start_pause_wait_in_work_ram(ram,static_cast<std::uint32_t>(actor),p1,p2,ports,
            [&](std::uint32_t a,std::uint32_t v){video.emplace_back(a,v);});
        if (!result.input.valid || !result.input.wait.vblank.ready || !result.input.frame.prelude.input_completed ||
            !result.pause_wait || !result.pause_wait->palette_completed) return EXIT_FAILURE;
        std::ofstream output(argv[7],std::ios::binary);
        if (!output.write(reinterpret_cast<const char*>(ram.bytes.data()),static_cast<std::streamsize>(ram.bytes.size()))) return EXIT_FAILURE;
        std::cout << std::hex;
        for (std::size_t i=0;i<video.size();++i) std::cout << (i ? ";" : "") << video[i].first << ':' << video[i].second;
        std::cout << ' ' << result.pause_wait->next_address << ' ' << std::dec << result.pause_wait->palette.watchdog_kicks
                  << ' ' << (result.input.frame.root.waiting_for_vblank ? 1 : 0)
                  << (result.input.frame.root.palette_dim_requested ? 1 : 0)
                  << (result.input.frame.prelude.pause.entered_pause ? 1 : 0) << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 4 && std::string_view(argv[1]) == "pausewaitresume") {
        char* end=nullptr; const auto count=std::strtoul(argv[2],&end,16);
        if (*argv[2]=='\0' || *end!='\0' || count>255UL) return EXIT_FAILURE;
        const auto previous=std::strtoul(argv[3],&end,16);
        if (*argv[3]=='\0' || *end!='\0' || previous>255UL) return EXIT_FAILURE;
        CartridgeRam ram{}; ram.bytes[0x008aU]=static_cast<std::uint8_t>(count);
        ram.bytes[0x008bU]=static_cast<std::uint8_t>(previous);
        const auto result=resume_pause_after_vblank_in_work_ram(ram);
        if (!result.ready) return EXIT_FAILURE;
        std::cout << std::hex << static_cast<unsigned>(ram.bytes[0x008aU]) << ' '
                  << static_cast<unsigned>(ram.bytes[0x008bU]) << ' '
                  << result.video_register_long << '\n';
        return EXIT_SUCCESS;
    }
    if (argc >= 3 && std::string_view(argv[1]) == "pausewaitmany") {
        for (int i=2;i<argc;++i) {
            char* end=nullptr; const auto count=std::strtoul(argv[i],&end,16);
            if (*argv[i]=='\0' || *end!='\0' || count>255UL) return EXIT_FAILURE;
            CartridgeRam ram{}; ram.bytes[0x008aU]=static_cast<std::uint8_t>(count);
            std::cout << std::hex << pause_vblank_wait_target(ram) << '\n';
        }
        return EXIT_SUCCESS;
    }
    if (argc==5 && std::string_view(argv[1])=="framerootpalette") {
        char* end=nullptr; const auto actor=std::strtoul(argv[2],&end,16);
        if (*argv[2]=='\0' || *end!='\0' || actor<0x100000UL || actor>0x10ff90UL || (actor&1UL)) return EXIT_FAILURE;
        const auto pause=std::strtoul(argv[3],&end,16);
        if (*argv[3]=='\0' || *end!='\0' || pause>255UL) return EXIT_FAILURE;
        const std::string_view s(argv[4]); if(s.size()!=96U) return EXIT_FAILURE;
        const auto digit=[](char c)->int { if(c>='0'&&c<='9') return c-'0'; if(c>='a'&&c<='f') return c-'a'+10; return -1; };
        std::array<std::uint8_t,48> b{};
        for(std::size_t n=0;n<b.size();++n) {
            const auto hi=digit(s[n*2]),lo=digit(s[n*2+1]); if(hi<0||lo<0) return EXIT_FAILURE;
            b[n]=static_cast<std::uint8_t>((hi<<4)|lo);
        }
        CartridgeRam ram{}; const auto off=static_cast<std::size_t>(actor-0x100000UL);
        ram.bytes[0xeU]=b[0]; ram.bytes[0xfU]=b[1]; ram.bytes[0x8eU]=b[2]; ram.bytes[0x8fU]=b[3];
        ram.bytes[off+0x6cU]=b[4]; ram.bytes[off+0x6dU]=b[5]; ram.bytes[off+0x6eU]=b[6]; ram.bytes[0x5b0aU]=b[7];
        for(unsigned n=0;n<40U;++n) ram.bytes[0xc21aU+n]=b[8U+n];
        const auto result=continue_frame_root_after_pause_with_palette_in_work_ram(ram,static_cast<std::uint32_t>(actor),static_cast<std::uint8_t>(pause));
        if(!result.valid || result.counter_trap) return EXIT_FAILURE;
        const char* hex="0123456789abcdef";
        const auto emit=[&](std::uint8_t x){std::cout<<hex[x>>4U]<<hex[x&15U];};
        for(auto x:std::array<std::uint8_t,8>{ram.bytes[0xeU],ram.bytes[0xfU],ram.bytes[0x8eU],ram.bytes[0x8fU],
            ram.bytes[off+0x6cU],ram.bytes[off+0x6dU],ram.bytes[off+0x6eU],ram.bytes[0x5b0aU]}) emit(x);
        std::cout << ' ';
        for(unsigned n=0;n<40U;++n) emit(ram.bytes[0xc21aU+n]);
        std::cout << '\n'; return EXIT_SUCCESS;
    }
    if (argc >= 4 && (std::string_view(argv[1]) == "frameinputrootmany" ||
                      std::string_view(argv[1]) == "frameinputrootpalettemany" ||
                      std::string_view(argv[1]) == "framewaitinputmany" ||
                      std::string_view(argv[1]) == "pauseresumeframemany") && (argc-2)%2 == 0) {
        const bool with_resume=std::string_view(argv[1]) == "pauseresumeframemany";
        const bool with_wait=std::string_view(argv[1]) == "framewaitinputmany";
        const bool with_palette=with_resume || with_wait || std::string_view(argv[1]) == "frameinputrootpalettemany";
        constexpr std::array<std::pair<std::uint32_t,unsigned>,10> ranges{{
            {0x100088U,1U},{0x101096U,14U},{0x10651cU,26U},{0x106542U,3U},
            {0x10f000U,5U},{0x10fd82U,1U},{0x10fd94U,1U},{0x10fd9aU,1U},{0x10fdafU,1U},{0x10fdb6U,4U}}};
        const auto digit=[](char c)->int { if(c>='0'&&c<='9') return c-'0'; if(c>='a'&&c<='f') return c-'a'+10; return -1; };
        for (int i=2;i<argc;i+=2) {
            char* end=nullptr; const auto actor=std::strtoul(argv[i],&end,16);
            if (*argv[i]=='\0' || *end!='\0' || actor<0x100000UL || actor>0x10ff90UL || (actor&1UL)) return EXIT_FAILURE;
            const std::string_view s(argv[i+1]);
            const std::size_t byte_count=(with_resume || with_wait) ? 110U : (with_palette ? 108U : 68U);
            if (s.size()!=byte_count*2U) return EXIT_FAILURE;
            std::array<std::uint8_t,110> b{};
            for (std::size_t n=0;n<byte_count;++n) {
                const auto hi=digit(s[n*2]),lo=digit(s[n*2+1]);
                if (hi<0 || lo<0) return EXIT_FAILURE;
                b[n]=static_cast<std::uint8_t>((hi<<4)|lo);
            }
            CartridgeRam ram{}; std::size_t pos=0U;
            for(auto [base,size]:ranges) for(unsigned n=0;n<size;++n) ram.bytes[base-0x100000U+n]=b[pos++];
            const auto off=static_cast<std::size_t>(actor-0x100000UL);
            ram.bytes[0x000eU]=b[pos++]; ram.bytes[0x000fU]=b[pos++];
            ram.bytes[0x008eU]=b[pos++]; ram.bytes[0x008fU]=b[pos++];
            ram.bytes[off+0x6cU]=b[pos++]; ram.bytes[off+0x6dU]=b[pos++];
            ram.bytes[off+0x6eU]=b[pos++]; ram.bytes[0x5b0aU]=b[pos++];
            if(with_palette) for(unsigned n=0;n<40U;++n) ram.bytes[0xc21aU+n]=b[pos++];
            if(with_resume) {ram.bytes[0x008aU]=b[pos++]; ram.bytes[0x008bU]=b[pos++];}
            if(with_wait) {ram.bytes[0x008dU]=b[pos++]; ram.bytes[0x008aU]=b[pos++];}
            if(ram.bytes[kInputDemoModeAddress-0x100000U]!=0U || ram.bytes[0x1097U]!=0U) return EXIT_FAILURE;
            const HardwareInputPorts ports{b[pos],b[pos+1U],b[pos+2U]};
            FrameInputRootResult result{}; std::uint32_t video_address=0U,video_value=0U;
            if(with_resume) {
                const auto resumed=resume_pause_and_run_frame_in_work_ram(ram,static_cast<std::uint32_t>(actor),{},ports,
                    [&](std::uint32_t a,std::uint32_t v){video_address=a;video_value=v;});
                if(!resumed.resumed) return EXIT_FAILURE;
                result=resumed.frame;
            } else if(with_wait) {
                const auto resumed=poll_frame_vblank_and_run_input_in_work_ram(ram,static_cast<std::uint32_t>(actor),{},ports,
                    [&](std::uint32_t a,std::uint32_t v){video_address=a;video_value=v;});
                if(!resumed.valid || !resumed.wait.vblank.ready) return EXIT_FAILURE;
                result=resumed.frame;
            } else result=with_palette ? run_frame_input_and_root_with_palette_in_work_ram(
                ram,static_cast<std::uint32_t>(actor),{},ports) : run_frame_input_and_root_in_work_ram(
                ram,static_cast<std::uint32_t>(actor),{},ports);
            if(!result.valid_actor || !result.prelude.input_completed || !result.root.valid ||
                result.root.waiting_for_vblank || result.root.counter_trap) return EXIT_FAILURE;
            const char* hex="0123456789abcdef";
            const auto emit=[&](std::uint8_t x){std::cout<<hex[x>>4U]<<hex[x&15U];};
            for(auto [base,size]:ranges) for(unsigned n=0;n<size;++n) emit(ram.bytes[base-0x100000U+n]);
            std::cout << ' ';
            for(auto x:std::array<std::uint8_t,8>{ram.bytes[0xeU],ram.bytes[0xfU],ram.bytes[0x8eU],ram.bytes[0x8fU],
                ram.bytes[off+0x6cU],ram.bytes[off+0x6dU],ram.bytes[off+0x6eU],ram.bytes[0x5b0aU]}) emit(x);
            if(with_palette) { std::cout << ' '; for(unsigned n=0;n<40U;++n) emit(ram.bytes[0xc21aU+n]); }
            if(with_resume) std::cout << ' ' << std::hex << video_address << ' ' << video_value;
            if(with_wait) {
                std::cout << ' '; emit(ram.bytes[0x008dU]); emit(ram.bytes[0x008aU]); emit(ram.bytes[0x008bU]);
                std::cout << ' ' << std::hex << video_address << ' ' << video_value;
            }
            std::cout << '\n';
        }
        return EXIT_SUCCESS;
    }
    if (argc >= 5 && std::string_view(argv[1]) == "framerootafterpausemany" && (argc-2)%3 == 0) {
        for (int i=2;i<argc;i+=3) {
            char* end=nullptr; const auto actor=std::strtoul(argv[i],&end,16);
            if (*argv[i]=='\0' || *end!='\0' || actor<0x100000UL || actor>0x10ff90UL || (actor&1UL)) return EXIT_FAILURE;
            const auto pause=std::strtoul(argv[i+1],&end,16);
            if (*argv[i+1]=='\0' || *end!='\0' || pause>255UL) return EXIT_FAILURE;
            const std::string_view s(argv[i+2]);
            if (s.size()!=16U) return EXIT_FAILURE;
            const auto digit=[](char c)->int {
                if (c>='0' && c<='9') return c-'0';
                if (c>='a' && c<='f') return c-'a'+10;
                if (c>='A' && c<='F') return c-'A'+10;
                return -1;
            };
            std::array<std::uint8_t,8> b{};
            for (std::size_t n=0;n<b.size();++n) {
                const int hi=digit(s[2*n]),lo=digit(s[2*n+1]);
                if (hi<0 || lo<0) return EXIT_FAILURE;
                b[n]=static_cast<std::uint8_t>((hi<<4)|lo);
            }
            CartridgeRam ram{};
            const auto actor_off=static_cast<std::size_t>(actor-0x100000UL);
            ram.bytes[0x000eU]=b[0]; ram.bytes[0x000fU]=b[1];
            ram.bytes[0x008eU]=b[2]; ram.bytes[0x008fU]=b[3];
            ram.bytes[actor_off+0x6cU]=b[4]; ram.bytes[actor_off+0x6dU]=b[5];
            ram.bytes[actor_off+0x6eU]=b[6]; ram.bytes[0x5b0aU]=b[7];
            const auto result=continue_frame_root_after_pause_in_work_ram(ram,static_cast<std::uint32_t>(actor),static_cast<std::uint8_t>(pause));
            if (!result.valid || result.counter_trap) return EXIT_FAILURE;
            const std::array<std::uint8_t,8> out{ram.bytes[0x000eU],ram.bytes[0x000fU],ram.bytes[0x008eU],ram.bytes[0x008fU],
                ram.bytes[actor_off+0x6cU],ram.bytes[actor_off+0x6dU],ram.bytes[actor_off+0x6eU],ram.bytes[0x5b0aU]};
            const char* hex="0123456789abcdef";
            for (const auto v:out) std::cout << hex[v>>4U] << hex[v&15U];
            std::cout << '\n';
        }
        return EXIT_SUCCESS;
    }
    if (argc >= 3 && std::string_view(argv[1]) == "framepreludemany") {
        constexpr std::array<std::pair<std::uint32_t, unsigned>, 10> ranges{{
            {0x100088U,1U},{0x101096U,14U},{0x10651cU,26U},{0x106542U,3U},
            {0x10f000U,5U},{0x10fd82U,1U},{0x10fd94U,1U},{0x10fd9aU,1U},{0x10fdafU,1U},{0x10fdb6U,4U}}};
        const auto digit = [](char c) -> int {
            if (c >= '0' && c <= '9') return c - '0';
            if (c >= 'a' && c <= 'f') return c - 'a' + 10;
            if (c >= 'A' && c <= 'F') return c - 'A' + 10;
            return -1;
        };
        for (int i = 2; i < argc; ++i) {
            const std::string_view input(argv[i]);
            constexpr std::size_t ram_byte_count = 57U;
            if (input.size() != (ram_byte_count + 3U)*2U) return EXIT_FAILURE;
            std::array<std::uint8_t, ram_byte_count + 3U> bytes{};
            for (std::size_t n = 0; n < bytes.size(); ++n) {
                const auto hi=digit(input[n*2U]), lo=digit(input[n*2U+1U]);
                if (hi < 0 || lo < 0) return EXIT_FAILURE;
                bytes[n]=static_cast<std::uint8_t>((hi << 4) | lo);
            }
            CartridgeRam ram{};
            std::size_t pos=0U;
            for (auto [base,size] : ranges)
                for (unsigned n=0;n<size;++n) ram.bytes[base-0x100000U+n]=bytes[pos++];
            if (ram.bytes[kInputDemoModeAddress-0x100000U] != 0U || ram.bytes[0x1097U] != 0U) return EXIT_FAILURE;
            const auto result=run_frame_input_prelude_in_work_ram(
                ram, {}, HardwareInputPorts{bytes[pos],bytes[pos+1U],bytes[pos+2U]});
            if (!result.input_completed) return EXIT_FAILURE;
            const char* hex="0123456789abcdef";
            for (auto [base,size] : ranges) for (unsigned n=0;n<size;++n) {
                const auto b=ram.bytes[base-0x100000U+n];
                std::cout << hex[b >> 4U] << hex[b & 15U];
            }
            std::cout << ' ' << std::hex << result.pause.return_mode_d0 << '\n';
        }
        return EXIT_SUCCESS;
    }
    if (argc >= 3 && std::string_view(argv[1]) == "inputpollmany") {
        for (int i = 2; i < argc; ++i) {
            const std::string_view s(argv[i]);
            if (s.size() != 66U) return EXIT_FAILURE;
            std::array<std::uint8_t, 33> bytes{};
            for (std::size_t n = 0; n < bytes.size(); ++n) {
                const auto digit = [](char c) -> int {
                    if (c >= '0' && c <= '9') return c - '0';
                    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
                    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
                    return -1;
                };
                const int hi = digit(s[n*2U]), lo = digit(s[n*2U+1U]);
                if (hi < 0 || lo < 0) return EXIT_FAILURE;
                bytes[n] = static_cast<std::uint8_t>((hi << 4) | lo);
            }
            CartridgeRam ram{};
            const std::array<std::uint32_t, 4> bases{kInputActiveP1Address, kInputActiveP2Address,
                kInputRawP1Address, kInputRawP2Address};
            for (std::size_t n = 0; n < 24U; ++n) ram.bytes[bases[n/6U] - 0x100000U + n%6U] = bytes[n];
            ram.bytes[kInputStatusBAddress - 0x100000U] = bytes[24];
            ram.bytes[kInputStatusBEdgeAddress - 0x100000U] = bytes[25];
            ram.bytes[kBiosP1StartSelectAddress - 0x100000U] = bytes[26];
            ram.bytes[kBiosP2StartSelectAddress - 0x100000U] = bytes[27];
            ram.bytes[kInputRepeatTimingAddress - 0x100000U] = bytes[28];
            ram.bytes[kInputRepeatTimingAddress - 0x100000U + 1U] = bytes[29];
            if (!poll_inputs_frame_in_work_ram(ram, {}, HardwareInputPorts{bytes[30],bytes[31],bytes[32]})) return EXIT_FAILURE;
            const char* hex = "0123456789abcdef";
            const auto emit = [&](std::uint8_t b) { std::cout << hex[b >> 4U] << hex[b & 15U]; };
            for (auto base : bases) for (unsigned n = 0; n < 6U; ++n) emit(ram.bytes[base - 0x100000U + n]);
            emit(ram.bytes[kInputStatusBAddress - 0x100000U]);
            emit(ram.bytes[kInputStatusBEdgeAddress - 0x100000U]);
            std::cout << '\n';
        }
        return EXIT_SUCCESS;
    }
    if (argc >= 6 && std::string_view(argv[1]) == "objectframecontinuemany" && (argc - 2) % 4 == 0) {
        for (int i = 2; i < argc; i += 4) {
            std::uint32_t v[4]{};
            for (int j = 0; j < 4; ++j) {
                char* end = nullptr;
                const auto value = std::strtoull(argv[i+j], &end, 16);
                if (*argv[i+j] == '\0' || *end != '\0' || value > 0xffffffffULL) return EXIT_FAILURE;
                v[j] = static_cast<std::uint32_t>(value);
            }
            const auto valid = [](std::uint32_t a) { return a >= 0x100000U && a <= 0x10ffeeU && !(a & 1U); };
            if (!valid(v[0]) || !valid(v[1]) || v[1] == v[0]+8U ||
                v[1] == kObjectFrameStackSaveAddress || v[0]+8U == kObjectFrameStackSaveAddress) return EXIT_FAILURE;
            CartridgeRam ram{};
            const auto put = [&](std::uint32_t addr, std::uint32_t value) {
                for (unsigned n = 0; n < 4; ++n)
                    ram.bytes[addr - 0x100000U + n] = static_cast<std::uint8_t>(value >> (24U - 8U*n));
            };
            put(v[0]+8U, v[1]);
            put(v[1], v[2]);
            put(kObjectFrameStackSaveAddress, v[3]);
            const auto step = continue_object_frame_loop_in_work_ram(ram, v[0]);
            if (!step.valid) return EXIT_FAILURE;
            std::cout << std::hex << step.current_actor_a6 << ' ' << step.handler_address << ' ' << step.saved_stack_sp << '\n';
        }
        return EXIT_SUCCESS;
    }
    const auto parse_u8 = [](const char* s, std::uint8_t& out) -> bool {
        char* end = nullptr;
        const auto val = std::strtoull(s, &end, 16);
        if (*s == '\0' || *end != '\0' || val > 0xFFULL) {
            return false;
        }
        out = static_cast<std::uint8_t>(val);
        return true;
    };
    if (argc>=18 && (std::string_view(argv[1])=="motionrefreshrammany" ||
        std::string_view(argv[1])=="motionadvancerammany") && (argc-2)%16==0) {
        for (int i=2;i<argc;i+=16) {
            std::uint32_t v[16]{};
            for (int j=0;j<16;++j) {
                char* end=nullptr; const auto value=std::strtoull(argv[i+j],&end,16);
                const bool byte=j==10 || j==11 || j==14 || j==15;
                if (*argv[i+j]=='\0' || *end!='\0' || value>(byte ? 0xffULL : 0xffffffffULL)) return EXIT_FAILURE;
                v[j]=static_cast<std::uint32_t>(value);
            }
            const auto node=v[0], parent=v[1];
            const auto valid=[](std::uint32_t a) { return a>=0x100000U && (a&1U)==0 && a<=0x10ffdaU; };
            if (!valid(node) || (parent && !valid(parent)) || (parent && node<parent+0x26U && parent<node+0x26U) ||
                (node<=0x105b0aU && 0x105b0aU<node+0x26U) || (parent && parent<=0x105b0aU && 0x105b0aU<parent+0x26U))
                return EXIT_FAILURE;
            CartridgeRam ram{};
            const auto put=[&](std::uint32_t a,std::uint32_t value) {
                const auto base=a-0x100000U;
                for (unsigned n=0;n<4;++n) ram.bytes[base+n]=static_cast<std::uint8_t>(value>>(24U-8U*n));
            };
            const auto read=[&](std::uint32_t a) {
                const auto base=a-0x100000U;
                return (static_cast<std::uint32_t>(ram.bytes[base])<<24) | (static_cast<std::uint32_t>(ram.bytes[base+1])<<16) |
                    (static_cast<std::uint32_t>(ram.bytes[base+2])<<8) | ram.bytes[base+3];
            };
            for (unsigned n=0;n<4;++n) put(node+n*4,v[2+n]);
            put(node+0x10,parent);
            for (unsigned n=0;n<4;++n) put(node+0x14+n*4,v[6+n]);
            ram.bytes[node-0x100000U+0x24]=static_cast<std::uint8_t>(v[10]);
            ram.bytes[node-0x100000U+0x25]=static_cast<std::uint8_t>(v[11]);
            if (parent) { put(parent+0x14,v[12]); put(parent+0x18,v[13]); ram.bytes[parent-0x100000U+0x25]=static_cast<std::uint8_t>(v[14]); }
            ram.bytes[0x5b0a]=static_cast<std::uint8_t>(v[15]);
            const auto out=std::string_view(argv[1])=="motionadvancerammany" ?
                advance_motion_in_work_ram(ram,node) : refresh_motion_in_work_ram(ram,node);
            if (!out) return EXIT_FAILURE;
            std::cout << std::hex << out->world_x << ' ' << out->world_y << ' ' << out->previous_x << ' ' << out->previous_y
                << ' ' << static_cast<unsigned>(out->stamp) << ' ' << static_cast<unsigned>(out->fractional_carry) << ' '
                << read(node+0x14) << ' ' << read(node+0x18) << ' ' << read(node+0x1c) << ' ' << read(node+0x20)
                << ' ' << static_cast<unsigned>(ram.bytes[node-0x100000U+0x24]) << ' '
                << static_cast<unsigned>(ram.bytes[node-0x100000U+0x25]) << ' '
                << out->local_x << ' ' << out->local_y << ' ' << read(node) << ' ' << read(node+4) << '\n';
        }
        return EXIT_SUCCESS;
    }
    if ((argc==17 && std::string_view(argv[1])=="stagerebase") ||
        (argc==25 && std::string_view(argv[1])=="stagerebasechain")) {
        const bool chain=std::string_view(argv[1])=="stagerebasechain";
        std::uint32_t v[23]{};
        for (int i=0;i<(chain ? 23 : 15);++i) {
            char* end=nullptr; const auto value=std::strtoull(argv[i+2],&end,16);
            if (*argv[i+2]=='\0' || *end!='\0' || value>(chain && i>=19 ? 0xffULL : 0xffffffffULL)) return EXIT_FAILURE;
            v[i]=static_cast<std::uint32_t>(value);
        }
        const auto actor=v[0], a5=v[1], source=v[2], destination=a5+0x676aU;
        const auto valid=[](std::uint32_t a,std::uint32_t last) {
            return a>=0x100000U && (a&1U)==0 && a<=0x10ffffU-last;
        };
        if (!valid(actor,0x3bU) || (source && !valid(source,0x23U)) ||
            (destination && !valid(destination,0x23U))) return EXIT_FAILURE;
        const RebasedMotion motion{v[3],v[4],v[5],v[6]};
        const MotionReference source_ref{v[7],v[8],v[9],v[10]}, dest_ref{v[11],v[12],v[13],v[14]};
        const auto direct=rebase_actor_to_stage_reference(motion,source,source ? std::optional{source_ref} : std::nullopt,
                                                          a5,destination ? std::optional{dest_ref} : std::nullopt);
        if (!direct) return EXIT_FAILURE;
        CartridgeRam ram{}; std::array<bool,65536> assigned{};
        const auto put=[&](std::uint32_t address,std::uint32_t value) {
            const auto base=address-0x100000U;
            for (unsigned n=0;n<4;++n) {
                const auto byte=static_cast<std::uint8_t>(value>>(24U-8U*n));
                if (assigned[base+n] && ram.bytes[base+n]!=byte) return false;
                assigned[base+n]=true; ram.bytes[base+n]=byte;
            }
            return true;
        };
        const auto put_ref=[&](std::uint32_t address,const MotionReference& r) {
            return !address || (put(address+0x14,r.current_x) && put(address+0x18,r.current_y) &&
                put(address+0x1c,r.previous_x) && put(address+0x20,r.previous_y));
        };
        if (!put_ref(source,source_ref) || !put_ref(destination,dest_ref) ||
            !put(actor+0x28,motion.x) || !put(actor+0x2c,motion.y) || !put(actor+0x30,motion.delta_x) ||
            !put(actor+0x34,motion.delta_y) || !put(actor+0x38,source)) return EXIT_FAILURE;
        if (chain) {
            if (!valid(actor,0x4dU) || (destination && !valid(destination,0x25U))) return EXIT_FAILURE;
            const auto put_byte=[&](std::uint32_t address,std::uint8_t value) {
                const auto at=address-0x100000U;
                if (assigned[at] && ram.bytes[at]!=value) return false;
                assigned[at]=true; ram.bytes[at]=value; return true;
            };
            if (!put(actor+0x3c,v[15]) || !put(actor+0x40,v[16]) || !put(actor+0x44,v[17]) ||
                !put(actor+0x48,v[18]) || !put_byte(actor+0x4c,static_cast<std::uint8_t>(v[19])) ||
                !put_byte(actor+0x4d,static_cast<std::uint8_t>(v[20])) ||
                (destination && !put_byte(destination+0x25,static_cast<std::uint8_t>(v[21]))) ||
                !put_byte(0x105b0a,static_cast<std::uint8_t>(v[22]))) return EXIT_FAILURE;
            const auto result=rebase_and_refresh_actor_to_stage_in_work_ram(ram,actor,a5);
            if (!result) return EXIT_FAILURE;
            const auto read=[&](std::uint32_t address) {
                const auto base=address-0x100000U;
                return (static_cast<std::uint32_t>(ram.bytes[base])<<24) |
                    (static_cast<std::uint32_t>(ram.bytes[base+1])<<16) |
                    (static_cast<std::uint32_t>(ram.bytes[base+2])<<8) | ram.bytes[base+3];
            };
            const auto& refreshed=result->refreshed;
            std::cout << std::hex << refreshed.world_x << ' ' << refreshed.world_y << ' '
                << refreshed.previous_x << ' ' << refreshed.previous_y << ' ' << static_cast<unsigned>(refreshed.stamp)
                << ' ' << static_cast<unsigned>(refreshed.fractional_carry);
            for (unsigned offset=0x3c;offset<=0x48;offset+=4) std::cout << ' ' << read(actor+offset);
            std::cout << ' ' << static_cast<unsigned>(ram.bytes[actor-0x100000U+0x4c]) << ' '
                << static_cast<unsigned>(ram.bytes[actor-0x100000U+0x4d]) << '\n';
            return EXIT_SUCCESS;
        }
        const auto from_ram=rebase_actor_to_stage_reference_in_work_ram(ram,actor,a5);
        if (!from_ram) return EXIT_FAILURE;
        const auto print=[](const StageReferenceRebaseHandoff& r) {
            std::cout << r.motion.x << ' ' << r.motion.y << ' ' << r.motion.delta_x << ' ' << r.motion.delta_y
                << ' ' << r.parent_address;
        };
        const auto read=[&](std::uint32_t address) {
            const auto base=address-0x100000U;
            return (static_cast<std::uint32_t>(ram.bytes[base])<<24) |
                (static_cast<std::uint32_t>(ram.bytes[base+1])<<16) |
                (static_cast<std::uint32_t>(ram.bytes[base+2])<<8) | ram.bytes[base+3];
        };
        std::cout << std::hex; print(*direct);
        for (unsigned offset=0x28;offset<=0x38;offset+=4) std::cout << ' ' << read(actor+offset);
        std::cout << '\n';
        return EXIT_SUCCESS;
    }
    if (argc>=3 && std::string_view(argv[1])=="parentmotiontailmany") {
        for (int i=2;i<argc;++i) {
            char* end=nullptr; const auto value=std::strtoull(argv[i],&end,16);
            if (*argv[i]=='\0' || *end!='\0' || value>0xffffffffULL) return EXIT_FAILURE;
            const auto parent=static_cast<std::uint32_t>(value);
            const auto direct=plan_parent_motion_tail(parent);
            CartridgeRam ram{}; constexpr std::uint32_t base=0x2000;
            for (unsigned n=0;n<4;++n) ram.bytes[base+0xc+n]=static_cast<std::uint8_t>(parent>>(24U-8U*n));
            const auto from_ram=plan_parent_motion_tail_in_work_ram(ram,0x102000);
            if (!from_ram) return EXIT_FAILURE;
            std::cout << std::hex << direct.a1 << ' ' << direct.target << ' ' << from_ram->a1 << ' ' << from_ram->target << '\n';
        }
        return EXIT_SUCCESS;
    }
    if (argc>=6 && std::string_view(argv[1])=="stagecoordinatesmany" && (argc-2)%4==0) {
        for (int i=2;i<argc;i+=4) {
            std::uint32_t v[4]{};
            for (int j=0;j<4;++j) {
                char* end=nullptr; const auto value=std::strtoull(argv[i+j],&end,16);
                if (*argv[i+j]=='\0' || *end!='\0' || value>(j<2 ? 0xffffffffULL : 0xffffULL)) return EXIT_FAILURE;
                v[j]=static_cast<std::uint32_t>(value);
            }
            const auto direct=add_stage_coordinate_reference(v[0],v[1],static_cast<std::uint16_t>(v[2]),
                                                              static_cast<std::uint16_t>(v[3]));
            CartridgeRam ram{};
            ram.bytes[0xe77e]=static_cast<std::uint8_t>(v[2]>>8); ram.bytes[0xe77f]=static_cast<std::uint8_t>(v[2]);
            ram.bytes[0xe782]=static_cast<std::uint8_t>(v[3]>>8); ram.bytes[0xe783]=static_cast<std::uint8_t>(v[3]);
            const auto from_ram=add_stage_coordinate_reference_in_work_ram(ram,v[0],v[1]);
            std::cout << std::hex << direct.d0 << ' ' << direct.d1 << ' ' << direct.a0 << ' '
                << from_ram.d0 << ' ' << from_ram.d1 << ' ' << from_ram.a0 << '\n';
        }
        return EXIT_SUCCESS;
    }
    if (argc==7 && std::string_view(argv[1])=="copyparentflags") {
        std::uint32_t v[5]{};
        for (int i=0;i<5;++i) {
            char* end=nullptr; const auto value=std::strtoull(argv[i+2],&end,16);
            if (*argv[i+2]=='\0' || *end!='\0' || value>0xffffffffULL || ((i==1 || i==2) && value>0xffU))
                return EXIT_FAILURE;
            v[i]=static_cast<std::uint32_t>(value);
        }
        const auto parent=v[0];
        if (parent<0x100000U || parent>0x10ffecU) return EXIT_FAILURE;
        const std::uint32_t child=(parent>=0x10ff00U ? 0x102000U : 0x10ff00U);
        CartridgeRam ram{};
        const auto base=child-0x100000U;
        for (unsigned i=0;i<4;++i) ram.bytes[base+0xc+i]=static_cast<std::uint8_t>(parent>>(24U-8U*i));
        ram.bytes[parent-0x100000U+0x13]=static_cast<std::uint8_t>(v[1]);
        ram.bytes[base+0x13]=static_cast<std::uint8_t>(v[2]);
        const auto out=copy_parent_low_flags_in_work_ram(ram,child,v[3],v[4]);
        if (!out) return EXIT_FAILURE;
        std::cout << std::hex << out->parent_address << ' ' << out->d0 << ' ' << out->d1 << ' '
            << static_cast<unsigned>(out->child_flags) << '\n';
        return EXIT_SUCCESS;
    }
    if (argc >= 3 && std::string_view(argv[1]) == "objectdeadcounters") {
        for (int i=2;i<argc;++i) {
            char* end=nullptr; const auto value=std::strtoull(argv[i],&end,16);
            if (*argv[i]=='\0' || *end!='\0' || value>0xffffU) return EXIT_FAILURE;
            CartridgeRam ram{};
            ram.bytes[0x5ad2]=static_cast<std::uint8_t>(value>>8);
            ram.bytes[0x5ad3]=static_cast<std::uint8_t>(value);
            const auto result=tick_object_dead_handler_in_work_ram(ram);
            std::cout << std::hex << result << ' ' << static_cast<unsigned>(ram.bytes[0x5ad2]) << ' '
                << static_cast<unsigned>(ram.bytes[0x5ad3]) << '\n';
        }
        return EXIT_SUCCESS;
    }
    if (argc >= 3 && std::string_view(argv[1]) == "parityticks") {
        for (int i=2;i<argc;++i) {
            std::uint8_t value=0;
            if (!parse_u8(argv[i],value)) return EXIT_FAILURE;
            CartridgeRam ram{};
            ram.bytes[0x5b0a]=value;
            const auto result=tick_global_parity_toggle_in_work_ram(ram);
            std::cout << std::hex << static_cast<unsigned>(result) << ' '
                << static_cast<unsigned>(ram.bytes[0x5b0a]) << '\n';
        }
        return EXIT_SUCCESS;
    }
    if (argc == 2 && std::string_view(argv[1]) == "motionclearcontrolled") {
        CartridgeRam ram{};
        constexpr std::uint32_t actor=0x1010a4U, node=actor+0x28U;
        ram.bytes[node-0x100000U-1]=0x5a;
        std::fill_n(ram.bytes.begin()+(node-0x100000U), kMotionNodeByteSize, std::uint8_t{0xa5});
        ram.bytes[node-0x100000U+kMotionNodeByteSize]=0x3c;
        if (!clear_actor_motion_node_in_work_ram(ram,actor)) return EXIT_FAILURE;
        std::cout << "REFERENCE_MOTION_RESULT " << std::hex << static_cast<unsigned>(ram.bytes[node-0x100000U-1])
            << ' ' << static_cast<unsigned>(ram.bytes[node-0x100000U+kMotionNodeByteSize]);
        for (std::uint32_t i=0;i<kMotionNodeByteSize;++i)
            std::cout << ' ' << static_cast<unsigned>(ram.bytes[node-0x100000U+i]);
        std::cout << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 3 && (std::string_view(argv[1]) == "objpoolinit" || std::string_view(argv[1]) == "objpoolinitdump")) {
        std::ifstream p1_file{argv[2], std::ios::binary};
        std::vector<std::uint8_t> p1_rom(kObjectRootActorInitTableOffset + kObjectRootActorInitTableSize);
        if (!p1_file.read(reinterpret_cast<char*>(p1_rom.data()), static_cast<std::streamsize>(p1_rom.size()))) {
            return EXIT_FAILURE;
        }
        CartridgeRam ram{};
        const auto r = init_all_object_pools_in_work_ram(ram, p1_rom);
        if (std::string_view(argv[1]) == "objpoolinitdump") {
            if (!r.valid) return EXIT_FAILURE;
            const auto read16 = [&](std::uint32_t a) { const auto i=a-0x100000U;
                return (static_cast<std::uint32_t>(ram.bytes[i])<<8) | ram.bytes[i+1]; };
            const auto read32 = [&](std::uint32_t a) { return (read16(a)<<16) | read16(a+2); };
            const auto reset_fields = [&](std::uint32_t a) {
                std::cout << "REFERENCE_POOL_RESET " << a;
                const auto emit = [&](std::uint32_t first, std::uint32_t last) {
                    for (auto offset=first;offset<=last;++offset)
                        std::cout << ' ' << static_cast<unsigned>(ram.bytes[a-0x100000U+offset]);
                };
                emit(0x13,0x14); emit(0x1c,0x1f); emit(0x28,0x4d); emit(0x5e,0x5f); emit(0x6c,0xa7);
                std::cout << '\n';
            };
            std::cout << std::hex << "REFERENCE_POOL_SUMMARY " << read16(0x105ad0) << ' ' << read32(0x105acc)
                << ' ' << read16(0x105ad2) << ' ' << read32(0x1015e4) << ' ' << read32(0x1015e8)
                << ' ' << read32(0x1015ec) << '\n';
            for (std::uint32_t i=0;i<8;++i) {
                const auto a=0x1010a4U+i*0xa8U;
                std::cout << "REFERENCE_POOL_ROOT " << a << ' ' << read32(a) << ' ' << read32(a+4) << ' '
                    << read32(a+8) << ' ' << read32(a+0xc) << ' ' << read16(a+0x6c) << ' '
                    << read16(a+0x6e) << ' ' << read16(a+0x70) << ' ' << read16(a+0x72) << '\n';
                reset_fields(a);
            }
            for (std::uint32_t i=0;i<104;++i) {
                const auto a=0x10168cU+i*0xa8U;
                std::cout << "REFERENCE_POOL_FREE " << a << ' ' << read32(a) << ' ' << read32(a+8) << '\n';
                reset_fields(a);
            }
            return EXIT_SUCCESS;
        }
        std::cout << std::hex << (r.valid ? 1U : 0U) << ' ' << r.root_actor_count << ' '
            << r.free_slot_count << ' ' << r.free_list_head << ' ' << r.dummy_slot_address << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 4 && std::string_view(argv[1]) == "soundfade") {
        std::uint8_t fade_in = 0U, fade_out = 0U;
        if (!parse_u8(argv[2], fade_in) || !parse_u8(argv[3], fade_out)) return EXIT_FAILURE;
        CartridgeRam ram{};
        ram.bytes[0x5AFCU] = 0xFFU;
        const auto r = enqueue_sound_fade_in_out(ram, fade_in, fade_out);
        const std::uint16_t write_idx = static_cast<std::uint16_t>(
            (static_cast<std::uint16_t>(ram.bytes[0x5AFAU]) << 8U) | ram.bytes[0x5AFBU]);
        std::cout << std::hex << static_cast<unsigned>(r.clamped_fade_in_step) << ' '
            << static_cast<unsigned>(r.clamped_fade_out_step) << ' ' << write_idx << ' '
            << static_cast<unsigned>(ram.bytes[0x5AD8U]) << ' '
            << static_cast<unsigned>(ram.bytes[0x5AD9U]) << ' '
            << static_cast<unsigned>(ram.bytes[0x5ADAU]) << ' '
            << static_cast<unsigned>(ram.bytes[0x5ADBU]) << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 6 && std::string_view(argv[1]) == "soundbgm09") {
        std::uint8_t fd8d = 0U, b88 = 0U, d0 = 0U, d1 = 0U;
        if (!parse_u8(argv[2], fd8d) || !parse_u8(argv[3], b88) ||
            !parse_u8(argv[4], d0) || !parse_u8(argv[5], d1)) return EXIT_FAILURE;
        CartridgeRam ram{};
        ram.bytes[0x5AFCU] = 0xFFU;
        ram.bytes[0xFD8DU] = fd8d;
        ram.bytes[0x0088U] = b88;
        const auto r = enqueue_sound_bgm_cmd_09(ram, d0, d1);
        const std::uint16_t write_idx = static_cast<std::uint16_t>(
            (static_cast<std::uint16_t>(ram.bytes[0x5AFAU]) << 8U) | ram.bytes[0x5AFBU]);
        std::cout << std::hex << (r.active ? 1U : 0U) << ' '
            << static_cast<unsigned>(r.clamped_d1_step) << ' ' << write_idx << ' '
            << static_cast<unsigned>(ram.bytes[0x5AD8U]) << ' '
            << static_cast<unsigned>(ram.bytes[0x5AD9U]) << ' '
            << static_cast<unsigned>(ram.bytes[0x5ADAU]) << ' '
            << static_cast<unsigned>(ram.bytes[0x5ADBU]) << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 3 && std::string_view(argv[1]) == "hitflashstep") {
        std::uint8_t parent_flash = 0U;
        if (!parse_u8(argv[2], parent_flash)) return EXIT_FAILURE;
        CartridgeRam ram{};
        const std::uint32_t parent_addr = 0x00102000U;
        const std::uint32_t child_addr = 0x00102100U;
        const std::uint32_t c_base = child_addr - kWorkRamBaseAddress;
        ram.bytes[c_base + 0x0CU] = static_cast<std::uint8_t>(parent_addr >> 24U);
        ram.bytes[c_base + 0x0DU] = static_cast<std::uint8_t>(parent_addr >> 16U);
        ram.bytes[c_base + 0x0EU] = static_cast<std::uint8_t>(parent_addr >> 8U);
        ram.bytes[c_base + 0x0FU] = static_cast<std::uint8_t>(parent_addr);
        ram.bytes[(parent_addr - kWorkRamBaseAddress) + 0x5AU] = parent_flash;
        const auto r = step_actor_hit_flash_from_parent_in_work_ram(ram, child_addr);
        std::cout << std::hex << (r.valid ? 1U : 0U) << ' ' << (r.active ? 1U : 0U) << ' '
            << (r.carry_flash_tint ? 1U : 0U) << ' ' << static_cast<unsigned>(r.child_flash_value) << '\n';
        return EXIT_SUCCESS;
    }
    return -1;
}

static int handle_lspc_pool_bootleg_and_cull_probes(int argc, char** argv) {
    using namespace mslug2::recomp;
    const auto parse_hex = [](const char* s, std::uint64_t limit, std::uint32_t& out) -> bool {
        char* end = nullptr;
        const auto val = std::strtoull(s, &end, 16);
        if (*s == '\0' || *end != '\0' || val > limit) {
            return false;
        }
        out = static_cast<std::uint32_t>(val);
        return true;
    };
    if (argc == 3 && std::string_view(argv[1]) == "bootlegwarn") {
        std::ifstream p1_file{argv[2], std::ios::binary};
        std::vector<std::uint8_t> p1_rom(kBootlegWarningTextOffset + kBootlegWarningTextSize);
        if (!p1_file.read(reinterpret_cast<char*>(p1_rom.data()), static_cast<std::streamsize>(p1_rom.size()))) {
            return EXIT_FAILURE;
        }
        CartridgeRam ram{};
        ram.bytes[0xFDAFU] = 2U;
        const auto plan = enter_bootleg_warning_halt_in_work_ram(ram, p1_rom);
        std::cout << std::hex << (plan.valid ? 1U : 0U) << ' '
            << plan.palette_words_400000[0] << ' ' << plan.palette_words_400000[1] << ' '
            << plan.first_fix_vram_d0 << ' ' << plan.second_fix_vram_d0 << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 4 && std::string_view(argv[1]) == "lspcpoolalloc") {
        std::uint32_t dir = 0U, count = 0U;
        if (!parse_hex(argv[2], 0xFFULL, dir) || !parse_hex(argv[3], 0xFFFFULL, count)) {
            return EXIT_FAILURE;
        }
        CartridgeRam ram{};
        finish_sprite_attribute_reset_in_work_ram(ram);
        ram.bytes[kLspcSpritePoolDirectionFlagAddress - kWorkRamBaseAddress] = static_cast<std::uint8_t>(dir);
        const auto r = alloc_lspc_sprite_pool_range_in_work_ram(ram, static_cast<std::uint16_t>(count));
        const std::uint16_t low = static_cast<std::uint16_t>(
            (static_cast<std::uint16_t>(ram.bytes[0x5B00U]) << 8U) | ram.bytes[0x5B01U]);
        const std::uint16_t high = static_cast<std::uint16_t>(
            (static_cast<std::uint16_t>(ram.bytes[0x5B02U]) << 8U) | ram.bytes[0x5B03U]);
        std::cout << std::hex << r.shortfall_d0 << ' ' << r.start_slot_d1 << ' ' << r.end_slot_d2
            << ' ' << low << ' ' << high << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 2 && std::string_view(argv[1]) == "lspcscriptdemo") {
        // Pass 1: opcode=1 count=0x10; separator opcode=0; Pass 2: opcode=2 layer 0x0004E1D0, opcode=1 count=0x14; end opcode=3.
        const std::array<std::uint8_t, 28> script{
            0x00, 0x06, 0x00, 0x01, 0x00, 0x10,
            0x00, 0x04, 0x00, 0x00,
            0x00, 0x08, 0x00, 0x02, 0x00, 0x04, 0xE1, 0xD0,
            0x00, 0x06, 0x00, 0x01, 0x00, 0x14,
            0x00, 0x00, 0x00, 0x03,
        };
        CartridgeRam ram{};
        const auto r = run_lspc_sprite_config_script_in_work_ram(ram, script);
        std::cout << std::hex << (r.valid ? 1U : 0U) << ' ' << r.actions.size() << ' '
            << r.remaining_count_d0 << ' ' << r.remaining_start_d1 << ' ' << r.remaining_end_d2 << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 7 && std::string_view(argv[1]) == "actoroffscreen") {
        std::uint32_t flags = 0U, x = 0U, y = 0U, px = 0U, py = 0U;
        if (!parse_hex(argv[2], 0xFFULL, flags) || !parse_hex(argv[3], 0xFFFFULL, x) ||
            !parse_hex(argv[4], 0xFFFFULL, y) || !parse_hex(argv[5], 0xFFFFULL, px) ||
            !parse_hex(argv[6], 0xFFFFULL, py)) {
            return EXIT_FAILURE;
        }
        CartridgeRam ram{};
        constexpr std::uint32_t slot = 0x00102000U;
        const std::uint32_t base = slot - kWorkRamBaseAddress;
        ram.bytes[base + 0x13U] = static_cast<std::uint8_t>(flags);
        const auto put_fp = [&](std::uint32_t off, std::uint16_t hi) {
            ram.bytes[base + off] = static_cast<std::uint8_t>(hi >> 8U);
            ram.bytes[base + off + 1U] = static_cast<std::uint8_t>(hi);
            ram.bytes[base + off + 2U] = 0U;
            ram.bytes[base + off + 3U] = 0U;
        };
        put_fp(0x3CU, static_cast<std::uint16_t>(x));
        put_fp(0x40U, static_cast<std::uint16_t>(y));
        put_fp(0x44U, static_cast<std::uint16_t>(px));
        put_fp(0x48U, static_cast<std::uint16_t>(py));
        const ActorOffscreenCullBox box{-16, -16, 32, 32};
        const auto mov = check_actor_offscreen_moving_away_in_work_ram(ram, slot, box);
        const auto st = check_actor_offscreen_static_in_work_ram(ram, slot, box);
        std::cout << std::hex << (mov.offscreen_carry ? 1U : 0U) << ' ' << (st.offscreen_carry ? 1U : 0U) << '\n';
        return EXIT_SUCCESS;
    }
    return -1;
}

static int handle_soft_dip_and_player_targeting_probes(int argc, char** argv) {
    using namespace mslug2::recomp;
    const auto parse_hex = [](const char* s, std::uint64_t limit, std::uint32_t& out) -> bool {
        char* end = nullptr;
        const auto val = std::strtoull(s, &end, 16);
        if (*s == '\0' || *end != '\0' || val > limit) {
            return false;
        }
        out = static_cast<std::uint32_t>(val);
        return true;
    };
    const auto set_player_slot = [](CartridgeRam& ram, std::uint32_t addr, bool active,
                                    std::uint8_t f13, std::uint8_t f14, std::int16_t x, std::int16_t y) {
        const std::uint32_t b = addr - kWorkRamBaseAddress;
        const std::uint32_t handler = active ? 0x0009390AU : 0x0000214AU;
        ram.bytes[b] = static_cast<std::uint8_t>(handler >> 24U);
        ram.bytes[b + 1U] = static_cast<std::uint8_t>(handler >> 16U);
        ram.bytes[b + 2U] = static_cast<std::uint8_t>(handler >> 8U);
        ram.bytes[b + 3U] = static_cast<std::uint8_t>(handler);
        ram.bytes[b + 0x13U] = f13;
        ram.bytes[b + 0x14U] = f14;
        ram.bytes[b + 0x3CU] = static_cast<std::uint8_t>(static_cast<std::uint16_t>(x) >> 8U);
        ram.bytes[b + 0x3DU] = static_cast<std::uint8_t>(x);
        ram.bytes[b + 0x40U] = static_cast<std::uint8_t>(static_cast<std::uint16_t>(y) >> 8U);
        ram.bytes[b + 0x41U] = static_cast<std::uint8_t>(y);
    };

    if (argc == 4 && std::string_view(argv[1]) == "softdiptime") {
        std::uint32_t setting = 0U;
        if (!parse_hex(argv[3], 0xFFULL, setting)) return EXIT_FAILURE;
        std::ifstream p1_file{argv[2], std::ios::binary};
        std::vector<std::uint8_t> p1_rom(kSoftDipPlayTimeTableOffset + kSoftDipPlayTimeTableSize);
        if (!p1_file.read(reinterpret_cast<char*>(p1_rom.data()), static_cast<std::streamsize>(p1_rom.size()))) {
            return EXIT_FAILURE;
        }
        CartridgeRam ram{};
        ram.bytes[kSoftDipPlayTimeSettingAddress - kWorkRamBaseAddress] = static_cast<std::uint8_t>(setting);
        const auto secs = read_soft_dip_play_time_seconds_in_work_ram(ram, p1_rom);
        if (!secs) return EXIT_FAILURE;
        std::cout << std::hex << static_cast<unsigned>(*secs) << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 6 && std::string_view(argv[1]) == "playertargetmask") {
        std::uint32_t p1a = 0U, p1f = 0U, p2a = 0U, p2f = 0U;
        if (!parse_hex(argv[2], 1ULL, p1a) || !parse_hex(argv[3], 0xFFULL, p1f) ||
            !parse_hex(argv[4], 1ULL, p2a) || !parse_hex(argv[5], 0xFFULL, p2f)) {
            return EXIT_FAILURE;
        }
        CartridgeRam ram{};
        set_player_slot(ram, kPlayer1ActorSlotAddress, p1a != 0U, 0U, static_cast<std::uint8_t>(p1f), 0, 0);
        set_player_slot(ram, kPlayer2ActorSlotAddress, p2a != 0U, 0U, static_cast<std::uint8_t>(p2f), 0, 0);
        const auto m = build_player_targetable_mask_in_work_ram(ram);
        std::cout << std::hex << m.mask_d0 << ' ' << (m.none_carry ? 1U : 0U) << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 5 && std::string_view(argv[1]) == "selectnearestplayer") {
        std::uint32_t sx = 0U, p1x = 0U, p2x = 0U;
        if (!parse_hex(argv[2], 0xFFFFULL, sx) || !parse_hex(argv[3], 0xFFFFULL, p1x) ||
            !parse_hex(argv[4], 0xFFFFULL, p2x)) {
            return EXIT_FAILURE;
        }
        CartridgeRam ram{};
        set_player_slot(ram, 0x00102000U, true, 0U, 0U, static_cast<std::int16_t>(sx), 0x0140);
        set_player_slot(ram, kPlayer1ActorSlotAddress, true, 0U, 0U, static_cast<std::int16_t>(p1x), 0x0140);
        set_player_slot(ram, kPlayer2ActorSlotAddress, true, 0U, 0U, static_cast<std::int16_t>(p2x), 0x0140);
        const auto s = select_nearest_targetable_player_in_work_ram(ram, 0x00102000U);
        std::cout << std::hex << s.target_actor_address << ' ' << (s.none_carry ? 1U : 0U) << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 9 && std::string_view(argv[1]) == "selectnearestinbox") {
        std::uint32_t sx = 0U, sy = 0U, sf = 0U, p1x = 0U, p1y = 0U, p2x = 0U, p2y = 0U;
        if (!parse_hex(argv[2], 0xFFFFULL, sx) || !parse_hex(argv[3], 0xFFFFULL, sy) ||
            !parse_hex(argv[4], 0xFFULL, sf) || !parse_hex(argv[5], 0xFFFFULL, p1x) ||
            !parse_hex(argv[6], 0xFFFFULL, p1y) || !parse_hex(argv[7], 0xFFFFULL, p2x) ||
            !parse_hex(argv[8], 0xFFFFULL, p2y)) {
            return EXIT_FAILURE;
        }
        CartridgeRam ram{};
        set_player_slot(ram, 0x00102000U, true, static_cast<std::uint8_t>(sf), 0U,
            static_cast<std::int16_t>(sx), static_cast<std::int16_t>(sy));
        set_player_slot(ram, kPlayer1ActorSlotAddress, true, 0U, 0U,
            static_cast<std::int16_t>(p1x), static_cast<std::int16_t>(p1y));
        set_player_slot(ram, kPlayer2ActorSlotAddress, true, 0U, 0U,
            static_cast<std::int16_t>(p2x), static_cast<std::int16_t>(p2y));
        const auto s = select_nearest_player_in_box_in_work_ram(ram, 0x00102000U, ActorRelativeBox{-32, -32, 64, 64});
        std::cout << std::hex << s.target_actor_address << ' ' << (s.none_carry ? 1U : 0U) << ' ' << s.mask_d0 << '\n';
        return EXIT_SUCCESS;
    }
    return -1;
}

static int handle_ai_aiming_and_geometry_probes(int argc, char** argv) {
    using namespace mslug2::recomp;
    const auto parse_hex = [](const char* s, std::uint64_t limit, std::uint32_t& out) -> bool {
        char* end = nullptr;
        const auto val = std::strtoull(s, &end, 16);
        if (*s == '\0' || *end != '\0' || val > limit) {
            return false;
        }
        out = static_cast<std::uint32_t>(val);
        return true;
    };
    const auto set_xy = [](CartridgeRam& ram, std::uint32_t addr, std::uint8_t f13, std::uint8_t f14,
                           std::int16_t x, std::int16_t y, bool active = true) {
        const std::uint32_t b = addr - kWorkRamBaseAddress;
        const std::uint32_t h = active ? 0x0009390AU : 0x0000214AU;
        ram.bytes[b] = static_cast<std::uint8_t>(h >> 24U);
        ram.bytes[b + 1U] = static_cast<std::uint8_t>(h >> 16U);
        ram.bytes[b + 2U] = static_cast<std::uint8_t>(h >> 8U);
        ram.bytes[b + 3U] = static_cast<std::uint8_t>(h);
        ram.bytes[b + 0x13U] = f13;
        ram.bytes[b + 0x14U] = f14;
        ram.bytes[b + 0x3CU] = static_cast<std::uint8_t>(static_cast<std::uint16_t>(x) >> 8U);
        ram.bytes[b + 0x3DU] = static_cast<std::uint8_t>(x);
        ram.bytes[b + 0x40U] = static_cast<std::uint8_t>(static_cast<std::uint16_t>(y) >> 8U);
        ram.bytes[b + 0x41U] = static_cast<std::uint8_t>(y);
    };

    if (argc == 6 && std::string_view(argv[1]) == "octdist") {
        std::uint32_t x1 = 0U, y1 = 0U, x2 = 0U, y2 = 0U;
        if (!parse_hex(argv[2], 0xFFFFULL, x1) || !parse_hex(argv[3], 0xFFFFULL, y1) ||
            !parse_hex(argv[4], 0xFFFFULL, x2) || !parse_hex(argv[5], 0xFFFFULL, y2)) {
            return EXIT_FAILURE;
        }
        const auto d = compute_octagonal_approx_distance(
            static_cast<std::int16_t>(x1), static_cast<std::int16_t>(y1),
            static_cast<std::int16_t>(x2), static_cast<std::int16_t>(y2));
        std::cout << std::hex << static_cast<std::uint16_t>(d) << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 5 && std::string_view(argv[1]) == "actorinfront") {
        std::uint32_t sx = 0U, sf = 0U, tx = 0U;
        if (!parse_hex(argv[2], 0xFFFFULL, sx) || !parse_hex(argv[3], 0xFFULL, sf) ||
            !parse_hex(argv[4], 0xFFFFULL, tx)) {
            return EXIT_FAILURE;
        }
        CartridgeRam ram{};
        set_xy(ram, 0x00102000U, static_cast<std::uint8_t>(sf), 0U, static_cast<std::int16_t>(sx), 0x0140);
        set_xy(ram, kPlayer1ActorSlotAddress, 0U, 0U, static_cast<std::int16_t>(tx), 0x0140);
        const auto r = is_actor_target_in_front_in_work_ram(ram, 0x00102000U, kPlayer1ActorSlotAddress);
        std::cout << std::hex << (r.carry ? 1U : 0U) << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 7 && std::string_view(argv[1]) == "actorangle") {
        std::uint32_t sx = 0U, sy = 0U, tx = 0U, ty = 0U;
        if (!parse_hex(argv[3], 0xFFFFULL, sx) || !parse_hex(argv[4], 0xFFFFULL, sy) ||
            !parse_hex(argv[5], 0xFFFFULL, tx) || !parse_hex(argv[6], 0xFFFFULL, ty)) {
            return EXIT_FAILURE;
        }
        std::ifstream p2_file{argv[2], std::ios::binary};
        p2_file.seekg(static_cast<std::streamoff>(kP2Atan2LogTableOffset));
        std::vector<std::uint8_t> tables(kP2Atan2TablesSize);
        if (!p2_file.read(reinterpret_cast<char*>(tables.data()), static_cast<std::streamsize>(tables.size()))) {
            return EXIT_FAILURE;
        }
        CartridgeRam ram{};
        set_xy(ram, 0x00102000U, 0U, 0U, static_cast<std::int16_t>(sx), static_cast<std::int16_t>(sy));
        set_xy(ram, kPlayer1ActorSlotAddress, 0U, 0U, static_cast<std::int16_t>(tx), static_cast<std::int16_t>(ty));
        const auto r = compute_actor_angle_to_target_origin_in_work_ram(ram, tables, 0x00102000U, kPlayer1ActorSlotAddress);
        std::cout << std::hex << (r.valid ? 1U : 0U) << ' ' << static_cast<unsigned>(r.angle_byte) << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 8 && std::string_view(argv[1]) == "actorboxcheck") {
        std::uint32_t sx = 0U, sy = 0U, p1x = 0U, p1y = 0U, p2x = 0U, p2y = 0U;
        if (!parse_hex(argv[2], 0xFFFFULL, sx) || !parse_hex(argv[3], 0xFFFFULL, sy) ||
            !parse_hex(argv[4], 0xFFFFULL, p1x) || !parse_hex(argv[5], 0xFFFFULL, p1y) ||
            !parse_hex(argv[6], 0xFFFFULL, p2x) || !parse_hex(argv[7], 0xFFFFULL, p2y)) {
            return EXIT_FAILURE;
        }
        CartridgeRam ram{};
        set_xy(ram, 0x00102000U, 0U, 0U, static_cast<std::int16_t>(sx), static_cast<std::int16_t>(sy));
        set_xy(ram, kPlayer1ActorSlotAddress, 0U, 0U, static_cast<std::int16_t>(p1x), static_cast<std::int16_t>(p1y));
        set_xy(ram, kPlayer2ActorSlotAddress, 0U, 0U, static_cast<std::int16_t>(p2x), static_cast<std::int16_t>(p2y));
        const ActorRelativeBox box{-32, -32, 64, 64};
        const auto all_b = are_all_targetable_players_in_box_in_work_ram(ram, 0x00102000U, box);
        const auto any_b = is_any_targetable_player_in_box_in_work_ram(ram, 0x00102000U, box);
        const auto p1_b = is_player_slot_targetable_and_in_box_in_work_ram(ram, 0x00102000U, 0U, box);
        const auto p2_b = is_player_slot_targetable_and_in_box_in_work_ram(ram, 0x00102000U, 1U, box);
        std::cout << std::hex << (all_b.carry ? 1U : 0U) << ' ' << (any_b.carry ? 1U : 0U) << ' '
            << (p1_b.carry ? 1U : 0U) << ' ' << (p2_b.carry ? 1U : 0U) << '\n';
        return EXIT_SUCCESS;
    }
    return -1;
}

static int handle_debug_menu_probes(int argc, char** argv) {
    using namespace mslug2::recomp;
    const auto parse_hex = [](const char* s, std::uint64_t limit, std::uint32_t& out) -> bool {
        char* end = nullptr;
        const auto val = std::strtoull(s, &end, 16);
        if (*s == '\0' || *end != '\0' || val > limit) {
            return false;
        }
        out = static_cast<std::uint32_t>(val);
        return true;
    };
    if (argc == 3 && std::string_view(argv[1]) == "debugremap") {
        std::uint32_t color = 0U;
        if (!parse_hex(argv[2], 0xFFULL, color)) return EXIT_FAILURE;
        const auto r = remap_debug_menu_draw_char_color(static_cast<std::uint8_t>(color));
        std::cout << std::hex << static_cast<unsigned>(r.color_d1) << ' ' << r.tail_callee << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 6 && std::string_view(argv[1]) == "debugstagesel") {
        std::uint32_t ev = 0U, st = 0U, ar = 0U, cnt = 0U;
        if (!parse_hex(argv[2], 0xFFFFULL, ev) || !parse_hex(argv[3], 0xFFULL, st) ||
            !parse_hex(argv[4], 0xFFULL, ar) || !parse_hex(argv[5], 0xFFULL, cnt)) {
            return EXIT_FAILURE;
        }
        CartridgeRam ram{};
        ram.bytes[kDebugStageSelectStageByteAddress - kWorkRamBaseAddress] = static_cast<std::uint8_t>(st);
        ram.bytes[kDebugStageSelectAreaByteAddress - kWorkRamBaseAddress] = static_cast<std::uint8_t>(ar);
        const auto r = handle_debug_stage_select_item_in_work_ram(
            ram, static_cast<std::uint16_t>(ev), static_cast<std::uint8_t>(cnt), 2U, 4U);
        std::cout << std::hex
            << static_cast<unsigned>(ram.bytes[kDebugStageSelectStageByteAddress - kWorkRamBaseAddress]) << ' '
            << static_cast<unsigned>(ram.bytes[kDebugStageSelectAreaByteAddress - kWorkRamBaseAddress]) << ' '
            << static_cast<unsigned>(r.stage_display_1based) << ' '
            << static_cast<unsigned>(r.area_display_1based) << ' '
            << r.tail_callee << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 5 && std::string_view(argv[1]) == "debugdiptoggle") {
        std::uint32_t idx = 0U, init_dip = 0U;
        if (!parse_hex(argv[3], 0xFFULL, idx) || !parse_hex(argv[4], 0xFFFFULL, init_dip)) {
            return EXIT_FAILURE;
        }
        std::ifstream p1_file{argv[2], std::ios::binary};
        std::vector<std::uint8_t> p1_rom(kDebugDipBitMapOffset + kDebugDipBitMapSize);
        if (!p1_file.read(reinterpret_cast<char*>(p1_rom.data()), static_cast<std::streamsize>(p1_rom.size()))) {
            return EXIT_FAILURE;
        }
        CartridgeRam ram{};
        ram.bytes[0xF000U] = static_cast<std::uint8_t>(init_dip >> 8U);
        ram.bytes[0xF001U] = static_cast<std::uint8_t>(init_dip);
        const auto r = handle_debug_dip_item_in_work_ram(
            ram, p1_rom, 3U, static_cast<std::uint8_t>(idx), 2U, 5U);
        const std::uint16_t dip_after = static_cast<std::uint16_t>(
            (static_cast<std::uint16_t>(ram.bytes[0xF000U]) << 8U) | ram.bytes[0xF001U]);
        std::cout << std::hex << (r.valid ? 1U : 0U) << ' ' << dip_after << ' '
            << (r.dip_bit_set ? 1U : 0U) << ' ' << r.string_a0 << '\n';
        return EXIT_SUCCESS;
    }
    return -1;
}

static int handle_palette_manager_probes(int argc, char** argv) {
    using namespace mslug2::recomp;
    const auto parse_hex = [](const char* s, std::uint64_t limit, std::uint32_t& out) -> bool {
        char* end = nullptr;
        const auto val = std::strtoull(s, &end, 16);
        if (*s == '\0' || *end != '\0' || val > limit) {
            return false;
        }
        out = static_cast<std::uint32_t>(val);
        return true;
    };
    const auto write32 = [](CartridgeRam& ram, std::uint32_t addr, std::uint32_t val) {
        const std::size_t off = static_cast<std::size_t>(addr - kWorkRamBaseAddress);
        ram.bytes[off] = static_cast<std::uint8_t>(val >> 24U);
        ram.bytes[off + 1U] = static_cast<std::uint8_t>(val >> 16U);
        ram.bytes[off + 2U] = static_cast<std::uint8_t>(val >> 8U);
        ram.bytes[off + 3U] = static_cast<std::uint8_t>(val);
    };
    const auto write16 = [](CartridgeRam& ram, std::uint32_t addr, std::uint16_t val) {
        const std::size_t off = static_cast<std::size_t>(addr - kWorkRamBaseAddress);
        ram.bytes[off] = static_cast<std::uint8_t>(val >> 8U);
        ram.bytes[off + 1U] = static_cast<std::uint8_t>(val);
    };

    if (argc == 9 && std::string_view(argv[1]) == "debugcoordhud") {
        std::uint32_t p1_active = 0U, p1_x = 0U, p1_y = 0U, p2_active = 0U, p2_x = 0U, p2_y = 0U;
        if (!parse_hex(argv[3], 1ULL, p1_active) || !parse_hex(argv[4], 0xFFFFULL, p1_x) ||
            !parse_hex(argv[5], 0xFFFFULL, p1_y) || !parse_hex(argv[6], 1ULL, p2_active) ||
            !parse_hex(argv[7], 0xFFFFULL, p2_x) || !parse_hex(argv[8], 0xFFFFULL, p2_y)) {
            return EXIT_FAILURE;
        }
        std::ifstream p1_file{argv[2], std::ios::binary};
        std::vector<std::uint8_t> p1_rom(kDebugPlayerCoordLabelsRomAddress + 4U);
        if (!p1_file.read(reinterpret_cast<char*>(p1_rom.data()), static_cast<std::streamsize>(p1_rom.size()))) {
            return EXIT_FAILURE;
        }
        CartridgeRam ram{};
        write32(ram, kPlayer1ActorSlotAddress, p1_active ? 0x0009390AU : kObjectDeadHandlerAddress);
        write16(ram, kPlayer1ActorSlotAddress + 0x28U, static_cast<std::uint16_t>(p1_x));
        write16(ram, kPlayer1ActorSlotAddress + 0x2CU, static_cast<std::uint16_t>(p1_y));
        write32(ram, kPlayer2ActorSlotAddress, p2_active ? 0x0009390AU : kObjectDeadHandlerAddress);
        write16(ram, kPlayer2ActorSlotAddress + 0x28U, static_cast<std::uint16_t>(p2_x));
        write16(ram, kPlayer2ActorSlotAddress + 0x2CU, static_cast<std::uint16_t>(p2_y));
        const auto labels = read_debug_player_coord_labels(p1_rom);
        const auto plan = plan_debug_draw_player_coords_hud_in_work_ram(ram, p1_rom);
        if (!labels || !plan || !plan->valid) return EXIT_FAILURE;
        std::cout << std::string(labels->data(), 4U) << ' ' << std::hex
            << static_cast<unsigned>(plan->draw_call_count) << ' '
            << (plan->players[0].active ? 1U : 0U) << ' ' << plan->players[0].x_value << ' ' << plan->players[0].y_value << ' '
            << (plan->players[1].active ? 1U : 0U) << ' ' << plan->players[1].x_value << ' ' << plan->players[1].y_value << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 4 && std::string_view(argv[1]) == "palbackdrop") {
        std::uint32_t raw_color = 0U;
        if (!parse_hex(argv[3], 0xFFFFULL, raw_color)) return EXIT_FAILURE;
        std::ifstream p2_file{argv[2], std::ios::binary};
        std::vector<std::uint8_t> p2_rom(0x11C000U);
        if (!p2_file.read(reinterpret_cast<char*>(p2_rom.data()), static_cast<std::streamsize>(p2_rom.size()))) {
            return EXIT_FAILURE;
        }
        CartridgeRam ram{};
        const auto translated = set_palette_backdrop_fill_color_in_work_ram(
            ram, p2_rom, static_cast<std::uint16_t>(raw_color));
        if (!translated) return EXIT_FAILURE;
        const std::uint16_t pending = read_palette_backdrop_fill_pending_in_work_ram(ram);
        std::cout << std::hex << *translated << ' ' << pending << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 4 && std::string_view(argv[1]) == "palstatictable") {
        std::uint32_t table_addr = 0U;
        if (!parse_hex(argv[3], 0xFFFFFULL, table_addr)) return EXIT_FAILURE;
        std::ifstream p1_file{argv[2], std::ios::binary};
        std::vector<std::uint8_t> p1_rom(1048576U);
        if (!p1_file.read(reinterpret_cast<char*>(p1_rom.data()), static_cast<std::streamsize>(p1_rom.size()))) {
            return EXIT_FAILURE;
        }
        CartridgeRam ram{};
        const auto res = load_static_palette_table_in_work_ram(ram, p1_rom, table_addr);
        if (!res || !res->valid) return EXIT_FAILURE;
        const std::uint16_t freed = free_pinned_palette_slots_in_work_ram(ram);
        std::cout << std::hex << res->entries_loaded << ' ' << res->next_rom_address << ' ' << freed << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 9 && std::string_view(argv[1]) == "palfade") {
        std::uint32_t cur_r = 0U, cur_g = 0U, cur_b = 0U, tgt_r = 0U, tgt_g = 0U, tgt_b = 0U, steps = 0U;
        if (!parse_hex(argv[2], 0xFFFFULL, cur_r) || !parse_hex(argv[3], 0xFFFFULL, cur_g) ||
            !parse_hex(argv[4], 0xFFFFULL, cur_b) || !parse_hex(argv[5], 0xFFFFULL, tgt_r) ||
            !parse_hex(argv[6], 0xFFFFULL, tgt_g) || !parse_hex(argv[7], 0xFFFFULL, tgt_b) ||
            !parse_hex(argv[8], 0xFFFFULL, steps)) {
            return EXIT_FAILURE;
        }
        CartridgeRam ram{};
        write16(ram, 0x0010C21AU, static_cast<std::uint16_t>(cur_r));
        write16(ram, 0x0010C21CU, static_cast<std::uint16_t>(cur_g));
        write16(ram, 0x0010C21EU, static_cast<std::uint16_t>(cur_b));
        const auto res = start_palette_rgb_fade_in_work_ram(
            ram,
            static_cast<std::int16_t>(static_cast<std::uint16_t>(tgt_r)),
            static_cast<std::int16_t>(static_cast<std::uint16_t>(tgt_g)),
            static_cast<std::int16_t>(static_cast<std::uint16_t>(tgt_b)),
            static_cast<std::uint16_t>(steps));
        std::cout << std::hex << (res.immediate_snap ? 1U : 0U) << ' '
            << static_cast<std::uint16_t>(res.delta_r) << ' '
            << static_cast<std::uint16_t>(res.delta_g) << ' '
            << static_cast<std::uint16_t>(res.delta_b) << ' '
            << static_cast<unsigned>(res.remaining_steps) << ' '
            << (is_palette_rgb_fade_active_in_work_ram(ram) ? 1U : 0U) << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 4 && std::string_view(argv[1]) == "palallocdemo") {
        std::uint32_t pal_id = 0U, flags = 0U;
        if (!parse_hex(argv[2], 0xFFFFULL, pal_id) || !parse_hex(argv[3], 0xFFULL, flags)) {
            return EXIT_FAILURE;
        }
        CartridgeRam ram{};
        constexpr std::uint32_t kActor = 0x00101400U;
        clear_actor_palette_slot_count_in_work_ram(ram, kActor);
        const auto res = allocate_actor_palette_slot_in_work_ram(
            ram, kActor, static_cast<std::uint16_t>(pal_id), static_cast<std::uint8_t>(flags));
        std::cout << std::hex << (res.trapped ? 1U : 0U) << ' ' << (res.allocated ? 1U : 0U) << ' '
            << static_cast<unsigned>(res.slot_index) << ' ' << res.refcount << ' '
            << static_cast<unsigned>(res.actor_slot_count) << '\n';
        return EXIT_SUCCESS;
    }
    return -1;
}

static int handle_menu_ui_and_lspc_layer_probes(int argc, char** argv) {
    using namespace mslug2::recomp;
    const auto parse_hex = [](const char* s, std::uint64_t limit, std::uint32_t& out) -> bool {
        char* end = nullptr;
        const auto val = std::strtoull(s, &end, 16);
        if (*s == '\0' || *end != '\0' || val > limit) {
            return false;
        }
        out = static_cast<std::uint32_t>(val);
        return true;
    };
    const auto read16 = [](const CartridgeRam& ram, std::uint32_t addr) -> std::uint16_t {
        const std::size_t off = static_cast<std::size_t>(addr - kWorkRamBaseAddress);
        return static_cast<std::uint16_t>((static_cast<std::uint16_t>(ram.bytes[off]) << 8U) | ram.bytes[off + 1U]);
    };
    const auto write32 = [](CartridgeRam& ram, std::uint32_t addr, std::uint32_t val) {
        const std::size_t off = static_cast<std::size_t>(addr - kWorkRamBaseAddress);
        ram.bytes[off] = static_cast<std::uint8_t>(val >> 24U);
        ram.bytes[off + 1U] = static_cast<std::uint8_t>(val >> 16U);
        ram.bytes[off + 2U] = static_cast<std::uint8_t>(val >> 8U);
        ram.bytes[off + 3U] = static_cast<std::uint8_t>(val);
    };

    if (argc == 6 && std::string_view(argv[1]) == "menupush") {
        std::uint32_t tbl_addr = 0U, col = 0U, row = 0U;
        if (!parse_hex(argv[3], 0xFFFFFULL, tbl_addr) ||
            !parse_hex(argv[4], 0xFFULL, col) ||
            !parse_hex(argv[5], 0xFFULL, row)) {
            return EXIT_FAILURE;
        }
        std::ifstream p1_file{argv[2], std::ios::binary};
        std::vector<std::uint8_t> p1_rom(1048576U);
        if (!p1_file.read(reinterpret_cast<char*>(p1_rom.data()), static_cast<std::streamsize>(p1_rom.size()))) {
            return EXIT_FAILURE;
        }
        CartridgeRam ram{};
        const auto pushed = reset_and_push_menu_window_in_work_ram(
            ram, p1_rom, tbl_addr, static_cast<std::uint8_t>(col), static_cast<std::uint8_t>(row));
        const auto cur_pos = get_menu_cursor_pos_and_item_ptr_in_work_ram(ram, p1_rom);
        const auto stepped = step_menu_cursor_in_work_ram(ram, p1_rom);
        const bool closed = close_top_menu_window_in_work_ram(ram);
        std::cout << std::hex
            << (pushed.pushed ? 1U : 0U) << ' ' << pushed.window_address << ' '
            << static_cast<unsigned>(pushed.item_count) << ' '
            << static_cast<unsigned>(pushed.width) << ' '
            << static_cast<unsigned>(pushed.height) << ' '
            << static_cast<unsigned>(cur_pos.col_d0) << ' '
            << static_cast<unsigned>(cur_pos.row_d1) << ' '
            << static_cast<unsigned>(stepped.cursor_index) << ' '
            << stepped.handler_address << ' '
            << (closed ? static_cast<unsigned>(ram.bytes[kMenuAnimCounterAddress - kWorkRamBaseAddress]) : 0U) << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 7 && std::string_view(argv[1]) == "menuclip") {
        std::uint32_t col = 0U, row = 0U, w = 0U, h = 0U, vram = 0U;
        if (!parse_hex(argv[2], 0xFFULL, col) || !parse_hex(argv[3], 0xFFULL, row) ||
            !parse_hex(argv[4], 0xFFULL, w) || !parse_hex(argv[5], 0xFFULL, h) ||
            !parse_hex(argv[6], 0xFFFFULL, vram)) {
            return EXIT_FAILURE;
        }
        CartridgeRam ram{};
        constexpr std::uint32_t kUpperWin = kMenuStackBaseAddress - kMenuWindowByteSize;
        constexpr std::uint32_t kLowerWin = kMenuStackBaseAddress - 2U * kMenuWindowByteSize;
        write32(ram, kMenuTopWindowPtrAddress, kUpperWin);
        write32(ram, kMenuActiveWindowPtrAddress, kLowerWin);
        write32(ram, kMenuCharDrawCallbackAddress, kMenuDefaultCharDrawCallback);
        const std::size_t off = static_cast<std::size_t>(kUpperWin - kWorkRamBaseAddress);
        ram.bytes[off + 6U] = static_cast<std::uint8_t>(col);
        ram.bytes[off + 7U] = static_cast<std::uint8_t>(row);
        ram.bytes[off + 8U] = static_cast<std::uint8_t>(w);
        ram.bytes[off + 9U] = static_cast<std::uint8_t>(h);
        const auto guard = plan_menu_clip_fix_vram_write_guard_in_work_ram(ram, static_cast<std::uint16_t>(vram));
        std::cout << std::hex << (guard.occluded_skip ? 1U : 0U) << ' ' << guard.callback_address << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 6 && std::string_view(argv[1]) == "lspclayer") {
        std::uint32_t layer = 0U, start_s = 0U, end_s = 0U, rev_flag = 0U;
        if (!parse_hex(argv[2], 1ULL, layer) || !parse_hex(argv[3], 0xFFFFULL, start_s) ||
            !parse_hex(argv[4], 0xFFFFULL, end_s) || !parse_hex(argv[5], 0xFFULL, rev_flag)) {
            return EXIT_FAILURE;
        }
        CartridgeRam ram{};
        reset_lspc_sprite_buffers_in_work_ram(ram);
        ram.bytes[kLspcSpriteReverseOrderFlagAddress - kWorkRamBaseAddress] = static_cast<std::uint8_t>(rev_flag);
        set_lspc_sprite_layer_range_in_work_ram(
            ram, static_cast<std::uint16_t>(layer), static_cast<std::uint16_t>(start_s), static_cast<std::uint16_t>(end_s));
        const std::uint32_t base = (layer == 0U) ? kLspcSpriteLayer0DescAddress : kLspcSpriteLayer1DescAddress;
        std::cout << std::hex << read16(ram, base) << ' ' << read16(ram, base + 2U) << ' '
            << read16(ram, base + 8U) << '\n';
        return EXIT_SUCCESS;
    }
    return -1;
}

static int handle_menu_tick_and_sort_probes(int argc, char** argv) {
    using namespace mslug2::recomp;
    const auto parse_hex = [](const char* s, std::uint64_t limit, std::uint32_t& out) -> bool {
        char* end = nullptr;
        const auto val = std::strtoull(s, &end, 16);
        if (*s == '\0' || *end != '\0' || val > limit) {
            return false;
        }
        out = static_cast<std::uint32_t>(val);
        return true;
    };
    const auto read32 = [](const CartridgeRam& ram, std::uint32_t addr) -> std::uint32_t {
        const std::size_t off = static_cast<std::size_t>(addr - kWorkRamBaseAddress);
        return (static_cast<std::uint32_t>(ram.bytes[off]) << 24U) |
               (static_cast<std::uint32_t>(ram.bytes[off + 1U]) << 16U) |
               (static_cast<std::uint32_t>(ram.bytes[off + 2U]) << 8U) |
               static_cast<std::uint32_t>(ram.bytes[off + 3U]);
    };
    const auto write32 = [](CartridgeRam& ram, std::uint32_t addr, std::uint32_t val) {
        const std::size_t off = static_cast<std::size_t>(addr - kWorkRamBaseAddress);
        ram.bytes[off] = static_cast<std::uint8_t>(val >> 24U);
        ram.bytes[off + 1U] = static_cast<std::uint8_t>(val >> 16U);
        ram.bytes[off + 2U] = static_cast<std::uint8_t>(val >> 8U);
        ram.bytes[off + 3U] = static_cast<std::uint8_t>(val);
    };

    if (argc == 5 && std::string_view(argv[1]) == "menutick") {
        std::uint32_t tbl_addr = 0U, p1_edge = 0U;
        if (!parse_hex(argv[3], 0xFFFFFULL, tbl_addr) || !parse_hex(argv[4], 0xFFULL, p1_edge)) {
            return EXIT_FAILURE;
        }
        std::ifstream p1_file{argv[2], std::ios::binary};
        std::vector<std::uint8_t> p1_rom(1048576U);
        if (!p1_file.read(reinterpret_cast<char*>(p1_rom.data()), static_cast<std::streamsize>(p1_rom.size()))) {
            return EXIT_FAILURE;
        }
        CartridgeRam ram{};
        const auto pushed = reset_and_push_menu_window_in_work_ram(ram, p1_rom, tbl_addr, 6U, 6U);
        if (!pushed.pushed) return EXIT_FAILURE;
        unsigned open_frames = 0U;
        MenuFrameTickResult open_last{};
        while (open_frames < 32U) {
            open_last = tick_menu_frame_in_work_ram(ram, p1_rom);
            ++open_frames;
            if (open_last.full_open_redraw_planned) {
                break;
            }
        }
        const std::uint8_t init_cursor = ram.bytes[static_cast<std::size_t>(pushed.window_address - kWorkRamBaseAddress) + 5U];
        ram.bytes[static_cast<std::size_t>(kMenuP1InputEdgeAddress - kWorkRamBaseAddress)] = static_cast<std::uint8_t>(p1_edge);
        const auto step_tick = tick_menu_frame_in_work_ram(ram, p1_rom);
        const std::uint8_t after_cursor = ram.bytes[static_cast<std::size_t>(pushed.window_address - kWorkRamBaseAddress) + 5U];
        std::cout << std::hex
            << open_frames << ' '
            << static_cast<unsigned>(init_cursor) << ' '
            << open_last.item_event_handler << ' '
            << static_cast<unsigned>(after_cursor) << ' '
            << (step_tick.item_event_dispatched ? 1U : 0U) << ' '
            << step_tick.item_event_d0 << ' '
            << step_tick.item_event_handler << ' '
            << step_tick.cursor_draw.vram_d0 << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 5 && std::string_view(argv[1]) == "fadelut") {
        std::uint32_t level = 0U, channel = 0U;
        if (!parse_hex(argv[3], 0xFFULL, level) || !parse_hex(argv[4], 0xFFULL, channel)) {
            return EXIT_FAILURE;
        }
        std::ifstream p1_file{argv[2], std::ios::binary};
        std::vector<std::uint8_t> p1_rom(kLspcPaletteFadeRampLutOffset + kLspcPaletteFadeRampLutSize);
        if (!p1_file.read(reinterpret_cast<char*>(p1_rom.data()), static_cast<std::streamsize>(p1_rom.size()))) {
            return EXIT_FAILURE;
        }
        const auto val = lookup_lspc_palette_fade_ramp_lut(
            p1_rom, static_cast<std::uint8_t>(level), static_cast<std::uint8_t>(channel));
        if (!val) return EXIT_FAILURE;
        std::cout << std::hex << static_cast<unsigned>(*val) << '\n';
        return EXIT_SUCCESS;
    }
    if (argc >= 3 && std::string_view(argv[1]) == "quicksortu32") {
        std::uint32_t n = 0U;
        if (!parse_hex(argv[2], 64ULL, n) || argc != static_cast<int>(3U + n)) {
            return EXIT_FAILURE;
        }
        CartridgeRam ram{};
        constexpr std::uint32_t kStart = 0x00104000U;
        for (std::uint32_t i = 0U; i < n; ++i) {
            std::uint32_t v = 0U;
            if (!parse_hex(argv[3U + i], 0xFFFFFFFFULL, v)) return EXIT_FAILURE;
            write32(ram, kStart + i * 4U, v);
        }
        if (!sort_u32_range_quicksort_in_work_ram(ram, kStart, kStart + n * 4U)) {
            return EXIT_FAILURE;
        }
        for (std::uint32_t i = 0U; i < n; ++i) {
            if (i > 0U) std::cout << ' ';
            std::cout << std::hex << read32(ram, kStart + i * 4U);
        }
        std::cout << '\n';
        return EXIT_SUCCESS;
    }
    return -1;
}

static int handle_fix_and_menu_draw_probes(int argc, char** argv) {
    using namespace mslug2::recomp;
    const auto parse_hex = [](const char* s, std::uint64_t limit, std::uint32_t& out) -> bool {
        char* end = nullptr;
        const auto val = std::strtoull(s, &end, 16);
        if (*s == '\0' || *end != '\0' || val > limit) {
            return false;
        }
        out = static_cast<std::uint32_t>(val);
        return true;
    };

    if (argc == 6 && std::string_view(argv[1]) == "fixblock") {
        std::uint32_t vram = 0U, tile = 0U, w = 0U, h = 0U;
        if (!parse_hex(argv[2], 0xFFFFULL, vram) || !parse_hex(argv[3], 0xFFFFULL, tile) ||
            !parse_hex(argv[4], 0xFFFFULL, w) || !parse_hex(argv[5], 0xFFFFULL, h)) {
            return EXIT_FAILURE;
        }
        const auto plan = plan_fix_draw_tile_block(
            static_cast<std::uint16_t>(vram), static_cast<std::uint16_t>(tile),
            static_cast<std::uint16_t>(w), static_cast<std::uint16_t>(h));
        const std::uint16_t fv = plan.writes.empty() ? 0U : plan.writes.front().vram_address;
        const std::uint16_t ft = plan.writes.empty() ? 0U : plan.writes.front().tile_word;
        const std::uint16_t lv = plan.writes.empty() ? 0U : plan.writes.back().vram_address;
        const std::uint16_t lt = plan.writes.empty() ? 0U : plan.writes.back().tile_word;
        std::cout << std::hex << (plan.trapped ? 1U : 0U) << ' ' << plan.writes.size() << ' '
            << fv << ' ' << ft << ' ' << lv << ' ' << lt << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 8 && std::string_view(argv[1]) == "fixhex") {
        std::uint32_t mode = 0U, val16 = 0U, vram = 0U, attr = 0U, digits = 0U;
        if (!parse_hex(argv[3], 1ULL, mode) || !parse_hex(argv[4], 0xFFFFULL, val16) ||
            !parse_hex(argv[5], 0xFFFFULL, vram) || !parse_hex(argv[6], 0xFFFFULL, attr) ||
            !parse_hex(argv[7], 0xFFFFULL, digits)) {
            return EXIT_FAILURE;
        }
        std::ifstream p1_file{argv[2], std::ios::binary};
        std::vector<std::uint8_t> p1_rom(kFixHexDigitsAsciiTableOffset + kFixHexDigitsAsciiTableSize);
        if (!p1_file.read(reinterpret_cast<char*>(p1_rom.data()), static_cast<std::streamsize>(p1_rom.size()))) {
            return EXIT_FAILURE;
        }
        const std::array<std::uint8_t, 2> src{
            static_cast<std::uint8_t>(val16 >> 8U),
            static_cast<std::uint8_t>(val16),
        };
        const auto plan = (mode == 0U)
            ? plan_fix_draw_hex_digits_space_padded_default(
                p1_rom, src, static_cast<std::uint16_t>(vram), static_cast<std::uint16_t>(attr), 0U, static_cast<std::uint16_t>(digits))
            : plan_fix_draw_hex_digits_compact_default(
                p1_rom, src, static_cast<std::uint16_t>(vram), static_cast<std::uint16_t>(attr), static_cast<std::uint16_t>(digits));
        if (!plan) return EXIT_FAILURE;
        std::cout << '"' << plan->text << "\" " << std::hex << plan->writes.size() << ' ' << plan->next_vram_d0 << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 6 && std::string_view(argv[1]) == "menudraw") {
        std::uint32_t tbl_addr = 0U, col = 0U, row = 0U;
        if (!parse_hex(argv[3], 0xFFFFFULL, tbl_addr) ||
            !parse_hex(argv[4], 0xFFULL, col) ||
            !parse_hex(argv[5], 0xFFULL, row)) {
            return EXIT_FAILURE;
        }
        std::ifstream p1_file{argv[2], std::ios::binary};
        std::vector<std::uint8_t> p1_rom(1048576U);
        if (!p1_file.read(reinterpret_cast<char*>(p1_rom.data()), static_cast<std::streamsize>(p1_rom.size()))) {
            return EXIT_FAILURE;
        }
        CartridgeRam ram{};
        const auto pushed = reset_and_push_menu_window_in_work_ram(
            ram, p1_rom, tbl_addr, static_cast<std::uint8_t>(col), static_cast<std::uint8_t>(row));
        if (!pushed.pushed) return EXIT_FAILURE;
        const auto border = plan_menu_draw_window_border_in_work_ram(ram);
        const auto items = plan_menu_draw_window_items_in_work_ram(ram, p1_rom);
        if (!border.valid || !items.valid) return EXIT_FAILURE;
        std::cout << std::hex << border.writes.size() << ' '
            << (items.title_draw.has_value() ? 1U : 0U) << ' '
            << (items.title_draw.has_value() ? items.title_draw->vram_d0 : 0U) << ' '
            << items.item_draws.size() << ' ' << items.item_events.size() << '\n';
        return EXIT_SUCCESS;
    }
    return -1;
}

static int handle_fix_string_and_printf_probes(int argc, char** argv) {
    using namespace mslug2::recomp;
    const auto parse_hex = [](const char* s, std::uint64_t limit, std::uint32_t& out) -> bool {
        char* end = nullptr;
        const auto val = std::strtoull(s, &end, 16);
        if (*s == '\0' || *end != '\0' || val > limit) {
            return false;
        }
        out = static_cast<std::uint32_t>(val);
        return true;
    };
    const auto write32 = [](CartridgeRam& ram, std::uint32_t addr, std::uint32_t val) {
        const std::size_t off = static_cast<std::size_t>(addr - kWorkRamBaseAddress);
        ram.bytes[off] = static_cast<std::uint8_t>(val >> 24U);
        ram.bytes[off + 1U] = static_cast<std::uint8_t>(val >> 16U);
        ram.bytes[off + 2U] = static_cast<std::uint8_t>(val >> 8U);
        ram.bytes[off + 3U] = static_cast<std::uint8_t>(val);
    };

    if (argc == 6 && std::string_view(argv[1]) == "fixdec") {
        std::uint32_t mode = 0U, val16 = 0U, digits = 0U;
        if (!parse_hex(argv[3], 1ULL, mode) || !parse_hex(argv[4], 0xFFFFULL, val16) ||
            !parse_hex(argv[5], 0xFFFFULL, digits)) {
            return EXIT_FAILURE;
        }
        std::ifstream p1_file{argv[2], std::ios::binary};
        std::vector<std::uint8_t> p1_rom(kFixPrintfHexDigitsTableOffset + kFixPrintfHexDigitsTableSize);
        if (!p1_file.read(reinterpret_cast<char*>(p1_rom.data()), static_cast<std::streamsize>(p1_rom.size()))) {
            return EXIT_FAILURE;
        }
        const auto plan = (mode == 0U)
            ? plan_fix_draw_u16_dec_space_padded(p1_rom, static_cast<std::uint16_t>(val16), 0x7040U, 0x0003U, 0U, static_cast<std::uint16_t>(digits))
            : plan_fix_draw_u16_dec_compact(p1_rom, static_cast<std::uint16_t>(val16), 0x7040U, 0x0003U, 0U, static_cast<std::uint16_t>(digits));
        if (!plan) return EXIT_FAILURE;
        std::cout << '"' << plan->text << "\" " << std::hex << plan->writes.size() << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 6 && std::string_view(argv[1]) == "fixesc") {
        std::uint32_t str_addr = 0U, vram = 0U, attr = 0U;
        if (!parse_hex(argv[3], 0xFFFFFULL, str_addr) ||
            !parse_hex(argv[4], 0xFFFFULL, vram) ||
            !parse_hex(argv[5], 0xFFFFULL, attr)) {
            return EXIT_FAILURE;
        }
        std::ifstream p1_file{argv[2], std::ios::binary};
        std::vector<std::uint8_t> p1_rom(1048576U);
        if (!p1_file.read(reinterpret_cast<char*>(p1_rom.data()), static_cast<std::streamsize>(p1_rom.size()))) {
            return EXIT_FAILURE;
        }
        const auto slen = compute_fix_escaped_strlen(p1_rom, static_cast<std::size_t>(str_addr));
        const auto plan = plan_fix_draw_escaped_string_default(
            p1_rom, static_cast<std::size_t>(str_addr), static_cast<std::uint16_t>(vram), static_cast<std::uint16_t>(attr));
        if (!slen || !plan.valid) return EXIT_FAILURE;
        std::cout << std::hex << *slen << " \"" << plan.text << "\" "
            << plan.next_vram_d0 << ' ' << plan.final_attr_d1 << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 5 && std::string_view(argv[1]) == "fixprintf") {
        std::uint32_t st = 0U, ar = 0U;
        if (!parse_hex(argv[3], 0xFFULL, st) || !parse_hex(argv[4], 0xFFULL, ar)) {
            return EXIT_FAILURE;
        }
        std::ifstream p1_file{argv[2], std::ios::binary};
        std::vector<std::uint8_t> p1_rom(kFixPrintfHexDigitsTableOffset + kFixPrintfHexDigitsTableSize);
        if (!p1_file.read(reinterpret_cast<char*>(p1_rom.data()), static_cast<std::streamsize>(p1_rom.size()))) {
            return EXIT_FAILURE;
        }
        CartridgeRam ram{};
        constexpr std::uint32_t kFmt = 0x00104000U;
        constexpr std::uint32_t kArg0 = 0x00104040U;
        constexpr std::uint32_t kArg1 = 0x00104050U;
        constexpr std::uint32_t kArg2 = 0x00104060U;
        constexpr std::uint32_t kArgs = 0x00104100U;
        const char* fmt = "%02x:%2x %3s";
        for (std::size_t i = 0U; fmt[i] != '\0'; ++i) ram.bytes[0x4000U + i] = static_cast<std::uint8_t>(fmt[i]);
        ram.bytes[0x4040U] = static_cast<std::uint8_t>(st);
        ram.bytes[0x4050U] = static_cast<std::uint8_t>(ar);
        ram.bytes[0x4060U] = 'P'; ram.bytes[0x4061U] = '1'; ram.bytes[0x4062U] = 0U;
        write32(ram, kArgs + 0U, kArg0);
        write32(ram, kArgs + 4U, kArg1);
        write32(ram, kArgs + 8U, kArg2);
        const auto plan = run_fix_printf_default_in_work_ram(
            ram, p1_rom, 0x7040U, 0x0103U, kFmt, 0x00078BD2U, kArgs);
        if (!plan.valid || plan.trapped) return EXIT_FAILURE;
        std::cout << '"' << plan.text << "\" " << std::hex << plan.writes.size() << ' ' << plan.next_vram_d0 << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 3 && std::string_view(argv[1]) == "fixinitpals") {
        std::ifstream p1_file{argv[2], std::ios::binary};
        std::vector<std::uint8_t> p1_rom(kFixStaticPaletteTableOffset + kFixStaticPaletteTableSize);
        if (!p1_file.read(reinterpret_cast<char*>(p1_rom.data()), static_cast<std::streamsize>(p1_rom.size()))) {
            return EXIT_FAILURE;
        }
        auto ram = std::make_unique<CartridgeRam>();
        const auto res = init_fix_static_palettes_in_work_ram(*ram, p1_rom);
        if (!res.valid) return EXIT_FAILURE;
        std::cout << std::hex << res.entries_loaded << ' '
                  << static_cast<unsigned>(res.tint_slot15.dirty_set) << ' '
                  << res.tint_slot15.rom_address << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 7 && std::string_view(argv[1]) == "fixextchar") {
        std::uint32_t vram = 0U, pal = 0U, c0 = 0U, c1 = 0U;
        if (!parse_hex(argv[3], 0xFFFFU, vram) || !parse_hex(argv[4], 0xFFFFU, pal) ||
            !parse_hex(argv[5], 0xFFU, c0) || !parse_hex(argv[6], 0xFFU, c1)) {
            return EXIT_FAILURE;
        }
        std::ifstream p1_file{argv[2], std::ios::binary};
        std::vector<std::uint8_t> p1_rom(0x079E10U);
        if (!p1_file.read(reinterpret_cast<char*>(p1_rom.data()), static_cast<std::streamsize>(p1_rom.size()))) {
            return EXIT_FAILURE;
        }
        const std::array<std::uint8_t, 2> tail{static_cast<std::uint8_t>(c1), 0U};
        const auto ext = plan_fix_draw_extended_char(
            p1_rom, static_cast<std::uint16_t>(vram), static_cast<std::uint16_t>(pal),
            static_cast<std::uint8_t>(c0), tail);
        if (!ext.valid) return EXIT_FAILURE;
        std::cout << std::hex << static_cast<unsigned>(ext.resolved_char) << ' '
                  << ext.writes.size() << ' '
                  << (ext.writes.empty() ? 0U : ext.writes[0].tile_word) << ' '
                  << ext.next_vram_d0 << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 5 && std::string_view(argv[1]) == "demoreplay") {
        std::uint32_t demo_idx = 0U, frames = 0U;
        char* end_idx = nullptr;
        char* end_frames = nullptr;
        const auto v_idx = std::strtoul(argv[3], &end_idx, 10);
        const auto v_frames = std::strtoul(argv[4], &end_frames, 10);
        if (*argv[3] == '\0' || *end_idx != '\0' || v_idx > 2UL ||
            *argv[4] == '\0' || *end_frames != '\0' || v_frames > 100000UL) {
            return EXIT_FAILURE;
        }
        demo_idx = static_cast<std::uint32_t>(v_idx);
        frames = static_cast<std::uint32_t>(v_frames);
        std::ifstream p1_file{argv[2], std::ios::binary};
        std::vector<std::uint8_t> p1_rom(kInputDemoStreamPointerTableOffset + kInputDemoStreamPointerTableSize);
        if (!p1_file.read(reinterpret_cast<char*>(p1_rom.data()), static_cast<std::streamsize>(p1_rom.size()))) {
            return EXIT_FAILURE;
        }
        auto ram = std::make_unique<CartridgeRam>();
        if (!init_input_system_in_work_ram(*ram, p1_rom) ||
            !init_input_demo_in_work_ram(*ram, p1_rom, static_cast<std::uint16_t>(demo_idx))) {
            return EXIT_FAILURE;
        }
        const auto read16_ram = [&](std::uint32_t addr) -> std::uint16_t {
            const std::size_t at = static_cast<std::size_t>(addr - kWorkRamBaseAddress);
            return static_cast<std::uint16_t>((static_cast<std::uint16_t>(ram->bytes[at]) << 8U) |
                                              ram->bytes[at + 1U]);
        };
        std::uint16_t prev_held = 0U;
        std::uint32_t changes = 0U;
        const HardwareInputPorts idle{};
        for (std::uint32_t f = 0U; f < frames; ++f) {
            if (!poll_inputs_frame_in_work_ram(*ram, p1_rom, idle)) {
                return EXIT_FAILURE;
            }
            const std::uint16_t held = read16_ram(kInputDemoHeldWordAddress);
            if (held != prev_held) {
                ++changes;
                prev_held = held;
            }
        }
        const unsigned mode = ram->bytes[static_cast<std::size_t>(kInputDemoModeAddress - kWorkRamBaseAddress)];
        const std::uint16_t stream_off = read16_ram(kInputDemoStreamOffsetAddress);
        std::cout << std::dec << mode << ' ' << changes << ' '
                  << std::hex << prev_held << ' ' << stream_off << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 6 && std::string_view(argv[1]) == "fixfillrect") {
        std::uint32_t vram = 0U, tile = 0U;
        char* end_w = nullptr;
        char* end_h = nullptr;
        const auto w = std::strtoul(argv[4], &end_w, 10);
        const auto h = std::strtoul(argv[5], &end_h, 10);
        if (!parse_hex(argv[2], 0xFFFFU, vram) || !parse_hex(argv[3], 0xFFFFU, tile) ||
            *argv[4] == '\0' || *end_w != '\0' || w > 65535UL ||
            *argv[5] == '\0' || *end_h != '\0' || h > 65535UL) {
            return EXIT_FAILURE;
        }
        const auto plan = plan_fix_fill_rect(
            static_cast<std::uint16_t>(vram),
            static_cast<std::uint16_t>(tile),
            static_cast<std::uint16_t>(w),
            static_cast<std::uint16_t>(h));
        std::cout << std::dec << static_cast<unsigned>(plan.trapped) << ' '
                  << plan.writes.size() << ' '
                  << std::hex << plan.next_vram_d0 << ' '
                  << std::dec << static_cast<unsigned>(plan.wrote_tail_8200) << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 6 && std::string_view(argv[1]) == "aesmenu") {
        auto parse_dec_u8 = [](const char* s, std::uint8_t limit, std::uint8_t& out) -> bool {
            char* end = nullptr;
            const auto v = std::strtoul(s, &end, 10);
            if (*s == '\0' || *end != '\0' || v > limit) return false;
            out = static_cast<std::uint8_t>(v);
            return true;
        };
        std::uint8_t init_players = 0U, init_diff = 0U, init_lang = 0U;
        if (!parse_dec_u8(argv[3], 5U, init_players) ||
            !parse_dec_u8(argv[4], 7U, init_diff) ||
            !parse_dec_u8(argv[5], 3U, init_lang)) {
            return EXIT_FAILURE;
        }
        std::ifstream p1_file{argv[2], std::ios::binary};
        std::vector<std::uint8_t> p1_rom(kAesOptionLanguagePtrTableOffset + 0x200U);
        if (!p1_file.read(reinterpret_cast<char*>(p1_rom.data()), static_cast<std::streamsize>(p1_rom.size()))) {
            return EXIT_FAILURE;
        }
        auto ram = std::make_unique<CartridgeRam>();
        constexpr std::uint32_t kMenuActorAddr = 0x00104000U;
        ram->bytes[static_cast<std::size_t>(kSoftDipPlayersAddress - kWorkRamBaseAddress)] = init_players;
        ram->bytes[static_cast<std::size_t>(kSoftDipDifficultyAddress - kWorkRamBaseAddress)] = init_diff;
        ram->bytes[static_cast<std::size_t>(kSoftDipLanguageAddress - kWorkRamBaseAddress)] = init_lang;
        const auto init_res = init_aes_main_menu_actor_in_work_ram(*ram, p1_rom, kMenuActorAddr);
        const auto opt_res = handle_aes_main_menu_option_in_work_ram(*ram, p1_rom, 3U);
        if (!init_res.valid || !opt_res.valid || !opt_res.pushed_menu) {
            return EXIT_FAILURE;
        }
        if (!set_menu_cursor_index_in_work_ram(*ram, p1_rom, 2U).valid) return EXIT_FAILURE;
        const auto p_res = handle_aes_option_players_in_work_ram(*ram, p1_rom, 2U);
        if (!set_menu_cursor_index_in_work_ram(*ram, p1_rom, 3U).valid) return EXIT_FAILURE;
        const auto d_res = handle_aes_option_difficulty_in_work_ram(*ram, p1_rom, 2U);
        if (!set_menu_cursor_index_in_work_ram(*ram, p1_rom, 4U).valid) return EXIT_FAILURE;
        const auto l_res = handle_aes_option_language_in_work_ram(*ram, p1_rom, 2U);
        if (!p_res.valid || !d_res.valid || !l_res.valid) {
            return EXIT_FAILURE;
        }
        std::cout << std::dec << static_cast<unsigned>(init_res.root_menu.item_count) << ' '
                  << static_cast<unsigned>(opt_res.push_result.item_count) << ' '
                  << static_cast<unsigned>(p_res.updated_value) << ' '
                  << static_cast<unsigned>(d_res.updated_value) << " \"" << d_res.drawn_text << "\" "
                  << static_cast<unsigned>(l_res.updated_value) << " \"" << l_res.drawn_text << "\"\n";
        return EXIT_SUCCESS;
    }
    if (argc == 4 && std::string_view(argv[1]) == "cardcheck") {
        char* end_u = nullptr;
        const auto unlocked = std::strtoul(argv[3], &end_u, 10);
        if (*argv[3] == '\0' || *end_u != '\0' || unlocked > 255UL) {
            return EXIT_FAILURE;
        }
        std::ifstream p1_file{argv[2], std::ios::binary};
        std::vector<std::uint8_t> p1_rom(kAesCardSaveHeaderStringOffset + kAesCardSaveHeaderStringSize);
        if (!p1_file.read(reinterpret_cast<char*>(p1_rom.data()), static_cast<std::streamsize>(p1_rom.size()))) {
            return EXIT_FAILURE;
        }
        auto ram = std::make_unique<CartridgeRam>();
        constexpr std::uint32_t kParentActor = 0x00104000U;
        constexpr std::uint32_t kChildActor = 0x00104200U;
        write32(*ram, kChildActor + 0x0CU, kParentActor);
        write32(*ram, kChildActor + 0x6CU, kAesCardLoadMenuDescAddress);
        ram->bytes[kChildActor - kWorkRamBaseAddress + 0x70U] = 0U;
        ram->bytes[kChildActor - kWorkRamBaseAddress + 0x71U] = 4U;
        ram->bytes[kChildActor - kWorkRamBaseAddress + 0x72U] = 0U;
        ram->bytes[kChildActor - kWorkRamBaseAddress + 0x73U] = 4U;
        const auto chk = init_aes_card_default_save_buffer_in_work_ram(*ram, p1_rom);
        const auto sub_init = init_aes_card_sub_actor_in_work_ram(*ram, p1_rom, kChildActor);
        if (!chk || !sub_init.valid) return EXIT_FAILURE;
        if (!set_menu_cursor_index_in_work_ram(*ram, p1_rom, 2U).valid) return EXIT_FAILURE;
        const auto load_res = handle_aes_card_load_yes_in_work_ram(*ram, p1_rom, kChildActor, 3U, std::uint8_t{0U});
        if (!load_res.valid) return EXIT_FAILURE;
        ram->bytes[kAesCardUnlockedStageAddress - kWorkRamBaseAddress] = static_cast<std::uint8_t>(unlocked);
        const auto trig_res = handle_aes_stage_select_trigger_or_no_in_work_ram(*ram, p1_rom, kChildActor, 3U);
        if (!trig_res.valid) return EXIT_FAILURE;
        unsigned cursor_idx = 0U;
        if (trig_res.pushed_menu) {
            const auto stg_init = handle_aes_stage_select_item_in_work_ram(*ram, p1_rom, kChildActor, 6U);
            if (!stg_init.valid) return EXIT_FAILURE;
            const std::size_t top_at = static_cast<std::size_t>(kMenuTopWindowPtrAddress - kWorkRamBaseAddress);
            const std::uint32_t top_win = (static_cast<std::uint32_t>(ram->bytes[top_at]) << 24U) |
                                          (static_cast<std::uint32_t>(ram->bytes[top_at + 1U]) << 16U) |
                                          (static_cast<std::uint32_t>(ram->bytes[top_at + 2U]) << 8U) |
                                          ram->bytes[top_at + 3U];
            cursor_idx = ram->bytes[static_cast<std::size_t>(top_win - kWorkRamBaseAddress) + 5U];
        }
        std::cout << std::hex << *chk << ' '
                  << std::dec << static_cast<unsigned>(load_res.checksum_matched) << ' '
                  << static_cast<unsigned>(trig_res.pushed_menu) << ' '
                  << cursor_idx << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 5 && std::string_view(argv[1]) == "cardstats") {
        const auto parse_dec_u16 = [](const char* s, std::uint16_t& out) -> bool {
            char* end = nullptr;
            const auto v = std::strtoul(s, &end, 10);
            if (*s == '\0' || *end != '\0' || v > 0xFFFFUL) return false;
            out = static_cast<std::uint16_t>(v);
            return true;
        };
        std::uint16_t p1_inc = 0U, p2_inc = 0U, stage_word = 0U;
        if (!parse_dec_u16(argv[2], p1_inc) ||
            !parse_dec_u16(argv[3], p2_inc) ||
            !parse_dec_u16(argv[4], stage_word)) {
            return EXIT_FAILURE;
        }
        auto ram = std::make_unique<CartridgeRam>();
        for (std::uint16_t i = 0U; i < p1_inc; ++i) {
            increment_aes_card_player_stage_counter_in_work_ram(*ram, 0U);
        }
        for (std::uint16_t i = 0U; i < p2_inc; ++i) {
            increment_aes_card_player_stage_counter_in_work_ram(*ram, 1U);
        }
        const auto w16 = [&](std::uint32_t addr, std::uint16_t val) {
            const std::size_t off = static_cast<std::size_t>(addr - kWorkRamBaseAddress);
            ram->bytes[off] = static_cast<std::uint8_t>(val >> 8U);
            ram->bytes[off + 1U] = static_cast<std::uint8_t>(val);
        };
        w16(kAesCardCurrentStageWordAddress, stage_word);
        w16(kAesCardPlayer1AltIncrementAddress, 5U);
        w16(kAesCardPlayer2AltIncrementAddress, 9U);
        commit_aes_card_stage_clear_stats_in_work_ram(*ram);
        const auto p1 = read_aes_card_player_stats_in_work_ram(*ram, 0U);
        const auto p2 = read_aes_card_player_stats_in_work_ram(*ram, 1U);
        std::cout << std::hex
                  << static_cast<unsigned>(ram->bytes[kAesCardUnlockedStageByteAddress - kWorkRamBaseAddress]) << ' '
                  << p1.stage_sum_d1 << ' ' << p1.alt_sum_d2 << ' '
                  << p2.stage_sum_d1 << ' ' << p2.alt_sum_d2 << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 5 && std::string_view(argv[1]) == "mvscaution") {
        char* end_m = nullptr;
        char* end_c = nullptr;
        const auto mvs_flag = std::strtoul(argv[3], &end_m, 10);
        const auto country = std::strtoul(argv[4], &end_c, 10);
        if (*argv[3] == '\0' || *end_m != '\0' || mvs_flag > 255UL ||
            *argv[4] == '\0' || *end_c != '\0' || country > 255UL) {
            return EXIT_FAILURE;
        }
        std::ifstream p1_file{argv[2], std::ios::binary};
        std::vector<std::uint8_t> p1_rom(kMvsCautionFixBlockTableOffset + kMvsCautionFixBlockTableSize);
        if (!p1_file.read(reinterpret_cast<char*>(p1_rom.data()), static_cast<std::streamsize>(p1_rom.size()))) {
            return EXIT_FAILURE;
        }
        auto ram = std::make_unique<CartridgeRam>();
        constexpr std::uint32_t kParentActor = 0x00104000U;
        constexpr std::uint32_t kFreeActor = 0x00104200U;
        ram->bytes[0x5AD0U] = 0U;
        ram->bytes[0x5AD1U] = 8U;
        write32(*ram, 0x00105ACCU, kFreeActor);
        write32(*ram, kParentActor + 0x08U, kParentActor);
        write32(*ram, kFreeActor + 0x08U, 0x00104400U);
        ram->bytes[kBiosMvsFlagAddress - kWorkRamBaseAddress] = static_cast<std::uint8_t>(mvs_flag);
        ram->bytes[kBiosCountryCodeAddress - kWorkRamBaseAddress] = static_cast<std::uint8_t>(country);
        const auto gate = gate_mvs_caution_scene_in_work_ram(*ram, kParentActor);
        if (!gate.valid) return EXIT_FAILURE;
        std::uint16_t pal_entries = 0U;
        std::size_t border_count = 0U;
        std::size_t text_count = 0U;
        std::uint16_t timer_6c = 0U;
        std::uint32_t next_handler = 0U;
        if (gate.spawned) {
            const auto init_res = init_mvs_caution_actor_in_work_ram(*ram, p1_rom, gate.spawned_child_address);
            if (!init_res.valid) return EXIT_FAILURE;
            const auto draw_res = draw_and_fade_in_mvs_caution_actor_in_work_ram(
                *ram, p1_rom, gate.spawned_child_address);
            if (!draw_res.valid) return EXIT_FAILURE;
            pal_entries = init_res.loaded_palette_entries;
            border_count = draw_res.border_fills.size();
            text_count = draw_res.text_blocks.size();
            timer_6c = draw_res.timer_6c;
            next_handler = draw_res.next_handler;
        }
        std::cout << std::hex
                  << (gate.spawned ? 1U : 0U) << ' '
                  << static_cast<unsigned>(gate.actor_flag_5e) << ' '
                  << pal_entries << ' '
                  << border_count << ' '
                  << text_count << ' '
                  << timer_6c << ' '
                  << next_handler << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 5 && std::string_view(argv[1]) == "laddercross") {
        const auto parse_i32_dec = [](const char* s, std::int32_t& out) -> bool {
            char* end = nullptr;
            const long v = std::strtol(s, &end, 10);
            if (*s == '\0' || *end != '\0' || v < -32768L || v > 32767L) return false;
            out = static_cast<std::int32_t>(v);
            return true;
        };
        std::int32_t x_px = 0, y_px = 0, dx_px = 0;
        if (!parse_i32_dec(argv[2], x_px) ||
            !parse_i32_dec(argv[3], y_px) ||
            !parse_i32_dec(argv[4], dx_px)) {
            return EXIT_FAILURE;
        }
        auto ram = std::make_unique<CartridgeRam>();
        clear_all_ladder_tables_in_work_ram(*ram);
        constexpr std::uint32_t kLadderActor = 0x00104000U;
        constexpr std::uint32_t kClimberActor = 0x00104200U;
        ram->bytes[kLadderFrameParityAddress - kWorkRamBaseAddress] = 0U; // read=buffer0, write=buffer1
        write32(*ram, kLadderActor + 0x28U, 100U << 16U);
        write32(*ram, kLadderActor + 0x2CU, 40U << 16U);
        const auto app = append_ladder_table_entry_in_work_ram(
            *ram, kLadderBuffer0Address, kLadderActor, 64U, 7U);
        if (!app.valid || !app.appended) return EXIT_FAILURE;
        write32(*ram, kClimberActor + 0x28U, static_cast<std::uint32_t>(x_px) << 16U);
        write32(*ram, kClimberActor + 0x2CU, static_cast<std::uint32_t>(y_px) << 16U);
        write32(*ram, kClimberActor + 0x30U, static_cast<std::uint32_t>(dx_px) << 16U);
        const auto cross = check_actor_ladder_crossing_in_work_ram(*ram, kClimberActor);
        const auto near = check_actor_ladder_nearest_in_work_ram(*ram, kClimberActor);
        if (!cross.valid || !near.valid) return EXIT_FAILURE;
        std::cout << std::hex
                  << (cross.matched ? 1U : 0U) << ' '
                  << static_cast<unsigned>(cross.id_or_neg_d0) << ' '
                  << static_cast<unsigned>(cross.half_d1) << ' '
                  << (near.matched ? 1U : 0U) << ' '
                  << static_cast<unsigned>(near.id_or_neg_d0) << ' '
                  << static_cast<unsigned>(near.half_d1) << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 6 && std::string_view(argv[1]) == "vehiclepitch") {
        const auto parse_hex = [](const char* s, std::uint64_t limit, std::uint32_t& out) -> bool {
            char* end = nullptr;
            const auto v = std::strtoull(s, &end, 16);
            if (*s == '\0' || *end != '\0' || v > limit) return false;
            out = static_cast<std::uint32_t>(v);
            return true;
        };
        std::uint32_t f13 = 0U, st75 = 0U, ang82 = 0U;
        if (!parse_hex(argv[3], 0xFFULL, f13) ||
            !parse_hex(argv[4], 0xFFULL, st75) ||
            !parse_hex(argv[5], 0xFFFFULL, ang82)) {
            return EXIT_FAILURE;
        }
        std::ifstream p1_file{argv[2], std::ios::binary};
        std::vector<std::uint8_t> p1_rom(kVehiclePitchHitboxAndPtrTablesOffset + kVehiclePitchHitboxAndPtrTablesSize);
        if (!p1_file.read(reinterpret_cast<char*>(p1_rom.data()), static_cast<std::streamsize>(p1_rom.size()))) {
            return EXIT_FAILURE;
        }
        auto ram = std::make_unique<CartridgeRam>();
        constexpr std::uint32_t kVehicleActor = 0x00104000U;
        ram->bytes[kVehicleActor - kWorkRamBaseAddress + 0x13U] = static_cast<std::uint8_t>(f13);
        ram->bytes[kVehicleActor - kWorkRamBaseAddress + 0x72U] = 8U;
        ram->bytes[kVehicleActor - kWorkRamBaseAddress + 0x75U] = static_cast<std::uint8_t>(st75);
        ram->bytes[kVehicleActor - kWorkRamBaseAddress + 0x82U] = static_cast<std::uint8_t>(ang82 >> 8U);
        ram->bytes[kVehicleActor - kWorkRamBaseAddress + 0x83U] = static_cast<std::uint8_t>(ang82);
        const auto upd = update_vehicle_pitch_state_and_anim_in_work_ram(*ram, p1_rom, kVehicleActor);
        if (!upd.valid) return EXIT_FAILURE;
        std::cout << std::hex
                  << upd.hitbox_ptr_50 << ' '
                  << static_cast<unsigned>(upd.pitch_index_72) << ' '
                  << static_cast<unsigned>(upd.tilt_bucket_73) << ' '
                  << static_cast<unsigned>(upd.cardinal_flag_74) << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 6 && std::string_view(argv[1]) == "hurtboxreg") {
        const auto parse_hex = [](const char* s, std::uint64_t limit, std::uint32_t& out) -> bool {
            char* end = nullptr;
            const auto v = std::strtoull(s, &end, 16);
            if (*s == '\0' || *end != '\0' || v > limit) return false;
            out = static_cast<std::uint32_t>(v);
            return true;
        };
        std::uint32_t desc_addr = 0U, ax = 0U, ay = 0U;
        if (!parse_hex(argv[3], 0xFFFFFULL, desc_addr) ||
            !parse_hex(argv[4], 0xFFFFULL, ax) ||
            !parse_hex(argv[5], 0xFFFFULL, ay)) {
            return EXIT_FAILURE;
        }
        std::ifstream p1_file{argv[2], std::ios::binary};
        std::vector<std::uint8_t> p1_rom(1048576U);
        if (!p1_file.read(reinterpret_cast<char*>(p1_rom.data()), static_cast<std::streamsize>(p1_rom.size()))) {
            return EXIT_FAILURE;
        }
        auto ram = std::make_unique<CartridgeRam>();
        constexpr std::uint32_t kActor = 0x00104000U;
        const auto r16 = [&](std::uint32_t addr) {
            const std::size_t off = static_cast<std::size_t>(addr - kWorkRamBaseAddress);
            return static_cast<std::uint16_t>((static_cast<std::uint16_t>(ram->bytes[off]) << 8U) |
                                              ram->bytes[off + 1U]);
        };
        const auto w16 = [&](std::uint32_t addr, std::uint16_t v) {
            const std::size_t off = static_cast<std::size_t>(addr - kWorkRamBaseAddress);
            ram->bytes[off] = static_cast<std::uint8_t>(v >> 8U);
            ram->bytes[off + 1U] = static_cast<std::uint8_t>(v);
        };
        w16(kCombatPool0BaseAddress + kCombatPoolCursorOffset, 0x0300U);
        w16(kCombatPool0BaseAddress + kCombatPoolList0HeadOffset, 0xFFFFU);
        w16(kCombatPool0BaseAddress + kCombatPoolList1HeadOffset, 0xFFFFU);
        write32(*ram, kActor + 0x50U, desc_addr);
        w16(kActor + 0x3CU, static_cast<std::uint16_t>(ax));
        w16(kActor + 0x40U, static_cast<std::uint16_t>(ay));
        const auto res = register_combat_actor_hurtboxes_in_work_ram(*ram, p1_rom, kActor);
        if (!res.valid || res.trapped) return EXIT_FAILURE;
        std::cout << std::hex
                  << res.boxes_processed << ' '
                  << res.slots_allocated << ' '
                  << r16(kCombatPool0BaseAddress + kCombatPoolCursorOffset) << ' '
                  << r16(kCombatPool0BaseAddress + kCombatPoolList0HeadOffset) << ' '
                  << r16(kCombatPool0BaseAddress + kCombatPoolList1HeadOffset) << ' '
                  << r16(kCombatMaskScratchRowMaskAddress) << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 6 && std::string_view(argv[1]) == "densitysplat") {
        const auto parse_hex = [](const char* s, std::uint64_t limit, std::uint32_t& out) -> bool {
            char* end = nullptr;
            const auto v = std::strtoull(s, &end, 16);
            if (*s == '\0' || *end != '\0' || v > limit) return false;
            out = static_cast<std::uint32_t>(v);
            return true;
        };
        std::uint32_t ax = 0U, ay = 0U, sx = 0U, sy = 0U;
        if (!parse_hex(argv[2], 0xFFFFULL, ax) ||
            !parse_hex(argv[3], 0xFFFFULL, ay) ||
            !parse_hex(argv[4], 0xFFFFULL, sx) ||
            !parse_hex(argv[5], 0xFFFFULL, sy)) {
            return EXIT_FAILURE;
        }
        auto ram = std::make_unique<CartridgeRam>();
        constexpr std::uint32_t kActor = 0x00104000U;
        const auto w16 = [&](std::uint32_t addr, std::uint16_t v) {
            const std::size_t off = static_cast<std::size_t>(addr - kWorkRamBaseAddress);
            ram->bytes[off] = static_cast<std::uint8_t>(v >> 8U);
            ram->bytes[off + 1U] = static_cast<std::uint8_t>(v);
        };
        w16(kActor + 0x3CU, static_cast<std::uint16_t>(ax));
        w16(kActor + 0x40U, static_cast<std::uint16_t>(ay));
        const auto spl = splat_actor_into_spatial_density_grid_in_work_ram(*ram, kActor);
        if (!spl.valid) return EXIT_FAILURE;
        const std::uint16_t sampled = sample_spatial_density_grid_in_work_ram(
            *ram, static_cast<std::uint16_t>(sx), static_cast<std::uint16_t>(sy));
        std::cout << std::hex
                  << (spl.splatted ? 1U : 0U) << ' '
                  << spl.center_value << ' '
                  << sampled << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 8 && std::string_view(argv[1]) == "combatattack") {
        const auto parse_dec = [](const char* s, std::uint16_t& out) -> bool {
            char* end = nullptr;
            const auto v = std::strtoul(s, &end, 10);
            if (*s == '\0' || *end != '\0' || v > 0xFFFFUL) return false;
            out = static_cast<std::uint16_t>(v);
            return true;
        };
        std::uint16_t tgt_class = 0U, atk_type = 0U, base_dmg = 0U, tgt_hp = 0U;
        if (!parse_dec(argv[4], tgt_class) || !parse_dec(argv[5], atk_type) ||
            !parse_dec(argv[6], base_dmg) || !parse_dec(argv[7], tgt_hp) ||
            tgt_class >= 6U || atk_type >= 20U) {
            return EXIT_FAILURE;
        }
        std::ifstream p1_file{argv[2], std::ios::binary};
        std::vector<std::uint8_t> p1_rom(1048576U);
        if (!p1_file.read(reinterpret_cast<char*>(p1_rom.data()), static_cast<std::streamsize>(p1_rom.size()))) {
            return EXIT_FAILURE;
        }
        std::ifstream p2_file{argv[3], std::ios::binary};
        p2_file.seekg(static_cast<std::streamoff>(kP2Atan2LogTableOffset));
        std::vector<std::uint8_t> p2_tables(kP2Atan2TablesSize);
        if (!p2_file.read(reinterpret_cast<char*>(p2_tables.data()), static_cast<std::streamsize>(p2_tables.size()))) {
            return EXIT_FAILURE;
        }
        // Build an in-memory ROM scratch extension above 1 MB for synthetic descriptors while keeping P1 matrix at 0x077AA4.
        constexpr std::size_t kSynthTargetDescOff = 0x100000U;
        constexpr std::size_t kSynthAttackBoxOff = 0x100020U;
        p1_rom.resize(0x100040U, 0U);
        const auto rw16 = [&](std::size_t off, std::uint16_t v) {
            p1_rom[off] = static_cast<std::uint8_t>(v >> 8U);
            p1_rom[off + 1U] = static_cast<std::uint8_t>(v);
        };
        p1_rom[kSynthTargetDescOff] = static_cast<std::uint8_t>(tgt_class);
        p1_rom[kSynthTargetDescOff + 1U] = 2U; // list 1
        rw16(kSynthTargetDescOff + 2U, 0U);
        rw16(kSynthTargetDescOff + 4U, 0U);
        rw16(kSynthTargetDescOff + 6U, 32U);
        rw16(kSynthTargetDescOff + 8U, 32U);
        rw16(kSynthTargetDescOff + 10U, 0x8000U);

        rw16(kSynthAttackBoxOff + 0U, 0U);
        rw16(kSynthAttackBoxOff + 2U, 0U);
        rw16(kSynthAttackBoxOff + 4U, 32U);
        rw16(kSynthAttackBoxOff + 6U, 32U);
        rw16(kSynthAttackBoxOff + 8U, atk_type);
        rw16(kSynthAttackBoxOff + 10U, 1U); // list 1
        rw16(kSynthAttackBoxOff + 12U, base_dmg);
        rw16(kSynthAttackBoxOff + 14U, 0xFFFFU);

        auto ram = std::make_unique<CartridgeRam>();
        init_combat_system_in_work_ram(*ram);
        constexpr std::uint32_t kTarget = 0x00104000U;
        constexpr std::uint32_t kAttacker = 0x00104200U;
        reset_combat_actor_fields_in_work_ram(*ram, kTarget);
        reset_combat_actor_fields_in_work_ram(*ram, kAttacker);
        const auto w16 = [&](std::uint32_t addr, std::uint16_t v) {
            const std::size_t off = static_cast<std::size_t>(addr - kWorkRamBaseAddress);
            ram->bytes[off] = static_cast<std::uint8_t>(v >> 8U);
            ram->bytes[off + 1U] = static_cast<std::uint8_t>(v);
        };
        const auto r16 = [&](std::uint32_t addr) {
            const std::size_t off = static_cast<std::size_t>(addr - kWorkRamBaseAddress);
            return static_cast<std::uint16_t>((static_cast<std::uint16_t>(ram->bytes[off]) << 8U) |
                                              ram->bytes[off + 1U]);
        };
        write32(*ram, kTarget, 0x00080000U); // active object
        w16(kTarget + 0x3CU, 0x00A0U);
        w16(kTarget + 0x40U, 0x0140U);
        w16(kTarget + 0x4EU, tgt_hp);
        write32(*ram, kTarget + 0x50U, static_cast<std::uint32_t>(kSynthTargetDescOff));
        w16(kAttacker + 0x3CU, 0x00A0U);
        w16(kAttacker + 0x40U, 0x0140U);

        const auto reg = register_combat_actor_hurtboxes_in_work_ram(*ram, p1_rom, kTarget);
        const auto tick = tick_combat_system_frame_in_work_ram(*ram);
        const auto disp = dispatch_combat_actor_attack_in_work_ram(
            *ram, p1_rom, p2_tables, kAttacker, static_cast<std::uint32_t>(kSynthAttackBoxOff));
        if (!reg.valid || !tick.valid || !disp.valid) return EXIT_FAILURE;
        std::cout << std::hex
                  << disp.max_hit_class_d0 << ' '
                  << disp.hits_count << ' '
                  << disp.kills_count << ' '
                  << r16(kTarget + 0x4EU) << ' '
                  << static_cast<unsigned>(ram->bytes[kTarget - kWorkRamBaseAddress + 0x14U]) << ' '
                  << disp.density_splats << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 4 && std::string_view(argv[1]) == "p2rngseed") {
        char* seed_end = nullptr;
        const auto seed_val = std::strtoul(argv[2], &seed_end, 16);
        if (*argv[2] == '\0' || *seed_end != '\0' || seed_val > 0xFFFFU) return EXIT_FAILURE;
        char* end = nullptr;
        const auto count = std::strtoul(argv[3], &end, 10);
        if (*argv[3] == '\0' || *end != '\0' || count == 0UL || count > 64UL) return EXIT_FAILURE;
        auto ram = std::make_unique<CartridgeRam>();
        const std::uint16_t seed_used = seed_p2_rng_in_work_ram(*ram, static_cast<std::uint16_t>(seed_val));
        const std::uint16_t ctr = static_cast<std::uint16_t>(
            (static_cast<std::uint16_t>(ram->bytes[kP2RngSeedCounterAddress - kWorkRamBaseAddress]) << 8U) |
            ram->bytes[kP2RngSeedCounterAddress - kWorkRamBaseAddress + 1U]);
        std::cout << std::hex << seed_used << ' ' << ctr;
        for (unsigned long i = 0UL; i < count; ++i) {
            const auto w = next_p2_rng_word_in_work_ram(*ram);
            if (!w) return EXIT_FAILURE;
            std::cout << ' ' << *w;
        }
        std::cout << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 5 && std::string_view(argv[1]) == "titlelogo") {
        char* end_idx = nullptr;
        const auto letter_idx = std::strtoul(argv[3], &end_idx, 10);
        char* end_ticks = nullptr;
        const auto ticks = std::strtoul(argv[4], &end_ticks, 10);
        if (*argv[3] == '\0' || *end_idx != '\0' || letter_idx >= kTitleLogoLetterCount ||
            *argv[4] == '\0' || *end_ticks != '\0' || ticks == 0UL || ticks > 64UL) {
            return EXIT_FAILURE;
        }
        std::ifstream p1_file{argv[2], std::ios::binary};
        std::vector<std::uint8_t> p1_rom(1048576U);
        if (!p1_file.read(reinterpret_cast<char*>(p1_rom.data()), static_cast<std::streamsize>(p1_rom.size()))) {
            return EXIT_FAILURE;
        }
        auto ram = std::make_unique<CartridgeRam>();
        if (!init_all_object_pools_in_work_ram(*ram, p1_rom).valid) return EXIT_FAILURE;
        init_palette_system_in_work_ram(*ram);
        initialize_sound_queue(*ram);

        constexpr std::uint32_t kSceneActor = kObjectDummySlotAddress;
        const auto init_scene = init_title_logo_scene_in_work_ram(*ram, p1_rom, kSceneActor);
        if (!init_scene.valid) return EXIT_FAILURE;

        std::uint32_t letter_actor = init_scene.first_tick.spawned_letter_actor;
        if (letter_idx > 0UL) {
            // Advance spawn loop or allocate the requested letter directly with ROM flight duration.
            const std::size_t toff = kTitleLogoLetterTimingTableOffset + static_cast<std::size_t>(letter_idx) * 4U;
            const std::uint16_t dur = static_cast<std::uint16_t>(
                (static_cast<std::uint16_t>(p1_rom[toff]) << 8U) | p1_rom[toff + 1U]);
            const auto alloc = allocate_object_in_work_ram(*ram, 0U, 0U, kTitleLogoLetterInitHandler, kSceneActor);
            if (!alloc || !alloc->carry) return EXIT_FAILURE;
            letter_actor = alloc->a0;
            ram->bytes[letter_actor - kWorkRamBaseAddress + 0x6EU] = static_cast<std::uint8_t>(letter_idx);
            ram->bytes[letter_actor - kWorkRamBaseAddress + 0x70U] = static_cast<std::uint8_t>(dur >> 8U);
            ram->bytes[letter_actor - kWorkRamBaseAddress + 0x71U] = static_cast<std::uint8_t>(dur & 0xFFU);
        }
        if (!init_title_logo_letter_in_work_ram(*ram, letter_actor).valid) return EXIT_FAILURE;
        TitleLogoLetterFlyTickResult tick{};
        for (unsigned long t = 0UL; t < ticks; ++t) {
            tick = tick_title_logo_letter_fly_in_work_ram(*ram, p1_rom, letter_actor, 0U);
            if (!tick.valid) return EXIT_FAILURE;
            if (tick.landed) break;
        }
        std::cout << std::hex
                  << tick.pos_x_3c << ' '
                  << tick.pos_y_40 << ' '
                  << static_cast<unsigned>(tick.shrink_1c) << ' '
                  << tick.z_priority_1e << ' '
                  << (tick.landed ? 1U : 0U) << ' '
                  << tick.sound_request << ' '
                  << tick.sparkles_spawned << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 5 && std::string_view(argv[1]) == "waterpal") {
        char* end0 = nullptr;
        const auto mode = std::strtoul(argv[2], &end0, 10);
        char* end1 = nullptr;
        const auto variant = std::strtoul(argv[3], &end1, 10);
        char* end2 = nullptr;
        const auto scroll = std::strtoul(argv[4], &end2, 16);
        if (*argv[2] == '\0' || *end0 != '\0' || mode > 0xFFFFUL ||
            *argv[3] == '\0' || *end1 != '\0' || variant > 0xFFFFUL ||
            *argv[4] == '\0' || *end2 != '\0' || scroll > 0xFFFFUL) {
            return EXIT_FAILURE;
        }
        auto ram = std::make_unique<CartridgeRam>();
        const auto w16 = [&](std::uint32_t addr, std::uint16_t v) {
            const std::size_t off = static_cast<std::size_t>(addr - kWorkRamBaseAddress);
            ram->bytes[off] = static_cast<std::uint8_t>(v >> 8U);
            ram->bytes[off + 1U] = static_cast<std::uint8_t>(v);
        };
        w16(kStageWaterModeWordAddress, static_cast<std::uint16_t>(mode));
        w16(kStageWaterVariantWordAddress, static_cast<std::uint16_t>(variant));
        w16(kStageWaterScrollWordAddress, static_cast<std::uint16_t>(scroll));
        const auto sel = select_stage_water_palettes_in_work_ram(*ram);
        std::cout << std::hex << (sel.carry ? 1U : 0U) << ' '
                  << sel.palette_d0 << ' ' << sel.palette_d1 << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 5 && std::string_view(argv[1]) == "waterwake") {
        char* end_sz = nullptr;
        const auto size = std::strtoul(argv[3], &end_sz, 10);
        char* end_mv = nullptr;
        const auto moving = std::strtoul(argv[4], &end_mv, 10);
        if (*argv[3] == '\0' || *end_sz != '\0' || size > 3UL ||
            *argv[4] == '\0' || *end_mv != '\0' || moving > 1UL) {
            return EXIT_FAILURE;
        }
        std::ifstream p1_file{argv[2], std::ios::binary};
        std::vector<std::uint8_t> p1_rom(1048576U);
        if (!p1_file.read(reinterpret_cast<char*>(p1_rom.data()), static_cast<std::streamsize>(p1_rom.size()))) {
            return EXIT_FAILURE;
        }
        auto ram = std::make_unique<CartridgeRam>();
        if (!init_all_object_pools_in_work_ram(*ram, p1_rom).valid) return EXIT_FAILURE;
        init_palette_system_in_work_ram(*ram);
        seed_p2_rng_in_work_ram(*ram, 0U);
        const auto w16 = [&](std::uint32_t addr, std::uint16_t v) {
            const std::size_t off = static_cast<std::size_t>(addr - kWorkRamBaseAddress);
            ram->bytes[off] = static_cast<std::uint8_t>(v >> 8U);
            ram->bytes[off + 1U] = static_cast<std::uint8_t>(v);
        };
        const auto r16 = [&](std::uint32_t addr) {
            const std::size_t off = static_cast<std::size_t>(addr - kWorkRamBaseAddress);
            return static_cast<std::uint16_t>(
                (static_cast<std::uint16_t>(ram->bytes[off]) << 8U) | ram->bytes[off + 1U]);
        };
        const auto r32 = [&](std::uint32_t addr) {
            const std::size_t off = static_cast<std::size_t>(addr - kWorkRamBaseAddress);
            return (static_cast<std::uint32_t>(ram->bytes[off]) << 24U) |
                   (static_cast<std::uint32_t>(ram->bytes[off + 1U]) << 16U) |
                   (static_cast<std::uint32_t>(ram->bytes[off + 2U]) << 8U) |
                   ram->bytes[off + 3U];
        };
        w16(kStageWaterModeWordAddress, 5U);
        w16(kStageWaterVariantWordAddress, 0U);
        w16(kStageWaterScrollWordAddress, 0x0800U);

        constexpr std::uint32_t kParent = kObjectDummySlotAddress;
        write32(*ram, kParent, 0x00080000U);
        write32(*ram, kParent + 0x28U, 0x00A00000U);
        write32(*ram, kParent + 0x2CU, 0x01040000U);
        write32(*ram, kParent + 0x3CU, 0x00A00000U);
        write32(*ram, kParent + 0x40U, 0x01040000U);
        write32(*ram, kParent + 0x30U, moving != 0UL ? 0x00010000U : 0U);
        w16(kParent + 0x1EU, 0x1234U);

        const auto sp = spawn_water_wake_for_size_in_work_ram(*ram, kParent, static_cast<std::uint16_t>(size));
        if (!sp.valid || !sp.carry || !sp.spawned) return EXIT_FAILURE;
        const std::uint32_t wake = sp.child_address;
        const WaterSurfaceQuery band = [](std::uint32_t d0, std::uint32_t d1, std::uint32_t, std::uint16_t) {
            const bool inside = (d1 >= 0x01000000U && d1 < 0x01100000U);
            return WaterSurfaceProbeResult{inside, d0, d1, 0U};
        };
        const auto wi = init_water_wake_actor_in_work_ram(*ram, p1_rom, wake, band);
        if (!wi.valid || !wi.surface_found || !wi.palette_alloc) return EXIT_FAILURE;
        const std::uint32_t enter_script = r32(wake + 0x20U);
        const auto we = tick_water_wake_enter_in_work_ram(*ram, wake, band, true);
        if (!we.valid || we.next_handler != kWaterWakeLoopInitHandler) return EXIT_FAILURE;
        const auto wl = init_water_wake_loop_in_work_ram(*ram, p1_rom, wake, band);
        if (!wl.valid || !wl.surface_found) return EXIT_FAILURE;
        const std::uint32_t loop_script = r32(wake + 0x20U);
        const std::uint16_t speed_26 = r16(wake + 0x26U);
        const unsigned shrink_1c = ram->bytes[wake - kWorkRamBaseAddress + 0x1CU];
        std::cout << std::hex
                  << ((wi.palette_alloc->palette_rom_address - kPaletteRomBankedBaseAddress) >> 5U) << ' '
                  << enter_script << ' '
                  << loop_script << ' '
                  << speed_26 << ' '
                  << shrink_1c << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 7 && std::string_view(argv[1]) == "hovermissile") {
        char* end_f = nullptr;
        const auto facing_right = std::strtoul(argv[4], &end_f, 10);
        char* end_d = nullptr;
        const auto floor_delta = std::strtol(argv[5], &end_d, 10);
        char* end_w = nullptr;
        const auto water_hit = std::strtoul(argv[6], &end_w, 10);
        if (*argv[4] == '\0' || *end_f != '\0' || facing_right > 1UL ||
            *argv[5] == '\0' || *end_d != '\0' || floor_delta < -32768L || floor_delta > 32767L ||
            *argv[6] == '\0' || *end_w != '\0' || water_hit > 1UL) {
            return EXIT_FAILURE;
        }
        std::ifstream p1_file{argv[2], std::ios::binary};
        std::vector<std::uint8_t> p1_rom(1048576U);
        if (!p1_file.read(reinterpret_cast<char*>(p1_rom.data()), static_cast<std::streamsize>(p1_rom.size()))) {
            return EXIT_FAILURE;
        }
        std::ifstream p2_file{argv[3], std::ios::binary};
        p2_file.seekg(static_cast<std::streamoff>(kP2Atan2LogTableOffset));
        std::vector<std::uint8_t> p2_tables(kP2Atan2TablesSize);
        if (!p2_file.read(reinterpret_cast<char*>(p2_tables.data()), static_cast<std::streamsize>(p2_tables.size()))) {
            return EXIT_FAILURE;
        }
        auto ram = std::make_unique<CartridgeRam>();
        if (!init_all_object_pools_in_work_ram(*ram, p1_rom).valid) return EXIT_FAILURE;
        init_palette_system_in_work_ram(*ram);
        init_combat_system_in_work_ram(*ram);
        initialize_sound_queue(*ram);

        // Self-link explicit parent 0x001013EC.
        write32(*ram, kOrdnanceExplicitParent, 0x00080000U);
        write32(*ram, kOrdnanceExplicitParent + 0x04U, kOrdnanceExplicitParent);
        write32(*ram, kOrdnanceExplicitParent + 0x08U, kOrdnanceExplicitParent);
        write32(*ram, kOrdnanceExplicitParent + 0x0CU, kOrdnanceExplicitParent);

        constexpr std::uint32_t kParent = kObjectDummySlotAddress;
        write32(*ram, kParent, 0x00080000U);
        ram->bytes[kParent - kWorkRamBaseAddress + 0x13U] = facing_right ? 0x01U : 0x00U;
        write32(*ram, kParent + 0x3CU, 0x00A00000U);
        write32(*ram, kParent + 0x40U, 0x01600000U);
        write32(*ram, kParent + 0x44U, 0x00A00000U);
        write32(*ram, kParent + 0x48U, 0x01600000U);

        const auto sp = spawn_hover_missile_in_work_ram(*ram, kParent);
        if (!sp.valid || !sp.spawned) return EXIT_FAILURE;
        const std::uint32_t missile = sp.child_address;
        const WaterSurfaceQuery wq = [&](std::uint32_t d0, std::uint32_t d1, std::uint32_t, std::uint16_t) {
            const bool inside = (water_hit != 0UL) && (d1 >= 0x01800000U && d1 < 0x01980000U);
            return WaterSurfaceProbeResult{inside, d0, d1, 0U};
        };
        const auto init = init_hover_missile_in_work_ram(
            *ram, p1_rom, p2_tables, missile, wq, static_cast<std::int16_t>(floor_delta));
        if (!init.valid) return EXIT_FAILURE;
        const auto r32 = [&](std::uint32_t addr) {
            const std::size_t off = static_cast<std::size_t>(addr - kWorkRamBaseAddress);
            return (static_cast<std::uint32_t>(ram->bytes[off]) << 24U) |
                   (static_cast<std::uint32_t>(ram->bytes[off + 1U]) << 16U) |
                   (static_cast<std::uint32_t>(ram->bytes[off + 2U]) << 8U) |
                   ram->bytes[off + 3U];
        };
        std::cout << std::hex
                  << r32(missile + 0x30U) << ' '
                  << r32(missile + 0x34U) << ' '
                  << static_cast<unsigned>(init.first_tick.hover_tilt_6c) << ' '
                  << (init.first_tick.hit_water ? 1U : 0U) << ' '
                  << init.first_tick.next_handler << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 8 && std::string_view(argv[1]) == "arcgrenade") {
        char* end_t = nullptr;
        const auto gtype = std::strtoul(argv[4], &end_t, 10);
        char* end_h = nullptr;
        const auto has_target = std::strtoul(argv[5], &end_h, 10);
        char* end_x = nullptr;
        const auto dx = std::strtol(argv[6], &end_x, 10);
        char* end_y = nullptr;
        const auto dy = std::strtol(argv[7], &end_y, 10);
        if (*argv[4] == '\0' || *end_t != '\0' || gtype > 2UL ||
            *argv[5] == '\0' || *end_h != '\0' || has_target > 1UL ||
            *argv[6] == '\0' || *end_x != '\0' || dx < -2000L || dx > 2000L ||
            *argv[7] == '\0' || *end_y != '\0' || dy < -2000L || dy > 2000L) {
            return EXIT_FAILURE;
        }
        std::ifstream p1_file{argv[2], std::ios::binary};
        std::vector<std::uint8_t> p1_rom(1048576U);
        if (!p1_file.read(reinterpret_cast<char*>(p1_rom.data()), static_cast<std::streamsize>(p1_rom.size()))) {
            return EXIT_FAILURE;
        }
        std::ifstream p2_file{argv[3], std::ios::binary};
        p2_file.seekg(static_cast<std::streamoff>(kP2Atan2LogTableOffset));
        std::vector<std::uint8_t> p2_tables(kP2Atan2TablesSize);
        if (!p2_file.read(reinterpret_cast<char*>(p2_tables.data()), static_cast<std::streamsize>(p2_tables.size()))) {
            return EXIT_FAILURE;
        }
        auto ram = std::make_unique<CartridgeRam>();
        if (!init_all_object_pools_in_work_ram(*ram, p1_rom).valid) return EXIT_FAILURE;
        init_palette_system_in_work_ram(*ram);
        init_combat_system_in_work_ram(*ram);
        initialize_sound_queue(*ram);

        write32(*ram, kOrdnanceExplicitParent, 0x00080000U);
        write32(*ram, kOrdnanceExplicitParent + 0x04U, kOrdnanceExplicitParent);
        write32(*ram, kOrdnanceExplicitParent + 0x08U, kOrdnanceExplicitParent);
        write32(*ram, kOrdnanceExplicitParent + 0x0CU, kOrdnanceExplicitParent);

        constexpr std::uint32_t kParent = kObjectDummySlotAddress;
        write32(*ram, kParent, 0x00080000U);
        ram->bytes[kParent - kWorkRamBaseAddress + 0x13U] = 0x01U;
        write32(*ram, kParent + 0x3CU, 0x00A00000U);
        write32(*ram, kParent + 0x40U, 0x01600000U);
        write32(*ram, kParent + 0x44U, 0x00A00000U);
        write32(*ram, kParent + 0x48U, 0x01600000U);

        if (has_target != 0UL) {
            write32(*ram, kPlayer1ActorSlotAddress, 0x0009390AU);
            ram->bytes[kPlayer1ActorSlotAddress - kWorkRamBaseAddress + 0x14U] = 0x00U;
            const auto tx = static_cast<std::uint16_t>(static_cast<std::int16_t>(0x00A0 + dx));
            const auto ty = static_cast<std::uint16_t>(static_cast<std::int16_t>(0x0160 + dy));
            write32(*ram, kPlayer1ActorSlotAddress + 0x3CU, static_cast<std::uint32_t>(tx) << 16U);
            write32(*ram, kPlayer1ActorSlotAddress + 0x40U, static_cast<std::uint32_t>(ty) << 16U);
        }

        const auto sp = (gtype == 0UL) ? spawn_arc_grenade_type0_in_work_ram(*ram, kParent)
                      : (gtype == 1UL) ? spawn_arc_grenade_type1_in_work_ram(*ram, kParent)
                                       : spawn_arc_grenade_type2_in_work_ram(*ram, kParent);
        if (!sp.valid || !sp.spawned) return EXIT_FAILURE;
        const std::uint32_t g = sp.child_address;
        const auto init = init_arc_grenade_in_work_ram(*ram, p1_rom, p2_tables, g);
        if (!init.valid) return EXIT_FAILURE;

        const auto r32 = [&](std::uint32_t addr) {
            const std::size_t off = static_cast<std::size_t>(addr - kWorkRamBaseAddress);
            return (static_cast<std::uint32_t>(ram->bytes[off]) << 24U) |
                   (static_cast<std::uint32_t>(ram->bytes[off + 1U]) << 16U) |
                   (static_cast<std::uint32_t>(ram->bytes[off + 2U]) << 8U) |
                   ram->bytes[off + 3U];
        };
        std::cout << gtype << ' '
                  << (init.flipped_facing_for_type ? 1U : 0U) << ' '
                  << (!init.target_selection.none_carry ? 1U : 0U) << ' '
                  << std::hex
                  << init.arc_vy_param_d1 << ' '
                  << init.arc_vx_param_d0 << ' '
                  << static_cast<std::uint32_t>(init.initial_vx) << ' '
                  << static_cast<std::uint32_t>(init.initial_vy) << ' '
                  << r32(g + 0x30U) << ' '
                  << r32(g + 0x34U) << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 7 && std::string_view(argv[1]) == "landmine") {
        char* end_f = nullptr;
        const auto facing_right = std::strtoul(argv[4], &end_f, 10);
        char* end_g = nullptr;
        const auto grounded = std::strtoul(argv[5], &end_g, 10);
        char* end_p = nullptr;
        const auto preblast_carry = std::strtoul(argv[6], &end_p, 10);
        if (*argv[4] == '\0' || *end_f != '\0' || facing_right > 1UL ||
            *argv[5] == '\0' || *end_g != '\0' || grounded > 1UL ||
            *argv[6] == '\0' || *end_p != '\0' || preblast_carry > 1UL) {
            return EXIT_FAILURE;
        }
        std::ifstream p1_file{argv[2], std::ios::binary};
        std::vector<std::uint8_t> p1_rom(1048576U);
        if (!p1_file.read(reinterpret_cast<char*>(p1_rom.data()), static_cast<std::streamsize>(p1_rom.size()))) {
            return EXIT_FAILURE;
        }
        std::ifstream p2_file{argv[3], std::ios::binary};
        p2_file.seekg(static_cast<std::streamoff>(kP2Atan2LogTableOffset));
        std::vector<std::uint8_t> p2_tables(kP2Atan2TablesSize);
        if (!p2_file.read(reinterpret_cast<char*>(p2_tables.data()), static_cast<std::streamsize>(p2_tables.size()))) {
            return EXIT_FAILURE;
        }
        auto ram = std::make_unique<CartridgeRam>();
        if (!init_all_object_pools_in_work_ram(*ram, p1_rom).valid) return EXIT_FAILURE;
        init_palette_system_in_work_ram(*ram);
        init_combat_system_in_work_ram(*ram);
        initialize_sound_queue(*ram);

        write32(*ram, kOrdnanceExplicitParent, 0x00080000U);
        write32(*ram, kOrdnanceExplicitParent + 0x04U, kOrdnanceExplicitParent);
        write32(*ram, kOrdnanceExplicitParent + 0x08U, kOrdnanceExplicitParent);
        write32(*ram, kOrdnanceExplicitParent + 0x0CU, kOrdnanceExplicitParent);

        constexpr std::uint32_t kParent = kObjectDummySlotAddress;
        write32(*ram, kParent, 0x00080000U);
        ram->bytes[kParent - kWorkRamBaseAddress + 0x13U] = facing_right ? 0x01U : 0x00U;
        write32(*ram, kParent + 0x3CU, 0x00A00000U);
        write32(*ram, kParent + 0x40U, 0x01600000U);
        write32(*ram, kParent + 0x44U, 0x00A00000U);
        write32(*ram, kParent + 0x48U, 0x01600000U);

        const auto sp = spawn_landmine_in_work_ram(*ram, kParent);
        if (!sp.valid || !sp.spawned) return EXIT_FAILURE;
        const std::uint32_t m = sp.child_address;
        const auto init = init_landmine_in_work_ram(*ram, m);
        if (!init.valid) return EXIT_FAILURE;

        const auto r32 = [&](std::uint32_t addr) {
            const std::size_t off = static_cast<std::size_t>(addr - kWorkRamBaseAddress);
            return (static_cast<std::uint32_t>(ram->bytes[off]) << 24U) |
                   (static_cast<std::uint32_t>(ram->bytes[off + 1U]) << 16U) |
                   (static_cast<std::uint32_t>(ram->bytes[off + 2U]) << 8U) |
                   ram->bytes[off + 3U];
        };
        const std::uint32_t init_vx = r32(m + 0x30U);

        if (grounded != 0UL) {
            ram->bytes[m - kWorkRamBaseAddress + 0x13U] |= 0x40U;
        }
        const auto fall2 = tick_landmine_fall_in_work_ram(*ram, m);
        if (!fall2.valid) return EXIT_FAILURE;
        const std::uint32_t next_after_fall = fall2.next_handler;

        const auto armed = init_landmine_armed_in_work_ram(*ram, m, false);
        if (!armed.valid) return EXIT_FAILURE;
        const std::uint16_t fuse_6c = armed.remaining_fuse_6c;

        const auto pre = init_landmine_preblast_in_work_ram(
            *ram, p1_rom, p2_tables, m, preblast_carry != 0UL, false, 0U);
        if (!pre.valid) return EXIT_FAILURE;

        std::cout << std::hex
                  << init_vx << ' '
                  << next_after_fall << ' '
                  << fuse_6c << ' '
                  << (pre.triggered_blast ? 1U : 0U) << ' '
                  << pre.next_handler << '\n';
        return EXIT_SUCCESS;
    }
    return -1;
}

static int handle_palette_engine_probes(int argc, char** argv) {
    using namespace mslug2::recomp;
    const auto parse_hex = [](const char* s, std::uint64_t limit, std::uint32_t& out) -> bool {
        char* end = nullptr;
        const auto v = std::strtoull(s, &end, 16);
        if (*s == '\0' || *end != '\0' || v > limit) return false;
        out = static_cast<std::uint32_t>(v);
        return true;
    };
    const auto parse_i16 = [](const char* s, std::int16_t& out) -> bool {
        char* end = nullptr;
        const long v = std::strtol(s, &end, 10);
        if (*s == '\0' || *end != '\0' || v < -32768L || v > 32767L) return false;
        out = static_cast<std::int16_t>(v);
        return true;
    };
    const auto write32 = [](CartridgeRam& ram, std::uint32_t addr, std::uint32_t val) {
        const std::size_t off = static_cast<std::size_t>(addr - kWorkRamBaseAddress);
        ram.bytes[off + 0U] = static_cast<std::uint8_t>(val >> 24U);
        ram.bytes[off + 1U] = static_cast<std::uint8_t>(val >> 16U);
        ram.bytes[off + 2U] = static_cast<std::uint8_t>(val >> 8U);
        ram.bytes[off + 3U] = static_cast<std::uint8_t>(val);
    };
    if (argc == 9 && std::string_view(argv[1]) == "palupdate") {
        std::uint32_t base_id = 0U, tint_id = 0U, weight = 0U;
        std::int16_t fr = 0, fg = 0, fb = 0;
        if (!parse_hex(argv[3], 0xFFFFU, base_id) ||
            !parse_hex(argv[4], 0xFFFFU, tint_id) ||
            !parse_hex(argv[5], 0xFFU, weight) ||
            !parse_i16(argv[6], fr) ||
            !parse_i16(argv[7], fg) ||
            !parse_i16(argv[8], fb)) {
            return EXIT_FAILURE;
        }
        std::ifstream p2_file{argv[2], std::ios::binary};
        std::vector<std::uint8_t> p2_rom(0x11C000U);
        if (!p2_file.read(reinterpret_cast<char*>(p2_rom.data()), static_cast<std::streamsize>(p2_rom.size()))) {
            return EXIT_FAILURE;
        }
        CartridgeRam ram{};
        init_palette_system_in_work_ram(ram);
        const auto base_res = set_palette_slot_base_in_work_ram(ram, 0U, static_cast<std::uint16_t>(base_id));
        if (!base_res.valid) return EXIT_FAILURE;
        if (tint_id != 0xFFFFU) {
            const auto tint_res = set_palette_slot_tint_in_work_ram(
                ram, 0U, static_cast<std::uint16_t>(tint_id), static_cast<std::uint8_t>(weight));
            if (!tint_res.valid) return EXIT_FAILURE;
        }
        ram.bytes[kPaletteSlotTableWorkRamAddress - kWorkRamBaseAddress + 0x0BU] = 0U;
        if (fr != 0 || fg != 0 || fb != 0) {
            start_palette_rgb_fade_in_work_ram(ram, fr, fg, fb, 1U);
        }
        const auto upd = update_palette_frame_in_work_ram(ram, p2_rom);
        if (!upd) return EXIT_FAILURE;
        const std::size_t sh0 = static_cast<std::size_t>(kPaletteShadowBufferWorkRamAddress - kWorkRamBaseAddress);
        const std::uint16_t w0 = static_cast<std::uint16_t>((static_cast<std::uint16_t>(ram.bytes[sh0]) << 8U) | ram.bytes[sh0 + 1U]);
        const std::uint16_t w1 = static_cast<std::uint16_t>((static_cast<std::uint16_t>(ram.bytes[sh0 + 2U]) << 8U) | ram.bytes[sh0 + 3U]);
        std::cout << std::hex << upd->converted_slots << ' '
                  << upd->direct_lut_calls << ' ' << upd->fade_lut_calls << ' '
                  << upd->blend_lut_calls << ' ' << upd->blend_fade_lut_calls << ' '
                  << w0 << ' ' << w1 << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 5 && std::string_view(argv[1]) == "palvblankfill") {
        std::uint32_t raw_color = 0U, ctrl_flag = 0U;
        if (!parse_hex(argv[3], 0x7FFFU, raw_color) || !parse_hex(argv[4], 0xFFU, ctrl_flag)) {
            return EXIT_FAILURE;
        }
        std::ifstream p2_file{argv[2], std::ios::binary};
        std::vector<std::uint8_t> p2_rom(0x11C000U);
        if (!p2_file.read(reinterpret_cast<char*>(p2_rom.data()), static_cast<std::streamsize>(p2_rom.size()))) {
            return EXIT_FAILURE;
        }
        CartridgeRam ram{};
        init_palette_system_in_work_ram(ram);
        write32(ram, kPaletteSlotTableWorkRamAddress + 0x02U, 0U);
        const auto translated = set_palette_backdrop_fill_color_in_work_ram(
            ram, p2_rom, static_cast<std::uint16_t>(raw_color));
        if (!translated) return EXIT_FAILURE;
        write_palette_control_flag_in_work_ram(ram, static_cast<std::uint8_t>(ctrl_flag));
        auto banks = std::make_unique<NeoGeoPaletteBanks>();
        const auto res = flush_palette_vblank_in_work_ram(ram, *banks);
        std::cout << std::hex << static_cast<unsigned>(res.backdrop_fill_executed) << ' '
                  << res.backdrop_pending_after << ' '
                  << static_cast<unsigned>(res.active_bank) << ' '
                  << banks->bank1[0] << ' ' << banks->bank1[1] << ' ' << banks->bank1[4095] << '\n';
        return EXIT_SUCCESS;
    }
    return -1;
}

static int handle_lspc_metasprite_probes(int argc, char** argv) {
    using namespace mslug2::recomp;
    const auto parse_hex = [](const char* s, std::uint64_t limit, std::uint32_t& out) -> bool {
        char* end = nullptr;
        const auto v = std::strtoull(s, &end, 16);
        if (*s == '\0' || *end != '\0' || v > limit) return false;
        out = static_cast<std::uint32_t>(v);
        return true;
    };
    const auto parse_i16 = [](const char* s, std::int16_t& out) -> bool {
        char* end = nullptr;
        const long v = std::strtol(s, &end, 10);
        if (*s == '\0' || *end != '\0' || v < -32768L || v > 32767L) return false;
        out = static_cast<std::int16_t>(v);
        return true;
    };
    if (argc == 11 && std::string_view(argv[1]) == "metaspritesubmit") {
        std::uint32_t ms_addr = 0U, pal_flags = 0U, hs = 0U, vs = 0U, sk = 0U;
        std::int16_t ox = 0, oy = 0;
        if (!parse_hex(argv[4], 0xFFFFFFFFULL, ms_addr) ||
            !parse_i16(argv[5], ox) ||
            !parse_i16(argv[6], oy) ||
            !parse_hex(argv[7], 0xFFFFU, pal_flags) ||
            !parse_hex(argv[8], 0xFFFFU, hs) ||
            !parse_hex(argv[9], 0xFFFFU, vs) ||
            !parse_hex(argv[10], 0xFFFFU, sk)) {
            return EXIT_FAILURE;
        }
        std::ifstream p1_file{argv[2], std::ios::binary};
        std::vector<std::uint8_t> p1_rom(kLspcPaletteFadeRampLutOffset + kLspcPaletteFadeRampLutSize);
        if (!p1_file.read(reinterpret_cast<char*>(p1_rom.data()), static_cast<std::streamsize>(p1_rom.size()))) {
            return EXIT_FAILURE;
        }
        std::ifstream p2_file{argv[3], std::ios::binary};
        std::vector<std::uint8_t> p2_rom(0x200000U);
        if (!p2_file.read(reinterpret_cast<char*>(p2_rom.data()), static_cast<std::streamsize>(p2_rom.size()))) {
            return EXIT_FAILURE;
        }
        auto ram = std::make_unique<CartridgeRam>();
        reset_lspc_sprite_buffers_in_work_ram(*ram);
        const auto res = submit_lspc_metasprite_in_work_ram(
            *ram, p1_rom, p2_rom, ms_addr, ox, oy,
            static_cast<std::uint16_t>(pal_flags),
            static_cast<std::uint16_t>(hs),
            static_cast<std::uint16_t>(vs),
            static_cast<std::uint16_t>(sk));
        if (!res.valid) return EXIT_FAILURE;
        const auto rd32 = [&](std::uint32_t addr) -> std::uint32_t {
            const std::size_t o = static_cast<std::size_t>(addr - kWorkRamBaseAddress);
            return (static_cast<std::uint32_t>(ram->bytes[o]) << 24U) |
                   (static_cast<std::uint32_t>(ram->bytes[o + 1U]) << 16U) |
                   (static_cast<std::uint32_t>(ram->bytes[o + 2U]) << 8U) |
                   ram->bytes[o + 3U];
        };
        const std::uint32_t c0_l0 = res.columns_emitted ? rd32(res.render_buffer_address + 0U) : 0U;
        const std::uint32_t c0_l1 = res.columns_emitted ? rd32(res.render_buffer_address + 4U) : 0U;
        std::cout << std::hex << static_cast<unsigned>(res.variant) << ' '
                  << static_cast<unsigned>(res.committed) << ' '
                  << res.columns_emitted << ' '
                  << res.buffer_bytes_after << ' '
                  << res.sort_bytes_after << ' '
                  << c0_l0 << ' ' << c0_l1 << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 5 && std::string_view(argv[1]) == "lspcframe") {
        std::uint32_t ms_addr = 0U;
        if (!parse_hex(argv[4], 0xFFFFFFFFULL, ms_addr)) {
            return EXIT_FAILURE;
        }
        std::ifstream p1_file{argv[2], std::ios::binary};
        std::vector<std::uint8_t> p1_rom(kLspcPaletteFadeRampLutOffset + kLspcPaletteFadeRampLutSize);
        if (!p1_file.read(reinterpret_cast<char*>(p1_rom.data()), static_cast<std::streamsize>(p1_rom.size()))) {
            return EXIT_FAILURE;
        }
        std::ifstream p2_file{argv[3], std::ios::binary};
        std::vector<std::uint8_t> p2_rom(0x200000U);
        if (!p2_file.read(reinterpret_cast<char*>(p2_rom.data()), static_cast<std::streamsize>(p2_rom.size()))) {
            return EXIT_FAILURE;
        }
        auto ram = std::make_unique<CartridgeRam>();
        reset_lspc_sprite_buffers_in_work_ram(*ram);
        set_lspc_sprite_layer_range_in_work_ram(*ram, 0U, 0U, 100U);
        set_lspc_sprite_layer_range_in_work_ram(*ram, 1U, 100U, 200U);

        constexpr std::uint32_t kActor0 = 0x00102000U;
        const std::size_t a0 = static_cast<std::size_t>(kActor0 - kWorkRamBaseAddress);
        ram->bytes[a0 + 0x12U] = 0x03U; ram->bytes[a0 + 0x13U] = 0x00U;
        ram->bytes[a0 + 0x1CU] = 0xFFU; ram->bytes[a0 + 0x1DU] = 0xFFU;
        ram->bytes[a0 + 0x1EU] = 0x02U; ram->bytes[a0 + 0x1FU] = 0x00U;
        ram->bytes[a0 + 0x3CU] = 0x00U; ram->bytes[a0 + 0x3DU] = 100U;
        ram->bytes[a0 + 0x40U] = 0x00U; ram->bytes[a0 + 0x41U] = 120U;
        const auto s0 = submit_actor_metasprite_in_work_ram(*ram, p1_rom, p2_rom, kActor0, ms_addr, 0, 0);
        if (!s0.valid || !s0.committed) return EXIT_FAILURE;

        select_actor_back_lspc_layer_in_work_ram(*ram, kActor0);
        ram->bytes[a0 + 0x1EU] = 0x01U; ram->bytes[a0 + 0x1FU] = 0x00U;
        const auto s1 = submit_actor_metasprite_in_work_ram(*ram, p1_rom, p2_rom, kActor0, ms_addr, 20, -10);
        if (!s1.valid || !s1.committed) return EXIT_FAILURE;

        const auto staged = sort_and_stage_lspc_sprites_in_work_ram(*ram, p2_rom, 0U);
        const auto flushed = flush_lspc_sprites_vblank_in_work_ram(*ram, p2_rom, 0U);
        if (!staged.valid || !flushed.valid) return EXIT_FAILURE;
        std::cout << std::hex << static_cast<unsigned>(staged.sorted) << ' '
                  << staged.columns_staged << ' '
                  << static_cast<unsigned>(staged.flipped_buffer) << ' '
                  << static_cast<unsigned>(flushed.carry_flushed) << ' '
                  << flushed.columns_uploaded << ' '
                  << flushed.scb1_uploaded_columns << ' '
                  << flushed.trailing_scb3_cleared << ' '
                  << flushed.vram_writes.size() << '\n';
        return EXIT_SUCCESS;
    }
    return -1;
}

static bool mamediff_parse_hex(const char* s, std::uint64_t limit, std::uint32_t& out) noexcept {
    char* end = nullptr;
    const auto v = std::strtoull(s, &end, 16);
    if (*s == '\0' || *end != '\0' || v > limit) return false;
    out = static_cast<std::uint32_t>(v);
    return true;
}

static bool mamediff_parse_bool(const char* s, bool& out) noexcept {
    if (std::string_view(s) == "0") { out = false; return true; }
    if (std::string_view(s) == "1") { out = true; return true; }
    return false;
}

static mslug2::recomp::WaterSurfaceQuery make_wband_query(
    std::int16_t ymin,
    std::int16_t ymax,
    std::uint32_t surface_a0 = 0x00101800U) noexcept {
    return [ymin, ymax, surface_a0](std::uint32_t d0, std::uint32_t d1, std::uint32_t a0, std::uint16_t) {
        const std::int16_t y = static_cast<std::int16_t>((d1 >> 16U) & 0xFFFFU);
        const bool hit = (y >= ymin && y < ymax);
        return mslug2::recomp::WaterSurfaceProbeResult{
            hit, d0, d1, (hit && surface_a0 != 0U) ? surface_a0 : a0};
    };
}

static bool load_full_p2_rom(const std::string& p2_path, std::vector<std::uint8_t>& p2_rom) {
    std::ifstream f{p2_path, std::ios::binary};
    p2_rom.resize(2097152U);
    return static_cast<bool>(f.read(reinterpret_cast<char*>(p2_rom.data()), static_cast<std::streamsize>(p2_rom.size())));
}

static bool load_pal16_from_ram_or_p2(
    const mslug2::recomp::CartridgeRam& ram,
    std::span<const std::uint8_t> p2_rom,
    std::uint32_t addr,
    std::array<std::uint16_t, 16>& out) noexcept {
    if (addr >= 0x100000U && addr <= 0x10FFE0U) {
        const std::size_t off = static_cast<std::size_t>(addr - 0x100000U);
        for (std::size_t i = 0U; i < 16U; ++i) {
            out[i] = static_cast<std::uint16_t>(
                (static_cast<std::uint16_t>(ram.bytes[off + i * 2U]) << 8U) |
                ram.bytes[off + i * 2U + 1U]);
        }
        return true;
    }
    if (addr >= 0x200000U && static_cast<std::uint64_t>(addr - 0x200000U) + 32U <= p2_rom.size()) {
        const std::size_t off = static_cast<std::size_t>(addr - 0x200000U);
        for (std::size_t i = 0U; i < 16U; ++i) {
            out[i] = static_cast<std::uint16_t>(
                (static_cast<std::uint16_t>(p2_rom[off + i * 2U]) << 8U) |
                p2_rom[off + i * 2U + 1U]);
        }
        return true;
    }
    return false;
}

template <typename WriteRamFn>
static int handle_input_mamediff(
    std::string_view op,
    int argc,
    char** argv,
    mslug2::recomp::CartridgeRam& ram,
    const std::vector<std::uint8_t>& p1_rom,
    WriteRamFn&& write_ram_out) {
    using namespace mslug2::recomp;
    if (op == "inp_init" && argc == 7) {
        if (!init_input_system_in_work_ram(ram, p1_rom) || !write_ram_out()) return EXIT_FAILURE;
        return EXIT_SUCCESS;
    }
    if (op == "inp_rep_rst" && argc == 7) {
        reset_input_repeat_timing_in_work_ram(ram);
        return write_ram_out() ? EXIT_SUCCESS : EXIT_FAILURE;
    }
    if (op == "inp_rep_set" && argc == 8) {
        std::uint32_t w = 0U;
        if (!mamediff_parse_hex(argv[7], 0xFFFFU, w)) return EXIT_FAILURE;
        set_input_repeat_timing_in_work_ram(ram, static_cast<std::uint16_t>(w));
        return write_ram_out() ? EXIT_SUCCESS : EXIT_FAILURE;
    }
    if (op == "inp_demo_act" && argc == 7) {
        const bool act = is_input_demo_active_in_work_ram(ram);
        if (!write_ram_out()) return EXIT_FAILURE;
        std::cout << "carry=" << (act ? 1U : 0U) << '\n';
        return EXIT_SUCCESS;
    }
    if (op == "inp_demo_init" && argc == 10) {
        std::uint32_t idx = 0U, dev = 0U, buf_addr = 0U;
        if (!mamediff_parse_hex(argv[7], 0xFFFFU, idx) ||
            !mamediff_parse_hex(argv[8], 0xFFFFU, dev) ||
            !mamediff_parse_hex(argv[9], 0xFFFFFFU, buf_addr)) return EXIT_FAILURE;
        std::span<std::uint8_t> buf_span{};
        if (dev != 0U) {
            if (buf_addr < 0x100000U || buf_addr + 0x200U > 0x110000U) return EXIT_FAILURE;
            buf_span = std::span<std::uint8_t>(ram.bytes).subspan(static_cast<std::size_t>(buf_addr - 0x100000U), 0x200U);
        }
        if (!init_input_demo_in_work_ram(
                ram, p1_rom, static_cast<std::uint16_t>(idx), static_cast<std::uint16_t>(dev), buf_span) ||
            !write_ram_out()) return EXIT_FAILURE;
        return EXIT_SUCCESS;
    }
    if (op == "inp_demo_rec" && argc == 10) {
        std::uint32_t buf_addr = 0U, p1 = 0U, p2 = 0U;
        if (!mamediff_parse_hex(argv[7], 0xFFFFFFU, buf_addr) ||
            !mamediff_parse_hex(argv[8], 0xFFU, p1) ||
            !mamediff_parse_hex(argv[9], 0xFFU, p2)) return EXIT_FAILURE;
        if (buf_addr < 0x100000U || buf_addr + 0x200U > 0x110000U) return EXIT_FAILURE;
        auto buf_span = std::span<std::uint8_t>(ram.bytes).subspan(static_cast<std::size_t>(buf_addr - 0x100000U), 0x200U);
        const bool ok = record_input_demo_frame_in_work_ram(
            ram, buf_span, static_cast<std::uint8_t>(p1), static_cast<std::uint8_t>(p2));
        if (!write_ram_out()) return EXIT_FAILURE;
        std::cout << "ok=" << (ok ? 1U : 0U) << '\n';
        return EXIT_SUCCESS;
    }
    if (op == "inp_demo_rep" && argc == 7) {
        if (!replay_input_demo_frame_in_work_ram(ram, p1_rom) || !write_ram_out()) return EXIT_FAILURE;
        return EXIT_SUCCESS;
    }
    return -1;
}

template <typename WriteRamFn>
static int handle_lspc_palette_mamediff(
    std::string_view op,
    int argc,
    char** argv,
    mslug2::recomp::CartridgeRam& ram,
    const std::vector<std::uint8_t>& p1_rom,
    const std::string& p2_path,
    WriteRamFn&& write_ram_out) {
    using namespace mslug2::recomp;
    if (op == "qsort_u32" && argc == 9) {
        std::uint32_t s = 0U, e = 0U;
        if (!mamediff_parse_hex(argv[7], 0xFFFFFFU, s) || !mamediff_parse_hex(argv[8], 0xFFFFFFU, e)) return EXIT_FAILURE;
        if (!sort_u32_range_quicksort_in_work_ram(ram, s, e) || !write_ram_out()) return EXIT_FAILURE;
        return EXIT_SUCCESS;
    }
    if (op == "lspc_submit" && argc == 14) {
        std::uint32_t ms_a0 = 0U, ox_u = 0U, oy_u = 0U, pal_d1 = 0U, hs_d2 = 0U, vs_d3 = 0U, z_d5 = 0U;
        if (!mamediff_parse_hex(argv[7], 0xFFFFFFU, ms_a0) ||
            !mamediff_parse_hex(argv[8], 0xFFFFU, ox_u) ||
            !mamediff_parse_hex(argv[9], 0xFFFFU, oy_u) ||
            !mamediff_parse_hex(argv[10], 0xFFFFU, pal_d1) ||
            !mamediff_parse_hex(argv[11], 0xFFFFU, hs_d2) ||
            !mamediff_parse_hex(argv[12], 0xFFFFU, vs_d3) ||
            !mamediff_parse_hex(argv[13], 0xFFFFU, z_d5)) return EXIT_FAILURE;
        std::vector<std::uint8_t> p2_rom;
        if (!load_full_p2_rom(p2_path, p2_rom)) return EXIT_FAILURE;
        const auto res = submit_lspc_metasprite_in_work_ram(
            ram, p1_rom, p2_rom, ms_a0,
            static_cast<std::int16_t>(static_cast<std::uint16_t>(ox_u)),
            static_cast<std::int16_t>(static_cast<std::uint16_t>(oy_u)),
            static_cast<std::uint16_t>(pal_d1),
            static_cast<std::uint16_t>(hs_d2),
            static_cast<std::uint16_t>(vs_d3),
            static_cast<std::uint16_t>(z_d5));
        if (!res.valid || !write_ram_out()) return EXIT_FAILURE;
        std::cout << std::hex << "committed=" << (res.committed ? 1U : 0U) << '\n';
        return EXIT_SUCCESS;
    }
    if (op == "actor_back_layer" && argc == 8) {
        std::uint32_t actor = 0U;
        if (!mamediff_parse_hex(argv[7], 0xFFFFFFU, actor)) return EXIT_FAILURE;
        if (!select_actor_back_lspc_layer_in_work_ram(ram, actor) || !write_ram_out()) return EXIT_FAILURE;
        return EXIT_SUCCESS;
    }
    if (op == "pal_init" && argc == 7) {
        init_palette_system_in_work_ram(ram);
        return write_ram_out() ? EXIT_SUCCESS : EXIT_FAILURE;
    }
    if ((op == "pal_conv_lut" || op == "pal_conv_fade") && argc == 9) {
        std::uint32_t src_a = 0U, dst_a = 0U;
        if (!mamediff_parse_hex(argv[7], 0xFFFFFFU, src_a) || !mamediff_parse_hex(argv[8], 0xFFFFFFU, dst_a)) return EXIT_FAILURE;
        if (dst_a < 0x100000U || dst_a > 0x10FFE0U) return EXIT_FAILURE;
        std::vector<std::uint8_t> p2_rom;
        if (!load_full_p2_rom(p2_path, p2_rom)) return EXIT_FAILURE;
        std::array<std::uint16_t, 16> src_w{}, dst_w{};
        if (!load_pal16_from_ram_or_p2(ram, p2_rom, src_a, src_w)) return EXIT_FAILURE;
        const bool ok = (op == "pal_conv_lut")
            ? convert_palette_slot_lut(p2_rom, src_w, dst_w)
            : convert_palette_slot_fade_lut(
                  p2_rom, src_w, ram.bytes[0xC21AU], ram.bytes[0xC21CU], ram.bytes[0xC21EU], dst_w);
        if (!ok) return EXIT_FAILURE;
        const std::size_t doff = static_cast<std::size_t>(dst_a - 0x100000U);
        for (std::size_t i = 1U; i < 16U; ++i) {
            ram.bytes[doff + i * 2U] = static_cast<std::uint8_t>(dst_w[i] >> 8U);
            ram.bytes[doff + i * 2U + 1U] = static_cast<std::uint8_t>(dst_w[i] & 0xFFU);
        }
        return write_ram_out() ? EXIT_SUCCESS : EXIT_FAILURE;
    }
    if ((op == "pal_conv_blend" || op == "pal_conv_bfade") && argc == 11) {
        std::uint32_t base_a = 0U, tint_a = 0U, weight = 0U, dst_a = 0U;
        if (!mamediff_parse_hex(argv[7], 0xFFFFFFU, base_a) ||
            !mamediff_parse_hex(argv[8], 0xFFFFFFU, tint_a) ||
            !mamediff_parse_hex(argv[9], 0xFFFFU, weight) ||
            !mamediff_parse_hex(argv[10], 0xFFFFFFU, dst_a)) return EXIT_FAILURE;
        if (dst_a < 0x100000U || dst_a > 0x10FFE0U) return EXIT_FAILURE;
        std::vector<std::uint8_t> p2_rom;
        if (!load_full_p2_rom(p2_path, p2_rom)) return EXIT_FAILURE;
        std::array<std::uint16_t, 16> base_w{}, tint_w{}, dst_w{};
        if (!load_pal16_from_ram_or_p2(ram, p2_rom, base_a, base_w) ||
            !load_pal16_from_ram_or_p2(ram, p2_rom, tint_a, tint_w)) return EXIT_FAILURE;
        const bool ok = (op == "pal_conv_blend")
            ? convert_palette_slot_blend_lut(p2_rom, base_w, tint_w, static_cast<std::uint8_t>(weight), dst_w)
            : convert_palette_slot_blend_fade_lut(
                  p2_rom, base_w, tint_w, static_cast<std::uint16_t>(weight),
                  ram.bytes[0xC21AU], ram.bytes[0xC21CU], ram.bytes[0xC21EU], dst_w);
        if (!ok) return EXIT_FAILURE;
        const std::size_t doff = static_cast<std::size_t>(dst_a - 0x100000U);
        for (std::size_t i = 1U; i < 16U; ++i) {
            ram.bytes[doff + i * 2U] = static_cast<std::uint8_t>(dst_w[i] >> 8U);
            ram.bytes[doff + i * 2U + 1U] = static_cast<std::uint8_t>(dst_w[i] & 0xFFU);
        }
        return write_ram_out() ? EXIT_SUCCESS : EXIT_FAILURE;
    }
    if (op == "pal_update" && argc == 7) {
        std::vector<std::uint8_t> p2_rom;
        if (!load_full_p2_rom(p2_path, p2_rom)) return EXIT_FAILURE;
        const auto res = update_palette_frame_in_work_ram(ram, p2_rom);
        if (!res || !write_ram_out()) return EXIT_FAILURE;
        std::cout << "slots=" << res->converted_slots << '\n';
        return EXIT_SUCCESS;
    }
    if (op == "pal_bg_set" && argc == 8) {
        std::uint32_t raw = 0U;
        if (!mamediff_parse_hex(argv[7], 0xFFFFU, raw)) return EXIT_FAILURE;
        std::vector<std::uint8_t> p2_rom;
        if (!load_full_p2_rom(p2_path, p2_rom)) return EXIT_FAILURE;
        if (!set_palette_backdrop_fill_color_in_work_ram(ram, p2_rom, static_cast<std::uint16_t>(raw)) ||
            !write_ram_out()) return EXIT_FAILURE;
        return EXIT_SUCCESS;
    }
    if (op == "pal_bg_pend" && argc == 7) {
        const std::uint16_t d0 = read_palette_backdrop_fill_pending_in_work_ram(ram);
        if (!write_ram_out()) return EXIT_FAILURE;
        std::cout << std::hex << "d0=" << d0 << '\n';
        return EXIT_SUCCESS;
    }
    if (op == "pal_ctrl_w" && argc == 8) {
        std::uint32_t v = 0U;
        if (!mamediff_parse_hex(argv[7], 0xFFU, v)) return EXIT_FAILURE;
        write_palette_control_flag_in_work_ram(ram, static_cast<std::uint8_t>(v));
        return write_ram_out() ? EXIT_SUCCESS : EXIT_FAILURE;
    }
    if (op == "pal_ctrl_r" && argc == 7) {
        const std::uint8_t d0 = read_palette_control_flag_in_work_ram(ram);
        if (!write_ram_out()) return EXIT_FAILURE;
        std::cout << std::hex << "d0=" << static_cast<unsigned>(d0) << '\n';
        return EXIT_SUCCESS;
    }
    if (op == "pal_load_static" && argc == 8) {
        std::uint32_t tbl = 0U;
        if (!mamediff_parse_hex(argv[7], 0xFFFFFFU, tbl)) return EXIT_FAILURE;
        const auto res = load_static_palette_table_in_work_ram(ram, p1_rom, tbl);
        if (!res || !write_ram_out()) return EXIT_FAILURE;
        std::cout << "entries=" << res->entries_loaded << '\n';
        return EXIT_SUCCESS;
    }
    if (op == "pal_free_pinned" && argc == 7) {
        (void)free_pinned_palette_slots_in_work_ram(ram);
        return write_ram_out() ? EXIT_SUCCESS : EXIT_FAILURE;
    }
    if (op == "pal_fade_bak" && argc == 7) {
        backup_palette_rgb_fade_state_in_work_ram(ram);
        return write_ram_out() ? EXIT_SUCCESS : EXIT_FAILURE;
    }
    if (op == "pal_fade_rst" && argc == 7) {
        (void)restore_palette_rgb_fade_state_in_work_ram(ram);
        return write_ram_out() ? EXIT_SUCCESS : EXIT_FAILURE;
    }
    if (op == "pal_fade_act" && argc == 7) {
        const bool act = is_palette_rgb_fade_active_in_work_ram(ram);
        if (!write_ram_out()) return EXIT_FAILURE;
        std::cout << "carry=" << (act ? 1U : 0U) << '\n';
        return EXIT_SUCCESS;
    }
    if (op == "pal_slot_base" && argc == 9) {
        std::uint32_t slot = 0U, pal_id = 0U;
        if (!mamediff_parse_hex(argv[7], 0xFFFFU, slot) || !mamediff_parse_hex(argv[8], 0xFFFFU, pal_id)) return EXIT_FAILURE;
        const auto res = set_palette_slot_base_in_work_ram(
            ram, static_cast<std::uint16_t>(slot), static_cast<std::uint16_t>(pal_id));
        if (!res.valid || !write_ram_out()) return EXIT_FAILURE;
        return EXIT_SUCCESS;
    }
    return -1;
}

template <typename WriteRamFn>
static int handle_ladder_vehicle_mamediff(
    std::string_view op,
    int argc,
    char** argv,
    mslug2::recomp::CartridgeRam& ram,
    const std::vector<std::uint8_t>& p1_rom,
    WriteRamFn&& write_ram_out) {
    using namespace mslug2::recomp;
    if (op == "lad_clr_all" && argc == 7) {
        clear_all_ladder_tables_in_work_ram(ram);
        return write_ram_out() ? EXIT_SUCCESS : EXIT_FAILURE;
    }
    if (op == "lad_clr_buf" && argc == 7) {
        const std::uint32_t a0 = clear_ladder_write_buffer_in_work_ram(ram);
        if (!write_ram_out()) return EXIT_FAILURE;
        std::cout << std::hex << "a0=" << a0 << '\n';
        return EXIT_SUCCESS;
    }
    if (op == "lad_append" && argc == 11) {
        std::uint32_t tbl = 0U, actor = 0U, h = 0U, id = 0U;
        if (!mamediff_parse_hex(argv[7], 0xFFFFFFU, tbl) ||
            !mamediff_parse_hex(argv[8], 0xFFFFFFU, actor) ||
            !mamediff_parse_hex(argv[9], 0xFFU, h) ||
            !mamediff_parse_hex(argv[10], 0xFFU, id)) return EXIT_FAILURE;
        const auto res = append_ladder_table_entry_in_work_ram(
            ram, tbl, actor, static_cast<std::uint8_t>(h), static_cast<std::uint8_t>(id));
        if (!res.valid || !write_ram_out()) return EXIT_FAILURE;
        return EXIT_SUCCESS;
    }
    if (op == "lad_find_near" && argc == 10) {
        std::uint32_t tbl = 0U, sx = 0U, sy = 0U;
        if (!mamediff_parse_hex(argv[7], 0xFFFFFFU, tbl) ||
            !mamediff_parse_hex(argv[8], 0xFFFFFFFFU, sx) ||
            !mamediff_parse_hex(argv[9], 0xFFFFFFFFU, sy)) return EXIT_FAILURE;
        const auto res = find_nearest_ladder_in_work_ram(ram, tbl, sx, sy);
        if (!res.valid || !write_ram_out()) return EXIT_FAILURE;
        std::cout << std::hex << "a1=" << res.entry_address_a1 << '\n';
        return EXIT_SUCCESS;
    }
    if (op == "lad_find_id" && argc == 9) {
        std::uint32_t tbl = 0U, id = 0U;
        if (!mamediff_parse_hex(argv[7], 0xFFFFFFU, tbl) || !mamediff_parse_hex(argv[8], 0xFFU, id)) return EXIT_FAILURE;
        const std::uint32_t a1 = find_ladder_by_id_in_work_ram(ram, tbl, static_cast<std::uint8_t>(id));
        if (!write_ram_out()) return EXIT_FAILURE;
        std::cout << std::hex << "a1=" << a1 << '\n';
        return EXIT_SUCCESS;
    }
    if (argc < 8) return -1;
    std::uint32_t actor = 0U;
    if (!mamediff_parse_hex(argv[7], 0xFFFFFFU, actor)) return -1;
    if ((op == "lad_chk_cross" || op == "lad_chk_near") && argc == 8) {
        const auto res = (op == "lad_chk_cross")
            ? check_actor_ladder_crossing_in_work_ram(ram, actor)
            : check_actor_ladder_nearest_in_work_ram(ram, actor);
        if (!res.valid || !write_ram_out()) return EXIT_FAILURE;
        std::cout << std::hex
                  << "carry=0"
                  << " d0=" << static_cast<std::uint32_t>(res.id_or_neg_d0)
                  << " d1=" << static_cast<unsigned>(res.half_d1)
                  << " a1=" << res.entry_address_a1 << '\n';
        return EXIT_SUCCESS;
    }
    if (op == "lad_track" && argc == 9) {
        std::uint32_t id = 0U;
        if (!mamediff_parse_hex(argv[8], 0xFFU, id)) return EXIT_FAILURE;
        const auto res = track_actor_ladder_climb_in_work_ram(ram, actor, static_cast<std::uint8_t>(id));
        if (!res.valid || !write_ram_out()) return EXIT_FAILURE;
        std::cout << std::hex << "d0=" << res.remaining_height_d0 << '\n';
        return EXIT_SUCCESS;
    }
    if (op == "lad_spawn" && argc == 11) {
        std::uint32_t ox = 0U, oy = 0U, h = 0U;
        if (!mamediff_parse_hex(argv[8], 0xFFFFU, ox) ||
            !mamediff_parse_hex(argv[9], 0xFFFFU, oy) ||
            !mamediff_parse_hex(argv[10], 0xFFFFU, h)) return EXIT_FAILURE;
        const auto res = spawn_attached_ladder_actor_in_work_ram(
            ram, actor,
            static_cast<std::int16_t>(static_cast<std::uint16_t>(ox)),
            static_cast<std::int16_t>(static_cast<std::uint16_t>(oy)),
            static_cast<std::uint16_t>(h));
        if (!res.valid || !write_ram_out()) return EXIT_FAILURE;
        std::cout << std::hex << "spawned=" << (res.spawned ? 1U : 0U) << " child=" << res.child_address << '\n';
        return EXIT_SUCCESS;
    }
    if (op == "lad_init" && argc == 9) {
        bool attached = false;
        if (!mamediff_parse_bool(argv[8], attached)) return EXIT_FAILURE;
        const auto res = init_ladder_actor_in_work_ram(ram, actor, attached);
        if (!res.valid || !write_ram_out()) return EXIT_FAILURE;
        std::cout << std::hex << "next=" << res.next_handler << " despawned=" << (res.despawned ? 1U : 0U) << '\n';
        return EXIT_SUCCESS;
    }
    if (op == "lad_tick" && argc == 8) {
        const auto res = tick_ladder_actor_in_work_ram(ram, actor);
        if (!res.valid || !write_ram_out()) return EXIT_FAILURE;
        std::cout << std::hex << "next=" << res.next_handler << " despawned=" << (res.despawned ? 1U : 0U) << '\n';
        return EXIT_SUCCESS;
    }
    if ((op == "veh_sel_pitch" || op == "veh_sel_tilt") && argc == 9) {
        std::uint32_t tbl = 0U;
        if (!mamediff_parse_hex(argv[8], 0xFFFFFFU, tbl)) return EXIT_FAILURE;
        const auto ptr = (op == "veh_sel_pitch")
            ? select_vehicle_ptr_by_pitch_index_in_work_ram(ram, p1_rom, actor, tbl)
            : select_vehicle_ptr_by_tilt_bucket_in_work_ram(ram, p1_rom, actor, tbl);
        if (!ptr || !write_ram_out()) return EXIT_FAILURE;
        return EXIT_SUCCESS;
    }
    if (op == "veh_upd_pitch" && argc == 8) {
        const auto res = update_vehicle_pitch_state_and_anim_in_work_ram(ram, p1_rom, actor);
        if (!res.valid || !write_ram_out()) return EXIT_FAILURE;
        return EXIT_SUCCESS;
    }
    if ((op == "veh_phys_a" || op == "veh_phys_b") && argc == 9) {
        std::uint32_t p = 0U;
        if (!mamediff_parse_hex(argv[8], 0xFFFFU, p)) return EXIT_FAILURE;
        const auto res = (op == "veh_phys_a")
            ? step_vehicle_pitch_physics_a_in_work_ram(ram, actor, static_cast<std::uint16_t>(p))
            : step_vehicle_pitch_physics_b_in_work_ram(ram, actor, static_cast<std::uint16_t>(p));
        if (!res.valid || !write_ram_out()) return EXIT_FAILURE;
        return EXIT_SUCCESS;
    }
    return -1;
}

template <typename WriteRamFn>
static int handle_batch2b_mamediff(
    std::string_view op,
    int argc,
    char** argv,
    mslug2::recomp::CartridgeRam& ram,
    const std::vector<std::uint8_t>& p1_rom,
    const std::string& p2_path,
    WriteRamFn&& write_ram_out) {
    using namespace mslug2::recomp;
    const auto write_lspc_vram_out = [](const char* path, const std::vector<LspcVramWrite>& writes) -> bool {
        std::ofstream f{path, std::ios::binary | std::ios::trunc};
        if (!f.good()) return false;
        for (const auto& w : writes) {
            const std::uint8_t buf[4]{
                static_cast<std::uint8_t>(w.address >> 8U),
                static_cast<std::uint8_t>(w.address & 0xFFU),
                static_cast<std::uint8_t>(w.value >> 8U),
                static_cast<std::uint8_t>(w.value & 0xFFU),
            };
            f.write(reinterpret_cast<const char*>(buf), 4);
        }
        return f.good();
    };
    const auto write_fix_vram_out = [](const char* path, const std::vector<FixLayerClearWrite>& writes) -> bool {
        std::ofstream f{path, std::ios::binary | std::ios::trunc};
        if (!f.good()) return false;
        for (const auto& w : writes) {
            const std::uint8_t buf[4]{
                static_cast<std::uint8_t>(w.vram_address >> 8U),
                static_cast<std::uint8_t>(w.vram_address & 0xFFU),
                static_cast<std::uint8_t>(w.tile_word >> 8U),
                static_cast<std::uint8_t>(w.tile_word & 0xFFU),
            };
            f.write(reinterpret_cast<const char*>(buf), 4);
        }
        return f.good();
    };
    const auto resolve_addr_span = [&](std::uint32_t addr, std::span<const std::uint8_t>& out_span) -> bool {
        if (addr >= 0x100000U && addr < 0x110000U) {
            const std::size_t off = static_cast<std::size_t>(addr - 0x100000U);
            out_span = std::span<const std::uint8_t>(ram.bytes).subspan(off);
            return true;
        }
        if (addr < p1_rom.size()) {
            out_span = std::span<const std::uint8_t>(p1_rom).subspan(static_cast<std::size_t>(addr));
            return true;
        }
        return false;
    };

    if (op == "lspc_stage" && argc == 9) {
        std::uint32_t d5_lo = 0U;
        if (!mamediff_parse_hex(argv[8], 0xFFU, d5_lo)) return EXIT_FAILURE;
        std::vector<std::uint8_t> p2_rom;
        if (!load_full_p2_rom(p2_path, p2_rom)) return EXIT_FAILURE;
        const auto res = sort_and_stage_lspc_sprites_in_work_ram(ram, p2_rom, static_cast<std::uint8_t>(d5_lo));
        if (!res.valid || !write_ram_out() || !write_lspc_vram_out(argv[7], res.vram_writes)) return EXIT_FAILURE;
        std::cout << std::hex << "d5=" << static_cast<unsigned>(res.d5_low_byte_out) << '\n';
        return EXIT_SUCCESS;
    }
    if (op == "lspc_flush" && argc == 9) {
        std::uint32_t d5_lo = 0U;
        if (!mamediff_parse_hex(argv[8], 0xFFU, d5_lo)) return EXIT_FAILURE;
        std::vector<std::uint8_t> p2_rom;
        if (!load_full_p2_rom(p2_path, p2_rom)) return EXIT_FAILURE;
        const auto res = flush_lspc_sprites_vblank_in_work_ram(ram, p2_rom, static_cast<std::uint8_t>(d5_lo));
        if (!res.valid || !write_ram_out() || !write_lspc_vram_out(argv[7], res.vram_writes)) return EXIT_FAILURE;
        std::cout << std::hex << "carry=" << (res.carry_flushed ? 1U : 0U)
                  << " d5=" << static_cast<unsigned>(res.d5_low_byte_out) << '\n';
        return EXIT_SUCCESS;
    }
    if (op == "pal_vblank" && argc == 8) {
        auto banks = std::make_unique<NeoGeoPaletteBanks>();
        const auto res = flush_palette_vblank_in_work_ram(ram, *banks);
        (void)res;
        if (!write_ram_out()) return EXIT_FAILURE;
        std::ofstream pf{argv[7], std::ios::binary | std::ios::trunc};
        if (!pf.good()) return EXIT_FAILURE;
        for (const std::uint16_t w : banks->bank0) {
            const std::uint8_t b[2]{static_cast<std::uint8_t>(w >> 8U), static_cast<std::uint8_t>(w & 0xFFU)};
            pf.write(reinterpret_cast<const char*>(b), 2);
        }
        for (const std::uint16_t w : banks->bank1) {
            const std::uint8_t b[2]{static_cast<std::uint8_t>(w >> 8U), static_cast<std::uint8_t>(w & 0xFFU)};
            pf.write(reinterpret_cast<const char*>(b), 2);
        }
        pf.put(static_cast<char>(banks->active_bank));
        return pf.good() ? EXIT_SUCCESS : EXIT_FAILURE;
    }

    if (op == "fix_fill_rect" && argc == 12) {
        std::uint32_t vram = 0U, tile = 0U, w = 0U, h = 0U;
        if (!mamediff_parse_hex(argv[8], 0xFFFFU, vram) || !mamediff_parse_hex(argv[9], 0xFFFFU, tile) ||
            !mamediff_parse_hex(argv[10], 0xFFFFU, w) || !mamediff_parse_hex(argv[11], 0xFFFFU, h)) return EXIT_FAILURE;
        const auto plan = plan_fix_fill_rect(
            static_cast<std::uint16_t>(vram), static_cast<std::uint16_t>(tile),
            static_cast<std::uint16_t>(w), static_cast<std::uint16_t>(h));
        std::vector<FixLayerClearWrite> all_w = plan.writes;
        if (plan.wrote_tail_8200) all_w.push_back(FixLayerClearWrite{0x8200U, 0x0000U});
        if (!write_ram_out() || !write_fix_vram_out(argv[7], all_w)) return EXIT_FAILURE;
        std::cout << std::hex << "trapped=" << (plan.trapped ? 1U : 0U) << " d0=" << plan.next_vram_d0 << '\n';
        return EXIT_SUCCESS;
    }
    if (op == "fix_tile_block" && argc == 12) {
        std::uint32_t vram = 0U, tile = 0U, w = 0U, h = 0U;
        if (!mamediff_parse_hex(argv[8], 0xFFFFU, vram) || !mamediff_parse_hex(argv[9], 0xFFFFU, tile) ||
            !mamediff_parse_hex(argv[10], 0xFFFFU, w) || !mamediff_parse_hex(argv[11], 0xFFFFU, h)) return EXIT_FAILURE;
        const auto plan = plan_fix_draw_tile_block(
            static_cast<std::uint16_t>(vram), static_cast<std::uint16_t>(tile),
            static_cast<std::uint16_t>(w), static_cast<std::uint16_t>(h));
        if (!write_ram_out() || !write_fix_vram_out(argv[7], plan.writes)) return EXIT_FAILURE;
        std::cout << std::hex << "trapped=" << (plan.trapped ? 1U : 0U)
                  << " d0=" << plan.final_vram_d0 << " d1=" << plan.final_tile_d1 << '\n';
        return EXIT_SUCCESS;
    }
    if (op == "fix_char_ascii" && argc == 11) {
        std::uint32_t vram = 0U, attr = 0U, ch = 0U;
        if (!mamediff_parse_hex(argv[8], 0xFFFFU, vram) || !mamediff_parse_hex(argv[9], 0xFFFFU, attr) ||
            !mamediff_parse_hex(argv[10], 0xFFU, ch)) return EXIT_FAILURE;
        const auto plan = plan_fix_draw_char_ascii(
            static_cast<std::uint16_t>(vram), static_cast<std::uint16_t>(attr), static_cast<std::uint8_t>(ch));
        std::vector<FixLayerClearWrite> w{FixLayerClearWrite{plan.vram_address, plan.tile_word}};
        if (!write_ram_out() || !write_fix_vram_out(argv[7], w)) return EXIT_FAILURE;
        std::cout << std::hex << "d0=" << plan.next_vram_d0 << '\n';
        return EXIT_SUCCESS;
    }
    if ((op == "fix_hex_pad" || op == "fix_hex_pad_def") && argc == 13) {
        std::uint32_t src_addr = 0U, vram = 0U, attr = 0U, nz = 0U, digits = 0U;
        if (!mamediff_parse_hex(argv[8], 0xFFFFFFU, src_addr) || !mamediff_parse_hex(argv[9], 0xFFFFU, vram) ||
            !mamediff_parse_hex(argv[10], 0xFFFFU, attr) || !mamediff_parse_hex(argv[11], 0xFFU, nz) ||
            !mamediff_parse_hex(argv[12], 0xFFFFU, digits)) return EXIT_FAILURE;
        std::span<const std::uint8_t> src;
        if (!resolve_addr_span(src_addr, src)) return EXIT_FAILURE;
        const auto plan = (op == "fix_hex_pad")
            ? plan_fix_draw_hex_digits_space_padded(p1_rom, src, static_cast<std::uint16_t>(vram),
                  static_cast<std::uint16_t>(attr), static_cast<std::uint8_t>(nz), static_cast<std::uint16_t>(digits))
            : plan_fix_draw_hex_digits_space_padded_default(p1_rom, src, static_cast<std::uint16_t>(vram),
                  static_cast<std::uint16_t>(attr), static_cast<std::uint8_t>(nz), static_cast<std::uint16_t>(digits));
        if (!plan || !write_ram_out() || !write_fix_vram_out(argv[7], plan->writes)) return EXIT_FAILURE;
        std::cout << std::hex << "d0=" << plan->next_vram_d0 << " a0=" << (src_addr + plan->next_source_offset) << '\n';
        return EXIT_SUCCESS;
    }
    if ((op == "fix_hex_cmp" || op == "fix_hex_cmp_def") && argc == 12) {
        std::uint32_t src_addr = 0U, vram = 0U, attr = 0U, digits = 0U;
        if (!mamediff_parse_hex(argv[8], 0xFFFFFFU, src_addr) || !mamediff_parse_hex(argv[9], 0xFFFFU, vram) ||
            !mamediff_parse_hex(argv[10], 0xFFFFU, attr) || !mamediff_parse_hex(argv[11], 0xFFFFU, digits)) return EXIT_FAILURE;
        std::span<const std::uint8_t> src;
        if (!resolve_addr_span(src_addr, src)) return EXIT_FAILURE;
        const auto plan = (op == "fix_hex_cmp")
            ? plan_fix_draw_hex_digits_compact(p1_rom, src, static_cast<std::uint16_t>(vram),
                  static_cast<std::uint16_t>(attr), static_cast<std::uint16_t>(digits))
            : plan_fix_draw_hex_digits_compact_default(p1_rom, src, static_cast<std::uint16_t>(vram),
                  static_cast<std::uint16_t>(attr), static_cast<std::uint16_t>(digits));
        if (!plan || !write_ram_out() || !write_fix_vram_out(argv[7], plan->writes)) return EXIT_FAILURE;
        const std::uint32_t d0_ret =
            (static_cast<std::uint32_t>(plan->next_vram_d0) << 16U) |
            (plan->writes.empty() ? 0U : static_cast<std::uint32_t>(plan->writes.back().tile_word));
        std::cout << std::hex << "d0=" << d0_ret << " a0=" << (src_addr + plan->next_source_offset) << '\n';
        return EXIT_SUCCESS;
    }
    if ((op == "fix_dec_pad" || op == "fix_dec_cmp") && argc == 13) {
        std::uint32_t val = 0U, vram = 0U, attr = 0U, nz = 0U, digits = 0U;
        if (!mamediff_parse_hex(argv[8], 0xFFFFU, val) || !mamediff_parse_hex(argv[9], 0xFFFFU, vram) ||
            !mamediff_parse_hex(argv[10], 0xFFFFU, attr) || !mamediff_parse_hex(argv[11], 0xFFU, nz) ||
            !mamediff_parse_hex(argv[12], 0xFFFFU, digits)) return EXIT_FAILURE;
        const auto plan = (op == "fix_dec_pad")
            ? plan_fix_draw_u16_dec_space_padded(p1_rom, static_cast<std::uint16_t>(val),
                  static_cast<std::uint16_t>(vram), static_cast<std::uint16_t>(attr),
                  static_cast<std::uint8_t>(nz), static_cast<std::uint16_t>(digits))
            : plan_fix_draw_u16_dec_compact(p1_rom, static_cast<std::uint16_t>(val),
                  static_cast<std::uint16_t>(vram), static_cast<std::uint16_t>(attr),
                  static_cast<std::uint8_t>(nz), static_cast<std::uint16_t>(digits));
        if (!plan || !write_ram_out() || !write_fix_vram_out(argv[7], plan->writes)) return EXIT_FAILURE;
        std::cout << std::hex << "d0=" << plan->next_vram_d0 << '\n';
        return EXIT_SUCCESS;
    }
    if (op == "fix_ext_hex" && argc == 11) {
        std::uint32_t src_addr = 0U, digits = 0U, pos = 0U, zpad = 0U;
        if (!mamediff_parse_hex(argv[7], 0xFFFFFFU, src_addr) || !mamediff_parse_hex(argv[8], 0xFFFFU, digits) ||
            !mamediff_parse_hex(argv[9], 0xFFFFU, pos) || !mamediff_parse_hex(argv[10], 0xFFU, zpad)) return EXIT_FAILURE;
        std::span<const std::uint8_t> src;
        if (!resolve_addr_span(src_addr, src)) return EXIT_FAILURE;
        const auto ch = extract_fix_hex_digit_char(
            p1_rom, src, static_cast<std::uint16_t>(digits),
            static_cast<std::uint16_t>(pos), static_cast<std::uint8_t>(zpad));
        if (!ch || !write_ram_out()) return EXIT_FAILURE;
        std::cout << std::hex << "d2=" << static_cast<unsigned>(*ch) << '\n';
        return EXIT_SUCCESS;
    }
    if (op == "fix_parse_dec" && argc == 8) {
        std::uint32_t src_addr = 0U;
        if (!mamediff_parse_hex(argv[7], 0xFFFFFFU, src_addr)) return EXIT_FAILURE;
        std::span<const std::uint8_t> src;
        if (!resolve_addr_span(src_addr, src)) return EXIT_FAILURE;
        const auto res = parse_fix_unsigned_decimal_u16(src, 0U);
        if (!write_ram_out()) return EXIT_FAILURE;
        std::cout << std::hex << "d7=" << res.value_d7 << " a0=" << (src_addr + res.next_offset) << '\n';
        return EXIT_SUCCESS;
    }
    if (op == "fix_read_esc" && argc == 11) {
        std::uint32_t src_addr = 0U, vram = 0U, attr = 0U, line = 0U;
        if (!mamediff_parse_hex(argv[7], 0xFFFFFFU, src_addr) || !mamediff_parse_hex(argv[8], 0xFFFFU, vram) ||
            !mamediff_parse_hex(argv[9], 0xFFFFU, attr) || !mamediff_parse_hex(argv[10], 0xFFFFU, line)) return EXIT_FAILURE;
        std::span<const std::uint8_t> src;
        if (!resolve_addr_span(src_addr, src)) return EXIT_FAILURE;
        const auto res = read_fix_escaped_char(
            src, FixEscapedCharState{0U, static_cast<std::uint16_t>(vram),
                                     static_cast<std::uint16_t>(line), static_cast<std::uint16_t>(attr)});
        if (!res.valid || !write_ram_out()) return EXIT_FAILURE;
        std::cout << std::hex << "trapped=" << (res.trapped ? 1U : 0U)
                  << " d2=" << static_cast<unsigned>(res.ch_d2)
                  << " d0=" << res.state.vram_d0
                  << " d1=" << res.state.attr_d1
                  << " d3=" << res.state.line_start_d3
                  << " a0=" << (src_addr + res.state.offset) << '\n';
        return EXIT_SUCCESS;
    }
    if (op == "fix_esc_strlen" && argc == 8) {
        std::uint32_t src_addr = 0U;
        if (!mamediff_parse_hex(argv[7], 0xFFFFFFU, src_addr)) return EXIT_FAILURE;
        std::span<const std::uint8_t> src;
        if (!resolve_addr_span(src_addr, src)) return EXIT_FAILURE;
        const auto len = compute_fix_escaped_strlen(src, 0U);
        if (!len || !write_ram_out()) return EXIT_FAILURE;
        std::cout << std::hex << "d0=" << *len << '\n';
        return EXIT_SUCCESS;
    }
    if ((op == "fix_esc_str_def" || op == "fix_esc_str_cb") && argc == 11) {
        std::uint32_t src_addr = 0U, vram = 0U, attr = 0U;
        if (!mamediff_parse_hex(argv[8], 0xFFFFFFU, src_addr) || !mamediff_parse_hex(argv[9], 0xFFFFU, vram) ||
            !mamediff_parse_hex(argv[10], 0xFFFFU, attr)) return EXIT_FAILURE;
        std::span<const std::uint8_t> src;
        if (!resolve_addr_span(src_addr, src)) return EXIT_FAILURE;
        const auto plan = (op == "fix_esc_str_def")
            ? plan_fix_draw_escaped_string_default(src, 0U, static_cast<std::uint16_t>(vram), static_cast<std::uint16_t>(attr))
            : plan_fix_draw_escaped_string_with_callback(src, 0U, static_cast<std::uint16_t>(vram), static_cast<std::uint16_t>(attr));
        if (!plan.valid || !write_ram_out() || !write_fix_vram_out(argv[7], plan.writes)) return EXIT_FAILURE;
        std::cout << std::hex << "d0=" << plan.next_vram_d0
                  << " d1=" << plan.final_attr_d1
                  << " d3=" << plan.final_line_start_d3 << '\n';
        return EXIT_SUCCESS;
    }
    if (op == "fix_esc_str_pad" && argc == 12) {
        std::uint32_t src_addr = 0U, vram = 0U, attr = 0U, min_w = 0U;
        if (!mamediff_parse_hex(argv[8], 0xFFFFFFU, src_addr) || !mamediff_parse_hex(argv[9], 0xFFFFU, vram) ||
            !mamediff_parse_hex(argv[10], 0xFFFFU, attr) || !mamediff_parse_hex(argv[11], 0xFFFFU, min_w)) return EXIT_FAILURE;
        std::span<const std::uint8_t> src;
        if (!resolve_addr_span(src_addr, src)) return EXIT_FAILURE;
        const auto plan = plan_fix_draw_escaped_string_padded(
            src, 0U, static_cast<std::uint16_t>(vram), static_cast<std::uint16_t>(attr), static_cast<std::uint16_t>(min_w));
        if (!plan.valid || !write_ram_out() || !write_fix_vram_out(argv[7], plan.writes)) return EXIT_FAILURE;
        std::cout << std::hex << "d0=" << plan.next_vram_d0
                  << " d1=" << plan.final_attr_d1
                  << " d3=" << plan.final_line_start_d3 << '\n';
        return EXIT_SUCCESS;
    }
    if (op == "fix_printf_init" && argc == 13) {
        std::uint32_t ctx = 0U, vram = 0U, attr = 0U, fmt = 0U, cb = 0U, args = 0U;
        if (!mamediff_parse_hex(argv[7], 0xFFFFFFU, ctx) || !mamediff_parse_hex(argv[8], 0xFFFFU, vram) ||
            !mamediff_parse_hex(argv[9], 0xFFFFU, attr) || !mamediff_parse_hex(argv[10], 0xFFFFFFU, fmt) ||
            !mamediff_parse_hex(argv[11], 0xFFFFFFU, cb) || !mamediff_parse_hex(argv[12], 0xFFFFFFU, args)) return EXIT_FAILURE;
        if (!init_fix_printf_context_in_work_ram(
                ram, ctx, static_cast<std::uint16_t>(vram), static_cast<std::uint16_t>(attr), fmt, cb, args) ||
            !write_ram_out()) return EXIT_FAILURE;
        return EXIT_SUCCESS;
    }
    if (op == "fix_printf_step" && argc == 9) {
        std::uint32_t ctx = 0U;
        if (!mamediff_parse_hex(argv[8], 0xFFFFFFU, ctx)) return EXIT_FAILURE;
        const auto step = step_fix_printf_char_in_work_ram(ram, p1_rom, ctx);
        std::vector<FixLayerClearWrite> w;
        if (step.emitted) w.push_back(step.write);
        if (!write_ram_out() || !write_fix_vram_out(argv[7], w)) return EXIT_FAILURE;
        std::cout << "carry=" << (step.done_carry ? 1U : 0U) << '\n';
        return EXIT_SUCCESS;
    }
    if (op == "fix_printf_run" && argc == 13) {
        std::uint32_t vram = 0U, attr = 0U, fmt = 0U, cb = 0U, args = 0U;
        if (!mamediff_parse_hex(argv[8], 0xFFFFU, vram) || !mamediff_parse_hex(argv[9], 0xFFFFU, attr) ||
            !mamediff_parse_hex(argv[10], 0xFFFFFFU, fmt) || !mamediff_parse_hex(argv[11], 0xFFFFFFU, cb) ||
            !mamediff_parse_hex(argv[12], 0xFFFFFFU, args)) return EXIT_FAILURE;
        const auto plan = run_fix_printf_default_in_work_ram(
            ram, p1_rom, static_cast<std::uint16_t>(vram), static_cast<std::uint16_t>(attr), fmt, cb, args);
        if (!plan.valid || !write_ram_out() || !write_fix_vram_out(argv[7], plan.writes)) return EXIT_FAILURE;
        std::cout << std::hex << "d0=" << plan.next_vram_d0
                  << " d1=" << plan.final_attr_d1
                  << " d3=" << plan.final_line_start_d3 << '\n';
        return EXIT_SUCCESS;
    }
    if (op == "fix_init_pal" && argc == 7) {
        const auto res = init_fix_static_palettes_in_work_ram(ram, p1_rom);
        if (!res.valid || !write_ram_out()) return EXIT_FAILURE;
        return EXIT_SUCCESS;
    }
    if (op == "fix_ext_char" && argc == 12) {
        std::uint32_t vram = 0U, pal = 0U, ch = 0U, tail = 0U;
        if (!mamediff_parse_hex(argv[8], 0xFFFFU, vram) || !mamediff_parse_hex(argv[9], 0xFFFFU, pal) ||
            !mamediff_parse_hex(argv[10], 0xFFU, ch) || !mamediff_parse_hex(argv[11], 0xFFFFFFU, tail)) return EXIT_FAILURE;
        std::span<const std::uint8_t> tail_span;
        if (!resolve_addr_span(tail, tail_span)) return EXIT_FAILURE;
        const auto plan = plan_fix_draw_extended_char(
            p1_rom, static_cast<std::uint16_t>(vram), static_cast<std::uint16_t>(pal),
            static_cast<std::uint8_t>(ch), tail_span);
        if (!plan.valid || !write_ram_out() || !write_fix_vram_out(argv[7], plan.writes)) return EXIT_FAILURE;
        std::cout << std::hex << "d0=" << plan.next_vram_d0
                  << " d1=" << plan.effective_palette_d1
                  << " a0=" << (tail + plan.next_string_offset) << '\n';
        return EXIT_SUCCESS;
    }
    if (op == "fix_jp_str" && argc == 11) {
        std::uint32_t vram = 0U, attr = 0U, str_addr = 0U;
        if (!mamediff_parse_hex(argv[8], 0xFFFFU, vram) || !mamediff_parse_hex(argv[9], 0xFFFFU, attr) ||
            !mamediff_parse_hex(argv[10], 0xFFFFFFU, str_addr)) return EXIT_FAILURE;
        std::span<const std::uint8_t> s;
        if (!resolve_addr_span(str_addr, s)) return EXIT_FAILURE;
        const auto plan = plan_fix_draw_japanese_string(
            p1_rom, static_cast<std::uint16_t>(vram), static_cast<std::uint16_t>(attr), s);
        if (!plan || !plan->valid || !write_ram_out() || !write_fix_vram_out(argv[7], plan->writes)) return EXIT_FAILURE;
        std::cout << std::hex << "d0=" << plan->next_vram_d0
                  << " d1=" << plan->final_attr_d1
                  << " d3=" << plan->final_line_start_d3 << '\n';
        return EXIT_SUCCESS;
    }

    if (op == "menu_erase_cursor" && argc == 8) {
        const auto plan = plan_menu_erase_cursor_arrow_in_work_ram(ram);
        std::vector<FixLayerClearWrite> w;
        if (plan.erased) {
            const auto cw0 = plan_fix_draw_char_ascii(plan.saved_vram_d0, plan.attr_d1, plan.char_d2);
            const auto cw1 = plan_fix_draw_char_ascii(cw0.next_vram_d0, plan.attr_d1, plan.char_d2);
            w.push_back(FixLayerClearWrite{cw0.vram_address, cw0.tile_word});
            w.push_back(FixLayerClearWrite{cw1.vram_address, cw1.tile_word});
        }
        if (!write_ram_out() || !write_fix_vram_out(argv[7], w)) return EXIT_FAILURE;
        return EXIT_SUCCESS;
    }
    if (op == "menu_draw_cursor" && argc == 8) {
        const auto plan = plan_menu_draw_cursor_arrow_in_work_ram(ram);
        std::vector<FixLayerClearWrite> w;
        if (plan.valid) {
            const auto blk = plan_fix_draw_tile_block(plan.vram_d0, plan.tile_attr_d1, plan.width_d2, plan.height_d3);
            w = blk.writes;
        }
        if (!write_ram_out() || !write_fix_vram_out(argv[7], w)) return EXIT_FAILURE;
        return EXIT_SUCCESS;
    }
    if (op == "menu_resolve_item" && argc == 8) {
        std::uint32_t win = 0U;
        if (!mamediff_parse_hex(argv[7], 0xFFFFFFU, win)) return EXIT_FAILURE;
        const auto res = resolve_menu_selected_item_entry_in_work_ram(ram, win);
        if (!res || !write_ram_out()) return EXIT_FAILURE;
        std::cout << std::hex << "a3=" << *res << '\n';
        return EXIT_SUCCESS;
    }
    if (op == "menu_dispatch_cb" && argc == 8) {
        std::uint32_t item = 0U;
        if (!mamediff_parse_hex(argv[7], 0xFFFFFFU, item)) return EXIT_FAILURE;
        const auto res = plan_menu_item_callback_dispatch(p1_rom, item);
        if (!res.valid || !write_ram_out()) return EXIT_FAILURE;
        std::cout << std::hex << "dispatched=" << (res.dispatched ? 1U : 0U) << " handler=" << res.handler_address << '\n';
        return EXIT_SUCCESS;
    }
    if (op == "menu_draw_border" && argc == 8) {
        const auto plan = plan_menu_draw_window_border_in_work_ram(ram);
        if (!plan.valid || !write_ram_out() || !write_fix_vram_out(argv[7], plan.writes)) return EXIT_FAILURE;
        return EXIT_SUCCESS;
    }
    if (op == "menu_draw_pbox" && argc == 9) {
        std::uint32_t h = 0U;
        if (!mamediff_parse_hex(argv[8], 0xFFU, h)) return EXIT_FAILURE;
        const auto plan = plan_menu_draw_partial_box_in_work_ram(ram, static_cast<std::uint8_t>(h));
        if (!plan.valid || !write_ram_out() || !write_fix_vram_out(argv[7], plan.writes)) return EXIT_FAILURE;
        return EXIT_SUCCESS;
    }
    if (op == "menu_draw_items" && argc == 8) {
        const auto plan = plan_menu_draw_window_items_in_work_ram(ram, p1_rom);
        if (!plan.valid || !write_ram_out() || !write_fix_vram_out(argv[7], plan.divider_writes)) return EXIT_FAILURE;
        return EXIT_SUCCESS;
    }
    if (op == "menu_clear_rect" && argc == 8) {
        const auto plan = plan_menu_clear_window_fix_rect_in_work_ram(ram);
        if (!plan || !write_ram_out() || !write_fix_vram_out(argv[7], plan->writes)) return EXIT_FAILURE;
        return EXIT_SUCCESS;
    }
    if (op == "menu_get_origin" && argc == 7) {
        const auto orig = get_menu_window_origin_in_work_ram(ram);
        if (!orig || !write_ram_out()) return EXIT_FAILURE;
        std::cout << std::hex << "d0=" << static_cast<unsigned>(orig->col)
                  << " d1=" << static_cast<unsigned>(orig->row) << '\n';
        return EXIT_SUCCESS;
    }
    if (op == "menu_get_cursor" && argc == 7) {
        const auto pos = get_menu_cursor_pos_and_item_ptr_in_work_ram(ram, p1_rom);
        if (!pos.valid || !write_ram_out()) return EXIT_FAILURE;
        std::cout << std::hex << "d0=" << static_cast<unsigned>(pos.col_d0)
                  << " d1=" << static_cast<unsigned>(pos.row_d1)
                  << " d2=" << static_cast<unsigned>(pos.cursor_d2)
                  << " a0=" << pos.item_label_ptr_a0 << '\n';
        return EXIT_SUCCESS;
    }
    if (op == "menu_get_pal" && argc == 7) {
        const std::uint16_t d1 = get_menu_active_palette_word_in_work_ram(ram);
        if (!write_ram_out()) return EXIT_FAILURE;
        std::cout << std::hex << "d1=" << d1 << '\n';
        return EXIT_SUCCESS;
    }
    if (op == "menu_set_mask" && argc == 8) {
        std::uint32_t m = 0U;
        if (!mamediff_parse_hex(argv[7], 0xFFU, m) ||
            !set_menu_input_mask_in_work_ram(ram, static_cast<std::uint8_t>(m)) ||
            !write_ram_out()) return EXIT_FAILURE;
        return EXIT_SUCCESS;
    }
    if (op == "menu_def_cancel" && argc == 8) {
        std::uint32_t ev = 0U;
        if (!mamediff_parse_hex(argv[7], 0xFFFFU, ev)) return EXIT_FAILURE;
        (void)handle_menu_default_cancel_in_work_ram(ram, static_cast<std::uint16_t>(ev));
        return write_ram_out() ? EXIT_SUCCESS : EXIT_FAILURE;
    }
    if (op == "menu_set_cancel" && argc == 8) {
        std::uint32_t idx = 0U;
        if (!mamediff_parse_hex(argv[7], 0xFFU, idx) ||
            !set_menu_cancel_item_index_in_work_ram(ram, static_cast<std::uint8_t>(idx)) ||
            !write_ram_out()) return EXIT_FAILURE;
        return EXIT_SUCCESS;
    }
    if (op == "menu_clip_guard" && argc == 8) {
        std::uint32_t vram = 0U;
        if (!mamediff_parse_hex(argv[7], 0xFFFFU, vram)) return EXIT_FAILURE;
        const auto res = plan_menu_clip_fix_vram_write_guard_in_work_ram(ram, static_cast<std::uint16_t>(vram));
        if (!write_ram_out()) return EXIT_FAILURE;
        std::cout << std::hex << "skip=" << (res.occluded_skip ? 1U : 0U) << " cb=" << res.callback_address << '\n';
        return EXIT_SUCCESS;
    }
    if (op == "menu_is_occluded" && argc == 8) {
        std::uint32_t vram = 0U;
        if (!mamediff_parse_hex(argv[7], 0xFFFFU, vram)) return EXIT_FAILURE;
        const bool occ = is_menu_fix_vram_cell_occluded_in_work_ram(ram, static_cast<std::uint16_t>(vram));
        if (!write_ram_out()) return EXIT_FAILURE;
        std::cout << "carry=" << (occ ? 1U : 0U) << '\n';
        return EXIT_SUCCESS;
    }
    if (op == "menu_set_cb" && argc == 8) {
        std::uint32_t cb = 0U;
        if (!mamediff_parse_hex(argv[7], 0xFFFFFFU, cb)) return EXIT_FAILURE;
        set_menu_char_draw_callback_in_work_ram(ram, cb);
        return write_ram_out() ? EXIT_SUCCESS : EXIT_FAILURE;
    }
    if ((op == "menu_reset_push" || op == "menu_push") && argc == 10) {
        std::uint32_t tbl = 0U, col = 0U, row = 0U;
        if (!mamediff_parse_hex(argv[7], 0xFFFFFFU, tbl) || !mamediff_parse_hex(argv[8], 0xFFU, col) ||
            !mamediff_parse_hex(argv[9], 0xFFU, row)) return EXIT_FAILURE;
        const auto res = (op == "menu_reset_push")
            ? reset_and_push_menu_window_in_work_ram(
                  ram, p1_rom, tbl, static_cast<std::uint8_t>(col), static_cast<std::uint8_t>(row))
            : push_menu_window_in_work_ram(
                  ram, p1_rom, tbl, static_cast<std::uint8_t>(col), static_cast<std::uint8_t>(row));
        if ((!res.pushed && !res.overflow) || !write_ram_out()) return EXIT_FAILURE;
        return EXIT_SUCCESS;
    }
    if (op == "menu_close_top" && argc == 7) {
        (void)close_top_menu_window_in_work_ram(ram);
        return write_ram_out() ? EXIT_SUCCESS : EXIT_FAILURE;
    }
    if (op == "menu_step_cursor" && argc == 7) {
        const auto res = step_menu_cursor_in_work_ram(ram, p1_rom);
        if (!res.valid || !write_ram_out()) return EXIT_FAILURE;
        return EXIT_SUCCESS;
    }
    if (op == "menu_set_cursor" && argc == 8) {
        std::uint32_t idx = 0U;
        if (!mamediff_parse_hex(argv[7], 0xFFU, idx)) return EXIT_FAILURE;
        const auto res = set_menu_cursor_index_in_work_ram(ram, p1_rom, static_cast<std::uint8_t>(idx));
        if (!res.valid || !write_ram_out()) return EXIT_FAILURE;
        return EXIT_SUCCESS;
    }
    if (op == "menu_frame_tick" && argc == 7) {
        const auto res = tick_menu_frame_in_work_ram(ram, p1_rom);
        if (!write_ram_out()) return EXIT_FAILURE;
        std::cout << std::hex << "d0=" << res.return_d0 << '\n';
        return EXIT_SUCCESS;
    }
    return -1;
}

template <typename WriteRamFn>
static int handle_combat_mamediff(
    std::string_view op,
    int argc,
    char** argv,
    mslug2::recomp::CartridgeRam& ram,
    const std::vector<std::uint8_t>& p1_rom,
    const std::vector<std::uint8_t>& p2_tables,
    WriteRamFn&& write_ram_out) {
    using namespace mslug2::recomp;
    if (op == "combat_init" && argc == 7) {
        init_combat_system_in_work_ram(ram);
        return write_ram_out() ? EXIT_SUCCESS : EXIT_FAILURE;
    }
    if (op == "combat_tick" && argc == 7) {
        const auto res = tick_combat_system_frame_in_work_ram(ram);
        if (!res.valid || !write_ram_out()) return EXIT_FAILURE;
        std::cout << std::hex << "cursor=" << res.next_density_cursor << '\n';
        return EXIT_SUCCESS;
    }
    if (op == "combat_req_smart_bomb" && argc == 7) {
        request_combat_smart_bomb_in_work_ram(ram);
        return write_ram_out() ? EXIT_SUCCESS : EXIT_FAILURE;
    }
    if (op == "combat_req_freeze" && argc == 7) {
        request_combat_freeze_in_work_ram(ram);
        return write_ram_out() ? EXIT_SUCCESS : EXIT_FAILURE;
    }
    if (op == "combat_is_freeze" && argc == 7) {
        const bool active = is_combat_freeze_active_in_work_ram(ram);
        if (!write_ram_out()) return EXIT_FAILURE;
        std::cout << "carry=" << (active ? 1U : 0U) << '\n';
        return EXIT_SUCCESS;
    }
    if (op == "combat_or_bitmask" && argc == 8) {
        std::uint32_t mask_a1 = 0U;
        if (!mamediff_parse_hex(argv[7], 0xFFFFFFU, mask_a1)) return EXIT_FAILURE;
        if (!or_combat_spatial_bitmask_in_work_ram(ram, mask_a1) || !write_ram_out()) return EXIT_FAILURE;
        return EXIT_SUCCESS;
    }
    if (op == "density_sample" && argc == 9) {
        std::uint32_t x_d0 = 0U, y_d1 = 0U;
        if (!mamediff_parse_hex(argv[7], 0xFFFFU, x_d0) || !mamediff_parse_hex(argv[8], 0xFFFFU, y_d1)) return EXIT_FAILURE;
        const std::uint16_t d0 = sample_spatial_density_grid_in_work_ram(
            ram, static_cast<std::uint16_t>(x_d0), static_cast<std::uint16_t>(y_d1));
        if (!write_ram_out()) return EXIT_FAILURE;
        std::cout << std::hex << "d0=" << d0 << '\n';
        return EXIT_SUCCESS;
    }
    if (argc < 8) return -1;
    std::uint32_t actor = 0U;
    if (!mamediff_parse_hex(argv[7], 0xFFFFFFU, actor)) return -1;
    if (op == "combat_test_bitmask" && argc == 13) {
        std::uint32_t bx = 0U, by = 0U, bw = 0U, bh = 0U, bm = 0U;
        if (!mamediff_parse_hex(argv[8], 0xFFFFU, bx) ||
            !mamediff_parse_hex(argv[9], 0xFFFFU, by) ||
            !mamediff_parse_hex(argv[10], 0xFFFFU, bw) ||
            !mamediff_parse_hex(argv[11], 0xFFFFU, bh) ||
            !mamediff_parse_hex(argv[12], 0xFFFFFFU, bm)) return EXIT_FAILURE;
        const bool hit = test_combat_box_against_spatial_bitmask_in_work_ram(
            ram, actor,
            static_cast<std::int16_t>(static_cast<std::uint16_t>(bx)),
            static_cast<std::int16_t>(static_cast<std::uint16_t>(by)),
            static_cast<std::int16_t>(static_cast<std::uint16_t>(bw)),
            static_cast<std::int16_t>(static_cast<std::uint16_t>(bh)),
            bm);
        if (!write_ram_out()) return EXIT_FAILURE;
        std::cout << "carry=" << (hit ? 1U : 0U) << '\n';
        return EXIT_SUCCESS;
    }
    if (op == "combat_apply_attack" && argc == 11) {
        std::uint32_t atk_a0 = 0U, sub_a3 = 0U, slot_a2 = 0U;
        if (!mamediff_parse_hex(argv[8], 0xFFFFFFU, atk_a0) ||
            !mamediff_parse_hex(argv[9], 0xFFFFFFU, sub_a3) ||
            !mamediff_parse_hex(argv[10], 0xFFFFFFU, slot_a2)) return EXIT_FAILURE;
        const auto res = apply_combat_attack_to_hurtbox_slot_in_work_ram(
            ram, p1_rom, p2_tables, actor, atk_a0, sub_a3, slot_a2);
        if (!res.valid || !write_ram_out()) return EXIT_FAILURE;
        std::cout << std::hex << "d7=" << (static_cast<std::uint32_t>(res.outcome_d7) & 0xFFU)
                  << " killed=" << (res.killed ? 1U : 0U) << '\n';
        return EXIT_SUCCESS;
    }
    if (op == "combat_dispatch_attack" && argc == 9) {
        std::uint32_t atk_a0 = 0U;
        if (!mamediff_parse_hex(argv[8], 0xFFFFFFU, atk_a0)) return EXIT_FAILURE;
        const auto res = dispatch_combat_actor_attack_in_work_ram(ram, p1_rom, p2_tables, actor, atk_a0);
        if (!res.valid || !write_ram_out()) return EXIT_FAILURE;
        std::cout << std::hex << "d0=" << res.max_hit_class_d0 << " a0=" << res.max_hp_target_a0 << '\n';
        return EXIT_SUCCESS;
    }
    if (op == "combat_smart_bomb_check" && argc == 9) {
        std::uint32_t dt = 0U;
        if (!mamediff_parse_hex(argv[8], 0xFFU, dt)) return EXIT_FAILURE;
        const bool killed = check_combat_smart_bomb_kill_in_work_ram(ram, actor, static_cast<std::uint8_t>(dt));
        if (!write_ram_out()) return EXIT_FAILURE;
        std::cout << "carry=" << (killed ? 1U : 0U) << '\n';
        return EXIT_SUCCESS;
    }
    if (op == "combat_mark_hit" && argc == 8) {
        if (!mark_combat_actor_hit_flag_in_work_ram(ram, actor) || !write_ram_out()) return EXIT_FAILURE;
        return EXIT_SUCCESS;
    }
    if (op == "combat_reg_hurtboxes" && argc == 8) {
        const auto res = register_combat_actor_hurtboxes_in_work_ram(ram, p1_rom, actor);
        if (!res.valid || !write_ram_out()) return EXIT_FAILURE;
        std::cout << "carry=" << (res.trapped ? 1U : 0U) << '\n';
        return EXIT_SUCCESS;
    }
    if (op == "interaction_reg" && argc == 9) {
        std::uint32_t desc_a0 = 0U;
        if (!mamediff_parse_hex(argv[8], 0xFFFFFFU, desc_a0)) return EXIT_FAILURE;
        const auto res = register_interaction_registry_actor_in_work_ram(ram, actor, desc_a0);
        if (!res.valid || !write_ram_out()) return EXIT_FAILURE;
        return EXIT_SUCCESS;
    }
    if (op == "density_splat" && argc == 8) {
        const auto res = splat_actor_into_spatial_density_grid_in_work_ram(ram, actor);
        if (!res.valid || !write_ram_out()) return EXIT_FAILURE;
        std::cout << "splatted=" << (res.splatted ? 1U : 0U) << '\n';
        return EXIT_SUCCESS;
    }
    return -1;
}

template <typename WriteRamFn>
static int handle_title_logo_mamediff(
    std::string_view op,
    int argc,
    char** argv,
    mslug2::recomp::CartridgeRam& ram,
    const std::vector<std::uint8_t>& p1_rom,
    const std::string& p2_path,
    WriteRamFn&& write_ram_out) {
    using namespace mslug2::recomp;
    if (argc < 8) return -1;
    std::uint32_t actor = 0U;
    if (!mamediff_parse_hex(argv[7], 0xFFFFFFU, actor)) return -1;
    if (op == "tl_scene_init" && argc == 8) {
        const auto res = init_title_logo_scene_in_work_ram(ram, p1_rom, actor);
        if (!res.valid || !write_ram_out()) return EXIT_FAILURE;
        std::cout << std::hex << "next=" << res.first_tick.next_handler << '\n';
        return EXIT_SUCCESS;
    }
    if (op == "tl_scene_spawn" && argc == 8) {
        const auto res = tick_title_logo_scene_spawn_in_work_ram(ram, p1_rom, actor);
        if (!res.valid || !write_ram_out()) return EXIT_FAILURE;
        std::cout << std::hex << "next=" << res.next_handler << '\n';
        return EXIT_SUCCESS;
    }
    if (op == "tl_scene_wait" && argc == 8) {
        const auto res = tick_title_logo_scene_wait_letters_in_work_ram(ram, actor);
        if (!res.valid || !write_ram_out()) return EXIT_FAILURE;
        std::cout << std::hex << "next=" << res.next_handler << '\n';
        return EXIT_SUCCESS;
    }
    if (op == "tl_scene_flash" && argc == 8) {
        const auto res = setup_title_logo_scene_flash_in_work_ram(ram, p1_rom, actor);
        if (!res.valid || !write_ram_out()) return EXIT_FAILURE;
        std::cout << std::hex << "next=" << res.next_handler << " bg=" << res.spawned_backdrop_actor << '\n';
        return EXIT_SUCCESS;
    }
    if (op == "tl_scene_hold_init" && argc == 8) {
        const auto res = init_title_logo_scene_hold_in_work_ram(ram, actor);
        if (!res.valid || !write_ram_out()) return EXIT_FAILURE;
        return EXIT_SUCCESS;
    }
    if (op == "tl_scene_hold_tick" && argc == 8) {
        const auto res = tick_title_logo_scene_hold_in_work_ram(ram, actor);
        if (!res.valid || !write_ram_out()) return EXIT_FAILURE;
        std::cout << "despawned=" << (res.finished ? 1U : 0U) << '\n';
        return EXIT_SUCCESS;
    }
    if (op == "tl_letter_init" && argc == 8) {
        const auto res = init_title_logo_letter_in_work_ram(ram, actor);
        if (!res.valid || !write_ram_out()) return EXIT_FAILURE;
        std::cout << std::hex << "next=" << res.next_handler << '\n';
        return EXIT_SUCCESS;
    }
    if (op == "tl_letter_fly" && argc == 9) {
        std::uint32_t d00046 = 0U;
        if (!mamediff_parse_hex(argv[8], 0xFFU, d00046)) return EXIT_FAILURE;
        const auto res = tick_title_logo_letter_fly_in_work_ram(
            ram, p1_rom, actor, static_cast<std::uint8_t>(d00046));
        if (!res.valid || !write_ram_out()) return EXIT_FAILURE;
        std::cout << std::hex << "next=" << res.next_handler << " landed=" << (res.landed ? 1U : 0U) << '\n';
        return EXIT_SUCCESS;
    }
    if (op == "tl_letter_landed" && argc == 8) {
        const auto res = tick_title_logo_letter_landed_in_work_ram(ram, actor);
        if (!res.valid || !write_ram_out()) return EXIT_FAILURE;
        return EXIT_SUCCESS;
    }
    if ((op == "tl_backdrop_init" || op == "tl_backdrop_tick") && argc == 8) {
        std::ifstream p2_full_file{p2_path, std::ios::binary};
        std::vector<std::uint8_t> p2_rom(2097152U);
        if (!p2_full_file.read(reinterpret_cast<char*>(p2_rom.data()), static_cast<std::streamsize>(p2_rom.size()))) {
            return EXIT_FAILURE;
        }
        if (op == "tl_backdrop_init") {
            const auto res = init_title_logo_backdrop_in_work_ram(ram, p1_rom, p2_rom, actor);
            if (!res.valid || !write_ram_out()) return EXIT_FAILURE;
            std::cout << std::hex << "next=" << res.next_handler << '\n';
        } else {
            const auto res = tick_title_logo_backdrop_in_work_ram(ram, p1_rom, p2_rom, actor);
            if (!res.valid || !write_ram_out()) return EXIT_FAILURE;
        }
        return EXIT_SUCCESS;
    }
    if ((op == "tl_sparkle_init" || op == "tl_sparkle_tick") && argc == 9) {
        bool carry = false;
        if (!mamediff_parse_bool(argv[8], carry)) return EXIT_FAILURE;
        if (op == "tl_sparkle_init") {
            const auto res = init_title_logo_sparkle_in_work_ram(ram, p1_rom, actor, carry);
            if (!res.valid || !write_ram_out()) return EXIT_FAILURE;
            std::cout << std::hex << "next=" << res.next_handler << " despawned=" << (res.first_tick.despawn_yield ? 1U : 0U) << '\n';
        } else {
            const auto res = tick_title_logo_sparkle_in_work_ram(ram, actor, carry);
            if (!res.valid || !write_ram_out()) return EXIT_FAILURE;
            std::cout << "despawned=" << (res.despawn_yield ? 1U : 0U) << '\n';
        }
        return EXIT_SUCCESS;
    }
    return -1;
}

template <typename WriteRamFn>
static int handle_water_mamediff(
    std::string_view op,
    int argc,
    char** argv,
    mslug2::recomp::CartridgeRam& ram,
    const std::vector<std::uint8_t>& p1_rom,
    WriteRamFn&& write_ram_out) {
    using namespace mslug2::recomp;
    if (argc < 8) return -1;
    std::uint32_t actor = 0U;
    if (!mamediff_parse_hex(argv[7], 0xFFFFFFU, actor)) return -1;
    const auto parse_i16 = [](const char* s, std::int16_t& out) -> bool {
        std::uint32_t u = 0U;
        if (!mamediff_parse_hex(s, 0xFFFFU, u)) return false;
        out = static_cast<std::int16_t>(static_cast<std::uint16_t>(u));
        return true;
    };
    if (op == "ww_spawn" && argc == 9) {
        std::uint32_t sz = 0U;
        if (!mamediff_parse_hex(argv[8], 3U, sz)) return EXIT_FAILURE;
        const auto sp = spawn_water_wake_for_size_in_work_ram(ram, actor, static_cast<std::uint16_t>(sz));
        if (!sp.valid || !write_ram_out()) return EXIT_FAILURE;
        std::cout << std::hex << "carry=" << (sp.carry ? 1U : 0U) << " child=" << sp.child_address << '\n';
        return EXIT_SUCCESS;
    }
    if (op == "ww_probe" && argc == 10) {
        std::int16_t ymin = 0, ymax = 0;
        if (!parse_i16(argv[8], ymin) || !parse_i16(argv[9], ymax)) return EXIT_FAILURE;
        const auto res = probe_water_surface_column_in_work_ram(ram, actor, make_wband_query(ymin, ymax));
        if (!res.valid || !write_ram_out()) return EXIT_FAILURE;
        std::cout << std::hex << "carry=" << (res.carry ? 1U : 0U)
                  << " d0=" << res.d0 << " d1=" << res.d1 << " a0=" << res.a0 << '\n';
        return EXIT_SUCCESS;
    }
    if (op == "ws_spawn" && argc == 11) {
        std::uint32_t sz = 0U;
        std::int16_t ymin = 0, ymax = 0;
        if (!mamediff_parse_hex(argv[8], 3U, sz) || !parse_i16(argv[9], ymin) || !parse_i16(argv[10], ymax)) return EXIT_FAILURE;
        const auto sp = spawn_water_splash_for_size_in_work_ram(
            ram, actor, static_cast<std::uint16_t>(sz), make_wband_query(ymin, ymax));
        if (!sp.valid || !write_ram_out()) return EXIT_FAILURE;
        std::cout << std::hex << "carry=" << (sp.carry ? 1U : 0U) << " child=" << sp.child_address << '\n';
        return EXIT_SUCCESS;
    }
    if ((op == "ww_init" || op == "ww_idle" || op == "ww_track" || op == "ww_loop_init" || op == "ww_loop_tick") && argc == 10) {
        std::int16_t ymin = 0, ymax = 0;
        if (!parse_i16(argv[8], ymin) || !parse_i16(argv[9], ymax)) return EXIT_FAILURE;
        const auto q = make_wband_query(ymin, ymax);
        const auto res = (op == "ww_init")      ? init_water_wake_actor_in_work_ram(ram, p1_rom, actor, q)
                       : (op == "ww_idle")      ? tick_water_wake_idle_in_work_ram(ram, p1_rom, actor, q)
                       : (op == "ww_track")     ? track_water_wake_parent_in_work_ram(ram, actor, q)
                       : (op == "ww_loop_init") ? init_water_wake_loop_in_work_ram(ram, p1_rom, actor, q)
                                                : tick_water_wake_loop_in_work_ram(ram, actor, q);
        if (!res.valid || !write_ram_out()) return EXIT_FAILURE;
        std::cout << std::hex << "next=" << res.next_handler << " despawned=" << (res.despawned ? 1U : 0U) << '\n';
        return EXIT_SUCCESS;
    }
    if (op == "ww_enter_surf" && argc == 13) {
        std::uint32_t hd0 = 0U, hd1 = 0U, ha0 = 0U;
        std::int16_t ymin = 0, ymax = 0;
        if (!mamediff_parse_hex(argv[8], 0xFFFFFFFFU, hd0) ||
            !mamediff_parse_hex(argv[9], 0xFFFFFFFFU, hd1) ||
            !mamediff_parse_hex(argv[10], 0xFFFFFFU, ha0) ||
            !parse_i16(argv[11], ymin) || !parse_i16(argv[12], ymax)) return EXIT_FAILURE;
        const auto res = enter_water_wake_surface_in_work_ram(
            ram, p1_rom, actor, WaterSurfaceProbeResult{true, hd0, hd1, ha0}, make_wband_query(ymin, ymax));
        if (!res.valid || !write_ram_out()) return EXIT_FAILURE;
        std::cout << std::hex << "next=" << res.next_handler << " despawned=" << (res.despawned ? 1U : 0U) << '\n';
        return EXIT_SUCCESS;
    }
    if ((op == "ww_enter_tick" || op == "ww_exit_init" || op == "ww_exit_tick" || op == "ws_init" || op == "ws_tick") && argc == 11) {
        std::int16_t ymin = 0, ymax = 0;
        bool anim_c = false;
        if (!parse_i16(argv[8], ymin) || !parse_i16(argv[9], ymax) || !mamediff_parse_bool(argv[10], anim_c)) return EXIT_FAILURE;
        const auto q = make_wband_query(ymin, ymax);
        const auto res = (op == "ww_enter_tick") ? tick_water_wake_enter_in_work_ram(ram, actor, q, anim_c)
                       : (op == "ww_exit_init")  ? init_water_wake_exit_in_work_ram(ram, p1_rom, actor, q, anim_c)
                       : (op == "ww_exit_tick")  ? tick_water_wake_exit_in_work_ram(ram, p1_rom, actor, q, anim_c)
                       : (op == "ws_init")       ? init_water_splash_actor_in_work_ram(ram, p1_rom, actor, q, anim_c)
                                                 : tick_water_splash_actor_in_work_ram(ram, actor, q, anim_c);
        if (!res.valid || !write_ram_out()) return EXIT_FAILURE;
        std::cout << std::hex << "next=" << res.next_handler << " despawned=" << (res.despawned ? 1U : 0U) << '\n';
        return EXIT_SUCCESS;
    }
    if (op == "ww_tail" && argc == 8) {
        const auto res = finish_water_wake_frame_in_work_ram(ram, actor);
        if (!res.valid || !write_ram_out()) return EXIT_FAILURE;
        std::cout << std::hex << "next=" << res.next_handler << " despawned=" << (res.despawned ? 1U : 0U) << '\n';
        return EXIT_SUCCESS;
    }
    return -1;
}

static int handle_mame_diff_probes(int argc, char** argv) {
    using namespace mslug2::recomp;
    if (argc < 7 || std::string_view(argv[1]) != "mamediff") {
        return -1;
    }
    const std::string_view op(argv[2]);
    const std::string p1_path(argv[3]);
    const std::string p2_path(argv[4]);
    const std::string ram_in_path(argv[5]);
    const std::string ram_out_path(argv[6]);

    const auto parse_hex = mamediff_parse_hex;
    const auto parse_bool = mamediff_parse_bool;

    std::ifstream p1_file{p1_path, std::ios::binary};
    std::vector<std::uint8_t> p1_rom(1048576U);
    if (!p1_file.read(reinterpret_cast<char*>(p1_rom.data()), static_cast<std::streamsize>(p1_rom.size()))) {
        return EXIT_FAILURE;
    }
    std::ifstream p2_file{p2_path, std::ios::binary};
    p2_file.seekg(static_cast<std::streamoff>(kP2Atan2LogTableOffset));
    std::vector<std::uint8_t> p2_tables(kP2Atan2TablesSize);
    if (!p2_file.read(reinterpret_cast<char*>(p2_tables.data()), static_cast<std::streamsize>(p2_tables.size()))) {
        return EXIT_FAILURE;
    }

    auto ram = std::make_unique<CartridgeRam>();
    if ((op == "initram" || op == "initram_title") && argc == 7) {
        if (!init_all_object_pools_in_work_ram(*ram, p1_rom).valid) return EXIT_FAILURE;
        init_palette_system_in_work_ram(*ram);
        init_combat_system_in_work_ram(*ram);
        if (op == "initram_title") {
            reset_lspc_sprite_buffers_in_work_ram(*ram);
        }
        initialize_sound_queue(*ram);
        std::ofstream out_file{ram_out_path, std::ios::binary};
        out_file.write(reinterpret_cast<const char*>(ram->bytes.data()), static_cast<std::streamsize>(ram->bytes.size()));
        if (!out_file) return EXIT_FAILURE;
        std::cout << "status=OK\n";
        return EXIT_SUCCESS;
    }

    {
        std::ifstream in_file{ram_in_path, std::ios::binary};
        if (!in_file.read(reinterpret_cast<char*>(ram->bytes.data()), static_cast<std::streamsize>(ram->bytes.size()))) {
            return EXIT_FAILURE;
        }
    }

    const auto write_ram_out = [&]() -> bool {
        std::ofstream out_file{ram_out_path, std::ios::binary};
        out_file.write(reinterpret_cast<const char*>(ram->bytes.data()), static_cast<std::streamsize>(ram->bytes.size()));
        return static_cast<bool>(out_file);
    };

    if (op == "p2_rng_seed" && argc == 8) {
        std::uint32_t seed = 0U;
        if (!parse_hex(argv[7], 0xFFFFU, seed)) return EXIT_FAILURE;
        const std::uint16_t d0 = seed_p2_rng_in_work_ram(*ram, static_cast<std::uint16_t>(seed));
        if (!write_ram_out()) return EXIT_FAILURE;
        std::cout << std::hex << "ret_d0=" << d0 << '\n';
        return EXIT_SUCCESS;
    }
    if (op == "p2_rng_next" && argc == 7) {
        const auto d0 = next_p2_rng_word_in_work_ram(*ram);
        if (!d0 || !write_ram_out()) return EXIT_FAILURE;
        std::cout << std::hex << "ret_d0=" << *d0 << '\n';
        return EXIT_SUCCESS;
    }
    if (op == "p2_rng_bounded" && argc == 8) {
        std::uint32_t bound = 0U;
        if (!parse_hex(argv[7], 0xFFFFU, bound)) return EXIT_FAILURE;
        const auto d0 = next_p2_rng_bounded_in_work_ram(*ram, static_cast<std::uint16_t>(bound));
        if (!d0 || !write_ram_out()) return EXIT_FAILURE;
        std::cout << std::hex << "ret_d0=" << *d0 << '\n';
        return EXIT_SUCCESS;
    }
    if (op == "p2_atan2" && argc == 9) {
        std::uint32_t dx_u = 0U, dy_u = 0U;
        if (!parse_hex(argv[7], 0xFFFFU, dx_u) || !parse_hex(argv[8], 0xFFFFU, dy_u)) return EXIT_FAILURE;
        const auto ang = p2_atan2_byte(
            p2_tables,
            static_cast<std::int16_t>(static_cast<std::uint16_t>(dx_u)),
            static_cast<std::int16_t>(static_cast<std::uint16_t>(dy_u)));
        if (!ang || !write_ram_out()) return EXIT_FAILURE;
        std::cout << std::hex << "ret_d0=" << static_cast<unsigned>(*ang) << '\n';
        return EXIT_SUCCESS;
    }
    if (op == "water_pal" && argc == 7) {
        const auto sel = select_stage_water_palettes_in_work_ram(*ram);
        if (!write_ram_out()) return EXIT_FAILURE;
        std::cout << std::hex
                  << "carry=" << (sel.carry ? 1U : 0U)
                  << " d0=" << sel.palette_d0
                  << " d1=" << sel.palette_d1 << '\n';
        return EXIT_SUCCESS;
    }

    if (const int rc = handle_combat_mamediff(op, argc, argv, *ram, p1_rom, p2_tables, write_ram_out); rc >= 0) {
        return rc;
    }
    if (const int rc = handle_title_logo_mamediff(op, argc, argv, *ram, p1_rom, p2_path, write_ram_out); rc >= 0) {
        return rc;
    }
    if (const int rc = handle_water_mamediff(op, argc, argv, *ram, p1_rom, write_ram_out); rc >= 0) {
        return rc;
    }
    if (const int rc = handle_input_mamediff(op, argc, argv, *ram, p1_rom, write_ram_out); rc >= 0) {
        return rc;
    }
    if (const int rc = handle_lspc_palette_mamediff(op, argc, argv, *ram, p1_rom, p2_path, write_ram_out); rc >= 0) {
        return rc;
    }
    if (const int rc = handle_ladder_vehicle_mamediff(op, argc, argv, *ram, p1_rom, write_ram_out); rc >= 0) {
        return rc;
    }
    if (const int rc = handle_batch2b_mamediff(op, argc, argv, *ram, p1_rom, p2_path, write_ram_out); rc >= 0) {
        return rc;
    }

    if (argc < 8) return EXIT_FAILURE;
    std::uint32_t actor = 0U;
    if (!parse_hex(argv[7], 0xFFFFFFU, actor)) return EXIT_FAILURE;

    // Slice AU
    if ((op == "arc_spawn0" || op == "arc_spawn1" || op == "arc_spawn2") && argc == 8) {
        const auto sp = (op == "arc_spawn0") ? spawn_arc_grenade_type0_in_work_ram(*ram, actor)
                      : (op == "arc_spawn1") ? spawn_arc_grenade_type1_in_work_ram(*ram, actor)
                                             : spawn_arc_grenade_type2_in_work_ram(*ram, actor);
        if (!sp.valid || !write_ram_out()) return EXIT_FAILURE;
        std::cout << std::hex << "spawned=" << (sp.spawned ? 1U : 0U) << " child=" << sp.child_address << '\n';
        return EXIT_SUCCESS;
    }
    if (op == "arc_init" && argc == 8) {
        const auto res = init_arc_grenade_in_work_ram(*ram, p1_rom, p2_tables, actor);
        if (!res.valid || !write_ram_out()) return EXIT_FAILURE;
        std::cout << std::hex << "next=" << res.first_tick.next_handler << '\n';
        return EXIT_SUCCESS;
    }
    if (op == "arc_tick" && argc == 8) {
        const auto res = tick_arc_grenade_in_work_ram(*ram, p1_rom, p2_tables, actor);
        if (!res.valid || !write_ram_out()) return EXIT_FAILURE;
        std::cout << std::hex << "next=" << res.next_handler << " despawned=" << (res.despawned ? 1U : 0U) << '\n';
        return EXIT_SUCCESS;
    }
    if ((op == "arc_det_ground" || op == "arc_det_hit") && argc == 8) {
        const auto res = (op == "arc_det_ground")
            ? detonate_arc_grenade_ground_in_work_ram(*ram, actor, 0U)
            : detonate_arc_grenade_hit_or_freeze_in_work_ram(*ram, actor, 0U);
        if (!res.valid || !write_ram_out()) return EXIT_FAILURE;
        std::cout << std::hex << "tail=" << res.explosion_tail_callee << '\n';
        return EXIT_SUCCESS;
    }
    if (op == "lm_spawn" && argc == 8) {
        const auto sp = spawn_landmine_in_work_ram(*ram, actor);
        if (!sp.valid || !write_ram_out()) return EXIT_FAILURE;
        std::cout << std::hex << "spawned=" << (sp.spawned ? 1U : 0U) << " child=" << sp.child_address << '\n';
        return EXIT_SUCCESS;
    }
    if (op == "lm_init" && argc == 8) {
        const auto res = init_landmine_in_work_ram(*ram, actor);
        if (!res.valid || !write_ram_out()) return EXIT_FAILURE;
        std::cout << std::hex << "next=" << res.first_tick.next_handler << '\n';
        return EXIT_SUCCESS;
    }
    if (op == "lm_fall_tick" && argc == 8) {
        const auto res = tick_landmine_fall_in_work_ram(*ram, actor);
        if (!res.valid || !write_ram_out()) return EXIT_FAILURE;
        std::cout << std::hex << "next=" << res.next_handler << " despawned=" << (res.despawned ? 1U : 0U) << '\n';
        return EXIT_SUCCESS;
    }
    if ((op == "lm_armed_init" || op == "lm_armed_tick" || op == "lm_blast_tick") && argc == 9) {
        bool carry = false;
        if (!parse_bool(argv[8], carry)) return EXIT_FAILURE;
        const auto res = (op == "lm_armed_init") ? init_landmine_armed_in_work_ram(*ram, actor, carry)
                       : (op == "lm_armed_tick") ? tick_landmine_armed_in_work_ram(*ram, actor, carry)
                                                 : tick_landmine_blast_in_work_ram(*ram, actor, carry);
        if (!res.valid || !write_ram_out()) return EXIT_FAILURE;
        std::cout << std::hex << "next=" << res.next_handler << " despawned=" << (res.despawned ? 1U : 0U) << '\n';
        return EXIT_SUCCESS;
    }
    if ((op == "lm_preblast_init" || op == "lm_preblast_tick") && argc == 10) {
        bool c1 = false, c2 = false;
        if (!parse_bool(argv[8], c1) || !parse_bool(argv[9], c2)) return EXIT_FAILURE;
        const auto res = (op == "lm_preblast_init")
            ? init_landmine_preblast_in_work_ram(*ram, p1_rom, p2_tables, actor, c1, c2, 0U)
            : tick_landmine_preblast_in_work_ram(*ram, p1_rom, p2_tables, actor, c1, c2, 0U);
        if (!res.valid || !write_ram_out()) return EXIT_FAILURE;
        std::cout << std::hex << "next=" << res.next_handler << " despawned=" << (res.despawned ? 1U : 0U) << '\n';
        return EXIT_SUCCESS;
    }

    // Slice AT
    if (op == "rba_spawn" && argc == 8) {
        const auto sp = spawn_rolling_bomb_a_in_work_ram(*ram, actor);
        if (!sp.valid || !write_ram_out()) return EXIT_FAILURE;
        std::cout << std::hex << "spawned=" << (sp.spawned ? 1U : 0U) << " child=" << sp.child_address << '\n';
        return EXIT_SUCCESS;
    }
    if (op == "rba_init" && argc == 9) {
        std::uint32_t hp = 0U;
        if (!parse_hex(argv[8], 0xFFFFU, hp)) return EXIT_FAILURE;
        const auto res = init_rolling_bomb_a_in_work_ram(*ram, p1_rom, p2_tables, actor, static_cast<std::uint16_t>(hp));
        if (!res.valid || !write_ram_out()) return EXIT_FAILURE;
        std::cout << std::hex << "next=" << res.first_tick.next_handler << '\n';
        return EXIT_SUCCESS;
    }
    if (op == "rba_tick" && argc == 8) {
        const auto res = tick_rolling_bomb_a_in_work_ram(*ram, p1_rom, p2_tables, actor);
        if (!res.valid || !write_ram_out()) return EXIT_FAILURE;
        std::cout << std::hex << "next=" << res.next_handler << " despawned=" << (res.despawned ? 1U : 0U) << '\n';
        return EXIT_SUCCESS;
    }
    if (op == "rba_det" && argc == 8) {
        const auto res = detonate_rolling_bomb_a_in_work_ram(*ram, actor, 0U);
        if (!res.valid || !write_ram_out()) return EXIT_FAILURE;
        std::cout << std::hex << "tail=" << res.explosion_tail_callee << '\n';
        return EXIT_SUCCESS;
    }
    if (op == "rbb_spawn" && argc == 8) {
        const auto sp = spawn_rolling_bomb_b_in_work_ram(*ram, actor);
        if (!sp.valid || !write_ram_out()) return EXIT_FAILURE;
        std::cout << std::hex << "spawned=" << (sp.spawned ? 1U : 0U) << " child=" << sp.child_address << '\n';
        return EXIT_SUCCESS;
    }
    if (op == "rbb_init" && argc == 9) {
        std::uint32_t hp = 0U;
        if (!parse_hex(argv[8], 0xFFFFU, hp)) return EXIT_FAILURE;
        const auto res = init_rolling_bomb_b_in_work_ram(*ram, p1_rom, p2_tables, actor, static_cast<std::uint16_t>(hp));
        if (!res.valid || !write_ram_out()) return EXIT_FAILURE;
        std::cout << std::hex << "next=" << res.first_tick.next_handler << '\n';
        return EXIT_SUCCESS;
    }
    if (op == "rbb_tick" && argc == 8) {
        const auto res = tick_rolling_bomb_b_in_work_ram(*ram, p1_rom, p2_tables, actor);
        if (!res.valid || !write_ram_out()) return EXIT_FAILURE;
        std::cout << std::hex << "next=" << res.next_handler << " despawned=" << (res.despawned ? 1U : 0U) << '\n';
        return EXIT_SUCCESS;
    }
    if (op == "rbb_det" && argc == 8) {
        const auto res = detonate_rolling_bomb_b_in_work_ram(*ram, p1_rom, p2_tables, actor, 0U);
        if (!res.valid || !write_ram_out()) return EXIT_FAILURE;
        std::cout << std::hex << "tail=" << res.explosion_tail_callee << '\n';
        return EXIT_SUCCESS;
    }
    if (op == "hm_spawn" && argc == 8) {
        const auto sp = spawn_hover_missile_in_work_ram(*ram, actor);
        if (!sp.valid || !write_ram_out()) return EXIT_FAILURE;
        std::cout << std::hex << "spawned=" << (sp.spawned ? 1U : 0U) << " child=" << sp.child_address << '\n';
        return EXIT_SUCCESS;
    }
    if ((op == "hm_init" || op == "hm_tick") && argc == 9) {
        std::optional<std::int16_t> floor_delta;
        if (std::string_view(argv[8]) != "none") {
            char* end = nullptr;
            const long v = std::strtol(argv[8], &end, 10);
            if (*argv[8] == '\0' || *end != '\0' || v < -32768L || v > 32767L) return EXIT_FAILURE;
            floor_delta = static_cast<std::int16_t>(v);
        }
        const WaterSurfaceQuery dry_q = [](std::uint32_t d0, std::uint32_t d1, std::uint32_t, std::uint16_t) {
            return WaterSurfaceProbeResult{false, d0, d1, 0U};
        };
        if (op == "hm_init") {
            const auto res = init_hover_missile_in_work_ram(*ram, p1_rom, p2_tables, actor, dry_q, floor_delta);
            if (!res.valid || !write_ram_out()) return EXIT_FAILURE;
            std::cout << std::hex << "next=" << res.first_tick.next_handler << '\n';
        } else {
            const auto res = tick_hover_missile_in_work_ram(*ram, p1_rom, p2_tables, actor, dry_q, floor_delta);
            if (!res.valid || !write_ram_out()) return EXIT_FAILURE;
            std::cout << std::hex << "next=" << res.next_handler << " despawned=" << (res.despawned ? 1U : 0U) << '\n';
        }
        return EXIT_SUCCESS;
    }
    if (op == "hm_det" && argc == 8) {
        const auto res = detonate_hover_missile_in_work_ram(*ram, actor, 0U);
        if (!res.valid || !write_ram_out()) return EXIT_FAILURE;
        std::cout << std::hex << "tail=" << res.explosion_tail_callee << '\n';
        return EXIT_SUCCESS;
    }
    return EXIT_FAILURE;
}

int main(int argc, char** argv) {
    if (argc == 2 && std::string_view(argv[1]) == "native-handlers") {
        for (std::uint32_t pc = 0; pc < 0x100000; pc += 2)
            if (mslug2::recomp::is_native_actor_handler(pc)) std::cout << std::hex << pc << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 4 && std::string_view(argv[1]) == "rebel-repulsion") {
        using namespace mslug2::recomp;
        char *end_delta = nullptr, *end_strength = nullptr;
        const auto delta = std::strtoul(argv[2], &end_delta, 16);
        const auto strength = std::strtoul(argv[3], &end_strength, 16);
        if (*argv[2] == '\0' || *end_delta != '\0' || delta > 0xFFFFU ||
            *argv[3] == '\0' || *end_strength != '\0' || strength > 0xFFFFU) return EXIT_FAILURE;
        std::cout << "d0=" << std::hex << rebel_danger_repulsion_component(
            static_cast<std::uint16_t>(delta), static_cast<std::uint16_t>(strength)) << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 7 && (std::string_view(argv[1]) == "rebel-post" ||
                      std::string_view(argv[1]) == "rebel-tail" ||
                      std::string_view(argv[1]) == "rebel-frame")) {
        using namespace mslug2::recomp;
        char* end = nullptr;
        const auto actor = std::strtoul(argv[3], &end, 16);
        if (*argv[3] == '\0' || *end != '\0' || actor > 0xFFFFFFU) return EXIT_FAILURE;
        auto ram = std::make_unique<CartridgeRam>();
        std::ifstream input(argv[2], std::ios::binary);
        std::ifstream p1_file(argv[4], std::ios::binary), p2_file(argv[5], std::ios::binary);
        std::vector<std::uint8_t> p1(0x100000U), p2(0x200000U);
        if (!input.read(reinterpret_cast<char*>(ram->bytes.data()), ram->bytes.size()) ||
            !p1_file.read(reinterpret_cast<char*>(p1.data()), p1.size()) ||
            !p2_file.read(reinterpret_cast<char*>(p2.data()), p2.size())) return EXIT_FAILURE;
        if (std::string_view(argv[1]) == "rebel-frame") {
            // Harness-only composition: RAM staging and any allocations here are not part of the runtime frame path.
            const auto a6 = static_cast<std::uint32_t>(actor);
            if (a6 < 0x00100000U || a6 > 0x0010FF00U || (ram->bytes[a6 - 0x00100000U + 0x13U] & 0x40U) == 0U ||
                !setup_rebel_startled_run_in_work_ram(*ram, a6)) return EXIT_FAILURE;
            const auto collision = run_grounded_collision_entry_in_work_ram(*ram, p1, p2, a6);
            if (!collision || !rebel_run_ground_flag_in_work_ram(*ram, a6, collision->collision.flags)) return EXIT_FAILURE;
            const auto animation = tick_actor_animation_in_work_ram(*ram, p1, p2, a6, 0U);
            if (!animation.ok || !animation.lspc_writes.empty() ||
                !run_rebel_run_post_animation_in_work_ram(*ram, p1, p2, a6)) return EXIT_FAILURE;
            const auto tail = run_rebel_run_tail_in_work_ram(*ram, p1, p2, a6);
            if (!tail.valid) return EXIT_FAILURE;
            std::cout << "resume=" << std::hex << tail.resume_actor_a6 << '\n';
        } else if (std::string_view(argv[1]) == "rebel-post") {
            if (!run_rebel_run_post_animation_in_work_ram(*ram, p1, p2, static_cast<std::uint32_t>(actor)))
                return EXIT_FAILURE;
        } else {
            const auto tail = run_rebel_run_tail_in_work_ram(*ram, p1, p2, static_cast<std::uint32_t>(actor));
            if (!tail.valid) return EXIT_FAILURE;
            std::cout << "resume=" << std::hex << tail.resume_actor_a6 << '\n';
        }
        std::ofstream output(argv[6], std::ios::binary);
        if (!output.write(reinterpret_cast<const char*>(ram->bytes.data()), ram->bytes.size())) return EXIT_FAILURE;
        return EXIT_SUCCESS;
    }
    if (argc == 5 && std::string_view(argv[1]) == "rebel-action") {
        using namespace mslug2::recomp;
        char* end = nullptr;
        const auto actor = std::strtoul(argv[3], &end, 16);
        if (*argv[3] == '\0' || *end != '\0' || actor > 0xFFFFFFU) return EXIT_FAILURE;
        auto ram = std::make_unique<CartridgeRam>();
        std::ifstream input(argv[2], std::ios::binary);
        if (!input.read(reinterpret_cast<char*>(ram->bytes.data()), ram->bytes.size())) return EXIT_FAILURE;
        const auto d0 = select_rebel_run_action_in_work_ram(*ram, static_cast<std::uint32_t>(actor));
        if (!d0) return EXIT_FAILURE;
        std::ofstream output(argv[4], std::ios::binary);
        if (!output.write(reinterpret_cast<const char*>(ram->bytes.data()), ram->bytes.size())) return EXIT_FAILURE;
        std::cout << "d0=" << std::hex << *d0 << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 5 && (std::string_view(argv[1]) == "rebel-setup" ||
                      std::string_view(argv[1]) == "rebel-distance")) {
        using namespace mslug2::recomp;
        char* end = nullptr;
        const auto actor = std::strtoul(argv[3], &end, 16);
        if (*argv[3] == '\0' || *end != '\0' || actor > 0xFFFFFFU) return EXIT_FAILURE;
        auto ram = std::make_unique<CartridgeRam>();
        std::ifstream input(argv[2], std::ios::binary);
        if (!input.read(reinterpret_cast<char*>(ram->bytes.data()), ram->bytes.size())) return EXIT_FAILURE;
        const bool ok = std::string_view(argv[1]) == "rebel-setup"
            ? setup_rebel_startled_run_in_work_ram(*ram, static_cast<std::uint32_t>(actor))
            : select_rebel_run_distance_state_in_work_ram(*ram, static_cast<std::uint32_t>(actor));
        if (!ok) return EXIT_FAILURE;
        std::ofstream output(argv[4], std::ios::binary);
        if (!output.write(reinterpret_cast<const char*>(ram->bytes.data()), ram->bytes.size())) return EXIT_FAILURE;
        return EXIT_SUCCESS;
    }
    if (argc == 6 && std::string_view(argv[1]) == "rebel-ground") {
        using namespace mslug2::recomp;
        char *end_actor = nullptr, *end_flags = nullptr;
        const auto actor = std::strtoul(argv[3], &end_actor, 16);
        const auto flags = std::strtoul(argv[4], &end_flags, 16);
        if (*argv[3] == '\0' || *end_actor != '\0' || actor > 0xFFFFFFU ||
            *argv[4] == '\0' || *end_flags != '\0' || flags > 0xFFFFU) return EXIT_FAILURE;
        auto ram = std::make_unique<CartridgeRam>();
        std::ifstream input(argv[2], std::ios::binary);
        if (!input.read(reinterpret_cast<char*>(ram->bytes.data()), ram->bytes.size())) return EXIT_FAILURE;
        const auto d6 = rebel_run_ground_flag_in_work_ram(*ram, static_cast<std::uint32_t>(actor),
                                                        static_cast<std::uint16_t>(flags));
        if (!d6) return EXIT_FAILURE;
        std::ofstream output(argv[5], std::ios::binary);
        if (!output.write(reinterpret_cast<const char*>(ram->bytes.data()), ram->bytes.size())) return EXIT_FAILURE;
        std::cout << "d6=" << std::hex << *d6 << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 7 && (std::string_view(argv[1]) == "rebel-ledge" ||
                      std::string_view(argv[1]) == "rebel-attack")) {
        using namespace mslug2::recomp;
        char* end = nullptr;
        const auto actor = std::strtoul(argv[3], &end, 16);
        if (*argv[3] == '\0' || *end != '\0' || actor > 0xFFFFFFU) return EXIT_FAILURE;
        auto ram = std::make_unique<CartridgeRam>();
        std::ifstream input(argv[2], std::ios::binary);
        std::ifstream p1_file(argv[4], std::ios::binary), p2_file(argv[5], std::ios::binary);
        std::vector<std::uint8_t> p1(0x100000U), p2(0x200000U);
        if (!input.read(reinterpret_cast<char*>(ram->bytes.data()), ram->bytes.size()) ||
            !p1_file.read(reinterpret_cast<char*>(p1.data()), p1.size()) ||
            !p2_file.read(reinterpret_cast<char*>(p2.data()), p2.size())) return EXIT_FAILURE;
        const auto carry = std::string_view(argv[1]) == "rebel-ledge"
            ? rebel_run_ledge_gate_in_work_ram(*ram, p1, p2, static_cast<std::uint32_t>(actor))
            : rebel_run_attack_gate_in_work_ram(*ram, p1, p2, static_cast<std::uint32_t>(actor));
        if (!carry) return EXIT_FAILURE;
        std::ofstream output(argv[6], std::ios::binary);
        if (!output.write(reinterpret_cast<const char*>(ram->bytes.data()), ram->bytes.size())) return EXIT_FAILURE;
        std::cout << "carry=" << (*carry ? 1 : 0) << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 5 && std::string_view(argv[1]) == "rebel-ladder") {
        using namespace mslug2::recomp;
        char* end = nullptr;
        const auto actor = std::strtoul(argv[3], &end, 16);
        if (*argv[3] == '\0' || *end != '\0' || actor > 0xFFFFFFU) return EXIT_FAILURE;
        std::ifstream input(argv[2], std::ios::binary);
        auto ram = std::make_unique<CartridgeRam>();
        if (!input.read(reinterpret_cast<char*>(ram->bytes.data()), ram->bytes.size()) ||
            !rebel_run_ladder_handoff_in_work_ram(*ram, static_cast<std::uint32_t>(actor))) return EXIT_FAILURE;
        std::ofstream output(argv[4], std::ios::binary);
        if (!output.write(reinterpret_cast<const char*>(ram->bytes.data()), ram->bytes.size())) return EXIT_FAILURE;
        return EXIT_SUCCESS;
    }
    if (argc == 4 && (std::string_view(argv[1]) == "rebel-density" ||
                      std::string_view(argv[1]) == "rebel-direction")) {
        using namespace mslug2::recomp;
        char* end = nullptr;
        const auto actor = std::strtoul(argv[3], &end, 16);
        if (*argv[3] == '\0' || *end != '\0' || actor > 0xFFFFFFU) return EXIT_FAILURE;
        std::ifstream input(argv[2], std::ios::binary);
        auto ram = std::make_unique<CartridgeRam>();
        if (!input.read(reinterpret_cast<char*>(ram->bytes.data()), ram->bytes.size())) return EXIT_FAILURE;
        const auto carry = std::string_view(argv[1]) == "rebel-density"
            ? rebel_run_density_gate_in_work_ram(*ram, static_cast<std::uint32_t>(actor))
            : rebel_run_direction_gate_in_work_ram(*ram, static_cast<std::uint32_t>(actor));
        if (!carry) return EXIT_FAILURE;
        std::cout << "carry=" << (*carry ? 1 : 0) << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 5 && std::string_view(argv[1]) == "scorerow") {
        // scorerow <p1> <64KiB work RAM> <index>: rank and ordered Fix-cell writes for reference capture checks.
        using namespace mslug2::recomp;
        char* end = nullptr;
        const auto index = std::strtoul(argv[4], &end, 0);
        if (*argv[4] == '\0' || *end != '\0' || index > 9U) return EXIT_FAILURE;
        std::ifstream p1_file(argv[2], std::ios::binary), ram_file(argv[3], std::ios::binary);
        std::vector<std::uint8_t> p1(0x100000U);
        auto ram = std::make_unique<CartridgeRam>();
        if (!p1_file.read(reinterpret_cast<char*>(p1.data()), p1.size()) ||
            !ram_file.read(reinterpret_cast<char*>(ram->bytes.data()), ram->bytes.size())) return EXIT_FAILURE;
        const auto plan = plan_score_table_row_in_work_ram(*ram, p1, static_cast<std::uint16_t>(index));
        if (!plan) return EXIT_FAILURE;
        std::cout << "rank " << plan->rank << '\n' << std::hex << std::setfill('0');
        for (const auto& write : plan->writes)
            std::cout << std::setw(4) << write.vram_address << ' ' << std::setw(4) << write.tile_word << '\n';
        return EXIT_SUCCESS;
    }
    if (argc==6 && std::string_view(argv[1])=="diagactor") {
        // diagactor <ram> <p1> <p2> <a6>: dispatch one actor natively and print the outcome with the terrain decline
        // trail and the probe/collision entries tried on their own.
        using namespace mslug2::recomp;
        const auto load=[](const char* path) {
            std::ifstream file(path,std::ios::binary);
            return std::vector<std::uint8_t>{std::istreambuf_iterator<char>(file),std::istreambuf_iterator<char>()};
        };
        auto ram=std::make_unique<CartridgeRam>();
        const auto initial=load(argv[2]);
        std::copy(initial.begin(),initial.end(),ram->bytes.begin());
        const auto p1=load(argv[3]), p2=load(argv[4]);
        const auto a6=static_cast<std::uint32_t>(std::stoul(argv[5],nullptr,16));
        auto r=std::make_unique<CartridgeRam>(*ram);
        reset_terrain_decline_trail();
        const auto result=dispatch_native_actor_in_work_ram(*r,p1,p2,a6,NativeActorHost{0U,std::nullopt});
        std::cout<<"dispatch known "<<result.known<<" ok "<<result.ok<<" trail";
        for (const auto line:terrain_decline_trail()) std::cout<<' '<<line;
        std::cout<<'\n';
        for (int kind=0; kind<3; ++kind) {
            auto w=std::make_unique<CartridgeRam>(*ram);
            reset_terrain_decline_trail();
            const bool ok = kind==0 ? run_terrain_probe_entry_in_work_ram(*w,p1,p2,a6).has_value()
                : kind==1 ? run_terrain_collision_entry_in_work_ram(*w,p1,p2,a6).has_value()
                : run_grounded_collision_entry_in_work_ram(*w,p1,p2,a6).has_value();
            std::cout<<(kind==0?"probe ":kind==1?"terrain ":"grounded ")<<ok;
            for (const auto line:terrain_decline_trail()) std::cout<<' '<<line;
            std::cout<<'\n';
        }
        {
            auto w=std::make_unique<CartridgeRam>(*ram);
            const auto animation=tick_actor_animation_in_work_ram(*w,p1,p2,a6,0U);
            std::cout<<"animate "<<animation.ok<<" carry "<<animation.carry<<" failed_callback "<<std::hex
                     <<animation.failed_callback<<std::dec<<'\n';
            auto h=std::make_unique<CartridgeRam>(*ram);
            const auto hurt=register_combat_actor_hurtboxes_in_work_ram(*h,p1,a6);
            std::cout<<"hurt valid "<<hurt.valid<<" trapped "<<hurt.trapped<<" corners "<<hurt.debug_corner_plans.size()<<'\n';
            if (a6==0x00101494U || a6==0x0010153CU) {
                auto pf=std::make_unique<CartridgeRam>(*ram);
                std::cout<<"post_frame "<<run_player_post_frame_in_work_ram(*pf,p1,p2,a6,0U,nullptr,false)
                         <<" without_upper "<<run_player_post_frame_in_work_ram(*pf,p1,p2,a6,0U,nullptr,true)<<'\n';
                auto up=std::make_unique<CartridgeRam>(*ram);
                const auto upper=tick_actor_animation_track_in_work_ram(*up,p1,p2,a6,0x86U,0U);
                std::cout<<"upper_track "<<upper.ok<<" carry "<<upper.carry<<" failed_callback "<<std::hex
                         <<upper.failed_callback<<std::dec<<'\n';
            }
        }
        return EXIT_SUCCESS;
    }
    if (argc==6 && std::string_view(argv[1])=="diagprojectile") {
        // diagprojectile <ram> <p1> <p2> <a6>: which step of the projectile body (0x0049DC) declines.
        using namespace mslug2::recomp;
        const auto load=[](const char* path) {
            std::ifstream file(path,std::ios::binary);
            return std::vector<std::uint8_t>{std::istreambuf_iterator<char>(file),std::istreambuf_iterator<char>()};
        };
        auto ram=std::make_unique<CartridgeRam>();
        const auto initial=load(argv[2]);
        std::copy(initial.begin(),initial.end(),ram->bytes.begin());
        const auto p1=load(argv[3]), p2=load(argv[4]);
        const auto a6=static_cast<std::uint32_t>(std::stoul(argv[5],nullptr,16));
        auto r=std::make_unique<CartridgeRam>(*ram);
        reset_terrain_decline_trail();
        const bool terrain=run_terrain_collision_entry_in_work_ram(*r,p1,p2,a6).has_value();
        std::cout<<"terrain "<<terrain;
        for (const auto line:terrain_decline_trail()) std::cout<<' '<<line;
        std::cout<<'\n';
        if (!terrain) {
            auto g=std::make_unique<CartridgeRam>(*ram);
            reset_terrain_decline_trail();
            std::cout<<"grounded "<<run_grounded_collision_entry_in_work_ram(*g,p1,p2,a6).has_value();
            for (const auto line:terrain_decline_trail()) std::cout<<' '<<line;
            std::cout<<'\n';
        }
        if (!terrain) return EXIT_SUCCESS;
        const auto at=(r->bytes[a6+0x6DU-0x100000U]&0x0FU)*4U+0x499CU;
        const std::uint32_t box=(p1[at]<<24U)|(p1[at+1U]<<16U)|(p1[at+2U]<<8U)|p1[at+3U];
        const auto combat=dispatch_combat_actor_attack_in_work_ram(*r,p1,p2,a6,box);
        std::cout<<"combat valid "<<combat.valid<<" trapped "<<combat.trapped<<" debug "<<combat.debug_corner_plan.has_value()
                 <<" class "<<std::hex<<combat.max_hit_class_d0<<" clipped "<<combat.clipped_out<<'\n';
        std::cout<<"handoffs "<<apply_combat_score_handoffs_in_work_ram(*r,p1,combat)<<" exit d2 "<<std::hex
                 <<(combat.exit_d2 ? *combat.exit_d2 : 0xdeadU)<<" d3 "<<(combat.exit_d3 ? *combat.exit_d3 : 0xdeadU)<<'\n';
        std::cout<<"77 "<<std::hex<<static_cast<unsigned>(r->bytes[a6+0x77U-0x100000U])<<" 13 "<<static_cast<unsigned>(r->bytes[a6+0x13U-0x100000U])<<'\n';
        bool query_failed=false;
        const WaterSurfaceQuery query=[&](std::uint32_t q0,std::uint32_t q1,std::uint32_t qa0,std::uint16_t tag) {
            std::optional<std::array<std::uint32_t,2>> regs;
            if (combat.exit_d2 && combat.exit_d3) regs=std::array<std::uint32_t,2>{*combat.exit_d2,*combat.exit_d3};
            const auto res=query_terrain_surface_tag_in_work_ram(*r,p1,a6,q0,q1,qa0,tag,regs);
            if (!res) { query_failed=true; return WaterSurfaceProbeResult{false,q0,q1,qa0}; }
            return *res;
        };
        reset_terrain_decline_trail();
        const auto splash=spawn_water_splash_for_size_in_work_ram(*r,a6,0U,query);
        std::cout<<"splash valid "<<splash.valid<<" failed "<<query_failed<<" carry "<<splash.carry;
        for (const auto line:terrain_decline_trail()) std::cout<<' '<<line;
        std::cout<<'\n';
        auto an=std::make_unique<CartridgeRam>(*ram);
        const auto anim=tick_actor_animation_in_work_ram(*an,p1,p2,a6,0U);
        std::cout<<"animate ok "<<anim.ok<<" carry "<<anim.carry<<" script "<<std::hex
                 <<((an->bytes[a6+0x20U-0x100000U]<<24U)|(an->bytes[a6+0x21U-0x100000U]<<16U)|
                    (an->bytes[a6+0x22U-0x100000U]<<8U)|an->bytes[a6+0x23U-0x100000U])<<'\n';
        return EXIT_SUCCESS;
    }
    if (argc==7 && std::string_view(argv[1])=="frame") {
        using namespace mslug2::recomp;
        // frame <ram_in> <p1> <p2> <inputs> <ram_out>: whole native frames (docs/runtime-plan.md, M1), chained.
        // <inputs> holds one block per frame, ended by "late":
        //   irq <w|a|b> <a6> <pc> <d2> <d5low> <sound> <mode> <timers c> <t> <i>   (hex) one per VBlank interrupt, in order
        //   bios <addr=byte ...|->                     after each irq: its BIOS SYSTEM_IO work-RAM writes, in order
        //   ports <p1> <p2> <sys>                      (hex; '-' = 0xFF)
        //   actor <d00046><d00034><d00035>             (six hex digits)
        //   late <n>                                   (hex) timer interrupts outside the VBlank interrupts
        // Prints "FRAME k ok <handlers>" or "FRAME k fail <stage> <stop> <a6> <handler> <handlers>" and appends
        // the work RAM after each completed frame to <ram_out>. Stops at the first failure.
        const auto load=[](const char* path) {
            std::ifstream file(path,std::ios::binary);
            return std::vector<std::uint8_t>{std::istreambuf_iterator<char>(file),std::istreambuf_iterator<char>()};
        };
        auto ram=std::make_unique<CartridgeRam>();
        const auto initial=load(argv[2]);
        if (initial.size()!=ram->bytes.size()) return EXIT_FAILURE;
        std::copy(initial.begin(),initial.end(),ram->bytes.begin());
        const auto p1=load(argv[3]), p2=load(argv[4]);
        if (p1.size()!=0x100000U || p2.size()!=0x200000U) return EXIT_FAILURE;
        std::ifstream in(argv[5]);
        std::ofstream out(argv[6],std::ios::binary);
        if (!in || !out) return EXIT_FAILURE;
        auto banks=std::make_unique<NeoGeoPaletteBanks>();
        const auto hex=[](const std::string& t) { return t=="-" ? 0xFFUL : std::stoul(t,nullptr,16); };
        const char* stages[]={"none","precondition","irq","wait","root","actors","render","timers"};
        const char* stops[]={"boundary","unknown_handler","rejected_handler","invalid_actor","dispatch_limit","system_return"};
        std::vector<std::string> tokens;
        for (std::string w; in>>w;) tokens.push_back(w);
        std::size_t at=0;
        const auto take=[&]() -> std::string { return at<tokens.size() ? tokens[at++] : std::string(); };
        for (int frame=0; at<tokens.size(); ++frame) {
            NativeFrameInputs inputs{};
            std::vector<std::vector<std::pair<std::uint32_t,std::uint8_t>>> bios_lists;
            while (at<tokens.size() && tokens[at]=="irq") {
                ++at;
                NativeVblankIrqInputs irq{};
                const auto where=take();
                const auto at_sign=where.find('@');
                const auto place=where.substr(0,at_sign);
                if (place!="w" && place!="a" && place!="b") return EXIT_FAILURE;
                if (at_sign!=std::string::npos) {
                    if (place=="w" || at_sign+1U==where.size()) return EXIT_FAILURE;
                    irq.actor_dispatch_ordinal=static_cast<std::size_t>(hex(where.substr(at_sign+1U)));
                    if (irq.actor_dispatch_ordinal==0U) return EXIT_FAILURE;
                }
                irq.during_wait=place=="w";
                irq.before_actor=place=="b";
                irq.interrupted_a6=static_cast<std::uint32_t>(hex(take()));
                irq.interrupted_pc=static_cast<std::uint32_t>(hex(take()));
                irq.d2=static_cast<std::uint32_t>(hex(take()));
                irq.d5_low=static_cast<std::uint8_t>(hex(take()));
                irq.sound_status=static_cast<std::uint8_t>(hex(take()));
                irq.lspc_mode=static_cast<std::uint16_t>(hex(take()));
                for (auto& n:irq.nested_timers) n=static_cast<std::uint8_t>(hex(take()));
                if (take()!="bios") return EXIT_FAILURE;
                bios_lists.emplace_back();
                while (at<tokens.size() && tokens[at]!="irq" && tokens[at]!="ports") {
                    const auto word=take();
                    if (word=="-") continue;
                    const auto eq=word.find('=');
                    if (eq==std::string::npos) return EXIT_FAILURE;
                    bios_lists.back().emplace_back(static_cast<std::uint32_t>(std::stoul(word.substr(0,eq),nullptr,16)),
                                                   static_cast<std::uint8_t>(std::stoul(word.substr(eq+1U),nullptr,16)));
                }
                inputs.irqs.push_back(irq);
            }
            for (std::size_t k=0;k<inputs.irqs.size();++k) {
                const auto* list=&bios_lists[k];
                inputs.irqs[k].system_io=[list](CartridgeRam& r) {
                    for (const auto& [address,value]:*list) {
                        if (address<0x100000U || address>0x10FFFFU) return false;
                        r.bytes[address-0x100000U]=value;
                    }
                    return true;
                };
            }
            if (take()!="ports") return EXIT_FAILURE;
            const auto a=take(), b=take(), c=take();
            inputs.ports={static_cast<std::uint8_t>(hex(a)),static_cast<std::uint8_t>(hex(b)),static_cast<std::uint8_t>(hex(c))};
            if (take()!="actor") return EXIT_FAILURE;
            const auto bios6=take();
            if (bios6.size()!=6U) return EXIT_FAILURE;
            const auto bv=std::stoul(bios6,nullptr,16);
            inputs.actor_host.bios_d00046=static_cast<std::uint8_t>(bv>>16U);
            inputs.actor_host.bios_credits_d00034=std::array<std::uint8_t,2>{static_cast<std::uint8_t>(bv>>8U),static_cast<std::uint8_t>(bv)};
            if (take()!="late") return EXIT_FAILURE;
            inputs.late_timers=static_cast<std::uint16_t>(hex(take()));
            const auto r=run_native_frame_in_work_ram(*ram,p1,p2,*banks,inputs);
            if (!r.ok) {
                // The partial frame: RAM just before the actor that stopped it.
                std::ofstream fail_out(std::string(argv[6])+".fail",std::ios::binary);
                fail_out.write(reinterpret_cast<const char*>(ram->bytes.data()),static_cast<std::streamsize>(ram->bytes.size()));
                std::cout<<"FRAME "<<frame<<" fail "<<stages[static_cast<int>(r.failed_stage)]<<' '
                         <<stops[static_cast<int>(r.actor_stop)]<<' '<<std::hex<<r.stop_actor_a6<<' '<<r.stop_handler
                         <<' '<<std::dec<<r.handlers_called<<'\n';
                return EXIT_SUCCESS;
            }
            // D2.w and D5.b as the next wait finds them ("-": not known natively).
            std::cout<<"FRAME "<<frame<<" ok "<<r.handlers_called<<" wait "<<std::hex;
            if (r.wait_d2) std::cout<<(*r.wait_d2&0xffffU); else std::cout<<'-';
            std::cout<<' '<<static_cast<unsigned>(r.wait_d5_low)<<std::dec<<'\n';
            out.write(reinterpret_cast<const char*>(ram->bytes.data()),static_cast<std::streamsize>(ram->bytes.size()));
        }
        return out ? EXIT_SUCCESS : EXIT_FAILURE;
    }
    if (const int rc = handle_mame_diff_probes(argc, argv); rc >= 0) return rc;
    if (argc==6 && std::string_view(argv[1])=="playerinitialsetup") {
        std::uint32_t v[4]{};
        for (int i=0;i<4;++i) {
            char* end=nullptr; const auto value=std::strtoull(argv[i+2],&end,16);
            const auto limit=(i==1 || i==2) ? 0xffffULL : 0xffULL;
            if (*argv[i+2]=='\0' || *end!='\0' || value>limit) return EXIT_FAILURE;
            v[i]=static_cast<std::uint32_t>(value);
        }
        const auto out=mslug2::recomp::plan_player_initial_setup_handoffs(static_cast<std::uint8_t>(v[0]),
            static_cast<std::uint16_t>(v[1]),static_cast<std::uint16_t>(v[2]),static_cast<std::uint8_t>(v[3]));
        std::cout << std::hex << static_cast<unsigned>(out.flags_14_before_calls) << ' ' << out.slot_words[0] << ' '
            << out.slot_words[1] << ' ' << static_cast<unsigned>(out.field_9c_after_call) << '\n';
        return EXIT_SUCCESS;
    }
    if (argc==4 && std::string_view(argv[1])=="playerinitialpalettecopy") {
        std::uint8_t v[2]{};
        for (int i=0;i<2;++i) {
            char* end=nullptr; const auto value=std::strtoull(argv[i+2],&end,16);
            if (*argv[i+2]=='\0' || *end!='\0' || value>0xff) return EXIT_FAILURE;
            v[i]=static_cast<std::uint8_t>(value);
        }
        const auto out=mslug2::recomp::plan_player_initial_palette_copy(v[0],v[1]);
        std::cout << std::hex << out.d0 << ' ' << out.d1_low_word << ' ' << out.d2_low_word << ' '
            << static_cast<unsigned>(out.field_12) << '\n';
        return EXIT_SUCCESS;
    }
    if (argc==7 && std::string_view(argv[1])=="playerinitialpalettes") {
        std::uint32_t v[4]{};
        for (int i=0;i<4;++i) {
            char* end=nullptr; const auto value=std::strtoull(argv[i+2],&end,16);
            if (*argv[i+2]=='\0' || *end!='\0' || value>(i==0 ? 0xffULL : 0xffffULL)) return EXIT_FAILURE;
            v[i]=static_cast<std::uint32_t>(value);
        }
        std::ifstream file(argv[6],std::ios::binary); if (!file) return EXIT_FAILURE;
        std::vector<std::uint8_t> rom((std::istreambuf_iterator<char>(file)),std::istreambuf_iterator<char>());
        const auto out=mslug2::recomp::plan_player_initial_palette_handoffs(rom,static_cast<std::uint8_t>(v[0]),
            {static_cast<std::uint16_t>(v[1]),static_cast<std::uint16_t>(v[2]),static_cast<std::uint16_t>(v[3])});
        if (!out) { std::cout << "unsupported\n"; return EXIT_SUCCESS; }
        std::cout << std::hex << out->table_address << ' ' << out->palette_words[0] << ' ' << out->palette_words[1]
            << ' ' << out->palette_words[2] << ' ' << static_cast<unsigned>(out->d1_low_byte) << '\n';
        return EXIT_SUCCESS;
    }
    if (argc==4 && std::string_view(argv[1])=="playerinitialgate") {
        char* end=nullptr; const auto value=std::strtoull(argv[2],&end,16);
        if (*argv[2]=='\0' || *end!='\0' || value>0xff) return EXIT_FAILURE;
        std::optional<bool> carry;
        if (std::string_view(argv[3])=="0") carry=false;
        else if (std::string_view(argv[3])=="1") carry=true;
        else if (std::string_view(argv[3])!="none") return EXIT_FAILURE;
        const auto out=mslug2::recomp::plan_player_initial_wait_gate(static_cast<std::uint8_t>(value),carry);
        if (!out) { std::cout << "unsupported\n"; return EXIT_SUCCESS; }
        std::cout << std::hex << out->calls_098c3a << ' ' << out->calls_08617c << ' ' << out->continuation.value_or(0) << '\n';
        return EXIT_SUCCESS;
    }
    if (argc==2 && std::string_view(argv[1])=="playerinitialfinish") {
        mslug2::recomp::CartridgeRam ram{}; constexpr std::uint32_t actor=0x101494; constexpr auto base=actor-0x100000U;
        ram.bytes[base+0x78]=0x55; ram.bytes[base+0x79]=0xaa;
        const auto result=mslug2::recomp::finish_player_initial_entry_in_work_ram(ram,actor);
        if (!result) return EXIT_FAILURE;
        std::uint32_t handler=0; for (unsigned i=0;i<4;++i) handler=(handler<<8)|ram.bytes[base+i];
        std::cout << std::hex << handler << ' ' << static_cast<unsigned>(ram.bytes[base+0x78]) << ' '
            << static_cast<unsigned>(ram.bytes[base+0x79]) << '\n';
        return EXIT_SUCCESS;
    }
    if (argc==11 && std::string_view(argv[1])=="playerinitialweaponram") {
        std::uint32_t v[9]{};
        for (int i=0;i<9;++i) {
            char* end=nullptr; const auto value=std::strtoull(argv[i+2],&end,16);
            const auto limit=(i==2 || i==8) ? 0xffffULL : 0xffULL;
            if (*argv[i+2]=='\0' || *end!='\0' || value>limit) return EXIT_FAILURE;
            v[i]=static_cast<std::uint32_t>(value);
        }
        mslug2::recomp::CartridgeRam ram{}; constexpr std::uint32_t actor=0x101494;
        const auto put=[&](std::uint32_t address,std::uint32_t value,unsigned width) {
            for (unsigned i=0;i<width;++i) ram.bytes[address-0x100000U+i]=static_cast<std::uint8_t>(value>>(8U*(width-1U-i)));
        };
        const auto slot=v[2]&1U;
        put(actor+0x13,v[0],1); put(actor+0x14,v[1],1); put(actor+0x6e,v[2],2); put(actor+0x91,v[3],1); put(actor+0x9c,v[4],1);
        put(0x10c342+slot,v[5],1); put(0x10c340+slot,v[6],1); put(0x10c346+slot,v[7],1); put(0x10c34c+2*slot,v[8],2);
        if (!mslug2::recomp::reset_player_initial_spawn_in_work_ram(ram,actor)) return EXIT_FAILURE;
        const auto read=[&](std::uint32_t address,unsigned width) {
            std::uint32_t value=0; for (unsigned i=0;i<width;++i) value=(value<<8)|ram.bytes[address-0x100000U+i]; return value;
        };
        std::cout << std::hex << read(actor+0x13,1) << ' ' << read(actor+0x14,1) << ' ' << read(actor+0x6e,2) << ' '
            << read(actor+0x91,1) << ' ' << read(actor+0x9c,1) << ' ' << read(0x10c342+slot,1) << ' '
            << read(0x10c340+slot,1) << ' ' << read(0x10c346+slot,1) << ' ' << read(0x10c34c+2*slot,2) << '\n';
        return EXIT_SUCCESS;
    }
    if (argc==6 && std::string_view(argv[1])=="playerinitialchain") {
        std::uint32_t v[4]{};
        for (int i=0;i<4;++i) {
            char* end=nullptr; const auto value=std::strtoull(argv[i+2],&end,16);
            const auto limit=i==0 ? 0xffffffffULL : i==1 ? 0xffffULL : 0xffULL;
            if (*argv[i+2]=='\0' || *end!='\0' || value>limit) return EXIT_FAILURE;
            v[i]=static_cast<std::uint32_t>(value);
        }
        mslug2::recomp::CartridgeRam ram{}; constexpr std::uint32_t actor=0x101494; constexpr auto base=actor-0x100000U;
        ram.bytes[base+0x6e]=static_cast<std::uint8_t>(v[1]>>8); ram.bytes[base+0x6f]=static_cast<std::uint8_t>(v[1]);
        ram.bytes[base+0x14]=static_cast<std::uint8_t>(v[2]); ram.bytes[base+0x5b]=static_cast<std::uint8_t>(v[3]);
        const auto out=mslug2::recomp::initialize_player_entry_through_weapon_reset(ram,actor,v[0]);
        if (!out) { std::cout << "unsupported\n"; return EXIT_SUCCESS; }
        const auto read=[&](std::uint32_t address,unsigned width) {
            std::uint32_t value=0; for (unsigned i=0;i<width;++i) value=(value<<8)|ram.bytes[address-0x100000U+i]; return value;
        };
        std::cout << std::hex << out->prelude.d0 << ' ' << read(actor+0x50,4) << ' ' << read(actor+0x64,2) << ' '
            << read(actor+0x1e,2) << ' ' << read(actor+0x14,1) << ' ' << read(actor+0x5b,1) << ' '
            << read(actor+0x91,1) << ' ' << read(actor+0x92,1) << ' ' << read(actor+0x93,1) << ' ' << read(actor+0x98,1) << ' '
            << read(out->reset.grenade_count_address,1) << ' ' << read(out->reset.grenade_type_address,1) << ' '
            << read(out->reset.extra_word_address,2) << '\n';
        return EXIT_SUCCESS;
    }
    if (argc==3 && std::string_view(argv[1])=="playerperactorreset") {
        char* end=nullptr; const auto slot=std::strtoull(argv[2],&end,16);
        if (*argv[2]=='\0' || *end!='\0' || slot>1) return EXIT_FAILURE;
        mslug2::recomp::CartridgeRam ram{}; constexpr std::uint32_t actor=0x101494; constexpr auto base=actor-0x100000U;
        ram.bytes[base+0x6e]=static_cast<std::uint8_t>(slot>>8); ram.bytes[base+0x6f]=static_cast<std::uint8_t>(slot);
        const auto out=mslug2::recomp::reset_player_weapons_in_work_ram(ram,actor);
        if (!out) return EXIT_FAILURE;
        const auto word=out->extra_word_address-0x100000U;
        std::cout << std::hex << static_cast<unsigned>(ram.bytes[base+0x91]) << ' ' << static_cast<unsigned>(ram.bytes[base+0x92]) << ' '
            << static_cast<unsigned>(ram.bytes[base+0x93]) << ' ' << static_cast<unsigned>(ram.bytes[base+0x98]) << ' '
            << static_cast<unsigned>(ram.bytes[out->grenade_count_address-0x100000U]) << ' '
            << static_cast<unsigned>(ram.bytes[out->grenade_type_address-0x100000U]) << ' '
            << ((static_cast<unsigned>(ram.bytes[word])<<8)|ram.bytes[word+1]) << '\n';
        return EXIT_SUCCESS;
    }
    if (argc==6 && (std::string_view(argv[1])=="playerinitialprelude" || std::string_view(argv[1])=="playerinitialpreluderam")) {
        std::uint32_t v[4]{};
        for (int i=0;i<4;++i) {
            char* end=nullptr; const auto value=std::strtoull(argv[i+2],&end,16);
            const auto limit=i==0 ? 0xffffffffULL : i==1 ? 0xffffULL : 0xffULL;
            if (*argv[i+2]=='\0' || *end!='\0' || value>limit) return EXIT_FAILURE;
            v[i]=static_cast<std::uint32_t>(value);
        }
        const auto out=mslug2::recomp::initialize_player_entry_prelude(v[0],static_cast<std::uint16_t>(v[1]),
            static_cast<std::uint8_t>(v[2]),static_cast<std::uint8_t>(v[3]));
        if (std::string_view(argv[1])=="playerinitialpreluderam") {
            mslug2::recomp::CartridgeRam ram{}; constexpr std::uint32_t actor=0x101494; constexpr auto base=actor-0x100000U;
            ram.bytes[base+0x6e]=static_cast<std::uint8_t>(v[1]>>8); ram.bytes[base+0x6f]=static_cast<std::uint8_t>(v[1]);
            ram.bytes[base+0x14]=static_cast<std::uint8_t>(v[2]); ram.bytes[base+0x5b]=static_cast<std::uint8_t>(v[3]);
            const auto result=mslug2::recomp::initialize_player_entry_prelude_in_work_ram(ram,actor,v[0]);
            if (!result) return EXIT_FAILURE;
            const auto read=[&](unsigned at,unsigned width) {
                std::uint32_t value=0; for (unsigned i=0;i<width;++i) value=(value<<8)|ram.bytes[base+at+i]; return value;
            };
            std::cout << std::hex << result->d0 << ' ' << read(0x50,4) << ' ' << read(0x64,2) << ' ' << read(0x1e,2)
                << ' ' << read(0x14,1) << ' ' << read(0x5b,1) << '\n';
            return EXIT_SUCCESS;
        }
        std::cout << std::hex << out.d0 << ' ' << out.field_50 << ' ' << out.field_64 << ' ' << out.field_1e
            << ' ' << static_cast<unsigned>(out.flags_14) << ' ' << static_cast<unsigned>(out.field_5b) << '\n';
        return EXIT_SUCCESS;
    }
    if (argc==7 && (std::string_view(argv[1])=="playerinitialmode" || std::string_view(argv[1])=="playerinitialmoderam")) {
        std::uint32_t v[5]{};
        for (int i=0;i<5;++i) {
            char* end=nullptr; const auto value=std::strtoull(argv[i+2],&end,16);
            const auto limit=(i==1 || i==2) ? 0xffffffffULL : i==4 ? 0xffffULL : 0xffULL;
            if (*argv[i+2]=='\0' || *end!='\0' || value>limit) return EXIT_FAILURE;
            v[i]=static_cast<std::uint32_t>(value);
        }
        const auto out=mslug2::recomp::dispatch_player_initial_mode(static_cast<std::uint8_t>(v[0]),v[1],v[2],
            static_cast<std::uint8_t>(v[3]),static_cast<std::uint16_t>(v[4]));
        if (std::string_view(argv[1])=="playerinitialmoderam") {
            mslug2::recomp::CartridgeRam ram{}; constexpr std::uint32_t actor=0x101494; constexpr auto base=actor-0x100000U;
            ram.bytes[base+0x9c]=static_cast<std::uint8_t>(v[0]); ram.bytes[base+0x78]=static_cast<std::uint8_t>(v[3]);
            ram.bytes[base+0x7e]=static_cast<std::uint8_t>(v[4]>>8); ram.bytes[base+0x7f]=static_cast<std::uint8_t>(v[4]);
            const auto result=mslug2::recomp::dispatch_player_initial_mode_in_work_ram(ram,actor,v[1],v[2]);
            if (!result) return EXIT_FAILURE;
            std::uint32_t handler=0; for (unsigned i=0;i<4;++i) handler=(handler<<8)|ram.bytes[base+i];
            const auto word=(static_cast<unsigned>(ram.bytes[base+0x7e])<<8)|ram.bytes[base+0x7f];
            std::cout << std::hex << handler << ' ' << word << ' ' << static_cast<unsigned>(ram.bytes[base+0x78])
                << ' ' << static_cast<unsigned>(result->field_78_write_count) << ' ' << result->field_7e_written << '\n';
            return EXIT_SUCCESS;
        }
        std::cout << std::hex << out.handler << ' ' << out.field_7e << ' ' << static_cast<unsigned>(out.field_78)
            << ' ' << static_cast<unsigned>(out.field_78_write_count) << ' ' << out.field_7e_written << '\n';
        return EXIT_SUCCESS;
    }
    if (const int rc = handle_upper_and_post_probes(argc, argv); rc >= 0) return rc;
    if (const int rc = handle_crouch_and_standup_probes(argc, argv); rc >= 0) return rc;
    if (const int rc = handle_idle_and_upper_attack_probes(argc, argv); rc >= 0) return rc;
    if (const int rc = handle_transform_and_weapon_probes(argc, argv); rc >= 0) return rc;
    if (const int rc = handle_death_probes(argc, argv); rc >= 0) return rc;
    if (const int rc = handle_vehicle_and_weapon_spawn_probes(argc, argv); rc >= 0) return rc;
    if (const int rc = handle_weapon_spawner_probes(argc, argv); rc >= 0) return rc;
    if (const int rc = handle_ammo_and_child_object_probes(argc, argv); rc >= 0) return rc;
    if (const int rc = handle_mummy_probes(argc, argv); rc >= 0) return rc;
    if (const int rc = handle_spawn_and_mummy_entry_probes(argc, argv); rc >= 0) return rc;
    if (const int rc = handle_spawn_init_probes(argc, argv); rc >= 0) return rc;
    if (const int rc = handle_pickup_probes(argc, argv); rc >= 0) return rc;
    if (const int rc = handle_player_query_probes(argc, argv); rc >= 0) return rc;
    if (const int rc = handle_player_fx_actor_probes(argc, argv); rc >= 0) return rc;
    if (const int rc = handle_stage_layer_probes(argc, argv); rc >= 0) return rc;
    if (const int rc = handle_stage_scroll_probes(argc, argv); rc >= 0) return rc;
    if (const int rc = handle_core_actor_and_credit_probes(argc, argv); rc >= 0) return rc;
    if (const int rc = handle_terrain_helper_probes(argc, argv); rc >= 0) return rc;
    if (const int rc = handle_terrain_registry_and_motion_probes(argc, argv); rc >= 0) return rc;
    if (const int rc = handle_cartridge_system_and_aabb_probes(argc, argv); rc >= 0) return rc;
    if (const int rc = handle_frame_scheduler_and_pause_probes(argc, argv); rc >= 0) return rc;
    if (const int rc = handle_actor_pool_sound_and_flash_probes(argc, argv); rc >= 0) return rc;
    if (const int rc = handle_lspc_pool_bootleg_and_cull_probes(argc, argv); rc >= 0) return rc;
    if (const int rc = handle_soft_dip_and_player_targeting_probes(argc, argv); rc >= 0) return rc;
    if (const int rc = handle_ai_aiming_and_geometry_probes(argc, argv); rc >= 0) return rc;
    if (const int rc = handle_debug_menu_probes(argc, argv); rc >= 0) return rc;
    if (const int rc = handle_palette_manager_probes(argc, argv); rc >= 0) return rc;
    if (const int rc = handle_menu_ui_and_lspc_layer_probes(argc, argv); rc >= 0) return rc;
    if (const int rc = handle_menu_tick_and_sort_probes(argc, argv); rc >= 0) return rc;
    if (const int rc = handle_fix_and_menu_draw_probes(argc, argv); rc >= 0) return rc;
    if (const int rc = handle_fix_string_and_printf_probes(argc, argv); rc >= 0) return rc;
    if (const int rc = handle_palette_engine_probes(argc, argv); rc >= 0) return rc;
    if (const int rc = handle_lspc_metasprite_probes(argc, argv); rc >= 0) return rc;
    if (argc==18 && std::string_view(argv[1])=="playertransitionmaskram") {
        std::uint32_t v[15]{};
        for (int i=0;i<15;++i) {
            char* end=nullptr; const auto value=std::strtoull(argv[i+2],&end,16);
            const auto limit=i==0 ? 0xffffULL : (i==5 || i==14) ? 0xffffffffULL : 0xffULL;
            if (*argv[i+2]=='\0' || *end!='\0' || value>limit) return EXIT_FAILURE;
            v[i]=static_cast<std::uint32_t>(value);
        }
        if (v[0]>1) return EXIT_FAILURE;
        std::ifstream rom(argv[17],std::ios::binary); std::array<std::uint8_t,16> table{};
        rom.seekg(0x94a20); rom.read(reinterpret_cast<char*>(table.data()),table.size()); if (!rom) return EXIT_FAILURE;
        mslug2::recomp::CartridgeRam ram{}; constexpr std::uint32_t actor=0x101494;
        const auto put=[&](std::uint32_t address,std::uint32_t value,unsigned width) {
            for (unsigned i=0;i<width;++i) ram.bytes[address-0x100000U+i]=static_cast<std::uint8_t>(value>>(8U*(width-1U-i)));
        };
        const auto slot=static_cast<std::uint16_t>(v[0]); const auto mask_address=mslug2::recomp::player_slot_mask_address(slot);
        for (unsigned i=0;i<4;++i) put(0x10c340+slot+2*i,v[1+i],1);
        put(mask_address,v[5],4); put(actor+0x6e,slot,2); put(actor+0x13,v[6],1); put(actor+0x14,v[7],1);
        put(actor+0x98,v[8],1); put(actor+0x99,v[9],1); put(actor+0x9a,v[10],1);
        put(actor+0x91,v[11],1); put(actor+0x92,v[12],1); put(actor+0x97,v[13],1); put(actor,v[14],4); put(actor+0x7a,0x94ef0,4);
        const auto out=mslug2::recomp::dispatch_player_post_transition_with_mask_in_work_ram(ram,actor,table);
        if (!out || !out->mask) { std::cout << "unsupported\n"; return EXIT_SUCCESS; }
        const auto read=[&](std::uint32_t address,unsigned width) {
            std::uint32_t value=0; for (unsigned i=0;i<width;++i) value=(value<<8)|ram.bytes[address-0x100000U+i]; return value;
        };
        std::cout << std::hex << out->mask->d0 << ' ' << out->mask->mask_address << ' ' << read(actor+0x14,1) << ' '
            << read(actor+0x98,1) << ' ' << read(actor+0x99,1) << ' ' << read(actor+0x91,1) << ' ' << read(actor+0x92,1)
            << ' ' << read(actor+0x97,1) << ' ' << read(actor,4) << ' ' << read(actor+0x7a,4) << '\n';
        return EXIT_SUCCESS;
    }
    if (argc==13 && std::string_view(argv[1])=="playertransitionmask") {
        std::uint32_t v[11]{};
        for (int i=0;i<11;++i) {
            char* end=nullptr; const auto value=std::strtoull(argv[i+2],&end,16);
            const auto limit=i==0 ? 0xffffULL : i==5 ? 0xffffffffULL : 0xffULL;
            if (*argv[i+2]=='\0' || *end!='\0' || value>limit) return EXIT_FAILURE;
            v[i]=static_cast<std::uint32_t>(value);
        }
        const auto out=mslug2::recomp::evaluate_player_transition_mask(static_cast<std::uint16_t>(v[0]),
            static_cast<std::uint8_t>(v[1]),static_cast<std::uint8_t>(v[2]),static_cast<std::uint8_t>(v[3]),
            static_cast<std::uint8_t>(v[4]),v[5],static_cast<std::uint8_t>(v[6]),static_cast<std::uint8_t>(v[7]),
            static_cast<std::uint8_t>(v[8]),static_cast<std::uint8_t>(v[9]),static_cast<std::uint8_t>(v[10]));
        if (!out) { std::cout << "unsupported\n"; return EXIT_SUCCESS; }
        std::cout << std::hex << out->d0 << ' ' << out->mask_address << ' ' << static_cast<unsigned>(out->flags_14)
            << ' ' << static_cast<unsigned>(out->flags_98) << ' ' << static_cast<unsigned>(out->field_99) << '\n';
        return EXIT_SUCCESS;
    }
    if (argc==14 && std::string_view(argv[1])=="playerposttransitionram") {
        std::uint32_t v[11]{};
        for (int i=0;i<11;++i) {
            char* end=nullptr; const auto value=std::strtoull(argv[i+2],&end,16);
            const auto limit=(i==4 || i==7) ? 0xffffULL : (i==9 || i==10) ? 0xffffffffULL : 0xffULL;
            if (*argv[i+2]=='\0' || *end!='\0' || value>limit) return EXIT_FAILURE;
            v[i]=static_cast<std::uint32_t>(value);
        }
        if (v[4]>1) return EXIT_FAILURE;
        std::ifstream rom(argv[13],std::ios::binary); std::array<std::uint8_t,16> table{};
        rom.seekg(0x94a20); rom.read(reinterpret_cast<char*>(table.data()),table.size()); if (!rom) return EXIT_FAILURE;
        mslug2::recomp::CartridgeRam ram{}; constexpr std::uint32_t actor=0x101494;
        const auto put=[&](std::uint32_t address,std::uint32_t value,unsigned width) {
            for (unsigned i=0;i<width;++i) ram.bytes[address-0x100000U+i]=static_cast<std::uint8_t>(value>>(8U*(width-1U-i)));
        };
        put(actor+0x98,v[0],1); put(actor+0x13,v[1],1); put(actor+0x91,v[2],1); put(actor+0x92,v[3],1);
        put(actor+0x6e,v[4],2); put(actor+0x14,v[5],1); put(actor+0x58,v[6],1); put(actor+0x82,v[7],2);
        put(actor+0x97,v[8],1); put(actor,v[9],4); put(actor+0x7a,v[10],4);
        const auto out=mslug2::recomp::dispatch_player_post_transition_in_work_ram(ram,actor,table);
        if (!out) { std::cout << "unsupported\n"; return EXIT_SUCCESS; }
        const auto read=[&](std::uint32_t address,unsigned width) {
            std::uint32_t value=0; for (unsigned i=0;i<width;++i) value=(value<<8)|ram.bytes[address-0x100000U+i]; return value;
        };
        std::cout << std::hex << read(actor+0x91,1) << ' ' << read(actor+0x92,1) << ' ' << read(actor,4) << ' '
            << read(actor+0x7a,4) << ' ' << read(actor+0x97,1) << ' ' << read(actor+0x14,1) << ' '
            << read(actor+0x58,1) << ' ' << read(actor+0x82,2) << ' ' << read(0x10c346+v[4],1) << ' '
            << read(0x10c34c+2*v[4],2) << '\n';
        return EXIT_SUCCESS;
    }
    if (argc==15 && std::string_view(argv[1])=="playerposttransitiondispatch") {
        std::uint32_t v[11]{};
        for (int i=0;i<11;++i) {
            char* end=nullptr; const auto value=std::strtoull(argv[i+2],&end,16);
            const auto limit=(i==4 || i==7) ? 0xffffULL : (i==9 || i==10) ? 0xffffffffULL : 0xffULL;
            if (*argv[i+2]=='\0' || *end!='\0' || value>limit) return EXIT_FAILURE;
            v[i]=static_cast<std::uint32_t>(value);
        }
        std::optional<std::uint8_t> helper;
        if (std::string_view(argv[13])!="none") {
            char* end=nullptr; const auto value=std::strtoull(argv[13],&end,16);
            if (*argv[13]=='\0' || *end!='\0' || value>0xff) return EXIT_FAILURE;
            helper=static_cast<std::uint8_t>(value);
        }
        std::ifstream rom(argv[14],std::ios::binary); std::array<std::uint8_t,16> table{};
        rom.seekg(0x94a20); rom.read(reinterpret_cast<char*>(table.data()),table.size());
        if (!rom) return EXIT_FAILURE;
        const auto out=mslug2::recomp::plan_player_post_transition_dispatch(static_cast<std::uint8_t>(v[0]),
            static_cast<std::uint8_t>(v[1]),static_cast<std::uint8_t>(v[2]),static_cast<std::uint8_t>(v[3]),
            static_cast<std::uint16_t>(v[4]),static_cast<std::uint8_t>(v[5]),static_cast<std::uint8_t>(v[6]),
            static_cast<std::uint16_t>(v[7]),static_cast<std::uint8_t>(v[8]),v[9],v[10],helper,table);
        if (!out) { std::cout << "unsupported\n"; return EXIT_SUCCESS; }
        std::uint32_t branch=0,handler=v[9],upper=v[10],timer97=v[8],flags14=v[5],field58=v[6],timer82=v[7],byte=0,word=0;
        if (out->one) { branch=1; handler=out->one->handler; upper=out->one->upper_handler; timer97=out->one->timer_97; }
        if (out->two) { branch=2; handler=out->two->handler; }
        if (out->three) { branch=3; handler=out->three->handler; flags14=out->three->flags_14; field58=out->three->field_58;
            timer82=out->three->timer_82; byte=out->three->slot_byte; word=out->three->slot_word; }
        if (out->other) { branch=4; handler=out->other->handler; upper=out->other->upper_handler; }
        std::cout << std::hex << static_cast<unsigned>(out->selection.field_91) << ' ' << static_cast<unsigned>(out->selection.field_92)
            << ' ' << branch << ' ' << handler << ' ' << upper << ' ' << timer97 << ' ' << flags14 << ' ' << field58 << ' '
            << timer82 << ' ' << byte << ' ' << word << '\n';
        return EXIT_SUCCESS;
    }
    if (argc==8 && std::string_view(argv[1])=="playerposttransitionother") {
        std::uint32_t v[5]{};
        for (int i=0;i<5;++i) {
            char* end=nullptr; const auto value=std::strtoull(argv[i+2],&end,16);
            if (*argv[i+2]=='\0' || *end!='\0' || value>(i>=3 ? 0xffffffffULL : 0xffULL)) return EXIT_FAILURE;
            v[i]=static_cast<std::uint32_t>(value);
        }
        std::optional<std::uint8_t> helper;
        if (std::string_view(argv[7])!="none") {
            char* end=nullptr; const auto value=std::strtoull(argv[7],&end,16);
            if (*argv[7]=='\0' || *end!='\0' || value>0xff) return EXIT_FAILURE;
            helper=static_cast<std::uint8_t>(value);
        }
        const auto out=mslug2::recomp::handle_player_post_transition_other(static_cast<std::uint8_t>(v[0]),
            static_cast<std::uint8_t>(v[1]),static_cast<std::uint8_t>(v[2]),v[3],v[4],helper);
        if (!out) { std::cout << "unsupported\n"; return EXIT_SUCCESS; }
        std::cout << std::hex << out->handled << ' ' << out->helper_called << ' ' << out->handler << ' ' << out->upper_handler << '\n';
        return EXIT_SUCCESS;
    }
    if (argc==8 && std::string_view(argv[1])=="playerposttransitionone") {
        std::uint32_t v[5]{};
        for (int i=0;i<5;++i) {
            char* end=nullptr; const auto value=std::strtoull(argv[i+2],&end,16);
            if (*argv[i+2]=='\0' || *end!='\0' || value>(i>=3 ? 0xffffffffULL : 0xffULL)) return EXIT_FAILURE;
            v[i]=static_cast<std::uint32_t>(value);
        }
        std::optional<std::uint8_t> helper;
        if (std::string_view(argv[7])!="none") {
            char* end=nullptr; const auto value=std::strtoull(argv[7],&end,16);
            if (*argv[7]=='\0' || *end!='\0' || value>0xff) return EXIT_FAILURE;
            helper=static_cast<std::uint8_t>(value);
        }
        const auto out=mslug2::recomp::handle_player_post_transition_one(static_cast<std::uint8_t>(v[0]),
            static_cast<std::uint8_t>(v[1]),static_cast<std::uint8_t>(v[2]),v[3],v[4],helper);
        if (!out) { std::cout << "unsupported\n"; return EXIT_SUCCESS; }
        std::cout << std::hex << out->handled << ' ' << out->helper_called << ' ' << static_cast<unsigned>(out->timer_97)
            << ' ' << out->handler << ' ' << out->upper_handler << '\n';
        return EXIT_SUCCESS;
    }
    if (argc==8 && std::string_view(argv[1])=="playerposttransitionthree") {
        std::uint32_t v[6]{};
        for (int i=0;i<6;++i) {
            char* end=nullptr; const auto value=std::strtoull(argv[i+2],&end,16);
            const auto limit=(i==1 || i==4) ? 0xffffULL : i==5 ? 0xffffffffULL : 0xffULL;
            if (*argv[i+2]=='\0' || *end!='\0' || value>limit) return EXIT_FAILURE;
            v[i]=static_cast<std::uint32_t>(value);
        }
        const auto out=mslug2::recomp::plan_player_post_transition_three(static_cast<std::uint8_t>(v[0]),
            static_cast<std::uint16_t>(v[1]),static_cast<std::uint8_t>(v[2]),static_cast<std::uint8_t>(v[3]),
            static_cast<std::uint16_t>(v[4]),v[5]);
        if (!out) { std::cout << "unsupported\n"; return EXIT_SUCCESS; }
        std::cout << std::hex << out->handled << ' ' << out->slot_byte_address << ' ' << out->slot_word_address << ' '
            << static_cast<unsigned>(out->slot_byte) << ' ' << out->slot_word << ' ' << static_cast<unsigned>(out->flags_14) << ' '
            << static_cast<unsigned>(out->field_58) << ' ' << out->timer_82 << ' ' << out->handler << '\n';
        return EXIT_SUCCESS;
    }
    if (argc==4 && std::string_view(argv[1])=="playerposttail") {
        std::uint8_t v[2]{};
        for (int i=0;i<2;++i) {
            char* end=nullptr; const auto value=std::strtoull(argv[i+2],&end,16);
            if (*argv[i+2]=='\0' || *end!='\0' || value>0xff) return EXIT_FAILURE;
            v[i]=static_cast<std::uint8_t>(value);
        }
        const auto out=mslug2::recomp::finish_player_post_frame_tail(v[0],v[1]);
        std::cout << std::hex << static_cast<unsigned>(out.flags_98) << ' ' << static_cast<unsigned>(out.field_9a) << '\n';
        return EXIT_SUCCESS;
    }
    if (argc==8 && std::string_view(argv[1])=="playerpostbounds") {
        std::uint32_t v[6]{};
        for (int i=0;i<6;++i) {
            char* end=nullptr; const auto value=std::strtoull(argv[i+2],&end,16);
            const auto limit=i<2 ? 0xffffULL : i==5 ? 0xffffffffULL : 0xffULL;
            if (*argv[i+2]=='\0' || *end!='\0' || value>limit) return EXIT_FAILURE;
            v[i]=static_cast<std::uint32_t>(value);
        }
        const auto out=mslug2::recomp::apply_player_post_bounds(static_cast<std::uint16_t>(v[0]),static_cast<std::uint16_t>(v[1]),
            static_cast<std::uint8_t>(v[2]),static_cast<std::uint8_t>(v[3]),static_cast<std::uint8_t>(v[4]),v[5]);
        std::cout << std::hex << static_cast<unsigned>(out.flags_14) << ' ' << static_cast<unsigned>(out.field_58) << ' ' << out.handler << '\n';
        return EXIT_SUCCESS;
    }
    if (argc==8 && std::string_view(argv[1])=="playerpostexternal") {
        std::uint32_t v[6]{};
        for (int i=0;i<6;++i) {
            char* end=nullptr; const auto value=std::strtoull(argv[i+2],&end,16);
            if (*argv[i+2]=='\0' || *end!='\0' || value>(i==5 ? 0xffffffffULL : 0xffULL)) return EXIT_FAILURE;
            v[i]=static_cast<std::uint32_t>(value);
        }
        const auto out=mslug2::recomp::apply_player_post_external_result(static_cast<std::uint8_t>(v[0]),
            static_cast<std::uint8_t>(v[1]),static_cast<std::uint8_t>(v[2]),static_cast<std::uint8_t>(v[3]),
            static_cast<std::uint8_t>(v[4]),v[5]);
        std::cout << std::hex << static_cast<unsigned>(out.flags_14) << ' ' << static_cast<unsigned>(out.field_58) << ' '
            << static_cast<unsigned>(out.field_92) << ' ' << out.handler << '\n';
        return EXIT_SUCCESS;
    }
    if (argc==8 && (std::string_view(argv[1])=="playerpoststatus" || std::string_view(argv[1])=="playerpoststatusram")) {
        std::uint32_t v[6]{};
        for (int i=0;i<6;++i) {
            char* end=nullptr; const auto value=std::strtoull(argv[i+2],&end,16);
            const auto limit=i==1 ? 0xffffULL : (i==2 || i==3) ? 0xffffffffULL : 0xffULL;
            if (*argv[i+2]=='\0' || *end!='\0' || value>limit) return EXIT_FAILURE;
            v[i]=static_cast<std::uint32_t>(value);
        }
        const auto out=mslug2::recomp::resolve_player_post_status(static_cast<std::uint8_t>(v[0]),
            static_cast<std::uint16_t>(v[1]),v[2],v[3],static_cast<std::uint8_t>(v[4]),static_cast<std::uint8_t>(v[5]));
        if (std::string_view(argv[1])=="playerpoststatusram") {
            mslug2::recomp::CartridgeRam ram{}; constexpr std::uint32_t actor=0x101494;
            const auto put=[&](std::uint32_t address,std::uint32_t value,unsigned width) {
                for (unsigned i=0;i<width;++i) ram.bytes[address-0x100000U+i]=static_cast<std::uint8_t>(value>>(8U*(width-1U-i)));
            };
            put(0x10f000,v[0],1); put(actor+0x6e,v[1],2); put(0x10e7e2,v[2],4); put(0x10e7e6,v[3],4);
            put(actor+0x14,v[4],1); put(actor+0x58,v[5],1);
            const auto result=mslug2::recomp::resolve_player_post_status_in_work_ram(ram,actor);
            if (!result) return EXIT_FAILURE;
            std::cout << std::hex << result->slot.selected_address << ' ' << static_cast<unsigned>(ram.bytes[0x14a8]) << ' '
                << static_cast<unsigned>(ram.bytes[0x14ec]) << '\n';
            return EXIT_SUCCESS;
        }
        std::cout << std::hex << out.slot.selected_address << ' ' << static_cast<unsigned>(out.actor.flags_14) << ' '
            << static_cast<unsigned>(out.actor.field_58) << '\n';
        return EXIT_SUCCESS;
    }
    if (argc==8 && (std::string_view(argv[1])=="playerposttimer" || std::string_view(argv[1])=="playerposttimerram")) {
        std::uint32_t v[6]{};
        for (int i=0;i<6;++i) {
            char* end=nullptr; const auto value=std::strtoull(argv[i+2],&end,16);
            if (*argv[i+2]=='\0' || *end!='\0' || value>(i==0 ? 0xffffULL : 0xffULL)) return EXIT_FAILURE;
            v[i]=static_cast<std::uint32_t>(value);
        }
        const auto result=mslug2::recomp::update_player_post_timer(static_cast<std::uint16_t>(v[0]),
            static_cast<std::uint8_t>(v[1]),static_cast<std::uint8_t>(v[2]),static_cast<std::uint8_t>(v[3]),
            static_cast<std::uint8_t>(v[4]),static_cast<std::uint8_t>(v[5]));
        if (std::string_view(argv[1])=="playerposttimerram") {
            mslug2::recomp::CartridgeRam ram{}; constexpr std::uint32_t actor=0x101494; constexpr std::size_t base=actor-0x100000U;
            ram.bytes[base+0x82]=static_cast<std::uint8_t>(v[0]>>8); ram.bytes[base+0x83]=static_cast<std::uint8_t>(v[0]);
            ram.bytes[base+0x14]=static_cast<std::uint8_t>(v[1]); ram.bytes[base+0x98]=static_cast<std::uint8_t>(v[2]);
            ram.bytes[base+0x12]=static_cast<std::uint8_t>(v[3]); ram.bytes[base+0x17]=static_cast<std::uint8_t>(v[4]);
            ram.bytes[base+0x18]=static_cast<std::uint8_t>(v[5]);
            if (!mslug2::recomp::update_player_post_timer_in_work_ram(ram,actor)) return EXIT_FAILURE;
            std::cout << std::hex << ((static_cast<unsigned>(ram.bytes[base+0x82])<<8)|ram.bytes[base+0x83]) << ' '
                << static_cast<unsigned>(ram.bytes[base+0x14]) << ' ' << static_cast<unsigned>(ram.bytes[base+0x98]) << ' '
                << static_cast<unsigned>(ram.bytes[base+0x12]) << '\n';
            return EXIT_SUCCESS;
        }
        std::cout << std::hex << result.timer_82 << ' ' << static_cast<unsigned>(result.flags_14) << ' '
            << static_cast<unsigned>(result.flags_98) << ' ' << static_cast<unsigned>(result.field_12) << '\n';
        return EXIT_SUCCESS;
    }
    if (argc==8 && std::string_view(argv[1])=="playerposttransitiontwocomposed") {
        std::uint32_t v[5]{};
        for (int i=0;i<5;++i) {
            char* end=nullptr; const auto value=std::strtoull(argv[i+2],&end,16);
            if (*argv[i+2]=='\0' || *end!='\0' || value>(i==4 ? 0xffffffffULL : 0xffULL)) return EXIT_FAILURE;
            v[i]=static_cast<std::uint32_t>(value);
        }
        std::ifstream rom(argv[7],std::ios::binary); std::array<std::uint8_t,16> table{};
        rom.seekg(0x94a20); rom.read(reinterpret_cast<char*>(table.data()),table.size());
        if (!rom) return EXIT_FAILURE;
        const auto result=mslug2::recomp::select_and_handle_player_transition_two(static_cast<std::uint8_t>(v[0]),
            static_cast<std::uint8_t>(v[1]),static_cast<std::uint8_t>(v[2]),static_cast<std::uint8_t>(v[3]),v[4],table);
        if (!result) { std::cout << "unsupported\n"; return EXIT_SUCCESS; }
        std::cout << std::hex << static_cast<unsigned>(result->selection.field_91) << ' '
            << static_cast<unsigned>(result->selection.field_92) << ' '
            << (result->state_two ? result->state_two->handler : v[4]) << ' '
            << static_cast<unsigned>(result->state_two.has_value()) << '\n';
        return EXIT_SUCCESS;
    }
    if (argc==6 && std::string_view(argv[1])=="playerposttransitiontwo") {
        std::uint32_t v[4]{};
        for (int i=0;i<4;++i) {
            char* end=nullptr; const auto value=std::strtoull(argv[i+2],&end,16);
            if (*argv[i+2]=='\0' || *end!='\0' || value>(i==3 ? 0xffffffffULL : 0xffULL)) return EXIT_FAILURE;
            v[i]=static_cast<std::uint32_t>(value);
        }
        const auto out=mslug2::recomp::handle_player_post_transition_two(static_cast<std::uint8_t>(v[0]),
            static_cast<std::uint8_t>(v[1]),static_cast<std::uint8_t>(v[2]),v[3]);
        std::cout << std::hex << out.handler << ' ' << out.handled << ' ' << out.handler_written << '\n';
        return EXIT_SUCCESS;
    }
    if (argc==6 && std::string_view(argv[1])=="playerposttransition") {
        std::uint8_t v[3]{};
        for (int i=0;i<3;++i) {
            char* end=nullptr; const auto value=std::strtoull(argv[i+2],&end,16);
            if (*argv[i+2]=='\0' || *end!='\0' || value>0xff) return EXIT_FAILURE;
            v[i]=static_cast<std::uint8_t>(value);
        }
        std::ifstream rom(argv[5],std::ios::binary); std::array<std::uint8_t,16> table{};
        rom.seekg(0x94a20); rom.read(reinterpret_cast<char*>(table.data()),table.size());
        if (!rom) return EXIT_FAILURE;
        const auto result=mslug2::recomp::select_player_post_transition(v[0],v[1],v[2],table);
        if (!result) { std::cout << "unsupported\n"; return EXIT_SUCCESS; }
        std::cout << std::hex << static_cast<unsigned>(result->field_91) << ' ' << static_cast<unsigned>(result->field_92)
            << ' ' << result->field_91_written << ' ' << result->field_92_written << ' ' << result->table_read << '\n';
        return EXIT_SUCCESS;
    }
    if (argc==19 && (std::string_view(argv[1])=="spawnchildmotion" || std::string_view(argv[1])=="spawnchildmotionram")) {
        std::uint32_t v[17]{};
        for (int i=0;i<17;++i) {
            char* end=nullptr; const auto value=std::strtoull(argv[i+2],&end,16);
            if (*argv[i+2]=='\0' || *end!='\0' || value>0xffffffffULL ||
                ((i==10 || i==15 || i==16) && value>0xff)) return EXIT_FAILURE;
            v[i]=static_cast<std::uint32_t>(value);
        }
        mslug2::recomp::MotionNode child{};
        child.world_x=v[11]; child.world_y=v[12]; child.previous_x=v[13]; child.previous_y=v[14];
        child.stamp=static_cast<std::uint8_t>(v[15]);
        auto out=mslug2::recomp::initialize_child_motion(child,v[0],v[1],{v[2],v[3],v[4],v[5]},
            {v[6],v[7],v[8],v[9]},static_cast<std::uint8_t>(v[10]),static_cast<std::uint8_t>(v[16]));
        if (std::string_view(argv[1])=="spawnchildmotionram") {
            mslug2::recomp::CartridgeRam ram{};
            constexpr std::uint32_t actor=0x101494, child_address=0x101b24, ref=0x10e76a;
            const auto put32=[&](std::uint32_t address,std::uint32_t value) {
                for (unsigned i=0;i<4;++i) ram.bytes[address-0x100000U+i]=static_cast<std::uint8_t>(value>>(24-8*i));
            };
            for (unsigned i=0;i<4;++i) { put32(actor+0x3c+4*i,v[2+i]); put32(ref+0x14+4*i,v[6+i]); }
            ram.bytes[ref-0x100000U+0x25]=static_cast<std::uint8_t>(v[10]);
            for (unsigned i=0;i<4;++i) put32(child_address+0x3c+4*i,v[11+i]);
            ram.bytes[child_address-0x100000U+0x4c]=static_cast<std::uint8_t>(v[15]);
            ram.bytes[0x5b0a]=static_cast<std::uint8_t>(v[16]);
            const auto result=mslug2::recomp::initialize_child_motion_in_work_ram(ram,actor,child_address,v[0],v[1]);
            if (!result) { std::cout << "unsupported\n"; return EXIT_SUCCESS; }
            const auto read32=[&](std::uint32_t address) {
                std::uint32_t value=0; for (unsigned i=0;i<4;++i) value=(value<<8)|ram.bytes[address-0x100000U+i]; return value;
            };
            for (unsigned i=0;i<9;++i) std::cout << std::hex << read32(child_address+0x28+4*i) << ' ';
            std::cout << static_cast<unsigned>(ram.bytes[child_address-0x100000U+0x4c]) << ' '
                << static_cast<unsigned>(ram.bytes[child_address-0x100000U+0x4d]) << '\n';
            return EXIT_SUCCESS;
        }
        std::cout << std::hex << out.node.local_x << ' ' << out.node.local_y << ' ' << out.node.velocity_x << ' ' << out.node.velocity_y
            << ' ' << out.parent_address << ' ' << out.node.world_x << ' ' << out.node.world_y << ' ' << out.node.previous_x << ' ' << out.node.previous_y
            << ' ' << static_cast<unsigned>(out.node.stamp) << ' ' << static_cast<unsigned>(out.node.fractional_carry) << '\n';
        return EXIT_SUCCESS;
    }
    if (argc==4 && std::string_view(argv[1])=="spawnchildflags") {
        char* end=nullptr; const auto d0=std::strtoull(argv[2],&end,16);
        if (*argv[2]=='\0' || *end!='\0' || d0>0xffffffffULL) return EXIT_FAILURE;
        const auto parent=std::strtoull(argv[3],&end,16);
        if (*argv[3]=='\0' || *end!='\0' || parent>0xff) return EXIT_FAILURE;
        const auto result=mslug2::recomp::initialize_spawn_child_flags(static_cast<std::uint32_t>(d0),static_cast<std::uint8_t>(parent));
        std::cout << std::hex << result.d0 << ' ' << static_cast<unsigned>(result.child_flags_13) << ' '
            << static_cast<unsigned>(result.zero) << '\n';
        return EXIT_SUCCESS;
    }
    if ((argc==12 && (std::string_view(argv[1])=="objectallocation" || std::string_view(argv[1])=="objectallocationram")) ||
        (argc==13 && std::string_view(argv[1])=="playerpostspawnram") ||
        (argc==14 && std::string_view(argv[1])=="playerpostspawninitram") ||
        (argc==31 && std::string_view(argv[1])=="playerpostspawncomplete")) {
        std::uint32_t v[10]{};
        for (int i=0;i<10;++i) {
            char* end=nullptr; const auto value=std::strtoull(argv[i+2],&end,16);
            const auto limit=i<7 ? 0xffffffffULL : i<9 ? 0xffffULL : 0xffULL;
            if (*argv[i+2]=='\0' || *end!='\0' || value>limit) return EXIT_FAILURE;
            v[i]=static_cast<std::uint32_t>(value);
        }
        const mslug2::recomp::ObjectAllocationInput input{v[0],v[1],v[2],v[3],v[4],v[5],v[6],
            static_cast<std::uint16_t>(v[7]),static_cast<std::uint16_t>(v[8]),static_cast<std::uint8_t>(v[9])};
        if (std::string_view(argv[1])=="objectallocationram" || std::string_view(argv[1])=="playerpostspawnram" ||
            std::string_view(argv[1])=="playerpostspawninitram" || std::string_view(argv[1])=="playerpostspawncomplete") {
            mslug2::recomp::CartridgeRam ram{};
            const auto put=[&](std::uint32_t address,std::uint32_t value,std::uint8_t width) {
                if (address<0x100000U || static_cast<std::uint64_t>(address-0x100000U)+width>ram.bytes.size()) return false;
                for (std::size_t i=0;i<width;++i) ram.bytes[address-0x100000U+i]=static_cast<std::uint8_t>(value>>(8U*(width-1U-i)));
                return true;
            };
            if (!put(0x105acc,input.free_head,4) || !put(0x105ad0,input.available,2)) return EXIT_FAILURE;
            if (static_cast<std::uint16_t>(input.d0)<input.available &&
                (!put(input.free_head+8,input.free_next,4) || !put(input.parent+8,input.parent_next,4) ||
                 !put(input.parent+0x10,input.parent_priority,2) || !put(input.parent+0x66,input.parent_field_66,1))) return EXIT_FAILURE;
            std::optional<mslug2::recomp::PlayerPostSpawnAllocation> spawn;
            std::optional<mslug2::recomp::PlayerPostSpawnInitialized> initialized;
            std::optional<mslug2::recomp::PlayerPostSpawnCompleted> completed;
            std::optional<mslug2::recomp::ObjectAllocationPlan> result;
            if (std::string_view(argv[1])=="playerpostspawnram" || std::string_view(argv[1])=="playerpostspawninitram" ||
                std::string_view(argv[1])=="playerpostspawncomplete") {
                char* end=nullptr; const auto field=std::strtoull(argv[12],&end,16);
                if (*argv[12]=='\0' || *end!='\0' || field>0xffff || input.handler!=0x964be || input.parent!=0x1013ec ||
                    static_cast<std::uint16_t>(input.d0)!=0x2c || !put(0x101500,static_cast<std::uint32_t>(field),2)) return EXIT_FAILURE;
                if (std::string_view(argv[1])=="playerpostspawninitram" || std::string_view(argv[1])=="playerpostspawncomplete") {
                    const auto flags=std::strtoull(argv[13],&end,16);
                    if (*argv[13]=='\0' || *end!='\0' || flags>0xff || !put(0x1014a7,static_cast<std::uint32_t>(flags),1)) return EXIT_FAILURE;
                    if (std::string_view(argv[1])=="playerpostspawncomplete") {
                        std::uint32_t m[17]{};
                        for (int i=0;i<17;++i) {
                            const auto value=std::strtoull(argv[14+i],&end,16);
                            if (*argv[14+i]=='\0' || *end!='\0' || value>0xffffffffULL ||
                                ((i==10 || i==15 || i==16) && value>0xff)) return EXIT_FAILURE;
                            m[i]=static_cast<std::uint32_t>(value);
                        }
                        if (m[0]!=0 || m[1]!=0x10) return EXIT_FAILURE;
                        for (unsigned i=0;i<4;++i)
                            if (!put(0x1014d0+4*i,m[2+i],4) || !put(0x10e77e + 4*i,m[6+i],4) ||
                                !put(input.free_head+0x3c+4*i,m[11+i],4)) return EXIT_FAILURE;
                        if (!put(0x10e78f,m[10],1) || !put(input.free_head+0x4c,m[15],1) || !put(0x105b0a,m[16],1)) return EXIT_FAILURE;
                        completed=mslug2::recomp::complete_player_post_spawn(ram,0x101494,input.d0,input.d7);
                        if (completed) initialized=completed->initialized;
                    } else initialized=mslug2::recomp::initialize_player_post_spawn(ram,0x101494,input.d0,input.d7);
                    if (initialized) spawn=initialized->spawn;
                } else spawn=mslug2::recomp::allocate_player_post_spawn(ram,0x101494,input.d0,input.d7);
                if (spawn) result=spawn->allocation;
            } else result=mslug2::recomp::allocate_object_in_work_ram(ram,input.d0,input.d7,input.handler,input.parent);
            if (!result) { std::cout << "unsupported\n"; return EXIT_SUCCESS; }
            std::cout << std::hex << result->d0 << ' ' << result->d7 << ' ' << result->a0 << ' ' << result->a1 << ' '
                << result->a5 << ' ' << static_cast<unsigned>(result->carry);
            for (std::size_t i=0;i<result->write_count;++i) {
                const auto& write=result->writes[i]; std::uint32_t value=0;
                for (std::size_t j=0;j<write.width;++j) value=(value<<8)|ram.bytes[write.address-0x100000U+j];
                std::cout << ' ' << value;
            }
            if (spawn) {
                const auto at=result->a0-0x100000U+spawn->followup.child_field_offset;
                const auto field=static_cast<std::uint16_t>((static_cast<std::uint16_t>(ram.bytes[at])<<8)|ram.bytes[at+1]);
                std::cout << ' ' << field << ' ' << spawn->followup.first_callback << ' ' << spawn->followup.second_callback << ' '
                    << spawn->followup.second_d0 << ' ' << spawn->followup.second_d1;
            }
            if (initialized) std::cout << ' ' << initialized->flags.d0 << ' '
                << static_cast<unsigned>(ram.bytes[result->a0-0x100000U+0x13U]);
            if (completed) {
                for (unsigned i=0;i<9;++i) {
                    std::uint32_t value=0;
                    for (unsigned j=0;j<4;++j) value=(value<<8)|ram.bytes[result->a0-0x100000U+0x28U+4*i+j];
                    std::cout << ' ' << value;
                }
                std::cout << ' ' << static_cast<unsigned>(ram.bytes[result->a0-0x100000U+0x4cU]) << ' '
                    << static_cast<unsigned>(ram.bytes[result->a0-0x100000U+0x4dU]);
            }
            std::cout << '\n'; return EXIT_SUCCESS;
        }
        const auto result=mslug2::recomp::plan_object_allocation({v[0],v[1],v[2],v[3],v[4],v[5],v[6],
            static_cast<std::uint16_t>(v[7]),static_cast<std::uint16_t>(v[8]),static_cast<std::uint8_t>(v[9])});
        if (!result) { std::cout << "unsupported\n"; return EXIT_SUCCESS; }
        std::cout << std::hex << result->d0 << ' ' << result->d7 << ' ' << result->a0 << ' ' << result->a1 << ' '
            << result->a5 << ' ' << static_cast<unsigned>(result->carry) << ' ' << static_cast<unsigned>(result->write_count);
        for (std::size_t i=0;i<result->write_count;++i)
            std::cout << ' ' << result->writes[i].address << ' ' << static_cast<unsigned>(result->writes[i].width) << ' ' << result->writes[i].value;
        std::cout << '\n'; return EXIT_SUCCESS;
    }
    if (argc==3 && std::string_view(argv[1])=="playerpostspawnplan") {
        char* end=nullptr; const auto value=std::strtoull(argv[2],&end,16);
        if (*argv[2]=='\0' || *end!='\0' || value>0xffff) return EXIT_FAILURE;
        const auto result=mslug2::recomp::plan_player_post_spawn(static_cast<std::uint16_t>(value));
        std::cout << std::hex << result.handler << ' ' << result.allocation_word << ' ' << result.pool << ' '
            << result.child_field_offset << ' ' << result.child_field_value << ' ' << result.first_callback << ' '
            << result.second_callback << ' ' << result.second_d0 << ' ' << result.second_d1 << '\n';
        return EXIT_SUCCESS;
    }
    if (argc>=5 && std::string_view(argv[1])=="playerpostspawnmany" && (argc-2)%3==0) {
        for (int start=2;start<argc;start+=3) {
            std::uint32_t v[3]{};
            for (int i=0;i<3;++i) {
                char* end=nullptr; const auto value=std::strtoull(argv[start+i],&end,16);
                if (*argv[start+i]=='\0' || *end!='\0' || value>0xff) return EXIT_FAILURE;
                v[i]=static_cast<std::uint32_t>(value);
            }
            const auto result=mslug2::recomp::decide_player_post_spawn(static_cast<std::uint8_t>(v[0]),
                static_cast<std::uint8_t>(v[1]),static_cast<std::uint8_t>(v[2]));
            std::cout << std::hex << static_cast<unsigned>(result.field_92) << ' '
                << static_cast<unsigned>(result.field_92_written) << ' ' << static_cast<unsigned>(result.spawn_requested) << '\n';
        }
        return EXIT_SUCCESS;
    }
    if (argc>=8 && std::string_view(argv[1])=="playerpostchecksmany" && (argc-2)%6==0) {
        for (int start=2;start<argc;start+=6) {
            std::uint32_t v[6]{};
            for (int i=0;i<6;++i) {
                char* end=nullptr; const auto value=std::strtoull(argv[start+i],&end,16);
                if (*argv[start+i]=='\0' || *end!='\0' || value>((i==2||i==3) ? 0xffffULL : 0xffULL)) return EXIT_FAILURE;
                v[i]=static_cast<std::uint32_t>(value);
            }
            const auto result=mslug2::recomp::step_player_post_frame_checks(static_cast<std::uint8_t>(v[0]),
                static_cast<std::uint8_t>(v[1]),static_cast<std::uint16_t>(v[2]),static_cast<std::uint16_t>(v[3]),
                static_cast<std::uint8_t>(v[4]),static_cast<std::uint8_t>(v[5]));
            std::cout << std::hex << static_cast<unsigned>(result.activation.activation) << ' ' << result.activation.marker << ' '
                << static_cast<unsigned>(result.activation.activation_written) << ' ' << static_cast<unsigned>(result.activation.marker_written) << ' '
                << result.counter.counter << ' ' << static_cast<unsigned>(result.counter.field_92) << ' '
                << static_cast<unsigned>(result.counter.counter_written) << ' ' << static_cast<unsigned>(result.counter.field_92_written) << '\n';
        }
        return EXIT_SUCCESS;
    }
    if (argc>=5 && std::string_view(argv[1])=="playerpostactivationmany" && (argc-2)%3==0) {
        for (int start=2;start<argc;start+=3) {
            std::uint32_t v[3]{};
            for (int i=0;i<3;++i) {
                char* end=nullptr; const auto value=std::strtoull(argv[start+i],&end,16);
                if (*argv[start+i]=='\0' || *end!='\0' || value>(i==2 ? 0xffffULL : 0xffULL)) return EXIT_FAILURE;
                v[i]=static_cast<std::uint32_t>(value);
            }
            const auto result=mslug2::recomp::update_player_post_frame_activation(
                static_cast<std::uint8_t>(v[0]),static_cast<std::uint8_t>(v[1]),static_cast<std::uint16_t>(v[2]));
            std::cout << std::hex << static_cast<unsigned>(result.activation) << ' ' << result.marker << ' '
                << static_cast<unsigned>(result.activation_written) << ' ' << static_cast<unsigned>(result.marker_written) << '\n';
        }
        return EXIT_SUCCESS;
    }
    if (argc>=5 && std::string_view(argv[1])=="playerpostcountermany" && (argc-2)%3==0) {
        for (int start=2;start<argc;start+=3) {
            std::uint32_t v[3]{};
            for (int i=0;i<3;++i) {
                char* end=nullptr; const auto value=std::strtoull(argv[start+i],&end,16);
                if (*argv[start+i]=='\0' || *end!='\0' || value>(i==0 ? 0xffffULL : 0xffULL)) return EXIT_FAILURE;
                v[i]=static_cast<std::uint32_t>(value);
            }
            const auto result=mslug2::recomp::tick_player_post_frame_counter(
                static_cast<std::uint16_t>(v[0]),static_cast<std::uint8_t>(v[1]),static_cast<std::uint8_t>(v[2]));
            std::cout << std::hex << result.counter << ' ' << static_cast<unsigned>(result.field_92) << ' '
                << static_cast<unsigned>(result.counter_written) << ' ' << static_cast<unsigned>(result.field_92_written) << '\n';
        }
        return EXIT_SUCCESS;
    }
    if (argc==10 && std::string_view(argv[1])=="interactionmemorytwo") {
        std::vector<std::uint8_t> ram(0x10000);
        const auto load=[&](int arg, std::uint32_t address, std::size_t count) {
            const std::string_view text{argv[arg]}; if (text.size()!=count*2) return false;
            for (std::size_t i=0;i<count;++i) {
                const std::string pair{text.substr(i*2,2)}; char* end=nullptr;
                const auto value=std::strtoul(pair.c_str(),&end,16);
                if (*end!='\0' || value>0xff) return false;
                ram[address-0x100000+i]=static_cast<std::uint8_t>(value);
            }
            return true;
        };
        if (!load(2,0x101494,0x6a) || !load(3,0x106386,0x80) || !load(4,0x10ed00,0x6a) ||
            !load(5,0x10eb00,0x6a) || !load(6,0x10ee00,0x0c) || !load(7,0x10ea00,0x0c) || !load(8,0x10c521,1)) return EXIT_FAILURE;
        char* end=nullptr; const auto speed=std::strtoull(argv[9],&end,16);
        if (*argv[9]=='\0' || *end!='\0' || speed>0xffffffffULL) return EXIT_FAILURE;
        const std::array<mslug2::recomp::TerrainDataRange,1> ranges{{{0x100000,ram}}};
        const auto snapshot=mslug2::recomp::read_interaction_registry_snapshot(ranges,0x101494,static_cast<std::uint32_t>(speed));
        if (!snapshot) { std::cout << "unsupported\n"; return EXIT_SUCCESS; }
        mslug2::recomp::InteractionRegistryRegisters registers{}; registers.actor_flags=snapshot->actor_flags;
        const auto result=mslug2::recomp::scan_interaction_registry(snapshot->inhibit,snapshot->actor,snapshot->slots,registers);
        if (!result || !mslug2::recomp::apply_interaction_registry_flags(*snapshot,*result,0x100000,ram)) {
            std::cout << "unsupported\n"; return EXIT_SUCCESS;
        }
        const auto& r=result->registers;
        std::cout << std::hex << r.d0 << ' ' << r.d1 << ' ' << r.d2 << ' ' << r.d3 << ' ' << r.d4 << ' ' << r.d5 << ' '
            << r.d7 << ' ' << static_cast<unsigned>(r.actor_flags) << ' ' << static_cast<unsigned>(result->object_flags[0]) << ' '
            << static_cast<unsigned>(result->object_flags[1]) << ' ' << r.d6 << ' ' << r.a0 << ' ' << r.a4 << ' '
            << static_cast<unsigned>(ram[0x14a7]) << ' ' << static_cast<unsigned>(ram[0xed13]) << ' ' << static_cast<unsigned>(ram[0xeb13]) << '\n';
        return EXIT_SUCCESS;
    }
    if (argc==42 && std::string_view(argv[1])=="interactionregistrytwo") {
        std::array<mslug2::recomp::InteractionCandidateInput,2> inputs{};
        for (int row=0;row<2;++row) {
            std::uint32_t v[20]{};
            for (int i=0;i<20;++i) {
                const auto* arg=argv[2+row*20+i]; char* end=nullptr; const auto value=std::strtoull(arg,&end,16);
                const auto limit=i<12 ? 0xffffffffULL : i<18 ? 0xffffULL : 0xffULL;
                if (*arg=='\0' || *end!='\0' || value>limit) return EXIT_FAILURE;
                v[i]=static_cast<std::uint32_t>(value);
            }
            inputs[row]={v[0],v[1],v[2],v[3],v[4],v[5],v[6],v[7],v[8],v[9],v[10],v[11],
                static_cast<std::uint16_t>(v[12]),static_cast<std::uint16_t>(v[13]),static_cast<std::uint16_t>(v[14]),
                static_cast<std::uint16_t>(v[15]),static_cast<std::uint16_t>(v[16]),static_cast<std::uint16_t>(v[17]),
                static_cast<std::uint8_t>(v[18]),static_cast<std::uint8_t>(v[19])};
        }
        std::array<mslug2::recomp::InteractionRegistrySlot,16> slots{};
        slots[0]={0x10ed00,0,inputs[0].object_flags,inputs[0]};
        slots[1]={0x10eb00,1,inputs[1].object_flags,inputs[1]};
        mslug2::recomp::InteractionRegistryRegisters initial{}; initial.actor_flags=inputs[0].actor_flags;
        const auto result=mslug2::recomp::scan_interaction_registry(0,0x101494,slots,initial);
        if (!result) { std::cout << "unsupported\n"; return EXIT_SUCCESS; }
        const auto& r=result->registers;
        std::cout << std::hex << r.d0 << ' ' << r.d1 << ' ' << r.d2 << ' ' << r.d3 << ' ' << r.d4 << ' ' << r.d5 << ' '
            << r.d7 << ' ' << static_cast<unsigned>(r.actor_flags) << ' ' << static_cast<unsigned>(result->object_flags[0]) << ' '
            << static_cast<unsigned>(result->object_flags[1]) << ' ' << r.d6 << ' ' << r.a0 << ' ' << r.a4 << '\n';
        return EXIT_SUCCESS;
    }
    if (argc==22 && (std::string_view(argv[1])=="interactioncandidate" || std::string_view(argv[1])=="interactionregistryone")) {
        std::uint32_t v[20]{};
        for (int i=0;i<20;++i) {
            char* end=nullptr; const auto value=std::strtoull(argv[i+2],&end,16);
            const auto limit=i<12 ? 0xffffffffULL : i<18 ? 0xffffULL : 0xffULL;
            if (*argv[i+2]=='\0' || *end!='\0' || value>limit) return EXIT_FAILURE;
            v[i]=static_cast<std::uint32_t>(value);
        }
        const mslug2::recomp::InteractionCandidateInput input{v[0],v[1],v[2],v[3],v[4],v[5],v[6],v[7],v[8],v[9],v[10],v[11],
            static_cast<std::uint16_t>(v[12]),static_cast<std::uint16_t>(v[13]),static_cast<std::uint16_t>(v[14]),
            static_cast<std::uint16_t>(v[15]),static_cast<std::uint16_t>(v[16]),static_cast<std::uint16_t>(v[17]),
            static_cast<std::uint8_t>(v[18]),static_cast<std::uint8_t>(v[19])};
        if (std::string_view(argv[1])=="interactionregistryone") {
            std::array<mslug2::recomp::InteractionRegistrySlot,16> slots{};
            slots[0]={0x10ed00,0,input.object_flags,input};
            mslug2::recomp::InteractionRegistryRegisters initial{}; initial.actor_flags=input.actor_flags;
            const auto registry=mslug2::recomp::scan_interaction_registry(0,0x101494,slots,initial);
            if (!registry) { std::cout << "unsupported\n"; return EXIT_SUCCESS; }
            const auto& r=registry->registers;
            std::cout << std::hex << r.d0 << ' ' << r.d1 << ' ' << r.d2 << ' ' << r.d3 << ' ' << r.d4 << ' ' << r.d5 << ' '
                << r.d7 << ' ' << static_cast<unsigned>(r.actor_flags) << ' ' << static_cast<unsigned>(registry->object_flags[0]) << ' '
                << r.d6 << ' ' << r.a0 << ' ' << r.a4 << '\n';
            return EXIT_SUCCESS;
        }
        const auto result=mslug2::recomp::resolve_interaction_candidate(input);
        std::cout << std::hex << result.d0 << ' ' << result.d1 << ' ' << result.d2 << ' ' << result.d3 << ' '
            << result.d4 << ' ' << result.d5 << ' ' << result.d7 << ' ' << static_cast<unsigned>(result.actor_flags) << ' '
            << static_cast<unsigned>(result.object_flags) << ' ' << static_cast<unsigned>(result.path) << '\n';
        return EXIT_SUCCESS;
    }
    if (argc==9 && std::string_view(argv[1])=="interactiondescriptor") {
        std::uint32_t v[7]{};
        for (int i=0;i<7;++i) {
            char* end=nullptr; const auto value=std::strtoull(argv[i+2],&end,16);
            if (*argv[i+2]=='\0' || *end!='\0' || value>((i==0||i==3||i==4) ? 0xffffULL : 0xffffffffULL)) return EXIT_FAILURE;
            v[i]=static_cast<std::uint32_t>(value);
        }
        const auto result=mslug2::recomp::interaction_descriptor_check(static_cast<std::uint16_t>(v[0]),v[1],v[2],
            static_cast<std::uint16_t>(v[3]),static_cast<std::uint16_t>(v[4]),v[5],v[6]);
        std::cout << std::hex << result.d0 << ' ' << result.d7 << '\n';
        return EXIT_SUCCESS;
    }
    if (argc==11 && std::string_view(argv[1])=="interactionflags") {
        std::uint32_t v[9]{};
        for (int i=0;i<9;++i) {
            char* end=nullptr; const auto value=std::strtoull(argv[i+2],&end,16);
            const auto limit=i<4 ? 0xffffffffULL : i<7 ? 0xffffULL : 0xffULL;
            if (*argv[i+2]=='\0' || *end!='\0' || value>limit) return EXIT_FAILURE;
            v[i]=static_cast<std::uint32_t>(value);
        }
        const auto result=mslug2::recomp::interaction_horizontal_flags({v[0],v[1],v[2],v[3],false},
            static_cast<std::uint16_t>(v[4]),static_cast<std::uint16_t>(v[5]),static_cast<std::uint16_t>(v[6]),
            static_cast<std::uint8_t>(v[7]),static_cast<std::uint8_t>(v[8]));
        if (!result) return EXIT_FAILURE;
        std::cout << std::hex << result->d5 << ' ' << static_cast<unsigned>(result->actor_flags) << ' '
            << static_cast<unsigned>(result->object_flags) << '\n';
        return EXIT_SUCCESS;
    }
    if (argc==9 && std::string_view(argv[1])=="interactionhorizontal") {
        std::uint32_t v[7]{};
        for (int i=0;i<7;++i) {
            char* end=nullptr; const auto value=std::strtoull(argv[i+2],&end,16);
            if (*argv[i+2]=='\0' || *end!='\0' || value>(i==4 ? 0xffULL : i>=5 ? 0xffffULL : 0xffffffffULL)) return EXIT_FAILURE;
            v[i]=static_cast<std::uint32_t>(value);
        }
        const auto result=mslug2::recomp::interaction_horizontal_entry(v[0],v[1],v[2],v[3],
            static_cast<std::uint8_t>(v[4]),static_cast<std::uint16_t>(v[5]),static_cast<std::uint16_t>(v[6]));
        std::cout << std::hex << result.d0 << ' ' << result.d3 << ' ' << result.d4 << ' ' << result.d5 << ' '
            << static_cast<unsigned>(result.rejected) << '\n';
        return EXIT_SUCCESS;
    }
    if (argc==9 && std::string_view(argv[1])=="interactionvertical") {
        std::uint32_t v[7]{};
        for (int i=0;i<7;++i) {
            char* end=nullptr; const auto value=std::strtoull(argv[i+2],&end,16);
            if (*argv[i+2]=='\0' || *end!='\0' || value>(i>=5 ? 0xffffULL : 0xffffffffULL)) return EXIT_FAILURE;
            v[i]=static_cast<std::uint32_t>(value);
        }
        const auto result=mslug2::recomp::interaction_vertical_check(v[0],v[1],v[2],v[3],v[4],
            static_cast<std::uint16_t>(v[5]),static_cast<std::uint16_t>(v[6]));
        std::cout << std::hex << result.d1 << ' ' << result.d2 << ' ' << result.d3 << ' '
            << result.d4 << ' ' << result.d5 << ' ' << static_cast<unsigned>(result.path) << '\n';
        return EXIT_SUCCESS;
    }
    if (argc==39 && std::string_view(argv[1])=="interactionbounded") {
        std::uint32_t v[37]{};
        for (int i=0;i<37;++i) {
            char* end=nullptr; const auto value=std::strtoull(argv[i+2],&end,16);
            if (*argv[i+2]=='\0' || *end!='\0' || value>0xffffffffULL ||
                ((i==0 || (i>=6 && i%2==0)) && value>0xff)) return EXIT_FAILURE;
            v[i]=static_cast<std::uint32_t>(value);
        }
        std::array<mslug2::recomp::InteractionSlot,16> slots{};
        for (std::size_t i=0;i<slots.size();++i) slots[i]={v[5+2*i],static_cast<std::uint8_t>(v[6+2*i])};
        const auto result=mslug2::recomp::scan_inactive_interactions(static_cast<std::uint8_t>(v[0]),slots,
            {v[1],v[2],v[3],v[4]});
        if (!result) { std::cout << "unsupported\n"; return EXIT_SUCCESS; }
        std::cout << std::hex << result->d6 << ' ' << result->d7 << ' ' << result->a0 << ' ' << result->a4 << '\n';
        return EXIT_SUCCESS;
    }
    if (argc>=6 && std::string_view(argv[1])=="terrainmarkermany" && (argc-2)%4==0) {
        for (int start=2;start<argc;start+=4) {
            std::uint32_t v[4]{};
            for (int i=0;i<4;++i) {
                char* end=nullptr; const auto value=std::strtoull(argv[start+i],&end,16);
                const auto limit=i==1?0xffULL:i==3?0xffffULL:0xffffffffULL;
                if (*argv[start+i]=='\0'||*end!='\0'||value>limit) return EXIT_FAILURE;
                v[i]=static_cast<std::uint32_t>(value);
            }
            const auto r=mslug2::recomp::transition_terrain_marker(v[0],static_cast<std::uint8_t>(v[1]),
                v[2],static_cast<std::uint16_t>(v[3]));
            std::cout << std::hex << r.cell << ' ' << static_cast<unsigned>(r.marker) << ' ' << r.flags << '\n';
        }
        return EXIT_SUCCESS;
    }
    if (argc>=5 && std::string_view(argv[1])=="groundedphasemany" && (argc-2)%3==0) {
        for (int start=2;start<argc;start+=3) {
            std::uint32_t v[3]{};
            for (int i=0;i<3;++i) {
                char* end=nullptr; const auto value=std::strtoull(argv[start+i],&end,16);
                if (*argv[start+i]=='\0'||*end!='\0'||value>(i==0?0xffffffffULL:0xffffULL)) return EXIT_FAILURE;
                v[i]=static_cast<std::uint32_t>(value);
            }
            std::cout << std::hex << mslug2::recomp::adjust_grounded_collision_phase(v[0],
                static_cast<std::uint16_t>(v[1]),static_cast<std::uint16_t>(v[2])) << '\n';
        }
        return EXIT_SUCCESS;
    }
    if (argc>=10 && std::string_view(argv[1])=="playergroundcomposedmany" && (argc-4)%6==0) {
        std::ifstream p1{argv[2],std::ios::binary}, p2{argv[3],std::ios::binary};
        std::array<std::uint8_t,0x48> masks{}; std::array<std::uint8_t,0x280> table{};
        p1.seekg(0x99e9a); p1.read(reinterpret_cast<char*>(masks.data()),masks.size());
        p2.seekg(0x1e0086); p2.read(reinterpret_cast<char*>(table.data()),table.size());
        if (!p1 || !p2) return EXIT_FAILURE;
        for (int start=4;start<argc;start+=6) {
            std::uint32_t v[6]{};
            for (int i=0;i<6;++i) {
                char* end=nullptr; const auto value=std::strtoull(argv[start+i],&end,16);
                const auto limit=(i==1||i==5)?0xffffULL:(i==3||i==4)?0xffULL:0xffffffffULL;
                if (*argv[start+i]=='\0'||*end!='\0'||value>limit) return EXIT_FAILURE;
                v[i]=static_cast<std::uint32_t>(value);
            }
            const auto result=mslug2::recomp::prepare_grounded_collision_from_surface(v[0],static_cast<std::uint16_t>(v[1]),
                static_cast<std::uint16_t>(v[5]),v[2],static_cast<std::uint8_t>(v[3]),static_cast<std::uint8_t>(v[4]),masks,table);
            if (!result) { std::cout << "unsupported\n"; continue; }
            std::cout << std::hex << result->delta_x << ' ' << result->delta_y << ' ' << result->field_4356 << ' '
                << static_cast<unsigned>(result->flags_13) << ' ' << static_cast<unsigned>(result->field_435a) << ' '
                << static_cast<unsigned>(result->field_435b) << '\n';
        }
        return EXIT_SUCCESS;
    }
    if (argc>=5 && std::string_view(argv[1])=="groundprojectionmany" && (argc-3)%2==0) {
        std::ifstream rom{argv[2],std::ios::binary}; std::array<std::uint8_t,0x280> table{};
        rom.seekg(0x1e0086); rom.read(reinterpret_cast<char*>(table.data()),table.size());
        if (!rom) return EXIT_FAILURE;
        for (int start=3;start<argc;start+=2) {
            std::uint32_t v[2]{};
            for (int i=0;i<2;++i) {
                char* end=nullptr; const auto value=std::strtoull(argv[start+i],&end,16);
                if (*argv[start+i]=='\0'||*end!='\0'||value>(i==0?0xffffffffULL:0xffffULL)) return EXIT_FAILURE;
                v[i]=static_cast<std::uint32_t>(value);
            }
            const auto result=mslug2::recomp::project_grounded_speed(v[0],static_cast<std::uint16_t>(v[1]),table);
            if (!result) return EXIT_FAILURE;
            std::cout << std::hex << result->vertical << ' ' << result->horizontal << '\n';
        }
        return EXIT_SUCCESS;
    }
    if (argc>=11 && std::string_view(argv[1])=="playergroundprepmany" && (argc-3)%8==0) {
        std::ifstream rom{argv[2],std::ios::binary}; std::array<std::uint8_t,0x48> masks{};
        rom.seekg(0x99e9a); rom.read(reinterpret_cast<char*>(masks.data()),masks.size());
        if (!rom) return EXIT_FAILURE;
        for (int start=3;start<argc;start+=8) {
            std::uint32_t v[8]{};
            for (int i=0;i<8;++i) {
                char* end=nullptr; const auto value=std::strtoull(argv[start+i],&end,16);
                const auto limit=i==1?0xffffULL:(i==3||i==4)?0xffULL:i==5?1ULL:0xffffffffULL;
                if (*argv[start+i]=='\0'||*end!='\0'||value>limit) return EXIT_FAILURE;
                v[i]=static_cast<std::uint32_t>(value);
            }
            const auto projection=v[5]?std::optional{mslug2::recomp::GroundedProjection{v[6],v[7]}}:std::nullopt;
            const auto result=mslug2::recomp::prepare_grounded_collision(v[0],static_cast<std::uint16_t>(v[1]),v[2],
                static_cast<std::uint8_t>(v[3]),static_cast<std::uint8_t>(v[4]),masks,projection);
            if (!result) { std::cout << "unsupported\n"; continue; }
            std::cout << std::hex << result->delta_x << ' ' << result->delta_y << ' ' << result->field_4356 << ' '
                << static_cast<unsigned>(result->flags_13) << ' ' << static_cast<unsigned>(result->field_435a) << ' '
                << static_cast<unsigned>(result->field_435b) << '\n';
        }
        return EXIT_SUCCESS;
    }
    if (argc == 6 && (std::string_view(argv[1]) == "terrainxshort" || std::string_view(argv[1]) == "terrainyaway")) {
        std::uint32_t v[4]{};
        for (int i=0; i<4; ++i) {
            char* end=nullptr; const auto value=std::strtoull(argv[i+2],&end,16);
            if (*argv[i+2]=='\0' || *end!='\0' || value > (i==3 ? 0xffffULL : 0xffffffffULL)) return EXIT_FAILURE;
            v[i]=static_cast<std::uint32_t>(value);
        }
        const auto result=std::string_view(argv[1]) == "terrainyaway" ?
            mslug2::recomp::advance_shaped_terrain_y_away_same_cell(v[0],v[1],v[2],static_cast<std::uint16_t>(v[3])) :
            mslug2::recomp::advance_shaped_terrain_x_short_same_cell(v[0],v[1],v[2],static_cast<std::uint16_t>(v[3]));
        if (!result) { std::cout << "unsupported\n"; return EXIT_SUCCESS; }
        std::cout << std::hex << result->position << ' ' << result->remaining << ' '
                  << static_cast<unsigned>(result->negative_direction) << '\n';
        return EXIT_SUCCESS;
    }
    if ((argc == 13 || argc == 14) && std::string_view(argv[1]) == "dynamicterrainloop") {
        const std::string_view hex{argv[2]};
        if (hex.empty() || hex.size()%2) return EXIT_FAILURE;
        std::vector<std::uint8_t> descriptor;
        for (std::size_t i=0; i<hex.size(); i+=2) {
            const std::string byte{hex.substr(i,2)}; char* end=nullptr;
            const auto value=std::strtoul(byte.c_str(),&end,16);
            if (*end != '\0' || value > 0xffUL) return EXIT_FAILURE;
            descriptor.push_back(static_cast<std::uint8_t>(value));
        }
        std::uint32_t v[11]{};
        for (int i=0; i<argc-3; ++i) {
            char* end=nullptr; const auto value=std::strtoull(argv[3+i],&end,16);
            const auto limit=i==6 ? 0xffffULL : i>=8 ? 0xffULL : 0xffffffffULL;
            if (*argv[3+i]=='\0' || *end!='\0' || value>limit) return EXIT_FAILURE;
            v[i]=static_cast<std::uint32_t>(value);
        }
        if (v[0]>0xffffffd9U || v[1]==0) return EXIT_FAILURE;
        const std::array<std::uint8_t,4> pointer{{static_cast<std::uint8_t>(v[1]>>24),static_cast<std::uint8_t>(v[1]>>16),
            static_cast<std::uint8_t>(v[1]>>8),static_cast<std::uint8_t>(v[1])}};
        const std::array<mslug2::recomp::TerrainDataRange,2> ranges{{{v[0]+0x26,pointer},{v[1],descriptor}}};
        const mslug2::recomp::TerrainCollisionLoopInput input{v[0],v[2],v[3],v[4],v[5],
            static_cast<std::uint16_t>(v[6]),v[7],static_cast<std::uint8_t>(v[8]),static_cast<std::uint8_t>(v[9]),
            static_cast<std::uint8_t>(v[10])};
        const auto result=mslug2::recomp::solve_dynamic_terrain_collision(input,ranges);
        if (!result) { std::cout << "unsupported\n"; return EXIT_SUCCESS; }
        std::cout << std::hex << result->x << ' ' << result->y << ' ' << result->dx << ' ' << result->dy << ' '
                  << result->accumulator << ' ' << result->group << ' ' << result->shape << ' ' << result->flags << ' '
                  << result->bound_flags << ' ' << static_cast<unsigned>(result->marker_4368) << ' '
                  << static_cast<unsigned>(result->negative_direction) << ' ' << result->steps << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 8 && std::string_view(argv[1]) == "terrainxcontact") {
        std::uint32_t v[6]{};
        for (int i=0; i<6; ++i) {
            char* end=nullptr; const auto value=std::strtoull(argv[i+2],&end,16);
            if (*argv[i+2] == '\0' || *end != '\0' || value > (i>=4 ? 0xffffULL : 0xffffffffULL)) return EXIT_FAILURE;
            v[i]=static_cast<std::uint32_t>(value);
        }
        const auto result=mslug2::recomp::contact_terrain_x_same_cell(v[0],v[1],v[2],v[3],
            static_cast<std::uint16_t>(v[4]),static_cast<std::uint16_t>(v[5]));
        if (!result) { std::cout << "unsupported\n"; return EXIT_SUCCESS; }
        std::cout << std::hex << result->position << ' ' << result->remaining << ' ' << result->shape << ' '
                  << result->flags << ' ' << static_cast<unsigned>(result->negative_direction) << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 14 && (std::string_view(argv[1]) == "dynamicterrainsurface" ||
                       std::string_view(argv[1]) == "dynamicterrainground")) {
        const std::string_view hex{argv[2]};
        if (hex.empty() || hex.size() % 2) return EXIT_FAILURE;
        std::vector<std::uint8_t> descriptor;
        for (std::size_t i = 0; i < hex.size(); i += 2) {
            const std::string byte{hex.substr(i,2)};
            char* end = nullptr;
            const auto value = std::strtoul(byte.c_str(), &end, 16);
            if (*end != '\0' || value > 0xffUL) return EXIT_FAILURE;
            descriptor.push_back(static_cast<std::uint8_t>(value));
        }
        std::uint32_t v[11]{};
        for (int i = 0; i < 11; ++i) {
            char* end = nullptr;
            const auto value = std::strtoull(argv[3+i], &end, 16);
            const auto limit = i == 4 || i == 10 ? 0xffffULL : i == 5 || i == 6 ? 0xffULL : 0xffffffffULL;
            if (*argv[3+i] == '\0' || *end != '\0' || value > limit) return EXIT_FAILURE;
            v[i] = static_cast<std::uint32_t>(value);
        }
        if (v[0] > 0xffffffd9U || v[1] == 0) return EXIT_FAILURE;
        const std::array<std::uint8_t, 4> pointer{{static_cast<std::uint8_t>(v[1]>>24),static_cast<std::uint8_t>(v[1]>>16),
            static_cast<std::uint8_t>(v[1]>>8),static_cast<std::uint8_t>(v[1])}};
        const std::array<mslug2::recomp::TerrainDataRange, 2> ranges{{{v[0]+0x26,pointer},{v[1],descriptor}}};
        const auto prior = mslug2::recomp::TerrainSurfaceBest{v[7],v[8],v[9],static_cast<std::uint16_t>(v[10])};
        const auto result = std::string_view(argv[1]) == "dynamicterrainground" ?
            mslug2::recomp::probe_dynamic_ground_surface(prior,v[0],v[2],v[3],static_cast<std::uint16_t>(v[4]),
                static_cast<std::uint8_t>(v[5]),static_cast<std::uint8_t>(v[6]),ranges) :
            mslug2::recomp::probe_dynamic_terrain_surface(prior,v[0],v[2],v[3],static_cast<std::uint16_t>(v[4]),
                static_cast<std::uint8_t>(v[5]),static_cast<std::uint8_t>(v[6]),ranges);
        if (!result) { std::cout << "unsupported\n"; return EXIT_SUCCESS; }
        std::cout << std::hex << result->best.distance << ' ' << result->best.object << ' ' << result->best.cell << ' '
                  << result->best.shape << ' ' << result->flags << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 8 && std::string_view(argv[1]) == "dynamicterrain") {
        const std::string_view hex{argv[2]};
        if (hex.empty() || hex.size() % 2) return EXIT_FAILURE;
        std::vector<std::uint8_t> descriptor;
        for (std::size_t i = 0; i < hex.size(); i += 2) {
            const std::string byte{hex.substr(i,2)};
            char* end = nullptr;
            const auto value = std::strtoul(byte.c_str(), &end, 16);
            if (*end != '\0' || value > 0xffUL) return EXIT_FAILURE;
            descriptor.push_back(static_cast<std::uint8_t>(value));
        }
        std::uint32_t v[5]{};
        for (int i = 0; i < 5; ++i) {
            char* end = nullptr;
            const auto value = std::strtoull(argv[3+i], &end, 16);
            const auto limit = i == 2 || i == 3 ? 0xffULL : 0xffffULL;
            if (*argv[3+i] == '\0' || *end != '\0' || value > limit) return EXIT_FAILURE;
            v[i] = static_cast<std::uint32_t>(value);
        }
        const auto raw = mslug2::recomp::read_dynamic_terrain_cell(descriptor,static_cast<std::uint16_t>(v[0]),static_cast<std::uint16_t>(v[1]));
        if (!raw) { std::cout << "unsupported\n"; return EXIT_SUCCESS; }
        const auto decoded = mslug2::recomp::decode_dynamic_terrain_cell(*raw,static_cast<std::uint8_t>(v[2]),
            static_cast<std::uint8_t>(v[3]),static_cast<std::uint16_t>(v[4]));
        if (!decoded) { std::cout << "trap\n"; return EXIT_SUCCESS; }
        std::cout << std::hex << raw->packed_cell << ' ' << static_cast<unsigned>(raw->special) << ' '
                  << static_cast<unsigned>(raw->in_bounds) << ' ' << decoded->value << ' ' << decoded->flags << ' '
                  << static_cast<unsigned>(decoded->special) << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 2 && std::string_view(argv[1]) == "terrainiteratorinit") {
        const auto result = mslug2::recomp::initialize_terrain_iterator();
        std::cout << std::hex << result.cursor << ' ' << result.dynamic_index << '\n';
        return EXIT_SUCCESS;
    }
    if (argc >= 12 && std::string_view(argv[1]) == "terrainnext" && (argc - 12) % 2 == 0) {
        const auto decode = [](std::string_view text) -> std::optional<std::vector<std::uint8_t>> {
            if (text.empty() || text.size() % 2) return std::nullopt;
            std::vector<std::uint8_t> bytes;
            for (std::size_t i = 0; i < text.size(); i += 2) {
                const std::string part(text.substr(i, 2));
                char* end = nullptr;
                const auto value = std::strtoul(part.c_str(), &end, 16);
                if (*end != '\0' || value > 0xffUL) return std::nullopt;
                bytes.push_back(static_cast<std::uint8_t>(value));
            }
            return bytes;
        };
        const auto parse_address = [](const char* text) -> std::optional<std::uint32_t> {
            char* end = nullptr;
            const auto value = std::strtoull(text, &end, 16);
            if (*text == '\0' || *end != '\0' || value > 0xffffffffULL) return std::nullopt;
            return static_cast<std::uint32_t>(value);
        };
        const auto table = decode(argv[2]);
        std::uint32_t v[9]{};
        if (!table) return EXIT_FAILURE;
        for (int i = 0; i < 9; ++i) {
            const auto value = parse_address(argv[i+3]);
            if (!value || (i == 2 && *value > 0xffffU) || (i == 3 && *value > 0xffU)) return EXIT_FAILURE;
            v[i] = *value;
        }
        std::vector<std::uint32_t> starts;
        std::vector<std::vector<std::uint8_t>> data;
        for (int i = 12; i < argc; i += 2) {
            const auto address = parse_address(argv[i]);
            auto bytes = decode(argv[i+1]);
            if (!address || !bytes) return EXIT_FAILURE;
            starts.push_back(*address);
            data.push_back(std::move(*bytes));
        }
        std::vector<mslug2::recomp::TerrainDataRange> ranges;
        for (std::size_t i = 0; i < starts.size(); ++i) ranges.push_back({starts[i], data[i]});
        const auto result = mslug2::recomp::next_terrain_object_from_ranges(*table, ranges, v[0], v[1],
            static_cast<std::uint16_t>(v[2]), static_cast<std::uint8_t>(v[3]), v[4], {v[5],v[6],v[7],v[8]});
        if (!result) { std::cout << "unsupported\n"; return EXIT_SUCCESS; }
        std::cout << std::hex << result->object << ' ' << result->next_cursor << ' '
                  << result->next_dynamic_index << ' ' << result->dynamic_fallback << '\n';
        return EXIT_SUCCESS;
    }
    if (argc >= 4 && std::string_view(argv[1]) == "terrainbuiltinnext" && (argc - 4) % 2 == 0) {
        const auto decode = [](std::string_view text) -> std::optional<std::vector<std::uint8_t>> {
            if (text.empty() || text.size() % 2) return std::nullopt;
            std::vector<std::uint8_t> bytes;
            for (std::size_t i = 0; i < text.size(); i += 2) {
                const std::string part(text.substr(i, 2));
                char* end = nullptr;
                const auto value = std::strtoul(part.c_str(), &end, 16);
                if (*end != '\0' || value > 0xffUL) return std::nullopt;
                bytes.push_back(static_cast<std::uint8_t>(value));
            }
            return bytes;
        };
        const auto parse_address = [](const char* text) -> std::optional<std::uint32_t> {
            char* end = nullptr;
            const auto value = std::strtoull(text, &end, 16);
            if (*text == '\0' || *end != '\0' || value > 0xffffffffULL) return std::nullopt;
            return static_cast<std::uint32_t>(value);
        };
        const auto table = decode(argv[2]);
        const auto cursor = parse_address(argv[3]);
        if (!table || !cursor) return EXIT_FAILURE;
        std::vector<std::uint32_t> starts;
        std::vector<std::vector<std::uint8_t>> data;
        for (int i = 4; i < argc; i += 2) {
            const auto address = parse_address(argv[i]);
            auto bytes = decode(argv[i+1]);
            if (!address || !bytes) return EXIT_FAILURE;
            starts.push_back(*address);
            data.push_back(std::move(*bytes));
        }
        std::vector<mslug2::recomp::TerrainDataRange> ranges;
        for (std::size_t i = 0; i < starts.size(); ++i) ranges.push_back({starts[i], data[i]});
        const auto result = mslug2::recomp::next_builtin_terrain_object(*table, ranges, *cursor);
        if (!result) { std::cout << "unsupported\n"; return EXIT_SUCCESS; }
        std::cout << std::hex << result->object << ' ' << result->metadata << ' ' << result->target << ' '
                  << result->next_cursor << ' ' << result->dynamic_fallback << '\n';
        return EXIT_SUCCESS;
    }
    if (argc >= 12 && std::string_view(argv[1]) == "terrainselectranges" && (argc - 10) % 2 == 0) {
        std::uint32_t v[8]{};
        for (int i = 0; i < 8; ++i) {
            char* end = nullptr;
            const auto value = std::strtoull(argv[i+2], &end, 16);
            if (*argv[i+2] == '\0' || *end != '\0' || value > (i == 1 ? 0xffffULL : i == 2 ? 0xffULL : 0xffffffffULL)) return EXIT_FAILURE;
            v[i] = static_cast<std::uint32_t>(value);
        }
        std::vector<std::uint32_t> starts;
        std::vector<std::vector<std::uint8_t>> data;
        for (int start = 10; start < argc; start += 2) {
            char* end = nullptr;
            const auto address = std::strtoull(argv[start], &end, 16);
            const std::string_view encoded(argv[start+1]);
            if (*argv[start] == '\0' || *end != '\0' || address > 0xffffffffULL || encoded.empty() || encoded.size() % 2) return EXIT_FAILURE;
            starts.push_back(static_cast<std::uint32_t>(address));
            auto& bytes = data.emplace_back();
            for (std::size_t i = 0; i < encoded.size(); i += 2) {
                const std::string part(encoded.substr(i, 2));
                char* byte_end = nullptr;
                const auto value = std::strtoul(part.c_str(), &byte_end, 16);
                if (*byte_end != '\0' || value > 0xffUL) return EXIT_FAILURE;
                bytes.push_back(static_cast<std::uint8_t>(value));
            }
        }
        std::vector<mslug2::recomp::TerrainDataRange> ranges;
        for (std::size_t i = 0; i < starts.size(); ++i) ranges.push_back({starts[i], data[i]});
        const auto result = mslug2::recomp::select_terrain_candidate_from_ranges(ranges, v[0],
            static_cast<std::uint16_t>(v[1]),static_cast<std::uint8_t>(v[2]),v[3],{v[4],v[5],v[6],v[7]});
        if (!result) { std::cout << "unsupported\n"; return EXIT_SUCCESS; }
        std::cout << std::hex << (result->slot ? v[0] + 0x2cU * *result->slot : 0U) << ' ' << result->next_index << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 16 && std::string_view(argv[1]) == "terrainselectranges2") {
        std::uint32_t v[8]{};
        for (int i = 0; i < 8; ++i) {
            char* end = nullptr;
            const auto value = std::strtoull(argv[i+2], &end, 16);
            if (*argv[i+2] == '\0' || *end != '\0' || value > (i == 1 ? 0xffffULL : i == 2 ? 0xffULL : 0xffffffffULL)) return EXIT_FAILURE;
            v[i] = static_cast<std::uint32_t>(value);
        }
        const auto decode = [](std::string_view text, std::size_t length) -> std::optional<std::vector<std::uint8_t>> {
            if (text.size() != length * 2) return std::nullopt;
            std::vector<std::uint8_t> bytes;
            for (std::size_t i = 0; i < text.size(); i += 2) {
                const std::string part(text.substr(i, 2));
                char* end = nullptr;
                const auto value = std::strtoul(part.c_str(), &end, 16);
                if (*end != '\0' || value > 0xffUL) return std::nullopt;
                bytes.push_back(static_cast<std::uint8_t>(value));
            }
            return bytes;
        };
        auto record0 = decode(argv[10], 0x2a), desc0 = decode(argv[12], 4);
        auto record1 = decode(argv[13], 0x2a), desc1 = decode(argv[15], 4);
        if (!record0 || !desc0 || !record1 || !desc1) return EXIT_FAILURE;
        std::uint32_t metadata[2]{};
        for (int i = 0; i < 2; ++i) {
            const char* text = argv[i == 0 ? 11 : 14];
            char* end = nullptr;
            const auto value = std::strtoull(text, &end, 16);
            if (*text == '\0' || *end != '\0' || value > 0xffffffffULL) return EXIT_FAILURE;
            metadata[i] = static_cast<std::uint32_t>(value);
        }
        const auto first = static_cast<std::uint64_t>(v[0]) + static_cast<std::uint64_t>(v[1]) * 0x2cU;
        if (first + 0x2cU > 0xffffffffULL) return EXIT_FAILURE;
        const std::array<mslug2::recomp::TerrainDataRange, 4> ranges{{
            {static_cast<std::uint32_t>(first), *record0}, {metadata[0], *desc0},
            {static_cast<std::uint32_t>(first + 0x2cU), *record1}, {metadata[1], *desc1}}};
        const auto result = mslug2::recomp::select_terrain_candidate_from_ranges(ranges, v[0],
            static_cast<std::uint16_t>(v[1]),static_cast<std::uint8_t>(v[2]),v[3],{v[4],v[5],v[6],v[7]});
        if (!result) { std::cout << "unsupported\n"; return EXIT_SUCCESS; }
        std::cout << std::hex << (result->slot ? v[0] + 0x2cU * *result->slot : 0U) << ' ' << result->next_index << '\n';
        return EXIT_SUCCESS;
    }
    if (argc >= 5 && (std::string_view(argv[1]) == "terrainresolve" || std::string_view(argv[1]) == "terrainbuiltinlink") && (argc - 3) % 2 == 0) {
        const auto parse_address = [](const char* text) -> std::optional<std::uint32_t> {
            char* end = nullptr;
            const auto value = std::strtoull(text, &end, 16);
            if (*text == '\0' || *end != '\0' || value > 0xffffffffULL) return std::nullopt;
            return static_cast<std::uint32_t>(value);
        };
        const auto address = parse_address(argv[2]);
        if (!address) return EXIT_FAILURE;
        std::vector<std::uint32_t> starts;
        std::vector<std::vector<std::uint8_t>> data;
        for (int start = 3; start < argc; start += 2) {
            const auto base = parse_address(argv[start]);
            const std::string_view encoded(argv[start + 1]);
            if (!base || encoded.empty() || encoded.size() % 2) return EXIT_FAILURE;
            starts.push_back(*base);
            auto& bytes = data.emplace_back();
            for (std::size_t i = 0; i < encoded.size(); i += 2) {
                const std::string part(encoded.substr(i, 2));
                char* end = nullptr;
                const auto value = std::strtoul(part.c_str(), &end, 16);
                if (*end != '\0' || value > 0xffUL) return EXIT_FAILURE;
                bytes.push_back(static_cast<std::uint8_t>(value));
            }
        }
        std::vector<mslug2::recomp::TerrainDataRange> ranges;
        for (std::size_t i = 0; i < starts.size(); ++i) ranges.push_back({starts[i], data[i]});
        if (std::string_view(argv[1]) == "terrainbuiltinlink") {
            const auto result = mslug2::recomp::resolve_builtin_terrain_link(ranges, *address);
            if (!result) { std::cout << "unsupported\n"; return EXIT_SUCCESS; }
            std::cout << std::hex << result->metadata << ' ' << result->target << '\n';
            return EXIT_SUCCESS;
        }
        const auto result = mslug2::recomp::resolve_terrain_candidate(ranges, *address);
        if (!result) { std::cout << "unsupported\n"; return EXIT_SUCCESS; }
        std::cout << std::hex << result->motion.current_x << ' ' << result->motion.current_y << ' '
                  << result->motion.previous_x << ' ' << result->motion.previous_y << ' '
                  << static_cast<unsigned>(result->descriptor.has_value());
        const auto descriptor = result->descriptor.value_or(std::array<std::uint8_t, 4>{});
        for (const auto value : descriptor) std::cout << ' ' << static_cast<unsigned>(value);
        for (const auto value : result->ancestors) std::cout << ' ' << value;
        std::cout << '\n';
        return EXIT_SUCCESS;
    }
    if (argc >= 3 && std::string_view(argv[1]) == "terrainheadermany") {
        for (int start = 2; start < argc; ++start) {
            const std::string_view text(argv[start]);
            if (text.size() != 0x54) return EXIT_FAILURE;
            std::array<std::uint8_t, 0x2a> record{};
            for (std::size_t i = 0; i < record.size(); ++i) {
                const std::string part(text.substr(i * 2, 2));
                char* end = nullptr;
                const auto value = std::strtoul(part.c_str(), &end, 16);
                if (*end != '\0' || value > 0xffUL) return EXIT_FAILURE;
                record[i] = static_cast<std::uint8_t>(value);
            }
            const auto header = mslug2::recomp::read_terrain_candidate_header(record);
            if (!header) return EXIT_FAILURE;
            std::cout << std::hex << header->parent << ' ' << header->metadata << ' '
                      << header->motion.current_x << ' ' << header->motion.current_y << ' '
                      << header->motion.previous_x << ' ' << header->motion.previous_y << '\n';
        }
        return EXIT_SUCCESS;
    }
    if (argc >= 35 && std::string_view(argv[1]) == "terrainselecttwomany" && (argc - 2) % 33 == 0) {
        for (int start = 2; start < argc; start += 33) {
            std::uint32_t v[33]{};
            for (int i = 0; i < 33; ++i) {
                char* end = nullptr;
                const auto value = std::strtoull(argv[start + i], &end, 16);
                const bool byte_value = i == 1 || i == 7 || i == 20 || (i >= 16 && i <= 19) || i >= 29;
                if (*argv[start + i] == '\0' || *end != '\0' || value > (i == 0 ? 0xffffULL : byte_value ? 0xffULL : 0xffffffffULL) ||
                    ((i == 7 || i == 20) && value >= 8)) return EXIT_FAILURE;
                v[i] = static_cast<std::uint32_t>(value);
            }
            if (v[7] == v[20]) return EXIT_FAILURE;
            std::array<mslug2::recomp::TerrainCandidate, 8> candidates{};
            for (const int base : {7, 20}) {
                auto& candidate = candidates[v[base]];
                candidate.motion = {v[base+1],v[base+2],v[base+3],v[base+4]};
                candidate.ancestors = {v[base+5],v[base+6],v[base+7],v[base+8]};
                candidate.descriptor = std::array<std::uint8_t, 4>{static_cast<std::uint8_t>(v[base+9]),
                    static_cast<std::uint8_t>(v[base+10]),static_cast<std::uint8_t>(v[base+11]),static_cast<std::uint8_t>(v[base+12])};
            }
            const auto result = mslug2::recomp::select_terrain_candidate(static_cast<std::uint16_t>(v[0]),
                static_cast<std::uint8_t>(v[1]),v[2],{v[3],v[4],v[5],v[6]},candidates);
            std::cout << std::hex << (result.slot ? 0x10c3b6U + 0x2cU * *result.slot : 0U) << ' ' << result.next_index << '\n';
        }
        return EXIT_SUCCESS;
    }
    if (argc >= 22 && std::string_view(argv[1]) == "terrainselectonemany" && (argc - 2) % 20 == 0) {
        for (int start = 2; start < argc; start += 20) {
            std::uint32_t v[20]{};
            for (int i = 0; i < 20; ++i) {
                char* end = nullptr;
                const auto value = std::strtoull(argv[start + i], &end, 16);
                const auto limit = i == 0 ? 0xffffULL : (i == 1 || i == 7 || i >= 16) ? 0xffULL : 0xffffffffULL;
                if (*argv[start + i] == '\0' || *end != '\0' || value > limit || (i == 7 && value >= 8)) return EXIT_FAILURE;
                v[i] = static_cast<std::uint32_t>(value);
            }
            std::array<mslug2::recomp::TerrainCandidate, 8> candidates{};
            auto& candidate = candidates[v[7]];
            candidate.motion = {v[8],v[9],v[10],v[11]};
            candidate.ancestors = {v[12],v[13],v[14],v[15]};
            candidate.descriptor = std::array<std::uint8_t, 4>{static_cast<std::uint8_t>(v[16]),
                static_cast<std::uint8_t>(v[17]),static_cast<std::uint8_t>(v[18]),static_cast<std::uint8_t>(v[19])};
            const auto result = mslug2::recomp::select_terrain_candidate(static_cast<std::uint16_t>(v[0]),
                static_cast<std::uint8_t>(v[1]),v[2],{v[3],v[4],v[5],v[6]},candidates);
            std::cout << std::hex << (result.slot ? 0x10c3b6U + 0x2cU * *result.slot : 0U) << ' ' << result.next_index << '\n';
        }
        return EXIT_SUCCESS;
    }
    if (argc >= 5 && std::string_view(argv[1]) == "terrainselectemptymany" && (argc - 2) % 3 == 0) {
        for (int start = 2; start < argc; start += 3) {
            std::uint32_t values[3]{};
            for (int i = 0; i < 3; ++i) {
                char* end = nullptr;
                const auto value = std::strtoull(argv[start + i], &end, 16);
                if (*argv[start + i] == '\0' || *end != '\0' || value > (i == 0 ? 0xffffULL : i == 1 ? 0xffULL : 0xffffffffULL)) return EXIT_FAILURE;
                values[i] = static_cast<std::uint32_t>(value);
            }
            const std::array<mslug2::recomp::TerrainCandidate, 8> empty{};
            const auto result = mslug2::recomp::select_terrain_candidate(static_cast<std::uint16_t>(values[0]),
                static_cast<std::uint8_t>(values[1]), values[2], {0, 0, 0, 0}, empty);
            std::cout << std::hex << (result.slot ? 0x10c3b6U + 0x2cU * *result.slot : 0U) << ' ' << result.next_index << '\n';
        }
        return EXIT_SUCCESS;
    }
    if (argc >= 14 && std::string_view(argv[1]) == "terraincandidatesmany" && (argc - 2) % 12 == 0) {
        for (int start = 2; start < argc; start += 12) {
            std::uint32_t values[12]{};
            for (int i = 0; i < 12; ++i) {
                char* end = nullptr;
                const auto value = std::strtoull(argv[start + i], &end, 16);
                if (*argv[start + i] == '\0' || *end != '\0' || value > (i >= 8 ? 0xffULL : 0xffffffffULL)) return EXIT_FAILURE;
                values[i] = static_cast<std::uint32_t>(value);
            }
            const auto result = mslug2::recomp::terrain_candidate_overlaps({values[0],values[1],values[2],values[3]},
                {values[4],values[5],values[6],values[7]},
                {static_cast<std::uint8_t>(values[8]),static_cast<std::uint8_t>(values[9]),
                 static_cast<std::uint8_t>(values[10]),static_cast<std::uint8_t>(values[11])});
            std::cout << std::hex << result << '\n';
        }
        return EXIT_SUCCESS;
    }
    if (argc >= 11 && std::string_view(argv[1]) == "terrainsweepmany" && (argc - 2) % 9 == 0) {
        for (int start = 2; start < argc; start += 9) {
            std::uint32_t values[9]{};
            for (int i = 0; i < 9; ++i) {
                char* end = nullptr;
                const auto value = std::strtoull(argv[start + i], &end, 16);
                if (*argv[start + i] == '\0' || *end != '\0' || value > (i == 4 ? 1ULL : 0xffffffffULL)) return EXIT_FAILURE;
                values[i] = static_cast<std::uint32_t>(value);
            }
            std::optional<mslug2::recomp::MotionReference> reference;
            if (values[4]) reference = mslug2::recomp::MotionReference{values[5], values[6], values[7], values[8]};
            const auto result = mslug2::recomp::terrain_sweep_bounds(values[0], values[1], values[2], values[3], reference);
            std::cout << std::hex << result.min_x << ' ' << result.min_y << ' ' << result.max_x << ' ' << result.max_y << '\n';
        }
        return EXIT_SUCCESS;
    }
    if (argc >= 9 && std::string_view(argv[1]) == "terrainsurfaceframemany" && (argc - 2) % 7 == 0) {
        for (int start = 2; start < argc; start += 7) {
            std::uint32_t v[7]{};
            for (int i = 0; i < 7; ++i) {
                char* end = nullptr;
                const auto value = std::strtoull(argv[start+i], &end, 16);
                if (*argv[start+i] == '\0' || *end != '\0' || value > (i == 2 ? 1ULL : 0xffffffffULL)) return EXIT_FAILURE;
                v[i] = static_cast<std::uint32_t>(value);
            }
            const auto source = v[2] ? std::optional{mslug2::recomp::MotionReference{v[3],v[4],0,0}} : std::nullopt;
            const auto result = mslug2::recomp::rebase_terrain_surface_position({v[0],v[1]},source,{v[5],v[6],0,0});
            std::cout << std::hex << result.x << ' ' << result.y << '\n';
        }
        return EXIT_SUCCESS;
    }
    if (argc == 2 && std::string_view(argv[1]) == "terrainsurfaceinit") {
        const auto result = mslug2::recomp::initialize_terrain_surface_scan();
        std::cout << std::hex << result.best.distance << ' ' << result.best.object << ' ' << result.best.cell << ' '
                  << result.best.shape << ' ' << result.dx << ' ' << result.dy << ' '
                  << static_cast<unsigned>(result.negative_direction) << '\n';
        return EXIT_SUCCESS;
    }
    if (argc >= 12 && std::string_view(argv[1]) == "terrainsurfaceapplymany" && (argc - 2) % 10 == 0) {
        for (int start = 2; start < argc; start += 10) {
            std::uint32_t v[10]{};
            for (int i = 0; i < 10; ++i) {
                char* end = nullptr;
                const auto value = std::strtoull(argv[start+i], &end, 16);
                const auto limit = i == 3 ? 0xffffULL : i == 7 ? 1ULL : 0xffffffffULL;
                if (*argv[start+i] == '\0' || *end != '\0' || value > limit) return EXIT_FAILURE;
                v[i] = static_cast<std::uint32_t>(value);
            }
            const auto second = v[7] ? std::optional{mslug2::recomp::TerrainSurfaceSample{v[8],v[9]}} : std::nullopt;
            const auto result = mslug2::recomp::apply_terrain_surface_sample({v[0],v[1],v[2],static_cast<std::uint16_t>(v[3])},
                v[4],{v[5],v[6]},second);
            if (!result) { std::cout << "unsupported\n"; continue; }
            std::cout << std::hex << result->distance << ' ' << result->object << ' ' << result->cell << ' ' << result->shape << '\n';
        }
        return EXIT_SUCCESS;
    }
    if (argc >= 7 && std::string_view(argv[1]) == "terrainsurfacechoicemany" && (argc - 2) % 5 == 0) {
        for (int start = 2; start < argc; start += 5) {
            std::uint32_t values[5]{};
            for (int i = 0; i < 5; ++i) {
                char* end = nullptr;
                const auto value = std::strtoull(argv[start+i], &end, 16);
                if (*argv[start+i] == '\0' || *end != '\0' || value > (i == 2 ? 1ULL : 0xffffffffULL)) return EXIT_FAILURE;
                values[i] = static_cast<std::uint32_t>(value);
            }
            const auto second = values[2] ? std::optional{mslug2::recomp::TerrainSurfaceSample{values[3],values[4]}} : std::nullopt;
            const auto result = mslug2::recomp::choose_terrain_surface_sample({values[0],values[1]}, second);
            if (!result) { std::cout << "unsupported\n"; continue; }
            std::cout << std::hex << static_cast<unsigned>(result->reaches_comparison) << ' '
                      << static_cast<unsigned>(result->used_second) << ' ' << result->sample.cell << ' ' << result->sample.distance << '\n';
        }
        return EXIT_SUCCESS;
    }
    if (argc >= 9 && std::string_view(argv[1]) == "terrainsurfacebestmany" && (argc - 2) % 7 == 0) {
        for (int start = 2; start < argc; start += 7) {
            std::uint32_t values[7]{};
            for (int i = 0; i < 7; ++i) {
                char* end = nullptr;
                const auto value = std::strtoull(argv[start + i], &end, 16);
                if (*argv[start+i] == '\0' || *end != '\0' || value > (i == 3 ? 0xffffULL : 0xffffffffULL)) return EXIT_FAILURE;
                values[i] = static_cast<std::uint32_t>(value);
            }
            const auto result = mslug2::recomp::select_terrain_surface(
                {values[0],values[1],values[2],static_cast<std::uint16_t>(values[3])},values[4],values[5],values[6]);
            if (!result) { std::cout << "unsupported\n"; continue; }
            std::cout << std::hex << result->distance << ' ' << result->object << ' ' << result->cell << ' ' << result->shape << '\n';
        }
        return EXIT_SUCCESS;
    }
    if (argc >= 5 && std::string_view(argv[1]) == "terrainactorclassmany" && (argc - 2) % 3 == 0) {
        for (int start = 2; start < argc; start += 3) {
            std::uint32_t values[3]{};
            for (int i = 0; i < 3; ++i) {
                char* end = nullptr;
                const auto value = std::strtoull(argv[start + i], &end, 16);
                if (*argv[start + i] == '\0' || *end != '\0' || value > (i == 0 ? 0xffffffffULL : 0xffffULL)) return EXIT_FAILURE;
                values[i] = static_cast<std::uint32_t>(value);
            }
            std::cout << std::hex << static_cast<unsigned>(mslug2::recomp::classify_terrain_actor(values[0],
                static_cast<std::uint16_t>(values[1]), static_cast<std::uint16_t>(values[2]))) << '\n';
        }
        return EXIT_SUCCESS;
    }
    if (argc >= 20 && std::string_view(argv[1]) == "terrainboundsactormany" && (argc - 2) % 18 == 0) {
        for (int start = 2; start < argc; start += 18) {
            std::uint32_t values[18]{};
            for (int i = 0; i < 18; ++i) {
                char* end = nullptr;
                const auto value = std::strtoull(argv[start + i], &end, 16);
                const auto limit = i == 0 || (i >= 3 && (i - 3) % 5 == 0) ? 0xffffffffULL : 0xffffULL;
                if (*argv[start + i] == '\0' || *end != '\0' || value > limit) return EXIT_FAILURE;
                values[i] = static_cast<std::uint32_t>(value);
            }
            std::array<mslug2::recomp::TerrainBoundsSource, 3> sources{};
            for (int i = 0; i < 3; ++i) {
                sources[i].address = values[3 + i * 5];
                for (int j = 0; j < 4; ++j) sources[i].words[j] = static_cast<std::uint16_t>(values[4 + i * 5 + j]);
            }
            const auto result = mslug2::recomp::setup_terrain_bounds_for_actor(values[0],
                static_cast<std::uint16_t>(values[1]), static_cast<std::uint16_t>(values[2]), sources);
            std::cout << std::hex << result.selected.address << ' ' << static_cast<unsigned>(result.field_435c) << ' '
                      << static_cast<unsigned>(result.field_435f);
            for (const auto word : result.selected.words) std::cout << ' ' << word;
            std::cout << '\n';
        }
        return EXIT_SUCCESS;
    }
    if (argc >= 19 && std::string_view(argv[1]) == "terrainboundssetupmany" && (argc - 2) % 17 == 0) {
        for (int start = 2; start < argc; start += 17) {
            std::uint32_t values[17]{};
            for (int i = 0; i < 17; ++i) {
                char* end = nullptr;
                const auto value = std::strtoull(argv[start + i], &end, 16);
                const auto limit = i == 1 ? 0xffULL : (i == 0 || (i >= 2 && (i - 2) % 5 == 0)) ? 0xffffffffULL : 0xffffULL;
                if (*argv[start + i] == '\0' || *end != '\0' || value > limit) return EXIT_FAILURE;
                values[i] = static_cast<std::uint32_t>(value);
            }
            std::array<mslug2::recomp::TerrainBoundsSource, 3> sources{};
            for (int i = 0; i < 3; ++i) {
                sources[i].address = values[2 + i * 5];
                for (int j = 0; j < 4; ++j) sources[i].words[j] = static_cast<std::uint16_t>(values[3 + i * 5 + j]);
            }
            const auto result = mslug2::recomp::setup_terrain_bounds(values[0], static_cast<std::uint8_t>(values[1]), sources);
            if (!result) return EXIT_FAILURE;
            std::cout << std::hex << result->selected.address << ' ' << static_cast<unsigned>(result->field_435c) << ' '
                      << static_cast<unsigned>(result->field_435f);
            for (const auto word : result->selected.words) std::cout << ' ' << word;
            std::cout << '\n';
        }
        return EXIT_SUCCESS;
    }
    if (argc >= 4 && std::string_view(argv[1]) == "playercollisionfollowupmany" && (argc - 2) % 2 == 0) {
        for (int start = 2; start < argc; start += 2) {
            char *end_a = nullptr, *end_b = nullptr;
            const auto a = std::strtoull(argv[start], &end_a, 16);
            const auto b = std::strtoull(argv[start + 1], &end_b, 16);
            if (*argv[start] == '\0' || *end_a != '\0' || a > 0xffffULL ||
                *argv[start + 1] == '\0' || *end_b != '\0' || b > 0xffffULL) return EXIT_FAILURE;
            const auto result = mslug2::recomp::player_collision_followup(static_cast<std::uint16_t>(a), static_cast<std::uint16_t>(b));
            std::cout << std::hex << static_cast<unsigned>(result.has_value()) << ' ' << (result ? *result : 0) << '\n';
        }
        return EXIT_SUCCESS;
    }
    if (argc >= 4 && std::string_view(argv[1]) == "playercollisionhandoffmany" && (argc - 2) % 2 == 0) {
        for (int start = 2; start < argc; start += 2) {
            char *end_surface = nullptr, *end_flags = nullptr;
            const auto surface = std::strtoull(argv[start], &end_surface, 16);
            const auto flags = std::strtoull(argv[start + 1], &end_flags, 16);
            if (*argv[start] == '\0' || *end_surface != '\0' || surface > 0xffffffffULL ||
                *argv[start + 1] == '\0' || *end_flags != '\0' || flags > 0xffULL) return EXIT_FAILURE;
            mslug2::recomp::MotionNode node{};
            const auto result = mslug2::recomp::finish_player_collision(node, std::nullopt, 1,
                static_cast<std::uint32_t>(surface), static_cast<std::uint8_t>(flags));
            std::cout << std::hex << result.surface_word << ' ' << static_cast<unsigned>(result.needs_followup) << '\n';
        }
        return EXIT_SUCCESS;
    }
    if (argc >= 7 && std::string_view(argv[1]) == "playercollisionentrymany" && (argc - 2) % 5 == 0) {
        for (int start = 2; start < argc; start += 5) {
            std::uint32_t values[5]{};
            for (int i = 0; i < 5; ++i) {
                char* end = nullptr;
                const auto value = std::strtoull(argv[start + i], &end, 16);
                const auto limit = i == 0 ? 0xffffULL : (i == 1 || i == 4) ? 0xffULL : 0xffffffffULL;
                if (*argv[start + i] == '\0' || *end != '\0' || value > limit) return EXIT_FAILURE;
                values[i] = static_cast<std::uint32_t>(value);
            }
            const auto result = mslug2::recomp::prepare_player_collision_entry(
                static_cast<std::uint16_t>(values[0]), static_cast<std::uint8_t>(values[1]),
                {values[2], values[3], static_cast<std::uint8_t>(values[4])});
            std::cout << std::hex << result.adjusted.field_30 << ' ' << result.adjusted.field_34 << ' '
                      << static_cast<unsigned>(result.adjusted.flags_13) << ' ' << static_cast<unsigned>(result.prepared.flags_13)
                      << ' ' << result.prepared.delta_x << ' ' << static_cast<unsigned>(result.prepared.field_435a) << ' '
                      << static_cast<unsigned>(result.prepared.field_435b) << ' ' << result.prepared.field_4356 << '\n';
        }
        return EXIT_SUCCESS;
    }
    if (argc >= 7 && std::string_view(argv[1]) == "playercollisionstartmany" && (argc - 2) % 5 == 0) {
        for (int start = 2; start < argc; start += 5) {
            std::uint32_t values[5]{};
            for (int i = 0; i < 5; ++i) {
                char* end = nullptr;
                const auto value = std::strtoull(argv[start + i], &end, 16);
                const auto limit = i == 0 ? 0xffffULL : (i == 1 || i == 4) ? 0xffULL : 0xffffffffULL;
                if (*argv[start + i] == '\0' || *end != '\0' || value > limit) return EXIT_FAILURE;
                values[i] = static_cast<std::uint32_t>(value);
            }
            const auto result = mslug2::recomp::adjust_player_collision_start(
                static_cast<std::uint16_t>(values[0]), static_cast<std::uint8_t>(values[1]),
                {values[2], values[3], static_cast<std::uint8_t>(values[4])});
            std::cout << std::hex << result.field_30 << ' ' << result.field_34 << ' '
                      << static_cast<unsigned>(result.flags_13) << '\n';
        }
        return EXIT_SUCCESS;
    }
    if (argc >= 4 && std::string_view(argv[1]) == "playercollisionprepmany" && (argc - 2) % 2 == 0) {
        for (int start = 2; start < argc; start += 2) {
            char *end_dx = nullptr, *end_flags = nullptr;
            const auto dx = std::strtoull(argv[start], &end_dx, 16);
            const auto flags = std::strtoull(argv[start + 1], &end_flags, 16);
            if (*argv[start] == '\0' || *end_dx != '\0' || dx > 0xffffffffULL ||
                *argv[start + 1] == '\0' || *end_flags != '\0' || flags > 0xff) return EXIT_FAILURE;
            const auto result = mslug2::recomp::prepare_player_collision(static_cast<std::uint32_t>(dx), static_cast<std::uint8_t>(flags));
            std::cout << std::hex << static_cast<unsigned>(result.flags_13) << ' ' << result.delta_x << ' '
                      << static_cast<unsigned>(result.field_435a) << ' ' << static_cast<unsigned>(result.field_435b)
                      << ' ' << result.field_4356 << '\n';
        }
        return EXIT_SUCCESS;
    }
    const auto load_grid_4096 = [](std::string_view arg) -> std::optional<std::array<std::uint8_t, 4096>> {
        std::array<std::uint8_t, 4096> grid{};
        if (arg.size() == 8192) {
            for (std::size_t i = 0; i < 4096; ++i) {
                const std::string byte_hex(arg.substr(i * 2, 2));
                char* end = nullptr;
                const auto val = std::strtoul(byte_hex.c_str(), &end, 16);
                if (*end != '\0' || val > 0xffUL) return std::nullopt;
                grid[i] = static_cast<std::uint8_t>(val);
            }
            return grid;
        }
        std::ifstream file{std::string(arg), std::ios::binary};
        if (!file) return std::nullopt;
        std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(file)), {});
        if (bytes.size() != 4096) return std::nullopt;
        std::copy(bytes.begin(), bytes.end(), grid.begin());
        return grid;
    };
    const auto load_group_8 = [](std::string_view arg) -> std::optional<std::optional<std::array<std::uint8_t, 8>>> {
        if (arg == "none") return std::optional<std::array<std::uint8_t, 8>>{};
        if (arg.size() != 16) return std::nullopt;
        std::array<std::uint8_t, 8> table{};
        for (std::size_t i = 0; i < 8; ++i) {
            const std::string byte_hex(arg.substr(i * 2, 2));
            char* end = nullptr;
            const auto val = std::strtoul(byte_hex.c_str(), &end, 16);
            if (*end != '\0' || val > 0xffUL) return std::nullopt;
            table[i] = static_cast<std::uint8_t>(val);
        }
        return std::optional<std::array<std::uint8_t, 8>>{table};
    };
    const bool jump_frame_mode = argc >= 2 && std::string_view(argv[1]) == "playerjumpframepost";
    if ((argc == 52 && std::string_view(argv[1]) == "airborneemptyinteractionentrypost") ||
        (argc == 55 && jump_frame_mode)) {
        const auto grid = load_grid_4096(argv[2]);
        const auto group_opt = load_group_8(argv[3]);
        const auto second_grid = load_grid_4096(argv[47]);
        if (!grid || !group_opt || !second_grid) return EXIT_FAILURE;
        std::optional<std::span<const std::uint8_t>> group;
        if (*group_opt) group = std::span<const std::uint8_t>(**group_opt);
        std::ifstream p1{argv[4], std::ios::binary};
        std::array<std::uint8_t, 12> table{};
        std::array<std::uint8_t, 8 * 0x2c> records{};
        const std::string_view record_hex{argv[5]};
        if (record_hex.size() != records.size() * 2) return EXIT_FAILURE;
        for (std::size_t i = 0; i < records.size(); ++i) {
            const std::string byte{record_hex.substr(i * 2, 2)};
            char* end = nullptr;
            const auto n = std::strtoul(byte.c_str(), &end, 16);
            if (*end != '\0' || n > 0xffUL) return EXIT_FAILURE;
            records[i] = static_cast<std::uint8_t>(n);
        }
        std::uint32_t metadata[2]{};
        for (int i = 0; i < 2; ++i) {
            char* end = nullptr;
            const auto n = std::strtoull(argv[6 + i], &end, 16);
            if (*argv[6 + i] == '\0' || *end != '\0' || n > 0xffff8ULL) return EXIT_FAILURE;
            metadata[i] = static_cast<std::uint32_t>(n);
        }
        p1.seekg(mslug2::recomp::kBuiltinTerrainListAddress);
        p1.read(reinterpret_cast<char*>(table.data()), table.size());
        if (!p1) return EXIT_FAILURE;
        std::array<std::array<std::uint8_t, 4>, 2> links{}, targets{};
        std::vector<mslug2::recomp::TerrainDataRange> ranges;
        for (int i = 0; i < 2; ++i) {
            const auto n = metadata[i];
            links[i] = {static_cast<std::uint8_t>(n >> 24), static_cast<std::uint8_t>(n >> 16),
                        static_cast<std::uint8_t>(n >> 8), static_cast<std::uint8_t>(n)};
            ranges.push_back({(i == 0 ? mslug2::recomp::kPrimaryTerrainGridObjectAddress
                                      : mslug2::recomp::kSecondaryTerrainGridObjectAddress) + 0x2c,
                              links[i]});
            if (n != 0 && (i == 0 || n != metadata[0])) {
                p1.seekg(n + 4);
                p1.read(reinterpret_cast<char*>(targets[i].data()), targets[i].size());
                if (!p1) return EXIT_FAILURE;
                ranges.push_back({n + 4, targets[i]});
            }
        }
        ranges.push_back({0x10c3b6, records});
        std::uint32_t v[39]{};
        for (int i = 0; i < 39; ++i) {
            char* end = nullptr;
            const auto n = std::strtoull(argv[8 + i], &end, 16);
            const auto limit = (i == 17 || i == 18 || i == 19 || (i >= 21 && i <= 23) ||
                                i == 28 || i == 29 || i == 33 || i == 34) ? 0xffULL
                               : (i == 35 || i == 36) ? 0xffffULL : 0xffffffffULL;
            if (*argv[8 + i] == '\0' || *end != '\0' || n > limit) return EXIT_FAILURE;
            v[i] = static_cast<std::uint32_t>(n);
        }
        std::uint32_t refs[4]{};
        for (int i = 0; i < 4; ++i) {
            char* end = nullptr;
            const auto n = std::strtoull(argv[48 + i], &end, 16);
            if (*argv[48 + i] == '\0' || *end != '\0' || n > 0xffffffffULL) return EXIT_FAILURE;
            refs[i] = static_cast<std::uint32_t>(n);
        }
        if (v[38] > 0x100000U - 8U) return EXIT_FAILURE;
        std::array<std::uint8_t, 8> bounds_bytes{};
        p1.seekg(v[38]);
        p1.read(reinterpret_cast<char*>(bounds_bytes.data()), bounds_bytes.size());
        if (!p1) return EXIT_FAILURE;
        const auto be16 = [&](std::size_t off) noexcept -> std::uint16_t {
            return static_cast<std::uint16_t>((static_cast<std::uint16_t>(bounds_bytes[off]) << 8) | bounds_bytes[off + 1]);
        };
        const mslug2::recomp::TerrainBoundsSource source{v[38], {be16(0), be16(2), be16(4), be16(6)}};
        const std::array<mslug2::recomp::TerrainBoundsSource, 3> sources{{source, source, source}};
        mslug2::recomp::TerrainCollisionDriverInput input{};
        input.x = v[0];
        input.y = v[1];
        input.dx = v[2];
        input.dy = v[3];
        input.parent_ptr = v[4];
        input.parent_reference = {v[5], v[6], v[7], v[8]};
        input.default_parent_reference = {v[9], v[10], v[11], v[12]};
        input.bounds.disable_all = static_cast<std::uint8_t>(v[17]);
        input.bounds.disable_y = static_cast<std::uint8_t>(v[18]);
        const std::array<mslug2::recomp::TerrainCollisionObject, 2> objects{{
            {mslug2::recomp::kPrimaryTerrainGridObjectAddress, {v[13], v[14], v[15], v[16]}, *grid, group},
            {mslug2::recomp::kSecondaryTerrainGridObjectAddress, {refs[0], refs[1], refs[2], refs[3]}, *second_grid, group}}};
        mslug2::recomp::MotionNode node{};
        node.world_x = v[24];
        node.world_y = v[25];
        node.previous_x = v[26];
        node.previous_y = v[27];
        node.stamp = static_cast<std::uint8_t>(v[28]);
        node.fractional_carry = static_cast<std::uint8_t>(v[29]);
        const auto parent = v[30] ? std::optional{mslug2::recomp::ParentMotion{
            v[31], v[32], static_cast<std::uint8_t>(v[33])}} : std::nullopt;
        const std::array<mslug2::recomp::InteractionRegistrySlot, 16> slots{};
        mslug2::recomp::InteractionRegistryRegisters registers{};
        registers.actor_flags = static_cast<std::uint8_t>(v[21]);
        if (jump_frame_mode) {
            std::uint32_t jf_args[3]{};
            for (int i = 0; i < 3; ++i) {
                char* end = nullptr;
                const auto n = std::strtoull(argv[52 + i], &end, 16);
                const auto limit = (i == 1) ? 0xffULL : 0xffffffffULL;
                if (*argv[52 + i] == '\0' || *end != '\0' || n > limit) return EXIT_FAILURE;
                jf_args[i] = static_cast<std::uint32_t>(n);
            }
            const auto jf = mslug2::recomp::drive_player_jump_frame(
                input, objects, table, ranges, 0x10c3b6,
                static_cast<std::uint8_t>(v[19]), v[20], v[37], std::nullopt, sources,
                static_cast<std::uint8_t>(v[21]), static_cast<std::uint8_t>(v[22]),
                static_cast<std::uint8_t>(v[23]), node, v[30], parent,
                static_cast<std::uint8_t>(v[34]), static_cast<std::uint16_t>(v[35]),
                static_cast<std::uint16_t>(v[36]), 0, slots, registers,
                jf_args[0], static_cast<std::uint8_t>(jf_args[1]), jf_args[2]);
            if (!jf) {
                std::cout << "unsupported\n";
                return EXIT_SUCCESS;
            }
            const auto& r = jf->collision_wrapper.post;
            const auto& prep = r.entry.prepared;
            const auto& c = r.collision;
            std::cout << std::hex
                      << static_cast<unsigned>(prep.flags_13) << ' ' << prep.delta_x << ' '
                      << static_cast<unsigned>(prep.field_435a) << ' ' << static_cast<unsigned>(prep.field_435b) << ' '
                      << prep.field_4356 << ' '
                      << c.x << ' ' << c.y << ' ' << c.dx << ' ' << c.dy << ' '
                      << c.parent_ptr << ' ' << c.flags << ' ' << c.surface << ' ' << c.bound_flags << ' '
                      << static_cast<unsigned>(r.status.flags_13) << ' ' << static_cast<unsigned>(r.status.flags_14) << ' '
                      << static_cast<unsigned>(r.status.field_58) << ' '
                      << r.node.world_x << ' ' << r.node.world_y << ' ' << static_cast<unsigned>(r.node.fractional_carry) << ' '
                      << r.node.previous_x << ' ' << r.node.previous_y << ' ' << static_cast<unsigned>(r.node.stamp) << ' '
                      << r.handoff.surface_word << ' ' << static_cast<unsigned>(r.handoff.needs_followup) << ' '
                      << r.field_1e << ' ' << static_cast<unsigned>(r.followup_wrote) << ' '
                      << jf->eased_dx << ' ' << jf->eased_dy << ' '
                      << static_cast<unsigned>(jf->collision_wrapper.flags_13_before_collision) << ' '
                      << jf->collision_wrapper.final_field_34 << ' '
                      << static_cast<unsigned>(jf->field_76) << ' ' << jf->next_handler << '\n';
            return EXIT_SUCCESS;
        }
        const auto r = mslug2::recomp::drive_airborne_interaction_entry_post(
            input, objects, table, ranges, 0x10c3b6,
            static_cast<std::uint8_t>(v[19]), v[20], v[37], std::nullopt, sources,
            static_cast<std::uint8_t>(v[21]), static_cast<std::uint8_t>(v[22]),
            static_cast<std::uint8_t>(v[23]), node, v[30], parent,
            static_cast<std::uint8_t>(v[34]), static_cast<std::uint16_t>(v[35]),
            static_cast<std::uint16_t>(v[36]), 0, slots, registers);
        if (!r) {
            std::cout << "unsupported\n";
            return EXIT_SUCCESS;
        }
        const auto& prep = r->entry.prepared;
        const auto& c = r->collision;
        std::cout << std::hex
                  << static_cast<unsigned>(prep.flags_13) << ' ' << prep.delta_x << ' '
                  << static_cast<unsigned>(prep.field_435a) << ' ' << static_cast<unsigned>(prep.field_435b) << ' '
                  << prep.field_4356 << ' '
                  << c.x << ' ' << c.y << ' ' << c.dx << ' ' << c.dy << ' '
                  << c.parent_ptr << ' ' << c.flags << ' ' << c.surface << ' ' << c.bound_flags << ' '
                  << static_cast<unsigned>(r->status.flags_13) << ' ' << static_cast<unsigned>(r->status.flags_14) << ' '
                  << static_cast<unsigned>(r->status.field_58) << ' '
                  << r->node.world_x << ' ' << r->node.world_y << ' ' << static_cast<unsigned>(r->node.fractional_carry) << ' '
                  << r->node.previous_x << ' ' << r->node.previous_y << ' ' << static_cast<unsigned>(r->node.stamp) << ' '
                  << r->handoff.surface_word << ' ' << static_cast<unsigned>(r->handoff.needs_followup) << ' '
                  << r->field_1e << ' ' << static_cast<unsigned>(r->followup_wrote) << '\n';
        return EXIT_SUCCESS;
    }
    const bool discovered_post_mode=argc>=2 && std::string_view(argv[1])=="groundeddiscoveredpost";
    const bool multi_dynamic_mode=argc>=2 && std::string_view(argv[1])=="groundedmultidynamicpost";
    const bool memory_commit_mode=argc>=2 && std::string_view(argv[1])=="groundedmemorycommitpost";
    const bool memory_entry_mode=argc>=2 && (std::string_view(argv[1])=="groundedmemoryinteractionentrypost" || memory_commit_mode);
    const bool active_entry_mode=argc>=2 && (std::string_view(argv[1])=="groundedactiveinteractionentrypost" || memory_entry_mode);
    const bool integrated_entry_mode=argc>=2 && (std::string_view(argv[1])=="groundedemptyinteractionentrypost" || active_entry_mode);
    const bool multi_entry_mode=argc>=2 && (std::string_view(argv[1])=="groundedmultientrypost" || integrated_entry_mode);
    const bool multi_post_mode=argc>=2 && (std::string_view(argv[1])=="groundedmultipost" || multi_dynamic_mode || multi_entry_mode);
    const bool multi_status_mode=argc>=2 && (std::string_view(argv[1])=="groundedmultistatus" || multi_post_mode);
    if ((argc==42 && std::string_view(argv[1])=="groundeddiscoveredstatus") || (argc==57 && discovered_post_mode) ||
        (argc==47 && multi_status_mode && !multi_post_mode) || (argc==62 && multi_post_mode && !multi_dynamic_mode) ||
        (argc==63 && multi_dynamic_mode) || (argc==69 && multi_entry_mode && !active_entry_mode) ||
        (argc==89 && active_entry_mode && !memory_entry_mode) || (argc==76 && memory_entry_mode)) {
        const auto grid=load_grid_4096(argv[2]); const auto group_opt=load_group_8(argv[3]);
        if (!grid || !group_opt) return EXIT_FAILURE;
        std::optional<std::span<const std::uint8_t>> group;
        if (*group_opt) group=std::span<const std::uint8_t>(**group_opt);
        std::ifstream p1{argv[4],std::ios::binary},p2{argv[5],std::ios::binary};
        std::array<std::uint8_t,12> table{}; std::array<std::uint8_t,0x48> masks{};
        std::array<std::uint8_t,0x280> coefficients{}; std::array<std::uint8_t,8*0x2c> records{};
        const std::string_view record_hex{argv[6]};
        if (record_hex.size()!=records.size()*2) return EXIT_FAILURE;
        for (std::size_t i=0;i<records.size();++i) {
            const std::string byte{record_hex.substr(i*2,2)}; char* end=nullptr;
            const auto n=std::strtoul(byte.c_str(),&end,16); if (*end!='\0'||n>0xffUL) return EXIT_FAILURE;
            records[i]=static_cast<std::uint8_t>(n);
        }
        std::uint32_t metadata[2]{};
        for (int i=0;i<2;++i) {
            char* end=nullptr; const auto n=std::strtoull(argv[7+i],&end,16);
            if (*argv[7+i]=='\0'||*end!='\0'||n>0xffff8ULL) return EXIT_FAILURE;
            metadata[i]=static_cast<std::uint32_t>(n);
        }
        p1.seekg(mslug2::recomp::kBuiltinTerrainListAddress); p1.read(reinterpret_cast<char*>(table.data()),table.size());
        p1.seekg(0x99e9a); p1.read(reinterpret_cast<char*>(masks.data()),masks.size());
        p2.seekg(0x1e0086); p2.read(reinterpret_cast<char*>(coefficients.data()),coefficients.size());
        if (!p1 || !p2) return EXIT_FAILURE;
        std::array<std::array<std::uint8_t,4>,2> links{},targets{};
        std::vector<mslug2::recomp::TerrainDataRange> ranges;
        for (int i=0;i<2;++i) {
            const auto n=metadata[i]; links[i]={static_cast<std::uint8_t>(n>>24),static_cast<std::uint8_t>(n>>16),
                static_cast<std::uint8_t>(n>>8),static_cast<std::uint8_t>(n)};
            ranges.push_back({(i==0?mslug2::recomp::kPrimaryTerrainGridObjectAddress:
                mslug2::recomp::kSecondaryTerrainGridObjectAddress)+0x2c,links[i]});
            if (n!=0 && (i==0 || n!=metadata[0])) {
                p1.seekg(n+4); p1.read(reinterpret_cast<char*>(targets[i].data()),targets[i].size());
                if (!p1) return EXIT_FAILURE;
                ranges.push_back({n+4,targets[i]});
            }
        }
        ranges.push_back({0x10c3b6,records});
        std::vector<std::uint8_t> dynamic_descriptor;
        if (multi_dynamic_mode) {
            const std::string_view hex{argv[62]}; if (hex.empty() || hex.size()%2) return EXIT_FAILURE;
            for (std::size_t i=0;i<hex.size();i+=2) {
                const std::string byte{hex.substr(i,2)}; char* end=nullptr;
                const auto n=std::strtoul(byte.c_str(),&end,16); if (*end!='\0'||n>0xffUL) return EXIT_FAILURE;
                dynamic_descriptor.push_back(static_cast<std::uint8_t>(n));
            }
            const auto address=(static_cast<std::uint32_t>(records[0x26])<<24)|
                (static_cast<std::uint32_t>(records[0x27])<<16)|(static_cast<std::uint32_t>(records[0x28])<<8)|records[0x29];
            if (address==0) return EXIT_FAILURE;
            ranges.push_back({address,dynamic_descriptor});
        }
        std::uint32_t v[55]{};
        for (int i=0;i<(multi_entry_mode?55:(discovered_post_mode||multi_post_mode)?48:33);++i) {
            char* end=nullptr; const auto n=std::strtoull(argv[9+i],&end,16);
            const auto limit=(i>=17&&i<=19)||(i>=24&&i<=26)||(i>=30&&i<=32)||
                i==37||i==38||i==40||i==43||i==44 ? 0xffULL :
                ((i>=20&&i<=23)||i==28||(i>=45&&i<=47)||i>=51)?0xffffULL:0xffffffffULL;
            if (*argv[9+i]=='\0'||*end!='\0'||n>limit) return EXIT_FAILURE;
            v[i]=static_cast<std::uint32_t>(n);
        }
        mslug2::recomp::TerrainCollisionDriverInput input{};
        input.x=v[0]; input.y=v[1]; input.dx=v[2]; input.dy=v[3]; input.parent_ptr=v[4];
        input.parent_reference={v[5],v[6],v[7],v[8]}; input.default_parent_reference={v[9],v[10],v[11],v[12]};
        input.bounds={static_cast<std::uint16_t>(v[20]),static_cast<std::uint16_t>(v[21]),
            static_cast<std::uint16_t>(v[22]),static_cast<std::uint16_t>(v[23]),
            static_cast<std::uint8_t>(v[17]),static_cast<std::uint8_t>(v[18]),static_cast<std::uint8_t>(v[19])};
        input.field_435f=static_cast<std::uint8_t>(v[17]); input.field_435a=static_cast<std::uint8_t>(v[24]);
        input.field_435b=static_cast<std::uint8_t>(v[25]);
        const mslug2::recomp::TerrainCollisionObject object{mslug2::recomp::kPrimaryTerrainGridObjectAddress,
            {v[13],v[14],v[15],v[16]},*grid,group};
        if (multi_status_mode) {
            const int second_grid_arg=multi_entry_mode?64:multi_post_mode?57:42;
            const auto second_grid=load_grid_4096(argv[second_grid_arg]); if (!second_grid) return EXIT_FAILURE;
            std::uint32_t refs[4]{};
            for (int i=0;i<4;++i) {
                char* end=nullptr; const auto n=std::strtoull(argv[second_grid_arg+1+i],&end,16);
                if (*argv[second_grid_arg+1+i]=='\0'||*end!='\0'||n>0xffffffffULL) return EXIT_FAILURE;
                refs[i]=static_cast<std::uint32_t>(n);
            }
            const std::array<mslug2::recomp::TerrainCollisionObject,2> objects{{object,
                {mslug2::recomp::kSecondaryTerrainGridObjectAddress,{refs[0],refs[1],refs[2],refs[3]},*second_grid,group}}};
            std::optional<mslug2::recomp::GroundedMultiPostCollision> multi_post;
            std::optional<mslug2::recomp::GroundedBoundedEntryPost> multi_entry;
            std::optional<mslug2::recomp::GroundedInteractionEntryPost> integrated_entry;
            std::optional<mslug2::recomp::GroundedMultiStatus> multi;
            if (multi_post_mode) {
                if (v[40]>1) return EXIT_FAILURE;
                mslug2::recomp::MotionNode node{}; node.world_x=v[33]; node.world_y=v[34];
                node.previous_x=v[35]; node.previous_y=v[36]; node.stamp=static_cast<std::uint8_t>(v[37]);
                node.fractional_carry=static_cast<std::uint8_t>(v[38]);
                const auto parent=v[40]?std::optional{mslug2::recomp::ParentMotion{v[41],v[42],static_cast<std::uint8_t>(v[43])}}:std::nullopt;
                if (multi_entry_mode) {
                    if (v[48]!=0x101494U) return EXIT_FAILURE;
                    const mslug2::recomp::TerrainBoundsSource source{v[50],{static_cast<std::uint16_t>(v[51]),
                        static_cast<std::uint16_t>(v[52]),static_cast<std::uint16_t>(v[53]),static_cast<std::uint16_t>(v[54])}};
                    const std::array<mslug2::recomp::TerrainBoundsSource,3> sources{{source,source,source}};
                    if (integrated_entry_mode) {
                        std::array<mslug2::recomp::InteractionRegistrySlot,16> slots{};
                        mslug2::recomp::InteractionRegistryRegisters registers{}; registers.actor_flags=static_cast<std::uint8_t>(v[30]);
                        if (memory_entry_mode) {
                            const auto decode=[](std::string_view text,std::size_t count) -> std::optional<std::vector<std::uint8_t>> {
                                if (text.size()!=count*2) return std::nullopt;
                                std::vector<std::uint8_t> bytes(count);
                                for (std::size_t i=0;i<count;++i) {
                                    const std::string pair{text.substr(i*2,2)}; char* end=nullptr;
                                    const auto value=std::strtoul(pair.c_str(),&end,16);
                                    if (*end!='\0' || value>0xff) return std::nullopt;
                                    bytes[i]=static_cast<std::uint8_t>(value);
                                }
                                return bytes;
                            };
                            std::array<std::optional<std::vector<std::uint8_t>>,5> bytes{
                                decode(argv[69],0x6a),decode(argv[70],0x80),decode(argv[71],0x6a),
                                decode(argv[72],0x0c),decode(argv[73],1)};
                            for (const auto& b:bytes) if (!b) return EXIT_FAILURE;
                            char* end=nullptr; const auto parent_addr=std::strtoull(argv[74],&end,16);
                            if (*argv[74]=='\0' || *end!='\0' || parent_addr>0xffffffffULL) return EXIT_FAILURE;
                            std::optional<std::vector<std::uint8_t>> parent_bytes;
                            if (parent_addr==0) { if (std::string_view(argv[75])!="none") return EXIT_FAILURE; }
                            else { parent_bytes=decode(argv[75],0x24); if (!parent_bytes) return EXIT_FAILURE; }
                            std::vector<mslug2::recomp::TerrainDataRange> snapshot_ranges{
                                {0x101494,*bytes[0]},{0x106386,*bytes[1]},{0x10ed00,*bytes[2]},
                                {0x10ee00,*bytes[3]},{0x10c521,*bytes[4]}};
                            if (parent_bytes) snapshot_ranges.push_back({static_cast<std::uint32_t>(parent_addr),*parent_bytes});
                            const auto planned=mslug2::recomp::plan_grounded_interaction_entry_from_memory(input,objects,table,ranges,0x10c3b6,
                                static_cast<std::uint8_t>(v[26]),v[27],v[48],std::nullopt,sources,v[49],
                                static_cast<std::uint16_t>(v[28]),v[29],static_cast<std::uint8_t>(v[31]),static_cast<std::uint8_t>(v[32]),
                                masks,coefficients,node,v[39],parent,static_cast<std::uint8_t>(v[44]),static_cast<std::uint16_t>(v[45]),
                                static_cast<std::uint16_t>(v[46]),static_cast<std::uint16_t>(v[47]),snapshot_ranges,registers);
                            if (memory_commit_mode) {
                                if (!planned) { std::cout << "unsupported\n"; return EXIT_SUCCESS; }
                                std::vector<std::uint8_t> work_ram(0x10000U, 0U);
                                std::copy(bytes[0]->begin(), bytes[0]->end(), work_ram.begin() + 0x1494U);
                                std::copy(bytes[1]->begin(), bytes[1]->end(), work_ram.begin() + 0x6386U);
                                std::copy(bytes[2]->begin(), bytes[2]->end(), work_ram.begin() + 0xed00U);
                                std::copy(bytes[3]->begin(), bytes[3]->end(), work_ram.begin() + 0xee00U);
                                work_ram[0xc521U] = (*bytes[4])[0];
                                if (!mslug2::recomp::apply_grounded_interaction_entry_to_memory(*planned, 0x100000U, work_ram)) {
                                    std::cout << "unsupported\n";
                                    return EXIT_SUCCESS;
                                }
                                const auto rd16 = [&](std::size_t off) noexcept -> std::uint16_t {
                                    return static_cast<std::uint16_t>((static_cast<std::uint16_t>(work_ram[off]) << 8) | work_ram[off + 1]);
                                };
                                const auto rd32 = [&](std::size_t off) noexcept -> std::uint32_t {
                                    return (static_cast<std::uint32_t>(work_ram[off]) << 24) |
                                           (static_cast<std::uint32_t>(work_ram[off + 1]) << 16) |
                                           (static_cast<std::uint32_t>(work_ram[off + 2]) << 8) |
                                           static_cast<std::uint32_t>(work_ram[off + 3]);
                                };
                                std::cout << std::hex
                                          << static_cast<unsigned>(work_ram[0x1494U + 0x13U]) << ' '
                                          << static_cast<unsigned>(work_ram[0x1494U + 0x14U]) << ' '
                                          << rd16(0x1494U + 0x1eU) << ' '
                                          << rd32(0x1494U + 0x28U) << ' '
                                          << rd32(0x1494U + 0x2cU) << ' '
                                          << rd32(0x1494U + 0x30U) << ' '
                                          << rd32(0x1494U + 0x34U) << ' '
                                          << rd32(0x1494U + 0x38U) << ' '
                                          << rd32(0x1494U + 0x3cU) << ' '
                                          << rd32(0x1494U + 0x40U) << ' '
                                          << rd32(0x1494U + 0x44U) << ' '
                                          << rd32(0x1494U + 0x48U) << ' '
                                          << static_cast<unsigned>(work_ram[0x1494U + 0x4cU]) << ' '
                                          << static_cast<unsigned>(work_ram[0x1494U + 0x4dU]) << ' '
                                          << static_cast<unsigned>(work_ram[0x1494U + 0x58U]) << ' '
                                          << rd16(0x1494U + 0x6aU) << ' '
                                          << static_cast<unsigned>(work_ram[0xed00U + 0x13U]) << '\n';
                                return EXIT_SUCCESS;
                            }
                            if (planned) integrated_entry=planned->result;
                        } else if (active_entry_mode) {
                            std::uint32_t q[20]{};
                            for (int i=0;i<20;++i) {
                                char* end=nullptr; const auto value=std::strtoull(argv[69+i],&end,16);
                                const auto limit=i<12 ? 0xffffffffULL : i<18 ? 0xffffULL : 0xffULL;
                                if (*argv[69+i]=='\0' || *end!='\0' || value>limit) return EXIT_FAILURE;
                                q[i]=static_cast<std::uint32_t>(value);
                            }
                            const mslug2::recomp::InteractionCandidateInput candidate{q[0],q[1],q[2],q[3],q[4],q[5],q[6],q[7],q[8],q[9],q[10],q[11],
                                static_cast<std::uint16_t>(q[12]),static_cast<std::uint16_t>(q[13]),static_cast<std::uint16_t>(q[14]),
                                static_cast<std::uint16_t>(q[15]),static_cast<std::uint16_t>(q[16]),static_cast<std::uint16_t>(q[17]),
                                static_cast<std::uint8_t>(q[18]),static_cast<std::uint8_t>(q[19])};
                            slots[0]={0x10ed00,0,candidate.object_flags,candidate};
                            registers.actor_flags=candidate.actor_flags;
                        }
                        if (!memory_entry_mode) integrated_entry=mslug2::recomp::drive_grounded_interaction_entry_post(input,objects,table,ranges,0x10c3b6,
                            static_cast<std::uint8_t>(v[26]),v[27],v[48],std::nullopt,sources,v[49],
                            static_cast<std::uint16_t>(v[28]),v[29],registers.actor_flags,
                            static_cast<std::uint8_t>(v[31]),static_cast<std::uint8_t>(v[32]),masks,coefficients,
                            node,v[39],parent,static_cast<std::uint8_t>(v[44]),static_cast<std::uint16_t>(v[45]),
                            static_cast<std::uint16_t>(v[46]),static_cast<std::uint16_t>(v[47]),0,slots,registers);
                        if (integrated_entry) multi_entry=integrated_entry->entry;
                    } else multi_entry=mslug2::recomp::drive_grounded_bounded_entry_post(input,objects,table,ranges,0x10c3b6,
                        static_cast<std::uint8_t>(v[26]),v[27],v[48],std::nullopt,sources,v[49],
                        static_cast<std::uint16_t>(v[28]),v[29],static_cast<std::uint8_t>(v[30]),
                        static_cast<std::uint8_t>(v[31]),static_cast<std::uint8_t>(v[32]),masks,coefficients,
                        node,v[39],parent,static_cast<std::uint8_t>(v[44]),static_cast<std::uint16_t>(v[45]),
                        static_cast<std::uint16_t>(v[46]),static_cast<std::uint16_t>(v[47]));
                    if (multi_entry) multi_post=multi_entry->grounded;
                } else {
                    multi_post=mslug2::recomp::drive_multi_grounded_post_collision(input,objects,table,ranges,0x10c3b6,
                        static_cast<std::uint8_t>(v[26]),v[27],static_cast<std::uint16_t>(v[28]),v[29],
                        static_cast<std::uint8_t>(v[30]),static_cast<std::uint8_t>(v[31]),static_cast<std::uint8_t>(v[32]),
                        masks,coefficients,node,v[39],parent,static_cast<std::uint8_t>(v[44]),
                        static_cast<std::uint16_t>(v[45]),static_cast<std::uint16_t>(v[46]),static_cast<std::uint16_t>(v[47]));
                }
                if (multi_post) multi=multi_post->grounded;
            } else {
                multi=mslug2::recomp::drive_multi_grounded_status(input,objects,table,ranges,0x10c3b6,
                    static_cast<std::uint8_t>(v[26]),v[27],static_cast<std::uint16_t>(v[28]),v[29],
                    static_cast<std::uint8_t>(v[30]),static_cast<std::uint8_t>(v[31]),static_cast<std::uint8_t>(v[32]),masks,coefficients);
            }
            if (!multi) {
                if (multi_dynamic_mode) {
                    const auto diagnostic=mslug2::recomp::drive_multi_grounded_status(input,objects,table,ranges,0x10c3b6,
                        static_cast<std::uint8_t>(v[26]),v[27],static_cast<std::uint16_t>(v[28]),v[29],
                        static_cast<std::uint8_t>(v[30]),static_cast<std::uint8_t>(v[31]),static_cast<std::uint8_t>(v[32]),masks,coefficients);
                    if (diagnostic) std::cerr << "handoff parent mismatch\n";
                    else {
                        const std::array<mslug2::recomp::TerrainSurfaceWorldObject,2> surfaces{{
                            {objects[0].object_ptr,objects[0].reference,objects[0].grid},
                            {objects[1].object_ptr,objects[1].reference,objects[1].grid}}};
                        const auto source=input.parent_ptr ? std::optional{input.parent_reference} : std::nullopt;
                        const auto surface=mslug2::recomp::probe_multi_dynamic_surfaces(table,ranges,{input.x,input.y},source,
                            surfaces,0x10c3b6,static_cast<std::uint8_t>(v[26]),v[27],static_cast<std::uint16_t>(v[28]),
                            input.field_435f,static_cast<std::uint8_t>((v[30]&0x20U)?0:0xff),group);
                        std::cerr << (surface ? "grounded preparation or collision unsupported" : "multi surface scan unsupported") << '\n';
                    }
                }
                std::cout << "unsupported\n"; return EXIT_SUCCESS;
            }
            const auto& s=multi->surface.discovered.probe; const auto& p=multi->preparation; const auto& c=multi->collision;
            std::cout << std::hex << s.best.distance << ' ' << s.best.object << ' ' << s.best.cell << ' ' << s.best.shape << ' ' << s.flags << ' '
                << p.delta_x << ' ' << p.delta_y << ' ' << p.field_4356 << ' ' << static_cast<unsigned>(p.flags_13) << ' '
                << static_cast<unsigned>(p.field_435a) << ' ' << static_cast<unsigned>(p.field_435b) << ' '
                << c.x << ' ' << c.y << ' ' << c.dx << ' ' << c.dy << ' ' << c.parent_ptr << ' ' << c.flags << ' ' << c.surface << ' '
                << c.bound_flags << ' ' << static_cast<unsigned>(multi->status.flags_13) << ' ' << static_cast<unsigned>(multi->status.flags_14) << ' '
                << static_cast<unsigned>(multi->status.field_58);
            if (multi_post) std::cout << ' ' << multi_post->node.world_x << ' ' << multi_post->node.world_y << ' '
                << static_cast<unsigned>(multi_post->node.fractional_carry) << ' ' << multi_post->node.previous_x << ' '
                << multi_post->node.previous_y << ' ' << static_cast<unsigned>(multi_post->node.stamp) << ' '
                << multi_post->handoff.surface_word << ' ' << static_cast<unsigned>(multi_post->handoff.needs_followup) << ' '
                << multi_post->field_1e << ' ' << multi_post->field_40 << ' ' << static_cast<unsigned>(multi_post->followup_wrote);
            if (multi_entry) {
                std::cout << ' ' << multi_entry->callback_field_30 << ' ' << multi_entry->restored_field_30 << ' '
                    << multi_entry->bounds.selected.address << ' ' << static_cast<unsigned>(multi_entry->bounds.field_435c) << ' '
                    << static_cast<unsigned>(multi_entry->bounds.field_435f);
                for (const auto word:multi_entry->bounds.selected.words) std::cout << ' ' << word;
            }
            if (integrated_entry) {
                const auto& r=integrated_entry->interaction.registers;
                std::cout << ' ' << r.d6 << ' ' << r.d7 << ' ' << r.a0 << ' ' << r.a4 << ' ' << static_cast<unsigned>(r.actor_flags);
                if (active_entry_mode) std::cout << ' ' << static_cast<unsigned>(integrated_entry->interaction.object_flags[0]);
            }
            std::cout << '\n';
            return EXIT_SUCCESS;
        }
        std::optional<mslug2::recomp::GroundedDiscoveredPostCollision> post;
        std::optional<mslug2::recomp::GroundedDiscoveredStatus> r;
        if (discovered_post_mode) {
            if (v[40]>1) return EXIT_FAILURE;
            mslug2::recomp::MotionNode node{}; node.world_x=v[33]; node.world_y=v[34];
            node.previous_x=v[35]; node.previous_y=v[36]; node.stamp=static_cast<std::uint8_t>(v[37]);
            node.fractional_carry=static_cast<std::uint8_t>(v[38]);
            const auto parent=v[40]?std::optional{mslug2::recomp::ParentMotion{v[41],v[42],static_cast<std::uint8_t>(v[43])}}:std::nullopt;
            post=mslug2::recomp::drive_discovered_grounded_post_collision(input,object,table,ranges,0x10c3b6,
                static_cast<std::uint8_t>(v[26]),v[27],static_cast<std::uint16_t>(v[28]),v[29],
                static_cast<std::uint8_t>(v[30]),static_cast<std::uint8_t>(v[31]),static_cast<std::uint8_t>(v[32]),
                masks,coefficients,node,v[39],parent,static_cast<std::uint8_t>(v[44]),
                static_cast<std::uint16_t>(v[45]),static_cast<std::uint16_t>(v[46]),static_cast<std::uint16_t>(v[47]));
            if (post) r=post->grounded;
        } else {
            r=mslug2::recomp::drive_discovered_grounded_status(input,object,table,ranges,0x10c3b6,
                static_cast<std::uint8_t>(v[26]),v[27],static_cast<std::uint16_t>(v[28]),v[29],
                static_cast<std::uint8_t>(v[30]),static_cast<std::uint8_t>(v[31]),static_cast<std::uint8_t>(v[32]),masks,coefficients);
        }
        if (!r) { std::cout << "unsupported\n"; return EXIT_SUCCESS; }
        const auto& s=r->surface.discovered.probe; const auto& p=r->preparation; const auto& c=r->collision;
        std::cout << std::hex << s.best.distance << ' ' << s.best.object << ' ' << s.best.cell << ' ' << s.best.shape << ' ' << s.flags << ' '
            << p.delta_x << ' ' << p.delta_y << ' ' << p.field_4356 << ' ' << static_cast<unsigned>(p.flags_13) << ' '
            << static_cast<unsigned>(p.field_435a) << ' ' << static_cast<unsigned>(p.field_435b) << ' '
            << c.x << ' ' << c.y << ' ' << c.dx << ' ' << c.dy << ' ' << c.parent_ptr << ' ' << c.flags << ' ' << c.surface << ' '
            << c.bound_flags << ' ' << static_cast<unsigned>(r->status.flags_13) << ' ' << static_cast<unsigned>(r->status.flags_14) << ' '
            << static_cast<unsigned>(r->status.field_58);
        if (post) std::cout << ' ' << post->node.world_x << ' ' << post->node.world_y << ' '
            << static_cast<unsigned>(post->node.fractional_carry) << ' ' << post->node.previous_x << ' '
            << post->node.previous_y << ' ' << static_cast<unsigned>(post->node.stamp) << ' '
            << post->handoff.surface_word << ' ' << static_cast<unsigned>(post->handoff.needs_followup) << ' '
            << post->field_1e << ' ' << post->field_40 << ' ' << static_cast<unsigned>(post->followup_wrote);
        std::cout << '\n';
        return EXIT_SUCCESS;
    }
    const bool grounded_post_mode = argc >= 2 && std::string_view(argv[1]) == "groundedpostmany";
    const bool grounded_handoff_mode = argc >= 2 && (std::string_view(argv[1]) == "groundedhandoffmany" || grounded_post_mode);
    const bool grounded_status_mode = argc >= 2 && (std::string_view(argv[1]) == "groundedstatusmany" || grounded_handoff_mode);
    const int grounded_arguments = grounded_post_mode ? 48 : grounded_handoff_mode ? 45 : grounded_status_mode ? 33 : 32;
    if (argc >= 6 + grounded_arguments && (std::string_view(argv[1]) == "groundeddrivermany" || grounded_status_mode) &&
        (argc - 6) % grounded_arguments == 0) {
        const auto grid=load_grid_4096(argv[2]); const auto group_opt=load_group_8(argv[3]);
        if (!grid || !group_opt) return EXIT_FAILURE;
        std::optional<std::span<const std::uint8_t>> group;
        if (*group_opt) group=std::span<const std::uint8_t>(**group_opt);
        std::ifstream p1{argv[4],std::ios::binary},p2{argv[5],std::ios::binary};
        std::array<std::uint8_t,0x48> masks{}; std::array<std::uint8_t,0x280> coefficients{};
        p1.seekg(0x99e9a); p1.read(reinterpret_cast<char*>(masks.data()),masks.size());
        p2.seekg(0x1e0086); p2.read(reinterpret_cast<char*>(coefficients.data()),coefficients.size());
        if (!p1 || !p2) return EXIT_FAILURE;
        for (int start=6;start<argc;start+=grounded_arguments) {
            std::uint32_t v[48]{};
            for (int i=0;i<grounded_arguments;++i) {
                char* end=nullptr; const auto value=std::strtoull(argv[start+i],&end,16);
                const auto limit=(i>=17&&i<=19)||(i>=24&&i<=25)||(i>=30&&i<=32)||
                    i==37||i==38||i==40||i==43||i==44 ? 0xffULL :
                    ((i>=20&&i<=23)||i==28||i>=45)?0xffffULL:0xffffffffULL;
                if (*argv[start+i]=='\0'||*end!='\0'||value>limit) return EXIT_FAILURE;
                v[i]=static_cast<std::uint32_t>(value);
            }
            mslug2::recomp::TerrainCollisionDriverInput input{};
            input.x=v[0]; input.y=v[1]; input.dx=v[2]; input.dy=v[3]; input.parent_ptr=v[4];
            input.parent_reference={v[5],v[6],v[7],v[8]}; input.default_parent_reference={v[9],v[10],v[11],v[12]};
            input.bounds={static_cast<std::uint16_t>(v[20]),static_cast<std::uint16_t>(v[21]),
                static_cast<std::uint16_t>(v[22]),static_cast<std::uint16_t>(v[23]),
                static_cast<std::uint8_t>(v[17]),static_cast<std::uint8_t>(v[18]),static_cast<std::uint8_t>(v[19])};
            input.field_435f=static_cast<std::uint8_t>(v[17]); input.field_435a=static_cast<std::uint8_t>(v[24]);
            input.field_435b=static_cast<std::uint8_t>(v[25]);
            const mslug2::recomp::TerrainCollisionObject object{mslug2::recomp::kPrimaryTerrainGridObjectAddress,
                {v[13],v[14],v[15],v[16]},*grid,group};
            std::optional<mslug2::recomp::GroundedSingleObjectHandoff> full;
            std::optional<mslug2::recomp::GroundedSingleObjectPostCollision> post;
            std::optional<mslug2::recomp::GroundedSingleObjectStatus> result;
            if (grounded_handoff_mode) {
                if (v[40]>1) return EXIT_FAILURE;
                mslug2::recomp::MotionNode node{};
                node.world_x=v[33]; node.world_y=v[34]; node.previous_x=v[35]; node.previous_y=v[36];
                node.stamp=static_cast<std::uint8_t>(v[37]); node.fractional_carry=static_cast<std::uint8_t>(v[38]);
                const auto parent=v[40]?std::optional{mslug2::recomp::ParentMotion{v[41],v[42],static_cast<std::uint8_t>(v[43])}}:std::nullopt;
                if (grounded_post_mode) {
                    post=mslug2::recomp::drive_grounded_single_object_post_collision(input,object,v[26],v[27],
                        static_cast<std::uint16_t>(v[28]),v[29],static_cast<std::uint8_t>(v[30]),
                        static_cast<std::uint8_t>(v[31]),static_cast<std::uint8_t>(v[32]),masks,coefficients,
                        node,v[39],parent,static_cast<std::uint8_t>(v[44]),static_cast<std::uint16_t>(v[45]),
                        static_cast<std::uint16_t>(v[46]),static_cast<std::uint16_t>(v[47]));
                    if (post) full=post->grounded;
                } else {
                    full=mslug2::recomp::drive_grounded_single_object_and_handoff(input,object,v[26],v[27],
                        static_cast<std::uint16_t>(v[28]),v[29],static_cast<std::uint8_t>(v[30]),
                        static_cast<std::uint8_t>(v[31]),static_cast<std::uint8_t>(v[32]),masks,coefficients,
                        node,v[39],parent,static_cast<std::uint8_t>(v[44]));
                }
                if (full) result=full->grounded;
            } else {
                result=mslug2::recomp::drive_grounded_single_object_and_status(input,object,v[26],v[27],
                    static_cast<std::uint16_t>(v[28]),v[29],static_cast<std::uint8_t>(v[30]),
                    static_cast<std::uint8_t>(v[31]),static_cast<std::uint8_t>(v[32]),masks,coefficients);
            }
            if (!result) { std::cout << "unsupported\n"; continue; }
            const auto& s=result->movement.grounded.surface; const auto& p=result->movement.grounded.preparation;
            const auto& c=result->movement.collision;
            std::cout << std::hex << s.best.distance << ' ' << s.best.object << ' ' << s.best.cell << ' ' << s.best.shape << ' ' << s.flags << ' '
                << p.delta_x << ' ' << p.delta_y << ' ' << p.field_4356 << ' ' << static_cast<unsigned>(p.flags_13) << ' '
                << static_cast<unsigned>(p.field_435a) << ' ' << static_cast<unsigned>(p.field_435b) << ' '
                << c.x << ' ' << c.y << ' ' << c.dx << ' ' << c.dy << ' ' << c.parent_ptr << ' '
                << c.flags << ' ' << c.surface << ' ' << c.bound_flags;
            if (grounded_status_mode) std::cout << ' ' << static_cast<unsigned>(result->status.flags_13) << ' '
                << static_cast<unsigned>(result->status.flags_14) << ' ' << static_cast<unsigned>(result->status.field_58);
            if (grounded_handoff_mode) std::cout << ' ' << full->node.world_x << ' ' << full->node.world_y << ' '
                << static_cast<unsigned>(full->node.fractional_carry) << ' ' << full->node.previous_x << ' '
                << full->node.previous_y << ' ' << static_cast<unsigned>(full->node.stamp) << ' '
                << full->handoff.surface_word << ' ' << static_cast<unsigned>(full->handoff.needs_followup);
            if (grounded_post_mode) std::cout << ' ' << post->field_1e << ' ' << post->field_40 << ' '
                << static_cast<unsigned>(post->followup_wrote);
            std::cout << '\n';
        }
        return EXIT_SUCCESS;
    }
    if (argc >= 14 && std::string_view(argv[1]) == "groundedsurfaceprepmany" && (argc - 6) % 8 == 0) {
        const auto grid=load_grid_4096(argv[2]); const auto group_opt=load_group_8(argv[3]);
        if (!grid || !group_opt) return EXIT_FAILURE;
        std::optional<std::span<const std::uint8_t>> group;
        if (*group_opt) group=std::span<const std::uint8_t>(**group_opt);
        std::ifstream p1{argv[4],std::ios::binary}, p2{argv[5],std::ios::binary};
        std::array<std::uint8_t,0x48> masks{}; std::array<std::uint8_t,0x280> coefficients{};
        p1.seekg(0x99e9a); p1.read(reinterpret_cast<char*>(masks.data()),masks.size());
        p2.seekg(0x1e0086); p2.read(reinterpret_cast<char*>(coefficients.data()),coefficients.size());
        if (!p1 || !p2) return EXIT_FAILURE;
        for (int start=6;start<argc;start+=8) {
            std::uint32_t v[8]{};
            for (int i=0;i<8;++i) {
                char* end=nullptr; const auto value=std::strtoull(argv[start+i],&end,16);
                const auto limit=i==3?0xffffULL:(i==4||i==6||i==7)?0xffULL:0xffffffffULL;
                if (*argv[start+i]=='\0'||*end!='\0'||value>limit) return EXIT_FAILURE;
                v[i]=static_cast<std::uint32_t>(value);
            }
            const auto result=mslug2::recomp::prepare_grounded_single_surface(v[0],v[1],v[2],
                static_cast<std::uint16_t>(v[3]),static_cast<std::uint8_t>(v[4]),v[5],
                static_cast<std::uint8_t>(v[6]),static_cast<std::uint8_t>(v[7]),*grid,group,masks,coefficients);
            if (!result) { std::cout << "unsupported\n"; continue; }
            const auto& s=result->surface; const auto& p=result->preparation;
            std::cout << std::hex << s.best.distance << ' ' << s.best.object << ' ' << s.best.cell << ' ' << s.best.shape << ' '
                << s.flags << ' ' << p.delta_x << ' ' << p.delta_y << ' ' << p.field_4356 << ' '
                << static_cast<unsigned>(p.flags_13) << ' ' << static_cast<unsigned>(p.field_435a) << ' '
                << static_cast<unsigned>(p.field_435b) << '\n';
        }
        return EXIT_SUCCESS;
    }
    if ((argc >= 30 && (std::string_view(argv[1]) == "terraindrivermany" ||
                       std::string_view(argv[1]) == "terraindriveremptymany" ||
                       std::string_view(argv[1]) == "terraindriversecondarymany" ||
                       std::string_view(argv[1]) == "terraindrivertwomany") && (argc - 4) % 26 == 0) ||
        (argc == 33 && std::string_view(argv[1]) == "terraindrivercheckedsecondary") ||
        (argc == 34 && std::string_view(argv[1]) == "terraindrivertwoshift") ||
        (argc == 37 && std::string_view(argv[1]) == "terraindriverdiscovereddynamic")) {
        const bool checked_driver = std::string_view(argv[1]) == "terraindrivercheckedsecondary";
        const bool discovered_driver = std::string_view(argv[1]) == "terraindriverdiscovereddynamic";
        const bool shifted_driver = std::string_view(argv[1]) == "terraindrivertwoshift";
        const auto grid = load_grid_4096(argv[2]);
        const auto group_opt = load_group_8(argv[3]);
        if (!grid || !group_opt) return EXIT_FAILURE;
        std::optional<std::span<const std::uint8_t>> group_span;
        if (*group_opt) group_span = std::span<const std::uint8_t>(**group_opt);
        std::array<std::uint8_t, 12> checked_table{};
        std::array<std::uint8_t, 4> checked_target{}, checked_metadata{}, checked_zero{};
        std::array<std::uint8_t, 8*0x2c> checked_records{};
        std::uint32_t checked_metadata_address = 0;
        if (checked_driver || discovered_driver) {
            char* end = nullptr;
            const auto value = std::strtoull(argv[6],&end,16);
            if (*argv[6] == '\0' || *end != '\0' || value == 0 || value > 0xffff8U) return EXIT_FAILURE;
            checked_metadata_address = static_cast<std::uint32_t>(value);
            checked_metadata = {static_cast<std::uint8_t>(value>>24),static_cast<std::uint8_t>(value>>16),
                static_cast<std::uint8_t>(value>>8),static_cast<std::uint8_t>(value)};
            std::ifstream p1{argv[4],std::ios::binary}, records{argv[5],std::ios::binary};
            p1.seekg(mslug2::recomp::kBuiltinTerrainListAddress);
            p1.read(reinterpret_cast<char*>(checked_table.data()),checked_table.size());
            p1.seekg(checked_metadata_address+4);
            p1.read(reinterpret_cast<char*>(checked_target.data()),checked_target.size());
            records.read(reinterpret_cast<char*>(checked_records.data()),checked_records.size());
            if (!p1 || !records || records.peek() != std::char_traits<char>::eof()) return EXIT_FAILURE;
        }
        std::vector<std::uint8_t> driver_descriptor;
        std::uint32_t driver_actor_slot=0,driver_actor_ref=0,driver_record_base=0;
        if (discovered_driver) {
            const std::string_view hex{argv[7]};
            if (hex.empty() || hex.size()%2) return EXIT_FAILURE;
            for (std::size_t i=0;i<hex.size();i+=2) {
                const std::string byte{hex.substr(i,2)}; char* end=nullptr;
                const auto value=std::strtoul(byte.c_str(),&end,16);
                if (*end!='\0' || value>0xffUL) return EXIT_FAILURE;
                driver_descriptor.push_back(static_cast<std::uint8_t>(value));
            }
            std::uint32_t* fields[]{&driver_actor_slot,&driver_actor_ref,&driver_record_base};
            for (int i=0;i<3;++i) {
                char* end=nullptr; const auto value=std::strtoull(argv[8+i],&end,16);
                if (*argv[8+i]=='\0' || *end!='\0' || value>(i==0 ? 0xffULL : 0xffffffffULL)) return EXIT_FAILURE;
                *fields[i]=static_cast<std::uint32_t>(value);
            }
        }
        std::uint32_t secondary_frame[4]{};
        if (shifted_driver) for (int i=0; i<4; ++i) {
            char* end = nullptr;
            const auto value = std::strtoull(argv[4+i],&end,16);
            if (*argv[4+i] == '\0' || *end != '\0' || value > 0xffffffffULL) return EXIT_FAILURE;
            secondary_frame[i] = static_cast<std::uint32_t>(value);
        }
        for (int start = discovered_driver ? 11 : checked_driver ? 7 : shifted_driver ? 8 : 4; start < argc; start += 26) {
            std::uint32_t v[26]{};
            for (int i = 0; i < 26; ++i) {
                char* end = nullptr;
                const auto value = std::strtoull(argv[start+i], &end, 16);
                const auto limit = (i >= 17 && i <= 19) || i >= 24 ? 0xffULL :
                    (i >= 20 && i <= 23) ? 0xffffULL : 0xffffffffULL;
                if (*argv[start+i] == '\0' || *end != '\0' || value > limit) return EXIT_FAILURE;
                v[i] = static_cast<std::uint32_t>(value);
            }
            mslug2::recomp::TerrainCollisionDriverInput input{};
            input.x=v[0]; input.y=v[1]; input.dx=v[2]; input.dy=v[3]; input.parent_ptr=v[4];
            input.parent_reference={v[5],v[6],v[7],v[8]};
            input.default_parent_reference={v[9],v[10],v[11],v[12]};
            const mslug2::recomp::MotionReference object_ref{v[13],v[14],v[15],v[16]};
            input.bounds={static_cast<std::uint16_t>(v[20]),static_cast<std::uint16_t>(v[21]),
                static_cast<std::uint16_t>(v[22]),static_cast<std::uint16_t>(v[23]),
                static_cast<std::uint8_t>(v[17]),static_cast<std::uint8_t>(v[18]),static_cast<std::uint8_t>(v[19])};
            input.field_435f=static_cast<std::uint8_t>(v[17]); input.field_435a=static_cast<std::uint8_t>(v[24]);
            input.field_435b=static_cast<std::uint8_t>(v[25]);
            const std::array<mslug2::recomp::TerrainCollisionObject, 1> objects{{
                {(std::string_view(argv[1]) == "terraindriversecondarymany" || checked_driver) ? mslug2::recomp::kSecondaryTerrainGridObjectAddress :
                    mslug2::recomp::kPrimaryTerrainGridObjectAddress,object_ref,*grid,group_span}}};
            const std::array<mslug2::recomp::TerrainCollisionObject,2> two_objects{{
                {mslug2::recomp::kPrimaryTerrainGridObjectAddress,object_ref,*grid,group_span},
                {mslug2::recomp::kSecondaryTerrainGridObjectAddress,shifted_driver ?
                    mslug2::recomp::MotionReference{secondary_frame[0],secondary_frame[1],secondary_frame[2],secondary_frame[3]} : object_ref,*grid,group_span}}};
            const std::array<mslug2::recomp::TerrainDataRange, 4> checked_ranges{{
                {mslug2::recomp::kPrimaryTerrainGridObjectAddress+0x2c,checked_zero},
                {mslug2::recomp::kSecondaryTerrainGridObjectAddress+0x2c,checked_metadata},
                {checked_metadata_address+4,checked_target},{0x10c3b6,checked_records}}};
            const auto descriptor_address=(static_cast<std::uint32_t>(checked_records[0x26])<<24) |
                (static_cast<std::uint32_t>(checked_records[0x27])<<16) |
                (static_cast<std::uint32_t>(checked_records[0x28])<<8) | checked_records[0x29];
            const std::array<mslug2::recomp::TerrainDataRange,5> driver_ranges{{
                {mslug2::recomp::kPrimaryTerrainGridObjectAddress+0x2c,checked_metadata},
                {mslug2::recomp::kSecondaryTerrainGridObjectAddress+0x2c,checked_metadata},
                {checked_metadata_address+4,checked_target},{driver_record_base,checked_records},{descriptor_address,driver_descriptor}}};
            const auto result = discovered_driver ? mslug2::recomp::drive_discovered_terrain_collision(input,two_objects,
                checked_table,driver_ranges,driver_record_base,static_cast<std::uint8_t>(driver_actor_slot),driver_actor_ref) :
                (std::string_view(argv[1]) == "terraindrivertwomany" || shifted_driver) ?
                mslug2::recomp::drive_two_builtin_terrain_collision(input,two_objects) :
                checked_driver ? mslug2::recomp::drive_checked_terrain_collision(input,checked_table,checked_ranges,0x10c3b6,objects) :
                mslug2::recomp::drive_terrain_collision(input, std::string_view(argv[1]) == "terraindriveremptymany" ?
                    std::span<const mslug2::recomp::TerrainCollisionObject>{} : std::span<const mslug2::recomp::TerrainCollisionObject>{objects});
            if (!result) { std::cout << "unsupported\n"; continue; }
            std::cout << std::hex << result->x << ' ' << result->y << ' ' << result->dx << ' ' << result->dy << ' '
                      << result->parent_ptr << ' ' << result->flags << ' ' << result->surface << ' ' << result->bound_flags << ' '
                      << result->pass_count;
            if (std::string_view(argv[1]) == "terraindrivertwomany" || shifted_driver || discovered_driver)
                for (std::size_t i=0; i<result->pass_count; ++i) {
                    const auto& pass = result->passes[i];
                    std::cout << ' ' << pass.object_ptr << ' ' << pass.out_x << ' ' << pass.out_y << ' ' << pass.out_flags;
                }
            std::cout << '\n';
        }
        return EXIT_SUCCESS;
    }
    if ((argc == 27 && std::string_view(argv[1]) == "terrainsurfacechecked2") ||
        (argc == 28 && (std::string_view(argv[1]) == "terrainsurfaceselected2" ||
                        std::string_view(argv[1]) == "terrainsurfacemultidynamic2" ||
                        std::string_view(argv[1]) == "terraingrounddiscovered2"))) {
        const bool ground_discovered_mode = std::string_view(argv[1]) == "terraingrounddiscovered2";
        const bool multi_dynamic_mode = std::string_view(argv[1]) == "terrainsurfacemultidynamic2" || ground_discovered_mode;
        const bool selected_mode = std::string_view(argv[1]) == "terrainsurfaceselected2" || multi_dynamic_mode;
        const auto grid1 = load_grid_4096(argv[3]), grid2 = load_grid_4096(argv[4]);
        const auto group_opt = load_group_8(argv[5]);
        if (!grid1 || !grid2 || !group_opt) return EXIT_FAILURE;
        std::optional<std::span<const std::uint8_t>> group_span;
        if (*group_opt) group_span = std::span<const std::uint8_t>(**group_opt);
        std::uint32_t v[20]{};
        for (int i = 0; i < 20; ++i) {
            char* end = nullptr;
            const auto value = std::strtoull(argv[7+i], &end, 16);
            const auto limit = i == 2 ? 1ULL : i == 5 ? 0xffffULL : i == 6 || i == 7 || i == 17 ? 0xffULL : 0xffffffffULL;
            if (*argv[7+i] == '\0' || *end != '\0' || value > limit) return EXIT_FAILURE;
            v[i] = static_cast<std::uint32_t>(value);
        }
        if (v[8] != mslug2::recomp::kPrimaryTerrainGridObjectAddress ||
            v[11] != mslug2::recomp::kSecondaryTerrainGridObjectAddress || v[14] == 0 || v[14] > 0xffff8U) return EXIT_FAILURE;
        std::ifstream p1{argv[2],std::ios::binary}, records_file{argv[6],std::ios::binary};
        std::array<std::uint8_t, 12> table{};
        std::array<std::uint8_t, 4> target{};
        std::array<std::uint8_t, 8*0x2c> records{};
        p1.seekg(mslug2::recomp::kBuiltinTerrainListAddress);
        p1.read(reinterpret_cast<char*>(table.data()),static_cast<std::streamsize>(table.size()));
        p1.seekg(v[14]+4U);
        p1.read(reinterpret_cast<char*>(target.data()),static_cast<std::streamsize>(target.size()));
        records_file.read(reinterpret_cast<char*>(records.data()),static_cast<std::streamsize>(records.size()));
        if (!p1 || !records_file || records_file.peek() != std::char_traits<char>::eof()) return EXIT_FAILURE;
        const std::array<std::uint8_t, 4> metadata{{static_cast<std::uint8_t>(v[14] >> 24),static_cast<std::uint8_t>(v[14] >> 16),
            static_cast<std::uint8_t>(v[14] >> 8),static_cast<std::uint8_t>(v[14])}};
        std::vector<std::uint8_t> descriptor;
        if (selected_mode) {
            const std::string_view hex{argv[27]};
            if (hex.empty() || hex.size() % 2) return EXIT_FAILURE;
            for (std::size_t i = 0; i < hex.size(); i += 2) {
                const std::string byte{hex.substr(i,2)};
                char* end = nullptr;
                const auto value = std::strtoul(byte.c_str(), &end, 16);
                if (*end != '\0' || value > 0xffUL) return EXIT_FAILURE;
                descriptor.push_back(static_cast<std::uint8_t>(value));
            }
        }
        const auto descriptor_address = (static_cast<std::uint32_t>(records[0x26]) << 24) |
            (static_cast<std::uint32_t>(records[0x27]) << 16) |
            (static_cast<std::uint32_t>(records[0x28]) << 8) | records[0x29];
        std::vector<mslug2::recomp::TerrainDataRange> ranges{{v[8]+0x2c,metadata},
            {v[11]+0x2c,metadata},{v[14]+4,target},{v[19],records}};
        if (selected_mode) ranges.push_back({descriptor_address,descriptor});
        const auto source = v[2] ? std::optional{mslug2::recomp::MotionReference{v[3],v[4],0,0}} : std::nullopt;
        const std::array<mslug2::recomp::TerrainSurfaceWorldObject, 2> available{{
            {v[8],{v[9],v[10],0,0},*grid1}, {v[11],{v[12],v[13],v[15],v[16]},*grid2}}};
        if (multi_dynamic_mode) {
            const auto result = ground_discovered_mode ?
                mslug2::recomp::probe_discovered_ground_surfaces(table,ranges,{v[0],v[1]},source,available,
                    v[19],static_cast<std::uint8_t>(v[17]),v[18],static_cast<std::uint16_t>(v[5]),
                    static_cast<std::uint8_t>(v[6]),static_cast<std::uint8_t>(v[7]),group_span) :
                mslug2::recomp::probe_multi_dynamic_surfaces(table,ranges,{v[0],v[1]},source,available,
                    v[19],static_cast<std::uint8_t>(v[17]),v[18],static_cast<std::uint16_t>(v[5]),
                    static_cast<std::uint8_t>(v[6]),static_cast<std::uint8_t>(v[7]),group_span);
            if (!result) { std::cout << "unsupported\n"; return EXIT_SUCCESS; }
            const auto& d = result->discovered;
            std::cout << std::hex << d.probe.best.distance << ' ' << d.probe.best.object << ' ' << d.probe.best.cell << ' '
                << d.probe.best.shape << ' ' << d.probe.flags << ' ' << static_cast<unsigned>(d.object_count) << ' '
                << d.objects[0] << ' ' << d.objects[1] << ' ' << d.fallback_cursor << ' '
                << static_cast<unsigned>(result->dynamic_count);
            for (std::size_t i = 0; i < result->dynamic_count; ++i) std::cout << ' ' << result->dynamic_objects[i];
            std::cout << ' ' << result->next_dynamic_index << '\n';
            return EXIT_SUCCESS;
        }
        if (selected_mode) {
            const auto result = mslug2::recomp::probe_selected_dynamic_surfaces(table,ranges,{v[0],v[1]},source,available,
                v[19],static_cast<std::uint8_t>(v[17]),v[18],static_cast<std::uint16_t>(v[5]),
                static_cast<std::uint8_t>(v[6]),static_cast<std::uint8_t>(v[7]),group_span);
            if (!result) { std::cout << "unsupported\n"; return EXIT_SUCCESS; }
            const auto& d = result->discovered;
            std::cout << std::hex << d.probe.best.distance << ' ' << d.probe.best.object << ' ' << d.probe.best.cell << ' '
                << d.probe.best.shape << ' ' << d.probe.flags << ' ' << static_cast<unsigned>(d.object_count) << ' '
                << d.objects[0] << ' ' << d.objects[1] << ' ' << d.fallback_cursor << ' ' << result->dynamic_object << ' '
                << result->next_dynamic_index << '\n';
            return EXIT_SUCCESS;
        }
        const auto result = mslug2::recomp::probe_checked_terrain_surfaces(table,ranges,{v[0],v[1]},source,available,
            v[19],static_cast<std::uint8_t>(v[17]),v[18],static_cast<std::uint16_t>(v[5]),
            static_cast<std::uint8_t>(v[6]),static_cast<std::uint8_t>(v[7]),group_span);
        if (!result) return EXIT_FAILURE;
        const auto& d = result->discovered;
        std::cout << std::hex << d.probe.best.distance << ' ' << d.probe.best.object << ' ' << d.probe.best.cell << ' '
                  << d.probe.best.shape << ' ' << d.probe.flags << ' ' << static_cast<unsigned>(d.object_count) << ' '
                  << d.objects[0] << ' ' << d.objects[1] << ' ' << d.fallback_cursor << ' ' << result->next_dynamic_index << ' '
                  << result->sweep.min_x << ' ' << result->sweep.min_y << ' ' << result->sweep.max_x << ' ' << result->sweep.max_y << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 21 && std::string_view(argv[1]) == "terrainsurfacediscovered2") {
        const auto grid1 = load_grid_4096(argv[3]), grid2 = load_grid_4096(argv[4]);
        const auto group_opt = load_group_8(argv[5]);
        if (!grid1 || !grid2 || !group_opt) return EXIT_FAILURE;
        std::optional<std::span<const std::uint8_t>> group_span;
        if (*group_opt) group_span = std::span<const std::uint8_t>(**group_opt);
        std::uint32_t v[15]{};
        for (int i = 0; i < 15; ++i) {
            char* end = nullptr;
            const auto value = std::strtoull(argv[6+i], &end, 16);
            const auto limit = i == 2 ? 1ULL : i == 5 ? 0xffffULL : i == 6 || i == 7 ? 0xffULL : 0xffffffffULL;
            if (*argv[6+i] == '\0' || *end != '\0' || value > limit) return EXIT_FAILURE;
            v[i] = static_cast<std::uint32_t>(value);
        }
        if (v[8] != mslug2::recomp::kPrimaryTerrainGridObjectAddress ||
            v[11] != mslug2::recomp::kSecondaryTerrainGridObjectAddress || v[14] == 0 || v[14] > 0xffff8U) return EXIT_FAILURE;
        std::ifstream p1{argv[2],std::ios::binary};
        std::array<std::uint8_t, 12> table{};
        std::array<std::uint8_t, 4> target{};
        p1.seekg(mslug2::recomp::kBuiltinTerrainListAddress);
        p1.read(reinterpret_cast<char*>(table.data()), static_cast<std::streamsize>(table.size()));
        p1.seekg(v[14]+4U);
        p1.read(reinterpret_cast<char*>(target.data()), static_cast<std::streamsize>(target.size()));
        if (!p1) return EXIT_FAILURE;
        const std::array<std::uint8_t, 4> metadata{{static_cast<std::uint8_t>(v[14] >> 24),static_cast<std::uint8_t>(v[14] >> 16),
            static_cast<std::uint8_t>(v[14] >> 8),static_cast<std::uint8_t>(v[14])}};
        const std::array<mslug2::recomp::TerrainDataRange, 3> ranges{{
            {v[8]+0x2c,metadata},{v[11]+0x2c,metadata},{v[14]+4,target}}};
        const auto source = v[2] ? std::optional{mslug2::recomp::MotionReference{v[3],v[4],0,0}} : std::nullopt;
        const std::array<mslug2::recomp::TerrainSurfaceWorldObject, 2> available{{
            {v[8],{v[9],v[10],0,0},*grid1}, {v[11],{v[12],v[13],0,0},*grid2}}};
        const auto result = mslug2::recomp::probe_discovered_builtin_surfaces(table,ranges,{v[0],v[1]},source,available,true,
            static_cast<std::uint16_t>(v[5]),static_cast<std::uint8_t>(v[6]),static_cast<std::uint8_t>(v[7]),group_span);
        if (!result) return EXIT_FAILURE;
        std::cout << std::hex << result->probe.best.distance << ' ' << result->probe.best.object << ' ' << result->probe.best.cell << ' '
                  << result->probe.best.shape << ' ' << result->probe.flags << ' ' << static_cast<unsigned>(result->object_count) << ' '
                  << result->objects[0] << ' ' << result->objects[1] << ' ' << result->fallback_cursor << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 19 && (std::string_view(argv[1]) == "terrainsurfaceworld2" ||
                       std::string_view(argv[1]) == "terraingroundworld2")) {
        const auto grid1 = load_grid_4096(argv[2]), grid2 = load_grid_4096(argv[3]);
        const auto group_opt = load_group_8(argv[4]);
        if (!grid1 || !grid2 || !group_opt) return EXIT_FAILURE;
        std::optional<std::span<const std::uint8_t>> group_span;
        if (*group_opt) group_span = std::span<const std::uint8_t>(**group_opt);
        std::uint32_t v[14]{};
        for (int i = 0; i < 14; ++i) {
            char* end = nullptr;
            const auto value = std::strtoull(argv[5+i], &end, 16);
            const auto limit = i == 2 ? 1ULL : i == 5 ? 0xffffULL : i == 6 || i == 7 ? 0xffULL : 0xffffffffULL;
            if (*argv[5+i] == '\0' || *end != '\0' || value > limit) return EXIT_FAILURE;
            v[i] = static_cast<std::uint32_t>(value);
        }
        const auto source = v[2] ? std::optional{mslug2::recomp::MotionReference{v[3],v[4],0,0}} : std::nullopt;
        const std::array<mslug2::recomp::TerrainSurfaceWorldObject, 2> objects{{
            {v[8],{v[9],v[10],0,0},*grid1}, {v[11],{v[12],v[13],0,0},*grid2}}};
        const auto result = std::string_view(argv[1]) == "terraingroundworld2" ?
            mslug2::recomp::probe_builtin_ground_surfaces_world({v[0],v[1]},source,objects,true,
                static_cast<std::uint16_t>(v[5]),static_cast<std::uint8_t>(v[6]),static_cast<std::uint8_t>(v[7]),group_span) :
            mslug2::recomp::probe_builtin_terrain_surfaces_world({v[0],v[1]},source,objects,
                static_cast<std::uint16_t>(v[5]),static_cast<std::uint8_t>(v[6]),static_cast<std::uint8_t>(v[7]),group_span);
        if (!result) return EXIT_FAILURE;
        std::cout << std::hex << result->best.distance << ' ' << result->best.object << ' ' << result->best.cell << ' '
                  << result->best.shape << ' ' << result->flags << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 14 && std::string_view(argv[1]) == "terrainsurfacebuiltin2") {
        const auto grid1 = load_grid_4096(argv[2]), grid2 = load_grid_4096(argv[3]);
        const auto group_opt = load_group_8(argv[4]);
        if (!grid1 || !grid2 || !group_opt) return EXIT_FAILURE;
        std::optional<std::span<const std::uint8_t>> group_span;
        if (*group_opt) group_span = std::span<const std::uint8_t>(**group_opt);
        std::uint32_t v[9]{};
        for (int i = 0; i < 9; ++i) {
            char* end = nullptr;
            const auto value = std::strtoull(argv[5+i], &end, 16);
            const auto limit = i == 0 ? 0xffffULL : i == 1 || i == 2 ? 0xffULL : 0xffffffffULL;
            if (*argv[5+i] == '\0' || *end != '\0' || value > limit) return EXIT_FAILURE;
            v[i] = static_cast<std::uint32_t>(value);
        }
        const std::array<mslug2::recomp::TerrainSurfaceObjectInput, 2> objects{{
            {v[3],v[4],v[5],*grid1}, {v[6],v[7],v[8],*grid2}}};
        const auto result = mslug2::recomp::probe_builtin_terrain_surfaces(objects,
            static_cast<std::uint16_t>(v[0]),static_cast<std::uint8_t>(v[1]),static_cast<std::uint8_t>(v[2]),group_span);
        if (!result) return EXIT_FAILURE;
        std::cout << std::hex << result->best.distance << ' ' << result->best.object << ' ' << result->best.cell << ' '
                  << result->best.shape << ' ' << result->flags << '\n';
        return EXIT_SUCCESS;
    }
    if (argc >= 10 && std::string_view(argv[1]) == "terrainsurfaceprobemany" && (argc - 4) % 6 == 0) {
        const auto grid = load_grid_4096(argv[2]);
        const auto group_opt = load_group_8(argv[3]);
        if (!grid || !group_opt) return EXIT_FAILURE;
        std::optional<std::span<const std::uint8_t>> group_span;
        if (*group_opt) group_span = std::span<const std::uint8_t>(**group_opt);
        for (int start = 4; start < argc; start += 6) {
            std::uint32_t v[6]{};
            for (int i = 0; i < 6; ++i) {
                char* end = nullptr;
                const auto value = std::strtoull(argv[start+i], &end, 16);
                const auto limit = i == 3 ? 0xffffULL : i >= 4 ? 0xffULL : 0xffffffffULL;
                if (*argv[start+i] == '\0' || *end != '\0' || value > limit) return EXIT_FAILURE;
                v[i] = static_cast<std::uint32_t>(value);
            }
            const auto result = mslug2::recomp::probe_single_terrain_surface(v[0],v[1],v[2],
                static_cast<std::uint16_t>(v[3]),static_cast<std::uint8_t>(v[4]),static_cast<std::uint8_t>(v[5]),*grid,group_span);
            if (!result) { std::cout << "unsupported\n"; continue; }
            std::cout << std::hex << result->best.distance << ' ' << result->best.object << ' ' << result->best.cell << ' '
                      << result->best.shape << ' ' << result->flags << '\n';
        }
        return EXIT_SUCCESS;
    }
    if (argc >= 13 && std::string_view(argv[1]) == "terrainmarkerloopmany" && (argc - 4) % 9 == 0) {
        const auto grid=load_grid_4096(argv[2]); const auto group_opt=load_group_8(argv[3]);
        if (!grid || !group_opt) return EXIT_FAILURE;
        std::optional<std::span<const std::uint8_t>> group;
        if (*group_opt) group=std::span<const std::uint8_t>(**group_opt);
        for (int start=4;start<argc;start+=9) {
            std::uint32_t v[9]{};
            for (int i=0;i<9;++i) {
                char* end=nullptr; const auto n=std::strtoull(argv[start+i],&end,16);
                const auto limit=i==4?0xffffULL:(i==6||i==7)?0xffULL:0xffffffffULL;
                if (*argv[start+i]=='\0'||*end!='\0'||n>limit) return EXIT_FAILURE;
                v[i]=static_cast<std::uint32_t>(n);
            }
            mslug2::recomp::TerrainCollisionLoopInput input{mslug2::recomp::kPrimaryTerrainGridObjectAddress,
                v[0],v[1],v[2],v[3],static_cast<std::uint16_t>(v[4]),v[5],
                static_cast<std::uint8_t>(v[6]),static_cast<std::uint8_t>(v[7])};
            input.reject_mask_marker=v[8]!=0; input.enable_open_marker_transition=true; input.marker_mask=v[8];
            const auto r=mslug2::recomp::solve_terrain_collision(input,*grid,group);
            if (!r) { std::cout << "unsupported\n"; continue; }
            std::cout << std::hex << r->x << ' ' << r->y << ' ' << r->dx << ' ' << r->dy << ' '
                << r->flags << ' ' << r->shape << ' ' << static_cast<unsigned>(r->marker_4368) << '\n';
        }
        return EXIT_SUCCESS;
    }
    if (argc >= 12 && std::string_view(argv[1]) == "terrainloopmany" && (argc - 4) % 8 == 0) {
        const auto grid = load_grid_4096(argv[2]);
        const auto group_opt = load_group_8(argv[3]);
        if (!grid || !group_opt) return EXIT_FAILURE;
        std::optional<std::span<const std::uint8_t>> group_span;
        if (*group_opt) group_span = std::span<const std::uint8_t>(**group_opt);
        for (int start = 4; start < argc; start += 8) {
            std::uint32_t values[8]{};
            for (int i = 0; i < 8; ++i) {
                char* end = nullptr;
                const auto value = std::strtoull(argv[start + i], &end, 16);
                const auto limit = i == 4 ? 0xffffULL : i >= 6 ? 0xffULL : 0xffffffffULL;
                if (*argv[start + i] == '\0' || *end != '\0' || value > limit) return EXIT_FAILURE;
                values[i] = static_cast<std::uint32_t>(value);
            }
            const mslug2::recomp::TerrainCollisionLoopInput input{
                mslug2::recomp::kPrimaryTerrainGridObjectAddress,
                values[0], values[1], values[2], values[3],
                static_cast<std::uint16_t>(values[4]), values[5],
                static_cast<std::uint8_t>(values[6]), static_cast<std::uint8_t>(values[7])};
            const auto result = mslug2::recomp::solve_terrain_collision(input, *grid, group_span);
            if (!result) { std::cout << "unsupported\n"; continue; }
            std::cout << std::hex << result->x << ' ' << result->y << ' '
                      << result->dx << ' ' << result->dy << ' ' << result->accumulator << ' '
                      << result->group << ' ' << result->shape << ' ' << result->flags << ' '
                      << result->bound_flags << ' ' << static_cast<unsigned>(result->marker_4368) << ' '
                      << static_cast<unsigned>(result->negative_direction) << ' ' << result->steps << '\n';
        }
        return EXIT_SUCCESS;
    }
    if (argc >= 13 && std::string_view(argv[1]) == "terraingroundsnapmany" && (argc - 4) % 9 == 0) {
        const auto grid = load_grid_4096(argv[2]);
        const auto group_opt = load_group_8(argv[3]);
        if (!grid || !group_opt) return EXIT_FAILURE;
        std::optional<std::span<const std::uint8_t>> group_span;
        if (*group_opt) group_span = std::span<const std::uint8_t>(**group_opt);
        for (int start = 4; start < argc; start += 9) {
            std::uint32_t values[9]{};
            for (int i = 0; i < 9; ++i) {
                char* end = nullptr;
                const auto value = std::strtoull(argv[start + i], &end, 16);
                const auto limit = i == 5 ? 0xffffULL : i >= 6 ? 0xffULL : 0xffffffffULL;
                if (*argv[start + i] == '\0' || *end != '\0' || value > limit) return EXIT_FAILURE;
                values[i] = static_cast<std::uint32_t>(value);
            }
            const auto x = values[0] + values[2];
            const auto y = values[1] + values[3];
            const auto probe = mslug2::recomp::probe_terrain_ground_snap(
                mslug2::recomp::kPrimaryTerrainGridObjectAddress, x, y,
                static_cast<std::uint16_t>(values[5]),
                static_cast<std::uint8_t>(values[6]), static_cast<std::uint8_t>(values[7]),
                *grid, group_span);
            if (!probe) { std::cout << "unsupported\n"; continue; }
            const auto commit = mslug2::recomp::commit_terrain_ground_snap(
                values[0], values[1], values[2], values[3], values[4],
                static_cast<std::uint8_t>(values[8]), *probe);
            std::cout << std::hex << commit.x << ' ' << commit.y << ' '
                      << commit.actual_dx << ' ' << commit.actual_dy << ' '
                      << commit.surface_cell << ' ' << commit.flags << ' '
                      << static_cast<unsigned>(commit.status) << ' ' << (commit.snapped ? 1 : 0) << ' '
                      << probe->best_distance << ' ' << probe->best_shape << '\n';
        }
        return EXIT_SUCCESS;
    }
    if (argc >= 9 && std::string_view(argv[1]) == "terrainprojectmany" && (argc - 2) % 7 == 0) {
        for (int start = 2; start < argc; start += 7) {
            std::uint32_t values[7]{};
            for (int i = 0; i < 7; ++i) {
                char* end = nullptr;
                const auto value = std::strtoull(argv[start + i], &end, 16);
                const auto limit = (i == 0 || i == 3 || i == 4) ? 0xffffULL : i == 6 ? 1ULL : 0xffffffffULL;
                if (*argv[start + i] == '\0' || *end != '\0' || value > limit) return EXIT_FAILURE;
                values[i] = static_cast<std::uint32_t>(value);
            }
            const auto result = mslug2::recomp::project_terrain_velocity(
                static_cast<std::uint16_t>(values[0]), values[1], values[2],
                static_cast<std::uint16_t>(values[3]), static_cast<std::uint16_t>(values[4]),
                values[5], values[6] != 0);
            if (!result) { std::cout << "unsupported\n"; continue; }
            std::cout << std::hex << result->dx << ' ' << result->dy << ' '
                      << result->flags << ' ' << result->bound_flags << '\n';
        }
        return EXIT_SUCCESS;
    }
    if (argc >= 13 && std::string_view(argv[1]) == "terraincrossymany" && (argc - 2) % 11 == 0) {
        for (int start = 2; start < argc; start += 11) {
            std::uint32_t values[11]{};
            for (int i = 0; i < 11; ++i) {
                char* end = nullptr;
                const auto value = std::strtoull(argv[start + i], &end, 16);
                const auto limit = (i == 4 || i == 6 || i == 9) ? 0xffffULL : i == 10 ? 1ULL : 0xffffffffULL;
                if (*argv[start + i] == '\0' || *end != '\0' || value > limit) return EXIT_FAILURE;
                values[i] = static_cast<std::uint32_t>(value);
            }
            const auto result = mslug2::recomp::advance_terrain_y_across_cell(
                values[0], values[1], values[2], values[3],
                static_cast<std::uint16_t>(values[4]), values[5],
                static_cast<std::uint16_t>(values[6]), values[7],
                values[8], static_cast<std::uint16_t>(values[9]), values[10] != 0);
            if (!result) { std::cout << "unsupported\n"; continue; }
            std::cout << std::hex << result->x << ' ' << result->y << ' '
                      << result->dx << ' ' << result->dy << ' ' << result->result << ' '
                      << result->shape << ' ' << result->flags << ' ' << result->bound_flags << ' '
                      << static_cast<unsigned>(result->negative_direction) << '\n';
        }
        return EXIT_SUCCESS;
    }
    if (argc >= 18 && std::string_view(argv[1]) == "terrainstepfullmany" && (argc - 2) % 16 == 0) {
        for (int start = 2; start < argc; start += 16) {
            std::uint32_t values[16]{};
            for (int i = 0; i < 16; ++i) {
                char* end = nullptr;
                const auto value = std::strtoull(argv[start + i], &end, 16);
                const auto limit = (i == 0 || i == 11 || i == 15) ? 1ULL
                                 : (i == 5 || i == 6 || i == 7 || i == 10 || i == 14) ? 0xffffULL
                                 : i == 12 ? 0xffULL : 0xffffffffULL;
                if (*argv[start + i] == '\0' || *end != '\0' || value > limit) return EXIT_FAILURE;
                values[i] = static_cast<std::uint32_t>(value);
            }
            const auto result = values[0]
                ? mslug2::recomp::solve_terrain_y_step(values[1], values[2], values[3], values[4],
                    static_cast<std::uint16_t>(values[5]), static_cast<std::uint16_t>(values[6]),
                    static_cast<std::uint16_t>(values[7]), values[8], values[9],
                    static_cast<std::uint16_t>(values[10]), values[11] != 0,
                    values[13], static_cast<std::uint16_t>(values[14]), values[15] != 0)
                : mslug2::recomp::solve_terrain_x_step(values[1], values[2], values[3], values[4],
                    static_cast<std::uint16_t>(values[5]), static_cast<std::uint16_t>(values[6]),
                    static_cast<std::uint16_t>(values[7]), values[8], values[9],
                    static_cast<std::uint16_t>(values[10]), values[11] != 0,
                    static_cast<std::uint8_t>(values[12]), values[13],
                    static_cast<std::uint16_t>(values[14]), values[15] != 0);
            if (!result) { std::cout << "unsupported\n"; continue; }
            std::cout << std::hex << result->x << ' ' << result->y << ' '
                      << result->dx << ' ' << result->dy << ' ' << result->result << ' '
                      << result->shape << ' ' << result->flags << ' ' << result->bound_flags << ' '
                      << static_cast<unsigned>(result->negative_direction) << '\n';
        }
        return EXIT_SUCCESS;
    }
    if (argc >= 10 && std::string_view(argv[1]) == "terraincrosscellmany" && (argc - 2) % 8 == 0) {
        for (int start = 2; start < argc; start += 8) {
            std::uint32_t values[8]{};
            for (int i = 0; i < 8; ++i) {
                char* end = nullptr;
                const auto value = std::strtoull(argv[start + i], &end, 16);
                const auto limit = i == 4 || i == 6 ? 0xffffULL : i == 7 ? 0xffULL : 0xffffffffULL;
                if (*argv[start + i] == '\0' || *end != '\0' || value > limit) return EXIT_FAILURE;
                values[i] = static_cast<std::uint32_t>(value);
            }
            const auto result = mslug2::recomp::advance_terrain_x_across_cell(values[0], values[1], values[2], values[3],
                static_cast<std::uint16_t>(values[4]), values[5], static_cast<std::uint16_t>(values[6]), static_cast<std::uint8_t>(values[7]));
            if (!result) { std::cout << "unsupported\n"; continue; }
            std::cout << std::hex << result->position << ' ' << result->remaining << ' ' << result->result << ' '
                      << result->shape << ' ' << result->flags << ' ' << static_cast<unsigned>(result->negative_direction) << '\n';
        }
        return EXIT_SUCCESS;
    }
    if (argc >= 6 && std::string_view(argv[1]) == "terrainshapedymany" && (argc - 2) % 4 == 0) {
        for (int start = 2; start < argc; start += 4) {
            std::uint32_t values[4]{};
            for (int i = 0; i < 4; ++i) {
                char* end = nullptr;
                const auto value = std::strtoull(argv[start + i], &end, 16);
                if (*argv[start + i] == '\0' || *end != '\0' || value > (i == 3 ? 0xffffULL : 0xffffffffULL)) return EXIT_FAILURE;
                values[i] = static_cast<std::uint32_t>(value);
            }
            const auto result = mslug2::recomp::advance_shaped_terrain_y_same_cell(
                values[0], values[1], values[2], static_cast<std::uint16_t>(values[3]));
            if (!result) { std::cout << "unsupported\n"; continue; }
            std::cout << std::hex << result->position << ' ' << result->remaining << ' '
                      << static_cast<unsigned>(result->negative_direction) << '\n';
        }
        return EXIT_SUCCESS;
    }
    if (argc >= 8 && std::string_view(argv[1]) == "terrainysurfacemany" && (argc - 2) % 6 == 0) {
        for (int start = 2; start < argc; start += 6) {
            std::uint32_t values[6]{};
            for (int i = 0; i < 6; ++i) {
                char* end = nullptr;
                const auto value = std::strtoull(argv[start + i], &end, 16);
                if (*argv[start + i] == '\0' || *end != '\0' || value > (i >= 4 ? 0xffffULL : 0xffffffffULL)) return EXIT_FAILURE;
                values[i] = static_cast<std::uint32_t>(value);
            }
            const auto result = mslug2::recomp::contact_terrain_y_at_surface(values[0], values[1], values[2], values[3],
                static_cast<std::uint16_t>(values[4]), static_cast<std::uint16_t>(values[5]));
            if (!result) { std::cout << "unsupported\n"; continue; }
            std::cout << std::hex << result->shape << ' ' << result->flags << '\n';
        }
        return EXIT_SUCCESS;
    }
    if (argc >= 6 && std::string_view(argv[1]) == "terrainshapedxmany" && (argc - 2) % 4 == 0) {
        for (int start = 2; start < argc; start += 4) {
            std::uint32_t values[4]{};
            for (int i = 0; i < 4; ++i) {
                char* end = nullptr;
                const auto value = std::strtoull(argv[start + i], &end, 16);
                if (*argv[start + i] == '\0' || *end != '\0' || value > (i == 3 ? 0xffffULL : 0xffffffffULL)) return EXIT_FAILURE;
                values[i] = static_cast<std::uint32_t>(value);
            }
            const auto result = mslug2::recomp::advance_shaped_terrain_x_same_cell(
                values[0], values[1], values[2], static_cast<std::uint16_t>(values[3]));
            if (!result) { std::cout << "unsupported\n"; continue; }
            std::cout << std::hex << result->position << ' ' << result->remaining << ' '
                      << static_cast<unsigned>(result->negative_direction) << '\n';
        }
        return EXIT_SUCCESS;
    }
    if (argc >= 8 && std::string_view(argv[1]) == "terraincrossmany" && (argc - 2) % 6 == 0) {
        for (int start = 2; start < argc; start += 6) {
            std::uint32_t values[6]{};
            for (int i = 0; i < 6; ++i) {
                char* end = nullptr;
                const auto value = std::strtoull(argv[start + i], &end, 16);
                const auto limit = i == 2 || i == 4 ? 0xffffULL : i == 5 ? 0xffULL : 0xffffffffULL;
                if (*argv[start + i] == '\0' || *end != '\0' || value > limit) return EXIT_FAILURE;
                values[i] = static_cast<std::uint32_t>(value);
            }
            const auto result = mslug2::recomp::advance_terrain_x_across_empty(values[0], values[1],
                static_cast<std::uint16_t>(values[2]), values[3], static_cast<std::uint16_t>(values[4]), static_cast<std::uint8_t>(values[5]));
            if (!result) { std::cout << "unsupported\n"; continue; }
            std::cout << std::hex << result->position << ' ' << result->remaining << ' ' << result->result << ' '
                      << result->flags << '\n';
        }
        return EXIT_SUCCESS;
    }
    if (argc >= 9 && std::string_view(argv[1]) == "terrainaxismany" && (argc - 2) % 7 == 0) {
        for (int start = 2; start < argc; start += 7) {
            std::uint32_t values[7]{};
            for (int i = 0; i < 7; ++i) {
                char* end = nullptr;
                const auto value = std::strtoull(argv[start + i], &end, 16);
                const auto limit = i == 0 ? 1ULL : i >= 5 ? 0xffffULL : 0xffffffffULL;
                if (*argv[start + i] == '\0' || *end != '\0' || value > limit) return EXIT_FAILURE;
                values[i] = static_cast<std::uint32_t>(value);
            }
            const auto shape = static_cast<std::uint16_t>(values[5]), flags = static_cast<std::uint16_t>(values[6]);
            const auto result = values[0] ? mslug2::recomp::solve_terrain_y_bounded(values[1], values[2], values[3], values[4], shape, flags)
                                          : mslug2::recomp::solve_terrain_x_bounded(values[1], values[2], values[3], values[4], shape, flags);
            if (!result) { std::cout << "unsupported\n"; continue; }
            std::cout << std::hex << result->position << ' ' << result->remaining << ' ' << result->result << ' '
                      << result->shape << ' ' << result->flags << ' ' << static_cast<unsigned>(result->negative_direction) << '\n';
        }
        return EXIT_SUCCESS;
    }
    if (argc >= 8 && std::string_view(argv[1]) == "terrainsurfacemany" && (argc - 2) % 6 == 0) {
        for (int start = 2; start < argc; start += 6) {
            std::uint32_t values[6]{};
            for (int i = 0; i < 6; ++i) {
                char* end = nullptr;
                const auto value = std::strtoull(argv[start + i], &end, 16);
                if (*argv[start + i] == '\0' || *end != '\0' || value > (i >= 4 ? 0xffffULL : 0xffffffffULL)) return EXIT_FAILURE;
                values[i] = static_cast<std::uint32_t>(value);
            }
            const auto result = mslug2::recomp::contact_terrain_x_at_surface(values[0], values[1], values[2], values[3],
                static_cast<std::uint16_t>(values[4]), static_cast<std::uint16_t>(values[5]));
            if (!result) { std::cout << "unsupported\n"; continue; }
            std::cout << std::hex << result->shape << ' ' << result->flags << '\n';
        }
        return EXIT_SUCCESS;
    }
    if (argc >= 7 && std::string_view(argv[1]) == "jumpframemany" && (argc - 2) % 5 == 0) {
        for (int start = 2; start < argc; start += 5) {
            std::uint32_t values[5]{};
            for (int i = 0; i < 5; ++i) {
                char* end = nullptr;
                const auto value = std::strtoull(argv[start + i], &end, 16);
                if (*argv[start + i] == '\0' || *end != '\0' || value > (i == 4 ? 0xffULL : 0xffffffffULL)) return EXIT_FAILURE;
                values[i] = static_cast<std::uint32_t>(value);
            }
            const auto begin = mslug2::recomp::begin_player_jump_motion(values[0], values[1], values[2]);
            const auto end = mslug2::recomp::finish_player_jump_motion(begin.field_34, values[3], static_cast<std::uint8_t>(values[4]));
            std::cout << std::hex << begin.field_30 << ' ' << begin.field_34 << ' ' << end.field_34 << ' '
                      << static_cast<unsigned>(end.field_76) << '\n';
        }
        return EXIT_SUCCESS;
    }
    if (argc == 8 && std::string_view(argv[1]) == "terrainrectangle") {
        const auto parse_hex = [](std::string_view text) -> std::optional<std::vector<std::uint8_t>> {
            if (text.size() % 2) return std::nullopt;
            std::vector<std::uint8_t> result;
            result.reserve(text.size() / 2);
            for (std::size_t i = 0; i < text.size(); i += 2) {
                const auto part = std::string(text.substr(i, 2));
                char* end = nullptr;
                const auto value = std::strtoul(part.c_str(), &end, 16);
                if (part.size() != 2 || *end != '\0') return std::nullopt;
                result.push_back(static_cast<std::uint8_t>(value));
            }
            return result;
        };
        const auto grid = parse_hex(argv[2]), metadata = parse_hex(argv[7]);
        if (!grid || !metadata) return EXIT_FAILURE;
        std::uint16_t values[4]{};
        for (int i = 0; i < 4; ++i) {
            char* end = nullptr;
            const auto value = std::strtoul(argv[i + 3], &end, 16);
            if (*argv[i + 3] == '\0' || *end != '\0' || value > 0xffff) return EXIT_FAILURE;
            values[i] = static_cast<std::uint16_t>(value);
        }
        const auto window = mslug2::recomp::prepare_terrain_overlay(values[0], values[1], values[2], values[3], *metadata);
        if (!window) return EXIT_FAILURE;
        const auto plan = mslug2::recomp::plan_terrain_overlay(*grid, *window, *metadata);
        if (!plan) return EXIT_FAILURE;
        for (const auto& cell : *plan)
            std::cout << std::hex << cell.grid_offset << ' ' << static_cast<unsigned>(cell.before) << ' '
                      << static_cast<unsigned>(cell.after) << '\n';
        return EXIT_SUCCESS;
    }
    if (argc >= 10 && std::string_view(argv[1]) == "terrainwindowmany" && (argc - 2) % 8 == 0) {
        for (int start = 2; start < argc; start += 8) {
            std::uint16_t values[8]{};
            for (int i = 0; i < 8; ++i) {
                char* end = nullptr;
                const auto value = std::strtoul(argv[start + i], &end, 16);
                if (*argv[start + i] == '\0' || *end != '\0' || value > (i >= 4 ? 0xffUL : 0xffffUL)) return EXIT_FAILURE;
                values[i] = static_cast<std::uint16_t>(value);
            }
            const std::array<std::uint8_t, 4> metadata{static_cast<std::uint8_t>(values[4]), static_cast<std::uint8_t>(values[5]),
                static_cast<std::uint8_t>(values[6]), static_cast<std::uint8_t>(values[7])};
            const auto result = mslug2::recomp::prepare_terrain_overlay(values[0], values[1], values[2], values[3], metadata);
            if (!result) return EXIT_FAILURE;
            std::cout << std::hex << result->x << ' ' << result->y << ' ' << result->left << ' ' << result->top << ' '
                      << static_cast<unsigned>(result->width) << ' ' << static_cast<unsigned>(result->height) << '\n';
        }
        return EXIT_SUCCESS;
    }
    if (argc >= 4 && std::string_view(argv[1]) == "terrainoverlayoffsetmany" && (argc - 2) % 2 == 0) {
        for (int start = 2; start < argc; start += 2) {
            std::uint16_t values[2]{};
            for (int i = 0; i < 2; ++i) {
                char* end = nullptr;
                const auto value = std::strtoul(argv[start + i], &end, 16);
                if (*argv[start + i] == '\0' || *end != '\0' || value > 0xffff) return EXIT_FAILURE;
                values[i] = static_cast<std::uint16_t>(value);
            }
            std::cout << std::hex << mslug2::recomp::terrain_overlay_offset(values[0], values[1]) << '\n';
        }
        return EXIT_SUCCESS;
    }
    if (argc >= 5 && std::string_view(argv[1]) == "terraingridreplay" && (argc - 3) % 2 == 0) {
        std::ifstream file(argv[2], std::ios::binary);
        if (!file) return EXIT_FAILURE;
        std::vector<std::uint8_t> grid((std::istreambuf_iterator<char>(file)), {});
        std::vector<mslug2::recomp::StageTerrainByte> plan;
        for (int start = 3; start < argc; start += 2) {
            char *end_offset = nullptr, *end_value = nullptr;
            const auto offset = std::strtoul(argv[start], &end_offset, 16);
            const auto value = std::strtoul(argv[start + 1], &end_value, 16);
            if (*argv[start] == '\0' || *end_offset != '\0' || offset > 0xffff ||
                *argv[start + 1] == '\0' || *end_value != '\0' || value > 0xff) return EXIT_FAILURE;
            plan.push_back({0, static_cast<std::uint16_t>(offset), static_cast<std::uint8_t>(value)});
        }
        if (!mslug2::recomp::apply_stage_terrain_plan(grid, plan)) return EXIT_FAILURE;
        for (const auto value : grid) std::cout << std::hex << std::setfill('0') << std::setw(2) << static_cast<unsigned>(value);
        std::cout << '\n';
        return EXIT_SUCCESS;
    }
    if (argc >= 6 && std::string_view(argv[1]) == "terrainoverlaymany" && (argc - 2) % 4 == 0) {
        for (int start = 2; start < argc; start += 4) {
            std::uint32_t values[4]{};
            for (int i = 0; i < 4; ++i) {
                char* end = nullptr;
                const auto value = std::strtoull(argv[start + i], &end, 16);
                if (*argv[start + i] == '\0' || *end != '\0' || value > (i == 3 ? 0xffffffffULL : 0xffULL)) return EXIT_FAILURE;
                values[i] = static_cast<std::uint32_t>(value);
            }
            const auto result = mslug2::recomp::overlay_terrain_cell(static_cast<std::uint8_t>(values[0]),
                static_cast<std::uint8_t>(values[1]), static_cast<std::uint8_t>(values[2]), values[3]);
            if (!result) { std::cout << "unsupported\n"; continue; }
            std::cout << std::hex << static_cast<unsigned>(*result) << '\n';
        }
        return EXIT_SUCCESS;
    }
    if (argc >= 5 && std::string_view(argv[1]) == "jumpcollisionmany" && (argc - 2) % 3 == 0) {
        for (int start = 2; start < argc; start += 3) {
            std::uint32_t values[3]{};
            for (int i = 0; i < 3; ++i) {
                char* end = nullptr;
                const auto value = std::strtoull(argv[start + i], &end, 16);
                if (*argv[start + i] == '\0' || *end != '\0' || value > (i == 2 ? 0xffULL : 0xffffffffULL)) return EXIT_FAILURE;
                values[i] = static_cast<std::uint32_t>(value);
            }
            std::cout << std::hex << mslug2::recomp::player_jump_collision_field(values[0], values[1], static_cast<std::uint8_t>(values[2])) << '\n';
        }
        return EXIT_SUCCESS;
    }
    if (argc >= 3 && std::string_view(argv[1]) == "jumpphasemany") {
        for (int i = 2; i < argc; ++i) {
            char* end = nullptr;
            const auto value = std::strtoull(argv[i], &end, 16);
            if (*argv[i] == '\0' || *end != '\0' || value > 0xffffffffULL) return EXIT_FAILURE;
            std::cout << std::hex << static_cast<unsigned>(mslug2::recomp::player_jump_phase_flag(static_cast<std::uint32_t>(value))) << '\n';
        }
        return EXIT_SUCCESS;
    }
    if (argc >= 17 && std::string_view(argv[1]) == "playerrunningdispatchmany" && (argc - 2) % 15 == 0) {
        for (int start = 2; start < argc; start += 15) {
            std::uint32_t v[15]{};
            for (int i = 0; i < 15; ++i) {
                char* end = nullptr;
                const auto value = std::strtoull(argv[start + i], &end, 16);
                const auto limit = (i == 1) ? 0xffffULL : (i == 6) ? 0xffffffffULL : 0xffULL;
                if (*argv[start + i] == '\0' || *end != '\0' || value > limit) return EXIT_FAILURE;
                v[i] = static_cast<std::uint32_t>(value);
            }
            const auto flags_13 = static_cast<std::uint8_t>(v[2]);
            const mslug2::recomp::PlayerRunningBranchInput state{
                {static_cast<std::uint8_t>(v[0]), static_cast<std::uint16_t>(v[1])},
                flags_13,
                static_cast<std::uint8_t>(v[3]),
                static_cast<std::uint8_t>(v[4]),
                static_cast<std::uint8_t>(v[5]),
                {v[6],
                 static_cast<std::uint8_t>(v[7]), static_cast<std::uint8_t>(v[8]),
                 static_cast<std::uint8_t>(v[9]), static_cast<std::uint8_t>(v[10]),
                 flags_13,
                 static_cast<std::uint8_t>(v[11]), static_cast<std::uint8_t>(v[12]),
                 static_cast<std::uint8_t>(v[13]), static_cast<std::uint8_t>(v[14])}};
            const auto r = mslug2::recomp::dispatch_player_running_branch(state);
            if (!r) { std::cout << "unsupported\n"; continue; }
            std::cout << std::hex
                      << static_cast<unsigned>(r->movement.field_84) << ' '
                      << r->movement.field_7e << ' '
                      << static_cast<unsigned>(r->flags_13) << ' '
                      << static_cast<unsigned>(r->flags_14) << ' '
                      << static_cast<unsigned>(r->flags_98) << ' '
                      << static_cast<unsigned>(r->latched_99) << ' '
                      << r->target_address << ' '
                      << (r->field_60 ? 1U : 0U) << ' '
                      << r->field_60.value_or(0U) << '\n';
        }
        return EXIT_SUCCESS;
    }
    if (argc == 6 && std::string_view(argv[1]) == "playeranimselectinit") {
        std::ifstream p1_file{argv[2], std::ios::binary};
        std::vector<std::uint8_t> p1(1048576);
        if (!p1_file.read(reinterpret_cast<char*>(p1.data()), p1.size())) return EXIT_FAILURE;
        std::uint32_t args[3]{};
        for (int i = 0; i < 3; ++i) {
            char* end = nullptr;
            const auto value = std::strtoull(argv[3 + i], &end, 16);
            const auto limit = (i == 0) ? 0xffffffffULL : (i == 1) ? 0xffULL : 0xffffULL;
            if (*argv[3 + i] == '\0' || *end != '\0' || value > limit) return EXIT_FAILURE;
            args[i] = static_cast<std::uint32_t>(value);
        }
        const auto r = mslug2::recomp::select_and_init_player_animation(
            p1, args[0], static_cast<std::uint8_t>(args[1]), static_cast<std::uint16_t>(args[2]));
        if (!r) { std::cout << "unsupported\n"; return EXIT_SUCCESS; }
        std::cout << std::hex << r->script_address << ' ' << r->accumulator << ' ' << r->speed << ' '
                  << static_cast<unsigned>(r->object_flag) << ' ' << static_cast<unsigned>(r->shared_flag) << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 5 && std::string_view(argv[1]) == "playerrunningjumpentry") {
        std::ifstream p1_file{argv[2], std::ios::binary};
        std::vector<std::uint8_t> p1(1048576);
        if (!p1_file.read(reinterpret_cast<char*>(p1.data()), p1.size())) return EXIT_FAILURE;
        std::uint32_t args[2]{};
        for (int i = 0; i < 2; ++i) {
            char* end = nullptr;
            const auto value = std::strtoull(argv[3 + i], &end, 16);
            if (*argv[3 + i] == '\0' || *end != '\0' || value > (i == 0 ? 0xffULL : 0xffffULL)) return EXIT_FAILURE;
            args[i] = static_cast<std::uint32_t>(value);
        }
        const auto r = mslug2::recomp::enter_player_running_jump(
            p1, static_cast<std::uint8_t>(args[0]), static_cast<std::uint16_t>(args[1]));
        if (!r) { std::cout << "unsupported\n"; return EXIT_SUCCESS; }
        std::cout << std::hex << r->track.script_address << ' ' << r->track.accumulator << ' ' << r->track.speed << ' '
                  << static_cast<unsigned>(r->field_8e) << ' ' << r->jump.field_34 << ' ' << r->jump.continuation << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 5 && std::string_view(argv[1]) == "playerrunningentry") {
        std::ifstream p1_file{argv[2], std::ios::binary};
        std::vector<std::uint8_t> p1(1048576);
        if (!p1_file.read(reinterpret_cast<char*>(p1.data()), p1.size())) return EXIT_FAILURE;
        std::uint32_t args[2]{};
        for (int i = 0; i < 2; ++i) {
            char* end = nullptr;
            const auto value = std::strtoull(argv[3 + i], &end, 16);
            if (*argv[3 + i] == '\0' || *end != '\0' || value > (i == 0 ? 0xffULL : 0xffffULL)) return EXIT_FAILURE;
            args[i] = static_cast<std::uint32_t>(value);
        }
        const auto r = mslug2::recomp::enter_player_running(
            p1, static_cast<std::uint8_t>(args[0]), static_cast<std::uint16_t>(args[1]));
        if (!r) { std::cout << "unsupported\n"; return EXIT_SUCCESS; }
        std::cout << std::hex << r->field_50 << ' ' << static_cast<unsigned>(r->field_75) << ' '
                  << r->track.script_address << ' ' << r->track.accumulator << ' ' << r->track.speed << ' '
                  << static_cast<unsigned>(r->movement.field_8e) << ' ' << r->movement.field_7e << ' '
                  << r->continuation << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 8 && std::string_view(argv[1]) == "playerrunningturnentry") {
        std::ifstream p1_file{argv[2], std::ios::binary};
        std::vector<std::uint8_t> p1(1048576);
        if (!p1_file.read(reinterpret_cast<char*>(p1.data()), p1.size())) return EXIT_FAILURE;
        std::uint32_t args[5]{};
        for (int i = 0; i < 5; ++i) {
            char* end = nullptr;
            const auto value = std::strtoull(argv[3 + i], &end, 16);
            if (*argv[3 + i] == '\0' || *end != '\0' || value > (i == 4 ? 0xffffULL : 0xffULL)) return EXIT_FAILURE;
            args[i] = static_cast<std::uint32_t>(value);
        }
        const auto r = mslug2::recomp::enter_player_running_turn(
            p1, static_cast<std::uint8_t>(args[0]), static_cast<std::uint8_t>(args[1]),
            static_cast<std::uint8_t>(args[2]), static_cast<std::uint8_t>(args[3]),
            static_cast<std::uint16_t>(args[4]));
        if (!r) { std::cout << "unsupported\n"; return EXIT_SUCCESS; }
        std::cout << std::hex << r->field_50 << ' ' << static_cast<unsigned>(r->flags_13) << ' '
                  << r->target_address << ' ' << (r->track ? 1U : 0U) << ' '
                  << (r->track ? r->track->script_address : 0U) << ' '
                  << (r->field_60 ? 1U : 0U) << ' ' << r->field_60.value_or(0U) << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 13 && std::string_view(argv[1]) == "playerturnbranch") {
        std::uint32_t v[11]{};
        for (int i = 0; i < 11; ++i) {
            char* end = nullptr;
            const auto value = std::strtoull(argv[2 + i], &end, 16);
            if (*argv[2 + i] == '\0' || *end != '\0' || value > (i == 2 ? 0xffffffffULL : 0xffULL)) return EXIT_FAILURE;
            v[i] = static_cast<std::uint32_t>(value);
        }
        const auto flags_13 = static_cast<std::uint8_t>(v[0]);
        const auto r = mslug2::recomp::dispatch_player_turn_branch(
            flags_13, static_cast<std::uint8_t>(v[1]),
            {v[2], static_cast<std::uint8_t>(v[3]), static_cast<std::uint8_t>(v[4]),
             static_cast<std::uint8_t>(v[5]), static_cast<std::uint8_t>(v[6]), flags_13,
             static_cast<std::uint8_t>(v[7]), static_cast<std::uint8_t>(v[8]),
             static_cast<std::uint8_t>(v[9]), static_cast<std::uint8_t>(v[10])});
        if (!r) { std::cout << "unsupported\n"; return EXIT_SUCCESS; }
        std::cout << std::hex << static_cast<unsigned>(r->flags_14) << ' '
                  << static_cast<unsigned>(r->flags_98) << ' ' << static_cast<unsigned>(r->latched_99) << ' '
                  << (r->filtered_input ? 1U : 0U) << ' ' << r->filtered_input.value_or(0U) << ' '
                  << r->target_address << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 12 && std::string_view(argv[1]) == "playerlandinghandoff") {
        std::uint32_t v[10]{};
        for (int i = 0; i < 10; ++i) {
            char* end = nullptr;
            const auto value = std::strtoull(argv[2 + i], &end, 16);
            if (*argv[2 + i] == '\0' || *end != '\0' || value > (i == 0 ? 0xffffffffULL : 0xffULL)) return EXIT_FAILURE;
            v[i] = static_cast<std::uint32_t>(value);
        }
        const auto r = mslug2::recomp::dispatch_player_landing_idle_handoff(
            {v[0], static_cast<std::uint8_t>(v[1]), static_cast<std::uint8_t>(v[2]),
             static_cast<std::uint8_t>(v[3]), static_cast<std::uint8_t>(v[4]),
             static_cast<std::uint8_t>(v[5]), static_cast<std::uint8_t>(v[6]),
             static_cast<std::uint8_t>(v[7]), static_cast<std::uint8_t>(v[8]),
             static_cast<std::uint8_t>(v[9])});
        std::cout << std::hex << r.input.value << ' '
                  << static_cast<unsigned>(r.input.flags_14) << ' '
                  << static_cast<unsigned>(r.input.flags_98) << ' '
                  << static_cast<unsigned>(r.input.latched_99) << ' '
                  << r.target_address << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 13 && std::string_view(argv[1]) == "playeridlebranch") {
        std::uint32_t v[11]{};
        for (int i = 0; i < 11; ++i) {
            char* end = nullptr;
            const auto value = std::strtoull(argv[2 + i], &end, 16);
            if (*argv[2 + i] == '\0' || *end != '\0' || value > (i == 2 ? 0xffffffffULL : 0xffULL)) return EXIT_FAILURE;
            v[i] = static_cast<std::uint32_t>(value);
        }
        const auto flags_13 = static_cast<std::uint8_t>(v[0]);
        const auto r = mslug2::recomp::dispatch_player_idle_branch(
            flags_13, static_cast<std::uint8_t>(v[1]),
            {v[2], static_cast<std::uint8_t>(v[3]), static_cast<std::uint8_t>(v[4]),
             static_cast<std::uint8_t>(v[5]), static_cast<std::uint8_t>(v[6]), flags_13,
             static_cast<std::uint8_t>(v[7]), static_cast<std::uint8_t>(v[8]),
             static_cast<std::uint8_t>(v[9]), static_cast<std::uint8_t>(v[10])});
        if (!r) { std::cout << "unsupported\n"; return EXIT_SUCCESS; }
        std::cout << std::hex << static_cast<unsigned>(r->flags_14) << ' '
                  << static_cast<unsigned>(r->flags_98) << ' ' << static_cast<unsigned>(r->latched_99) << ' '
                  << (r->filtered_input ? 1U : 0U) << ' ' << r->filtered_input.value_or(0U) << ' '
                  << r->target_address << '\n';
        return EXIT_SUCCESS;
    }
    if (argc >= 9 && std::string_view(argv[1]) == "playeranimtimingmany" && (argc - 2) % 7 == 0) {
        for (int start = 2; start < argc; start += 7) {
            std::uint32_t v[7]{};
            for (int i = 0; i < 7; ++i) {
                char* end = nullptr;
                const auto value = std::strtoull(argv[start + i], &end, 16);
                const auto limit = (i < 2) ? 0xffffULL : 0xffULL;
                if (*argv[start + i] == '\0' || *end != '\0' || value > limit) return EXIT_FAILURE;
                v[i] = static_cast<std::uint32_t>(value);
            }
            const auto r = mslug2::recomp::step_player_animation_timing({
                static_cast<std::uint16_t>(v[0]),
                static_cast<std::uint16_t>(v[1]),
                static_cast<std::uint8_t>(v[2]),
                static_cast<std::uint8_t>(v[3]),
                static_cast<std::uint8_t>(v[4]),
                static_cast<std::uint8_t>(v[5]),
                static_cast<std::uint8_t>(v[6]),
            });
            std::cout << std::hex << r.accumulator << ' '
                      << static_cast<unsigned>(r.pass_count) << ' '
                      << static_cast<unsigned>(r.skip_flag) << ' '
                      << static_cast<unsigned>(r.saved_pass) << ' '
                      << (r.advance_script ? 1U : 0U) << ' '
                      << (r.continue_loop ? 1U : 0U) << ' '
                      << (r.carry ? 1U : 0U) << '\n';
        }
        return EXIT_SUCCESS;
    }
    if (argc >= 5 && std::string_view(argv[1]) == "playeranimactionmany" && (argc - 3) % 2 == 0) {
        std::ifstream p2_file{argv[2], std::ios::binary};
        std::vector<std::uint8_t> p2(2097152);
        if (!p2_file.read(reinterpret_cast<char*>(p2.data()), p2.size())) return EXIT_FAILURE;
        for (int start = 3; start < argc; start += 2) {
            char* end0 = nullptr;
            char* end1 = nullptr;
            const auto offset = std::strtoull(argv[start], &end0, 16);
            const auto pass = std::strtoull(argv[start + 1], &end1, 16);
            if (*argv[start] == '\0' || *end0 != '\0' || offset > 0xffffffffULL ||
                *argv[start + 1] == '\0' || *end1 != '\0' || pass > 0xffULL) {
                return EXIT_FAILURE;
            }
            const auto r = mslug2::recomp::decode_player_animation_action(
                p2, static_cast<std::size_t>(offset), static_cast<std::uint8_t>(pass));
            if (!r) { std::cout << "unsupported\n"; continue; }
            std::cout << std::hex << static_cast<unsigned>(r->opcode) << ' '
                      << static_cast<unsigned>(r->field_offset) << ' '
                      << static_cast<unsigned>(r->width_bytes) << ' '
                      << r->value << ' '
                      << (r->writes_actor ? 1U : 0U) << ' '
                      << (r->stores_track_ptr ? 1U : 0U) << ' '
                      << r->next_p2_offset << '\n';
        }
        return EXIT_SUCCESS;
    }
    if (argc == 8 && std::string_view(argv[1]) == "playerlandingrecovery") {
        std::ifstream p1_file{argv[2], std::ios::binary};
        std::vector<std::uint8_t> p1(1048576);
        if (!p1_file.read(reinterpret_cast<char*>(p1.data()), p1.size())) return EXIT_FAILURE;
        std::uint32_t v[5]{};
        for (int i = 0; i < 5; ++i) {
            char* end = nullptr;
            const auto value = std::strtoull(argv[3 + i], &end, 16);
            if (*argv[3 + i] == '\0' || *end != '\0' || value > (i == 4 ? 0xffffULL : 0xffULL)) return EXIT_FAILURE;
            v[i] = static_cast<std::uint32_t>(value);
        }
        const auto r = mslug2::recomp::enter_player_landing_recovery(
            p1, static_cast<std::uint8_t>(v[0]), static_cast<std::uint8_t>(v[1]),
            static_cast<std::uint8_t>(v[2]), static_cast<std::uint8_t>(v[3]),
            static_cast<std::uint16_t>(v[4]));
        if (!r) { std::cout << "unsupported\n"; return EXIT_SUCCESS; }
        std::cout << std::hex << static_cast<unsigned>(r->field_79) << ' '
                  << r->field_50 << ' ' << static_cast<unsigned>(r->field_90) << ' '
                  << static_cast<unsigned>(r->flags_98) << ' '
                  << (r->field_60 ? 1U : 0U) << ' ' << r->field_60.value_or(0U) << ' '
                  << (r->track ? 1U : 0U) << ' ' << (r->track ? r->track->script_address : 0U) << ' '
                  << r->target_address << '\n';
        return EXIT_SUCCESS;
    }
    if (argc >= 4 && std::string_view(argv[1]) == "playeranimjumpmany") {
        std::ifstream p2_file{argv[2], std::ios::binary};
        std::vector<std::uint8_t> p2(2097152);
        if (!p2_file.read(reinterpret_cast<char*>(p2.data()), p2.size())) return EXIT_FAILURE;
        for (int i = 3; i < argc; ++i) {
            char* end = nullptr;
            const auto offset = std::strtoull(argv[i], &end, 16);
            if (*argv[i] == '\0' || *end != '\0' || offset > 0xffffffffULL) return EXIT_FAILURE;
            const auto r = mslug2::recomp::decode_player_animation_jump(p2, static_cast<std::size_t>(offset));
            if (!r) { std::cout << "unsupported\n"; continue; }
            std::cout << std::hex << *r << '\n';
        }
        return EXIT_SUCCESS;
    }
    if (argc >= 6 && std::string_view(argv[1]) == "playeranimbranchmany" && (argc - 3) % 3 == 0) {
        std::ifstream p2_file{argv[2], std::ios::binary};
        std::vector<std::uint8_t> p2(2097152);
        if (!p2_file.read(reinterpret_cast<char*>(p2.data()), p2.size())) return EXIT_FAILURE;
        for (int start = 3; start < argc; start += 3) {
            std::uint32_t v[3]{};
            for (int i = 0; i < 3; ++i) {
                char* end = nullptr;
                const auto value = std::strtoull(argv[start + i], &end, 16);
                const auto limit = (i == 2) ? 0xffULL : 0xffffffffULL;
                if (*argv[start + i] == '\0' || *end != '\0' || value > limit) return EXIT_FAILURE;
                v[i] = static_cast<std::uint32_t>(value);
            }
            const auto r = mslug2::recomp::decode_player_animation_branch_byte(
                p2, static_cast<std::size_t>(v[0]), v[1], static_cast<std::uint8_t>(v[2]));
            if (!r) { std::cout << "unsupported\n"; continue; }
            std::cout << std::hex << static_cast<std::uint16_t>(r->field_offset) << ' '
                      << (r->expected_nonzero ? 1U : 0U) << ' '
                      << (r->taken ? 1U : 0U) << ' '
                      << r->next_address << '\n';
        }
        return EXIT_SUCCESS;
    }
    if (argc >= 5 && std::string_view(argv[1]) == "playeranimwritemany" && (argc - 3) % 2 == 0) {
        std::ifstream p2_file{argv[2], std::ios::binary};
        std::vector<std::uint8_t> p2(2097152);
        if (!p2_file.read(reinterpret_cast<char*>(p2.data()), p2.size())) return EXIT_FAILURE;
        for (int start = 3; start < argc; start += 2) {
            char* end0 = nullptr;
            char* end1 = nullptr;
            const auto offset = std::strtoull(argv[start], &end0, 16);
            const auto pass = std::strtoull(argv[start + 1], &end1, 16);
            if (*argv[start] == '\0' || *end0 != '\0' || offset > 0xffffffffULL ||
                *argv[start + 1] == '\0' || *end1 != '\0' || pass > 0xffULL) {
                return EXIT_FAILURE;
            }
            const auto r = mslug2::recomp::decode_player_animation_field_write(
                p2, static_cast<std::size_t>(offset), static_cast<std::uint8_t>(pass));
            if (!r) { std::cout << "unsupported\n"; continue; }
            std::cout << std::hex << static_cast<unsigned>(r->opcode) << ' '
                      << static_cast<unsigned>(r->field_offset) << ' '
                      << static_cast<unsigned>(r->width_bytes) << ' '
                      << r->value << ' '
                      << (r->writes_actor ? 1U : 0U) << ' '
                      << (r->stores_track_ptr ? 1U : 0U) << ' '
                      << r->next_p2_offset << '\n';
        }
        return EXIT_SUCCESS;
    }
    if (argc >= 10 && std::string_view(argv[1]) == "playeranimdrawmany" && (argc - 3) % 7 == 0) {
        std::ifstream p2_file{argv[2], std::ios::binary};
        std::vector<std::uint8_t> p2(2097152);
        if (!p2_file.read(reinterpret_cast<char*>(p2.data()), p2.size())) return EXIT_FAILURE;
        for (int start = 3; start < argc; start += 7) {
            std::uint32_t v[7]{};
            for (int i = 0; i < 7; ++i) {
                char* end = nullptr;
                const auto value = std::strtoull(argv[start + i], &end, 16);
                const auto limit = (i == 0) ? 0xffffffffULL : (i == 1 || i == 3 || i == 4) ? 0xffffULL : 0xffULL;
                if (*argv[start + i] == '\0' || *end != '\0' || value > limit) return EXIT_FAILURE;
                v[i] = static_cast<std::uint32_t>(value);
            }
            mslug2::recomp::PlayerAnimationDrawContext ctx{};
            ctx.word_12 = static_cast<std::uint16_t>(v[1]);
            ctx.flags_14 = static_cast<std::uint8_t>(v[2]);
            ctx.x = static_cast<std::uint16_t>(v[3]);
            ctx.y = static_cast<std::uint16_t>(v[4]);
            ctx.carry_4d = static_cast<std::uint8_t>(v[5]);
            ctx.pass_count = static_cast<std::uint8_t>(v[6]);
            const auto r = mslug2::recomp::decode_player_animation_draw_frame(
                p2, static_cast<std::size_t>(v[0]), ctx);
            if (!r) { std::cout << "unsupported\n"; continue; }
            std::cout << std::hex << (r->emitted ? 1U : 0U) << ' '
                      << r->position.x << ' ' << r->position.y << ' '
                      << r->palette_and_flags << ' '
                      << r->metasprite_address << ' '
                      << r->next_p2_offset << '\n';
        }
        return EXIT_SUCCESS;
    }
    if (argc >= 12 && std::string_view(argv[1]) == "playeranimvmstepmany" && (argc - 3) % 9 == 0) {
        std::ifstream p2_file{argv[2], std::ios::binary};
        std::vector<std::uint8_t> p2(2097152);
        if (!p2_file.read(reinterpret_cast<char*>(p2.data()), p2.size())) return EXIT_FAILURE;
        for (int start = 3; start < argc; start += 9) {
            std::uint32_t v[9]{};
            for (int i = 0; i < 9; ++i) {
                char* end = nullptr;
                const auto value = std::strtoull(argv[start + i], &end, 16);
                const auto limit = (i == 0) ? 0xffffffffULL : (i >= 1 && i <= 5) ? 0xffffULL : 0xffULL;
                if (*argv[start + i] == '\0' || *end != '\0' || value > limit) return EXIT_FAILURE;
                v[i] = static_cast<std::uint32_t>(value);
            }
            mslug2::recomp::PlayerAnimationVmState vm{};
            vm.track.script_address = v[0];
            vm.track.accumulator = static_cast<std::uint16_t>(v[1]);
            vm.track.speed = static_cast<std::uint16_t>(v[2]);
            vm.actor_bytes[0x12] = static_cast<std::uint8_t>(v[3] >> 8U);
            vm.actor_bytes[0x13] = static_cast<std::uint8_t>(v[3]);
            vm.actor_bytes[0x3C] = static_cast<std::uint8_t>(v[4] >> 8U);
            vm.actor_bytes[0x3D] = static_cast<std::uint8_t>(v[4]);
            vm.actor_bytes[0x40] = static_cast<std::uint8_t>(v[5] >> 8U);
            vm.actor_bytes[0x41] = static_cast<std::uint8_t>(v[5]);
            vm.actor_bytes[0x4D] = static_cast<std::uint8_t>(v[6]);
            vm.actor_bytes[0x75] = static_cast<std::uint8_t>(v[7]);
            vm.actor_bytes[0x76] = static_cast<std::uint8_t>(v[8]);
            const auto r = mslug2::recomp::step_player_animation_vm(p2, vm);
            if (!r) { std::cout << "unsupported\n"; continue; }
            const auto first_x = r->draws.empty() ? 0U : r->draws.front().position.x;
            const auto first_y = r->draws.empty() ? 0U : r->draws.front().position.y;
            std::cout << std::hex << r->state.track.script_address << ' '
                      << r->state.track.accumulator << ' '
                      << (r->carry ? 1U : 0U) << ' '
                      << r->draws.size() << ' '
                      << first_x << ' ' << first_y << ' '
                      << r->writes.size() << '\n';
        }
        return EXIT_SUCCESS;
    }
    if (argc >= 9 && std::string_view(argv[1]) == "secondaryrestoremany" && (argc - 2) % 7 == 0) {
        for (int start = 2; start < argc; start += 7) {
            std::uint16_t v[7]{};
            for (int i = 0; i < 7; ++i) {
                char* end = nullptr;
                const auto value = std::strtoull(argv[start + i], &end, 16);
                if (*argv[start + i] == '\0' || *end != '\0' || value > (i == 6 ? 255ULL : 65535ULL)) {
                    return EXIT_FAILURE;
                }
                v[i] = static_cast<std::uint16_t>(value);
            }
            const auto r = mslug2::recomp::restore_player_secondary(
                {v[0], v[1], v[2], v[3]}, v[4], v[5], static_cast<std::uint8_t>(v[6]));
            std::cout << std::hex << r.field_3c << ' ' << r.field_40 << ' '
                      << r.field_44 << ' ' << r.field_48 << '\n';
        }
        return EXIT_SUCCESS;
    }
    if (argc == 6 && std::string_view(argv[1]) == "playersecondaryselect") {
        std::ifstream p1_file{argv[2], std::ios::binary};
        std::vector<std::uint8_t> p1(1048576);
        if (!p1_file.read(reinterpret_cast<char*>(p1.data()), p1.size())) return EXIT_FAILURE;
        std::uint32_t v[3]{};
        for (int i = 0; i < 3; ++i) {
            char* end = nullptr;
            const auto value = std::strtoull(argv[3 + i], &end, 16);
            const auto limit = (i == 0) ? 0xfffffULL : (i == 1) ? 0xffULL : 0xffffULL;
            if (*argv[3 + i] == '\0' || *end != '\0' || value > limit) return EXIT_FAILURE;
            v[i] = static_cast<std::uint32_t>(value);
        }
        const auto r = mslug2::recomp::select_and_init_player_secondary_animation(
            p1, static_cast<std::size_t>(v[0]), static_cast<std::uint8_t>(v[1]),
            static_cast<std::uint16_t>(v[2]));
        if (!r) { std::cout << "unsupported\n"; return EXIT_SUCCESS; }
        std::cout << std::hex << r->script_address << ' ' << r->speed << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 9 && std::string_view(argv[1]) == "playerlandingentry") {
        std::ifstream p1_file{argv[2], std::ios::binary};
        std::vector<std::uint8_t> p1(1048576);
        if (!p1_file.read(reinterpret_cast<char*>(p1.data()), p1.size())) return EXIT_FAILURE;
        std::uint32_t v[6]{};
        for (int i = 0; i < 6; ++i) {
            char* end = nullptr;
            const auto value = std::strtoull(argv[3 + i], &end, 16);
            const auto limit = (i == 5) ? 0xffffULL : 0xffULL;
            if (*argv[3 + i] == '\0' || *end != '\0' || value > limit) return EXIT_FAILURE;
            v[i] = static_cast<std::uint32_t>(value);
        }
        const auto r = mslug2::recomp::enter_player_landing(
            p1, static_cast<std::uint8_t>(v[0]), static_cast<std::uint8_t>(v[1]),
            static_cast<std::uint8_t>(v[2]), static_cast<std::uint8_t>(v[3]),
            static_cast<std::uint8_t>(v[4]), static_cast<std::uint16_t>(v[5]));
        if (!r) { std::cout << "unsupported\n"; return EXIT_SUCCESS; }
        std::cout << std::hex << static_cast<unsigned>(r->field_78) << ' '
                  << (r->spawns_heavy_dust ? 1U : 0U) << ' '
                  << static_cast<unsigned>(r->recovery.field_79) << ' '
                  << r->recovery.field_50 << ' '
                  << static_cast<unsigned>(r->recovery.field_90) << ' '
                  << static_cast<unsigned>(r->recovery.flags_98) << ' '
                  << (r->recovery.track ? 1U : 0U) << ' '
                  << (r->recovery.track ? r->recovery.track->script_address : 0U) << ' '
                  << r->recovery.target_address << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 11 && std::string_view(argv[1]) == "playerupperposture") {
        std::ifstream p1_file{argv[2], std::ios::binary};
        std::vector<std::uint8_t> p1(1048576);
        if (!p1_file.read(reinterpret_cast<char*>(p1.data()), p1.size())) return EXIT_FAILURE;
        std::uint32_t v[8]{};
        for (int i = 0; i < 8; ++i) {
            char* end = nullptr;
            const auto value = std::strtoull(argv[3 + i], &end, 16);
            const auto limit = (i == 7) ? 0xffffffffULL : (i == 6) ? 0xffffULL : 0xffULL;
            if (*argv[3 + i] == '\0' || *end != '\0' || value > limit) return EXIT_FAILURE;
            v[i] = static_cast<std::uint32_t>(value);
        }
        const auto r = mslug2::recomp::dispatch_player_upper_posture(
            p1, static_cast<std::uint8_t>(v[0]), static_cast<std::uint8_t>(v[1]),
            static_cast<std::uint8_t>(v[2]), static_cast<std::uint8_t>(v[3]),
            static_cast<std::uint8_t>(v[4]), static_cast<std::uint8_t>(v[5]),
            static_cast<std::uint16_t>(v[6]), v[7]);
        if (!r) { std::cout << "unsupported\n"; return EXIT_SUCCESS; }
        std::cout << std::hex << static_cast<unsigned>(r->field_8f) << ' '
                  << static_cast<unsigned>(r->field_90) << ' '
                  << static_cast<unsigned>(r->field_96) << ' '
                  << (r->selected_table ? 1U : 0U) << ' '
                  << static_cast<std::uint32_t>(r->selected_table.value_or(0U)) << ' '
                  << (r->secondary_track ? 1U : 0U) << ' '
                  << (r->secondary_track ? r->secondary_track->script_address : 0U) << ' '
                  << r->target_address << ' '
                  << (r->compatible_bypass ? 1U : 0U) << '\n';
        return EXIT_SUCCESS;
    }
    if (argc >= 9 && std::string_view(argv[1]) == "playerouterpreludemany" && (argc - 2) % 7 == 0) {
        for (int start = 2; start < argc; start += 7) {
            std::uint32_t v[7]{};
            for (int i = 0; i < 7; ++i) {
                char* end = nullptr;
                const auto value = std::strtoull(argv[start + i], &end, 16);
                const auto limit = (i == 3) ? 0xffffffffULL : 0xffULL;
                if (*argv[start + i] == '\0' || *end != '\0' || value > limit) return EXIT_FAILURE;
                v[i] = static_cast<std::uint32_t>(value);
            }
            const auto r = mslug2::recomp::step_player_outer_post_frame_prelude(
                static_cast<std::uint8_t>(v[0]), static_cast<std::uint8_t>(v[1]),
                static_cast<std::uint8_t>(v[2]), v[3],
                static_cast<std::uint8_t>(v[4]), static_cast<std::uint8_t>(v[5]),
                static_cast<std::uint8_t>(v[6]));
            std::cout << std::hex << (r.calls_surface8_callback ? 1U : 0U) << ' '
                      << static_cast<unsigned>(r.field_77) << ' '
                      << r.upper_handler << ' '
                      << static_cast<unsigned>(r.field_9d) << ' '
                      << static_cast<unsigned>(r.field_9b) << '\n';
        }
        return EXIT_SUCCESS;
    }
    if (argc >= 16 && std::string_view(argv[1]) == "playersecondarytrackmany" && (argc - 3) % 13 == 0) {
        std::ifstream p2_file{argv[2], std::ios::binary};
        std::vector<std::uint8_t> p2(2097152);
        if (!p2_file.read(reinterpret_cast<char*>(p2.data()), p2.size())) return EXIT_FAILURE;
        for (int start = 3; start < argc; start += 13) {
            std::uint32_t v[13]{};
            for (int i = 0; i < 13; ++i) {
                char* end = nullptr;
                const auto value = std::strtoull(argv[start + i], &end, 16);
                const auto limit = (i == 7) ? 0xffffffffULL : (i < 6 || i == 8 || i == 9) ? 0xffffULL : 0xffULL;
                if (*argv[start + i] == '\0' || *end != '\0' || value > limit) return EXIT_FAILURE;
                v[i] = static_cast<std::uint32_t>(value);
            }
            mslug2::recomp::PlayerAnimationVmState vm{};
            vm.track.script_address = v[7];
            vm.track.accumulator = static_cast<std::uint16_t>(v[8]);
            vm.track.speed = static_cast<std::uint16_t>(v[9]);
            vm.actor_bytes[0x4D] = static_cast<std::uint8_t>(v[10]);
            vm.actor_bytes[0x75] = static_cast<std::uint8_t>(v[11]);
            const auto r = mslug2::recomp::tick_player_upper_reset(
                p2,
                {static_cast<std::uint16_t>(v[0]), static_cast<std::uint16_t>(v[1]),
                 static_cast<std::uint16_t>(v[2]), static_cast<std::uint16_t>(v[3])},
                static_cast<std::uint16_t>(v[4]), static_cast<std::uint16_t>(v[5]),
                static_cast<std::uint8_t>(v[6]), static_cast<std::uint8_t>(v[12]), vm);
            if (!r) { std::cout << "unsupported\n"; continue; }
            const auto draw_x = r->secondary.vm.draws.empty() ? 0U : r->secondary.vm.draws.front().position.x;
            const auto draw_y = r->secondary.vm.draws.empty() ? 0U : r->secondary.vm.draws.front().position.y;
            std::cout << std::hex
                      << r->secondary.offset_positions.field_3c << ' '
                      << r->secondary.offset_positions.field_40 << ' '
                      << r->secondary.restored_positions.field_3c << ' '
                      << r->secondary.restored_positions.field_40 << ' '
                      << r->secondary.restored_positions.field_44 << ' '
                      << r->secondary.restored_positions.field_48 << ' '
                      << r->secondary.vm.state.track.script_address << ' '
                      << r->secondary.vm.state.track.accumulator << ' '
                      << (r->secondary.vm.carry ? 1U : 0U) << ' '
                      << r->secondary.vm.draws.size() << ' '
                      << draw_x << ' ' << draw_y << ' '
                      << static_cast<unsigned>(r->field_8f) << '\n';
        }
        return EXIT_SUCCESS;
    }
    if (argc >= 22 && std::string_view(argv[1]) == "playerrunningframemany" && (argc - 3) % 19 == 0) {
        std::ifstream p2_file{argv[2], std::ios::binary};
        std::vector<std::uint8_t> p2(2097152);
        if (!p2_file.read(reinterpret_cast<char*>(p2.data()), p2.size())) return EXIT_FAILURE;
        for (int start = 3; start < argc; start += 19) {
            std::uint32_t v[19]{};
            for (int i = 0; i < 19; ++i) {
                char* end = nullptr;
                const auto value = std::strtoull(argv[start + i], &end, 16);
                const auto limit = (i == 6 || i == 15) ? 0xffffffffULL : (i == 1 || i == 16 || i == 17) ? 0xffffULL : 0xffULL;
                if (*argv[start + i] == '\0' || *end != '\0' || value > limit) return EXIT_FAILURE;
                v[i] = static_cast<std::uint32_t>(value);
            }
            const mslug2::recomp::PlayerRunningBranchInput branch_in{
                {static_cast<std::uint8_t>(v[0]), static_cast<std::uint16_t>(v[1])},
                static_cast<std::uint8_t>(v[2]),
                static_cast<std::uint8_t>(v[3]),
                0U,
                static_cast<std::uint8_t>(v[4]),
                {v[6],
                 static_cast<std::uint8_t>(v[7]), static_cast<std::uint8_t>(v[8]),
                 static_cast<std::uint8_t>(v[9]), static_cast<std::uint8_t>(v[10]),
                 static_cast<std::uint8_t>(v[2]), static_cast<std::uint8_t>(v[11]),
                 static_cast<std::uint8_t>(v[12]), static_cast<std::uint8_t>(v[13]),
                 static_cast<std::uint8_t>(v[14])},
            };
            mslug2::recomp::PlayerAnimationVmState vm{};
            vm.track.script_address = v[15];
            vm.track.accumulator = static_cast<std::uint16_t>(v[16]);
            vm.track.speed = static_cast<std::uint16_t>(v[17]);
            vm.actor_bytes[0x13] = static_cast<std::uint8_t>(v[2]);
            vm.actor_bytes[0x76] = static_cast<std::uint8_t>(v[18]);
            const auto r = mslug2::recomp::step_player_running_frame(p2, branch_in, vm);
            if (!r) { std::cout << "unsupported\n"; continue; }
            std::cout << std::hex
                      << static_cast<unsigned>(r->branch.movement.field_84) << ' '
                      << r->branch.movement.field_7e << ' '
                      << r->branch.target_address << ' '
                      << (r->branch.field_60 ? 1U : 0U) << ' '
                      << r->branch.field_60.value_or(0U) << ' '
                      << (r->runs_grounded_collision ? 1U : 0U) << ' '
                      << (r->vm ? 1U : 0U) << ' '
                      << (r->vm ? r->vm->state.track.script_address : 0U) << ' '
                      << (r->vm ? r->vm->state.track.accumulator : 0U) << ' '
                      << (r->vm && r->vm->carry ? 1U : 0U) << ' '
                      << (r->post_frame_target ? 1U : 0U) << ' '
                      << r->post_frame_target.value_or(0U) << '\n';
        }
        return EXIT_SUCCESS;
    }
    if (argc >= 17 && std::string_view(argv[1]) == "playerturnframemany" && (argc - 3) % 14 == 0) {
        std::ifstream p2_file{argv[2], std::ios::binary};
        std::vector<std::uint8_t> p2(2097152);
        if (!p2_file.read(reinterpret_cast<char*>(p2.data()), p2.size())) return EXIT_FAILURE;
        for (int start = 3; start < argc; start += 14) {
            std::uint32_t v[14]{};
            for (int i = 0; i < 14; ++i) {
                char* end = nullptr;
                const auto value = std::strtoull(argv[start + i], &end, 16);
                const auto limit = (i == 2 || i == 11) ? 0xffffffffULL : (i >= 12) ? 0xffffULL : 0xffULL;
                if (*argv[start + i] == '\0' || *end != '\0' || value > limit) return EXIT_FAILURE;
                v[i] = static_cast<std::uint32_t>(value);
            }
            const mslug2::recomp::PlayerInputFilter inp{
                v[2],
                static_cast<std::uint8_t>(v[3]), static_cast<std::uint8_t>(v[4]),
                static_cast<std::uint8_t>(v[5]), static_cast<std::uint8_t>(v[6]),
                static_cast<std::uint8_t>(v[0]), static_cast<std::uint8_t>(v[7]),
                static_cast<std::uint8_t>(v[8]), static_cast<std::uint8_t>(v[9]),
                static_cast<std::uint8_t>(v[10]),
            };
            mslug2::recomp::PlayerAnimationVmState vm{};
            vm.track.script_address = v[11];
            vm.track.accumulator = static_cast<std::uint16_t>(v[12]);
            vm.track.speed = static_cast<std::uint16_t>(v[13]);
            vm.actor_bytes[0x13] = static_cast<std::uint8_t>(v[0]);
            const auto r = mslug2::recomp::step_player_turn_frame(
                p2, static_cast<std::uint8_t>(v[0]), static_cast<std::uint8_t>(v[1]), inp, vm);
            if (!r) { std::cout << "unsupported\n"; continue; }
            std::cout << std::hex
                      << r->branch.target_address << ' '
                      << (r->runs_grounded_collision ? 1U : 0U) << ' '
                      << (r->vm ? 1U : 0U) << ' '
                      << (r->vm ? r->vm->state.track.script_address : 0U) << ' '
                      << (r->vm ? r->vm->state.track.accumulator : 0U) << ' '
                      << (r->vm && r->vm->carry ? 1U : 0U) << ' '
                      << r->next_handler << ' '
                      << (r->post_frame_target ? 1U : 0U) << ' '
                      << r->post_frame_target.value_or(0U) << '\n';
        }
        return EXIT_SUCCESS;
    }
    if (argc >= 31 && std::string_view(argv[1]) == "playerjumpframecompletemany" && (argc - 3) % 28 == 0) {
        std::ifstream p2_file{argv[2], std::ios::binary};
        std::vector<std::uint8_t> p2(2097152);
        if (!p2_file.read(reinterpret_cast<char*>(p2.data()), p2.size())) return EXIT_FAILURE;
        for (int start = 3; start < argc; start += 28) {
            std::uint32_t v[28]{};
            for (int i = 0; i < 28; ++i) {
                char* end = nullptr;
                const auto value = std::strtoull(argv[start + i], &end, 16);
                const auto limit = (i == 0 || i == 10 || (i >= 20 && i <= 22) || i == 25)
                    ? 0xffffffffULL
                    : (i >= 26) ? 0xffffULL : 0xffULL;
                if (*argv[start + i] == '\0' || *end != '\0' || value > limit) return EXIT_FAILURE;
                v[i] = static_cast<std::uint32_t>(value);
            }
            const mslug2::recomp::PlayerInputFilter in1{
                v[0],
                static_cast<std::uint8_t>(v[1]), static_cast<std::uint8_t>(v[2]),
                static_cast<std::uint8_t>(v[3]), static_cast<std::uint8_t>(v[4]),
                static_cast<std::uint8_t>(v[5]), static_cast<std::uint8_t>(v[6]),
                static_cast<std::uint8_t>(v[7]), static_cast<std::uint8_t>(v[8]),
                static_cast<std::uint8_t>(v[9]),
            };
            const mslug2::recomp::PlayerInputFilter in2{
                v[10],
                static_cast<std::uint8_t>(v[11]), static_cast<std::uint8_t>(v[12]),
                static_cast<std::uint8_t>(v[13]), static_cast<std::uint8_t>(v[14]),
                static_cast<std::uint8_t>(v[15]), static_cast<std::uint8_t>(v[16]),
                static_cast<std::uint8_t>(v[17]), static_cast<std::uint8_t>(v[18]),
                static_cast<std::uint8_t>(v[19]),
            };
            mslug2::recomp::PlayerAnimationVmState vm{};
            vm.track.script_address = v[25];
            vm.track.accumulator = static_cast<std::uint16_t>(v[26]);
            vm.track.speed = static_cast<std::uint16_t>(v[27]);
            vm.actor_bytes[0x13] = static_cast<std::uint8_t>(v[23]);
            const auto r = mslug2::recomp::complete_player_jump_frame(
                p2, in1, in2, v[20], v[21], v[22],
                static_cast<std::uint8_t>(v[23]), static_cast<std::uint8_t>(v[24]), vm);
            if (!r) { std::cout << "unsupported\n"; continue; }
            std::cout << std::hex
                      << r->eased_field_34 << ' '
                      << r->eased_field_30 << ' '
                      << r->motion_end.field_34 << ' '
                      << static_cast<unsigned>(r->motion_end.field_76) << ' '
                      << r->vm.state.track.script_address << ' '
                      << r->vm.state.track.accumulator << ' '
                      << (r->vm.carry ? 1U : 0U) << ' '
                      << r->next_handler << ' '
                      << r->post_frame_target << '\n';
        }
        return EXIT_SUCCESS;
    }
    if (argc == 2 && std::string_view(argv[1]) == "jumpsetup") {
        const auto result = mslug2::recomp::make_player_jump_setup();
        std::cout << std::hex << result.field_34 << ' ' << result.continuation << '\n';
        return EXIT_SUCCESS;
    }
    if (argc >= 4 && std::string_view(argv[1]) == "jumptickmany" && (argc - 2) % 3 == 0) {
        for (int start = 2; start < argc; start += 3) {
            std::uint32_t values[3]{};
            for (int i = 0; i < 3; ++i) {
                char* end = nullptr;
                const auto value = std::strtoull(argv[start + i], &end, 16);
                if (*argv[start + i] == '\0' || *end != '\0' || value > (i == 0 ? 1ULL : 0xffffffffULL)) return EXIT_FAILURE;
                values[i] = static_cast<std::uint32_t>(value);
            }
            const auto result = values[0] ? mslug2::recomp::player_jump_horizontal_tick(values[1], values[2])
                                          : mslug2::recomp::player_jump_vertical_tick(values[1]);
            std::cout << std::hex << result << '\n';
        }
        return EXIT_SUCCESS;
    }
    if (argc >= 8 && std::string_view(argv[1]) == "terraincontactmany" && (argc - 2) % 6 == 0) {
        for (int start = 2; start < argc; start += 6) {
            std::uint32_t values[6]{};
            for (int i = 0; i < 6; ++i) {
                char* end = nullptr;
                const auto value = std::strtoull(argv[start + i], &end, 16);
                if (*argv[start + i] == '\0' || *end != '\0' || value > (i >= 4 ? 0xffffULL : 0xffffffffULL)) return EXIT_FAILURE;
                values[i] = static_cast<std::uint32_t>(value);
            }
            const auto result = mslug2::recomp::contact_terrain_y_same_cell(values[0], values[1], values[2], values[3],
                static_cast<std::uint16_t>(values[4]), static_cast<std::uint16_t>(values[5]));
            if (!result) { std::cout << "unsupported\n"; continue; }
            std::cout << std::hex << result->position << ' ' << result->remaining << ' ' << result->shape << ' '
                      << result->flags << ' ' << static_cast<unsigned>(result->negative_direction) << '\n';
        }
        return EXIT_SUCCESS;
    }
    if (argc >= 6 && std::string_view(argv[1]) == "terrainfiltermany" && (argc - 2) % 4 == 0) {
        for (int start = 2; start < argc; start += 4) {
            std::uint32_t values[4]{};
            for (int i = 0; i < 4; ++i) {
                char* end = nullptr;
                const auto value = std::strtoull(argv[start + i], &end, 16);
                if (*argv[start + i] == '\0' || *end != '\0' || value > ((i == 0 || i == 3) ? 0xffffULL : 0xffffffffULL)) return EXIT_FAILURE;
                values[i] = static_cast<std::uint32_t>(value);
            }
            const auto result = mslug2::recomp::filter_terrain_shape(static_cast<std::uint16_t>(values[0]),
                values[1], values[2], static_cast<std::uint16_t>(values[3]));
            if (!result) return EXIT_FAILURE;
            std::cout << std::hex << result->shape << ' ' << result->flags << '\n';
        }
        return EXIT_SUCCESS;
    }
    if (argc >= 5 && std::string_view(argv[1]) == "terrainopenmany" && (argc - 2) % 3 == 0) {
        for (int start = 2; start < argc; start += 3) {
            std::uint32_t values[3]{};
            for (int i = 0; i < 3; ++i) {
                char* end = nullptr;
                const auto value = std::strtoull(argv[start + i], &end, 16);
                if (*argv[start + i] == '\0' || *end != '\0' || value > (i == 2 ? 0xffffULL : 0xffffffffULL)) return EXIT_FAILURE;
                values[i] = static_cast<std::uint32_t>(value);
            }
            const auto result = mslug2::recomp::advance_open_terrain_x(values[0], values[1], static_cast<std::uint16_t>(values[2]));
            if (!result) return EXIT_FAILURE;
            std::cout << std::hex << result->position << ' ' << result->remaining << ' '
                      << static_cast<unsigned>(result->negative_direction) << '\n';
        }
        return EXIT_SUCCESS;
    }
    if (argc >= 3 && std::string_view(argv[1]) == "terrainstepmany") {
        for (int i = 2; i < argc; ++i) {
            char* end = nullptr;
            const auto value = std::strtoull(argv[i], &end, 16);
            if (*argv[i] == '\0' || *end != '\0' || value > 0xffffffffULL) return EXIT_FAILURE;
            const auto result = mslug2::recomp::split_terrain_step(static_cast<std::uint32_t>(value));
            std::cout << std::hex << result.step << ' ' << result.remainder << '\n';
        }
        return EXIT_SUCCESS;
    }
    if (argc == 11 && (std::string_view(argv[1]) == "terrainupload" || std::string_view(argv[1]) == "terraininitial")) {
        std::ifstream p1_file(argv[2], std::ios::binary), p2_file(argv[3], std::ios::binary);
        if (!p1_file || !p2_file) return EXIT_FAILURE;
        std::vector<std::uint8_t> p1((std::istreambuf_iterator<char>(p1_file)), {});
        std::vector<std::uint8_t> p2((std::istreambuf_iterator<char>(p2_file)), {});
        std::uint32_t values[7]{};
        for (int i = 0; i < 7; ++i) {
            char* end = nullptr;
            const auto value = std::strtoul(argv[i + 4], &end, 16);
            if (*argv[i + 4] == '\0' || *end != '\0' || value > (i == 0 ? 0xfffffUL : 0xffffUL)) return EXIT_FAILURE;
            values[i] = static_cast<std::uint32_t>(value);
        }
        const auto map = mslug2::recomp::parse_stage_map(p1, values[0], p2.size());
        if (!map) return EXIT_FAILURE;
        const mslug2::recomp::StageClip clip{static_cast<std::uint16_t>(values[1]), static_cast<std::uint16_t>(values[2]),
            static_cast<std::uint16_t>(values[3]), static_cast<std::uint16_t>(values[4]),
            static_cast<std::uint16_t>(values[5]), static_cast<std::uint16_t>(values[6])};
        const auto result = mslug2::recomp::plan_stage_terrain(p2, *map, clip);
        if (!result) return EXIT_FAILURE;
        if (std::string_view(argv[1]) == "terraininitial") {
            std::array<std::uint8_t, 0x1000> grid{};
            grid.fill(0xaa);
            if (!mslug2::recomp::clear_stage_terrain_grid(grid) || !mslug2::recomp::apply_stage_terrain_plan(grid, *result)) return EXIT_FAILURE;
            for (const auto value : grid) std::cout << std::hex << std::setfill('0') << std::setw(2) << static_cast<unsigned>(value);
            std::cout << '\n';
            return EXIT_SUCCESS;
        }
        for (const auto& byte : *result)
            std::cout << std::hex << byte.p2_offset << ' ' << byte.grid_offset << ' ' << static_cast<unsigned>(byte.value) << '\n';
        return EXIT_SUCCESS;
    }
    if (argc >= 11 && std::string_view(argv[1]) == "terraingroupmany" && (argc - 2) % 9 == 0) {
        for (int start = 2; start < argc; start += 9) {
            std::array<std::uint8_t, 9> values{};
            for (int i = 0; i < 9; ++i) {
                char* end = nullptr;
                const auto value = std::strtoul(argv[start + i], &end, 16);
                if (*argv[start + i] == '\0' || *end != '\0' || value > 0xff) return EXIT_FAILURE;
                values[i] = static_cast<std::uint8_t>(value);
            }
            const auto result = mslug2::recomp::resolve_terrain_group(values[0], std::span(values).subspan(1));
            if (!result) return EXIT_FAILURE;
            std::cout << std::hex << static_cast<unsigned>(*result) << '\n';
        }
        return EXIT_SUCCESS;
    }
    if (argc >= 5 && (std::string_view(argv[1]) == "terrainshapemany" ||
                      std::string_view(argv[1]) == "terrainverticalmany") && (argc - 2) % 3 == 0) {
        for (int start = 2; start < argc; start += 3) {
            std::uint32_t values[3]{};
            for (int i = 0; i < 3; ++i) {
                char* end = nullptr;
                const auto value = std::strtoull(argv[start + i], &end, 16);
                if (*argv[start + i] == '\0' || *end != '\0' || value > (i == 0 ? 0xffffULL : 0xffffffffULL)) return EXIT_FAILURE;
                values[i] = static_cast<std::uint32_t>(value);
            }
            const auto result = std::string_view(argv[1]) == "terrainshapemany"
                ? mslug2::recomp::terrain_horizontal_shape(static_cast<std::uint16_t>(values[0]), values[1], values[2])
                : mslug2::recomp::terrain_vertical_shape(static_cast<std::uint16_t>(values[0]), values[1], values[2]);
            if (!result) return EXIT_FAILURE;
            std::cout << std::hex << *result << '\n';
        }
        return EXIT_SUCCESS;
    }
    if (argc >= 7 && std::string_view(argv[1]) == "terraindecodemany" && (argc - 2) % 5 == 0) {
        for (int start = 2; start < argc; start += 5) {
            std::uint32_t values[5]{};
            for (int i = 0; i < 5; ++i) {
                char* end = nullptr;
                const auto value = std::strtoul(argv[start + i], &end, 16);
                if (*argv[start + i] == '\0' || *end != '\0' || value > (i == 4 ? 0xffffUL : 0xffUL)) return EXIT_FAILURE;
                values[i] = static_cast<std::uint32_t>(value);
            }
            const auto decoded = mslug2::recomp::decode_terrain_cell(
                static_cast<std::uint8_t>(values[0]), static_cast<std::uint8_t>(values[1]),
                static_cast<std::uint8_t>(values[2]), static_cast<std::uint8_t>(values[3]),
                static_cast<std::uint16_t>(values[4]));
            std::cout << std::hex << decoded.value << ' ' << decoded.flags << ' '
                      << static_cast<unsigned>(decoded.special) << '\n';
        }
        return EXIT_SUCCESS;
    }
    if (argc >= 4 && std::string_view(argv[1]) == "terrainindexmany" && (argc - 2) % 2 == 0) {
        for (int start = 2; start < argc; start += 2) {
            std::uint16_t values[2]{};
            for (int i = 0; i < 2; ++i) {
                char* end = nullptr;
                const auto value = std::strtoul(argv[start + i], &end, 16);
                if (*argv[start + i] == '\0' || *end != '\0' || value > 0xffff) return EXIT_FAILURE;
                values[i] = static_cast<std::uint16_t>(value);
            }
            std::cout << std::hex << mslug2::recomp::terrain_grid_offset(values[0], values[1]) << '\n';
        }
        return EXIT_SUCCESS;
    }
    if (argc >= 6 && std::string_view(argv[1]) == "terrainmany" && (argc - 2) % 4 == 0) {
        for (int start = 2; start < argc; start += 4) {
            std::uint32_t values[4]{};
            for (int i = 0; i < 4; ++i) {
                char* end = nullptr;
                const auto value = std::strtoull(argv[start + i], &end, 16);
                if (*argv[start + i] == '\0' || *end != '\0' || value > (i == 3 ? 0xffULL : 0xffffffffULL)) return EXIT_FAILURE;
                values[i] = static_cast<std::uint32_t>(value);
            }
            std::cout << std::hex << mslug2::recomp::terrain_collision_accumulator(
                values[0], values[1], values[2], static_cast<std::uint8_t>(values[3])) << '\n';
        }
        return EXIT_SUCCESS;
    }
    if (argc >= 6 && std::string_view(argv[1]) == "collisionstatusmany" && (argc - 2) % 4 == 0) {
        for (int start = 2; start < argc; start += 4) {
            std::uint8_t values[4]{};
            for (int i = 0; i < 4; ++i) {
                char* end = nullptr;
                const auto value = std::strtoul(argv[start + i], &end, 16);
                if (*argv[start + i] == '\0' || *end != '\0' || value > 0xff) return EXIT_FAILURE;
                values[i] = static_cast<std::uint8_t>(value);
            }
            const auto result = mslug2::recomp::apply_player_collision_status({values[0],values[1],values[2]}, values[3]);
            std::cout << std::hex << static_cast<unsigned>(result.flags_13) << ' '
                      << static_cast<unsigned>(result.flags_14) << ' ' << static_cast<unsigned>(result.field_58) << '\n';
        }
        return EXIT_SUCCESS;
    }
    if (argc >= 12 && std::string_view(argv[1]) == "inputmany" && (argc - 2) % 10 == 0) {
        for (int start = 2; start < argc; start += 10) {
            std::uint32_t values[10]{};
            for (int i = 0; i < 10; ++i) {
                char* end = nullptr;
                const auto value = std::strtoull(argv[start + i], &end, 16);
                if (*argv[start + i] == '\0' || *end != '\0' || value > (i ? 0xffULL : 0xffffffffULL)) return EXIT_FAILURE;
                values[i] = static_cast<std::uint32_t>(value);
            }
            const auto result = mslug2::recomp::filter_player_input({values[0],static_cast<std::uint8_t>(values[1]),
                static_cast<std::uint8_t>(values[2]),static_cast<std::uint8_t>(values[3]),static_cast<std::uint8_t>(values[4]),
                static_cast<std::uint8_t>(values[5]),static_cast<std::uint8_t>(values[6]),static_cast<std::uint8_t>(values[7]),
                static_cast<std::uint8_t>(values[8]),static_cast<std::uint8_t>(values[9])});
            std::cout << std::hex << result.value << ' ' << static_cast<unsigned>(result.flags_14) << ' '
                      << static_cast<unsigned>(result.flags_98) << ' ' << static_cast<unsigned>(result.latched_99) << '\n';
        }
        return EXIT_SUCCESS;
    }
    if (argc >= 14 && std::string_view(argv[1]) == "boundsmany" && (argc - 2) % 12 == 0) {
        for (int start = 2; start < argc; start += 12) {
            std::uint32_t values[12]{};
            for (int i = 0; i < 12; ++i) {
                char* end = nullptr;
                const auto value = std::strtoull(argv[start + i], &end, 16);
                const auto maximum = i >= 4 && i <= 6 ? 0xffULL : i >= 7 && i <= 10 ? 0xffffULL : 0xffffffffULL;
                if (*argv[start + i] == '\0' || *end != '\0' || value > maximum) return EXIT_FAILURE;
                values[i] = static_cast<std::uint32_t>(value);
            }
            const auto result = mslug2::recomp::bound_motion(values[0], values[1], {values[2],values[3],values[11]},
                {static_cast<std::uint16_t>(values[7]),static_cast<std::uint16_t>(values[8]),
                 static_cast<std::uint16_t>(values[9]),static_cast<std::uint16_t>(values[10]),
                 static_cast<std::uint8_t>(values[4]),static_cast<std::uint8_t>(values[5]),static_cast<std::uint8_t>(values[6])});
            std::cout << std::hex << result.delta_x << ' ' << result.delta_y << ' ' << result.flags << '\n';
        }
        return EXIT_SUCCESS;
    }
    if (argc >= 17 && std::string_view(argv[1]) == "rebasemany" && (argc - 2) % 15 == 0) {
        for (int start = 2; start < argc; start += 15) {
            std::uint32_t values[15]{};
            for (int i = 0; i < 15; ++i) {
                char* end = nullptr;
                const auto value = std::strtoull(argv[start + i], &end, 16);
                if (*argv[start + i] == '\0' || *end != '\0' || value > (i >= 4 && i <= 6 ? 1ULL : 0xffffffffULL)) return EXIT_FAILURE;
                values[i] = static_cast<std::uint32_t>(value);
            }
            std::optional<mslug2::recomp::MotionReference> source, destination;
            if (values[4]) source = mslug2::recomp::MotionReference{values[7],values[8],values[9],values[10]};
            if (values[5]) destination = mslug2::recomp::MotionReference{values[11],values[12],values[13],values[14]};
            const auto result = mslug2::recomp::rebase_motion({values[0],values[1],values[2],values[3]}, source, destination, values[6] != 0);
            std::cout << std::hex << result.x << ' ' << result.y << ' ' << result.delta_x << ' ' << result.delta_y << '\n';
        }
        return EXIT_SUCCESS;
    }
    if (argc >= 11 && std::string_view(argv[1]) == "terrainretrydecisionmany" && (argc - 2) % 9 == 0) {
        for (int start = 2; start < argc; start += 9) {
            std::uint32_t values[9]{};
            for (int i = 0; i < 9; ++i) {
                char* end = nullptr;
                const auto value = std::strtoull(argv[start + i], &end, 16);
                if (*argv[start + i] == '\0' || *end != '\0' || value > (i == 8 ? 0xffULL : i == 7 ? 0xffffULL : 0xffffffffULL)) return EXIT_FAILURE;
                values[i] = static_cast<std::uint32_t>(value);
            }
            const auto result = mslug2::recomp::decide_terrain_retry(values[0], values[1], values[2], values[3],
                values[4], values[5], values[6], static_cast<std::uint16_t>(values[7]), static_cast<std::uint8_t>(values[8]));
            std::cout << std::hex << result.previous_object << ' ' << result.flags << ' '
                      << static_cast<unsigned>(result.first_pass) << ' ' << result.stop_at_bounds << '\n';
        }
        return EXIT_SUCCESS;
    }
    if (argc >= 8 && std::string_view(argv[1]) == "terrainpostloopmany" && (argc - 2) % 6 == 0) {
        for (int start = 2; start < argc; start += 6) {
            std::uint32_t values[6]{};
            for (int i = 0; i < 6; ++i) {
                char* end = nullptr;
                const auto value = std::strtoull(argv[start + i], &end, 16);
                if (*argv[start + i] == '\0' || *end != '\0' || value > (i >= 4 ? 0xffffULL : 0xffffffffULL)) return EXIT_FAILURE;
                values[i] = static_cast<std::uint32_t>(value);
            }
            const auto result = mslug2::recomp::terrain_post_loop(values[0], values[1], values[2], values[3],
                static_cast<std::uint16_t>(values[4]), static_cast<std::uint16_t>(values[5]));
            std::cout << std::hex << result.x << ' ' << result.y << ' ' << result.delta_x << ' '
                      << result.delta_y << ' ' << result.flags << '\n';
        }
        return EXIT_SUCCESS;
    }
    if (argc == 2 && std::string_view(argv[1]) == "terrainretryinit") {
        const auto result = mslug2::recomp::initialize_terrain_retry();
        std::cout << std::hex << result.previous_object << ' ' << result.previous_dx << ' '
                  << result.previous_dy << ' ' << static_cast<unsigned>(result.first_pass) << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 3 && std::string_view(argv[1]) == "collisionclamp") {
        char* end = nullptr;
        const auto value = std::strtoull(argv[2], &end, 16);
        if (*argv[2] == '\0' || *end != '\0' || value > 0xffffffffULL) return EXIT_FAILURE;
        std::cout << std::hex << mslug2::recomp::clamp_player_collision_delta(static_cast<std::uint32_t>(value)) << '\n';
        return EXIT_SUCCESS;
    }
    if (argc >= 4 && std::string_view(argv[1]) == "runticks" && (argc - 2) % 2 == 0) {
        for (int start = 2; start < argc; start += 2) {
            unsigned values[2]{};
            for (int i = 0; i < 2; ++i) {
                char* end = nullptr;
                const auto value = std::strtoul(argv[start + i], &end, 16);
                if (*argv[start + i] == '\0' || *end != '\0' || value > (i == 0 ? 0xff : 0xffff)) return EXIT_FAILURE;
                values[i] = static_cast<unsigned>(value);
            }
            const auto result = mslug2::recomp::tick_player_movement({static_cast<std::uint8_t>(values[0]),
                                                                       static_cast<std::uint16_t>(values[1])});
            std::cout << std::hex << static_cast<unsigned>(result.field_84) << ' ' << result.field_7e << '\n';
        }
        return EXIT_SUCCESS;
    }
    if (argc >= 4 && std::string_view(argv[1]) == "runvelocities" && (argc - 2) % 2 == 0) {
        for (int start = 2; start < argc; start += 2) {
            unsigned values[2]{};
            for (int i = 0; i < 2; ++i) {
                char* end = nullptr;
                const auto value = std::strtoul(argv[start + i], &end, 16);
                if (*argv[start + i] == '\0' || *end != '\0' || value > 0xff) return EXIT_FAILURE;
                values[i] = static_cast<unsigned>(value);
            }
            std::cout << std::hex << mslug2::recomp::player_running_velocity(
                static_cast<std::uint8_t>(values[0]), static_cast<std::uint8_t>(values[1])) << '\n';
        }
        return EXIT_SUCCESS;
    }
    if (argc >= 9 && std::string_view(argv[1]) == "framepositions" && (argc - 2) % 7 == 0) {
        for (int start = 2; start < argc; start += 7) {
            unsigned values[7]{};
            for (int i = 0; i < 7; ++i) {
                char* end = nullptr;
                const auto value = std::strtoul(argv[start + i], &end, 16);
                if (*argv[start + i] == '\0' || *end != '\0' || value > (i < 2 ? 0xffff : 0xff)) return EXIT_FAILURE;
                values[i] = static_cast<unsigned>(value);
            }
            const auto signed_byte = [](unsigned v) { return static_cast<std::int8_t>(v < 128 ? v : static_cast<int>(v) - 256); };
            const auto result = mslug2::recomp::player_frame_position(static_cast<std::uint16_t>(values[0]),
                static_cast<std::uint16_t>(values[1]), static_cast<std::uint8_t>(values[2]),
                signed_byte(values[3]), signed_byte(values[4]), static_cast<std::uint8_t>(values[5]), static_cast<std::uint8_t>(values[6]));
            std::cout << std::hex << result.x << ' ' << result.y << '\n';
        }
        return EXIT_SUCCESS;
    }
    if (argc == 6 && std::string_view(argv[1]) == "movementplay") {
        std::ifstream file(argv[2], std::ios::binary);
        if (!file) return EXIT_FAILURE;
        std::vector<std::uint8_t> p2((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
        char* end = nullptr;
        const auto offset = std::strtoull(argv[3], &end, 16);
        if (*argv[3] == '\0' || *end != '\0' || offset > p2.size()) return EXIT_FAILURE;
        const auto speed = std::strtoul(argv[4], &end, 16);
        if (*argv[4] == '\0' || *end != '\0' || speed > 0xffff) return EXIT_FAILURE;
        const auto count = std::strtoul(argv[5], &end, 10);
        if (*argv[5] == '\0' || *end != '\0' || count > 10000) return EXIT_FAILURE;
        mslug2::recomp::PlayerMovementCursor cursor{static_cast<std::size_t>(offset), 0};
        for (unsigned long i = 0; i < count; ++i) {
            const auto before = cursor.accumulator;
            const auto result = mslug2::recomp::advance_player_movement(p2, cursor, static_cast<std::uint16_t>(speed));
            if (!result) return EXIT_FAILURE;
            std::cout << std::hex << result->record_offset << ' ' << before << ' ' << cursor.accumulator << ' '
                      << cursor.record_offset << '\n';
        }
        return EXIT_SUCCESS;
    }
    if (argc == 5 && std::string_view(argv[1]) == "secondaryframe") {
        std::ifstream file(argv[2], std::ios::binary);
        if (!file) return EXIT_FAILURE;
        std::vector<std::uint8_t> p2((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
        char* end = nullptr;
        const auto offset = std::strtoull(argv[3], &end, 16);
        if (*argv[3] == '\0' || *end != '\0' || offset > p2.size()) return EXIT_FAILURE;
        const auto index = std::strtoul(argv[4], &end, 16);
        if (*argv[4] == '\0' || *end != '\0' || index > 0xff) return EXIT_FAILURE;
        const auto result = mslug2::recomp::select_player_secondary_frame(p2, static_cast<std::size_t>(offset), static_cast<std::uint8_t>(index));
        if (!result) return EXIT_FAILURE;
        std::cout << std::hex << result->entry_offset << ' ' << result->next_offset << ' ' << result->sprite_p2_offset << ' '
                  << static_cast<unsigned>(result->attributes) << ' ' << static_cast<unsigned>(static_cast<std::uint8_t>(result->x_offset)) << ' '
                  << static_cast<unsigned>(static_cast<std::uint8_t>(result->y_offset)) << '\n';
        return EXIT_SUCCESS;
    }
    if (argc >= 9 && std::string_view(argv[1]) == "secondarymany" && (argc - 2) % 7 == 0) {
        for (int start = 2; start < argc; start += 7) {
            std::uint16_t values[7]{};
            for (int i = 0; i < 7; ++i) {
                char* end = nullptr;
                const auto value = std::strtoul(argv[start + i], &end, 16);
                if (*argv[start + i] == '\0' || *end != '\0' || value > (i == 6 ? 0xff : 0xffff)) return EXIT_FAILURE;
                values[i] = static_cast<std::uint16_t>(value);
            }
            const auto result = mslug2::recomp::offset_player_secondary({values[0],values[1],values[2],values[3]},
                values[4],values[5],static_cast<std::uint8_t>(values[6]));
            std::cout << std::hex << result.field_3c << ' ' << result.field_40 << ' '
                      << result.field_44 << ' ' << result.field_48 << '\n';
        }
        return EXIT_SUCCESS;
    }
    if (argc >= 4 && std::string_view(argv[1]) == "runrecords") {
        std::ifstream file(argv[2], std::ios::binary);
        if (!file) return EXIT_FAILURE;
        std::vector<std::uint8_t> p2((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
        for (int i = 3; i < argc; ++i) {
            char* end = nullptr;
            const auto offset = std::strtoull(argv[i], &end, 16);
            if (*argv[i] == '\0' || *end != '\0' || offset > p2.size()) return EXIT_FAILURE;
            const auto record = mslug2::recomp::read_player_movement_record(p2, static_cast<std::size_t>(offset));
            if (!record) return EXIT_FAILURE;
            std::cout << std::hex << record->field_72 << ' ' << static_cast<unsigned>(record->field_75) << ' '
                      << record->sprite_p2_offset << ' ' << record->timing_word << ' '
                      << static_cast<unsigned>(record->attributes) << ' '
                      << static_cast<unsigned>(static_cast<std::uint8_t>(record->x_offset)) << ' '
                      << static_cast<unsigned>(static_cast<std::uint8_t>(record->y_offset)) << '\n';
        }
        return EXIT_SUCCESS;
    }
    if (argc == 9 && std::string_view(argv[1]) == "secondary") {
        std::uint16_t values[7]{};
        for (int i = 0; i < 7; ++i) {
            char* end = nullptr;
            const auto value = std::strtoul(argv[i + 2], &end, 16);
            if (*argv[i + 2] == '\0' || *end != '\0' || value > (i == 6 ? 0xff : 0xffff)) return EXIT_FAILURE;
            values[i] = static_cast<std::uint16_t>(value);
        }
        const auto result = mslug2::recomp::offset_player_secondary({values[0],values[1],values[2],values[3]},
            values[4],values[5],static_cast<std::uint8_t>(values[6]));
        std::cout << std::hex << result.field_3c << ' ' << result.field_40 << ' '
                  << result.field_44 << ' ' << result.field_48 << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 4 && std::string_view(argv[1]) == "runrecord") {
        std::ifstream file(argv[2], std::ios::binary);
        if (!file) return EXIT_FAILURE;
        std::vector<std::uint8_t> p2((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
        char* end = nullptr;
        const auto offset = std::strtoull(argv[3], &end, 16);
        if (*argv[3] == '\0' || *end != '\0' || offset > p2.size()) return EXIT_FAILURE;
        const auto record = mslug2::recomp::read_player_movement_record(p2, static_cast<std::size_t>(offset));
        if (!record) return EXIT_FAILURE;
        std::cout << std::hex << record->field_72 << ' ' << static_cast<unsigned>(record->field_75) << ' '
                  << record->sprite_p2_offset << ' ' << record->timing_word << ' '
                  << static_cast<unsigned>(record->attributes) << ' '
                  << static_cast<unsigned>(static_cast<std::uint8_t>(record->x_offset)) << ' '
                  << static_cast<unsigned>(static_cast<std::uint8_t>(record->y_offset)) << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 2 && std::string_view(argv[1]) == "runsetup") {
        const auto setup = mslug2::recomp::make_player_movement_setup();
        std::cout << std::hex << setup.animation_speed << ' ' << static_cast<unsigned>(setup.field_8e)
                  << ' ' << setup.field_7e << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 6 && std::string_view(argv[1]) == "poseselect") {
        std::ifstream file(argv[2], std::ios::binary);
        if (!file) return EXIT_FAILURE;
        std::vector<std::uint8_t> p1((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
        unsigned long v[3]{};
        for (int i = 0; i < 3; ++i) {
            char* end = nullptr;
            v[i] = std::strtoul(argv[i + 3], &end, 16);
            if (*argv[i + 3] == '\0' || *end != '\0') return EXIT_FAILURE;
        }
        if (v[0] > p1.size() || v[1] > 0xff || v[2] > 0xffff) return EXIT_FAILURE;
        const auto result = mslug2::recomp::select_player_animation(p1, v[0],
            static_cast<std::uint8_t>(v[1]), static_cast<std::uint16_t>(v[2]));
        if (!result) return EXIT_FAILURE;
        std::cout << std::hex << *result << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 4 && std::string_view(argv[1]) == "poseinit") {
        char* end = nullptr;
        const auto address = std::strtoull(argv[2], &end, 16);
        if (*argv[2] == '\0' || *end != '\0' || address > 0xffffffffULL) return EXIT_FAILURE;
        const auto speed = std::strtoul(argv[3], &end, 16);
        if (*argv[3] == '\0' || *end != '\0' || speed > 0xffff) return EXIT_FAILURE;
        mslug2::recomp::PlayerAnimationTrack track{};
        mslug2::recomp::initialize_player_animation(track, static_cast<std::uint32_t>(address), static_cast<std::uint16_t>(speed));
        std::cout << std::hex << track.script_address << ' ' << track.accumulator << ' ' << track.speed << ' '
                  << static_cast<unsigned>(track.object_flag) << ' ' << static_cast<unsigned>(track.shared_flag) << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 4 && std::string_view(argv[1]) == "posedelay") {
        char* end = nullptr;
        const auto accumulator = std::strtoul(argv[2], &end, 16);
        if (*argv[2] == '\0' || *end != '\0' || accumulator > 0xffff) return EXIT_FAILURE;
        const auto delay = std::strtoul(argv[3], &end, 16);
        if (*argv[3] == '\0' || *end != '\0' || delay > 0xff) return EXIT_FAILURE;
        const auto result = mslug2::recomp::consume_player_animation_delay(
            static_cast<std::uint16_t>(accumulator), static_cast<std::uint8_t>(delay));
        if (!result) return EXIT_FAILURE;
        std::cout << std::hex << *result << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 4 && std::string_view(argv[1]) == "poseclock") {
        std::uint16_t values[2]{};
        for (int i = 0; i < 2; ++i) {
            char* end = nullptr;
            const auto value = std::strtoul(argv[i + 2], &end, 16);
            if (*argv[i + 2] == '\0' || *end != '\0' || value > 0xffff) return EXIT_FAILURE;
            values[i] = static_cast<std::uint16_t>(value);
        }
        std::cout << std::hex << mslug2::recomp::add_player_animation_time(values[0], values[1]) << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 5 && std::string_view(argv[1]) == "poseplay") {
        std::ifstream file(argv[2], std::ios::binary);
        if (!file) return EXIT_FAILURE;
        std::vector<std::uint8_t> p2((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
        char* end = nullptr;
        const auto offset = std::strtoull(argv[3], &end, 16);
        if (*argv[3] == '\0' || *end != '\0' || offset > p2.size()) return EXIT_FAILURE;
        const auto count = std::strtoul(argv[4], &end, 10);
        if (*argv[4] == '\0' || *end != '\0' || count > 10000) return EXIT_FAILURE;
        mslug2::recomp::PlayerPoseCursor cursor{static_cast<std::size_t>(offset), 0};
        for (unsigned long i = 0; i < count; ++i) {
            const auto at = cursor.offset;
            const auto pose = mslug2::recomp::advance_player_pose(p2, cursor);
            if (!pose) return EXIT_FAILURE;
            std::cout << std::hex << at << ' ' << pose->legs_p2_offset << ' ' << pose->torso_p2_offset << '\n';
        }
        return EXIT_SUCCESS;
    }
    if (argc == 4 && std::string_view(argv[1]) == "pose") {
        std::ifstream file(argv[2], std::ios::binary);
        if (!file) return EXIT_FAILURE;
        std::vector<std::uint8_t> p2((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
        char* end = nullptr;
        const auto offset = std::strtoull(argv[3], &end, 16);
        if (*argv[3] == '\0' || *end != '\0' || offset > p2.size()) return EXIT_FAILURE;
        const auto pose = mslug2::recomp::read_player_pose_record(p2, static_cast<std::size_t>(offset));
        if (!pose) return EXIT_FAILURE;
        std::cout << std::hex << pose->legs_p2_offset << ' ' << pose->torso_p2_offset << ' ' << pose->timing_word << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 4 && std::string_view(argv[1]) == "palettewords") {
        std::ifstream file(argv[2], std::ios::binary);
        if (!file) return EXIT_FAILURE;
        std::vector<std::uint8_t> p2((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
        char* end = nullptr;
        const auto id = std::strtoul(argv[3], &end, 16);
        if (*argv[3] == '\0' || *end != '\0' || id > 0xffff) return EXIT_FAILURE;
        const auto palette = mslug2::recomp::decode_stage_palette(p2, static_cast<std::uint16_t>(id));
        if (!palette) return EXIT_FAILURE;
        for (const auto color : *palette) std::cout << std::hex << color << ' ';
        std::cout << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 7 && std::string_view(argv[1]) == "layer") {
        std::uint32_t v[5]{};
        for (int i = 0; i < 5; ++i) {
            char* end = nullptr;
            const auto n = std::strtoull(argv[i + 2], &end, 16);
            if (*argv[i + 2] == '\0' || *end != '\0' || n > 0xFFFFFFFFULL) return EXIT_FAILURE;
            v[i] = static_cast<std::uint32_t>(n);
        }
        if (v[0] > 0xffff || v[3] > 0xffff || v[4] > 0xffff) return EXIT_FAILURE;
        mslug2::recomp::StageLayerSetup layer{};
        const int old_y = v[0] >= 0x8000 ? static_cast<int>(v[0]) - 0x10000 : static_cast<int>(v[0]);
        layer.y_offset = static_cast<std::int16_t>(old_y);
        mslug2::recomp::setup_stage_layer(layer, v[1], v[2], static_cast<std::uint16_t>(v[3]), static_cast<std::uint16_t>(v[4]));
        std::cout << std::hex << layer.descriptor_address << ' ' << layer.auxiliary_address << ' '
                  << static_cast<std::uint16_t>(layer.x_offset) << ' ' << static_cast<std::uint16_t>(layer.y_offset) << ' '
                  << static_cast<unsigned>(layer.row_bias) << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 17 && (std::string_view(argv[1]) == "motion" || std::string_view(argv[1]) == "motionfull" ||
                       std::string_view(argv[1]) == "refresh" || std::string_view(argv[1]) == "refreshfull")) {
        std::uint32_t v[15]{};
        for (int i = 0; i < 15; ++i) {
            char* end = nullptr;
            const auto n = std::strtoull(argv[i + 2], &end, 16);
            if (*argv[i + 2] == '\0' || *end != '\0' || n > 0xFFFFFFFFULL) return EXIT_FAILURE;
            v[i] = static_cast<std::uint32_t>(n);
        }
        if (v[8] > 255 || v[9] > 255 || v[10] > 1 || v[13] > 255 || v[14] > 255) return EXIT_FAILURE;
        mslug2::recomp::MotionNode node{v[0],v[1],v[2],v[3],v[4],v[5],v[6],v[7],
            static_cast<std::uint8_t>(v[8]),static_cast<std::uint8_t>(v[9])};
        std::optional<mslug2::recomp::ParentMotion> parent;
        if (v[10]) parent = mslug2::recomp::ParentMotion{v[11],v[12],static_cast<std::uint8_t>(v[13])};
        if (std::string_view(argv[1]).starts_with("refresh"))
            mslug2::recomp::refresh_motion(node, parent, static_cast<std::uint8_t>(v[14]));
        else
            mslug2::recomp::advance_motion(node, parent, static_cast<std::uint8_t>(v[14]));
        std::cout << std::hex << node.world_x << ' ' << node.world_y << ' '
                  << static_cast<unsigned>(node.fractional_carry);
        if (std::string_view(argv[1]).ends_with("full"))
            std::cout << ' ' << node.previous_x << ' ' << node.previous_y << ' ' << static_cast<unsigned>(node.stamp);
        std::cout << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 4 && std::string_view(argv[1]) == "origin") {
        std::uint32_t positions[2]{};
        for (int i = 0; i < 2; ++i) {
            char* end = nullptr;
            const auto value = std::strtoull(argv[i + 2], &end, 16);
            if (*argv[i + 2] == '\0' || *end != '\0' || value > 0xFFFFFFFFULL) return EXIT_FAILURE;
            positions[i] = static_cast<std::uint32_t>(value);
        }
        const auto origin = mslug2::recomp::stage_window_origin(positions[0], positions[1]);
        std::cout << std::hex << static_cast<std::uint16_t>(origin.x) << ' ' << static_cast<std::uint16_t>(origin.y) << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 14 && (std::string_view(argv[1]) == "draw" || std::string_view(argv[1]) == "drawall")) {
        std::ifstream p1_file(argv[2], std::ios::binary), p2_file(argv[3], std::ios::binary);
        if (!p1_file || !p2_file) return EXIT_FAILURE;
        std::vector<std::uint8_t> p1((std::istreambuf_iterator<char>(p1_file)), std::istreambuf_iterator<char>());
        std::vector<std::uint8_t> p2((std::istreambuf_iterator<char>(p2_file)), std::istreambuf_iterator<char>());
        unsigned values[9]{};
        for (int i = 0; i < 9; ++i) {
            char* end = nullptr;
            const auto value = std::strtoul(argv[i + 4], &end, 16);
            if (*argv[i + 4] == '\0' || *end != '\0' || value > (i == 0 ? 0xFFFFF : 0xFFFF)) return EXIT_FAILURE;
            values[i] = static_cast<unsigned>(value);
        }
        const std::string_view text(argv[13]);
        if (text.size() != 128 || values[8] > 255) return EXIT_FAILURE;
        std::array<std::uint8_t, 64> offsets{};
        for (size_t i = 0; i < offsets.size(); ++i) {
            const auto part = std::string(text.substr(i * 2, 2));
            char* end = nullptr;
            const auto value = std::strtoul(part.c_str(), &end, 16);
            if (*end != '\0') return EXIT_FAILURE;
            offsets[i] = static_cast<std::uint8_t>(value);
        }
        const auto map = mslug2::recomp::parse_stage_map(p1, values[0], p2.size());
        if (!map) return EXIT_FAILURE;
        const mslug2::recomp::StageClip clip{static_cast<std::uint16_t>(values[1]), static_cast<std::uint16_t>(values[2]),
            static_cast<std::uint16_t>(values[3]), static_cast<std::uint16_t>(values[4]),
            static_cast<std::uint16_t>(values[5]), static_cast<std::uint16_t>(values[6])};
        const auto plan = mslug2::recomp::plan_stage_cells(p2, *map, clip, static_cast<std::uint16_t>(values[7]), offsets, static_cast<std::uint8_t>(values[8]));
        if (!plan || plan->empty()) return EXIT_FAILURE;
        for (const auto& item : *plan) {
            const auto attributes = (static_cast<unsigned>(item.cell.palette_slot) << 8) | item.cell.attributes;
            std::cout << std::hex << item.sprite_column << ' ' << item.row_slot << ' ' << item.cell.tile_low << ' ' << attributes << '\n';
            if (std::string_view(argv[1]) == "draw") break;
        }
        return EXIT_SUCCESS;
    }
    if (argc == 10 && std::string_view(argv[1]) == "clip") {
        std::uint16_t v[8]{};
        for (int i = 0; i < 8; ++i) {
            char* end = nullptr;
            const auto value = std::strtoul(argv[i + 2], &end, 16);
            if (*argv[i + 2] == '\0' || *end != '\0' || value > 0xffff) return EXIT_FAILURE;
            v[i] = static_cast<std::uint16_t>(value);
        }
        const auto clip = mslug2::recomp::clip_stage_rect(v[0],v[1],v[2],v[3],v[4],v[5],v[6],v[7]);
        if (!clip) return EXIT_FAILURE;
        std::cout << std::hex << clip->x << ' ' << clip->y << ' ' << clip->width << ' ' << clip->height << ' '
                  << clip->ring_x << ' ' << clip->ring_y << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 8 && std::string_view(argv[1]) == "stagecells") {
        std::ifstream p1_file(argv[2], std::ios::binary), p2_file(argv[3], std::ios::binary);
        if (!p1_file || !p2_file) return EXIT_FAILURE;
        std::vector<std::uint8_t> p1((std::istreambuf_iterator<char>(p1_file)), std::istreambuf_iterator<char>());
        std::vector<std::uint8_t> p2((std::istreambuf_iterator<char>(p2_file)), std::istreambuf_iterator<char>());
        size_t values[4]{};
        for (int i = 0; i < 4; ++i) {
            char* end = nullptr;
            const auto value = std::strtoull(argv[i + 4], &end, 16);
            if (*argv[i + 4] == '\0' || *end != '\0') return EXIT_FAILURE;
            values[i] = static_cast<size_t>(value);
        }
        const auto map = mslug2::recomp::parse_stage_map(p1, values[0], p2.size());
        if (!map || values[3] > map->rows) return EXIT_FAILURE;
        for (size_t i = 0; i < values[3]; ++i) {
            const auto cell = mslug2::recomp::read_stage_cell(p2, *map, values[1], values[2] + i);
            if (!cell) return EXIT_FAILURE;
            std::cout << std::hex << cell->tile_low << ' ' << static_cast<unsigned>(cell->palette_slot) << ' '
                      << static_cast<unsigned>(cell->attributes) << ' ' << cell->tile_index << '\n';
        }
        return EXIT_SUCCESS;
    }
    if ((argc == 5 && std::string_view(argv[1]) == "stage") ||
        (argc == 4 && std::string_view(argv[1]) == "palettes")) {
        std::ifstream file(argv[2], std::ios::binary);
        if (!file) return EXIT_FAILURE;
        std::vector<std::uint8_t> data((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
        char* end = nullptr;
        const auto offset = std::strtoull(argv[3], &end, 16);
        if (*argv[3] == '\0' || *end != '\0') return EXIT_FAILURE;
        if (argc == 5) {
            const auto size = std::strtoull(argv[4], &end, 16);
            if (*argv[4] == '\0' || *end != '\0') return EXIT_FAILURE;
            const auto result = mslug2::recomp::parse_stage_map(data, static_cast<size_t>(offset), static_cast<size_t>(size));
            if (!result) return EXIT_FAILURE;
            std::cout << std::hex << result->rom_address << ' ' << result->auxiliary_address << ' '
                      << result->columns << ' ' << result->rows << ' ' << result->p2_offset << '\n';
        } else {
            const auto result = mslug2::recomp::parse_stage_palettes(data, static_cast<size_t>(offset));
            if (!result) return EXIT_FAILURE;
            for (const auto& entry : *result) std::cout << std::hex << entry.slot << ' ' << entry.palette << ' ' << entry.extra << '\n';
        }
        return EXIT_SUCCESS;
    }
    if (argc == 10 && std::string_view(argv[1]) == "init") {
        mslug2::recomp::CartridgeRam ram{};
        const size_t offsets[] = {0x008A, 0x008B, 0x008C, 0x008D, 0x1092, 0x1093, 0x1094, 0x1095};
        for (int i = 0; i < 8; ++i) {
            char* end = nullptr;
            const auto value = std::strtoul(argv[i + 2], &end, 16);
            if (*argv[i + 2] == '\0' || *end != '\0' || value > 255) return EXIT_FAILURE;
            ram.bytes[offsets[i]] = static_cast<std::uint8_t>(value);
        }
        mslug2::recomp::initialize_frame_scheduler(ram);
        for (auto offset : offsets) std::cout << std::hex << static_cast<unsigned>(ram.bytes[offset]) << ' ';
        std::cout << '\n';
        return EXIT_SUCCESS;
    }
    if ((argc == 13 && std::string_view(argv[1]) == "player") ||
        (argc == 8 && std::string_view(argv[1]) == "commit")) {
        unsigned values[11]{};
        const int count = argc - 2;
        for (int i = 0; i < count; ++i) {
            char* end = nullptr;
            const auto value = std::strtoul(argv[i + 2], &end, 16);
            if (*argv[i + 2] == '\0' || *end != '\0' || value > 255) return EXIT_FAILURE;
            values[i] = static_cast<unsigned>(value);
        }
        mslug2::recomp::CartridgeRam ram{};
        auto& b = ram.bytes;
        if (count == 11) {
            b[0xFDAF] = static_cast<std::uint8_t>(values[0]);
            b[0xFDB4] = static_cast<std::uint8_t>(values[1]);
            for (int i = 0; i < 4; ++i) b[0xFDB6 + i] = static_cast<std::uint8_t>(values[2 + i]);
            b[0xF003] = static_cast<std::uint8_t>(values[6]);
            b[0xF004] = static_cast<std::uint8_t>(values[7]);
            b[0xFD82] = static_cast<std::uint8_t>(values[8]);
            b[4] = static_cast<std::uint8_t>(values[9]);
            b[5] = static_cast<std::uint8_t>(values[10]);
            if (!mslug2::recomp::player_start_entry(ram)) return EXIT_FAILURE;
            std::cout << std::hex << static_cast<unsigned>(b[0xFDAF]) << ' ' << static_cast<unsigned>(b[0xFDB4]) << ' '
                      << static_cast<unsigned>(b[0xF004]) << ' ' << static_cast<unsigned>(b[4]) << ' ' << static_cast<unsigned>(b[5]) << '\n';
        } else {
            b[0xF004] = static_cast<std::uint8_t>(values[0]);
            b[0xFDAF] = static_cast<std::uint8_t>(values[1]);
            for (int i = 0; i < 4; ++i) b[0xFDB6 + i] = static_cast<std::uint8_t>(values[2 + i]);
            mslug2::recomp::commit_pending_players(ram);
            std::cout << std::hex << static_cast<unsigned>(b[0xF004]);
            for (int i = 0; i < 4; ++i) std::cout << ' ' << static_cast<unsigned>(b[0xFDB6 + i]);
            std::cout << ' ' << static_cast<unsigned>(b[0x0088]) << '\n';
        }
        return EXIT_SUCCESS;
    }
    if (argc == 12 && std::string_view(argv[1]) == "request") {
        unsigned values[9]{};
        for (int i = 0; i < 9; ++i) {
            char* end = nullptr;
            const auto value = std::strtoul(argv[i + 2], &end, 16);
            if (*argv[i + 2] == '\0' || *end != '\0' || value > (i == 0 || i >= 7 ? 65535 : 255)) return EXIT_FAILURE;
            values[i] = static_cast<unsigned>(value);
        }
        const std::string_view slots(argv[11]);
        if (slots.size() != 64) return EXIT_FAILURE;
        mslug2::recomp::CartridgeRam ram{};
        ram.bytes[0x0088] = static_cast<std::uint8_t>(values[1]);
        ram.bytes[0xFD82] = static_cast<std::uint8_t>(values[2]);
        ram.bytes[0xFD8D] = static_cast<std::uint8_t>(values[3]);
        ram.bytes[0x5AFF] = static_cast<std::uint8_t>(values[5]);
        ram.bytes[0x5AFC] = static_cast<std::uint8_t>(values[6]);
        ram.bytes[0x5AF8] = static_cast<std::uint8_t>(values[7] >> 8);
        ram.bytes[0x5AF9] = static_cast<std::uint8_t>(values[7]);
        ram.bytes[0x5AFA] = static_cast<std::uint8_t>(values[8] >> 8);
        ram.bytes[0x5AFB] = static_cast<std::uint8_t>(values[8]);
        for (size_t i = 0; i < 32; ++i) {
            const auto part = std::string(slots.substr(i * 2, 2));
            char* end = nullptr;
            const auto value = std::strtoul(part.c_str(), &end, 16);
            if (*end != '\0') return EXIT_FAILURE;
            ram.bytes[0x5AD8 + i] = static_cast<std::uint8_t>(value);
        }
        if (mslug2::recomp::request_sound(ram, static_cast<std::uint16_t>(values[0]), static_cast<std::uint8_t>(values[4])) != mslug2::recomp::SoundRequestResult::processed) return EXIT_FAILURE;
        const auto next = (static_cast<unsigned>(ram.bytes[0x5AFA]) << 8) | ram.bytes[0x5AFB];
        std::cout << std::hex << next << ' ' << static_cast<unsigned>(ram.bytes[0x5AFC]) << ' ';
        static constexpr char digits[] = "0123456789abcdef";
        for (size_t i = 0; i < 32; ++i) {
            const auto v = ram.bytes[0x5AD8 + i];
            std::cout << digits[v >> 4] << digits[v & 15];
        }
        std::cout << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 7 && std::string_view(argv[1]) == "enqueue") {
        unsigned values[5]{};
        for (int i = 0; i < 5; ++i) {
            char* end = nullptr;
            const auto value = std::strtoul(argv[i + 2], &end, 16);
            if (*argv[i + 2] == '\0' || *end != '\0' || value > (i == 2 || i == 3 ? 65535 : 255)) return EXIT_FAILURE;
            values[i] = static_cast<unsigned>(value);
        }
        if (values[3] >= 32) return EXIT_FAILURE;
        mslug2::recomp::CartridgeRam ram{};
        ram.bytes[0x5AFC] = static_cast<std::uint8_t>(values[1]);
        ram.bytes[0x5AF8] = static_cast<std::uint8_t>(values[2] >> 8);
        ram.bytes[0x5AF9] = static_cast<std::uint8_t>(values[2]);
        ram.bytes[0x5AFA] = static_cast<std::uint8_t>(values[3] >> 8);
        ram.bytes[0x5AFB] = static_cast<std::uint8_t>(values[3]);
        ram.bytes[0x5AD8 + values[3]] = static_cast<std::uint8_t>(values[4]);
        const auto result = mslug2::recomp::enqueue_sound(ram, static_cast<std::uint8_t>(values[0]));
        if (result != mslug2::recomp::QueueResult::queued && result != mslug2::recomp::QueueResult::full) return EXIT_FAILURE;
        const auto next = (static_cast<unsigned>(ram.bytes[0x5AFA]) << 8) | ram.bytes[0x5AFB];
        std::cout << std::hex << static_cast<unsigned>(ram.bytes[0x5AD8 + values[3]]) << ' '
                  << next << ' ' << static_cast<unsigned>(ram.bytes[0x5AFC]) << '\n';
        return EXIT_SUCCESS;
    }
    if (argc == 7 && std::string_view(argv[1]) == "dispatch") {
        unsigned values[5]{};
        for (int i = 0; i < 5; ++i) {
            char* end = nullptr;
            const auto value = std::strtoul(argv[i + 2], &end, 16);
            if (*argv[i + 2] == '\0' || *end != '\0' || value > (i == 2 || i == 3 ? 65535 : 255)) return EXIT_FAILURE;
            values[i] = static_cast<unsigned>(value);
        }
        mslug2::recomp::CartridgeRam ram{};
        ram.bytes[0xF002] = static_cast<std::uint8_t>(values[1]);
        ram.bytes[0x5AF8] = static_cast<std::uint8_t>(values[2] >> 8);
        ram.bytes[0x5AF9] = static_cast<std::uint8_t>(values[2]);
        ram.bytes[0x5AFA] = static_cast<std::uint8_t>(values[3] >> 8);
        ram.bytes[0x5AFB] = static_cast<std::uint8_t>(values[3]);
        if (values[2] < 32) ram.bytes[0x5AD8 + values[2]] = static_cast<std::uint8_t>(values[4]);
        const auto result = mslug2::recomp::dispatch_sound(ram, static_cast<std::uint8_t>(values[0]));
        if (!result.valid || !result.command) return EXIT_FAILURE;
        std::cout << std::hex << static_cast<unsigned>(*result.command) << ' '
                  << static_cast<unsigned>(ram.bytes[0xF002]) << ' '
                  << static_cast<unsigned>(ram.bytes[0x5AFD]) << '\n';
        return EXIT_SUCCESS;
    }
    if (argc != 2) return EXIT_FAILURE;
    char* end = nullptr;
    const auto value = std::strtoul(argv[1], &end, 16);
    if (*argv[1] == '\0' || *end != '\0' || value > 255) return EXIT_FAILURE;
    mslug2::recomp::CartridgeRam ram{};
    ram.bytes[0xF002] = static_cast<std::uint8_t>(value);
    mslug2::recomp::coin_sound_entry(ram);
    std::cout << std::hex << static_cast<unsigned>(ram.bytes[0xF002]) << '\n';
    return EXIT_SUCCESS;
}
