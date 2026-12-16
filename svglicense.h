#pragma once

#include <QStringList>

QT_BEGIN_NAMESPACE
class QIODevice;
QT_END_NAMESPACE

// Returns the lines of the comments before the root element of an SVG document that start with
// "Copyright" or "SPDX-", like "SPDX-License-Identifier: MIT". The generated code starts with
// them, because it carries the license of the drawing.
QStringList licenseLines(QIODevice *svg);
