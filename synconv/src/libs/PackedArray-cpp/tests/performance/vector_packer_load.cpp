// Отдельный инструмент: по умолчанию 24 последовательных вектора по 100 MiB.
// Таймеры измеряют только вызовы библиотеки; проверка каждого элемента обязательна.
// --word-bits выбирает типы кодовых слов, --bits — битов на значение.
// --mib задаёт размер одного входа, --repeats — число входов для каждой пары.
// Это нагрузочная проверка корректности и времени, без нестабильного порога скорости.
#include <algorithm>
#include <chrono>
#include <climits>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

#include "VectorPacker.h"

namespace {

using Clock = std::chrono::steady_clock;
constexpr std::size_t bytesPerMiB = 1024 * 1024;
constexpr std::uint32_t denominator = 65536;

struct Options {
    std::size_t mib = 100;
    std::size_t repeats = 3;
    std::vector<unsigned> bits{2, 3, 4, 5, 6, 7, 8, 16};
    std::vector<unsigned> wordBits{16};
    std::string output;
};

struct Measurement {
    unsigned wordBits = 0;
    unsigned bits = 0;
    std::size_t repeat = 0;
    std::size_t expectedCount = 0;
    std::size_t expectedWords = 0;
    std::size_t actualWords = 0;
    std::size_t actualCount = 0;
    std::size_t codeMismatches = 0;
    std::size_t wordMismatches = 0;
    std::size_t inputMismatches = 0;
    std::size_t decodedReferenceMismatches = 0;
    std::size_t reconstructionFailures = 0;
    std::size_t nonfiniteCount = 0;
    double generationMs = 0;
    double packMs = 0;
    double unpackMs = 0;
    double checkingMs = 0;
    double maxAbsoluteError = 0;
    double maxReferenceError = 0;
    double allowedAbsoluteError = 0;
    bool correct = false;
    std::string error;
};

double elapsedMs(Clock::time_point begin, Clock::time_point end) {
    return std::chrono::duration<double, std::milli>(end - begin).count();
}

bool allowedBits(std::size_t bits) {
    return (bits >= 2 && bits <= 8) || bits == 16;
}

std::size_t positiveInteger(const std::string& text) {
    if (text.empty() || text.find_first_not_of("0123456789") != std::string::npos) {
        throw std::invalid_argument("expected a positive integer: " + text);
    }
    std::size_t consumed = 0;
    const auto value = std::stoull(text, &consumed);
    if (consumed != text.size() || value == 0 ||
        value > std::numeric_limits<std::size_t>::max()) {
        throw std::invalid_argument("integer is zero or too large: " + text);
    }
    return static_cast<std::size_t>(value);
}

void help() {
    std::cout << "Usage: packer_load_tests [--mib 100] [--repeats 3] "
                 "[--bits 2,3,4,5,6,7,8,16] [--word-bits 16] [--output result.csv]\n"
                 "--word-bits accepts a list from 8,16,32 (default: 16).\n"
                 "--bits accepts a list from 2 through 8, and 16.\n"
                 "Each selected word/value width pair is checked; value widths\n"
                 "larger than their word width are explicitly skipped.\n"
                 "Each case creates one float vector; cases run sequentially.\n"
                 "Returns 0 if all cases are correct, 1 for failed correctness or\n"
                 "case exceptions, 2 for invalid command line or output errors.\n";
}

Options parseOptions(int argc, char** argv) {
    Options options;
    for (int index = 1; index < argc; ++index) {
        const std::string argument = argv[index];
        if (index + 1 == argc) {
            throw std::invalid_argument("missing value for " + argument);
        }
        const std::string value = argv[++index];
        if (argument == "--mib") {
            options.mib = positiveInteger(value);
        } else if (argument == "--repeats") {
            options.repeats = positiveInteger(value);
        } else if (argument == "--output") {
            options.output = value;
        } else if (argument == "--bits" || argument == "--word-bits") {
            const bool choosingWords = argument == "--word-bits";
            auto& widths = choosingWords ? options.wordBits : options.bits;
            widths.clear();
            std::size_t begin = 0;
            do {
                const auto end = value.find(',', begin);
                const auto bits = positiveInteger(value.substr(begin, end - begin));
                if (choosingWords ? (bits != 8 && bits != 16 && bits != 32) : !allowedBits(bits)) {
                    throw std::invalid_argument(choosingWords
                        ? "word bits must be 8, 16, or 32"
                        : "bits must be 2 through 8, or 16");
                }
                if (std::find(widths.begin(), widths.end(), bits) != widths.end()) {
                    throw std::invalid_argument("duplicate width in " + argument);
                }
                widths.push_back(static_cast<unsigned>(bits));
                if (end == std::string::npos) {
                    break;
                }
                begin = end + 1;
            } while (true);
        } else {
            throw std::invalid_argument("unknown option: " + argument);
        }
    }
    // This also bounds count * bits and expected packed bytes below SIZE_MAX.
    if (options.mib > std::numeric_limits<std::size_t>::max() / (4 * bytesPerMiB)) {
        throw std::invalid_argument("--mib is too large for bit-count arithmetic");
    }
    return options;
}

// SplitMix64 finalizer: deterministic inputs, with a different stream per case.
// No floating-point distribution is used, so generated values are reproducible.
std::uint64_t mix(std::uint64_t value) {
    value = (value ^ (value >> 30)) * UINT64_C(0xbf58476d1ce4e5b9);
    value = (value ^ (value >> 27)) * UINT64_C(0x94d049bb133111eb);
    return value ^ (value >> 31);
}

std::uint32_t numerator(std::size_t index, std::uint64_t seed) {
    if (index == 0) return 0;
    if (index == 1) return denominator;
    return static_cast<std::uint32_t>(mix(static_cast<std::uint64_t>(index) + seed) %
                                      (denominator + UINT64_C(1)));
}

float sourceValue(std::uint32_t value) {
    // Every value -1 + k / 32768 is exactly representable by binary32.
    return static_cast<float>(value) / 32768.0f - 1.0f;
}

std::uint32_t referenceCode(std::uint32_t value, std::uint32_t maxCode) {
    // floor(((x + 1) / 2) * maxCode), evaluated as an exact integer ratio.
    return static_cast<std::uint32_t>((std::uint64_t{value} * maxCode) / denominator);
}

template <class Word>
Measurement measure(std::size_t mib, unsigned bits, std::size_t repeat) {
    constexpr unsigned wordBits = std::numeric_limits<Word>::digits;
    Measurement row;
    row.wordBits = wordBits;
    row.bits = bits;
    row.repeat = repeat;
    row.expectedCount = mib * bytesPerMiB / sizeof(float);
    const auto totalBits = row.expectedCount * bits;
    row.expectedWords = totalBits / wordBits + (totalBits % wordBits != 0);
    const auto maxCode = (std::uint32_t{1} << bits) - 1;
    const double roundingTolerance = 4.0 * std::numeric_limits<float>::epsilon();
    row.allowedAbsoluteError = 2.0 / maxCode + roundingTolerance;
    const std::uint64_t seed = mix(static_cast<std::uint64_t>(repeat)) ^
                               mix(UINT64_C(0x9e3779b97f4a7c15) + bits);

    try {
        const auto generationStart = Clock::now();
        std::vector<float> input(row.expectedCount);
        for (std::size_t index = 0; index < input.size(); ++index) {
            input[index] = sourceValue(numerator(index, seed));
        }
        row.generationMs = elapsedMs(generationStart, Clock::now());

        PackedArrayCpp::VectorPacker<float, Word> packer(bits);
        const auto packStart = Clock::now();
        auto packed = packer.pack(input);
        row.packMs = elapsedMs(packStart, Clock::now());
        row.actualWords = packed.size();

        // The exact input count remains the contract even if a future fixture
        // uses an input length that leaves padding in its last codeword.
        const auto unpackStart = Clock::now();
        auto decoded = packer.unpack(packed, -1.0f, 1.0f, input.size());
        row.unpackMs = elapsedMs(unpackStart, Clock::now());
        row.actualCount = decoded.size();

        const auto checkingStart = Clock::now();
        std::uint64_t expectedBuffer = 0;
        unsigned expectedBits = 0;
        std::size_t expectedWordIndex = 0;
        std::uint64_t actualBuffer = 0;
        unsigned actualBits = 0;
        std::size_t actualWordIndex = 0;

        for (std::size_t index = 0; index < row.expectedCount; ++index) {
            const auto integer = numerator(index, seed);
            const auto original = sourceValue(integer);
            const auto code = referenceCode(integer, maxCode);
            if (input[index] != original) ++row.inputMismatches;

            // Streaming reference writer: append codes to a reservoir and emit
            // complete words of the selected type. No fits/tail branch from
            // the library; the 64-bit reservoir holds at most 31 + 16 bits.
            expectedBuffer |= std::uint64_t{code} << expectedBits;
            expectedBits += bits;
            while (expectedBits >= wordBits) {
                if (expectedWordIndex >= packed.size() ||
                    packed[expectedWordIndex] != static_cast<Word>(expectedBuffer)) {
                    ++row.wordMismatches;
                }
                ++expectedWordIndex;
                expectedBuffer >>= wordBits;
                expectedBits -= wordBits;
            }

            // Independent streaming reader verifies the code of EVERY element,
            // including fields that span adjacent words.
            while (actualBits < bits && actualWordIndex < packed.size()) {
                actualBuffer |= std::uint64_t{packed[actualWordIndex++]} << actualBits;
                actualBits += wordBits;
            }
            if (actualBits < bits) {
                ++row.codeMismatches;
            } else {
                if ((actualBuffer & maxCode) != code) ++row.codeMismatches;
                actualBuffer >>= bits;
                actualBits -= bits;
            }

            // Compare the first N positions in their required order. Searching
            // for a plausible suffix would conceal resize + emplace_back bugs.
            if (index >= decoded.size() || !std::isfinite(decoded[index])) {
                ++row.decodedReferenceMismatches;
                ++row.reconstructionFailures;
                row.maxAbsoluteError = std::numeric_limits<double>::infinity();
                row.maxReferenceError = std::numeric_limits<double>::infinity();
                continue;
            }
            const auto restored = static_cast<double>(decoded[index]);
            const auto reference = -1.0 + (2.0 * code) / maxCode;
            const auto referenceError = std::abs(restored - reference);
            const auto reconstructionError = std::abs(restored - original);
            row.maxReferenceError = std::max(row.maxReferenceError, referenceError);
            row.maxAbsoluteError = std::max(row.maxAbsoluteError, reconstructionError);
            if (referenceError > roundingTolerance) ++row.decodedReferenceMismatches;
            if (reconstructionError > row.allowedAbsoluteError) ++row.reconstructionFailures;
        }
        for (float value : decoded) {
            if (!std::isfinite(value)) ++row.nonfiniteCount;
        }
        // Check the partial last word too, including its zero padding.
        if (expectedBits != 0 &&
            (expectedWordIndex >= packed.size() ||
             packed[expectedWordIndex] != static_cast<Word>(expectedBuffer))) {
            ++row.wordMismatches;
        }
        // Extra words are also wrong, regardless of their contents.
        if (packed.size() > row.expectedWords) {
            row.wordMismatches += packed.size() - row.expectedWords;
        }
        row.correct = row.actualWords == row.expectedWords &&
                      row.actualCount == row.expectedCount &&
                      row.wordMismatches == 0 && row.codeMismatches == 0 &&
                      row.inputMismatches == 0 && row.decodedReferenceMismatches == 0 &&
                      row.reconstructionFailures == 0 && row.nonfiniteCount == 0;
        row.checkingMs = elapsedMs(checkingStart, Clock::now());
    } catch (const std::exception& error) {
        row.error = error.what();
    } catch (...) {
        row.error = "unknown exception";
    }
    return row;
}

Measurement measure(std::size_t mib, unsigned wordBits, unsigned bits, std::size_t repeat) {
    switch (wordBits) {
    case 8: return measure<std::uint8_t>(mib, bits, repeat);
    case 16: return measure<std::uint16_t>(mib, bits, repeat);
    case 32: return measure<std::uint32_t>(mib, bits, repeat);
    default: throw std::invalid_argument("unsupported codeword width");
    }
}

double throughput(std::size_t mib, double milliseconds) {
    return milliseconds > 0 ? static_cast<double>(mib) * 1000.0 / milliseconds : 0;
}

std::string csvString(const std::string& value) {
    std::string quoted = "\"";
    for (const char character : value) {
        if (character == '"') quoted += '"';
        quoted += character;
    }
    return quoted + '"';
}

void writeCsvHeader(std::ostream& output) {
    output << "word_bits,bits,repeat,input_mib,expected_value_count,expected_word_count,actual_word_count,"
              "actual_decoded_count,generation_ms,pack_ms,unpack_ms,checking_ms,"
              "pack_input_mib_s,unpack_input_mib_s,input_mismatches,code_mismatches,"
              "word_mismatches,decoded_reference_mismatches,reconstruction_failures,"
              "nonfinite_decoded_count,max_abs_error,allowed_abs_error,max_reference_error,"
              "correctness,error\n";
}

void writeCsvRow(std::ostream& output, std::size_t mib, const Measurement& row) {
    output << std::setprecision(12) << row.wordBits << ',' << row.bits << ',' << row.repeat << ',' << mib << ','
           << row.expectedCount << ',' << row.expectedWords << ',' << row.actualWords << ','
           << row.actualCount << ',' << row.generationMs << ',' << row.packMs << ','
           << row.unpackMs << ',' << row.checkingMs << ',' << throughput(mib, row.packMs) << ','
           << throughput(mib, row.unpackMs) << ',' << row.inputMismatches << ','
           << row.codeMismatches << ',' << row.wordMismatches << ','
           << row.decodedReferenceMismatches << ',' << row.reconstructionFailures << ','
           << row.nonfiniteCount << ',' << row.maxAbsoluteError << ',' << row.allowedAbsoluteError
           << ',' << row.maxReferenceError << ',' << (row.correct ? "true" : "false") << ','
           << csvString(row.error) << '\n';
}

} // namespace

int main(int argc, char** argv) {
    static_assert(sizeof(float) == 4 && std::numeric_limits<float>::is_iec559,
                  "This load fixture requires 32-bit IEEE-754 float");
    if (argc == 2 && std::string(argv[1]) == "--help") {
        help();
        return 0;
    }
    try {
        const auto options = parseOptions(argc, argv);
        std::ofstream csv;
        if (!options.output.empty()) {
            csv.open(options.output);
            if (!csv) throw std::runtime_error("cannot open CSV output: " + options.output);
            writeCsvHeader(csv);
        }
        std::cout << "Input per case: " << options.mib << " MiB of float; " << options.repeats
                  << " repeat(s) per word/value width pair, sequential allocations.\n"
                     "Times include allocations inside pack/unpack, exclude generation/checking.\n";
        std::size_t failures = 0;
        std::size_t measuredCases = 0;
        std::size_t skippedPairs = 0;
        for (unsigned wordBits : options.wordBits) {
            for (unsigned bits : options.bits) {
                // Constructor rejection has unit coverage; this tool measures
                // only formats whose fields fit the selected codeword type.
                if (bits > wordBits) {
                    std::cout << "SKIPPED: word_bits=" << wordBits << " bits=" << bits
                              << " (value width exceeds codeword width).\n";
                    ++skippedPairs;
                    continue;
                }
                // A small warm-up is validated but omitted from reported times.
                // A 1 MiB run remains bounded and uses the same validation.
                const auto warmup = measure(1, wordBits, bits, 0);
                if (!warmup.correct) {
                    std::cout << "Warm-up word_bits=" << wordBits << " bits=" << bits
                              << ": correctness=false";
                    if (!warmup.error.empty()) std::cout << " error=" << warmup.error;
                    std::cout << '\n';
                    ++failures;
                }
                for (std::size_t repeatIndex = 0; repeatIndex < options.repeats; ++repeatIndex) {
                    const auto row = measure(options.mib, wordBits, bits, repeatIndex + 1);
                    ++measuredCases;
                    if (!row.correct) ++failures;
                    std::cout << std::fixed << std::setprecision(3)
                              << "word_bits=" << wordBits << " bits=" << bits << " repeat=" << row.repeat
                              << " pack_ms=" << row.packMs << " unpack_ms=" << row.unpackMs
                              << " pack_MiB_s=" << throughput(options.mib, row.packMs)
                              << " unpack_MiB_s=" << throughput(options.mib, row.unpackMs)
                              << " correctness=" << (row.correct ? "true" : "false")
                              << " words=" << row.actualWords << '/' << row.expectedWords
                              << " decoded=" << row.actualCount << '/' << row.expectedCount
                              << " code_mismatches=" << row.codeMismatches
                              << " word_mismatches=" << row.wordMismatches
                              << " reconstruction_failures=" << row.reconstructionFailures
                              << " max_abs_error=" << row.maxAbsoluteError;
                    if (!row.error.empty()) std::cout << " error=" << row.error;
                    std::cout << '\n' << std::flush;
                    if (csv.is_open()) {
                        writeCsvRow(csv, options.mib, row);
                        csv.flush();
                        if (!csv) throw std::runtime_error("failed writing CSV output");
                    }
                }
            }
        }
        if (failures != 0) {
            std::cout << "FAILED: " << failures << " case(s), including warm-ups. "
                         "Timing numbers describe incorrect processing; "
                         "they are not performance of a validated implementation.\n";
            return 1;
        }
        if (measuredCases == 0) {
            throw std::invalid_argument("no compatible word/value width pairs were selected");
        }
        std::cout << "PASSED: " << measuredCases
                  << " measured cases and their warm-ups satisfied correctness checks; "
                  << skippedPairs << " incompatible pair(s) skipped.\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "packer_load_tests: " << error.what() << '\n';
        return 2;
    }
}
