#pragma once

#include "world/chunk/id.h"
#include "world/chunk/block_array.h"

#include <array>

namespace voxels::world::chunk {

    class Region {
    public:
        explicit Region(const std::array<std::array<BlockArray*, 3>, 3>& arrays)
            : arrays_(arrays) {}

        [[nodiscard]] block::Block Get(int x, int y, int z) const noexcept {
            int chunk_x = (x + Id::WIDTH) >> 4;
            int chunk_z = (z + Id::WIDTH) >> 4;
            const auto* array = arrays_[chunk_x][chunk_z];
            return array->Get(x & (Id::WIDTH - 1), y, z & (Id::WIDTH - 1));
        }

        void Set(int x, int y, int z, block::Block block) noexcept {
            int chunk_x = (x + Id::WIDTH) >> 4;
            int chunk_z = (z + Id::WIDTH) >> 4;
            auto* array = arrays_[chunk_x][chunk_z];
            array->Set(x & (Id::WIDTH - 1), y, z & (Id::WIDTH - 1), block);
        }

        bool InBounds(int x, int y, int z) const noexcept {
            return y >= 0 && y < Id::HEIGHT &&
                x >= -Id::WIDTH && x < 2 * Id::WIDTH &&
                z >= -Id::WIDTH && z < 2 * Id::WIDTH;
        }

    private:
        std::array<std::array<BlockArray*, 3>, 3> arrays_;
    
    };

}
