#include "createconfigsubcommand.h"
#include "global.h"

namespace synconv
{
CreateConfigSubcommand::CreateConfigSubcommand(CLI::App* app)
    : Subcommand(app)
{
    if (g_verbosity > 3) {
        std::cerr << "CreateConfigSubcommand::CreateConfigSubcommand(CLI::App* app)";
    }

    m_subApp = app->add_subcommand("create-config", "Эта команда нужна для создания файла конфигурации синтетической свёртки."
                                                    "Можно задать пики, шумы, параметры градусной сетки, а также количество битов на одно значение свёртки.")
    ->group("Подкоманды")
    ->footer("Пример: -vvv create-config -p gauss 1 1 1 1 -p triangle 1 1 1 1 -p rectangle 1 1 1 1 -n normal 1 1 -n uniform -1 1 --bounds 30 200 -30 30 --steps 0.5 1 --bits 16 -o мяу.toml \n\n"
             "— Мне тут написать что то прикольное? У меня не хватает воображения. \n"
             "— А что тебе говорит твоё сердце? \n"
             "— ... мяу");
    m_subApp->fallthrough(true);

    // Добавление опции выбора куда сохранить конфиг
    m_subApp->add_option("-o,--out", g_synconvConfig.configPath, "Куда сохранить файл") // Переделать в add_option_function чтобы добавить verbosity
    ->capture_default_str()->
    configurable(false)
    ->type_name("[путь к файлу конфигурации]")
    ->group("Настройка ввода/вывода");;

    registerConfigOptions(*m_subApp);
}

} // synconv