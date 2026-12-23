#include "world/feature/features/tree.h"

#include "world/generation/hash.h"

#include <cmath>

namespace voxels::world::feature {

    namespace {

        int GetTrunkHeight(const chunk::Chunk& chunk, int x, int z) noexcept {
            uint32_t hash = generation::hash::FeatureHash(x + chunk.GetWorldX(), z + chunk.GetWorldZ());
            return 2 + static_cast<int>(hash % 4);
        }

    }

    bool Tree::CanGenerate(const Params& params) const noexcept {
        int height = GetTrunkHeight(params.chunk, params.x, params.z);

        // All blocks in the trunk must be air
        for (int i = 0; i < height; i++) {
            if (params.region.Get(params.x, params.y + i, params.z) != block::Block::Air) {
                return false;
            }
        }

        // All blocks in a 3x2x3 volume above the trunk must be air
        for (int dy = 0; dy < 2; dy++) {
            for (int dx = -1; dx <= 1; dx++) {
                for (int dz = -1; dz <= 1; dz++) {
                    if (params.region.Get(params.x + dx, params.y + height + dy, params.z + dz) != block::Block::Air) {
                        return false;
                    }
                }
            }
        }
        
        return true;
    }

    void Tree::Generate(Params& params) const noexcept {
        int height = GetTrunkHeight(params.chunk, params.x, params.z);

        // Build trunk
        for (int i = 0; i < height; i++) {
            params.region.Set(params.x, params.y + i, params.z, log_block_);
        }

        // Build leaves
        for (int dy = 0; dy < 3; dy++) {
            for (int dx = -2; dx <= 2; dx++) {
                for (int dz = -2; dz <= 2; dz++) {
                    if (params.region.Get(params.x + dx, params.y + height + dy, params.z + dz) != block::Block::Air) {
                        continue;
                    }

                    if (std::abs(dx) + std::abs(dz) + dy <= 3) {
                        params.region.Set(params.x + dx, params.y + height + dy, params.z + dz, leaves_block_);
                    }
                }
            }
        }
    }

}
