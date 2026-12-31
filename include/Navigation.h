#pragma once
#include <cstdint>

// Nonblocking PA1010D static navigation setup. No USB dependency.
class Navigation {
public:
    enum class State { Unknown, Checking, Disabled, Enabled, Failed };
    enum class Request { Query, Disable, Restore };
    using Sender = bool (*)(const char*);
    void begin(uint32_t now);
    bool request(Request mode, uint32_t now);
    void poll(uint32_t now, Sender send);
    // True only for a recognized, checksummed response to an outstanding request.
    bool inspect(const char* sentence, uint32_t now);
    State state() const { return status; }
    bool busy() const { return stage != Stage::Idle; }
private:
    enum class Stage { Idle, Startup, Write, WaitAck, Query, WaitValue };
    Stage stage = Stage::Idle;
    State status = State::Unknown;
    Request target = Request::Query;
    unsigned attempts = 0;
    uint32_t since = 0;
    void retry(uint32_t now);
};
