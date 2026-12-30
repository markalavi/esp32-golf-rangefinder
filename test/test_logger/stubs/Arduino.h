#pragma once
#include <cstdio>
#include <string>
struct HostSerial {
    std::string input;
    size_t index = 0;
    bool available() { return index < input.size(); }
    int read() { return input[index++]; }
    void println(const char* text) { std::puts(text); }
    template<class... Args>
    void printf(const char* fmt, Args... args) { std::printf(fmt, args...); }
};
inline HostSerial Serial;
