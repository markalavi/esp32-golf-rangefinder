#pragma once
struct TestFat {
    unsigned space = 900000;
    bool allowFormat = false;
    bool begin(bool format) { allowFormat = format; return true; }
    unsigned freeBytes() { return space; }
};
inline TestFat FFat;
