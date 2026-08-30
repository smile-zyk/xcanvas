#pragma once

#include <QPainter>
#include <QString>
#include <QVarLengthArray>

#include "render/render_backend.h"

class QWidget;

// CPU 渲染后端：使用 QPainter 光栅化绘制（场景坐标 → 屏幕坐标）
class QPainterBackend : public RenderBackend
{
public:
    explicit QPainterBackend(QPainter *painter);

    void beginFrame(const ViewTransform &view) override;
    void endFrame() override;

    void drawBackground(const QRectF &visibleSceneRect) override;
    void drawGrid(const QRectF &visibleSceneRect) override;

    void drawRect(const QRectF &rect, const RenderStyle &style) override;
    void drawEllipse(const QRectF &rect, const RenderStyle &style) override;
    void drawLine(const QPointF &p1, const QPointF &p2, const RenderStyle &style) override;
    void drawPolygon(const QPolygonF &points, const RenderStyle &style) override;
    void drawPolyline(const QPolygonF &points, const RenderStyle &style) override;

    void drawRubberBand(const QRectF &sceneRect) override;
    void drawSelectionOutline(const QRectF &sceneRect) override;
    void drawScaleBar(const QPointF &vpPos, qreal pixelLength,
                      qreal sceneLength) override;

private:
    void applyStyle(const RenderStyle &style);
    void drawSelectedOutline(const QRectF &rect);
    QString formatSceneLength(qreal len) const;

    QPainter *m_painter = nullptr;
    ViewTransform m_view;
};
