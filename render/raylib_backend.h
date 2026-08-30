#pragma once

#include <QString>

#include "render/render_backend.h"

#include "qraylibrenderer.h" // QRaylibRenderer（qtraylib 封装 raylib/rlgl）

// GPU 渲染后端：raylib（通过 qtraylib 嵌入 QOpenGLWidget）
// 图元参数为场景坐标，beginFrame 建立 Camera2D（与 CPU 后端的 zoom/center 一致）
class RaylibBackend : public RenderBackend
{
public:
    explicit RaylibBackend(QRaylibRenderer *renderer);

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
    void drawPolygonOutline(const QPolygonF &points, const RenderStyle &style);
    QString formatSceneLength(qreal len) const;

    QRaylibRenderer *m_renderer;
    ViewTransform m_view;
};
