#include "generatesubcommand.h"

#include "global.h"

#include <filesystem>
#include <fstream>

namespace synconv
{
GenerateSubcommand::GenerateSubcommand(CLI::App* app)
    : Subcommand(app)
{
    if (g_verbosity > 3) {
        std::cerr << "GenerateSubcommand::GenerateSubcommand(CLI::App* app)";
    }

    m_subApp = app->add_subcommand("generate", "Эта команда нужна для непосредственной генерации синтетической свёртки "
                                               "либо из файла конфигурации, либо посредством ввода флагов. "
                                               "На выходе может быть как csv-строка со всеми данными о свёртке "
                                               "В формате [minBearing],[maxBearing],[minAngle],[maxAngle],[stepH],[stepV],[bitsPerValue],[rows],[cols],[convMin],[convMax],[conv] "
                                               "либо только свёртка. Свёртка выводится пожатой и в hex-формате."
                                               "")->group("Подкоманды");
    m_subApp->fallthrough(true);

    // Опция для вставки конфига
    m_subApp->add_option_function<std::string>("-c, --config",
        [](const std::string& value)
        {
            if (g_verbosity > 1) {
                std::cerr << "Добавлен путь к файлу конфигурации:"
                << value
                << std::endl;
            }

            std::error_code error;
            if (std::filesystem::is_directory(value, error)) {
                throw CLI::FileError("Путь к конфигурации указывает на каталог: " + value);
            }
            std::ifstream configFile(value);
            if (!configFile.is_open()) {
                throw CLI::FileError::Missing(value);
            }

            // Парсим значения через отдельный app чтобы флаги не перекрывали друг друга
            CLI::App fileOptions;
            registerConfigOptions(fileOptions);
            fileOptions.parse_from_stream(configFile);
            if (configFile.bad()) {
                throw CLI::FileError("Ошибка чтения файла конфигурации: " + value);
            }
            g_synconvConfig.configPath = value;
        },
        "Путь к файлу конфигурации")
    ->callback_priority(CLI::CallbackPriority::PreRequirementsCheck)
    ->type_name("[путь к файлу конфигурации]")
    ->configurable(false)
    ->capture_default_str()
    ->group("Настройка ввода/вывода");

    // опция для указания того, выкидывать ли нам полный набор данных либо только свёртку
    m_subApp->add_flag_function("--only-conv",
        [](const bool value)
        {
            g_synconvConfig.onlyConv = value;

            if (g_verbosity > 1) {
                std::cerr << "Выводить только свёртку:"
                << value
                << std::endl;
            }
        },
        "Выводить ли только свёртку, вместо csv-строки со всеми нужными для последующей распаковки данными")
    ->configurable(false)
    ->capture_default_str()
    ->group("Настройка ввода/вывода");

    // опция для вывода пожатой свёртки вместо обычной
    m_subApp->add_flag_function("--sparkline-conv",
        [](const bool value)
        {
            g_synconvConfig.sparklineConv = value;

            if (g_verbosity > 1) {
                std::cerr << "Выводить спарклайн-свёртку вместо обычной:"
                << value
                << std::endl;
            }
        },
        "Вывести только hex спарклайна. Всегда 100 отсчётов по 5 бит, независимо от --bits")
    ->configurable(false)
    ->capture_default_str()
    ->group("Настройка ввода/вывода");

    registerConfigOptions(*m_subApp);
}
} // synconv
