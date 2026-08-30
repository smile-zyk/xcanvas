#pragma once

#include <QWidget>
#include <memory>

class CanvasDocument;
class CanvasView;

// CPU 渲染视口：普通 QWidget，paintEvent 中用 QPainter 光栅化绘制
class CpuCanvasWidget : public QWidget
{
    Q_OBJECT
public:
    explicit CpuCanvasWidget(CanvasDocument *doc, QWidget *parent = nullptr);
    ~CpuCanvasWidget() override;

    CanvasView *view() const { return m_view.get(); }

signals:
    // 鼠标在画布上移动时，发出其场景坐标（供状态栏显示）
    void mouseScenePosChanged(const QPointF &scenePos);
    void mouseLeftCanvas();

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void mouseDoubleClickEvent(QMouseEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void keyReleaseEvent(QKeyEvent *event) override;
    void leaveEvent(QEvent *event) override;

private:
    std::unique_ptr<CanvasView> m_view;
};
