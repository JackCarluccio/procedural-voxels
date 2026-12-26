#include "application/settings.h"

#include <fstream>
#include <stdexcept>

#include <json.h>

namespace voxels::application {

    Settings ReadSettingsFile(const std::filesystem::path& file_path) {
        std::ifstream file(file_path);
        if (!file.is_open()) {
            throw std::runtime_error("Failed to open application settings file (" + file_path.string() + ")");
        }

        Settings settings;
        auto document = nlohmann::json::parse(file);

        try {
            auto user_settings = document.at("user_settings");
            settings.user_settings.camera_fov = user_settings.at("camera_fov");
            settings.user_settings.camera_speed = user_settings.at("camera_speed");
            settings.user_settings.camera_sensitivity = user_settings.at("camera_sensitivity");
            settings.user_settings.world_radius = user_settings.at("world_radius");
        } catch (const nlohmann::json::exception& e) {
            throw std::runtime_error("Failed to parse application settings file (" + file_path.string() + "): " + std::string{e.what()});
        }

        return settings;
    }

}
