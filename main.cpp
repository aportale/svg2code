#include "codepaintdevice.h"

#include <QFile>
#include <QFileInfo>
#include <QGuiApplication>
#include <QPainter>
#include <QSvgRenderer>

#include <iostream>

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);

    QStringList args = QGuiApplication::arguments();
    const QString exeName = QFileInfo(args.takeFirst()).fileName();

    if (args.size() < 3) {
        std::cerr << qPrintable(exeName) << " svgfile elementid_1 elementid_2 ... elementid_n outfilename\n";
        return 1;
    }

    const QString svgName = args.takeFirst();
    QSvgRenderer svgRenderer(svgName);
    if (!svgRenderer.isValid()) {
        std::cerr << "Unable to load SVG file '" << qPrintable(svgName) << "'\n";
        return 2;
    }

    const QFileInfo outFileInfo(args.takeLast());

    CodePaintDeviceHTML5Canvas cpdHTML5Canvas(outFileInfo.baseName());
    QPainter p(&cpdHTML5Canvas);

    for (const QString &elementId : std::as_const(args)) {
        if (!svgRenderer.elementExists(elementId)) {
            std::cerr << "SVG element '" << qPrintable(elementId) << "' not found.\n";
            return 3;
        }
        const Element element{elementId, svgRenderer.boundsOnElement(elementId), {}};
        cpdHTML5Canvas.addElement(element);
        svgRenderer.render(&p, element.id, element.rect);
    }

    QFile outFile(outFileInfo.absoluteFilePath());
    if (!outFile.open(QIODevice::WriteOnly)) {
        std::cerr << "Cannot write to '" << qPrintable(outFileInfo.fileName()) << "'.\n";
        return 4;
    }

    outFile.write(cpdHTML5Canvas.code().toUtf8());

    return 0;
}
