#include "qpicturewriter.h"

#include <QDir>

using namespace Qt::StringLiterals;

QPaintDevice *QPictureWriter::addElement(const QString &id, const QRectF &bounds)
{
    m_pictures.append({id, QPicture()});
    QPicture &picture = m_pictures.last().picture;
    // Before painting, because the picture's data gets its bounding rectangle when painting
    // begins and ends
    picture.setBoundingRect(bounds.toAlignedRect());
    return &picture;
}

bool QPictureWriter::write(const QString &dirPath)
{
    const QDir dir(dirPath);
    if (!dir.mkpath(u"."_s)) {
        m_errorString = u"Cannot create the directory '%1'."_s.arg(dirPath);
        return false;
    }

    for (Picture &picture : m_pictures) {
        const QString fileName = dir.filePath(picture.id + ".qpic"_L1);
        if (!picture.picture.save(fileName)) {
            m_errorString = u"Cannot write to '%1'."_s.arg(fileName);
            return false;
        }
    }

    return true;
}

QString QPictureWriter::errorString() const
{
    return m_errorString;
}

QByteArray QPictureWriter::data() const
{
    Q_ASSERT(m_pictures.size() == 1); // A .qpic file holds one picture
    const QPicture &picture = m_pictures.first().picture;
    return QByteArray(picture.data(), picture.size());
}
