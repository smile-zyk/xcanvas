#pragma once

#include <QList>
#include <QObject>
#include <QRectF>
#include <QUndoStack>

class CanvasItem;

// 画布文档：与渲染后端无关的模型层
//  - 管理绘制对象（z 序：列表顺序即绘制顺序，后添加的在上面）
//  - 管理选择集合
//  - 集成撤销/重做栈
//  - 提供命中测试（供工具系统使用）
//  - 保存橡皮筋状态（由渲染后端每帧读取绘制）
class CanvasDocument : public QObject
{
    Q_OBJECT
public:
    explicit CanvasDocument(QObject *parent = nullptr);

    QUndoStack *undoStack() { return &m_undoStack; }

    // ---- items ----
    void addItem(CanvasItem *item);       // 追加到最上层
    void removeItem(CanvasItem *item);
    void clearItems();
    const QList<CanvasItem *> &items() const { return m_items; } // back→front
    int itemCount() const { return m_items.size(); }

    // ---- hit test（场景坐标）----
    CanvasItem *itemAt(const QPointF &scenePos) const; // 最上层命中
    QList<CanvasItem *> itemsInRect(const QRectF &sceneRect) const;

    // ---- selection ----
    QList<CanvasItem *> selectedItems() const;
    void clearSelection();
    void selectItem(CanvasItem *item, bool select = true);
    void selectItems(const QList<CanvasItem *> &items);
    void toggleItem(CanvasItem *item);

    // ---- rubber band（框选橡皮筋，供渲染）----
    void setRubberBand(const QRectF &rect);
    void clearRubberBand();
    QRectF rubberBand() const { return m_rubberBand; }

    // 请求重绘（文档变化后由命令/工具调用，通知所有视口）
    void requestRender();

signals:
    void documentChanged();  // items / selection 变化

private:
    QUndoStack m_undoStack;
    QList<CanvasItem *> m_items; // back → front
    QRectF m_rubberBand;         // null 表示无
};
