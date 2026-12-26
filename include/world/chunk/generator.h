#pragma once

#include "world/chunk/block_array.h"
#include "world/chunk/id.h"
#include "world/chunk/region.h"

namespace voxels::world::chunk {

    class Generator {
    public:
        Generator() = default;

        Generator(const Generator&) = delete;
        Generator& operator=(const Generator&) = delete;
        Generator(Generator&&) = delete;
        Generator& operator=(Generator&&) = delete;

        void Init();

        void Shape(Id id, BlockArray& block_array) const noexcept;
        void Decorate(Id id, BlockArray& block_array, Region& region) const noexcept;
    };

}
