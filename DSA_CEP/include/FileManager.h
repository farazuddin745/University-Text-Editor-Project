#pragma once

#include "TextBuffer.h"

#include <QString>

// File-system code is isolated from the editor controller and document logic.
class FileManager
{
public:
    static bool readTextFile(const QString& path, TextBuffer& text, QString& error);
    static bool writeTextFile(const QString& path, const TextBuffer& text,
                              QString& error);
};
