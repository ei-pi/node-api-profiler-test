#include "profiler.h"
#include "styler.h"
#include <array>
#include <chrono>
#include <cmath>
#include <format>
#include <iostream>
#include <memory>
#include <ostream>
#include <sstream>
#include <string>
#include <vector>

Level::Level(const std::string& name)
    : name(name)
    , duration(0)
    , calls(1)
    , parent(nullptr) {}

Profiler::Profiler(const std::string& name)
    : m_name(name)
    , m_root(Level { name })
    , m_current(&m_root) {}

void Profiler::start() {
    m_root.start = std::chrono::steady_clock::now();
}

void Profiler::push(const std::string& task) {
    Level* aggregate {};
    for (const auto& subtask : m_current->subtasks) {
        if (subtask->name == task) {
            aggregate = subtask.get();
            break;
        }
    }

    if (aggregate != nullptr) {
        ++aggregate->calls;
        m_current = aggregate;
    } else {
        std::unique_ptr<Level> nextLevel = std::make_unique<Level>(task);
        nextLevel->parent = m_current;
        m_current = nextLevel.get();
        m_current->parent->subtasks.push_back(std::move(nextLevel));
    }

    m_current->start = std::chrono::steady_clock::now();
}

void Profiler::pop() {
    m_current->duration += std::chrono::steady_clock::now() - m_current->start;
    m_current = m_current->parent;
}

void Profiler::stop() {
    m_root.duration += std::chrono::steady_clock::now() - m_root.start;
}

void Profiler::print() const {
    print(std::cout);
}

template <typename N>
static std::string reduce_number(N number);

static std::string reduce_nanosecond(const std::chrono::nanoseconds& nanosecond);

static std::string::size_type utf8_strlen(const std::string& str);

class ProfilerLevelPrinter {
public:
    ProfilerLevelPrinter(
        std::ostream* const stream,
        std::ostringstream* const oss,
        std::chrono::nanoseconds total_time
    ): m_stream(stream), m_strstream(oss), m_total_time(total_time) {}

    void operator()(
        const Level* const base,
        const std::vector<bool>& dashes
    ) {
        std::string spacingPrefix {};
        spacingPrefix.reserve(2 * dashes.size());

        for (const auto& add_dash : dashes) {
            if (add_dash) {
                spacingPrefix += "│ ";
            } else {
                spacingPrefix += "  ";
            }
        }

        const int subtasks = base->subtasks.size();

        for (int i = 0; i < subtasks; ++i) {
            const std::unique_ptr<Level>& subtask = base->subtasks[i];
            const bool is_last = i == subtasks - 1;
            const bool has_subtasks = !subtask->subtasks.empty();

            std::string prefix {};

            prefix += is_last ? "└" : "├";
            prefix += "─";
            prefix += has_subtasks ? "┬" : "─";
            prefix += "─";

            const std::string name = spacingPrefix + prefix + ' ' + subtask->name;
            const std::string duration = reduce_nanosecond(subtask->duration);
            const std::string count = subtask->calls > 1L
                ? std::format("({} calls)", style_text("yellow", reduce_number(subtask->calls)))
                : style_text("yellow", "");

            const double loadPercent = 100 * subtask->duration / m_total_time;

            std::string color;

            // NOLINTBEGIN readability-magic-number
            if (loadPercent >= 95) {
                color = "red_bright";
            } else if (loadPercent >= 80) {
                color = "red";
            } else if (loadPercent >= 65) {
                color = "yellow";
            } else if (loadPercent >= 50) {
                color = "yellow_bright";
            } else if (loadPercent >= 35) {
                color = "green";
            } else if (loadPercent >= 15) {
                color = "green_bright";
            } else if (loadPercent >= 5) {
                color = "white";
            } else {
                color = "black_bright";
            }
            // NOLINTEND readability-magic-number

            const std::string load = style_text(color, std::format("{:.2f}%", loadPercent));

            const int base_width = 80;
            const int indent_level = 3;

            const int width = base_width + (indent_level * dashes.size());

            *m_strstream << name << ' ' << duration << ' ' << count;
            const std::string str = m_strstream->str();

            // account for utf-8 encoding when determining length
            const auto len = utf8_strlen(str);
            const std::string rpadding(width - len, ' ');

            *m_stream << m_strstream->str()
                      << rpadding
                      << load << '\n';

            m_strstream->str("");
            m_strstream->clear();

            if (has_subtasks) {
                std::vector<bool> new_dashes { dashes };
                new_dashes.push_back(!is_last);

                ProfilerLevelPrinter(*this)(subtask.get(), new_dashes);
            }
        }
    }

private:
    std::ostream* const m_stream;
    std::ostringstream* const m_strstream;
    std::chrono::nanoseconds m_total_time;
};

void Profiler::print(std::ostream& stream) const {
    const std::chrono::nanoseconds total_time = m_root.duration;

    stream << m_name << ": " << reduce_nanosecond(total_time) << '\n';

    std::ostringstream oss;

    ProfilerLevelPrinter(&stream, &oss, total_time)(&m_root, {});
}

static constexpr std::array<std::string_view, 21> suffixes {
    "thousand",     "million",         "billion",           "trillion",
    "quadrillion",  "quintillion",     "sexillion",         "septillion",
    "octillion",    "nonillion",       "decillion",         "undecillion",
    "duodecillion", "tredecillion",    "quattuordecillion", "quindecillion",
    "sexdecillion", "peptendecillion", "octodecillion",     "novemdecillion",
    "vigintillion"
};

template <typename N>
static std::string reduce_number(N number) {
    // NOLINTBEGIN(readability-magic-numbers)
    if (number < 1e3) {
        return std::to_string(number);
    }

    unsigned short index = 0;

    while (number >= 1e6) {
        number /= 1e3;
        ++index;

        if (index >= suffixes.size() - 1) {
            break;
        }
    }

    #if __cpp_lib_string_view >= 202403
    const std::string_view suffix { suffixes[index] };
    #else
    const std::string suffix { suffixes[index] };
    #endif

    const float amount = number / (float)1e3;
    return std::format("{:.{}f} ", amount, std::fmodf(amount, 1) != 0 ? 2 : 0) + suffix;
    // NOLINTEND(readability-magic-numbers)
}

static std::string reduce_nanosecond(const std::chrono::nanoseconds& nanosecond) {
    // NOLINTBEGIN(readability-magic-numbers, readability-identifier-length)
    const long long ns = nanosecond.count();

    if (ns < 1000) {
        return style_text("yellow", std::to_string(ns)) + " ns";
    }

    const long double µs = ns / 1000.0;
    if (µs < 1000) {
        return style_text("yellow", (std::format("{:.2f}", µs))) + " µs";
    }

    const long double ms = µs / 1000.0;
    if (ms < 1000) {
        return style_text("yellow", (std::format("{:.2f}", ms))) + " ms";
    }

    const long double s = ms / 1000.0;

    return style_text("yellow", (std::format("{:.3f}", s))) + " s";
    // NOLINTEND(readability-magic-numbers, readability-identifier-length)
}

// the c locale system SUCKS
// so can't use mblen or mbstowcs or any of the other moderately impossible-to-remember functions
// i just want to count utf8 characters, wtf?
static std::string::size_type utf8_strlen(const std::string& str) {
    const char* data = str.data();
    int len = 0;
    while (*data != 0) {
        // NOLINTBEGIN(readability-magic-numbers)
        len += static_cast<int>((*data++ & 0xc0) != 0x80);
        // NOLINTEND(readability-magic-numbers)
    }
    return len;
}
