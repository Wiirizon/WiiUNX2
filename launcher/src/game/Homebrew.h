// WiiUNX2 GPL-3.0-or-later.
#pragma once
#include <string>
#include <vector>
#include <cstdint>
namespace nx {
inline uint64_t homebrewId(const std::string &path) {uint32_t h=2166136261u;for(unsigned char c:path) h=(h^c)*16777619u;return 0xffff000100000000ULL|h;}
inline bool isHomebrew(uint64_t id) {return (id>>32)==0xffff0001;}
struct HomebrewScanStats {
    uint32_t entriesRead=0;
    uint32_t directoriesOpened=0;
    uint32_t directoryOpenFailures=0;
    uint32_t statFallbacks=0;
    uint32_t ignorePatterns=0;
    uint32_t depthLimitHits=0;
    uint64_t policyMs=0;
    uint64_t traversalMs=0;
    uint64_t filteringMs=0;
    bool entryBudgetExhausted=false;
};
std::vector<std::string> homebrewPaths(HomebrewScanStats *stats=nullptr);
std::string homebrewCacheKey(const std::string &path);
std::string homebrewName(const std::string &path,bool *metadataValid=nullptr);
std::vector<uint8_t> homebrewIcon(const std::string &path);
}
