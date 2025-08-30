#pragma once
#include <chrono>
#include <string>
#include <iostream>

struct Timer {
    using clock = std::chrono::high_resolution_clock;
    std::string name;
    clock::time_point start;
    explicit Timer(std::string n) : name(std::move(n)), start(clock::now()) {}
    ~Timer(){
        auto end = clock::now();
        auto ms  = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();
        std::cerr << "[TIMER] " << name << ": " << ms << " ms\n";
    }
    long long elapsed_ms() const {
        auto end = clock::now();
        return std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();
    }
};
