#pragma once

#include <QObject>
#include <QString>
#include <QVector>

#include "Document.h"
#include "Stack.h"
#include "TextEdit.h"

// One search result. line and column are 1-based (shown to the user);
// offset is the 0-based character position inside the whole document.
struct SearchMatch
{
    int line;
    int column;
    int offset;
};

class TextEditorController : public QObject
{
    Q_OBJECT

public:
    explicit TextEditorController(QObject* parent = nullptr);

    QString text() const;
    int lineCount() const;
    int characterCount() const;
    QString fileName() const;
    bool modified() const;
    bool canUndo() const;

    void newDocument();
    bool openFile(const QString& path);
    bool saveFile();
    bool saveFileAs(const QString& path);

    void setText(const QString& newText);
    bool insertText(int line, int column, const QString& value);
    bool deleteRange(int startLine, int startColumn,
                                 int endLine, int endColumn);
    bool deleteLine(int line);

    // Search locations use 1-based line/column values.
    QVector<SearchMatch> search(const QString& query,
                                bool caseSensitive = false);
    bool replaceFirst(const QString& query,
                                  const QString& replacement,
                                  bool caseSensitive = false);
    // Replaces one chosen occurrence (1 = first, 2 = second, ...).
    bool replaceOccurrence(const QString& query,
                                       const QString& replacement,
                                       int occurrence,
                                       bool caseSensitive = false);
    int replaceAll(const QString& query,
                               const QString& replacement,
                               bool caseSensitive = false);
    bool undo();

signals:
    void documentChanged();
    void fileNameChanged();
    void modifiedChanged();
    void undoAvailabilityChanged();
    void errorOccurred(const QString& message);
    void statusMessage(const QString& message);

private:
    void pushUndo(const TextEdit& edit);
    bool applyReplacement(const TextBuffer& newText);
    void setModified(bool value);
    bool saveToPath(const QString& path);

    Document m_document;
    Stack<TextEdit> m_undoStack; // every entry is one small edit (LIFO)
    QString m_fileName;
    bool m_modified = false;
};
