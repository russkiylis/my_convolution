#include "createconfigsubcommand.h"
#include "generatesubcommand.h"
#include "global.h"

#include <gtest/gtest.h>

#include <iterator>
#include <sstream>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

namespace synconv
{
namespace
{

struct OptionInput
{
    std::string cli;
    std::string toml;
};

class OptionValidationTest : public ::testing::TestWithParam<std::string>
{
protected:
    SynconvConfig parse(const OptionInput& input)
    {
        g_synconvConfig = {};
        CLI::App app;
        CreateConfigSubcommand create(&app);
        GenerateSubcommand generate(&app);
        if (GetParam() == "TOML") {
            std::istringstream stream(input.toml);
            generate.subApp()->parse_from_stream(stream);
        } else {
            app.parse(GetParam() + " " + input.cli);
        }
        return g_synconvConfig;
    }

    void expectRejection(const OptionInput& input)
    {
        SCOPED_TRACE(input.cli);
        EXPECT_THROW(parse(input), CLI::ParseError);
    }
};

INSTANTIATE_TEST_SUITE_P(SharedOptions, OptionValidationTest,
                         ::testing::Values("generate", "create-config", "TOML"));

TEST_P(OptionValidationTest, AcceptsEverySupportedBitDepth)
{
    for (const int bits : {2, 3, 4, 5, 6, 7, 8, 16, 32}) {
        SCOPED_TRACE(bits);
        const std::string value = std::to_string(bits);
        EXPECT_EQ(parse({"--bits " + value, "bits=" + value}).bitsPerValue, bits);
    }
}

TEST_P(OptionValidationTest, RejectsUnsupportedAndNonintegerBitDepths)
{
    for (const std::string value : {"0", "1", "9", "15", "31", "33", "4.5"}) {
        expectRejection({"--bits " + value, "bits=" + value});
    }
    expectRejection({"--bits 4 8", "bits=[4, 8]"});
}

TEST_P(OptionValidationTest, ChecksBothGridSteps)
{
    for (const std::string step : {"0.1", "0.25", "0.5", "1"}) {
        SCOPED_TRACE(step);
        EXPECT_EQ(parse({"--steps " + step + " " + step, "steps=[" + step + ", " + step + "]"}).steps,
                  std::make_pair(step, step));
    }
    expectRejection({"--steps 5 1", "steps=[5, 1]"});
    expectRejection({"--steps 1 5", "steps=[1, 5]"});
    expectRejection({"--steps 2 1", "steps=[2, 1]"});
    expectRejection({"--steps 1 2", "steps=[1, 2]"});
    expectRejection({"--steps 1", "steps=[1]"});
    expectRejection({"--steps 1 1 1", "steps=[1, 1, 1]"});
}

TEST_P(OptionValidationTest, AcceptedStepSpellingCanBeConvertedInFull)
{
    // A permissive parser may normalize this spelling. The stored step must
    // still be a complete number when it reaches the generator.
    try {
        const auto config = parse({"--steps 0_.5 1", "steps=[\"0_.5\", 1]"});
        const auto& step = config.steps.first;
        std::size_t consumed = 0;
        EXPECT_DOUBLE_EQ(std::stod(step, &consumed), 0.5);
        EXPECT_EQ(consumed, step.size());
    } catch (const CLI::ParseError&) {
        // Rejecting the spelling at input is also valid.
    }
}

TEST_P(OptionValidationTest, AcceptsFullAndSinglePointAngularDomains)
{
    EXPECT_EQ(parse({"--bounds 0 360 -90 90", "bounds=[0, 360, -90, 90]"}).bounds,
              std::make_tuple(0, 360, -90, 90));
    EXPECT_EQ(parse({"--bounds 360 360 90 90", "bounds=[360, 360, 90, 90]"}).bounds,
              std::make_tuple(360, 360, 90, 90));
}

TEST_P(OptionValidationTest, ChecksEachBoundAtItsOwnPosition)
{
    expectRejection({"--bounds -1 360 -90 90", "bounds=[-1, 360, -90, 90]"});
    expectRejection({"--bounds 0 361 -90 90", "bounds=[0, 361, -90, 90]"});
    expectRejection({"--bounds 0 360 -91 90", "bounds=[0, 360, -91, 90]"});
    expectRejection({"--bounds 0 360 -90 91", "bounds=[0, 360, -90, 91]"});
    expectRejection({"--bounds 0 360 -90", "bounds=[0, 360, -90]"});
    expectRejection({"--bounds 0 360 -90 90 0", "bounds=[0, 360, -90, 90, 0]"});
}

TEST_P(OptionValidationTest, PreservesFractionalPeakCoordinatesAndParameters)
{
    const auto config = parse({"--peak gauss 359.75 -89.5 1.25 0.5",
                               "peak=[\"gauss\", 359.75, -89.5, 1.25, 0.5]"});
    const std::vector<PeakTuple> expected{{"gauss", 359.75, -89.5, 1.25, 0.5}};
    EXPECT_EQ(config.peaks, expected);
}

TEST_P(OptionValidationTest, AcceptsPeakCentersAtBothAngularLimits)
{
    const auto config = parse({"-p triangle 0 -90 1 1 -p rectangle 360 90 1 1",
                               "peak=[\"triangle\", 0, -90, 1, 1, \"rectangle\", 360, 90, 1, 1]"});
    const std::vector<PeakTuple> expected{{"triangle", 0, -90, 1, 1}, {"rectangle", 360, 90, 1, 1}};
    EXPECT_EQ(config.peaks, expected);
}

TEST_P(OptionValidationTest, CanonicalizesAcceptedPeakAndNoiseNames)
{
    const auto config = parse({"--peak GaUsS 0 0 1 1 --noise NoR_mAl -1 0",
                               "peak=[\"GaUsS\", 0, 0, 1, 1]\nnoise=[\"NoR_mAl\", -1, 0]"});
    ASSERT_EQ(config.peaks.size(), 1u);
    EXPECT_EQ(std::get<0>(config.peaks.front()), "gauss");
    ASSERT_EQ(config.noises.size(), 1u);
    EXPECT_EQ(std::get<0>(config.noises.front()), "normal");
}

TEST_P(OptionValidationTest, RejectsInvalidPeakShapeCoordinatesAndSize)
{
    expectRejection({"-p unknown 0 0 1 1", "peak=[\"unknown\", 0, 0, 1, 1]"});
    expectRejection({"-p gauss -0.25 0 1 1", "peak=[\"gauss\", -0.25, 0, 1, 1]"});
    expectRejection({"-p gauss 360.25 0 1 1", "peak=[\"gauss\", 360.25, 0, 1, 1]"});
    expectRejection({"-p gauss 0 -90.25 1 1", "peak=[\"gauss\", 0, -90.25, 1, 1]"});
    expectRejection({"-p gauss 0 90.25 1 1", "peak=[\"gauss\", 0, 90.25, 1, 1]"});
    expectRejection({"-p gauss 0 0 0 1", "peak=[\"gauss\", 0, 0, 0, 1]"});
    expectRejection({"-p gauss 0 0 1 -1", "peak=[\"gauss\", 0, 0, 1, -1]"});
}

TEST_P(OptionValidationTest, RejectsNonfinitePeakParameters)
{
    expectRejection({"-p gauss nan 0 1 1", "peak=[\"gauss\", nan, 0, 1, 1]"});
    expectRejection({"-p gauss 0 nan 1 1", "peak=[\"gauss\", 0, nan, 1, 1]"});
    expectRejection({"-p gauss 0 0 nan 1", "peak=[\"gauss\", 0, 0, nan, 1]"});
    expectRejection({"-p gauss 0 0 1 nan", "peak=[\"gauss\", 0, 0, 1, nan]"});
    expectRejection({"-p gauss 0 0 inf 1", "peak=[\"gauss\", 0, 0, inf, 1]"});
    expectRejection({"-p gauss 0 0 1 inf", "peak=[\"gauss\", 0, 0, 1, inf]"});
}

TEST_P(OptionValidationTest, AcceptsSignedNoiseValuesAndDegenerateDistributions)
{
    const auto config = parse({"-n normal -2.5 0 -n uniform -1.25 -1.25",
                               "noise=[\"normal\", -2.5, 0, \"uniform\", -1.25, -1.25]"});
    const std::vector<NoiseTuple> expected{{"normal", -2.5f, 0}, {"uniform", -1.25f, -1.25f}};
    EXPECT_EQ(config.noises, expected);
}

TEST_P(OptionValidationTest, RejectsEmptyNoiseFieldsBeforeStoringTuples)
{
    for (const bool emptyFirst : {true, false}) {
        SCOPED_TRACE(emptyFirst);
        g_synconvConfig = {};
        CLI::App app;
        CreateConfigSubcommand create(&app);
        GenerateSubcommand generate(&app);
        if (GetParam() == "TOML") {
            const char* fields = emptyFirst ? R"("", 1)" : R"(2, "")";
            std::istringstream input(std::string("noise=[\"uniform\", 0, 1, \"normal\", ") + fields + "]");
            EXPECT_THROW(generate.subApp()->parse_from_stream(input), CLI::ParseError);
        } else {
            const char* argv[] = {"synconv", GetParam().c_str(), "-n", "uniform", "0", "1",
                                  "-n", "normal", emptyFirst ? "" : "2", emptyFirst ? "1" : ""};
            EXPECT_THROW(app.parse(static_cast<int>(std::size(argv)), argv), CLI::ParseError);
        }
        EXPECT_TRUE(g_synconvConfig.noises.empty());
    }
}

TEST_P(OptionValidationTest, PreservesDoublePrecisionNoiseParameters)
{
    const auto config = parse({"-n uniform 1 1.00000001 -n normal 0 1e-50",
                               "noise=[\"uniform\", 1, 1.00000001, \"normal\", 0, 1e-50]"});
    ASSERT_EQ(config.noises.size(), 2u);
    EXPECT_DOUBLE_EQ(std::get<2>(config.noises[0]), 1.00000001);
    EXPECT_DOUBLE_EQ(std::get<2>(config.noises[1]), 1e-50);

    expectRejection({"-n uniform 1.00000001 1", "noise=[\"uniform\", 1.00000001, 1]"});
    expectRejection({"-n normal 0 -1e-50", "noise=[\"normal\", 0, -1e-50]"});

    const auto wide = parse({"-n uniform -1e307 1e307", "noise=[\"uniform\", -1e307, 1e307]"});
    ASSERT_EQ(wide.noises.size(), 1u);
    EXPECT_DOUBLE_EQ(std::get<1>(wide.noises.front()), -1e307);
    EXPECT_DOUBLE_EQ(std::get<2>(wide.noises.front()), 1e307);
}

TEST_P(OptionValidationTest, RejectsInvalidAndNonfiniteNoiseParameters)
{
    expectRejection({"-n unknown 0 1", "noise=[\"unknown\", 0, 1]"});
    expectRejection({"-n normal nan 1", "noise=[\"normal\", nan, 1]"});
    expectRejection({"-n normal 0 inf", "noise=[\"normal\", 0, inf]"});
    expectRejection({"-n uniform -inf 1", "noise=[\"uniform\", -inf, 1]"});
    expectRejection({"-n uniform 0 nan", "noise=[\"uniform\", 0, nan]"});
    expectRejection({"-n uniform -1e308 1e308", "noise=[\"uniform\", -1e308, 1e308]"});
}

TEST_P(OptionValidationTest, ValidatesLaterTuplesAndRejectsIncompleteGroups)
{
    expectRejection({"-p gauss 0 0 1 1 -p triangle 0 91 1 1",
                     "peak=[\"gauss\", 0, 0, 1, 1, \"triangle\", 0, 91, 1, 1]"});
    expectRejection({"-n normal 0 1 -n unknown 0 1", "noise=[\"normal\", 0, 1, \"unknown\", 0, 1]"});
    expectRejection({"-p gauss 0 0 1 1 -p rectangle 0 0 1",
                     "peak=[\"gauss\", 0, 0, 1, 1, \"rectangle\", 0, 0, 1]"});
    expectRejection({"-n uniform -1 1 -n normal 0", "noise=[\"uniform\", -1, 1, \"normal\", 0]"});
}

} // namespace
} // namespace synconv
