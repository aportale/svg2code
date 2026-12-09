#include "codepaintdeviceqpainter.h"

CodePaintDeviceQPainter::CodePaintDeviceQPainter(const QString &prefix, QObject *parent)
    : CodePaintDevice(prefix, parent, QPaintEngine::PainterPaths | QPaintEngine::PrimitiveTransform
                                      | QPaintEngine::ConstantOpacity | QPaintEngine::BrushStroke)
{
}

QString CodePaintDeviceQPainter::code() const
{
    return {};
}

void CodePaintDeviceQPainter::onNewElement(const Element &)
{
}

void CodePaintDeviceQPainter::onDrawPath(const QPainterPath &)
{
}
