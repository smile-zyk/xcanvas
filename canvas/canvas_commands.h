#pragma once

#include <QList>
#include <QPair>
#include <QPointF>
#include <QRectF>
#include <QUndoCommand>

class CanvasItem;
class CanvasDocument;

// 添加绘制对象到文档
class AddItemCommand : public QUndoCommand
{
public:
    AddItemCommand(CanvasDocument *doc, CanvasItem *item,
                   QUndoCommand *parent = nullptr);

    void undo() override;
    void redo() override;

private:
    CanvasDocument *m_doc;
    CanvasItem *m_item;
};

// 从文档删除绘制对象
class RemoveItemCommand : public QUndoCommand
{
public:
    RemoveItemCommand(CanvasDocument *doc, CanvasItem *item,
                      QUndoCommand *parent = nullptr);

    void undo() override;
    void redo() override;

private:
    CanvasDocument *m_doc;
    CanvasItem *m_item;
};

// 移动绘制对象（支持多选整体移动，记录每个 item 移动前的几何与总位移）
class MoveItemCommand : public QUndoCommand
{
public:
    using ItemPos = QPair<CanvasItem *, QRectF>; // item + 移动前几何

    MoveItemCommand(const QList<ItemPos> &items, const QPointF &delta,
                    QUndoCommand *parent = nullptr);

    void undo() override;
    void redo() override;

private:
    QList<ItemPos> m_items;
    QPointF m_delta;
};
