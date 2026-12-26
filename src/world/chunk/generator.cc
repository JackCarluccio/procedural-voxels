#include "world/chunk/generator.h"

#include "world/biome/biome.h"
#include "world/biome/biome_data.h"
#include "world/block/block.h"
#include "world/generation/hash.h"
#include "world/generation/linear_spline.h"
#include "world/generation/perlin_noise_2d.h"
#include "world/generation/squirrel_rng.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <random>
#include <vector>

namespace voxels::world::chunk {

    namespace {

        constexpr int BASE_HEIGHT = 4;
        constexpr float CONTINENTALNESS_AMPLITUDE = 240.0f;
        generation::PerlinNoise2D continentalness_noise_sampler(1.0f / 512.0f, 6, 0.5f, 2.0f);
        generation::LinearSpline continentalness_spline({
            {-1.00f, 0.00f},
            {-0.15f, 0.40f},
            {-0.10f, 0.40f},
            { 0.10f, 0.60f},
            { 0.15f, 0.60f},
            { 1.00f, 1.00f},
        });

        generation::PerlinNoise2D temperature_noise(1.0f / 512.0f, 4, 0.5f, 2.0f);
        generation::PerlinNoise2D humidity_noise(1.0f / 256.0f, 3, 0.5f, 2.0f);

        // Generates a height map. A height of 0 corresponds to one block of terrain
        void GenerateHeightMap(Id id, uint8_t* height_map) noexcept {
            float chunk_world_x = static_cast<float>(id.GetWorldX());
            float chunk_world_z = static_cast<float>(id.GetWorldZ());
            alignas(64) float noise_map[BlockArray::SLICE_VOLUME] {};
    
            continentalness_noise_sampler.SampleMap(noise_map, chunk_world_x, chunk_world_z);

            for (int i = 0; i < BlockArray::SLICE_VOLUME; i++) {
                float noise = noise_map[i];
                int height = static_cast<int>(
                    continentalness_spline.GetValue(noise) * CONTINENTALNESS_AMPLITUDE
                ) + BASE_HEIGHT;

                height_map[i] = height;
            }
        }

        biome::Biome GetBiomeAt(Id id, int x, int z) noexcept {
            float world_x = static_cast<float>(id.GetWorldX() + x);
            float world_z = static_cast<float>(id.GetWorldZ() + z);

            float temperature = temperature_noise.Sample(world_x, world_z);
            float humidity = humidity_noise.Sample(world_x, world_z);
            biome::BiomeParameters biome_params {
                .temperature = biome::GetTemperatureEnum(temperature),
                .humidity = biome::GetHumidityEnum(humidity),
            };

            return biome::DetermineBiome(biome_params);
        }

        void GenerateBiomeMap(Id id, biome::Biome* biome_map) noexcept {
            for (int x = 0; x < Id::WIDTH; x++) {
                for (int z = 0; z < Id::WIDTH; z++) {
                    biome_map[z + x * Id::WIDTH] = GetBiomeAt(id, x, z);
                }
            }
        }
    
        void FillChunk(BlockArray& blocks, const uint8_t* height_map) noexcept {
            // Since block layout follows [y][x][z], we can fill all blocks up to the minimum terrain height with stone.
            int min_height = *std::min_element(height_map, height_map + BlockArray::SLICE_VOLUME);
            std::memset(
                blocks.Data(),
                static_cast<int>(block::Block::Stone),
                BlockArray::SLICE_VOLUME * (min_height + 1)
            );
    
            // Fill all blocks above the minimum terrain height with air.
            std::memset(
                blocks.Data() + (min_height + 1) * BlockArray::SLICE_VOLUME,
                static_cast<int>(block::Block::Air),
                (Id::HEIGHT - (min_height + 1)) * BlockArray::SLICE_VOLUME
            );

            for (int x = 0; x < Id::WIDTH; x++) {
                for (int z = 0; z < Id::WIDTH; z++) {
                    int terrainHeight = height_map[z + x * Id::WIDTH];
                    for (int y = min_height + 1; y <= terrainHeight; y++) {
                        blocks.Set(x, y, z, block::Block::Stone);
                    }
                }
            }
        }

        void DecorateSurfaceBlocks(BlockArray& blocks, const uint8_t* height_map, const biome::Biome* biome_map) noexcept {
            for (int x = 0; x < Id::WIDTH; x++) {
                for (int z = 0; z < Id::WIDTH; z++) {
                    int surface_level = height_map[z + x * Id::WIDTH];
                    block::Block surface_block = biome::GetSurfaceBlock(biome_map[z + x * Id::WIDTH]);
                    block::Block subsurface_block = biome::GetSubsurfaceBlock(biome_map[z + x * Id::WIDTH]);
                    blocks.Set(x, surface_level - 0, z, surface_block);
                    blocks.Set(x, surface_level - 1, z, subsurface_block);
                    blocks.Set(x, surface_level - 2, z, subsurface_block);
                    blocks.Set(x, surface_level - 3, z, subsurface_block);
                }
            }
        }

        std::vector<biome::Biome> GetUniqueBiomes(const biome::Biome* biome_map) noexcept {
            std::vector<biome::Biome> unique_biomes;
            for (int i = 0; i < BlockArray::SLICE_VOLUME; i++) {
                biome::Biome biome = biome_map[i];
                if (std::find(unique_biomes.begin(), unique_biomes.end(), biome) == unique_biomes.end()) {
                    unique_biomes.push_back(biome);
                }
            }

            return unique_biomes;
        }

        void DecorateFeatures(
            Region& region,
            Id id,
            BlockArray& blocks,
            const uint8_t* height_map,
            const biome::Biome* biome_map,
            const std::vector<biome::Biome>& biomes
        ) noexcept {
            generation::SquirrelRNG rng(generation::hash::ChunkHash(id.GetX(), id.GetZ()));

            for (auto biome : biomes) {
                const auto& feature_commands = biome::biome_data[static_cast<int>(biome)].feature_commands;
                for (const auto& command : feature_commands) {
                    std::poisson_distribution<int> poisson(command.average_count);
                    int count = poisson(rng);
                    for (int i = 0; i < count; i++) {
                        int x = rng() % Id::WIDTH;
                        int z = rng() % Id::WIDTH;

                        biome::Biome attempt_biome = biome_map[z + x * Id::WIDTH];
                        if (attempt_biome != biome) {
                            continue;
                        }

                        int y = height_map[z + x * Id::WIDTH] + 1;
                        feature::Params params{
                            .region = region,
                            .id = id,
                            .blocks = blocks,
                            .x = x,
                            .y = y,
                            .z = z
                        };
                        if (command.feature->CanGenerate(params)) {
                            command.feature->Generate(params);
                        }
                    }
                }
            }
        }

    }

    void Generator::Init() {
        biome::InitBiomeData();
    }

    void Generator::Shape(Id id, BlockArray& blocks) const noexcept {
        alignas(64) uint8_t height_map[BlockArray::SLICE_VOLUME];
        GenerateHeightMap(id, height_map);
        FillChunk(blocks, height_map);
    }

    void Generator::Decorate(Id id, BlockArray& blocks, Region& region) const noexcept {
        alignas(64) uint8_t height_map[BlockArray::SLICE_VOLUME];
        GenerateHeightMap(id, height_map);
        
        alignas(64) biome::Biome biome_map[BlockArray::SLICE_VOLUME];
        GenerateBiomeMap(id, biome_map);

        DecorateSurfaceBlocks(blocks, height_map, biome_map);

        const auto unique_biomes = GetUniqueBiomes(biome_map);
        DecorateFeatures(region, id, blocks, height_map, biome_map, unique_biomes);
    }

}
