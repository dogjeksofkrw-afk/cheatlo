#define IMGUI_DEFINE_MATH_OPERATORS
#include "widgets.hpp"
#include "Android_draw/draw.h"
#include <cmath>
#include <algorithm>
#include <functional>

namespace ui {

namespace style {
    static float dt = 0.016f;
    static bool clicked = false;

    static float lrp(float a, float b, float t) { return a + (b-a)*t; }
    static ImVec4 lrp_col(const ImVec4& a, const ImVec4& b, float t) {
        return ImVec4(lrp(a.x,b.x,t), lrp(a.y,b.y,t), lrp(a.z,b.z,t), lrp(a.w,b.w,t));
    }

    void tick() {
        clicked = false;
        static float lt = 0.f;
        float ct = ImGui::GetTime();
        if (lt > 0.f) { dt = ImClamp(ct - lt, 0.001f, 0.1f); }
        lt = ct;
    }

    float anim(const std::string& id, float tgt, float spd) {
        auto it = anims.find(id);
        if (it == anims.end()) { anims[id] = tgt; return tgt; }
        float t = ImClamp(spd * dt, 0.f, 1.f);
        it->second = lrp(it->second, tgt, t);
        if (fabsf(it->second - tgt) < 0.001f) it->second = tgt;
        return it->second;
    }

    ImVec4 anim_col(const std::string& id, const ImVec4& tgt, float spd) {
        auto it = anim_colors.find(id);
        if (it == anim_colors.end()) { anim_colors[id] = tgt; return tgt; }
        float t = ImClamp(spd * dt, 0.f, 1.f);
        it->second = lrp_col(it->second, tgt, t);
        return it->second;
    }

    ImU32 col(const ImVec4& c, float a) {
        return IM_COL32((int)(c.x*255),(int)(c.y*255),(int)(c.z*255),(int)(c.w*255*a*content_alpha));
    }

    bool popup() { return popup_open || !active_popup.empty(); }
    void close() { active_popup = ""; popup_open = false; }

    void popups() {
        if (active_popup.empty()) return;
        float pa = anim(active_popup + "_pa", 1.f, 18.f);
        if (pa < 0.01f) { active_popup = ""; return; }
        if (pa > 0.15f && ImGui::IsMouseClicked(0) && !clicked) {
            active_popup = "";
            popup_open = false;
        }
    }
}

namespace widgets {
    using namespace style;

    // ─── TOGGLE (вместо checkbox) ────────────────────────────────────────
    // Строка с тумблером: [label]................[track/thumb]
    bool checkbox(const char* name, bool* v, float a) {
        if (a < 0.01f) return false;

        ImGuiWindow* w = ImGui::GetCurrentWindow();
        if (w->SkipItems) return false;

        std::string ids = std::string("tg_") + name;
        ImGuiID id = w->GetID(ids.c_str());

        float ww  = content_w > 0 ? content_w : ImGui::GetContentRegionAvail().x;
        float h   = 19.f * S;   // высота строки
        float pad = 6.f  * S;

        // размеры трека
        float tw  = 40.f * S;
        float th  = 20.f * S;
        float tr  = th * 0.5f;  // полное скругление

        ImVec2 pos = w->DC.CursorPos;
        ImRect r(pos, ImVec2(pos.x + ww, pos.y + h));

        ImGui::ItemSize(r);
        if (!ImGui::ItemAdd(r, id)) return false;

        bool hov   = ImGui::IsMouseHoveringRect(r.Min, r.Max) && !popup();
        bool press = hov && ImGui::IsMouseClicked(0) && !clicked;
        if (press) { *v = !*v; clicked = true; }

        // анимация toggle
        float ca = anim(ids + "_c", *v ? 1.f : 0.f, 16.f);

        ImDrawList* dl = w->DrawList;

        // лёгкая подсветка строки при hover
        if (hov) {
            dl->AddRectFilled(r.Min, r.Max, IM_COL32(255,255,255,(int)(6*a*content_alpha)), 6.f*S);
        }

        // метка слева
        ImGui::PushFont(fontMedium);
        float ty = r.GetCenter().y - fontMedium->FontSize * 0.5f;
        ImVec4 tc = anim_col(ids + "_tc", *v ? clr::text : clr::text_dim, 12.f);
        dl->AddText(ImVec2(r.Min.x + pad, ty), col(tc, a), name);
        ImGui::PopFont();

        // трек справа
        float tx_right = r.Max.x - pad - tw;
        float ty_track = r.GetCenter().y - th * 0.5f;
        ImVec2 tmin(tx_right, ty_track);
        ImVec2 tmax(tx_right + tw, ty_track + th);

        // цвет трека: серый → фиолетовый
        ImVec4 track_off = ImVec4(0.18f, 0.10f, 0.28f, 1.f);
        ImVec4 track_on  = clr::accent;
        ImVec4 track_col = lrp_col(track_off, track_on, ca);
        dl->AddRectFilled(tmin, tmax, col(track_col, a), tr);
        // тонкая обводка
        dl->AddRect(tmin, tmax, col(lrp_col(clr::border, clr::accent, ca), a), tr, 0, 1.f);

        // thumb (кружок)
        float thumb_r   = th * 0.5f - 2.f * S;
        float thumb_x0  = tmin.x + th * 0.5f;           // крайнее левое положение
        float thumb_x1  = tmax.x - th * 0.5f;           // крайнее правое
        float thumb_cx  = lrp(thumb_x0, thumb_x1, ca);
        float thumb_cy  = tmin.y + th * 0.5f;

        // тень под thumb
        dl->AddCircleFilled(ImVec2(thumb_cx + 1.f, thumb_cy + 1.f), thumb_r, IM_COL32(0,0,0,(int)(60*a*content_alpha)));
        // сам thumb
        dl->AddCircleFilled(ImVec2(thumb_cx, thumb_cy), thumb_r, IM_COL32(255,255,255,(int)(240*a*content_alpha)));

        return press;
    }

    // ─── SLIDER ──────────────────────────────────────────────────────────
    static std::unordered_map<ImGuiID, bool> sl_active;
    static std::unordered_map<ImGuiID, bool> sl_locked;

    bool slider(const char* name, float* v, float mn, float mx, float a, const char* fmt) {
        if (a < 0.01f) return false;

        ImGuiWindow* w = ImGui::GetCurrentWindow();
        if (w->SkipItems) return false;

        std::string ids = std::string("sl_") + name;
        ImGuiID id = w->GetID(ids.c_str());

        float ww  = content_w > 0 ? content_w : ImGui::GetContentRegionAvail().x;
        float pad = 6.f * S;
        float bh  = 5.f * S;    // толщина трека
        float row = 18.f * S;   // высота строки с текстом
        float h   = row + 10.f * S + bh;  // общая высота

        ImVec2 pos = w->DC.CursorPos;
        ImRect r(pos, ImVec2(pos.x + ww, pos.y + h));

        float by   = pos.y + row + 5.f * S;
        ImRect bar(ImVec2(r.Min.x + pad, by), ImVec2(r.Max.x - pad, by + bh));

        ImGui::ItemSize(r);
        if (!ImGui::ItemAdd(r, id)) return false;

        // расширяем hit-зону трека для удобного тапа
        ImRect hit(ImVec2(bar.Min.x - 10.f, bar.Min.y - 14.f*S),
                   ImVec2(bar.Max.x + 10.f, bar.Max.y + 14.f*S));

        bool hov = false, held = false;
        ImGui::ButtonBehavior(hit, id, &hov, &held, ImGuiButtonFlags_None);

        if (held && !popup()) {
            auto& act = sl_active[id];
            auto& lck = sl_locked[id];

            ImVec2 drag = ImGui::GetMouseDragDelta(0, 0.f);
            float dx = fabsf(drag.x), dy = fabsf(drag.y);

            if (!act && !lck) {
                if      (dy > 8.f) lck = true;
                else if (dx > 4.f) act = true;
            }
            if (act) {
                float nn = ImClamp((ImGui::GetIO().MousePos.x - bar.Min.x) / bar.GetWidth(), 0.f, 1.f);
                *v = mn + nn * (mx - mn);
            }
        } else {
            sl_active.erase(id);
            sl_locked.erase(id);
        }

        float norm = (*v - mn) / (mx - mn);
        float na   = anim(ids + "_n", norm, 20.f);
        bool  is_held = held && !popup();
        float ha   = anim(ids + "_h", is_held ? 1.f : 0.f, is_held ? 20.f : 12.f);

        ImDrawList* dl = w->DrawList;

        // лёгкий фон строки
        if (hov || is_held) {
            dl->AddRectFilled(r.Min, r.Max, IM_COL32(255,255,255,(int)(5*a*content_alpha)), 6.f*S);
        }

        // текст: name слева, значение справа
        ImGui::PushFont(fontMedium);
        float text_y = pos.y + (row - fontMedium->FontSize) * 0.5f;
        dl->AddText(ImVec2(r.Min.x + pad, text_y), col(clr::text, a), name);

        char vb[32]; snprintf(vb, sizeof(vb), fmt, *v);
        ImVec2 vs = ImGui::CalcTextSize(vb);
        dl->AddText(ImVec2(r.Max.x - pad - vs.x, text_y), col(clr::accent_light, a), vb);
        ImGui::PopFont();

        // трек — закруглённый
        dl->AddRectFilled(bar.Min, bar.Max, col(clr::widget, a), bh*0.5f);

        // заполнение
        float fw = bar.GetWidth() * na;
        if (fw > bh) {
            dl->AddRectFilledMultiColor(
                bar.Min, ImVec2(bar.Min.x + fw, bar.Max.y),
                col(clr::accent_dark, a), col(clr::accent_light, a),
                col(clr::accent_light, a), col(clr::accent_dark, a));
        }

        // thumb — круглый
        float gx = bar.Min.x + fw;
        float gy = bar.Min.y + bh * 0.5f;
        float gr = (6.f + ha * 2.f) * S;
        dl->AddCircleFilled(ImVec2(gx + 1.f, gy + 1.f), gr, IM_COL32(0,0,0,(int)(50*a*content_alpha)));
        dl->AddCircleFilled(ImVec2(gx, gy), gr, col(clr::accent_light, a));
        dl->AddCircleFilled(ImVec2(gx, gy), gr - 2.f*S, IM_COL32(255,255,255,(int)(200*a*content_alpha)));

        return held && sl_active.count(id) && sl_active[id];
    }

    // ─── COMBO ───────────────────────────────────────────────────────────
    static ImVec2 cmb_pos;
    static float  cmb_w;
    static std::vector<const char*> cmb_items;
    static int*   cmb_ptr = nullptr;

    bool combo(const char* name, int* v, const std::vector<const char*>& items, float a) {
        if (a < 0.01f) return false;

        ImGuiWindow* w = ImGui::GetCurrentWindow();
        if (w->SkipItems) return false;

        std::string ids = std::string("cmb_") + name;
        ImGuiID id = w->GetID(ids.c_str());

        float ww  = content_w > 0 ? content_w : ImGui::GetContentRegionAvail().x;
        float pad = 6.f * S;
        float bh  = 20.f * S;
        float row = 18.f * S;
        float h   = row + 8.f * S + bh;

        ImVec2 pos = w->DC.CursorPos;
        ImRect r(pos, ImVec2(pos.x + ww, pos.y + h));
        ImRect btn(ImVec2(r.Min.x + pad, r.Max.y - pad - bh), ImVec2(r.Max.x - pad, r.Max.y - pad));

        ImGui::ItemSize(r);
        if (!ImGui::ItemAdd(r, id)) return false;

        bool hov   = ImGui::IsMouseHoveringRect(btn.Min, btn.Max);
        bool other = !active_popup.empty() && active_popup != ids;
        bool press = hov && ImGui::IsMouseClicked(0) && !other && !clicked;
        bool open  = (active_popup == ids);

        if (press) {
            if (open) { active_popup = ""; popup_open = false; }
            else {
                active_popup = ids; popup_open = true;
                cmb_pos = ImVec2(btn.Min.x, btn.Max.y + 3.f*S);
                cmb_w = btn.GetWidth(); cmb_items = items; cmb_ptr = v;
            }
            clicked = true;
        }

        float oa = anim(ids + "_o", open ? 1.f : 0.f, 10.f);
        float ha = anim(ids + "_h", (open||(hov&&ImGui::IsMouseDown(0)&&!popup())) ? 1.f : 0.f, 16.f);
        float ar = anim(ids + "_ar", open ? 1.f : 0.f, 12.f);

        ImDrawList* dl = w->DrawList;

        // метка
        ImGui::PushFont(fontMedium);
        float ty = pos.y + (row - fontMedium->FontSize) * 0.5f;
        dl->AddText(ImVec2(r.Min.x + pad, ty), col(clr::text, a), name);
        ImGui::PopFont();

        // кнопка
        ImVec4 bb = lrp_col(clr::widget, clr::panel, ha);
        dl->AddRectFilled(btn.Min, btn.Max, col(bb, a), 6.f*S);
        ImVec4 bc = anim_col(ids + "_bc", open ? clr::accent : clr::border, 14.f);
        dl->AddRect(btn.Min, btn.Max, col(bc, a), 6.f*S, 0, 1.f);

        ImGui::PushFont(fontMedium);
        const char* prev = (*v>=0 && *v<(int)items.size()) ? items[*v] : "";
        float py = btn.GetCenter().y - fontMedium->FontSize * 0.5f;
        dl->AddText(ImVec2(btn.Min.x + 8.f*S, py), col(clr::text, a), prev);
        ImGui::PopFont();

        // стрелка
        float ax = btn.Max.x - 12.f*S, ay = btn.GetCenter().y;
        float as = 4.f*S;
        if (ar < 0.5f) {
            dl->AddTriangleFilled({ax-as,ay-as*0.5f},{ax+as,ay-as*0.5f},{ax,ay+as*0.5f}, col(clr::accent, a));
        } else {
            dl->AddTriangleFilled({ax-as,ay+as*0.5f},{ax+as,ay+as*0.5f},{ax,ay-as*0.5f}, col(clr::accent, a));
        }

        // дропдаун
        if (oa > 0.01f && cmb_ptr == v) {
            ImDrawList* fg = ImGui::GetForegroundDrawList();
            float ih = 22.f*S;
            float ph = items.size() * ih;
            ImVec2 pmin = cmb_pos;
            ImVec2 pmax(pmin.x + cmb_w, pmin.y + ph * oa);

            fg->PushClipRect(pmin, ImVec2(pmax.x, pmin.y + ph*oa), true);
            fg->AddRectFilled(pmin, ImVec2(pmax.x, pmin.y+ph), col(clr::panel, oa), 6.f*S);
            fg->AddRect(pmin, ImVec2(pmax.x, pmin.y+ph), col(clr::border, oa), 6.f*S, 0, 1.f);

            float iy = pmin.y;
            for (int i = 0; i < (int)items.size(); i++) {
                ImRect ir({pmin.x, iy},{pmax.x, iy+ih});
                bool ih2 = ImGui::IsMouseHoveringRect(ir.Min, ir.Max, false) && oa > 0.7f;
                bool is  = (i == *v);

                float iah = anim(ids+"_i"+std::to_string(i)+"_h", ih2?1.f:0.f, 16.f);
                float isa = anim(ids+"_i"+std::to_string(i)+"_s", is?1.f:0.f,  12.f);

                if (iah>0.01f) fg->AddRectFilled(ir.Min,ir.Max,col(clr::widget,oa*iah), 4.f*S);
                if (isa>0.01f) fg->AddRectFilled(ir.Min,{ir.Min.x+3.f*S,ir.Max.y},col(clr::accent,oa*isa));

                ImGui::PushFont(fontMedium);
                float tty = ir.GetCenter().y - fontMedium->FontSize*0.5f;
                ImVec4 tc = lrp_col(clr::text, clr::accent_light, isa);
                fg->AddText({ir.Min.x+8.f*S, tty}, col(tc, oa), items[i]);
                ImGui::PopFont();

                if (ih2 && ImGui::IsMouseClicked(0) && !clicked && open && oa>0.7f) {
                    *v = i; active_popup = ""; popup_open = false; clicked = true;
                }
                iy += ih;
            }
            fg->PopClipRect();
        }
        return false;
    }

    // ─── COLORPICK ───────────────────────────────────────────────────────
    static std::string cp_id  = "";
    static ImVec4*     cp_ptr = nullptr;
    static std::unordered_map<std::string, ImVec4> hsv_cache;
    static std::string picker = "";

    void colorpick(const char* name, ImVec4* v, float a) {
        if (a < 0.01f) return;

        ImGuiWindow* w = ImGui::GetCurrentWindow();
        if (w->SkipItems) return;

        std::string ids = std::string("cp_") + name;
        ImGuiID id = w->GetID(ids.c_str());

        float ww  = content_w > 0 ? content_w : ImGui::GetContentRegionAvail().x;
        float h   = 22.f * S;
        float pad = 6.f  * S;

        ImVec2 pos = w->DC.CursorPos;
        ImRect r(pos, ImVec2(pos.x + ww, pos.y + h));

        ImGui::ItemSize(r);
        if (!ImGui::ItemAdd(r, id)) return;

        bool hov   = ImGui::IsMouseHoveringRect(r.Min, r.Max);
        bool other = !active_popup.empty() && active_popup != ids;
        bool press = hov && ImGui::IsMouseClicked(0) && !other && !clicked;
        bool open  = (active_popup == ids);

        if (press) {
            if (open) { active_popup = ""; popup_open = false; }
            else {
                active_popup = ids; popup_open = true;
                cp_id = ids; cp_ptr = v;
                if (!hsv_cache.count(ids)) {
                    float hh,ss,vv;
                    ImGui::ColorConvertRGBtoHSV(v->x,v->y,v->z,hh,ss,vv);
                    hsv_cache[ids] = {hh,ss,vv,1.f};
                }
            }
            clicked = true;
        }

        float oa = anim(ids+"_o", open?1.f:0.f, 18.f);
        ImDrawList* dl = w->DrawList;

        if (hov) dl->AddRectFilled(r.Min,r.Max,IM_COL32(255,255,255,(int)(6*a*content_alpha)),6.f*S);

        ImGui::PushFont(fontMedium);
        float ty = r.GetCenter().y - fontMedium->FontSize*0.5f;
        ImVec4 tc = anim_col(ids+"_tc", *((bool*)nullptr-0) ? clr::text : clr::text, 12.f);
        // просто белый текст
        dl->AddText({r.Min.x+pad, ty}, col(clr::text, a), name);
        ImGui::PopFont();

        // цветовой квадрат
        float bw = 24.f*S, bh2 = 14.f*S;
        float bx = r.Max.x - pad - bw;
        float by2 = r.GetCenter().y - bh2*0.5f;
        dl->AddRectFilled({bx+1,by2+1},{bx+bw-1,by2+bh2-1},
            IM_COL32((int)(v->x*255),(int)(v->y*255),(int)(v->z*255),(int)(255*a*content_alpha)), 4.f*S);
        ImVec4 bc2 = anim_col(ids+"_bc", open ? clr::accent : clr::border_light, 14.f);
        dl->AddRect({bx,by2},{bx+bw,by2+bh2}, col(bc2,a), 4.f*S, 0, 1.f);

        if (oa > 0.01f && cp_ptr == v) {
            ImDrawList* fg = ImGui::GetForegroundDrawList();
            if (!hsv_cache.count(ids)) {
                float hh,ss,vv; ImGui::ColorConvertRGBtoHSV(v->x,v->y,v->z,hh,ss,vv);
                hsv_cache[ids]={hh,ss,vv,1.f};
            }
            ImVec4& hsv = hsv_cache[ids];

            float sv_sz = 80.f*S, hue_w = 14.f*S, p2 = 8.f*S, gap = 6.f*S;
            float pw = p2+sv_sz+gap+hue_w+p2, ph = p2+sv_sz+p2;
            ImVec2 pmin(r.Max.x - pw, r.Max.y + 3.f*S);
            ImVec2 pmax(pmin.x+pw, pmin.y+ph);

            fg->AddRectFilled(pmin,pmax, col(clr::bg, oa), 8.f*S);
            fg->AddRect(pmin,pmax, col(clr::border, oa), 8.f*S, 0, 1.f);

            ImVec2 sv_min(pmin.x+p2, pmin.y+p2), sv_max(sv_min.x+sv_sz, sv_min.y+sv_sz);
            ImVec2 hue_min(sv_max.x+gap, sv_min.y), hue_max(hue_min.x+hue_w, sv_max.y);

            if (oa > 0.1f) {
                ImVec4 hc; ImGui::ColorConvertHSVtoRGB(hsv.x,1.f,1.f,hc.x,hc.y,hc.z);
                ImU32 hu32 = IM_COL32((int)(hc.x*255),(int)(hc.y*255),(int)(hc.z*255),(int)(255*oa));

                fg->AddRectFilled(sv_min,sv_max,col(clr::widget,oa),4.f*S);
                fg->AddRectFilledMultiColor(sv_min,sv_max, IM_COL32(255,255,255,(int)(255*oa)),hu32,hu32,IM_COL32(255,255,255,(int)(255*oa)));
                fg->AddRectFilledMultiColor(sv_min,sv_max, IM_COL32(0,0,0,0),IM_COL32(0,0,0,0),IM_COL32(0,0,0,(int)(255*oa)),IM_COL32(0,0,0,(int)(255*oa)));

                float seg = (hue_max.y-hue_min.y)/6.f;
                for (int i=0;i<6;i++){
                    ImVec4 c1,c2;
                    ImGui::ColorConvertHSVtoRGB(i/6.f,1.f,1.f,c1.x,c1.y,c1.z);
                    ImGui::ColorConvertHSVtoRGB((i+1)/6.f,1.f,1.f,c2.x,c2.y,c2.z);
                    fg->AddRectFilledMultiColor(
                        {hue_min.x,hue_min.y+seg*i},{hue_max.x,hue_min.y+seg*(i+1)},
                        IM_COL32((int)(c1.x*255),(int)(c1.y*255),(int)(c1.z*255),(int)(255*oa)),
                        IM_COL32((int)(c1.x*255),(int)(c1.y*255),(int)(c1.z*255),(int)(255*oa)),
                        IM_COL32((int)(c2.x*255),(int)(c2.y*255),(int)(c2.z*255),(int)(255*oa)),
                        IM_COL32((int)(c2.x*255),(int)(c2.y*255),(int)(c2.z*255),(int)(255*oa)));
                }
                fg->AddRect(hue_min,hue_max,col(clr::border_dark,oa),2.f*S);

                ImVec2 mp = ImGui::GetIO().MousePos;
                if (ImGui::GetIO().MouseDown[0]) {
                    if (picker.empty()) {
                        if (mp.x>=sv_min.x&&mp.x<=sv_max.x&&mp.y>=sv_min.y&&mp.y<=sv_max.y) picker=ids+"_sv";
                        else if (mp.x>=hue_min.x&&mp.x<=hue_max.x&&mp.y>=hue_min.y&&mp.y<=hue_max.y) picker=ids+"_hue";
                    }
                    if (picker==ids+"_sv") {
                        hsv.y=ImClamp((mp.x-sv_min.x)/(sv_max.x-sv_min.x),0.f,1.f);
                        hsv.z=1.f-ImClamp((mp.y-sv_min.y)/(sv_max.y-sv_min.y),0.f,1.f);
                        ImGui::ColorConvertHSVtoRGB(hsv.x,hsv.y,hsv.z,v->x,v->y,v->z); clicked=true;
                    } else if (picker==ids+"_hue") {
                        hsv.x=ImClamp((mp.y-hue_min.y)/(hue_max.y-hue_min.y),0.f,1.f);
                        ImGui::ColorConvertHSVtoRGB(hsv.x,hsv.y,hsv.z,v->x,v->y,v->z); clicked=true;
                    }
                } else picker="";

                float cx=sv_min.x+hsv.y*(sv_max.x-sv_min.x), cy=sv_min.y+(1.f-hsv.z)*(sv_max.y-sv_min.y);
                fg->AddCircle({cx,cy}, 5.f*S, IM_COL32(0,0,0,(int)(200*oa)), 0, 2.f);
                fg->AddCircle({cx,cy}, 4.f*S, IM_COL32(255,255,255,(int)(255*oa)), 0, 1.5f);

                float hy = hue_min.y+hsv.x*(hue_max.y-hue_min.y);
                fg->AddTriangleFilled({hue_min.x-4.f*S,hy-4.f*S},{hue_min.x-4.f*S,hy+4.f*S},{hue_min.x+2.f*S,hy},IM_COL32(255,255,255,(int)(255*oa)));
                fg->AddTriangleFilled({hue_max.x+4.f*S,hy-4.f*S},{hue_max.x+4.f*S,hy+4.f*S},{hue_max.x-2.f*S,hy},IM_COL32(255,255,255,(int)(255*oa)));
            }
        }
    }

    // ─── SEPARATOR ───────────────────────────────────────────────────────
    void separator(float a) {
        if (a < 0.01f) return;
        ImGuiWindow* w = ImGui::GetCurrentWindow();
        ImVec2 pos = w->DC.CursorPos;
        float ww = content_w > 0 ? content_w : ImGui::GetContentRegionAvail().x;
        ImDrawList* dl = w->DrawList;
        float y = pos.y + 3.f*S;
        dl->AddRectFilledMultiColor(
            {pos.x,y},{pos.x+ww*0.45f,y+1},
            col(clr::border,a*0.5f),col(clr::border,0.f),col(clr::border,0.f),col(clr::border,a*0.5f));
        dl->AddRectFilledMultiColor(
            {pos.x+ww*0.55f,y},{pos.x+ww,y+1},
            col(clr::border,0.f),col(clr::border,a*0.5f),col(clr::border,a*0.5f),col(clr::border,0.f));
        ImGui::Dummy(ImVec2(0, 6.f*S));
    }

    // ─── BUTTON ──────────────────────────────────────────────────────────
    bool button(const char* name, float a, std::function<void()> on_click) {
        if (a < 0.01f) return false;

        ImGuiWindow* w = ImGui::GetCurrentWindow();
        if (w->SkipItems) return false;

        std::string ids = std::string("btn_") + name;
        ImGuiID id = w->GetID(ids.c_str());

        float ww = content_w > 0 ? content_w : ImGui::GetContentRegionAvail().x;
        float h  = 32.f * S;

        ImVec2 pos = w->DC.CursorPos;
        ImRect r(pos, ImVec2(pos.x + ww, pos.y + h));

        ImGui::ItemSize(r);
        if (!ImGui::ItemAdd(r, id)) return false;

        bool hov   = ImGui::IsMouseHoveringRect(r.Min, r.Max) && !popup();
        bool press = hov && ImGui::IsMouseClicked(0) && !clicked;
        if (press) clicked = true;

        float ha = anim(ids+"_h", hov?1.f:0.f, 14.f);

        ImDrawList* dl = w->DrawList;

        // фон с градиентом при hover
        ImVec4 bg_col = lrp_col(clr::widget, clr::panel, ha);
        dl->AddRectFilled(r.Min, r.Max, col(bg_col, a), 8.f*S);
        if (ha > 0.01f) {
            dl->AddRectFilledMultiColor(r.Min,{r.Min.x+ww*0.4f,r.Max.y},
                col(clr::accent,a*ha*0.2f),col(clr::accent,0.f),
                col(clr::accent,0.f),col(clr::accent,a*ha*0.2f));
        }
        ImVec4 bc3 = anim_col(ids+"_bc", hov?clr::accent:clr::border, 14.f);
        dl->AddRect(r.Min,r.Max, col(bc3,a), 8.f*S, 0, 1.f);

        ImGui::PushFont(fontMedium);
        ImVec2 ts = ImGui::CalcTextSize(name);
        ImVec4 tc2 = anim_col(ids+"_tc", hov?clr::accent_light:clr::text, 12.f);
        dl->AddText({r.Min.x+(ww-ts.x)*0.5f, r.GetCenter().y-ts.y*0.5f}, col(tc2,a), name);
        ImGui::PopFont();

        if (press && on_click) on_click();
        return press;
    }
}

} // namespace ui
