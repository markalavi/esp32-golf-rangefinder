// Run the existing filter twice on the same valid receiver fixes. No positions are printed.
#include "GpsFilter.h"
#include <array>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <stdexcept>

using Counts = std::array<unsigned,5>;
const char* const names[] = {"waiting","accepted","poor_quality","jump","duplicate"};

void report(const char* clock, const Counts& counts) {
    std::cout << clock;
    for (size_t i=0;i<counts.size();++i)
        std::cout << "  " << names[i] << "=" << counts[i];
    std::cout << '\n';
}

int main(int argc, char** argv) {
    if (argc!=2) {
        std::cerr<<"Usage: ./timing_replay gps_logs/GL000002.csv\n";
        return 1;
    }
    std::ifstream file(argv[1]);
    std::string line;
    if (!std::getline(file,line) || line.find("elapsed_ms,source,utc_ms,fix,status,raw_lat,raw_lon,filtered_lat,filtered_lon,satellites,hdop,")!=0) {
        std::cerr<<"Expected a rangefinder CSV.\n";
        return 1;
    }
    GpsFilter local, receiver;
    Counts a{}, b{};
    unsigned differences=0, samples=0;
    uint32_t previous=0, elapsed=0;
    try {
        while (std::getline(file,line)) {
            std::istringstream fields(line);
            std::array<std::string,11> v;
            for(auto& field:v) if(!std::getline(fields,field,',')) throw std::runtime_error("short row");
            if(v[1]!="gps") throw std::runtime_error("requires live data");
            if(v[4]=="no_data") continue;
            if(v[3]!="1") throw std::runtime_error("this comparison requires uninterrupted receiver fixes");
            const auto utc=static_cast<uint32_t>(std::stoul(v[2]));
            if(samples) {
                auto step=(utc+86400000u-previous)%86400000u;
                if(step>43200000u) throw std::runtime_error("receiver clock reversed");
                elapsed+=step;
            }
            previous=utc;
            ++samples;
            GpsSample sample{{std::stod(v[5]),std::stod(v[6])},true,
                             static_cast<unsigned>(std::stoul(v[9])),std::stod(v[10]),utc};
            auto i=static_cast<unsigned>(local.push(sample,std::stoul(v[0])));
            auto j=static_cast<unsigned>(receiver.push(sample,elapsed));
            ++a.at(i);
            ++b.at(j);
            if(v[4]!=names[i]) ++differences;
        }
        if(samples<2) throw std::runtime_error("too few GPS fixes");
    } catch(const std::exception& e) {
        std::cerr<<"Replay stopped: "<<e.what()<<"\n";
        return 1;
    }
    report("Local arrival",a);
    report("Receiver time",b);
    std::cout<<"Local decisions differing from log: "<<differences<<"\n";
}
