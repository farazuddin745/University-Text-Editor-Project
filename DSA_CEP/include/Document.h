#pragma once

#include "TextBuffer.h"
#include "TextEdit.h"

#include <QString>

// The document is stored as a custom doubly linked list.
// Each node represents one line, including empty lines.
class Document
{
private:
    struct LineNode
    {
        TextBuffer text;
        LineNode* previous = nullptr;
        LineNode* next = nullptr;

        explicit LineNode(const TextBuffer& lineText) : text(lineText) {}
    };

public:
    Document();
    ~Document();

    Document(const Document&) = delete;
    Document& operator=(const Document&) = delete;

    QString toPlainText() const;
    TextBuffer toBuffer() const;
    void setPlainText(const QString& text);
    void setBuffer(const TextBuffer& text);

    int lineCount() const;
    int characterCount() const;
    bool isEmpty() const;
    bool isValidPosition(int line, int column) const;
    int lineLength(int line) const;

    // Every editing function fills `edit` with what changed (for the undo stack).
    // Positions are zero-based. A column may point just after the last character.
    bool applyTextChange(const TextBuffer& newText, TextEdit& edit);
    bool insertText(int line, int column, const TextBuffer& value, TextEdit& edit);
    bool deleteRange(int startLine, int startColumn,
                     int endLine, int endColumn, TextEdit& edit);
    bool deleteLine(int line, TextEdit& edit);

    // Undo of one edit: removes edit.inserted and puts edit.removed back.
    bool revert(const TextEdit& edit);

private:
    LineNode* lineAt(int index) const;
    void appendLine(const TextBuffer& text);
    void clear();
    void unlinkAndDelete(LineNode* node);
    static void splitLines(const TextBuffer& text, DynamicArray<TextBuffer>& lines);

    int offsetOf(int line, int column) const;
    bool positionAtOffset(int offset, int& line, int& column) const;
    TextBuffer textBetween(int startLine, int startColumn,
                           int endLine, int endColumn) const;

    // The real list surgery (no validation, no undo record).
    bool rawInsert(int line, int column, const TextBuffer& value);
    bool rawDelete(int startLine, int startColumn, int endLine, int endColumn);

    LineNode* m_head = nullptr;
    LineNode* m_tail = nullptr;
    int m_lineCount = 0;
    int m_characterCount = 0;
};
