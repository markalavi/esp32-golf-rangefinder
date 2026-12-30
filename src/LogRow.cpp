#include "FieldLog.h"
#include <cmath>

namespace FieldLog {
const char* resultName(GpsFilter::Result r) {
    using R = GpsFilter::Result;
    switch (r) {
        case R::Accepted: return "accepted";
        case R::Waiting: return "waiting";
        case R::Jump: return "jump";
        case R::Duplicate: return "duplicate";
        case R::PoorQuality: return "poor_quality";
    }
    return "unknown";
}

int encode(char* out, size_t size, uint32_t elapsed, const Sample& s) {
    char raw[48] = ",", filtered[48] = ",", utc[16] = "", fix[2] = "";
    char quality[32] = ",", battery[24] = ",";
    if (s.gps) {
        const auto& g = *s.gps;
        std::snprintf(utc,sizeof utc,"%u",unsigned(g.utcMs));
        fix[0] = g.fix ? '1' : '0';
        if (g.fix) {
            std::snprintf(raw,sizeof raw,"%.7f,%.7f",g.position.latitude,g.position.longitude);
            std::snprintf(quality,sizeof quality,"%u,%.2f",g.satellites,g.hdop);
        }
    }
    if (s.filtered)
        std::snprintf(filtered,sizeof filtered,"%.7f,%.7f",s.filtered->latitude,s.filtered->longitude);
    if (s.battery.level != Battery::Level::Unknown)
        std::snprintf(battery,sizeof battery,"%u,%u",s.battery.percent,s.battery.millivolts);
    const int n = std::snprintf(out,size,"%u,%s,%s,%s,%s,%s,%s,%s,%s\n",
        unsigned(elapsed),s.source,utc,fix,s.status,raw,filtered,quality,battery);
    return n > 0 && size_t(n) < size ? n : 0;
}
}
