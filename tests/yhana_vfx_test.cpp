#define IMGUI_DEFINE_MATH_OPERATORS
#include "../src/main/jni/Lite/StartupView.h"
#include "../src/main/jni/Lite/YhanaTransitions.h"
#include <cassert>
#include <cstdio>
#include <cmath>
int main() {
    ImGui::CreateContext();
    auto& io=ImGui::GetIO(); io.IniFilename=nullptr; io.DisplaySize={960,540};
    unsigned char* pixels; int w,h; io.Fonts->GetTexDataAsRGBA32(&pixels,&w,&h);
    assert(yhana_vfx::Cel(.01f)==0.f);
    assert(yhana_vfx::Cel(.049f)>0.f);
    int peak=0;
    for(int fps : {30,60,120}) {
        sakuga::ClearEffects(); sakuga::Configure(false,float(fps));
        io.DeltaTime=1.f/fps;
        yhana_transition::Motion motion;
        yhana_transition::Notice notice;
        ImRect rect({40,40},{400,300});
        motion.Update(0.,true,true,false,rect);
        assert(!motion.running && motion.Alpha(0.)==1.f);
        for(int i=0;i<fps*2;++i) {
            ImGui::NewFrame(); ImGui::SetNextWindowSize({360,300}); ImGui::Begin("YHANA effect fixture");
            const auto center=ImGui::GetWindowPos()+ImVec2(180,100);
            lite_startup::Frame frame; frame.elapsed=double(i)/fps; frame.finish=ImClamp(float((frame.elapsed-.9)/.44),0.f,1.f);
            const double now=double(i)/fps;
            const bool visible=i<fps/4 || i>=fps/2;
            motion.Update(now,true,visible,false,rect);
            notice.Update(now,true,"Configuration saved.");
            motion.Draw(ImGui::GetForegroundDrawList(),now,1.f);
            notice.Draw(ImGui::GetForegroundDrawList(),now,rect,1.f,false);
            lite_startup::Card(false); lite_startup::Mark(center,frame);
            if(i==0) {
                sakuga::ButtonImpact(1,center-ImVec2(42,14),center+ImVec2(42,14));
                sakuga::CheckboxImpact(2,center+ImVec2(80,45),true);
                sakuga::CheckboxImpact(3,center+ImVec2(-80,45),false);
            }
            sakuga::Behind(ImGui::GetWindowDrawList(),1); sakuga::Behind(ImGui::GetWindowDrawList(),2);
            sakuga::Draw(ImGui::GetForegroundDrawList());
            ImGui::End(); ImGui::Render();
            auto* data=ImGui::GetDrawData(); peak=ImMax(peak,data->TotalVtxCount);
            assert(data->TotalVtxCount<15000);
            for(auto* list:data->CmdLists) for(const auto& v:list->VtxBuffer) assert(std::isfinite(v.pos.x)&&std::isfinite(v.pos.y));
        }
        for(const auto& fx:sakuga::effects) assert(fx.life==0.f);
        assert(!motion.running && motion.Alpha(2.)==1.f);
        notice.Update(4.,true,"Configuration saved."); assert(!notice.active);
        notice.Update(4.1,true,"Configuration loaded."); assert(notice.active);
        notice.Update(4.2,false,""); assert(!notice.active);
        motion.Update(4.,true,false,true,rect); assert(!motion.running);
        motion.Update(4.1,true,true,true,rect); assert(!motion.running && motion.Alpha(4.1)==1.f);
        motion.Update(4.2,true,false,false,rect); assert(motion.running);
        motion.Update(4.3,false,false,false,rect); assert(!motion.running && !motion.initialized);
    }
    ImGui::NewFrame(); ImGui::Begin("Reduced motion");
    sakuga::Configure(true,60); sakuga::ButtonImpact(1,{10,10},{100,40}); sakuga::CheckboxImpact(2,{100,100},true);
    assert(!sakuga::ControlPose(1,true,true).active);
    assert(sakuga::SliderMotion(3,.6f,true,false,{0,0}).position==.6f);
    for(const auto& fx:sakuga::effects) assert(fx.life==0.f);
    ImGui::End(); ImGui::Render(); ImGui::DestroyContext();
    std::printf("YHANA: geometry, expiration, reduced motion at 30/60/120 FPS; peak %d vertices in test fixture.\n",peak);
}
