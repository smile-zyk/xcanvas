#include "canvas_commands.h"

#include "canvas_item.h"
#include "canvas_document.h"

// ---------- AddItemCommand ----------

AddItemCommand::AddItemCommand(CanvasDocument *doc, CanvasItem *item,
                               QUndoCommand *parent)
    : QUndoCommand(QObject::tr("添加形状"), parent)
    , m_doc(doc)
    , m_item(item)
{
}

void AddItemCommand::undo()
{
    m_doc->removeItem(m_item);
}

void AddItemCommand::redo()
{
    m_doc->addItem(m_item);
    m_item->setSelected(true);
    m_doc->requestRender();
}

// ---------- RemoveItemCommand ----------

RemoveItemCommand::RemoveItemCommand(CanvasDocument *doc, CanvasItem *item,
                                     QUndoCommand *parent)
    : QUndoCommand(QObject::tr("删除形状"), parent)
    , m_doc(doc)
    , m_item(item)
{
    // 构造时立即生效
    m_doc->removeItem(m_item);
    m_doc->requestRender();
}

void RemoveItemCommand::undo()
{
    m_doc->addItem(m_item);
    m_item->setSelected(true);
    m_doc->requestRender();
}

void RemoveItemCommand::redo()
{
    m_doc->removeItem(m_item);
    m_doc->requestRender();
}

// ---------- MoveItemCommand ----------

MoveItemCommand::MoveItemCommand(const QList<ItemPos> &items, const QPointF &delta,
                                 QUndoCommand *parent)
    : QUndoCommand(QObject::tr("移动形状"), parent)
    , m_items(items)
    , m_delta(delta)
{
}

void MoveItemCommand::undo()
{
    for (const ItemPos &p : m_items)
        p.first->setGeometryRect(p.second);
}

void MoveItemCommand::redo()
{
    for (const ItemPos &p : m_items)
        p.first->setGeometryRect(p.second.translated(m_delta));
}
