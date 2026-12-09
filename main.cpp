#include "codepaintdevicehtml5canvas.h"
#include "codepaintdeviceqpainter.h"

#include <QCommandLineParser>
#include <QFile>
#include <QFileInfo>
#include <QGuiApplication>
#include <QPainter>
#include <QRegularExpression>
#include <QSvgRenderer>

#include <iostream>
#include <memory>

using namespace Qt::StringLiterals;

static std::unique_ptr<CodePaintDevice> createCodePaintDevice(const QString &backend,
                                                              const QString &name)
{
    if (backend == "html5canvas"_L1)
        return std::make_unique<CodePaintDeviceHTML5Canvas>(name);
    if (backend == "qpainter"_L1)
        return std::make_unique<CodePaintDeviceQPainter>(name);
    return {};
}

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);

    QCommandLineParser parser;
    parser.setApplicationDescription(u"Generates code that draws SVG elements."_s);
    parser.addHelpOption();
    const QCommandLineOption backendOption({u"b"_s, u"backend"_s},
                                           u"Generate code for <backend>: html5canvas or qpainter."
                                           " Defaults to html5canvas."_s,
                                           u"backend"_s, u"html5canvas"_s);
    const QCommandLineOption outputOption({u"o"_s, u"output"_s},
                                          u"Write the code to <file> instead of the standard output."_s,
                                          u"file"_s);
    const QCommandLineOption nameOption({u"n"_s, u"name"_s},
                                        u"Name of the generated object. Defaults to the base name of"
                                        " the SVG file."_s,
                                        u"name"_s);
    parser.addOptions({backendOption, outputOption, nameOption});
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
    // Valid in all generated languages
    static const QRegularExpression identifier(
        QRegularExpression::anchoredPattern(u"[A-Za-z_][A-Za-z0-9_]*"_s));
    if (!identifier.match(objectName).hasMatch()) {
        std::cerr << "'" << qPrintable(objectName) << "' is not a valid identifier."
                     " Choose another name with --name.\n";
        return 1;
    }

    const QString backend = parser.value(backendOption);
    const std::unique_ptr<CodePaintDevice> codePaintDevice = createCodePaintDevice(backend, objectName);
    if (!codePaintDevice) {
        std::cerr << "Unknown backend '" << qPrintable(backend)
                  << "'. Use html5canvas or qpainter.\n";
        return 1;
    }

    QSvgRenderer svgRenderer(svgName);
    if (!svgRenderer.isValid()) {
        std::cerr << "Unable to load SVG file '" << qPrintable(svgName) << "'\n";
        return 2;
    }

    QPainter p(codePaintDevice.get());

    for (const QString &elementId : std::as_const(elementIds)) {
        if (!svgRenderer.elementExists(elementId)) {
            std::cerr << "SVG element '" << qPrintable(elementId) << "' not found.\n";
            return 3;
        }
        const Element element{elementId, svgRenderer.boundsOnElement(elementId), {}};
        codePaintDevice->addElement(element);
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

    outFile.write(codePaintDevice->code().toUtf8());

    return 0;
}
