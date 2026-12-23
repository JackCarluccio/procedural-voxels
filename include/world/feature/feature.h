#pragma once

#include "world/chunk/chunk.h"
#include "world/chunk/region.h"

namespace voxels::world::feature {
    
    struct Params {
        chunk::Region region;
        chunk::Chunk& chunk;
        chunk::BlockArray& blocks;
        int x, y, z;
    };

    class Feature {
    public:
        virtual ~Feature() = default;

        [[nodiscard]] virtual bool CanGenerate(const Params& params) const noexcept = 0;
        virtual void Generate(Params& params) const noexcept = 0;

    };

}
