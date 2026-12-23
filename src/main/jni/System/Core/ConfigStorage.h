#pragma once
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>
#include <algorithm>
#include <fstream>
#include <vector>
namespace config_storage {
inline std::string directory;
inline bool Valid(const std::string& name) {
    return !name.empty() && name.size()<64 && name.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_- ")==std::string::npos;
}
inline std::string Path(const std::string& name) {
    if(directory.empty() || !Valid(name)) throw std::runtime_error("Invalid config path");
    return directory+"/"+name+".json";
}
inline bool Write(const std::string& name,const nlohmann::json& data) {
    try {
        const auto path=Path(name);
        if(mkdir(directory.c_str(),0700)!=0 && errno!=EEXIST) return false;
        std::string temporary=path+".XXXXXX";
        std::vector<char> buffer(temporary.begin(),temporary.end());buffer.push_back(0);
        const int descriptor=mkstemp(buffer.data());
        if(descriptor<0) return false;
        const auto text=data.dump(2);
        std::size_t written=0;
        while(written<text.size()) {
            const auto count=write(descriptor,text.data()+written,text.size()-written);
            if(count<=0) { close(descriptor);unlink(buffer.data());return false; }
            written+=static_cast<std::size_t>(count);
        }
        const bool synced=fsync(descriptor)==0;
        const bool closed=close(descriptor)==0;
        if(!synced || !closed || rename(buffer.data(),path.c_str())!=0) {unlink(buffer.data());return false;}
        return true;
    } catch(...) { return false; }
}
inline std::vector<std::string> List() {
    std::vector<std::string> names;
    DIR* folder=opendir(directory.c_str());if(!folder)return names;
    while(auto* entry=readdir(folder)) {
        std::string name=entry->d_name;
        if(name.size()>5 && name.substr(name.size()-5)==".json") {
            name.resize(name.size()-5);if(Valid(name) && name!="_startup") names.push_back(name);
        }
    }
    closedir(folder);std::sort(names.begin(),names.end());return names;
}
inline nlohmann::json Startup() {
    try {std::ifstream file(Path("_startup"));nlohmann::json value;file>>value;
        if(!value.is_object() || !value.contains("Selected") || !value["Selected"].is_string() || !Valid(value["Selected"].get<std::string>()) || !value.contains("Autoload") || !value["Autoload"].is_boolean()) return nlohmann::json::object();
        return value;}
    catch(...) {return nlohmann::json::object();}
}
}
