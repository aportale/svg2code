// Helpers for the tests that compare the drawing of a backend's output with QtSvg's rendering

#pragma once

#include <QImage>
#include <QPainter>
#include <QString>

#include <functional>

// Paints with antialiasing on a transparent image
inline QImage paint(QSize size, const std::function<void(QPainter *)> &draw)
{
    QImage image(size, QImage::Format_ARGB32_Premultiplied);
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
// Otherwise returns how many pixels differ, after saving the images as <name>-actual.png and
// <name>-expected.png in the working directory for inspection.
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

    actual.save(name + u"-actual.png"_s);
    expected.save(name + u"-expected.png"_s);
    return u"%1 of %2 pixels differ. Compare %3-actual.png with %3-expected.png."_s
        .arg(differentPixels)
        .arg(qsizetype(expected.width()) * expected.height())
        .arg(name);
}
