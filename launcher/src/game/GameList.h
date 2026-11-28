#ifndef GAME_LIST_H_
#define GAME_LIST_H_

#include <coreinit/cache.h>
#include <coreinit/mcp.h>
#include <gui/GuiImageData.h>
#include <gui/sigslot.h>
#include <mutex>
#include <stdint.h>
#include <vector>

namespace nx { struct HomebrewScanStats; }

typedef struct _gameInfo {
    uint64_t titleId;
    MCPAppType appType;
    std::string name;
    std::string gamePath;
    GuiImageData *imageData;
    uint64_t launchId=0;
    uint32_t titleVersion=0;
} gameInfo;

struct HomebrewNameCacheStats {
    uint32_t hits=0;
    uint32_t misses=0;
    uint32_t bypasses=0;
};

class GameList {
public:
    GameList();

    ~GameList();

    int32_t size() {
        lock();
        int32_t res = fullGameList.size();
        unlock();
        return res;
    }

    int32_t gameCount() {
        lock();
        int32_t res = fullGameList.size();
        unlock();
        return res;
    }

    gameInfo *at(int32_t i) {
        return operator[](i);
    }

    gameInfo *operator[](int32_t i) {
        lock();
        gameInfo *res = nullptr;
        if (i < 0 || i >= (int32_t) fullGameList.size()) {
            res = nullptr;
        } else {
            res = fullGameList[i];
        }
        unlock();
        return res;
    }

    gameInfo *getGameInfo(uint64_t titleId);

    void clear();

    std::vector<gameInfo *> &getFullGameList(void) {
        return fullGameList;
    }

    int32_t load();
    void loadHomebrew(nx::HomebrewScanStats *scanStats=nullptr);
    bool loadNext();
    void saveNameCache();
    HomebrewNameCacheStats homebrewNameCacheStats() const {
        return homebrewCacheStats;
    }

    sigslot::signal1<GameList *> titleListChanged;
    sigslot::signal1<gameInfo *> titleUpdated;
    sigslot::signal1<gameInfo *> titleAdded;

    void lock() {
        _lock.lock();
    }

    void unlock() {
        _lock.unlock();
    }

protected:
    size_t nextMetadata = 0;
    HomebrewNameCacheStats homebrewCacheStats;

    std::vector<gameInfo *> fullGameList;

    std::recursive_mutex _lock;

    bool stopAsyncLoading = false;
};

#endif
