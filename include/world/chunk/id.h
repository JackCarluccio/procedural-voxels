#pragma once

#include "graphics/mesh.h"
#include "util/aabb.h"
#include "world/chunk/stage.h"

#include <cstdint>
#include <optional>
#include <utility>

#include <glm/vec2.hpp>

namespace voxels::world::chunk {

    class BlockArray;

    class Id {
    public:
        static constexpr int WIDTH = 16;
        static constexpr int HEIGHT = 256;

        static constexpr util::AABB GetAABB(int x, int z) noexcept {
            auto min = glm::vec3(x * WIDTH, 0.0f, z * WIDTH);
            auto max = glm::vec3((x + 1) * WIDTH, HEIGHT, (z + 1) * WIDTH);
            return util::AABB(min, max);
        }

        explicit Id(int x, int z) : x_(x), z_(z) { }
        explicit Id(Id base, int offset_x, int offset_z)
            : x_(base.GetX() + offset_x), z_(base.GetZ() + offset_z) { }

        [[nodiscard]] bool operator==(const Id& other) const noexcept {
            return x_ == other.x_ && z_ == other.z_;
        }
        [[nodiscard]] bool operator!=(const Id& other) const noexcept {
            return !(*this == other);
        }

        [[nodiscard]] int GetX() const noexcept { return x_; }
        [[nodiscard]] int GetZ() const noexcept { return z_; }

        [[nodiscard]] int GetWorldX() const noexcept { return x_ * WIDTH; }
        [[nodiscard]] int GetWorldZ() const noexcept { return z_ * WIDTH; }

        [[nodiscard]] util::AABB GetAABB() const noexcept { return GetAABB(x_, z_); }

    private:
        int x_, z_;
        
    };

}
