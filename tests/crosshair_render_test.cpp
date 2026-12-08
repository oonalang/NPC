#include "../src/main/jni/Trigger/TriggerOverlay.h"
#include <array>
#include <cassert>
#include <cfloat>
#include <cstdint>
#include <cstring>
#include <cstdio>
#include <limits>
#include <set>

static bool enabled=true;
static int viewportCalls=0;
namespace PhantomTrigger {
Settings GetSettings() noexcept { Settings settings;settings.showDot=enabled;return settings; }
bool GetViewportCenter(float& x,float& y) noexcept { ++viewportCalls;x=.8f;y=.9f;return true; }
}

static std::uint64_t Signature(const ImDrawList& draw) {
    std::uint64_t result=1469598103934665603ULL;
    for(const auto& vertex:draw.VtxBuffer) {
        std::array<unsigned char,sizeof(vertex)> bytes{};
        std::memcpy(bytes.data(),&vertex,sizeof(vertex));
        for(const auto value:bytes) result=(result^value)*1099511628211ULL;
    }
    return result;
}

int main() {
    ImGui::CreateContext();auto& io=ImGui::GetIO();io.IniFilename=nullptr;io.DeltaTime=1.f/60.f;
    io.Fonts->AddFontDefault();io.Fonts->Build();
    std::set<std::uint64_t> signatures;
    for(const auto size:std::array<ImVec2,5>{{{1280,720},{2340,1080},{640,360},{360,780},{320,568}}}) {
        for(int index=0;index<5;++index) for(const auto offset:std::array<ImVec2,3>{{{0,0},{17,-13},{-100,100}}}) {
            io.DisplaySize=size;ImGui::NewFrame();
            auto& style=TriggerDotStyle::appearance;style={};
            style.shape=static_cast<TriggerDotStyle::Shape>(index);style.radius=10;
            style.offsetX=offset.x;style.offsetY=offset.y;style.outline=2;
            style.color[0]=.2f;style.color[1]=1;style.color[2]=.4f;
            auto* draw=ImGui::GetBackgroundDrawList();
            PhantomTrigger::DrawCrosshair(draw,size.x,size.y);assert(!draw->VtxBuffer.empty());
            ImVec2 lo(FLT_MAX,FLT_MAX),hi(-FLT_MAX,-FLT_MAX);
            for(const auto& vertex:draw->VtxBuffer) {
                assert(std::isfinite(vertex.pos.x) && std::isfinite(vertex.pos.y));
                lo.x=std::min(lo.x,vertex.pos.x);lo.y=std::min(lo.y,vertex.pos.y);
                hi.x=std::max(hi.x,vertex.pos.x);hi.y=std::max(hi.y,vertex.pos.y);
            }
            assert(std::fabs((lo.x+hi.x)*.5f-size.x*.5f-offset.x)<.01f);
            if(index!=4) assert(std::fabs((lo.y+hi.y)*.5f-size.y*.5f-offset.y)<.01f);
            if(size.x==1280 && offset.x==0 && offset.y==0) signatures.insert(Signature(*draw));
            ImGui::Render();
        }
    }
    assert(signatures.size()==5 && viewportCalls==0);
    io.DisplaySize={640,360};ImGui::NewFrame();auto* draw=ImGui::GetBackgroundDrawList();
    TriggerDotStyle::Appearance shape;shape.shape=TriggerDotStyle::Shape::Cross;shape.radius=12;shape.gap=10;
    PhantomTrigger::DrawCrosshairShape(draw,{200,180},shape);const auto hollow=Signature(*draw);
    ImGui::Render();ImGui::NewFrame();draw=ImGui::GetBackgroundDrawList();shape.centerDot=true;shape.centerDotRadius=4;
    PhantomTrigger::DrawCrosshairShape(draw,{200,180},shape);assert(Signature(*draw)!=hollow);
    ImGui::Render();ImGui::NewFrame();draw=ImGui::GetBackgroundDrawList();shape.outline=3;shape.opacity=.5f;
    shape.color[0]=0;shape.color[1]=1;shape.color[2]=0;
    shape.outlineColor[0]=1;shape.outlineColor[1]=0;shape.outlineColor[2]=0;
    PhantomTrigger::DrawCrosshairShape(draw,{200,180},shape);
    bool fill=false,outline=false;
    for(const auto& vertex:draw->VtxBuffer) {
        const auto alpha=(vertex.col>>IM_COL32_A_SHIFT)&255;
        assert(alpha<=128);
        if(alpha==128) {
            fill|=((vertex.col>>IM_COL32_G_SHIFT)&255)==255;
            outline|=((vertex.col>>IM_COL32_R_SHIFT)&255)==255;
        }
    }
    assert(fill && outline);ImGui::Render();
    for(const auto size:std::array<ImVec2,5>{{{0,360},{640,0},{-1,360},{INFINITY,360},{640,NAN}}}) {
        ImGui::NewFrame();draw=ImGui::GetBackgroundDrawList();
        PhantomTrigger::DrawCrosshair(draw,size.x,size.y);assert(draw->VtxBuffer.empty());ImGui::Render();
    }
    ImGui::NewFrame();draw=ImGui::GetBackgroundDrawList();enabled=false;
    PhantomTrigger::DrawCrosshair(draw,640,360);assert(draw->VtxBuffer.empty());
    PhantomTrigger::DrawCrosshairShape(draw,{NAN,0},shape);assert(draw->VtxBuffer.empty());
    PhantomTrigger::DrawCrosshair(nullptr,640,360);ImGui::Render();
    ImGui::DestroyContext();
    std::puts("Crosshair rendering: five distinct shapes, five display sizes, exact centering/offsets, center dot, colors/opacity, invalid inputs and disabled rendering passed");
}
