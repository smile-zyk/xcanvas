#include "canvas_item.h"

#include <cmath>

// ---------- ShapeItem ----------

ShapeItem::ShapeItem(ShapeType type, const QRectF &rect)
    : m_type(type)
    , m_rect(rect.normalized())
    , m_penColor(Qt::black)
    , m_penWidth(2.0)
    , m_brushColor(Qt::transparent)
{
}

QRectF ShapeItem::boundingRect() const
{
    const qreal pw = m_penWidth / 2.0 + 1.0;
    return m_rect.adjusted(-pw, -pw, pw, pw);
}

RenderStyle ShapeItem::style() const
{
    RenderStyle s;
    s.penColor = m_penColor;
    s.penWidth = m_penWidth;
    s.brushColor = m_brushColor;
    s.selected = isSelected();
    return s;
}

void ShapeItem::draw(RenderBackend &backend) const
{
    const RenderStyle s = style();
    switch (m_type)
    {
    case ShapeType::Rectangle:
        backend.drawRect(m_rect, s);
        break;
    case ShapeType::Ellipse:
        backend.drawEllipse(m_rect, s);
        break;
    case ShapeType::Line:
        backend.drawLine(m_rect.topLeft(), m_rect.bottomRight(), s);
        break;
    }
}

QString ShapeItem::typeName() const
{
    switch (m_type)
    {
    case ShapeType::Rectangle: return QStringLiteral("矩形");
    case ShapeType::Ellipse:   return QStringLiteral("椭圆");
    case ShapeType::Line:      return QStringLiteral("直线");
    }
    return QStringLiteral("形状");
}

void ShapeItem::setGeometry(const QRectF &rect)
{
    m_rect = rect.normalized();
}
