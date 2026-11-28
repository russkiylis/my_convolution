#include <fstream>
#include <iostream>

#include "CLI11.hpp"
#include "generatesubcommand.h"
#include "createconfigsubcommand.h"
#include "subcommand.h"
#include "global.h"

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
        if (g_verbosity > 1) {
            std::cerr << "Начало генерации..." << std::endl;
        }
        // TODO: ЭТО МЕСТО ПОДКЛЮЧЕНИЯ САМОГО ГЕНЕРАТОРА
    }

    return 0;
}
