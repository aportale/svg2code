#pragma once

#include "codepaintdevice.h"

class CodePaintDeviceHTML5Canvas : public CodePaintDevice
{
public:
    explicit CodePaintDeviceHTML5Canvas(const QString &prefix, QObject *parent = nullptr);

    QString code() const override;

protected:
    void onNewElement(const Element &element) override;
    void onDrawPath(const QPainterPath &path) override;
};
