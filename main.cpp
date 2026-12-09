#include "codepaintdevicehtml5canvas.h"
#include "codepaintdeviceqpainter.h"

#include <QCommandLineParser>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QGuiApplication>
#include <QPainter>
#include <QPicture>
#include <QRegularExpression>
#include <QSvgRenderer>

#include <iostream>
#include <optional>

using namespace Qt::StringLiterals;

enum ExitCode : int {
    Success = 0,
    UsageError = 1,
    SvgFileError = 2,
    ElementNotFoundError = 3,
    WriteError = 4,
};

// The code backends generate one source file for all elements. The QPicture backend saves one
// picture file per element.
enum class Backend {
    HTML5Canvas,
    QPainter,
    QPicture,
};

struct Options
{
    QString svgFileName;
    QStringList elementIds;
    Backend backend = Backend::HTML5Canvas;
    QString objectName; // Only for the code backends
    QString output; // The code file or the picture directory. Empty for the standard output or
                    // the current directory.
};

static std::optional<Backend> backendFromName(const QString &name)
{
    if (name == "html5canvas"_L1)
        return Backend::HTML5Canvas;
    if (name == "qpainter"_L1)
        return Backend::QPainter;
    if (name == "qpicture"_L1)
        return Backend::QPicture;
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
    parser.setApplicationDescription(
        u"Generates code that draws SVG elements, or saves them as QPicture files."_s);
    parser.addHelpOption();
    const QCommandLineOption backendOption({u"b"_s, u"backend"_s},
                                           u"Generate code for <backend>: html5canvas or qpainter."
                                           " Or save each element as a QPicture file with"
                                           " qpicture. Defaults to html5canvas."_s,
                                           u"backend"_s, u"html5canvas"_s);
    const QCommandLineOption outputOption({u"o"_s, u"output"_s},
                                          u"Write the code to the file <path> instead of the"
                                          " standard output. With qpicture, save the"
                                          " <elementid>.qpic files in the directory <path>"
                                          " instead of the current one."_s,
                                          u"path"_s);
    const QCommandLineOption nameOption({u"n"_s, u"name"_s},
                                        u"Name of the generated object. Defaults to the base name of"
                                        " the SVG file. Not used by qpicture."_s,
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

    const QString backendName = parser.value(backendOption);
    const std::optional<Backend> backend = backendFromName(backendName);
    if (!backend) {
        std::cerr << "Unknown backend '" << qPrintable(backendName)
                  << "'. Use html5canvas, qpainter or qpicture.\n";
        return std::nullopt;
    }
    options.backend = *backend;

    if (options.backend != Backend::QPicture) {
        options.objectName = parser.isSet(nameOption) ? parser.value(nameOption)
                                                      : QFileInfo(options.svgFileName).baseName();
        if (!isValidIdentifier(options.objectName)) {
            std::cerr << "'" << qPrintable(options.objectName) << "' is not a valid identifier."
                         " Choose another name with --name.\n";
            return std::nullopt;
        }
    }

    options.output = parser.value(outputOption);

    return options;
}

// Loads the SVG file and checks that it contains all elements
static ExitCode loadSvg(QSvgRenderer &svgRenderer, const QString &svgFileName,
                        const QStringList &elementIds)
{
    if (!svgRenderer.load(svgFileName)) {
        std::cerr << "Unable to load SVG file '" << qPrintable(svgFileName) << "'\n";
        return SvgFileError;
    }

    for (const QString &elementId : elementIds) {
        if (!svgRenderer.elementExists(elementId)) {
            std::cerr << "SVG element '" << qPrintable(elementId) << "' not found.\n";
            return ElementNotFoundError;
        }
    }

    return Success;
}

static QString generateCode(QSvgRenderer &svgRenderer, const QStringList &elementIds,
                            CodePaintDevice &codePaintDevice)
{
    QPainter p(&codePaintDevice);
    for (const QString &elementId : elementIds) {
        const Element element{elementId, svgRenderer.boundsOnElement(elementId), {}};
        codePaintDevice.addElement(element);
        svgRenderer.render(&p, element.id, element.rect);
    }
    p.end();

    return codePaintDevice.code();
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

// Saves each element as <elementId>.qpic in the directory dirPath, which is created if needed,
// or in the current directory if dirPath is empty. A picture draws its element where it is in
// the SVG file, and its bounding rectangle is the element's bounds, rounded outwards to whole
// pixels.
static ExitCode savePictures(QSvgRenderer &svgRenderer, const QStringList &elementIds,
                             const QString &dirPath)
{
    const QDir dir(dirPath);
    if (!dir.mkpath(u"."_s)) {
        std::cerr << "Cannot create the directory '" << qPrintable(dirPath) << "'.\n";
        return WriteError;
    }

    for (const QString &elementId : elementIds) {
        const QRectF bounds = svgRenderer.boundsOnElement(elementId);
        QPicture picture;
        // Before painting, because the picture's data gets its bounding rectangle when painting
        // begins and ends
        picture.setBoundingRect(bounds.toAlignedRect());
        QPainter p(&picture);
        svgRenderer.render(&p, elementId, bounds);
        p.end();

        const QString fileName = dir.filePath(elementId + ".qpic"_L1);
        if (!picture.save(fileName)) {
            std::cerr << "Cannot write to '" << qPrintable(fileName) << "'.\n";
            return WriteError;
        }
    }

    return Success;
}

static ExitCode exportElements(QSvgRenderer &svgRenderer, const Options &options)
{
    switch (options.backend) {
    case Backend::HTML5Canvas: {
        CodePaintDeviceHTML5Canvas device(options.objectName);
        return writeCode(generateCode(svgRenderer, options.elementIds, device), options.output);
    }
    case Backend::QPainter: {
        CodePaintDeviceQPainter device(options.objectName);
        return writeCode(generateCode(svgRenderer, options.elementIds, device), options.output);
    }
    case Backend::QPicture:
        return savePictures(svgRenderer, options.elementIds, options.output);
    }
    Q_UNREACHABLE_RETURN(UsageError);
}

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);

    const std::optional<Options> options = parseCommandLine(app);
    if (!options)
        return UsageError;

    QSvgRenderer svgRenderer;
    if (const ExitCode result = loadSvg(svgRenderer, options->svgFileName, options->elementIds);
        result != Success) {
        return result;
    }

    return exportElements(svgRenderer, *options);
}
