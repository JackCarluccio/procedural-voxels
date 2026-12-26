#pragma once

#include "world/feature/feature.h"

namespace voxels::world::feature {

    class MineralPile : public Feature {
    public:
        [[nodiscard]] bool CanGenerate(const Params& params) const noexcept override;
        void Generate(Params& params) const noexcept override;
    };  

}
