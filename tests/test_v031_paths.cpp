#include "../src/common/DataDirectory.hpp"
#include "cipherlynx/core_api.h"
#include <cassert>
#include <cstdlib>
#include <string>
int main(){
 using namespace cipherlynx_paths;namespace fs=std::filesystem;
 const auto base=fs::temp_directory_path()/"cipherlynx-v031-path-test";
 assert(setenv("HOME",(base/"home").c_str(),1)==0);unsetenv("XDG_DATA_HOME");
 auto expected=base/"home/.local/share/HodgkinsStudios/CipherLynx";
 char path[4096]{};assert(dataDirectory()==expected);assert(cl_persisted_bios_path(path,sizeof path)==CL_OK);assert(fs::path(path)==expected/"lynxboot.img");
 setenv("XDG_DATA_HOME","relative/invalid",1);assert(dataDirectory()==expected);assert(cl_input_config_path(path,sizeof path)==CL_OK);assert(fs::path(path)==expected/"input.cfg");
 setenv("XDG_DATA_HOME",(base/"xdg").c_str(),1);expected=base/"xdg/HodgkinsStudios/CipherLynx";assert(dataDirectory()==expected);assert(cl_persisted_bios_path(path,sizeof path)==CL_OK);assert(fs::path(path)==expected/"lynxboot.img");
 unsetenv("HOME");setenv("XDG_DATA_HOME","relative",1);assert(dataDirectory().is_absolute());assert(cl_persisted_bios_path(path,sizeof path)==CL_OK);assert(fs::path(path).parent_path()==dataDirectory());
}
