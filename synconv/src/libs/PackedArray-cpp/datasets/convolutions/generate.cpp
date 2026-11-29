// Синтетические демонстрационные данные; это заданные формы, а не измерения.
// Константы: шаг 1°, углы 0..360° включительно, 361 значение; последнее = первое.
// Сырой диапазон: 0..100, фактические min/max различаются между образцами.
// maxPool100: 360 уникальных отсчётов -> 100 корзин, без повторной точки.
// Библиотека проекта используется напрямую, её исходники не изменяются.
#include <algorithm>
#include <climits>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <functional>
#include <iomanip>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>
#include "../../src/VectorPacker.h"

namespace {
constexpr int uniqueCount = 360;
constexpr int sourceCount = 361;
constexpr int sparklineCount = 100;
constexpr double pi = 3.14159265358979323846;
struct Shape {
    const char* id;
    const char* name;
    const char* family;
    const char* description;
    float low, high;
    std::function<double(int)> value;
};
double distance(int x, double center) { return std::remainder(x - center, 360.0); }
double gauss(int x, double center, double sigma) {
    const double d = distance(x, center) / sigma;
    return std::exp(-0.5 * d * d);
}
double triangle(int x, double center, double halfWidth) {
    return std::max(0.0, 1.0 - std::abs(distance(x, center)) / halfWidth);
}
double square(int x, double center, double halfWidth) {
    return std::abs(distance(x, center)) <= halfWidth ? 1.0 : 0.0;
}
double spike(int x, int location, double amplitude = 1.0) { return x == location ? amplitude : 0.0; }

std::vector<Shape> shapes() {
    return {
        {"01_gaussian_wide", "Гауссов колокол — средний", "Гауссовы", "Центр 180°, σ=30°; полный диапазон 0..100.", 0, 100,
            [](int x) { return gauss(x, 180, 30); }},
        {"02_gaussian_narrow", "Гауссов колокол — узкий", "Гауссовы", "Центр 63°, σ=5°; дробные границы 4.34..67.2.", 4.34f, 67.2f,
            [](int x) { return gauss(x, 63, 5); }},
        {"03_gaussian_broad", "Гауссов колокол — широкий", "Гауссовы", "Центр 235°, σ=65°; широкая форма на круговой оси.", 8.5f, 82,
            [](int x) { return gauss(x, 235, 65); }},
        {"04_gaussian_seam", "Гауссов колокол через 0°", "Гауссовы", "Центр 358°, σ=14°; максимум пересекает границу 360°/0°.", 2, 94,
            [](int x) { return gauss(x, 358, 14); }},
        {"05_gaussian_double", "Два разнесённых колокола", "Гауссовы", "Центры 70°/245°, σ=12°/25°, относительные высоты 1/0.72.", 6, 91,
            [](int x) { return gauss(x, 70, 12) + 0.72 * gauss(x, 245, 25); }},
        {"06_gaussian_close", "Два близких колокола", "Гауссовы", "Центры 150°/176°, σ=9°/7°; два близких максимума.", 0, 78,
            [](int x) { return 0.9 * gauss(x, 150, 9) + gauss(x, 176, 7); }},
        {"07_gaussian_triple", "Три разных колокола", "Гауссовы", "Центры 30°/145°/282°, σ=6°/23°/11°; разные высоты и ширины.", 12, 88,
            [](int x) { return gauss(x, 30, 6) + 0.68 * gauss(x, 145, 23) + 0.85 * gauss(x, 282, 11); }},
        {"08_triangle_wide", "Широкий треугольник", "Треугольники", "Центр 150°, полуширина 85°; длинные линейные склоны.", 0, 100,
            [](int x) { return triangle(x, 150, 85); }},
        {"09_triangle_narrow", "Узкий треугольник", "Треугольники", "Центр 235°, полуширина 6°; тонкая вершина.", 7, 62,
            [](int x) { return triangle(x, 235, 6); }},
        {"10_triangle_asymmetric", "Асимметричный треугольник", "Треугольники", "Вершина 100°; левый склон 18°, правый 90°; 4.34..67.2.", 4.34f, 67.2f,
            [](int x) { double d = distance(x, 100); return std::max(0.0, 1.0 - std::abs(d) / (d < 0 ? 18.0 : 90.0)); }},
        {"11_triangle_seam", "Треугольник через 0°", "Треугольники", "Центр 3°, полуширина 28°; два края одного кругового пика.", 9, 93,
            [](int x) { return triangle(x, 3, 28); }},
        {"12_triangle_triple", "Три треугольника", "Треугольники", "Центры 50°/180°/290°, полуширины 22°/45°/12°.", 3, 86,
            [](int x) { return triangle(x, 50, 22) + 0.6 * triangle(x, 180, 45) + 0.8 * triangle(x, 290, 12); }},
        {"13_square_wide", "Широкая прямоугольная полка", "Прямоугольники", "Центр 170°, полуширина 52°; уровни 15 и 75.", 15, 75,
            [](int x) { return square(x, 170, 52); }},
        {"14_square_narrow", "Узкий прямоугольник", "Прямоугольники", "Центр 80°, полуширина 4°; девять отсчётов на верхнем уровне.", 0, 97,
            [](int x) { return square(x, 80, 4); }},
        {"15_square_multiple", "Три прямоугольные полки", "Прямоугольники", "Центры 55°/175°/293°; разные ширины и уровни.", 5, 90,
            [](int x) { return 0.6 * square(x, 55, 17) + square(x, 175, 29) + 0.8 * square(x, 293, 8); }},
        {"16_square_seam", "Прямоугольник через 0°", "Прямоугольники", "Центр 356°, полуширина 13°; проверка обоих краёв массива.", 10, 85,
            [](int x) { return square(x, 356, 13); }},
        {"17_staircase", "Лестница из пяти уровней", "Прямоугольники", "Пять последовательных полок от 40° до 289°, затем фон.", 2, 96,
            [](int x) { if (x < 40 || x >= 290) return 0.0; const double levels[] = {0.18, 0.4, 0.72, 1.0, 0.5}; return levels[(x - 40) / 50]; }},
        {"18_spike_single", "Одиночный игольчатый пик", "Резкие пики", "Один отсчёт на 127°; остальные на фоне 4.34.", 4.34f, 67.2f,
            [](int x) { return spike(x, 127); }},
        {"19_spikes_adjacent", "Четыре соседних резких пика", "Резкие пики", "Отсчёты 110°..113°: 0.72/1/0.5/0.94; pooling объединяет часть пиков.", 0, 100,
            [](int x) { return spike(x, 110, 0.72) + spike(x, 111) + spike(x, 112, 0.5) + spike(x, 113, 0.94); }},
        {"20_spikes_comb", "Гребёнка из шести игл", "Резкие пики", "Иглы через 60° от 30°, с разными высотами.", 5, 95,
            [](int x) { const double a[] = {0.35, 0.65, 1, 0.45, 0.85, 0.55}; return x >= 30 && (x - 30) % 60 == 0 ? a[(x - 30) / 60] : 0.0; }},
        {"21_spikes_seam", "Иглы на границе 360°/0°", "Резкие пики", "Пики 359°/0°/1° плюс 180°; 360° точно повторяет 0°.", 1, 99,
            [](int x) { return spike(x, 359) + spike(x, 0, 0.82) + spike(x, 1, 0.35) + spike(x, 180, 0.6); }},
        {"22_mixed_all", "Колокол, треугольник, полка и игла", "Смеси", "Гаусс 150° + треугольник 280° + полка 55° + игла 220°.", 4, 98,
            [](int x) { return 0.6 * gauss(x, 150, 30) + 0.8 * triangle(x, 280, 22) + 0.7 * square(x, 55, 12) + spike(x, 220, 1.2); }},
        {"23_mixed_plateau_spikes", "Широкая полка с иглами", "Смеси", "Полка и плавный фон около 180°, иглы 111° и 249°.", 8, 92,
            [](int x) { return 0.5 * square(x, 180, 75) + 0.2 * gauss(x, 180, 60) + spike(x, 111, 0.8) + spike(x, 249); }},
        {"24_smooth_periodic", "Периодические плавные волны", "Смеси", "Сумма первой и третьей круговых гармоник; плавный фон 20..80.", 20, 80,
            [](int x) { double t = x * pi / 180; return 0.5 + 0.25 * std::cos(t - 0.7) + 0.15 * std::cos(3 * t + 0.4); }},
        {"25_mixed_small_range", "Смесь с малым динамическим диапазоном", "Смеси", "Колокол, треугольник, полка и игла внутри 48.7..49.3.", 48.7f, 49.3f,
            [](int x) { return gauss(x, 65, 16) + 0.7 * triangle(x, 200, 33) + 0.5 * square(x, 300, 15) + spike(x, 247, 1.1); }}
    };
}

std::vector<float> sample(const Shape& shape) {
    std::vector<double> raw(uniqueCount);
    for (int i = 0; i < uniqueCount; ++i) raw[i] = shape.value(i);
    const auto extremes = std::minmax_element(raw.begin(), raw.end());
    const double low = *extremes.first, range = *extremes.second - low;
    if (!(range > 0)) throw std::runtime_error("Empty shape range");
    std::vector<float> result;
    for (double v : raw) {
        const double position = (v - low) / range;
        result.push_back(std::clamp(static_cast<float>(double(shape.low) + position * (double(shape.high) - double(shape.low))), shape.low, shape.high));
    }
    result.push_back(result.front());
    return result;
}

struct Pool { std::vector<float> values; std::vector<int> peaks; };
Pool maxPool100(const std::vector<float>& input) {
    if (input.size() != sourceCount || input.front() != input.back()) throw std::runtime_error("Expected a closed 361-point source");
    Pool p;
    for (int i = 0; i < sparklineCount; ++i) {
        const int begin = i * uniqueCount / sparklineCount;
        const int end = (i + 1) * uniqueCount / sparklineCount;
        const auto peak = std::max_element(input.begin() + begin, input.begin() + end);
        p.values.push_back(*peak);
        p.peaks.push_back(static_cast<int>(peak - input.begin()));
    }
    return p;
}
void array(std::ostream& out, const std::vector<float>& values) {
    out << '[' << std::setprecision(std::numeric_limits<float>::max_digits10);
    for (std::size_t i = 0; i < values.size(); ++i) { if (i) out << ','; out << values[i]; }
    out << ']';
}

void encoded(std::ostream& out, const std::vector<float>& input, unsigned bits, const Pool* pool = nullptr) {
    PackedArrayCpp::VectorPacker<float, std::uint8_t> packer(bits);
    const auto mm = std::minmax_element(input.begin(), input.end());
    const float low = *mm.first, high = *mm.second;
    const auto bytes = packer.pack(input);
    const auto restored = packer.unpack(bytes, low, high, input.size());
    double maxError = 0, squares = 0;
    for (std::size_t i = 0; i < input.size(); ++i) {
        const double error = double(restored[i]) - double(input[i]);
        maxError = std::max(maxError, std::abs(error)); squares += error * error;
    }
    if (restored.size() != input.size()) throw std::runtime_error("Decoded length mismatch");
    out << "{\"bits_per_value\":" << bits << ",\"count\":" << input.size()
        << ",\"min\":" << low << ",\"max\":" << high << ",\"byte_count\":" << bytes.size()
        << ",\"padding_bits\":" << bytes.size() * 8 - input.size() * bits << ",\"hex\":\"";
    constexpr char digits[] = "0123456789abcdef";
    for (auto byte : bytes) out << digits[byte >> 4] << digits[byte & 15];
    out << "\",\"quantization_step\":" << std::setprecision(17) << (double(high) - double(low)) / ((1u << bits) - 1)
        << ",\"max_abs_error\":" << maxError << ",\"rmse\":" << std::sqrt(squares / input.size())
        << ",\"decoded\":";
    array(out, restored);
    if (pool) {
        out << ",\"closed\":false,\"input\":"; array(out, input);
        out << ",\"angles_deg\":[";
        for (int i = 0; i < sparklineCount; ++i) {
            if (i) out << ',';
            out << (i * uniqueCount / sparklineCount + (i + 1) * uniqueCount / sparklineCount - 1) / 2.0;
        }
        out << "],\"bins\":[";
        for (int i = 0; i < sparklineCount; ++i) {
            if (i) out << ',';
            const int begin = i * uniqueCount / sparklineCount, end = (i + 1) * uniqueCount / sparklineCount;
            out << "{\"start_index\":" << begin << ",\"end_index_exclusive\":" << end
                << ",\"start_deg\":" << begin << ",\"end_deg\":" << end
                << ",\"peak_index\":" << pool->peaks[i] << '}';
        }
        out << ']';
    }
    out << '}';
}
} // namespace

int main(int argc, char** argv) {
    try {
        if (argc != 2) throw std::runtime_error("Usage: generate OUTPUT_JSON");
        std::ofstream out(argv[1]);
        out.exceptions(std::ios::badbit | std::ios::failbit);
        out << "{\"format_version\":\"vectorpacker-u8-lsb-v1\",\"constants\":{"
            "\"angle_start_deg\":0,\"angle_end_deg\":360,\"angle_step_deg\":1,\"source_count\":361,"
            "\"source_closed\":true,\"value_min_allowed\":0,\"value_max_allowed\":100,"
            "\"sparkline_count\":100,\"sparkline_closed\":false,"
            "\"pooling_description\":\"360 unique samples, 100 disjoint bins: [floor(i*360/100), floor((i+1)*360/100)); discard duplicate 360-degree sample before pooling\","
            "\"word_type\":\"uint8_t\",\"bit_order\":\"LSB-first\","
            "\"normalization\":\"per-input factual min/max; truncation toward zero\"},\"cases\":[";
        const auto all = shapes();
        if (all.size() != 25) throw std::runtime_error("Expected 25 shapes");
        for (std::size_t i = 0; i < all.size(); ++i) {
            if (i) out << ',';
            const auto& s = all[i]; const auto values = sample(s); const auto pool = maxPool100(values);
            out << "{\"id\":\"" << s.id << "\",\"name\":\"" << s.name << "\",\"family\":\"" << s.family
                << "\",\"description\":\"" << s.description << " Все формы масштабированы по фактическим экстремумам.\",\"unpacked\":";
            array(out, values);
            out << ",\"normal\":"; encoded(out, values, 8);
            out << ",\"sparkline\":"; encoded(out, pool.values, 5, &pool);
            out << '}';
        }
        out << "]}\n";
    } catch (const std::exception& e) { std::cerr << e.what() << '\n'; return 1; }
}
