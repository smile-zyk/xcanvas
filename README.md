# XCanvas

Qt5 + vcpkg + CMake 绘图画布项目（支持 Windows MSVC / MinGW）

> 构建前需设置环境变量 `VCPKG_ROOT`，并可通过 `QT5_PREFIX_PATH` 指定 Qt5 安装路径
> （未设置时自动从 Qt5_DIR 推导；Windows 下构建后自动用 windeployqt 打包 Qt 运行时 DLL）