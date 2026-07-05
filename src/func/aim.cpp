#include "aim.hpp"
#include "../game/game.hpp"
#include "../game/math.hpp"
#include "../game/player.hpp"
#include "../ui/cfg.hpp"
#include "../protect/oxorany.hpp"
#include "imgui.h"
#include <cmath>

namespace {
    static float fov_radius_px(float fov_deg, float screen_h) {
        if (screen_h <= 0.f) return 0.f;
        float rad = fov_deg * 0.5f * (3.14159265f / 180.f);
        return (screen_h * 0.5f) * std::tan(rad);
    }

    static bool is_valid_target(uint64_t player, uint64_t local) {
        if (!player || player == local) return false;
        int health = player::health(player);
        if (health <= 0 || health > 150) return false;

        uint8_t team1 = rpm<uint8_t>(local + oxorany(0x79));
        uint8_t team2 = rpm<uint8_t>(player + oxorany(0x79));
        if (team1 == team2) return false;

        return true;
    }
}

void aim::run() {
    if (!cfg::aim::enabled) return;

    uint64_t pm = get_player_manager();
    if (!pm) return;

    uint64_t local = rpm<uint64_t>(pm + oxorany(0x70));
    if (!local) return;

    matrix vm = player::view_matrix(local);
    Vector3 local_pos = player::position(local);

    uint64_t list = rpm<uint64_t>(pm + oxorany(0x28));
    if (!list) return;

    int count = rpm<int>(list + oxorany(0x20));
    if (count <= 0 || count > 64) return;

    uint64_t buffer = rpm<uint64_t>(list + oxorany(0x18));
    if (!buffer) return;

    ImVec2 center(g_sw * 0.5f, g_sh * 0.5f);
    float best_dist = 99999.f;
    Vector3 best_target{};

    for (int i = 0; i < count; i++) {
        uint64_t p = rpm<uint64_t>(buffer + oxorany(0x30) + oxorany(0x18) * i);
        if (!is_valid_target(p, local)) continue;

        Vector3 pos = player::position(p);
        if (pos.x == 0 && pos.y == 0 && pos.z == 0) continue;

        float dist = calculate_distance(pos, local_pos);
        if (dist > cfg::aim::max_distance) continue;

        Vector3 head{};
        if (!player::bone_position(p, 0, pos, head)) {
            head = Vector3(pos.x, pos.y + 1.67f, pos.z);
        }

        ImVec2 screen;
        if (!world_to_screen(head, vm, screen)) continue;

        float dx = screen.x - center.x;
        float dy = screen.y - center.y;
        float d = std::sqrt(dx*dx + dy*dy);

        if (d < best_dist && d < fov_radius_px(cfg::aim::fov, g_sh)) {
            best_dist = d;
            best_target = head;
        }
    }

    if (best_dist == 99999.f) return;

    // Silent Aim — корректируем направление выстрела
    uint64_t aim_ctrl = rpm<uint64_t>(local + oxorany(0x80));
    if (!aim_ctrl) return;

    uint64_t aiming_data = rpm<uint64_t>(aim_ctrl + oxorany(0x90));
    if (!aiming_data) return;

    Vector3 cam_pos = Vector3(local_pos.x, local_pos.y + 1.67f, local_pos.z);

    float dx = best_target.x - cam_pos.x;
    float dy = best_target.y - cam_pos.y;
    float dz = best_target.z - cam_pos.z;
    float dist = std::sqrt(dx*dx + dy*dy + dz*dz);
    if (dist < 0.01f) return;

    const float rad2deg = 57.2957795f;
    float pitch = -std::asin(dy / dist) * rad2deg;
    float yaw = std::atan2(dx, dz) * rad2deg;

    wpm<float>(aiming_data + oxorany(0x18), pitch);
    wpm<float>(aiming_data + oxorany(0x1C), yaw);
}

void aim::draw_fov(ImDrawList* draw, float sw, float sh) {
    if (!draw || !cfg::aim::enabled || !cfg::aim::fov_display) return;
    float radius = fov_radius_px(cfg::aim::fov, sh);
    draw->AddCircle(ImVec2(sw*0.5f, sh*0.5f), radius, IM_COL32(255,255,255,90), 64, 1.5f);
}