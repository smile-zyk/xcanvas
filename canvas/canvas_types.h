#pragma once

// 工具类型（独立头文件，避免 canvas_tools.h 与 canvas_view.h 循环包含）
enum class ToolType
{
    Select,
    DrawRectangle,
    DrawEllipse,
    DrawLine
};
