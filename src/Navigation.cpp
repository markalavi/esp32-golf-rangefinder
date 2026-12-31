#include "Navigation.h"
#include <cstdio>
#include <cstring>

namespace {
// These are the same PMTK packets verified manually on the PA1010D.
constexpr char disable[] = "$PMTK386,0.0*3D\r\n";
constexpr char restore[] = "$PMTK386,1.0*3C\r\n";
constexpr char query[] = "$PMTK447*35\r\n";
constexpr unsigned maxAttempts = 3;

const char* checkedEnd(const char* line) {
    if (!line || *line != '$') return nullptr;
    const char* star = std::strchr(line,'*');
    if (!star || star-line > 42 || !star[1] || !star[2]) return nullptr;
    if (star[3+std::strspn(star+3,"\r\n")]) return nullptr;
    unsigned sum = 0;
    for (const char* p=line+1;p<star;++p) sum ^= static_cast<uint8_t>(*p);
    char hex[4];
    std::snprintf(hex,sizeof hex,"%02X",sum);
    return std::strncmp(star+1,hex,2)==0 ? star : nullptr;
}

// Accept only the documented 0..2 m/s range, with at most two decimals.
int hundredths(const char* p, const char* end) {
    if (p>=end || *p<'0' || *p>'2') return -1;
    int value = (*p++-'0')*100;
    if (p==end) return value;
    if (*p++!='.' || p==end || end-p>2) return -1;
    for (int scale=10;p<end;scale/=10,++p) {
        if (*p<'0' || *p>'9') return -1;
        value += (*p-'0')*scale;
    }
    return value<=200 ? value : -1;
}
}

void Navigation::begin(uint32_t now) {
    target = Request::Disable;
    status = State::Checking;
    attempts = 0;
    since = now;
    stage = Stage::Startup;
}

bool Navigation::request(Request mode, uint32_t now) {
    if (busy()) return false;
    target = mode;
    status = State::Checking;
    attempts = 0;
    since = now;
    stage = mode==Request::Query ? Stage::Query : Stage::Write;
    return true;
}

void Navigation::retry(uint32_t now) {
    if (attempts >= maxAttempts) {
        status = State::Failed;
        stage = Stage::Idle;
    } else {
        stage = Stage::Startup;
        since = now;
    }
}

void Navigation::poll(uint32_t now, Sender send) {
    const uint32_t age = now - since;
    switch (stage) {
        case Stage::Idle: return;
        case Stage::Startup:
            if (age < 1200) return;
            stage = target==Request::Query ? Stage::Query : Stage::Write;
            return;
        case Stage::Write:
            ++attempts;
            if (!send(target==Request::Disable ? disable : restore)) {
                retry(now);
                return;
            }
            stage = Stage::WaitAck;
            since = now;
            return;
        case Stage::WaitAck:
            // ACK can be missed. Always verify the actual threshold by reading it.
            if (age >= 2000) stage = Stage::Query;
            return;
        case Stage::Query:
            if (target==Request::Query) ++attempts;
            if (!send(query)) {
                retry(now);
                return;
            }
            stage = Stage::WaitValue;
            since = now;
            return;
        case Stage::WaitValue:
            if (age >= 4000) retry(now);
            return;
    }
}

bool Navigation::inspect(const char* line, uint32_t now) {
    if (stage!=Stage::WaitAck && stage!=Stage::WaitValue) return false;
    const char* star = checkedEnd(line);
    if (!star) return false;
    if (stage==Stage::WaitAck && !std::strncmp(line,"$PMTK001,386,",13)
        && star-line==14 && line[13]>='0' && line[13]<='3') {
        // Even a negative ACK must not be mistaken for the resulting mode.
        stage = Stage::Query;
        return true;
    }
    if (stage!=Stage::WaitValue || std::strncmp(line,"$PMTK527,",9)) return false;
    const int value = hundredths(line+9,star);
    if (value < 0) return false;
    if ((target==Request::Disable && value!=0) ||
        (target==Request::Restore && value!=100)) {
        retry(now);
    } else {
        status = value==0 ? State::Disabled : State::Enabled;
        stage = Stage::Idle;
    }
    return true;
}
