#pragma once

#include <vde/api/SceneAuthoring.h>

#include <cmath>
#include <cstddef>
#include <initializer_list>
#include <limits>
#include <stdexcept>
#include <string>

namespace vde::detail {

[[noreturn]] inline void authoringError(const std::string& source, const std::string& path,
                                        const std::string& message) {
    throw std::runtime_error(source + ": " + path + ": " + message);
}

inline void validateVector(glm::vec2 value, const std::string& source, const std::string& path) {
    if (!std::isfinite(value.x) || !std::isfinite(value.y)) {
        authoringError(source, path, "expected finite XY components");
    }
}

inline void validateColor(const Color& color, const std::string& source, const std::string& path) {
    for (float value : {color.r, color.g, color.b, color.a}) {
        if (!std::isfinite(value) || value < 0.0f || value > 1.0f) {
            authoringError(source, path, "expected finite RGBA components in [0, 1]");
        }
    }
}

inline void validateSpriteOptions(const SpriteOptions& options, const std::string& source,
                                  const std::string& path) {
    validateVector(options.position, source, path + ".position");
    validateVector(options.size, source, path + ".size");
    if (options.size.x <= 0.0f || options.size.y <= 0.0f) {
        authoringError(source, path + ".size", "width and height must be positive");
    }
    validateColor(options.color, source, path + ".color");
}

inline void validateTextOptions(const TextOptions& options, const std::string& source,
                                const std::string& path, bool flattenedStyle = false) {
    const auto stylePath = path + (flattenedStyle ? "." : ".style.");
    validateVector(options.position, source, path + ".position");
    validateVector(options.anchor, source, path + ".anchor");
    if (options.anchor.x < 0.0f || options.anchor.x > 1.0f || options.anchor.y < 0.0f ||
        options.anchor.y > 1.0f) {
        authoringError(source, path + ".anchor", "components must be in [0, 1]");
    }
    if (!options.font) {
        authoringError(source, path + ".font", "font must not be null");
    }
    validateColor(options.style.color, source, stylePath + "color");
    if (options.style.pixelScale < 1) {
        authoringError(source, stylePath + "pixelScale", "must be positive");
    }
    if (options.style.letterSpacing < 0) {
        authoringError(source, stylePath + "letterSpacing", "must be nonnegative");
    }
    if (!std::isfinite(options.height) || options.height < 0.0f) {
        authoringError(source, path + ".height", "must be finite and nonnegative");
    }
    if (!std::isfinite(options.maxWidth) || options.maxWidth < 0.0f ||
        (options.maxWidth > 0.0f && options.height == 0.0f)) {
        authoringError(source, path + ".maxWidth",
                       "must be finite and nonnegative; a positive limit requires positive height");
    }
    // The bitmap renderer uses signed int dimensions and cell widths.
    const double cellWidth =
        (static_cast<double>(options.font->glyphWidth()) + options.style.letterSpacing) *
        options.style.pixelScale;
    const double textureHeight =
        static_cast<double>(options.font->glyphHeight()) * options.style.pixelScale;
    const double textureWidth = static_cast<double>(options.text.size()) * cellWidth;
    constexpr double maxDimension = std::numeric_limits<int>::max();
    if (cellWidth > maxDimension || textureHeight > maxDimension || textureWidth > maxDimension ||
        static_cast<long double>(textureWidth) * textureHeight * 4.0L >
            static_cast<long double>(std::numeric_limits<size_t>::max())) {
        authoringError(source, path + ".text", "text dimensions exceed renderer limits");
    }
}

}  // namespace vde::detail
