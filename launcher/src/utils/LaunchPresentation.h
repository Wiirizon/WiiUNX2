// WiiUNX2 GPL-3.0-or-later. Persistent choice for installed-title launch presentation.
#pragma once
#include <cerrno>
#include <cstdio>
#include <cstring>
#include <string>
#include <sys/stat.h>
#include "SyncFile.h"

namespace nx {
enum class LaunchPresentation {SystemSplash,Direct};
enum class LaunchPreferenceLoadResult {Loaded,Missing,RecoveredBackup,Invalid,IoError};

inline const char *launchPresentationLabel(LaunchPresentation presentation) {
    return presentation==LaunchPresentation::SystemSplash?"System splash":"Direct";
}

inline bool parseLaunchPresentation(const char *text,size_t size,LaunchPresentation &out) {
    if(!text) return false;
    if(size&&text[size-1]=='\n') {
        --size;
        if(size&&text[size-1]=='\r') --size;
    }
    if(size==6&&std::memcmp(text,"system",6)==0) {
        out=LaunchPresentation::SystemSplash;
        return true;
    }
    if(size==6&&std::memcmp(text,"direct",6)==0) {
        out=LaunchPresentation::Direct;
        return true;
    }
    return false;
}

inline LaunchPreferenceLoadResult readLaunchPresentationFile(const std::string &path,LaunchPresentation &out) {
    struct stat status{};
    if(stat(path.c_str(),&status)!=0) return errno==ENOENT?LaunchPreferenceLoadResult::Missing:LaunchPreferenceLoadResult::IoError;
    if(!S_ISREG(status.st_mode)||status.st_size<0||status.st_size>8) return LaunchPreferenceLoadResult::Invalid;
    FILE *file=std::fopen(path.c_str(),"rb");
    if(!file) return LaunchPreferenceLoadResult::IoError;
    char text[9]{};
    const size_t size=std::fread(text,1,sizeof(text),file);
    const bool readFailed=std::ferror(file)!=0;
    const bool closeFailed=std::fclose(file)!=0;
    if(readFailed||closeFailed) return LaunchPreferenceLoadResult::IoError;
    if(size>8||!parseLaunchPresentation(text,size,out)) return LaunchPreferenceLoadResult::Invalid;
    return LaunchPreferenceLoadResult::Loaded;
}

inline LaunchPreferenceLoadResult loadLaunchPresentation(const std::string &path,LaunchPresentation &out) {
    const auto primary=readLaunchPresentationFile(path,out);
    if(primary==LaunchPreferenceLoadResult::Loaded) return primary;
    const auto backup=readLaunchPresentationFile(path+".bak",out);
    if(backup==LaunchPreferenceLoadResult::Loaded) return LaunchPreferenceLoadResult::RecoveredBackup;
    return primary==LaunchPreferenceLoadResult::Missing?backup:primary;
}

inline bool saveLaunchPresentation(const std::string &path,LaunchPresentation presentation) {
    const char *text=nullptr;
    switch(presentation) {
    case LaunchPresentation::SystemSplash: text="system\n";break;
    case LaunchPresentation::Direct: text="direct\n";break;
    default: return false;
    }
    const std::string temporary=path+".tmp",backup=path+".bak";
    struct stat existing{};
    bool hasExisting=stat(path.c_str(),&existing)==0;
    if(hasExisting&&!S_ISREG(existing.st_mode)) return false;
    if(!hasExisting&&errno!=ENOENT) return false;

    FILE *file=std::fopen(temporary.c_str(),"wb");
    if(!file) return false;
    const size_t length=std::strlen(text);
    const bool written=std::fwrite(text,1,length,file)==length;
    const bool synced=syncFile(file);
    const bool closed=std::fclose(file)==0;
    if(!written||!synced||!closed) {
        std::remove(temporary.c_str());
        return false;
    }

    if(!hasExisting) {
        if(std::rename(temporary.c_str(),path.c_str())==0) {
            std::remove(backup.c_str());
            return true;
        }
        std::remove(temporary.c_str());
        return false;
    }

    if(std::remove(backup.c_str())!=0&&errno!=ENOENT) {
        std::remove(temporary.c_str());
        return false;
    }
    if(std::rename(path.c_str(),backup.c_str())!=0) {
        std::remove(temporary.c_str());
        return false;
    }
    if(std::rename(temporary.c_str(),path.c_str())==0) {
        std::remove(backup.c_str());
        return true;
    }
    std::rename(backup.c_str(),path.c_str());
    std::remove(temporary.c_str());
    return false;
}
}
