#include "createconfigsubcommand.h"
#include "generatesubcommand.h"
#include "global.h"

#include <gtest/gtest.h>

#include <sstream>
#include <string>
#include <vector>

namespace synconv
{
namespace
{

std::string createConfig(const std::string& commandLine)
{
    g_synconvConfig = {};
    CLI::App app;
    CreateConfigSubcommand create(&app);
    app.parse(commandLine);
    return create.subApp()->config_to_str(true, true);
}

SynconvConfig readConfig(const std::string& text)
{
    g_synconvConfig = {};
    CLI::App app;
    GenerateSubcommand generate(&app);
    std::istringstream input(text);
    generate.subApp()->parse_from_stream(input);
    return g_synconvConfig;
}

TEST(ConfigOptionsTest, EmptyCreateConfigRoundTripsWithDefaultBounds)
{
    const auto config = readConfig(createConfig("create-config"));
    EXPECT_TRUE(config.peaks.empty());
    EXPECT_TRUE(config.noises.empty());
    EXPECT_EQ(config.bounds, SynconvConfig{}.bounds);
}

TEST(ConfigOptionsTest, ReadsMissingAndEmptyCollections)
{
    for (const std::string text : {"", "peak=[]\nnoise=[]", "peak=\"\"\nnoise=\"\""}) {
        SCOPED_TRACE(text);
        const auto config = readConfig(text);
        EXPECT_TRUE(config.peaks.empty());
        EXPECT_TRUE(config.noises.empty());
    }
}

TEST(ConfigOptionsTest, EmptyCollectionPreservesPopulatedCollection)
{
    const std::vector<PeakTuple> expectedPeaks{{"gauss", 180, 0, 25, 5}};
    const std::vector<NoiseTuple> expectedNoises{{"uniform", -1, 1}};
    for (const std::string emptyValue : {"[]", "\"\""}) {
        SCOPED_TRACE(emptyValue);
        const auto withPeak = readConfig("noise=" + emptyValue + "\npeak=[\"gauss\", 180, 0, 25, 5]");
        EXPECT_EQ(withPeak.peaks, expectedPeaks);
        EXPECT_TRUE(withPeak.noises.empty());

        const auto withNoise = readConfig("noise=[\"uniform\", -1, 1]\npeak=" + emptyValue);
        EXPECT_TRUE(withNoise.peaks.empty());
        EXPECT_EQ(withNoise.noises, expectedNoises);
    }
}

TEST(ConfigOptionsTest, MultipleTuplesAndExplicitBoundsRoundTrip)
{
    const auto config = readConfig(createConfig("create-config -p gauss 10 0 2 1 -p triangle 45 5 8 2 "
                                                "-n normal 0 2 -n uniform -1 1 --bounds 10 200 -30 40"));
    const std::vector<PeakTuple> expectedPeaks{{"gauss", 10, 0, 2, 1}, {"triangle", 45, 5, 8, 2}};
    const std::vector<NoiseTuple> expectedNoises{{"normal", 0, 2}, {"uniform", -1, 1}};
    EXPECT_EQ(config.peaks, expectedPeaks);
    EXPECT_EQ(config.noises, expectedNoises);
    EXPECT_EQ(config.bounds, std::make_tuple(10, 200, -30, 40));
}

TEST(ConfigOptionsTest, RejectsMalformedNonemptyTuples)
{
    for (const auto* text : {"peak=[\"gauss\", 0, 0, 1]", "noise=[\"normal\", 1]",
                             "peak=[\"\", 0, 0, 1, 1]", "noise=[\"\", 0, 1]",
                             "peak=[\"gauss\", 361, 0, 1, 1]", "noise=[\"uniform\", \"bad\", 1]"}) {
        SCOPED_TRACE(text);
        EXPECT_THROW(readConfig(text), CLI::ParseError);
    }
}

TEST(ConfigOptionsTest, ReadsCompleteTuplesAcrossRepeatedKeys)
{
    const auto config = readConfig(
        "p=[\"gauss\", 20, 0, 4, 2, \"triangle\", 40, 10, 2, 1]\n"
        "p=[\"rectangle\", 45, 10, 5, 3]\n"
        "noise=[\"uniform\", -1, 1]\n"
        "noise=[\"normal\", 0, 0, \"uniform\", 2, 3]");
    const std::vector<PeakTuple> peaks{{"gauss", 20, 0, 4, 2}, {"triangle", 40, 10, 2, 1},
                                       {"rectangle", 45, 10, 5, 3}};
    const std::vector<NoiseTuple> noises{{"uniform", -1, 1}, {"normal", 0, 0}, {"uniform", 2, 3}};
    EXPECT_EQ(config.peaks, peaks);
    EXPECT_EQ(config.noises, noises);
}

TEST(ConfigOptionsTest, RejectsIncompleteTuplesAtRepeatedKeyBoundaries)
{
    for (const char* text : {
             "p=[\"gauss\", 20, 0, 4]\np=[2, \"triangle\", 40, 10, 2, 1]",
             "noise=[\"uniform\", -1]\nnoise=[1, \"normal\", 0, 1]",
             "peak=[\"rectangle\", 45, 10, 5, 3]\npeak=[\"gauss\", 30, 0, 4]",
             "n=[\"uniform\", -1, 1]\nn=[\"normal\", 0]",
         }) {
        SCOPED_TRACE(text);
        EXPECT_THROW(readConfig(text), CLI::ValidationError);
    }
}

TEST(ConfigOptionsTest, RejectsTupleSplitAcrossSingleFieldAssignments)
{
    for (const char* text : {
             "n=[\"normal\"]\nn=[0, 1]",
             "noise=[\"uniform\", -1]\nnoise=[1]",
             "p=[\"gauss\"]\np=[20, 0, 4, 2]",
             "peak=[\"triangle\", 40, 10, 2]\npeak=[1]",
             "noise=[\"normal\"]\nnoise=[0]\nnoise=[1]",
         }) {
        SCOPED_TRACE(text);
        EXPECT_THROW(readConfig(text), CLI::ValidationError);
    }
}

TEST(ConfigOptionsTest, AcceptsOneTupleSpanningMultipleLinesOfAnAssignment)
{
    const auto config = readConfig("n=[ # Gaussian noise\n\"normal\", 0, # ] in a comment\n1]\nn=[\"uniform\", -2, 2]");
    const std::vector<NoiseTuple> expected{{"normal", 0, 1}, {"uniform", -2, 2}};
    EXPECT_EQ(config.noises, expected);
}

TEST(ConfigOptionsTest, ReadsNestedMultilineArrayWithComments)
{
    const auto config = readConfig("noise=[ # an array of records\n"
                                   "  [normal, 0, 1], # ] in a comment\n"
                                   "  [uniform, -2, 2]\n"
                                   "] # end of array\n"
                                   "bits=16");
    EXPECT_EQ(config.noises, (std::vector<NoiseTuple>{{"normal", 0, 1}, {"uniform", -2, 2}}));
    EXPECT_EQ(config.bitsPerValue, 16);
}

TEST(ConfigOptionsTest, AcceptsCompleteSingleTokenBracketedRecordsBetweenEmptyArrays)
{
    const auto config = readConfig("n=[]\nn=[[normal,0,1]]\nn=[[uniform,-2,2]]\nn=[]");
    const std::vector<NoiseTuple> expected{{"normal", 0, 1}, {"uniform", -2, 2}};
    EXPECT_EQ(config.noises, expected);
}

TEST(ConfigOptionsTest, CountsFieldsInCli11BracketedTupleValues)
{
    const auto config = readConfig("n=[[normal,0,1],[uniform,-1,1]]");
    EXPECT_EQ(config.noises, (std::vector<NoiseTuple>{{"normal", 0, 1}, {"uniform", -1, 1}}));
    EXPECT_THROW(readConfig("n=[[normal,0,1],[uniform,-1]]"), CLI::ValidationError);
}

TEST(ConfigOptionsTest, ReadsQuotedTomlRowsForPeaksAndNoise)
{
    const auto config = readConfig(
        "peak=[[\"gauss\" , 20, 0, 4, 2] , ['triangle', 40, 10, 2, 1]]\n"
        "noise=[\n"
        "  [\"normal\", 0, 1], # first distribution\n"
        "  ['uniform', -2, 2],\n"
        "]\n");
    EXPECT_EQ(config.peaks, (std::vector<PeakTuple>{{"gauss", 20, 0, 4, 2}, {"triangle", 40, 10, 2, 1}}));
    EXPECT_EQ(config.noises, (std::vector<NoiseTuple>{{"normal", 0, 1}, {"uniform", -2, 2}}));
}

TEST(ConfigOptionsTest, RequiresExactlyOneCompleteTuplePerNestedRow)
{
    for (const char* text : {
             "n=[[normal, 0], [1, uniform, -2, 2]]",
             "p=[[gauss, 20, 0, 4], [2, triangle, 40, 10, 2, 1]]",
             "n=[[normal, 0, 1, uniform, -2, 2]]",
             "n=[[], [normal, 0, 1]]",
             "n=[[normal, [0], 1]]",
             "n=[[\"normal\", \"\", 1]]",
         }) {
        SCOPED_TRACE(text);
        EXPECT_THROW(readConfig(text), CLI::ValidationError);
    }
}

TEST(ConfigOptionsTest, RejectsMissingValuesInsideNonemptyTuples)
{
    EXPECT_THROW(readConfig("noise=[\"normal\", 0, \"\"]"), CLI::ValidationError);
    EXPECT_THROW(readConfig("peak=[\"gauss\", 0, 0, 1, \"\"]"), CLI::ValidationError);
}

TEST(ConfigOptionsTest, RejectsAnEmptyBitDepth)
{
    for (const char* text : {"bits=", "bits=\"\"", "bits=[]"}) {
        SCOPED_TRACE(text);
        EXPECT_THROW(readConfig(text), CLI::ParseError);
    }
}

TEST(ConfigOptionsTest, RejectsAnUnclosedTomlArray)
{
    for (const char* text : {"bounds=[20, 60, -10, 10\n", "noise=[\n[\"normal\", 0, 1]",
                             "bounds=[20, 60, -10, 10\n# ]", "noise=[\"normal, 0, 1\n]"}) {
        SCOPED_TRACE(text);
        EXPECT_THROW(readConfig(text), CLI::ConfigError);
    }
}

} // namespace
} // namespace synconv
