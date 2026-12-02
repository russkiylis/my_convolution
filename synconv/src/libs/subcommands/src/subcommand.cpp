#include "subcommand.h"

#include "global.h"

#include <cmath>
#include <tuple>
#include <unordered_map>
#include <utility>

namespace synconv
{

namespace
{
void normalizeTupleGroups(CLI::ConfigItem& item, std::size_t fieldsPerTuple)
{
    std::vector<std::string> fields;
    const auto requireCompleteTuples = [&] {
        if (fields.size() % fieldsPerTuple != 0) {
            throw CLI::ValidationError(item.name, "Неполная запись: требуется полей " + std::to_string(fieldsPerTuple));
        }
    };

    for (const auto& token : item.inputs) {
        if (!token.starts_with('[') || !token.ends_with(']')) {
            fields.push_back(token);
            continue;
        }

        requireCompleteTuples();
        auto row = CLI::detail::split_up(token.substr(1, token.size() - 2), ',');
        if (row.size() != fieldsPerTuple) {
            throw CLI::ValidationError(item.name, "Во вложенной записи полей " + std::to_string(row.size()) +
                ", требуется " + std::to_string(fieldsPerTuple));
        }
        for (auto& field : row) {
            try {
                CLI::detail::process_quoted_string(field);
            } catch (const std::invalid_argument& ex) {
                throw CLI::ValidationError(item.name, ex.what());
            }
            fields.push_back(std::move(field));
        }
    }
    requireCompleteTuples();
    for (const auto& field : fields) {
        if (field.empty() || field == "%%" || (field.starts_with('[') && field.ends_with(']'))) {
            throw CLI::ValidationError(item.name, "Ожидается непустое скалярное значение");
        }
    }
    item.inputs = std::move(fields);
}

class SynconvConfigTOML final : public CLI::ConfigTOML
{
    static int canonicalizeNameAndGetTupleWidth(std::string& name)
    {
        if (name == "p" || name == "peak") {
            name = "peak";
            return std::tuple_size_v<PeakTuple>;
        }
        if (name == "n" || name == "noise") {
            name = "noise";
            return std::tuple_size_v<NoiseTuple>;
        }
        if (name == "b") {
            name = "bits";
        }
        return 0;
    }

public:
    SynconvConfigTOML() { mergeRepeatedFields = false; }

    std::vector<CLI::ConfigItem> from_config(std::istream& input) const override
    {
        std::vector<CLI::ConfigItem> configItems;
        std::unordered_map<std::string, std::size_t> positions;
        for (auto& field : CLI::ConfigTOML::from_config(input)) {
            if (!field.parents.empty()) {
                configItems.push_back(std::move(field));
                continue;
            }
            // Старые версии create-config записывали verbose вместе с параметрами генерации.
            if (field.name == "verbose") {
                continue;
            }

            const int width = canonicalizeNameAndGetTupleWidth(field.name);
            if (width != 0) {
                // [] и старое значение "" обозначают пустую коллекцию.
                if (field.inputs.empty() || (field.inputs.size() == 1 && field.inputs.front().empty())) {
                    continue;
                }
                normalizeTupleGroups(field, width);
            }

            const auto [position, first] = positions.try_emplace(field.name, configItems.size());
            if (first) {
                // Пустой seed означает «без фиксированного seed», но ключ уже встретился.
                if (field.name == "seed" && (field.inputs.empty() ||
                        (field.inputs.size() == 1 && field.inputs.front().empty()))) {
                    g_synconvConfig.useSeed = false;
                    continue;
                }
                configItems.push_back(std::move(field));
            } else if (width != 0) {
                auto& values = configItems[position->second].inputs;
                values.insert(values.end(), field.inputs.begin(), field.inputs.end());
            } else {
                throw CLI::ConfigError(field.name + ": параметр указан в конфигурации несколько раз");
            }
        }
        return configItems;
    }
};
} // namespace

Subcommand::Subcommand(CLI::App* app)
    : m_app(app)
{
    if (g_verbosity > 3) {
        std::cerr << "Subcommand::Subcommand(CLI::App* app)";
    }
}

CLI::App* Subcommand::app() const
{
    if (g_verbosity > 3) {
        std::cerr << "Subcommand::app()" << std::endl;
    }
    return m_app;
}

CLI::App* Subcommand::subApp() const
{
    if (g_verbosity > 3) {
        std::cerr << "Subcommand::subApp()" << std::endl;
    }
    return m_subApp;
}

void Subcommand::registerConfigOptions(CLI::App& options)
{
    options.set_help_flag("-h,--help", "Показать эту справку и выйти")->group("Базовые флаги");
    options.config_formatter(std::make_shared<SynconvConfigTOML>());
    options.allow_config_extras(CLI::ConfigExtrasMode::Error);

    // Добавление опции для создания пика
    options.add_option_function<std::vector<PeakTuple>>("-p,--peak",
        [](std::vector<PeakTuple> const &peaks)
        {
            for (const auto &peak : peaks) {
                const double azimuth = std::get<1>(peak);
                const double elevation = std::get<2>(peak);

                if (!(0.0 <= azimuth && azimuth <= 360.0 &&
                      -90.0 <= elevation && elevation <= 90.0)) {
                    throw CLI::ValidationError("--peak", "Координаты пика вне допустимого диапазона");
                }

                const double amplitude = std::get<3>(peak);
                const double width = std::get<4>(peak);

                if (!std::isfinite(amplitude) || !std::isfinite(width)) {
                    throw CLI::ValidationError("--peak", "Амплитуда и ширина пика должны быть конечными");
                }


                if (g_verbosity > 1) {
                    std::cerr << "Добавлен пик [тип:азимут:угол места:амплитуда:СКО/полуширина]:["
                    << std::get<0>(peak) << ":"
                    << std::get<1>(peak) << ":"
                    << std::get<2>(peak) << ":"
                    << std::get<3>(peak) << ":"
                    << std::get<4>(peak) << "]"
                    << std::endl;
                }
            }
            g_synconvConfig.peaks = peaks;
        },
        "Добавить пик. Пример: -p gauss 180 0 25 5")
    ->type_name("[тип] [азимут] [угол места] [амплитуда] [СКО/полуширина]")
    ->allow_extra_args(false)
    ->group("Настройка пиков и шума")
    ->transform(CLI::IsMember({"gauss", "triangle", "rectangle"}, CLI::ignore_case, CLI::ignore_underscore).application_index(0).description("Тип пика [gauss, triangle, rectangle]"))
    ->check(CLI::Range(0.0, 360.0).application_index(1).description("Азимут в пределах [0 360]"))
    ->check(CLI::Range(-90.0, 90.0).application_index(2).description("Угол места в пределах [-90 90]"))
    ->check(CLI::PositiveNumber.application_index(3).description("Амплитуда >0"))
    ->check(CLI::PositiveNumber.application_index(4).description("СКО/полуширина >0"));


    // Добавление опции для создания шума
    options.add_option_function<std::vector<NoiseTuple>>("-n,--noise",
        [](std::vector<NoiseTuple> const &noises)
        {
            for (const auto& [type, first, second] : noises) {
                if (g_verbosity > 2) {
                    std::cerr << "Проверка шума [тип:матожидание/минимум:СКО/максимум]:["
                              << type << ":" << first << ":" << second << "]" << std::endl;
                }
                if (!std::isfinite(first) || !std::isfinite(second)) {
                    throw CLI::ValidationError("-n", "Оба параметра шума должны быть конечными");
                }
                if (type == "normal" && second < 0) {
                    throw CLI::ValidationError("-n", "СКО не может быть меньше 0!");
                }
                if (type == "uniform" && first > second) {
                    throw CLI::ValidationError("-n", "Минимум шума не может быть больше максимума!");
                }
                if (type == "uniform" && !std::isfinite(second - first)) {
                    throw CLI::ValidationError("-n", "Разность максимума и минимума шума слишком велика");
                }
            }
            g_synconvConfig.noises = noises;
            if (g_verbosity > 1) {
                for (const auto& [type, first, second] : noises) {
                    std::cerr << "Добавлен шум [тип:матожидание/минимум:СКО/максимум]:["
                              << type << ":" << first << ":" << second << "]" << std::endl;
                }
            }
        },
        "Добавить шум. Пример: -n normal 2 5")
        ->type_name("[тип] [матожидание/минимум] [СКО/максимум]")
        ->allow_extra_args(false)
        ->group("Настройка пиков и шума")
        ->transform(CLI::IsMember({"normal", "uniform"}, CLI::ignore_case, CLI::ignore_underscore).application_index(0).description("Тип шума [normal, uniform]"))
        ->check(CLI::TypeValidator<double>().application_index(1))
        ->check(CLI::TypeValidator<double>().application_index(2));

    // Добавление границ
    options.add_option_function<std::tuple<int, int, int, int>>("--bounds",
        [](std::tuple<int, int, int, int> const &bounds)
        {
            const auto& [minBearing, maxBearing, minAngle, maxAngle] = bounds;
            if (g_verbosity > 2) {
                std::cerr << "Проверка границ [minАзимут:maxАзимут:minУМ:maxУМ]:["
                          << minBearing << ":" << maxBearing << ":" << minAngle << ":" << maxAngle << "]" << std::endl;
            }
            if (minBearing > maxBearing) {
                throw CLI::ValidationError("--bounds", "Минимальный азимут не может быть больше максимального!");
            }
            if (minAngle > maxAngle) {
                throw CLI::ValidationError("--bounds", "Минимальный угол места не может быть больше максимального!");
            }
            g_synconvConfig.bounds = bounds;
            if (g_verbosity > 1) {
                std::cerr << "Добавлены границы [minАзимут:maxАзимут:minУМ:maxУМ]:["
                          << minBearing << ":" << maxBearing << ":" << minAngle << ":" << maxAngle << "]" << std::endl;
            }
        },
        "Добавить границы. Пример: --bounds 10 200 -30 30")
    ->type_name("[minАзимут] [maxАзимут] [minУМ] [maxУМ]")
    ->allow_extra_args(false)
    ->group("Настройка сетки")
    ->check(CLI::Range(0,360).application_index(0).description("minАзимут в пределах [0 360]"))
    ->check(CLI::Range(0,360).application_index(1).description("maxАзимут в пределах [0 360]"))
    ->check(CLI::Range(-90,90).application_index(2).description("minУМ в пределах [-90 90]"))
    ->check(CLI::Range(-90,90).application_index(3).description("minУМ в пределах [-90 90]"))
    ->default_val(g_synconvConfig.bounds);

    options.add_option_function<std::pair<std::string, std::string>>("--steps",
                                                                     [](std::pair<std::string, std::string> const &steps)
                                                                     {
                                                                         g_synconvConfig.steps = steps;

                                                                         if (g_verbosity > 1) {
                                                                             std::cerr << "Добавлены шаги [stepH:stepV]:["
                                                                                 << std::get<0>(steps) << ":"
                                                                                 << std::get<1>(steps) << "]"
                                                                                 << std::endl;
                                                                             }
                                                                     },
                                                                     "Добавить шаги градусной сетки. Пример: --steps 1 1"
           )
           ->type_name("[stepH:stepV]")
           ->allow_extra_args(false)
           ->group("Настройка сетки")
           ->check(CLI::IsMember({"0.1", "0.25", "0.5", "1"}))
           ->default_val(g_synconvConfig.steps);
    // Добавление шага

    // Добавление количества битов на значение
    options.add_option_function<int>("-b, --bits",
            [](const int value)
            {
                g_synconvConfig.bitsPerValue = value;

                if (g_verbosity > 1) {
                    std::cerr << "Добавлено количество битов на значение: "
                        << std::to_string(value)
                        << std::endl;
                }
            },
            "Добавить количество битов на значение. Пример: -b 16"
            )
        ->type_name("[количество]")
        ->allow_extra_args(false)
        ->group("Настройка кодирования")
        ->check(CLI::TypeValidator<int>())
        ->check(CLI::IsMember({2,3,4,5,6,7,8,16,32}).description("Количество битов может быть 2,3,4,5,6,7,8,16,32"))
        ->default_val(g_synconvConfig.bitsPerValue);

    // Добавление семечка
    options.add_option_function<uint32_t>("--seed",
        [](const uint32_t value)
        {
            if (!std::isfinite(value))
                throw CLI::ValidationError("--seed", "Семечко должно быть числом!");

            g_synconvConfig.seed = value;
            g_synconvConfig.useSeed = true;

            if (g_verbosity > 1) {
                std::cerr << "Добавлено семечко: "
                << std::to_string(value)
                << std::endl;
            }

        },
        "Добавить семечко для генерации шума. Пример: --seed 1337"
        )
    ->type_name("[seed]")
    ->allow_extra_args(false)
    ->group("Настройка пиков и шума")
    ->check(CLI::Range(uint32_t{0}, std::numeric_limits<uint32_t>::max()).description("Лимиты uint32_t"));
}

} // synconv
