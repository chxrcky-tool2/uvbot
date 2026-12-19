#include <Geode/Geode.hpp>

#include <Geode/modify/PlayerObject.hpp>
#include <Geode/modify/CheckpointObject.hpp>
#include <Geode/modify/PlayLayer.hpp>

#include "common.hh"

namespace uv::practice_fix {
    namespace {
        template <class P, class D>
        void save_fields(P *po, D &data) {
            #define UV_CP_SAVE(name) if constexpr (requires { po->name; }) { if constexpr (restorable_v<decltype(po->name)>) data.name = po->name; }
            UV_CP_FIELDS(UV_CP_SAVE)
            #undef UV_CP_SAVE
        }

        template <class P, class D>
        void load_fields(P *po, D const &data) {
            #define UV_CP_LOAD(name) if constexpr (requires { po->name; }) { if constexpr (restorable_v<decltype(po->name)>) po->name = data.name; }
            UV_CP_FIELDS(UV_CP_LOAD)
            #undef UV_CP_LOAD
        }

        template <class P>
        std::vector<std::string> missing_fields() {
            std::vector<std::string> missing;
            #define UV_CP_MISSING(name) if constexpr (!requires(P *p) { p->name; }) missing.push_back(#name);
            UV_CP_FIELDS(UV_CP_MISSING)
            #undef UV_CP_MISSING
            return missing;
        }

        PlayerObject *rotation_targets[2] = { nullptr, nullptr };
    }

    void log_missing_fields(void) {
        std::vector<std::string> missing = missing_fields<PlayerObject>();
        if (missing.empty()) return;
        geode::log::warn("Practice fix skips {} PlayerObject fields that do not exist in this GD version: {}", missing.size(), fmt::join(missing, ", "));
    }

    checkpoint_data from_playerobject(PlayerObject *po) {
        checkpoint_data data;
        data.rotation = po->getRotation();
        save_fields(po, data);
        return data;
    }

    void restore_playerobject(PlayerObject *po, checkpoint_data const &data) {
        po->setRotation(data.rotation);
        load_fields(po, data);
    }

    void expect_rotation(PlayerObject *po) {
        if (!po) return;
        for (PlayerObject *&target : rotation_targets) {
            if (target == po) return;
        }
        for (PlayerObject *&target : rotation_targets) {
            if (!target) {
                target = po;
                return;
            }
        }
    }

    bool take_rotation_override(PlayerObject *po) {
        for (PlayerObject *&target : rotation_targets) {
            if (target == po) {
                target = nullptr;
                return true;
            }
        }
        return false;
    }
}

class $modify(PlayerObject) {
    void updateRotation(float p0) {
        float old_rotation = this->getRotation();

        PlayerObject::updateRotation(p0);

        if (uv::practice_fix::take_rotation_override(this)) this->setRotation(old_rotation);
    }
};

class $modify(HookedCheckpointObject, CheckpointObject) {
    struct Fields {
        uv::practice_fix::checkpoint_data p1, p2;
        bool has_p2 = false;
    };
};

class $modify(PlayLayer) {
    CheckpointObject *createCheckpoint(void) {
        CheckpointObject *cp = PlayLayer::createCheckpoint();

        if (cp) {
            HookedCheckpointObject *hooked = static_cast<HookedCheckpointObject*>(cp);
            hooked->m_fields->p1 = uv::practice_fix::from_playerobject(this->m_player1);
            hooked->m_fields->has_p2 = this->m_player2 != nullptr;
            if (this->m_player2) hooked->m_fields->p2 = uv::practice_fix::from_playerobject(this->m_player2);
        }

        return cp;
    }

    void loadFromCheckpoint(CheckpointObject *cp) {
        PlayLayer::loadFromCheckpoint(cp);

        if (!cp || !uv::hacks::cache::practice_fix) return;

        HookedCheckpointObject *hooked = static_cast<HookedCheckpointObject*>(cp);
        uv::practice_fix::restore_playerobject(this->m_player1, hooked->m_fields->p1);
        uv::practice_fix::expect_rotation(this->m_player1);
        if (this->m_player2 && hooked->m_fields->has_p2) {
            uv::practice_fix::restore_playerobject(this->m_player2, hooked->m_fields->p2);
            uv::practice_fix::expect_rotation(this->m_player2);
        }
    }
};
