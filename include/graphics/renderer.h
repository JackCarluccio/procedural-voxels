#pragma once

#include "application/settings.h"
#include "graphics/scene.h"
#include "world/chunk/manager.h"

namespace voxels::world::chunk {
    class Chunk;
}

namespace voxels::graphics {

    class Renderer {
    public:
        Renderer() = default;

        Renderer(const Renderer&) = delete;
        Renderer& operator=(const Renderer&) = delete;
        Renderer(Renderer&&) = delete;
        Renderer& operator=(Renderer&&) = delete;

        void Init(const application::Settings& settings, unsigned char* texture_data);
        void Draw(const Scene& scene, world::chunk::Manager& chunk_manager);

    };

}
