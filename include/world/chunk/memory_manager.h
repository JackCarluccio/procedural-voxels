#pragma once

#include <cstddef>
#include <vector>

// #include "world/block/block.h"
#include "world/chunk/block_array.h"

namespace voxels::world::chunk {

    class MemoryManager {
    public:
        MemoryManager();
        ~MemoryManager();

        MemoryManager(const MemoryManager&) = delete;
        MemoryManager& operator=(const MemoryManager&) = delete;
        MemoryManager(MemoryManager&&) noexcept;
        MemoryManager& operator=(MemoryManager&&) noexcept;

        BlockArray* GetBlockArray() noexcept;
        void ReturnBlockArray(BlockArray* block_array) noexcept;
    
    private:
        std::byte* base_pointer_ = nullptr;
        std::byte* stack_pointer_ = nullptr;
        std::vector<std::byte*> free_pointers_;

        void Release() noexcept;

        std::byte* CommitMoreMemory() noexcept;
    };

}
