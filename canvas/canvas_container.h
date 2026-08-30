#pragma once

#include <QWidget>
#include <memory>

#include "canvas/canvas_types.h"

class CanvasDocument;
class CanvasView;
class CpuCanvasWidget;
class QStackedLayout;

#ifdef CANVAS_HAVE_RAYLIB
class GpuCanvasWidget;
#endif

// 画布容器：CPU / GPU 视口的运行时切换（QStackedLayout 交换）
// 两个视口共享同一个 CanvasDocument，切换时同步视图状态与当前工具
class CanvasContainer : public QWidget
{
    Q_OBJECT
public:
    enum class Backend
    {
        Cpu,
        Gpu
    };

    explicit CanvasContainer(CanvasDocument *doc, QWidget *parent = nullptr);
    ~CanvasContainer() override;

    void setBackend(Backend backend);
    Backend backend() const { return m_backend; }
    bool gpuAvailable() const;

    // 当前可见视口的视图控制器
    CanvasView *view() const;

    // 工具（同步到两个视口）
    void setTool(ToolType type);
    ToolType toolType() const;

    // 视图状态在切换后端时保持
    void setViewState(qreal zoom, const QPointF &center);
    void viewState(qreal *zoom, QPointF *center) const;

signals:
    void backendChanged(Backend backend);
    void toolChanged(ToolType type);
    // 当前视口鼠标场景坐标（转发自 CPU/GPU 视口，供状态栏显示）
    void mouseScenePosChanged(const QPointF &scenePos);
    void mouseLeftCanvas();

private:
    CanvasView *currentView() const;

    CanvasDocument *m_doc;
    CpuCanvasWidget *m_cpu = nullptr;
#ifdef CANVAS_HAVE_RAYLIB
    GpuCanvasWidget *m_gpu = nullptr;
#endif
    QStackedLayout *m_stack = nullptr;
    Backend m_backend = Backend::Cpu;
    ToolType m_toolType = ToolType::Select;
};
