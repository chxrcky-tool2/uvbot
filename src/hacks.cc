#include <Geode/Geode.hpp>

#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/GameObject.hpp>
#include <Geode/modify/LevelInfoLayer.hpp>
#include <Geode/modify/CCDirector.hpp>
#include <Geode/modify/CCDrawNode.hpp>
#include <Geode/modify/CCScheduler.hpp>

#include "common.hh"

namespace uv::hacks::cache {
    bool dirty = true;

    bool accuracy_fix = true, practice_fix = true;
    bool speedhack = false, speedhack_classic = false, lock_delta = false;
    bool hitboxes = false, trajectory = false;
    bool noclip = false, noclip_p1 = false, noclip_p2 = false;
    bool layout_mode = false, layout_shake = true, show_triggers = false, copy_hack = false;

    float tps = 240.0f, speedhack_multiplier = 1.0f, hitboxes_thickness = 0.3f;
    int trajectory_length = 100;

    cocos2d::ccColor4F hazards = { 1.0f, 0.0f, 0.0f, 1.0f }, hazards_fill = { 1.0f, 0.0f, 0.0f, 0.2f };
    cocos2d::ccColor4F solids = { 0.0f, 0.0f, 1.0f, 1.0f }, solids_fill = { 0.0f, 0.0f, 1.0f, 0.2f };
    cocos2d::ccColor4F specials = { 0.0f, 1.0f, 0.0f, 1.0f }, specials_fill = { 0.0f, 1.0f, 0.0f, 0.2f };
    cocos2d::ccColor4F player = { 1.0f, 1.0f, 0.0f, 1.0f }, player_fill = { 1.0f, 1.0f, 0.0f, 0.2f };
    cocos2d::ccColor3B lm_bg = { 0, 0, 0 }, lm_ground = { 0, 0, 0 }, lm_line = { 255, 255, 255 }, lm_mg = { 0, 0, 0 }, lm_ee = { 255, 255, 255 };

    namespace {
        cocos2d::ccColor4F color4(std::string const &id, std::array<float, 4> const &fallback) {
            std::vector<float> v = get<std::vector<float>>(id, std::vector<float>(fallback.begin(), fallback.end()));
            if (v.size() < 4) v.assign(fallback.begin(), fallback.end());
            return cocos2d::ccColor4F { v[0], v[1], v[2], v[3] };
        }

        unsigned char to_byte(float value) {
            return static_cast<unsigned char>(std::clamp(value, 0.0f, 1.0f) * 255.0f);
        }

        cocos2d::ccColor3B color3(std::string const &id, std::array<float, 3> const &fallback) {
            std::vector<float> v = get<std::vector<float>>(id, std::vector<float>(fallback.begin(), fallback.end()));
            if (v.size() < 3) v.assign(fallback.begin(), fallback.end());
            return cocos2d::ccColor3B { to_byte(v[0]), to_byte(v[1]), to_byte(v[2]) };
        }
    }

    void refresh(void) {
        dirty = false;

        accuracy_fix = get<bool>("accuracy-fix", true);
        practice_fix = get<bool>("practice-fix", true);
        speedhack = get<bool>("speedhack", false);
        speedhack_classic = get<bool>("speedhack-classic", false);
        lock_delta = get<bool>("lock-delta", false);
        hitboxes = get<bool>("hitboxes", false);
        trajectory = get<bool>("hitboxes-trajectory", false);
        noclip = get<bool>("noclip", false);
        noclip_p1 = get<bool>("noclip-p1", false);
        noclip_p2 = get<bool>("noclip-p2", false);
        layout_mode = get<bool>("layout-mode", false);
        layout_shake = get<bool>("layout-mode-shake", true);
        show_triggers = get<bool>("show-triggers", false);
        copy_hack = get<bool>("copy-hack", false);

        float saved_tps = get<float>("tps", 240.0f);
        tps = saved_tps >= 240.0f ? saved_tps : 240.0f;
        speedhack_multiplier = get<float>("speedhack-multiplier", 1.0f);
        if (!(speedhack_multiplier > 0.0f)) speedhack_multiplier = 1.0f;
        hitboxes_thickness = get<float>("hitboxes-thickness", 0.3f);
        trajectory_length = std::max(1, get<int>("hitboxes-trajectory-length", 100));

        hazards = color4("hitboxes-color-hazards", { 1.0f, 0.0f, 0.0f, 1.0f });
        hazards_fill = color4("hitboxes-color-fill-hazards", { 1.0f, 0.0f, 0.0f, 0.2f });
        solids = color4("hitboxes-color-solids", { 0.0f, 0.0f, 1.0f, 1.0f });
        solids_fill = color4("hitboxes-color-fill-solids", { 0.0f, 0.0f, 1.0f, 0.2f });
        specials = color4("hitboxes-color-specials", { 0.0f, 1.0f, 0.0f, 1.0f });
        specials_fill = color4("hitboxes-color-fill-specials", { 0.0f, 1.0f, 0.0f, 0.2f });
        player = color4("hitboxes-color-player", { 1.0f, 1.0f, 0.0f, 1.0f });
        player_fill = color4("hitboxes-color-fill-player", { 1.0f, 1.0f, 0.0f, 0.2f });

        lm_bg = color3("layout-mode-bg-color", { 0.0f, 0.0f, 0.0f });
        lm_ground = color3("layout-mode-ground-color", { 0.0f, 0.0f, 0.0f });
        lm_line = color3("layout-mode-line-color", { 1.0f, 1.0f, 1.0f });
        lm_mg = color3("layout-mode-mg-color", { 0.0f, 0.0f, 0.0f });
        lm_ee = color3("layout-mode-ee-color", { 1.0f, 1.0f, 1.0f });
    }

    void refresh_if_dirty(void) {
        if (dirty) refresh();
    }
}

namespace {
    bool debug_update = false;
    std::chrono::steady_clock::time_point last_time;
    std::chrono::steady_clock::duration accumulator;
    double left_over = 0.0;

    bool same_color(cocos2d::ccColor4F const &c, float r, float g, float b) {
        return c.r == r && c.g == g && c.b == b;
    }

    void recolor(cocos2d::ccColor4F const &border, cocos2d::ccColor4F const &fill, cocos2d::ccColor4F &out_border, cocos2d::ccColor4F &out_fill) {
        namespace c = uv::hacks::cache;
        if (same_color(border, 1.0f, 0.0f, 0.0f)) {
            out_border = c::hazards;
            out_fill = c::hazards_fill;
        } else if (same_color(border, 0.0f, 0.25f, 1.0f)) {
            out_border = c::solids;
            out_fill = c::solids_fill;
        } else if (same_color(border, 0.0f, 1.0f, 0.0f)) {
            out_border = c::specials;
            out_fill = c::specials_fill;
        } else if (same_color(border, 1.0f, 1.0f, 0.0f)) {
            out_border = c::player;
            out_fill = c::player_fill;
        } else {
            out_border = border;
            out_fill = fill;
        }
    }

    void polygon_from_rect(cocos2d::CCRect const &r, cocos2d::CCPoint out[4]) {
        out[0] = cocos2d::CCPoint(r.getMinX(), r.getMinY());
        out[1] = cocos2d::CCPoint(r.getMaxX(), r.getMinY());
        out[2] = cocos2d::CCPoint(r.getMaxX(), r.getMaxY());
        out[3] = cocos2d::CCPoint(r.getMinX(), r.getMaxY());
    }
}

class $modify(GJBaseGameLayer) {
    void updateDebugDraw(void) {
        debug_update = true;
        GJBaseGameLayer::updateDebugDraw();
        debug_update = false;

        const cocos2d::ccColor4F blank {0.0f, 0.0f, 0.0f, 0.0f};
        const cocos2d::ccColor4F yellow {1.0f, 1.0f, 0.0f, 1.0f};
        const cocos2d::ccColor4F red {1.0f, 0.0f, 0.0f, 1.0f};

        cocos2d::CCPoint polygon[4];

        if (this->m_player1) {
            polygon_from_rect(this->m_player1->getObjectRect(), polygon);
            this->m_debugDrawNode->drawPolygon(polygon, 4, blank, 0, yellow);
        }

        if (this->m_gameState.m_isDualMode && this->m_player2) {
            polygon_from_rect(this->m_player2->getObjectRect(), polygon);
            this->m_debugDrawNode->drawPolygon(polygon, 4, blank, 0, yellow);
        }

        if (this->m_anticheatSpike) {
            polygon_from_rect(this->m_anticheatSpike->getObjectRect(), polygon);
            this->m_debugDrawNode->drawPolygon(polygon, 4, blank, 0, red);
        }
    }

    float getModifiedDelta(float delta) {
        float tps = uv::hacks::cache::tps;
        if (tps <= 240.0f) return GJBaseGameLayer::getModifiedDelta(delta);

        if (this->m_resumeTimer > 0) {
            this->m_resumeTimer--;
            delta = 0.0f;
        }

        float timewarp = std::min(this->m_gameState.m_timeWarp, 1.0f);
        float new_delta = 1.0f / tps;
        double var1 = delta + this->m_extraDelta;
        float var2 = std::round(var1 / (timewarp * new_delta));
        double var3 = var2 * timewarp * new_delta;

        m_extraDelta = var1 - var3;

        return var3;
    }
};

class $modify(PlayLayer) {
    void addObject(GameObject *obj) {
        if (uv::hacks::cache::layout_mode) {
            obj->m_detailUsesHSV = false;
            obj->m_baseUsesHSV = false;
            obj->setOpacity(255);
            obj->setVisible(true);

            switch (obj->m_objectID) {
            case 899:
            case 900:
            case 29:
            case 30:
            case 104:
            case 105:
            case 221:
            case 717:
            case 718:
            case 743:
            case 744:
            case 915:
            case 1006:
            case 1007:
            case 2903:
            case 3029:
            case 3030:
            case 3031:
            case 2999:
            case 3606:
            case 3612:
            case 3010:
            case 3015:
            case 3021:
            case 3009:
            case 3014:
            case 3020:
            case 1818:
            case 1819:
            case 33:
            case 32:
            case 1613:
            case 1612:
            case 3608:
                return;
            }
            if (obj->m_objectID == 1520 && uv::hacks::cache::layout_shake) return;
        }

        PlayLayer::addObject(obj);
    }

    void updateProgressbar(void) {
        PlayLayer::updateProgressbar();

        bool show = uv::hacks::cache::hitboxes;
        if (show && (!this->m_isPracticeMode || !GameManager::get()->getGameVariable("0166"))) PlayLayer::updateDebugDraw();
        if (this->m_debugDrawNode) this->m_debugDrawNode->setVisible(show);
    }

    void updateColor(cocos2d::ccColor3B &color, float fadeTime, int colorID, bool blending, float opacity, cocos2d::ccHSVValue &copyHSV, int colorIDToCopy, bool copyOpacity, EffectGameObject *callerObject, int unk1, int unk2) {
        cocos2d::ccColor3B copy_color = color;
        if (uv::hacks::cache::layout_mode) {
            namespace c = uv::hacks::cache;
            if (colorID == 1000) copy_color = c::lm_bg;
            else if (colorID == 1001) copy_color = c::lm_ground;
            else if (colorID == 1002) copy_color = c::lm_line;
            else if (colorID == 1009) copy_color = c::lm_ground;
            else if (colorID == 1013 || colorID == 1014) copy_color = c::lm_mg;
            else copy_color = c::lm_ee;
            blending = false;
        }

        PlayLayer::updateColor(copy_color, fadeTime, colorID, blending, opacity, copyHSV, colorIDToCopy, copyOpacity, callerObject, unk1, unk2);
    }

    void update(float delta) {
        float tps = uv::hacks::cache::tps;
        if (tps <= 240.0f) {
            left_over = 0.0;
            PlayLayer::update(delta);
            return;
        }

        float target_delta = 1.0f / tps;
        left_over += delta;
        int steps = static_cast<int>(left_over / target_delta);
        if (steps < 1) return;

        auto start = std::chrono::steady_clock::now();
        const std::chrono::duration<double, std::milli> budget(16.666);

        int done = 0;
        for (; done < steps;) {
            PlayLayer::update(target_delta);
            done++;
            if (std::chrono::steady_clock::now() - start > budget) break;
        }

        left_over -= static_cast<double>(target_delta) * done;
        if (left_over > delta) left_over = delta;
        if (left_over < 0.0) left_over = 0.0;
    }
};

class $modify(GameObject) {
    void addGlow(std::string p0) {
        GameObject::addGlow(p0);
        if (uv::hacks::cache::layout_mode && this->m_objectType == GameObjectType::Decoration) this->m_isHide = true;
        if (uv::hacks::cache::show_triggers && this->isTrigger()) this->m_isHide = false;
    }

    void determineSlopeDirection() {
        if (debug_update) return;
        GameObject::determineSlopeDirection();
    }
};

class $modify(cocos2d::CCScheduler) {
    void update(float dt) {
        uv::hacks::cache::refresh_if_dirty();

        if (uv::hacks::cache::lock_delta) dt = static_cast<float>(cocos2d::CCDirector::get()->getAnimationInterval());
        if (uv::hacks::cache::speedhack && !uv::hacks::cache::speedhack_classic) dt *= uv::hacks::cache::speedhack_multiplier;

        CCScheduler::update(dt);
    }
};

class $modify(LevelInfoLayer) {
    bool init(GJGameLevel *level, bool challenge) {
        if (uv::hacks::cache::copy_hack) level->m_password = 1;

        return LevelInfoLayer::init(level, challenge);
    }
};

class $modify(cocos2d::CCDirector) {
    bool init(void) {
        if (!cocos2d::CCDirector::init()) return false;
        last_time = std::chrono::steady_clock::now();
        return true;
    }

    void drawScene(void) {
        if (uv::hacks::cache::speedhack && uv::hacks::cache::speedhack_classic) {
            auto now = std::chrono::steady_clock::now();
            accumulator += now - last_time;
            last_time = now;

            double frame_length = this->getAnimationInterval() * (1.0 / uv::hacks::cache::speedhack_multiplier);

            if (std::chrono::duration<double>(accumulator).count() < frame_length) return;
            accumulator = std::chrono::steady_clock::duration::zero();
        }

        cocos2d::CCDirector::drawScene();
    }
};

class $modify(cocos2d::CCDrawNode) {
    bool drawPolygon(cocos2d::CCPoint *vertex, unsigned int count, const cocos2d::ccColor4F &fillColor, float thickness, const cocos2d::ccColor4F &borderColor) {
        if (!uv::hacks::cache::hitboxes) return cocos2d::CCDrawNode::drawPolygon(vertex, count, fillColor, thickness, borderColor);

        thickness = uv::hacks::cache::hitboxes_thickness;

        cocos2d::ccColor4F copy_color, copy_fill_color;
        recolor(borderColor, fillColor, copy_color, copy_fill_color);

        return cocos2d::CCDrawNode::drawPolygon(vertex, count, copy_fill_color, thickness, copy_color);
    }

    bool drawCircle(const cocos2d::CCPoint &position, float radius, const cocos2d::ccColor4F &color, float thickness, const cocos2d::ccColor4F &borderColor, unsigned int segments) {
        if (!uv::hacks::cache::hitboxes) return cocos2d::CCDrawNode::drawCircle(position, radius, color, thickness, borderColor, segments);

        thickness = uv::hacks::cache::hitboxes_thickness;
        this->m_bUseArea = false;

        cocos2d::ccColor4F copy_color, copy_fill_color;
        recolor(borderColor, color, copy_color, copy_fill_color);

        return cocos2d::CCDrawNode::drawCircle(position, radius, copy_fill_color, thickness, copy_color, segments);
    }
};
