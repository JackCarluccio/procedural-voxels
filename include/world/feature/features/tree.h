#pragma once

#include "world/block/block.h"
#include "world/chunk/region.h"
#include "world/feature/feature.h"

namespace voxels::world::feature {

    class Tree : public Feature {
    public:
        Tree(block::Block log_block, block::Block leaves_block)
            : log_block_(log_block), leaves_block_(leaves_block) {}

        [[nodiscard]] bool CanGenerate(const Params& params) const noexcept override;
        void Generate(Params& params) const noexcept override;

    private:
        const block::Block log_block_;
        const block::Block leaves_block_;

    };

}
