#pragma once

#include <QBrush>
#include <QList>
#include <QObject>
#include <QPaintDevice>
#include <QPaintEngine>
#include <QPen>
#include <QRectF>
#include <QString>
#include <QStringList>
#include <QTransform>

class CodePaintEngine;

struct Element
{
    QString id;
    QRectF rect;
    QString code; // Convenience for CodeWriter subclasses
};

class CodeWriter : public QObject, public QPaintDevice
{
    Q_OBJECT

public:
    CodeWriter(const QString &prefix, QObject *parent, QPaintEngine::PaintEngineFeatures features);

    void addElement(const Element &element);
    // Says which elements use features that the generated code leaves out
    QStringList warnings() const;
    // Copyright and license lines, which the generated code starts with
    void setLicenseLines(const QStringList &lines);

protected:
    QPaintEngine *paintEngine() const override;
    int metric(PaintDeviceMetric m) const override;

    virtual void onNewElement(const Element &element) = 0;
    virtual void onDrawPath(const QPainterPath &path) = 0;
    // QtSvg draws rect elements as rectangles, and circle and ellipse elements as ellipses
    virtual void onDrawRect(const QRectF &rect) = 0;
    virtual void onDrawEllipse(const QRectF &rect) = 0;
    // Warns about the current element. The message follows its quoted id.
    void warn(const QString &message);
    // The license lines as line comments, followed by an empty line. Empty without license lines.
    QString licenseComment() const;

    QString m_prefix;
    QPen m_pen{Qt::NoPen};
    QBrush m_brush{Qt::NoBrush};
    QPen m_activePen{Qt::NoPen};
    QBrush m_activeBrush{Qt::NoBrush};
    qreal m_opacity = 1;
    qreal m_activeOpacity = 1;
    QTransform m_activeTransform;
    QList<Element> m_elements;

private:
    void updateState(const QPaintEngineState &state);
    void drawPolyline(const QPainterPath &path);

    CodePaintEngine *m_paintEngine = nullptr;
    QStringList m_warnings;
    QStringList m_licenseLines;
};
