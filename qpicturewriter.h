#pragma once

#include <QByteArray>
#include <QList>
#include <QPicture>
#include <QRectF>
#include <QString>

// Records the drawing of each element in a QPicture, and saves the pictures as <id>.qpic files.
// A picture draws its element where it is in the SVG file, and its bounding rectangle is the
// element's bounds, rounded outwards to whole pixels.
class QPictureWriter
{
public:
    // Returns the paint device to draw the element on. Finish painting on it before adding the
    // next element.
    QPaintDevice *addElement(const QString &id, const QRectF &bounds);

    // Saves the pictures as <id>.qpic files in the directory dirPath, which is created if needed
    bool write(const QString &dirPath);
    QString errorString() const;

    // The contents of the .qpic file of the single element
    QByteArray data() const;

private:
    struct Picture
    {
        QString id;
        QPicture picture;
    };

    QList<Picture> m_pictures;
    QString m_errorString;
};
