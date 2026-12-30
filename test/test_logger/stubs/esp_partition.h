#pragma once
#include <cstring>
constexpr int ESP_PARTITION_TYPE_DATA=1, ESP_PARTITION_SUBTYPE_DATA_FAT=2, ESP_OK=0;
struct FakePartition { size_t size=1024; };
inline FakePartition* esp_partition_find_first(int,int,const char*) {
    static FakePartition part;
    return &part;
}
inline int esp_partition_read(FakePartition*,size_t i,void* data,size_t n) {
    std::memset(data,i==0?0xff:0,n);
    return 0;
}
