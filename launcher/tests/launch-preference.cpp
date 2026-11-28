#include "../src/utils/LaunchPresentation.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <string>

namespace {
void removePreferenceFiles(const std::string &path) {
    std::remove(path.c_str());
    std::remove((path+".bak").c_str());
    std::remove((path+".tmp").c_str());
}

void testParsing() {
    nx::LaunchPresentation value=nx::LaunchPresentation::Direct;
    assert(std::string(nx::launchPresentationLabel(nx::LaunchPresentation::SystemSplash))=="System Splash");
    assert(nx::parseLaunchPresentation("system\n",7,value));
    assert(value==nx::LaunchPresentation::SystemSplash);
    assert(nx::parseLaunchPresentation("direct\r\n",8,value));
    assert(value==nx::LaunchPresentation::Direct);
    assert(!nx::parseLaunchPresentation("unknown",7,value));
    assert(!nx::parseLaunchPresentation("system\nextra",12,value));
}

void testPersistence(const std::string &path) {
    removePreferenceFiles(path);
    nx::LaunchPresentation value=nx::LaunchPresentation::SystemSplash;
    assert(nx::loadLaunchPresentation(path,value)==nx::LaunchPreferenceLoadResult::Missing);
    assert(value==nx::LaunchPresentation::SystemSplash);

    assert(nx::saveLaunchPresentation(path,nx::LaunchPresentation::Direct));
    assert(nx::loadLaunchPresentation(path,value)==nx::LaunchPreferenceLoadResult::Loaded);
    assert(value==nx::LaunchPresentation::Direct);
    assert(nx::saveLaunchPresentation(path,nx::LaunchPresentation::SystemSplash));
    assert(nx::loadLaunchPresentation(path,value)==nx::LaunchPreferenceLoadResult::Loaded);
    assert(value==nx::LaunchPresentation::SystemSplash);

    assert(std::rename(path.c_str(),(path+".bak").c_str())==0);
    assert(nx::loadLaunchPresentation(path,value)==nx::LaunchPreferenceLoadResult::RecoveredBackup);
    assert(value==nx::LaunchPresentation::SystemSplash);
    assert(nx::saveLaunchPresentation(path,nx::LaunchPresentation::Direct));
    assert(nx::loadLaunchPresentation(path,value)==nx::LaunchPreferenceLoadResult::Loaded);
    assert(value==nx::LaunchPresentation::Direct);
    std::ifstream backup(path+".bak",std::ios::binary);
    assert(!backup.good());

    {std::ofstream invalid(path,std::ios::binary);invalid<<"not-a-mode\n";}
    assert(nx::loadLaunchPresentation(path,value)==nx::LaunchPreferenceLoadResult::Invalid);
    assert(value==nx::LaunchPresentation::Direct);
    assert(!nx::saveLaunchPresentation(path+".missing/setting",nx::LaunchPresentation::SystemSplash));
    removePreferenceFiles(path);
}
}

int main(int argc,char **argv) {
    assert(argc==2);
    testParsing();
    testPersistence(argv[1]);
}
