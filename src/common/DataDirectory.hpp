#pragma once
#include <filesystem>
#include <cstdlib>
#include <stdexcept>
#if defined(__unix__) || defined(__APPLE__)
#include <pwd.h>
#include <unistd.h>
#endif
namespace cipherlynx_paths {
inline std::filesystem::path dataDirectory() {
    namespace fs=std::filesystem;
    const char* xdg=std::getenv("XDG_DATA_HOME");
    if(xdg&&fs::path(xdg).is_absolute()) return fs::path(xdg)/"HodgkinsStudios/CipherLynx";
    const char* home=std::getenv("HOME");
    if(home&&fs::path(home).is_absolute()) return fs::path(home)/".local/share/HodgkinsStudios/CipherLynx";
#if defined(__unix__) || defined(__APPLE__)
    char buffer[16384]; struct passwd p{},*result=nullptr;
    if(getpwuid_r(getuid(),&p,buffer,sizeof buffer,&result)==0&&result&&p.pw_dir&&fs::path(p.pw_dir).is_absolute())
        return fs::path(p.pw_dir)/".local/share/HodgkinsStudios/CipherLynx";
#elif defined(_WIN32)
    const char* profile=std::getenv("USERPROFILE");
    if(profile&&fs::path(profile).is_absolute()) return fs::path(profile)/".local/share/HodgkinsStudios/CipherLynx";
#endif
    throw std::runtime_error("Cannot resolve CipherLynx application data directory");
}
}
