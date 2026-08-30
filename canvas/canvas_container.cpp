#include "canvas/canvas_container.h"

#include <QStackedLayout>

#include "canvas/canvas_view.h"
#include "canvas/canvas_widget.h"

#ifdef CANVAS_HAVE_RAYLIB
#include "canvas/canvas_gl_widget.h"
#endif

CanvasContainer::CanvasContainer(CanvasDocument *doc, QWidget *parent)
    : QWidget(parent)
    , m_doc(doc)
{
    m_stack = new QStackedLayout(this);
    m_stack->setContentsMargins(0, 0, 0, 0);

    m_cpu = new CpuCanvasWidget(doc);
    m_stack->addWidget(m_cpu);

#ifdef CANVAS_HAVE_RAYLIB
    m_gpu = new GpuCanvasWidget(doc);
    m_stack->addWidget(m_gpu);
#endif

    // 工具状态同步：任一视口的工具变化都广播
    connect(m_cpu->view(), &CanvasView::toolChanged, this,
            [this](ToolType t) { emit toolChanged(t); });
#ifdef CANVAS_HAVE_RAYLIB
    connect(m_gpu->view(), &CanvasView::toolChanged, this,
            [this](ToolType t) { emit toolChanged(t); });
#endif

    // 鼠标场景坐标转发（当前视口发出）
    connect(m_cpu, &CpuCanvasWidget::mouseScenePosChanged, this,
            &CanvasContainer::mouseScenePosChanged);
    connect(m_cpu, &CpuCanvasWidget::mouseLeftCanvas, this,
            &CanvasContainer::mouseLeftCanvas);
#ifdef CANVAS_HAVE_RAYLIB
    connect(m_gpu, &GpuCanvasWidget::mouseScenePosChanged, this,
            &CanvasContainer::mouseScenePosChanged);
    connect(m_gpu, &GpuCanvasWidget::mouseLeftCanvas, this,
            &CanvasContainer::mouseLeftCanvas);
#endif

    setBackend(Backend::Cpu);
}

CanvasContainer::~CanvasContainer() = default;

bool CanvasContainer::gpuAvailable() const
{
#ifdef CANVAS_HAVE_RAYLIB
    return m_gpu != nullptr;
#else
    return false;
#endif
}

CanvasView *CanvasContainer::currentView() const
{
    if (!m_stack)
        return nullptr;
    QWidget *w = m_stack->currentWidget();
    if (auto *cpu = qobject_cast<CpuCanvasWidget *>(w))
        return cpu->view();
#ifdef CANVAS_HAVE_RAYLIB
    if (auto *gpu = qobject_cast<GpuCanvasWidget *>(w))
        return gpu->view();
#endif
    return nullptr;
}

CanvasView *CanvasContainer::view() const
{
    return currentView();
}

void CanvasContainer::setBackend(Backend backend)
{
    if (backend == Backend::Gpu && !gpuAvailable())
        backend = Backend::Cpu;
    if (m_backend == backend)
        return;

    // 保存当前视图状态，切换到目标视口后恢复（保持画面连续）
    CanvasView *oldView = currentView();
    const qreal oldZoom = oldView ? oldView->zoom() : 1.0;
    const QPointF oldCenter = oldView ? oldView->viewCenter() : QPointF();

    m_backend = backend;
#ifdef CANVAS_HAVE_RAYLIB
    QWidget *target = (backend == Backend::Gpu) ? static_cast<QWidget *>(m_gpu)
                                                : static_cast<QWidget *>(m_cpu);
    m_stack->setCurrentWidget(target);
#else
    m_stack->setCurrentWidget(m_cpu);
#endif

    CanvasView *newView = currentView();
    if (newView)
    {
        newView->setViewState(oldZoom, oldCenter);
        newView->setTool(m_toolType);
    }

    emit backendChanged(backend);
}

void CanvasContainer::setTool(ToolType type)
{
    m_toolType = type;
    if (m_cpu)
        m_cpu->view()->setTool(type);
#ifdef CANVAS_HAVE_RAYLIB
    if (m_gpu)
        m_gpu->view()->setTool(type);
#endif
}

ToolType CanvasContainer::toolType() const
{
    return m_toolType;
}

void CanvasContainer::setViewState(qreal zoom, const QPointF &center)
{
    if (m_cpu)
        m_cpu->view()->setViewState(zoom, center);
#ifdef CANVAS_HAVE_RAYLIB
    if (m_gpu)
        m_gpu->view()->setViewState(zoom, center);
#endif
}

void CanvasContainer::viewState(qreal *zoom, QPointF *center) const
{
    CanvasView *v = currentView();
    if (zoom)
        *zoom = v ? v->zoom() : 1.0;
    if (center)
        *center = v ? v->viewCenter() : QPointF();
}
