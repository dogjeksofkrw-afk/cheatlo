#define IMGUI_DEFINE_MATH_OPERATORS
#include "menu.hpp"
#include "bar.hpp"
#include "cfg.hpp"
#include "theme/theme.hpp"
#include "widgets/widgets.hpp"
#include "imgui.h"
#include "imgui_internal.h"
#include "Android_draw/draw.h"
#include <cmath>
#include <cstdlib>

static void open_telegram() {
    system("am start -a android.intent.action.VIEW -d \"https://t.me/dlluzr\"");
}

namespace ui::menu {
    using namespace style;
    using namespace widgets;

    static float ma   = 0.f;
    static int   tab  = 0;
    static bool  drag = false;
    static ImVec2 doff;
    static float scr_tgt = 0.f;
    static float scr_cur = 0.f;
    static float ta   = 1.f;
    static bool  tsw  = false;
    static int   ttab = 0;

    // размеры
    static const float MW = 680.f;
    static const float MH = 420.f;
    static const float SW = 130.f;
    static const float HH = 40.f;
    static const float FH = 26.f;

    static const char* TABS[] = { "Visual", "Aim", "Misc", "About" };
    static constexpr int TC = 4;

    static float lrp(float a, float b, float t) { return a + (b-a)*t; }

    static void shadow(ImVec2 p, ImVec2 s) {
        ImDrawList* bg = ImGui::GetBackgroundDrawList();
        bg->AddRectFilled({p.x-8,p.y-8},{p.x+s.x+8,p.y+s.y+8}, IM_COL32(0,0,0,50), 16.f);
        bg->AddRectFilled({p.x-16,p.y-16},{p.x+s.x+16,p.y+s.y+16}, IM_COL32(0,0,0,25), 22.f);
    }

    // ── Visual tab ────────────────────────────────────────────────────────
    static void visual_tab(float a) {
        checkbox("Box ESP",        &cfg::esp::box,      a);
        separator(a);
        checkbox("Name",           &cfg::esp::name,     a);
        separator(a);
        checkbox("Health bar",     &cfg::esp::health,   a);
        separator(a);
        checkbox("Distance",       &cfg::esp::distance, a);
	separator(a);
	checkbox("Line",           &cfg::esp::line,     a);       
        separator(a);
        combo("Box type", &cfg::esp::box_type, {"Full","Corner"}, a);
        separator(a);
        slider("Box rounding", &cfg::esp::box_rounding, 0.f, 10.f, a, "%.0f");
        separator(a);
        colorpick("Box color",      &cfg::esp::box_col,      a);
        separator(a);
        colorpick("Name color",     &cfg::esp::name_col,     a);
        separator(a);
        colorpick("Health color",   &cfg::esp::health_col,   a);
        separator(a);
        colorpick("Distance color", &cfg::esp::distance_col, a);
	separator(a);
        colorpick("Line color",     &cfg::esp::line_col,     a);
    }

    // ── Aim tab ───────────────────────────────────────────────────────────
    static void aim_tab(float a) {
        checkbox("Aimbot",           &cfg::aim::enabled,       a);
        separator(a);
        if (cfg::aim::enabled) {
            slider("FOV",            &cfg::aim::fov,          10.f, 180.f, a, "%.0f");
            separator(a);
            slider("Smooth",         &cfg::aim::smooth,       0.0f, 1.0f,  a, "%.2f");
            separator(a);
            slider("Max Distance",   &cfg::aim::max_distance, 50.f, 500.f, a, "%.0f");
            separator(a);
            checkbox("Visible Check", &cfg::aim::visible_check, a);
            separator(a);
            combo("Target", &cfg::aim::target, {"Head", "Body"}, a);
            separator(a);
            checkbox("Show FOV",     &cfg::aim::fov_display,  a);
            separator(a);
            checkbox("Lock Line",    &cfg::aim::lock_line,    a);
            separator(a);
            checkbox("Lock Dot",     &cfg::aim::lock_dot,     a);
        }
        separator(a);
    }

    // ── Misc tab ──────────────────────────────────────────────────────────
    void misc_tab() {
        ImGui::PushFont(fontMedium);
        float a = 1.0f;   // прозрачность (можно оставить или убрать, если в scope уже есть)

        ui::widgets::checkbox("Invisible", &cfg::misc::invisible, a);
        ui::widgets::separator(a);

        ui::widgets::checkbox("No Recoil", &cfg::misc::no_recoil, a);
    
        if (cfg::misc::no_recoil) {
            ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 8 * S);
            ui::widgets::slider("Recoil Mult", &cfg::misc::no_recoil_mult, 0.0f, 0.5f, a, "%.2f");
        }

        ui::widgets::separator(a);

        ImGui::PopFont();
    }
    // ── About tab ─────────────────────────────────────────────────────────
    static void about_tab(float a) {
        button("Telegram  @dlluzr", a, []{ open_telegram(); });
        separator(a);
        button("Exit Cheat", a, []{ exit(0); });
    }

    void render() {
        bar::render();

        float dt = ImGui::GetIO().DeltaTime;
        ma = lrp(ma, bar::g_open ? 1.f : 0.f, ImClamp(12.f*dt, 0.f, 1.f));

        if (ma > 0.01f)
            ImGui::GetBackgroundDrawList()->AddRectFilled(
                {0,0},{g_sw,g_sh}, IM_COL32(0,0,0,(int)(140*ma*bar::game_alpha())));

        if (ma < 0.01f) return;

        tick();

        if (tsw) {
            ta = lrp(ta, 0.f, ImClamp(18.f*dt, 0.f, 1.f));
            if (ta < 0.05f) { tab=ttab; tsw=false; scr_tgt=scr_cur=0.f; }
        } else {
            ta = lrp(ta, 1.f, ImClamp(14.f*dt, 0.f, 1.f));
        }

        float ca = ma * ta;
        content_alpha = 1.f;

        ImGui::PushStyleVar(ImGuiStyleVar_Alpha,          ma);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 12.f);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,  {0,0});
        ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.f);
        ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0,0,0,0));

        ImGui::SetNextWindowSize({MW,MH}, ImGuiCond_Always);
        ImGui::SetNextWindowPos({(g_sw-MW)*.5f,(g_sh-MH)*.5f}, ImGuiCond_Once);

        ImGuiWindowFlags wf = ImGuiWindowFlags_NoTitleBar|ImGuiWindowFlags_NoResize|
                              ImGuiWindowFlags_NoScrollbar|ImGuiWindowFlags_NoCollapse|
                              ImGuiWindowFlags_NoMove;

        if (ImGui::Begin("##m", nullptr, wf)) {
            ImVec2 wp  = ImGui::GetWindowPos();
            ImDrawList* dl = ImGui::GetWindowDrawList();
            ImGuiIO& io    = ImGui::GetIO();
            ImVec2 mp      = io.MousePos;

            shadow(wp, {MW,MH});

            dl->AddRectFilled(wp, {wp.x+MW,wp.y+MH}, IM_COL32(18,9,28,(int)(245*ma)), 12.f);
            dl->AddRect(wp, {wp.x+MW,wp.y+MH}, IM_COL32(80,40,120,(int)(180*ma)), 12.f, 0, 1.5f);
            dl->AddRect({wp.x+1,wp.y+1},{wp.x+MW-1,wp.y+MH-1}, IM_COL32(255,255,255,(int)(10*ma)), 12.f, 0, 1.f);

            dl->AddRectFilledMultiColor(
                {wp.x+2,wp.y+2},{wp.x+MW-2,wp.y+HH},
                IM_COL32(76,40,120,(int)(200*ma)), IM_COL32(76,40,120,(int)(200*ma)),
                IM_COL32(18,9,28,0), IM_COL32(18,9,28,0));
            dl->AddLine({wp.x,wp.y+HH},{wp.x+MW,wp.y+HH}, IM_COL32(80,40,120,(int)(140*ma)));

            ImGui::PushFont(fontBold);
            dl->AddText({wp.x+14, wp.y+HH*.5f-fontBold->FontSize*.5f},
                col(clr::accent_light, ma), "SAMEONE");
            ImGui::PopFont();

            ImGui::PushFont(fontDesc);
            const char* ver = "0.39.1";
            ImVec2 vs2 = ImGui::CalcTextSize(ver);
            dl->AddText({wp.x+MW-vs2.x-12, wp.y+HH*.5f-fontDesc->FontSize*.5f},
                col(clr::text_dim, ma*0.7f), ver);
            ImGui::PopFont();

            // drag
            if (ImGui::IsMouseHoveringRect(wp,{wp.x+MW,wp.y+HH}) && ImGui::IsMouseClicked(0) && !popup()) {
                drag=true; doff={mp.x-wp.x, mp.y-wp.y};
            }
            if (drag) {
                if (ImGui::IsMouseDown(0)) {
                    ImVec2 np{mp.x-doff.x,mp.y-doff.y};
                    np.x=ImClamp(np.x,0.f,g_sw-MW);
                    np.y=ImClamp(np.y,0.f,g_sh-MH);
                    ImGui::SetWindowPos("##m",np);
                } else drag=false;
            }
            if (popup()) drag=false;

            // сайдбар
            ImVec2 sa{wp.x+2, wp.y+HH+1};
            ImVec2 sb{wp.x+SW, wp.y+MH-2};

            dl->AddRectFilled(sa, sb, IM_COL32(12,6,20,(int)(245*ma)));
            dl->AddLine({sb.x,sa.y},{sb.x,sb.y}, IM_COL32(80,40,120,(int)(120*ma)));

            float tsy = sa.y + 10.f;
            float th  = 38.f;
            float tg  = 4.f;
            float tp  = 12.f;

            for (int i = 0; i < TC; i++) {
                float ty2 = tsy + i*(th+tg);
                float tx  = sa.x + 4.f;
                float tw  = SW - 8.f;
                ImVec2 tmin{tx,ty2}, tmax{tx+tw,ty2+th};

                bool sel = (tab == i);
                bool hov = ImGui::IsMouseHoveringRect(tmin,tmax);

                float sa2 = anim("t_"+std::to_string(i), sel?1.f:0.f, 14.f);
                float ha  = anim("th_"+std::to_string(i), hov&&!sel?.3f:0.f, 14.f);

                if (sa2>0.01f) {
                    dl->AddRectFilled(tmin,tmax, IM_COL32(100,50,160,(int)(170*sa2*ma)), 6.f);
                    dl->AddRect(tmin,tmax, IM_COL32(160,100,220,(int)(100*sa2*ma)), 6.f,0,1.f);
                    dl->AddRectFilled(tmin,{tmin.x+3,tmax.y}, col(clr::accent,sa2*ma), 2.f);
                } else if (ha>0.01f) {
                    dl->AddRectFilled(tmin,tmax, IM_COL32(255,255,255,(int)(12*ha*ma)), 6.f);
                }

                ImGui::PushFont(fontMedium);
                ImVec4 ttc = anim_col("tt_"+std::to_string(i),
                    sel ? clr::accent_light : clr::text_dim, 14.f);
                float ny = ty2+(th-fontMedium->FontSize)*.5f;
                dl->AddText({tx+tp,ny}, col(ttc,ma), TABS[i]);
                ImGui::PopFont();

                if (hov && ImGui::IsMouseClicked(0) && ma>.5f && !tsw && tab!=i) {
                    ttab=i; tsw=true; close();
                }
            }

            // контент
            float cp  = 10.f;
            float sbw = 6.f;
            float sbg = 6.f;

            float csx = wp.x + SW + 1.f;
            float cex = wp.x + MW - 2.f;
            content_w = cex - csx - cp*2 - sbg - sbw;
            float csy = wp.y + HH + 1.f + cp;
            float ch  = wp.y + MH - 2.f - FH - csy - cp;

            ImVec2 cpos{csx+cp, csy};
            ImVec2 cmax{cpos.x+content_w, cpos.y+ch};

            dl->AddRectFilled({csx,wp.y+HH+1},{wp.x+MW-2,wp.y+MH-FH-2},
                IM_COL32(255,255,255,(int)(3*ma)));

            ImGui::PushStyleVar(ImGuiStyleVar_Alpha, ca);
            ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, {0,0});
            ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0,0,0,0));
            ImGui::PushClipRect(cpos, cmax, true);

            content_alpha = ta;
            ImGui::SetCursorScreenPos(cpos);
            ImGui::BeginChild("##c", {content_w, ch}, false, ImGuiWindowFlags_NoScrollbar);

            float sm = ImGui::GetScrollMaxY();
            bool chov = ImGui::IsMouseHoveringRect(cpos,cmax);
            if (chov && !popup()) {
                float wh = io.MouseWheel;
                if (wh != 0.f) scr_tgt -= wh*50.f;
            }
            scr_tgt = ImClamp(scr_tgt, 0.f, ImMax(sm,0.f));
            scr_cur = lrp(scr_cur, scr_tgt, ImClamp(16.f*dt,0.f,1.f));
            if (fabsf(scr_cur-scr_tgt)<.5f) scr_cur=scr_tgt;
            ImGui::SetScrollY(scr_cur);

            switch (tab) {
                case 0: visual_tab(ma); break;
                case 1: aim_tab(ma);    break;
                case 2: misc_tab();   break;
                case 3: about_tab(ma);  break;
            }

            sm = ImGui::GetScrollMaxY();
            scr_tgt = ImClamp(scr_tgt, 0.f, ImMax(sm,0.f));
            ImGui::EndChild();
            ImGui::PopClipRect();
            ImGui::PopStyleColor(1);
            ImGui::PopStyleVar(2);

            // ── скроллбар ────────────────────────────────────────────────
            if (sm > 0.f) {
                float sbx = cmax.x + sbg;
                float gh  = ImMax(ch*(ch/(ch+sm)), 24.f);
                float gy  = cpos.y + (ch-gh)*(scr_tgt/sm);

                // трек
                dl->AddRectFilled({sbx,cpos.y},{sbx+sbw,cmax.y},
                    IM_COL32(255,255,255,(int)(8*ma)), 2.f);
                // thumb
                dl->AddRectFilledMultiColor(
                    {sbx,gy},{sbx+sbw,gy+gh},
                    col(clr::accent,ma), col(clr::accent,ma),
                    col(clr::accent_dark,ma), col(clr::accent_dark,ma));

                // drag по скроллбару
                ImRect sbr{{sbx-16.f,cpos.y},{sbx+sbw+4.f,cmax.y}};
                static bool sbd=false; static float sbds=0.f;
                if (ImGui::IsMouseHoveringRect(sbr.Min,sbr.Max) && ImGui::IsMouseClicked(0) && !popup())
                { sbd=true; sbds=mp.y-gy; }
                if (!ImGui::IsMouseDown(0)) sbd=false;
                if (sbd && sm>0.f) {
                    float nn=ImClamp((mp.y-sbds-cpos.y)/(ch-gh),0.f,1.f);
                    scr_tgt=scr_cur=nn*sm;
                }
            }
            // футер
            float fy = wp.y + MH - FH;
            dl->AddLine({wp.x,fy},{wp.x+MW,fy}, IM_COL32(80,40,120,(int)(120*ma)));
            ImGui::PushFont(fontDesc);
            const char* ftxt = "SAMEONE  |  t.me/dlluzr";
            ImVec2 fsz = ImGui::CalcTextSize(ftxt);
            dl->AddText({wp.x+(MW-fsz.x)*.5f, fy+(FH-fontDesc->FontSize)*.5f},
                col(clr::text_dim, ma*0.6f), ftxt);
            ImGui::PopFont();

            popups();
        }
        ImGui::End();
        ImGui::PopStyleColor(1);
        ImGui::PopStyleVar(4);
    }

    void Toggle() {
        bar::g_open = !bar::g_open;
        if (!bar::g_open) { close(); }
    }
}