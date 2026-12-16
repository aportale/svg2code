// Helpers for the tests that compare the drawing of a backend's output with QtSvg's rendering

#pragma once

#include <QDir>
#include <QImage>
#include <QPainter>
#include <QString>

#include <functional>

// Paints with antialiasing on a transparent image of size, in device independent pixels
inline QImage paint(QSize size, const std::function<void(QPainter *)> &draw,
                    qreal devicePixelRatio = 1)
{
    QImage image(size * devicePixelRatio, QImage::Format_ARGB32_Premultiplied);
    image.setDevicePixelRatio(devicePixelRatio);
    image.fill(Qt::transparent);
    QPainter painter(&image);
    painter.setRenderHint(QPainter::Antialiasing);
    draw(&painter);
    painter.end();
    return image;
}

// Counts the pixels of which a color channel differs by more than tolerance
inline qsizetype countDifferentPixels(const QImage &a, const QImage &b, int tolerance)
{
    Q_ASSERT(a.size() == b.size());
    qsizetype count = 0;
    for (int y = 0; y < a.height(); ++y) {
        for (int x = 0; x < a.width(); ++x) {
            const QRgb pa = a.pixel(x, y);
            const QRgb pb = b.pixel(x, y);
            if (qAbs(qRed(pa) - qRed(pb)) > tolerance || qAbs(qGreen(pa) - qGreen(pb)) > tolerance
                || qAbs(qBlue(pa) - qBlue(pb)) > tolerance
                || qAbs(qAlpha(pa) - qAlpha(pb)) > tolerance) {
                ++count;
            }
        }
    }
    return count;
}

// Returns an empty string if no color channel of any pixel differs by more than tolerance.
// Otherwise returns how many pixels differ and the full paths of the images, after saving them
// as <name>-actual.png and <name>-expected.png in the working directory for inspection.
inline QString compareImages(const QImage &actual, const QImage &expected, int tolerance,
                             const QString &name)
{
    using namespace Qt::StringLiterals;

    // Guards against passing because neither image shows anything
    if (expected == paint(expected.size(), [](QPainter *) {}))
        return u"The expected image is blank."_s;

    const qsizetype differentPixels = countDifferentPixels(actual, expected, tolerance);
    if (differentPixels == 0)
        return {};

    const QString actualPath = QDir::current().absoluteFilePath(name + u"-actual.png"_s);
    const QString expectedPath = QDir::current().absoluteFilePath(name + u"-expected.png"_s);
    actual.save(actualPath);
    expected.save(expectedPath);
    return u"%1 of %2 pixels differ. Compare `%3` with `%4`."_s
        .arg(differentPixels)
        .arg(qsizetype(expected.width()) * expected.height())
        .arg(QDir::toNativeSeparators(actualPath), QDir::toNativeSeparators(expectedPath));
}
