#pragma once
#include "imgui.h"
#include "imgui_internal.h"
#include <string>
#include <unordered_map>

inline float g_sw, g_sh;

namespace ui {

// ── цвета (стиль CubixDLC — тёмно-фиолетовый) ────────────────────────────
namespace clr {
    inline ImVec4 bg           = ImVec4(20/255.f,  10/255.f,  30/255.f,  1.f);
    inline ImVec4 bg_two       = ImVec4(28/255.f,  14/255.f,  40/255.f,  1.f);
    inline ImVec4 sidebar      = ImVec4(14/255.f,   7/255.f,  22/255.f,  1.f);
    inline ImVec4 panel        = ImVec4(30/255.f,  15/255.f,  45/255.f,  1.f);
    inline ImVec4 widget       = ImVec4(45/255.f,  22/255.f,  70/255.f,  1.f);
    inline ImVec4 accent       = ImVec4(160/255.f, 100/255.f, 220/255.f, 1.f);
    inline ImVec4 accent_light = ImVec4(200/255.f, 140/255.f, 255/255.f, 1.f);
    inline ImVec4 accent_dark  = ImVec4(110/255.f,  60/255.f, 170/255.f, 1.f);
    inline ImVec4 text         = ImVec4(242/255.f, 242/255.f, 255/255.f, 1.f);
    inline ImVec4 text_light   = ImVec4(255/255.f, 255/255.f, 255/255.f, 1.f);
    inline ImVec4 text_dim     = ImVec4( 90/255.f,  80/255.f, 110/255.f, 1.f);
    inline ImVec4 border       = ImVec4( 80/255.f,  40/255.f, 120/255.f, 0.5f);
    inline ImVec4 border_light = ImVec4(160/255.f, 100/255.f, 220/255.f, 0.3f);
    inline ImVec4 border_dark  = ImVec4(  0/255.f,   0/255.f,   0/255.f, 1.f);
    inline ImVec4 subtab_bg    = ImVec4( 18/255.f,   9/255.f,  28/255.f, 1.f);
}

namespace style {
    inline std::unordered_map<std::string, float>   anims;
    inline std::unordered_map<std::string, ImVec4>  anim_colors;
    inline float content_w     = 0.f;
    inline float content_alpha = 1.f;
    inline bool  popup_open    = false;
    inline std::string active_popup = "";
    inline constexpr float S = 2.5f;

    void   tick();
    float  anim(const std::string& id, float tgt, float spd = 12.f);
    ImVec4 anim_col(const std::string& id, const ImVec4& tgt, float spd = 12.f);
    ImU32  col(const ImVec4& c, float a = 1.f);
    bool   popup();
    void   close();
    void   popups();
}

}
