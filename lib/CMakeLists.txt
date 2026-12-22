cmake_minimum_required(VERSION 3.20)
project(imgui_lib LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(IMGUI_DIR "${CMAKE_CURRENT_SOURCE_DIR}/imgui")

if(NOT EXISTS "${IMGUI_DIR}/imgui.cpp")
    message(FATAL_ERROR "ImGui non trovato in ${IMGUI_DIR}. Controlla il clone del branch docking.")
endif()

find_package(Vulkan REQUIRED)

add_library(imgui_lib STATIC
    "${IMGUI_DIR}/imgui.cpp"
    "${IMGUI_DIR}/imgui_draw.cpp"
    "${IMGUI_DIR}/imgui_tables.cpp"
    "${IMGUI_DIR}/imgui_widgets.cpp"
    "${IMGUI_DIR}/backends/imgui_impl_win32.cpp"
    "${IMGUI_DIR}/backends/imgui_impl_vulkan.cpp"
)

target_include_directories(imgui_lib PUBLIC
    "${IMGUI_DIR}"
    "${IMGUI_DIR}/backends"
)

target_link_libraries(imgui_lib PUBLIC Vulkan::Vulkan)

if(MSVC)
    target_compile_options(imgui_lib PRIVATE /W3)
else()
    target_compile_options(imgui_lib PRIVATE -w)
endif()

# Per clonare la libreria da GitHub ( eseguire nella main root non in lib/ )
# git clone -b docking https://github.com/ocornut/imgui.git lib/imgui