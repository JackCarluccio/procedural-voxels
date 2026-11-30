#include "world/chunk/memory_manager.h"

#include "world/chunk/chunk.h"
#include "application/platform.h"

#include <iostream>
#include <system_error>

#if defined(PLATFORM_WINDOWS)
    #include <errhandlingapi.h>
    #include <memoryapi.h>
#else
    #include <cerrno>
    #include <sys/mman.h>
#endif

namespace voxels::world::chunk {

    namespace {
    
        // Size of memory region to reserve. Should be larger than theoretical maximum chunk-memory usage.
        // Very large sizes are fine - memory allocation is only done when chunks request it.
        constexpr std::size_t REGION_SIZE = 1ull << 40;
        // How many block arrays worth of memory to commit at once.
        // Higher values reduce syscall overhead, but increase runtime cost when committing memory.
        constexpr std::size_t COMMIT_MULTIPLE = 16;

        constexpr std::size_t BLOCK_ARRAY_SIZE = Chunk::CHUNK_VOLUME * sizeof(block::Block);
    
    }
    
    MemoryManager::MemoryManager() {
        #if defined(PLATFORM_WINDOWS)
            void* base = VirtualAlloc(nullptr, REGION_SIZE, MEM_RESERVE, PAGE_NOACCESS);
            if (base == nullptr) {
                throw std::system_error(GetLastError(), std::system_category(), "MemoryManager: Failed to map memory");
            }
        #else
            // Reserve a large region of virtual memory. No page tables will be allocated and therefore consumes no physical memory
            void* base = mmap(nullptr, REGION_SIZE, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
            if (base == MAP_FAILED) {
                throw std::system_error(errno, std::system_category(), "MemoryManager: Failed to map memory");
            }

            #if defined(MADV_HUGEPAGE)
                // Huge pages can largely reduce number of TLB entries and therefore misses, but support is not guaranteed
                madvise(base, REGION_SIZE, MADV_HUGEPAGE);
            #endif
        #endif

        base_pointer_ = stack_pointer_ = reinterpret_cast<std::byte*>(base);
    }

    MemoryManager::~MemoryManager() {
        Release();
    }

    MemoryManager::MemoryManager(MemoryManager&& other) noexcept
        : base_pointer_(other.base_pointer_),
          stack_pointer_(other.stack_pointer_),
          free_pointers_(std::move(other.free_pointers_))
    {
        other.base_pointer_ = nullptr;
        other.stack_pointer_ = nullptr;
    }

    MemoryManager& MemoryManager::operator=(MemoryManager&& other) noexcept {
        if (this == &other) {
            return *this;
        }

        if (base_pointer_ != nullptr) {
            Release();
        }

        base_pointer_ = other.base_pointer_;
        stack_pointer_ = other.stack_pointer_;
        free_pointers_ = std::move(other.free_pointers_);

        other.base_pointer_ = nullptr;
        other.stack_pointer_ = nullptr;

        return *this;
    }

    block::Block* MemoryManager::GetBlockArray() noexcept {
        std::byte* ptr;
        if (!free_pointers_.empty()) [[likely]] {
            ptr = free_pointers_.back();
            free_pointers_.pop_back();
        } else [[unlikely]] {
            ptr = CommitMoreMemory();
        }

        return reinterpret_cast<block::Block*>(ptr);
    }

    void MemoryManager::ReturnBlockArray(block::Block* block_array) noexcept {
        free_pointers_.push_back(reinterpret_cast<std::byte*>(block_array));
    }

    void MemoryManager::Release() noexcept {
        if (base_pointer_ == nullptr) {
            return;
        }

        #if defined(_WIN32)
            VirtualFree(base_pointer_, 0, MEM_RELEASE);
        #else
            munmap(base_pointer_, REGION_SIZE);
        #endif

        base_pointer_ = nullptr;
    }

    std::byte* MemoryManager::CommitMoreMemory() noexcept {
        std::byte* ptr = stack_pointer_;
        #if defined(PLATFORM_WINDOWS)
            auto result = VirtualAlloc(ptr, BLOCK_ARRAY_SIZE * COMMIT_MULTIPLE, MEM_COMMIT, PAGE_READWRITE);
            if (result == nullptr) [[unlikely]] {
                #ifndef NDEBUG
                    std::error_code ec(GetLastError(), std::system_category());
                    std::cerr << "MemoryManager: Failed to commit memory: " << ec.message() << std::endl;
                #endif
                return nullptr;
            }
        #else
            auto result = mprotect(ptr, BLOCK_ARRAY_SIZE * COMMIT_MULTIPLE, PROT_READ | PROT_WRITE);
            if (result != 0) [[unlikely]] {
                #ifndef NDEBUG
                    std::error_code ec(errno, std::system_category());
                    std::cerr << "MemoryManager: Failed to commit memory: " << ec.message() << std::endl;
                #endif
                return nullptr;
            }

            // Advise the kernel to populate the pages with physical memory.
            // This avoids multiple page faults when accessing the memory for the first time.
            #if defined(MADV_POPULATE_WRITE)
                auto madvise_result = madvise(ptr, BLOCK_ARRAY_SIZE * COMMIT_MULTIPLE, MADV_POPULATE_WRITE);
                if (madvise_result != 0) [[unlikely]] {
                    #ifndef NDEBUG
                        std::error_code ec(errno, std::system_category());
                        std::cerr << "MemoryManager: Failed to commit memory: " << ec.message() << std::endl;
                    #endif
                    return nullptr;
                }
            #endif
        #endif

        stack_pointer_ += BLOCK_ARRAY_SIZE * COMMIT_MULTIPLE;

        // Add all new free pointers in reverse order (lower pointers popped first)
        for (int i = COMMIT_MULTIPLE - 1; i > 0; i--) {
            free_pointers_.push_back(ptr + BLOCK_ARRAY_SIZE * i);
        }

        return ptr;
    }

}
