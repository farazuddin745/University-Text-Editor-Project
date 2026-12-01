#include "Document.h"

// Splits text at every '\n' into lines (empty lines are kept).
void Document::splitLines(const TextBuffer& text, DynamicArray<TextBuffer>& lines)
{
    TextBuffer current;
    for (int i = 0; i < text.size(); ++i) {
        if (text.at(i) == QLatin1Char('\n')) {
            lines.pushBack(current);
            current.clear();
        } else {
            current.append(text.at(i));
        }
    }
    lines.pushBack(current);
}

Document::Document()
{
    appendLine(TextBuffer());
}

Document::~Document()
{
    clear();
}

void Document::clear()
{
    LineNode* current = m_head;
    while (current) {
        LineNode* next = current->next;
        delete current;
        current = next;
    }

    m_head = nullptr;
    m_tail = nullptr;
    m_lineCount = 0;
    m_characterCount = 0;
}

void Document::appendLine(const TextBuffer& text)
{
    if (m_lineCount > 0)
        ++m_characterCount; // newline separator before this line
    m_characterCount += text.size();

    LineNode* node = new LineNode(text);
    node->previous = m_tail;

    if (m_tail)
        m_tail->next = node;
    else
        m_head = node;

    m_tail = node;
    ++m_lineCount;
}

Document::LineNode* Document::lineAt(int index) const
{
    if (index < 0 || index >= m_lineCount)
        return nullptr;

    // Start from whichever end is closer: O(min(index, lineCount-index)).
    if (index <= m_lineCount / 2) {
        LineNode* node = m_head;
        for (int i = 0; i < index; ++i)
            node = node->next;
        return node;
    }

    LineNode* node = m_tail;
    for (int i = m_lineCount - 1; i > index; --i)
        node = node->previous;
    return node;
}

void Document::unlinkAndDelete(LineNode* node)
{
    if (!node)
        return;

    if (node->previous)
        node->previous->next = node->next;
    else
        m_head = node->next;

    if (node->next)
        node->next->previous = node->previous;
    else
        m_tail = node->previous;

    delete node;
    --m_lineCount;
}

TextBuffer Document::toBuffer() const
{
    TextBuffer result;
    bool firstLine = true;
    for (LineNode* node = m_head; node; node = node->next) {
        if (!firstLine)
            result.append(QLatin1Char('\n'));
        result.append(node->text);
        firstLine = false;
    }
    return result;
}

QString Document::toPlainText() const
{
    return toBuffer().toQString();
}

void Document::setBuffer(const TextBuffer& text)
{
    clear();

    DynamicArray<TextBuffer> lines;
    splitLines(text, lines);
    for (std::size_t i = 0; i < lines.size(); ++i)
        appendLine(lines[i]);
}

void Document::setPlainText(const QString& text)
{
    setBuffer(TextBuffer::fromQString(text));
}

int Document::lineCount() const
{
    return m_lineCount;
}

int Document::characterCount() const
{
    return m_characterCount;
}

bool Document::isEmpty() const
{
    return m_lineCount == 1 && m_head && m_head->text.isEmpty();
}

int Document::lineLength(int line) const
{
    LineNode* node = lineAt(line);
    return node ? node->text.size() : -1;
}

bool Document::isValidPosition(int line, int column) const
{
    LineNode* node = lineAt(line);
    return node && column >= 0 && column <= node->text.size();
}

// ---------------------------------------------------------------------------
// Offset <-> (line, column) helpers: O(number of lines)
// ---------------------------------------------------------------------------

int Document::offsetOf(int line, int column) const
{
    int offset = 0;
    int lineNumber = 0;
    for (LineNode* node = m_head; node && lineNumber < line; node = node->next, ++lineNumber)
        offset += node->text.size() + 1; // line text + its '\n'
    return offset + column;
}

bool Document::positionAtOffset(int offset, int& line, int& column) const
{
    if (offset < 0 || offset > m_characterCount)
        return false;

    int remaining = offset;
    int lineNumber = 0;
    for (LineNode* node = m_head; node; node = node->next, ++lineNumber) {
        if (remaining <= node->text.size()) {
            line = lineNumber;
            column = remaining;
            return true;
        }
        remaining -= node->text.size() + 1;
    }
    return false;
}

// Copies the text between two valid positions (start before end).
TextBuffer Document::textBetween(int startLine, int startColumn,
                                 int endLine, int endColumn) const
{
    TextBuffer result;
    LineNode* start = lineAt(startLine);
    LineNode* end = lineAt(endLine);
    if (!start || !end)
        return result;

    if (start == end) {
        result.appendRange(start->text, startColumn, endColumn);
        return result;
    }

    result.appendRange(start->text, startColumn, start->text.size());
    for (LineNode* node = start->next; node && node != end; node = node->next) {
        result.append(QLatin1Char('\n'));
        result.append(node->text);
    }
    result.append(QLatin1Char('\n'));
    result.appendRange(end->text, 0, endColumn);
    return result;
}
