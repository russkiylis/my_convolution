#include "generatesubcommand.h"
#include "global.h"

#include <gtest/gtest.h>

#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

namespace synconv
{
namespace
{
namespace fs = std::filesystem;

const char* const populatedToml =
    "peak=[\"gauss\", 180, -8, 25, 5]\n"
    "noise=[\"uniform\", -1, 3]\n"
    "bounds=[10, 200, -30, 40]\n"
    "steps=[0.5, 0.25]\n"
    "bits=16\n";

class GenerateConfigTest : public ::testing::Test
{
protected:
    void SetUp() override
    {
        // create_directory reserves the name atomically for concurrent CTest processes.
        const auto base = fs::temp_directory_path();
        for (int index = 0; ; ++index) {
            const auto candidate = base / ("synconv-generate-test-" + std::to_string(index));
            if (fs::create_directory(candidate)) {
                directory = candidate;
                break;
            }
        }
        file = (directory / "input config.toml").string();
    }

    void TearDown() override
    {
        if (!directory.empty()) {
            fs::remove_all(directory);
        }
        g_synconvConfig = {};
        g_verbosity = 0;
    }

    void writeConfig(const std::string& contents) const
    {
        std::ofstream out;
        out.exceptions(std::ios::failbit | std::ios::badbit);
        out.open(file);
        out << contents;
        out.close();
    }

    void parse(const std::vector<std::string>& flags)
    {
        g_synconvConfig = {};
        g_verbosity = 0;
        callbackCount = 0;
        CLI::App app;
        GenerateSubcommand generate(&app);
        generate.subApp()->callback([this] {
            ++callbackCount;
            configAtCallback = g_synconvConfig;
        });

        std::vector<const char*> argv{"synconv", "generate"};
        for (const auto& flag : flags) {
            argv.push_back(flag.c_str());
        }
        app.parse(static_cast<int>(argv.size()), argv.data());
        EXPECT_EQ(callbackCount, 1);
        EXPECT_EQ(generate.subApp()->count(), 1u);
    }

    fs::path directory;
    std::string file;
    int callbackCount = 0;
    SynconvConfig configAtCallback;
};

TEST_F(GenerateConfigTest, UsesDefaultsWithNoOptionsOrAnEmptyFile)
{
    writeConfig("");
    for (const auto& flags : std::vector<std::vector<std::string>>{{}, {"-c", file}}) {
        SCOPED_TRACE(::testing::PrintToString(flags));
        ASSERT_NO_THROW(parse(flags));
        EXPECT_EQ(configAtCallback.bitsPerValue, 8);
        EXPECT_EQ(configAtCallback.steps, std::make_pair(std::string("1"), std::string("1")));
        EXPECT_EQ(configAtCallback.bounds, std::make_tuple(0, 360, -90, 90));
        EXPECT_TRUE(configAtCallback.peaks.empty());
        EXPECT_TRUE(configAtCallback.noises.empty());
        EXPECT_FALSE(configAtCallback.onlyConv);
    }
}

TEST_F(GenerateConfigTest, SingleEmptySeedAllowsUnseededGenerationAndCliOverride)
{
    writeConfig("seed=\"\"\n");
    ASSERT_NO_THROW(parse({"-c", file}));
    EXPECT_FALSE(configAtCallback.useSeed);

    ASSERT_NO_THROW(parse({"--seed", "0", "-c", file}));
    EXPECT_TRUE(configAtCallback.useSeed);
    EXPECT_EQ(configAtCallback.seed, 0u);
}

TEST_F(GenerateConfigTest, PassesEveryFileSettingToFinalCallback)
{
    writeConfig(populatedToml);
    ASSERT_NO_THROW(parse({"--config", file}));
    EXPECT_EQ(configAtCallback.configPath, file);
    EXPECT_EQ(configAtCallback.peaks, (std::vector<PeakTuple>{{"gauss", 180, -8, 25, 5}}));
    EXPECT_EQ(configAtCallback.noises, (std::vector<NoiseTuple>{{"uniform", -1, 3}}));
    EXPECT_EQ(configAtCallback.bounds, std::make_tuple(10, 200, -30, 40));
    EXPECT_EQ(configAtCallback.steps, std::make_pair(std::string("0.5"), std::string("0.25")));
    EXPECT_EQ(configAtCallback.bitsPerValue, 16);
    EXPECT_FALSE(configAtCallback.onlyConv);
}

TEST_F(GenerateConfigTest, ExplicitScalarOptionsOverrideFileInEitherArgumentOrder)
{
    writeConfig(populatedToml);
    const std::vector<std::string> overrides{
        "--bits", "8", "--steps", "1", "0.1", "--bounds", "5", "220", "-15", "25", "--only-conv"
    };
    for (const bool configFirst : {true, false}) {
        auto args = overrides;
        args.insert(configFirst ? args.begin() : args.end(), {"-c", file});
        SCOPED_TRACE(::testing::PrintToString(args));
        ASSERT_NO_THROW(parse(args));
        EXPECT_EQ(configAtCallback.bitsPerValue, 8);
        EXPECT_EQ(configAtCallback.steps, std::make_pair(std::string("1"), std::string("0.1")));
        EXPECT_EQ(configAtCallback.bounds, std::make_tuple(5, 220, -15, 25));
        EXPECT_TRUE(configAtCallback.onlyConv);
        EXPECT_EQ(configAtCallback.peaks, (std::vector<PeakTuple>{{"gauss", 180, -8, 25, 5}}));
        EXPECT_EQ(configAtCallback.noises, (std::vector<NoiseTuple>{{"uniform", -1, 3}}));
    }
}

TEST_F(GenerateConfigTest, RepeatedCliPeaksReplaceFilePeaksAndPreserveFileNoise)
{
    writeConfig(populatedToml);
    ASSERT_NO_THROW(parse({"-p", "triangle", "0", "0", "5", "2", "-c", file,
                           "--peak", "rectangle", "360", "-90", "1", "3"}));
    EXPECT_EQ(configAtCallback.peaks, (std::vector<PeakTuple>{{"triangle", 0, 0, 5, 2},
                                                               {"rectangle", 360, -90, 1, 3}}));
    EXPECT_EQ(configAtCallback.noises, (std::vector<NoiseTuple>{{"uniform", -1, 3}}));
}

TEST_F(GenerateConfigTest, RepeatedCliNoisesReplaceFileNoiseAndPreserveFilePeaks)
{
    writeConfig(populatedToml);
    ASSERT_NO_THROW(parse({"--noise", "normal", "-2", "0", "--config", file,
                           "-n", "uniform", "1", "4"}));
    EXPECT_EQ(configAtCallback.noises, (std::vector<NoiseTuple>{{"normal", -2, 0}, {"uniform", 1, 4}}));
    EXPECT_EQ(configAtCallback.peaks, (std::vector<PeakTuple>{{"gauss", 180, -8, 25, 5}}));
}

TEST_F(GenerateConfigTest, AcceptsShortTomlKeysAndCliAliases)
{
    writeConfig("p=[\"rectangle\", 12, 0, 5, 2]\nn=[\"normal\", 0, 1]\nb=32\n");
    ASSERT_NO_THROW(parse({"-c", file}));
    EXPECT_EQ(configAtCallback.peaks, (std::vector<PeakTuple>{{"rectangle", 12, 0, 5, 2}}));
    EXPECT_EQ(configAtCallback.noises, (std::vector<NoiseTuple>{{"normal", 0, 1}}));
    EXPECT_EQ(configAtCallback.bitsPerValue, 32);
    ASSERT_NO_THROW(parse({"-b", "4", "--config", file}));
    EXPECT_EQ(configAtCallback.bitsPerValue, 4);
}

TEST_F(GenerateConfigTest, CollectsInterleavedTomlAliasesInFileOrder)
{
    writeConfig("peak=[\"gauss\", 10, 0, 1, 1]\n"
                "n=[\"normal\", 0, 1]\n"
                "p=[\"triangle\", 20, 0, 2, 2]\n"
                "noise=\"\"\n"
                "p=[]\n"
                "noise=[\"uniform\", -2, 2]\n"
                "peak=[\"rectangle\", 30, 0, 3, 3]\n"
                "n=[\"normal\", 1, 2]\n");
    ASSERT_NO_THROW(parse({"-c", file}));
    EXPECT_EQ(configAtCallback.peaks, (std::vector<PeakTuple>{{"gauss", 10, 0, 1, 1},
                         {"triangle", 20, 0, 2, 2}, {"rectangle", 30, 0, 3, 3}}));
    EXPECT_EQ(configAtCallback.noises, (std::vector<NoiseTuple>{{"normal", 0, 1},
                         {"uniform", -2, 2}, {"normal", 1, 2}}));

    ASSERT_NO_THROW(parse({"-c", file, "--noise", "uniform", "4", "5"}));
    EXPECT_EQ(configAtCallback.noises, (std::vector<NoiseTuple>{{"uniform", 4, 5}}));
    EXPECT_EQ(configAtCallback.peaks.size(), 3u);
}

TEST_F(GenerateConfigTest, RejectsRepeatedBitDepthUnderEitherTomlName)
{
    for (const char* text : {"bits=16\nb=8", "b=8\nnoise=[]\nbits=16",
                             "bits=16\nb=[]", "b=8\np=[]\nb=8"}) {
        SCOPED_TRACE(text);
        writeConfig(text);
        EXPECT_THROW(parse({"-c", file}), CLI::ParseError);
        EXPECT_EQ(callbackCount, 0);
    }
}

TEST_F(GenerateConfigTest, ValidatesEachTupleBeforeCombiningTomlAliases)
{
    for (const char* text : {"noise=[\"normal\"]\nn=[]\nnoise=[0, 1]",
                             "peak=[\"gauss\", 10, 0, 1, 1]\np=[\"triangle\", 20, 0]",
                             "n=[\"normal\", 0, 1]\npeak=[]\nnoise=[\"bogus\", 0, 1]"}) {
        SCOPED_TRACE(text);
        writeConfig(text);
        EXPECT_THROW(parse({"-c", file}), CLI::ParseError);
        EXPECT_EQ(callbackCount, 0);
    }
}

TEST_F(GenerateConfigTest, DoesNotDispatchForMissingFile)
{
    EXPECT_THROW(parse({"-c", file}), CLI::FileError);
    EXPECT_EQ(callbackCount, 0);
}

TEST_F(GenerateConfigTest, ChecksFileOptionEvenWhenCliWouldReplaceIt)
{
    writeConfig("bits=12\n");
    EXPECT_THROW(parse({"--bits", "8", "-c", file}), CLI::ValidationError);
    EXPECT_EQ(callbackCount, 0);
}

TEST_F(GenerateConfigTest, InvalidCliOptionStopsDispatchAfterValidFile)
{
    writeConfig(populatedToml);
    EXPECT_THROW(parse({"-c", file, "--bits", "12"}), CLI::ValidationError);
    EXPECT_EQ(callbackCount, 0);
}

TEST_F(GenerateConfigTest, InvalidFileNoiseOrBoundsStopDispatchEvenWithValidOverrides)
{
    writeConfig("noise=[\"uniform\", 3, 2]\n");
    EXPECT_THROW(parse({"--noise", "normal", "0", "1", "-c", file}), CLI::ValidationError);
    EXPECT_EQ(callbackCount, 0);

    writeConfig("bounds=[20, 10, -5, 5]\n");
    EXPECT_THROW(parse({"-c", file, "--bounds", "10", "20", "-5", "5"}), CLI::ValidationError);
    EXPECT_EQ(callbackCount, 0);
}

TEST_F(GenerateConfigTest, InvalidCliNoiseOrBoundsLeaveFileValuesIntactBeforeDispatch)
{
    writeConfig(populatedToml);
    EXPECT_THROW(parse({"-c", file, "-n", "normal", "0", "2", "-n", "normal", "0", "-1"}),
                 CLI::ValidationError);
    EXPECT_EQ(callbackCount, 0);
    EXPECT_EQ(g_synconvConfig.noises, (std::vector<NoiseTuple>{{"uniform", -1, 3}}));

    EXPECT_THROW(parse({"--bounds", "10", "20", "5", "-5", "-c", file}), CLI::ValidationError);
    EXPECT_EQ(callbackCount, 0);
    EXPECT_EQ(g_synconvConfig.bounds, std::make_tuple(10, 200, -30, 40));
}

TEST_F(GenerateConfigTest, EmptyCliBitDepthIsRejectedBeforeDispatch)
{
    EXPECT_THROW(parse({"--bits", ""}), CLI::ParseError);
    EXPECT_EQ(callbackCount, 0);
}

} // namespace
} // namespace synconv
