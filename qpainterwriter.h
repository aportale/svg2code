#pragma once

#include "codewriter.h"

class QPainterWriter : public CodeWriter
{
public:
    explicit QPainterWriter(const QString &prefix, QObject *parent = nullptr);

    QString code() const override;

protected:
    void onNewElement(const Element &element) override;
    void onDrawPath(const QPainterPath &path) override;
};
