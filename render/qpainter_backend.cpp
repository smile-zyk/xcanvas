#include "render/qpainter_backend.h"

#include <QLineF>
#include <algorithm>
#include <cmath>

namespace
{
// 像素恒定的线宽（世界单位）：除以缩放系数，抵消世界变换
inline qreal pixelWidth(qreal scale, qreal pixels)
{
    return pixels / scale;
}
} // namespace

QPainterBackend::QPainterBackend(QPainter *painter)
    : m_painter(painter)
{
}

void QPainterBackend::beginFrame(const ViewTransform &view)
{
    m_view = view;
    m_painter->save();

    // 场景 → 屏幕：以视口中心为锚缩放，再平移使 center 落到视口中心
    const QPointF vpCenter(m_view.viewportSize.width() / 2.0,
                           m_view.viewportSize.height() / 2.0);
    m_painter->translate(vpCenter);
    m_painter->scale(m_view.zoom, m_view.zoom);
    m_painter->translate(-m_view.center);
}

void QPainterBackend::endFrame()
{
    m_painter->restore();
}

void QPainterBackend::applyStyle(const RenderStyle &style)
{
    // 线宽为【世界单位】（随缩放变化，与 raylib 后端语义一致）
    QPen pen(style.penColor);
    pen.setWidthF(std::max<qreal>(style.penWidth, 0.0));
    m_painter->setPen(pen);
    m_painter->setBrush(style.brushColor);
}

void QPainterBackend::drawBackground(const QRectF &visibleSceneRect)
{
    m_painter->fillRect(visibleSceneRect, QColor(247, 247, 249));
}

void QPainterBackend::drawGrid(const QRectF &rect)
{
    // 复刻 OpenGLTestFramework grid.frag 的 LOD 网格算法
    const qreal derivative = 1.0 / m_view.zoom;

    const qreal minCellSize = 0.1;
    const qreal minCellPixel = 5.0;
    const qreal lodRaw = std::log10((derivative * minCellPixel) / minCellSize) + 1.0;
    const qreal lod = std::max<qreal>(0.0, lodRaw);
    const qreal fade = lod - std::floor(lod);

    const qreal lod0 = minCellSize * std::pow(10.0, std::floor(lod));
    const qreal lod1 = lod0 * 10.0;
    const qreal lod2 = lod1 * 10.0;

    const QColor thinColor(190, 190, 195);
    const QColor thickColor(120, 120, 128);

    const qreal lineWidth = pixelWidth(m_view.zoom, 1.0);

    const qreal left = rect.left(), top = rect.top();
    const qreal right = rect.right(), bottom = rect.bottom();

    auto drawGridLines = [&](qreal step, const QColor &color, qreal alpha, qreal width)
    {
        if (step <= 0.0 || alpha <= 0.004)
            return;
        const int ix0 = int(std::floor(left / step));
        const int ix1 = int(std::floor(right / step));
        const int iy0 = int(std::floor(top / step));
        const int iy1 = int(std::floor(bottom / step));
        if (ix1 < ix0 || iy1 < iy0)
            return;

        QVarLengthArray<QLineF, 256> lines;
        lines.reserve((ix1 - ix0 + 1) + (iy1 - iy0 + 1));
        for (int i = ix0; i <= ix1; ++i)
            lines.append(QLineF(i * step, top, i * step, bottom));
        for (int j = iy0; j <= iy1; ++j)
            lines.append(QLineF(left, j * step, right, j * step));

        QColor c = color;
        c.setAlphaF(alpha);
        m_painter->setPen(QPen(c, width));
        m_painter->drawLines(lines.constData(), lines.size());
    };

    const qreal alpha0 = 0.10;
    const qreal alpha1 = 0.16;
    const qreal alpha2 = 0.26;

    QColor midColor;
    midColor.setRgbF(thickColor.redF() * (1.0 - fade) + thinColor.redF() * fade,
                     thickColor.greenF() * (1.0 - fade) + thinColor.greenF() * fade,
                     thickColor.blueF() * (1.0 - fade) + thinColor.blueF() * fade);

    drawGridLines(lod2, thickColor, alpha2, lineWidth);
    drawGridLines(lod1, midColor, alpha1, lineWidth);
    drawGridLines(lod0, thinColor, alpha0 * (1.0 - fade), lineWidth);
}

void QPainterBackend::drawRect(const QRectF &rect, const RenderStyle &style)
{
    applyStyle(style);
    m_painter->drawRect(rect);
    if (style.selected)
        drawSelectedOutline(rect);
}

void QPainterBackend::drawEllipse(const QRectF &rect, const RenderStyle &style)
{
    applyStyle(style);
    m_painter->drawEllipse(rect);
    if (style.selected)
        drawSelectedOutline(rect);
}

void QPainterBackend::drawLine(const QPointF &p1, const QPointF &p2, const RenderStyle &style)
{
    applyStyle(style);
    m_painter->drawLine(p1, p2);
    if (style.selected)
        drawSelectedOutline(QRectF(p1, p2).normalized());
}

void QPainterBackend::drawPolygon(const QPolygonF &points, const RenderStyle &style)
{
    applyStyle(style);
    m_painter->drawPolygon(points);
    if (style.selected)
        drawSelectedOutline(points.boundingRect());
}

void QPainterBackend::drawPolyline(const QPolygonF &points, const RenderStyle &style)
{
    applyStyle(style);
    m_painter->drawPolyline(points);
    if (style.selected)
        drawSelectedOutline(points.boundingRect());
}

void QPainterBackend::drawRubberBand(const QRectF &sceneRect)
{
    const qreal scale = m_view.zoom;
    m_painter->setPen(QPen(QColor(0, 120, 215), pixelWidth(scale, 1.0), Qt::DashLine));
    m_painter->setBrush(QColor(0, 120, 215, 36));
    m_painter->drawRect(sceneRect);
}

void QPainterBackend::drawSelectionOutline(const QRectF &rect)
{
    const qreal scale = m_view.zoom;
    m_painter->setPen(QPen(QColor(0, 120, 215), pixelWidth(scale, 1.0), Qt::DashLine));
    m_painter->setBrush(Qt::NoBrush);
    m_painter->drawRect(rect);
}

void QPainterBackend::drawSelectedOutline(const QRectF &rect)
{
    drawSelectionOutline(rect);
}

void QPainterBackend::drawScaleBar(const QPointF &vpPos, qreal pixelLength,
                                   qreal sceneLength)
{
    // 比例尺在【视口坐标】绘制：临时重置世界变换，保持固定像素
    m_painter->save();
    m_painter->resetTransform();

    const QPointF start(vpPos.x() - pixelLength, vpPos.y());
    const QColor color(90, 90, 95);

    // 主线段 + 两端刻度竖线
    QPen pen(color, 2);
    m_painter->setPen(pen);
    m_painter->drawLine(start, vpPos);
    m_painter->drawLine(start, start + QPointF(0, -7));
    m_painter->drawLine(vpPos, vpPos + QPointF(0, -7));

    // 标签（数字，场景长度）
    QFont font = m_painter->font();
    font.setPixelSize(12);
    m_painter->setFont(font);
    m_painter->setPen(color);
    m_painter->drawText(
        QRectF(start.x(), vpPos.y() - 26, pixelLength, 18),
        Qt::AlignHCenter | Qt::AlignBottom, formatSceneLength(sceneLength));

    m_painter->restore();
}

QString QPainterBackend::formatSceneLength(qreal len) const
{
    // 整数不带小数；小数保留到有意义位数
    if (std::abs(len - std::round(len)) < 1e-9)
        return QString::number(std::llround(len));
    return QString::number(len, 'g', 4);
}
