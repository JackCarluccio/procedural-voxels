#pragma once

#include "world/chunk/chunk.h"
#include "world/chunk/block_array.h"

#include <array>

namespace voxels::world::chunk {

    class Region {
    public:
        explicit Region(const std::array<std::array<BlockArray*, 3>, 3>& arrays)
            : arrays_(arrays) {}

        [[nodiscard]] block::Block Get(int x, int y, int z) const noexcept {
            int chunk_x = (x + Chunk::WIDTH) >> 4;
            int chunk_z = (z + Chunk::WIDTH) >> 4;
            const auto* array = arrays_[chunk_x][chunk_z];
            return array->Get(x & (Chunk::WIDTH - 1), y, z & (Chunk::WIDTH - 1));
        }

        void Set(int x, int y, int z, block::Block block) noexcept {
            int chunk_x = (x + Chunk::WIDTH) >> 4;
            int chunk_z = (z + Chunk::WIDTH) >> 4;
            auto* array = arrays_[chunk_x][chunk_z];
            array->Set(x & (Chunk::WIDTH - 1), y, z & (Chunk::WIDTH - 1), block);
        }

        bool IsInBounds(int x, int y, int z) const noexcept {
            return y >= 0 && y < Chunk::HEIGHT &&
                x >= -Chunk::WIDTH && x < 2 * Chunk::WIDTH &&
                z >= -Chunk::WIDTH && z < 2 * Chunk::WIDTH;
        }

    private:
        std::array<std::array<BlockArray*, 3>, 3> arrays_;
    
    };

}
