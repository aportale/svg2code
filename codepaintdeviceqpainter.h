#pragma once

#include "codepaintdevice.h"

class CodePaintDeviceQPainter : public CodePaintDevice
{
public:
    QString code() const override;

protected:
    void onNewElement(const Element &element) override;
    void onDrawPath(const QPainterPath &path) override;
};
