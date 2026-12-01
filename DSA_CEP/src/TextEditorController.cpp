#include "TextEditorController.h"

#include "FileManager.h"
#include "ReplaceAlgorithms.h"
#include "SearchAlgorithms.h"

#include <QFileInfo>

TextEditorController::TextEditorController(QObject* parent)
    : QObject(parent)
{
}

QString TextEditorController::text() const { return m_document.toPlainText(); }
int TextEditorController::lineCount() const { return m_document.lineCount(); }
int TextEditorController::characterCount() const { return m_document.characterCount(); }
QString TextEditorController::fileName() const { return m_fileName; }
bool TextEditorController::modified() const { return m_modified; }
bool TextEditorController::canUndo() const { return !m_undoStack.empty(); }

void TextEditorController::setModified(bool value)
{
    if (m_modified == value)
        return;
    m_modified = value;
    emit modifiedChanged();
}

// Puts one finished edit on the undo stack (empty edits are ignored).
void TextEditorController::pushUndo(const TextEdit& edit)
{
    if (edit.isEmpty())
        return;
    m_undoStack.push(edit);
    emit undoAvailabilityChanged();
}

void TextEditorController::newDocument()
{
    m_document.setBuffer(TextBuffer());
    m_undoStack.clear();
    m_fileName.clear();
    setModified(false);

    emit documentChanged();
    emit fileNameChanged();
    emit undoAvailabilityChanged();
    emit statusMessage(QStringLiteral("New document created."));
}

bool TextEditorController::openFile(const QString& path)
{
    TextBuffer loadedText;
    QString error;
    if (!FileManager::readTextFile(path, loadedText, error)) {
        emit errorOccurred(error);
        return false;
    }

    m_document.setBuffer(loadedText);
    m_undoStack.clear();
    m_fileName = QFileInfo(path).absoluteFilePath();
    setModified(false);

    emit documentChanged();
    emit fileNameChanged();
    emit undoAvailabilityChanged();
    emit statusMessage(QStringLiteral("File opened successfully."));
    return true;
}

bool TextEditorController::saveToPath(const QString& path)
{
    QString error;
    if (!FileManager::writeTextFile(path, m_document.toBuffer(), error)) {
        emit errorOccurred(error);
        return false;
    }

    m_fileName = QFileInfo(path).absoluteFilePath();
    setModified(false);
    emit fileNameChanged();
    emit statusMessage(QStringLiteral("Document saved successfully."));
    return true;
}

bool TextEditorController::saveFile()
{
    if (m_fileName.isEmpty()) {
        emit errorOccurred(QStringLiteral("This document has no file name. Use Save As."));
        return false;
    }
    return saveToPath(m_fileName);
}

bool TextEditorController::saveFileAs(const QString& path)
{
    return saveToPath(path);
}

void TextEditorController::setText(const QString& newText)
{
    TextEdit edit;
    if (!m_document.applyTextChange(TextBuffer::fromQString(newText), edit)) {
        emit errorOccurred(QStringLiteral("Could not apply the text change."));
        return;
    }
    if (edit.isEmpty())
        return; // the editor text is already the document text

    pushUndo(edit);
    setModified(true);
    emit documentChanged();
}

bool TextEditorController::insertText(int line, int column, const QString& value)
{
    if (!m_document.isValidPosition(line, column)) {
        emit errorOccurred(QStringLiteral("Invalid insertion position. Check the line and column."));
        return false;
    }
    if (value.isEmpty())
        return true;

    TextEdit edit;
    if (!m_document.insertText(line, column, TextBuffer::fromQString(value), edit)) {
        emit errorOccurred(QStringLiteral("Text insertion failed."));
        return false;
    }

    pushUndo(edit);
    setModified(true);
    emit documentChanged();
    return true;
}

bool TextEditorController::deleteRange(int startLine, int startColumn,
                                       int endLine, int endColumn)
{
    if (!m_document.isValidPosition(startLine, startColumn) ||
        !m_document.isValidPosition(endLine, endColumn)) {
        emit errorOccurred(QStringLiteral("Invalid deletion range. Check the line and column values."));
        return false;
    }
    if (startLine == endLine && startColumn == endColumn)
        return true;
    if (startLine > endLine ||
        (startLine == endLine && startColumn > endColumn)) {
        emit errorOccurred(QStringLiteral("The deletion end must be after the start."));
        return false;
    }

    TextEdit edit;
    if (!m_document.deleteRange(startLine, startColumn, endLine, endColumn, edit)) {
        emit errorOccurred(QStringLiteral("Text deletion failed."));
        return false;
    }

    pushUndo(edit);
    setModified(true);
    emit documentChanged();
    return true;
}

bool TextEditorController::deleteLine(int line)
{
    if (line < 0 || line >= m_document.lineCount()) {
        emit errorOccurred(QStringLiteral("The requested line does not exist."));
        return false;
    }

    TextEdit edit;
    if (!m_document.deleteLine(line, edit)) {
        emit errorOccurred(QStringLiteral("Could not delete the selected line."));
        return false;
    }

    pushUndo(edit);
    setModified(true);
    emit documentChanged();
    return true;
}

QVector<SearchMatch> TextEditorController::search(const QString& query, bool caseSensitive)
{
    QVector<SearchMatch> results; // QVector is only the hand-over type for the window
    if (query.isEmpty()) {
        emit errorOccurred(QStringLiteral("Search text cannot be empty."));
        return results;
    }
    if (m_document.isEmpty()) {
        emit statusMessage(QStringLiteral("The document is empty. There is nothing to search."));
        return results;
    }

    const TextBuffer fullText = m_document.toBuffer();
    const DynamicArray<int> matches = SearchAlgorithms::findAll(
        fullText, TextBuffer::fromQString(query), caseSensitive);

    // Convert sorted offsets to line/column in one pass: O(document size + matches).
    int line = 1;
    int column = 1;
    int currentOffset = 0;

    for (std::size_t i = 0; i < matches.size(); ++i) {
        const int targetOffset = matches[i];
        while (currentOffset < targetOffset) {
            if (fullText.at(currentOffset) == QLatin1Char('\n')) {
                ++line;
                column = 1;
            } else {
                ++column;
            }
            ++currentOffset;
        }

        results.push_back({line, column, targetOffset});
    }

    if (results.isEmpty())
        emit statusMessage(QStringLiteral("No matches found for: ") + query);
    else
        emit statusMessage(QStringLiteral("Found %1 occurrence(s) of: %2").arg(results.size()).arg(query));

    return results;
}

// Turns the document into newText and records the change for undo.
bool TextEditorController::applyReplacement(const TextBuffer& newText)
{
    TextEdit edit;
    if (!m_document.applyTextChange(newText, edit)) {
        emit errorOccurred(QStringLiteral("Replacement failed."));
        return false;
    }

    pushUndo(edit);
    setModified(true);
    emit documentChanged();
    return true;
}

bool TextEditorController::replaceFirst(const QString& query,
                                        const QString& replacement,
                                        bool caseSensitive)
{
    return replaceOccurrence(query, replacement, 1, caseSensitive);
}

bool TextEditorController::replaceOccurrence(const QString& query,
                                             const QString& replacement,
                                             int occurrence,
                                             bool caseSensitive)
{
    if (query.isEmpty()) {
        emit errorOccurred(QStringLiteral("Search text cannot be empty."));
        return false;
    }
    if (m_document.isEmpty()) {
        emit statusMessage(QStringLiteral("The document is empty. There is nothing to replace."));
        return false;
    }

    TextBuffer updated;
    if (!ReplaceAlgorithms::replaceOccurrence(
            m_document.toBuffer(), TextBuffer::fromQString(query),
            TextBuffer::fromQString(replacement), caseSensitive, occurrence, updated)) {
        emit statusMessage(QStringLiteral("Occurrence %1 of the search text was not found.")
                               .arg(occurrence));
        return false;
    }

    if (!applyReplacement(updated))
        return false;

    emit statusMessage(QStringLiteral("Occurrence %1 replaced.").arg(occurrence));
    return true;
}

int TextEditorController::replaceAll(const QString& query,
                                     const QString& replacement,
                                     bool caseSensitive)
{
    if (query.isEmpty()) {
        emit errorOccurred(QStringLiteral("Search text cannot be empty."));
        return 0;
    }
    if (m_document.isEmpty()) {
        emit statusMessage(QStringLiteral("The document is empty. There is nothing to replace."));
        return 0;
    }

    TextBuffer updated;
    const int count = ReplaceAlgorithms::replaceAll(
        m_document.toBuffer(), TextBuffer::fromQString(query),
        TextBuffer::fromQString(replacement), caseSensitive, updated);

    if (count == 0) {
        emit statusMessage(QStringLiteral("No matching text was found."));
        return 0;
    }

    if (!applyReplacement(updated))
        return 0;

    emit statusMessage(QStringLiteral("%1 occurrence(s) replaced.").arg(count));
    return count;
}

bool TextEditorController::undo()
{
    if (m_undoStack.empty()) {
        emit statusMessage(QStringLiteral("There is nothing to undo."));
        return false;
    }

    const TextEdit edit = m_undoStack.pop();
    if (!m_document.revert(edit)) {
        emit errorOccurred(QStringLiteral("Could not undo the last change."));
        emit undoAvailabilityChanged();
        return false;
    }

    setModified(true);
    emit documentChanged();
    emit undoAvailabilityChanged();
    emit statusMessage(QStringLiteral("Undo completed."));
    return true;
}
