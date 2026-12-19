#include <imgui.h>

#include <Geode/Geode.hpp>
#include <Geode/modify/CCTouchDispatcher.hpp>

namespace uv::gui {
    extern bool show;
    extern ImVec2 window_pos, window_size;
}

namespace {
    bool touch_captured = false;
    int touch_id = -1;

    ImVec2 to_imgui(cocos2d::CCTouch *touch) {
        ImGuiIO &io = ImGui::GetIO();
        cocos2d::CCPoint point = touch->getLocationInView();
        cocos2d::CCSize win = cocos2d::CCDirector::get()->getWinSize();
        if (win.width <= 0.0f || win.height <= 0.0f) return ImVec2(point.x, point.y);
        return ImVec2(point.x * io.DisplaySize.x / win.width, point.y * io.DisplaySize.y / win.height);
    }

    bool inside_window(ImVec2 pos) {
        ImVec2 p = uv::gui::window_pos;
        ImVec2 s = uv::gui::window_size;
        return pos.x >= p.x && pos.y >= p.y && pos.x <= p.x + s.x && pos.y <= p.y + s.y;
    }
}

class $modify(UVTouchDispatcher, cocos2d::CCTouchDispatcher) {
    void touches(cocos2d::CCSet *touches, cocos2d::CCEvent *event, unsigned int type) {
        if (!uv::gui::show || !touches || !ImGui::GetCurrentContext()) {
            if (touch_captured) {
                ImGuiIO &io = ImGui::GetIO();
                io.AddMouseButtonEvent(0, false);
                touch_captured = false;
                touch_id = -1;
            }
            cocos2d::CCTouchDispatcher::touches(touches, event, type);
            return;
        }

        ImGuiIO &io = ImGui::GetIO();
        bool swallow = false;

        for (auto it = touches->begin(); it != touches->end(); ++it) {
            auto *touch = static_cast<cocos2d::CCTouch*>(*it);
            if (!touch) continue;

            ImVec2 pos = to_imgui(touch);

            if (type == cocos2d::CCTOUCHBEGAN) {
                if (!touch_captured && inside_window(pos)) {
                    touch_captured = true;
                    touch_id = touch->getID();
                    io.AddMouseSourceEvent(ImGuiMouseSource_TouchScreen);
                    io.AddMousePosEvent(pos.x, pos.y);
                    io.AddMouseButtonEvent(0, true);
                    swallow = true;
                }
            } else if (touch_captured && touch->getID() == touch_id) {
                io.AddMouseSourceEvent(ImGuiMouseSource_TouchScreen);
                io.AddMousePosEvent(pos.x, pos.y);
                swallow = true;

                if (type == cocos2d::CCTOUCHENDED || type == cocos2d::CCTOUCHCANCELLED) {
                    io.AddMouseButtonEvent(0, false);
                    touch_captured = false;
                    touch_id = -1;
                }
            }
        }

        if (swallow) return;
        cocos2d::CCTouchDispatcher::touches(touches, event, type);
    }
};
