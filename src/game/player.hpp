#pragma once

#include "game.hpp"
#include "../other/vector3.h"
#include "../other/string.h"
#include "../protect/oxorany.hpp"
#include <cmath>
#include <cstring>
#include <string>

namespace player {

    inline bool likely_ptr(uint64_t p) noexcept {
        return p > 0x10000ull && p < 0x0000FFFFFFFFFFFFull;
    }

    inline Vector3 position(uint64_t p) noexcept {
        uint64_t MovementController = rpm<uint64_t>(p + oxorany(0x98));
        if (!MovementController) return Vector3(0, 0, 0);
        uint64_t TransformData = rpm<uint64_t>(MovementController + oxorany(0xB0));
        if (!TransformData) return Vector3(0, 0, 0);
        return rpm<Vector3>(TransformData + oxorany(0x44));
    }

    inline uint64_t photon_ptr(uint64_t p) noexcept {
        return rpm<uint64_t>(p + oxorany(0x160));
    }

    template<typename T>
    inline T property(uint64_t p, const char* tag) noexcept {
        T result{};
        uint64_t PhotonPlayer = photon_ptr(p);
        if (!PhotonPlayer) return result;
        uint64_t PropertiesRegistry = rpm<uint64_t>(PhotonPlayer + oxorany(0x38));
        if (!PropertiesRegistry) return result;
        int Count = rpm<int>(PropertiesRegistry + oxorany(0x20));
        uint64_t PropertiesList = rpm<uint64_t>(PropertiesRegistry + oxorany(0x18));
        for (int i = 0; i < Count; i++) {
            uint64_t Key = rpm<uint64_t>(PropertiesList + oxorany(0x28) + oxorany(0x18) * i);
            uint64_t Value = rpm<uint64_t>(PropertiesList + oxorany(0x30) + oxorany(0x18) * i);
            if (!Key) continue;
            std::string KeyString = rpm<read_string>(Key).as_utf8();
            if (strstr(KeyString.c_str(), tag)) {
                result = rpm<T>(Value + oxorany(0x10));
                break;
            }
        }
        return result;
    }

    inline int health(uint64_t p) noexcept {
        return property<int>(p, oxorany("health"));
    }

    inline read_string name(uint64_t p) noexcept {
        uint64_t PhotonPlayer = photon_ptr(p);
        if (!PhotonPlayer) return {};
        return rpm<read_string>(rpm<uint64_t>(PhotonPlayer + oxorany(0x20)));
    }

    inline matrix view_matrix(uint64_t p) noexcept {
        uint64_t PlayerMainCamera = rpm<uint64_t>(p + oxorany(0xE8));
        if (!PlayerMainCamera) return {};
        uint64_t CameraTransform = rpm<uint64_t>(PlayerMainCamera + oxorany(0x20));
        if (!CameraTransform) return {};
        uint64_t CameraMatrix = rpm<uint64_t>(CameraTransform + oxorany(0x10));
        if (!CameraMatrix) return {};
        return rpm<matrix>(CameraMatrix + oxorany(0xF0));
    }

    // === Добавлено для Aimbot ===
    inline uint64_t biped_map(uint64_t p) noexcept {
        uint64_t view = rpm<uint64_t>(p + oxorany(0x48));
        if (likely_ptr(view)) {
            uint64_t map = rpm<uint64_t>(view + oxorany(0x48));
            if (likely_ptr(map)) return map;
        }
        return 0;
    }

    inline bool read_biped_bone(uint64_t map, uint64_t offset, const Vector3& base, Vector3& out) noexcept {
        if (!likely_ptr(map)) return false;
        uint64_t transform = rpm<uint64_t>(map + offset);
        if (!likely_ptr(transform)) return false;
        uint64_t native = rpm<uint64_t>(transform + oxorany(0x10));
        if (likely_ptr(native)) {
            out = rpm<Vector3>(native + oxorany(0x90));
            return true;
        }
        return false;
    }

    inline bool bone_position(uint64_t p, int bone_mode, const Vector3& base, Vector3& out) noexcept {
        uint64_t map = biped_map(p);
        if (!likely_ptr(map)) return false;

        if (bone_mode == 0 || bone_mode == 2) { // Head
            return read_biped_bone(map, oxorany(0x20), base, out) ||
                   read_biped_bone(map, oxorany(0x28), base, out);
        }
        if (bone_mode == 1) { // Body
            return read_biped_bone(map, oxorany(0x30), base, out) ||
                   read_biped_bone(map, oxorany(0x88), base, out);
        }
        return read_biped_bone(map, oxorany(0x20), base, out);
    }

    inline int visibility_state(uint64_t p) noexcept {
        uint64_t view = rpm<uint64_t>(p + oxorany(0x48));
        if (likely_ptr(view)) {
            return rpm<int>(view + oxorany(0xA0));
        }
        return 2;
    }
}