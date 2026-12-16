#include "codewriter.h"

#include <QPainterPath>

#include <utility>

using namespace Qt::StringLiterals;

class CodePaintEngine : public QObject, public QPaintEngine
{
    Q_OBJECT

public:
    CodePaintEngine(QObject *parent, PaintEngineFeatures features)
        : QObject(parent)
        , QPaintEngine(features)
    {}

    bool begin(QPaintDevice *) override { return true; }
    bool end() override { return true; }
    void updateState(const QPaintEngineState &state) override { emit stateUpdated(state); }
    void drawPath(const QPainterPath &path) override { emit pathDrawn(path); }
    void drawPolygon(const QPointF *points, int pointCount, PolygonDrawMode mode) override;
    // Also used by the default implementations of the QRect overloads
    void drawRects(const QRectF *rects, int rectCount) override
    {
        for (int i = 0; i < rectCount; ++i)
            emit rectDrawn(rects[i]);
    }
    void drawEllipse(const QRectF &rect) override { emit ellipseDrawn(rect); }
    // Also used by the default implementation of drawImage()
    void drawPixmap(const QRectF &, const QPixmap &, const QRectF &) override
    {
        emit pixmapDrawn();
    }
    Type type() const override { return QPaintEngine::User; }

signals:
    void stateUpdated(const QPaintEngineState &state);
    void pathDrawn(const QPainterPath &path);
    void polylineDrawn(const QPainterPath &path);
    void rectDrawn(const QRectF &rect);
    void ellipseDrawn(const QRectF &rect);
    void pixmapDrawn();
};

// Also used by the default implementation of the QPoint overload and of drawLines()
void CodePaintEngine::drawPolygon(const QPointF *points, int pointCount, PolygonDrawMode mode)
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

CodeWriter::CodeWriter(const QString &prefix, QObject *parent,
                       QPaintEngine::PaintEngineFeatures features)
    : QObject(parent)
    , m_prefix(prefix)
    , m_paintEngine(new CodePaintEngine(this, features))
{
    connect(m_paintEngine, &CodePaintEngine::stateUpdated, this, &CodeWriter::updateState);
    connect(m_paintEngine, &CodePaintEngine::pathDrawn, this, &CodeWriter::onDrawPath);
    connect(m_paintEngine, &CodePaintEngine::polylineDrawn, this, &CodeWriter::drawPolyline);
    connect(m_paintEngine, &CodePaintEngine::rectDrawn, this, &CodeWriter::onDrawRect);
    connect(m_paintEngine, &CodePaintEngine::ellipseDrawn, this, &CodeWriter::onDrawEllipse);
    connect(m_paintEngine, &CodePaintEngine::pixmapDrawn, this, [this] {
        warn(u"draws an image, which the generated code leaves out. QtSvg draws images for example"
             " for group opacity, filters and masks"_s);
    });
}

void CodeWriter::addElement(const Element &element)
{
    m_pen.setStyle(Qt::NoPen);
    m_brush.setStyle(Qt::NoBrush);
    m_activePen.setStyle(Qt::NoPen);
    m_activeBrush.setStyle(Qt::NoBrush);
    m_opacity = -1;
    m_activeOpacity = -1;
    m_elements.append(element);
    onNewElement(element);
}

QStringList CodeWriter::warnings() const
{
    return m_warnings;
}

void CodeWriter::setLicenseLines(const QStringList &lines)
{
    m_licenseLines = lines;
}

QString CodeWriter::licenseComment() const
{
    QString comment;
    for (const QString &line : m_licenseLines)
        comment += "// "_L1 + line + u'\n';
    if (!comment.isEmpty())
        comment += u'\n';
    return comment;
}

void CodeWriter::warn(const QString &message)
{
    const QString warning = u"'%1' %2."_s.arg(m_elements.last().id, message);
    if (!m_warnings.contains(warning))
        m_warnings.append(warning);
}

QPaintEngine *CodeWriter::paintEngine() const
{
    return m_paintEngine;
}

int CodeWriter::metric(PaintDeviceMetric m) const
{
    switch (m) {
    case PdmDevicePixelRatio:
    case PdmDevicePixelRatioScaled:
        return QPaintDevice::metric(m); // Device pixel ratio of 1
    default:
        return 100;
    }
}

void CodeWriter::updateState(const QPaintEngineState &state)
{
    m_pen = state.pen();
    // Qt 6's QtSvg disables strokes via a pen with Qt::NoBrush instead of Qt::NoPen
    if (m_pen.brush().style() == Qt::NoBrush)
        m_pen.setStyle(Qt::NoPen);
    m_brush = state.brush();
    m_opacity = state.opacity();
    m_activeTransform = state.transform();
}

void CodeWriter::drawPolyline(const QPainterPath &path)
{
    // Polylines are stroked, never filled
    const QBrush brush = std::exchange(m_brush, QBrush(Qt::NoBrush));
    onDrawPath(path);
    m_brush = brush;
}

#include "codewriter.moc"
