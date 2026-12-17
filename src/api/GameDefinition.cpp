#include <vde/api/GameDefinition.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <initializer_list>
#include <iterator>
#include <limits>
#include <string>
#include <unordered_set>
#include <utility>
#include <vector>

#include "SceneAuthoringValidation.h"
#include <nlohmann/json.hpp>

namespace vde {
namespace {

using Json = nlohmann::json;

void checkObject(const Json& value, const std::string& source, const std::string& path) {
    if (!value.is_object()) {
        detail::authoringError(source, path, "expected an object");
    }
}

void checkFields(const Json& value, std::initializer_list<std::string_view> allowed,
                 const std::string& source, const std::string& path) {
    checkObject(value, source, path);
    for (const auto& [key, unused] : value.items()) {
        if (std::ranges::find(allowed, key) == allowed.end()) {
            auto fieldPath = path;
            fieldPath += '.';
            fieldPath += key;
            detail::authoringError(source, fieldPath, "unknown field");
        }
    }
}

double readNumber(const Json& value, const std::string& source, const std::string& path) {
    if (!value.is_number()) {
        detail::authoringError(source, path, "expected a number");
    }
    const double result = value.get<double>();
    if (!std::isfinite(result)) {
        detail::authoringError(source, path, "expected a finite number");
    }
    return result;
}

float checkedFloat(double result, const std::string& source, const std::string& path) {
    if (result < -std::numeric_limits<float>::max() || result > std::numeric_limits<float>::max()) {
        detail::authoringError(source, path, "number exceeds finite float range");
    }
    const auto converted = static_cast<float>(result);
    if (result != 0.0 && converted == 0.0f) {
        detail::authoringError(source, path, "nonzero number underflows float range");
    }
    return converted;
}

float readFloat(const Json& value, const std::string& source, const std::string& path) {
    return checkedFloat(readNumber(value, source, path), source, path);
}

int checkedInteger(double value, const std::string& source, const std::string& path) {
    if (std::trunc(value) != value || value < std::numeric_limits<int>::min() ||
        value > std::numeric_limits<int>::max()) {
        detail::authoringError(source, path, "expected an exact integer in int range");
    }
    return static_cast<int>(value);
}

std::string readString(const Json& value, const std::string& source, const std::string& path) {
    if (!value.is_string()) {
        detail::authoringError(source, path, "expected a string");
    }
    return value.get<std::string>();
}

glm::vec2 readVector(const Json& value, const std::string& source, const std::string& path,
                     bool normalized = false) {
    if (!value.is_array() || value.size() != 2) {
        detail::authoringError(source, path, "expected an array of two numbers");
    }
    if (normalized) {
        for (size_t index = 0; index < 2; ++index) {
            const auto componentPath = path + "[" + std::to_string(index) + "]";
            const double component = readNumber(value.at(index), source, componentPath);
            if (component < 0.0 || component > 1.0) {
                detail::authoringError(source, componentPath, "component must be in [0, 1]");
            }
        }
    }
    return {readFloat(value.at(0), source, path + "[0]"),
            readFloat(value.at(1), source, path + "[1]")};
}

Color readColor(const Json& value, const std::string& source, const std::string& path) {
    if (value.is_array()) {
        if (value.size() != 3 && value.size() != 4) {
            detail::authoringError(source, path, "expected three or four normalized channels");
        }
        std::array<float, 4> channels{0.0f, 0.0f, 0.0f, 1.0f};
        for (size_t index = 0; index < value.size(); ++index) {
            const auto channelPath = path + "[" + std::to_string(index) + "]";
            const double channel = readNumber(value.at(index), source, channelPath);
            if (channel < 0.0 || channel > 1.0) {
                detail::authoringError(source, channelPath, "channel must be in [0, 1]");
            }
            channels.at(index) = static_cast<float>(channel);
        }
        return {channels[0], channels[1], channels[2], channels[3]};
    }
    const auto hex = readString(value, source, path);
    if ((hex.size() != 7 && hex.size() != 9) || hex.front() != '#') {
        detail::authoringError(source, path, "expected #RRGGBB or #RRGGBBAA");
    }
    std::array<uint8_t, 4> channels{0, 0, 0, 255};
    const auto digit = [&](char c) -> unsigned {
        if (c >= '0' && c <= '9') {
            return static_cast<unsigned>(c - '0');
        }
        if (c >= 'a' && c <= 'f') {
            return static_cast<unsigned>(c - 'a' + 10);
        }
        if (c >= 'A' && c <= 'F') {
            return static_cast<unsigned>(c - 'A' + 10);
        }
        detail::authoringError(source, path, "invalid hexadecimal color digit");
    };
    for (size_t index = 0; index < (hex.size() - 1) / 2; ++index) {
        channels.at(index) =
            static_cast<uint8_t>(digit(hex.at(1 + index * 2)) * 16 + digit(hex.at(2 + index * 2)));
    }
    // Parse components by string length, never by magnitude: #00000100 has alpha zero.
    return Color::fromRGB8(channels[0], channels[1], channels[2], channels[3]);
}

SpriteOptions readSprite(const Json& value, const std::string& source, const std::string& path) {
    checkFields(value, {"position", "size", "color", "visible"}, source, path);
    SpriteOptions options;
    if (value.contains("position")) {
        options.position = readVector(value.at("position"), source, path + ".position");
    }
    if (value.contains("size")) {
        options.size = readVector(value.at("size"), source, path + ".size");
    }
    if (value.contains("color")) {
        options.color = readColor(value.at("color"), source, path + ".color");
    }
    if (value.contains("visible")) {
        if (!value.at("visible").is_boolean()) {
            detail::authoringError(source, path + ".visible", "expected a boolean");
        }
        options.visible = value.at("visible").get<bool>();
    }
    detail::validateSpriteOptions(options, source, path);
    return options;
}

TextOptions readText(const Json& value, const std::string& source, const std::string& path) {
    checkFields(value,
                {"text", "font", "color", "pixelScale", "letterSpacing", "position", "anchor",
                 "height", "maxWidth"},
                source, path);
    TextOptions options;
    if (value.contains("text")) {
        options.text = readString(value.at("text"), source, path + ".text");
    }
    if (value.contains("font")) {
        const auto font = readString(value.at("font"), source, path + ".font");
        if (font == "small") {
            options.font = &BitmapFont::small();
        } else if (font == "large") {
            options.font = &BitmapFont::large();
        } else {
            detail::authoringError(source, path + ".font", "expected 'small' or 'large'");
        }
    }
    if (value.contains("color")) {
        options.style.color = readColor(value.at("color"), source, path + ".color");
    }
    if (value.contains("pixelScale")) {
        options.style.pixelScale =
            checkedInteger(readNumber(value.at("pixelScale"), source, path + ".pixelScale"), source,
                           path + ".pixelScale");
        if (options.style.pixelScale < 1) {
            detail::authoringError(source, path + ".pixelScale", "must be positive");
        }
    }
    if (value.contains("letterSpacing")) {
        options.style.letterSpacing =
            checkedInteger(readNumber(value.at("letterSpacing"), source, path + ".letterSpacing"),
                           source, path + ".letterSpacing");
        if (options.style.letterSpacing < 0) {
            detail::authoringError(source, path + ".letterSpacing", "must be nonnegative");
        }
    }
    if (value.contains("position")) {
        options.position = readVector(value.at("position"), source, path + ".position");
    }
    if (value.contains("anchor")) {
        options.anchor = readVector(value.at("anchor"), source, path + ".anchor", true);
    }
    if (value.contains("height")) {
        options.height = readFloat(value.at("height"), source, path + ".height");
    }
    if (value.contains("maxWidth")) {
        options.maxWidth = readFloat(value.at("maxWidth"), source, path + ".maxWidth");
    }
    detail::validateTextOptions(options, source, path, true);
    return options;
}

template <typename Map>
const typename Map::mapped_type& lookup(const Map& map, std::string_view name,
                                        const std::string& source, std::string_view section) {
    const auto found = map.find(std::string(name));
    if (found == map.end()) {
        detail::authoringError(source, "$." + std::string(section) + "." + std::string(name),
                               "unknown name");
    }
    return found->second;
}

}  // namespace

GameDefinition GameDefinition::parse(std::string_view source, std::string sourceName) {
    GameDefinition definition;
    definition.m_sourceName = std::move(sourceName);
    const auto& label = definition.m_sourceName;
    try {
        struct ParseFrame {
            ParseFrame(std::string framePath, bool isArray)
                : path(std::move(framePath)), array(isArray) {}
            ParseFrame(const ParseFrame&) = default;
            ParseFrame(ParseFrame&&) noexcept(false) = default;

            std::string path;
            std::string key;
            std::unordered_set<std::string> keys;
            size_t index = 0;
            bool array = false;
        };
        std::vector<ParseFrame> frames;
        const auto nextPath = [&]() {
            if (frames.empty()) {
                return std::string("$");
            }
            auto& parent = frames.back();
            return parent.array ? parent.path + "[" + std::to_string(parent.index++) + "]"
                                : parent.path + "." + parent.key;
        };
        const auto rejectDuplicateKeys = [&](int, Json::parse_event_t event, Json& parsed) {
            if (event == Json::parse_event_t::object_start ||
                event == Json::parse_event_t::array_start) {
                frames.emplace_back(nextPath(), event == Json::parse_event_t::array_start);
            } else if (event == Json::parse_event_t::key) {
                const auto key = parsed.get<std::string>();
                if (!frames.back().keys.insert(key).second) {
                    detail::authoringError(label, frames.back().path + "." + key,
                                           "duplicate object key");
                }
                frames.back().key = key;
            } else if (event == Json::parse_event_t::object_end ||
                       event == Json::parse_event_t::array_end) {
                frames.pop_back();
            } else if (event == Json::parse_event_t::value && !frames.empty() &&
                       frames.back().array) {
                ++frames.back().index;
            }
            return true;
        };
        const auto root = Json::parse(source.begin(), source.end(), rejectDuplicateKeys);
        checkFields(root, {"version", "tuning", "sprites", "texts"}, label, "$");
        if (!root.contains("version") || !root.at("version").is_number_integer() ||
            readNumber(root.at("version"), label, "$.version") != 1.0) {
            detail::authoringError(label, "$.version", "expected schema version 1");
        }
        if (root.contains("tuning")) {
            checkObject(root.at("tuning"), label, "$.tuning");
            for (const auto& [key, value] : root.at("tuning").items()) {
                const auto path = "$.tuning." + key;
                if (value.is_string()) {
                    definition.m_tuning.emplace(key, value.get<std::string>());
                } else {
                    definition.m_tuning.emplace(key, readNumber(value, label, path));
                }
            }
        }
        if (root.contains("sprites")) {
            checkObject(root.at("sprites"), label, "$.sprites");
            for (const auto& [key, value] : root.at("sprites").items()) {
                definition.m_sprites.emplace(key, readSprite(value, label, "$.sprites." + key));
            }
        }
        if (root.contains("texts")) {
            checkObject(root.at("texts"), label, "$.texts");
            for (const auto& [key, value] : root.at("texts").items()) {
                definition.m_texts.emplace(key, readText(value, label, "$.texts." + key));
            }
        }
    } catch (const Json::exception& error) {
        detail::authoringError(label, "$", error.what());
    }
    return definition;
}

GameDefinition GameDefinition::load(const std::filesystem::path& path) {
    const auto sourceName = path.string();
    std::ifstream file(path, std::ios::binary);
    if (!file) {
        detail::authoringError(sourceName, "$", "could not open definition file");
    }
    const std::string contents((std::istreambuf_iterator<char>(file)),
                               std::istreambuf_iterator<char>());
    if (file.bad()) {
        detail::authoringError(sourceName, "$", "could not read definition file");
    }
    return parse(contents, sourceName);
}

const SpriteOptions& GameDefinition::sprite(std::string_view name) const {
    return lookup(m_sprites, name, m_sourceName, "sprites");
}

const TextOptions& GameDefinition::text(std::string_view name) const {
    return lookup(m_texts, name, m_sourceName, "texts");
}

double GameDefinition::number(std::string_view name) const {
    const auto& value = lookup(m_tuning, name, m_sourceName, "tuning");
    if (const auto* numeric = std::get_if<double>(&value)) {
        return *numeric;
    }
    detail::authoringError(m_sourceName, "$.tuning." + std::string(name), "expected a number");
}

int GameDefinition::integer(std::string_view name) const {
    return checkedInteger(number(name), m_sourceName, "$.tuning." + std::string(name));
}

float GameDefinition::floatValue(std::string_view name) const {
    return checkedFloat(number(name), m_sourceName, "$.tuning." + std::string(name));
}

void GameDefinition::validationError(std::string_view name, std::string_view value,
                                     std::string_view constraint) const {
    auto message = std::string("value ");
    message += value;
    message += ' ';
    message += constraint;
    detail::authoringError(m_sourceName, "$.tuning." + std::string(name), message);
}

std::string GameDefinition::string(std::string_view name) const {
    const auto& value = lookup(m_tuning, name, m_sourceName, "tuning");
    if (const auto* textValue = std::get_if<std::string>(&value)) {
        return *textValue;
    }
    detail::authoringError(m_sourceName, "$.tuning." + std::string(name), "expected a string");
}

}  // namespace vde
