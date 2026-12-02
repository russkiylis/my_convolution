#include "dbsparklineconvpacker.h"

#include <gtest/gtest.h>

#include <cstddef>
#include <numeric>
#include <stdexcept>
#include <vector>

namespace
{

TEST(SparklineTest, RepeatsOneColumnAcrossTheEntireProfile)
{
    std::vector<double> samples{7};
    DbSparklineConvPacker::getSparklineConv(samples, 1);
    EXPECT_EQ(samples, std::vector<double>(100, 7));
}

TEST(SparklineTest, PreservesEachColumnAtExactlyOneHundred)
{
    std::vector<double> row(100);
    std::iota(row.begin(), row.end(), 1.0);
    auto profile = row;
    DbSparklineConvPacker::getSparklineConv(profile, 100);
    EXPECT_EQ(profile, row);
}

TEST(SparklineTest, ExpandsNinetyNineColumnsWithoutLosingTheLastValue)
{
    std::vector<double> row(99);
    std::iota(row.begin(), row.end(), 1.0);
    auto expected = row;
    expected.insert(expected.begin(), 1.0);
    DbSparklineConvPacker::getSparklineConv(row, 99);
    EXPECT_EQ(row, expected);
}

TEST(SparklineTest, SumsRowsByColumnAndRepeatsShortProfilesProportionally)
{
    std::vector<double> samples{
        1, 20, 3,
        4, 10, 6,
        7,  1, 0
    };
    DbSparklineConvPacker::getSparklineConv(samples, 3);
    std::vector<double> expected(34, 12);
    expected.insert(expected.end(), 33, 31);
    expected.insert(expected.end(), 33, 9);
    EXPECT_EQ(samples, expected);
}

TEST(SparklineTest, PoolsUnevenGroupsAfterSummingRows)
{
    // With 250 columns the first groups are [0, 1], [2, 4], [5, 6].
    constexpr std::size_t columns = 250;
    std::vector<double> samples(2 * columns, 0);
    samples[0] = 8;
    samples[columns + 1] = 9;
    samples[4] = 7;
    samples[columns + 4] = 6;
    samples[5] = 11;
    samples.back() = 15;

    DbSparklineConvPacker::getSparklineConv(samples, columns);
    std::vector<double> expected(100, 0);
    expected[0] = 9;
    expected[1] = 13;
    expected[2] = 11;
    expected.back() = 15;
    EXPECT_EQ(samples, expected);
}

TEST(SparklineTest, RejectsEmptyAndIncompleteGrids)
{
    std::vector<double> samples{1, 2, 3};
    for (std::size_t width : {0u, 2u, 4u}) {
        SCOPED_TRACE(width);
        EXPECT_THROW(DbSparklineConvPacker::getSparklineConv(samples, width), std::invalid_argument);
        EXPECT_EQ(samples, (std::vector<double>{1, 2, 3}));
    }
    std::vector<double> empty;
    EXPECT_THROW(DbSparklineConvPacker::getSparklineConv(empty, 0), std::invalid_argument);
    EXPECT_THROW(DbSparklineConvPacker::getSparklineConv(empty, 1), std::invalid_argument);
}

} // namespace
