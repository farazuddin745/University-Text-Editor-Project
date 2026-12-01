#include "FileManager.h"

#include <QFile>
#include <QSaveFile>

bool FileManager::readTextFile(const QString& path, TextBuffer& text,
                               QString& error)
{
    const QString filePath = path.trimmed();
    if (filePath.isEmpty()) {
        error = QStringLiteral("Please select a valid file.");
        return false;
    }

    QFile file(filePath);
    if (!file.exists()) {
        error = QStringLiteral("The selected file does not exist.");
        return false;
    }

    if (!file.open(QIODevice::ReadOnly)) {
        error = QStringLiteral("Could not open file: ") + file.errorString();
        return false;
    }

    const QByteArray contents = file.readAll();
    if (file.error() != QFileDevice::NoError) {
        error = QStringLiteral("Could not read file: ") + file.errorString();
        return false;
    }

    const QString decoded = QString::fromUtf8(contents);

    // Windows files use "\r\n" line endings. The document and the editor
    // use only "\n", so convert here (own loop) to keep their positions identical.
    text.clear();
    for (int i = 0; i < decoded.size(); ++i) {
        const QChar c = decoded.at(i);
        if (c == QLatin1Char('\r')) {
            text.append(QLatin1Char('\n'));
            if (i + 1 < decoded.size() && decoded.at(i + 1) == QLatin1Char('\n'))
                ++i; // skip the '\n' of a "\r\n" pair
        } else {
            text.append(c);
        }
    }
    return true;
}

bool FileManager::writeTextFile(const QString& path, const TextBuffer& text,
                                QString& error)
{
    const QString filePath = path.trimmed();
    if (filePath.isEmpty()) {
        error = QStringLiteral("Please enter a valid file name.");
        return false;
    }

    QSaveFile file(filePath);
    if (!file.open(QIODevice::WriteOnly)) {
        error = QStringLiteral("Could not save file: ") + file.errorString();
        return false;
    }

    const QByteArray contents = text.toQString().toUtf8();
    if (file.write(contents) != contents.size()) {
        error = QStringLiteral("Could not write the complete file: ") +
                file.errorString();
        file.cancelWriting();
        return false;
    }

    if (!file.commit()) {
        error = QStringLiteral("Could not finish saving: ") + file.errorString();
        return false;
    }

    return true;
}
