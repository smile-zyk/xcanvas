#pragma once

#include <QColor>
#include <QLineF>
#include <QPointF>
#include <QPolygonF>
#include <QRectF>

// 渲染样式（画笔/画刷颜色，线宽为世界单位）
struct RenderStyle
{
    QColor penColor = Qt::black;
    qreal penWidth = 2.0;
    QColor brushColor = Qt::transparent;
    bool selected = false; // 选中高亮

    static RenderStyle outline(const QColor &pen, qreal width = 2.0)
    {
        RenderStyle s;
        s.penColor = pen;
        s.penWidth = width;
        return s;
    }

    static RenderStyle filled(const QColor &pen, const QColor &brush, qreal width = 2.0)
    {
        RenderStyle s;
        s.penColor = pen;
        s.penWidth = width;
        s.brushColor = brush;
        return s;
    }
};

// 视图变换：缩放 + 视口中心对应的场景点
// 两个后端共用同一份视图状态，保证 CPU/GPU 显示完全一致
struct ViewTransform
{
    qreal zoom = 1.0;          // 每场景单位 = zoom 像素
    QPointF center;            // 视口中心对应的场景坐标
    QSize viewportSize;        // 视口像素尺寸
};

// 渲染后端抽象接口
//  - CPU 后端：QPainter 光栅化
//  - GPU 后端：raylib / OpenGL
// 所有图元参数均为【场景坐标】，后端负责应用 ViewTransform
class RenderBackend
{
public:
    virtual ~RenderBackend() = default;

    // ---- 帧控制 ----
    virtual void beginFrame(const ViewTransform &view) = 0;
    virtual void endFrame() = 0;

    // ---- 背景 / 网格 ----
    virtual void drawBackground(const QRectF &visibleSceneRect) = 0;
    virtual void drawGrid(const QRectF &visibleSceneRect) = 0;

    // ---- 图元（场景坐标）----
    virtual void drawRect(const QRectF &rect, const RenderStyle &style) = 0;
    virtual void drawEllipse(const QRectF &rect, const RenderStyle &style) = 0;
    virtual void drawLine(const QPointF &p1, const QPointF &p2, const RenderStyle &style) = 0;
    virtual void drawPolygon(const QPolygonF &points, const RenderStyle &style) = 0;
    virtual void drawPolyline(const QPolygonF &points, const RenderStyle &style) = 0;

    // ---- 覆盖层（固定像素宽度的选择框/橡皮筋）----
    virtual void drawRubberBand(const QRectF &sceneRect) = 0;
    virtual void drawSelectionOutline(const QRectF &sceneRect) = 0;

    // ---- 比例尺（固定像素显示在视口右下角）----
    // vpPos：视口坐标锚点（右下角），pixelLength：比例尺总长（像素），
    // sceneLength：该长度对应的场景长度（后端据此换算固定像素文字/线宽）
    virtual void drawScaleBar(const QPointF &vpPos, qreal pixelLength,
                              qreal sceneLength) = 0;
};
