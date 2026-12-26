#include "world/chunk/manager.h"

#include "graphics/camera.h"
#include "world/chunk/stage.h"

#include <algorithm>
#include <cmath>
#include <tuple>
#include <utility>

#include <glm/vec2.hpp>

namespace {

    constexpr int OPERATIONS_PER_UPDATE = 128;

    constexpr glm::ivec2 CHUNK_OFFSETS[8] = {
        glm::ivec2( 1,  0),
        glm::ivec2( 1,  1),
        glm::ivec2( 0,  1),
        glm::ivec2(-1,  1),
        glm::ivec2(-1,  0),
        glm::ivec2(-1, -1),
        glm::ivec2( 0, -1),
        glm::ivec2( 1, -1),
    };

}

namespace voxels::world::chunk {

    Manager::Manager(const graphics::Camera* camera, int world_radius) noexcept
        : world_radius_(world_radius),
        stages_(world_radius * 2 + 1, Stage::Empty),
        block_arrays_(world_radius * 2 + 1),
        meshes_(world_radius * 2 + 1),
        generator_(),
        mesher_(),
        queue_(world_radius, camera)
    { }

    void Manager::Init() noexcept {
        generator_.Init();
    }

    void Manager::Update(const glm::vec3& player_position) noexcept {
        const glm::ivec2 new_focus = glm::ivec2(
            static_cast<int>(std::floor(player_position.x / Id::WIDTH)),
            static_cast<int>(std::floor(player_position.z / Id::WIDTH))
        );

        queue_.Update(new_focus);
        DeleteChunks(focus_, new_focus);
        CreateChunks();

        focus_ = new_focus;
    }

    Region Manager::GetRegion(int x, int y) noexcept {
        return Region({{
            {{
                block_arrays_.Get(x - 1, y - 1),
                block_arrays_.Get(x - 1, y    ),
                block_arrays_.Get(x - 1, y + 1),
            }},
            {{
                block_arrays_.Get(x    , y - 1),
                block_arrays_.Get(x    , y    ),
                block_arrays_.Get(x    , y + 1),
            }},
            {{
                block_arrays_.Get(x + 1, y - 1),
                block_arrays_.Get(x + 1, y    ),
                block_arrays_.Get(x + 1, y + 1),
            }},
        }});
    }

    void Manager::CreateChunks() noexcept {
        int operations = 0;
        while (operations < OPERATIONS_PER_UPDATE) {
            if (!chunks_to_mesh_.empty()) {
                Id id = chunks_to_mesh_.back();
                chunks_to_mesh_.pop_back();
                operations++;
                MeshChunk(id);
            } else if (!chunks_to_decorate_.empty()) {
                Id id = chunks_to_decorate_.back();
                chunks_to_decorate_.pop_back();
                operations++;
                DecorateChunk(id);
            } else if (!queue_.IsEmpty()) {
                do {
                    // Checking if the chunk exists now spreads out the cost of
                    // checking all chunks when the queue is updated over multiple frames
                    glm::ivec2 position = queue_.Pop();
                    if (Exists(position.x, position.y)) {
                        continue;
                    }

                    operations++;
                    GenerateChunk(Id{position.x, position.y});
                    break;
                } while (!queue_.IsEmpty());
            } else {
                break;
            }
        }
    }

    void Manager::GenerateChunk(Id id) noexcept {
        SetStage(id, Stage::Empty);
        SetBlockArray(id, memory_manager_.GetBlockArray());
        ShapeChunk(id);
    }

    void Manager::ShapeChunk(Id id) noexcept {
        generator_.Shape(id, GetBlockArray(id));
        SetStage(id, Stage::Shaped);

        if (IsDecoratable(id)) {
            chunks_to_decorate_.push_back(id);
        }

        // Now that this chunk is shaped, some if its neighbors may be decoratable
        for (const auto& offset : CHUNK_OFFSETS) {
            bool within_bounds = WithinSquareBounds(id.GetX() + offset.x, id.GetZ() + offset.y);
            bool decoratable = IsDecoratable(Id{id, offset.x, offset.y});
            if (within_bounds && decoratable) {
                chunks_to_decorate_.push_back(Id{id, offset.x, offset.y});
            }
        }
    }

    void Manager::DecorateChunk(Id id) noexcept {
        Region region = GetRegion(id);
        generator_.Decorate(id, GetBlockArray(id), region);
        SetStage(id, Stage::Decorated);

        if (IsMeshable(id)) {
            chunks_to_mesh_.push_back(id);
        }

        // Now that this chunk is decorated, some if its neighbors may be meshable
        for (const auto& offset : CHUNK_OFFSETS) {
            bool within_bounds = WithinSquareBounds(id.GetX() + offset.x, id.GetZ() + offset.y);
            bool meshable = IsMeshable(Id{id, offset.x, offset.y});
            if (within_bounds && meshable) {
                chunks_to_mesh_.push_back(Id{id, offset.x, offset.y});
            }
        }
    }

    void Manager::MeshChunk(Id id) noexcept {
        Region region = GetRegion(id);
        SetMesh(id, mesher_.CreateMesh(GetBlockArray(id), region));
        SetStage(id, Stage::Meshed);
    }

    bool Manager::IsDecoratable(Id id) const noexcept {
        if (GetStage(id) != Stage::Shaped) {
            return false;
        }

        for (const auto& offset : CHUNK_OFFSETS) {
            if (GetStage(Id{id, offset.x, offset.y}) < Stage::Shaped) {
                return false;
            }
        }

        return true;
    }

    bool Manager::IsMeshable(Id id) const noexcept {
        if (GetStage(id) != Stage::Decorated) {
            return false;
        }

        for (const auto& offset : CHUNK_OFFSETS) {
            if (GetStage(Id{id, offset.x, offset.y}) < Stage::Decorated) {
                return false;
            }
        }

        return true;
    }

    void Manager::DeleteChunks(const glm::ivec2& old_focus, const glm::ivec2& new_focus) noexcept {
        if (old_focus == new_focus) {
            return;
        }

        for (int i = 0; i < static_cast<int>(stages_.GetSize()); i++) {
            if (stages_.Get(i) == Stage::Empty) {
                continue;
            }

            Id id = IndexToId(i, old_focus);
            int distance_x = id.GetX() - new_focus.x;
            int distance_z = id.GetZ() - new_focus.y;
            int distance_squared = distance_x * distance_x + distance_z * distance_z;
            if (distance_squared > world_radius_ * world_radius_) {
                DeleteChunk(id);
            }
        }
    }

    void Manager::DeleteChunk(Id id) noexcept {
        RemoveChunkFromDecorateQueue(id);
        RemoveChunkFromMeshQueue(id);
        DowngradeNeighbors(id, Stage::Shaped);
        memory_manager_.ReturnBlockArray(&GetBlockArray(id));
        SetStage(id, Stage::Empty);
    }

    void Manager::RemoveChunkFromDecorateQueue(Id id) noexcept {
        auto it = std::ranges::find(chunks_to_decorate_, id);
        if (it != chunks_to_decorate_.end()) {
            chunks_to_decorate_.erase(it);
        }
    }

    void Manager::RemoveChunkFromMeshQueue(Id id) noexcept {
        auto it = std::ranges::find(chunks_to_mesh_, id);
        if (it != chunks_to_mesh_.end()) {
            chunks_to_mesh_.erase(it);
        }
    }

    void Manager::DowngradeNeighbors(Id id, Stage max_stage) noexcept {
        for (const auto& offset : CHUNK_OFFSETS) {
            if (!WithinSquareBounds(id.GetX() + offset.x, id.GetZ() + offset.y)) {
                continue;
            }

            auto neighbor_id = Id{id, offset.x, offset.y};
            bool downgraded = Downgrade(neighbor_id, max_stage);
            if (downgraded) {
                DowngradeNeighbors(neighbor_id, NextStage(max_stage));
            }
        }
    }

    bool Manager::Downgrade(Id id, Stage max_stage) noexcept {
        Stage stage = GetStage(id);

        // If Downgrade() is called on a chunk, its because one of its 8 neighbors have been downgraded.
        // That means this chunk no longer meets the requirements to advance to its next stage.
        // So, remove it from any processing queues regardless if we're actually downgrading this chunk
        if (stage == Stage::Decorated) {
            RemoveChunkFromMeshQueue(id);
        } else if (stage == Stage::Shaped) {
            RemoveChunkFromDecorateQueue(id);
        }

        if (stage <= max_stage) {
            return false;
        }

        GetMesh(id).reset(); // Safe to call regardless if the mesh exists

        if (max_stage < Stage::Decorated) {
            // Remove decorations by re-shaping the id
            generator_.Shape(id, GetBlockArray(id));
        }

        SetStage(id, max_stage);
        return true;
    }

}
