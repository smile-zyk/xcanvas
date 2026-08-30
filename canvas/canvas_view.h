#pragma once

#include <QObject>
#include <QPointF>
#include <QSize>
#include <memory>

#include "canvas/canvas_types.h"
#include "render/render_backend.h" // ViewTransform

class CanvasDocument;
class CanvasItem;
class Tool;
class QKeyEvent;
class QMouseEvent;
class QWheelEvent;

// 视图控制器：与渲染后端/具体控件无关
//  - 持有文档 + 工具系统 + 视图状态（zoom / center）
//  - 提供场景↔视口坐标映射（CPU 与 GPU 视口共用同一视图状态，显示完全一致）
//  - 提供共享的帧渲染逻辑（网格 + 文档对象 + 橡皮筋 → RenderBackend）
// 由 CpuCanvasWidget / GpuCanvasWidget 持有并转发 Qt 事件
class CanvasView : public QObject
{
    Q_OBJECT
public:
    explicit CanvasView(CanvasDocument *doc, QObject *parent = nullptr);
    ~CanvasView() override;

    CanvasDocument *document() const { return m_doc; }

    // ---- 工具 ----
    void setTool(ToolType type);
    ToolType toolType() const { return m_toolType; }
    Tool *tool() const { return m_tool.get(); }

    // ---- 视图状态 ----
    qreal zoom() const { return m_zoom; }
    QPointF viewCenter() const { return m_center; }
    void setViewState(qreal zoom, const QPointF &center);
    void zoomAt(const QPoint &viewportPos, qreal factor); // 以视口某点为锚缩放
    void zoomBy(qreal factor);                            // 以视口中心缩放
    void panBy(const QPointF &deltaPixels);

    // ---- 坐标映射（viewportPos 为控件局部坐标）----
    QPointF mapToScene(const QPoint &viewportPos) const;
    QPoint mapFromScene(const QPointF &scenePos) const;
    QRectF visibleSceneRect(const QSize &viewportSize) const;
    ViewTransform makeViewTransform(const QSize &viewportSize) const;

    // ---- 共享帧渲染（两个后端都走这里）----
    void renderFrame(RenderBackend &backend, const QSize &viewportSize);

    // ---- Qt 事件入口（由视口控件转发）----
    void handleMousePress(QMouseEvent *event);
    void handleMouseMove(QMouseEvent *event);
    void handleMouseRelease(QMouseEvent *event);
    void handleMouseDoubleClick(QMouseEvent *event);
    void handleWheel(QWheelEvent *event);
    void handleKeyPress(QKeyEvent *event);
    void handleKeyRelease(QKeyEvent *event);

signals:
    void toolChanged(ToolType type);
    void viewChanged();     // 平移/缩放变化
    void requestRender();   // 需要重绘

private:
    void ensureTool();

    CanvasDocument *m_doc;
    ToolType m_toolType = ToolType::Select;
    std::unique_ptr<Tool> m_tool;

    qreal m_zoom = 1.0;
    QPointF m_center; // 视口中心对应的场景点

    // 中键平移
    bool m_panning = false;
    QPoint m_lastPanPos;

    // 最近一次渲染的视口尺寸（映射/锚定缩放需要）
    QSize m_lastViewportSize;
};
