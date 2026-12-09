#include "codepaintdevice.h"

#include <QPainterPath>

#include <utility>

class MyPaintEngine : public QObject, public QPaintEngine
{
    Q_OBJECT

public:
    MyPaintEngine(QObject *parent, PaintEngineFeatures features)
        : QObject(parent)
        , QPaintEngine(features)
    {}

    bool begin(QPaintDevice *) override { return true; }
    bool end() override { return true; }
    void updateState(const QPaintEngineState &state) override { emit stateUpdated(state); }
    void drawPath(const QPainterPath &path) override { emit pathDrawn(path); }
    void drawPolygon(const QPointF *points, int pointCount, PolygonDrawMode mode) override;
    void drawPixmap(const QRectF &, const QPixmap &, const QRectF &) override {}
    Type type() const override { return QPaintEngine::User; }

signals:
    void stateUpdated(const QPaintEngineState &state);
    void pathDrawn(const QPainterPath &path);
    void polylineDrawn(const QPainterPath &path);
};

// Also used by the default implementation of the QPoint overload and of drawLines()
void MyPaintEngine::drawPolygon(const QPointF *points, int pointCount, PolygonDrawMode mode)
{
    if (pointCount < 1)
        return;
    QPainterPath path(points[0]);
    for (int i = 1; i < pointCount; ++i)
        path.lineTo(points[i]);
    if (mode == PolylineMode) {
        emit polylineDrawn(path);
    } else {
        path.closeSubpath();
        path.setFillRule(mode == WindingMode ? Qt::WindingFill : Qt::OddEvenFill);
        emit pathDrawn(path);
    }
}

CodePaintDevice::CodePaintDevice(const QString &prefix, QObject *parent, QPaintEngine::PaintEngineFeatures features)
    : QObject(parent)
    , m_prefix(prefix)
    , m_paintEngine(new MyPaintEngine(this, features))
{
    connect(m_paintEngine, &MyPaintEngine::stateUpdated, this, &CodePaintDevice::updateState);
    connect(m_paintEngine, &MyPaintEngine::pathDrawn, this, &CodePaintDevice::onDrawPath);
    connect(m_paintEngine, &MyPaintEngine::polylineDrawn, this, &CodePaintDevice::drawPolyline);
}

void CodePaintDevice::addElement(const Element &element)
{
    m_pen.setStyle(Qt::NoPen);
    m_brush.setStyle(Qt::NoBrush);
    m_activePen.setStyle(Qt::NoPen);
    m_activeBrush.setStyle(Qt::NoBrush);
    m_opacity = -1;
    m_activeOpacity = -1;
    m_elements.append(element);
}

QPaintEngine *CodePaintDevice::paintEngine() const
{
    return m_paintEngine;
}

int CodePaintDevice::metric(PaintDeviceMetric m) const
{
    switch (m) {
    case PdmDevicePixelRatio:
    case PdmDevicePixelRatioScaled:
        return QPaintDevice::metric(m); // Device pixel ratio of 1
    default:
        return 100;
    }
}

void CodePaintDevice::updateState(const QPaintEngineState &state)
{
    m_pen = state.pen();
    // Qt 6's QtSvg disables strokes via a pen with Qt::NoBrush instead of Qt::NoPen
    if (m_pen.brush().style() == Qt::NoBrush)
        m_pen.setStyle(Qt::NoPen);
    m_brush = state.brush();
    m_opacity = state.opacity();
    m_activeTransform = state.transform();
}

void CodePaintDevice::drawPolyline(const QPainterPath &path)
{
    // Polylines are stroked, never filled
    const QBrush brush = std::exchange(m_brush, QBrush(Qt::NoBrush));
    onDrawPath(path);
    m_brush = brush;
}

#include "codepaintdevice.moc"
