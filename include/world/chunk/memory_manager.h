#pragma once

#include <cstddef>
#include <vector>

#include "world/block/block.h"

namespace voxels::world::chunk {

    class MemoryManager {
    public:
        MemoryManager();
        ~MemoryManager();

        MemoryManager(const MemoryManager&) = delete;
        MemoryManager& operator=(const MemoryManager&) = delete;
        MemoryManager(MemoryManager&&) noexcept;
        MemoryManager& operator=(MemoryManager&&) noexcept;

        block::Block* GetBlockArray() noexcept;
        void ReturnBlockArray(block::Block* block_array) noexcept;
    
    private:
        std::byte* base_pointer_ = nullptr;
        std::byte* stack_pointer_ = nullptr;
        std::vector<std::byte*> free_pointers_;

        void Release() noexcept;

        std::byte* CommitMoreMemory() noexcept;
    };

}
