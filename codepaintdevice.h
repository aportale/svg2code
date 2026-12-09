#pragma once

#include <QBrush>
#include <QList>
#include <QObject>
#include <QPaintDevice>
#include <QPaintEngine>
#include <QPen>
#include <QRectF>
#include <QString>
#include <QTransform>

class MyPaintEngine;

struct Element
{
    QString id;
    QRectF rect;
    QString code; // Convenience for CodePaintDevice subclasses
};

class CodePaintDevice : public QObject, public QPaintDevice
{
    Q_OBJECT

public:
    CodePaintDevice(const QString &prefix, QObject *parent, QPaintEngine::PaintEngineFeatures features);

    void addElement(const Element &element);
    virtual QString code() const = 0;

protected:
    QPaintEngine *paintEngine() const override;
    int metric(PaintDeviceMetric m) const override;

    virtual void onNewElement(const Element &element) = 0;
    virtual void onDrawPath(const QPainterPath &path) = 0;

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

    MyPaintEngine *m_paintEngine = nullptr;
};

class CodePaintDeviceQPainter : public CodePaintDevice
{
public:
    QString code() const override;

protected:
    void onNewElement(const Element &element) override;
    void onDrawPath(const QPainterPath &path) override;
};

class CodePaintDeviceHTML5Canvas : public CodePaintDevice
{
public:
    explicit CodePaintDeviceHTML5Canvas(const QString &prefix, QObject *parent = nullptr);

    QString code() const override;

protected:
    void onNewElement(const Element &element) override;
    void onDrawPath(const QPainterPath &path) override;
};
