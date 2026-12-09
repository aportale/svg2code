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
#include <optional>

using namespace Qt::StringLiterals;

enum ExitCode : int {
    Success = 0,
    UsageError = 1,
    SvgFileError = 2,
    ElementNotFoundError = 3,
    WriteError = 4,
};

enum class Backend {
    HTML5Canvas,
    QPainter,
};

struct Options
{
    QString svgFileName;
    QStringList elementIds;
    Backend backend = Backend::HTML5Canvas;
    QString objectName;
    QString outFileName; // Empty for the standard output
};

static std::optional<Backend> backendFromName(const QString &name)
{
    if (name == "html5canvas"_L1)
        return Backend::HTML5Canvas;
    if (name == "qpainter"_L1)
        return Backend::QPainter;
    return std::nullopt;
}

// Valid in all generated languages
static bool isValidIdentifier(const QString &name)
{
    static const QRegularExpression identifier(
        QRegularExpression::anchoredPattern(u"[A-Za-z_][A-Za-z0-9_]*"_s));
    return identifier.match(name).hasMatch();
}

// Exits for --help and unknown options. Returns nullopt after reporting any other usage error.
static std::optional<Options> parseCommandLine(const QCoreApplication &app)
{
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

    Options options;

    options.elementIds = parser.positionalArguments();
    if (options.elementIds.size() < 2) {
        std::cerr << qPrintable(parser.helpText());
        return std::nullopt;
    }
    options.svgFileName = options.elementIds.takeFirst();

    options.objectName = parser.isSet(nameOption) ? parser.value(nameOption)
                                                  : QFileInfo(options.svgFileName).baseName();
    if (!isValidIdentifier(options.objectName)) {
        std::cerr << "'" << qPrintable(options.objectName) << "' is not a valid identifier."
                     " Choose another name with --name.\n";
        return std::nullopt;
    }

    const QString backendName = parser.value(backendOption);
    const std::optional<Backend> backend = backendFromName(backendName);
    if (!backend) {
        std::cerr << "Unknown backend '" << qPrintable(backendName)
                  << "'. Use html5canvas or qpainter.\n";
        return std::nullopt;
    }
    options.backend = *backend;

    options.outFileName = parser.value(outputOption);

    return options;
}

static std::unique_ptr<CodePaintDevice> createCodePaintDevice(Backend backend, const QString &name)
{
    switch (backend) {
    case Backend::HTML5Canvas:
        return std::make_unique<CodePaintDeviceHTML5Canvas>(name);
    case Backend::QPainter:
        return std::make_unique<CodePaintDeviceQPainter>(name);
    }
    Q_UNREACHABLE_RETURN(nullptr);
}

static ExitCode renderElements(const QString &svgFileName, const QStringList &elementIds,
                               CodePaintDevice &codePaintDevice)
{
    QSvgRenderer svgRenderer(svgFileName);
    if (!svgRenderer.isValid()) {
        std::cerr << "Unable to load SVG file '" << qPrintable(svgFileName) << "'\n";
        return SvgFileError;
    }

    QPainter p(&codePaintDevice);
    for (const QString &elementId : elementIds) {
        if (!svgRenderer.elementExists(elementId)) {
            std::cerr << "SVG element '" << qPrintable(elementId) << "' not found.\n";
            return ElementNotFoundError;
        }
        const Element element{elementId, svgRenderer.boundsOnElement(elementId), {}};
        codePaintDevice.addElement(element);
        svgRenderer.render(&p, element.id, element.rect);
    }

    return Success;
}

// Writes to the standard output if fileName is empty
static ExitCode writeCode(const QString &code, const QString &fileName)
{
    QFile file(fileName);
    const bool opened = fileName.isEmpty() ? file.open(stdout, QIODevice::WriteOnly)
                                           : file.open(QIODevice::WriteOnly);
    if (!opened) {
        std::cerr << "Cannot write to '" << qPrintable(fileName) << "'.\n";
        return WriteError;
    }

    file.write(code.toUtf8());

    return Success;
}

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);

    const std::optional<Options> options = parseCommandLine(app);
    if (!options)
        return UsageError;

    const std::unique_ptr<CodePaintDevice> codePaintDevice
        = createCodePaintDevice(options->backend, options->objectName);

    if (const ExitCode result = renderElements(options->svgFileName, options->elementIds,
                                               *codePaintDevice);
        result != Success) {
        return result;
    }

    return writeCode(codePaintDevice->code(), options->outFileName);
}
