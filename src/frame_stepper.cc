#include <Geode/Geode.hpp>

#include <Geode/modify/PlayLayer.hpp>

#include "common.hh"

namespace uv::hacks::frame_stepper {
    bool on = false;
    int step_for = 0;
}

class $modify(PlayLayer) {
    void playEndAnimationToPos(cocos2d::CCPoint p1) {
        PlayLayer::playEndAnimationToPos(p1);
        uv::hacks::frame_stepper::on = false;
        uv::hacks::frame_stepper::step_for = 0;
    }
};
