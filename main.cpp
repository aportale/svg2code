#include "codepaintdevicehtml5canvas.h"

#include <QCommandLineParser>
#include <QFile>
#include <QFileInfo>
#include <QGuiApplication>
#include <QPainter>
#include <QRegularExpression>
#include <QSvgRenderer>

#include <iostream>

using namespace Qt::StringLiterals;

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);

    QCommandLineParser parser;
    parser.setApplicationDescription(u"Generates HTML5 canvas JavaScript code from SVG elements."_s);
    parser.addHelpOption();
    const QCommandLineOption outputOption({u"o"_s, u"output"_s},
                                          u"Write the code to <file> instead of the standard output."_s,
                                          u"file"_s);
    const QCommandLineOption nameOption({u"n"_s, u"name"_s},
                                        u"Name of the generated JavaScript object. Defaults to the"
                                        " base name of the SVG file."_s,
                                        u"name"_s);
    parser.addOptions({outputOption, nameOption});
    parser.addPositionalArgument(u"svgfile"_s, u"The SVG file to read."_s);
    parser.addPositionalArgument(u"elementid"_s, u"The IDs of the SVG elements to convert."_s,
                                 u"elementid..."_s);
    parser.process(app);

    QStringList elementIds = parser.positionalArguments();
    if (elementIds.size() < 2) {
        std::cerr << qPrintable(parser.helpText());
        return 1;
    }
    const QString svgName = elementIds.takeFirst();

    const QString objectName = parser.isSet(nameOption) ? parser.value(nameOption)
                                                        : QFileInfo(svgName).baseName();
    static const QRegularExpression identifier(
        QRegularExpression::anchoredPattern(u"[A-Za-z_$][A-Za-z0-9_$]*"_s));
    if (!identifier.match(objectName).hasMatch()) {
        std::cerr << "'" << qPrintable(objectName) << "' is not a valid JavaScript identifier."
                     " Choose another name with --name.\n";
        return 1;
    }

    QSvgRenderer svgRenderer(svgName);
    if (!svgRenderer.isValid()) {
        std::cerr << "Unable to load SVG file '" << qPrintable(svgName) << "'\n";
        return 2;
    }

    CodePaintDeviceHTML5Canvas cpdHTML5Canvas(objectName);
    QPainter p(&cpdHTML5Canvas);

    for (const QString &elementId : std::as_const(elementIds)) {
        if (!svgRenderer.elementExists(elementId)) {
            std::cerr << "SVG element '" << qPrintable(elementId) << "' not found.\n";
            return 3;
        }
        const Element element{elementId, svgRenderer.boundsOnElement(elementId), {}};
        cpdHTML5Canvas.addElement(element);
        svgRenderer.render(&p, element.id, element.rect);
    }

    const QString outFileName = parser.value(outputOption);
    QFile outFile(outFileName);
    const bool opened = outFileName.isEmpty() ? outFile.open(stdout, QIODevice::WriteOnly)
                                              : outFile.open(QIODevice::WriteOnly);
    if (!opened) {
        std::cerr << "Cannot write to '" << qPrintable(outFileName) << "'.\n";
        return 4;
    }

    outFile.write(cpdHTML5Canvas.code().toUtf8());

    return 0;
}
