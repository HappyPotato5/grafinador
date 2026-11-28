cmake_minimum_required(VERSION 4.3.0)

set(CXX_STANDARD 20)
set(CXX_STANDARD_REQUIRED True)
set(CXX_EXTENSIONS OFF)

project(grafinador)

find_package(OpenGL REQUIRED)

include(FetchContent)

# https://www.glfw.org/docs/latest/compile.html

FetchContent_Declare(
    glfw
    GIT_REPOSITORY https://github.com/glfw/glfw.git
    GIT_TAG 3.5.1
    SYSTEM
    EXCLUDE_FROM_ALL
)

FetchContent_Declare(
    imgui
    GIT_REPOSITORY https://github.com/ocornut/imgui.git
    GIT_TAG v1.93.1
    SYSTEM
    EXCLUDE_FROM_ALL
)

FetchContent_MakeAvailable( glfw imgui )


add_library( imgui SHARED
    ${imgui_SOURCE_DIR}/imgui.cpp
    ${imgui_SOURCE_DIR}/imgui_demo.cpp
    ${imgui_SOURCE_DIR}/imgui_draw.cpp
    ${imgui_SOURCE_DIR}/imgui_tables.cpp
    ${imgui_SOURCE_DIR}/imgui_widgets.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_glfw.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_opengl3.cpp
)

target_include_directories( imgui
  PUBLIC
    ${imgui_SOURCE_DIR}
    ${imgui_SOURCE_DIR}/backends
)

target_link_libraries( imgui PUBLIC glfw OpenGL::GL )

target_compile_definitions(imgui PUBLIC IMGUI_DEFINE_MATH_OPERATORS)



add_executable( grafinador 
    main.cpp
    src/editor.cpp
    src/main_menu_bar.cpp
)

target_include_directories( grafinador
    PRIVATE ${grafinador_SOURCE_DIR}/include
)

target_link_libraries( grafinador
  PRIVATE
    imgui
    glfw
    OpenGL::GL
)

file(COPY assets DESTINATION ${CMAKE_BINARY_DIR})