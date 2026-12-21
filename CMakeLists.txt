cmake_minimum_required(VERSION 3.25.0)

project(grafinador VERSION 0.1.0)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(OpenGL REQUIRED)

include(FetchContent)

# https://www.glfw.org/docs/latest/compile.html

FetchContent_Declare(glfw
    GIT_REPOSITORY https://github.com/glfw/glfw.git
    GIT_TAG 3.5.1 
    SYSTEM 
    EXCLUDE_FROM_ALL
)

FetchContent_Declare(imgui 
    GIT_REPOSITORY https://github.com/ocornut/imgui.git
    GIT_TAG v1.93.1
    SYSTEM 
    EXCLUDE_FROM_ALL
)

FetchContent_MakeAvailable(glfw imgui)

add_library(imgui STATIC 
    ${imgui_SOURCE_DIR}/imgui.cpp
    ${imgui_SOURCE_DIR}/imgui_demo.cpp
    ${imgui_SOURCE_DIR}/imgui_draw.cpp 
    ${imgui_SOURCE_DIR}/imgui_tables.cpp
    ${imgui_SOURCE_DIR}/imgui_widgets.cpp 
    ${imgui_SOURCE_DIR}/backends/imgui_impl_glfw.cpp 
    ${imgui_SOURCE_DIR}/backends/imgui_impl_opengl3.cpp
)

target_include_directories(imgui SYSTEM
    PUBLIC
    ${imgui_SOURCE_DIR}
    ${imgui_SOURCE_DIR}/backends
)

target_link_libraries(imgui
    PRIVATE
    glfw 
    OpenGL::GL
)

#target_compile_definitions(imgui PUBLIC IMGUI_DEFINE_MATH_OPERATORS)

add_executable(grafinador 
    src/dataset_grafo.cpp 
    src/editor.cpp 
    src/grafo.cpp 
    src/main_menu_bar.cpp 
    src/paleta.cpp 
    main.cpp
)

target_include_directories(grafinador 
    PRIVATE include/
)

target_compile_features(grafinador
    PRIVATE
    cxx_std_20
)

if (MSVC) 
    target_compile_options(grafinador PRIVATE /utf-8)
endif()

target_link_libraries(grafinador
    PRIVATE
    imgui
    glfw
    OpenGL::GL
)

file(COPY assets DESTINATION ${CMAKE_BINARY_DIR})