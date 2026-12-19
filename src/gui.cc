#include <chrono>
#include <cmath>

#include <imgui.h>
#include <misc/cpp/imgui_stdlib.h>

#include <Geode/Geode.hpp>
#include <Geode/modify/PauseLayer.hpp>

#include "common.hh"

namespace uv::gui {
    bool show = false;
    ImVec2 window_pos(0.0f, 0.0f), window_size(0.0f, 0.0f);
    std::chrono::steady_clock::time_point toggle_time;

    static bool pushed_colors = false, hitboxes_colors_opened = false, lm_colors_opened = false;

    static std::string macro_name;
    static std::string status_text;

    static const std::chrono::steady_clock::duration animation_duration = std::chrono::milliseconds(150);

    void setup(void) {
        ImGuiIO &io = ImGui::GetIO();
        ImGuiStyle &style = ImGui::GetStyle();

        io.Fonts->AddFontFromFileTTF(uv::path_str(uv::to_std_path(geode::Mod::get()->getResourcesDir()) / "OpenSans-Regular.ttf").c_str(), 22.0f);

        style.Alpha = 1.0f;
        style.DisabledAlpha = 0.6f;
        style.WindowPadding = ImVec2(12.0f, 8.0f);
        style.WindowRounding = 8.4f;
        style.WindowBorderSize = 1.0f;
        style.WindowMinSize = ImVec2(100.0f, 100.0f);
        style.WindowTitleAlign = ImVec2(0.5f, 0.5f);
        style.WindowMenuButtonPosition = ImGuiDir_None;
        style.ChildRounding = 3.0f;
        style.ChildBorderSize = 1.0f;
        style.PopupRounding = 3.0f;
        style.PopupBorderSize = 1.0f;
        style.FramePadding = ImVec2(8.0f, 3.0f);
        style.FrameRounding = 3.0f;
        style.FrameBorderSize = 1.0f;
        style.ItemSpacing = ImVec2(8.0f, 4.0f);
        style.ItemInnerSpacing = ImVec2(8.0f, 4.0f);
        style.CellPadding = ImVec2(4.0f, 2.0f);
        style.IndentSpacing = 21.0f;
        style.ColumnsMinSpacing = 6.0f;
        style.ScrollbarSize = 5.6f;
        style.ScrollbarRounding = 18.0f;
        style.SeparatorTextBorderSize = 1.0f;
        style.SeparatorTextAlign = ImVec2(0.5f, 0.5f);
        style.GrabMinSize = 10.0f;
        style.GrabRounding = 3.0f;
        style.TabRounding = 3.0f;
        style.TabBorderSize = 1.0f;
        style.ColorButtonPosition = ImGuiDir_Right;
        style.ButtonTextAlign = ImVec2(0.5f, 0.5f);
        style.SelectableTextAlign = ImVec2(0.0f, 0.0f);
        
        style.Colors[ImGuiCol_Text]                   = ImVec4(1.00f, 1.00f, 1.00f, 1.00f);
        style.Colors[ImGuiCol_TextDisabled]           = ImVec4(0.60f, 0.60f, 0.60f, 1.00f);
        style.Colors[ImGuiCol_WindowBg]               = ImVec4(0.13f, 0.13f, 0.13f, 1.00f);
        style.Colors[ImGuiCol_ChildBg]                = ImVec4(0.13f, 0.13f, 0.13f, 1.00f);
        style.Colors[ImGuiCol_PopupBg]                = ImVec4(0.17f, 0.17f, 0.17f, 1.00f);
        style.Colors[ImGuiCol_Border]                 = ImVec4(0.25f, 0.25f, 0.25f, 1.00f);
        style.Colors[ImGuiCol_BorderShadow]           = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);
        style.Colors[ImGuiCol_FrameBg]                = ImVec4(0.17f, 0.17f, 0.17f, 1.00f);
        style.Colors[ImGuiCol_FrameBgHovered]         = ImVec4(0.22f, 0.22f, 0.22f, 1.00f);
        style.Colors[ImGuiCol_FrameBgActive]          = ImVec4(0.25f, 0.25f, 0.25f, 1.00f);
        style.Colors[ImGuiCol_TitleBg]                = ImVec4(0.13f, 0.13f, 0.13f, 1.00f);
        style.Colors[ImGuiCol_TitleBgActive]          = ImVec4(0.17f, 0.17f, 0.17f, 1.00f);
        style.Colors[ImGuiCol_TitleBgCollapsed]       = ImVec4(0.13f, 0.13f, 0.13f, 1.00f);
        style.Colors[ImGuiCol_MenuBarBg]              = ImVec4(0.17f, 0.17f, 0.17f, 1.00f);
        style.Colors[ImGuiCol_ScrollbarBg]            = ImVec4(0.13f, 0.13f, 0.13f, 1.00f);
        style.Colors[ImGuiCol_ScrollbarGrab]          = ImVec4(0.25f, 0.25f, 0.25f, 1.00f);
        style.Colors[ImGuiCol_ScrollbarGrabHovered]   = ImVec4(0.30f, 0.30f, 0.30f, 1.00f);
        style.Colors[ImGuiCol_ScrollbarGrabActive]    = ImVec4(0.35f, 0.35f, 0.35f, 1.00f);
        style.Colors[ImGuiCol_CheckMark]              = ImVec4(0.47f, 0.47f, 0.47f, 1.00f);
        style.Colors[ImGuiCol_SliderGrab]             = ImVec4(0.55f, 0.55f, 0.55f, 1.00f);
        style.Colors[ImGuiCol_SliderGrabActive]       = ImVec4(0.31f, 0.31f, 0.31f, 1.00f);
        style.Colors[ImGuiCol_Button]                 = ImVec4(0.17f, 0.17f, 0.17f, 1.00f);
        style.Colors[ImGuiCol_ButtonHovered]          = ImVec4(0.22f, 0.22f, 0.22f, 1.00f);
        style.Colors[ImGuiCol_ButtonActive]           = ImVec4(0.25f, 0.25f, 0.25f, 1.00f);
        style.Colors[ImGuiCol_Header]                 = ImVec4(0.22f, 0.22f, 0.22f, 1.00f);
        style.Colors[ImGuiCol_HeaderHovered]          = ImVec4(0.25f, 0.25f, 0.25f, 1.00f);
        style.Colors[ImGuiCol_HeaderActive]           = ImVec4(0.30f, 0.30f, 0.30f, 1.00f);
        style.Colors[ImGuiCol_Separator]              = ImVec4(0.22f, 0.22f, 0.22f, 1.00f);
        style.Colors[ImGuiCol_SeparatorHovered]       = ImVec4(0.25f, 0.25f, 0.25f, 1.00f);
        style.Colors[ImGuiCol_SeparatorActive]        = ImVec4(0.30f, 0.30f, 0.30f, 1.00f);
        style.Colors[ImGuiCol_ResizeGrip]             = ImVec4(0.22f, 0.22f, 0.22f, 0.00f);
        style.Colors[ImGuiCol_ResizeGripHovered]      = ImVec4(0.25f, 0.25f, 0.25f, 0.00f);
        style.Colors[ImGuiCol_ResizeGripActive]       = ImVec4(0.30f, 0.30f, 0.30f, 0.00f);
        style.Colors[ImGuiCol_TabHovered]             = ImVec4(0.22f, 0.22f, 0.22f, 1.00f);
        style.Colors[ImGuiCol_Tab]                    = ImVec4(0.17f, 0.17f, 0.17f, 1.00f);
        style.Colors[ImGuiCol_TabSelected]            = ImVec4(0.25f, 0.25f, 0.25f, 1.00f);
        style.Colors[ImGuiCol_TabSelectedOverline]    = ImVec4(0.26f, 0.59f, 0.98f, 1.00f);
        style.Colors[ImGuiCol_TabDimmed]              = ImVec4(0.17f, 0.17f, 0.17f, 1.00f);
        style.Colors[ImGuiCol_TabDimmedSelected]      = ImVec4(0.22f, 0.22f, 0.22f, 1.00f);
        style.Colors[ImGuiCol_TabDimmedSelectedOverline]  = ImVec4(0.50f, 0.50f, 0.50f, 0.00f);
        style.Colors[ImGuiCol_PlotLines]              = ImVec4(0.00f, 0.47f, 0.84f, 1.00f);
        style.Colors[ImGuiCol_PlotLinesHovered]       = ImVec4(0.00f, 0.33f, 0.60f, 1.00f);
        style.Colors[ImGuiCol_PlotHistogram]          = ImVec4(0.00f, 0.47f, 0.84f, 1.00f);
        style.Colors[ImGuiCol_PlotHistogramHovered]   = ImVec4(0.00f, 0.33f, 0.60f, 1.00f);
        style.Colors[ImGuiCol_TableHeaderBg]          = ImVec4(0.19f, 0.19f, 0.20f, 1.00f);
        style.Colors[ImGuiCol_TableBorderStrong]      = ImVec4(0.31f, 0.31f, 0.35f, 1.00f);
        style.Colors[ImGuiCol_TableBorderLight]       = ImVec4(0.23f, 0.23f, 0.25f, 1.00f);
        style.Colors[ImGuiCol_TableRowBg]             = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);
        style.Colors[ImGuiCol_TableRowBgAlt]          = ImVec4(1.00f, 1.00f, 1.00f, 0.06f);
        style.Colors[ImGuiCol_TextLink]               = ImVec4(0.26f, 0.59f, 0.98f, 1.00f);
        style.Colors[ImGuiCol_TextSelectedBg]         = ImVec4(0.47f, 0.47f, 0.47f, 1.00f);
        style.Colors[ImGuiCol_DragDropTarget]         = ImVec4(1.00f, 1.00f, 0.00f, 0.90f);
        style.Colors[ImGuiCol_NavCursor]              = ImVec4(0.26f, 0.59f, 0.98f, 1.00f);
        style.Colors[ImGuiCol_NavWindowingHighlight]  = ImVec4(1.00f, 1.00f, 1.00f, 0.70f);
        style.Colors[ImGuiCol_NavWindowingDimBg]      = ImVec4(0.80f, 0.80f, 0.80f, 0.20f);
        style.Colors[ImGuiCol_ModalWindowDimBg]       = ImVec4(0.80f, 0.80f, 0.80f, 0.35f);
    }

    static void info_popup(const char *id, const char *text) {
        if (ImGui::BeginPopupModal(id, nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
            ImGui::PushTextWrapPos(ImGui::GetFontSize() * 22.0f);
            ImGui::TextUnformatted(text);
            ImGui::PopTextWrapPos();
            ImGui::Spacing();
            if (ImGui::Button("Okay, got it!", { ImGui::GetContentRegionAvail().x, 0 })) ImGui::CloseCurrentPopup();
            ImGui::EndPopup();
        }
    }

    static bool checkbox_id(const char *label, const char *id, bool fallback) {
        bool value = uv::hacks::get<bool>(id, fallback);
        bool changed = ImGui::Checkbox(label, &value);
        if (changed) uv::hacks::set<bool>(id, value);
        return changed;
    }

    static void color4_setting(const char *label, const char *id, std::vector<float> fallback) {
        std::vector<float> value = uv::hacks::get<std::vector<float>>(id, fallback);
        if (value.size() < 4) value = fallback;
        if (ImGui::ColorEdit4(label, value.data())) uv::hacks::set<std::vector<float>>(id, value);
    }

    static void color3_setting(const char *label, const char *id, std::vector<float> fallback) {
        std::vector<float> value = uv::hacks::get<std::vector<float>>(id, fallback);
        if (value.size() < 3) value = fallback;
        if (ImGui::ColorEdit3(label, value.data())) uv::hacks::set<std::vector<float>>(id, value);
    }

    static void draw_bot_tab(void) {
        auto *state_pointer = reinterpret_cast<int*>(&uv::bot::current_state);

        bool changed_none = ImGui::RadioButton("None", state_pointer, uv::bot::state::none);
        ImGui::SameLine();
        bool changed_recording = ImGui::RadioButton("Recording", state_pointer, uv::bot::state::recording);
        ImGui::SameLine();
        bool changed_playing = ImGui::RadioButton("Playing", state_pointer, uv::bot::state::playing);

        ImGui::Spacing();

        if (changed_none || changed_recording || changed_playing) uv::bot::state_changed();
        if (changed_recording) uv::bot::record_tps = uv::hacks::cache::tps;

        ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
        ImGui::InputTextWithHint("##Macro Name", "Macro Name", &macro_name);

        float button_widths = (ImGui::GetContentRegionAvail().x - ImGui::GetStyle().ItemSpacing.x * 2) / 3;

        ImGui::BeginDisabled(macro_name.empty());
        if (ImGui::Button("Save", { button_widths, 0 })) {
            bool ok = uv::bot::save(geode::utils::string::trim(macro_name));
            status_text = ok ? "Macro saved" : "Couldn't save the macro";
        }
        if (macro_name.empty() && ImGui::BeginItemTooltip()) {
            ImGui::Text("To save a macro, input its name");
            ImGui::EndTooltip();
        }
        ImGui::SameLine();
        if (ImGui::Button("Load", { button_widths, 0 })) {
            bool ok = uv::bot::load(geode::utils::string::trim(macro_name));
            status_text = ok ? "Macro loaded" : "Couldn't load the macro, check the logs";
        }
        if (macro_name.empty() && ImGui::BeginItemTooltip()) {
            ImGui::Text("To load a macro, input its name");
            ImGui::EndTooltip();
        }
        ImGui::EndDisabled();
        ImGui::SameLine();
        if (ImGui::Button("Clear", { button_widths, 0 })) {
            uv::bot::clear();
            macro_name.clear();
            status_text = "Macro cleared";
        }

        if (!status_text.empty()) ImGui::TextDisabled("%s", status_text.c_str());

        ImGui::PushTextWrapPos(0.0f);
        ImGui::TextDisabled("Macros folder: %s", uv::path_str(uv::macro_dir()).c_str());
        ImGui::PopTextWrapPos();

        ImGui::SeparatorText("Macros");

        std::vector<std::pair<std::string, bool>> entries;
        std::error_code error;
        for (auto const &dir_entry : std::filesystem::directory_iterator(uv::macro_dir(), error)) {
            std::error_code file_error;
            if (!dir_entry.is_regular_file(file_error)) continue;

            std::filesystem::path path = dir_entry.path();
            std::string extension = uv::path_str(path.extension());

            if (extension == ".uv") {
                entries.emplace_back(uv::path_str(path.stem()), false);
                continue;
            }

            for (auto &i : uv::bot::foreign::supported_exts) {
                if (extension == i) {
                    entries.emplace_back(uv::path_str(path.filename()), true);
                    break;
                }
            }
        }

        std::sort(entries.begin(), entries.end());

        uv::bot::foreign::error load_error = uv::bot::foreign::error::none;
        for (auto &entry : entries) {
            if (!ImGui::Button(entry.first.c_str(), { ImGui::GetContentRegionAvail().x, 0 })) continue;

            if (!entry.second) {
                bool ok = uv::bot::load(entry.first);
                macro_name = entry.first;
                status_text = ok ? "Macro loaded" : "Couldn't load the macro, check the logs";
            } else {
                load_error = uv::bot::foreign::load(entry.first);
                macro_name = entry.first.substr(0, entry.first.rfind('.'));
                if (load_error == uv::bot::foreign::error::none) {
                    status_text = "Foreign macro converted and loaded";
                    if (!uv::hacks::get<bool>("shown-foreign-macro-warn", false)) {
                        uv::hacks::set<bool>("shown-foreign-macro-warn", true);
                        ImGui::OpenPopup("Hey!##Foreign Macro Popup");
                    }
                } else {
                    status_text = "Couldn't load the foreign macro";
                }
            }
        }

        if (entries.empty()) ImGui::TextDisabled("No macros saved... :_(");

        if (error) geode::log::debug("Error reading macro directory: {}", error.message());

        if (load_error == uv::bot::foreign::error::unsupported_slc_v2) ImGui::OpenPopup("Unsupported!##SLC v2");
        if (load_error == uv::bot::foreign::error::unsupported_slc_v3) ImGui::OpenPopup("Unsupported!##SLC v3");
        if (load_error == uv::bot::foreign::error::unsupported) ImGui::OpenPopup("Unsupported!");

        info_popup("Hey!##Foreign Macro Popup",
            "You are loading a foreign macro, meaning the macro is made by and for another bot.\n"
            "This macro is not guaranteed to play as well as the original, and/or be accurate.\n"
            "Think of this feature as a built in macro converter.");
        info_popup("Unsupported!##SLC v2", "This macro is SLC v2, and it is not a supported format yet.");
        info_popup("Unsupported!##SLC v3", "This macro is SLC v3, and it is not a supported format yet.");
        info_popup("Unsupported!", "This macro could not be read, it is unsupported or damaged.");
    }

    static void draw_hacks_tab(void) {
        ImGui::SeparatorText("Botting");

        ImGui::BeginDisabled(uv::bot::current_state != uv::bot::none);
        ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);

        float tps = uv::hacks::get<float>("tps", 240.0f);
        if (ImGui::DragFloat("##TPS", &tps, 0.1f, 240.0f, 10000.0f, "TPS: %.2f", ImGuiSliderFlags_AlwaysClamp)) uv::hacks::set<float>("tps", tps);

        ImGui::EndDisabled();

        bool speedhack = uv::hacks::get<bool>("speedhack", false);
        if (ImGui::Checkbox("##Speedhack Checkbox", &speedhack)) uv::hacks::set<bool>("speedhack", speedhack);

        ImGui::SameLine();
        ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);

        float speedhack_multiplier = uv::hacks::get<float>("speedhack-multiplier", 1.0f);
        if (ImGui::DragFloat("##Speedhack", &speedhack_multiplier, 0.01f, 0.01f, 3.0f, "Speedhack: %.2fx", ImGuiSliderFlags_AlwaysClamp)) {
            uv::hacks::set<float>("speedhack-multiplier", speedhack_multiplier);
        }

        checkbox_id("Classic Mode Speedhack", "speedhack-classic", false);

        ImGui::SameLine();
        ImGui::TextDisabled("?");
        ImGui::SetItemTooltip("Instead of making the game smoothly slower, classic mode slows down the framerate.");

        checkbox_id("Lock DeltaTime", "lock-delta", false);

        ImGui::SameLine();
        ImGui::TextDisabled("?");
        ImGui::SetItemTooltip("Disables frame skip when the game can't keep up with the target FPS.");

        checkbox_id("Practice Fix", "practice-fix", true);

        checkbox_id("Accuracy Fix", "accuracy-fix", true);

        ImGui::SameLine();
        ImGui::TextDisabled("?");
        ImGui::SetItemTooltip("Records the player position on every physics step and snaps the player back to it during playback.");

        ImGui::SeparatorText("Player");

        bool noclip = uv::hacks::get<bool>("noclip", false);
        bool noclip_p1 = uv::hacks::get<bool>("noclip-p1", false);
        bool noclip_p2 = uv::hacks::get<bool>("noclip-p2", false);

        if (ImGui::Checkbox("Noclip", &noclip) && noclip) {
            noclip_p1 = false;
            noclip_p2 = false;
        }
        ImGui::SameLine();
        if (ImGui::Checkbox("Player 1", &noclip_p1) && noclip_p1) {
            noclip = false;
            noclip_p2 = false;
        }
        ImGui::SameLine();
        if (ImGui::Checkbox("Player 2", &noclip_p2) && noclip_p2) {
            noclip_p1 = false;
            noclip = false;
        }

        uv::hacks::set<bool>("noclip", noclip);
        uv::hacks::set<bool>("noclip-p1", noclip_p1);
        uv::hacks::set<bool>("noclip-p2", noclip_p2);

        ImGui::SeparatorText("Hitboxes");

        checkbox_id("Show Hitboxes", "hitboxes", false);
        ImGui::SameLine();
        checkbox_id("Show Trajectory", "hitboxes-trajectory", false);

        ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);

        float hitboxes_thickness = uv::hacks::get<float>("hitboxes-thickness", 0.3f);
        if (ImGui::DragFloat("##Hitboxes Thickness", &hitboxes_thickness, 0.01f, 0.01f, 3.0f, "Hitboxes Thickness: %.2f", ImGuiSliderFlags_AlwaysClamp)) {
            uv::hacks::set<float>("hitboxes-thickness", hitboxes_thickness);
        }

        ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);

        int hitboxes_trajectory_length = uv::hacks::get<int>("hitboxes-trajectory-length", 100);
        if (ImGui::DragInt("##Hitboxes Trajectory Length", &hitboxes_trajectory_length, 1, 1, 1000, "Trajectory Length: %d frames", ImGuiSliderFlags_AlwaysClamp)) {
            uv::hacks::set<int>("hitboxes-trajectory-length", hitboxes_trajectory_length);
        }

        if (ImGui::ArrowButton("Hitboxes Colors Collapser", hitboxes_colors_opened ? ImGuiDir_Down : ImGuiDir_Right)) hitboxes_colors_opened = !hitboxes_colors_opened;
        ImGui::SameLine();
        ImGui::Text("Hitboxes Colors");

        if (hitboxes_colors_opened) {
            color4_setting("Hazards", "hitboxes-color-hazards", { 1.0f, 0.0f, 0.0f, 1.0f });
            color4_setting("Solids", "hitboxes-color-solids", { 0.0f, 0.0f, 1.0f, 1.0f });
            color4_setting("Specials", "hitboxes-color-specials", { 0.0f, 1.0f, 0.0f, 1.0f });
            color4_setting("Player", "hitboxes-color-player", { 1.0f, 1.0f, 0.0f, 1.0f });
            ImGui::Spacing();
            color4_setting("Hazards Fill", "hitboxes-color-fill-hazards", { 1.0f, 0.0f, 0.0f, 0.2f });
            color4_setting("Solids Fill", "hitboxes-color-fill-solids", { 0.0f, 0.0f, 1.0f, 0.2f });
            color4_setting("Specials Fill", "hitboxes-color-fill-specials", { 0.0f, 1.0f, 0.0f, 0.2f });
            color4_setting("Player Fill", "hitboxes-color-fill-player", { 1.0f, 1.0f, 0.0f, 0.2f });
        }

        ImGui::SeparatorText("Layout Mode");
        checkbox_id("Layout Mode", "layout-mode", false);
        checkbox_id("Remove Shake Triggers", "layout-mode-shake", true);
        checkbox_id("Show Triggers", "show-triggers", false);
        ImGui::Spacing();
        if (ImGui::ArrowButton("Layout Mode Colors Opener", lm_colors_opened ? ImGuiDir_Down : ImGuiDir_Right)) lm_colors_opened = !lm_colors_opened;
        ImGui::SameLine();
        ImGui::Text("Layout Mode Colors");

        if (lm_colors_opened) {
            color3_setting("BG", "layout-mode-bg-color", { 0.0f, 0.0f, 0.0f });
            color3_setting("Ground", "layout-mode-ground-color", { 0.0f, 0.0f, 0.0f });
            color3_setting("Line", "layout-mode-line-color", { 1.0f, 1.0f, 1.0f });
            color3_setting("MG", "layout-mode-mg-color", { 0.0f, 0.0f, 0.0f });
            color3_setting("Everything else", "layout-mode-ee-color", { 1.0f, 1.0f, 1.0f });
        }

        ImGui::SeparatorText("Other");
        checkbox_id("Copy Hack", "copy-hack", false);
    }

    static void draw_settings_tab(void) {
        ImGui::SeparatorText("Menu Button");
        ImGui::PushTextWrapPos(0.0f);
        ImGui::Text("Tap the uv button in the top right corner of the pause menu to open or close this menu.");
        ImGui::PopTextWrapPos();

        ImGui::SeparatorText("Frame Stepper");
        bool frame_stepper_on = uv::hacks::frame_stepper::on;
        if (ImGui::Checkbox("Enabled", &frame_stepper_on)) {
            uv::hacks::frame_stepper::on = frame_stepper_on;
            uv::hacks::frame_stepper::step_for = 0;
        }
        if (ImGui::Button("Step 1 frame", { ImGui::GetContentRegionAvail().x, 0 })) uv::hacks::frame_stepper::step_for++;
    }

    static void draw_about_tab(void) {
        ImGui::SeparatorText("About uvBot");

        ImGui::PushTextWrapPos(0.0f);

        ImGui::Text("uvBot is a frame GD bot made by aciddev_");
        ImGui::Text("uv is FOSS software - if you paid for it I suggest making a refund.\n"
        "The only official way to obtain uvBot is through GitHub Actions, Github Releases or Geode Index."
        " If you got your copy of uv somewhere else it is highly recommended you delete this version,"
        " as there is a chance that it was tampered with. (e.g. malware/stealers included)");
        ImGui::Text("The source code is under a Public Domain - this means you can do anything"
        " you want with it. Copy it, get inspired from it, use parts of it in your paid mod, etc.");
        ImGui::Text("\nThank you for using uvBot <3\nIf you want to - give it a star on GitHub\n");

        if (ImGui::TextLink("GitHub repository")) geode::utils::web::openLinkInBrowser("https://github.com/thisisignitedoreo/uvbot");
        if (ImGui::TextLink("aciddev_'s GitHub")) geode::utils::web::openLinkInBrowser("https://github.com/thisisignitedoreo");
        if (ImGui::TextLink("aciddev_'s YouTube")) geode::utils::web::openLinkInBrowser("https://youtube.com/@aciddev_");
        if (ImGui::TextLink("aciddev_'s Telegram")) geode::utils::web::openLinkInBrowser("https://t.me/aciddevv");
        ImGui::Text("aciddev_'s Discord: aciddev_");

        ImGui::PopTextWrapPos();
    }

    static void draw_main_ui(void) {
        if (!ImGui::BeginTabBar("uvBot TabBar")) return;

        if (ImGui::BeginTabItem("Bot")) {
            draw_bot_tab();
            ImGui::EndTabItem();
        }

        if (ImGui::BeginTabItem("Hacks")) {
            draw_hacks_tab();
            ImGui::EndTabItem();
        }

        if (ImGui::BeginTabItem("Settings")) {
            draw_settings_tab();
            ImGui::EndTabItem();
        }

        if (ImGui::BeginTabItem("About")) {
            draw_about_tab();
            ImGui::EndTabItem();
        }

        ImGui::EndTabBar();
    }

    void draw(void) {
        bool animating = std::chrono::steady_clock::now() - toggle_time < animation_duration;
        if (!show && !animating) return;

        if (animating) {
            float alpha_value = (std::chrono::steady_clock::now() - toggle_time).count() / static_cast<float>(animation_duration.count());
            alpha_value = std::clamp(alpha_value, 0.0f, 1.0f);
            if (!show) alpha_value = 1.0f - alpha_value;
            float intermediate = (-2 * alpha_value) + 2;
            alpha_value = alpha_value < 0.5f ? 4 * alpha_value * alpha_value * alpha_value : 1 - (intermediate * intermediate * intermediate) / 2;
            ImGui::PushStyleVar(ImGuiStyleVar_Alpha, alpha_value);
        }

        if (uv::bot::current_state == uv::bot::state::recording) {
            ImGui::PushStyleColor(ImGuiCol_TitleBg, ImVec4(0.23f, 0.13f, 0.13f, 1.0f));
            ImGui::PushStyleColor(ImGuiCol_TitleBgActive, ImVec4(0.27f, 0.17f, 0.17f, 1.0f));
            ImGui::PushStyleColor(ImGuiCol_TitleBgCollapsed, ImVec4(0.23f, 0.13f, 0.13f, 1.0f));
            pushed_colors = true;
        } else if (uv::bot::current_state == uv::bot::state::playing) {
            ImGui::PushStyleColor(ImGuiCol_TitleBg, ImVec4(0.13f, 0.23f, 0.13f, 1.0f));
            ImGui::PushStyleColor(ImGuiCol_TitleBgActive, ImVec4(0.17f, 0.27f, 0.17f, 1.0f));
            ImGui::PushStyleColor(ImGuiCol_TitleBgCollapsed, ImVec4(0.13f, 0.23f, 0.13f, 1.0f));
            pushed_colors = true;
        }

        ImGui::PushStyleVar(ImGuiStyleVar_WindowMinSize, ImVec2(400.0f, 200.0f));

        int flags = uv::bot::physic_player_1_actions.size() ? ImGuiWindowFlags_UnsavedDocument : 0;
        if (uv::bot::current_state == uv::bot::state::recording) ImGui::Begin("uvBot - Recording###uvBot", nullptr, flags);
        else if (uv::bot::current_state == uv::bot::state::playing) ImGui::Begin("uvBot - Playing###uvBot", nullptr, flags);
        else ImGui::Begin("uvBot###uvBot", nullptr, flags);

        window_pos = ImGui::GetWindowPos();
        window_size = ImGui::GetWindowSize();

        if (uv::installed_conflict_mods.empty()) draw_main_ui();
        else {
            ImGui::PushTextWrapPos(0.0f);
            ImGui::Text("Some currently installed and enabled mods conflict with uvBot. Uninstall or disable them to use this mod.");
            ImGui::Text("Conflicting mods:");
            for (auto &i : uv::installed_conflict_mods) {
                ImGui::Bullet();
                ImGui::TextUnformatted(i.c_str());
            }
            ImGui::PopTextWrapPos();
        }

        ImGui::End();

        ImGui::PopStyleVar();

        if (pushed_colors) {
            ImGui::PopStyleColor(3);
            pushed_colors = false;
        }

        if (animating) ImGui::PopStyleVar();
    }

    static void toggle_menu(void) {
        toggle_time = std::chrono::steady_clock::now();
        show = !show;
    }

    static void make_menu_button(cocos2d::CCNode *parent, cocos2d::CCObject *target, cocos2d::SEL_MenuHandler handler) {
        cocos2d::CCLabelBMFont *label = cocos2d::CCLabelBMFont::create("uv", "bigFont.fnt");
        label->setScale(0.6f);
        label->setOpacity(190);

        CCMenuItemSpriteExtra *button = CCMenuItemSpriteExtra::create(label, target, handler);

        cocos2d::CCMenu *menu = cocos2d::CCMenu::create();
        menu->addChild(button);

        cocos2d::CCSize win = cocos2d::CCDirector::get()->getWinSize();
        menu->setPosition({ win.width - 28.0f, win.height - 24.0f });
        menu->setZOrder(1000);
        parent->addChild(menu);
    }
}

class $modify(UVPauseLayer, PauseLayer) {
    void customSetup(void) {
        PauseLayer::customSetup();
        uv::gui::make_menu_button(this, this, menu_selector(UVPauseLayer::on_uv));
    }

    void on_uv(cocos2d::CCObject*) {
        uv::gui::toggle_menu();
    }
};
