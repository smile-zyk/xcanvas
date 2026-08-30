cmake_minimum_required(VERSION 3.16)

project(Template LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 通过 QT5_PREFIX_PATH 环境变量指定 Qt5 安装路径
# 用法: export QT5_PREFIX_PATH=/path/to/qt5
if(DEFINED ENV{QT5_PREFIX_PATH})
    list(APPEND CMAKE_PREFIX_PATH "$ENV{QT5_PREFIX_PATH}")
endif()

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt5 REQUIRED COMPONENTS Widgets OpenGL)

# ============================================================================
# GPU 渲染后端（可选）：smile-zyk/qtraylib + raylib
#   - 存在 third_party/qtraylib 且开启 CANVAS_ENABLE_GPU 时启用
#   - 编译定义 CANVAS_HAVE_RAYLIB 时构建 GPU 视口与 raylib 后端
#   - 未启用时框架退化为纯 CPU（QPainter）渲染
# ============================================================================
option(CANVAS_ENABLE_GPU "Enable raylib GPU render backend" ON)
set(CANVAS_HAVE_RAYLIB OFF)
if(CANVAS_ENABLE_GPU AND EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/third_party/qtraylib/CMakeLists.txt)
    add_subdirectory(third_party/qtraylib)
    set(CANVAS_HAVE_RAYLIB ON)
    message(STATUS "Canvas: GPU backend enabled (qtraylib + raylib)")
else()
    message(STATUS "Canvas: GPU backend disabled, CPU (QPainter) only")
endif()

add_executable(Template
    main.cc
    canvas/canvas_item.cpp
    canvas/canvas_document.cpp
    canvas/canvas_view.cpp
    canvas/canvas_tools.cpp
    canvas/canvas_commands.cpp
    canvas/canvas_widget.cpp
    canvas/canvas_container.cpp
    render/qpainter_backend.cpp
)
target_include_directories(Template PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(Template PRIVATE Qt5::Widgets Qt5::OpenGL)

# GPU 后端源文件与链接（仅当 raylib 可用）
if(CANVAS_HAVE_RAYLIB)
    target_sources(Template PRIVATE
        canvas/canvas_gl_widget.cpp
        render/raylib_backend.cpp
    )
    target_compile_definitions(Template PRIVATE CANVAS_HAVE_RAYLIB)
    target_link_libraries(Template PRIVATE qtraylib)
endif()