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

    class Chunk {
    public:
        static constexpr int WIDTH = 16;
        static constexpr int HEIGHT = 256;

        static constexpr util::AABB GetAABB(const glm::ivec2& position) noexcept {
            const glm::vec3 min = glm::vec3(position.x * WIDTH, 0.0f, position.y * WIDTH);
            const glm::vec3 max = glm::vec3((position.x + 1) * WIDTH, HEIGHT, (position.y + 1) * WIDTH);
            return util::AABB(min, max);
        }

        Chunk() = delete;
        explicit Chunk(const glm::ivec2& position, BlockArray* blocks)
            : position_(position), blocks_(blocks), stage_(Stage::Empty)
        { };

        Chunk(const Chunk&) = delete;
        Chunk& operator=(const Chunk&) = delete;
        Chunk(Chunk&&) = delete;
        Chunk& operator=(Chunk&&) = delete;

        [[nodiscard]] Stage GetStage() const noexcept { return stage_; }
        void SetStage(Stage stage) noexcept { stage_ = stage; }

        [[nodiscard]] BlockArray& GetBlockArray() noexcept { return *blocks_; }
        [[nodiscard]] const BlockArray& GetBlockArray() const noexcept { return *blocks_; }

        [[nodiscard]] glm::ivec2 GetPosition() const noexcept { return position_; }
        [[nodiscard]] int GetX() const noexcept { return position_.x; }
        [[nodiscard]] int GetZ() const noexcept { return position_.y; }
        [[nodiscard]] int GetWorldX() const noexcept { return position_.x * WIDTH; }
        [[nodiscard]] int GetWorldZ() const noexcept { return position_.y * WIDTH; }

        [[nodiscard]] std::optional<graphics::Mesh>& GetMesh() noexcept { return mesh_; }
        void SetMesh(graphics::Mesh&& mesh) noexcept { mesh_ = std::move(mesh); }
        void DeleteMesh() noexcept { mesh_.reset(); }

        [[nodiscard]] util::AABB GetAABB() const noexcept { return GetAABB(position_); }

    private:
        glm::ivec2 position_;
        BlockArray* blocks_;
        std::optional<graphics::Mesh> mesh_;
        Stage stage_;
    };

}
