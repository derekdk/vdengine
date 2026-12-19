/**
 * @file GameDefinition_test.cpp
 * @brief Typed and validated JSON authoring definitions.
 */

#include <vde/api/BitmapFont.h>
#include <vde/api/GameDefinition.h>

#include <filesystem>
#include <limits>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

namespace vde::test {

namespace {

struct TraceValidator {
    int id;
    std::vector<int>* calls;
    bool succeeds;

    bool operator()(float) const {
        calls->push_back(id);
        return succeeds;
    }
    [[nodiscard]] std::string_view description() const { return "failed trace constraint"; }
};

struct NonEmpty {
    bool operator()(const std::string& value) const { return !value.empty(); }
    [[nodiscard]] std::string_view description() const { return "must not be empty"; }
};

template <typename Definition>
concept HasTemporaryReader =
    requires(Definition&& definition) { std::move(definition).template reader<float, Positive>(); };

template <typename Definition>
concept HasTemporaryRuntimeReader = requires(Definition&& definition) {
    std::move(definition).template reader<float>(Positive{}, Below{100.0f});
};

}  // namespace

TEST(GameDefinitionTest, ParsesTypedDescriptorsAndPreservesLeadingZeroAlpha) {
    const auto definition = GameDefinition::parse(R"({
        "version": 1,
        "tuning": {"speed": 7.0, "lives": 3, "message": "Ready"},
        "sprites": {
            "shot": {"size": [0.12, 0.38], "position": [2, 3],
                     "color": "#00112233", "visible": false},
            "star": {"color": [0.27, 0.39, 0.62, 1.0]}
        },
        "texts": {
            "score": {"text": "SCORE", "font": "large", "color": "#9dc7ff",
                      "pixelScale": 2, "position": [8.3, 4.48],
                      "anchor": [1, 0.5], "height": 0.3, "maxWidth": 16}
        }
    })");
    EXPECT_DOUBLE_EQ(definition.number("speed"), 7.0);
    EXPECT_EQ(definition.integer("lives"), 3);
    EXPECT_EQ(definition.string("message"), "Ready");
    const auto& shot = definition.sprite("shot");
    EXPECT_EQ(shot.position, glm::vec2(2.0f, 3.0f));
    EXPECT_EQ(shot.size, glm::vec2(0.12f, 0.38f));
    EXPECT_FALSE(shot.visible);
    EXPECT_FLOAT_EQ(shot.color.r, 0.0f);
    EXPECT_FLOAT_EQ(shot.color.g, 17.0f / 255.0f);
    EXPECT_FLOAT_EQ(shot.color.b, 34.0f / 255.0f);
    EXPECT_FLOAT_EQ(shot.color.a, 51.0f / 255.0f);
    EXPECT_FLOAT_EQ(definition.sprite("star").color.r, 0.27f);
    EXPECT_EQ(definition.text("score").font, &BitmapFont::large());
    EXPECT_FLOAT_EQ(definition.text("score").height, 0.3f);
    EXPECT_FLOAT_EQ(definition.text("score").maxWidth, 16.0f);
}

TEST(GameDefinitionTest, RejectsMalformedDescriptorsWithSourceAndFieldPath) {
    try {
        static_cast<void>(GameDefinition::parse(
            R"({"version":1,"sprites":{"shot":{"size":[-1,0.38]}}})", "bad-game.json"));
        FAIL() << "Invalid sprite size was accepted";
    } catch (const std::runtime_error& error) {
        const std::string message = error.what();
        EXPECT_NE(message.find("bad-game.json"), std::string::npos);
        EXPECT_NE(message.find("sprites.shot.size"), std::string::npos);
    }
    EXPECT_THROW(static_cast<void>(GameDefinition::parse(R"({"version":2})")), std::runtime_error);
    EXPECT_THROW(static_cast<void>(GameDefinition::parse(
                     R"({"version":1,"sprites":{"shot":{"colour":"#ffffff"}}})")),
                 std::runtime_error);
    EXPECT_THROW(static_cast<void>(GameDefinition::parse(
                     R"({"version":1,"sprites":{"shot":{"color":"#zz1122"}}})")),
                 std::runtime_error);
    EXPECT_THROW(static_cast<void>(GameDefinition::parse(
                     R"({"version":1,"texts":{"label":{"font":"unknown"}}})")),
                 std::runtime_error);
    EXPECT_THROW(
        static_cast<void>(GameDefinition::parse(R"({"version":1,"tuning":{"speed":1e400}})")),
        std::runtime_error);
    EXPECT_THROW(static_cast<void>(GameDefinition::parse("{")), std::runtime_error);
}

TEST(GameDefinitionTest, RejectsMissingReferencesAndWrongTuningTypes) {
    const auto definition = GameDefinition::parse(
        R"({"version":1,"tuning":{"fractional":3.5,"huge":2147483648,"text":"seven"}})",
        "tuning.json");
    EXPECT_THROW(static_cast<void>(definition.sprite("missing")), std::runtime_error);
    EXPECT_THROW(static_cast<void>(definition.text("missing")), std::runtime_error);
    EXPECT_THROW(static_cast<void>(definition.number("missing")), std::runtime_error);
    EXPECT_THROW(static_cast<void>(definition.number("text")), std::runtime_error);
    EXPECT_THROW(static_cast<void>(definition.string("fractional")), std::runtime_error);
    EXPECT_THROW(static_cast<void>(definition.integer("fractional")), std::runtime_error);
    EXPECT_THROW(static_cast<void>(definition.integer("huge")), std::runtime_error);
}

TEST(GameDefinitionTest, LoadsDefinitionFromDiskAndReportsMissingFile) {
    const auto directory = std::filesystem::path(VDE_TEST_DATA_DIR);
    const auto definition = GameDefinition::load(directory / "authoring.json");
    EXPECT_EQ(definition.integer("lives"), 3);
    EXPECT_FLOAT_EQ(definition.sprite("player").size.x, 0.96f);
    EXPECT_THROW(
        static_cast<void>(GameDefinition::load(directory / "missing-authoring-definition.json")),
        std::runtime_error);
}

TEST(GameDefinitionTest, ChainsStaticValidatorsWithExclusiveBounds) {
    const auto definition = GameDefinition::parse(R"({
        "version":1,
        "tuning":{"speed":7.0,"zero":0,"negative":-1,"limit":100,"lives":3}
    })");
    EXPECT_FLOAT_EQ((definition.get<float, Positive, LessThan<100>>("speed")), 7.0f);
    EXPECT_EQ((definition.get<int, Positive>("lives")), 3);
    EXPECT_FLOAT_EQ((definition.get<float, NonNegative>("zero")), 0.0f);
    EXPECT_FLOAT_EQ(definition.get<float>("negative"), -1.0f);
    EXPECT_THROW(static_cast<void>(definition.get<float, Positive, LessThan<100>>("zero")),
                 std::runtime_error);
    EXPECT_THROW(static_cast<void>(definition.get<float, Positive, LessThan<100>>("negative")),
                 std::runtime_error);
    EXPECT_THROW(static_cast<void>(definition.get<float, Positive, LessThan<100>>("limit")),
                 std::runtime_error);
}

TEST(GameDefinitionTest, ValidatesInOrderAfterConversionAndStopsAtFirstFailure) {
    const auto definition =
        GameDefinition::parse(R"({"version":1,"tuning":{"speed":7,"wrong":"seven","huge":1e40}})");
    std::vector<int> calls;
    EXPECT_THROW(static_cast<void>(definition.get<float>("speed", TraceValidator{1, &calls, true},
                                                         TraceValidator{2, &calls, false},
                                                         TraceValidator{3, &calls, true})),
                 std::runtime_error);
    EXPECT_EQ(calls, (std::vector<int>{1, 2}));

    calls.clear();
    EXPECT_THROW(static_cast<void>(definition.get<float>("wrong", TraceValidator{1, &calls, true})),
                 std::runtime_error);
    EXPECT_THROW(static_cast<void>(definition.get<float>("huge", TraceValidator{1, &calls, true})),
                 std::runtime_error);
    EXPECT_TRUE(calls.empty());
}

TEST(GameDefinitionTest, ConstraintErrorsIncludeSourceKeyValueAndFailedCondition) {
    const auto definition =
        GameDefinition::parse(R"({"version":1,"tuning":{"speed":100}})", "custom-definition.json");
    try {
        static_cast<void>(definition.get<float, Positive, LessThan<100>>("speed"));
        FAIL() << "An exclusive upper bound accepted its endpoint";
    } catch (const std::runtime_error& error) {
        const std::string message = error.what();
        EXPECT_NE(message.find("custom-definition.json"), std::string::npos);
        EXPECT_NE(message.find("$.tuning.speed"), std::string::npos);
        EXPECT_NE(message.find("value 100"), std::string::npos);
        EXPECT_NE(message.find("must be below 100"), std::string::npos);
        EXPECT_EQ(message.find("must be positive"), std::string::npos);
    }
}

TEST(GameDefinitionTest, TypedConversionRejectsOverflowUnderflowAndFractionalIntegers) {
    const auto definition = GameDefinition::parse(R"({
        "version":1,
        "tuning":{"huge":1e40,"tiny":1e-300,"subnormal":1e-44,"interval":0.32,
                  "fractional":3.5,"maxInt":2147483647,"minInt":-2147483648,"outsideInt":2147483648}
    })");
    EXPECT_FLOAT_EQ((definition.get<float, Positive>("interval")), 0.32f);
    EXPECT_GT((definition.get<float, Positive>("subnormal")), 0.0f);
    EXPECT_DOUBLE_EQ(definition.get<double>("tiny"), 1e-300);
    EXPECT_EQ(definition.get<int>("maxInt"), std::numeric_limits<int>::max());
    EXPECT_EQ(definition.get<int>("minInt"), std::numeric_limits<int>::min());
    EXPECT_THROW(static_cast<void>(definition.get<float>("huge")), std::runtime_error);
    EXPECT_THROW(static_cast<void>(definition.get<float, Positive>("tiny")), std::runtime_error);
    EXPECT_THROW(static_cast<void>(definition.get<int>("fractional")), std::runtime_error);
    EXPECT_THROW(static_cast<void>(definition.get<int>("outsideInt")), std::runtime_error);
}

TEST(GameDefinitionTest, RuntimeRangesAreInclusiveAndRejectInvalidIntervals) {
    const auto definition = GameDefinition::parse(
        R"({"version":1,"tuning":{"min":0,"max":1,"outside":1.01,"negative":-1}})");
    EXPECT_FLOAT_EQ(definition.get<float>("min", InRange{0.0f, 1.0f}), 0.0f);
    EXPECT_FLOAT_EQ(definition.get<float>("max", InRange{0.0f, 1.0f}), 1.0f);
    EXPECT_THROW(static_cast<void>(definition.get<float>("outside", InRange{0.0f, 1.0f})),
                 std::runtime_error);
    EXPECT_THROW(static_cast<void>(definition.get<float>("min", InRange{1.0f, 0.0f})),
                 std::runtime_error);
    EXPECT_THROW(static_cast<void>(definition.get<float>(
                     "min", InRange{0.0f, std::numeric_limits<float>::quiet_NaN()})),
                 std::runtime_error);
    EXPECT_EQ((definition.get<int, LessThan<100u>>("negative")), -1);
}

TEST(GameDefinitionTest, MixedNumericValidatorsCompareLargeIntegersExactly) {
    constexpr double exact = 9007199254740992.0;
    constexpr long long nextInteger = 9007199254740993LL;
    EXPECT_TRUE(Below{nextInteger}(exact));
    EXPECT_TRUE(LessThan<nextInteger>{}(exact));
    EXPECT_FALSE((InRange{nextInteger, nextInteger + 1}(exact)));
    EXPECT_FALSE((InRange{-nextInteger - 1, -nextInteger}(-exact)));
    EXPECT_FALSE((InRange{0.0, exact}(nextInteger)));
    EXPECT_TRUE((InRange{exact, exact}(nextInteger - 1)));
}

TEST(GameDefinitionTest, MixedNumericValidatorsHandleFractionsAndIntegerRangeEdges) {
    EXPECT_FALSE(Below{-2}(-1.5));
    EXPECT_FALSE(Below{1.5}(2));
    EXPECT_TRUE(Below{1.5}(1));
    EXPECT_FALSE((InRange{0u, 1u}(-0.5)));
    EXPECT_FALSE((InRange{-2, 1}(1.5)));
    EXPECT_FALSE(Below{std::numeric_limits<long long>::max()}(0x1p63));
    EXPECT_TRUE((InRange{std::numeric_limits<long long>::min(), 0LL}(-0x1p63)));
    EXPECT_TRUE(Below{0x1p64}(std::numeric_limits<unsigned long long>::max()));
    EXPECT_TRUE(Below{std::numeric_limits<double>::infinity()}(0));
    EXPECT_FALSE(Below{0}(std::numeric_limits<double>::quiet_NaN()));
    EXPECT_FALSE((InRange{0, 1}(std::numeric_limits<double>::quiet_NaN())));
}

TEST(GameDefinitionTest, ReadersReusePacksAndOwnCopiesOfRuntimePolicies) {
    static_assert(!HasTemporaryReader<GameDefinition>);
    static_assert(!HasTemporaryReader<const GameDefinition>);
    static_assert(!HasTemporaryRuntimeReader<GameDefinition>);
    static_assert(!HasTemporaryRuntimeReader<const GameDefinition>);

    const auto definition =
        GameDefinition::parse(R"({"version":1,"tuning":{"speed":7,"interval":0.32,"fast":100}})");
    const auto positiveNumber = definition.reader<float, Positive, LessThan<100>>();
    EXPECT_FLOAT_EQ(positiveNumber("speed"), 7.0f);
    EXPECT_FLOAT_EQ(positiveNumber("interval"), 0.32f);
    EXPECT_THROW(static_cast<void>(positiveNumber("fast")), std::runtime_error);

    float limit = 100.0f;
    auto policy = Below{limit};
    const auto bounded = definition.reader<float>(Positive{}, policy);
    policy.limit = 1000.0f;
    EXPECT_FLOAT_EQ(bounded("speed"), 7.0f);
    EXPECT_THROW(static_cast<void>(bounded("fast")), std::runtime_error);
    EXPECT_THROW(static_cast<void>(bounded("missing")), std::runtime_error);
}

TEST(GameDefinitionTest, SupportsTypedStringsAndCustomValidators) {
    const auto definition = GameDefinition::parse(
        R"({"version":1,"tuning":{"title":"Arcade","empty":"","numeric":7}})");
    EXPECT_EQ((definition.get<std::string, NonEmpty>("title")), "Arcade");
    EXPECT_EQ(definition.get<std::string>("empty"), "");
    EXPECT_THROW(static_cast<void>(definition.get<std::string, NonEmpty>("empty")),
                 std::runtime_error);
    EXPECT_THROW(static_cast<void>(definition.get<std::string>("numeric")), std::runtime_error);
}

}  // namespace vde::test
