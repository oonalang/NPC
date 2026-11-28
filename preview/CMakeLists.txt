cmake_minimum_required(VERSION 3.22.1)
project(yhana_preview LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

file(GLOB KESTREL_SOURCES CONFIGURE_DEPENDS
    kestrel/framework/app/*.cpp
    kestrel/framework/helpers/*.cpp
    kestrel/framework/pages/*.cpp
    kestrel/framework/core/*.cpp
    kestrel/framework/data/fonts/*.cpp)

add_library(yhana_preview SHARED
    src/main/cpp/preview.cpp
    backend/imgui_impl_opengl3.cpp
    kestrel/thirdparty/imgui/imgui.cpp
    kestrel/thirdparty/imgui/imgui_draw.cpp
    kestrel/thirdparty/imgui/imgui_tables.cpp
    kestrel/thirdparty/imgui/imgui_widgets.cpp
    ${KESTREL_SOURCES})

target_compile_definitions(yhana_preview PRIVATE
    IMGUI_DEFINE_MATH_OPERATORS
    IMGUI_IMPL_OPENGL_ES3)
target_include_directories(yhana_preview PRIVATE
    kestrel/framework
    kestrel/thirdparty/imgui
    kestrel/thirdparty/stb
    backend)
target_compile_options(yhana_preview PRIVATE
    -O2 -fvisibility=hidden -ffunction-sections -fdata-sections)
target_link_options(yhana_preview PRIVATE
    -Wl,--gc-sections -Wl,-z,relro -Wl,-z,now -Wl,-z,max-page-size=16384)
target_link_libraries(yhana_preview PRIVATE android log EGL GLESv3)
