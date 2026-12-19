#include <Geode/Geode.hpp>

#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>

#include "common.hh"

namespace uv::bot {
    std::vector<input_action> input_actions;
    std::vector<physic_action> physic_player_1_actions;
    std::vector<physic_action> physic_player_2_actions;

    float record_tps = 0.0f;

    state current_state = state::none;

    namespace {
        constexpr unsigned char macro_version = 2;
        constexpr frame_t no_frame = static_cast<frame_t>(-1);

        bool permit_press = false;
        bool needs_seek = true;
        bool holding[6] = {};

        std::size_t input_cursor = 0;
        std::size_t physic_cursor_1 = 0;
        std::size_t physic_cursor_2 = 0;
        frame_t last_physics_frame = no_frame;

        template <class V>
        std::size_t first_at_or_after(V const &actions, frame_t frame) {
            auto it = std::lower_bound(actions.begin(), actions.end(), frame, [](auto const &a, frame_t f) {
                return a.frame < f;
            });
            return static_cast<std::size_t>(it - actions.begin());
        }

        void rebuild_holding_from_inputs(std::size_t until) {
            for (bool &h : holding) h = false;
            bool found[6] = {};
            int remaining = 6;
            for (std::size_t i = until; i > 0 && remaining > 0; i--) {
                input_action const &a = input_actions[i - 1];
                int slot = (a.flags & 0x7F) >> 1;
                if (slot < 0 || slot > 5 || found[slot]) continue;
                found[slot] = true;
                holding[slot] = (a.flags & 1) != 0;
                remaining--;
            }
        }

        template <class P>
        bool holding_of(P *player, int button, bool fallback) {
            if (!player) return fallback;
            if constexpr (requires { static_cast<bool>(player->m_holdingButtons[button]); }) {
                return static_cast<bool>(player->m_holdingButtons[button]);
            } else {
                return fallback;
            }
        }

        bool player_is_holding(GJBaseGameLayer *self, int slot) {
            PlayerObject *player = slot < 3 ? self->m_player1 : self->m_player2;
            return holding_of(player, slot % 3 + 1, holding[slot]);
        }

        void apply_input(GJBaseGameLayer *self, unsigned char flags) {
            int slot = (flags & 0x7F) >> 1;
            if (slot < 0 || slot > 5) return;
            bool down = (flags & 1) != 0;
            permit_press = true;
            self->handleButton(down, slot % 3 + 1, slot < 3);
            permit_press = false;
            holding[slot] = down;
        }

        void seek(GJBaseGameLayer *self, frame_t frame) {
            input_cursor = first_at_or_after(input_actions, frame);
            physic_cursor_1 = first_at_or_after(physic_player_1_actions, frame);
            physic_cursor_2 = first_at_or_after(physic_player_2_actions, frame);
            last_physics_frame = no_frame;

            bool desired[6] = {};
            bool found[6] = {};
            int remaining = 6;
            for (std::size_t i = input_cursor; i > 0 && remaining > 0; i--) {
                input_action const &a = input_actions[i - 1];
                int slot = (a.flags & 0x7F) >> 1;
                if (slot < 0 || slot > 5 || found[slot]) continue;
                found[slot] = true;
                desired[slot] = (a.flags & 1) != 0;
                remaining--;
            }

            for (int slot = 0; slot < 6; slot++) {
                bool actual = player_is_holding(self, slot);
                if (desired[slot] == actual) {
                    holding[slot] = desired[slot];
                    continue;
                }
                apply_input(self, static_cast<unsigned char>((slot << 1) | (desired[slot] ? 1 : 0)));
            }
        }

        void apply_physics(PlayerObject *player, physic_action const &action) {
            if (!player) return;
            player->m_position.x = action.x;
            player->m_position.y = action.y;
            player->setRotation(action.rotation);
            player->m_yVelocity = action.y_velocity;
        }

        void record_physics(std::vector<physic_action> &actions, PlayerObject *player, frame_t frame) {
            if (!player) return;
            if (!actions.empty() && actions.back().frame >= frame) return;
            actions.push_back(physic_action {
                frame,
                static_cast<float>(player->m_position.x),
                static_cast<float>(player->m_position.y),
                player->getRotation(),
                static_cast<double>(player->m_yVelocity),
            });
        }

        void play_physics(std::vector<physic_action> const &actions, std::size_t &cursor, PlayerObject *player, frame_t frame) {
            while (cursor < actions.size() && actions[cursor].frame < frame) cursor++;
            if (cursor >= actions.size()) return;
            if (actions[cursor].frame != frame) return;
            apply_physics(player, actions[cursor]);
        }

        template <class T>
        void write_value(std::ofstream &file, T const &value) {
            file.write(reinterpret_cast<const char*>(&value), sizeof(T));
        }

        template <class T>
        bool read_value(std::ifstream &file, T &value) {
            file.read(reinterpret_cast<char*>(&value), sizeof(T));
            return static_cast<bool>(file);
        }

        void write_physics(std::ofstream &file, std::vector<physic_action> const &actions) {
            for (auto const &i : actions) {
                write_value(file, i.frame);
                write_value(file, i.x);
                write_value(file, i.y);
                write_value(file, i.rotation);
                write_value(file, i.y_velocity);
            }
        }

        bool read_physics(std::ifstream &file, std::vector<physic_action> &actions, int amount) {
            for (int i = 0; i < amount; i++) {
                physic_action action;
                if (!read_value(file, action.frame)) return false;
                if (!read_value(file, action.x)) return false;
                if (!read_value(file, action.y)) return false;
                if (!read_value(file, action.rotation)) return false;
                if (!read_value(file, action.y_velocity)) return false;
                actions.push_back(action);
            }
            return true;
        }
    }

    frame_t get_frame(void) {
        PlayLayer *pl = PlayLayer::get();
        return pl ? static_cast<frame_t>(pl->m_gameState.m_currentProgress) : 0;
    }

    void state_changed(void) {
        input_cursor = 0;
        physic_cursor_1 = 0;
        physic_cursor_2 = 0;
        last_physics_frame = no_frame;
        needs_seek = true;
        for (bool &h : holding) h = false;
    }

    void reset(void) {
        last_physics_frame = no_frame;
        if (current_state == state::recording) {
            frame_t frame = get_frame();
            std::erase_if(input_actions, [frame](input_action const &action) { return action.frame >= frame; });
            std::erase_if(physic_player_1_actions, [frame](physic_action const &action) { return action.frame >= frame; });
            std::erase_if(physic_player_2_actions, [frame](physic_action const &action) { return action.frame >= frame; });
            rebuild_holding_from_inputs(input_actions.size());
        } else if (current_state == state::playing) {
            needs_seek = true;
        }
    }

    bool button(bool held, int button, bool player_1) {
        if (current_state == state::recording) {
            int slot = (player_1 ? 0 : 3) + (button - 1);
            if (slot < 0 || slot > 5) return true;
            if (holding[slot] == held) return true;
            holding[slot] = held;

            input_actions.push_back(input_action {
                get_frame(),
                static_cast<unsigned char>((held ? 1 : 0) | (slot << 1)),
            });
            return true;
        }
        if (current_state == state::playing) return permit_press;
        return true;
    }

    void update_input(GJBaseGameLayer *self) {
        if (current_state != state::playing) return;

        frame_t frame = get_frame();

        if (needs_seek) {
            needs_seek = false;
            seek(self, frame);
        }

        while (input_cursor < input_actions.size() && input_actions[input_cursor].frame <= frame) {
            apply_input(self, input_actions[input_cursor].flags);
            input_cursor++;
        }
    }

    void update_physics(GJBaseGameLayer *self) {
        if (current_state == state::none) return;

        frame_t frame = get_frame();
        if (frame == last_physics_frame) return;
        last_physics_frame = frame;

        if (current_state == state::recording) {
            record_physics(physic_player_1_actions, self->m_player1, frame);
            if (self->m_gameState.m_isDualMode) record_physics(physic_player_2_actions, self->m_player2, frame);
        } else if (current_state == state::playing) {
            play_physics(physic_player_1_actions, physic_cursor_1, self->m_player1, frame);
            if (self->m_gameState.m_isDualMode) play_physics(physic_player_2_actions, physic_cursor_2, self->m_player2, frame);
        }
    }

    void clear(void) {
        input_actions.clear();
        physic_player_1_actions.clear();
        physic_player_2_actions.clear();
        state_changed();
    }

    bool save(std::string name) {
        std::ofstream file(uv::macro_dir() / (name + ".uv"), std::ios::binary);
        if (!file) {
            geode::log::warn("Error saving macro file: Couldn't open the file for writing");
            return false;
        }

        file.write("UVBOT", 5);
        write_value(file, macro_version);

        int input_action_amount = static_cast<int>(input_actions.size());
        int physic_player_1_action_amount = static_cast<int>(physic_player_1_actions.size());
        int physic_player_2_action_amount = static_cast<int>(physic_player_2_actions.size());

        write_value(file, record_tps);

        write_value(file, input_action_amount);
        write_value(file, physic_player_1_action_amount);
        write_value(file, physic_player_2_action_amount);

        for (auto const &i : input_actions) {
            write_value(file, i.frame);
            write_value(file, i.flags);
        }

        write_physics(file, physic_player_1_actions);
        write_physics(file, physic_player_2_actions);

        file.write("TOBVU", 5);
        file.flush();
        return static_cast<bool>(file);
    }

    bool load(std::string name) {
        clear();

        std::ifstream file(uv::macro_dir() / (name + ".uv"), std::ios::binary);
        if (!file) {
            geode::log::warn("Error loading macro file: Couldn't open the file");
            return false;
        }

        char magic[5] = {};
        file.read(magic, 5);
        if (!file || std::memcmp(magic, "UVBOT", 5) != 0) {
            geode::log::warn("Error loading macro file: Invalid starting magic sequence");
            return false;
        }

        unsigned char version = 0;
        if (!read_value(file, version) || (version != macro_version && version != 1)) {
            geode::log::warn("Error loading macro file: Version mismatch");
            return false;
        }

        float tps = 240.0f;
        if (version != 1 && !read_value(file, tps)) {
            geode::log::warn("Error loading macro file: Unexpected end of file");
            return false;
        }
        if (!(tps >= 240.0f)) tps = 240.0f;

        int input_action_amount = 0;
        int physic_player_1_action_amount = 0;
        int physic_player_2_action_amount = 0;

        if (!read_value(file, input_action_amount) || !read_value(file, physic_player_1_action_amount) || !read_value(file, physic_player_2_action_amount)) {
            geode::log::warn("Error loading macro file: Unexpected end of file");
            return false;
        }

        if (input_action_amount < 0 || physic_player_1_action_amount < 0 || physic_player_2_action_amount < 0) {
            geode::log::warn("Error loading macro file: Corrupted action counts");
            return false;
        }

        bool ok = true;

        for (int i = 0; i < input_action_amount && ok; i++) {
            input_action action;
            ok = read_value(file, action.frame) && read_value(file, action.flags);
            if (ok) input_actions.push_back(action);
        }

        if (ok) ok = read_physics(file, physic_player_1_actions, physic_player_1_action_amount);
        if (ok) ok = read_physics(file, physic_player_2_actions, physic_player_2_action_amount);

        char end_magic[5] = {};
        if (ok) {
            file.read(end_magic, 5);
            ok = static_cast<bool>(file) && std::memcmp(end_magic, "TOBVU", 5) == 0;
        }

        if (!ok) {
            clear();
            geode::log::warn("Error loading macro file: Invalid or truncated data");
            return false;
        }

        std::stable_sort(input_actions.begin(), input_actions.end(), [](input_action const &a, input_action const &b) { return a.frame < b.frame; });
        std::stable_sort(physic_player_1_actions.begin(), physic_player_1_actions.end(), [](physic_action const &a, physic_action const &b) { return a.frame < b.frame; });
        std::stable_sort(physic_player_2_actions.begin(), physic_player_2_actions.end(), [](physic_action const &a, physic_action const &b) { return a.frame < b.frame; });

        uv::hacks::set<float>("tps", tps);
        record_tps = tps;
        uv::hacks::cache::refresh();
        return true;
    }
}

class $modify(GJBaseGameLayer) {
    void handleButton(bool down, int button, bool isPlayer1) {
        if (!PlayLayer::get()) {
            GJBaseGameLayer::handleButton(down, button, isPlayer1);
            return;
        }
        if (uv::bot::button(down, button, isPlayer1)) GJBaseGameLayer::handleButton(down, button, isPlayer1);
    }

    void processCommands(float dt, bool isHalfTick, bool isLastTick) {
        GJBaseGameLayer::processCommands(dt, isHalfTick, isLastTick);
        if (!PlayLayer::get()) return;
        if (uv::bot::current_state == uv::bot::state::none) return;
        uv::bot::update_input(this);
        if (uv::hacks::cache::accuracy_fix) uv::bot::update_physics(this);
    }

    void update(float dt) {
        if (!PlayLayer::get()) {
            GJBaseGameLayer::update(dt);
            return;
        }

        if (uv::hacks::frame_stepper::on) {
            if (uv::hacks::frame_stepper::step_for > 0) {
                uv::hacks::frame_stepper::step_for--;
                GJBaseGameLayer::update(1.0f / uv::hacks::cache::tps);
            }
            return;
        }

        GJBaseGameLayer::update(dt);
    }
};

class $modify(PlayLayer) {
    void resetLevel(void) {
        PlayLayer::resetLevel();
        uv::bot::reset();
    }

    void playEndAnimationToPos(cocos2d::CCPoint p1) {
        PlayLayer::playEndAnimationToPos(p1);
        if (uv::bot::current_state == uv::bot::state::recording) uv::bot::current_state = uv::bot::state::none;
    }
};
