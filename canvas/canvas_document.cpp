#include "canvas/canvas_document.h"

#include "canvas/canvas_item.h"

CanvasDocument::CanvasDocument(QObject *parent)
    : QObject(parent)
{
    m_undoStack.setUndoLimit(200);
}

void CanvasDocument::addItem(CanvasItem *item)
{
    if (!item || m_items.contains(item))
        return;
    m_items.append(item); // 最上层
    emit documentChanged();
}

void CanvasDocument::removeItem(CanvasItem *item)
{
    if (!item)
        return;
    m_items.removeAll(item);
    item->setSelected(false);
    emit documentChanged();
}

void CanvasDocument::clearItems()
{
    if (m_items.isEmpty())
        return;
    m_items.clear();
    emit documentChanged();
}

CanvasItem *CanvasDocument::itemAt(const QPointF &scenePos) const
{
    // 从上往下（后添加的在上面）
    for (auto it = m_items.crbegin(); it != m_items.crend(); ++it)
    {
        CanvasItem *item = *it;
        if (item->boundingRect().contains(scenePos))
            return item;
    }
    return nullptr;
}

QList<CanvasItem *> CanvasDocument::itemsInRect(const QRectF &sceneRect) const
{
    QList<CanvasItem *> result;
    const QRectF norm = sceneRect.normalized();
    for (CanvasItem *item : m_items)
    {
        if (item->boundingRect().intersects(norm))
            result.append(item);
    }
    return result;
}

QList<CanvasItem *> CanvasDocument::selectedItems() const
{
    QList<CanvasItem *> result;
    for (CanvasItem *item : m_items)
    {
        if (item->isSelected())
            result.append(item);
    }
    return result;
}

void CanvasDocument::clearSelection()
{
    bool changed = false;
    for (CanvasItem *item : m_items)
    {
        if (item->isSelected())
        {
            item->setSelected(false);
            changed = true;
        }
    }
    if (changed)
        emit documentChanged();
}

void CanvasDocument::selectItem(CanvasItem *item, bool select)
{
    if (item && item->isSelected() != select)
    {
        item->setSelected(select);
        emit documentChanged();
    }
}

void CanvasDocument::selectItems(const QList<CanvasItem *> &items)
{
    for (CanvasItem *item : items)
        item->setSelected(true);
    if (!items.isEmpty())
        emit documentChanged();
}

void CanvasDocument::toggleItem(CanvasItem *item)
{
    if (item)
    {
        item->setSelected(!item->isSelected());
        emit documentChanged();
    }
}

void CanvasDocument::setRubberBand(const QRectF &rect)
{
    m_rubberBand = rect.normalized();
    requestRender();
}

void CanvasDocument::clearRubberBand()
{
    if (!m_rubberBand.isNull())
    {
        m_rubberBand = QRectF();
        requestRender();
    }
}

void CanvasDocument::requestRender()
{
    emit documentChanged();
}
