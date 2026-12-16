#include "html5canvaswriter.h"
#include "qpainterwriter.h"
#include "qpicturewriter.h"
#include "svglicense.h"

#include <QCommandLineParser>
#include <QFile>
#include <QFileInfo>
#include <QGuiApplication>
#include <QPainter>
#include <QRegularExpression>
#include <QSvgRenderer>

#include <cstdio>
#include <iostream>
#include <optional>

#ifdef Q_OS_WIN
#include <fcntl.h>
#include <io.h>
#else
#include <unistd.h>
#endif

using namespace Qt::StringLiterals;

enum ExitCode : int {
    Success = 0,
    UsageError = 1,
    SvgFileError = 2,
    ElementNotFoundError = 3,
    WriteError = 4,
};

// The HTML5 canvas backend generates one source file for all elements, the QPainter backend a
// header and a source file. The QPicture backend saves one picture file per element.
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
    // The code file, the path of the header and source file without their extensions, or the
    // picture directory. Empty for the standard output.
    QString output;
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

static bool isTerminal(FILE *stream)
{
#ifdef Q_OS_WIN
    return _isatty(_fileno(stream));
#else
    return isatty(fileno(stream));
#endif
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
        u"Generates code that draws SVG elements, or saves them as QPicture files. The code starts"
        " with the lines of the comments before the root element of the SVG file that start with"
        " \"Copyright\" or \"SPDX-\"."_s);
    parser.addHelpOption();
    const QCommandLineOption backendOption({u"b"_s, u"backend"_s},
                                           u"Generate code for <backend>: html5canvas or qpainter."
                                           " Or save each element as a QPicture file with"
                                           " qpicture. Defaults to html5canvas."_s,
                                           u"backend"_s, u"html5canvas"_s);
    const QCommandLineOption outputOption({u"o"_s, u"output"_s},
                                          u"Write the code to the file <path> instead of the"
                                          " standard output. With qpainter, which requires"
                                          " this option, write it to the files <path>.h and"
                                          " <path>.cpp. With qpicture, write the pictures as"
                                          " <elementid>.qpic files to the directory <path>,"
                                          " instead of a single picture to the standard"
                                          " output. A <path> of - means the standard output."_s,
                                          u"path"_s);
    const QCommandLineOption nameOption({u"n"_s, u"name"_s},
                                        u"Name of the generated object, or namespace with"
                                        " qpainter. Defaults to the base name of the SVG file."
                                        " Not used by qpicture."_s,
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
    options.elementIds.removeDuplicates();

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
    if (options.output == "-"_L1) // The POSIX convention for the standard output
        options.output.clear();
    if (options.backend == Backend::QPainter && options.output.isEmpty()) {
        std::cerr << "The qpainter backend writes a header and a source file. Give their path"
                     " without the extensions with --output.\n";
        return std::nullopt;
    }
    if (options.backend == Backend::QPicture && options.output.isEmpty()) {
        // A .qpic file holds one picture
        if (options.elementIds.size() > 1) {
            std::cerr << "The standard output takes a single picture."
                         " Write several to a directory with --output.\n";
            return std::nullopt;
        }
        // Like gzip, keep binary data off terminals
        if (isTerminal(stdout)) {
            std::cerr << "Not writing a picture to a terminal. Redirect the standard output,"
                         " or write to a directory with --output.\n";
            return std::nullopt;
        }
    }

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

// Writes data to the file, or to the standard output if fileName is empty
static ExitCode writeOutput(const QByteArray &data, const QString &fileName)
{
    QFile file(fileName);
    bool opened = false;
    if (fileName.isEmpty()) {
#ifdef Q_OS_WIN
        // Like into a file, write line ends and pictures without translating them
        _setmode(_fileno(stdout), _O_BINARY);
#endif
        opened = file.open(stdout, QIODevice::WriteOnly);
    } else {
        opened = file.open(QIODevice::WriteOnly);
    }

    // Flushing reports errors like a full disk
    if (!opened || file.write(data) != data.size() || !file.flush()) {
        std::cerr << "Cannot write to "
                  << qPrintable(fileName.isEmpty() ? u"the standard output"_s
                                                   : u"'%1'"_s.arg(fileName))
                  << ".\n";
        return WriteError;
    }

    return Success;
}

// Paints the elements on the writer, which generates their code, and reports what the code leaves
// out
static void paintElements(QSvgRenderer &svgRenderer, const QStringList &elementIds,
                          CodeWriter &writer)
{
    QPainter p(&writer);
    for (const QString &elementId : elementIds) {
        const Element element{elementId, svgRenderer.boundsOnElement(elementId), {}};
        writer.addElement(element);
        svgRenderer.render(&p, element.id, element.rect);
    }

    for (const QString &warning : writer.warnings())
        std::cerr << "Warning: " << qPrintable(warning) << '\n';
}

// Writes the header and source file of the QPainter backend to <path>.h and <path>.cpp
static ExitCode writeQPainterCode(const QPainterWriter &writer, const QString &path)
{
    const QString headerFileName = path + ".h"_L1;
    if (const ExitCode result = writeOutput(writer.header().toUtf8(), headerFileName);
        result != Success) {
        return result;
    }
    const QString source = writer.source(QFileInfo(headerFileName).fileName());
    return writeOutput(source.toUtf8(), path + ".cpp"_L1);
}

// Paints each element on a picture, and writes the pictures as <elementId>.qpic files to the
// directory dirPath. If dirPath is empty, writes the picture of the single element to the
// standard output.
static ExitCode writePictures(QSvgRenderer &svgRenderer, const QStringList &elementIds,
                              const QString &dirPath)
{
    QPictureWriter writer;
    for (const QString &elementId : elementIds) {
        const QRectF bounds = svgRenderer.boundsOnElement(elementId);
        QPainter p(writer.addElement(elementId, bounds));
        svgRenderer.render(&p, elementId, bounds);
    }

    if (dirPath.isEmpty())
        return writeOutput(writer.data(), dirPath);

    if (!writer.write(dirPath)) {
        std::cerr << qPrintable(writer.errorString()) << '\n';
        return WriteError;
    }

    return Success;
}

// Reads the copyright and license lines of the SVG file, which loadSvg() has loaded
static QStringList svgLicenseLines(const QString &svgFileName)
{
    QFile file(svgFileName);
    return file.open(QIODevice::ReadOnly) ? licenseLines(&file) : QStringList();
}

// Writes the elements with the writer of the backend
static ExitCode writeElements(QSvgRenderer &svgRenderer, const Options &options)
{
    switch (options.backend) {
    case Backend::HTML5Canvas: {
        HTML5CanvasWriter writer(options.objectName);
        writer.setLicenseLines(svgLicenseLines(options.svgFileName));
        paintElements(svgRenderer, options.elementIds, writer);
        return writeOutput(writer.code().toUtf8(), options.output);
    }
    case Backend::QPainter: {
        QPainterWriter writer(options.objectName);
        writer.setLicenseLines(svgLicenseLines(options.svgFileName));
        paintElements(svgRenderer, options.elementIds, writer);
        return writeQPainterCode(writer, options.output);
    }
    case Backend::QPicture:
        return writePictures(svgRenderer, options.elementIds, options.output);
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

    return writeElements(svgRenderer, *options);
}
