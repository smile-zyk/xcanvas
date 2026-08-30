#pragma once

#include <QCursor>
#include <QList>
#include <QPair>
#include <QPointF>
#include <QRectF>

#include "canvas/canvas_item.h" // ShapeType
#include "canvas/canvas_types.h"

class CanvasDocument;
class CanvasView;
class CanvasItem;
class QKeyEvent;
class QMouseEvent;
class QWheelEvent;

// 工具抽象基类：所有交互工具都继承它，可自定义扩展
// 基类默认处理 Ctrl+Z / Ctrl+Shift+Z（撤销/重做）与 Esc（切回选择工具）
class Tool
{
public:
    Tool(CanvasDocument *doc, CanvasView *view);
    virtual ~Tool() = default;

    virtual void mousePressEvent(QMouseEvent *event) = 0;
    virtual void mouseMoveEvent(QMouseEvent *event);
    virtual void mouseReleaseEvent(QMouseEvent *event);
    virtual void mouseDoubleClickEvent(QMouseEvent *event);
    virtual void keyPressEvent(QKeyEvent *event);
    virtual void keyReleaseEvent(QKeyEvent *event);

    virtual QCursor cursor() const;
    virtual QString name() const = 0;

protected:
    CanvasDocument *m_doc;
    CanvasView *m_view;
};

// 选择工具：点选 / Ctrl+点击多选、拖动移动、框选、Delete 删除、方向键微调
class SelectTool : public Tool
{
public:
    SelectTool(CanvasDocument *doc, CanvasView *view);

    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;

    QCursor cursor() const override { return Qt::ArrowCursor; }
    QString name() const override { return QStringLiteral("选择"); }

private:
    bool m_pressed = false;
    bool m_moved = false;
    bool m_rubberBandActive = false;
    bool m_ctrlAppend = false;
    QPointF m_pressScenePos;
    QPointF m_lastScenePos;
    QPointF m_rubberOrigin;
    QList<QPair<CanvasItem *, QRectF>> m_dragStart; // item + 拖动前几何
};

// 绘制形状工具：按下起点 → 拖动预览 → 释放提交到撤销栈
class DrawShapeTool : public Tool
{
public:
    DrawShapeTool(ShapeType type, CanvasDocument *doc, CanvasView *view);
    ~DrawShapeTool() override;

    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;

    QCursor cursor() const override { return Qt::CrossCursor; }
    QString name() const override;

private:
    ShapeType m_type;
    ShapeItem *m_preview = nullptr; // 绘制中的预览对象
    QPointF m_origin;
    bool m_drawing = false;
};
