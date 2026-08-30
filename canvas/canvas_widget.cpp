#include "canvas/canvas_widget.h"

#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QWheelEvent>

#include "canvas/canvas_view.h"
#include "render/qpainter_backend.h"

CpuCanvasWidget::CpuCanvasWidget(CanvasDocument *doc, QWidget *parent)
    : QWidget(parent)
    , m_view(std::make_unique<CanvasView>(doc, this))
{
    setFocusPolicy(Qt::StrongFocus);
    setMouseTracking(true);
    setAttribute(Qt::WA_OpaquePaintEvent);

    connect(m_view.get(), &CanvasView::requestRender, this, qOverload<>(&QWidget::update));
    connect(m_view.get(), &CanvasView::viewChanged, this, qOverload<>(&QWidget::update));
}

CpuCanvasWidget::~CpuCanvasWidget() = default;

void CpuCanvasWidget::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    QPainterBackend backend(&painter);
    m_view->renderFrame(backend, size());
}

void CpuCanvasWidget::mousePressEvent(QMouseEvent *event)
{
    setFocus();
    m_view->handleMousePress(event);
}

void CpuCanvasWidget::mouseMoveEvent(QMouseEvent *event)
{
    emit mouseScenePosChanged(m_view->mapToScene(event->pos()));
    m_view->handleMouseMove(event);
}

void CpuCanvasWidget::leaveEvent(QEvent *event)
{
    emit mouseLeftCanvas();
    QWidget::leaveEvent(event);
}

void CpuCanvasWidget::mouseReleaseEvent(QMouseEvent *event)
{
    m_view->handleMouseRelease(event);
}

void CpuCanvasWidget::mouseDoubleClickEvent(QMouseEvent *event)
{
    m_view->handleMouseDoubleClick(event);
}

void CpuCanvasWidget::wheelEvent(QWheelEvent *event)
{
    m_view->handleWheel(event);
}

void CpuCanvasWidget::keyPressEvent(QKeyEvent *event)
{
    m_view->handleKeyPress(event);
}

void CpuCanvasWidget::keyReleaseEvent(QKeyEvent *event)
{
    m_view->handleKeyRelease(event);
}
