#pragma once

#include <filesystem>

namespace voxels::application {

    struct AppSettings { };

    struct UserSettings {
        bool vsync;

        float camera_fov;
        float camera_speed;
        float camera_sensitivity;

        int world_radius;
    };

    struct Settings {
        AppSettings app_settings;
        UserSettings user_settings;
    };

    extern Settings ReadSettingsFile(const std::filesystem::path& file_path);

}
