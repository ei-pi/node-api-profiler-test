#pragma once

#include <chrono>
#include <cstddef>
#include <ctime>
#include <memory>
#include <ostream>
#include <vector>

using timestamp = std::chrono::time_point<std::chrono::steady_clock>;

struct Level {
    const std::string name;
    timestamp start;
    std::chrono::nanoseconds duration;
    unsigned long calls;
    Level* parent;
    std::vector<std::unique_ptr<Level>> subtasks;

    Level(const std::string& name);
};

class Profiler {
public:
    Profiler(const std::string& name);

    void start();
    void push(const std::string& task);
    void pop();
    void stop();

    void print() const;
    void print(std::ostream&) const;

    [[nodiscard]] std::string name() const { return this->m_name; }

private:
    const std::string m_name;
    Level m_root;
    Level* m_current;
};
