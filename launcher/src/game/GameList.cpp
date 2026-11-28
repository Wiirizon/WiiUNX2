// WiiUNX2 GPL-3.0-or-later; derived from launchiine GameList.
#include "GameList.h"
#include "Metadata.h"
#include "SystemTitles.h"
#include "Homebrew.h"
#include "NameCache.h"
#include "fs/FSUtils.h"
#include "utils/UserDataPaths.h"
#include "utils/logger.h"
#include <nn/acp/title.h>
#include <malloc.h>
#include <cstdio>
#include <cstring>
#include <memory>
namespace {
// CPU strings only. The loader is joined before a replacement menu is created.
nx::NameMap names;
bool namesLoaded=false;
// Loader thread only. Read once before the first use. A missing or corrupt file starts empty; the next save rotates it to .bak.
void ensureNamesLoaded() {
    if(namesLoaded) return;
    namesLoaded=true;
    nx::StdioFiles files;
    const std::string path=nx::userDataPath(WiiUNX2UserDataDirectoryReady(),
        WiiUNX2UserDataMigrationComplete(),"names.cache","wiiunx2-names.cache");
    if(!nx::loadNameCache(files,path,names)) DEBUG_FUNCTION_LINE("Name cache unavailable; starting empty");
    else DEBUG_FUNCTION_LINE("Loaded %u persistent name-cache entries",unsigned(names.size()));
}
}

GameList::GameList() {}
GameList::~GameList() { clear(); }
void GameList::clear() {
    std::lock_guard<std::recursive_mutex> guard(_lock);
    for(auto *info:fullGameList) { delete info->imageData; delete info; }
    fullGameList.clear(); nextMetadata=0; homebrewCacheStats={};
}
gameInfo *GameList::getGameInfo(uint64_t id) {
    for(auto *info:fullGameList) if(info->titleId==id) return info;
    return nullptr;
}
int32_t GameList::load() {
    if(!fullGameList.empty()) return fullGameList.size();
    int handle=MCP_Open();
    if(handle<0) { DEBUG_FUNCTION_LINE("MCP_Open failed: %d",handle); return -1; }
    int count=MCP_TitleCount(handle);
    if(count<0 || count>8192) {MCP_Close(handle);return -1;}
    // Per-type lists use a full-size buffer; querying MLC and USB separately excludes the ODD.
    // This API does not take Homebrew on Menu's synthetic titles from MCP_TitleList.
    std::vector<MCPTitleListType> list(std::max(count,1));
    const MCPAppType types[]={MCP_APP_TYPE_GAME,MCP_APP_TYPE_GAME_WII,MCP_APP_TYPE_SYSTEM_APPS,
        MCP_APP_TYPE_SYSTEM_SETTINGS,MCP_APP_TYPE_FRIEND_LIST,MCP_APP_TYPE_MIIVERSE,
        MCP_APP_TYPE_ESHOP,MCP_APP_TYPE_BROWSER,MCP_APP_TYPE_DOWNLOAD_MANAGEMENT,MCP_APP_TYPE_ACCOUNT_APPS};
    const MCPDeviceType devices[]={MCP_DEVICE_TYPE_MLC,MCP_DEVICE_TYPE_USB};
    for(auto type:types) {
        for(auto device:devices) {
            uint32_t actual=0;
            auto result=MCP_TitleListByAppAndDeviceType(handle,type,device,&actual,list.data(),list.size()*sizeof(MCPTitleListType));
            if(result<0 || actual>list.size()) {
                DEBUG_FUNCTION_LINE("MCP list failed type %u device %u: %d",unsigned(type),unsigned(device),int(result));
                continue;
            }
            for(uint32_t i=0;i<actual;++i) {
                const auto &item=list[i];
                if(getGameInfo(item.titleId)) continue;
                auto *info=new gameInfo{};
                info->titleId=item.titleId;info->appType=item.appType;info->titleVersion=item.titleVersion;
                info->gamePath=nx::bounded(item.path,sizeof(item.path));
                char fallback[48];std::snprintf(fallback,sizeof(fallback),"Software %016llX",(unsigned long long)item.titleId);
                info->name=fallback;
                fullGameList.push_back(info); titleAdded(info);
            }
        }
    }
    // TVii has no named app-type constant in wut and was omitted by the type allowlist.
    // Probe the three documented regional titles; only append titles MCP reports installed.
    for(auto id:nx::tviiTitles) {
        MCPTitleListType item{};
        if(getGameInfo(id) || MCP_GetTitleInfo(handle,id,&item)!=0) continue;
        auto *info=new gameInfo{};info->titleId=id;info->appType=item.appType;info->titleVersion=item.titleVersion;
        info->gamePath=nx::bounded(item.path,sizeof(item.path));info->name="Nintendo TVii";
        fullGameList.push_back(info);titleAdded(info);
    }
    MCP_Close(handle);
    DEBUG_FUNCTION_LINE("Enumerated %u installed titles",unsigned(fullGameList.size()));
    titleListChanged(this);
    return fullGameList.size();
}
void GameList::loadHomebrew(nx::HomebrewScanStats *scanStats) {
    for(const auto &path:nx::homebrewPaths(scanStats)) {
        uint64_t id=nx::homebrewId(path);
        if(getGameInfo(id)) {DEBUG_FUNCTION_LINE("Skipped duplicate homebrew identifier");continue;}
        auto *info=new gameInfo{};info->titleId=id;info->appType=MCP_APP_TYPE_GAME;
        info->gamePath=path;info->name=path.substr(path.find_last_of('/')+1);
        fullGameList.push_back(info);titleAdded(info);
    }
    titleListChanged(this);
}
// CPU metadata only. Called by the loader worker; never creates a GPU texture.
bool GameList::loadNext() {
    if(nextMetadata>=fullGameList.size()) return true;
    auto *info=fullGameList[nextMetadata++];
    if(nx::isHomebrew(info->titleId)) {
        ensureNamesLoaded();
        const auto cacheKey=nx::homebrewCacheKey(info->gamePath);
        auto cached=names.find(info->titleId);
        if(!cacheKey.empty()&&cached!=names.end()&&cached->second.path==cacheKey) {
            ++homebrewCacheStats.hits;
            info->name=cached->second.name;
        } else {
            if(cacheKey.empty()) ++homebrewCacheStats.bypasses;
            else ++homebrewCacheStats.misses;
            bool metadataValid=false;
            info->name=nx::homebrewName(info->gamePath,&metadataValid);
            if(metadataValid&&!cacheKey.empty()) {
                if(names.size()>=8192) names.clear();
                names[info->titleId]={cacheKey,info->name,0};
            }
        }
        titleUpdated(info);return nextMetadata>=fullGameList.size();
    }
    ensureNamesLoaded();
    auto cached=names.find(info->titleId);
    if(cached!=names.end()&&cached->second.path==info->gamePath&&cached->second.version==info->titleVersion) {
        info->name=cached->second.name;titleUpdated(info);return nextMetadata>=fullGameList.size();
    }
    std::string name;
    // ACPGetTitleMetaXml rejects buffers not aligned to 64 bytes.
    // Keep the upstream 0x4000-byte capacity as well as current wut's declared struct size.
    static_assert(sizeof(ACPMetaXml)<=0x4000,"ACP metadata buffer too small");
    std::unique_ptr<void,decltype(&free)> storage(memalign(0x40,0x4000),&free);
    if(storage) {
        std::memset(storage.get(),0,0x4000);
        auto *meta=static_cast<ACPMetaXml *>(storage.get());
        auto result=ACPGetTitleMetaXml(info->titleId,meta);
        if(result==ACP_RESULT_SUCCESS) {
            const char *shortNames[]={meta->shortname_en,meta->shortname_pt,meta->shortname_es,meta->shortname_fr,meta->shortname_de,meta->shortname_it,meta->shortname_nl,meta->shortname_ja,meta->shortname_ko,meta->shortname_zhs,meta->shortname_zht,meta->shortname_ru};
            const char *longNames[]={meta->longname_en,meta->longname_pt,meta->longname_es,meta->longname_fr,meta->longname_de,meta->longname_it,meta->longname_nl,meta->longname_ja,meta->longname_ko,meta->longname_zhs,meta->longname_zht,meta->longname_ru};
            for(auto text:shortNames) { name=nx::trim(nx::bounded(text,256));if(!name.empty()) break; }
            if(name.empty()) for(auto text:longNames) {name=nx::trim(nx::bounded(text,512));if(!name.empty()) break;}
        } else DEBUG_FUNCTION_LINE("Metadata failed %016llX: %d",(unsigned long long)info->titleId,int(result));
    }
    if(name.empty() && !info->gamePath.empty()) {
        uint8_t *bytes=nullptr; uint32_t size=0;
        if(FSUtils::LoadFileToMem(("fs:"+info->gamePath+"/meta/meta.xml").c_str(),&bytes,&size,1024*1024)>0) {
            name=nx::xmlTitle(std::string(reinterpret_cast<char *>(bytes),size)); free(bytes);
        }
    }
    if(!name.empty()) {
        info->name=name;
        if(names.size()>=8192) names.clear();
        names[info->titleId]={info->gamePath,name,info->titleVersion};
    }
    titleUpdated(info);
    return nextMetadata>=fullGameList.size();
}
// Loader thread only, after loadNext has run for every title. Entries are kept across runs and capped by the format.
void GameList::saveNameCache() {
    ensureNamesLoaded();
    nx::StdioFiles files;
    const std::string path=nx::userDataPath(WiiUNX2UserDataDirectoryReady(),
        WiiUNX2UserDataMigrationComplete(),"names.cache","wiiunx2-names.cache");
    if(!nx::saveNameCache(files,path,names)) DEBUG_FUNCTION_LINE("Name cache save failed; previous file retained");
    else DEBUG_FUNCTION_LINE("Saved %u persistent name-cache entries",unsigned(names.size()));
}
