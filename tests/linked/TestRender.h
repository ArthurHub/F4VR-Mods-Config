#pragma once

#include <algorithm>
#include <array>
#include <cstdint>
#include <filesystem>
#include <string>

#include <imgui.h>

#include "ImGuiTestRender.h"
#include "model/ConfigDefinition.h"

// The panel's frames saved as .bmp files for the render tests, which are looked at and check nothing, drawn by the
// framework's rasterizer, with the images of a mod's page.
namespace test_render
{
    using namespace mods_config;

    /**
     * A pixel of an image of a mod's page, which the panel draws by the address of its pixels, read at the nearest one:
     * its color, and its opacity.
     */
    inline std::array<float, 4> sampleImage(const ImTextureID texture, const float u, const float v)
    {
        const auto& pixels = *reinterpret_cast<const model::ImagePixels*>(static_cast<std::uintptr_t>(texture));
        const auto x = static_cast<std::size_t>(std::clamp(static_cast<int>(u * pixels.width), 0, static_cast<int>(pixels.width) - 1));
        const auto y = static_cast<std::size_t>(std::clamp(static_cast<int>(v * pixels.height), 0, static_cast<int>(pixels.height) - 1));
        const auto* pixel = &pixels.rgba[(y * pixels.width + x) * 4];
        return { static_cast<float>(pixel[0]), static_cast<float>(pixel[1]), static_cast<float>(pixel[2]), pixel[3] / 255.0f };
    }

    /**
     * Saves the last frame ImGui rendered as an image by its name in the render tests' folder of the build. Returns the
     * path of its file.
     */
    inline std::string saveRender(const std::string& name)
    {
        const std::filesystem::path folder = MODS_CONFIG_TEST_OUTPUT_DIR;
        std::filesystem::create_directories(folder);
        const auto file = folder / (name + ".bmp");
        f4cf::test::saveBmp(file, f4cf::test::rasterize(*ImGui::GetDrawData(), sampleImage));
        return file.string();
    }
}
