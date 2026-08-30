#include "render/raylib_backend.h"

#include <rlgl.h>
#include <raymath.h>

#include <algorithm>
#include <cmath>

namespace
{
inline ::Color toRaylib(const QColor &c)
{
    return ::Color{ static_cast<unsigned char>(c.red()),
                    static_cast<unsigned char>(c.green()),
                    static_cast<unsigned char>(c.blue()),
                    static_cast<unsigned char>(c.alpha()) };
}

inline ::Vector2 toRaylib(const QPointF &p)
{
    return ::Vector2{ static_cast<float>(p.x()), static_cast<float>(p.y()) };
}

inline ::Rectangle toRaylib(const QRectF &r)
{
    return ::Rectangle{ static_cast<float>(r.x()), static_cast<float>(r.y()),
                        static_cast<float>(r.width()), static_cast<float>(r.height()) };
}
} // namespace

RaylibBackend::RaylibBackend(QRaylibRenderer *renderer)
    : m_renderer(renderer)
{
}

void RaylibBackend::beginFrame(const ViewTransform &view)
{
    m_view = view;

    // Camera2D：与 CPU 后端的 mapToScene 公式一致
    // screen = offset + (world - target) * zoom
    // 其中 offset = 视口中心，target = view.center
    Camera2D cam{};
    cam.offset = ::Vector2{ static_cast<float>(view.viewportSize.width() / 2.0),
                            static_cast<float>(view.viewportSize.height() / 2.0) };
    cam.target = toRaylib(view.center);
    cam.zoom = static_cast<float>(view.zoom);
    cam.rotation = 0.0f;
    m_renderer->beginMode2D(cam);
}

void RaylibBackend::endFrame()
{
    m_renderer->endMode2D();
}

void RaylibBackend::drawBackground(const QRectF &visibleSceneRect)
{
    ::DrawRectangle(static_cast<int>(visibleSceneRect.left()),
                    static_cast<int>(visibleSceneRect.top()),
                    static_cast<int>(visibleSceneRect.width()) + 1,
                    static_cast<int>(visibleSceneRect.height()) + 1,
                    toRaylib(QColor(247, 247, 249)));
}

void RaylibBackend::drawGrid(const QRectF &rect)
{
    // 与 CPU 后端相同的 LOD 网格算法（grid.frag 移植）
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

    // raylib 世界单位线宽：固定像素需除以 zoom
    const float lineWidth = static_cast<float>(1.0 / m_view.zoom);

    const qreal left = rect.left(), top = rect.top();
    const qreal right = rect.right(), bottom = rect.bottom();

    auto drawGridLines = [&](qreal step, const QColor &color, qreal alpha, float width)
    {
        if (step <= 0.0 || alpha <= 0.004)
            return;
        const int ix0 = int(std::floor(left / step));
        const int ix1 = int(std::floor(right / step));
        const int iy0 = int(std::floor(top / step));
        const int iy1 = int(std::floor(bottom / step));
        if (ix1 < ix0 || iy1 < iy0)
            return;

        QColor c = color;
        c.setAlphaF(alpha);
        const ::Color rc = toRaylib(c);

        for (int i = ix0; i <= ix1; ++i)
            ::DrawLineEx(::Vector2{ static_cast<float>(i * step), static_cast<float>(top) },
                         ::Vector2{ static_cast<float>(i * step), static_cast<float>(bottom) },
                         width, rc);
        for (int j = iy0; j <= iy1; ++j)
            ::DrawLineEx(::Vector2{ static_cast<float>(left), static_cast<float>(j * step) },
                         ::Vector2{ static_cast<float>(right), static_cast<float>(j * step) },
                         width, rc);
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

void RaylibBackend::drawRect(const QRectF &rect, const RenderStyle &style)
{
    if (style.brushColor.alpha() > 0)
        ::DrawRectangleRec(toRaylib(rect), toRaylib(style.brushColor));
    if (style.penColor.alpha() > 0)
        ::DrawRectangleLinesEx(toRaylib(rect), static_cast<float>(style.penWidth),
                               toRaylib(style.penColor));
    if (style.selected)
        drawSelectionOutline(rect);
}

void RaylibBackend::drawEllipse(const QRectF &rect, const RenderStyle &style)
{
    const ::Vector2 center{ static_cast<float>(rect.center().x()),
                            static_cast<float>(rect.center().y()) };
    const float rx = static_cast<float>(rect.width() / 2.0);
    const float ry = static_cast<float>(rect.height() / 2.0);

    if (style.brushColor.alpha() > 0)
        ::DrawEllipse(static_cast<int>(rect.center().x()),
                      static_cast<int>(rect.center().y()),
                      rx, ry, toRaylib(style.brushColor));
    if (style.penColor.alpha() > 0)
        ::DrawEllipseLines(static_cast<int>(rect.center().x()),
                           static_cast<int>(rect.center().y()),
                           rx, ry, toRaylib(style.penColor));
    Q_UNUSED(center)
    if (style.selected)
        drawSelectionOutline(rect);
}

void RaylibBackend::drawLine(const QPointF &p1, const QPointF &p2, const RenderStyle &style)
{
    if (style.penColor.alpha() > 0)
        ::DrawLineEx(toRaylib(p1), toRaylib(p2), static_cast<float>(style.penWidth),
                     toRaylib(style.penColor));
    if (style.selected)
        drawSelectionOutline(QRectF(p1, p2).normalized());
}

void RaylibBackend::drawPolygon(const QPolygonF &points, const RenderStyle &style)
{
    const int n = points.size();
    if (n < 3)
        return;

    // 填充：三角形扇（rlgl 直接提交顶点，遵循当前相机矩阵）
    if (style.brushColor.alpha() > 0)
    {
        const QColor c = style.brushColor;
        rlBegin(RL_TRIANGLES);
        rlColor4ub(static_cast<unsigned char>(c.red()),
                   static_cast<unsigned char>(c.green()),
                   static_cast<unsigned char>(c.blue()),
                   static_cast<unsigned char>(c.alpha()));
        for (int i = 1; i + 1 < n; ++i)
        {
            rlVertex2f(static_cast<float>(points[0].x()),
                       static_cast<float>(points[0].y()));
            rlVertex2f(static_cast<float>(points[i].x()),
                       static_cast<float>(points[i].y()));
            rlVertex2f(static_cast<float>(points[i + 1].x()),
                       static_cast<float>(points[i + 1].y()));
        }
        rlEnd();
    }

    // 描边：逐段 DrawLineEx
    if (style.penColor.alpha() > 0)
        drawPolygonOutline(points, style);

        
    if (style.selected)
        drawSelectionOutline(points.boundingRect());
}

void RaylibBackend::drawPolygonOutline(const QPolygonF &points, const RenderStyle &style)
{
    const ::Color c = toRaylib(style.penColor);
    const float w = static_cast<float>(style.penWidth);
    const int n = points.size();
    for (int i = 0; i < n; ++i)
    {
        const QPointF &a = points[i];
        const QPointF &b = points[(i + 1) % n];
        ::DrawLineEx(toRaylib(a), toRaylib(b), w, c);
    }
}

void RaylibBackend::drawPolyline(const QPolygonF &points, const RenderStyle &style)
{
    const ::Color c = toRaylib(style.penColor);
    const float w = static_cast<float>(style.penWidth);
    for (int i = 0; i + 1 < points.size(); ++i)
        ::DrawLineEx(toRaylib(points[i]), toRaylib(points[i + 1]), w, c);
    if (style.selected)
        drawSelectionOutline(points.boundingRect());
}

void RaylibBackend::drawRubberBand(const QRectF &sceneRect)
{
    // 固定像素线宽：世界单位 = 1/zoom
    ::DrawRectangleLinesEx(toRaylib(sceneRect),
                           static_cast<float>(1.0 / m_view.zoom),
                           toRaylib(QColor(0, 120, 215)));
}

void RaylibBackend::drawSelectionOutline(const QRectF &rect)
{
    ::DrawRectangleLinesEx(toRaylib(rect),
                           static_cast<float>(1.0 / m_view.zoom),
                           toRaylib(QColor(0, 120, 215)));
}

void RaylibBackend::drawScaleBar(const QPointF &vpPos, qreal pixelLength,
                                 qreal sceneLength)
{
    const float zoom = static_cast<float>(m_view.zoom);
    const ::Vector2 offset{ static_cast<float>(m_view.viewportSize.width() / 2.0),
                            static_cast<float>(m_view.viewportSize.height() / 2.0) };

    // 视口坐标 → 场景坐标（与 Camera2D 的逆变换一致）
    auto vp2scene = [&](const QPointF &p) {
        return ::Vector2{ static_cast<float>(m_view.center.x() + (p.x() - offset.x) / zoom),
                          static_cast<float>(m_view.center.y() + (p.y() - offset.y) / zoom) };
    };

    const ::Vector2 end = vp2scene(vpPos);
    const ::Vector2 start = vp2scene(QPointF(vpPos.x() - pixelLength, vpPos.y()));
    const ::Color color = toRaylib(QColor(90, 90, 95));
    const float w = 2.0f / zoom; // 固定 2px
    const float tick = 7.0f / zoom;

    ::DrawLineEx(start, end, w, color);
    ::DrawLineEx(start, ::Vector2{ start.x, start.y - tick }, w, color);
    ::DrawLineEx(end, ::Vector2{ end.x, end.y - tick }, w, color);

    // 标签（数字）
    const QByteArray label = formatSceneLength(sceneLength).toUtf8();
    ::DrawTextEx(::GetFontDefault(), label.constData(),
                 ::Vector2{ start.x, start.y - 26.0f / zoom },
                 13.0f / zoom, 1.0f, color);
}

QString RaylibBackend::formatSceneLength(qreal len) const
{
    if (std::abs(len - std::round(len)) < 1e-9)
        return QString::number(std::llround(len));
    return QString::number(len, 'g', 4);
}
