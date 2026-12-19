#include "common.hh"

namespace uv::bot::foreign {
    struct RE_physic {
        unsigned int frame;
        float x;
        float y;
        float rot;
        double y_velocity;
        bool player_1;
    };

    struct RE_input {
        unsigned int frame;
        bool hold;
        int button;
        bool player_1;
    };

    std::vector<std::string> supported_exts = {
        ".re3",
        ".slc",
    };

    namespace {
        template <class T>
        bool read_into(std::ifstream &f, T *value) {
            f.read(reinterpret_cast<char*>(value), sizeof(T));
            return static_cast<bool>(f);
        }

        unsigned char make_flags(int button, bool player_1, bool hold) {
            int index = std::clamp(button - 1, 0, 2) + (player_1 ? 0 : 3);
            return static_cast<unsigned char>((index << 1) | (hold ? 1 : 0));
        }

        void finish(void) {
            std::stable_sort(uv::bot::input_actions.begin(), uv::bot::input_actions.end(), [](uv::bot::input_action const &a, uv::bot::input_action const &b) { return a.frame < b.frame; });
            std::stable_sort(uv::bot::physic_player_1_actions.begin(), uv::bot::physic_player_1_actions.end(), [](uv::bot::physic_action const &a, uv::bot::physic_action const &b) { return a.frame < b.frame; });
            std::stable_sort(uv::bot::physic_player_2_actions.begin(), uv::bot::physic_player_2_actions.end(), [](uv::bot::physic_action const &a, uv::bot::physic_action const &b) { return a.frame < b.frame; });
            uv::hacks::cache::refresh();
            uv::bot::record_tps = uv::hacks::cache::tps;
        }
    }

    static error load_re3(std::ifstream &f) {
        float tps;
        if (!read_into(f, &tps)) return error::unsupported;

        uv::hacks::set<float>("tps", std::max(240.0f, tps));

        unsigned int p1_size, p2_size, p1_input_size, p2_input_size;
        if (!read_into(f, &p1_size) || !read_into(f, &p2_size) || !read_into(f, &p1_input_size) || !read_into(f, &p2_input_size)) return error::unsupported;

        for (unsigned int i = 0; i < p1_size + p2_size; i++) {
            RE_physic src_act;
            if (!read_into(f, &src_act)) return error::unsupported;

            uv::bot::physic_action act;
            act.frame = src_act.frame;
            act.x = src_act.x;
            act.y = src_act.y;
            act.rotation = src_act.rot;
            act.y_velocity = src_act.y_velocity;

            if (i < p1_size) uv::bot::physic_player_1_actions.push_back(act);
            else uv::bot::physic_player_2_actions.push_back(act);
        }

        for (unsigned int i = 0; i < p1_input_size + p2_input_size; i++) {
            RE_input src_act;
            if (!read_into(f, &src_act)) return error::unsupported;

            uv::bot::input_action act;
            act.frame = src_act.frame;
            act.flags = make_flags(src_act.button, src_act.player_1, src_act.hold);

            uv::bot::input_actions.push_back(act);
        }

        return error::none;
    }

    static error load_slc_v1(std::ifstream &f) {
        double tps;
        if (!read_into(f, &tps)) return error::unsupported;
        uv::hacks::set<float>("tps", std::max(240.0f, static_cast<float>(tps)));

        std::uint32_t action_count;
        if (!read_into(f, &action_count)) return error::unsupported;

        for (std::uint32_t i = 0; i < action_count; i++) {
            std::uint32_t action;
            if (!read_into(f, &action)) return error::unsupported;

            uv::bot::input_action act;
            act.frame = action >> 4;
            bool p2 = (action & 0b1000) != 0;
            int button = static_cast<int>((action & 0b110) >> 1);
            bool hold = (action & 0b0001) != 0;
            act.flags = make_flags(button, !p2, hold);

            uv::bot::input_actions.push_back(act);
        }

        return error::none;
    }

    static error load_slc(std::ifstream &f) {
        char magic[4] = {};
        f.read(magic, 4);
        f.clear();
        f.seekg(0);
        if (std::memcmp(magic, "SLC3", 4) == 0) return error::unsupported_slc_v3;
        if (std::memcmp(magic, "SILL", 4) == 0) return error::unsupported_slc_v2;
        return load_slc_v1(f);
    }

    error load(std::string name) {
        uv::bot::clear();
        std::ifstream f(uv::macro_dir() / name, std::ios::binary);
        if (!f) return error::unsupported;

        error result = error::unsupported;
        if (name.ends_with(".re3")) result = load_re3(f);
        else if (name.ends_with(".slc")) result = load_slc(f);

        if (result != error::none) {
            uv::bot::clear();
            return result;
        }

        finish();
        return result;
    }
}
