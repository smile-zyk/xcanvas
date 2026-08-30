#include "canvas/canvas_view.h"

#include <QKeyEvent>
#include <QMouseEvent>
#include <QWheelEvent>
#include <algorithm>
#include <cmath>

#include "canvas/canvas_document.h"
#include "canvas/canvas_item.h"
#include "canvas/canvas_tools.h"

CanvasView::CanvasView(CanvasDocument *doc, QObject *parent)
    : QObject(parent)
    , m_doc(doc)
{
    ensureTool();
    connect(m_doc, &CanvasDocument::documentChanged, this, &CanvasView::requestRender);
}

CanvasView::~CanvasView() = default;

void CanvasView::ensureTool()
{
    switch (m_toolType)
    {
    case ToolType::Select:
        m_tool = std::make_unique<SelectTool>(m_doc, this);
        break;
    case ToolType::DrawRectangle:
        m_tool = std::make_unique<DrawShapeTool>(ShapeType::Rectangle, m_doc, this);
        break;
    case ToolType::DrawEllipse:
        m_tool = std::make_unique<DrawShapeTool>(ShapeType::Ellipse, m_doc, this);
        break;
    case ToolType::DrawLine:
        m_tool = std::make_unique<DrawShapeTool>(ShapeType::Line, m_doc, this);
        break;
    }
}

void CanvasView::setTool(ToolType type)
{
    if (m_toolType == type && m_tool)
        return;
    m_toolType = type;
    ensureTool();
    emit toolChanged(type);
}

// ---- 视图状态 ----

void CanvasView::setViewState(qreal zoom, const QPointF &center)
{
    m_zoom = std::clamp(zoom, 0.05, 50.0);
    m_center = center;
    emit viewChanged();
}

void CanvasView::zoomAt(const QPoint &viewportPos, qreal factor)
{
    const qreal next = m_zoom * factor;
    if (next < 0.05 || next > 50.0)
        return;

    // 保持"锚点下的场景点"不动：
    // 缩放前 viewportPos = vpCenter + (sceneAnchor - center) * zoom
    // 缩放后反解 center' = sceneAnchor - (viewportPos - vpCenter) / zoom'
    const QPointF sceneAnchor = mapToScene(viewportPos);
    m_zoom = next;

    const QSize size = m_lastViewportSize;
    const QPointF vpCenter(size.width() / 2.0, size.height() / 2.0);
    m_center = sceneAnchor - (QPointF(viewportPos) - vpCenter) / next;
    emit viewChanged();
}

void CanvasView::zoomBy(qreal factor)
{
    const QSize size = m_lastViewportSize;
    zoomAt(QPoint(size.width() / 2, size.height() / 2), factor);
}

void CanvasView::panBy(const QPointF &deltaPixels)
{
    // 拖拽方向与场景移动方向相反
    m_center -= deltaPixels / m_zoom;
    emit viewChanged();
}

// ---- 坐标映射 ----

QPointF CanvasView::mapToScene(const QPoint &viewportPos) const
{
    const QSize size = m_lastViewportSize;
    const QPointF vpCenter(size.width() / 2.0, size.height() / 2.0);
    return m_center + (QPointF(viewportPos) - vpCenter) / m_zoom;
}

QPoint CanvasView::mapFromScene(const QPointF &scenePos) const
{
    const QSize size = m_lastViewportSize;
    const QPointF vpCenter(size.width() / 2.0, size.height() / 2.0);
    return ((scenePos - m_center) * m_zoom + vpCenter).toPoint();
}

QRectF CanvasView::visibleSceneRect(const QSize &viewportSize) const
{
    const QPointF tl = mapToScene(QPoint(0, 0));
    const QPointF br = mapToScene(QPoint(viewportSize.width(), viewportSize.height()));
    return QRectF(tl, br).normalized();
}

ViewTransform CanvasView::makeViewTransform(const QSize &viewportSize) const
{
    ViewTransform v;
    v.zoom = m_zoom;
    v.center = m_center;
    v.viewportSize = viewportSize;
    return v;
}

// ---- 帧渲染 ----

namespace
{
// 向上取整到 "1/2/5 × 10^n" 的友好刻度值（比例尺标签用）
// 保证标签永远是干净数字（如 1、2、5、10、20、50、100…）
qreal ceilNiceScale(qreal value)
{
    const qreal exp = std::floor(std::log10(value));
    const qreal base = std::pow(10.0, exp);
    const qreal frac = value / base;
    qreal niceFrac;
    if (frac <= 1.0)      niceFrac = 1.0;
    else if (frac <= 2.0) niceFrac = 2.0;
    else if (frac <= 5.0) niceFrac = 5.0;
    else                  niceFrac = 10.0;
    return niceFrac * base;
}
} // namespace

void CanvasView::renderFrame(RenderBackend &backend, const QSize &viewportSize)
{
    m_lastViewportSize = viewportSize;

    backend.beginFrame(makeViewTransform(viewportSize));
    const QRectF vis = visibleSceneRect(viewportSize);
    backend.drawBackground(vis);
    backend.drawGrid(vis);
    for (CanvasItem *item : m_doc->items())
        item->draw(backend);
    if (!m_doc->rubberBand().isNull())
        backend.drawRubberBand(m_doc->rubberBand());

    // 右下角比例尺（业界标准做法：Figma / Google Maps / KiCad）
    //   1) 先选一个"干净"的刻度值作为标签（1/2/5×10ⁿ，向上取整）
    //   2) 线段像素长度 = 标签值 × zoom（线段严格等于标签标注的长度）
    // 这样比例尺永远精确：标签数值与实际线段长度一一对应。
    // 代价是线段长度随缩放略变（约 100~200px），用户感知不到。
    const qreal targetPixels = 100.0;          // 期望的线段像素长度
    const qreal rawSceneLen = targetPixels / m_zoom;
    const qreal sceneLen = ceilNiceScale(rawSceneLen); // 标签（场景单位）
    const qreal pixelLen = sceneLen * m_zoom;          // 实际线段像素长度
    const QPointF vpBR(viewportSize.width() - 24.0, viewportSize.height() - 24.0);
    backend.drawScaleBar(vpBR, pixelLen, sceneLen);

    backend.endFrame();
}

// ---- 事件 ----

void CanvasView::handleMousePress(QMouseEvent *event)
{
    if (event->button() == Qt::MiddleButton)
    {
        m_panning = true;
        m_lastPanPos = event->pos();
        emit requestRender();
        event->accept();
        return;
    }
    if (m_tool)
        m_tool->mousePressEvent(event);
}

void CanvasView::handleMouseMove(QMouseEvent *event)
{
    if (m_panning)
    {
        const QPoint delta = event->pos() - m_lastPanPos;
        m_lastPanPos = event->pos();
        panBy(QPointF(delta.x(), delta.y()));
        event->accept();
        return;
    }
    if (m_tool)
        m_tool->mouseMoveEvent(event);
}

void CanvasView::handleMouseRelease(QMouseEvent *event)
{
    if (m_panning && event->button() == Qt::MiddleButton)
    {
        m_panning = false;
        event->accept();
        return;
    }
    if (m_tool)
        m_tool->mouseReleaseEvent(event);
}

void CanvasView::handleMouseDoubleClick(QMouseEvent *event)
{
    if (m_tool)
        m_tool->mouseDoubleClickEvent(event);
}

void CanvasView::handleWheel(QWheelEvent *event)
{
    if (event->modifiers() & Qt::ControlModifier)
    {
        const qreal factor = std::pow(1.0015, event->angleDelta().y());
        zoomAt(event->pos(), factor);
        event->accept();
        return;
    }

    // 固定像素步长滚动
    const QPoint pixel = event->pixelDelta();
    const QPoint angle = event->angleDelta();
    const qreal dx = !pixel.isNull() ? pixel.x() : angle.x() / 120.0 * 100.0;
    const qreal dy = !pixel.isNull() ? pixel.y() : angle.y() / 120.0 * 100.0;
    panBy(QPointF(dx, dy));
    event->accept();
}

void CanvasView::handleKeyPress(QKeyEvent *event)
{
    if (m_tool)
        m_tool->keyPressEvent(event);
}

void CanvasView::handleKeyRelease(QKeyEvent *event)
{
    if (m_tool)
        m_tool->keyReleaseEvent(event);
}
