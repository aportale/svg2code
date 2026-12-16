#pragma once

#include "codewriter.h"

#include <QSet>

#include <functional>

// Generates a C++ header and source file. The header declares functions that enumerate the
// elements, query their sizes and paint them by id, in their own colors or tinted like masks. The
// source file implements them, with the drawing code of each element. The code draws an element
// relative to its top left corner.
class QPainterWriter : public CodeWriter
{
public:
    explicit QPainterWriter(const QString &prefix, QObject *parent = nullptr);

    QString header() const;
    // headerFileName is the name by which the source file includes the header
    QString source(const QString &headerFileName) const;

protected:
    void onNewElement(const Element &element) override;
    void onDrawPath(const QPainterPath &path) override;
    void onDrawRect(const QRectF &rect) override;
    void onDrawEllipse(const QRectF &rect) override;

private:
    void addDrawingStatements(const std::function<QString(const QTransform &transform)> &shape);
    void addStatement(const QString &statement);
    QString initialization(const QString &type, const QString &variable,
                           const QString &arguments);
    void addPathStatements(const QPainterPath &path, bool filled);
    void addPenStatements(const QPen &pen);

    QSet<QString> m_variables; // Declared in the drawing code of the current element
};
