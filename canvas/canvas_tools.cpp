#include "canvas/canvas_tools.h"

#include <QKeyEvent>
#include <QMouseEvent>
#include <QObject>
#include <QPainterPath>
#include <QWheelEvent>

#include "canvas/canvas_commands.h"
#include "canvas/canvas_document.h"
#include "canvas/canvas_view.h"

// ---------- Tool 基类 ----------

Tool::Tool(CanvasDocument *doc, CanvasView *view)
    : m_doc(doc)
    , m_view(view)
{
}

void Tool::mouseMoveEvent(QMouseEvent *) {}
void Tool::mouseReleaseEvent(QMouseEvent *) {}
void Tool::mouseDoubleClickEvent(QMouseEvent *) {}

void Tool::keyPressEvent(QKeyEvent *event)
{
    // 所有工具通用的撤销/重做快捷键
    if (event->matches(QKeySequence::Undo))
    {
        m_doc->undoStack()->undo();
        return;
    }
    if (event->matches(QKeySequence::Redo))
    {
        m_doc->undoStack()->redo();
        return;
    }

    // Esc：切换回默认工具（选择）
    if (event->key() == Qt::Key_Escape)
    {
        m_view->setTool(ToolType::Select);
        return;
    }
}

void Tool::keyReleaseEvent(QKeyEvent *) {}

QCursor Tool::cursor() const
{
    return Qt::ArrowCursor;
}

// ---------- SelectTool ----------

SelectTool::SelectTool(CanvasDocument *doc, CanvasView *view)
    : Tool(doc, view)
{
}

void SelectTool::mousePressEvent(QMouseEvent *event)
{
    if (event->button() != Qt::LeftButton)
        return;

    m_pressScenePos = m_view->mapToScene(event->pos());
    m_lastScenePos = m_pressScenePos;
    m_moved = false;

    CanvasItem *hit = m_doc->itemAt(m_pressScenePos);
    if (!hit)
    {
        // 点击空白：开始框选（Ctrl 追加选择，否则清除选择）
        m_ctrlAppend = event->modifiers() & Qt::ControlModifier;
        if (!m_ctrlAppend)
            m_doc->clearSelection();
        m_rubberBandActive = true;
        m_rubberOrigin = m_pressScenePos;
        m_doc->setRubberBand(QRectF(m_pressScenePos, m_pressScenePos));
        m_pressed = true;
        return;
    }

    if (!hit->isSelected())
    {
        // 点击未选中对象：Ctrl 追加选择，否则单选
        if (!(event->modifiers() & Qt::ControlModifier))
            m_doc->clearSelection();
        m_doc->selectItem(hit, true);
    }
    else if (event->modifiers() & Qt::ControlModifier)
    {
        // Ctrl 点击已选中对象：取消选择
        m_doc->selectItem(hit, false);
    }

    // 记录所有选中对象的初始几何，用于整体移动
    m_dragStart.clear();
    const auto selected = m_doc->selectedItems();
    for (CanvasItem *it : selected)
        m_dragStart.append({it, it->geometryRect()});
    m_pressed = true;
}

void SelectTool::mouseMoveEvent(QMouseEvent *event)
{
    if (!m_pressed)
        return;

    const QPointF scenePos = m_view->mapToScene(event->pos());

    // 框选模式：实时更新橡皮筋与选择区域
    if (m_rubberBandActive)
    {
        const QRectF rect(m_rubberOrigin, scenePos);
        m_doc->setRubberBand(rect);

        QList<CanvasItem *> hit = m_doc->itemsInRect(rect);
        if (m_ctrlAppend)
        {
            // Ctrl 追加：并集
            const auto prev = m_doc->selectedItems();
            m_doc->selectItems(hit);
            for (CanvasItem *it : prev)
                it->setSelected(true);
            m_doc->requestRender();
        }
        else
        {
            m_doc->clearSelection();
            m_doc->selectItems(hit);
        }
        return;
    }

    const QPointF delta = scenePos - m_lastScenePos;
    m_lastScenePos = scenePos;

    if (!delta.isNull())
    {
        m_moved = true;
        for (const auto &p : m_dragStart)
            p.first->moveBy(delta);
        m_doc->requestRender();
    }
}

void SelectTool::mouseReleaseEvent(QMouseEvent *event)
{
    if (!m_pressed || event->button() != Qt::LeftButton)
        return;
    m_pressed = false;

    // 结束框选，清理橡皮筋
    if (m_rubberBandActive)
    {
        m_rubberBandActive = false;
        m_doc->clearRubberBand();
        return;
    }

    if (m_moved && !m_dragStart.isEmpty())
    {
        const QPointF totalDelta = m_view->mapToScene(event->pos()) - m_pressScenePos;
        m_doc->undoStack()->push(new MoveItemCommand(m_dragStart, totalDelta));
        m_dragStart.clear();
    }
}

void SelectTool::keyPressEvent(QKeyEvent *event)
{
    Tool::keyPressEvent(event); // 撤销/重做 / Esc

    // 删除选中对象
    if (event->key() == Qt::Key_Delete || event->key() == Qt::Key_Backspace)
    {
        const auto selected = m_doc->selectedItems();
        if (selected.isEmpty())
            return;
        auto *cmd = new QUndoCommand(QObject::tr("删除形状"));
        for (CanvasItem *it : selected)
            new RemoveItemCommand(m_doc, it, cmd);
        m_doc->undoStack()->push(cmd);
        return;
    }

    // 方向键微调（Shift 加速）
    const qreal step = (event->modifiers() & Qt::ShiftModifier) ? 10.0 : 1.0;
    QPointF delta;
    switch (event->key())
    {
    case Qt::Key_Left:  delta = QPointF(-step, 0); break;
    case Qt::Key_Right: delta = QPointF(step, 0);  break;
    case Qt::Key_Up:    delta = QPointF(0, -step); break;
    case Qt::Key_Down:  delta = QPointF(0, step);  break;
    default: break;
    }
    if (delta.isNull())
        return;

    QList<QPair<CanvasItem *, QRectF>> items;
    const auto selected = m_doc->selectedItems();
    for (CanvasItem *it : selected)
        items.append({it, it->geometryRect()});
    if (items.isEmpty())
        return;
    for (const auto &p : items)
        p.first->moveBy(delta);
    m_doc->undoStack()->push(new MoveItemCommand(items, delta));
}

// ---------- DrawShapeTool ----------

DrawShapeTool::DrawShapeTool(ShapeType type, CanvasDocument *doc, CanvasView *view)
    : Tool(doc, view)
    , m_type(type)
{
}

DrawShapeTool::~DrawShapeTool()
{
    // 切换工具时清理未完成的预览对象
    if (m_preview)
    {
        m_doc->removeItem(m_preview);
        delete m_preview;
        m_preview = nullptr;
        m_doc->requestRender();
    }
}

QString DrawShapeTool::name() const
{
    switch (m_type)
    {
    case ShapeType::Rectangle: return QStringLiteral("矩形");
    case ShapeType::Ellipse:   return QStringLiteral("椭圆");
    case ShapeType::Line:      return QStringLiteral("直线");
    }
    return QStringLiteral("绘制");
}

void DrawShapeTool::mousePressEvent(QMouseEvent *event)
{
    if (event->button() != Qt::LeftButton || m_drawing)
        return;

    m_drawing = true;
    m_origin = m_view->mapToScene(event->pos());
    m_doc->clearSelection();

    // 创建预览对象并加入文档（实时渲染）
    m_preview = new ShapeItem(m_type, QRectF(m_origin, m_origin));
    m_preview->setSelected(true);
    m_doc->addItem(m_preview);
}

void DrawShapeTool::mouseMoveEvent(QMouseEvent *event)
{
    if (!m_drawing || !m_preview)
        return;
    const QPointF pos = m_view->mapToScene(event->pos());
    m_preview->setGeometry(QRectF(m_origin, pos).normalized());
    m_doc->requestRender();
}

void DrawShapeTool::mouseReleaseEvent(QMouseEvent *event)
{
    if (!m_drawing || event->button() != Qt::LeftButton)
        return;
    m_drawing = false;

    ShapeItem *item = m_preview;
    m_preview = nullptr;

    // 过小的形状视为误操作，直接丢弃
    if (item->geometry().width() < 2.0 && item->geometry().height() < 2.0)
    {
        m_doc->removeItem(item);
        delete item;
        m_doc->requestRender();
        return;
    }

    // 提交到撤销栈（redo() 时 addItem 已存在则为 no-op，undo() 移除）
    m_doc->undoStack()->push(new AddItemCommand(m_doc, item));
}
