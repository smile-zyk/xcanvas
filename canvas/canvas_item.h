#pragma once

#include <QColor>
#include <QPointF>
#include <QRectF>
#include <QString>

#include "render/render_backend.h" // RenderStyle, RenderBackend

// 基础绘制对象类型
enum class ShapeType
{
    Rectangle,
    Ellipse,
    Line
};

// 绘制对象基类（文档模型元素，与渲染后端无关）
//  - boundingRect()：场景坐标下的包围盒（用于命中测试）
//  - draw(backend)：把自身绘制到指定渲染后端（CPU: QPainter / GPU: raylib）
//  - typeName()：对象类型名
// 自定义绘制对象：继承 CanvasItem，实现上述三个方法即可接入整套架构
class CanvasItem
{
public:
    explicit CanvasItem() = default;
    virtual ~CanvasItem() = default;

    virtual QRectF boundingRect() const = 0;
    virtual void draw(RenderBackend &backend) const = 0;
    virtual QString typeName() const = 0;

    // 几何访问（场景坐标，供移动/命中/序列化使用）
    virtual QRectF geometryRect() const = 0;
    virtual void setGeometryRect(const QRectF &rect) = 0;
    virtual void moveBy(const QPointF &delta)
    {
        setGeometryRect(geometryRect().translated(delta));
    }

    // 选择状态（由 CanvasDocument 管理）
    bool isSelected() const { return m_selected; }
    void setSelected(bool sel) { m_selected = sel; }

private:
    bool m_selected = false;
};

// 基础形状：矩形 / 椭圆 / 直线
class ShapeItem : public CanvasItem
{
public:
    ShapeItem(ShapeType type, const QRectF &rect);

    QRectF boundingRect() const override;
    void draw(RenderBackend &backend) const override;
    QString typeName() const override;

    ShapeType shapeType() const { return m_type; }
    QRectF geometry() const { return m_rect; }
    void setGeometry(const QRectF &rect);

    QRectF geometryRect() const override { return m_rect; }
    void setGeometryRect(const QRectF &rect) override { m_rect = rect.normalized(); }

private:
    RenderStyle style() const;

    ShapeType m_type;
    QRectF m_rect;
    QColor m_penColor;
    qreal m_penWidth;
    QColor m_brushColor;
};
