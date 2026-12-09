#include "codepaintdevicehtml5canvas.h"

#include <QDebug>
#include <QGuiApplication>
#include <QPainter>
#include <QSvgRenderer>

using namespace Qt::StringLiterals;

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);

    QSvgRenderer svgRenderer(u":/somesvg.svg"_s);
    CodePaintDeviceHTML5Canvas cpdHTML5Canvas(u"animals"_s);

    const Element cat{u"cat"_s, svgRenderer.boundsOnElement(u"cat"_s), {}};
    cpdHTML5Canvas.addElement(cat);

    QPainter p(&cpdHTML5Canvas);
    svgRenderer.render(&p, cat.id, cat.rect);

    const Element dog{u"dog"_s, svgRenderer.boundsOnElement(u"dog"_s), {}};
    cpdHTML5Canvas.addElement(dog);
    svgRenderer.render(&p, dog.id, dog.rect);

    qDebug() << cpdHTML5Canvas.code();

    return 0;
}
