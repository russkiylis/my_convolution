#include <cmath>
#include <csignal>
#include <fstream>
#include <iostream>

#include "CLI11.hpp"
#include "generatesubcommand.h"
#include "createconfigsubcommand.h"
#include "dbsparklineconvpacker.h"
#include "detail.h"
#include "generator.h"
#include "subcommand.h"
#include "global.h"
#include "VectorPacker.h"

template
<typename T>
void joinStringsCsv(std::string& resultString, T arg)
{
    resultString += arg;
}

template
<typename T, typename ...Ts>
void joinStringsCsv(std::string& resultString, T& arg1, Ts&... args)
{
    resultString += std::to_string(arg1);
    resultString += ',';

    joinStringsCsv(resultString, args...);
}

int main(const int argc, char** argv) {

    CLI::App app{"CLI-программа для создания синтетических свёрток. Made with love by russkiylis, ChatGPT Astra 6.2 & Gemini 4 Hydrogen, copyleft (ɔ) 2026"};
    argv = app.ensure_utf8(argv);
    app.require_subcommand(1);

    // Базовые флаги
    app.set_help_flag("-h,--help", "Показать эту справку и выйти")->group("Базовые флаги");
    app.set_version_flag("--version", "Версия самая лучшая: " APP_VERSION, "Отобразить версию программы и выйти")->group("Базовые флаги");
    app.add_flag_function("-v,--verbose",
    [](const int value)
    {
        g_verbosity = value;
        std::cerr << "Подробность вывода изменена на: " << value << std::endl;
    },
    "Увеличить подробность вывода"
    )->group("Базовые флаги")
    ->configurable(false)
    ->callback_priority(CLI::CallbackPriority::First);

    // Добавление субкомманд
    std::vector<std::unique_ptr<synconv::Subcommand>> subcommands;
    subcommands.push_back(std::make_unique<synconv::CreateConfigSubcommand>(&app));
    subcommands.push_back(std::make_unique<synconv::GenerateSubcommand>(&app));

    const auto createConfigSubcommand = dynamic_cast<synconv::CreateConfigSubcommand *>(subcommands[0].get());
    const auto generateSubcommand = dynamic_cast<synconv::GenerateSubcommand *>(subcommands[1].get());

    CLI11_PARSE(app, argc, argv);

    if (createConfigSubcommand->subApp()->parsed()) {
        const auto config = createConfigSubcommand->subApp()->config_to_str(true, true);
        const auto& path = g_synconvConfig.configPath;
        std::ofstream out(path);
        if (!out.is_open()) {
            return app.exit(CLI::FileError("Не удалось открыть файл конфигурации для записи: " + path));
        }
        out << config;
        out.close();
        if (!out) {
            return app.exit(CLI::FileError("Ошибка записи файла конфигурации: " + path));
        }

        if (g_verbosity > 1) {
            std::cerr << "Файл конфигурации сохранён." << std::endl;
        }
    }

    if (generateSubcommand->subApp()->parsed()) {

        auto begTime = std::chrono::steady_clock::now();
        if (g_verbosity > 0) {
            std::cerr << "Начало генерации..." << std::endl;
        }

        // ЭТО МЕСТО ПОДКЛЮЧЕНИЯ САМОГО ГЕНЕРАТОРА
        synconv::Generator::Config generatorConfig;
        generatorConfig.horizontal.minDeg = std::get<0>(g_synconvConfig.bounds);
        generatorConfig.horizontal.maxDeg = std::get<1>(g_synconvConfig.bounds);
        generatorConfig.horizontal.stepDeg = std::stod(std::get<0>(g_synconvConfig.steps));

        generatorConfig.vertical.minDeg = std::get<2>(g_synconvConfig.bounds);
        generatorConfig.vertical.maxDeg = std::get<3>(g_synconvConfig.bounds);
        generatorConfig.vertical.stepDeg = std::stod(std::get<1>(g_synconvConfig.steps));

        for (auto& peak : g_synconvConfig.peaks) {
            synconv::Generator::Peak peakConfig{};

            std::string peakType = std::get<0>(peak);
            double peakBearing = std::get<1>(peak);
            double peakAngle = std::get<2>(peak);
            double peakAmplitude = std::get<3>(peak);
            double peakWidth = std::get<4>(peak);

            if (peakType == "gauss") {
                peakConfig.shape = synconv::Generator::PeakShape::gaussian;
            } else if (peakType == "triangle") {
                peakConfig.shape = synconv::Generator::PeakShape::triangle;
            } else if (peakType == "rectangle") {
                peakConfig.shape = synconv::Generator::PeakShape::rectangle;
            }

            peakConfig.azimuthDeg = peakBearing;
            peakConfig.elevationDeg = peakAngle;
            peakConfig.amplitude = peakAmplitude;
            peakConfig.widthDeg = peakWidth;

            generatorConfig.peaks.push_back(peakConfig);
        }

        for (auto& noise : g_synconvConfig.noises) {
            synconv::Generator::Noise noiseConfig;

            std::string noiseType = std::get<0>(noise);
            double noiseParam1 = std::get<1>(noise);    // Матожидание либо минимум
            double noiseParam2 = std::get<2>(noise);    // СКО либо максимум

            if (noiseType == "normal") {
                noiseConfig = synconv::Generator::NormalNoise {noiseParam1, noiseParam2};
            } else if (noiseType == "uniform") {
                noiseConfig = synconv::Generator::UniformNoise {noiseParam1, noiseParam2};
            }

            generatorConfig.noises.push_back(noiseConfig);
        }

        if (g_synconvConfig.useSeed) {
            generatorConfig.seed = g_synconvConfig.seed;
        }

        // Генерация и запаковка
        std::vector<double> unpackedConv = synconv::Generator::generate(generatorConfig);
        // Границы CLI целые, каждый допустимый шаг делит один градус нацело.
        const auto& horizontal = generatorConfig.horizontal;
        const auto cols = std::lround((horizontal.maxDeg - horizontal.minDeg) / horizontal.stepDeg) + 1;
        const int bitsPerValue = g_synconvConfig.sparklineConv ? 5 : g_synconvConfig.bitsPerValue;
        if (g_synconvConfig.sparklineConv) {
            DbSparklineConvPacker::getSparklineConv(unpackedConv, cols);
        }
        PackedArrayCpp::VectorPacker<double, uint32_t> packer(bitsPerValue);
        const auto packedConv = packer.pack(unpackedConv);

        std::string hex;
        std::array<PackedArrayCpp::detail::HexPair, 256> lut{};
        for (std::size_t i = 0; i < 256; ++i) {
            constexpr char hexDigits[] = "0123456789abcdef";
            lut[i].c[0] = hexDigits[i >> 4 & 0x0F]; // Старшая 4-битная половинка
            lut[i].c[1] = hexDigits[i & 0x0F];        // Младшая 4-битная половинка
        }

        for (auto& cw : packedConv) {
            for (int mover = 24; mover >= 0; mover -= 8) {
                uint32_t mask = 255u << mover;

                uint32_t extractedByte = (cw & mask) >> mover;
                hex += lut[extractedByte].c[0];
                hex += lut[extractedByte].c[1];
            }
        }

#ifdef SIGPIPE
        // При закрытом читателе конвейера обрабатываем ошибку через std::cout.
        std::signal(SIGPIPE, SIG_IGN);
#endif
        if (g_synconvConfig.sparklineConv || g_synconvConfig.onlyConv) {
            std::cout << hex;
        } else {
            const auto rows = unpackedConv.size() / cols;
            const auto [minConv, maxConv] = std::minmax_element(unpackedConv.begin(), unpackedConv.end());
            std::string output;
            joinStringsCsv(output,
                generatorConfig.horizontal.minDeg,
                generatorConfig.horizontal.maxDeg,
                generatorConfig.vertical.minDeg,
                generatorConfig.vertical.maxDeg,
                generatorConfig.horizontal.stepDeg,
                generatorConfig.vertical.stepDeg,
                bitsPerValue,
                rows,
                cols,
                *minConv,
                *maxConv,
                hex);
            std::cout << output << '\n';
        }
        if (!std::cout.flush()) {
            return app.exit(CLI::FileError("Не удалось записать результат в stdout"));
        }

        auto endTime = std::chrono::steady_clock::now();

        if (g_verbosity > 0) {
            auto elapsedTime = endTime - begTime;
            auto us = std::chrono::duration_cast<std::chrono::microseconds>(elapsedTime).count();
            std::cerr << "Затраченное время: " << us << "мкс" << std::endl;
        }
    }

    return 0;
}
