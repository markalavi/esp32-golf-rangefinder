#include "FieldLog.h"
#include "LoopTiming.h"
#include <Arduino.h>
#include <FFat.h>
#include <esp_partition.h>
#include <fcntl.h>
#include <unistd.h>
#include <dirent.h>
#include <sys/stat.h>
#include <cerrno>
#include <cstring>

namespace FieldLog {
namespace {
#ifdef ARDUINO
constexpr char root[] = "/ffat/";
#else
constexpr char root[] = "./"; // Host tests run inside a temporary directory.
#endif
bool mountLogs() {
    static bool mounted = false;
    if (mounted) return true;
    auto part = esp_partition_find_first(ESP_PARTITION_TYPE_DATA, ESP_PARTITION_SUBTYPE_DATA_FAT, "ffat");
    if (!part) return false;
    // Permit first-use initialization only on a completely erased partition.
    bool blank = true;
    uint8_t block[512];
    for (size_t i=0; blank && i<part->size; i+=sizeof block) {
        if (esp_partition_read(part,i,block,sizeof block) != ESP_OK) return false;
        for (auto b : block) if (b != 0xff) { blank=false; break; }
    }
    mounted = FFat.begin(blank);
    return mounted;
}
void pathFor(char* path, unsigned id) {
    snprintf(path,32,"%sGL%06u.CSV",root,id);
}
constexpr unsigned reserve = 32 * 1024;
}

void Recorder::start(uint32_t now) {
    if (active()) return;
    state = State::Error;
    if (!mountLogs()) return;
    const auto free = FFat.freeBytes();
    if (free <= reserve + sizeof buffer) { state = State::Full; return; }
    remaining = free - reserve;
    char path[32];
    for (unsigned id=1; id<=999999; ++id) {
        pathFor(path,id);
        struct stat existing{};
        if (::stat(path,&existing)==0) continue;
        if (errno != ENOENT) return;
        file = ::open(path,O_CREAT|O_WRONLY|O_EXCL,0644);
        if (file >= 0) break;
        if (errno != EEXIST) return;
    }
    if (file < 0) return;
    started = last = now;
    rows = 0;
    buffered = sizeof header - 1;
    memcpy(buffer,header,buffered);
    state = State::Recording;
    if (!commit()) stop(State::Error);
}

bool Recorder::commit() {
    if (!buffered) return true;
    const unsigned pendingBytes = buffered;
    const auto n = ::write(file,buffer,buffered);
    buffered = 0;
    return n >= 0 && unsigned(n) == pendingBytes && ::fsync(file) == 0;
}

void Recorder::stop(State finalState) {
    if (!active()) return;
    bool ok = commit();
    if (::close(file) != 0) ok = false;
    file = -1;
    state = ok ? finalState : State::Error;
}

void Recorder::append(uint32_t now, const Sample& sample) {
    if (!active()) return;
    last = now;
    char row[rowSize];
    int n = encode(row,sizeof row,now-started,sample);
    if (!n) { stop(State::Error); return; }
    if (remaining < unsigned(n)) { stop(State::Full); return; }
    if (buffered + n > sizeof buffer && !commit()) { stop(State::Error); return; }
    memcpy(buffer+buffered,row,n);
    remaining -= n;
    buffered += n;
    ++rows;
    if (rows % 10 == 0 && !commit()) stop(State::Error);
}

namespace {
// Only serve numbered CSV files created by this logger. A request transfers
// one block, allowing touch and GPS work between serial requests.
void command(const char* cmd, bool active) {
    if (active) { Serial.println("@ERR recording"); return; }
    if (!strcmp(cmd,"!TIMING")) {
        const auto& p = LoopTiming::peaks;
        Serial.printf("@TIMING loops=%u over100=%u loop=%u gps=%u touch=%u battery=%u "
                      "storage=%u usb=%u display=%u diagnostics=%u\n",
                      unsigned(p.loops),unsigned(p.over100),unsigned(p.loop),unsigned(p.gps),
                      unsigned(p.touch),unsigned(p.battery),unsigned(p.storage),unsigned(p.usb),
                      unsigned(p.display),unsigned(p.diagnostics));
        return;
    }
    if (!mountLogs()) { Serial.println("@ERR mount"); return; }
    if (!strcmp(cmd,"!LIST")) {
        DIR* dir = opendir(root);
        if (!dir) { Serial.println("@ERR directory"); return; }
        while (auto e = readdir(dir)) {
            unsigned id;
            char path[32];
            if (sscanf(e->d_name,"GL%6u",&id)!=1) continue;
            pathFor(path,id);
            if (strcmp(e->d_name,path+sizeof(root)-1)) continue;
            struct stat info{};
            if (!stat(path,&info)) Serial.printf("@FILE %u %u\n",id,unsigned(info.st_size));
        }
        closedir(dir);
        Serial.println("@END");
        return;
    }
    unsigned id,offset;
    if (sscanf(cmd,"!GET %u %u",&id,&offset)!=2 || !id || id>999999) {
        Serial.println("@ERR command"); return;
    }
    char path[32];
    pathFor(path,id);
    int fd = ::open(path,O_RDONLY);
    uint8_t bytes[512];
    int n = -1;
    if (fd >= 0) {
        if (::lseek(fd,offset,SEEK_SET) == (off_t)offset) n = ::read(fd,bytes,sizeof bytes);
        ::close(fd);
    }
    if (n <= 0) { Serial.println("@ERR read"); return; }
    static const char digits[] = "0123456789abcdef";
    static char hex[1025];
    for (int i=0;i<n;++i) {
        hex[2*i] = digits[bytes[i]>>4];
        hex[2*i+1] = digits[bytes[i]&15];
    }
    hex[2*n] = 0;
    Serial.printf("@DATA %u %u %s\n",id,offset,hex);
}
}

void serviceUsb(const Recorder& logger, bool (*extra)(const char*)) {
    static char line[48];
    static size_t length=0;
    while (Serial.available()) {
        const int c = Serial.read();
        if (c<0) break;
        if (c=='\r') continue;
        if (c=='\n') {
            line[length]=0;
            if (line[0]=='!' && (logger.active() || !extra || !extra(line)))
                command(line,logger.active());
            length=0;
            return;
        }
        if (length+1<sizeof line) line[length++]=char(c);
    }
}
}
