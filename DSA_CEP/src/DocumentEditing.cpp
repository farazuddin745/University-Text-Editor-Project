#include "Document.h"

// ---------------------------------------------------------------------------
// Raw list operations (positions are already checked by the callers)
// ---------------------------------------------------------------------------

bool Document::rawInsert(int line, int column, const TextBuffer& value)
{
    LineNode* current = lineAt(line);
    if (!current || column < 0 || column > current->text.size())
        return false;
    if (value.isEmpty())
        return true;

    DynamicArray<TextBuffer> parts;
    splitLines(value, parts);

    if (parts.size() == 1) {
        current->text.insert(column, value);
        m_characterCount += value.size();
        return true;
    }

    // Keep the existing line node and insert only the new line nodes.
    const TextBuffer suffix = current->text.slice(column, current->text.size());
    current->text.erase(column, current->text.size() - column);
    current->text.append(parts[0]);
    m_characterCount += value.size();

    LineNode* previous = current;
    LineNode* oldNext = current->next;

    for (std::size_t i = 1; i < parts.size(); ++i) {
        TextBuffer lineText = parts[i];
        if (i == parts.size() - 1)
            lineText.append(suffix);

        LineNode* inserted = new LineNode(lineText);
        inserted->previous = previous;
        previous->next = inserted;
        previous = inserted;
        ++m_lineCount;
    }

    previous->next = oldNext;
    if (oldNext)
        oldNext->previous = previous;
    else
        m_tail = previous;

    return true;
}

bool Document::rawDelete(int startLine, int startColumn,
                         int endLine, int endColumn)
{
    LineNode* start = lineAt(startLine);
    LineNode* end = lineAt(endLine);

    if (!start || !end || startColumn < 0 || endColumn < 0 ||
        startColumn > start->text.size() || endColumn > end->text.size())
        return false;

    if (startLine > endLine ||
        (startLine == endLine && startColumn > endColumn))
        return false;

    if (start == end) {
        const int removedCharacters = endColumn - startColumn;
        start->text.erase(startColumn, removedCharacters);
        m_characterCount -= removedCharacters;
        return true;
    }

    // Count removed line contents and newline separators before unlinking nodes.
    int removedCharacters = start->text.size() - startColumn + endColumn;
    removedCharacters += endLine - startLine; // newline characters
    for (LineNode* line = start->next; line && line != end; line = line->next)
        removedCharacters += line->text.size();

    // Join the part before the start position to the part after the end.
    TextBuffer joined = start->text.slice(0, startColumn);
    joined.appendRange(end->text, endColumn, end->text.size());
    start->text = joined;
    m_characterCount -= removedCharacters;

    LineNode* node = start->next;
    while (node && node != end) {
        LineNode* next = node->next;
        unlinkAndDelete(node);
        node = next;
    }
    unlinkAndDelete(end); // also fixes start->next and m_tail

    return true;
}

// ---------------------------------------------------------------------------
// Public editing functions: validate, remember what changed, then edit
// ---------------------------------------------------------------------------

bool Document::applyTextChange(const TextBuffer& newText, TextEdit& edit)
{
    edit = TextEdit();
    const TextBuffer oldText = toBuffer();

    // Find the smallest changed range by keeping the common prefix and suffix.
    int prefixLength = 0;
    const int shorterLength = oldText.size() < newText.size() ? oldText.size()
                                                               : newText.size();
    while (prefixLength < shorterLength &&
           oldText.at(prefixLength) == newText.at(prefixLength))
        ++prefixLength;

    int suffixLength = 0;
    while (suffixLength < oldText.size() - prefixLength &&
           suffixLength < newText.size() - prefixLength &&
           oldText.at(oldText.size() - 1 - suffixLength) ==
               newText.at(newText.size() - 1 - suffixLength))
        ++suffixLength;

    const int oldEndOffset = oldText.size() - suffixLength;
    const int newEndOffset = newText.size() - suffixLength;

    TextEdit change;
    change.offset = prefixLength;
    change.removed = oldText.slice(prefixLength, oldEndOffset);
    change.inserted = newText.slice(prefixLength, newEndOffset);
    if (change.isEmpty())
        return true; // nothing changed

    int startLine = 0;
    int startColumn = 0;
    int endLine = 0;
    int endColumn = 0;
    if (!positionAtOffset(prefixLength, startLine, startColumn) ||
        !positionAtOffset(oldEndOffset, endLine, endColumn))
        return false;

    if (!change.removed.isEmpty() &&
        !rawDelete(startLine, startColumn, endLine, endColumn))
        return false;
    if (!change.inserted.isEmpty() &&
        !rawInsert(startLine, startColumn, change.inserted))
        return false;

    edit = change;
    return true;
}

bool Document::insertText(int line, int column, const TextBuffer& value,
                          TextEdit& edit)
{
    edit = TextEdit();
    if (!isValidPosition(line, column))
        return false;
    if (value.isEmpty())
        return true;

    TextEdit change;
    change.offset = offsetOf(line, column);
    change.inserted = value;

    if (!rawInsert(line, column, value))
        return false;

    edit = change;
    return true;
}

bool Document::deleteRange(int startLine, int startColumn,
                           int endLine, int endColumn, TextEdit& edit)
{
    edit = TextEdit();
    if (!isValidPosition(startLine, startColumn) ||
        !isValidPosition(endLine, endColumn))
        return false;
    if (startLine > endLine ||
        (startLine == endLine && startColumn > endColumn))
        return false;
    if (startLine == endLine && startColumn == endColumn)
        return true;

    TextEdit change;
    change.offset = offsetOf(startLine, startColumn);
    change.removed = textBetween(startLine, startColumn, endLine, endColumn);

    if (!rawDelete(startLine, startColumn, endLine, endColumn))
        return false;

    edit = change;
    return true;
}

bool Document::deleteLine(int line, TextEdit& edit)
{
    edit = TextEdit();
    LineNode* node = lineAt(line);
    if (!node)
        return false;

    const int length = node->text.size();

    // Only one line: the document must keep one (empty) line.
    if (m_lineCount == 1) {
        if (length == 0)
            return true;
        return deleteRange(0, 0, 0, length, edit);
    }

    // Not the last line: remove the text and the '\n' after it.
    if (line < m_lineCount - 1)
        return deleteRange(line, 0, line + 1, 0, edit);

    // Last line: remove the '\n' before it and the text.
    return deleteRange(line - 1, lineLength(line - 1), line, length, edit);
}

bool Document::revert(const TextEdit& edit)
{
    int startLine = 0;
    int startColumn = 0;
    if (!positionAtOffset(edit.offset, startLine, startColumn))
        return false;

    if (!edit.inserted.isEmpty()) {
        int endLine = 0;
        int endColumn = 0;
        if (!positionAtOffset(edit.offset + edit.inserted.size(), endLine, endColumn) ||
            !rawDelete(startLine, startColumn, endLine, endColumn))
            return false;
    }

    if (!edit.removed.isEmpty() && !rawInsert(startLine, startColumn, edit.removed))
        return false;

    return true;
}
