#pragma once

// 必须在任何 Qt 头之前包含（qtraylib 要求；Windows 上尤其重要）
#include "qraylibrenderer.h"

#include <QOpenGLWidget>
#include <QTimer>
#include <memory>

class CanvasDocument;
class CanvasView;
class RaylibBackend;

// GPU 渲染视口：QOpenGLWidget + QRaylibRenderer（raylib/rlgl 后端）
class GpuCanvasWidget : public QOpenGLWidget
{
    Q_OBJECT
public:
    explicit GpuCanvasWidget(CanvasDocument *doc, QWidget *parent = nullptr);
    ~GpuCanvasWidget() override;

    CanvasView *view() const { return m_view.get(); }

signals:
    // 鼠标在画布上移动时，发出其场景坐标（供状态栏显示）
    void mouseScenePosChanged(const QPointF &scenePos);
    void mouseLeftCanvas();

protected:
    void initializeGL() override;
    void resizeGL(int w, int h) override;
    void paintGL() override;

    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void mouseDoubleClickEvent(QMouseEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void keyReleaseEvent(QKeyEvent *event) override;
    void leaveEvent(QEvent *event) override;

private:
    // 交互期间启用 vsync 对齐的连续渲染；松开/停止操作后由 idle 定时器自动退回按需渲染
    void startInteractiveRendering();

    std::unique_ptr<CanvasView> m_view;
    QRaylibRenderer m_renderer;
    std::unique_ptr<RaylibBackend> m_backend;
    QTimer m_idleTimer;   // 单发定时器：最后一次交互后 400ms 停止连续渲染
};
