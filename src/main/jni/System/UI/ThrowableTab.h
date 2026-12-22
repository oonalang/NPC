#pragma once
#include "../../Skin/ThrowableSkins.h"
#include <unordered_map>

inline void RenderThrowableSkinChoices(const std::string& search) {
    bool enabled=throwable_skins::Enabled();
    if(custom::Checkbox("Throwable skins",&enabled)) throwable_skins::SetEnabled(enabled);
    if(ImGui::Button("Clear throwable selections")) throwable_skins::Clear();
    if(const char* status=throwable_skins::StatusText();*status) {ImGui::TextWrapped("%s",status);return;}
    const auto catalog=throwable_skins::Catalog();
    if(catalog->empty()) {ImGui::TextUnformatted("Open the game's throwable loadout to load its catalog.");return;}
    struct Label {std::uintptr_t object=0,klass=0;std::string text,lower;unsigned retry=0;};
    static std::unordered_map<std::uint32_t,Label> labels;
    static unsigned frame=0;
    static std::vector<std::size_t> visible;
    if(labels.size()>4096) labels.clear();
    ++frame;int budget=16;visible.clear();
    for(std::size_t i=0;i<catalog->size();++i) {
        const auto& choice=(*catalog)[i];
        auto& label=labels[choice.id];
        if(label.object!=choice.object || label.klass!=choice.klass) label={choice.object,choice.klass,{},{},0};
        if(label.text.empty() && frame>=label.retry && budget>0) {
            --budget;label.retry=frame+60;
            label.text=throwable_skins::Label(choice);
            label.lower=label.text;
            for(auto& c:label.lower) if(c>='A'&&c<='Z') c+=32;
        }
        if(search.empty() || label.lower.find(search)!=std::string::npos || std::to_string(choice.id).find(search)!=std::string::npos)
            visible.push_back(i);
    }
    ImGuiListClipper clipper;
    clipper.Begin(static_cast<int>(visible.size()));
    while(clipper.Step()) for(int i=clipper.DisplayStart;i<clipper.DisplayEnd;++i) {
        const auto& choice=(*catalog)[visible[i]];
        const auto& cached=labels.at(choice.id).text;
        const auto title=cached.empty()?"Throwable skin "+std::to_string(choice.id):cached;
        bool selected=throwable_skins::Selection(choice.base)==choice.id;
        ImGui::PushID(static_cast<int>(choice.id));
        if(custom::Checkbox(title.c_str(),&selected)) throwable_skins::Select(choice.base,selected?choice.id:0);
        ImGui::PopID();
    }
}
