#pragma once
#include <string>
#include <tuple>
#include <utility>
#include <vector>

using PeakTuple = std::tuple<std::string, double, double, double, double>;
using NoiseTuple = std::tuple<std::string, double, double>;

struct SynconvConfig
{

    // Путь к файлу конфигурации
    std::string configPath {"config.toml"};

    // Конфигурация пиков. Один пик содержит в себе следующие значения:
    // - Тип пика (std::string) [gauss/triangle/rectangle]
    // - Азимут пика (float) [0-360]
    // - Угол места пика (float) [-90-90]
    // - Амплитуда пика (float) [>0]
    // - СКО/полуширина пика (float) [>0]
    std::vector<PeakTuple> peaks;

    // Конфигурация шумов. Один шум содержит в себе следующие значения:
    // - Тип шума (std::string) [normal/uniform]
    // - Конечное матожидание (normal) или минимум (uniform)
    // - Конечное СКО >= 0 (normal) или максимум >= минимума (uniform)
    std::vector<NoiseTuple> noises;

    // Границы по азимуту и углу места
    // - минимум азимута (int) [0-360]
    // - максимум азимута (int) [0-360]
    // - минимум угла места (int) [-90-90]
    // - максимум угла места (int) [-90-90]
    std::tuple<int, int, int, int> bounds {0, 360, -90, 90};

    // Шаги по азимуту и углу места в градусах: 0.1, 0.25, 0.5, 1 или 5.
    std::pair<std::string, std::string> steps {"1", "1"};

    // Количество битов на одно значение свёртки
    // [2,3,4,5,6,7,8,16,32]
    int bitsPerValue {8};

    // Выводить ли только свёртку, либо полный csv-строку всех необходимых для последующей распаковки значений
    bool onlyConv {false};

    // Выводить ли спарклайн-свёртку вместо обычной
    bool sparklineConv {false};

    // Семечко для генерации шума
    uint32_t seed;
    bool useSeed {false};
};
