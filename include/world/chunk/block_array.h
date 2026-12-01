#pragma once

#include "world/block/block.h"
#include "world/chunk/chunk.h"

namespace voxels::world::chunk {

    class BlockArray {
    public:
        using iterator = block::Block*;
        using const_iterator = const block::Block*;

        static constexpr int STRIDE_Z = 1;
        static constexpr int STRIDE_X = Chunk::WIDTH;
        static constexpr int STRIDE_Y = Chunk::WIDTH * Chunk::WIDTH;

        static constexpr int SLICE_VOLUME = Chunk::WIDTH * Chunk::WIDTH;
        static constexpr int VOLUME = Chunk::WIDTH * Chunk::WIDTH * Chunk::HEIGHT;

        static constexpr int Index(int x, int y, int z) noexcept {
            return z * STRIDE_Z + x * STRIDE_X + y * STRIDE_Y;
        }

        [[nodiscard]] block::Block& operator[](int index) noexcept { return blocks_[index]; }
        [[nodiscard]] const block::Block& operator[](int index) const noexcept { return blocks_[index]; }

        [[nodiscard]] block::Block Get(int index) const noexcept { return blocks_[index]; }
        [[nodiscard]] block::Block Get(int x, int y, int z) const noexcept { return Get(Index(x, y, z)); }

        void Set(int index, block::Block block) noexcept { blocks_[index] = block; }
        void Set(int x, int y, int z, block::Block block) noexcept { Set(Index(x, y, z), block); }

        [[nodiscard]] block::Block* Data() noexcept { return blocks_; }
        [[nodiscard]] const block::Block* Data() const noexcept { return blocks_; }

        [[nodiscard]] iterator begin() noexcept { return blocks_; }
        [[nodiscard]] iterator end() noexcept { return blocks_ + VOLUME; }

        [[nodiscard]] const_iterator begin() const noexcept { return blocks_; }
        [[nodiscard]] const_iterator end() const noexcept { return blocks_ + VOLUME; }

        [[nodiscard]] const_iterator cbegin() const noexcept { return blocks_; }
        [[nodiscard]] const_iterator cend() const noexcept { return blocks_ + VOLUME; }

    private:
        alignas(64) block::Block blocks_[VOLUME];

    };

}
