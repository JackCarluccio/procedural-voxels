#include "world/feature/features/cactus.h"

#include "world/block/block.h"
#include "world/generation/hash.h"

namespace voxels::world::feature {

    namespace {

        int GetCactusHeight(chunk::Id id, int x, int z) noexcept {
            uint32_t hash = generation::hash::FeatureHash(x + id.GetWorldX(), z + id.GetWorldZ());
            return 1 + static_cast<int>(hash % 4);
        }

        bool CanPlaceCactusBlock(const chunk::Region& region, int x, int y, int z) noexcept {
            return region.InBounds(x, y, z)
                && region.Get(x, y, z) == block::Block::Air
                && region.Get(x + 1, y, z) == block::Block::Air
                && region.Get(x - 1, y, z) == block::Block::Air
                && region.Get(x, y, z + 1) == block::Block::Air
                && region.Get(x, y, z - 1) == block::Block::Air;
        }

    }

    bool Cactus::CanGenerate(const Params& params) const noexcept {
        auto x = params.x, y = params.y, z = params.z;
        return CanPlaceCactusBlock(params.region, x, y, z)
            && y > 0 && params.region.Get(x, y - 1, z) == block::Block::Sand;
    }

    void Cactus::Generate(Params& params) const noexcept {
        auto x = params.x, y = params.y, z = params.z;
        int height = GetCactusHeight(params.id, x, z);
        for (int i = 0; i < height; ++i) {
            if (!CanPlaceCactusBlock(params.region, x, y + i, z)) {
                break;
            }

            params.blocks.Set(x, y + i, z, block::Block::Cactus);
        }
    }

}
