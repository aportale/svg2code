#pragma once

#include "codewriter.h"

#include <functional>

class HTML5CanvasWriter : public CodeWriter
{
public:
    explicit HTML5CanvasWriter(const QString &prefix, QObject *parent = nullptr);

    QString code() const;

protected:
    void onNewElement(const Element &element) override;
    void onDrawPath(const QPainterPath &path) override;
    void onDrawRect(const QRectF &rect) override;
    void onDrawEllipse(const QRectF &rect) override;

private:
    void addDrawingStatements(const std::function<void()> &addShape);
    void addStatement(const QString &statement);
};
