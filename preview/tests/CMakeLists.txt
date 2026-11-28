cmake_minimum_required(VERSION 3.22.1)
project(yhana_ui_tests LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(root "${CMAKE_CURRENT_LIST_DIR}/..")
file(GLOB sources CONFIGURE_DEPENDS
    "${root}/kestrel/framework/app/*.cpp"
    "${root}/kestrel/framework/helpers/*.cpp"
    "${root}/kestrel/framework/pages/*.cpp"
    "${root}/kestrel/framework/core/*.cpp"
    "${root}/kestrel/framework/data/fonts/*.cpp")
add_executable(yhana_ui_test ui_test.cpp ${sources}
    "${root}/kestrel/thirdparty/imgui/imgui.cpp"
    "${root}/kestrel/thirdparty/imgui/imgui_draw.cpp"
    "${root}/kestrel/thirdparty/imgui/imgui_tables.cpp"
    "${root}/kestrel/thirdparty/imgui/imgui_widgets.cpp")
target_compile_definitions(yhana_ui_test PRIVATE IMGUI_DEFINE_MATH_OPERATORS)
target_compile_options(yhana_ui_test PRIVATE -O2 -g -UNDEBUG)
target_include_directories(yhana_ui_test PRIVATE
    "${root}/kestrel/framework" "${root}/kestrel/thirdparty/imgui"
    "${root}/kestrel/thirdparty/stb" "${root}/backend")
target_link_libraries(yhana_ui_test PRIVATE pthread)
if(YHANA_GPU_TEST)
    target_compile_definitions(yhana_ui_test PRIVATE YHANA_GPU_TEST IMGUI_IMPL_OPENGL_ES3)
    target_include_directories(yhana_ui_test PRIVATE "${GLES_INCLUDE_DIR}")
    target_sources(yhana_ui_test PRIVATE "${root}/backend/imgui_impl_opengl3.cpp")
    target_link_libraries(yhana_ui_test PRIVATE "-l:libEGL.so.1" "-l:libGL.so.1")
else()
    target_compile_definitions(yhana_ui_test PRIVATE YHANA_HEADLESS)
    target_compile_options(yhana_ui_test PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(yhana_ui_test PRIVATE -fsanitize=address,undefined)
endif()
