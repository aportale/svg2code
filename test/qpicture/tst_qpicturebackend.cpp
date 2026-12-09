// Draws the QPicture files that svg2paint saved for SVG elements, and compares the result with
// QtSvg's rendering of the same elements.

#include "imagecomparison.h"

#include <QPicture>
#include <QSvgRenderer>
#include <QTest>

using namespace Qt::StringLiterals;

class tst_QPictureBackend : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void boundingRect_data();
    void boundingRect();
    void draw_data();
    void draw();

private:
    QSvgRenderer m_svg;
};

static void addElementRows()
{
    QTest::addColumn<QString>("id");
    for (const char *id : {"cat", "dog"})
        QTest::newRow(id) << QString::fromLatin1(id);
}

static QString pictureFileName(const QString &id)
{
    return QStringLiteral(PICTURE_DIR) + u'/' + id + ".qpic"_L1;
}

void tst_QPictureBackend::initTestCase()
{
    // The SVG file that the pictures were saved from
    QVERIFY(m_svg.load(QStringLiteral(TEST_SVG)));
    // Like the mapping in draw(), scale elements to the target without keeping the aspect ratio
    m_svg.setAspectRatioMode(Qt::IgnoreAspectRatio);
}

void tst_QPictureBackend::boundingRect_data()
{
    addElementRows();
}

void tst_QPictureBackend::boundingRect()
{
    QFETCH(QString, id);
    QPicture picture;
    QVERIFY(picture.load(pictureFileName(id)));
    QCOMPARE(picture.boundingRect(), m_svg.boundsOnElement(id).toAlignedRect());
}

void tst_QPictureBackend::draw_data()
{
    addElementRows();
}

void tst_QPictureBackend::draw()
{
    QFETCH(QString, id);
    QPicture picture;
    QVERIFY(picture.load(pictureFileName(id)));

    // Offset and scaled non-uniformly, to also test that the picture draws in the coordinates
    // of the SVG file
    const QSize imageSize(220, 180);
    const QRectF target(10, 20, 200, 150);
    // The picture replays QtSvg's painting
    const int tolerance = 0;

    const QImage expected = paint(imageSize, [&](QPainter *p) { m_svg.render(p, id, target); });
    const QImage actual = paint(imageSize, [&](QPainter *p) {
        // The exact bounds, because the bounding rectangle of the picture is rounded
        const QRectF bounds = m_svg.boundsOnElement(id);
        p->translate(target.topLeft());
        p->scale(target.width() / bounds.width(), target.height() / bounds.height());
        p->translate(-bounds.topLeft());
        p->drawPicture(QPointF(), picture);
    });

    const QString difference = compareImages(actual, expected, tolerance, id);
    QVERIFY2(difference.isEmpty(), qPrintable(difference));
}

QTEST_MAIN(tst_QPictureBackend)

#include "tst_qpicturebackend.moc"
