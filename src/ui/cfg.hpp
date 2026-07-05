#pragma once
#include "imgui.h"

namespace cfg {

namespace esp {
    inline bool  box          = true;
    inline bool  name         = false;
    inline bool  health       = true;
    inline bool  distance     = false;
    inline bool  line         = true;
    inline int   box_type     = 0;
    inline float box_rounding = 7.f;

    inline ImVec4 box_col      = {0.65f, 0.35f, 0.95f, 1.00f};
    inline ImVec4 name_col     = {0.65f, 0.35f, 0.95f, 1.00f};
    inline ImVec4 health_col   = {0.65f, 0.35f, 0.95f, 1.00f};
    inline ImVec4 distance_col = {0.65f, 0.35f, 0.95f, 1.00f};
    inline ImVec4 line_col     = {0.65f, 0.35f, 0.95f, 1.00f};
}
namespace aim {
    inline bool  enabled          = false;
    inline float fov              = 90.f;
    inline float smooth           = 0.5f;
    inline float max_distance     = 500.f;
    inline bool  visible_check    = true;
    inline int   target           = 0;        
    inline bool  fov_display      = true;
    inline bool  lock_line        = false;
    inline bool  lock_dot         = false;
    inline bool  aspect_ratio     = false;
}

namespace misc {
    inline bool invisible = false;
    inline bool no_recoil = false;
    inline float no_recoil_mult = 0.0f;

}

}