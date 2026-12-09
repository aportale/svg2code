#pragma once

#include "codewriter.h"

class HTML5CanvasWriter : public CodeWriter
{
public:
    explicit HTML5CanvasWriter(const QString &prefix, QObject *parent = nullptr);

    QString code() const override;

protected:
    void onNewElement(const Element &element) override;
    void onDrawPath(const QPainterPath &path) override;
};
