#pragma once

#include "graphics/camera.h"
#include "util/sliding_grid.h"
#include "world/chunk/generator.h"
#include "world/chunk/id.h"
#include "world/chunk/memory_manager.h"
#include "world/chunk/mesher.h"
#include "world/chunk/queue.h"
#include "world/chunk/region.h"

#include <memory>
#include <optional>
#include <vector>

#include <glm/glm.hpp>
#include <glm/vec2.hpp>

namespace voxels::graphics {
    class Camera;
}

namespace voxels::world::chunk {

    class Manager {
    public:
        explicit Manager(const graphics::Camera* camera, int world_radius) noexcept;

        Manager(Manager&&) = delete;
        Manager& operator=(Manager&&) = delete;

        void Init() noexcept;
        void Update(const glm::vec3& player_position) noexcept;

        [[nodiscard]] bool WithinSquareBounds(int x, int y) const noexcept {
            return std::abs(focus_.x - x) <= world_radius_ && std::abs(focus_.y - y) <= world_radius_;
        }

        [[nodiscard]] bool Exists(int x, int y) const noexcept {
            return WithinSquareBounds(x, y) && stages_.Get(x, y) != Stage::Empty;
        }

        [[nodiscard]] Region GetRegion(int x, int y) noexcept;
        [[nodiscard]] Region GetRegion(Id id) noexcept { return GetRegion(id.GetX(), id.GetZ()); };
        [[nodiscard]] const Region GetRegion(int x, int y) const noexcept { return GetRegion(x, y); }
        [[nodiscard]] const Region GetRegion(Id id) const noexcept { return GetRegion(id.GetX(), id.GetZ()); }

        [[nodiscard]] auto MeshesBegin() noexcept { return meshes_.begin(); }
        [[nodiscard]] auto MeshesEnd() noexcept { return meshes_.end(); }

        [[nodiscard]] Id IndexToId(std::size_t index, glm::ivec2 focus) const noexcept {
            int min_x = focus.x - world_radius_;
            int min_z = focus.y - world_radius_;
            return Id{
                min_x + static_cast<int>(stages_.Wrap(static_cast<int>(stages_.GetIndexX(index)) - min_x)),
                min_z + static_cast<int>(stages_.Wrap(static_cast<int>(stages_.GetIndexY(index)) - min_z))
            };
        };
        [[nodiscard]] Id IndexToId(std::size_t index) const noexcept {
            return IndexToId(index, focus_);
        }

    private:
        int world_radius_;
        glm::ivec2 focus_;

        util::SlidingGrid<Stage, 64> stages_;
        util::SlidingGrid<BlockArray*, 64> block_arrays_;
        util::SlidingGrid<std::optional<graphics::Mesh>, 64> meshes_;

        std::vector<Id> chunks_to_decorate_;
        std::vector<Id> chunks_to_mesh_;

        MemoryManager memory_manager_;
        Generator generator_;
        Mesher mesher_;
        Queue queue_;

        [[nodiscard]] Stage GetStage(Id id) const noexcept { return stages_.Get(id.GetX(), id.GetZ()); }
        void SetStage(Id id, Stage stage) noexcept { stages_.Set(id.GetX(), id.GetZ(), stage); }

        [[nodiscard]] BlockArray& GetBlockArray(Id id) noexcept { return *block_arrays_.Get(id.GetX(), id.GetZ()); }
        void SetBlockArray(Id id, BlockArray* block_array) noexcept { block_arrays_.Set(id.GetX(), id.GetZ(), block_array); }

        [[nodiscard]] std::optional<graphics::Mesh>& GetMesh(Id id) noexcept { return meshes_.Get(id.GetX(), id.GetZ()); }
        [[nodiscard]] const std::optional<graphics::Mesh>& GetMesh(Id id) const noexcept { return meshes_.Get(id.GetX(), id.GetZ()); }
        void SetMesh(Id id, std::optional<graphics::Mesh>&& mesh) noexcept { meshes_.Set(id.GetX(), id.GetZ(), std::move(mesh)); }

        void CreateChunks() noexcept;
        void GenerateChunk(Id id) noexcept;
        void ShapeChunk(Id id) noexcept;
        void DecorateChunk(Id id) noexcept;
        void MeshChunk(Id id) noexcept;

        [[nodiscard]] bool IsDecoratable(Id id) const noexcept;
        [[nodiscard]] bool IsMeshable(Id id) const noexcept;
        
        void DeleteChunks(const glm::ivec2& old_focus, const glm::ivec2& new_focus) noexcept;
        void DeleteChunk(Id id) noexcept;
        void RemoveChunkFromDecorateQueue(Id id) noexcept;
        void RemoveChunkFromMeshQueue(Id id) noexcept;
        void DowngradeNeighbors(Id id, Stage max_stage) noexcept;
        bool Downgrade(Id id, Stage max_stage) noexcept;
    };

}
