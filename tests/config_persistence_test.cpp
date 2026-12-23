#include <cassert>
#include <cstdio>
#include <string>
#include <unistd.h>
#include "../src/main/jni/foxcheats/include/json.hpp"
struct Vector2 {float x,y;};
#include "../src/main/jni/Hacks/Feature/Init_Hacks.h"
#include "../src/main/jni/System/Core/ConfigState.h"
#include "../src/main/jni/System/Core/ConfigStorage.h"
int main(int argc,char**argv) {
    assert(argc==2);
    config_storage::directory=std::string(argv[1])+"/configs";
    auto values=config_state::Save();
    unsigned fields=0;
    for(auto& group:values.items()) if(group.value().is_object()) for(auto& field:group.value().items()) {
        if(field.value().is_boolean()) field.value()=!field.value().get<bool>();
        else field.value()=1;
        ++fields;
    }
    values["CP"]="12345";
    values["ProfileCopy"]["Name"]="Copied";
    config_state::Load(values);
    assert(config_state::Save()==values && fields>100);
    const auto before=config_state::Save();
    auto invalid=values;invalid["ExtraMenu"]["CamoTestMode"]="invalid";
    bool threw=false;try{config_state::Load(invalid);}catch(...){threw=true;}
    assert(threw && config_state::Save()==before);
    assert(config_storage::Write("Test profile",values));
    assert(config_storage::List()==std::vector<std::string>{"Test profile"});
    values["CP"]="987";assert(config_storage::Write("Test profile",values));
    nlohmann::json loaded;std::ifstream(config_storage::Path("Test profile"))>>loaded;
    assert(loaded==values);
    assert(!config_storage::Write("../outside",values));
    assert(!config_storage::Write("",values));
    assert(config_storage::Write("_startup",{{"Selected","Test profile"},{"Autoload",true}}));
    assert(config_storage::Startup()["Autoload"].get<bool>());
    assert(config_storage::Write("_startup",{{"Selected",15},{"Autoload","bad"}}));
    assert(config_storage::Startup().empty());
    assert(config_storage::List()==std::vector<std::string>{"Test profile"});
    unlink(config_storage::Path("Test profile").c_str());unlink(config_storage::Path("_startup").c_str());
    rmdir(config_storage::directory.c_str());
    std::printf("Round trip passed for %u scalar settings, CP, atomic overwrite, startup preferences and invalid input.\n",fields);
}
