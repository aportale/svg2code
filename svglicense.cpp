#include "svglicense.h"

#include <QXmlStreamReader>

using namespace Qt::StringLiterals;

QStringList licenseLines(QIODevice *svg)
{
    QStringList lines;
    QXmlStreamReader reader(svg);
    while (!reader.atEnd()) {
        const QXmlStreamReader::TokenType token = reader.readNext();
        if (token == QXmlStreamReader::StartElement || token == QXmlStreamReader::Invalid)
            break;
        if (token != QXmlStreamReader::Comment)
            continue;
        const QStringList commentLines = reader.text().toString().split(u'\n');
        for (const QString &commentLine : commentLines) {
            const QString line = commentLine.trimmed();
            if (line.startsWith("Copyright"_L1) || line.startsWith("SPDX-"_L1))
                lines.append(line);
        }
    }
    return lines;
}
