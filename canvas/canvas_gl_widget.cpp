#include "canvas/canvas_gl_widget.h"

#include <QDebug>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QSurfaceFormat>
#include <QWheelEvent>

#include "canvas/canvas_view.h"
#include "render/raylib_backend.h"

GpuCanvasWidget::GpuCanvasWidget(CanvasDocument *doc, QWidget *parent)
    : QOpenGLWidget(parent)
    , m_view(std::make_unique<CanvasView>(doc, this))
{
    // 确保本控件也请求 3.3 Core + 4x MSAA（与 main.cc 全局设置一致，双保险）
    QSurfaceFormat fmt = format();
    bool needFormat = false;
    if (fmt.version() < qMakePair(3, 3))
    {
        fmt.setVersion(3, 3);
        fmt.setProfile(QSurfaceFormat::CoreProfile);
        needFormat = true;
    }
    if (fmt.samples() < 4)
    {
        fmt.setSamples(4);
        needFormat = true;
    }
    if (needFormat)
        setFormat(fmt);

    setFocusPolicy(Qt::StrongFocus);
    setMouseTracking(true);

    connect(m_view.get(), &CanvasView::requestRender, this, qOverload<>(&QOpenGLWidget::update));
    connect(m_view.get(), &CanvasView::viewChanged, this, qOverload<>(&QOpenGLWidget::update));

    // 最后一次交互 400ms 后自动关闭连续渲染，静态画面回到零开销的按需渲染
    m_idleTimer.setSingleShot(true);
    m_idleTimer.setInterval(400);
    connect(&m_idleTimer, &QTimer::timeout, this, [this] {
        m_renderer.setContinuousRendering(false);
    });
}

GpuCanvasWidget::~GpuCanvasWidget() = default;

void GpuCanvasWidget::initializeGL()
{
    // QOpenGLWidget 隐藏时会销毁 GL 上下文，重新显示时 initializeGL 会再次调用。
    // 若上次已初始化，先关闭旧 rlgl 状态（新 context 已 makeCurrent，
    // 删除旧 context 的无效对象名是 OpenGL 规范允许的无操作），再全新初始化。
    if (m_renderer.isReady())
        m_renderer.shutdown();

    m_renderer.initialize(this);
    // 不用 setTargetFPS 的 QTimer 节流驱动：固定 16ms 节拍与 vsync 相位漂移会
    // 造成帧间隔抖动（拖动时视觉卡顿）。帧节奏改由 setContinuousRendering() 的
    // frameSwapped vsync 链驱动：交互时连续渲染（严格跟随刷新率），静止时按需渲染。
    m_renderer.setContinuousRendering(false);
    m_backend = std::make_unique<RaylibBackend>(&m_renderer);
}

void GpuCanvasWidget::resizeGL(int w, int h)
{
    if (m_renderer.isReady())
        m_renderer.handleResize(w, h);
}

void GpuCanvasWidget::paintGL()
{
    if (!m_renderer.isReady() || !m_backend)
        return; // 初始化未完成时防御，避免裸奔崩溃

    m_renderer.beginDrawing();
    m_renderer.clearBackground(::Color{ 247, 247, 249, 255 });
    m_view->renderFrame(*m_backend, size());
    m_renderer.endDrawing();
}

// ---- 事件转发（与 CPU 视口一致，共用 CanvasView 控制器）----

void GpuCanvasWidget::startInteractiveRendering()
{
    m_renderer.setContinuousRendering(true);
    m_idleTimer.start();   // 顺延空闲窗口，保持连续渲染直到操作停止
}

void GpuCanvasWidget::mousePressEvent(QMouseEvent *event)
{
    setFocus();
    startInteractiveRendering();
    m_view->handleMousePress(event);
}

void GpuCanvasWidget::mouseMoveEvent(QMouseEvent *event)
{
    startInteractiveRendering();
    emit mouseScenePosChanged(m_view->mapToScene(event->pos()));
    m_view->handleMouseMove(event);
}

void GpuCanvasWidget::leaveEvent(QEvent *event)
{
    emit mouseLeftCanvas();
    QOpenGLWidget::leaveEvent(event);
}

void GpuCanvasWidget::mouseReleaseEvent(QMouseEvent *event)
{
    startInteractiveRendering();
    m_view->handleMouseRelease(event);
}

void GpuCanvasWidget::mouseDoubleClickEvent(QMouseEvent *event)
{
    startInteractiveRendering();
    m_view->handleMouseDoubleClick(event);
}

void GpuCanvasWidget::wheelEvent(QWheelEvent *event)
{
    startInteractiveRendering();
    m_view->handleWheel(event);
}

void GpuCanvasWidget::keyPressEvent(QKeyEvent *event)
{
    startInteractiveRendering();
    m_view->handleKeyPress(event);
}

void GpuCanvasWidget::keyReleaseEvent(QKeyEvent *event)
{
    startInteractiveRendering();
    m_view->handleKeyRelease(event);
}
