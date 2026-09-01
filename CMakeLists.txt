cmake_minimum_required(VERSION 3.16)

project(XCanvas LANGUAGES CXX)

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

add_executable(XCanvas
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
target_include_directories(XCanvas PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(XCanvas PRIVATE Qt5::Widgets Qt5::OpenGL)

# GPU 后端源文件与链接（仅当 raylib 可用）
if(CANVAS_HAVE_RAYLIB)
    target_sources(XCanvas PRIVATE
        canvas/canvas_gl_widget.cpp
        render/raylib_backend.cpp
    )
    target_compile_definitions(XCanvas PRIVATE CANVAS_HAVE_RAYLIB)
    target_link_libraries(XCanvas PRIVATE qtraylib)
endif()

# ============================================================================
# Windows 打包（POST_BUILD）：构建后自动把 Qt 运行时 DLL 复制到 exe 旁
#   - 从 Qt5::qmake 的导入位置直接定位 Qt 的 bin 目录，找到 windeployqt
#   - MinGW 构建额外复制 libstdc++/libgcc/libwinpthread 运行库
#     （windeployqt 无法处理 MSYS2 工具链的运行时 DLL）
# ============================================================================
if(WIN32)
    get_target_property(QT_QMAKE_EXECUTABLE Qt5::qmake IMPORTED_LOCATION)
    get_filename_component(QT_BIN_DIR "${QT_QMAKE_EXECUTABLE}" DIRECTORY)
    find_program(WINDEPLOYQT_EXECUTABLE windeployqt HINTS "${QT_BIN_DIR}")

    if(WINDEPLOYQT_EXECUTABLE)
        add_custom_command(TARGET XCanvas POST_BUILD
            COMMAND ${WINDEPLOYQT_EXECUTABLE}
                    --no-translations
                    --no-system-d3d-compiler
                    $<TARGET_FILE:XCanvas>
            COMMENT "Deploy Qt runtime DLLs next to $<TARGET_FILE_NAME:XCanvas>"
        )
    else()
        message(WARNING "windeployqt not found; skip Qt runtime deployment")
    endif()

    # MinGW 工具链额外复制运行库（MSYS2/MinGW-w64 的 DLL 不在 Qt bin 下）
    if(NOT MSVC AND CMAKE_CXX_COMPILER)
        get_filename_component(_mingw_bin "${CMAKE_CXX_COMPILER}" DIRECTORY)
        foreach(_runtime_dll libstdc++-6.dll libgcc_s_seh-1.dll libwinpthread-1.dll)
            if(EXISTS "${_mingw_bin}/${_runtime_dll}")
                add_custom_command(TARGET XCanvas POST_BUILD
                    COMMAND ${CMAKE_COMMAND} -E copy_if_different
                            "${_mingw_bin}/${_runtime_dll}"
                            $<TARGET_FILE_DIR:XCanvas>
                    COMMENT "Copy MinGW runtime: ${_runtime_dll}"
                )
            endif()
        endforeach()
        unset(_mingw_bin)
    endif()
endif()